// t-menu — M3o D192: the original 8x8 bitmap font (D187), the settings helpers
// and canonical spellings (D188), the in-game menu state machine and its
// logical-pixel frame (D189), in t-settings' style: its own check, a final
// `t-menu checks=<n> fails=<n>` line, then PASS t-menu or FAIL t-menu and rc 1
// on any failure.
//
// The three modules are pure: font.o, menu.o and settings.o link alone, with
// no platform object and no Vulkan. The render path that uploads the atlas and
// draws PIPE_TEXT is gated separately by the lavapipe frame gates; this test
// pins the data, the layout invariants and the key state machine.
#include <cstdio>
#include <cstring>
#include "font.h"
#include "menu.h"
#include "settings.h"

static int g_fail = 0;
static int g_checks = 0;

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

// ---------------------------------------------------------------------------
// D187: the font table, the glyph lookup and the atlas builder
// ---------------------------------------------------------------------------
static void font_checks() {
    check(FONT_GLYPH_W == 8 && FONT_GLYPH_H == 8, "D187: glyph cells are 8x8");
    check(FONT_ATLAS_W == 128 && FONT_ATLAS_H == 48 && FONT_ATLAS_BYTES == 24576,
          "D187: the atlas is 128x48 RGBA8 (24576 bytes)");
    check(FONT_COUNT == 95 && FONT_FIRST == 0x20 && FONT_LAST == 0x7E,
          "D187: the table covers printable ASCII 0x20..0x7E");

    static u8 atlas_a[FONT_ATLAS_BYTES];
    static u8 atlas_b[FONT_ATLAS_BYTES];
    font_atlas_build(atlas_a);
    font_atlas_build(atlas_b);
    check(std::memcmp(atlas_a, atlas_b, FONT_ATLAS_BYTES) == 0,
          "D187: atlas build is deterministic");
    check(font_atlas_hash(atlas_a) == font_atlas_hash(atlas_b),
          "D187: the atlas hash is deterministic");
    check(font_atlas_hash(atlas_a) != 0, "D187: the atlas hash is non-zero");

    // Independent FNV-1a 64 over the built bytes, so the hash is pinned to the
    // bytes and not merely stable.
    u64 h = 0xcbf29ce484222325ull;
    for (u32 i = 0; i < FONT_ATLAS_BYTES; i++) {
        h ^= (u64)atlas_a[i];
        h *= 0x100000001b3ull;
    }
    check(font_atlas_hash(atlas_a) == h, "D187: atlas hash is FNV-1a 64 of the bytes");
    check(font_atlas_hash(atlas_a) == 0x863031d39c22376dull,
          "D187: the built atlas hash is pinned to its glyph table");

    // Every pixel is transparent black or opaque white: the alpha test is the
    // glyph mask and the channel order of B8G8R8A8_UNORM is irrelevant.
    bool only_two = true;
    for (u32 p = 0; p < FONT_ATLAS_BYTES; p += 4) {
        u8 r = atlas_a[p], g = atlas_a[p + 1], b = atlas_a[p + 2], a = atlas_a[p + 3];
        if (!((r == 0 && g == 0 && b == 0 && a == 0) ||
              (r == 255 && g == 255 && b == 255 && a == 255))) {
            only_two = false;
            break;
        }
    }
    check(only_two, "D187: atlas pixels are transparent black or opaque white");

    // The table and atlas agree cell by cell for all 95 glyphs; the last atlas
    // cell (index 95) stays transparent, and every non-space glyph is drawn.
    bool cells_ok = true, lit_counts_ok = true;
    for (u32 i = 0; i < FONT_COUNT; i++) {
        u8 ch = (u8)(FONT_FIRST + i);
        u32 tx = 0, ty = 0;
        font_cell(ch, &tx, &ty);
        if (tx != (i % FONT_COLS) * 8u || ty != (i / FONT_COLS) * 8u) cells_ok = false;
        const u8* rows = font_glyph(ch);
        u32 lit = 0;
        for (u32 y = 0; y < 8u; y++) {
            for (u32 x = 0; x < 8u; x++) {
                bool bit = (rows[y] & (u8)(0x80u >> x)) != 0;
                if (bit) lit++;
                const u8* px = atlas_a + ((ty + y) * FONT_ATLAS_W + tx + x) * 4u;
                if (bit) {
                    if (!(px[0] == 255 && px[1] == 255 && px[2] == 255 && px[3] == 255))
                        cells_ok = false;
                } else {
                    if (!(px[0] == 0 && px[1] == 0 && px[2] == 0 && px[3] == 0))
                        cells_ok = false;
                }
            }
        }
        if (ch == ' ') {
            if (lit != 0) lit_counts_ok = false;
        } else if (lit == 0) {
            lit_counts_ok = false;
        }
    }
    check(cells_ok, "D187: the atlas holds every glyph's rows in its cell");
    check(lit_counts_ok, "D187: space is blank and every other printable glyph is drawn");
    bool tail_clear = true;
    for (u32 y = (FONT_COUNT / FONT_COLS) * FONT_GLYPH_H; y < FONT_ATLAS_H; y++) {
        for (u32 x = (FONT_COUNT % FONT_COLS) * FONT_GLYPH_W; x < FONT_ATLAS_W; x++) {
            const u8* px = atlas_a + (y * FONT_ATLAS_W + x) * 4u;
            if (px[0] || px[1] || px[2] || px[3]) tail_clear = false;
        }
    }
    check(tail_clear, "D187: the atlas's unused final cell is transparent");

    // The dotted zero and the letter O are distinct glyphs (the reason the
    // design asked for them), and a byte outside printable ASCII maps to '?'.
    check(std::memcmp(font_glyph('0'), font_glyph('O'), 8) != 0,
          "D187: dotted zero is distinct from capital O");
    check(std::memcmp(font_glyph((u8)0x00), font_glyph('?'), 8) == 0,
          "D187: NUL maps to '?'");
    check(std::memcmp(font_glyph((u8)0x7F), font_glyph('?'), 8) == 0,
          "D187: DEL maps to '?'");
    check(std::memcmp(font_glyph((u8)0xFF), font_glyph('?'), 8) == 0,
          "D187: a high byte maps to '?'");
    u32 ax = 0, ay = 0, qx = 0, qy = 0;
    font_cell((u8)0x01, &ax, &ay);
    font_cell('?', &qx, &qy);
    check(ax == qx && ay == qy, "D187: an out-of-range cell is '?''s cell");

    // Glyph cells never overlap and fit inside the atlas.
    bool bounds_ok = true;
    for (u32 i = 0; i < FONT_COUNT; i++) {
        u32 tx = 0, ty = 0;
        font_cell((u8)(FONT_FIRST + i), &tx, &ty);
        if (tx + FONT_GLYPH_W > FONT_ATLAS_W || ty + FONT_GLYPH_H > FONT_ATLAS_H) bounds_ok = false;
    }
    check(bounds_ok, "D187: every glyph cell lies inside the atlas");

    // Null pointers are refused without touching memory.
    font_cell('A', 0, 0);
    font_atlas_build(0);
    check(font_atlas_hash(0) == 0, "D187: a null atlas hashes to 0");
}

