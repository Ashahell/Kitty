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
#include <initializer_list>
#include "font.h"
#include "menu.h"
#include "story.h"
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
    check(font_atlas_hash(atlas_a) == 0xa9554ea462f6bf4dull,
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

    // D324: letters never touch: the eighth column is empty in every glyph but the underscore.
    bool apart = true;
    for (u32 c = FONT_FIRST; c <= FONT_LAST; c++)
        for (u32 y = 0; y < 8u; y++) apart = apart && (c == '_' || !(font_glyph((u8)c)[y] & 1u));
    check(apart, "D324: a column of space between any two letters");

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
            else if (f == SET_RES) t.res = (u8)(v & 1u);
            else t.full = (u8)(v & 1u);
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
// D189, M4h D263: the menu's pages and what the keys do on them
// ---------------------------------------------------------------------------
static void keys(MenuState& m, Settings& s, const char* k) {
    for (; *k; k++)
        menu_key(m, s, *k == 'u' ? PLK_UP : *k == 'd' ? PLK_DOWN : *k == 'l' ? PLK_LEFT : *k == 'r' ? PLK_RIGHT
                 : *k == 'e' ? PLK_ESC : PLK_FIRE, 0);
}

static MenuState opened(bool saves) {
    MenuState m;
    menu_init(&m);
    m.saves = saves;
    m.state[0] = MENU_GAME_USED;
    m.at[0] = 3;
    m.state[2] = MENU_GAME_BAD;
    Settings s = settings_default();
    menu_key(m, s, PLK_ESC, 0);
    return m;
}

static void menu_state_checks() {
    MenuState m;
    std::memset(&m, 0xAA, sizeof m);
    menu_init(&m);
    check(m.open == 0 && m.sel == 0 && m.page == MENU_MAIN && !m.act && !m.wait, "D189: menu starts closed on row 0");
    menu_init(0);   // must not dereference
    Settings s = settings_default(), before = s;
    u8 field = 0x77;
    const u8 others[] = { PLK_UP, PLK_DOWN, PLK_LEFT, PLK_RIGHT, PLK_FIRE, PLK_RETRY, PLK_NONE, 99 };
    bool ok = true;
    for (u8 k : others) if (menu_key(m, s, k, &field) || m.open || m.quit || m.act || field != 0x77) ok = false;
    check(ok && !std::memcmp(&s, &before, sizeof s), "D189: closed menu ignores everything but Esc");

    // MAIN: the rows with and without saves.
    m = opened(true);
    check(m.open && m.page == MENU_MAIN && m.sel == 0, "D189: Esc opens the menu on row 0");
    check(menu_rows(m) == 6 && menu_item(m, 1) == MENU_LOAD_GAME && menu_item(m, 5) == MENU_QUIT, "D263: six rows");
    MenuState n = opened(false);
    check(menu_rows(n) == 4 && menu_item(n, 0) == MENU_CONTINUE && menu_item(n, 1) == MENU_CONTROLS &&
          menu_item(n, 3) == MENU_QUIT, "D263: no LOAD and NEW without saves");
    keys(m, s, "u"); check(m.sel == 5, "D189: Up wraps to the last row");
    keys(m, s, "d"); check(m.sel == 0, "D189: Down wraps to row 0");
    keys(m, s, "lr"); check(m.sel == 0 && m.open && !m.act, "D263: Left and Right do nothing on MAIN");
    keys(m, s, "f"); check(!m.open && !m.act && !m.quit, "D263: CONTINUE closes");
    m = opened(true); keys(m, s, "e"); check(!m.open, "D189: Esc closes");
    m = opened(true); keys(m, s, "uf"); check(m.quit == 1, "D256: FIRE on QUIT quits");
    n = opened(false); keys(n, s, "uf"); check(n.quit == 1, "D256: also without saves");

    // Esc and BACK lead back to the row that opened the page.
    const struct { bool saves; const char* in; u8 page, sel; } pages[] = {
        { true, "df", MENU_LOAD, 1 }, { true, "ddf", MENU_NEW, 2 }, { true, "dddf", MENU_KEYS, 3 },
        { true, "ddddf", MENU_SETTINGS, 4 }, { false, "df", MENU_KEYS, 1 }, { false, "ddf", MENU_SETTINGS, 2 } };
    for (const auto& c : pages) {
        for (const char* out : { "e", "uf" }) {
            MenuState p = opened(c.saves);
            keys(p, s, c.in);
            check(p.open && p.page == c.page && p.sel == 0, "D263: the page opens on row 0");
            keys(p, s, out);
            check(p.open && p.page == MENU_MAIN && p.sel == c.sel && !p.act, "D263: and leads back to its row");
        }
    }

    // LOAD: only a used game; it opens on the game being played.
    m = opened(true); keys(m, s, "dff"); check(!m.open && m.act == MENU_DO_LOAD && m.arg == 0, "D262: load slot 1");
    m = opened(true); keys(m, s, "dfdf"); check(m.open && !m.act, "D262: an empty slot does not load");
    m = opened(true); keys(m, s, "dfddf"); check(m.open && !m.act, "D262: a damaged slot does not load");
    m = opened(true); m.game = 2; keys(m, s, "df"); check(m.sel == 2, "D262: LOAD opens on the slot in use");

    // NEW: an empty game starts, any other asks first, and keeping it is the first answer.
    m = opened(true); keys(m, s, "ddfdf"); check(!m.open && m.act == MENU_DO_NEW && m.arg == 1, "D262: start in slot 2");
    for (u8 g : { (u8)0, (u8)2 }) {
        const char* in = g ? "ddfddf" : "ddff";
        m = opened(true); keys(m, s, in);
        check(m.open && m.page == MENU_ERASE && m.sel == 0 && !m.act, "D262: a slot in use asks first");
        keys(m, s, "f"); check(m.page == MENU_NEW && m.sel == g && !m.act, "D262: KEEP leads back");
        keys(m, s, "fe"); check(m.page == MENU_NEW && m.sel == g && !m.act, "D262: so does Esc");
        keys(m, s, "fdf"); check(!m.open && m.act == MENU_DO_NEW && m.arg == g, "D262: ERASE starts over");
    }

    // SETTINGS: Left/Right cycle, FIRE is Right, and the field is reported.
    m = opened(true); keys(m, s, "ddddf");
    check(menu_key(m, s, PLK_RIGHT, &field) && field == SET_FOG && s.fog == 0, "D189: Right cycles fog");
    check(menu_key(m, s, PLK_LEFT, &field) && s.fog == 1, "D189: Left cycles it back");
    check(menu_key(m, s, PLK_FIRE, &field) && s.fog == 0, "D258: FIRE does what Right does");
    m.sel = SET_POINTS; check(menu_key(m, s, PLK_RIGHT, &field) && field == SET_POINTS && s.points == 0, "D189: points 4 to 0");
    check(menu_key(m, s, PLK_LEFT, &field) && s.points == 4, "D189: points 0 to 4");
    m.sel = SET_RES; check(menu_key(m, s, PLK_RIGHT, 0) && s.res == SET_RES_REDUCED, "D189: a null field still cycles");
    m.sel = SET_DISPLAY; check(menu_key(m, s, PLK_RIGHT, &field) && field == SET_DISPLAY && !s.full, "D255: a window");
    before = s;
    m.sel = SET_COUNT; check(!menu_key(m, s, PLK_RIGHT, &field) && !menu_key(m, s, PLK_NONE, &field) &&
                             !std::memcmp(&s, &before, sizeof s) && m.page == MENU_SETTINGS, "D263: BACK has no value");

    // The mouse. On SETTINGS the bar of row n is 14..170 by 92 + 21n .. 108 + 21n.
    s = settings_default(); m.sel = 0;
    check(menu_click(m, s, 14.0f, 92.0f, &field) && field == SET_FOG && !s.fog, "D258: the bar's first corner");
    check(!menu_click(m, s, 13.0f, 100.0f, &field) && !menu_click(m, s, 170.0f, 100.0f, &field) &&
          !menu_click(m, s, 100.0f, 108.0f, &field) && !s.fog, "D258: beside a bar is nothing");
    check(!menu_click(m, s, 100.0f, 185.0f, &field) && m.page == MENU_MAIN, "D263: a click on BACK");
    menu_click(m, s, 100.0f, 185.0f, 0);
    check(m.quit == 1, "D258: a click on QUIT, 17 pixels apart on MAIN");
    m = opened(true); m.open = 0; menu_click(m, s, 100.0f, 185.0f, 0); check(!m.quit, "D258: a closed menu ignores clicks");
}

// M4h D261: choosing a key, and the key table itself.
static void menu_keys_checks() {
    Settings s = settings_default();
    KeySet k = { { 10, 11, 12, 13, 14, 15, 16 } };
    const u16 esc = 41;
    MenuState m = opened(true);
    keys(m, s, "dddff");
    check(m.wait == 1, "D261: FIRE on an action waits for its key");
    check(!menu_raw(m, &k, 14, true, esc) && m.wait == 1, "D261: a press before the release does not count");
    menu_raw(m, &k, 14, false, esc);
    keys(m, s, "dufr"); check(m.wait == 2 && m.sel == 0, "D261: the menu's keys rest while it waits");
    check(menu_raw(m, &k, 30, true, esc) && k.raw[KEY_UP] == 30 && !m.wait, "D261: the next press is the key");
    check(!menu_raw(m, &k, 31, true, esc) && k.raw[KEY_UP] == 30, "D261: only that one");
    keys(m, s, "f"); menu_raw(m, &k, 14, false, esc);
    check(!menu_raw(m, &k, esc, true, esc) && !m.wait && m.open && m.page == MENU_KEYS && k.raw[KEY_UP] == 30,
          "D261: Esc keeps the old key and the page");
    keys(m, s, "f"); menu_raw(m, &k, 14, false, esc);
    check(menu_raw(m, &k, 15, true, esc) && k.raw[KEY_UP] == 15 && k.raw[KEY_RESTART] == 30, "D261: a used key trades");
    menu_click(m, s, 100.0f, 100.0f, 0); check(m.wait == 2, "D261: a click waits for a press at once");
    menu_click(m, s, 100.0f, 100.0f, 0); check(!m.wait, "D261: and a click ends it");
    keys(m, s, "uuf"); check(m.act == MENU_DO_KEYS && m.open && m.page == MENU_KEYS, "D261: DEFAULTS");

    check(keys_lookup(k, 15) == PLK_UP && keys_lookup(k, 30) == PLK_RETRY && keys_lookup(k, 14) == PLK_FIRE &&
          keys_lookup(k, 10) == PLK_NONE && keys_lookup(k, KEY_RAW_NONE) == PLK_NONE, "D261: the lookup");
    check(keys_lookup(k, 16) == PLK_REWIND, "D287: the rewind key");
    KeySet kept = k;
    keys_bind(&k, KEY_COUNT, 5); keys_bind(&k, KEY_UP, KEY_RAW_NONE); keys_bind(0, KEY_UP, 5);
    keys_bind(&k, KEY_UP, 15);
    check(!std::memcmp(&k, &kept, sizeof k), "D261: no action, no key, no table, the same key");
    k = { { 0x52, 0x51, 0x4F, 0x50, 5, 0x120, 0x2A } };
    char t[KEYS_TEXT];
    keys_format(k, t);
    check(!std::strcmp(t, "52 51 4F 50 05 120 2A"), "D261: the variable's text");
    KeySet r = { { 1, 2, 3, 4, 5, 6, 7 } };
    check(keys_parse(&r, t, esc) && !std::memcmp(&r, &k, sizeof k), "D261: it reads back");
    KeySet wide = { { 0xFFF0, 0xFFF1, 0xFFF2, 0xFFF3, 0xFFF4, 0xFFF5, 0xFFF6 } };
    keys_format(wide, t);
    check(std::strlen(t) + 1 == KEYS_TEXT && keys_parse(&r, t, esc) && !std::memcmp(&r, &wide, sizeof r), "D261: the widest codes fit");
    check(keys_parse(&r, "a b c d e f 10", esc) && r.raw[5] == 15, "D261: small letters and one digit");
    r = { { 1, 2, 3, 4, 5, 6, 7 } };
    check(keys_parse(&r, "a b c d e f", esc) && r.raw[0] == 10 && r.raw[KEY_REWIND] == 7, "D287: six codes keep the rewind key");
    r = { { 1, 2, 3, 4, 5, 6, 7 } };
    check(keys_parse(&r, "7 2 3 4 5 6", esc) && r.raw[KEY_UP] == 7 && r.raw[KEY_REWIND] == 1, "D287: or give it a free one");
    kept = r;
    bool refused = true;
    for (const char* bad : { "", " ", "1 2 3 4 5", "1 2 3 4 5 6 7 8", "1 2 3 4 5 6 6", "1 2 3 4 5 6 ", " 1 2 3 4 5 6", "1  2 3 4 5 6",
                             "1 2 3 4 5 5", "1 2 3 4 5 29", "1 2 3 4 5 FFFF", "1 2 3 4 5 10000", "1 2 3 4 5 x" })
        if (keys_parse(&r, bad, esc) || std::memcmp(&r, &kept, sizeof r)) { refused = false; std::printf("took '%s'\n", bad); }
    check(refused, "D261: anything else is refused");
}

// M4h D263: every page, on every row, fits the panel and no two glyphs overlap.
static void menu_pages_checks() {
    Settings s = settings_default();
    s.res = SET_RES_REDUCED;
    MenuState m = opened(true);
    for (u32 g = 0; g < 3; g++) { m.state[g] = MENU_GAME_USED; m.at[g] = 5; }
    for (u32 i = 0; i < KEY_COUNT; i++) std::memcpy(m.key[i], "WWWWWWWWW", 10);
    bool fits = true, apart = true;
    u32 most = 0;
    for (u8 page = 0; page <= MENU_SETTINGS; page++) for (u8 wait = 0; wait < 3; wait++) {
        m.page = page;
        if (wait && page != MENU_KEYS) continue;
        m.wait = wait;
        for (u32 row = 0; row < menu_rows(m); row++) {
            m.sel = m.game = (u8)row;
            UiFrame f;
            menu_frame(m, s, &f);
            if (f.nquad > most) most = f.nquad;
            for (u32 i = f.nrect; i < f.nquad; i++) {
                const UiQuad& q = f.quads[i];
                if (q.x0 < 20.0f || q.x1 > 164.0f || q.y0 < 60.0f || q.y1 > 228.0f) fits = false;
                for (u32 j = f.nrect; j < i; j++) {
                    const UiQuad& o = f.quads[j];
                    if (q.x0 < o.x1 && o.x0 < q.x1 && q.y0 < o.y1 && o.y0 < q.y1) apart = false;
                }
            }
            if (f.quads[3].y1 > 198.0f || f.quads[3].y0 <= 87.0f) fits = false;   // the bar
        }
    }
    check(fits, "D263: every page fits the panel");
    check(apart, "D263: no text overlaps");
    check(most < UI_QUAD_MAX, "D263: no page reaches the capacity, so none is cut");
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
    m.page = MENU_SETTINGS;
    Settings s = settings_default();

    UiFrame a, b;
    menu_frame(m, s, &a);
    menu_frame(m, s, &b);
    check(quads_equal(a, b), "D189: the frame builder is deterministic");
    check(a.nrect == 4, "D189: the panel has four background rects");
    check(a.nrect <= a.nquad && a.nquad <= UI_QUAD_MAX, "D189: frame counts fit the capacity");
    // 4 rects + 92 glyphs (title, five labels, four values, three hints).
    check(a.nquad == 4u + 92u, "D189: the SETTINGS page has 4 rects and 92 glyph quads");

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
    float bar_y[SET_COUNT + 1] = {};
    for (u32 row = 0; row < (u32)SET_COUNT + 1u; row++) {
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
    check(bar_y[1] > bar_y[0] && bar_y[2] > bar_y[1] && bar_y[3] > bar_y[2] && bar_y[4] > bar_y[3],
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
            float y = 96.0f + (float)row * 21.0f;
            float max_x = 0.0f;
            u32 vals = 0;
            for (u32 i = f.nrect; i < f.nquad; i++) {
                const UiQuad& q = f.quads[i];
                if (q.y0 == y && q.x0 >= 150.0f) {
                    vals++;
                    if (q.x1 > max_x) max_x = q.x1;
                }
            }
            if (vals == 0 || max_x != 164.0f) right_ok = false;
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
        closed.page = MENU_SETTINGS;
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

// D259, D283: the line at the bottom, added to a room's frame
static void hint_checks() {
    static UiFrame f, before;
    std::memset(&f, 0, sizeof f);
    f.nrect = f.nquad = UI_QUAD_MAX - 10;
    before = f;
    check(line_frame("esc: menu", &f) && f.nrect == before.nrect + 1 && f.nquad == UI_QUAD_MAX, "D259: the last fit fits");
    check(std::memcmp(f.quads, before.quads, before.nquad * sizeof(UiQuad)) == 0, "D259: the room's rects stay");
    const UiQuad p = f.quads[before.nrect];
    check(p.x0 == 120.0f && p.x1 == 200.0f && p.y0 == 242.0f && p.y1 == 254.0f, "D259: ESC: MENU keeps its panel");
    f = before;
    f.nrect = ++f.nquad;
    before = f;
    check(!line_frame("esc: menu", &f) && quads_equal(f, before), "D259: a nearly full frame is left alone");
    // Added after the dialog's text: one more rect, the dialog's glyphs unchanged behind it.
    std::memset(&f, 0, sizeof f);
    requester_frame(0, &f);
    before = f;
    check(line_frame("Fire: ok", &f) && f.nrect == before.nrect + 1 && f.nquad == before.nquad + 9, "D283: it joins a dialog");
    check(std::memcmp(f.quads, before.quads, before.nrect * sizeof(UiQuad)) == 0 &&
          std::memcmp(f.quads + f.nrect, before.quads + before.nrect, (before.nquad - before.nrect) * sizeof(UiQuad)) == 0,
          "D283: the dialog stays as it was");
    static UiFrame up;
    std::memset(&up, 0, sizeof up);
    requester_frame(0, &up);
    check(line_frame("FIRE: OK", &up) && quads_equal(up, f), "D283: letters are shown as capitals");
    // 38 letters fit the screen, 39 do not; an empty line adds nothing.
    char t[40];
    std::memset(t, 'w', 39);
    t[39] = 0;
    std::memset(&f, 0, sizeof f);
    before = f;
    check(!line_frame(t, &f) && !line_frame("", &f) && !line_frame(0, &f) && quads_equal(f, before), "D283: too long or empty: nothing");
    t[38] = 0;
    check(line_frame(t, &f) && f.quads[0].x0 >= 0.0f && f.quads[0].x1 <= (float)UI_W, "D283: 38 letters fit the screen");
}

// M4i D267: the WORKBENCH row, and D266: the hub's two lines.
static void workbench_checks() {
    Settings s = settings_default();
    for (u32 i = 0; i < 4; i++) {
        bool saves = (i & 1) != 0, hub = (i & 2) != 0;
        MenuState m = opened(saves);
        m.hub = hub;
        u8 want[MENU_ITEMS];
        u32 n = 0;
        want[n++] = MENU_CONTINUE;
        if (hub) want[n++] = MENU_WORKBENCH;
        if (saves) { want[n++] = MENU_LOAD_GAME; want[n++] = MENU_NEW_GAME; }
        want[n++] = MENU_CONTROLS;
        want[n++] = MENU_SETTINGS_ROW;
        want[n++] = MENU_QUIT;
        bool ok = menu_rows(m) == n;
        for (u32 r = 0; r < n; r++) ok = ok && menu_item(m, r) == want[r];
        check(ok, "D267: MAIN's rows for each mix of saves and hub");
        for (u32 r = 0; r < n; r++) {
            MenuState q = m;
            q.sel = (u8)r;
            menu_key(q, s, PLK_FIRE, 0);
            if (want[r] == MENU_WORKBENCH) check(!q.open && q.act == MENU_DO_HUB, "D267: WORKBENCH asks for the hub");
            if (!q.open || q.page == MENU_MAIN) continue;
            menu_key(q, s, PLK_ESC, 0);
            check(q.open && q.page == MENU_MAIN && q.sel == r, "D267: ESC leads back to the row");
        }
        UiFrame f;
        menu_frame(m, s, &f);
        float low = 0.0f;
        for (u32 k = f.nrect; k < f.nquad; k++)
            if (f.quads[k].y1 > low && f.quads[k].y0 < 198.0f) low = f.quads[k].y1;
        check(f.nquad < UI_QUAD_MAX && low <= 194.0f, "D267: the rows stay above the hints");
    }
    UiFrame f;
    std::memset(&f, 0, sizeof f);
    caption_frame("shop 1/3", "fire: enter", &f);
    check(f.nrect == 1 && f.nquad == 20 && f.quads[0].x0 < 116.0f && f.quads[0].y0 < 216.0f && f.quads[0].y1 > 237.0f, "D266, D317: glyphs on a panel");
    u32 tx = 0, ty = 0;
    font_cell((u8)'S', &tx, &ty);
    const UiQuad& q = f.quads[1];
    check(q.x0 == 128.0f && q.y0 == 216.0f && q.pal == 13 && q.u0 == (float)tx / (float)FONT_ATLAS_W &&
          q.v0 == (float)ty / (float)FONT_ATLAS_H, "D266: centred, in capitals");
    check(f.quads[9].x0 == 116.0f && f.quads[9].y0 == 229.0f, "D266: the second line below");
    f.nquad = UI_QUAD_MAX - 2;
    caption_frame("shop 1/3", "", &f);
    check(f.nquad == UI_QUAD_MAX, "D266: a full frame stays in bounds");
    caption_frame("a", "b", 0);    // must not dereference
    for (u32 have = 0; have < 1u << SHELF_DISKS; have++) for (u32 sel = 0; sel <= SHELF_DISKS; sel++) {     // D351
        shelf_frame(have, sel, &f);
        bool in = f.nquad > f.nrect && f.nquad < UI_QUAD_MAX && f.nrect == (sel == SHELF_DISKS || (have >> sel & 1u) ? 3u : 2u);   // D364: no row for a disk he has not
        for (u32 i = 0; i < f.nquad; i++) in = in && f.quads[i].x0 >= 0 && f.quads[i].x1 <= (float)UI_W && f.quads[i].y1 <= (float)UI_H;
        check(in, "D351: Frederick's shelf fits");
    }
}

// --- the ending (D298, D299) --------------------------------------------------------
static void test_ending() {
    UiFrame f;
    u32 flips = 0, most = 0;
    bool was = false;
    for (u32 t = 0; t < REBOOT_TICKS; t++) {
        check(reboot_frame(t, &f) && f.nrect > 0 && f.nquad <= UI_QUAD_MAX, "D298: every tick has a picture");
        u32 white = 0;
        for (u32 i = 0; i < f.nrect; i++) white += f.quads[i].pal == 13 ? 1u : 0u;
        bool all = white == 4;
        if (all != was) flips++;
        was = all;
        if (f.nquad - f.nrect > most) most = f.nquad - f.nrect;
    }
    check(flips == 2, "D298: the screen is white once");
    check(most == 5 * 19 + 15 + 14, "D298: every line of the report fits");
    check(!reboot_frame(REBOOT_TICKS, &f), "D298: and then it is over");
    u32 seen = 0, over = 0;
    for (u32 k = 0; k < CREDITS_TICKS; k++) {
        f.nrect = f.nquad = 0;
        check(credits_frame(k, &f), "D303: the credits roll");
        if (f.nquad > seen) seen = f.nquad;
        for (u32 q = 0; q < f.nquad; q++) {
            const UiQuad& g = f.quads[q];
            if (g.y0 < 211.0f || g.y1 > 240.01f || g.y1 <= g.y0 || g.x0 < 0.0f || g.x1 > 320.0f || g.v1 <= g.v0) over++;
        }
    }
    check(seen > 30 && over == 0, "D303: every letter is cut off at the edges, none outside");
    check(f.nquad == 0 && !credits_frame(CREDITS_TICKS, &f), "D303: the last line is gone when they end");
}

// D308, D309, D311: the story's file is good, and every page fits.
static void test_story() {
    static Story s;
    static char buf[65536];
    static UiQuad q[STORY_QUADS];
    FILE* f = std::fopen("data/story/core_awakening.story", "rb");
    size_t n = f ? std::fread(buf, 1, sizeof buf, f) : 0;
    if (f) std::fclose(f);
    u32 bad = story_parse(s, buf, n);
    std::printf("story: %u pages, bad line %u\n", s.count, bad);
    check(n && n < sizeof buf && bad == 0, "D311: the story's file is good");
    u32 most = 0, out = 0;
    for (u32 part = 0; part < PART_COUNT; part++) {
        for (u32 i = 0; i < story_count(s, part); i++) {
          for (u32 era = 1; era <= STORY_ERAS; era++) {      // D341: Frederick has them all, and a new page may
            u32 nr = 0, k = story_frame(*story_page(s, part, i), era, i, story_count(s, part), 12, q, STORY_QUADS, &nr);
            if (!k || !nr) { out++; std::printf("part %u page %u era %u: nothing\n", part, i, era); }
            if (k > most) most = k;
            for (u32 g = 0; g < k; g++) {
                if (q[g].x0 < 0.0f || q[g].x1 > (float)UI_W || q[g].y0 < 0.0f || q[g].y1 > (float)UI_H || q[g].x1 <= q[g].x0 || q[g].y1 <= q[g].y0 || q[g].pal > 15) {
                    if (!out++) std::printf("part %u page %u era %u: quad %u\n", part, i, era, g);
                }
            }
          }
        }
    }
    std::printf("story: at most %u quads\n", most);
    check(out == 0, "D308: every page fits");
    u32 nr0 = 0, k0 = story_frame(*story_page(s, 0, 0), 1, 0, 6, 12, q, STORY_QUADS, &nr0), blue = 0, other = 0;
    for (u32 g = 0; g < k0; g++) { blue += q[g].pal == 8 ? 1u : 0u; other += q[g].pal != 7 && q[g].pal != 8 && q[g].pal != 13 ? 1u : 0u; }
    check(blue > 0 && other == 0, "D340: only Workbench 1.x's colours");
    bool grows = story_era(PART_OPENING, 1) == 1 && story_era(PART_BOSS1, 1) == 1 && story_era(PART_BOSS2, 1) == 2 && story_era(PART_README, 4) == 5 && story_era(PART_PUSH, 4) == 2 && story_era(PART_MOVES, 1) == 2;
    for (u32 c = 0; c < STORY_CORES; c++) grows = grows && story_era(PART_CORE + c, 1) == c + 1u && (c == 4u || story_era(PART_FREE + c, 1) == c + 1u);
    check(grows && story_era(PART_FRED, 1) == 1 && story_era(PART_DISK1, 4) == 4, "D341: each Core's pages are of its time, Frederick's of the game's");
    check(!story_page(s, PART_OPENING, story_count(s, PART_OPENING)), "D311: after the last page there is none");
    u32 nr = 0;
    check(story_frame(*story_page(s, 0, 0), 1, 0, 1, 1, q, 20, &nr) == 0 && story_frame(*story_page(s, 0, 0), 5, 0, 1, 1, q, 20, &nr) == 0, "D311: too few quads: nothing");

    auto refuse = [&](const char* t, u32 line, const char* what) { check(story_parse(s, t, std::strlen(t)) == line && s.count == 0, what); };
    refuse("", 1, "D311: an empty file");
    refuse("TITLE a\n", 1, "D311: a title without a page");
    refuse("PAGE opening none\nPAGE opening none\n", 2, "D311: a page without a title");
    refuse("PAGE opening nothing\n", 1, "D311: an unknown picture");
    refuse("PAGE core6 none\n", 1, "D311: an unknown part");
    refuse("PAGE opening core\n", 1, "D311: a goal without a Core");
    refuse("PAGE opening kathy\nTITLE a\nTEXT 12345678901234567890\n", 3, "D311: too long beside Kathy");
    refuse("PAGE free1 note\nTITLE a\nTEXT 12345678901234567890123456789012345\n", 3, "D312: too long for a note");
    refuse("PAGE opening frozen\nTITLE a\nTEXT\nTEXT\nTEXT\nTEXT\nTEXT\nTEXT\n", 8, "D311: a sixth line under a ring");
    refuse("PAGE opening none\nTITLE a\nTITLE b\n", 3, "D311: two titles");
    refuse("PAGE opening none\nTITLE a\n", 3, "D311: a Core without a page");
}

int main() {
    test_story();
    font_checks();
    settings_helper_checks();
    menu_state_checks();
    menu_keys_checks();
    menu_pages_checks();
    menu_frame_checks();
    requester_checks();
    hint_checks();
    workbench_checks();
    test_ending();

    std::printf("t-menu checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-menu\n" : "PASS t-menu\n");
    return g_fail ? 1 : 0;
}
