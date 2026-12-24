// settings.cpp — M3n D183: the settings' defaults and the value parse. Pure
// string work over the three bytes of Settings: no platform, render or sim
// header, no file I/O, no allocation, no libm, so the host test links this
// object alone (the one reader of the variables is settings_env.cpp).
//
// The values come from `ENV:`/`ENVARC:` variables (engine design rev 5 §4.15):
// on AROS they are local or global variables read with GetVar, on Linux
// environment variables (the platform maps Kitty/PointLights onto
// KITTY_POINTLIGHTS). A player typing a value by hand gets the same
// acceptance either way, so the grammar is deliberately narrow: one spelling
// per value, case-insensitive, whitespace trimmed, and no partial matches —
// "04" is not "4" and "FULLL" is not "FULL".
#include <cstring>
#include "settings.h"

// The keys, in the menu's row order.
static const char* const k_keys[SET_COUNT] = { "Kitty/Fog", "Kitty/PointLights", "Kitty/Resolution",
                                               "Kitty/Display" };
// M3o D188: the canonical spellings of the point count 0..4.
static const char k_digits[5][2] = { "0", "1", "2", "3", "4" };

Settings settings_default() {
    Settings s;
    s.fog = 1;
    s.points = 4;
    s.res = SET_RES_FULL;
    s.full = 1;                 // M4g D255 (owner decision 2026-12-23)
    return s;
}

