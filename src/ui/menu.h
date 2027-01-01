#pragma once
// menu.h — M3o D189: the in-game graphics settings menu (owner decision
// 2026-12-18, llm-wiki/raw/project/2026-12-18-settings-menu-decision.md). A
// pure state machine over the three Settings the loader reads (settings.h)
// and a pure frame builder: no plat, no render, no allocation, no file I/O,
// no libm, so t-menu links it with font.o and settings.o alone.
//
// Keys arrive as the platform's PLK_* codes (platform.h): ESC toggles the
// menu (default closed), UP/DOWN move the selection over the page's rows, and
// LEFT/RIGHT cycle the selected setting through settings_cycle. A setting
// change returns the field so the caller can write it through settings_set
// (settings_env.cpp); this module never touches the platform itself.
//
// menu_frame lays the open menu out in logical pixels on a 320x256 grid,
// origin top-left, y down. That grid is the frame's displayed 5:4 shape, not
// its source resolution: every shipped look resolves to a 320x256 (L1) or
// 640x512 (L2 pixel 1:2, L3/L4) display whose pixel aspect is uniform, so
// the renderer maps logical (x,y) to source (x * w / 320, y * h / 256) and
// the same layout lands square on every level.
#include "platform.h"
#include "font.h"
#include "settings.h"

constexpr u32 UI_W = 320;                 // logical layout grid, pixels
constexpr u32 UI_H = 256;
constexpr u32 UI_QUAD_MAX = 256;          // hard cap: one frame never allocates

// One axis-aligned quad. Rects (PIPE_UI) ignore the UVs; glyphs (PIPE_TEXT)
// sample the font atlas in [0,1]^2. `pal` indexes the renderer's 32-entry
// uniform: 0 = dark panel, 7 = highlight, 12 = panel edge, 13 = near-white text.
struct UiQuad {
    float x0, y0, x1, y1;   // logical pixels, origin top-left, y down
    float u0, v0, u1, v1;   // font-atlas UVs (glyphs only)
    u8 pal;
    u8 pad[3];              // D341: how much darker the quad is at its top [0] and its bottom [1]; else 0
};

// A built menu frame: rects first in quads[0..nrect), then glyphs in
// quads[nrect..nquad). Split so the renderer can draw every background rect
// before any glyph without reordering the caller's data.
struct UiFrame {
    UiQuad quads[UI_QUAD_MAX];
    u32 nrect;
    u32 nquad;
};

// M4h D263: the menu's pages. MAIN lists what the game can do (LOAD and NEW only while
// a chapter with saves plays, WORKBENCH after CONTINUE only while hub is set); ESC on any other page leads back to it.
enum MenuPage : u8 { MENU_MAIN = 0, MENU_LOAD, MENU_NEW, MENU_ERASE, MENU_KEYS, MENU_SETTINGS };
enum MenuEntry : u8 { MENU_CONTINUE = 0, MENU_LOAD_GAME, MENU_NEW_GAME, MENU_CONTROLS, MENU_SETTINGS_ROW,
                     MENU_QUIT, MENU_WORKBENCH, MENU_ITEMS };
constexpr u8 MENU_ROWS_MAX = KEY_COUNT + 2;

// What the menu asks the game to do; the game does it and sets act back to MENU_DO_NONE.
// LOAD and NEW name the game (0..2) in arg. MENU_DO_KEYS puts the default keys back.
enum MenuAct : u8 { MENU_DO_NONE = 0, MENU_DO_LOAD, MENU_DO_NEW, MENU_DO_KEYS, MENU_DO_HUB };
enum MenuGame : u8 { MENU_GAME_EMPTY = 0, MENU_GAME_USED, MENU_GAME_BAD };

struct MenuState {
    u8 open;            // 0/1
    u8 page;            // MenuPage
    u8 sel;             // the selected row of the page
    u8 quit;            // set by QUIT GAME (M4g D256: a full screen has no close gadget)
    u8 act, arg;        // MenuAct
    u8 wait;            // MENU_KEYS: 1 waits for the release, 2 for the key to use
    // Shown only; the game fills them in when the menu opens.
    u8 saves;           // 1: a chapter with saves plays
    u8 hub;             // M4i D267: 1: a room of the whole game plays, and WORKBENCH leaves it
    u8 game;            // the game being played, 0..2
    u8 state[3];        // MenuGame
    u8 at[3];           // D366: the chapter each game is in
    char key[KEY_COUNT][10];
};

