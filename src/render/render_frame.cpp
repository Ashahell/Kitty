#include <cmath>
#include <cstring>
#include "render_internal.h"
#include "wsi.h"
#include "render_util.h"
#include "menu.h"

// D289: sRGB to linear light, the exact IEC 61966-2-1 curve. FS_lit takes its
// constant colours (the palette, the fog) converted, not once more per pixel.
static float srgb_to_linear(float c) {
    return c < 0.04045f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
}

static void update_ubo(RendCtx& r) {
    if (!r.umap) return;
    UboData* u = (UboData*)r.umap;
    for (u32 i = 0; i < 16; i++) u->vp[i] = r.vp[i];
    for (u32 i = 0; i < 32; i++) {
        for (u32 c = 0; c < 4; c++) u->pal[i][c] = r.pal[i][c];
    }
    u->params[0] = 0.0f;
    u->params[1] = 0.0f;
    u->params[2] = 0.0f;
    u->params[3] = 0.0f;
    // M3j D167: the point lights. The number in use is the smaller of the
    // scene's lights and the profile's count, and 0 for a profile that does not
    // light per pixel (L1-L3, and an unprofiled run) or for no scene at all —
    // art bible v2a §2.3's cut, applied on the host. The first n entries come
    // from the scene and every other entry is zeroed, so a shader that reads
    // past the count reads a dead light, never a stale one. FS_lit loops only
    // `lcount.x` times, so with n == 0 it adds nothing and the frame is
    // byte-identical to M3i's (D168).
    u32 n = 0;
    if (r.look.lit && r.scene) {
        u32 have = r.scene->nlight < 4u ? r.scene->nlight : 4u;
        u32 want = r.look.points < LOOK_MAX_POINT_LIGHTS ? r.look.points : LOOK_MAX_POINT_LIGHTS;
        n = have < want ? have : want;
    }
    for (u32 i = 0; i < 4u; i++) {
        for (u32 c = 0; c < 4u; c++) {
            u->lpos[i][c] = 0.0f;
            u->lcol[i][c] = 0.0f;
        }
    }
    for (u32 i = 0; i < n; i++) {
        const RLight& L = r.scene->lights[i];
        u->lpos[i][0] = L.pos[0];
        u->lpos[i][1] = L.pos[1];
        u->lpos[i][2] = L.pos[2];
        u->lpos[i][3] = L.radius;
        u->lcol[i][0] = L.rgb[0];
        u->lcol[i][1] = L.rgb[1];
        u->lcol[i][2] = L.rgb[2];
        u->lcol[i][3] = L.intensity;
    }
    for (u32 c = 0; c < 4u; c++) u->lcount[c] = 0.0f;
    u->lcount[0] = (float)n;
    // M3l D176: the fog, in FS_lit's `vec4 fogc; vec4 fogd;` tail. All eight
    // floats are zeroed first, so a profile without FOG (and every profile that
    // is not lit, and an unprofiled run) leaves fogc.w at 0 and FS_lit's fog
    // branch never runs — exactly M3k's frame. With fog on and the scene's
    // amount above 0, the colour and its amount go in fogc and the distances in
    // fogd; a scene whose amount is 0 keeps the zeros.
    for (u32 c = 0; c < 4u; c++) { u->fogc[c] = 0.0f; u->fogd[c] = 0.0f; }
    if (r.look.lit) {   // D289
        for (u32 i = 0; i < 32; i++) {
            for (u32 c = 0; c < 3; c++) u->pal_lin[i][c] = srgb_to_linear(r.pal[i][c]);
            u->pal_lin[i][3] = 1.0f;
        }
    }
    memset(&u->mood, 0, sizeof u->mood);
    if (r.look.lit && r.scene) u->mood = r.scene->mood;   // D318
    if (r.look.fog && r.look.lit && r.scene && r.scene->fog.amount > 0.0f) {
        u->fogc[0] = srgb_to_linear(r.scene->fog.rgb[0]);
        u->fogc[1] = srgb_to_linear(r.scene->fog.rgb[1]);
        u->fogc[2] = srgb_to_linear(r.scene->fog.rgb[2]);
        u->fogc[3] = r.scene->fog.amount;
        u->fogd[0] = r.scene->fog.d_near;
        u->fogd[1] = r.scene->fog.d_far;
        u->fogd[2] = 0.0f;
        u->fogd[3] = 0.0f;
    }
}

