#pragma once
#include <cstddef>
#include "render_types.h"
#include "vk_ctx.h"
#include "plat_svc.h"
#include "rt_fmt.h"
#include "look.h"

using i8 = int8_t;
using i32 = int32_t;
using i64 = int64_t;

struct RVert { float p[3]; float q[3]; u8 c[4]; float uv[2]; };
struct RDraw { u32 first; u32 count; u32 key; u8 pipe; u8 pad[3]; float w; float alpha; };
// M3i D162: PIPE_LIT_FLAT/PIPE_LIT_NOCULL are the L4 lit twins of PIPE_FLAT and
// PIPE_NOCULL. They are internal indices only: a scene's RDraw::pipe never holds
// them; draw_one maps PIPE_FLAT/PIPE_NOCULL onto the lit twin when the look is
// lit, and everything else (TEX, DITHER, UI) keeps its own base pipeline.
// M3k D171: PIPE_ALPHA is the alpha-blend twin of PIPE_DITHER — FS_dither with
// blending on and depth writes off — built only for a TRANSP ALPHA profile. Like
// the lit twins a scene's RDraw::pipe never holds it; draw_one maps PIPE_DITHER
// onto it when the look blends (D173).
// M3k review fix: PIPE_ALPHA_Z is PIPE_ALPHA's depth pre-pass — the same
// FS_dither blend path with colour writes off and depth writes on. r_draw draws
// every see-through draw through it first, then through PIPE_ALPHA, whose
// LESS_OR_EQUAL test then passes only each pixel's nearest see-through surface.
// So a see-through object made of several boxes blends once per pixel, not once
// per overlapping face.
// M3o D190: PIPE_TEXT draws the UI bitmap font through FS_text.frag, which
// samples the font atlas at descriptor binding 2 and alpha-tests it, with the
// clip-space UI vertex path (pc.params.z = 1). 9 is outside the old 3-bit
// pipe mask, so every mask in the renderer is 15u now and the pipeline is
// built only when the font image exists (the tier probe keeps its 5).
enum { PIPE_FLAT = 0, PIPE_NOCULL = 1, PIPE_TEX = 2, PIPE_DITHER = 3, PIPE_UI = 4,
       PIPE_LIT_FLAT = 5, PIPE_LIT_NOCULL = 6, PIPE_ALPHA = 7,
       PIPE_ALPHA_Z = 8, PIPE_TEXT = 9,
       // D342: a figure's outline where something stands before it (draw_outline). A scene's
       // draw may hold PIPE_OUTLINE; PIPE_HIDDEN is its first half. Built with the font's.
       PIPE_HIDDEN = 10, PIPE_OUTLINE = 11 };

// M3j D166: one point light, in world units: a position (x, y, z), the radius
// the light fades to nothing at (FS_lit's windowed falloff, D168), a linear rgb
// and an intensity. Art bible v2a §2.1 gives L4 "1 key light + ≤ 4 point
// lights", so four of these fit inside the scene and the profile picks how many
// of them light a frame.
struct RLight { float pos[3]; float radius; float rgb[3]; float intensity; };

// M3l D176: the scene's one fog setting, carried the way RLight is (a table in
// m0_scene.cpp copied into the scene, read by update_ubo only when the profile
// asks for fog). `rgb` is the fog colour as an sRGB constant, `amount` how much
// of it a fully fogged pixel ends up as (0 = none), and `d_near`/`d_far` the
// distances toward the viewer at which the fog starts and reaches `amount`.
struct RFog { float rgb[3]; float amount; float d_near; float d_far; };

// D318: the SMP Heart's light. at = the room's origin and scale in the world, and 1 while it is on, 2 in the village (D319);
// portal = its middle (x, z in cells), the time in seconds and how many of `who` are used; who = the
// cells of Kitty and the clones, whose shadows fall on the floor; who[0][3] = the radius of the portal.
struct RMood { float at[4]; float portal[4]; float who[8][4]; };

struct RScene {
    RVert* verts;
    u16* idx;
    u32 capv;
    u32 capi;
    u32 nv;
    u32 ni;
    RDraw draws[64];
    u32 ndraw;
    // D166: the scene's fixed point lights (at most LOOK_MAX_POINT_LIGHTS), and
    // how many the scene actually carries. A scene with none leaves nlight 0
    // and update_ubo lights with nothing.
    RLight lights[4];
    u32 nlight;
    // D176: the scene's fog. A scene with amount 0 (or a profile without the FX
    // FOG bit) leaves the uniform's fog floats zero and FS_lit's fog branch
    // never runs.
    RFog fog;
    RMood mood;
    DrawList dl;
};

