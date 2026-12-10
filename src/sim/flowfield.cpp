// flowfield.cpp — M3a D105/D107. Integer only: one FIFO u16 queue, four
// neighbours in the fixed order N, E, S, W, and no floats/libm.
#include <cstring>
#include "flowfield.h"

namespace {

bool ff_passable(const World& w, u32 x, u32 y) {
    if (sim_wall_at(w, x, y)) return false;
    u32 gi = gate_at(w, x, y);
    if (gi < MAX_GATES && !gate_open(w, gi)) return false;
    return true;
}

// N, E, S, W: the same order as the DIR_* bits and the tie-break rule.
const i32 ff_dx[4] = { 0, 1, 0, -1 };
const i32 ff_dy[4] = { -1, 0, 1, 0 };
const u8  ff_bit[4] = { DIR_N, DIR_E, DIR_S, DIR_W };

bool ff_validate(const World& w, u16 ww, u16 hh, const u32* goals, u32 n) {
    (void)w;
    if (ww == 0 || hh == 0 || ww > GRID_W || hh > GRID_H) return false;
    if (n == 0 || n > FF_MAX_GOALS || !goals) return false;
    for (u32 i = 0; i < n; i++) {
        u32 gx = goals[i] & 0xFFFFu;
        u32 gy = goals[i] >> 16;
        if (gx >= (u32)ww || gy >= (u32)hh) return false;
    }
    return true;
}

}  // namespace

bool ff_build(const World& w, u16 ww, u16 hh, const u32* goals, u32 n,
              FlowField* out, u16* queue) {
    if (!out || !queue) return false;
    if (!ff_validate(w, ww, hh, goals, n)) return false;

    // Past validation the whole fixed array is defined, so a rebuilt cache is
    // byte-identical to a fresh build even outside the room rectangle.
    for (u32 i = 0; i < GRID_W * GRID_H; i++) {
        out->dist[i] = FF_UNREACHED;
        out->dir[i] = 0;
    }
    out->w = ww;
    out->h = hh;

    u32 cells = (u32)ww * (u32)hh;
    u32 head = 0, tail = 0;

    // Multi-source BFS: goals in the order given, FIFO, N, E, S, W. A goal on
    // a wall or behind a closed gate cannot be a source (wall cells stay
    // unreachable), but it is not an input error either.
    for (u32 gi = 0; gi < n; gi++) {
        u32 gx = goals[gi] & 0xFFFFu;
        u32 gy = goals[gi] >> 16;
        u32 idx = gy * (u32)ww + gx;
        if (!ff_passable(w, gx, gy)) continue;
        if (out->dist[idx] == 0) continue;
        out->dist[idx] = 0;
        queue[tail++] = (u16)idx;
    }

    while (head < tail) {
        u32 c = queue[head++];
        u32 cx = c % (u32)ww;
        u32 cy = c / (u32)ww;
        u16 d = out->dist[c];
        for (u32 k = 0; k < 4; k++) {
            i32 nx = (i32)cx + ff_dx[k];
            i32 ny = (i32)cy + ff_dy[k];
            if (nx < 0 || ny < 0 || (u32)nx >= (u32)ww || (u32)ny >= (u32)hh) continue;
            if (!ff_passable(w, (u32)nx, (u32)ny)) continue;
            u32 ni = (u32)ny * (u32)ww + (u32)nx;
            if (out->dist[ni] != FF_UNREACHED) continue;
            out->dist[ni] = (u16)(d + 1u);
            queue[tail++] = (u16)ni;
        }
    }

    // Direction pass: the neighbour with the smallest distance; ties keep the
    // first in N, E, S, W because only a strict improvement replaces `best`.
    for (u32 c = 0; c < cells; c++) {
        u16 d = out->dist[c];
        if (d == 0 || d == FF_UNREACHED) continue;
        u32 cx = c % (u32)ww;
        u32 cy = c / (u32)ww;
        u16 best = FF_UNREACHED;
        u8 bit = 0;
        for (u32 k = 0; k < 4; k++) {
            i32 nx = (i32)cx + ff_dx[k];
            i32 ny = (i32)cy + ff_dy[k];
            if (nx < 0 || ny < 0 || (u32)nx >= (u32)ww || (u32)ny >= (u32)hh) continue;
            u32 ni = (u32)ny * (u32)ww + (u32)nx;
            u16 nd = out->dist[ni];
            if (nd < best) { best = nd; bit = ff_bit[k]; }
        }
        out->dir[c] = bit;
    }
    return true;
}

u32 ff_dir(const FlowField& f, u32 x, u32 y) {
    if (x >= (u32)f.w || y >= (u32)f.h) return 0;
    u32 i = y * (u32)f.w + x;
    if (f.dist[i] == 0 || f.dist[i] == FF_UNREACHED) return 0;
    return (u32)f.dir[i] & DIR_MASK;
}

u16 ff_dist(const FlowField& f, u32 x, u32 y) {
    if (x >= (u32)f.w || y >= (u32)f.h) return FF_UNREACHED;
    return f.dist[y * (u32)f.w + x];
}

u32 ff_cache_add(FfCache& c, const World& w, u16 ww, u16 hh,
                 const u32* goals, u32 n, u16* queue) {
    if (c.count >= FF_MAX_FIELDS) return FF_MAX_FIELDS;
    if (n > FF_MAX_GOALS) return FF_MAX_FIELDS;
    // Build straight into the free slot: a FlowField is ~48 KiB, too big for
    // an AROS task stack. A refused build leaves the slot unused (count holds).
    u32 slot = c.count;
    if (!ff_build(w, ww, hh, goals, n, &c.f[slot], queue)) return FF_MAX_FIELDS;
    for (u32 i = 0; i < n; i++) c.goals[slot][i] = goals[i];
    c.n[slot] = n;
    c.count = slot + 1u;
    return slot;
}

bool ff_cache_rebuild(FfCache& c, const World& w, u16 ww, u16 hh, u16* queue) {
    bool ok = true;
    for (u32 i = 0; i < c.count; i++) {
        if (ff_build(w, ww, hh, c.goals[i], c.n[i], &c.f[i], queue)) continue;
        // A refused rebuild must not keep the old field: after a restore it
        // would belong to the discarded timeline. Empty it instead (w = h = 0,
        // so ff_dir gives 0 and ff_dist FF_UNREACHED everywhere).
        ok = false;
        FlowField& f = c.f[i];
        f.w = 0;
        f.h = 0;
        for (u32 k = 0; k < GRID_W * GRID_H; k++) {
            f.dist[k] = FF_UNREACHED;
            f.dir[k] = 0;
        }
    }
    return ok;
}
