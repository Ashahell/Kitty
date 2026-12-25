// roomview.cpp — M3w (D233/D234): the greybox room view. Pure: reads the
// World, fills a UiFrame. No platform call, no Vulkan, no allocation, no
// write to the World — the same discipline as the UI module (menu.h).
// M3x (D237) adds the preview: a second World of the module's own (a
// RoomGhost), written only inside ghost_update, never the session's.
//
// The palette indices are the renderer's 32-entry uniform (menu.h): 0 dark
// panel (floor, a free pedestal), 1 wall, 2 block, 3 resolved, 5 clone and
// the recording border, 6 goal and the win border, 7 Kitty and a held-by-Kitty
// pedestal, 8 forkjoin, 9 mutex and the pedestal base, 10 semaphore, 11
// requester, 12 panel edge, 13 wait line, 14 patrol and the lose border /
// deadlock.
#include "roomview.h"
#include "flowfield.h"

namespace {

// The frame being built: the World, the frame, the layout, and the "a quad
// did not fit" flag.
struct RoomView {
    const World& w;
    UiFrame* out;
    u32 cell, ox, oy;
    bool full;
};

// One rect. Every quad the room view builds is a rect, so nrect tracks
// nquad; rects (PIPE_UI) ignore the UVs, which stay zero.
bool add_rect(RoomView& v, float x0, float y0, float x1, float y1, u8 pal) {
    if (v.out->nquad >= UI_QUAD_MAX) { v.full = true; return false; }
    UiQuad& q = v.out->quads[v.out->nquad++];
    q.x0 = x0; q.y0 = y0; q.x1 = x1; q.y1 = y1;
    q.u0 = 0.0f; q.v0 = 0.0f; q.u1 = 0.0f; q.v1 = 0.0f;
    q.pal = pal;
    q.pad[0] = 0; q.pad[1] = 0; q.pad[2] = 0;
    v.out->nrect++;
    return true;
}

// A mark of n/8: a centred square n/8 of a cell wide, in floats, with no
// rounding. (cx, cy) is the mark's centre in logical pixels.
bool add_mark(RoomView& v, float cx, float cy, u32 n, u8 pal) {
    float m = (float)v.cell * ((float)n / 8.0f);
    float x0 = cx - m * 0.5f;
    float y0 = cy - m * 0.5f;
    return add_rect(v, x0, y0, x0 + m, y0 + m, pal);
}

// The centre of cell (gx, gy) in logical pixels.
float ccx(const RoomView& v, u32 gx) {
    return (float)(v.ox + gx * v.cell) + (float)v.cell * 0.5f;
}
float ccy(const RoomView& v, u32 gy) {
    return (float)(v.oy + gy * v.cell) + (float)v.cell * 0.5f;
}

// A Q16.16 position (entities) in logical pixels: the fractional cell plus
// the half cell, so a position on a whole cell lands on that cell's centre.
float fpx(i32 q16, u32 origin, u32 cell) {
    return (float)origin + ((float)q16 / 65536.0f) * (float)cell + (float)cell * 0.5f;
}

// A glide position: the same, on whole pixels past the half cell, so nothing blurs.
float gpx(float at, u32 origin, u32 cell) {
    return (float)(origin + (u32)(at * (float)cell + 0.5f)) + (float)cell * 0.5f;
}

// Row by row, one rect for each horizontal run of wall cells.
void draw_walls(RoomView& v, u32 w, u32 h) {
    for (u32 y = 0; y < h; y++) {
        u32 x = 0;
        while (x < w) {
            if (!sim_wall_at(v.w, x, y)) { x++; continue; }
            u32 x0 = x;
            while (x < w && sim_wall_at(v.w, x, y)) x++;
            float rx0 = (float)(v.ox + x0 * v.cell);
            float rx1 = (float)(v.ox + x * v.cell);
            float ry0 = (float)(v.oy + y * v.cell);
            if (!add_rect(v, rx0, ry0, rx1, ry0 + (float)v.cell, 1)) return;
        }
    }
}

u8 gate_pal(u32 kind) {
    if (kind == G_SEMA) return 10;
    if (kind == G_MUTEX) return 9;
    if (kind == G_REQUESTER) return 11;
    return 8;   // G_FORKJOIN
}

// The wait lines (D233 table row 10), only with WF_LOCKS: for each
// lock_waits entry, from the waiter's cell centre to the holder's — a
// 2-pixel-thick horizontal rect at the waiter's y, then a vertical one at
// the holder's x, each reaching 1 pixel past both ends; a rect is left out
// when that distance is 0. Palette 13, all 14 when lock_deadlock.
void draw_waits(RoomView& v, const RoomGlide* gl) {
    LockWait waits[MAX_CLONES];
    u32 n = lock_waits(v.w, waits, MAX_CLONES);
    if (n == 0) return;
    u8 pal = lock_deadlock(v.w) ? 14 : 13;
    for (u32 i = 0; i < n; i++) {
        u32 wc = waits[i].waiter - 2;                 // the waiter is a clone
        if (wc >= MAX_CLONES) continue;
        float wx = ccx(v, v.w.clone[wc].cur_x);
        float wy = ccy(v, v.w.clone[wc].cur_y);
        float hx, hy;
        u32 holder = waits[i].holder;                 // 1 = Kitty, 2 + c = clone c
        if (holder == 1) {
            glide_at(gl, 0, v.w.player.cell_x, v.w.player.cell_y, &hx, &hy);
            hx = gpx(hx, v.ox, v.cell);
            hy = gpx(hy, v.oy, v.cell);
        } else if (holder >= 2 && holder - 2 < MAX_CLONES) {
            u32 hc = holder - 2;
            glide_at(gl, 1 + hc, v.w.clone[hc].cur_x, v.w.clone[hc].cur_y, &hx, &hy);
            hx = gpx(hx, v.ox, v.cell);
            hy = gpx(hy, v.oy, v.cell);
        } else {
            continue;
        }
        if (wx != hx) {
            float x0 = (wx < hx ? wx : hx) - 1.0f;
            float x1 = (wx < hx ? hx : wx) + 1.0f;
            if (!add_rect(v, x0, wy - 1.0f, x1, wy + 1.0f, pal)) return;
        }
        if (wy != hy) {
            float y0 = (wy < hy ? wy : hy) - 1.0f;
            float y1 = (wy < hy ? hy : wy) + 1.0f;
            if (!add_rect(v, hx - 1.0f, y0, hx + 1.0f, y1, pal)) return;
        }
    }
}

// D281: above a join gate that asks for clones, one mark for each: green once it is there.
// D293: above a semaphore with an exit pad, one for each place: green while it is free.
void draw_counts(RoomView& v) {
    for (u32 g = 0; g < MAX_GATES; g++) {
        const GateRec& gr = v.w.gate[g];
        if (gr.pos == 0) continue;
        u32 n = gr.kind == G_FORKJOIN ? gr.count : sema_places(v.w, g);      // D293: its places
        u32 here = n == 0 ? 0 : gr.kind == G_FORKJOIN ? gate_clones(v.w, g) : gr.count;
        float x = ccx(v, gr.pos & 0xFFFFu) - (float)n * 3.0f + 1.0f;
        float y = (float)(v.oy + (gr.pos >> 16) * v.cell) - 6.0f;
        for (u32 i = 0; i < n; i++, x += 6.0f) add_rect(v, x, y, x + 4.0f, y + 4.0f, i < here ? 6 : 14);
    }
}

// The border (D233 table row 11): win, else lose, else recording, else
// none. Four rects from 4 to 1 pixels outside the room: top and bottom over
// the full width with corners, then left and right between them.
void draw_border(RoomView& v, u32 w, u32 h, bool recording) {
    u8 pal;
    if (v.w.player.win) pal = 6;
    else if (v.w.player.lose) pal = 14;
    else if (recording) pal = 5;
    else if (v.w.tasks.frozen) pal = 11;
    else return;
    float rx0 = (float)v.ox - 4.0f;
    float rx1 = (float)(v.ox + w * v.cell) + 4.0f;
    float ry0 = (float)v.oy - 4.0f;
    float ry1 = (float)(v.oy + h * v.cell) + 4.0f;
    float by0 = (float)(v.oy + h * v.cell) + 1.0f;
    add_rect(v, rx0, ry0, rx1, (float)v.oy - 1.0f, pal);            // top
    add_rect(v, rx0, by0, rx1, ry1, pal);                           // bottom
    add_rect(v, rx0, (float)v.oy - 1.0f, (float)v.ox - 1.0f, by0, pal);   // left
    add_rect(v, (float)(v.ox + w * v.cell) + 1.0f, (float)v.oy - 1.0f,
             rx1, by0, pal);                                        // right
}

}  // namespace