struct UboData {
    float vp[16];
    float pal[32][4];
    float params[4];
    // D167: the point lights, in the std140 shape FS_lit declares
    // (`vec4 lpos[4]; vec4 lcol[4]; vec4 lcount;`): the light's xyz and its
    // radius, its linear rgb and its intensity, and the count actually in use
    // in x. Only FS_lit reads these; every other shader declares the shorter
    // prefix of this block, which std140 allows.
    float lpos[4][4];
    float lcol[4][4];
    float lcount[4];
    // D176: the fog, in the std140 shape FS_lit declares (`vec4 fogc; vec4
    // fogd;`): the fog colour's rgb with the amount in w, and the near/far
    // distances in x/y. Only FS_lit reads them, like the light tail above.
    float fogc[4];
    float fogd[4];
    // D289: the palette in linear light, for FS_lit. fogc.rgb is linear too.
    float pal_lin[32][4];
    RMood mood;              // D318
};

// M3h D155: the uniform's layout is the GLSL block's std140 one (mat4 vp,
// 32 vec4 palette entries, vec4 params) and every shader reads it through the
// same offsets, so a wrong struct here is a compile error, not a silent shift.
// M3j D167: the point-light block joins it at the tail (lpos at 592, lcol at
// 656, lcount at 720, total 736). The three M3h asserts stay as they are.
// M3l D176: the fog joins it after that (fogc at 736, fogd at 752, total 768).
// D289: the linear palette joins it after that (pal_lin at 768), D318: and the mood (at 1280, total 1440).
static_assert(sizeof(UboData) == 1440, "UboData is not the std140 size of the Ubo block");
static_assert(offsetof(UboData, pal) == 64, "UboData::pal is not at std140 offset 64");
static_assert(offsetof(UboData, params) == 576, "UboData::params is not at std140 offset 576");
static_assert(offsetof(UboData, lpos) == 592, "UboData::lpos is not at std140 offset 592");
static_assert(offsetof(UboData, lcol) == 656, "UboData::lcol is not at std140 offset 656");
static_assert(offsetof(UboData, lcount) == 720, "UboData::lcount is not at std140 offset 720");
static_assert(offsetof(UboData, fogc) == 736, "UboData::fogc is not at std140 offset 736");
static_assert(offsetof(UboData, fogd) == 752, "UboData::fogd is not at std140 offset 752");
static_assert(offsetof(UboData, pal_lin) == 768, "UboData::pal_lin is not at std140 offset 768");
static_assert(offsetof(UboData, mood) == 1280, "UboData::mood is not at std140 offset 1280");

struct RendCtx {
    Alloc alloc;
    bool windowed;
    Plat* plat;
    VkApi api;
    VkInstance inst;
    VkDebugUtilsMessengerEXT dbg;
    bool dbg_on;
    u32 dbg_count;
    VkPhysicalDevice phys;
    VkDevice dev;
    VkQueue queue;
    u32 qfam;
    VkPhysicalDeviceProperties props;
    char driver_info[256];
    VkPhysicalDeviceMemoryProperties memprops;
    VkSurfaceKHR surf;
    u32 area_w, area_h;      // M4g D255: pl_wsi_extent when the swapchain was made

    VkSwapchainKHR sc;
    u32 sc_n;
    VkImage sc_img[8];
    VkFormat sc_fmt;
    VkExtent2D sc_ext;
    VkPresentModeKHR sc_mode;
    VkSemaphore render_sem[8];

    VkImage img;
    VkDeviceMemory img_mem;
    VkImageView img_view;
    VkImage depth;
    VkDeviceMemory depth_mem;
    VkImageView depth_view;
    VkRenderPass rp;
    // D343: rp again without its clears, to go on after take_behind; and the picture it took.
    VkRenderPass rp_on;
    VkImage behind;
    VkDeviceMemory behind_mem;
    VkImageView behind_view;
    VkFramebuffer fb;