// ---------------------------------------------------------------------------
// D188: keys, canonical spellings and the menu's cycle helper
// ---------------------------------------------------------------------------
static void settings_helper_checks() {
    check(std::strcmp(settings_key(SET_FOG), "Kitty/Fog") == 0, "D188: fog key name");
    check(std::strcmp(settings_key(SET_POINTS), "Kitty/PointLights") == 0, "D188: points key name");
    check(std::strcmp(settings_key(SET_RES), "Kitty/Resolution") == 0, "D188: resolution key name");
    check(std::strcmp(settings_key((u8)SET_COUNT), "") == 0, "D188: out-of-range key is empty");
    check(std::strcmp(settings_key((u8)200), "") == 0, "D188: a far out-of-range key is empty");

    for (u8 i = 0; i < (u8)SET_COUNT; i++) {
        u8 field = 0xFF;
        check(settings_field(settings_key(i), &field) && field == i, "D188: field lookup round-trips");
    }
    u8 field = 0xAA;
    check(!settings_field("Kitty/Unknown", &field) && field == 0xAA, "D188: unknown key refused, field untouched");
    check(!settings_field("Kitty/Fog ", &field), "D188: key trailing space is not the key");
    check(!settings_field("", &field), "D188: empty key refused");
    check(!settings_field(0, &field), "D188: null key refused");
    check(!settings_field("Kitty/Fog", 0), "D188: null field pointer refused");

    Settings s = settings_default();
    check(std::strcmp(settings_value(s, SET_FOG), "ON") == 0, "D188: default fog spelling");
    check(std::strcmp(settings_value(s, SET_POINTS), "4") == 0, "D188: default points spelling");
    check(std::strcmp(settings_value(s, SET_RES), "FULL") == 0, "D188: default resolution spelling");
    check(std::strcmp(settings_value(s, (u8)SET_COUNT), "") == 0, "D188: out-of-range value is empty");
    s.fog = 0; s.points = 0; s.res = SET_RES_REDUCED;
    check(std::strcmp(settings_value(s, SET_FOG), "OFF") == 0, "D188: fog off spelling");
    check(std::strcmp(settings_value(s, SET_POINTS), "0") == 0, "D188: points 0 spelling");
    check(std::strcmp(settings_value(s, SET_RES), "REDUCED") == 0, "D188: reduced resolution spelling");
    s.points = 9;
    check(std::strcmp(settings_value(s, SET_POINTS), "") == 0, "D188: invalid points has no spelling");

    // Every canonical spelling for every field is accepted by the load grammar
    // and leaves the field at the value it named: the menu can only write
    // values settings_load reads back identically.
    bool canon_ok = true;
    for (u8 f = 0; f < (u8)SET_COUNT; f++) {
        for (u32 v = 0; v < 5u; v++) {
            Settings t = settings_default();
            if (f == SET_FOG) t.fog = (u8)(v & 1u);
            else if (f == SET_POINTS) t.points = (u8)v;
            else t.res = (u8)(v & 1u);
            const char* val = settings_value(t, f);
            Settings parsed = settings_default();
            if (!settings_parse(&parsed, settings_key(f), val)) canon_ok = false;
            if (std::memcmp(&parsed, &t, sizeof(Settings)) != 0) canon_ok = false;
        }
    }
    check(canon_ok, "D188: canonical spellings round-trip through settings_parse");

    // settings_cycle: fog and resolution flip, points wrap 0..4 both ways,
    // returns the new canonical spelling, and leaves bad inputs alone.
    Settings c = settings_default();
    check(std::strcmp(settings_cycle(&c, SET_FOG, 1), "OFF") == 0 && c.fog == 0,
          "D188: fog cycles ON to OFF");
    check(std::strcmp(settings_cycle(&c, SET_FOG, -1), "ON") == 0 && c.fog == 1,
          "D188: fog cycles OFF to ON on a left press");
    check(std::strcmp(settings_cycle(&c, SET_RES, 1), "REDUCED") == 0 && c.res == SET_RES_REDUCED,
          "D188: resolution cycles FULL to REDUCED");
    check(std::strcmp(settings_cycle(&c, SET_RES, -1), "FULL") == 0 && c.res == SET_RES_FULL,
          "D188: resolution cycles REDUCED to FULL");
    check(std::strcmp(settings_cycle(&c, SET_POINTS, 1), "0") == 0 && c.points == 0,
          "D188: points wrap 4 to 0 on a right press");
    check(std::strcmp(settings_cycle(&c, SET_POINTS, -1), "4") == 0 && c.points == 4,
          "D188: points wrap 0 to 4 on a left press");
    bool points_ok = true;
    c.points = 0;
    for (u32 v = 1; v <= 5u; v++) {
        char want[2] = { (char)('0' + (v % 5u)), 0 };
        const char* got = settings_cycle(&c, SET_POINTS, 1);
        if (std::strcmp(got, want) != 0 || c.points != (v % 5u)) points_ok = false;
    }
    check(points_ok, "D188: points advance right through 0..4 and wrap");
    points_ok = true;
    c.points = 0;
    for (u32 v = 1; v <= 5u; v++) {
        u32 wantv = (5u - (v % 5u)) % 5u;
        char want[2] = { (char)('0' + wantv), 0 };
        const char* got = settings_cycle(&c, SET_POINTS, -1);
        if (std::strcmp(got, want) != 0 || c.points != wantv) points_ok = false;
    }
    check(points_ok, "D188: points step left through 0..4 and wrap");
    Settings before = c;
    check(std::strcmp(settings_cycle(&c, (u8)SET_COUNT, 1), "") == 0 &&
          std::memcmp(&c, &before, sizeof c) == 0, "D188: unknown field cycle is a no-op");
    const char* null_cycle = settings_cycle(0, SET_FOG, 1);
    check(null_cycle && null_cycle[0] == 0, "D188: null cycle target returns the empty spelling");
}

