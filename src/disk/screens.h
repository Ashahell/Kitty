#pragma once
// screens.h — D353: The Screens, a rough version (--screens): puzzles with windows and sliding screens.
// Kathy walks on windows only. From a striped title bar she moves the window she stands on, from its depth
// gadget she shoves it to the back or the front, and from the title bar of the front screen she slides that
// down, so that the screen behind it shows. Pure: whole cells and ticks, no platform, no renderer.
#include "sim_types.h"
#include "menu.h"

constexpr u32 SCR_W = 20, SCR_H = 13, SCR_CELL = 16, SCR_STEP = 8, SCR_SHOVE = 14, SCR_LEVELS = 7;
constexpr u32 SCR_WAKE_CLICK = 70, SCR_WAKE_STOP = 150, SCR_WAKE = 230;   // D355: ticks after the last level
constexpr u32 SCR_WINS = 6, SCR_UNDO = 64;
constexpr u8 SCR_NONE = 255, SCR_BACK = 254, SCR_FRONT = 253;   // what a cell belongs to: a window's number, or a screen's own ground

struct ScrState {
    i16 x[SCR_WINS], y[SCR_WINS]; // a window's place on its screen
    u8 order[SCR_WINS];          // the windows from the front to the back
    i16 slide;                    // rows the front screen is down
    u8 kx, ky, face, got;        // Kathy's cell on the display; a bit per message
};

enum ScrHintKind : u8 { SH_NONE = 0, SH_SEARCH, SH_WINDOW, SH_SCREEN, SH_DEPTH, SH_MSG, SH_OUT, SH_FAR };
struct ScrHint {                 // D354: the next useful move
    u8 kind, win, x, y, dir;     // the cell to stand on or to go to, and the first arrow
    ScrState to;                 // where the window or the screen comes
};

struct ScrGame {
    ScrState s;
    ScrState undo[SCR_UNDO];     // before each thing she did to a window or a screen, the oldest first
    u32 nundo, ticks, moves, wait;
    u8 level, left, dx, dy;      // left: ticks of the step still to go; dx, dy: DIR_* it goes in, for the picture
    u8 moved;                    // the window that moves with her, SCR_FRONT, or SCR_NONE when she walks
    u8 shoved, under;            // the window she shoves to the back or the front while left runs, or SCR_NONE; its old place
    u8 strain;                   // DIR_* she pushes in, for the picture
    u8 fired, held;              // FIRE of the last tick; this drag has its undo already
    u8 wake;                     // D355: ticks since Intuition hears the mouse again
    u8 begun, out, done;         // she took a step; through the way out; the last level too
    ScrHint hint;
    u32 noise;                   // a bit per ScrNoise of this tick
    u8 event;
};
enum ScrNoise : u8 { SN_DRAG = 0, SN_STUCK, SN_DEPTH, SN_MSG, SN_OPEN, SN_OUT, SN_UNDO, SN_WON, SN_CLICK, SN_COUNT };
enum ScrEvent : u8 { SE_NONE = 0, SE_LEVEL, SE_OUT, SE_UNDO, SE_AGAIN, SE_DONE, SE_HINT, SE_WAKE };

void scr_load(ScrGame& g, u32 level);
void scr_init(ScrGame& g, u32 level = 0);
void scr_tick(ScrGame& g, u8 dir, bool fire, bool back, bool again, bool help = false);
// What the hint needs of a level: how many windows and messages, which screen a window is on, whether it can be dragged.
struct ScrShape { u8 n, msgs; bool two, drag[SCR_WINS]; u8 screen[SCR_WINS], w[SCR_WINS], h[SCR_WINS]; };
void scr_shape(u32 level, ScrShape* out);
const char* scr_rows(u32 level, u32 win, u32 row);
void scr_start(u32 level, ScrState& s);
inline u32 scr_phase(const ScrGame& g) { return g.left > 1 ? SCR_STEP - 1 : 0; }   // for session_keys

// The rules, for the game, its picture and the search for a way out.
u8   scr_top(u32 level, const ScrState& s, i32 x, i32 y, char* c);    // whose cell it is, and its letter
bool scr_walk(u32 level, ScrState& s, u8 dir);
bool scr_drag(u32 level, ScrState& s, u8 dir);
bool scr_depth(u32 level, ScrState& s);
bool scr_open(u32 level, const ScrState& s);
void scr_take(u32 level, ScrState& s);                  // the message she stands on
const char* scr_run(u32 level);                         // the shortest way out from the start: L R U D walks, l r u d moves, f is a gadget

// D354: the hint (screens_hint.cpp). It searches from where she is, a little in each tick, for the way out or
// for a place on scr_run's way, from where that goes on. Only the last game that asked is searched for.
constexpr u32 SCR_HINT_NODES = 131072, SCR_HINT_TICK = 300;
void scr_hint(ScrGame& g);
void scr_hint_tick(ScrGame& g, u32 nodes = SCR_HINT_TICK);
u32  scr_hint_size();                                   // the nodes of the last search, for the tests

constexpr u32 SCR_QUADS = 3000;
extern const u8 SCR_COLOUR[16][3];
u32 scr_frame(const ScrGame& g, UiQuad* out, u32 cap, u32* nrect);   // as dig_frame