// The default state: closed, on MAIN, row 0 selected, no saves.
void menu_init(MenuState* m);

// The number of rows of the current page, and MAIN's item in a row.
u32 menu_rows(const MenuState& m);
u8 menu_item(const MenuState& m, u32 row);

// Feed one PLK_* key. ESC opens the menu on MAIN's row 0, leads back from another page,
// and closes it from MAIN; UP/DOWN move the selection with wrap-around; FIRE does the
// row; on SETTINGS LEFT/RIGHT cycle the row, and FIRE does what RIGHT does. Returns true
// only when the key changed a setting, storing its field (a SetField) in *field when
// field is non-null. A closed menu ignores every key but ESC. While wait is set only
// ESC counts, and ends it.
bool menu_key(MenuState& m, Settings& s, u8 plk, u8* field);

// M4h D261: a key event while wait is set. The first press after the release that ends
// the choosing press gives the selected action that key; Esc (code esc) keeps the old
// one. Returns true when *k changed.
bool menu_raw(MenuState& m, KeySet* k, u16 raw, bool down, u16 esc);

// M4g D258: the left mouse button at (x, y) on the 320x256 grid. On a row it selects
// the row and then does what FIRE does; the return and *field are menu_key's. Anywhere
// else, or with the menu closed: nothing. While wait is set it ends that.
bool menu_click(MenuState& m, Settings& s, float x, float y, u8* field);

// Build the open menu's read-only frame from the current selection and
// settings. The caller renders it only when m.open is set; a closed menu
// builds the same panel so the layout is deterministic and testable either
// way. The frame is clamped to UI_QUAD_MAX quads.
void menu_frame(const MenuState& m, const Settings& s, UiFrame* out);

// M4i (D266): two centred lines under the hub, letters shown as capitals. Added after a
// frame's last rect.
// D351: Frederick's disks to choose from: have and sel by disk, sel == SHELF_DISKS is the way back.
constexpr u32 SHELF_DISKS = 3;
void shelf_frame(u32 have, u32 sel, UiFrame* out);
void caption_frame(const char* line1, const char* line2, UiFrame* out);

// M3z (D246): add the requester dialog to a frame that holds rects only.
constexpr u32 REQ_QUADS = 64;
void requester_frame(u32 sel, UiFrame* out);

// M5b (D298): the warm reboot, REBOOT_TICKS long: the four regions of Chapter 5 turn white one
// by one, the screen goes dark once, and the five modules report. The whole frame; false when
// it is over. The white comes and goes once: nothing flickers.
constexpr u32 REBOOT_TICKS = 300;
bool reboot_frame(u32 tick, UiFrame* out);
// M5c (D299, D303): the credits roll up under the hub, CREDITS_TICKS long. Adds to a frame that
// holds no text yet; false when they are over.
constexpr u32 CREDITS_TICKS = 1000;
bool credits_frame(u32 tick, UiFrame* out);

// For the frames that other files build (story.cpp): a rect, before any text; a line; a line of
// capitals without quads for its blanks.
void frame_rect(UiFrame* f, float x0, float y0, float x1, float y1, u8 pal);
void frame_text(UiFrame* f, float x, float y, const char* s, u8 pal);
void page_text(UiFrame* f, float x, float y, const char* s, u8 pal);

// M4g (D259), M4n (D283): one centred line on a small panel at the bottom, letters shown
// as capitals. The panel joins the frame's rects and the text its glyphs, so it can be
// added after either. False, and nothing added, for an empty line, one of more than 38
// letters, or when it does not fit.
bool line_frame(const char* text, UiFrame* out);
// D330: Kathy's lives, a cat's face for each, at the top left; before any text in the frame.
void lives_frame(u32 left, u32 of, UiFrame* out);