bool room_layout(u32 w, u32 h, RoomLayout* out) {
    if (w == 0 || h == 0 || w > GRID_W || h > GRID_H) return false;
    u32 cell = 300 / w;
    u32 ch = 236 / h;
    if (ch < cell) cell = ch;
    if (24 < cell) cell = 24;
    if (cell < 4) return false;
    out->cell = cell;
    out->ox = (320 - w * cell) / 2;
    out->oy = (256 - h * cell) / 2;
    return true;
}

u32 room_quads_max(const World& w, u32 w_, u32 h_) {
    u32 runs = 0;
    for (u32 y = 0; y < h_; y++) {
        u32 x = 0;
        while (x < w_) {
            if (!sim_wall_at(w, x, y)) { x++; continue; }
            runs++;
            while (x < w_ && sim_wall_at(w, x, y)) x++;
        }
    }
    u32 n = 1 + runs + 1 + 1 + 4;   // floor, wall runs, goal, Kitty, border
    u32 gates = 0, reqs = 0, seals = 0, ents = 0, peds = 0, forkjoin = 0;
    for (u32 g = 0; g < MAX_GATES; g++) {
        if (w.gate[g].pos == 0) continue;
        gates++;
        if (w.gate[g].kind == G_FORKJOIN) { forkjoin = 1; gates += w.gate[g].count; }   // D281: the marks
        gates += sema_places(w, g);
    }
    // M3x D239: a cancelled requester seals its cell with a wall; the seal
    // adds at most one wall run, so one more quad per sealed requester.
    for (u32 i = 0; i < MAX_REQUESTERS; i++) {
        if (w.req[i].id == 0) continue;
        reqs++;
        if (w.req[i].seal != 0) seals++;
    }
    for (u32 i = 0; i < MAX_ENTITIES; i++) if (w.ent[i].kind != E_NONE) ents++;
    for (u32 i = 2; i < 10; i++) if (w.pad[i].kind == K_PEDESTAL || w.pad[i].kind == K_LEAVE || w.pad[i].kind == K_FORKPAD || w.pad[i].kind == K_NODE) peds++;
    n += gates + reqs + ents + 2 * peds + seals;
    if (forkjoin) n += MAX_CLONES;
    if (forkjoin && (w.head.flags & WF_LOCKS)) n += 2 * MAX_CLONES;
    return n;
}

