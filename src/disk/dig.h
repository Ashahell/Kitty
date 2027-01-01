#pragma once
// dig.h — D347, D348: Level Seven as a digging game: six levels and the boss.
// Kathy digs through memory, loose blocks fall and roll, free bytes open the way out. Pure: whole cells
// and ticks, no platform, no renderer. The levels are in dig.cpp.
#include "sim_types.h"
#include "menu.h"

constexpr u32 DIG_W = 20, DIG_H = 13, DIG_CELL = 16, DIG_STEP = 8, DIG_LEVELS = 7;
constexpr u32 DIG_GUARDS = 6, DIG_LIVES = 9, DIG_HITS = 3, DIG_HIST = 24, DIG_HIST_EVERY = 10, DIG_BACK = 150;

enum DigCell : u8 { D_EMPTY = 0, D_MEMORY, D_WALL, D_BLOCK, D_BYTE, D_EXIT,
                    D_LEAK,      // memory that grows; shut in it turns into free bytes, too big into blocks
                    D_SWAP };    // a block that falls on it comes out below as a free byte
enum DigEnd : u8 { DIG_PLAYS = 0, DIG_CAUGHT, DIG_CRUSHED, DIG_OUT };   // DIG_OUT: through the way out

struct DigMover {                // Kathy, a guard or the boss: its cell counts at once, the picture follows
    u8 x, y, fx, fy;             // the cell it is in, and the one it comes from
    u8 left, len;                // ticks of the step still to go, of len
    u8 face, on;                 // DIR_*; 0 when it is not there
};

struct DigState {
    u8 cell[DIG_H][DIG_W];
    u8 fall[DIG_H][DIG_W];       // of a block: 0 rests, 1 is loose, 2 falls
    u8 from[DIG_H][DIG_W];       // of a block that moved in the last beat: the DIR_* it moved in
    DigMover kat, guard[DIG_GUARDS], boss;
    u32 tick, got, need, all;    // all: with so many bytes the level is swept clean
    u32 seed, noise;             // noise: a bit per DigNoise of this tick
    u32 push, dig;               // ticks she pushes; ticks until FIRE digs again
    u32 hits, out, rest, shut;   // blocks on the boss; ticks it is dazed; ticks it rests at home; ticks it has been shut in
    u8 home_x, home_y, level, end, has_boss, won_by, hurt, going, stage;   // won_by: 1 hit often enough, 2 got away; stage 1: it broke out and digs
};

enum DigNoise : u8 { DN_DIG = 0, DN_BYTE, DN_LAND, DN_PUSH, DN_CRUSH, DN_CAUGHT, DN_BURST, DN_HIT, DN_BREAK, DN_OPEN, DN_OUT, DN_LEAK, DN_SWAP,
                     DN_LIFE, DN_WON, DN_COUNT };

struct DigGame {
    DigState s;
    DigState hist[DIG_HIST];     // the last seconds, the oldest first
    u32 nhist, lives, wait, ticks;
    u8 paid;                     // a bit per level swept clean: its life is given once
    u8 chapter;                  // D350: it is Chapter 1's last room: her lives there count, and without any it is over
    u8 prize;                    // D351: the boss leaves a floppy, the first time
    u8 alone, over;              // alone: only Level Seven is played
    u8 done, event;              // event: what the last tick brought, for the log
};
enum DigEvent : u8 { DE_NONE = 0, DE_LIFE, DE_OVER, DE_LEVEL, DE_HIT, DE_SHUT, DE_DONE, DE_AGAIN, DE_ALL };

bool dig_open(const DigState& s);                       // the way out
bool dig_load(DigState& s, u32 level);
void dig_step(DigState& s, u8 dir, bool fire);          // one tick of a level

void dig_init(DigGame& g, u32 level = 0);
void dig_boss(DigGame& g, u32 lives, bool count);       // D350: Level Seven alone, as a chapter's last room
// One tick of the game: the keys, and a fresh press of the key back and of the key again.
void dig_tick(DigGame& g, u8 dir, bool fire, bool back, bool again);
inline u32 dig_phase(const DigGame& g) { return g.s.kat.left > 1 ? DIG_STEP - 1 : 0; }   // for session_keys

constexpr u32 DIG_QUADS = 3000;
u32 dig_frame(const DigGame& g, UiQuad* out, u32 cap, u32* nrect);   // as boing_frame
