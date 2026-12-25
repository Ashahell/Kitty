// roomiso.cpp — M4j (D268 to D270): the room in isometric 3D, as the GDD's
// fixed camera asks. Pure like roomview: it reads the World and fills the
// caller's vertex and index arrays; no platform call, no Vulkan, no
// allocation, no write to the World.
//
// The camera is fixed: it looks at world (8, 5), +x goes right and down on
// the screen, +y left and down, +z up, and one unit is 11.4 by 5.7 pixels.
// The renderer is not changed; the room is moved and scaled to fit
// (iso_place). The palette indices are the renderer's 32-entry uniform
// (menu.h), the same ones roomview uses.

#include "roomiso.h"
#include "flowfield.h"
#include <cstring>

namespace {

// The room being built: the World, the scene, and the "something did not
// fit" flag.
void mood_off(IsoScene* s) {
    std::memset(s->at, 0, sizeof s->at);
    std::memset(s->portal, 0, sizeof s->portal);
    std::memset(s->who, 0, sizeof s->who);
    std::memset(s->light, 0, sizeof s->light);
    s->nlight = 0;
}

struct IsoRoom {
    const World& w;
    IsoScene* s;
    bool full;
    bool deep;      // D317: more than the renderer's depth range holds; see put
    u32 nlamp;      // D319: the village's street lamps in the picture, in cells
    float lamp[24][2];
};

// One vertex from its two room points (in cells): p and q become the world
// points (ox + x * scale, oy + y * scale, z * scale); c = { pal, shade,
// 0, 0 }; uv 0.
void put(IsoRoom& r, const float p[3], const float q[3], u8 pal, u8 shade) {
    IsoScene* s = r.s;
    IsoVert& v = s->v[s->nv++];
    v.p[0] = s->ox + p[0] * s->scale;
    v.p[1] = s->oy + p[1] * s->scale;
    v.p[2] = p[2] * s->scale;
    v.q[0] = s->ox + q[0] * s->scale;
    v.q[1] = s->oy + q[1] * s->scale;
    v.q[2] = q[2] * s->scale;
    // The renderer keeps the points whose x + y + 2z is from -2 to 32, the middle at 15 (rv_build_vp).
    // A village is deeper. Moving a point along (1, 1, 0.8944) changes its depth and not its
    // place on the screen, so every point goes half the way to the middle; the order stays.
    if (r.deep) {
        for (u32 i = 0; i < 2; i++) {
            float* a = i ? v.q : v.p;
            float d = (15.0f - (a[0] + a[1] + 2.0f * a[2])) * (0.5f / 3.7888544f);
            a[0] += d;
            a[1] += d;
            a[2] += 0.8944272f * d;
        }
    }
    v.c[0] = pal;
    v.c[1] = shade;
    v.c[2] = 0;
    v.c[3] = 0;
    v.uv[0] = 0.0f;
    v.uv[1] = 0.0f;
    for (u32 i = 0; i < r.nlamp; i++) {      // how much of the lamps' light comes here
        float dx = p[0] - r.lamp[i][0], dy = p[1] - r.lamp[i][1], dz = p[2] - 0.95f, d = 1.0f - (dx * dx + dy * dy + dz * dz) / 7.0f;
        if (d > 0.0f) v.uv[0] += 0.85f * d * d;
    }
}

// One face: the four corners in cells become four vertices and six indices
// in the order 0, 2, 1, 0, 3, 2 — the camera's own order, so every triangle
// comes out facing it. False when the face did not fit (its vertices or its
// indices past capv or capi, or the vertices past 65535): it writes nothing
// and the room remembers it.
bool add_face(IsoRoom& r, const float c[4][3], u8 pal, u8 shade) {
    IsoScene* s = r.s;
    if (s->nv + 4 > s->capv || s->ni + 6 > s->capi || s->nv + 4 > 65535) {
        r.full = true;
        return false;
    }
    u32 b = s->nv;
    for (int i = 0; i < 4; i++) put(r, c[i], c[i], pal, shade);
    s->ix[s->ni++] = (u16)(b + 0);
    s->ix[s->ni++] = (u16)(b + 2);
    s->ix[s->ni++] = (u16)(b + 1);
    s->ix[s->ni++] = (u16)(b + 0);
    s->ix[s->ni++] = (u16)(b + 3);
    s->ix[s->ni++] = (u16)(b + 2);
    return true;
}

// The top of (x0, y0, x1, y1) at height z: corners (x0, y0) (x1, y0)
// (x1, y1) (x0, y1).
bool add_top(IsoRoom& r, float x0, float y0, float x1, float y1, float z,
             u8 pal, u8 shade) {
    const float c[4][3] = { { x0, y0, z }, { x1, y0, z }, { x1, y1, z }, { x0, y1, z } };
    return add_face(r, c, pal, shade);
}

// The box (x0, y0, x1, y1, z0, z1): only the three faces the camera sees —
// the top at z1 (shade 235), the +x side (shade 150) and the +y side
// (shade 195).
bool add_box(IsoRoom& r, float x0, float y0, float x1, float y1, float z0,
             float z1, u8 pal) {
    if (!add_top(r, x0, y0, x1, y1, z1, pal, 235)) return false;
    const float sx[4][3] = { { x1, y0, z0 }, { x1, y1, z0 }, { x1, y1, z1 }, { x1, y0, z1 } };
    if (!add_face(r, sx, pal, 150)) return false;
    const float sy[4][3] = { { x1, y1, z0 }, { x0, y1, z0 }, { x0, y1, z1 }, { x1, y1, z1 } };
    return add_face(r, sy, pal, 195);
}

// A box over the cell (x, y) without the sides that the neighbours hide (D291).
void add_cell(IsoRoom& r, u32 x, u32 y, float z0, float z1, u8 pal, bool top, bool right, bool left) {
    float x0 = (float)x, y0 = (float)y, x1 = x0 + 1.0f, y1 = y0 + 1.0f;
    if (top) add_top(r, x0, y0, x1, y1, z1, pal, 235);
    const float sx[4][3] = { { x1, y0, z0 }, { x1, y1, z0 }, { x1, y1, z1 }, { x1, y0, z1 } };
    if (right) add_face(r, sx, pal, 150);
    const float sy[4][3] = { { x1, y1, z0 }, { x0, y1, z0 }, { x0, y1, z1 }, { x1, y1, z1 } };
    if (left) add_face(r, sy, pal, 195);
}

// The block of n/8 centred on the room point (cx, cy): the box from
// cx - n/16 to cx + n/16, the same in y, from z0 to z1.
bool add_block(IsoRoom& r, float cx, float cy, u32 n, float z0, float z1, u8 pal) {
    float h = (float)n / 16.0f;
    return add_box(r, cx - h, cy - h, cx + h, cy + h, z0, z1, pal);
}

u8 gate_pal(u32 kind) {
    if (kind == G_SEMA) return 10;
    if (kind == G_MUTEX) return 9;
    if (kind == G_REQUESTER) return 11;
    return 8;   // G_FORKJOIN
}

// The four border rects (D270): top, bottom, left and right around the
// screen, in logical pixels.
const float k_rects[4][4] = {
    { 2.0f, 2.0f, 318.0f, 5.0f },
    { 2.0f, 251.0f, 318.0f, 254.0f },
    { 2.0f, 5.0f, 5.0f, 251.0f },
    { 315.0f, 5.0f, 318.0f, 251.0f },
};

// The wait lines (D269), only with WF_LOCKS: as draw_waits, between cell
// centres — a box along x at the waiter's y, then one along y at the
// holder's x, each 0.06 wider on every side, z 1.0 to 1.08; a box is left
// out when that distance is 0. Palette 13, all 14 when lock_deadlock.
void draw_waits(IsoRoom& r, const RoomGlide* gl) {
    const World& w = r.w;
    LockWait waits[MAX_CLONES];
    u32 n = lock_waits(w, waits, MAX_CLONES);
    if (n == 0) return;
    u8 pal = lock_deadlock(w) ? 14 : 13;
    for (u32 i = 0; i < n; i++) {
        u32 wc = waits[i].waiter - 2;                 // the waiter is a clone
        if (wc >= MAX_CLONES) continue;
        float wx = (float)w.clone[wc].cur_x + 0.5f;
        float wy = (float)w.clone[wc].cur_y + 0.5f;
        float hx, hy;
        u32 holder = waits[i].holder;                 // 1 = Kitty, 2 + c = clone c
        if (holder == 1) {
            glide_at(gl, 0, w.player.cell_x, w.player.cell_y, &hx, &hy);
            hx += 0.5f;
            hy += 0.5f;
        } else if (holder >= 2 && holder - 2 < MAX_CLONES) {
            u32 hc = holder - 2;
            glide_at(gl, 1 + hc, w.clone[hc].cur_x, w.clone[hc].cur_y, &hx, &hy);
            hx += 0.5f;
            hy += 0.5f;
        } else {
            continue;
        }
        if (wx != hx) {
            float x0 = (wx < hx ? wx : hx) - 0.06f;
            float x1 = (wx < hx ? hx : wx) + 0.06f;
            add_box(r, x0, wy - 0.06f, x1, wy + 0.06f, 1.0f, 1.08f, pal);
        }
        if (wy != hy) {
            float y0 = (wy < hy ? wy : hy) - 0.06f;
            float y1 = (wy < hy ? hy : wy) + 0.06f;
            add_box(r, hx - 0.06f, y0, hx + 0.06f, y1, 1.0f, 1.08f, pal);
        }
    }
}

// The floor and the walls of a room, and of the hub.
void add_ground(IsoRoom& r, u32 w_, u32 h_) {
    const World& w = r.w;
    // 1. floor: a top at z 0 on every open cell, row by row — shade 255
    // when x + y is odd, else 215.
    for (u32 y = 0; y < h_; y++) {
        for (u32 x = 0; x < w_; x++) {
            if (sim_wall_at(w, x, y)) continue;
            u8 shade = ((x + y) & 1u) ? 255 : 215;
            add_top(r, (float)x, (float)y, (float)x + 1.0f, (float)y + 1.0f, 0.0f, 0, shade);
        }
    }
    // 2. walls: a box over the whole cell, row by row — 1.0 in column 0 or
    // row 0, else 0.2 in the last column or row, else 0.4.
    for (u32 y = 0; y < h_; y++) {
        for (u32 x = 0; x < w_; x++) {
            if (!sim_wall_at(w, x, y)) continue;
            float hgt = 0.4f;
            if (x == 0 || y == 0) hgt = 1.0f;
            else if (x == w_ - 1 || y == h_ - 1) hgt = 0.2f;
            add_box(r, (float)x, (float)y, (float)x + 1.0f, (float)y + 1.0f, 0.0f, hgt, 1);
        }
    }
}

// One actor's draw — a clone or Kitty — at cell (cx, cy): the mesh when the
// skin holds one (every vertex of cat, p and q each moved by
// (cx + 0.5, cy + 0.5, -0.25) in cells before the scale; palette
// pal + pal_off, shade from the vertex; the mesh's own indices plus the
// base), else a block of 4/8 from 0 to 0.8. w is the mesh's key blend,
// (tick % 48) / 48.
void add_actor(IsoRoom& r, const AsMesh* cat, float cx, float cy, u8 pal, u32 tick) {
    IsoScene* s = r.s;
    u32 ib = s->ni;
    float w = (float)(tick % 48u) / 48.0f;
    float ax = cx + 0.5f;
    float ay = cy + 0.5f;
    if (cat) {
        if (s->nv + cat->nv <= s->capv && s->ni + cat->ni <= s->capi &&
            s->nv + cat->nv <= 65535) {
            u32 vb = s->nv;
            for (u32 i = 0; i < cat->nv; i++) {
                const AsVert& a = cat->v[i];
                const float p[3] = { ax + a.p[0], ay + a.p[1], -0.25f + a.p[2] };
                const float q[3] = { ax + a.q[0], ay + a.q[1], -0.25f + a.q[2] };
                put(r, p, q, (u8)(pal + a.pal_off), a.shade);
            }
            for (u32 i = 0; i < cat->ni; i++) s->ix[s->ni++] = (u16)(vb + cat->idx[i]);
        } else {
            r.full = true;
        }
    } else {
        add_block(r, ax, ay, 4, 0.0f, 0.8f, pal);
    }
    s->draw[s->ndraw].first = ib;
    s->draw[s->ndraw].count = s->ni - ib;
    s->draw[s->ndraw].w = w;
    s->ndraw++;
}

// --- M4r (D291): the artwork ---------------------------------------------------
// The same objects with shapes, in the era's colours: the foundry (eras 1 to 3) and the garden
// (era 4). Everything a player must tell apart keeps the plain room's colour.

// The era's entries. fa and fb are the shades of the two floor plates (look 4 lights by itself).
struct IsoEra { u8 seam, floor_a, floor_b, fa, fb, wall, cap, trim, detail, glow, roof_a, roof_b; };
constexpr IsoEra k_eras[4] = {
    { 18, 16, 16, 225, 190, 17, 17, 16, 19, 19, 16, 19 },
    { 17, 21, 21, 165, 140, 16, 18, 19, 20, 22, 19, 23 },
    { 19, 17, 17, 135, 115, 17, 18, 21, 22, 23, 21, 22 },
    { 17, 16, 17, 235, 235, 18, 18, 20, 19, 21, 20, 9 },
};
// D318: the SMP Heart, a stone hall: 16 floor, 17 brick, 18 pale edge, 19 grout, 20 wood, 21 block top,
// 22 portal, 23 crystal. FS_lit draws the stone on them.
constexpr IsoEra k_heart = { 19, 16, 16, 255, 255, 17, 18, 18, 20, 23, 0, 0 };

// A fixed number for a cell, so the small things look scattered and never move.
u32 scatter(u32 x, u32 y) { return (x * 7u + y * 13u + x * y * 5u) ^ ((x + 3u) * (y + 5u)); }

// A box whose top edge slopes in by `in` over its last z1 - z0. The far slopes show only when flat.
void add_slab(IsoRoom& r, float x0, float y0, float x1, float y1, float z0, float z1, float in, u8 pal) {
    float a0 = x0 + in, b0 = y0 + in, a1 = x1 - in, b1 = y1 - in;
    add_top(r, a0, b0, a1, b1, z1, pal, 235);
    const float sx[4][3] = { { x1, y0, z0 }, { x1, y1, z0 }, { a1, b1, z1 }, { a1, b0, z1 } };
    add_face(r, sx, pal, 175);
    const float sy[4][3] = { { x1, y1, z0 }, { x0, y1, z0 }, { a0, b1, z1 }, { a1, b1, z1 } };
    add_face(r, sy, pal, 215);
    if (in < 1.3f * (z1 - z0)) return;
    const float wx[4][3] = { { x0, y1, z0 }, { x0, y0, z0 }, { a0, b0, z1 }, { a0, b1, z1 } };
    add_face(r, wx, pal, 250);
    const float wy[4][3] = { { x0, y0, z0 }, { x1, y0, z0 }, { a1, b0, z1 }, { a0, b0, z1 } };
    add_face(r, wy, pal, 245);
}

// A box in the frame of something that runs along x (ax) or along y: u along it, d across it.
void run_box(IsoRoom& r, bool ax, float cx, float cy, float u0, float u1, float d0, float d1, float z0, float z1, u8 pal) {
    if (ax) add_box(r, cx + u0, cy + d0, cx + u1, cy + d1, z0, z1, pal);
    else add_box(r, cx + d0, cy + u0, cx + d1, cy + u1, z0, z1, pal);
}

// A roof with its ridge along the run, over u0 to u1 and d0 to d1, steep enough to hide its back.
void add_roof(IsoRoom& r, bool ax, float cx, float cy, float u0, float u1, float d0, float d1, float z0, float z1, u8 pal) {
    float m = (d0 + d1) / 2.0f;
    if (ax) {
        const float s[4][3] = { { cx + u1, cy + d1, z0 }, { cx + u0, cy + d1, z0 }, { cx + u0, cy + m, z1 }, { cx + u1, cy + m, z1 } };
        add_face(r, s, pal, 215);
        const float g[4][3] = { { cx + u1, cy + d0, z0 }, { cx + u1, cy + d1, z0 }, { cx + u1, cy + m, z1 }, { cx + u1, cy + m, z1 } };
        add_face(r, g, pal, 150);
    } else {
        const float s[4][3] = { { cx + d1, cy + u0, z0 }, { cx + d1, cy + u1, z0 }, { cx + m, cy + u1, z1 }, { cx + m, cy + u0, z1 } };
        add_face(r, s, pal, 175);
        const float g[4][3] = { { cx + d1, cy + u1, z0 }, { cx + d0, cy + u1, z0 }, { cx + m, cy + u1, z1 }, { cx + m, cy + u1, z1 } };
        add_face(r, g, pal, 195);
    }
}

// The floor, drawn last because the rest hides much of it: steel plates with a grate here and there, or grass with tufts and flowers.
void art_floor(IsoRoom& r, u32 w_, u32 h_, const IsoEra& e, bool garden) {
    for (u32 y = 0; y < h_; y++) {
        for (u32 x = 0; x < w_; x++) {
            if (sim_wall_at(r.w, x, y)) continue;
            float fx = (float)x, fy = (float)y;
            u32 k = scatter(x, y);
            bool odd = ((x + y) & 1u) != 0;
            u8 pal = odd ? e.floor_a : e.floor_b, shade = odd ? e.fa : e.fb;
            if (garden) {
                add_top(r, fx, fy, fx + 1.0f, fy + 1.0f, 0.02f, pal, shade);
                if (r.w.pad[0].kind == K_GOAL && r.w.pad[0].x == x && r.w.pad[0].y == y) continue;
                float ax = fx + 0.12f + 0.09f * (float)(k % 8u), ay = fy + 0.15f + 0.1f * (float)(k / 8u % 7u);
                if (k % 3u == 0) add_box(r, ax, ay, ax + 0.05f, ay + 0.05f, 0.02f, 0.13f, 19);
                if (k % 3u == 0) add_box(r, ax + 0.08f, ay + 0.03f, ax + 0.13f, ay + 0.08f, 0.02f, 0.1f, 19);
                if (k % 7u == 1) add_box(r, ax, ay, ax + 0.09f, ay + 0.09f, 0.06f, 0.12f, (k & 8u) ? 23 : 21);
            } else if (k % 9u == 0) {
                for (u32 i = 0; i < 4; i++)
                    add_top(r, fx + 0.06f, fy + 0.08f + 0.22f * (float)i, fx + 0.94f, fy + 0.2f + 0.22f * (float)i, 0.02f, pal, shade);
            } else {
                add_top(r, fx + 0.03f, fy + 0.03f, fx + 0.97f, fy + 0.97f, 0.02f, pal, shade);
            }
        }
    }
    add_top(r, 0.0f, 0.0f, (float)w_, (float)h_, 0.0f, e.seam, garden ? 235 : 255);
}

// What hangs on a far wall, on the side that faces the room; ax: the wall along x, at y 0.
void art_far_side(IsoRoom& r, bool ax, u32 x, u32 y, const IsoEra& e, bool garden) {
    float cx = ax ? (float)x : 1.0f, cy = ax ? 1.0f : (float)y;
    u32 u = ax ? x : y, k = scatter(x, y);
    if (garden) {
        run_box(r, ax, cx, cy, 0.0f, 1.0f, 0.0f, 0.06f, 0.0f, 0.16f, e.wall);
        float a = 0.15f + 0.1f * (float)(k % 6u);
        run_box(r, ax, cx, cy, a, a + 0.1f, 0.0f, 0.04f, 0.4f, 0.5f, (k & 1u) ? 23 : 21);
        run_box(r, ax, cx, cy, 0.8f - a / 2.0f, 0.88f - a / 2.0f, 0.0f, 0.04f, 0.28f, 0.36f, 23);
        return;
    }
    run_box(r, ax, cx, cy, 0.0f, 1.0f, 0.0f, 0.03f, 0.0f, 0.14f, e.trim);
    run_box(r, ax, cx, cy, 0.0f, 1.0f, 0.0f, 0.1f, 0.68f, 0.78f, e.detail);
    if (u % 2u == 0) run_box(r, ax, cx, cy, 0.42f, 0.56f, 0.0f, 0.13f, 0.65f, 0.81f, e.detail);
    if (u % 4u == 2) {
        for (u32 i = 0; i < 3; i++)
            run_box(r, ax, cx, cy, 0.2f, 0.8f, 0.0f, 0.02f, 0.22f + 0.13f * (float)i, 0.29f + 0.13f * (float)i, e.glow);
    } else {
        run_box(r, ax, cx, cy, 0.08f, 0.92f, 0.0f, 0.02f, 0.2f, 0.6f, e.wall);
    }
}

// One wall cell. The far walls are high, those inside low, the near ones lowest.
void art_wall(IsoRoom& r, u32 x, u32 y, u32 w_, u32 h_, const IsoEra& e, bool garden) {
    float fx = (float)x, fy = (float)y;
    u32 k = scatter(x, y);
    // The sides to the right and the left are hidden by a wall there that is as high.
    bool far = x == 0 || y == 0, near = !far && (x == w_ - 1 || y == h_ - 1);
    auto shows = [&](u32 nx, u32 ny) {
        if (nx >= w_ || ny >= h_ || !sim_wall_at(r.w, nx, ny)) return true;
        bool nfar = nx == 0 || ny == 0, nnear = !nfar && (nx == w_ - 1 || ny == h_ - 1);
        return far ? !nfar : near ? false : nnear;
    };
    bool right = shows(x + 1, y), left = shows(x, y + 1);
    if (far) {
        if (garden) {
            float top = 0.62f + 0.06f * (float)(k % 4u);
            add_cell(r, x, y, 0.0f, top, e.detail, false, right || (k & 3u), left || (k & 3u));
            add_slab(r, fx, fy, fx + 1.0f, fy + 1.0f, top, top + 0.22f, 0.2f, e.detail);
            if ((x + y) % 5u == 2) {   // a lamp
                add_box(r, fx + 0.45f, fy + 0.45f, fx + 0.55f, fy + 0.55f, top, 1.3f, e.trim);
                add_box(r, fx + 0.36f, fy + 0.36f, fx + 0.64f, fy + 0.64f, 1.3f, 1.55f, e.glow);
                add_slab(r, fx + 0.3f, fy + 0.3f, fx + 0.7f, fy + 0.7f, 1.55f, 1.68f, 0.18f, e.trim);
            }
        } else {
            add_cell(r, x, y, 0.0f, 0.92f, e.wall, false, right, left);
            add_cell(r, x, y, 0.92f, 1.0f, e.cap, true, right, left);
        }
        if (y == 0 && x > 0 && h_ > 1 && !sim_wall_at(r.w, x, 1)) art_far_side(r, true, x, y, e, garden);
        if (x == 0 && y > 0 && w_ > 1 && !sim_wall_at(r.w, 1, y)) art_far_side(r, false, x, y, e, garden);
        return;
    }
    if (near) {
        u8 pal = !garden && ((x + y) & 1u) ? e.detail : e.wall;
        add_cell(r, x, y, 0.0f, 0.12f, e.wall, false, right, left);
        add_slab(r, fx, fy, fx + 1.0f, fy + 1.0f, 0.12f, 0.18f, 0.12f, pal);
        return;
    }
    if (garden) {   // a stone planter with a bush
        add_cell(r, x, y, 0.0f, 0.2f, e.wall, true, right, left);
        add_box(r, fx + 0.08f, fy + 0.08f, fx + 0.92f, fy + 0.92f, 0.2f, 0.3f, e.detail);
        add_slab(r, fx + 0.08f, fy + 0.08f, fx + 0.92f, fy + 0.92f, 0.3f, 0.46f, 0.22f, (k & 1u) ? 17 : e.detail);
        float a = 0.32f + 0.08f * (float)(k % 4u);
        if (k % 3u != 0) add_box(r, fx + a, fy + 0.4f, fx + a + 0.1f, fy + 0.5f, 0.46f, 0.52f, (k & 2u) ? 23 : 21);
        return;
    }
    add_cell(r, x, y, 0.0f, 0.3f, e.wall, false, right, left);   // a machine
    add_slab(r, fx, fy, fx + 1.0f, fy + 1.0f, 0.3f, 0.4f, 0.14f, e.cap);
    if (k % 3u == 0) add_box(r, fx + 0.3f, fy + 0.3f, fx + 0.7f, fy + 0.7f, 0.4f, 0.46f, e.detail);
    if (k % 3u == 1) add_box(r, fx + 0.3f, fy + 0.3f, fx + 0.5f, fy + 0.5f, 0.4f, 0.62f, e.trim);
    if (y + 1 < h_ && !sim_wall_at(r.w, x, y + 1))
        add_box(r, fx + 0.2f, fy + 1.0f, fx + 0.8f, fy + 1.02f, 0.12f, 0.2f, k % 3u == 2 ? e.glow : e.seam);
}

void art_walls(IsoRoom& r, u32 w_, u32 h_, const IsoEra& e, bool garden) {
    for (u32 y = 0; y < h_; y++)
        for (u32 x = 0; x < w_; x++)
            if (sim_wall_at(r.w, x, y)) art_wall(r, x, y, w_, h_, e, garden);
}

// --- the SMP Heart (D318) -------------------------------------------------------------
constexpr float HALL_H = 1.45f, HALL_BLOCK = 0.46f, HALL_BASE = -0.45f;   // the walls, the blocks, the edge below
constexpr float SUN_X = -0.5f, SUN_Y = 0.55f;                              // towards the light, for each 1 up (FS_lit)

float hall_height(const World& w, i32 x, i32 y, u32 w_, u32 h_) {
    if (x < 0 || y < 0 || x >= (i32)w_ || y >= (i32)h_ || !sim_wall_at(w, (u32)x, (u32)y)) return 0.0f;
    return x == 0 || y == 0 ? HALL_H : x == (i32)w_ - 1 || y == (i32)h_ - 1 ? 0.16f : HALL_BLOCK;
}

// How light a point of the floor is, from 0 to 255: walls and shut gates between it and the light, and corners.
u8 hall_light(const World& w, float x, float y, u32 w_, u32 h_) {
    float dark = 0.0f;
    for (u32 i = 0; i < 12 && dark == 0.0f; i++) {
        float z = 0.06f + 0.12f * (float)i, px = x + SUN_X * z, py = y + SUN_Y * z;
        if (px < 0.0f || py < 0.0f) { dark = z < HALL_H ? 1.0f : 0.0f; break; }
        if (hall_height(w, (i32)px, (i32)py, w_, h_) > z) dark = 1.0f;
        for (u32 g = 0; g < MAX_GATES && z < 0.7f; g++)
            if (w.gate[g].pos != 0 && !gate_open(w, g) && (w.gate[g].pos & 0xFFFFu) == (u32)px && w.gate[g].pos >> 16 == (u32)py) dark = 1.0f;
    }
    u32 near = 0;                                  // walls that touch the point
    for (u32 i = 0; i < 4; i++)
        near += hall_height(w, (i32)(x + ((i & 1u) ? 0.05f : -0.05f) + 1.0f) - 1, (i32)(y + ((i & 2u) ? 0.05f : -0.05f) + 1.0f) - 1, w_, h_) > 0.2f;
    return (u8)(255.0f * (1.0f - 0.68f * dark) * (near ? 0.74f : 1.0f));
}

// The floor in small pieces, so the shadows have a shape.
void hall_floor(IsoRoom& r, u32 w_, u32 h_) {
    u32 open = 0;
    for (u32 y = 0; y < h_; y++)
        for (u32 x = 0; x < w_; x++) open += !sim_wall_at(r.w, x, y);
    const u32 n = open <= 45 ? 5 : open <= 90 ? 3 : open <= 160 ? 2 : 1;
    const float d = 1.0f / (float)n;
    for (u32 y = 0; y < h_; y++) {
        for (u32 x = 0; x < w_; x++) {
            if (sim_wall_at(r.w, x, y)) continue;
            for (u32 i = 0; i < n * n; i++) {
                float a = (float)x + d * (float)(i % n), b = (float)y + d * (float)(i / n);
                u32 at = r.s->nv;
                add_top(r, a, b, a + d, b + d, 0.02f, 16, 255);
                if (r.s->nv != at + 4) return;
                for (u32 k = 0; k < 4; k++) {      // each corner by where it is, a hair towards its own cell
                    IsoVert& v = r.s->v[at + k];
                    float cx = (v.p[0] - r.s->ox) / r.s->scale, cy = (v.p[1] - r.s->oy) / r.s->scale;
                    v.c[1] = hall_light(r.w, cx + (cx < a + 0.5f * d ? 0.01f : -0.01f), cy + (cy < b + 0.5f * d ? 0.01f : -0.01f), w_, h_);
                }
            }
        }
    }
}

void hall_light_at(IsoScene* s, float x, float y, float z, float red, float green, float blue, float power) {
    if (s->nlight >= 4) return;
    float* l = s->light[s->nlight++];
    l[0] = s->ox + x * s->scale; l[1] = s->oy + y * s->scale; l[2] = z * s->scale; l[3] = 5.5f * s->scale;
    l[4] = red; l[5] = green; l[6] = blue; l[7] = power * s->scale * s->scale;
}

// A box without the sides nobody sees.
void hall_box(IsoRoom& r, float x0, float y0, float x1, float y1, float z0, float z1, u8 pal, bool top, bool right, bool left) {
    if (top) add_top(r, x0, y0, x1, y1, z1, pal, 235);
    const float sx[4][3] = { { x1, y0, z0 }, { x1, y1, z0 }, { x1, y1, z1 }, { x1, y0, z1 } };
    if (right) add_face(r, sx, pal, 150);
    const float sy[4][3] = { { x1, y1, z0 }, { x0, y1, z0 }, { x0, y1, z1 }, { x1, y1, z1 } };
    if (left) add_face(r, sy, pal, 195);
}

void hall_wall(IsoRoom& r, u32 x, u32 y, u32 w_, u32 h_) {
    float fx = (float)x, fy = (float)y, top = hall_height(r.w, (i32)x, (i32)y, w_, h_);
    u32 k = scatter(x, y);
    // The walls around the hall are thinner than a cell and stand against it.
    float x0 = x == 0 ? 0.72f : fx, y0 = y == 0 ? 0.72f : fy, x1 = x == w_ - 1 ? fx + 0.28f : fx + 1.0f, y1 = y == h_ - 1 ? fy + 0.28f : fy + 1.0f;
    bool edge = x == 0 || y == 0 || x == w_ - 1 || y == h_ - 1;
    bool right = x == w_ - 1 || hall_height(r.w, (i32)x + 1, (i32)y, w_, h_) < top;
    bool left = y == h_ - 1 || hall_height(r.w, (i32)x, (i32)y + 1, w_, h_) < top;
    hall_box(r, x0, y0, x1, y1, edge ? HALL_BASE : 0.0f, top - 0.07f, 17, false, right, left);
    if (edge) hall_box(r, x0, y0, x1, y1, top - 0.07f, top, 18, true, right, left);
    else {                                                   // a block: dark on top, a pale edge where it ends
        hall_box(r, x0, y0, x1, y1, top - 0.07f, top + 0.012f, 18, false, right, left);
        add_top(r, x0, y0, x1, y1, top, 21, 235);
        if (right) add_top(r, x1 - 0.1f, y0, x1, y1, top + 0.012f, 18, 235);
        if (left) add_top(r, x0, y1 - 0.1f, x1, y1, top + 0.012f, 18, 235);
        if (hall_height(r.w, (i32)x - 1, (i32)y, w_, h_) == 0.0f) add_top(r, x0, y0, x0 + 0.1f, y1, top + 0.012f, 18, 235);
        if (hall_height(r.w, (i32)x, (i32)y - 1, w_, h_) == 0.0f) add_top(r, x0, y0, x1, y0 + 0.1f, top + 0.012f, 18, 235);
        // A crate, only where nobody can walk behind it.
        bool behind = true;                                  // all walls, up to two cells back
        for (u32 i = 1; i < 9; i++) {
            u32 bx = i % 3u, by = i / 3u;
            if (bx <= x && by <= y && !sim_wall_at(r.w, x - bx, y - by)) behind = false;
        }
        if (k % 5u == 0 && behind) {
            add_box(r, fx + 0.2f, fy + 0.2f, fx + 0.76f, fy + 0.76f, top, top + 0.5f, 20);
            if (k & 1u) add_box(r, fx + 0.3f, fy + 0.34f, fx + 0.66f, fy + 0.7f, top + 0.5f, top + 0.82f, 20);
        }
    }
    if (y == h_ - 1 && x > 0 && x < w_ - 1 && x % 4u == 2) {   // a crystal on a post
        add_box(r, fx + 0.38f, fy + 0.02f, fx + 0.62f, fy + 0.26f, top, top + 0.26f, 17);
        add_slab(r, fx + 0.41f, fy + 0.05f, fx + 0.59f, fy + 0.23f, top + 0.26f, top + 0.48f, 0.06f, 23);
    }
}

// The disc of a portal, facing the left on the screen: arms of two colours in it, or one colour, which FS_lit turns.
void portal_disc(IsoRoom& r, float cx, float y, float cz, float R, u8 a, u8 b, u8 rim, u32 turn = 0) {
    const float ring[16][2] = { { 1, 0 }, { 0.9239f, 0.3827f }, { 0.7071f, 0.7071f }, { 0.3827f, 0.9239f }, { 0, 1 }, { -0.3827f, 0.9239f }, { -0.7071f, 0.7071f },
                                { -0.9239f, 0.3827f }, { -1, 0 }, { -0.9239f, -0.3827f }, { -0.7071f, -0.7071f }, { -0.3827f, -0.9239f }, { 0, -1 },
                                { 0.3827f, -0.9239f }, { 0.7071f, -0.7071f }, { 0.9239f, -0.3827f } };
    const float at[3] = { 0.0f, 0.8f * R, R };
    for (u32 k = 0; k < (a == b && b == rim ? 1u : 2u); k++) {
        float in = at[k], out = a == b && b == rim ? R : at[k + 1];
        for (u32 i = 0; i < 16; i++) {
            const float *p = ring[i], *q = ring[(i + 1) & 15u];
            const float f[4][3] = { { cx + in * p[0], y, cz + in * p[1] }, { cx + in * q[0], y, cz + in * q[1] },
                                    { cx + out * q[0], y, cz + out * q[1] }, { cx + out * p[0], y, cz + out * p[1] } };
            add_face(r, f, k == 1 ? rim : ((i + turn) & 7u) < 3u ? b : a, 235);
        }
    }
}

// The exit: a portal in a stone frame at the back of its cell, and a step before it.
void hall_portal(IsoRoom& r, float x, float y) {
    add_box(r, x + 0.04f, y + 0.2f, x + 0.96f, y + 0.96f, 0.0f, 0.08f, 18);
    for (u32 i = 0; i < 4; i++) {
        float a = x + ((i & 1u) ? 0.82f : 0.08f), b = y + ((i & 2u) ? 0.82f : 0.26f);
        add_box(r, a, b, a + 0.1f, b + 0.1f, 0.08f, 0.1f, 23);
    }
    add_box(r, x - 0.14f, y, x + 0.0f, y + 0.2f, 0.0f, 1.24f, 18);
    add_box(r, x + 1.0f, y, x + 1.14f, y + 0.2f, 0.0f, 1.24f, 18);
    add_box(r, x - 0.18f, y - 0.0f, x + 1.18f, y + 0.24f, 1.24f, 1.4f, 18);
    add_box(r, x, y, x + 1.0f, y + 0.1f, 0.0f, 1.24f, 19);
    const float cx = x + 0.5f, cz = 0.68f;
    portal_disc(r, cx, y + 0.12f, cz, 0.46f, 22, 22, 22);
    r.s->who[0][3] = 0.46f;
    r.s->portal[0] = cx;
    r.s->portal[1] = cz;
    hall_light_at(r.s, cx, y + 0.75f, 0.75f, 0.16f, 0.48f, 1.0f, 2.0f);
}

void hall_who(IsoScene* s, float x, float y) {
    u32 n = (u32)s->portal[3];
    if (n >= 8) return;
    s->who[n][0] = x + 0.5f;
    s->who[n][1] = y + 0.5f;
    s->portal[3] = (float)(n + 1);
}

void hall(IsoRoom& r, u32 w_, u32 h_, u32 tick) {
    IsoScene* s = r.s;
    s->at[0] = s->ox; s->at[1] = s->oy; s->at[2] = s->scale; s->at[3] = 1.0f;
    s->portal[2] = (float)(tick % 18000u) / 50.0f;
    if (r.w.pad[0].kind == K_GOAL) hall_portal(r, (float)r.w.pad[0].x, (float)r.w.pad[0].y);
    for (u32 y = 0; y < h_; y++)
        for (u32 x = 0; x < w_; x++)
            if (sim_wall_at(r.w, x, y)) hall_wall(r, x, y, w_, h_);
    for (u32 x = 2; x + 1 < w_; x += 4)
        if (sim_wall_at(r.w, x, h_ - 1)) hall_light_at(s, (float)x + 0.5f, (float)h_ - 0.9f, 0.6f, 0.45f, 0.8f, 1.0f, 0.3f);
}

// The goal: a white plate with a green ring and a stud at each corner.
void art_goal(IsoRoom& r, float cx, float cy) {
    add_block(r, cx, cy, 7, 0.0f, 0.06f, 13);
    add_block(r, cx, cy, 5, 0.06f, 0.09f, 6);
    add_block(r, cx, cy, 2, 0.09f, 0.12f, 13);
    for (u32 i = 0; i < 4; i++)
        add_block(r, cx + ((i & 1u) ? 0.38f : -0.38f), cy + ((i & 2u) ? 0.38f : -0.38f), 1, 0.0f, 0.26f, 6);
}

// A gate: two posts and a leaf between the walls beside it; the leaf sinks when it opens, and
// the lamps turn from red to green.
void art_gate(IsoRoom& r, u32 gx, u32 gy, u32 kind, bool open, u8 post) {
    bool ax = gx > 0 && sim_wall_at(r.w, gx - 1, gy) && sim_wall_at(r.w, gx + 1, gy);
    float x = (float)gx, y = (float)gy, top = open ? 0.05f : 0.7f;
    u8 pal = gate_pal(kind);
    for (u32 i = 0; i < 2; i++) {
        float u = i ? 0.86f : 0.0f;
        run_box(r, ax, x, y, u, u + 0.14f, 0.26f, 0.74f, 0.0f, 0.82f, post);
        run_box(r, ax, x, y, u + 0.01f, u + 0.13f, 0.4f, 0.6f, 0.82f, 0.92f, open ? 6 : 14);
    }
    if (kind == G_FORKJOIN) {   // two halves that meet
        run_box(r, ax, x, y, 0.14f, 0.48f, 0.34f, 0.66f, 0.0f, top, pal);
        run_box(r, ax, x, y, 0.52f, 0.86f, 0.34f, 0.66f, 0.0f, top, pal);
    } else {
        run_box(r, ax, x, y, 0.14f, 0.86f, 0.34f, 0.66f, 0.0f, top, pal);
    }
    if (open) return;
    if (kind == G_MUTEX) {              // a padlock
        run_box(r, ax, x, y, 0.36f, 0.64f, 0.66f, 0.7f, 0.2f, 0.42f, 7);
        run_box(r, ax, x, y, 0.42f, 0.58f, 0.66f, 0.68f, 0.42f, 0.54f, 12);
    } else if (kind == G_REQUESTER) {   // a window with its title bar
        run_box(r, ax, x, y, 0.22f, 0.78f, 0.66f, 0.68f, 0.18f, 0.48f, 13);
        run_box(r, ax, x, y, 0.22f, 0.78f, 0.66f, 0.69f, 0.48f, 0.58f, 8);
    } else if (kind == G_SEMA) {        // the stripes of a signal arm
        run_box(r, ax, x, y, 0.22f, 0.36f, 0.66f, 0.68f, 0.3f, 0.5f, 13);
        run_box(r, ax, x, y, 0.5f, 0.64f, 0.66f, 0.68f, 0.3f, 0.5f, 13);
    } else {                            // one bar on each half
        run_box(r, ax, x, y, 0.2f, 0.42f, 0.66f, 0.68f, 0.32f, 0.42f, 13);
        run_box(r, ax, x, y, 0.58f, 0.8f, 0.66f, 0.68f, 0.32f, 0.42f, 13);
    }
}

void art_pedestal(IsoRoom& r, float cx, float cy, u8 inner) {
    add_block(r, cx, cy, 8, 0.0f, 0.06f, 9);
    add_slab(r, cx - 0.5f, cy - 0.5f, cx + 0.5f, cy + 0.5f, 0.06f, 0.12f, 0.1f, 9);
    add_block(r, cx, cy, 6, 0.12f, 0.16f, inner);
}

// D297: a lock's number in the last room, as dice show it: n gold cubes in a row, on the
// front of its pedestal and over its door.
void art_number(IsoRoom& r, float cx, float cy, float z, float half, u32 n) {
    for (u32 i = 0; i < n; i++) {
        float x = cx + ((float)i - (float)(n - 1) / 2.0f) * half * 3.0f;
        add_box(r, x - half, cy - half, x + half, cy + half, z, z + 2.0f * half, 7);
    }
}

// D300: the keyboard node: a light case with three rows of dark keys, orange while it holds
// the world still.
void art_keys(IsoRoom& r, float cx, float cy, bool frozen) {
    add_box(r, cx - 0.44f, cy - 0.32f, cx + 0.44f, cy + 0.32f, 0.0f, 0.05f, 13);
    for (u32 row = 0; row < 3; row++) {
        for (u32 i = 0; i < (row == 2 ? 1u : 5u); i++) {
            float w = row == 2 ? 0.24f : 0.06f, x = row == 2 ? cx : cx + ((float)i - 2.0f) * 0.16f;
            float y = cy + ((float)row - 1.0f) * 0.19f;
            add_box(r, x - w, y - 0.07f, x + w, y + 0.07f, 0.05f, 0.07f, frozen ? 7 : 0);
        }
    }
}

// D293, D294: the plates to step on. An exit pad shows who has a place, as a pedestal shows who
// has the lock; a Fork Pad has two halves.
void art_plate(IsoRoom& r, float cx, float cy, bool fork, u8 inner) {
    add_block(r, cx, cy, 7, 0.0f, 0.05f, fork ? 8 : 10);
    if (!fork) { add_block(r, cx, cy, 5, 0.05f, 0.07f, inner); return; }
    add_box(r, cx - 0.3f, cy - 0.2f, cx - 0.04f, cy + 0.2f, 0.05f, 0.07f, 13);
    add_box(r, cx + 0.04f, cy - 0.2f, cx + 0.3f, cy + 0.2f, 0.05f, 0.07f, 13);
}

// A requester: a screen on a foot; a flat plate once it is answered.
void art_requester(IsoRoom& r, float cx, float cy, bool resolved) {
    if (resolved) { add_block(r, cx, cy, 4, 0.0f, 0.05f, 3); return; }
    add_block(r, cx, cy, 4, 0.0f, 0.08f, 11);
    add_block(r, cx, cy, 2, 0.08f, 0.24f, 12);
    add_box(r, cx - 0.32f, cy - 0.16f, cx + 0.32f, cy + 0.16f, 0.24f, 0.7f, 11);
    add_box(r, cx - 0.26f, cy + 0.16f, cx + 0.26f, cy + 0.18f, 0.3f, 0.54f, 13);
    add_box(r, cx - 0.26f, cy + 0.16f, cx + 0.26f, cy + 0.19f, 0.54f, 0.64f, 8);
}

// D335: Level Seven: a black cube with red spikes that floats, its eyes wide while it hunts; above it
// a light for each wall that must still hit it.
void art_boss(IsoRoom& r, float cx, float cy, const Entity& b, u32 tick) {
    bool rests = b.phase || b.dir;
    u32 t = tick % 32u;
    float z = rests ? 0.03f : 0.12f + 0.006f * (float)(t < 16u ? t : 32u - t);
    add_box(r, cx - 0.36f, cy - 0.36f, cx + 0.36f, cy + 0.36f, z, z + 0.62f, 12);
    for (u32 i = 0; i < 4; i++) {
        float sx = cx + (i & 1u ? 0.3f : -0.3f), sy = cy + (i & 2u ? 0.3f : -0.3f);
        add_box(r, sx - 0.1f, sy - 0.1f, sx + 0.1f, sy + 0.1f, z + 0.62f, z + 0.84f, 24);
    }
    add_box(r, cx - 0.44f, cy - 0.44f, cx + 0.44f, cy + 0.44f, z + 0.1f, z + 0.18f, 24);
    float eye = rests ? 0.03f : 0.16f;
    u8 pal = rests ? 24 : 28;
    for (u32 i = 0; i < 2; i++) {
        float o = i ? 0.17f : -0.17f;
        add_box(r, cx + o - 0.09f, cy + 0.36f, cx + o + 0.09f, cy + 0.39f, z + 0.34f, z + 0.34f + eye, pal);
        add_box(r, cx + 0.36f, cy + o - 0.09f, cx + 0.39f, cy + o + 0.09f, z + 0.34f, z + 0.34f + eye, pal);
    }
    for (u32 i = b.state; i < BOSS_HITS; i++) {
        float mx = cx + ((float)i - 1.0f) * 0.3f;
        add_box(r, mx - 0.09f, cy - 0.09f, mx + 0.09f, cy + 0.09f, 1.25f, 1.43f, 28);
    }
}

// A patrol is a red robot on treads, a block a crate with bands.
void art_entity(IsoRoom& r, float cx, float cy, bool patrol) {
    if (patrol) {
        add_block(r, cx, cy, 6, 0.02f, 0.14f, 12);
        add_block(r, cx, cy, 5, 0.14f, 0.42f, 14);
        add_slab(r, cx - 0.31f, cy - 0.31f, cx + 0.31f, cy + 0.31f, 0.42f, 0.54f, 0.12f, 14);
        add_box(r, cx - 0.18f, cy + 0.31f, cx + 0.18f, cy + 0.33f, 0.26f, 0.36f, 7);
        add_box(r, cx + 0.31f, cy - 0.18f, cx + 0.33f, cy + 0.18f, 0.26f, 0.36f, 7);
        add_block(r, cx, cy, 1, 0.54f, 0.72f, 12);
    } else {
        add_block(r, cx, cy, 6, 0.0f, 0.56f, 2);
        add_block(r, cx, cy, 4, 0.56f, 0.6f, 3);
        add_box(r, cx - 0.375f, cy + 0.375f, cx + 0.375f, cy + 0.39f, 0.22f, 0.34f, 3);
        add_box(r, cx + 0.375f, cy - 0.375f, cx + 0.39f, cy + 0.375f, 0.22f, 0.34f, 3);
    }
}

float cat_wave(float u);

// --- the village (D317) -----------------------------------------------------------
// The view follows Kathy at this many units a cell; the sea goes on past the map's edge.
constexpr float VILLAGE_SCALE = 1.35f, SEA_Z = -0.24f;
// The era's blue, for the water and Frederick's cardigan, its wood, its grass and its leaves.
constexpr u8 k_blue[4] = { 16, 19, 21, 29 }, k_wood[4] = { 19, 23, 22, 20 };
constexpr u8 k_grass[4] = { 6, 6, 6, 16 }, k_grass_shade[4] = { 120, 120, 100, 235 };

// The village's last style (D319): the Heart's stone, brick and wood. FS_lit draws them; data/pal/town.kpal.
constexpr IsoEra k_town = { 17, 31, 31, 255, 255, 17, 18, 20, 20, 23, 21, 20 };

struct Village {
    IsoRoom& r; const HubDef& hd; const IsoEra& e; u32 era;
    float kx, ky;                     // Kathy, in cells, at the middle of hers
};

// What stands on the cell shows on the screen: something flat there, or something large and high.
bool in_view(const Village& v, float x, float y, bool flat = false) {
    float a = (x - y) - (v.kx - v.ky), b = (x + y) - (v.kx + v.ky);
    return flat ? a > -11.5f && a < 11.5f && b > -16.5f && b < 19.5f : a > -13.5f && a < 13.5f && b > -20.0f && b < 24.0f;
}

char map_at(const HubDef& hd, i32 x, i32 y) {
    return x < 0 || y < 0 || (u32)x >= hd.map_w || (u32)y >= hd.map_h ? '~' : hd.map[y][x];
}

float unit(float f) { return f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f; }

// How much of its height a thing on x0, y0, x1, y1 keeps: it sinks as far as it would hide her.
// `eaves` is its height at its edges and `ridge` in the middle. On the screen a height of 1 covers
// what is 1 / 0.4472 further back, counted in x + y (rv_build_vp).
float stands(const Village& v, float x0, float y0, float x1, float y1, float eaves, float ridge) {
    float c = v.kx - v.ky, lo = x0 - y1, hi = x1 - y0;              // her column, and its columns
    float out = c < lo ? lo - c : c > hi ? c - hi : 0.0f;
    c = c < lo ? lo : c > hi ? hi : c;
    float far_ = 2.0f * (y0 + c > x0 ? y0 + c : x0) - c, near_ = 2.0f * (y1 + c < x1 ? y1 + c : x1) - c, her = v.kx + v.ky;
    if (her >= near_) return 1.0f;                                  // she is before it
    float a = eaves - (far_ - her) * 0.4472136f, b = ridge - ((far_ + near_) / 2.0f - her) * 0.4472136f;
    return 1.0f - 0.86f * unit((a > b ? a : b) / 0.7f) * unit(1.0f - out / 0.5f);
}

float house_height(u32 k) { return 0.85f + 0.22f * (float)(k % 3u); }      // to the eaves

// A house on w_ by h_ cells, its door to the left on the screen; k chooses its looks, f its height.
void art_house(IsoRoom& r, float x, float y, float w_, float h_, u32 k, float f, const IsoEra& e) {
    float h = house_height(k) * f, top = h + 0.7f * f;
    u8 wall = (k & 1u) ? e.cap : e.wall, roof = (k % 3u) ? e.roof_a : e.roof_b;
    float x0 = x + 0.12f, y0 = y + 0.12f, x1 = x + w_ - 0.12f, y1 = y + h_ - 0.2f;
    u8 lit = &e == &k_town ? 23 : 7;
    bool ax = ((k >> 1) & 1u) == 0;                                      // the ridge along x or along y
    add_box(r, x0 - 0.05f, y0 - 0.05f, x1 + 0.05f, y1 + 0.05f, 0.0f, 0.08f, e.trim);
    const float right[4][3] = { { x1, y0, 0.0f }, { x1, y1, 0.0f }, { x1, y1, h }, { x1, y0, h } };
    add_face(r, right, wall, 150);
    const float left[4][3] = { { x1, y1, 0.0f }, { x0, y1, 0.0f }, { x0, y1, h }, { x1, y1, h } };
    add_face(r, left, wall, 195);
    add_top(r, x0 - 0.08f, y0 - 0.08f, x1, y1, h, roof, 140);           // the roof's far side, over its ridge
    if (ax) add_roof(r, true, 0.0f, 0.0f, x0 - 0.08f, x1 + 0.08f, y0 - 0.08f, y1 + 0.1f, h, top, roof);
    else add_roof(r, false, 0.0f, 0.0f, y0 - 0.08f, y1 + 0.08f, x0 - 0.08f, x1 + 0.1f, h, top, roof);
    add_box(r, x0 + 0.25f, y0 + 0.25f, x0 + 0.47f, y0 + 0.47f, h, top + 0.16f * f, 3);
    float m = (x0 + x1) / 2.0f, n = (y0 + y1) / 2.0f;
    add_box(r, m - 0.16f, y1, m + 0.16f, y1 + 0.03f, 0.0f, 0.52f * f, e.trim);
    add_box(r, m - 0.22f, y1, m + 0.22f, y1 + 0.16f, 0.0f, 0.07f, 2);   // the step
    for (u32 i = 0; i < 2; i++) {
        float a = i ? m + 0.32f : m - 0.6f, b = i ? n + 0.14f : n - 0.42f;
        add_box(r, a, y1, a + 0.28f, y1 + 0.02f, 0.32f * f, 0.6f * f, lit);
        add_box(r, a - 0.04f, y1, a + 0.32f, y1 + 0.06f, 0.25f * f, 0.32f * f, e.trim);
        add_box(r, x1, b, x1 + 0.02f, b + 0.28f, 0.32f * f, 0.6f * f, lit);
        add_box(r, x1, b - 0.04f, x1 + 0.06f, b + 0.32f, 0.25f * f, 0.32f * f, e.trim);
    }
}

void art_tree(IsoRoom& r, float x, float y, u32 k, float f, u32 era) {
    static const u8 leaf[4] = { 6, 6, 6, 19 };
    float s = 0.86f + 0.09f * (float)(k % 4u), cx = x + 0.5f, cy = y + 0.5f;
    add_block(r, cx, cy, 2, 0.0f, 0.35f * f, k_wood[era - 1]);
    if (k & 1u) {                      // round, or a fir
        float w = 0.42f * s;
        add_slab(r, cx - w, cy - w, cx + w, cy + w, 0.3f * f, 0.95f * s * f, 0.08f, leaf[era - 1]);
        add_slab(r, cx - 0.7f * w, cy - 0.7f * w, cx + 0.7f * w, cy + 0.7f * w, 0.95f * s * f, 1.3f * s * f, 0.12f, leaf[era - 1]);
    } else {
        for (u32 i = 0; i < 3; i++) {
            float w = (0.46f - 0.12f * (float)i) * s, z = (0.28f + 0.4f * (float)i) * s * f;
            add_slab(r, cx - w, cy - w, cx + w, cy + w, z, z + 0.46f * s * f, 0.7f * w, leaf[era - 1]);
        }
    }
}

void art_lamp(IsoRoom& r, float x, float y, const IsoEra& e) {
    add_block(r, x + 0.5f, y + 0.5f, 3, 0.0f, 0.1f, e.cap);
    add_block(r, x + 0.5f, y + 0.5f, 1, 0.1f, 0.85f, e.trim);
    add_block(r, x + 0.5f, y + 0.5f, 3, 0.85f, 1.03f, &e == &k_town ? 23 : 7);
    add_slab(r, x + 0.28f, y + 0.28f, x + 0.72f, y + 0.72f, 1.03f, 1.14f, 0.16f, e.trim);
}

// The floppy laid in the square, around the Heart.
void art_mosaic(IsoRoom& r, float cx, float cy, const IsoEra& e, bool garden) {     // garden: the last style
    add_top(r, cx - 1.5f, cy - 1.5f, cx + 1.5f, cy + 1.5f, 0.03f, garden ? 27 : e.trim, 225);
    add_top(r, cx - 0.8f, cy - 1.5f, cx + 0.8f, cy - 0.5f, 0.04f, 2, 225);
    add_top(r, cx + 0.2f, cy - 1.35f, cx + 0.55f, cy - 0.65f, 0.05f, 12, 235);
    add_top(r, cx - 1.1f, cy + 0.1f, cx + 1.1f, cy + 1.5f, 0.04f, 13, 235);
    for (u32 i = 0; i < 3; i++)
        add_top(r, cx - 0.9f, cy + 0.4f + 0.3f * (float)i, cx + 0.9f, cy + 0.48f + 0.3f * (float)i, 0.05f, garden ? 3 : e.detail, 235);
}

// How high the village stands on a cell, for its shadows.
float town_height(const Village& v, i32 x, i32 y) {
    char c = map_at(v.hd, x, y);
    for (u32 i = 0; i < v.hd.place_count; i++)
        if ((i32)v.hd.place[i].x == x && (i32)v.hd.place[i].y == y) return i == 2 ? 0.8f : 1.4f;
    return c >= 'a' && c <= 'z' ? house_height((u32)(c - 'a') * 5u + 1u) + 0.3f : c == 'T' ? 0.95f : c == 'H' ? 0.4f : 0.0f;
}

u8 town_light(const Village& v, float x, float y) {
    float dark = 0.0f;
    for (u32 i = 0; i < 8 && dark == 0.0f; i++) {
        float z = 0.08f + 0.2f * (float)i;
        i32 cx = (i32)(x + SUN_X * z + 1.0f) - 1, cy = (i32)(y + SUN_Y * z + 1.0f) - 1;
        if (town_height(v, cx, cy) > z) dark = 1.0f;
    }
    return (u8)(255.0f * (1.0f - 0.6f * dark));
}

// D319: the ground of a cell, light and in the shadow of what stands around it.
void town_ground(const Village& v, float fx, float fy, float z, u8 pal) {
    u8 at[3][3];
    bool same = true;
    for (u32 i = 0; i < 9; i++) {
        at[i / 3u][i % 3u] = town_light(v, fx + 0.02f + 0.48f * (float)(i % 3u), fy + 0.02f + 0.48f * (float)(i / 3u));
        same = same && at[i / 3u][i % 3u] == at[0][0];
    }
    if (same) { add_top(v.r, fx, fy, fx + 1.0f, fy + 1.0f, z, pal, at[0][0]); return; }
    for (u32 i = 0; i < 4; i++) {
        u32 ix = i & 1u, iy = i >> 1, n = v.r.s->nv;
        float a = fx + 0.5f * (float)ix, b = fy + 0.5f * (float)iy;
        const float c[4][3] = { { a, b, z }, { a + 0.5f, b, z }, { a + 0.5f, b + 0.5f, z }, { a, b + 0.5f, z } };
        if (!add_face(v.r, c, pal, 255)) return;
        const u8 l[4] = { at[iy][ix], at[iy][ix + 1], at[iy + 1][ix + 1], at[iy + 1][ix] };
        for (u32 k = 0; k < 4; k++) v.r.s->v[n + k].c[1] = l[k];
    }
}

// One cell of the map.
void art_village_cell(const Village& v, i32 x, i32 y, u32 tick) {
    IsoRoom& r = v.r;
    const IsoEra& e = v.e;
    const char c = map_at(v.hd, x, y);
    float fx = (float)x, fy = (float)y;
    u32 k = scatter((u32)x, (u32)y), g = v.era - 1;
    const bool flat = c == '~' || c == '.' || c == '-' || c == ':' || c == ',' || c == '*';
    if (flat && !in_view(v, fx + 0.5f, fy + 0.5f, true)) return;
    if (c == '~') {
        if (k % 5u) return;
        float d = 0.12f * cat_wave((float)((tick + k * 37u) % 200u) / 100.0f);
        add_top(r, fx + 0.2f + d, fy + 0.45f, fx + 0.75f + d, fy + 0.51f, SEA_Z + 0.02f, 13, 200);
        return;
    }
    bool odd = ((x + y) & 1) != 0;
    if (c == '=') {                    // boards over the water, with a rail where they end
        for (u32 i = 0; i < 4; i++) add_top(r, fx + 0.25f * (float)i, fy, fx + 0.25f * (float)i + 0.22f, fy + 1.0f, 0.05f, k_wood[g], 225);
        for (u32 i = 0; i < 2; i++) {
            if (map_at(v.hd, x, i ? y + 1 : y - 1) != '~') continue;
            float b = i ? fy + 0.92f : fy;
            add_box(r, fx, b, fx + 1.0f, b + 0.08f, 0.32f, 0.4f, k_wood[g]);
            add_box(r, fx + 0.42f, b, fx + 0.52f, b + 0.08f, SEA_Z, 0.46f, e.trim);
        }
        return;
    }
    // The bank, where the water begins.
    if (map_at(v.hd, x + 1, y) == '~' || map_at(v.hd, x + 1, y) == '=') {
        const float s[4][3] = { { fx + 1.0f, fy, SEA_Z }, { fx + 1.0f, fy + 1.0f, SEA_Z }, { fx + 1.0f, fy + 1.0f, 0.02f }, { fx + 1.0f, fy, 0.02f } };
        add_face(r, s, e.wall, 130);
    }
    if (map_at(v.hd, x, y + 1) == '~') {
        const float s[4][3] = { { fx + 1.0f, fy + 1.0f, SEA_Z }, { fx, fy + 1.0f, SEA_Z }, { fx, fy + 1.0f, 0.02f }, { fx + 1.0f, fy + 1.0f, 0.02f } };
        add_face(r, s, e.wall, 165);
    }
    if (g == 3 && (flat || c == 'F' || c == 'L' || c == 'T' || c == 'H' || (c >= 'a' && c <= 'z'))) {
        bool quay = c == ':' || c == 'F' || (c == 'L' && map_at(v.hd, x, y + 1) == '~');
        town_ground(v, fx, fy, 0.02f, c == '.' || c == '-' ? 2 : quay ? 31 : 16);
    }
    if (c == '.' || c == '-') {        // a street: cobbles
        if (g == 3) return;
        add_top(r, fx, fy, fx + 1.0f, fy + 1.0f, 0.0f, 2, 150);
        for (u32 i = 0; i < 2; i++) {
            float a = fx + 0.5f * (float)((i + odd) & 1u), b = fy + 0.5f * (float)i;
            add_top(r, a, b, a + 0.5f, b + 0.5f, 0.01f, 2, (u8)(172 + 12 * ((k + i) % 3u)));
        }
        return;
    }
    if (c == ':' || c == 'F' || (c == 'L' && (u32)y + 1 < v.hd.map_h && map_at(v.hd, x, y + 1) == '~')) {
        if (g != 3) {
            add_top(r, fx, fy, fx + 1.0f, fy + 1.0f, 0.0f, e.seam, 255);
            add_top(r, fx + 0.03f, fy + 0.03f, fx + 0.97f, fy + 0.97f, 0.02f, odd ? e.floor_a : e.floor_b, odd ? e.fa : e.fb);
        }
        if (c == 'L') art_lamp(r, fx, fy, e);
        return;
    }
    if (g != 3) add_top(r, fx, fy, fx + 1.0f, fy + 1.0f, 0.02f, k_grass[g], (u8)(k_grass_shade[g] + (odd ? 0 : 12)));
    if (c == 'T') art_tree(r, fx, fy, k, stands(v, fx + 0.1f, fy + 0.1f, fx + 0.9f, fy + 0.9f, 1.0f, 1.2f), v.era);
    else if (c == 'L') art_lamp(r, fx, fy, e);
    else if (c == 'H') {
        add_slab(r, fx + 0.08f, fy + 0.08f, fx + 0.92f, fy + 0.92f, 0.0f, 0.42f, 0.08f, g == 3 ? 19 : k_grass[g]);
    } else if (c == '*') {
        static const u8 bloom[4] = { 7, 13, 11, 14 };
        for (u32 i = 0; i < 5; i++) {
            float a = fx + 0.15f + 0.17f * (float)((i * 3u + k) % 5u), b = fy + 0.12f + 0.17f * (float)i;
            add_block(r, a, b, 1, 0.02f, 0.16f, k_grass[g]);
            add_block(r, a, b, 2, 0.16f, 0.24f, bloom[(i + k) % 4u]);
        }
    } else if (c >= 'a' && c <= 'z' && map_at(v.hd, x - 1, y) != c && map_at(v.hd, x, y - 1) != c) {
        i32 w_ = 1, h_ = 1;
        while (map_at(v.hd, x + w_, y) == c) w_++;
        while (map_at(v.hd, x, y + h_) == c) h_++;
        u32 look = (u32)(c - 'a') * 5u + 1u;
        float h = house_height(look), f = stands(v, fx, fy, fx + (float)w_, fy + (float)h_, h, h + 0.7f);
        art_house(r, fx, fy, (float)w_, (float)h_, look, f, e);
    }
}

void art_village(const Village& v, u32 tick) {
    for (i32 y = 0; y < (i32)v.hd.map_h; y++)
        for (i32 x = 0; x < (i32)v.hd.map_w; x++)
            if (in_view(v, (float)x + 0.5f, (float)y + 0.5f)) art_village_cell(v, x, y, tick);
    if (v.hd.place_count > 4) art_mosaic(v.r, (float)v.hd.place[4].x + 0.5f, (float)v.hd.place[4].y + 1.0f, v.e, v.era == 4);
    add_top(v.r, v.kx - 26.0f, v.ky - 26.0f, v.kx + 26.0f, v.ky + 26.0f, SEA_Z, k_blue[v.era - 1], 190);
}

// The hub's five places with artwork: the plain ones' sizes and spots. A closed one is dark.
void art_building(IsoRoom& r, u32 kind, float x, float y, bool open, bool won, const IsoEra& e) {
    const bool town = &e == &k_town;
    u8 body = town ? (open ? 18 : 17) : open ? 4 : 3, trim = !open ? 12 : won ? 6 : town ? 20 : 13, lit = !open ? 12 : town ? 23 : 7, roof = open ? e.roof_a : 12;
    if (kind == 0) {          // Exec's clock tower
        add_box(r, x + 0.08f, y - 0.1f, x + 0.92f, y + 0.42f, 0.0f, 0.25f, open ? 2 : 12);
        add_box(r, x + 0.2f, y, x + 0.8f, y + 0.34f, 0.25f, 1.4f, body);
        add_box(r, x + 0.4f, y + 0.34f, x + 0.6f, y + 0.36f, 0.6f, 0.95f, lit);
        add_box(r, x + 0.12f, y - 0.06f, x + 0.88f, y + 0.4f, 1.4f, 2.05f, body);
        add_box(r, x + 0.24f, y + 0.4f, x + 0.76f, y + 0.42f, 1.48f, 1.98f, lit);
        add_box(r, x + 0.48f, y + 0.42f, x + 0.52f, y + 0.43f, 1.7f, 1.92f, 12);
        add_box(r, x + 0.48f, y + 0.42f, x + 0.66f, y + 0.43f, 1.68f, 1.73f, 12);
        add_box(r, x + 0.06f, y - 0.1f, x + 0.94f, y + 0.46f, 2.05f, 2.13f, trim);
        add_slab(r, x + 0.12f, y - 0.06f, x + 0.88f, y + 0.42f, 2.13f, 2.6f, 0.2f, roof);
    } else if (kind == 1) {   // the shop
        add_box(r, x - 0.3f, y - 0.1f, x + 1.3f, y + 0.25f, 0.0f, 1.1f, body);
        add_box(r, x + 0.36f, y + 0.25f, x + 0.64f, y + 0.27f, 0.0f, 0.62f, 12);
        add_box(r, x - 0.2f, y + 0.25f, x + 0.24f, y + 0.27f, 0.24f, 0.62f, lit);
        add_box(r, x + 0.76f, y + 0.25f, x + 1.2f, y + 0.27f, 0.24f, 0.62f, lit);
        for (u32 i = 0; i < 8; i++) {   // the awning
            float a = x - 0.32f + 0.205f * (float)i, b = a + 0.205f;
            const float s[4][3] = { { b, y + 0.52f, 0.7f }, { a, y + 0.52f, 0.7f }, { a, y + 0.25f, 0.9f }, { b, y + 0.25f, 0.9f } };
            add_face(r, s, (i & 1u) ? trim : roof, 225);
        }
        add_box(r, x - 0.36f, y - 0.14f, x + 1.36f, y + 0.3f, 1.1f, 1.2f, trim);
        add_box(r, x + 0.1f, y + 0.1f, x + 0.9f, y + 0.18f, 1.2f, 1.5f, roof);
        add_box(r, x + 0.2f, y + 0.18f, x + 0.8f, y + 0.19f, 1.3f, 1.4f, lit);
    } else if (kind == 2) {   // the well
        add_box(r, x + 0.06f, y - 0.2f, x + 0.94f, y + 0.36f, 0.0f, 0.34f, open ? 2 : 3);
        add_box(r, x + 0.02f, y - 0.24f, x + 0.98f, y + 0.4f, 0.34f, 0.42f, body);
        add_top(r, x + 0.14f, y - 0.12f, x + 0.86f, y + 0.28f, 0.43f, open ? 10 : 12, 235);
        add_box(r, x + 0.08f, y + 0.02f, x + 0.16f, y + 0.12f, 0.42f, 1.1f, open ? 9 : 12);
        add_box(r, x + 0.84f, y + 0.02f, x + 0.92f, y + 0.12f, 0.42f, 1.1f, open ? 9 : 12);
        add_box(r, x + 0.16f, y + 0.05f, x + 0.84f, y + 0.09f, 0.9f, 0.95f, trim);
        add_box(r, x + 0.42f, y, x + 0.58f, y + 0.14f, 0.6f, 0.76f, open ? 9 : 12);
        add_roof(r, true, x, y, -0.06f, 1.06f, -0.2f, 0.36f, 1.1f, 1.45f, roof);
        add_box(r, x - 0.06f, y + 0.34f, x + 1.06f, y + 0.38f, 1.06f, 1.12f, trim);
    } else {                  // the garden gate
        for (u32 i = 0; i < 2; i++) {
            float a = i ? x + 0.94f : x - 0.22f;
            add_box(r, a - 0.04f, y - 0.04f, a + 0.32f, y + 0.3f, 0.0f, 0.2f, open ? 2 : 12);
            add_box(r, a, y, a + 0.28f, y + 0.26f, 0.2f, 1.4f, body);
            add_box(r, a + 0.06f, y + 0.26f, a + 0.22f, y + 0.34f, 0.95f, 1.15f, lit);
        }
        add_box(r, x - 0.3f, y - 0.06f, x + 1.3f, y + 0.32f, 1.4f, 1.52f, trim);
        add_slab(r, x - 0.26f, y - 0.04f, x + 1.26f, y + 0.3f, 1.52f, 1.8f, 0.15f, roof);
        add_box(r, x + 0.36f, y + 0.24f, x + 0.64f, y + 0.28f, 1.56f, 1.72f, lit);
    }
}

// D319: the SMP Heart in the square: the portal of its hall, dark while it is closed. It sinks when it would hide her.
void art_heart(const Village& v, float x, float y, bool open, bool won, u32 tick) {
    IsoRoom& r = v.r;
    const bool town = v.era == 4;
    float cx = x + 0.5f, z = -1.9f * (1.0f - stands(v, x - 0.4f, y - 0.1f, x + 1.4f, y + 0.25f, 1.85f, 1.85f));
    u8 stone = town ? 18 : open ? 4 : 3, dark = town ? 17 : 12;
    add_box(r, x - 0.5f, y - 0.14f, x + 1.5f, y + 0.42f, 0.0f, 0.1f, open ? 2 : dark);
    for (u32 i = 0; i < 2; i++) {
        float a = i ? cx + 0.68f : cx - 0.9f;
        add_box(r, a, y - 0.06f, a + 0.22f, y + 0.28f, 0.1f + z, 1.58f + z, stone);
        add_box(r, a + 0.05f, y + 0.28f, a + 0.17f, y + 0.31f, 1.2f + z, 1.36f + z, !open ? 12 : won ? 6 : town ? 23 : 7);
    }
    add_box(r, cx - 0.98f, y - 0.1f, cx + 0.98f, y + 0.32f, 1.58f + z, 1.76f + z, stone);
    add_box(r, cx - 0.68f, y, cx + 0.68f, y + 0.08f, 0.1f + z, 1.58f + z, dark);
    float cz = 0.86f + z;
    if (open && town) {
        portal_disc(r, cx, y + 0.1f, cz, 0.62f, 22, 22, 22);
        hall_light_at(r.s, cx, y + 0.95f, 0.9f, 0.16f, 0.48f, 1.0f, 3.2f * unit(1.0f + z));
    } else if (open) portal_disc(r, cx, y + 0.1f, cz, 0.62f, v.era == 1 ? 8 : k_blue[v.era - 1], 10, 13, tick / 6u);
    else portal_disc(r, cx, y + 0.1f, cz, 0.62f, 3, 12, 3);
    r.s->portal[0] = cx;
    r.s->portal[1] = cz;
    r.s->who[0][3] = 0.62f;
}

#include "town_fine.h"

// A resident is a Nybble: always a pair, and it hops while it walks.
void art_nybble(IsoRoom& r, float x, float y, u8 pal, u32 step) {
    float up = (step & 7u) >= 2 && (step & 7u) < 6 ? 0.08f : 0.0f;
    for (u32 i = 0; i < 2; i++) {
        float cx = x + (i ? 0.15f : -0.15f), cy = y + (i ? -0.1f : 0.1f), z = 0.02f + (i ? 0.08f - up : up);
        if (step == 0) z = 0.02f;
        add_box(r, cx - 0.12f, cy - 0.12f, cx + 0.12f, cy + 0.12f, z, z + 0.3f, i ? 13 : pal);
        add_box(r, cx - 0.07f, cy + 0.12f, cx - 0.02f, cy + 0.13f, z + 0.15f, z + 0.22f, 12);
        add_box(r, cx + 0.03f, cy + 0.12f, cx + 0.08f, cy + 0.13f, z + 0.15f, z + 0.22f, 12);
    }
}

// --- M4s (D292): Kitty -----------------------------------------------------------
// The cat of the splash and the flat rooms: black, white paws, her hair and scarf in her own
// colour. She looks where she walks. Everything is posed here from her place and the tick, so
// p and q are the same. A point is (f, s, z): ahead of her, to her side, and up, in cells.
enum Skin : u8 { PLAIN = 0, SCALES = 2, HAIR = 3, FIN = 4 };     // D322: what a part is covered with, in FS_lit's vUv.y
struct Cat { IsoRoom& r; float x, y, z, fx, fy; Skin skin = PLAIN; };

// One level of a part: its middle, its half sizes, and how much of the corners is cut off.
struct Ring { float f, s, z, hf, hs, c; };

// A face, counted round as its outside shows it; left out when the camera sees its back. The
// shade follows the way it points, as the boxes have it: top 235, left 195, right 150.
bool cat_face(Cat& k, const float a[4][3], u8 pal) {
    float c[4][3], u[3], v[3];
    for (u32 i = 0; i < 4; i++) {
        c[i][0] = k.x + a[i][0] * k.fx - a[i][1] * k.fy;
        c[i][1] = k.y + a[i][0] * k.fy + a[i][1] * k.fx;
        c[i][2] = k.z + a[i][2];
    }
    for (u32 i = 0; i < 3; i++) { u[i] = c[2][i] - c[0][i]; v[i] = c[3][i] - c[1][i]; }
    float nx = u[1] * v[2] - u[2] * v[1], ny = u[2] * v[0] - u[0] * v[2], nz = u[0] * v[1] - u[1] * v[0];
    if (nx + ny + 0.8944f * nz <= 0.0000001f) return false;     // the camera of rv_build_vp
    float xx = nx * nx, yy = ny * ny, zz = nz * nz;
    float sh = (xx * (nx > 0.0f ? 150.0f : 100.0f) + yy * (ny > 0.0f ? 195.0f : 115.0f) +
                zz * (nz > 0.0f ? 235.0f : 90.0f)) / (xx + yy + zz);
    return add_face(k.r, c, pal, (u8)sh);
}

// D320: the way a level's side points, for FS_lit's round shading.
P3 cat_normal(const Cat& k, const Ring& e, const Ring& other, const float* o, float rise) {
    float hf = e.hf > 0.0f ? e.hf : other.hf, hs = e.hs > 0.0f ? e.hs : other.hs, a = o[0] / (hf * hf), b = o[1] / (hs * hs);
    float m = (a < 0 ? -a : a) > (b < 0 ? -b : b) ? (a < 0 ? -a : a) : (b < 0 ? -b : b);
    if (m <= 0.0f) return { 0.0f, 0.0f, 1.0f };
    a /= m; b /= m;
    return { a * k.fx - b * k.fy, a * k.fy + b * k.fx, rise };
}

// D320: a point of a level's outline: the way t (0 to 8, its corners) goes, most of it bent to an ellipse.
void round_point(const Ring& e, float t, float* o) {
    float a = e.hf - e.c, b = e.hs - e.c;
    const float c[8][2] = { { e.hf, -b }, { e.hf, b }, { a, e.hs }, { -a, e.hs }, { -e.hf, b }, { -e.hf, -b }, { -a, -e.hs }, { a, -e.hs } };
    u32 i = (u32)t & 7u, m = (i + 1) & 7u;
    float q = t - (float)(u32)t;
    o[0] = mix1(c[i][0], c[m][0], q);
    o[1] = mix1(c[i][1], c[m][1], q);
    if (e.hf <= 0.0f || e.hs <= 0.0f) return;
    float n = root(o[0] * o[0] / (e.hf * e.hf) + o[1] * o[1] / (e.hs * e.hs)), w = n > 1.0f ? mix1(1.0f, 1.04f / n, 0.85f) : 1.0f;
    o[0] *= w;
    o[1] *= w;
}

// D320: cat_part for the detailed village: twice the sides and twice the levels, on a curve through them.
void round_part(Cat& k, const Ring* g, u32 n, u8 pal, u32 sides) {
    auto level = [&](u32 h) {                       // h counts half levels
        u32 j = h / 2;
        if (!(h & 1u)) return g[j];
        const Ring& b = g[j], & c = g[j + 1], & a = g[j ? j - 1 : 0], & d = g[j + 2 < n ? j + 2 : n - 1];
        auto mid = [](float p, float q, float s, float u) {
            float v = (9.0f * (q + s) - p - u) / 16.0f, lo = q < s ? q : s, hi = q < s ? s : q;
            return v < lo ? lo : v > hi ? hi : v;
        };
        return Ring{ mid(a.f, b.f, c.f, d.f), mid(a.s, b.s, c.s, d.s), (b.z + c.z) / 2.0f, mid(a.hf, b.hf, c.hf, d.hf), mid(a.hs, b.hs, c.hs, d.hs), (b.c + c.c) / 2.0f };
    };
    const u32 top = 2 * (n - 1);
    auto rise = [&](u32 h) {
        const Ring a = level(h ? h - 1 : 0), b = level(h < top ? h + 1 : top);
        float dz = b.z - a.z, w = dz > 0.001f ? (a.hf + a.hs - b.hf - b.hs) / 2.0f / dz : 0.0f;
        return w > 3.0f ? 3.0f : w < -3.0f ? -3.0f : w;
    };
    // D322: where on the part a point is, for its scales or hair: how many of them round it, how many along it, and
    // how many go round in all. It travels in `q`, which a room never moves to.
    float along[2 * 8] = {}, wide = 0.0f;
    for (u32 h = 1; h <= top; h++) {
        const Ring a = level(h - 1), b = level(h);
        float df = b.f - a.f, ds = b.s - a.s, dz = b.z - a.z;
        along[h] = along[h - 1] + root(df * df + ds * ds + dz * dz);
    }
    for (u32 j = 0; j < n; j++) if (g[j].hf + g[j].hs > wide) wide = g[j].hf + g[j].hs;
    const float size = k.skin == SCALES ? 0.082f : 0.034f, round_ = (float)(u32)(3.1416f * wide / size + 1.0f);
    // Hair ends in points: every other one of its lowest corners hangs down.
    auto hang = [&](float t, const float* o) {
        u32 i = (u32)(4.0f * t + 0.5f) & 31u;
        return k.skin != HAIR || !(i & 1u) ? 0.0f : (o[0] > 0.5f * g[0].hf ? 0.01f : 0.05f) + (o[0] > 0.5f * g[0].hf ? 0.005f : 0.012f) * (float)(i * 7u % 5u);
    };
    u32 lev = 0;
    auto face = [&](const Ring& a, const Ring& b, float ra, float rb, float t0, float t1) {
        float o[4][2];
        round_point(a, t0, o[0]); round_point(a, t1, o[1]); round_point(b, t1, o[2]); round_point(b, t0, o[3]);
        float c[4][3];
        for (u32 i = 0; i < 4; i++) { const Ring& e = i < 2 ? a : b; c[i][0] = e.f + o[i][0]; c[i][1] = e.s + o[i][1]; c[i][2] = e.z; }
        if (lev == 0) { c[0][2] -= hang(t0, o[0]); c[1][2] -= hang(t1, o[1]); }
        if (!cat_face(k, c, pal)) return;
        IsoVert* w = &k.r.s->v[k.r.s->nv - 4];
        for (u32 i = 0; i < 4; i++) {
            const Ring& e = i < 2 ? a : b, & u = i < 2 ? b : a;
            pack_normal(cat_normal(k, e, u, e.hf > 0.0f ? o[i] : o[3 - i], i < 2 ? ra : rb), &w[i].c[2]);
            if (k.skin == PLAIN) continue;
            w[i].uv[1] = (float)k.skin;
            w[i].q[0] = (i == 0 || i == 3 ? t0 : t1) / 8.0f * round_;
            w[i].q[1] = along[lev + (i < 2 ? 0 : 1)] / size;
            w[i].q[2] = round_;
        }
    };
    for (u32 h = 0; h < top; h++) {
        const Ring a = level(h), b = level(h + 1);
        float ra = rise(h), rb = rise(h + 1);
        lev = h;
        const u32 fine_ = k.skin == HAIR ? 4 : 2;
        for (u32 i = 0; i < 8 * fine_; i++) {
            u32 side = i / fine_;
            if (!(sides >> side & 1u) || ((side & 1u) && a.c == 0.0f && b.c == 0.0f)) continue;
            face(a, b, ra, rb, (float)i / (float)fine_, (float)(i + 1) / (float)fine_);
        }
    }
    const Ring& e = g[n - 1];
    if (e.hf == 0.0f) return;
    for (u32 i = 0; i < 16; i += 2) {
        float o[3][2], c[4][3] = { { e.f, e.s, e.z } };
        for (u32 q = 0; q < 3; q++) { round_point(e, 0.5f * (float)((i + q) & 15u), o[q]); c[q + 1][0] = e.f + o[q][0]; c[q + 1][1] = e.s + o[q][1]; c[q + 1][2] = e.z; }
        cat_face(k, c, pal);
    }
}

// D320: a round patch, for eyes.
void cat_disc(Cat& k, float f, float s, float z, float rs, float rz, u8 pal) {
    for (u32 i = 0; i < 12; i += 2) {
        auto at = [&](u32 j, float* c) { c[0] = f; c[1] = s + rs * cosine((float)j / 12.0f); c[2] = z + rz * sine((float)j / 12.0f); };
        float c[4][3] = { { f, s, z } };
        at(i, c[1]); at(i + 1, c[2]); at(i + 2, c[3]);
        cat_face(k, c, pal);
    }
}

// The skin between levels, side by side: bit i of `sides` is side i, 0 the front, then round
// by her +s side; 4 is the back. The last level gets a lid when it has a size.
void cat_part(Cat& k, const Ring* g, u32 n, u8 pal, u32 sides = 0xFF) {
    if (k.r.s->fine && g[0].hs < 5.0f * g[0].hf + 0.001f && g[0].hf < 5.0f * g[0].hs + 0.001f) { round_part(k, g, n, pal, sides); return; }
    float p[2][8][3], was[8][2] = {};
    for (u32 j = 0; j < n; j++) {
        const Ring& e = g[j];
        float a = e.hf - e.c, b = e.hs - e.c;
        const float o[8][2] = { { e.hf, -b }, { e.hf, b }, { a, e.hs }, { -a, e.hs },
                                { -e.hf, b }, { -e.hf, -b }, { -a, -e.hs }, { a, -e.hs } };
        float (*q)[3] = p[j & 1u], (*l)[3] = p[(j & 1u) ^ 1u];
        for (u32 i = 0; i < 8; i++) { q[i][0] = e.f + o[i][0]; q[i][1] = e.s + o[i][1]; q[i][2] = e.z; }
        for (u32 i = 0; j && i < 8; i++) {
            u32 m = (i + 1) & 7u;
            if (!(sides >> i & 1u) || ((i & 1u) && e.c == 0.0f && g[j - 1].c == 0.0f)) continue;
            const float c[4][3] = { { l[i][0], l[i][1], l[i][2] }, { l[m][0], l[m][1], l[m][2] },
                                    { q[m][0], q[m][1], q[m][2] }, { q[i][0], q[i][1], q[i][2] } };
            if (!cat_face(k, c, pal)) continue;
            const Ring& d = g[j - 1];
            float dz = e.z - d.z, wide = (d.hf + d.hs - e.hf - e.hs) / 2.0f, rise = dz > 0.001f ? wide / dz : 0.0f;
            rise = rise > 2.0f ? 2.0f : rise < -2.0f ? -2.0f : rise;
            const float (*od)[2] = e.hf > 0.0f ? o : was, (*oe)[2] = e.hf > 0.0f ? o : was;
            IsoVert* w = &k.r.s->v[k.r.s->nv - 4];
            pack_normal(cat_normal(k, d, e, d.hf > 0.0f ? was[i] : od[i], rise), &w[0].c[2]);
            pack_normal(cat_normal(k, d, e, d.hf > 0.0f ? was[m] : od[m], rise), &w[1].c[2]);
            pack_normal(cat_normal(k, e, d, oe[m], rise), &w[2].c[2]);
            pack_normal(cat_normal(k, e, d, oe[i], rise), &w[3].c[2]);
        }
        std::memcpy(was, o, sizeof was);
        if (j + 1 < n || e.hf == 0.0f) continue;
        for (u32 i = e.c == 0.0f ? 3 : 1; i < 7; i += 2) {
            u32 m = e.c == 0.0f ? 1 : i;                  // without cut corners one lid is enough
            const float c[4][3] = { { q[0][0], q[0][1], e.z }, { q[m][0], q[m][1], e.z },
                                    { q[i + (m == i)][0], q[i + (m == i)][1], e.z },
                                    { q[i + 2][0], q[i + 2][1], e.z } };
            cat_face(k, c, pal);
            if (m != i) break;
        }
    }
}

// A flat patch on her front, at f: from s0 to s1, its lower and upper edge at both ends.
void cat_patch(Cat& k, float f, float s0, float s1, float lo0, float lo1, float hi0, float hi1, u8 pal) {
    float f0 = f, f1 = f;
    if (k.r.s->fine) { f0 -= 1.5f * s0 * s0; f1 -= 1.5f * s1 * s1; }      // D320: a round head bends away
    const float c[4][3] = { { f0, s0, lo0 }, { f1, s1, lo1 }, { f1, s1, hi1 }, { f0, s0, hi0 } };
    cat_face(k, c, pal);
}

// A wave of period 2 between -1 and 1, 0 at every whole number.
float cat_wave(float u) {
    u -= 2.0f * (float)(u32)(u / 2.0f);
    return u < 1.0f ? 4.0f * u * (1.0f - u) : -4.0f * (u - 1.0f) * (2.0f - u);
}

// Kitty, and a clone: grey, with its stripe's colour (26 to 30, as in the flat rooms).
struct CatLook { u8 body, hair, scarf, eye; };
constexpr CatLook k_kitty3d = { 0, 7, 13, 28 };

// Her legs follow the way she has gone, not the time: on a whole cell she stands.
void add_cat(IsoRoom& r, float cx, float cy, float z, u32 dir, const CatLook& look, u32 tick) {
    IsoScene* sc = r.s;
    u32 ib = sc->ni;
    float fx = (float)((dir >> 1 & 1u)) - (float)(dir >> 3 & 1u), fy = (float)(dir >> 2 & 1u) - (float)(dir & 1u);
    if (fx == 0.0f && fy == 0.0f) fy = 1.0f;             // she has not moved yet: to the player
    if (fx != 0.0f && fy != 0.0f) { fx *= 0.7071f; fy *= 0.7071f; }
    Cat k = { r, cx + 0.5f, cy + 0.5f, z, fx, fy };
    u8 body = look.body;
    float go = cat_wave(cx + cy), sway = cat_wave((float)(tick % 100u) / 50.0f);
    float up = (go < 0.0f ? -go : go) * 0.03f;
    constexpr u8 WHITE = 13, PINK = 5, DARK = 12;
    for (u32 i = 0; i < 2; i++) {
        float m = i ? 1.0f : -1.0f, g = go * m, lift = g > 0.0f ? 0.06f * g : 0.0f;
        const Ring leg[3] = { { 0.13f * g, m * 0.085f, 0.07f + lift, 0.045f, 0.045f, 0.0f },
                              { 0.08f * g + 0.01f, m * 0.085f, 0.22f + up, 0.055f, 0.05f, 0.0f },
                              { 0.0f, m * 0.08f, 0.42f + up, 0.08f, 0.07f, 0.0f } };
        cat_part(k, leg, 3, body);
        const Ring foot[2] = { { 0.13f * g + 0.03f, m * 0.085f, lift, 0.095f, 0.065f, 0.03f },
                               { 0.13f * g + 0.02f, m * 0.085f, 0.09f + lift, 0.065f, 0.05f, 0.02f } };
        cat_part(k, foot, 2, WHITE);
        const Ring arm[3] = { { -0.12f * g + 0.03f, m * 0.21f, 0.45f + up, 0.035f, 0.035f, 0.0f },
                              { -0.05f * g, m * 0.2f, 0.58f + up, 0.04f, 0.035f, 0.0f },
                              { 0.0f, m * 0.14f, 0.75f + up, 0.045f, 0.04f, 0.0f } };
        cat_part(k, arm, 3, body);
        const Ring hand[2] = { { -0.13f * g + 0.035f, m * 0.21f, 0.37f + up, 0.045f, 0.045f, 0.0f },
                               { -0.12f * g + 0.03f, m * 0.21f, 0.46f + up, 0.05f, 0.045f, 0.0f } };
        cat_part(k, hand, 2, WHITE);
        const Ring ear[2] = { { -0.02f, m * 0.15f, 1.13f + up, 0.055f, 0.1f, 0.0f },
                              { -0.03f, m * 0.21f, 1.45f + up, 0.0f, 0.0f, 0.0f } };
        cat_part(k, ear, 2, body);
        const float in[4][3] = { { 0.032f, m * 0.155f - 0.06f, 1.18f + up }, { 0.032f, m * 0.155f + 0.06f, 1.18f + up },
                                 { -0.008f, m * 0.195f, 1.38f + up }, { -0.008f, m * 0.195f, 1.38f + up } };
        cat_face(k, in, PINK);
    }
    const Ring trunk[5] = { { 0.0f, 0.0f, 0.34f + up, 0.09f, 0.12f, 0.04f }, { -0.01f, 0.0f, 0.44f + up, 0.11f, 0.145f, 0.05f },
                            { 0.0f, 0.0f, 0.59f + up, 0.08f, 0.1f, 0.035f }, { 0.01f, 0.0f, 0.72f + up, 0.1f, 0.13f, 0.045f },
                            { 0.0f, 0.0f, 0.8f + up, 0.06f, 0.07f, 0.02f } };
    cat_part(k, trunk, 5, body);
    // The tail swings a little, most at its end.
    const Ring tail[6] = { { -0.08f, 0.0f, 0.36f + up, 0.05f, 0.04f, 0.0f }, { -0.21f, 0.01f * sway, 0.44f + up, 0.05f, 0.04f, 0.0f },
                           { -0.32f, 0.03f * sway, 0.56f + up, 0.045f, 0.04f, 0.0f }, { -0.36f, 0.06f * sway, 0.72f + up, 0.04f, 0.04f, 0.0f },
                           { -0.33f, 0.1f * sway, 0.86f + up, 0.035f, 0.035f, 0.0f }, { -0.27f, 0.13f * sway, 0.95f + up, 0.0f, 0.0f, 0.0f } };
    cat_part(k, tail, 6, body);
    const Ring scarf[3] = { { 0.0f, 0.0f, 0.71f + up, 0.13f, 0.155f, 0.05f }, { 0.0f, 0.0f, 0.77f + up, 0.145f, 0.17f, 0.05f },
                            { 0.0f, 0.0f, 0.83f + up, 0.11f, 0.13f, 0.04f } };
    cat_part(k, scarf, 3, look.scarf);
    const Ring end[2] = { { 0.15f, 0.07f, 0.55f + up, 0.015f, 0.045f, 0.0f }, { 0.145f, 0.055f, 0.76f + up, 0.02f, 0.035f, 0.0f } };
    cat_part(k, end, 2, look.hair);
    const Ring head[5] = { { 0.03f, 0.0f, 0.81f + up, 0.12f, 0.1f, 0.04f }, { 0.03f, 0.0f, 0.89f + up, 0.18f, 0.2f, 0.05f },
                           { 0.03f, 0.0f, 1.08f + up, 0.18f, 0.235f, 0.05f }, { 0.01f, 0.0f, 1.17f + up, 0.15f, 0.19f, 0.06f },
                           { 0.0f, 0.0f, 1.2f + up, 0.0f, 0.0f, 0.0f } };
    cat_part(k, head, 3, body, 0xC7);                     // the hair hides the rest
    // Long hair down her back, as in her pictures, and a fringe above her eyes.
    const Ring locks[5] = { { -0.17f, 0.0f, 0.46f + up, 0.03f, 0.1f, 0.0f }, { -0.18f, 0.0f, 0.62f + up, 0.07f, 0.19f, 0.03f },
                          { -0.13f, 0.0f, 0.8f + up, 0.13f, 0.235f, 0.07f }, { -0.09f, 0.0f, 0.9f + up, 0.17f, 0.265f, 0.08f },
                          { -0.05f, 0.0f, 1.1f + up, 0.18f, 0.25f, 0.08f } };
    if (r.s->fine) k.skin = HAIR;
    cat_part(k, locks, 5, look.hair);
    const Ring crown[4] = { { -0.02f, 0.0f, 1.09f + up, 0.24f, 0.265f, 0.08f }, { -0.01f, 0.0f, 1.19f + up, 0.18f, 0.21f, 0.07f },
                            { -0.03f, 0.0f, 1.26f + up, 0.09f, 0.11f, 0.04f }, { -0.03f, 0.0f, 1.275f + up, 0.0f, 0.0f, 0.0f } };
    cat_part(k, crown, r.s->fine ? 4 : 3, look.hair);
    if (r.s->fine) {                                      // D322: loose locks beside her face and down her back
        for (u32 i = 0; i < 2; i++) {
            float m = i ? 1.0f : -1.0f;
            const Ring side[4] = { { 0.13f, m * 0.2f, 0.72f + up, 0.0f, 0.0f, 0.0f }, { 0.12f, m * 0.235f, 0.84f + up, 0.03f, 0.028f, 0.0f },
                                   { 0.1f, m * 0.235f, 0.98f + up, 0.05f, 0.04f, 0.0f }, { 0.06f, m * 0.21f, 1.12f + up, 0.06f, 0.05f, 0.0f } };
            cat_part(k, side, 4, look.hair);
            const Ring back[3] = { { -0.24f, m * (0.17f + 0.01f * sway), 0.44f + 0.05f * m + up, 0.0f, 0.0f, 0.0f }, { -0.23f, m * 0.155f, 0.6f + up, 0.03f, 0.045f, 0.0f },
                                   { -0.12f, m * 0.1f, 0.84f + up, 0.05f, 0.06f, 0.0f } };
            cat_part(k, back, 3, look.hair);
        }
    } else cat_patch(k, 0.226f, -0.18f, 0.1f, 1.02f + up, 1.1f + up, 1.1f + up, 1.1f + up, look.hair);
    k.skin = PLAIN;
    bool shut = tick % 170u < 6u && tick >= 170u;
    for (u32 i = 0; i < 2; i++) {
        float m = i ? 1.0f : -1.0f, lo = 0.93f + up, hi = (shut ? 0.95f : 1.04f) + up;
        float a = i ? 0.04f : -0.17f, b = i ? 0.17f : -0.04f, t0 = i ? 0.0f : 0.03f, t1 = 0.03f - t0;
        cat_patch(k, 0.216f, a, b, lo + t0, lo + t1, hi + t0, hi + t1, look.eye);
        if (!shut) cat_patch(k, 0.219f, m * 0.1f - 0.018f, m * 0.1f + 0.018f, lo, lo, lo + 0.075f, lo + 0.075f, DARK);
    }
    cat_patch(k, 0.216f, -0.025f, 0.025f, 0.895f + up, 0.895f + up, 0.92f + up, 0.92f + up, PINK);
    sc->draw[sc->ndraw].first = ib;
    sc->draw[sc->ndraw].count = sc->ni - ib;
    sc->draw[sc->ndraw].w = 0.0f;
    sc->ndraw++;
}

// D313: Frederick, as in his pictures: a round head with glasses, a cardigan, and a floppy held up. He faces the
// player; his box stands beside him. All of him is in the hub's own draw.
void add_fred(IsoRoom& r, float x, float y, u32 tick, u32 era) {
    const u8 COAT = era == 4 ? 27 : k_blue[era - 1];
    constexpr u8 SKIN = 30, WHITE = 13, DARK = 12;
    Cat k = { r, x + 0.5f, y + 0.5f, 0.02f, 0.7071f, 0.7071f };
    float up = 0.012f * cat_wave((float)(tick % 120u) / 60.0f);
    const Ring tail[3] = { { -0.12f, 0.0f, 0.24f, 0.05f, 0.06f, 0.0f }, { -0.3f, 0.0f, 0.3f, 0.04f, 0.05f, 0.0f }, { -0.42f, 0.0f, 0.52f, 0.03f, 0.2f, 0.0f } };
    const Skin scales = r.s->fine ? SCALES : PLAIN, rays = r.s->fine ? FIN : PLAIN;     // D322
    k.skin = rays;
    cat_part(k, tail, 3, SKIN);
    for (u32 i = 0; i < 2; i++) {
        float m = i ? 1.0f : -1.0f;
        k.skin = scales;
        const Ring foot[2] = { { 0.06f, m * 0.12f, 0.0f, 0.13f, 0.1f, 0.0f }, { 0.0f, m * 0.1f, 0.07f, 0.05f, 0.05f, 0.0f } };
        cat_part(k, foot, 2, SKIN);
        const Ring leg[2] = { { 0.0f, m * 0.1f, 0.06f, 0.05f, 0.05f, 0.0f }, { 0.0f, m * 0.1f, 0.2f, 0.05f, 0.05f, 0.0f } };
        cat_part(k, leg, 2, SKIN);
        const Ring ear[2] = { { -0.02f, m * 0.27f, 0.84f + up, 0.02f, 0.03f, 0.0f }, { -0.05f, m * 0.4f, 0.98f + up, 0.02f, 0.05f, 0.0f } };
        k.skin = rays;
        cat_part(k, ear, 2, SKIN);
    }
    k.skin = PLAIN;
    const Ring body[4] = { { 0.0f, 0.0f, 0.18f, 0.17f, 0.22f, 0.06f }, { 0.0f, 0.0f, 0.34f, 0.19f, 0.24f, 0.07f },
                           { 0.0f, 0.0f, 0.52f + up, 0.15f, 0.19f, 0.05f }, { 0.0f, 0.0f, 0.62f + up, 0.1f, 0.12f, 0.03f } };
    cat_part(k, body, 4, COAT);
    cat_patch(k, 0.195f, -0.08f, 0.08f, 0.19f, 0.19f, 0.52f + up, 0.52f + up, WHITE);
    const Ring low[3] = { { 0.02f, -0.26f, 0.3f, 0.04f, 0.04f, 0.0f }, { 0.0f, -0.24f, 0.42f, 0.05f, 0.05f, 0.0f }, { 0.0f, -0.16f, 0.56f + up, 0.05f, 0.05f, 0.0f } };
    cat_part(k, low, 3, COAT);
    const Ring high[3] = { { 0.02f, 0.18f, 0.48f + up, 0.05f, 0.05f, 0.0f }, { 0.04f, 0.32f, 0.56f + up, 0.05f, 0.05f, 0.0f }, { 0.08f, 0.38f, 0.76f + up, 0.045f, 0.045f, 0.0f } };
    cat_part(k, high, 3, COAT);
    const Ring fin[2] = { { 0.08f, 0.38f, 0.75f + up, 0.05f, 0.05f, 0.0f }, { 0.08f, 0.38f, 0.86f + up, 0.05f, 0.07f, 0.0f } };
    k.skin = rays;
    cat_part(k, fin, 2, SKIN);
    k.skin = PLAIN;
    const Ring floppy[2] = { { 0.09f, 0.39f, 0.84f + up, 0.015f, 0.1f, 0.0f }, { 0.09f, 0.39f, 1.04f + up, 0.015f, 0.1f, 0.0f } };
    cat_part(k, floppy, 2, 14);
    cat_patch(k, 0.12f, 0.34f, 0.44f, 0.96f + up, 0.96f + up, 1.04f + up, 1.04f + up, WHITE);
    const Ring head[5] = { { 0.02f, 0.0f, 0.58f + up, 0.14f, 0.16f, 0.06f }, { 0.02f, 0.0f, 0.68f + up, 0.23f, 0.28f, 0.1f },
                           { 0.02f, 0.0f, 0.95f + up, 0.23f, 0.28f, 0.1f }, { 0.01f, 0.0f, 1.08f + up, 0.16f, 0.2f, 0.07f },
                           { 0.0f, 0.0f, 1.12f + up, 0.08f, 0.1f, 0.03f } };
    k.skin = scales;
    cat_part(k, head, 5, SKIN);
    k.skin = rays;
    const Ring crest[3] = { { 0.0f, 0.0f, 1.08f + up, 0.12f, 0.07f, 0.0f }, { -0.03f, 0.0f, 1.22f + up, 0.12f, 0.04f, 0.0f }, { -0.1f, 0.0f, 1.33f + up, 0.03f, 0.02f, 0.0f } };
    cat_part(k, crest, 3, SKIN);
    k.skin = PLAIN;
    for (u32 i = 0; i < 2; i++) {
        float m = i ? 0.105f : -0.105f;
        if (r.s->fine) {
            cat_disc(k, 0.256f, m, 0.905f + up, 0.1f, 0.1f, DARK);
            cat_disc(k, 0.268f, m, 0.905f + up, 0.08f, 0.08f, WHITE);
            cat_disc(k, 0.28f, m, 0.9f + up, 0.034f, 0.042f, DARK);
            cat_disc(k, 0.288f, m + 0.012f, 0.918f + up, 0.012f, 0.012f, WHITE);
            continue;
        }
        cat_patch(k, 0.256f, m - 0.1f, m + 0.1f, 0.81f + up, 0.81f + up, 1.0f + up, 1.0f + up, DARK);
        cat_patch(k, 0.268f, m - 0.075f, m + 0.075f, 0.83f + up, 0.83f + up, 0.98f + up, 0.98f + up, WHITE);
        cat_patch(k, 0.28f, m - 0.025f, m + 0.03f, 0.86f + up, 0.86f + up, 0.93f + up, 0.93f + up, DARK);
    }
    cat_patch(k, 0.256f, -0.15f, 0.0f, 0.73f + up, 0.69f + up, 0.765f + up, 0.745f + up, WHITE);
    cat_patch(k, 0.256f, 0.0f, 0.15f, 0.69f + up, 0.73f + up, 0.745f + up, 0.765f + up, WHITE);
}

// His dock, on the water before him: boards, an empty chair, his box of disks.
void art_dock(IsoRoom& r, float x, float y, u32 era) {
    const u8 WOOD = k_wood[era - 1];
    constexpr u8 DARK = 12, WHITE = 13;
    for (u32 i = 0; i < 9; i++) {
        float b = y + 0.24f * (float)i;
        add_box(r, x - 0.95f, b, x + 1.95f, b + 0.2f, -0.08f, 0.04f, WOOD);
    }
    for (u32 i = 0; i < 2; i++) {
        float p = i ? x + 1.95f : x - 1.05f;
        add_box(r, p, y + 1.95f, p + 0.14f, y + 2.09f, -0.3f, 0.45f, DARK);
    }
    float cx = x + 1.0f, cy = y + 0.7f;                   // the chair looks out over the water
    add_box(r, cx, cy, cx + 0.5f, cy + 0.5f, 0.26f, 0.32f, WHITE);
    add_box(r, cx, cy - 0.06f, cx + 0.5f, cy, 0.26f, 0.8f, WHITE);
    for (u32 i = 0; i < 4; i++) add_box(r, cx + (i & 1u ? 0.42f : 0.0f), cy + (i & 2u ? 0.42f : 0.0f), cx + (i & 1u ? 0.5f : 0.08f), cy + (i & 2u ? 0.5f : 0.08f), 0.04f, 0.26f, WHITE);
    add_box(r, x - 0.75f, y + 0.15f, x - 0.15f, y + 0.6f, 0.04f, 0.34f, WHITE);
    for (u32 i = 0; i < 4; i++) add_box(r, x - 0.7f + 0.13f * (float)i, y + 0.22f, x - 0.64f + 0.13f * (float)i, y + 0.52f, 0.34f, 0.46f, i & 1u ? 14 : DARK);
}

// How high she stands: on the goal's plate, on a pad and on a pedestal, going up at their edge.
float cat_floor(const World& w, float x, float y) {
    float z = 0.02f;
    for (u32 i = 0; i < 10; i++) {
        const PadRec& p = w.pad[i];
        float top = i == 0 && p.kind == K_GOAL ? 0.08f : i >= 2 && p.kind == K_PEDESTAL ? 0.16f : p.kind == K_LEAVE || p.kind == K_FORKPAD || p.kind == K_NODE ? 0.07f : 0.0f;
        float dx = x - (float)p.x, dy = y - (float)p.y, d = dx < 0.0f ? -dx : dx, d2 = dy < 0.0f ? -dy : dy;
        if (d2 > d) d = d2;
        if (top == 0.0f || d >= 0.75f) continue;
        float at = d <= 0.5f ? top : top * (0.75f - d) * 4.0f;
        if (at > z) z = at;
    }
    return z;
}

}  // namespace