bool room_frame(const World& w, u32 w_, u32 h_, bool recording, UiFrame* out,
                const RoomGlide* gl) {
    out->nrect = 0;
    out->nquad = 0;
    RoomLayout lay;
    if (!room_layout(w_, h_, &lay)) return false;
    RoomView v = { w, out, lay.cell, lay.ox, lay.oy, false };
    // 1. floor: one rect over the whole room
    add_rect(v, (float)v.ox, (float)v.oy,
             (float)(v.ox + w_ * v.cell), (float)(v.oy + h_ * v.cell), 0);
    // 2. walls
    draw_walls(v, w_, h_);
    // 3. goal (pad[0], K_GOAL): mark 6/8
    if (v.w.pad[0].kind == K_GOAL) {
        add_mark(v, ccx(v, v.w.pad[0].x), ccy(v, v.w.pad[0].y), 6, 6);
    }
    // 4. gates with pos != 0: mark 8/8 closed, 2/8 open (gate_open)
    for (u32 g = 0; g < MAX_GATES; g++) {
        const GateRec& gr = v.w.gate[g];
        if (gr.pos == 0) continue;
        u32 gx = gr.pos & 0xFFFFu;
        u32 gy = gr.pos >> 16;
        bool open = gate_open(v.w, g);
        add_mark(v, ccx(v, gx), ccy(v, gy), open ? 2 : 8, gate_pal(gr.kind));
    }
    // 5. pedestals (pad[2..9], K_PEDESTAL): mark 8/8, then mark 6/8 on it —
    // free 0, held by Kitty 7, held by a clone 5
    for (u32 i = 2; i < 10; i++) {
        const PadRec& p = v.w.pad[i];
        if (p.kind == K_NODE) {                          // D300: a light plate, dark keys
            add_mark(v, ccx(v, p.x), ccy(v, p.y), 7, 13);
            add_mark(v, ccx(v, p.x), ccy(v, p.y), 5, v.w.tasks.frozen ? 7 : 0);
            continue;
        }
        if (p.kind == K_LEAVE || p.kind == K_FORKPAD) {   // D293, D294: a plate of the gate's colour
            add_mark(v, ccx(v, p.x), ccy(v, p.y), 7, p.kind == K_LEAVE ? 10 : 8);
            add_mark(v, ccx(v, p.x), ccy(v, p.y), 5, p.state == 0 ? 0 : (p.state & 1u) ? 7 : 5);
            continue;
        }
        if (p.kind != K_PEDESTAL) continue;
        add_mark(v, ccx(v, p.x), ccy(v, p.y), 8, 9);
        u8 inner = (p.state == 0) ? 0 : ((p.state == 1) ? 7 : 5);
        add_mark(v, ccx(v, p.x), ccy(v, p.y), 6, inner);
    }
    // 6. requesters with id != 0: mark 4/8, resolved 3
    for (u32 i = 0; i < MAX_REQUESTERS; i++) {
        const RequesterRec& q = v.w.req[i];
        if (q.id == 0) continue;
        u8 pal = (q.state & REQ_RESOLVED) ? 3 : 11;
        add_mark(v, ccx(v, q.x), ccy(v, q.y), 4, pal);
    }
    // 7. entities: mark 6/8 at their Q16.16 position — block 2, patrol 14
    for (u32 i = 0; i < MAX_ENTITIES; i++) {
        const Entity& e = v.w.ent[i];
        if (e.kind == E_NONE) continue;
        u8 pal = e.kind == E_PATROL ? 14 : e.kind == E_BOSS ? 13 : 2;
        add_mark(v, fpx(e.x, v.ox, v.cell), fpx(e.y, v.oy, v.cell), 6, pal);
    }
    // 8. active clones: mark 5/8 at cur_x, cur_y
    for (u32 i = 0; i < MAX_CLONES; i++) {
        const CloneRec& c = v.w.clone[i];
        if (!c.active) continue;
        float x, y;
        glide_at(gl, 1 + i, c.cur_x, c.cur_y, &x, &y);
        add_mark(v, gpx(x, v.ox, v.cell), gpx(y, v.oy, v.cell), 5, 5);
    }
    // 9. Kitty: mark 4/8 at cell_x, cell_y
    float kx, ky;
    glide_at(gl, 0, v.w.player.cell_x, v.w.player.cell_y, &kx, &ky);
    add_mark(v, gpx(kx, v.ox, v.cell), gpx(ky, v.oy, v.cell), 4, 7);
    // 10. wait lines, only with WF_LOCKS
    if (v.w.head.flags & WF_LOCKS) draw_waits(v, gl);
    draw_counts(v);
    // 11. border
    draw_border(v, w_, h_, recording);
    return !v.full;
}