static void identity(float* m) {
    for (u32 i = 0; i < 16; i++) m[i] = 0.0f;
    m[0] = 1.0f;
    m[5] = 1.0f;
    m[10] = 1.0f;
    m[15] = 1.0f;
}

struct PushData { float model[16]; float tint[4]; float params[4]; };

static void draw_outline(RendCtx& r, const RDraw& d);

static void draw_one(RendCtx& r, const RDraw& d, bool zpass = false) {
    // M3o D190: PIPE_TEXT = 9 needs the 4-bit mask; the old 7 mask would alias
    // it to PIPE_NOCULL and draw the glyphs through FS_flat.
    u8 pipe = (u8)(d.pipe & 15u);
    if (pipe == PIPE_OUTLINE) { draw_outline(r, d); return; }
    // M3i D162: under an L4 (lit) profile the flat and no-cull draws light per
    // pixel through their lit twin (PIPE_LIT_FLAT / PIPE_LIT_NOCULL); every other
    // draw binds exactly what it binds today. A scene's RDraw::pipe never holds
    // PIPE_LIT_*, so this only ever remaps PIPE_FLAT/PIPE_NOCULL onto FS_lit's
    // pipelines; TEX, DITHER and UI keep their base ones.
    u8 bind = pipe;
    if (r.look.lit) {
        if (pipe == PIPE_FLAT) bind = (u8)PIPE_LIT_FLAT;
        else if (pipe == PIPE_NOCULL) bind = (u8)PIPE_LIT_NOCULL;
    }
    // M3k D173: under a TRANSP ALPHA profile (and not the debug alpha-off plant)
    // a PIPE_DITHER draw binds PIPE_ALPHA and sets params.w (§ D172's blend flag),
    // so FS_dither keeps the tint's alpha and the pipeline blends it instead of
    // ordered-dithering it. Everything else binds exactly what it binds today.
    bool alpha_draw = pipe == PIPE_DITHER && r.look.alpha && !r.plant_alpha_off;
    if (alpha_draw) bind = zpass ? (u8)PIPE_ALPHA_Z : (u8)PIPE_ALPHA;
    VkPipeline p = r.pip[bind];
    if (!p) return;
    if (p != r.cur_pipe) {
        r.api.CmdBindPipeline(r.cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
        r.cur_pipe = p;
    }
    PushData pc;
    memset(&pc, 0, sizeof pc);
    identity(pc.model);
    pc.tint[0] = 1.0f;
    pc.tint[1] = 1.0f;
    pc.tint[2] = 1.0f;
    // M3k D173 (debug): --plant-alpha replaces a PIPE_DITHER draw's alpha with
    // the override value on either path (alpha blend or the alpha-off discard);
    // otherwise each draw keeps its own alpha, exactly as today.
    pc.tint[3] = (pipe == PIPE_DITHER && r.plant_alpha >= 0.0f) ? r.plant_alpha
                                                               : (d.alpha > 0.0f ? d.alpha : 1.0f);
    pc.params[0] = d.w;
    pc.params[1] = r.plant_key_off ? 1.0f : 0.0f;   // M3i D163: key-off plant only, else 0.0
    pc.params[2] = (pipe == PIPE_UI || pipe == PIPE_TEXT) ? 1.0f : 0.0f;
    pc.params[3] = alpha_draw ? 1.0f : 0.0f;        // M3k D172/D173: FS_dither's blend flag (pc.params.w)
    r.api.CmdPushConstants(r.cb, r.playout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                           0, (u32)sizeof pc, &pc);
    r.api.CmdDrawIndexed(r.cb, d.count, 1, d.first, 0, 0);
}

// D343: before draw i of the scene: when the next one is its outline, the picture so far around the
// middle, where the figure is, goes to binding 3. Copying needs the render pass closed for a moment.
static void take_behind(RendCtx& r, const RScene* s, u32 i) {
    if (i + 1 >= s->ndraw || (u8)(s->draws[i + 1].pipe & 15u) != PIPE_OUTLINE || !r.rp_on) return;
    r.api.CmdEndRenderPass(r.cb);                              // leaves the picture as a source for copies
    rv_barrier(r, r.cb, r.behind, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
               VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, VK_ACCESS_TRANSFER_WRITE_BIT);
    VkImageCopy c;
    memset(&c, 0, sizeof c);
    c.srcSubresource.aspectMask = c.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    c.srcSubresource.layerCount = c.dstSubresource.layerCount = 1;
    c.srcOffset.x = c.dstOffset.x = (i32)(r.look.w * 3u / 8u);
    c.srcOffset.y = c.dstOffset.y = (i32)(r.look.h / 4u);
    c.extent.width = r.look.w / 4u;
    c.extent.height = r.look.h * 3u / 8u;
    c.extent.depth = 1;
    r.api.CmdCopyImage(r.cb, r.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, r.behind, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
    rv_barrier(r, r.cb, r.behind, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
               VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT);
    VkRenderPassBeginInfo rb;
    memset(&rb, 0, sizeof rb);
    rb.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rb.renderPass = r.rp_on;
    rb.framebuffer = r.fb;
    rb.renderArea.extent.width = r.look.w;
    rb.renderArea.extent.height = r.look.h;
    r.api.CmdBeginRenderPass(r.cb, &rb, VK_SUBPASS_CONTENTS_INLINE);
}

// D342: the outline of a figure where something stands before it, in a shade of that. First its own
// shape goes far back into the depth buffer, unseen, wherever it is behind something; then its
// eight neighbours a pixel of 320x256 away are drawn where they too are behind something, so
// only the edge is left. FS_behind takes its colour from what stands there. After the figure's own draw: neither half touches what is seen of it.
static void draw_outline(RendCtx& r, const RDraw& d) {
    if (!r.pip[PIPE_HIDDEN] || !r.pip[PIPE_OUTLINE]) return;
    PushData pc;
    memset(&pc, 0, sizeof pc);
    pc.params[0] = d.w;
    for (u32 i = 0; i < 9; i++) {
        if (i < 2) {
            r.cur_pipe = r.pip[i ? PIPE_OUTLINE : PIPE_HIDDEN];
            r.api.CmdBindPipeline(r.cb, VK_PIPELINE_BIND_POINT_GRAPHICS, r.cur_pipe);
        }
        static const signed char at[9][2] = { {0, 0}, {-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1} };
        // Along (1, 1, 0.8944) only the depth changes (rv_build_vp): the shape goes back, its
        // neighbours come a little nearer, so the ground at the feet is not before them.
        const float right = 0.0437f * (float)at[i][0], up = 0.078f * (float)at[i][1], near_ = i ? 0.18f : -0.8f;
        identity(pc.model);
        pc.model[12] = right + near_;
        pc.model[13] = -right + near_;
        pc.model[14] = up + 0.8944272f * near_;
        r.api.CmdPushConstants(r.cb, r.playout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, (u32)sizeof pc, &pc);
        r.api.CmdDrawIndexed(r.cb, d.count, 1, d.first, 0, 0);
    }
}

void r_begin(RendCtx& r, const RenderState* st, u32 frame_index) {
    (void)st;
    r.frame = frame_index;
    r.skip_frame = false;
    r.uploaded = false;
    r.cur_pipe = 0;
    r.ui_ndraw = 0;    // M3o D190: no appended UI frame until r_append_ui
    update_ubo(r);
    // M3r D207, M4g D260: binding 1 samples the splash image only in the frames that
    // draw it, and the scene's 8x8 checker in all others. Changed here, before the
    // set is bound; the last frame is finished (r_present waits for it).
    bool want = r.splash_want && r.splash_view;
    if (want != r.splash_bound) {
        rv_splash_binding(r, want ? r.splash_view : r.tex_view);
        r.splash_bound = want;
    }

    if (r.windowed) {
        // M4g D255: a display that changed size without telling the swapchain
        // (Wayland never does) gets a swapchain of the right size.
        u32 aw = r.area_w, ah = r.area_h;
        if (r.plat) pl_wsi_extent(*r.plat, &aw, &ah);
        if (aw != r.area_w || ah != r.area_h) r_recreate_swapchain(r);
        u32 idx = 0;
        VkResult res = r.api.AcquireNextImageKHR(r.dev, r.sc, 100000000ull, r.sem_acquire, 0, &idx);
        VkClass c = vk_classify(res);
        if (c == VKC_RECREATE_SWAPCHAIN || c == VKC_RECREATE_SURFACE) {
            r_recreate_swapchain(r);
            r.skip_frame = true;
            return;
        }
        if (c == VKC_RETRY) { r.skip_frame = true; return; }
        if (c != VKC_NORMAL) { rv_chk(r, "vkAcquireNextImageKHR", res); r.skip_frame = true; return; }
        if (idx >= r.sc_n) { r.skip_frame = true; return; }
        r.image_index = idx;
    }

    rv_chk(r, "vkResetCommandBuffer", r.api.ResetCommandBuffer(r.cb, 0));
    VkCommandBufferBeginInfo bi;
    memset(&bi, 0, sizeof bi);
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    rv_chk(r, "vkBeginCommandBuffer", r.api.BeginCommandBuffer(r.cb, &bi));

    VkClearValue clear[2];
    memset(clear, 0, sizeof clear);
    clear[0].color.float32[0] = 0.0f;
    clear[0].color.float32[1] = 0.0f;
    clear[0].color.float32[2] = 0.0f;
    clear[0].color.float32[3] = 1.0f;
    if (r.look.lit && r.scene && r.scene->mood.at[3] > 0.0f) {   // D318: a dark blue night around the Heart
        clear[0].color.float32[0] = 0.012f;
        clear[0].color.float32[1] = 0.018f;
        clear[0].color.float32[2] = 0.036f;
    }
    clear[1].depthStencil.depth = 1.0f;
    clear[1].depthStencil.stencil = 0;
    VkRenderPassBeginInfo rb;
    memset(&rb, 0, sizeof rb);
    rb.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rb.renderPass = r.rp;
    rb.framebuffer = r.fb;
    rb.renderArea.extent.width = r.look.w;      // M3g D151: the internal size
    rb.renderArea.extent.height = r.look.h;
    rb.clearValueCount = 2;
    rb.pClearValues = clear;
    r.api.CmdBeginRenderPass(r.cb, &rb, VK_SUBPASS_CONTENTS_INLINE);

    r.api.CmdBindDescriptorSets(r.cb, VK_PIPELINE_BIND_POINT_GRAPHICS, r.playout, 0, 1, &r.dset, 0, 0);
    VkDeviceSize off = 0;
    r.api.CmdBindVertexBuffers(r.cb, 0, 1, &r.vbuf, &off);
    r.api.CmdBindIndexBuffer(r.cb, r.ibuf, 0, VK_INDEX_TYPE_UINT16);
}

void r_draw(RendCtx& r, const DrawList& dl, size_t n) {
    (void)n;
    if (r.skip_frame || !r.scene) return;
    const RScene* s = r.scene;
    if (!r.uploaded) {
        if (s->nv > r.vcap || s->ni > r.icap) {
            rv_die("src/render/render_frame.cpp", __LINE__, "scene exceeds the vertex or index buffer");
        }
        // D158 (debug-only): the copy carries the plant's palette shift. Without it
        // the copy is byte-identical to the memcpy it always was; with it, byte 24
        // of each vertex (the palette index) moves by the shift, in the buffer
        // only — the scene's own vertices are never touched.
        if (s->nv) memcpy(r.vmap, s->verts, (size_t)s->nv * 36u);
        if (s->ni) memcpy(r.imap, s->idx, (size_t)s->ni * 2u);
        if (s->nv && r.pal_shift) {
            u8* bytes = (u8*)r.vmap;
            for (u32 i = 0; i < s->nv; i++) {
                u32 b = i * 36u + 24u;
                bytes[b] = (u8)(bytes[b] + r.pal_shift);
            }
        }
        r.uploaded = true;
    }
    (void)dl;
    if (r.look.alpha && !r.plant_alpha_off) {
        // M3k D173: with a real alpha blend every PIPE_DITHER draw is drawn
        // after all the other non-UI draws, in scene order, so the blend lands
        // on the fully drawn frame behind it (a see-through object). Two passes
        // over the same scene, each preserving scene order; the alpha-off plant
        // and every non-alpha profile keep the single loop below (M3j's path).
        // Review fix: the see-through draws go twice, first depth-only through
        // PIPE_ALPHA_Z, then blended through PIPE_ALPHA, so only each pixel's
        // nearest see-through surface blends (one layer of transparency).
        for (u32 i = 0; i < s->ndraw; i++) {
            u8 pp = (u8)(s->draws[i].pipe & 15u);
            if (pp == PIPE_UI || pp == PIPE_TEXT || pp == PIPE_DITHER) continue;
            take_behind(r, s, i);
            draw_one(r, s->draws[i]);
        }
        for (u32 i = 0; i < s->ndraw; i++) {
            if ((u8)(s->draws[i].pipe & 15u) != PIPE_DITHER) continue;
            draw_one(r, s->draws[i], true);
        }
        for (u32 i = 0; i < s->ndraw; i++) {
            if ((u8)(s->draws[i].pipe & 15u) != PIPE_DITHER) continue;
            draw_one(r, s->draws[i]);
        }
        return;
    }
    for (u32 i = 0; i < s->ndraw; i++) {
        u8 pp = (u8)(s->draws[i].pipe & 15u);
        if (pp == PIPE_UI || pp == PIPE_TEXT) continue;   // both are r_overlay's
        take_behind(r, s, i);
        draw_one(r, s->draws[i]);
    }
}

// M3o D190 / M4l D277: append any number of UI quads after the scene geometry,
// rects first. The scene's buffer region is uploaded by r_draw; this writes the
// quads straight into the mapped buffers at s->nv / s->ni and records the two
// draws (rects through PIPE_UI, then glyphs through PIPE_TEXT) for r_overlay.
// The logical 320x256 grid (menu.h) maps to clip space directly: NDC x =
// 2*x/320 - 1, y = 2*y/256 - 1, with y down. That is exactly
// source(x*w/320, y*h/256) through the viewport, so pixel aspect and
// resolution cancel out and the menu lands square on every shipped level.
bool r_append_quads(RendCtx& r, const UiQuad* q, u32 nrect, u32 nquad) {
    if (r.skip_frame || !r.uploaded || !r.scene || !r.vmap || !r.imap) return false;
    if (r.ui_ndraw != 0) return false;             // one frame per r_overlay pass
    const RScene* s = r.scene;
    if (nquad > r.vcap / 4u || nrect > nquad || nquad == 0) return false;
    const u32 nglyph = nquad - nrect;
    const u32 addv = nquad * 4u;
    const u32 addi = nquad * 6u;
    if ((u64)s->nv + (u64)addv > (u64)r.vcap ||
        (u64)s->ni + (u64)addi > (u64)r.icap ||
        (u64)s->nv + (u64)addv > 65535ull) {
        return false;
    }
    const u32 v0 = s->nv;
    const u32 i0 = s->ni;
    // Validate every quad before touching the mapped buffers, so a refused
    // frame leaves no partial geometry behind.
    for (u32 k = 0; k < nquad; k++) {
        const UiQuad& qd = q[k];
        if (!(qd.x1 > qd.x0) || !(qd.y1 > qd.y0)) return false;
    }
    for (u32 k = 0; k < nquad; k++) {
        const UiQuad& qd = q[k];
        float nx0 = 2.0f * qd.x0 / (float)UI_W - 1.0f;
        float nx1 = 2.0f * qd.x1 / (float)UI_W - 1.0f;
        float ny0 = 2.0f * qd.y0 / (float)UI_H - 1.0f;
        float ny1 = 2.0f * qd.y1 / (float)UI_H - 1.0f;
        float ux[4] = { nx0, nx1, nx1, nx0 };
        float uy[4] = { ny0, ny0, ny1, ny1 };
        float uu[4] = { qd.u0, qd.u1, qd.u1, qd.u0 };
        float uv[4] = { qd.v0, qd.v0, qd.v1, qd.v1 };
        for (u32 c = 0; c < 4u; c++) {
            RVert& w = r.vmap[v0 + k * 4u + c];
            w.p[0] = ux[c]; w.p[1] = uy[c]; w.p[2] = 0.0f;
            w.q[0] = ux[c]; w.q[1] = uy[c]; w.q[2] = 0.0f;
            w.c[0] = qd.pal; w.c[1] = (u8)(255u - qd.pad[c / 2u]); w.c[2] = 0; w.c[3] = 0;
            w.uv[0] = uu[c]; w.uv[1] = uv[c];
        }
        u16* ix = r.imap + i0 + k * 6u;
        u16 b = (u16)(v0 + k * 4u);
        ix[0] = b; ix[1] = (u16)(b + 1u); ix[2] = (u16)(b + 2u);
        ix[3] = b; ix[4] = (u16)(b + 2u); ix[5] = (u16)(b + 3u);
    }
    if (nrect) {
        RDraw& d = r.ui_draws[r.ui_ndraw++];
        memset(&d, 0, sizeof d);
        d.first = i0;
        d.count = nrect * 6u;
        d.pipe = (u8)PIPE_UI;
        d.alpha = 1.0f;
    }
    if (nglyph) {
        RDraw& d = r.ui_draws[r.ui_ndraw++];
        memset(&d, 0, sizeof d);
        d.first = i0 + nrect * 6u;
        d.count = nglyph * 6u;
        d.pipe = (u8)PIPE_TEXT;
        d.alpha = 1.0f;
    }
    return true;
}

// M3o D190: append one UI frame after the scene geometry. M4l D277: the quads
// go through r_append_quads; a frame over UI_QUAD_MAX is refused, the rest as
// before.
bool r_append_ui(RendCtx& r, const UiFrame& f) {
    if (f.nquad > UI_QUAD_MAX) return false;
    return r_append_quads(r, f.quads, f.nrect, f.nquad);
}

// D340, D341: a page's own colours in entries 0..15, for this frame only: the next frame's update_ubo writes
// r.pal again.
void r_page_colours(RendCtx& r, const u8 (*rgb)[3]) {
    if (r.skip_frame || !r.umap) return;
    UboData* u = (UboData*)r.umap;
    for (u32 i = 0; i < 16u; i++) for (u32 k = 0; k < 3u; k++) u->pal[i][k] = (float)rgb[i][k] / 255.0f;
}

// M3r D207: draw the uploaded splash over the whole render target. It goes
// through PIPE_TEX (FS_tex, the nearest-filtered texture x vertex-colour path):
// no shader and no pipeline of its own, and FS_tex has no light or fog term,
// so the splash is unlit and fog-free whatever the look. FS_tex multiplies by the
// palette entry and the tint, so the quad takes palette entry 31 with shade 255
// and this writes that entry white into the UBO for the frame — the next
// frame's update_ubo rewrites every entry from r.pal, so no ordinary frame ever
// sees it. The quad covers NDC in full with uv 0..1, so a splash as large as
// the target lands texel centre on pixel centre and comes out pixel for pixel;
// a differently sized one scales with nearest filtering over the whole target.
void r_splash_draw(RendCtx& r) {
    if (r.skip_frame || !r.splash_bound) return;
    if (r.umap) {
        UboData* u = (UboData*)r.umap;
        for (u32 c = 0; c < 4u; c++) u->pal[31][c] = 1.0f;
    }
    if (!r.vmap || !r.imap) return;
    // The quad: clip space (pc.params.z = 1 takes the VS's clip path), NDC
    // corner order like m0_scene's quad_tex, y down the image the way the UI
    // grid is (NDC y = -1 is the image's first row).
    const float ux[4] = { -1.0f, 1.0f, 1.0f, -1.0f };
    const float uy[4] = { -1.0f, -1.0f, 1.0f, 1.0f };
    const float uu[4] = { 0.0f, 1.0f, 1.0f, 0.0f };
    const float uv[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
    for (u32 c = 0; c < 4u; c++) {
        RVert& w = r.vmap[r.vcap + c];   // M4g D260: past the scene and the UI
        w.p[0] = ux[c]; w.p[1] = uy[c]; w.p[2] = 0.0f;
        w.q[0] = ux[c]; w.q[1] = uy[c]; w.q[2] = 0.0f;
        w.c[0] = 31; w.c[1] = 255; w.c[2] = 0; w.c[3] = 0;
        w.uv[0] = uu[c]; w.uv[1] = uv[c];
    }
    // Winding: PIPE_TEX culls back faces (frontFace counter-clockwise, evaluated
    // in the framebuffer's y-down space after the viewport transform), so the
    // clip-space quad takes the reverse index order of the scene's world-space
    // quads to face the viewer.
    u16* ix = r.imap + r.icap;
    u16 b = (u16)r.vcap;
    ix[0] = b; ix[1] = (u16)(b + 2u); ix[2] = (u16)(b + 1u);
    ix[3] = b; ix[4] = (u16)(b + 3u); ix[5] = (u16)(b + 2u);
    VkPipeline p = r.pip[PIPE_TEX];
    if (!p) return;   // the base set is always built outside the probe
    if (p != r.cur_pipe) {
        r.api.CmdBindPipeline(r.cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
        r.cur_pipe = p;
    }
    PushData pc;
    memset(&pc, 0, sizeof pc);
    identity(pc.model);
    pc.tint[0] = 1.0f;
    pc.tint[1] = 1.0f;
    pc.tint[2] = 1.0f;
    pc.tint[3] = 1.0f;
    pc.params[2] = 1.0f;   // the clip-space path
    r.api.CmdPushConstants(r.cb, r.playout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                           0, (u32)sizeof pc, &pc);
    r.api.CmdDrawIndexed(r.cb, 6, 1, r.icap, 0, 0);
}

void r_overlay(RendCtx& r, const UIRects& u, size_t n) {
    (void)u;
    (void)n;
    if (r.skip_frame || !r.scene) return;
    const RScene* s = r.scene;
    // M3o D190: scene draws in their own order, then the appended UI frame
    // (rects first, glyphs after), all after the scene's depth-tested draws.
    for (u32 i = 0; i < s->ndraw; i++) {
        u8 pp = (u8)(s->draws[i].pipe & 15u);
        if (pp != PIPE_UI && pp != PIPE_TEXT) continue;
        draw_one(r, s->draws[i]);
    }
    for (u32 i = 0; i < r.ui_ndraw; i++) draw_one(r, r.ui_draws[i]);
}

static void blit_to_swapchain(RendCtx& r) {
    VkImageSubresourceRange range;
    memset(&range, 0, sizeof range);
    range.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    range.levelCount = 1;
    range.layerCount = 1;
    VkImage sc = r.sc_img[r.image_index];
    rv_barrier(r, r.cb, sc, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
               VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,   // D344: r_present's wait_stage,
               0, VK_ACCESS_TRANSFER_WRITE_BIT);                                 // so it waits for the acquire
    VkClearColorValue black;
    memset(&black, 0, sizeof black);
    black.float32[3] = 1.0f;
    r.api.CmdClearColorImage(r.cb, sc, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &black, 1, &range);
    rv_barrier(r, r.cb, sc, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
               VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,   // D344: the picture after the black
               VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);
    u32 w = r.sc_ext.width, h = r.sc_ext.height;
    /* The picture is centred in the platform's area, at the swapchain's top left:
     * on AROS the swapchain is larger than the area (D61). */
    if (r.plat) {
        u32 aw = w, ah = h;
        pl_wsi_extent(*r.plat, &aw, &ah);
        if (aw && aw < w) w = aw;
        if (ah && ah < h) h = ah;
    }
    /* M3g D151/D154: the destination rectangle comes from the look target, so
     * the pixel aspect and the upscale rule are the profile's. With the default
     * target this is the rectangle the renderer drew before this round: the
     * integer factor of the displayed 320x256, centred, nearest. */
    LookRect rect;
    rect.x = rect.y = rect.w = rect.h = 0;
    if (!look_blit_rect(r.look, w, h, &rect)) {
        rv_die("src/render/render_frame.cpp", __LINE__, "look target has no blit rectangle");
    }
    i32 dw = (i32)rect.w, dh = (i32)rect.h;
    i32 ox = (i32)rect.x, oy = (i32)rect.y;
    VkImageBlit blit;
    memset(&blit, 0, sizeof blit);
    blit.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    blit.srcSubresource.layerCount = 1;
    blit.srcOffsets[1].x = (i32)r.look.w;
    blit.srcOffsets[1].y = (i32)r.look.h;
    blit.srcOffsets[1].z = 1;
    blit.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    blit.dstSubresource.layerCount = 1;
    blit.dstOffsets[0].x = ox;
    blit.dstOffsets[0].y = oy;
    blit.dstOffsets[1].x = ox + dw;
    blit.dstOffsets[1].y = oy + dh;
    blit.dstOffsets[1].z = 1;
    VkFilter filt = r.look.linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    r.api.CmdBlitImage(r.cb, r.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                       sc, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, filt);
    rv_barrier(r, r.cb, sc, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
               VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
               VK_ACCESS_TRANSFER_WRITE_BIT, 0);
}

bool r_ui_point(RendCtx& r, i32 x, i32 y, float* ux, float* uy) {
    u32 w = r.area_w, h = r.area_h;      // r_present's own arithmetic
    if (r.sc_ext.width < w) w = r.sc_ext.width;
    if (r.sc_ext.height < h) h = r.sc_ext.height;
    LookRect rect;
    if (!look_blit_rect(r.look, w, h, &rect)) return false;
    i32 px = x - (i32)rect.x, py = y - (i32)rect.y;
    if (px < 0 || py < 0 || px >= (i32)rect.w || py >= (i32)rect.h) return false;
    *ux = (float)px * (float)UI_W / (float)rect.w;
    *uy = (float)py * (float)UI_H / (float)rect.h;
    return true;
}

void r_splash_want(RendCtx& r, bool want) { r.splash_want = want; }

VkResult r_present(RendCtx& r) {
    if (r.skip_frame) { r.skip_frame = false; return VK_SUCCESS; }

    r.api.CmdEndRenderPass(r.cb);
    if (r.readback) {   // D290: only a run that dumps frames reads r_pixels
        VkBufferImageCopy region;
        memset(&region, 0, sizeof region);
        region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        region.imageSubresource.layerCount = 1;
        region.imageExtent.width = r.look.w;       // M3g D151: the internal size
        region.imageExtent.height = r.look.h;
        region.imageExtent.depth = 1;
        r.api.CmdCopyImageToBuffer(r.cb, r.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, r.rbuf, 1, &region);
    }

    if (r.plant_bad_copy) {
        VkImageCopy bad;
        memset(&bad, 0, sizeof bad);
        bad.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        bad.srcSubresource.layerCount = 1;
        bad.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        bad.dstSubresource.layerCount = 1;
        bad.extent.width = 8;
        bad.extent.height = 8;
        bad.extent.depth = 1;
        r.api.CmdCopyImage(r.cb, r.img, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                           r.tex, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bad);
    }

    if (r.windowed) blit_to_swapchain(r);

    rv_chk(r, "vkEndCommandBuffer", r.api.EndCommandBuffer(r.cb));

    VkResult out = VK_SUCCESS;
    rv_wait_fence(r, r.fence);
    rv_chk(r, "vkResetFences", r.api.ResetFences(r.dev, 1, &r.fence));

    VkSubmitInfo si;
    memset(&si, 0, sizeof si);
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.commandBufferCount = 1;
    si.pCommandBuffers = &r.cb;
    VkSemaphore wait_sem = 0;
    VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    VkSemaphore sig_sem = 0;
    if (r.windowed) {
        wait_sem = r.sem_acquire;
        sig_sem = r.render_sem[r.image_index];
        si.waitSemaphoreCount = 1;
        si.pWaitSemaphores = &wait_sem;
        si.pWaitDstStageMask = &wait_stage;
        si.signalSemaphoreCount = 1;
        si.pSignalSemaphores = &sig_sem;
    }
    rv_chk(r, "vkQueueSubmit", r.api.QueueSubmit(r.queue, 1, &si, r.fence));
    rv_wait_fence(r, r.fence);

    if (r.readback && r.rmap) memcpy(r.pixels, r.rmap, (size_t)r.look.w * r.look.h * 4u);

    if (r.windowed) {
        if (r.plant_bad_present && !r.bad_sem) {
            VkSemaphoreCreateInfo smi;
            memset(&smi, 0, sizeof smi);
            smi.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
            rv_chk(r, "vkCreateSemaphore", r.api.CreateSemaphore(r.dev, &smi, 0, &r.bad_sem));
        }
        VkPresentInfoKHR pi;
        memset(&pi, 0, sizeof pi);
        pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        VkSemaphore wait = r.plant_bad_present ? r.bad_sem : r.render_sem[r.image_index];
        pi.waitSemaphoreCount = 1;
        pi.pWaitSemaphores = &wait;
        pi.swapchainCount = 1;
        pi.pSwapchains = &r.sc;
        pi.pImageIndices = &r.image_index;
        out = r.api.QueuePresentKHR(r.queue, &pi);
        VkClass c = vk_classify(out);
        if (c == VKC_RECREATE_SWAPCHAIN || c == VKC_RECREATE_SURFACE) {
            r_recreate_swapchain(r);
            return VK_SUCCESS;
        }
        if (c != VKC_NORMAL) rv_chk(r, "vkQueuePresentKHR", out);
    }
    return out;
}
