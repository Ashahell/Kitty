#pragma once
#include "sim_types.h"

// D286: where Kitty (0) and the clones (1 + slot) are drawn, in cells: gliding from cell to
// cell with the step's phase. Only the picture; the World keeps whole cells. Entities have
// their own Q16.16 position. glide_step runs after each tick of the World that is drawn;
// `forks` is the Session's store.fork, for the clones' directions.
struct RoomGlide {
    float x[1 + MAX_CLONES], y[1 + MAX_CLONES];
    bool on[1 + MAX_CLONES];
    u8 dir[1 + MAX_CLONES];      // D292: the DIR_ bits they last went by, 0 before the first
};
void glide_step(RoomGlide& g, const World& w, const ForkRec* forks);
// D328: how high Kathy is in her jump, 0 on the floor to 1 at the top. For the picture only.
inline float hop_height(const World& w) {
    float t = (float)w.player.jump_timer / (float)JUMP_TICKS;
    return 4.0f * t * (1.0f - t);
}
inline void glide_at(const RoomGlide* g, u32 i, u32 cx, u32 cy, float* x, float* y) {
    bool on = g && g->on[i];
    *x = on ? g->x[i] : (float)cx;
    *y = on ? g->y[i] : (float)cy;
}
