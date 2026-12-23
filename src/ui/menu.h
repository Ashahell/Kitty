#pragma once
// menu.h — M3o D189: the in-game graphics settings menu (owner decision
// 2026-12-18, llm-wiki/raw/project/2026-12-18-settings-menu-decision.md). A
// pure state machine over the three Settings the loader reads (settings.h)
// and a pure frame builder: no plat, no render, no allocation, no file I/O,
// no libm, so t-menu links it with font.o and settings.o alone.
//
// Keys arrive as the platform's PLK_* codes (platform.h): ESC toggles the
// menu (default closed), UP/DOWN move the selection over the three rows, and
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
constexpr u32 UI_QUAD_MAX = 160;          // hard cap: one frame never allocates

// One axis-aligned quad. Rects (PIPE_UI) ignore the UVs; glyphs (PIPE_TEXT)
// sample the font atlas in [0,1]^2. `pal` indexes the renderer's 32-entry
// uniform: 0 = dark panel, 7 = highlight, 12 = panel edge, 13 = near-white text.
struct UiQuad {
    float x0, y0, x1, y1;   // logical pixels, origin top-left, y down
    float u0, v0, u1, v1;   // font-atlas UVs (glyphs only)
    u8 pal;
    u8 pad[3];
};

// A built menu frame: rects first in quads[0..nrect), then glyphs in
// quads[nrect..nquad). Split so the renderer can draw every background rect
// before any glyph without reordering the caller's data.
struct UiFrame {
    UiQuad quads[UI_QUAD_MAX];
    u32 nrect;
    u32 nquad;
};

// Menu state: open (0/1) and the selected row 0..2 (SET_FOG..SET_RES).
struct MenuState {
    u8 open;
    u8 sel;
    u8 pad[2];
};

// The default state: closed, row 0 selected.
void menu_init(MenuState* m);

// Feed one PLK_* key. ESC toggles the menu (opening resets the selection to
// row 0); while open UP/DOWN move the selection with wrap-around and
// LEFT/RIGHT cycle the selected setting. Returns true only when the key
// changed a setting, storing its field (SET_FOG..SET_RES) in *field when
// field is non-null. A closed menu ignores every key but ESC.
bool menu_key(MenuState& m, Settings& s, u8 plk, u8* field);

// Build the open menu's read-only frame from the current selection and
// settings. The caller renders it only when m.open is set; a closed menu
// builds the same panel so the layout is deterministic and testable either
// way. The frame is clamped to UI_QUAD_MAX quads.
void menu_frame(const MenuState& m, const Settings& s, UiFrame* out);

// M3z (D246): add the requester dialog to a frame that holds rects only.
constexpr u32 REQ_QUADS = 32;
void requester_frame(u32 sel, UiFrame* out);
