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
              const RoomGlide* gl) {
    s->nv = 0;
    s->ni = 0;
    s->ndraw = 0;
    if (!iso_place(w_, h_, s)) return false;
    IsoRoom r = { w, s, false };
    add_ground(r, w_, h_);
    // 3. goal (pad[0], K_GOAL): block 6/8, 0 to 0.08.
    if (w.pad[0].kind == K_GOAL) {
        add_block(r, (float)w.pad[0].x + 0.5f, (float)w.pad[0].y + 0.5f, 6,
                  0.0f, 0.08f, 6);
    }
    // 4. gates with pos != 0: block 8/8, 0 to 0.7, or to 0.05 while
    // gate_open.
    for (u32 g = 0; g < MAX_GATES; g++) {
        const GateRec& gr = w.gate[g];
        if (gr.pos == 0) continue;
        u32 gx = gr.pos & 0xFFFFu;
        u32 gy = gr.pos >> 16;
        float z1 = gate_open(w, g) ? 0.05f : 0.7f;
        add_block(r, (float)gx + 0.5f, (float)gy + 0.5f, 8, 0.0f, z1, gate_pal(gr.kind));
        if (gr.kind != G_FORKJOIN || gr.count == 0) continue;
        // D281: over a join gate that asks for clones, one mark for each: green once it is there.
        u32 here = gate_clones(w, g);
        for (u32 i = 0; i < gr.count; i++) {
            float mx = (float)gx + 0.5f + ((float)i - (float)(gr.count - 1) / 2.0f) * 0.55f;
            add_block(r, mx, (float)gy + 0.5f, 3, 1.3f, 1.6f, i < here ? 6 : 14);
        }
    }
    // 5. pedestals (pad[2..9], K_PEDESTAL): block 8/8 from 0 to 0.12, then
    // on it block 6/8 from 0.12 to 0.16 — free 0, held by Kitty 7, held by
    // a clone 5.
    for (u32 i = 2; i < 10; i++) {
        const PadRec& p = w.pad[i];
        if (p.kind != K_PEDESTAL) continue;
        float cx = (float)p.x + 0.5f;
        float cy = (float)p.y + 0.5f;
        add_block(r, cx, cy, 8, 0.0f, 0.12f, 9);
        u8 inner = (p.state == 0) ? 0 : ((p.state == 1) ? 7 : 5);
        add_block(r, cx, cy, 6, 0.12f, 0.16f, inner);
    }
    // 6. requesters with id != 0: block 4/8, 0 to 0.6; resolved 0 to 0.05.
    for (u32 i = 0; i < MAX_REQUESTERS; i++) {
        const RequesterRec& q = w.req[i];
        if (q.id == 0) continue;
        bool res = (q.state & REQ_RESOLVED) != 0;
        u8 pal = res ? 3 : 11;
        add_block(r, (float)q.x + 0.5f, (float)q.y + 0.5f, 4, 0.0f,
                  res ? 0.05f : 0.6f, pal);
    }
    // 7. entities: block 6/8, 0 to 0.6, at their Q16.16 position — patrol
    // 14, else 2.
    for (u32 i = 0; i < MAX_ENTITIES; i++) {
        const Entity& e = w.ent[i];
        if (e.kind == E_NONE) continue;
        u8 pal = (e.kind == E_PATROL) ? 14 : 2;
        add_block(r, (float)e.x / 65536.0f + 0.5f, (float)e.y / 65536.0f + 0.5f,
                  6, 0.0f, 0.6f, pal);
    }
    // 8. wait lines, only with WF_LOCKS.
    if (w.head.flags & WF_LOCKS) draw_waits(r, gl);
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
        add_actor(r, cat, x, y, 5, tick);
    }
    glide_at(gl, 0, w.player.cell_x, w.player.cell_y, &x, &y);
    add_actor(r, cat, x, y, 7, tick);
    return !r.full;
}

// D282: a hub building at its cell (x, y): thin, along the cell's far edge, so Kitty stands in
// front of it. The four are a clock tower, a shop, a well and a gate, in the hub file's order.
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
    } else {
        add_box(r, x - 0.2f, y, x + 0.05f, y + 0.25f, 0.0f, 1.5f, pal);
        add_box(r, x + 0.95f, y, x + 1.2f, y + 0.25f, 0.0f, 1.5f, pal);
        add_box(r, x - 0.3f, y, x + 1.3f, y + 0.3f, 1.5f, 1.75f, trim);
    }
}

bool iso_hub(const World& w, const HubState& h, const HubFields& f, const HubDef& hd,
             const HubGame& g, const AsMesh* cat, u32 tick, IsoScene* s) {
    static const float dx[4] = { 0.0f, 1.0f, 0.0f, -1.0f }, dy[4] = { -1.0f, 0.0f, 1.0f, 0.0f };   // N E S W
    s->nv = 0;
    s->ni = 0;
    s->ndraw = 0;
    if (!iso_place(f.rw, f.rh, s)) return false;
    IsoRoom r = { w, s, false };
    add_ground(r, f.rw, f.rh);
    for (u32 i = 0; i < hd.place_count; i++) {
        bool open = i < g.count && g.ch[i].open;
        bool won = open && g.ch[i].won == g.ch[i].rooms;
        float x = (float)hd.place[i].x, y = (float)hd.place[i].y;
        if (open) add_block(r, x + 0.5f, y + 0.5f, 6, 0.0f, 0.04f, won ? 6 : 13);   // the doormat
        add_building(r, i, x, y, open ? 4 : 12, !open ? 12 : won ? 6 : 13);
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
        add_block(r, x, y, 3, 0.0f, 0.4f, q.mode == HUB_DWELL ? 13 : 11);
    }
    s->draw[0].first = 0;
    s->draw[0].count = s->ni;
    s->draw[0].w = 0.0f;
    s->ndraw = 1;
    float back = (float)g.kitty.timer / (float)TICKS_PER_CELL;
    u32 d = g.kitty.dir & 3u;
    add_actor(r, cat, (float)g.kitty.x - dx[d] * back, (float)g.kitty.y - dy[d] * back, 7, tick);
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