// D293: the direction clone c waits in, before a gate with no free place, or 0.
static u32 clone_waits(const World& w, const ForkRec* forks, u32 c) {
    const CloneRec& r = w.clone[c];
    if (!r.active || r.cursor == 0 || r.cursor >= r.length || r.cursor >= FORK_TICKS) return 0;
    u32 dir = forks[c].input[r.cursor][0];
    return sema_waits(w, 1 + c, r.cur_x, r.cur_y, dir) ? dir : 0;
}

void glide_step(RoomGlide& g, const World& w, const ForkRec* forks) {
    for (u32 i = 0; i <= MAX_CLONES; i++) {
        u32 cx = w.player.cell_x, cy = w.player.cell_y, phase = w.player.state, dir = w.player.dir;
        float queue = 0.0f;
        if (i) {
            const CloneRec& c = w.clone[i - 1];
            if (!c.active) { g.on[i] = false; g.dir[i] = 0; continue; }
            cx = c.cur_x;
            cy = c.cur_y;
            bool runs = c.cursor > 0 && c.cursor < c.length && c.cursor <= FORK_TICKS;
            phase = runs ? c.pad0 : 0;
            dir = runs ? forks[i - 1].input[c.cursor - 1][0] : 0;
            // D293: one that waits for a place stands before the gate, not halfway in it.
            // D301: and those that wait with her for the same gate stand in line behind her.
            if (u32 at_gate = clone_waits(w, forks, i - 1)) {
                phase = 0;
                dir = at_gate;
                u32 bx = cx + ((dir & DIR_W) ? 1u : 0u) - ((dir & DIR_E) ? 1u : 0u);
                u32 by = cy + ((dir & DIR_N) ? 1u : 0u) - ((dir & DIR_S) ? 1u : 0u);
                for (u32 k = 0; k + 1 < i && !sim_wall_at(w, bx, by); k++) {
                    if (w.clone[k].cur_x == cx && w.clone[k].cur_y == cy && clone_waits(w, forks, k) == dir) queue += 0.55f;
                }
                if (queue > 1.1f) queue = 1.1f;
            }
        }
        if (dir) g.dir[i] = (u8)dir;
        float part = (float)phase / (float)TICKS_PER_CELL - queue;
        float to[2] = { (float)cx, (float)cy };
        if (dir & DIR_E) to[0] += part;
        if (dir & DIR_W) to[0] -= part;
        if (dir & DIR_S) to[1] += part;
        if (dir & DIR_N) to[1] -= part;
        float* at[2] = { &g.x[i], &g.y[i] };
        for (u32 k = 0; k < 2; k++) {
            float d = to[k] - *at[k];
            // A step is 1/8 a tick, so walking follows exactly. A step that was given up
            // slides back; farther than a cell is a jump to another place.
            if (!g.on[i] || d > 1.5f || d < -1.5f) *at[k] = to[k];
            else *at[k] += d > 0.2f ? 0.2f : d < -0.2f ? -0.2f : d;
        }
        g.on[i] = true;
    }
}

