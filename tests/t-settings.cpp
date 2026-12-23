// t-settings — M3n D186: the graphics settings module (D183) and the look rule
// that applies them (D184), in t-look's style: its own check, a final
// `t-settings checks=<n> fails=<n>` line, then PASS t-settings or FAIL
// t-settings and rc 1 on any failure.
//
// The settings are the art bible v2a §2.3 cut ladder in the player's hands
// (owner decision 2026-12-18), so the load-bearing check is that the three
// lowerings of data/look/l4.klook equal the three cut profiles the ladder was
// measured with (M3m D179) in every field but the name, and that no setting
// ever raises a shipped profile. No HASH line: settings never reach the sim.
//
// settings.o and look.o link alone — no platform object — which is the point of
// D183's split; look_parse_file reads the shipped .klook fixtures with stdio.
#include <cstdio>
#include <cstring>
#include "settings.h"
#include "look.h"
#include "look_parse.h"

static int g_fail = 0;
static int g_checks = 0;

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

// ---------------------------------------------------------------------------
// D183: settings_default
// ---------------------------------------------------------------------------
static void default_checks() {
    Settings d = settings_default();
    check(d.fog == 1, "D183: the default fog is 1");
    check(d.points == 4, "D183: the default point count is 4");
    check(d.res == SET_RES_FULL, "D183: the default resolution is FULL");
}

// ---------------------------------------------------------------------------
// D183: the parse table. Every accepted spelling sets its own field and
// leaves the other two at the default; every refused value returns false and
// leaves the struct byte-identical (the earlier attempt's defect was exactly
// this: a compare that read stale bytes and refused valid values).
// ---------------------------------------------------------------------------
struct KvCase { const char* key; const char* value; u8 fog; u8 points; u8 res; bool ok; };