// ---------------------------------------------------------------------------
// D189: the menu state machine
// ---------------------------------------------------------------------------
static void menu_state_checks() {
    MenuState m;
    std::memset(&m, 0xAA, sizeof m);
    menu_init(&m);
    check(m.open == 0 && m.sel == 0, "D189: menu starts closed on row 0");
    menu_init(0);   // must not dereference

    Settings s = settings_default();
    Settings s_before = s;
    u8 field = 0x77;

    // Closed: every non-Esc key is ignored and returns false.
    const u8 arrow_keys[] = { PLK_UP, PLK_DOWN, PLK_LEFT, PLK_RIGHT, PLK_NONE, 99 };
    bool closed_ok = true;
    for (u32 i = 0; i < sizeof arrow_keys; i++) {
        u8 f = 0x77;
        if (menu_key(m, s, arrow_keys[i], &f) || m.open != 0 || f != 0x77) closed_ok = false;
    }
    check(closed_ok, "D189: closed menu ignores everything but Esc");
    check(std::memcmp(&s, &s_before, sizeof s) == 0, "D189: closed menu leaves settings alone");

    // Esc opens, selects row 0 and reports no setting change.
    field = 0x77;
    check(!menu_key(m, s, PLK_ESC, &field), "D189: Esc open reports no setting change");
    check(m.open == 1 && m.sel == SET_FOG, "D189: Esc opens the menu on row 0");

    // Up/Down move the selection with wrap-around, never change a setting.
    field = 0x77;
    check(!menu_key(m, s, PLK_DOWN, &field) && m.sel == SET_POINTS && field == 0x77, "D189: Down moves to row 1");
    check(!menu_key(m, s, PLK_DOWN, &field) && m.sel == SET_RES, "D189: Down moves to row 2");
    check(!menu_key(m, s, PLK_DOWN, &field) && m.sel == SET_FOG, "D189: Down wraps row 2 to row 0");
    check(!menu_key(m, s, PLK_UP, &field) && m.sel == SET_RES, "D189: Up wraps row 0 to row 2");
    check(!menu_key(m, s, PLK_UP, &field) && m.sel == SET_POINTS, "D189: Up moves to row 1");
    check(!menu_key(m, s, PLK_UP, &field) && m.sel == SET_FOG, "D189: Up moves to row 0");

    // Left/Right cycle the selected row and name its field.
    field = 0x77;
    check(menu_key(m, s, PLK_RIGHT, &field) && field == SET_FOG && s.fog == 0,
          "D189: Right cycles fog ON to OFF and reports SET_FOG");
    check(menu_key(m, s, PLK_RIGHT, &field) && field == SET_FOG && s.fog == 1,
          "D189: Right cycles fog OFF to ON");
    check(menu_key(m, s, PLK_LEFT, &field) && field == SET_FOG && s.fog == 0,
          "D189: Left cycles fog back");
    // Row 1: points, right 4->0.
    m.sel = SET_POINTS;
    check(menu_key(m, s, PLK_RIGHT, &field) && field == SET_POINTS && s.points == 0,
          "D189: Right on row 1 cycles points 4 to 0");
    check(menu_key(m, s, PLK_LEFT, &field) && field == SET_POINTS && s.points == 4,
          "D189: Left on row 1 cycles points 0 to 4");
    // Row 2: resolution.
    m.sel = SET_RES;
    check(menu_key(m, s, PLK_RIGHT, &field) && field == SET_RES && s.res == SET_RES_REDUCED,
          "D189: Right on row 2 cycles resolution to REDUCED");
    check(menu_key(m, s, PLK_LEFT, &field) && field == SET_RES && s.res == SET_RES_FULL,
          "D189: Left on row 2 cycles resolution to FULL");

    // A null field pointer still updates the setting.
    check(menu_key(m, s, PLK_RIGHT, 0) && s.res == SET_RES_REDUCED,
          "D189: a null field pointer still cycles the setting");

    // Unknown keys while open are ignored.
    Settings frozen = s;
    check(!menu_key(m, s, PLK_NONE, &field) && std::memcmp(&s, &frozen, sizeof s) == 0,
          "D189: an unknown key while open changes nothing");

    // Esc closes; reopening resets the selected row to 0.
    m.sel = SET_RES;
    field = 0x77;
    check(!menu_key(m, s, PLK_ESC, &field) && m.open == 0, "D189: Esc closes the menu");
    check(std::memcmp(&s, &frozen, sizeof s) == 0, "D189: closing leaves the settings alone");
    check(!menu_key(m, s, PLK_ESC, &field) && m.open == 1 && m.sel == SET_FOG,
          "D189: reopening resets the selection to row 0");
}

