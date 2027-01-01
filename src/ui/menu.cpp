// menu.cpp — M3o D189: the in-game graphics settings menu's state machine and
// frame builder. Pure: no platform, no render header, no allocation, no libm,
// so t-menu links it with font.o and settings.o alone. The renderer draws the
// frame (D190); main feeds it keys and writes changed fields through
// settings_set (D191).
#include <cstring>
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

// Layout constants, logical pixels on the 320x256 grid (menu.h). The panel is at the
// left: the background picture has Kathy at the right (M4g D260).
static constexpr float kPanelX0 = 8.0f;
static constexpr float kPanelY0 = 56.0f;
static constexpr float kPanelX1 = 176.0f;
static constexpr float kPanelY1 = 232.0f;
static constexpr float kRowX0 = 14.0f;
static constexpr float kRowX1 = 170.0f;
static constexpr float kRowY0 = 96.0f;
static constexpr float kLabelX = 20.0f;
static constexpr float kValueRight = 164.0f;
static constexpr float kFooterY0 = 198.0f;
static constexpr float kFooterStep = 10.0f;

static const char* const kItems[MENU_ITEMS] = { "CONTINUE", "LOAD GAME", "NEW GAME", "CONTROLS",
                                                "SETTINGS", "QUIT GAME", "WORKBENCH" };
static const char* const kSettings[SET_COUNT] = { "FOG", "POINT LIGHTS", "RESOLUTION", "DISPLAY" };
static const char* const kKeys[KEY_COUNT] = { "UP", "DOWN", "LEFT", "RIGHT", "FIRE", "RESTART", "REWIND" };
static const char* const kTitles[] = { "MENU", "LOAD GAME", "NEW GAME", "START OVER?", "CONTROLS",
                                       "SETTINGS" };

static u32 text_len(const char* s) {
    u32 n = 0;
    if (s) while (s[n]) n++;
    return n;
}

// A page's rows keep the hints below them free: 5 rows are 21 pixels apart, 8 are 12, 9 are 11.
// The highlight's bar is as high as the step allows, 4, 2 or 1.5 pixels around the text.
static float row_step(u32 rows) { return rows <= 5u ? 21.0f : rows == 6u ? 17.0f : rows <= 8u ? 12.0f : 11.0f; }
static float row_pad(u32 rows) { return rows <= 6u ? 4.0f : rows <= 8u ? 2.0f : 1.5f; }

void menu_init(MenuState* m) {
    if (m) std::memset(m, 0, sizeof *m);
}

u32 menu_rows(const MenuState& m) {
    switch (m.page) {
    case MENU_LOAD: case MENU_NEW: return 4;       // three games, BACK
    case MENU_ERASE: return 2;
    case MENU_KEYS: return KEY_COUNT + 2;          // DEFAULTS, BACK
    case MENU_SETTINGS: return SET_COUNT + 1;      // BACK
    default: return 4u + (m.saves ? 2u : 0u) + (m.hub ? 1u : 0u);
    }
}

u8 menu_item(const MenuState& m, u32 row) {
    if (row == 0) return MENU_CONTINUE;
    if (m.hub && row == 1) return MENU_WORKBENCH;
    return (u8)(row - (m.hub ? 1u : 0u) + (m.saves ? 0u : 2u));
}

// Another page, on the row it is normally entered at.
static void go(MenuState& m, u8 page, u8 sel) {
    m.page = page;
    m.sel = sel;
    m.wait = 0;
}

static void back(MenuState& m) {
    u8 item = MENU_CONTINUE;
    switch (m.page) {
    case MENU_LOAD: item = MENU_LOAD_GAME; break;
    case MENU_NEW: item = MENU_NEW_GAME; break;
    case MENU_ERASE: go(m, MENU_NEW, m.arg); return;
    case MENU_KEYS: item = MENU_CONTROLS; break;
    case MENU_SETTINGS: item = MENU_SETTINGS_ROW; break;
    default: m.open = 0; return;
    }
    u8 row = 0;
    while (menu_item(m, row) != item) row++;       // item is one of MAIN's rows
    go(m, MENU_MAIN, row);
}

