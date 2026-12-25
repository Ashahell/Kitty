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

namespace {

// The room being built: the World, the scene, and the "something did not
// fit" flag.
struct IsoRoom {
    const World& w;
    IsoScene* s;
    bool full;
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
    v.c[0] = pal;
    v.c[1] = shade;
    v.c[2] = 0;
    v.c[3] = 0;
    v.uv[0] = 0.0f;
    v.uv[1] = 0.0f;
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

// D295, the SMP Heart (era 5): "every earlier look at once, one per region of the screen" (GDD
// v3 3.2). The room is cut in four along x: Kickstart blue, Workbench grey, the foundry's
// brown and the garden's green, with the foundry's shapes.
constexpr IsoEra k_heart[4] = {
    { 12, 16, 16, 235, 205, 16, 13, 17, 17, 17, 0, 0 },
    { 19, 18, 18, 235, 205, 18, 13, 19, 19, 13, 0, 0 },
    { 12, 20, 20, 235, 205, 21, 20, 21, 20, 7, 0, 0 },
    { 23, 22, 22, 235, 205, 23, 22, 22, 23, 7, 0, 0 },
};

// The era of the cells in column x.
const IsoEra& era_at(const IsoEra& e, u32 x, u32 w_) { return &e == k_heart ? k_heart[x * 4u / w_] : e; }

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
void art_floor(IsoRoom& r, u32 w_, u32 h_, const IsoEra& all, bool garden) {
    for (u32 y = 0; y < h_; y++) {
        for (u32 x = 0; x < w_; x++) {
            const IsoEra& e = era_at(all, x, w_);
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
    if (&all != k_heart) {
        add_top(r, 0.0f, 0.0f, (float)w_, (float)h_, 0.0f, all.seam, garden ? 235 : 255);
        return;
    }
    for (u32 x0 = 0, x = 1; x <= w_; x++) {   // a region's own ground, and a bright line where two meet
        if (x < w_ && x * 4u / w_ == x0 * 4u / w_) continue;
        add_top(r, (float)x0, 0.0f, (float)x, (float)h_, 0.0f, era_at(all, x0, w_).seam, 255);
        for (u32 y = 0; x < w_ && y < h_; y++) {
            if (!sim_wall_at(r.w, x, y) && !sim_wall_at(r.w, x - 1, y))
                add_top(r, (float)x - 0.04f, (float)y, (float)x + 0.04f, (float)y + 1.0f, 0.025f, 7, 255);
        }
        x0 = x;
    }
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
            if (sim_wall_at(r.w, x, y)) art_wall(r, x, y, w_, h_, era_at(e, x, w_), garden);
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

// The hub's far side: a row of houses, two cells each, on the walls at y 0 (ax) and x 0.
void art_houses(IsoRoom& r, bool ax, u32 n, const IsoEra& e) {
    for (u32 u = 1; u + 1 < n; u += 2) {
        u32 k = u / 2u + (ax ? 0u : 2u);
        float c = (float)u, h = 0.8f + 0.18f * (float)(k * 3u % 4u);
        float cx = ax ? c : 0.0f, cy = ax ? 0.0f : c;
        u8 wall = (k & 1u) ? e.cap : e.wall, roof = (k % 3u) ? e.roof_a : e.roof_b;
        run_box(r, ax, cx, cy, 0.04f, 1.96f, 0.1f, 1.0f, 0.0f, h, wall);
        add_roof(r, ax, cx, cy, 0.0f, 2.0f, 0.0f, 1.12f, h, h + 0.62f, roof);
        run_box(r, ax, cx, cy, 0.3f, 0.5f, 0.3f, 0.5f, h, h + 0.8f, 3);
        run_box(r, ax, cx, cy, 0.84f, 1.16f, 1.0f, 1.03f, 0.0f, 0.5f, e.trim);
        for (u32 i = 0; i < 2; i++) {
            float a = i ? 1.4f : 0.3f;
            run_box(r, ax, cx, cy, a, a + 0.3f, 1.0f, 1.02f, 0.3f, 0.58f, 7);
            run_box(r, ax, cx, cy, a - 0.04f, a + 0.34f, 1.0f, 1.05f, 0.24f, 0.3f, e.trim);
        }
    }
}

// The hub's ground: paving with a floppy disk laid in it, the houses, and a kerb with lamps.
void art_hub_ground(IsoRoom& r, u32 w_, u32 h_, const IsoEra& e, bool garden) {
    for (u32 y = 0; y < h_; y++) {
        for (u32 x = 0; x < w_; x++) {
            float fx = (float)x, fy = (float)y;
            if (!sim_wall_at(r.w, x, y)) {
                bool lawn = garden && (x == 1 || y == 1 || x + 2 == w_ || y + 2 == h_), odd = ((x + y) & 1u) != 0;
                float in = lawn ? 0.0f : 0.03f;
                add_top(r, fx + in, fy + in, fx + 1.0f - in, fy + 1.0f - in, 0.02f,
                        garden && !lawn ? e.wall : odd ? e.floor_a : e.floor_b, odd ? e.fa : e.fb);
            } else if ((x > 0 && y > 0) || (y == 0 && x + 1 == w_ && w_ % 2u == 0) || (x == 0 && y + 1 == h_ && h_ % 2u == 0)) {
                add_box(r, fx, fy, fx + 1.0f, fy + 1.0f, 0.0f, 0.12f, e.wall);
                add_slab(r, fx, fy, fx + 1.0f, fy + 1.0f, 0.12f, 0.18f, 0.12f, e.cap);
                if ((x + y) % 4u != 1) continue;
                add_block(r, fx + 0.5f, fy + 0.5f, 1, 0.18f, 0.7f, e.trim);
                add_block(r, fx + 0.5f, fy + 0.5f, 3, 0.7f, 0.88f, 7);
                add_slab(r, fx + 0.28f, fy + 0.28f, fx + 0.72f, fy + 0.72f, 0.88f, 0.98f, 0.16f, e.trim);
            }
        }
    }
    art_houses(r, true, w_, e);
    art_houses(r, false, h_, e);
    float cx = (float)w_ / 2.0f, cy = (float)h_ / 2.0f;
    add_top(r, cx - 1.5f, cy - 1.5f, cx + 1.5f, cy + 1.5f, 0.03f, garden ? 8 : e.trim, 225);
    add_top(r, cx - 0.8f, cy - 1.5f, cx + 0.8f, cy - 0.5f, 0.04f, 2, 225);
    add_top(r, cx + 0.2f, cy - 1.35f, cx + 0.55f, cy - 0.65f, 0.05f, 12, 235);
    add_top(r, cx - 1.1f, cy + 0.1f, cx + 1.1f, cy + 1.5f, 0.04f, 13, 235);
    for (u32 i = 0; i < 3; i++)
        add_top(r, cx - 0.9f, cy + 0.4f + 0.3f * (float)i, cx + 0.9f, cy + 0.48f + 0.3f * (float)i, 0.05f, garden ? 3 : e.detail, 235);
    add_top(r, 0.0f, 0.0f, (float)w_, (float)h_, 0.0f, e.seam, 255);
}

// The hub's five places with artwork: the plain ones' sizes and spots. A closed one is dark.
void art_building(IsoRoom& r, u32 kind, float x, float y, bool open, bool won, const IsoEra& e) {
    u8 body = open ? 4 : 3, trim = !open ? 12 : won ? 6 : 13, lit = open ? 7 : 12, roof = open ? e.roof_a : 12;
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
    } else if (kind == 4) {   // the SMP Heart: a column of five cores with a heart on it
        add_box(r, x + 0.02f, y - 0.14f, x + 0.98f, y + 0.42f, 0.0f, 0.16f, open ? 2 : 12);
        for (u32 i = 0; i < 5; i++) {
            float z = 0.16f + 0.3f * (float)i;
            add_box(r, x + 0.24f, y - 0.02f, x + 0.76f, y + 0.3f, z, z + 0.06f, open ? 10 : 12);
            add_box(r, x + 0.14f, y - 0.08f, x + 0.86f, y + 0.36f, z + 0.06f, z + 0.3f, body);
        }
        add_box(r, x + 0.08f, y - 0.12f, x + 0.92f, y + 0.4f, 1.66f, 1.74f, trim);
        static const float heart[5][3] = { { 0.0f, 0.07f, 0.0f }, { 0.0f, 0.14f, 0.09f }, { 0.0f, 0.21f, 0.18f }, { 0.0f, 0.25f, 0.27f }, { 0.13f, 0.1f, 0.36f } };
        for (u32 i = 0; i < 5; i++) {       // rows of it, the top one in two halves
            for (u32 k = 0; k < (i == 4 ? 2u : 1u); k++) {
                float m = x + 0.5f + (k ? 1.4f * heart[i][0] : -1.4f * heart[i][0]), z = 1.78f + 1.2f * heart[i][2];
                add_box(r, m - 1.4f * heart[i][1], y + 0.05f, m + 1.4f * heart[i][1], y + 0.25f, z, z + 0.108f, open ? 14 : 12);
            }
        }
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
struct Cat { IsoRoom& r; float x, y, z, fx, fy; };

// One level of a part: its middle, its half sizes, and how much of the corners is cut off.
struct Ring { float f, s, z, hf, hs, c; };

// A face, counted round as its outside shows it; left out when the camera sees its back. The
// shade follows the way it points, as the boxes have it: top 235, left 195, right 150.
void cat_face(Cat& k, const float a[4][3], u8 pal) {
    float c[4][3], u[3], v[3];
    for (u32 i = 0; i < 4; i++) {
        c[i][0] = k.x + a[i][0] * k.fx - a[i][1] * k.fy;
        c[i][1] = k.y + a[i][0] * k.fy + a[i][1] * k.fx;
        c[i][2] = k.z + a[i][2];
    }
    for (u32 i = 0; i < 3; i++) { u[i] = c[2][i] - c[0][i]; v[i] = c[3][i] - c[1][i]; }
    float nx = u[1] * v[2] - u[2] * v[1], ny = u[2] * v[0] - u[0] * v[2], nz = u[0] * v[1] - u[1] * v[0];
    if (nx + ny + 0.8944f * nz <= 0.0000001f) return;     // the camera of rv_build_vp
    float xx = nx * nx, yy = ny * ny, zz = nz * nz;
    float sh = (xx * (nx > 0.0f ? 150.0f : 100.0f) + yy * (ny > 0.0f ? 195.0f : 115.0f) +
                zz * (nz > 0.0f ? 235.0f : 90.0f)) / (xx + yy + zz);
    add_face(k.r, c, pal, (u8)sh);
}

// The skin between levels, side by side: bit i of `sides` is side i, 0 the front, then round
// by her +s side; 4 is the back. The last level gets a lid when it has a size.
void cat_part(Cat& k, const Ring* g, u32 n, u8 pal, u32 sides = 0xFF) {
    float p[2][8][3];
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
            cat_face(k, c, pal);
        }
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
    const float c[4][3] = { { f, s0, lo0 }, { f, s1, lo1 }, { f, s1, hi1 }, { f, s0, hi0 } };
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
    // A bob: down to her chin behind her cheeks, and a fringe swept to one side above her eyes.
    const Ring bob[3] = { { -0.12f, 0.0f, 0.8f + up, 0.13f, 0.225f, 0.07f }, { -0.09f, 0.0f, 0.9f + up, 0.17f, 0.265f, 0.08f },
                          { -0.05f, 0.0f, 1.1f + up, 0.18f, 0.25f, 0.08f } };
    cat_part(k, bob, 3, look.hair);
    const Ring crown[3] = { { -0.02f, 0.0f, 1.09f + up, 0.24f, 0.265f, 0.08f }, { -0.01f, 0.0f, 1.19f + up, 0.18f, 0.21f, 0.07f },
                            { -0.03f, 0.0f, 1.26f + up, 0.09f, 0.11f, 0.04f } };
    cat_part(k, crown, 3, look.hair);
    cat_patch(k, 0.226f, -0.18f, 0.1f, 1.02f + up, 1.1f + up, 1.1f + up, 1.1f + up, look.hair);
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
    if (!iso_place(w_, h_, s)) return false;
    IsoRoom r = { w, s, false };
    const IsoEra* e = era == 5 ? k_heart : era >= 1 && era <= 4 ? &k_eras[era - 1] : 0;   // D291, D295
    if (e) art_walls(r, w_, h_, *e, era == 4);
    else add_ground(r, w_, h_);
    // 3. goal (pad[0], K_GOAL): block 6/8, 0 to 0.08.
    if (w.pad[0].kind == K_GOAL) {
        if (e) art_goal(r, (float)w.pad[0].x + 0.5f, (float)w.pad[0].y + 0.5f);
        else add_block(r, (float)w.pad[0].x + 0.5f, (float)w.pad[0].y + 0.5f, 6,
                  0.0f, 0.08f, 6);
    }
    u32 locks = 0, lock_no[MAX_GATES] = {};     // D297: numbered in the file's order
    for (u32 g = 0; g < MAX_GATES; g++) {
        if (w.gate[g].kind == G_MUTEX && w.pad[2 + g].kind == K_PEDESTAL) lock_no[g] = ++locks;
    }
    bool numbers = e == k_heart && locks > 1;
    // 4. gates with pos != 0: block 8/8, 0 to 0.7, or to 0.05 while
    // gate_open.
    for (u32 g = 0; g < MAX_GATES; g++) {
        const GateRec& gr = w.gate[g];
        if (gr.pos == 0) continue;
        u32 gx = gr.pos & 0xFFFFu;
        u32 gy = gr.pos >> 16;
        float z1 = gate_open(w, g) ? 0.05f : 0.7f;
        if (e) art_gate(r, gx, gy, gr.kind, gate_open(w, g), era_at(*e, gx, w_).cap);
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
        if (e) { art_entity(r, ex, ey, en.kind == E_PATROL); continue; }
        u8 pal = (en.kind == E_PATROL) ? 14 : 2;
        add_block(r, ex, ey, 6, 0.0f, 0.6f, pal);
    }
    // 8. wait lines, only with WF_LOCKS.
    if (w.head.flags & WF_LOCKS) draw_waits(r, gl);
    if (e) art_floor(r, w_, h_, *e, era == 4);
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
        u32 dir = gl && gl->on[1 + c] ? gl->dir[1 + c] : w.clone[c].pad1 & DIR_MASK;
        if (e && !cat) add_cat(r, x, y, cat_floor(w, x, y), dir, look, tick);
        else add_actor(r, cat, x, y, 5, tick);
    }
    glide_at(gl, 0, w.player.cell_x, w.player.cell_y, &x, &y);
    if (e && !cat) add_cat(r, x, y, cat_floor(w, x, y), gl && gl->on[0] ? gl->dir[0] : w.player.dir, k_kitty3d, tick);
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
    if (!iso_place(f.rw, f.rh, s)) return false;
    IsoRoom r = { w, s, false };
    const IsoEra* e = era >= 1 && era <= 4 ? &k_eras[era - 1] : 0;   // D291
    if (e) art_hub_ground(r, f.rw, f.rh, *e, era == 4);
    else add_ground(r, f.rw, f.rh);
    for (u32 i = 0; i < hd.place_count; i++) {
        bool open = i < g.count && g.ch[i].open;
        bool won = open && g.ch[i].won == g.ch[i].rooms;
        float x = (float)hd.place[i].x, y = (float)hd.place[i].y;
        if (open) add_block(r, x + 0.5f, y + 0.5f, 6, 0.0f, e ? 0.06f : 0.04f, won ? 6 : 13);   // the doormat
        if (e) art_building(r, i, x, y, open, won, *e);
        else add_building(r, i, x, y, open ? 4 : 12, !open ? 12 : won ? 6 : 13);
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
        if (e) art_nybble(r, x, y, q.mode == HUB_DWELL ? 7 : 11, q.mode == HUB_WALK ? q.timer : 0);
        else add_block(r, x, y, 3, 0.0f, 0.4f, q.mode == HUB_DWELL ? 13 : 11);
    }
    s->draw[0].first = 0;
    s->draw[0].count = s->ni;
    s->draw[0].w = 0.0f;
    s->ndraw = 1;
    float back = (float)g.kitty.timer / (float)TICKS_PER_CELL;
    u32 d = g.kitty.dir & 3u;
    float kx = (float)g.kitty.x - dx[d] * back, ky = (float)g.kitty.y - dy[d] * back;
    if (e && !cat) add_cat(r, kx, ky, 0.06f, 1u << d, k_kitty3d, tick);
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