static const KvCase k_cases[] = {
    // Kitty/Fog: ON or 1, OFF or 0, in any case, with whitespace around.
    { "Kitty/Fog", "ON",        1, 4, SET_RES_FULL, true },
    { "Kitty/Fog", "on",        1, 4, SET_RES_FULL, true },
    { "Kitty/Fog", "On",        1, 4, SET_RES_FULL, true },
    { "Kitty/Fog", "1",         1, 4, SET_RES_FULL, true },
    { "Kitty/Fog", " on ",      1, 4, SET_RES_FULL, true },
    { "Kitty/Fog", "OFF",       0, 4, SET_RES_FULL, true },
    { "Kitty/Fog", "off",       0, 4, SET_RES_FULL, true },
    { "Kitty/Fog", "0",         0, 4, SET_RES_FULL, true },
    { "Kitty/Fog", " off\n",    0, 4, SET_RES_FULL, true },
    { "Kitty/Fog", "\toff\r\n", 0, 4, SET_RES_FULL, true },
    // Kitty/PointLights: one digit 0..4, nothing else.
    { "Kitty/PointLights", "0",     1, 0, SET_RES_FULL, true },
    { "Kitty/PointLights", "1",     1, 1, SET_RES_FULL, true },
    { "Kitty/PointLights", "2",     1, 2, SET_RES_FULL, true },
    { "Kitty/PointLights", "3",     1, 3, SET_RES_FULL, true },
    { "Kitty/PointLights", "4",     1, 4, SET_RES_FULL, true },
    { "Kitty/PointLights", " 3 ",   1, 3, SET_RES_FULL, true },
    { "Kitty/PointLights", "4\n",   1, 4, SET_RES_FULL, true },
    { "Kitty/PointLights", "\t0\r\n", 1, 0, SET_RES_FULL, true },
    // Kitty/Resolution: FULL or REDUCED, in any case.
    { "Kitty/Resolution", "FULL",     1, 4, SET_RES_FULL, true },
    { "Kitty/Resolution", "full",     1, 4, SET_RES_FULL, true },
    { "Kitty/Resolution", "REDUCED",  1, 4, SET_RES_REDUCED, true },
    { "Kitty/Resolution", "reduced",  1, 4, SET_RES_REDUCED, true },
    { "Kitty/Resolution", "Reduced",  1, 4, SET_RES_REDUCED, true },
    { "Kitty/Resolution", " reduced ", 1, 4, SET_RES_REDUCED, true },
    // Refused: the struct must come back byte-identical to the default.
    { "Kitty/Fog", "",        1, 4, SET_RES_FULL, false },
    { "Kitty/Fog", " ",       1, 4, SET_RES_FULL, false },
    { "Kitty/Fog", "\t\n",    1, 4, SET_RES_FULL, false },
    { "Kitty/Fog", "2",       1, 4, SET_RES_FULL, false },
    { "Kitty/Fog", "-1",      1, 4, SET_RES_FULL, false },
    { "Kitty/Fog", "ONX",     1, 4, SET_RES_FULL, false },
    { "Kitty/Fog", "ON OFF",  1, 4, SET_RES_FULL, false },
    { "Kitty/Fog", "TRUE",    1, 4, SET_RES_FULL, false },
    { "Kitty/PointLights", "",     1, 4, SET_RES_FULL, false },
    { "Kitty/PointLights", "5",    1, 4, SET_RES_FULL, false },
    { "Kitty/PointLights", "9",    1, 4, SET_RES_FULL, false },
    { "Kitty/PointLights", "-1",   1, 4, SET_RES_FULL, false },
    { "Kitty/PointLights", "04",   1, 4, SET_RES_FULL, false },
    { "Kitty/PointLights", "04 ",  1, 4, SET_RES_FULL, false },
    { "Kitty/PointLights", "1 2",  1, 4, SET_RES_FULL, false },
    { "Kitty/PointLights", "all",  1, 4, SET_RES_FULL, false },
    { "Kitty/Resolution", "",        1, 4, SET_RES_FULL, false },
    { "Kitty/Resolution", "FULLL",   1, 4, SET_RES_FULL, false },
    { "Kitty/Resolution", "REDUC",   1, 4, SET_RES_FULL, false },
    { "Kitty/Resolution", "half",    1, 4, SET_RES_FULL, false },
    { "Kitty/Resolution", "480x384", 1, 4, SET_RES_FULL, false },
    // An unknown key never sets anything, however valid its value looks.
    { "Kitty/Audio", "1",          1, 4, SET_RES_FULL, false },
    { "Kitty/Renderer", "lavapipe", 1, 4, SET_RES_FULL, false },
    { "kitty/fog", "OFF",          1, 4, SET_RES_FULL, false },
    { "Kitty/Pointlights", "2",    1, 4, SET_RES_FULL, false },
};

static void parse_checks() {
    for (u32 i = 0; i < sizeof k_cases / sizeof k_cases[0]; i++) {
        const KvCase& c = k_cases[i];
        char what[160];
        std::snprintf(what, sizeof what, "D183: parse %s=%s -> %d", c.key, c.value, (int)c.ok);
        Settings s = settings_default();
        Settings before = s;
        bool got = settings_parse(&s, c.key, c.value);
        if (!c.ok) {
            check(!got, what);
            check(std::memcmp(&s, &before, sizeof s) == 0, what);
            continue;
        }
        check(got, what);
        Settings want;
        want.fog = c.fog;
        want.points = c.points;
        want.res = c.res;
        want.full = 1;
        check(std::memcmp(&s, &want, sizeof s) == 0, what);
    }
    // M4g D255: the display setting; full screen is the default.
    check(settings_default().full == 1, "D255: full screen is the default");
    {
        Settings d = settings_default();
        check(settings_parse(&d, "Kitty/Display", " window\n") && d.full == 0, "D255: WINDOW");
        check(!settings_parse(&d, "Kitty/Display", "WINDOWED") && d.full == 0, "D255: WINDOWED is refused");
        check(!settings_parse(&d, "Kitty/Display", "") && d.full == 0, "D255: an empty value is refused");
        check(settings_parse(&d, "Kitty/Display", "Screen") && d.full == 1, "D255: SCREEN");
        check(d.fog == 1 && d.points == 4 && d.res == SET_RES_FULL, "D255: the other fields stay");
    }
    // A null pointer is refused, not a crash.
    Settings s = settings_default();
    check(!settings_parse(0, "Kitty/Fog", "OFF"), "D183: a null Settings is refused");
    check(!settings_parse(&s, 0, "OFF"), "D183: a null key is refused");
    check(!settings_parse(&s, "Kitty/Fog", 0), "D183: a null value is refused");
    check(s.fog == 1 && s.points == 4 && s.res == SET_RES_FULL,
          "D183: the refusals left the struct at the defaults");
}