    VkDescriptorSetLayout dsl;
    VkPipelineLayout playout;
    VkDescriptorPool dpool;
    VkDescriptorSet dset;
    VkSampler samp;
    VkImage tex;
    VkDeviceMemory tex_mem;
    VkImageView tex_view;
    // M3o D190: the 128x48 font atlas uploaded from font_atlas_build (D187);
    // font_view is 0 in the tier probe's scratch context, which has no atlas,
    // no binding 2 and no PIPE_TEXT pipeline.
    VkImage font;
    VkDeviceMemory font_mem;
    VkImageView font_view;
    // M3r D207: the boot splash image, created only by r_splash_upload (0
    // until then, so a run without --splash creates nothing and draws nothing
    // different). splash_w/h are the uploaded image's size. splash_bound says
    // descriptor binding 1 currently samples the splash image instead of the
    // 8x8 checker; r_splash_draw sets it and r_draw gives the checker back
    // before the first scene frame after the splash, so the scene samples
    // exactly what it did without --splash.
    VkImage splash_img;
    VkDeviceMemory splash_mem;
    VkImageView splash_view;
    u32 splash_w, splash_h;
    bool splash_bound;
    bool splash_want;       // M4g D260: r_begin makes splash_bound follow this

    VkShaderModule vs;
    // M3i D162: fs[0..3] are the five base textures (FS_flat, FS_tex, FS_dither,
    // FS_ui) that every level loads; fs[4] is FS_lit, loaded only for an L4
    // profile (look.lit). pip[0..4] are the five base pipelines that every level
    // builds; pip[5]/pip[6] are the L4 lit twins, built only when look.lit.
    // M3k D171: pip[7] is PIPE_ALPHA, the FS_dither blend twin, built only when
    // look.alpha; it stays 0 otherwise, so an L1-L3 frame never binds it.
    // pip[8] is PIPE_ALPHA_Z, its depth pre-pass, built with it.
    // M3o D190: fs[5] is FS_text, loaded with the font atlas; pip[9] is
    // PIPE_TEXT, built only when font_view exists. pip[9] stays 0 in the probe
    // and in a run without a font image.
    VkShaderModule fs[7];      // fs[6]: FS_behind, with the font's
    VkPipeline pip[12];

    VkBuffer vbuf, ibuf, ubuf, rbuf, sbuf;
    VkDeviceMemory vmem, imem, umem, rmem, smem;
    RVert* vmap;
    u16* imap;
    void* umap;
    u8* rmap;
    u8* smap;
    u32 vcap, icap;

    // M3g D151: the look target this context renders at — the baseline target of
    // the loaded profile (its internal size, pixel aspect and upscale filter),
    // or the default when no profile was given. Every internal image, the
    // render area, the viewport, the readback and the blit read it from here.
    RenderLook look;

    VkCommandPool cpool;
    VkCommandBuffer cb;
    VkSemaphore sem_acquire;
    VkFence fence;
    bool submitted;

    const RScene* scene;
    u32 frame;
    u32 image_index;
    bool skip_frame;
    bool uploaded;
    VkPipeline cur_pipe;
    // M3o D190: UI quads appended by r_append_ui after the scene geometry.
    // ui_ndraw is 0 on every frame that appended nothing (the default, and
    // every pre-M3o run), so r_overlay draws exactly what it did before;
    // otherwise ui_draws[0..ui_ndraw) holds the appended rect and glyph draws
    // in that order. Cleared at r_begin; the buffers are overwritten by the
    // scene copy each frame because r_present waits the fence.
    RDraw ui_draws[2];
    u32 ui_ndraw;
    float vp[16];
    // M3h D155: the art bible §3.2 palette uniform holds 32 entries (0..23 the
    // chapter, 24/25 Guru red/black, 26..30 clone stripes, 31 UI highlight).
    float pal[32][4];
    // M3g D151: the readback of the internal image. It holds the largest
    // baseline target art bible §2.1 asks for (640x512); a bigger one is
    // refused at init, never silently clamped.
    u8 pixels[1280 * 1024 * 4];
    float init_ms;
    float pipe_ms;
    bool readback;      // D290: copy every frame to pixels
    bool plant_bad_copy;
    bool plant_bad_present;
    u32 pal_shift;     // D158 (debug): add this to every vertex's palette byte
    bool plant_key_off; // D163 (debug): FS_lit drops the key term (ambient only)
    // M3k D173 (debug): the alpha-off plant draws every PIPE_DITHER draw back
    // through PIPE_DITHER in scene order (M3j's path) even though pip[7] exists;
    // plant_alpha overrides a PIPE_DITHER draw's alpha on either path, and is
    // < 0 when unset (ctx_alloc seeds it to -1.0). Both are set only by
    // r_set_alpha_off / r_set_alpha_override.
    bool plant_alpha_off;
    float plant_alpha;
    bool force_fifo;   // --force-fifo (debug): skip the IMMEDIATE upgrade
    VkSemaphore bad_sem;
};

