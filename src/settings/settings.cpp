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

// The three keys, in the log's order: fog, point lights, resolution.
static const char* const k_keys[3] = { "Kitty/Fog", "Kitty/PointLights", "Kitty/Resolution" };
// M3o D188: the canonical spellings of the point count 0..4.
static const char k_digits[5][2] = { "0", "1", "2", "3", "4" };

Settings settings_default() {
    Settings s;
    s.fog = 1;
    s.points = 4;
    s.res = SET_RES_FULL;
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
    default: return "";
    }
    return settings_value(*s, field);
}