// ---------------------------------------------------------------------------
// D184: the loaded profiles. The first field that differs, named, so a FAIL
// says which one moved. name is deliberately not compared: the cut profiles
// are named ModernCut1..3 and the profile they were cut from is Modern, so the
// three lowerings match "in every field but name" (each lowering also checks
// the name stayed the profile it loaded).
// ---------------------------------------------------------------------------
static const char* first_diff(const LookProfile& p, const LookProfile& q) {
    if (p.level != q.level) return "level";
    if (p.res_kind != q.res_kind) return "res_kind";
    if (p.base_w != q.base_w) return "base_w";
    if (p.base_h != q.base_h) return "base_h";
    if (p.enh_w != q.enh_w) return "enh_w";
    if (p.enh_h != q.enh_h) return "enh_h";
    if (p.pix_pw != q.pix_pw) return "pix_pw";
    if (p.pix_ph != q.pix_ph) return "pix_ph";
    if (p.upscale != q.upscale) return "upscale";
    if (p.colour != q.colour) return "colour";
    if (p.palette != q.palette) return "palette";
    if (p.shade != q.shade) return "shade";
    if (p.tex != q.tex) return "tex";
    if (p.tex_value != q.tex_value) return "tex_value";
    if (p.transp != q.transp) return "transp";
    if (p.shadow != q.shadow) return "shadow";
    if (p.aa_base != q.aa_base) return "aa_base";
    if (p.aa_enh != q.aa_enh) return "aa_enh";
    if (p.light_key != q.light_key) return "light_key";
    if (p.light_points != q.light_points) return "light_points";
    if (p.fx != q.fx) return "fx";
    if (p.tris != q.tris) return "tris";
    return 0;
}

static void check_eq(const LookProfile& got, const LookProfile& want, const char* what) {
    g_checks++;
    const char* f = first_diff(got, want);
    if (f) { g_fail++; std::printf("FAIL %s first_diff=%s\n", what, f); }
}

static bool load(const char* path, LookProfile* p) {
    if (!look_parse_file(path, p)) { std::printf("FAIL parse %s\n", path); g_fail++; g_checks++; return false; }
    g_checks++;
    return true;
}

// The three shipped profiles' paths, in level order.
static const char* const k_ship[4] = {
    "data/look/l1.klook", "data/look/l2.klook", "data/look/l3.klook", "data/look/l4.klook"
};

