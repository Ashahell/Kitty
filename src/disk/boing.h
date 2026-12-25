#pragma once
// boing.h — D316: Boing! (FF #1121), the first of Frederick's disks: the bouncing ball as a toy with a goal.
// It bounces by itself; the arrows push it, FIRE kicks it up. Ten floppies show one after the other,
// and the ball catches them. Pure: integers in Q16.16 for the game, no platform, no renderer.
#include "sim_types.h"
#include "menu.h"

constexpr u32 BOING_GOAL = 10;

struct BoingState {
    i32 x, y, vx, vy;       // the ball's middle and its speed a tick, in pixels, Q16.16
    u32 rot;                // 0..63: how far it has turned
    u32 got, tick;          // floppies caught; ticks played, until the last one
    u32 rest;               // ticks until FIRE kicks again
};

void boing_init(BoingState& s);
void boing_tick(BoingState& s, u8 dirs, bool kick);
bool boing_done(const BoingState& s);
// Where floppy n floats.
void boing_floppy(u32 n, i32* x, i32* y);

// Rects first, then text; returns how many quads, 0 when they do not fit.
constexpr u32 BOING_QUADS = 1800;
u32 boing_frame(const BoingState& s, UiQuad* out, u32 cap, u32* nrect);
