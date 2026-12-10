// tools/goalfield.cpp — integer BFS goal-distance field (see goalfield.h).
// No floats; one FIFO queue; neighbours pushed in the fixed order N, E, S, W.
#include <cstring>
#include "goalfield.h"

namespace {

u16 g_queue[GRID_W * GRID_H];

}  // namespace

void goalfield_build(const World& w, u32 gx, u32 gy, GoalField* out) {
    std::memset(out->dist, 0xFF, sizeof out->dist);
    if (gx >= GRID_W || gy >= GRID_H || sim_wall_at(w, gx, gy)) return;
    u32 head = 0, tail = 0;
    out->dist[gy * GRID_W + gx] = 0;
    g_queue[tail++] = (u16)(gy * GRID_W + gx);
    static const i32 ndx[4] = { 0, 1, 0, -1 };    // N, E, S, W
    static const i32 ndy[4] = { -1, 0, 1, 0 };
    while (head < tail) {
        u32 c = g_queue[head++];
        u32 cx = c % GRID_W, cy = c / GRID_W;
        u16 d = out->dist[c];
        for (u32 k = 0; k < 4; k++) {
            i32 nx = (i32)cx + ndx[k];
            i32 ny = (i32)cy + ndy[k];
            if (nx < 0 || ny < 0) continue;
            if (sim_wall_at(w, (u32)nx, (u32)ny)) continue;   // also out of bounds
            u32 n = (u32)ny * GRID_W + (u32)nx;
            if (out->dist[n] != GF_UNREACHED) continue;
            out->dist[n] = (u16)(d + 1);
            g_queue[tail++] = (u16)n;
        }
    }
}

u32 goalfield_ticks(const GoalField& f, u32 x, u32 y) {
    if (x >= GRID_W || y >= GRID_H) return GF_NO_BOUND;
    u16 d = f.dist[y * GRID_W + x];
    if (d == GF_UNREACHED) return GF_NO_BOUND;
    return (u32)d * TICKS_PER_CELL;
}

u32 goalfield_room_bound(const RoomBin& rb, GoalField* scratch) {
    static World w;
    lv_world_from_room(w, rb);
    goalfield_build(w, rb.goal_x, rb.goal_y, scratch);
    return goalfield_ticks(*scratch, w.player.cell_x, w.player.cell_y);
}

u32 goalfield_check_log(const RoomBin& rb, const GoalField& f, GoalHeuristic h,
                        const u8* log, u32 n_records) {
    static World w;
    lv_world_from_room(w, rb);
    if (h(f, w.player.cell_x, w.player.cell_y) > n_records) return 1;
    for (u32 t = 0; t < n_records; t++) {
        const u8* rec = log + 4u * t;
        InputLine l;
        l.dir = rec[0];
        l.fire = rec[1];
        tick(w, l);
        if (rec[2]) verb_commit(w, (VerbId)rec[2], rec[3]);
        // h is a bound on whole-cell states only: check it where no move is
        // part-way (phase 0), the states the solver's macros stop at
        if (w.player.state == 0) {
            u32 hv = h(f, w.player.cell_x, w.player.cell_y);
            if (hv > n_records - (t + 1)) return t + 2;
        }
        if (w.player.win || w.player.lose) break;
    }
    return 0;
}