void r_set_scene(RendCtx&, const RScene*);
// M3r D207 (internal): point descriptor binding 1 at `view` (the splash image
// or the 8x8 checker, r.tex_view). The two callers are r_splash_draw (bind the
// splash) and r_draw (give the checker back after the splash); defined in
// render_init.cpp next to write_descriptors.
void rv_splash_binding(RendCtx&, VkImageView);
// M3o D190: append a UI frame's rects and glyphs after the scene geometry in
// the mapped vertex/index buffers and remember their draws for r_overlay.
// Requires r_draw's upload for this frame; returns false (appending nothing)
// before that, without a scene, or if the frame would exceed the buffers.
struct UiFrame;
struct UiQuad;
bool r_append_ui(RendCtx&, const UiFrame&);
// M4l D277: the same for any number of quads, rects first. r_append_ui is this with a UiFrame.
bool r_append_quads(RendCtx&, const UiQuad* q, u32 nrect, u32 nquad);
// M4l D277: the era's colours for the flat rooms, from the next frame on: entries 16..23 are the
// first eight of p, 24..31 the System's own. Entries 0..15 stay.
void r_set_era(RendCtx&, const LookPalette& p);
void r_set_spv_dir(const char*);
void r_shutdown(RendCtx&);
void r_recreate_swapchain(RendCtx&);
const char* r_device_name(RendCtx&);
bool r_software(RendCtx&);           // D320: the processor draws (lavapipe)
const char* r_driver_info(RendCtx&);
u32 r_validation_count(RendCtx&);
const volatile u32* r_validation_counter(RendCtx&);
// D290: the last frame, only while r_set_readback is on (off after r_init).
const u8* r_pixels(RendCtx&);
void r_set_readback(RendCtx&, bool);
void r_set_plant_bad_copy(RendCtx&, bool);
void r_set_plant_bad_present(RendCtx&, bool);
// M3h D158 (debug): the palette-index shift applied to the vertex copy.
void r_set_pal_shift(RendCtx&, u32);
// M3i D163 (debug): the key-off plant — FS_lit multiplies its key term by
// (1 - pc.params.y), and draw_one sets pc.params.y = 1 only under this plant, so
// a non-plant frame passes 0.0 and draws exactly as it otherwise would.
void r_set_key_off(RendCtx&, bool);
// M3k D173 (debug): the alpha-blend plants. r_set_alpha_off makes renderer
// draw every PIPE_DITHER draw the M3j way (its own discard pipeline, scene
// order) even under a TRANSP ALPHA profile; r_set_alpha_override replaces a
// PIPE_DITHER draw's alpha with the given value on either path (0..1; the
// caller refuses anything outside it). Neither is reachable unless the profile
// blends and the build is debug.
void r_set_alpha_off(RendCtx&, bool);
void r_set_alpha_override(RendCtx&, float);
// M3h D157: the loaded palette, handed to init before the first image exists.
void r_set_palette(const LookPalette&);
void r_set_force_fifo(bool);
void r_get_vp(RendCtx&, float out[16]);
void r_set_plat(Plat&);
// M3g D151/D152: the renderer's look target (the baseline target of the
// profile the engine loaded, or the default). It is read by renderer init,
// exactly like r_set_force_fifo, so a profile changes every internal size
// before the first image is created.
void r_set_look(const RenderLook&);
// The target in force (the one passed to r_set_look, or the default), so the
// engine can log one startup line about it without knowing the default itself.
const RenderLook& r_look(void);
// M4k D273: change the look of a running renderer, between two frames. The window, the
// swapchain, the scene and the textures stay. False, and nothing changed, when the target
// is out of range; true at once when it is the look in force.
bool r_relook(RendCtx&, const RenderLook&);
Plat* r_plat(void);
void r_set_probe_candidate(const char*);
void r_set_probe_plant(bool);
void r_set_probe_no_demote(bool);
const char* r_probe_candidate(void);
const char* r_probe_reason(void);
const u8* r_probe_cand_bytes(void);
[[noreturn]] void rv_die(const char* file, u32 line, const char* msg);
void rv_wait_fence(RendCtx& r, VkFence fence);

#define RV_LOGF(...) do { char rv_line_[1024]; rt_fmt(rv_line_, sizeof rv_line_, __VA_ARGS__); \
    if (r_plat()) pl_log(*r_plat(), rv_line_); } while (0)