bool iso_place(u32 w, u32 h, IsoScene* s) {
    if (w == 0 || h == 0 || w > GRID_W || h > GRID_H || w + h > 52) return false;
    float sc = 26.0f / (float)(w + h);
    if (sc > 1.75f) sc = 1.75f;
    s->scale = sc;
    s->ox = 8.0f - (float)w * sc / 2.0f;
    s->oy = 5.0f - (float)h * sc / 2.0f;
    return true;
}

bool iso_room(const World& w, u32 w_, u32 h_, const AsMesh* cat, u32 tick, IsoScene* s,
              const RoomGlide* gl, u32 era) {
    s->nv = 0;
    s->ni = 0;
    s->ndraw = 0;
    mood_off(s);
    if (!iso_place(w_, h_, s)) return false;
    IsoRoom r = { w, s, false, false, 0, {} };
    const IsoEra* e = era == 5 ? &k_heart : era >= 1 && era <= 4 ? &k_eras[era - 1] : 0;   // D291, D295
    const bool heart = era == 5;
    if (heart) hall(r, w_, h_, tick);
    else if (e) art_walls(r, w_, h_, *e, era == 4);
    else add_ground(r, w_, h_);
    // 3. goal (pad[0], K_GOAL): block 6/8, 0 to 0.08.
    if (w.pad[0].kind == K_GOAL && !heart) {
        if (e) art_goal(r, (float)w.pad[0].x + 0.5f, (float)w.pad[0].y + 0.5f);
        else add_block(r, (float)w.pad[0].x + 0.5f, (float)w.pad[0].y + 0.5f, 6,
                  0.0f, 0.08f, 6);
    }
    u32 locks = 0, lock_no[MAX_GATES] = {};     // D297: numbered in the file's order
    for (u32 g = 0; g < MAX_GATES; g++) {
        if (w.gate[g].kind == G_MUTEX && w.pad[2 + g].kind == K_PEDESTAL) lock_no[g] = ++locks;
    }
    bool numbers = e == &k_heart && locks > 1;
    // 4. gates with pos != 0: block 8/8, 0 to 0.7, or to 0.05 while
    // gate_open.
    for (u32 g = 0; g < MAX_GATES; g++) {
        const GateRec& gr = w.gate[g];
        if (gr.pos == 0) continue;
        u32 gx = gr.pos & 0xFFFFu;
        u32 gy = gr.pos >> 16;
        float z1 = gate_open(w, g) ? 0.05f : 0.7f;
        if (e) art_gate(r, gx, gy, gr.kind, gate_open(w, g), e->cap);
        else add_block(r, (float)gx + 0.5f, (float)gy + 0.5f, 8, 0.0f, z1, gate_pal(gr.kind));
        if (numbers && lock_no[g]) art_number(r, (float)gx + 0.5f, (float)gy + 0.5f, 1.3f, 0.12f, lock_no[g]);
        // D281: over a join gate that asks for clones, one mark for each: green once it is there.
        // D293: over a semaphore, one for each place: green while it is free.
        u32 n = gr.kind == G_FORKJOIN ? gr.count : sema_places(w, g);
        if (n == 0) continue;
        u32 here = gr.kind == G_FORKJOIN ? gate_clones(w, g) : gr.count;
        for (u32 i = 0; i < n; i++) {
            float mx = (float)gx + 0.5f + ((float)i - (float)(n - 1) / 2.0f) * 0.55f;
            add_block(r, mx, (float)gy + 0.5f, 3, 1.3f, 1.6f, i < here ? 6 : 14);
        }
    }
    // 5. pedestals (pad[2..9], K_PEDESTAL): block 8/8 from 0 to 0.12, then
    // on it block 6/8 from 0.12 to 0.16 — free 0, held by Kitty 7, held by
    // a clone 5.
    for (u32 i = 2; i < 10; i++) {
        const PadRec& p = w.pad[i];
        if (p.kind == K_NODE) { art_keys(r, (float)p.x + 0.5f, (float)p.y + 0.5f, w.tasks.frozen != 0); continue; }
        if (p.kind == K_LEAVE || p.kind == K_FORKPAD) {
            float px = (float)p.x + 0.5f, py = (float)p.y + 0.5f;
            u8 who = (u8)(p.state == 0 ? 0 : (p.state & 1u) ? 7 : 5);
            if (e) art_plate(r, px, py, p.kind == K_FORKPAD, who);
            else add_block(r, px, py, 7, 0.0f, 0.05f, p.kind == K_FORKPAD ? 8 : 10);
            continue;
        }
        if (p.kind != K_PEDESTAL) continue;
        float cx = (float)p.x + 0.5f;
        float cy = (float)p.y + 0.5f;
        u8 inner = (p.state == 0) ? 0 : ((p.state == 1) ? 7 : 5);
        if (e) {
            art_pedestal(r, cx, cy, inner);
            if (numbers) art_number(r, cx, cy + 0.44f, 0.12f, 0.06f, lock_no[i - 2]);
            continue;
        }
        add_block(r, cx, cy, 8, 0.0f, 0.12f, 9);
        add_block(r, cx, cy, 6, 0.12f, 0.16f, inner);
    }
    // 6. requesters with id != 0: block 4/8, 0 to 0.6; resolved 0 to 0.05.
    for (u32 i = 0; i < MAX_REQUESTERS; i++) {
        const RequesterRec& q = w.req[i];
        if (q.id == 0) continue;
        bool res = (q.state & REQ_RESOLVED) != 0;
        if (e && q.seal && !res) {               // D331: the cell its Cancel shuts
            float sx = (float)(q.seal & 0xFFFFu) + 0.5f, sy = (float)(q.seal >> 16) + 0.5f;
            add_block(r, sx, sy, (q.state & REQ_OPEN) && (w.head.tick / 12u) % 2u == 0 ? 7 : 3, 0.0f, 0.05f, 14);
        }
        if (e) { art_requester(r, (float)q.x + 0.5f, (float)q.y + 0.5f, res); continue; }
        u8 pal = res ? 3 : 11;
        add_block(r, (float)q.x + 0.5f, (float)q.y + 0.5f, 4, 0.0f,
                  res ? 0.05f : 0.6f, pal);
    }
    // 7. entities: block 6/8, 0 to 0.6, at their Q16.16 position — patrol
    // 14, else 2.
    for (u32 i = 0; i < MAX_ENTITIES; i++) {
        const Entity& en = w.ent[i];
        if (en.kind == E_NONE) continue;
        float ex = (float)en.x / 65536.0f + 0.5f, ey = (float)en.y / 65536.0f + 0.5f;
        if (e && en.kind == E_BOSS) { art_boss(r, ex, ey, en, w.head.tick); continue; }
        if (e) { art_entity(r, ex, ey, en.kind == E_PATROL); continue; }
        u8 pal = en.kind == E_PATROL ? 14 : en.kind == E_BOSS ? 13 : 2;
        add_block(r, ex, ey, 6, 0.0f, 0.6f, pal);
    }
    // 8. wait lines, only with WF_LOCKS.
    if (w.head.flags & WF_LOCKS) draw_waits(r, gl);
    if (heart) hall_floor(r, w_, h_);
    else if (e) art_floor(r, w_, h_, *e, era == 4);
    // Draw 0 is the room itself, w 0.
    s->draw[0].first = 0;
    s->draw[0].count = s->ni;
    s->draw[0].w = 0.0f;
    s->ndraw = 1;
    // 9. one draw for each active clone, in slot order, and last Kitty,
    // each with w = (tick % 48) / 48.
    float x, y;
    for (u32 c = 0; c < MAX_CLONES; c++) {
        if (!w.clone[c].active) continue;
        glide_at(gl, 1 + c, w.clone[c].cur_x, w.clone[c].cur_y, &x, &y);
        u8 own = (u8)(26 + c % 5);
        const CatLook look = { 2, own, own, 13 };
        if (heart) hall_who(s, x, y);
        u32 dir = gl && gl->on[1 + c] ? gl->dir[1 + c] : w.clone[c].pad1 & DIR_MASK;
        if (e && !cat) add_cat(r, x, y, cat_floor(w, x, y), dir, look, tick);
        else add_actor(r, cat, x, y, 5, tick);
    }
    glide_at(gl, 0, w.player.cell_x, w.player.cell_y, &x, &y);
    if (heart) hall_who(s, x, y);
    if (e && !cat) add_cat(r, x, y, cat_floor(w, x, y) + 0.6f * hop_height(w), gl && gl->on[0] ? gl->dir[0] : w.player.dir, k_kitty3d, tick);
    else add_actor(r, cat, x, y, 7, tick);
    return !r.full;
}