// ---------------------------------------------------------------------------
// D189: the frame layout in logical 320x256 pixels
// ---------------------------------------------------------------------------
static bool quads_equal(const UiFrame& a, const UiFrame& b) {
    if (a.nrect != b.nrect || a.nquad != b.nquad) return false;
    if (std::memcmp(a.quads, b.quads, (size_t)a.nquad * sizeof(UiQuad)) != 0) return false;
    return true;
}

static void menu_frame_checks() {
    MenuState m;
    menu_init(&m);
    m.open = 1;
    Settings s = settings_default();

    UiFrame a, b;
    menu_frame(m, s, &a);
    menu_frame(m, s, &b);
    check(quads_equal(a, b), "D189: the frame builder is deterministic");
    check(a.nrect == 4, "D189: the panel has four background rects");
    check(a.nrect <= a.nquad && a.nquad <= UI_QUAD_MAX, "D189: frame counts fit the capacity");
    // Default: 4 rects + 78 glyphs (title, three labels, three values, two hints).
    check(a.nquad == 4u + 78u, "D189: default open frame has 4 rects and 78 glyph quads");

    // Capacity/guard: a null output is refused silently.
    menu_frame(m, s, 0);

    // Rects come first, are axis aligned with positive extent, and ignore UVs.
    bool rect_ok = true;
    for (u32 i = 0; i < a.nrect; i++) {
        const UiQuad& q = a.quads[i];
        if (!(q.x1 > q.x0) || !(q.y1 > q.y0) || q.u0 || q.v0 || q.u1 || q.v1 || q.pad[0] || q.pad[1] || q.pad[2])
            rect_ok = false;
        if (q.x0 < 0.0f || q.y0 < 0.0f || q.x1 > (float)UI_W || q.y1 > (float)UI_H) rect_ok = false;
    }
    check(rect_ok, "D189: rects come first, are positive, in-grid and carry no UVs");

    // Glyphs come after the rects, use only atlas UVs, are 8x8 cells, and stay
    // inside the logical grid. No glyph UV falls outside the built atlas.
    auto near = [](float x, float y) {
        float d = x - y;
        if (d < 0.0f) d = -d;
        return d < 0.00001f;
    };
    bool glyph_ok = true;
    const float du = (float)FONT_GLYPH_W / (float)FONT_ATLAS_W;
    const float dv = (float)FONT_GLYPH_H / (float)FONT_ATLAS_H;
    for (u32 i = a.nrect; i < a.nquad; i++) {
        const UiQuad& q = a.quads[i];
        if (!(q.x1 > q.x0) || !(q.y1 > q.y0)) glyph_ok = false;
        if (q.x1 - q.x0 != (float)FONT_GLYPH_W || q.y1 - q.y0 != (float)FONT_GLYPH_H) glyph_ok = false;
        if (!near(q.u1 - q.u0, du) || !near(q.v1 - q.v0, dv)) glyph_ok = false;
        if (q.u0 < 0.0f || q.v0 < 0.0f || q.u1 > 1.0f || q.v1 > 1.0f) glyph_ok = false;
        if (q.x0 < 0.0f || q.y0 < 0.0f || q.x1 > (float)UI_W || q.y1 > (float)UI_H) glyph_ok = false;
        if (q.pad[0] || q.pad[1] || q.pad[2]) glyph_ok = false;
        if (q.pal != 0 && q.pal != 7 && q.pal != 12 && q.pal != 13) glyph_ok = false;
    }
    check(glyph_ok, "D189: glyphs reuse the rects' order with valid 8x8 atlas quads");

    // The panel backdrop is the dark panel surrounded by the edge colour, and
    // one highlight bar marks the selected row. At sel 0 the bar's y is the
    // first row; moving down moves it by one row step, with no other rect
    // moving or changing palette.
    auto gold_count = [&](const UiFrame& f) {
        u32 n = 0;
        for (u32 i = 0; i < f.nrect; i++) if (f.quads[i].pal == 7) n++;
        return n;
    };
    check(gold_count(a) == 1, "D189: exactly one selected-row highlight rect");
    float bar_y[3];
    for (u32 row = 0; row < (u32)SET_COUNT; row++) {
        MenuState mr = m;
        mr.sel = (u8)row;
        UiFrame f;
        menu_frame(mr, s, &f);
        u32 bi = f.nrect;
        for (u32 i = 0; i < f.nrect; i++) if (f.quads[i].pal == 7) bi = i;
        check(bi < f.nrect, "D189: every row has a highlight rect");
        if (bi >= f.nrect) continue;
        bar_y[row] = f.quads[bi].y0;
        check(f.quads[bi].x0 < f.quads[bi].x1 &&
              f.quads[bi].y0 < f.quads[bi].y1, "D189: highlight has positive extent");
        check(f.quads[bi].x0 >= 0.0f && f.quads[bi].x1 <= (float)UI_W &&
              f.quads[bi].y0 >= 0.0f && f.quads[bi].y1 <= (float)UI_H,
              "D189: highlight lies in the grid");
    }
    check(bar_y[1] > bar_y[0] && bar_y[2] > bar_y[1],
          "D189: the highlight moves down one row per selection");

    // Selected row text switches to the dark panel colour (on the gold bar),
    // while unselected rows keep the near-white text colour.
    auto styled_text = [&](const UiFrame& f, u8 want_pal) {
        u32 n = 0;
        for (u32 i = f.nrect; i < f.nquad; i++) if (f.quads[i].pal == want_pal) n++;
        return n;
    };
    check(styled_text(a, 13) > 0 && styled_text(a, 0) == 5,
          "D189: selected row text and value use the panel colour");
    {
        MenuState m1 = m;
        m1.sel = 1;
        UiFrame f;
        menu_frame(m1, s, &f);
        check(f.nquad == a.nquad, "D189: changing the selection keeps the glyph count");
        check(!quads_equal(a, f), "D189: changing the selection changes the frame");
    }

    // Changing each setting changes the frame (value glyphs or count) while
    // the rects remain the same.
    {
        Settings s2 = s;
        s2.fog = 0;
        UiFrame f;
        menu_frame(m, s2, &f);
        check(f.nrect == a.nrect, "D189: fog value change keeps the rects");
        check(!quads_equal(a, f), "D189: fog value change changes the frame");
        // ON (2) -> OFF (3): one more glyph.
        check(f.nquad == a.nquad + 1u, "D189: OFF is one glyph longer than ON");
    }
    {
        Settings s2 = s;
        s2.points = 0;
        UiFrame f;
        menu_frame(m, s2, &f);
        check(f.nquad == a.nquad, "D189: point count 4 to 0 keeps the glyph count");
        check(!quads_equal(a, f), "D189: point count change changes the frame");
    }
    {
        Settings s2 = s;
        s2.res = SET_RES_REDUCED;
        UiFrame f;
        menu_frame(m, s2, &f);
        check(f.nquad == a.nquad + 3u, "D189: REDUCED is three glyphs longer than FULL");
        check(!quads_equal(a, f), "D189: resolution change changes the frame");
    }

    // The value is right-aligned: on every row the value glyphs end at the
    // same right edge (262), while each row's label starts on the left.
    {
        UiFrame f;
        menu_frame(m, s, &f);
        bool right_ok = true;
        for (u32 row = 0; row < (u32)SET_COUNT; row++) {
            float y = 96.0f + (float)row * 24.0f;
            float max_x = 0.0f;
            u32 vals = 0;
            for (u32 i = f.nrect; i < f.nquad; i++) {
                const UiQuad& q = f.quads[i];
                if (q.y0 == y && q.x0 >= 150.0f) {
                    vals++;
                    if (q.x1 > max_x) max_x = q.x1;
                }
            }
            if (vals == 0 || max_x != 262.0f) right_ok = false;
        }
        check(right_ok, "D189: the value column ends at the same right edge");
        check(f.nquad > 0, "D189: open menu emits glyph quads");
    }

    // A closed or stale selection still builds a safe, capped frame.
    {
        MenuState bad = m;
        bad.sel = 250;
        UiFrame f;
        menu_frame(bad, s, &f);
        check(f.nquad == a.nquad && f.nrect == a.nrect && quads_equal(f, a),
              "D189: an out-of-range selection clamps to row 0");
        MenuState closed;
        menu_init(&closed);
        UiFrame fc;
        menu_frame(closed, s, &fc);
        check(quads_equal(fc, a), "D189: a closed menu builds the same layout");
    }
}