// A byte settings_parse trims from either end of a value.
static bool is_blank(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

// ASCII lower case, everything else untouched: the values are matched
// case-insensitively.
static char lower(char c) {
    return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}

// True when the n bytes at v spell want (already lower case), ignoring case.
// The comparison is length-exact, so "FULLL" never matches "full".
static bool spells(const char* v, size_t n, const char* want) {
    size_t i = 0;
    for (; want[i]; i++) {
        if (i >= n) return false;
        if (lower(v[i]) != want[i]) return false;
    }
    return i == n;
}

bool settings_parse(Settings* s, const char* key, const char* value) {
    if (!s || !key || !value) return false;
    // Trim, then compare: the trimmed length drives every match, so a value
    // of only blanks is empty and refused.
    size_t b = 0, n = 0;
    while (value[b] && is_blank(value[b])) b++;
    size_t e = b;
    while (value[e]) e++;
    while (e > b && is_blank(value[e - 1])) e--;
    n = e - b;
    const char* v = value + b;

    bool is_fog = std::strcmp(key, k_keys[0]) == 0;
    if (is_fog) {
        if (spells(v, n, "on") || spells(v, n, "1")) { s->fog = 1; return true; }
        if (spells(v, n, "off") || spells(v, n, "0")) { s->fog = 0; return true; }
        return false;
    }
    if (std::strcmp(key, k_keys[1]) == 0) {
        // Art bible §2.1: "1 key light + <= 4 point lights", so 0..4 and no
        // other spelling of a count. One digit only: "04" is refused.
        if (n == 1 && v[0] >= '0' && v[0] <= '4') { s->points = (u8)(v[0] - '0'); return true; }
        return false;
    }
    if (std::strcmp(key, k_keys[2]) == 0) {
        if (spells(v, n, "full")) { s->res = SET_RES_FULL; return true; }
        if (spells(v, n, "reduced")) { s->res = SET_RES_REDUCED; return true; }
        return false;
    }
    if (std::strcmp(key, k_keys[3]) == 0) {
        if (spells(v, n, "screen")) { s->full = 1; return true; }
        if (spells(v, n, "window")) { s->full = 0; return true; }
        return false;
    }
    return false;   // an unknown key never sets anything
}

// ---- M3o D188: the canonical names and spellings the menu and settings_set
// share. One table is the whole lexicon: row i is field i's key and its two (or
// nine) canonical values. settings_parse above keeps its own grammar; these
// functions only produce strings that grammar already accepts.

const char* settings_key(u8 field) {
    return field < SET_COUNT ? k_keys[field] : "";
}

bool settings_field(const char* key, u8* field) {
    if (!key || !field) return false;
    for (u8 i = 0; i < SET_COUNT; i++) {
        if (std::strcmp(key, k_keys[i]) == 0) { *field = i; return true; }
    }
    return false;
}

const char* settings_value(const Settings& s, u8 field) {
    switch (field) {
    case SET_FOG: return s.fog ? "ON" : "OFF";
    case SET_POINTS: return s.points <= 4u ? k_digits[s.points] : "";
    case SET_RES: return s.res == SET_RES_REDUCED ? "REDUCED" : "FULL";
    case SET_DISPLAY: return s.full ? "SCREEN" : "WINDOW";
    default: return "";
    }
}

const char* settings_cycle(Settings* s, u8 field, int dir) {
    if (!s) return "";
    int d = dir < 0 ? -1 : 1;
    switch (field) {
    case SET_FOG: s->fog = s->fog ? 0 : 1; break;
    case SET_POINTS: {
        int p = (int)s->points;
        if (p < 0 || p > 4) p = 0;
        s->points = (u8)((p + d + 5) % 5);
        break;
    }
    case SET_RES: s->res = s->res == SET_RES_REDUCED ? (u8)SET_RES_FULL : (u8)SET_RES_REDUCED; break;
    case SET_DISPLAY: s->full = s->full ? 0 : 1; break;
    default: return "";
    }
    return settings_value(*s, field);
}

// ---- M4h D261: the key table

u8 keys_plk(u8 act) {
    static const u8 plk[KEY_COUNT] = { PLK_UP, PLK_DOWN, PLK_LEFT, PLK_RIGHT, PLK_FIRE, PLK_RETRY,
                                         PLK_REWIND };
    return act < KEY_COUNT ? plk[act] : (u8)PLK_NONE;
}

u8 keys_lookup(const KeySet& k, u16 raw) {
    if (raw != KEY_RAW_NONE) {
        for (u8 i = 0; i < KEY_COUNT; i++) if (k.raw[i] == raw) return keys_plk(i);
    }
    return PLK_NONE;
}

void keys_bind(KeySet* k, u8 act, u16 raw) {
    if (!k || act >= KEY_COUNT || raw == KEY_RAW_NONE) return;
    for (u8 i = 0; i < KEY_COUNT; i++) if (k->raw[i] == raw) k->raw[i] = k->raw[act];
    k->raw[act] = raw;
}

void keys_format(const KeySet& k, char out[KEYS_TEXT]) {
    u32 n = 0;
    for (u32 i = 0; i < (u32)KEY_COUNT; i++) {
        bool on = false;
        if (i) out[n++] = ' ';
        for (int sh = 12; sh >= 0; sh -= 4) {
            u32 d = ((u32)k.raw[i] >> sh) & 15u;
            on = on || d || sh <= 4;             // two digits at least
            if (on) out[n++] = (char)(d < 10u ? '0' + d : 'A' + d - 10u);
        }
    }
    out[n] = 0;
}

bool keys_parse(KeySet* k, const char* text, u16 reserved) {
    if (!k || !text) return false;
    KeySet t = {};
    const char* c = text;
    for (u32 i = 0; i < (u32)KEY_COUNT; i++) {
        if (i == KEY_REWIND && !*c) {            // D287: seven keys in *k, so one is free
            for (u32 j = KEY_COUNT; j-- > 0;) {
                bool used = false;
                for (u32 n = 0; n < i; n++) used = used || t.raw[n] == k->raw[j];
                if (!used) { t.raw[i] = k->raw[j]; break; }
            }
            break;
        }
        if (i && *c++ != ' ') return false;
        u32 v = 0, n = 0;
        for (; n < 5u; n++, c++) {
            char ch = lower(*c);
            if (ch >= '0' && ch <= '9') v = v * 16u + (u32)(ch - '0');
            else if (ch >= 'a' && ch <= 'f') v = v * 16u + (u32)(ch - 'a') + 10u;
            else break;
        }
        if (n == 0 || n > 4u || v == KEY_RAW_NONE || v == reserved) return false;
        for (u32 j = 0; j < i; j++) if (t.raw[j] == v) return false;
        t.raw[i] = (u16)v;
    }
    if (*c) return false;
    *k = t;
    return true;
}