// The game is asked for something, and play goes on.
static void ask(MenuState& m, u8 act) {
    m.act = act;
    m.open = 0;
}

static void choose(MenuState& m) {
    switch (m.page) {
    case MENU_LOAD:
        if (m.sel >= 3) back(m);
        else if (m.state[m.sel] == MENU_GAME_USED) { m.arg = m.sel; ask(m, MENU_DO_LOAD); }
        return;
    case MENU_NEW:
        if (m.sel >= 3) { back(m); return; }
        m.arg = m.sel;
        if (m.state[m.sel] == MENU_GAME_EMPTY) ask(m, MENU_DO_NEW);
        else go(m, MENU_ERASE, 0);
        return;
    case MENU_ERASE:
        if (m.sel == 1) ask(m, MENU_DO_NEW);
        else back(m);
        return;
    case MENU_KEYS:
        if (m.sel < KEY_COUNT) m.wait = 1;
        else if (m.sel == KEY_COUNT) m.act = MENU_DO_KEYS;
        else back(m);
        return;
    case MENU_SETTINGS: back(m); return;           // its last row; the others cycle
    default: break;
    }
    switch (menu_item(m, m.sel)) {
    case MENU_CONTINUE: m.open = 0; break;
    case MENU_LOAD_GAME: go(m, MENU_LOAD, m.game); break;
    case MENU_NEW_GAME: go(m, MENU_NEW, 0); break;
    case MENU_CONTROLS: go(m, MENU_KEYS, 0); break;
    case MENU_SETTINGS_ROW: go(m, MENU_SETTINGS, 0); break;
    case MENU_QUIT: m.quit = 1; break;
    case MENU_WORKBENCH: ask(m, MENU_DO_HUB); break;
    default: break;
    }
}

bool menu_key(MenuState& m, Settings& s, u8 plk, u8* field) {
    if (!m.open) {
        if (plk == PLK_ESC) { m.open = 1; go(m, MENU_MAIN, 0); }
        return false;
    }
    if (m.wait) {
        if (plk == PLK_ESC) m.wait = 0;
        return false;
    }
    u32 rows = menu_rows(m);
    if (m.sel >= rows) m.sel = 0;
    if (plk == PLK_ESC) back(m);
    else if (plk == PLK_UP) m.sel = (u8)((m.sel + rows - 1u) % rows);
    else if (plk == PLK_DOWN) m.sel = (u8)((m.sel + 1u) % rows);
    else if (m.page == MENU_SETTINGS && m.sel < SET_COUNT &&
             (plk == PLK_LEFT || plk == PLK_RIGHT || plk == PLK_FIRE)) {
        settings_cycle(&s, m.sel, plk == PLK_LEFT ? -1 : 1);
        if (field) *field = m.sel;
        return true;
    } else if (plk == PLK_FIRE) choose(m);
    return false;
}

bool menu_raw(MenuState& m, KeySet* k, u16 raw, bool down, u16 esc) {
    if (!m.open || !m.wait || m.page != MENU_KEYS || m.sel >= KEY_COUNT || !k) return false;
    if (down && raw == esc) { m.wait = 0; return false; }
    if (!down) { m.wait = 2; return false; }
    if (m.wait != 2 || raw == KEY_RAW_NONE) return false;
    m.wait = 0;
    keys_bind(k, m.sel, raw);
    return true;
}

bool menu_click(MenuState& m, Settings& s, float x, float y, u8* field) {
    if (!m.open) return false;
    if (m.wait) { m.wait = 0; return false; }
    if (x < kRowX0 || x >= kRowX1) return false;
    u32 rows = menu_rows(m);
    float pad = row_pad(rows);
    for (u32 row = 0; row < rows; row++) {
        float top = kRowY0 + (float)row * row_step(rows) - pad;     // the highlight's bar
        if (y < top || y >= top + 8.0f + 2.0f * pad) continue;
        m.sel = (u8)row;
        bool changed = menu_key(m, s, PLK_FIRE, field);
        if (m.wait) m.wait = 2;                    // no key is down
        return changed;
    }
    return false;
}

