#pragma once
// clicks.h — D356: The Lost Clicks, a rough version (--clicks), for Chapter 2: Intuition's own work. Clicks and
// keys come in along the lines of a circuit board. They go straight on, and round a corner where they can't; a switch
// (sign) turns them, a break (hole) swallows them. Kathy turns the switches, takes a loose wire (plank) from break to
// break and clears a blocked register (gate), so that enough of them come to the program they are for. Pure: whole cells and ticks, no platform, no renderer.
#include "sim_types.h"
#include "menu.h"

constexpr u32 CLK_W = 20, CLK_H = 13, CLK_CELL = 16, CLK_STEP = 8, CLK_LEVELS = 7, CLK_BOSS = 6;   // D359: the last level is the boss
constexpr u32 CLK_PACE = 24, CLK_MAX = 32, CLK_OLD = 90;   // ticks a cell; the most of them in a level; cells until one gives up

enum ClkState : u8 { CK_WAITS = 0, CK_WALKS, CK_HOME, CK_LOST };
struct ClkOne { u8 state, key, x, y, dir, left, cells, gone, held; };   // key: a key press, else a click; gone: ticks since it was home or lost; held: its place in a queue

// D359: the wild pointer. It flies over the board, aims at a cell and pokes it: a switch turns, a click under it is lost,
// those beside it run back. Then its tip is stuck for a moment, and Kathy can pounce on it. The fifth time she keeps it; from the second on it feints. Then one click wakes Intuition; past a free pointer it takes five.
enum PtrState : u8 { PS_FLIES = 0, PS_AIMS, PS_STUCK, PS_RESTS, PS_DAZED, PS_HELD };
constexpr u32 PTR_CATCHES = 5, CLK_LOSE = 12, CLK_WAKE = 300;   // clicks lost that end the fight; ticks of Intuition's waking
struct ClkPtr { i16 x, y; u8 state, hits, cx, cy; u16 t; };     // x, y: its tip, pixels on the map; cx, cy: the cell it wants

// D363: what is special about a switch: it flips over by itself after each one that passes, or it turns with all of its colour.
enum ClkHow : u8 { CH_PLAIN = 0, CH_FLIPS, CH_RED, CH_ORANGE, CH_GREEN };
// D363: a bug on the line. It goes as they do, only faster, and eats the clicks it meets. It turns round before Kathy; a break swallows it.
constexpr u32 CLK_BUGS = 4, BUG_PACE = 16;
enum BugState : u8 { BS_WAITS = 0, BS_RUNS, BS_GONE };
struct ClkBug { u8 state, x, y, dir, left, gone; };

struct ClkGame {
    char map[CLK_H][CLK_W];      // # wall  . floor  < > ^ v sign  O hole  = plank over a hole  p loose plank  G gate  g open gate
                                 // S a way in  A a program for clicks  B one for keys
    u8 how[CLK_H][CLK_W];        // ClkHow, for the switches
    ClkOne one[CLK_MAX];
    ClkBug bug[CLK_BUGS];
    u32 ticks, wait, crowd;      // crowd: the clicks' own clock; level 1 starts it when she turns a switch
    u8 level, kx, ky, face, left, dx, dy;    // Kathy; left: ticks of her step still to go
    u8 plank, started, fired;                         // she carries one; FIRE of the last tick
    u8 home, lost, need, count, out, over, done;
    ClkPtr ptr;                              // D359, in the boss's level only
    u32 seed, spawn;
    u8 chapter, prize;                       // D362: a level of Chapter 2, on its own; the boss leaves a floppy
    u8 stun;                                 // ticks until Kathy is on her feet again
    u32 noise;                               // a bit per ClkNoise of this tick
    u8 event;
};
enum ClkNoise : u8 { KN_SIGN = 0, KN_PLANK, KN_GATE, KN_HOME, KN_FALL, KN_WRONG, KN_OUT, KN_OVER, KN_AGAIN, KN_WON, KN_POKE, KN_POUNCE, KN_HELD, KN_WAKE, KN_COUNT };
enum ClkEvent : u8 { KE_NONE = 0, KE_LEVEL, KE_OUT, KE_OVER, KE_AGAIN, KE_DONE };

// D357: where the lines lead as the switches stand now; the worst of them.
enum ClkEnd : u8 { CE_HOME = 0, CE_WRONG, CE_BREAK, CE_REGISTER, CE_CIRCLE };
ClkEnd clk_end(const ClkGame& g, u8* x = 0, u8* y = 0);   // x, y: the break or the register; CE_WRONG: keys come to the arrow, or clicks to the key

void clk_load(ClkGame& g, u32 level);
void clk_init(ClkGame& g, u32 level = 0);
void clk_tick(ClkGame& g, u8 dir, bool fire, bool again);
inline u32 clk_phase(const ClkGame& g) { return g.left > 1 ? CLK_STEP - 1 : 0; }   // for session_keys

constexpr u32 CLK_QUADS = 3000;
void clk_address(const ClkPtr& p, char out[7]);   // D365: where it leads, "$05C38" when it is right; p.hits digits are
u32 clk_frame(const ClkGame& g, UiQuad* out, u32 cap, u32* nrect);   // as scr_frame
extern const u8 CLK_COLOUR[16][3];
