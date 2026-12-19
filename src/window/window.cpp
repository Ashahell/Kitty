// window.cpp — M4d: the pie menu and its verbs (FORK/JOIN/REWIND).
// Reuses Menu's UiFrame/UiQuad for the frame layout.

#include "window.h"
#include "font.h"

constexpr u32 PIE_CENTER_X = 160;
constexpr u32 PIE_CENTER_Y = 128;
constexpr u32 PIE_RADIUS = 80;
constexpr u32 ITEM_RADIUS = 16;

static const char* const PIE_LABELS[PIE_MAX] = {
    "",           // PIE_NONE unused
    "FORK",       // PIE_FORK
    "JOIN",       // PIE_JOIN
    "REWIND"      // PIE_REWIND
};

void pie_init(Pie* p) {
    p->open = 0;
    p->sel = 0;
    p->pad[0] = p->pad[1] = 0;
}

// Feed one PLK_* key and fire press edge. Returns true if a verb was
// committed (stores the verb in *verb when verb is non-null).
// A closed pie ignores all keys except ESC (ignored) and fire press edge.
bool pie_key(Pie& p, u8 plk, u8 fire_press_edge, PieVerb* verb) {
    if (!p.open) return false;

    if (plk == PLK_UP) {
        p.sel = (p.sel + PIE_MAX - 1) % PIE_MAX;
        if (p.sel == 0) p.sel = 1;  // skip NONE
        return false;
    }
    if (plk == PLK_DOWN) {
        p.sel = (p.sel + 1) % PIE_MAX;
        if (p.sel == 0) p.sel = 1;
        return false;
    }
    if (plk == PLK_LEFT || plk == PLK_RIGHT) {
        // Left/Right cycle through verbs (same as Up/Down for 3 items)
        p.sel = (p.sel + (plk == PLK_RIGHT ? 1 : PIE_MAX - 1)) % PIE_MAX;
        if (p.sel == 0) p.sel = 1;
        return false;
    }
    if (plk == PLK_ESC) {  // ESC closes without committing
        p.open = 0;
        return false;
    }
    if (fire_press_edge) {  // fire press edge commits
        if (verb) *verb = (PieVerb)p.sel;
        p.open = 0;
        return true;
    }
    return false;
}

void pie_frame(const Pie& p, UiFrame* out) {
    out->nrect = 0;
    out->nquad = 0;

    // Background circle (pie backdrop)
    UiQuad bg = {
        (float)(PIE_CENTER_X - PIE_RADIUS),
        (float)(PIE_CENTER_Y - PIE_RADIUS),
        (float)(PIE_RADIUS * 2),
        (float)(PIE_RADIUS * 2),
        0, 0, 0, 0,
        0,  // palette 0 = panel
        {0, 0, 0}
    };
    out->quads[out->nquad++] = bg;
    out->nrect++;

    // Center dot
    UiQuad center = {
        (float)(PIE_CENTER_X - 2),
        (float)(PIE_CENTER_Y - 2),
        4, 4,
        0, 0, 0, 0,
        13,  // text color
        {0, 0, 0}
    };
    out->quads[out->nquad++] = center;
    out->nrect++;

    // Three items at triangle positions
    static const int item_dx[3] = { 0, -70, 70 };
    static const int item_dy[3] = { -70, 35, 35 };
    static const u8 item_pal[3] = { 7, 7, 7 };  // highlight color

    for (int i = 0; i < 3; i++) {
        int x = PIE_CENTER_X + item_dx[i];
        int y = PIE_CENTER_Y + item_dy[i];
        UiQuad q = {
            (float)(x - ITEM_RADIUS),
            (float)(y - ITEM_RADIUS),
            (float)(ITEM_RADIUS * 2),
            (float)(ITEM_RADIUS * 2),
            0, 0, 0, 0,
            (u8)(p.sel == i + 1 ? 13 : item_pal[i]),  // selected = text color
            {0, 0, 0}
        };
        out->quads[out->nquad++] = q;
        out->nrect++;
    }
}