void room_keys(const PlatEvent* ev, u32 count, EventSink* out) {
    for (u32 i = 0; i < count; i++) {
        const PlatEvent& e = ev[i];
        if (e.kind != PEV_KEY) continue;
        u8 bit = 0;
        if (e.a == PLK_UP) bit = (u8)DIR_N;
        else if (e.a == PLK_DOWN) bit = (u8)DIR_S;
        else if (e.a == PLK_LEFT) bit = (u8)DIR_W;
        else if (e.a == PLK_RIGHT) bit = (u8)DIR_E;
        else if (e.a == PLK_FIRE) {
            sink_push(out, PEV_FIRE, e.b ? 1u : 0u, 0);
            continue;
        } else {
            continue;   // everything else is dropped
        }
        sink_push(out, PEV_DIR, bit, e.b);
    }
}

// M3x (D237): the preview. While a recording is open, the engine draws the
// preview's World — a copy of the room at the fork moment in which the
// clone acts out the lines recorded so far, Kitty standing still. The
// Session and its World are never written here; g.w is the preview's own
// copy, and the lines come from the session's record (read-only).
void ghost_update(RoomGhost& g, const World& w, ForkRec* forks,
                  u32 slot, u32 len, u32 id, bool recording) {
    if (!recording || slot >= MAX_CLONES) { g.on = false; return; }
    if (!g.on || g.id != id || g.slot != slot || len < g.len) {
        g.w = w;
        g.len = 0;
        g.on = true;
        g.slot = slot;
        g.id = id;
        sim_clone_spawn(g.w, slot, w.head.tick, FORK_TICKS,
                        (i32)(w.player.cell_x << 16), (i32)(w.player.cell_y << 16));
    }
    while (g.len < len) {
        g.len++;
        // Feed every active clone its line at its cursor, as the session's
        // feed_clones does, then tick with an idle line: Kitty stands still.
        for (u32 i = 0; i < MAX_CLONES; i++) {
            CloneRec& c = g.w.clone[i];
            if (!c.active || c.cursor >= c.length) continue;
            InputLine in;
            fork_read(forks[i], c.cursor, in);
            sim_clone_feed(g.w, i, in);
        }
        InputLine idle = { 0, 0 };
        tick(g.w, idle);
        g.w.player.lose = 0;   // her death in the preview means nothing
    }
}

// M4e (D250): room_retry's rule for any key. A held key arrives as
// repeated presses with no release between them, so *down keeps the press
// state: a press while *down is false is the one that counts, and a
// release makes the next press count again.
bool room_press(const PlatEvent* ev, u32 count, u8 plk, bool* down) {
    bool hit = false;
    for (u32 i = 0; i < count; i++) {
        const PlatEvent& e = ev[i];
        if (e.kind != PEV_KEY || e.a != plk) continue;
        if (e.b) {
            if (!*down) hit = true;
            *down = true;
        } else {
            *down = false;
        }
    }
    return hit;
}

// M3x (D238): R starts the room again — room_press's rule for the retry
// key, so a held key counts once.
bool room_retry(const PlatEvent* ev, u32 count, bool* down) {
    return room_press(ev, count, PLK_RETRY, down);
}