// D282: a hub building at its cell (x, y): thin, along the cell's far edge, so Kitty stands in
// front of it. The five are a clock tower, a shop, a well, a gate and the Heart, in the hub file's order.
static void add_building(IsoRoom& r, u32 kind, float x, float y, u8 pal, u8 trim) {
    if (kind == 0) {
        add_box(r, x + 0.2f, y, x + 0.8f, y + 0.3f, 0.0f, 2.0f, pal);
        add_box(r, x + 0.1f, y, x + 0.9f, y + 0.36f, 2.0f, 2.15f, trim);
        add_box(r, x + 0.32f, y + 0.3f, x + 0.68f, y + 0.32f, 1.45f, 1.85f, 7);
    } else if (kind == 1) {
        add_box(r, x - 0.3f, y, x + 1.3f, y + 0.25f, 0.0f, 1.1f, pal);
        add_box(r, x + 0.3f, y + 0.25f, x + 0.7f, y + 0.27f, 0.0f, 0.7f, 0);
        add_box(r, x - 0.35f, y, x + 1.35f, y + 0.5f, 1.1f, 1.22f, trim);
    } else if (kind == 2) {
        add_box(r, x + 0.1f, y, x + 0.9f, y + 0.3f, 0.0f, 0.45f, pal);
        add_box(r, x + 0.12f, y + 0.1f, x + 0.2f, y + 0.18f, 0.45f, 1.1f, pal);
        add_box(r, x + 0.8f, y + 0.1f, x + 0.88f, y + 0.18f, 0.45f, 1.1f, pal);
        add_box(r, x, y, x + 1.0f, y + 0.3f, 1.1f, 1.25f, trim);
    } else if (kind == 4) {
        for (u32 i = 0; i < 5; i++) add_box(r, x + 0.15f, y, x + 0.85f, y + 0.3f, 0.3f * (float)i, 0.3f * (float)i + 0.24f, pal);
        add_box(r, x + 0.1f, y, x + 0.9f, y + 0.36f, 1.5f, 1.65f, trim);
    } else {
        add_box(r, x - 0.2f, y, x + 0.05f, y + 0.25f, 0.0f, 1.5f, pal);
        add_box(r, x + 0.95f, y, x + 1.2f, y + 0.25f, 0.0f, 1.5f, pal);
        add_box(r, x - 0.3f, y, x + 1.3f, y + 0.3f, 1.5f, 1.75f, trim);
    }
}