// ---------------------------------------------------------------------------
// D246: the requester dialog, added to a room's rect-only frame
// ---------------------------------------------------------------------------
// The dialog's last rect is the highlight behind the selected button.
static float highlight_x(const UiFrame& f) { return f.quads[f.nrect - 1].x0; }

static void requester_checks() {
    static UiFrame f, before;
    std::memset(&f, 0, sizeof f);
    f.nrect = f.nquad = 5;                             // a room's five rects
    before = f;
    requester_frame(0, &f);
    check(f.nrect == 8 && f.nquad > f.nrect, "D246: three rects, then the glyphs");
    check(f.nquad - 5 <= REQ_QUADS, "D246: the dialog fits its bound");
    check(std::memcmp(f.quads, before.quads, 5 * sizeof(UiQuad)) == 0, "D246: the room's rects stay");
    check(highlight_x(f) == 84.0f, "D246: Retry is highlighted");
    f = before;
    requester_frame(1, &f);
    check(highlight_x(f) == 164.0f, "D246: Cancel is highlighted");

    before = f;                                        // it holds glyphs now
    requester_frame(0, &f);
    check(quads_equal(f, before), "D246: a frame with glyphs is left alone");
    f.nrect = f.nquad = UI_QUAD_MAX - REQ_QUADS + 1;
    before = f;
    requester_frame(0, &f);
    check(quads_equal(f, before), "D246: a nearly full frame is left alone");
    f.nrect = f.nquad = UI_QUAD_MAX - REQ_QUADS;
    requester_frame(0, &f);
    check(f.nquad > UI_QUAD_MAX - REQ_QUADS && f.nquad <= UI_QUAD_MAX, "D246: the last fit fits");
}

int main() {
    font_checks();
    settings_helper_checks();
    menu_state_checks();
    menu_frame_checks();
    requester_checks();

    std::printf("t-menu checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-menu\n" : "PASS t-menu\n");
    return g_fail ? 1 : 0;
}
