#pragma once
// beam.h — D367: The Beam, a rough version (--beam), for Chapter 3: Graphics' own work. A beam draws the picture from
// top to bottom, and Kathy falls through it, ahead of the beam. Blocks are red or blue, and only one of the two colours
// is solid: FIRE changes which. A Copper line sets the colour by itself when she passes it; the blitter carries pieces
// of floor about; static kills. On the way lie the lines of the Copper's list. Pure: 1/16 pixels and ticks, no platform.
#include "sim_types.h"
#include "menu.h"

constexpr u32 BEAM_W = 20, BEAM_ROWS = 80, BEAM_CELL = 16, BEAM_LEVELS = 3, BEAM_BOSS = 3, BEAM_BLITS = 4, BEAM_WAITS = 8;
constexpr i32 BEAM_KW = 10 * 16, BEAM_KH = 14 * 16;       // Kathy's box, 1/16 pixels

enum BeamColour : u8 { BC_RED = 0, BC_BLUE };
struct BeamGame {
    char map[BEAM_ROWS][BEAM_W];   // # stone  r red  b blue  s static  * a line of the list  . nothing
    u8 level, rows, colour, fired, up, face;
    i32 x, y, vy;                  // her box, top left; 1/16 pixels of the whole picture
    i32 beam;                      // where the beam is
    u8 ground, coyote, wants;      // 1 on a floor, 2 + i on blit i; ticks she can still jump; ticks a press waits
    u8 started, dead, out;   // dead: ticks until she is back
    u8 save, caught;               // the last checkpoint; times caught
    u8 got, count, shown;          // lines of the list; shown: a bit each
    u32 ticks, run, wait;          // ticks: the blitter's clock; run: since she moved
    u32 noise;
    u8 event;
};
enum BeamNoise : u8 { BN_RED = 0, BN_BLUE, BN_JUMP, BN_LINE, BN_COPPER, BN_DEAD, BN_OUT, BN_AGAIN, BN_COUNT };
enum BeamEvent : u8 { BE_NONE = 0, BE_LEVEL, BE_OUT, BE_DEAD, BE_AGAIN };

void beam_load(BeamGame& g, u32 level);                         // BEAM_BOSS: no map, copper.h plays it (D369)
void beam_tick(BeamGame& g, u32 held, bool fire, bool again);   // held: DIR_ bits, more than one at a time

constexpr u32 BEAM_QUADS = 3000;
u32 beam_frame(const BeamGame& g, UiQuad* out, u32 cap, u32* nrect);   // as clk_frame
extern const u8 BEAM_COLOUR[16][3];