bool iso_hub(const World& w, const HubState& h, const HubFields& f, const HubDef& hd,
             const HubGame& g, const AsMesh* cat, u32 tick, IsoScene* s, u32 era) {
    static const float dx[4] = { 0.0f, 1.0f, 0.0f, -1.0f }, dy[4] = { -1.0f, 0.0f, 1.0f, 0.0f };   // N E S W
    s->nv = 0;
    s->ni = 0;
    s->ndraw = 0;
    mood_off(s);
    if (!iso_place(f.rw, f.rh, s)) return false;
    float back = (float)g.kitty.timer / (float)TICKS_PER_CELL;
    u32 kd = g.kitty.dir & 3u;
    float kx = (float)g.kitty.x - dx[kd] * back, ky = (float)g.kitty.y - dy[kd] * back;
    IsoRoom r = { w, s, false, false, 0, {} };
    const IsoEra* e = era >= 1 && era <= 4 ? &k_eras[era - 1] : 0;   // D291
    const bool village = e && hd.map_w, town = village && era == 4;
    const Village v = { r, hd, town ? k_town : e ? *e : k_eras[0], e ? era : 1, kx + 0.5f, ky + 0.5f };
    if (hd.map_w) {                    // the view goes with her, a little above the captions
        s->scale = VILLAGE_SCALE;
        s->ox = 8.0f - (v.kx + 0.7f) * VILLAGE_SCALE;
        s->oy = 5.0f - (v.ky + 0.7f) * VILLAGE_SCALE;
    }
    r.deep = village;
    if (town) {                        // D319: the Heart's light on the village
        s->at[0] = s->ox; s->at[1] = s->oy; s->at[2] = s->scale; s->at[3] = 2.0f;
        s->portal[2] = (float)(tick % 18000u) / 50.0f;
        hall_who(s, kx, ky);
        for (u32 y = 0; y < hd.map_h; y++)
            for (u32 x = 0; x < hd.map_w; x++)
                if (hd.map[y][x] == 'L' && r.nlamp < 24 && in_view(v, (float)x, (float)y)) { r.lamp[r.nlamp][0] = (float)x + 0.5f; r.lamp[r.nlamp++][1] = (float)y + 0.5f; }
    }
    const bool fine = town && s->fine;
    if (fine) { s->at[3] = 3.0f; fine_village(v, tick); }
    else if (village) art_village(v, tick);
    else add_ground(r, f.rw, f.rh);
    for (u32 i = 0; i < hd.place_count; i++) {
        bool open = i < g.count && g.ch[i].open;
        bool won = open && g.ch[i].won == g.ch[i].rooms;
        float x = (float)hd.place[i].x, y = (float)hd.place[i].y;
        if (village && !in_view(v, x, y)) continue;
        if (open) add_block(r, x + 0.5f, y + 0.5f, 6, 0.0f, e ? 0.06f : 0.04f, won ? 6 : 13);   // the doormat
        if (fine && i == 4) fine_heart(v, x, y, open, won);
        else if (fine) fine_place(r, i, x, y, open, won, tick);
        else if (village && i == 4) art_heart(v, x, y, open, won, tick);
        else if (e) art_building(r, i, x, y, open, won, v.e);
        else add_building(r, i, x, y, open ? 4 : 12, !open ? 12 : won ? 6 : 13);
    }
    if (hd.fred_x && (!village || in_view(v, (float)hd.fred_x, (float)hd.fred_y))) {
        float x = (float)hd.fred_x, y = (float)hd.fred_y;
        if (e) { if (fine) fine_dock(r, x, y + 1.0f); else art_dock(r, x, y + 1.0f, era); add_fred(r, x, y, tick, era); }
        else add_block(r, x + 0.5f, y + 0.5f, 4, 0.0f, 0.9f, 14);
    }
    // Residents: a step under way is drawn between its two cells.
    for (u32 i = 0; i < h.res_count; i++) {
        const HubResident& q = h.res[i];
        float x = (float)q.x + 0.5f, y = (float)q.y + 0.5f;
        if (q.mode == HUB_WALK && q.stop < q.stops && q.route[q.stop].place < f.cache.count) {
            u32 d = ff_dir(f.cache.f[q.route[q.stop].place], q.x, q.y);
            float part = (float)q.timer / (float)TICKS_PER_CELL;
            for (u32 k = 0; k < 4; k++) if (d == 1u << k) { x += dx[k] * part; y += dy[k] * part; }
        }
        if (fine) { if (in_view(v, x, y)) fine_nybble(r, x, y, bridge_z(hd, x, y), q.mode == HUB_DWELL ? 7 : 11, q.mode == HUB_WALK ? q.timer : 0, tick + i * 37u); }
        else if (e) art_nybble(r, x, y, q.mode == HUB_DWELL ? 7 : 11, q.mode == HUB_WALK ? q.timer : 0);
        else add_block(r, x, y, 3, 0.0f, 0.4f, q.mode == HUB_DWELL ? 13 : 11);
    }
    s->draw[0].first = 0;
    s->draw[0].count = s->ni;
    s->draw[0].w = 0.0f;
    s->ndraw = 1;
    if (e && !cat) add_cat(r, kx, ky, (town ? 0.03f : 0.06f) + (fine ? bridge_z(hd, kx + 0.5f, ky + 0.5f) : 0.0f), 1u << kd, k_kitty3d, tick);
    else add_actor(r, cat, kx, ky, 7, tick);
    return !r.full;
}

void iso_border(const World& w, bool recording, UiFrame* out) {
    out->nrect = 0;
    out->nquad = 0;
    u8 pal;
    if (w.player.win) pal = 6;
    else if (w.player.lose) pal = 14;
    else if (recording) pal = 5;
    else if (w.tasks.frozen) pal = 11;
    else return;
    for (int i = 0; i < 4; i++) {
        UiQuad& q = out->quads[out->nquad++];
        q.x0 = k_rects[i][0];
        q.y0 = k_rects[i][1];
        q.x1 = k_rects[i][2];
        q.y1 = k_rects[i][3];
        q.u0 = 0.0f;
        q.v0 = 0.0f;
        q.u1 = 0.0f;
        q.v1 = 0.0f;
        q.pal = pal;
        q.pad[0] = 0;
        q.pad[1] = 0;
        q.pad[2] = 0;
        out->nrect++;
    }
}
