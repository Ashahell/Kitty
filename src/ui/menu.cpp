// menu.cpp — M3o D189: the in-game graphics settings menu's state machine and
// frame builder. Pure: no platform, no render header, no allocation, no libm,
// so t-menu links it with font.o and settings.o alone. The renderer draws the
// frame (D190); main feeds it keys and writes changed fields through
// settings_set (D191).
#include "menu.h"

// The palette slots the menu paints with (the built-in 16, art bible §3.2).
// A loaded palette overrides the same slots in the renderer's uniform, so the
// menu follows the chapter's palette like every other UI draw.
enum : u8 {
    MENU_PAL_PANEL  = 0,    // dark panel interior (36,40,56 built-in)
    MENU_PAL_HILITE = 7,    // selected-row bar (236,196,96 built-in)
    MENU_PAL_EDGE   = 12,   // panel border and separator (144,40,56 built-in)
    MENU_PAL_TEXT   = 13    // unselected text and hints (252,252,252 built-in)
};

// Layout constants, logical pixels on the 320x256 grid (menu.h).
static constexpr float kPanelX0 = 40.0f;
static constexpr float kPanelY0 = 56.0f;
static constexpr float kPanelX1 = 280.0f;
static constexpr float kPanelY1 = 200.0f;
static constexpr float kRowX0 = 50.0f;
static constexpr float kRowX1 = 270.0f;
static constexpr float kRowY0 = 96.0f;
static constexpr float kRowStep = 24.0f;
static constexpr float kLabelX = 58.0f;
static constexpr float kValueRight = 262.0f;
static constexpr float kFooterY0 = 168.0f;
static constexpr float kFooterY1 = 180.0f;

static const char* const kLabels[SET_COUNT] = { "FOG", "POINT LIGHTS", "RESOLUTION" };
static const char* const kHint0 = "UP/DOWN: SELECT";
static const char* const kHint1 = "L/R: CHANGE  ESC: CLOSE";
static const char* const kTitle = "SETTINGS";

static u32 text_len(const char* s) {
    u32 n = 0;
    if (s) while (s[n]) n++;
    return n;
}

void menu_init(MenuState* m) {
    if (!m) return;
    m->open = 0;
    m->sel = 0;
    m->pad[0] = 0;
    m->pad[1] = 0;
}

bool menu_key(MenuState& m, Settings& s, u8 plk, u8* field) {
    if (plk == PLK_ESC) {
        if (m.open) {
            m.open = 0;
        } else {
            m.open = 1;
            m.sel = SET_FOG;
        }
        return false;
    }
    if (!m.open) return false;
    if (plk == PLK_UP) {
        m.sel = (u8)((m.sel + SET_COUNT - 1u) % SET_COUNT);
        return false;
    }
    if (plk == PLK_DOWN) {
        m.sel = (u8)((m.sel + 1u) % SET_COUNT);
        return false;
    }
    if (plk == PLK_LEFT || plk == PLK_RIGHT) {
        if (m.sel >= SET_COUNT) return false;
        settings_cycle(&s, m.sel, plk == PLK_RIGHT ? 1 : -1);
        if (field) *field = m.sel;
        return true;
    }
    return false;
}

static void frame_rect(UiFrame* f, float x0, float y0, float x1, float y1, u8 pal) {
    if (f->nrect >= UI_QUAD_MAX) return;
    UiQuad& q = f->quads[f->nrect++];
    q.x0 = x0; q.y0 = y0; q.x1 = x1; q.y1 = y1;
    q.u0 = q.v0 = q.u1 = q.v1 = 0.0f;
    q.pal = pal;
    q.pad[0] = q.pad[1] = q.pad[2] = 0;
    f->nquad++;
}