void frame_rect(UiFrame* f, float x0, float y0, float x1, float y1, u8 pal) {
    if (f->nrect >= UI_QUAD_MAX) return;
    UiQuad& q = f->quads[f->nrect++];
    q.x0 = x0; q.y0 = y0; q.x1 = x1; q.y1 = y1;
    q.u0 = q.v0 = q.u1 = q.v1 = 0.0f;
    q.pal = pal;
    q.pad[0] = q.pad[1] = q.pad[2] = 0;
    f->nquad++;
}

void frame_text(UiFrame* f, float x, float y, const char* s, u8 pal) {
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

// A row's label and value into two buffers, both empty at first.
struct RowText { char label[20]; char value[12]; };

static void put(char* out, u32 cap, const char* t) {
    u32 n = text_len(out);
    for (u32 i = 0; t[i] && n + 1u < cap; i++) out[n++] = t[i];
    out[n] = 0;
}

static void put_num(char* out, u32 cap, u32 v) {
    char d[4] = { 0, 0, 0, 0 };
    if (v > 99u) v = 99u;
    if (v > 9u) { d[0] = (char)('0' + v / 10u); d[1] = (char)('0' + v % 10u); }
    else d[0] = (char)('0' + v);
    put(out, cap, d);
}

static void row_text(const MenuState& m, const Settings& s, u32 row, bool selected, RowText* t) {
    std::memset(t, 0, sizeof *t);
    const char* label = "BACK";
    const char* value = "";
    char game[2] = { (char)('1' + (m.page == MENU_ERASE ? m.arg : row)), 0 };
    switch (m.page) {
    case MENU_LOAD: case MENU_NEW:
        if (row >= 3u) break;
        label = "SLOT ";
        if (m.state[row] == MENU_GAME_USED) {
            put(t->value, sizeof t->value, "CHAPTER ");
            put_num(t->value, sizeof t->value, m.at[row]);
        } else value = m.state[row] == MENU_GAME_BAD ? "DAMAGED" : "EMPTY";
        break;
    case MENU_ERASE: label = row ? "ERASE SLOT " : "KEEP SLOT "; break;
    case MENU_KEYS:
        if (row < KEY_COUNT) { label = kKeys[row]; value = selected && m.wait ? "PRESS KEY" : m.key[row]; }
        else if (row == KEY_COUNT) label = "DEFAULTS";
        break;
    case MENU_SETTINGS:
        if (row < SET_COUNT) { label = kSettings[row]; value = settings_value(s, (u8)row); }
        break;
    default: label = kItems[menu_item(m, row)]; break;
    }
    put(t->label, sizeof t->label, label);
    if (label[text_len(label) - 1u] == ' ') put(t->label, sizeof t->label, game);
    if (row < 3u && (m.page == MENU_LOAD || m.page == MENU_NEW) && row == m.game) put(t->label, sizeof t->label, "*");
    put(t->value, sizeof t->value, value);
}

void menu_frame(const MenuState& m, const Settings& s, UiFrame* out) {
    if (!out) return;
    out->nrect = 0;
    out->nquad = 0;
    u32 rows = menu_rows(m);
    u32 sel = m.sel < rows ? m.sel : 0u;
    float step = row_step(rows), pad = row_pad(rows);

    // Background rects first: border, panel, title separator, selection bar.
    frame_rect(out, kPanelX0, kPanelY0, kPanelX1, kPanelY1, MENU_PAL_EDGE);
    frame_rect(out, kPanelX0 + 2.0f, kPanelY0 + 2.0f, kPanelX1 - 2.0f, kPanelY1 - 2.0f, MENU_PAL_PANEL);
    frame_rect(out, kLabelX, 86.0f, kValueRight, 87.0f, MENU_PAL_EDGE);
    float bar = kRowY0 + (float)sel * step - pad;
    frame_rect(out, kRowX0, bar, kRowX1, bar + 8.0f + 2.0f * pad, MENU_PAL_HILITE);

    // Title, centred above the separator.
    auto centred = [out](float y, const char* t) {
        float w = (float)(text_len(t) * FONT_GLYPH_W);
        frame_text(out, (kPanelX0 + kPanelX1 - w) / 2.0f, y, t, MENU_PAL_TEXT);
    };
    centred(68.0f, kTitles[m.page <= MENU_SETTINGS ? m.page : (u8)MENU_MAIN]);

    // The rows: label left, value right-aligned.
    for (u32 row = 0; row < rows; row++) {
        float y = kRowY0 + (float)row * step;
        u8 pal = row == sel ? MENU_PAL_PANEL : MENU_PAL_TEXT;
        RowText t;
        row_text(m, s, row, row == sel, &t);
        frame_text(out, kLabelX, y, t.label, pal);
        frame_text(out, kValueRight - (float)(text_len(t.value) * FONT_GLYPH_W), y, t.value, pal);
    }

    // Hints along the bottom of the panel.
    const char* hint[3] = { "UP/DOWN: SELECT", "SPACE: CHOOSE", m.page == MENU_MAIN ? "ESC: CLOSE" : "ESC: BACK" };
    if (m.page == MENU_SETTINGS) hint[1] = "L/R: CHANGE";
    if (m.wait) { hint[0] = "PRESS A NEW KEY"; hint[1] = ""; hint[2] = "ESC: CANCEL"; }
    for (u32 i = 0; i < 3u; i++) centred(kFooterY0 + (float)i * kFooterStep, hint[i]);
}

void shelf_frame(u32 have, u32 sel, UiFrame* out) {
    static const char* const name[SHELF_DISKS + 1] = { "FF 1121  Boing!", "FF 1122  Digging", "FF 1123  The Lost Clicks", "Back to the village" };
    static const char* const about[SHELF_DISKS + 1] = { "Hit the floppies with the ball", "Dig for bytes, and mind the blocks", "Get them home, past the wild pointer", "" };
    out->nrect = out->nquad = 0;
    frame_rect(out, 0.0f, 0.0f, (float)UI_W, (float)UI_H, 0);
    frame_rect(out, 24.0f, 40.0f, 296.0f, 42.0f, 7);
    // D364: only the disks he has. How many are still lost, and where, he does not say.
    auto here = [&](u32 i) { return i == SHELF_DISKS || (have >> i & 1u); };
    float y = 69.0f;
    for (u32 i = 0; i < sel; i++) if (i < SHELF_DISKS && here(i)) y += 28.0f;
    if (sel <= SHELF_DISKS && here(sel)) frame_rect(out, 24.0f, y, 296.0f, y + 18.0f, 2);
    auto mid = [&](float y, const char* t, u8 pal) { page_text(out, ((float)UI_W - (float)(text_len(t) * FONT_GLYPH_W)) / 2.0f, y, t, pal); };
    mid(24.0f, "Frederick's disks", 7);
    y = 74.0f;
    for (u32 i = 0; i <= SHELF_DISKS; i++) if (here(i)) { page_text(out, 40.0f, y, name[i], 13); y += 28.0f; }
    if (sel <= SHELF_DISKS && here(sel)) mid(180.0f, about[sel], 4);
    mid(231.0f, "up/down: choose   fire: start", 7);
}

void caption_frame(const char* line1, const char* line2, UiFrame* out) {
    if (!out) return;
    char t[2][40] = {};
    u32 widest = 0;
    for (u32 i = 0; i < 2u; i++) {
        put(t[i], sizeof t[i], i ? line2 : line1);
        for (char* c = t[i]; *c; c++) if (*c >= 'a' && *c <= 'z') *c = (char)(*c - 'a' + 'A');
        if (text_len(t[i]) > widest) widest = text_len(t[i]);
    }
    if (!widest || out->nquad >= UI_QUAD_MAX) return;
    // D317: a panel behind the lines, for there is a village under them. The glyphs make room for it.
    for (u32 i = out->nquad; i > out->nrect; i--) out->quads[i] = out->quads[i - 1u];
    float half = (float)(widest * FONT_GLYPH_W) / 2.0f + 5.0f;
    frame_rect(out, (float)UI_W / 2.0f - half, 212.0f, (float)UI_W / 2.0f + half, t[1][0] ? 239.0f : 227.0f, MENU_PAL_PANEL);
    for (u32 i = 0; i < 2u; i++)
        frame_text(out, ((float)UI_W - (float)(text_len(t[i]) * FONT_GLYPH_W)) / 2.0f, 216.0f + 13.0f * (float)i, t[i], MENU_PAL_TEXT);
}

void requester_frame(u32 sel, UiFrame* out) {
    if (!out || out->nquad != out->nrect || out->nquad + REQ_QUADS > UI_QUAD_MAX) return;
    frame_rect(out, 48.0f, 189.0f, 272.0f, 240.0f, MENU_PAL_EDGE);
    frame_rect(out, 50.0f, 191.0f, 270.0f, 238.0f, MENU_PAL_PANEL);
    float x = sel ? 164.0f : 84.0f;
    frame_rect(out, x, 206.0f, x + 72.0f, 219.0f, MENU_PAL_HILITE);
    frame_text(out, 104.0f, 195.0f, "System Request", MENU_PAL_TEXT);
    frame_text(out, 100.0f, 209.0f, "Retry", sel ? MENU_PAL_TEXT : MENU_PAL_PANEL);
    frame_text(out, 176.0f, 209.0f, "Cancel", sel ? MENU_PAL_PANEL : MENU_PAL_TEXT);
    // D331: what the lit button does
    const char* does = sel ? "Go on. The lit x shuts." : "Back to the start.";
    frame_text(out, ((float)UI_W - (float)(text_len(does) * FONT_GLYPH_W)) / 2.0f, 226.0f, does, MENU_PAL_TEXT);
}

bool reboot_frame(u32 tick, UiFrame* out) {
    if (!out) return false;
    out->nrect = out->nquad = 0;
    constexpr u32 TURN = 25, STEP = 12, DARK = 90, FIRST = 110, LINE = 20;
    if (tick >= REBOOT_TICKS) return false;
    if (tick < DARK) {
        for (u32 i = 0; i < 4u; i++) {
            frame_rect(out, 80.0f * (float)i, 0.0f, 80.0f * (float)(i + 1u), (float)UI_H,
                       tick >= TURN + STEP * i ? (u8)MENU_PAL_TEXT : (u8)(16u + 2u * i));
        }
        return true;
    }
    frame_rect(out, 0.0f, 0.0f, (float)UI_W, (float)UI_H, MENU_PAL_PANEL);
    static const char* const line[7] = { "EXEC       RESIDENT", "GRAPHICS   RESIDENT", "LAYERS     RESIDENT",   // D352: the order AROS starts them in
                                         "INTUITION  RESIDENT", "DOS        RESIDENT", "ALL TASKS READY", "ALL SAVES KEPT" };
    for (u32 i = 0; i < 7u && tick >= FIRST + LINE * i; i++) {
        frame_text(out, 84.0f, 64.0f + 16.0f * (float)i + (i >= 5u ? 8.0f : 0.0f), line[i], i >= 5u ? MENU_PAL_HILITE : MENU_PAL_TEXT);
    }
    return true;
}

// One centred line of capitals, cut off above y0 and below y1; no quads for blanks.
static void roll_text(UiFrame* f, float y, float y0, float y1, const char* s, u8 pal) {
    float x = ((float)UI_W - (float)(text_len(s) * FONT_GLYPH_W)) / 2.0f, h = (float)FONT_GLYPH_H;
    float up = y < y0 ? y0 - y : 0.0f, down = y + h > y1 ? y + h - y1 : 0.0f;
    if (up + down >= h) return;
    for (u32 i = 0; s[i]; i++) {
        if (s[i] == ' ') continue;
        char c[2] = { s[i] >= 'a' && s[i] <= 'z' ? (char)(s[i] - 'a' + 'A') : s[i], 0 };
        u32 at = f->nquad;
        frame_text(f, x + (float)(i * FONT_GLYPH_W), y, c, pal);
        if (f->nquad == at) return;
        UiQuad& q = f->quads[at];
        q.y0 += up; q.v0 += up / (float)FONT_ATLAS_H;
        q.y1 -= down; q.v1 -= down / (float)FONT_ATLAS_H;
    }
}

bool credits_frame(u32 tick, UiFrame* out) {
    static const char* const line[] = {
        "Core Awakening", "The system runs again", "",
        "A game by", "Ashahel", "",
        "Made for AROS", "Thank you to all who build it", "",
        "For Fred Fish", "who shared the disks", "",             // GDD v3 D2: a dedication, never a picture
        "And for you", "Thank you for playing",
    };
    constexpr u32 LINES = sizeof line / sizeof line[0];
    constexpr float TOP = 211.0f, END = 240.0f, STEP = 13.0f;
    if (tick >= CREDITS_TICKS) return false;
    float gone = (float)tick * (STEP * (float)LINES + END - TOP) / (float)CREDITS_TICKS;
    for (u32 i = 0; i < LINES; i++) roll_text(out, END + STEP * (float)i - gone, TOP, END, line[i], MENU_PAL_TEXT);
    return true;
}

// A line without quads for its blanks.
void page_text(UiFrame* f, float x, float y, const char* s, u8 pal) {
    for (u32 i = 0; s[i]; i++) {
        char c[2] = { s[i], 0 };
        if (s[i] != ' ') frame_text(f, x + (float)(i * FONT_GLYPH_W), y, c, pal);
    }
}

void lives_frame(u32 left, u32 of, UiFrame* out) {
    // A cat's face, 12 x 11: ears, head, chin, whiskers, eyes and nose. A lost one is its shadow.
    struct Part { u8 x0, y0, x1, y1, pal; };
    static const Part face[] = {
        { 1, 0, 2, 3, MENU_PAL_HILITE }, { 2, 1, 4, 3, MENU_PAL_HILITE }, { 10, 0, 11, 3, MENU_PAL_HILITE }, { 8, 1, 10, 3, MENU_PAL_HILITE },
        { 1, 3, 11, 9, MENU_PAL_HILITE }, { 3, 9, 9, 11, MENU_PAL_HILITE },
        { 0, 6, 3, 7, MENU_PAL_TEXT }, { 9, 6, 12, 7, MENU_PAL_TEXT }, { 0, 8, 3, 9, MENU_PAL_TEXT }, { 9, 8, 12, 9, MENU_PAL_TEXT },
        { 3, 4, 5, 6, MENU_PAL_PANEL }, { 7, 4, 9, 6, MENU_PAL_PANEL }, { 5, 7, 7, 8, MENU_PAL_PANEL },
    };
    frame_rect(out, 4.0f, 2.0f, 8.0f + (float)of * 15.0f, 17.0f, MENU_PAL_PANEL);
    for (u32 i = 0; i < of; i++) {
        float x = 7.0f + (float)i * 15.0f;
        for (u32 k = 0; k < (i < left ? 13u : 6u); k++) {
            const Part& p = face[k];
            frame_rect(out, x + (float)p.x0, 4.0f + (float)p.y0, x + (float)p.x1, 4.0f + (float)p.y1, i < left ? p.pal : (u8)MENU_PAL_EDGE);
        }
    }
}

bool line_frame(const char* text, UiFrame* out) {
    if (!text || !out) return false;
    u32 len = text_len(text);
    if (len == 0 || len > 38u || out->nquad + 1u + len > UI_QUAD_MAX) return false;
    char t[40] = {};
    put(t, sizeof t, text);
    for (char* c = t; *c; c++) if (*c >= 'a' && *c <= 'z') *c = (char)(*c - 'a' + 'A');
    // The glyphs that are there make room for one rect.
    for (u32 i = out->nquad; i > out->nrect; i--) out->quads[i] = out->quads[i - 1u];
    float x = ((float)UI_W - (float)(len * FONT_GLYPH_W)) / 2.0f;
    frame_rect(out, x - 4.0f, 242.0f, x + (float)(len * FONT_GLYPH_W) + 4.0f, 254.0f, MENU_PAL_PANEL);
    frame_text(out, x, 244.0f, t, MENU_PAL_TEXT);
    return true;
}