static void apply_checks() {
    LookProfile l4, c1, c2, c3;
    if (!load("data/look/l4.klook", &l4)) return;
    if (!load("data/look/l4c1.klook", &c1)) return;
    if (!load("data/look/l4c2.klook", &c2)) return;
    if (!load("data/look/l4c3.klook", &c3)) return;

    Settings s;

    // §2.3 step 1 (bloom and fog) equals the cut 1 profile.
    s = settings_default();
    s.fog = 0;
    {
        LookProfile p = l4;
        look_apply_settings(&p, s);
        check_eq(p, c1, "D184: L4 with fog off equals l4c1 (bloom and fog)");
        check(std::strcmp(p.name, l4.name) == 0, "D184: fog off keeps the profile's name");
    }
    // §2.3 steps 1 and 2 (and point lights down to 1) equal cut 2.
    s = settings_default();
    s.fog = 0;
    s.points = 1;
    {
        LookProfile p = l4;
        look_apply_settings(&p, s);
        check_eq(p, c2, "D184: L4 with fog off and 1 point equals l4c2");
        check(std::strcmp(p.name, l4.name) == 0, "D184: 1 point keeps the profile's name");
    }
    // §2.3 steps 1, 2 and 3 (and 480x384) equal cut 3.
    s = settings_default();
    s.fog = 0;
    s.points = 1;
    s.res = SET_RES_REDUCED;
    {
        LookProfile p = l4;
        look_apply_settings(&p, s);
        check_eq(p, c3, "D184: L4 with fog off, 1 point and reduced res equals l4c3");
        check(std::strcmp(p.name, l4.name) == 0, "D184: reduced res keeps the profile's name");
    }

    // The default settings leave every shipped profile exactly as it is.
    s = settings_default();
    for (u32 i = 0; i < 4; i++) {
        char what[160];
        std::snprintf(what, sizeof what, "D184: the default settings leave %s unchanged", k_ship[i]);
        LookProfile p, want;
        if (!load(k_ship[i], &p)) continue;
        want = p;
        look_apply_settings(&p, s);
        check(std::memcmp(&p, &want, sizeof p) == 0, what);
    }

    // The lowest settings lower only what they can: L1-L3 carry no fog, no
    // points and a fixed resolution, so they are untouched; L4 loses its
    // bloom and fog, all four points and three quarters of each side.
    s = settings_default();
    s.fog = 0;
    s.points = 0;
    s.res = SET_RES_REDUCED;
    for (u32 i = 0; i < 3; i++) {
        char what[160];
        std::snprintf(what, sizeof what, "D184: the lowest settings leave %s unchanged", k_ship[i]);
        LookProfile p, want;
        if (!load(k_ship[i], &p)) continue;
        want = p;
        look_apply_settings(&p, s);
        check(std::memcmp(&p, &want, sizeof p) == 0, what);
    }
    {
        LookProfile p = l4;
        look_apply_settings(&p, s);
        check(p.light_points == 0, "D184: the lowest settings take L4 to 0 points");
        check(p.base_w == 480 && p.base_h == 384, "D184: the lowest settings take L4 to 480x384");
        check((p.fx & LOOK_FX_FOG) == 0 && (p.fx & LOOK_FX_BLOOM_ENH) == 0,
              "D184: the lowest settings cut L4's bloom and fog");
        check((p.fx & LOOK_FX_POOLS) != 0, "D184: the lowest settings leave L4's light pools");
        check(std::strcmp(p.name, l4.name) == 0, "D184: the lowest settings leave the name");
    }

    // Nothing is raised: a cut profile handed fuller settings keeps its cut.
    s = settings_default();                 // fog 1, points 4, FULL
    {
        LookProfile p = c2;                 // 1 point already
        look_apply_settings(&p, s);
        check(p.light_points == 1, "D184: 4 points do not raise l4c2's 1 point");
        check(std::memcmp(&p, &c2, sizeof p) == 0, "D184: l4c2 is unchanged by the full settings");
    }
    {
        LookProfile p = c1;                 // no FOG, no BLOOM_ENH
        look_apply_settings(&p, s);
        check((p.fx & LOOK_FX_FOG) == 0 && (p.fx & LOOK_FX_BLOOM_ENH) == 0,
              "D184: fog on does not raise l4c1's fog");
        check(std::memcmp(&p, &c1, sizeof p) == 0, "D184: l4c1 is unchanged by the full settings");
    }
    {
        LookProfile p = c3;                 // 480x384 already
        look_apply_settings(&p, s);
        check(p.base_w == 480 && p.base_h == 384, "D184: full resolution does not raise l4c3's size");
        check(std::memcmp(&p, &c3, sizeof p) == 0, "D184: l4c3 is unchanged by the full settings");
    }
    // A fixed-resolution profile keeps its size under the reduced setting.
    for (u32 i = 0; i < 3; i++) {
        char what[160];
        std::snprintf(what, sizeof what, "D184: %s keeps its fixed size under REDUCED", k_ship[i]);
        LookProfile p, want;
        if (!load(k_ship[i], &p)) continue;
        want = p;
        s = settings_default();
        s.res = SET_RES_REDUCED;
        look_apply_settings(&p, s);
        check(std::memcmp(&p, &want, sizeof p) == 0, what);
    }
}

int main() {
    default_checks();
    parse_checks();
    apply_checks();

    std::printf("t-settings checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-settings\n" : "PASS t-settings\n");
    return g_fail ? 1 : 0;
}