static void frame_text(UiFrame* f, float x, float y, const char* s, u8 pal) {
    if (!s) return;
    for (u32 i = 0; s[i]; i++) {
        if (f->nquad >= UI_QUAD_MAX) return;
        u32 tx = 0, ty = 0;
        font_cell((u8)s[i], &tx, &ty);
        UiQuad& q = f->quads[f->nquad++];
        q.x0 = x + (float)i * (float)FONT_GLYPH_W;
        q.y0 = y;
        q.x1 = q.x0 + (float)FONT_GLYPH_W;
        q.y1 = y + (float)FONT_GLYPH_H;
        q.u0 = (float)tx / (float)FONT_ATLAS_W;
        q.v0 = (float)ty / (float)FONT_ATLAS_H;
        q.u1 = (float)(tx + FONT_GLYPH_W) / (float)FONT_ATLAS_W;
        q.v1 = (float)(ty + FONT_GLYPH_H) / (float)FONT_ATLAS_H;
        q.pal = pal;
        q.pad[0] = q.pad[1] = q.pad[2] = 0;
    }
}

void menu_frame(const MenuState& m, const Settings& s, UiFrame* out) {
    if (!out) return;
    out->nrect = 0;
    out->nquad = 0;
    u8 sel = m.sel < SET_COUNT ? m.sel : (u8)0;

    // Background rects first: border, panel, title separator, selection bar.
    frame_rect(out, kPanelX0, kPanelY0, kPanelX1, kPanelY1, MENU_PAL_EDGE);
    frame_rect(out, kPanelX0 + 2.0f, kPanelY0 + 2.0f, kPanelX1 - 2.0f, kPanelY1 - 2.0f, MENU_PAL_PANEL);
    frame_rect(out, 52.0f, 86.0f, 268.0f, 87.0f, MENU_PAL_EDGE);
    float row_y = kRowY0 + (float)sel * kRowStep;
    frame_rect(out, kRowX0, row_y - 4.0f, kRowX1, row_y + 12.0f, MENU_PAL_HILITE);

    // Title, centred above the separator.
    frame_text(out, (float)((UI_W - text_len(kTitle) * FONT_GLYPH_W) / 2u), 68.0f, kTitle,
               MENU_PAL_TEXT);

    // The three settings rows: label left, canonical value right-aligned.
    for (u32 row = 0; row < (u32)SET_COUNT; row++) {
        float y = kRowY0 + (float)row * kRowStep;
        u8 pal = row == (u32)sel ? MENU_PAL_PANEL : MENU_PAL_TEXT;
        frame_text(out, kLabelX, y, kLabels[row], pal);
        const char* val = settings_value(s, (u8)row);
        u32 n = text_len(val);
        if (n) {
            float vx = kValueRight - (float)(n * FONT_GLYPH_W);
            frame_text(out, vx, y, val, pal);
        }
    }

    // Hints along the bottom of the panel.
    frame_text(out, (float)((UI_W - text_len(kHint0) * FONT_GLYPH_W) / 2u), kFooterY0, kHint0,
               MENU_PAL_TEXT);
    frame_text(out, (float)((UI_W - text_len(kHint1) * FONT_GLYPH_W) / 2u), kFooterY1, kHint1,
               MENU_PAL_TEXT);
}

void requester_frame(u32 sel, UiFrame* out) {
    if (!out || out->nquad != out->nrect || out->nquad + REQ_QUADS > UI_QUAD_MAX) return;
    frame_rect(out, 72.0f, 194.0f, 248.0f, 242.0f, MENU_PAL_EDGE);
    frame_rect(out, 74.0f, 196.0f, 246.0f, 240.0f, MENU_PAL_PANEL);
    float x = sel ? 164.0f : 84.0f;
    frame_rect(out, x, 218.0f, x + 72.0f, 234.0f, MENU_PAL_HILITE);
    frame_text(out, 104.0f, 202.0f, "System Request", MENU_PAL_TEXT);
    frame_text(out, 100.0f, 222.0f, "Retry", sel ? MENU_PAL_TEXT : MENU_PAL_PANEL);
    frame_text(out, 176.0f, 222.0f, "Cancel", sel ? MENU_PAL_PANEL : MENU_PAL_TEXT);
}
