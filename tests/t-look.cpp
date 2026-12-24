// t-look — M3f D145–D148: the .klook grammar and its refusals (one fixture per
// refusal, each refused with its own line-numbered Guru line), the four
// shipped profiles field by field against the art bible §2.1 table, the set
// check, the chapter and hub mapping tables, a hand-worked resolve table
// (tier x window size x pixel aspect), and the profile hash's sensitivity.
//
// Nothing here touches the sim: the look is render-only, so no HASH line of
// t-sim, t-snapshot, t-input, t-level, t-flowfield, t-session, t-hub or t-seq
// can move, and tests/rooms/check.sh's census cannot either. One HASH line
// per shipped profile, in level order (D99).
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "look.h"
#include "look_parse.h"
#include "pal_parse.h"
#include "platform.h"

static int g_fail = 0;
static int g_checks = 0;

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

// ---------------------------------------------------------------------------
// D145: the bad fixtures, each refused with its own Guru line
// ---------------------------------------------------------------------------
struct BadCase { const char* path; int line; const char* msg; };

static const BadCase k_bad[] = {
    // a missing keyword: one fixture per grammar item
    { "tests/look/bad/bad_no_res_base.klook",  14, "missing RES BASE" },
    { "tests/look/bad/bad_no_res_enh.klook",  14, "missing RES ENH" },
    { "tests/look/bad/bad_no_pixel.klook",  14, "missing PIXEL" },
    { "tests/look/bad/bad_no_upscale.klook",  14, "missing UPSCALE" },
    { "tests/look/bad/bad_no_colour.klook",  14, "missing COLOUR" },
    { "tests/look/bad/bad_no_shade.klook",  14, "missing SHADE" },
    { "tests/look/bad/bad_no_tex.klook",  14, "missing TEX" },
    { "tests/look/bad/bad_no_transp.klook",  14, "missing TRANSP" },
    { "tests/look/bad/bad_no_shadow.klook",  14, "missing SHADOW" },
    { "tests/look/bad/bad_no_aa.klook",  14, "missing AA" },
    { "tests/look/bad/bad_no_lights.klook",  14, "missing LIGHTS" },
    { "tests/look/bad/bad_no_fx.klook",  14, "missing FX" },
    { "tests/look/bad/bad_no_tris.klook",  14, "missing TRIS" },
    { "tests/look/bad/bad_no_look.klook",   2, "missing LOOK" },
    // a repeated keyword
    { "tests/look/bad/bad_second_res_base.klook",   4, "second RES BASE line" },
    { "tests/look/bad/bad_second_res_enh.klook",   5, "second RES ENH line" },
    { "tests/look/bad/bad_second_pixel.klook",   6, "second PIXEL line" },
    { "tests/look/bad/bad_second_upscale.klook",   7, "second UPSCALE line" },
    { "tests/look/bad/bad_second_colour.klook",   8, "second COLOUR line" },
    { "tests/look/bad/bad_second_shade.klook",   9, "second SHADE line" },
    { "tests/look/bad/bad_second_tex.klook",  10, "second TEX line" },
    { "tests/look/bad/bad_second_transp.klook",  11, "second TRANSP line" },
    { "tests/look/bad/bad_second_shadow.klook",  12, "second SHADOW line" },
    { "tests/look/bad/bad_second_aa.klook",  13, "second AA line" },
    { "tests/look/bad/bad_second_lights.klook",  14, "second LIGHTS line" },
    { "tests/look/bad/bad_second_fx.klook",  15, "second FX line" },
    { "tests/look/bad/bad_second_tris.klook",  16, "second TRIS line" },
    { "tests/look/bad/bad_second_look.klook",   3, "second LOOK line" },
    // LOOK's own shape
    { "tests/look/bad/bad_look_late.klook",   2, "LOOK must be the first line" },
    { "tests/look/bad/bad_look_level_zero.klook",   2, "LOOK level outside 1..4" },
    { "tests/look/bad/bad_look_level_five.klook",   2, "LOOK level outside 1..4" },
    { "tests/look/bad/bad_look_no_name.klook",   2, "LOOK takes level and name" },
    { "tests/look/bad/bad_look_no_level.klook",   2, "LOOK takes level and name" },
    { "tests/look/bad/bad_look_name_chars.klook",   2, "LOOK name is not 1..15 [A-Za-z0-9_] characters" },
    { "tests/look/bad/bad_look_name_long.klook",   2, "LOOK name is not 1..15 [A-Za-z0-9_] characters" },
    { "tests/look/bad/bad_look_name_empty.klook",   2, "LOOK takes level and name" },
    // RES
    { "tests/look/bad/bad_res_base_w.klook",   3, "RES w outside 1..1920" },
    { "tests/look/bad/bad_res_base_h.klook",   3, "RES h outside 1..1080" },
    { "tests/look/bad/bad_res_base_zero.klook",   3, "RES w outside 1..1920" },
    { "tests/look/bad/bad_res_enh_w.klook",   4, "RES w outside 1..1920" },
    { "tests/look/bad/bad_res_window_w.klook",   4, "RES w outside 1..1920" },
    { "tests/look/bad/bad_res_window_h.klook",   4, "RES h outside 1..1080" },
    { "tests/look/bad/bad_res_format.klook",   3, "RES takes wxh" },
    { "tests/look/bad/bad_res_kind.klook",   3, "RES takes BASE, ENH or ENH WINDOW, then wxh" },
    { "tests/look/bad/bad_res_window_nowin.klook",   4, "RES ENH WINDOW takes wxh" },
    { "tests/look/bad/bad_res_base_window.klook",   3, "RES takes BASE, ENH or ENH WINDOW, then wxh" },
    // the rest of the keyword-local ranges and values
    { "tests/look/bad/bad_pixel_five.klook",   5, "PIXEL aspect outside 1..4" },
    { "tests/look/bad/bad_pixel_zero.klook",   5, "PIXEL aspect outside 1..4" },
    { "tests/look/bad/bad_pixel_format.klook",   5, "PIXEL takes pw:ph" },
    { "tests/look/bad/bad_upscale_value.klook",   6, "UPSCALE takes NEAREST or LINEAR" },
    { "tests/look/bad/bad_colour_value.klook",   7, "COLOUR takes PALETTE n or TRUE" },
    { "tests/look/bad/bad_colour_pal_one.klook",   7, "COLOUR PALETTE outside 2..32" },
    { "tests/look/bad/bad_colour_pal_33.klook",   7, "COLOUR PALETTE outside 2..32" },
    { "tests/look/bad/bad_shade_value.klook",   8, "SHADE takes FLAT, BEVEL, GOURAUD_DITHER or PIXEL_LIGHT" },
    { "tests/look/bad/bad_tex_count_zero.klook",   9, "TEX NEAREST count outside 1..8" },
    { "tests/look/bad/bad_tex_count_9.klook",   9, "TEX NEAREST count outside 1..8" },
    { "tests/look/bad/bad_tex_size_8.klook",   9, "TEX LINEAR size is not a power of 2 in 16..256" },
    { "tests/look/bad/bad_tex_size_512.klook",   9, "TEX LINEAR size is not a power of 2 in 16..256" },
    { "tests/look/bad/bad_tex_size_100.klook",   9, "TEX LINEAR size is not a power of 2 in 16..256" },
    { "tests/look/bad/bad_tex_value.klook",   9, "TEX takes NONE, NEAREST count or LINEAR size" },
    { "tests/look/bad/bad_transp_value.klook",  10, "TRANSP takes DITHER or ALPHA" },
    { "tests/look/bad/bad_shadow_value.klook",  11, "SHADOW takes NONE, CONTACT, BAKED or BLOB_AO" },
    { "tests/look/bad/bad_aa_value.klook",  12, "AA takes NONE or MSAA4 on each side" },
    { "tests/look/bad/bad_aa_shape.klook",  12, "AA takes base and enh" },
    { "tests/look/bad/bad_lights_key.klook",  13, "LIGHTS key outside 0..1" },
    { "tests/look/bad/bad_lights_points.klook",  13, "LIGHTS points outside 0..4" },
    { "tests/look/bad/bad_lights_shape.klook",  13, "LIGHTS takes key and points" },
    { "tests/look/bad/bad_fx_value.klook",  14, "unknown FX flag 'SHINE'" },
    { "tests/look/bad/bad_fx_repeat.klook",  14, "FX repeats flag CYCLE" },
    { "tests/look/bad/bad_fx_fields.klook",  14, "more than 8 fields on one line" },
    { "tests/look/bad/bad_tris_zero.klook",  15, "TRIS outside 1..65535" },
    { "tests/look/bad/bad_tris_big.klook",  15, "TRIS outside 1..65535" },
    { "tests/look/bad/bad_unknown_kw.klook",  11, "unknown keyword 'SHADOWS'" },
    // the cross-field rules (art bible §2)
    { "tests/look/bad/bad_x_aa_base.klook",  12, "AA on the baseline must be NONE" },
    { "tests/look/bad/bad_x_pixel_light.klook",   8, "PIXEL_LIGHT needs COLOUR TRUE" },
    { "tests/look/bad/bad_x_alpha.klook",  10, "ALPHA needs COLOUR TRUE" },
    { "tests/look/bad/bad_x_tex_linear.klook",   9, "TEX LINEAR needs COLOUR TRUE" },
    { "tests/look/bad/bad_x_pools.klook",  14, "POOLS needs COLOUR TRUE" },
    { "tests/look/bad/bad_x_fog.klook",  14, "FOG needs COLOUR TRUE" },
    { "tests/look/bad/bad_x_bloom.klook",  14, "BLOOM_ENH needs COLOUR TRUE" },
    { "tests/look/bad/bad_x_gouraud.klook",   8, "GOURAUD_DITHER needs COLOUR PALETTE" },
    { "tests/look/bad/bad_x_dither.klook",  10, "DITHER needs COLOUR PALETTE" },
    { "tests/look/bad/bad_x_cycle.klook",  14, "CYCLE needs COLOUR PALETTE" },
    { "tests/look/bad/bad_x_lights.klook",  13, "LIGHTS above 0 needs SHADE PIXEL_LIGHT" },
    { "tests/look/bad/bad_x_window_nearest.klook",   4, "RES ENH WINDOW needs UPSCALE LINEAR" },
};

// look_parse_file prints its Guru line to stderr; capture it in a file and
// compare the whole line (the house style is one Guru line on the first error,
// so an exact match pins file and line). The round's build directory first, a
// temp path second, so the test runs from any tree (a plant copy, say). The
// build directory is made with pl_make_dir (one level at a time, no shell), so
// a fresh tree, or an AROS guest's RAM: copy, needs no setup.
struct Plat { int unused; };   // the real fs.cpp ignores it (as in t-save)
static Plat g_plat;

static void make_guru_dir() {
    static bool done = false;
    if (done) return;
    done = true;
    (void)pl_make_dir(g_plat, "build");
    (void)pl_make_dir(g_plat, "build/m3f");
}

static bool capture_parse(const char* path, LookProfile* out, char* line, size_t cap) {
    static const char* k_guru[] = { "build/m3f/t-look-guru.txt", "/tmp/kitty-t-look-guru.txt" };
    make_guru_dir();
    std::fflush(stderr);
    const char* guru = 0;
    for (u32 i = 0; i < 2 && !guru; i++) {
        if (std::freopen(k_guru[i], "w", stderr)) guru = k_guru[i];
    }
    if (!guru) return false;
    bool ok = look_parse_file(path, out);
    std::fflush(stderr);
    (void)std::freopen("/dev/null", "w", stderr);   // later FAILs go to stdout
    line[0] = 0;
    std::FILE* f = std::fopen(guru, "rb");
    if (!f) return ok;
    if (std::fgets(line, (int)cap, f)) {
        size_t n = std::strlen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
    }
    std::fclose(f);
    return ok;
}

static void bad_fixtures() {
    u32 n = sizeof k_bad / sizeof k_bad[0];
    for (u32 i = 0; i < n; i++) {
        const BadCase& b = k_bad[i];
        LookProfile d;
        char got[600];
        bool ok = capture_parse(b.path, &d, got, sizeof got);
        check(!ok, b.path);
        char want[600];
        std::snprintf(want, sizeof want, "Software Failure. %s:%d: %s",
                      b.path, b.line, b.msg);
        if (std::strcmp(got, want) != 0) {
            std::printf("  %s guru got: %s\n       want: %s\n", b.path, got, want);
        }
        check(std::strcmp(got, want) == 0, want);
    }
}

// ---------------------------------------------------------------------------
// D147: the four shipped profiles, field by field
// ---------------------------------------------------------------------------
struct ProfRow {
    const char* path;
    u32 level; const char* name;
    u32 res_kind, base_w, base_h, enh_w, enh_h;
    u32 pix_pw, pix_ph, upscale, colour, palette, shade, tex, tex_value;
    u32 transp, shadow, aa_base, aa_enh, light_key, light_points, fx, tris;
};

// The art bible v2a §2.1 table (values proposed; §11 Q1 signs them off), one
// row per shipped profile, in level order.
static const ProfRow k_prof[] = {
    { "data/look/l1.klook", 1, "Dawn", LOOK_RES_FIXED, 320, 256, 320, 256,
      1, 1, LOOK_UP_NEAREST, LOOK_COL_PALETTE, 4, LOOK_SHADE_FLAT, LOOK_TEX_NEAREST, 4,
      LOOK_TR_DITHER, LOOK_SH_NONE, LOOK_AA_NONE, LOOK_AA_NONE, 0, 0, LOOK_FX_NONE, 3000 },
    { "data/look/l2.klook", 2, "Bevel", LOOK_RES_FIXED, 640, 256, 640, 256,
      1, 2, LOOK_UP_NEAREST, LOOK_COL_PALETTE, 16, LOOK_SHADE_BEVEL, LOOK_TEX_NEAREST, 4,
      LOOK_TR_DITHER, LOOK_SH_CONTACT, LOOK_AA_NONE, LOOK_AA_NONE, 0, 0, LOOK_FX_NONE, 3000 },
    { "data/look/l3.klook", 3, "Foundry", LOOK_RES_FIXED, 640, 512, 640, 512,
      1, 1, LOOK_UP_NEAREST, LOOK_COL_PALETTE, 24, LOOK_SHADE_GOURAUD_DITHER, LOOK_TEX_NEAREST, 8,
      LOOK_TR_DITHER, LOOK_SH_BAKED, LOOK_AA_NONE, LOOK_AA_NONE, 0, 0, LOOK_FX_CYCLE, 6280 },
    { "data/look/l4.klook", 4, "Modern", LOOK_RES_WINDOW, 640, 512, 1920, 1080,
      1, 1, LOOK_UP_LINEAR, LOOK_COL_TRUE, 0, LOOK_SHADE_PIXEL_LIGHT, LOOK_TEX_LINEAR, 256,
      LOOK_TR_ALPHA, LOOK_SH_BLOB_AO, LOOK_AA_NONE, LOOK_AA_MSAA4, 1, 4,
      LOOK_FX_POOLS | LOOK_FX_FOG | LOOK_FX_BLOOM_ENH, 17000 },
};

static void expect_field(const char* path, const char* what, u32 got, u32 want) {
    if (got != want) {
        std::printf("  %s %s: got %u, want %u\n", path, what, got, want);
    }
    check(got == want, what);
}

static void check_profile(const ProfRow& r, LookProfile* p) {
    check(look_parse_file(r.path, p), "D147: the profile parses");
    const char* path = r.path;
    expect_field(path, "D147: the level", p->level, r.level);
    check(std::strcmp(p->name, r.name) == 0, "D147: the name");
    if (std::strcmp(p->name, r.name) != 0) {
        std::printf("  %s name: got %s, want %s\n", path, p->name, r.name);
    }
    expect_field(path, "D147: the enh res kind", p->res_kind, r.res_kind);
    expect_field(path, "D147: the baseline width", p->base_w, r.base_w);
    expect_field(path, "D147: the baseline height", p->base_h, r.base_h);
    expect_field(path, "D147: the enhanced width", p->enh_w, r.enh_w);
    expect_field(path, "D147: the enhanced height", p->enh_h, r.enh_h);
    expect_field(path, "D147: the pixel aspect w", p->pix_pw, r.pix_pw);
    expect_field(path, "D147: the pixel aspect h", p->pix_ph, r.pix_ph);
    expect_field(path, "D147: the upscale", p->upscale, r.upscale);
    expect_field(path, "D147: the colour kind", p->colour, r.colour);
    expect_field(path, "D147: the palette size", p->palette, r.palette);
    expect_field(path, "D147: the shading", p->shade, r.shade);
    expect_field(path, "D147: the texture kind", p->tex, r.tex);
    expect_field(path, "D147: the texture value", p->tex_value, r.tex_value);
    expect_field(path, "D147: the transparency", p->transp, r.transp);
    expect_field(path, "D147: the shadow", p->shadow, r.shadow);
    expect_field(path, "D147: AA on the baseline", p->aa_base, r.aa_base);
    expect_field(path, "D147: AA on the enhanced tier", p->aa_enh, r.aa_enh);
    expect_field(path, "D147: the key light", p->light_key, r.light_key);
    expect_field(path, "D147: the point lights", p->light_points, r.light_points);
    expect_field(path, "D147: the effects", p->fx, r.fx);
    expect_field(path, "D147: the triangle budget", p->tris, r.tris);
}

static LookSet g_set;

static void shipped_profiles() {
    const u32 n = sizeof k_prof / sizeof k_prof[0];
    for (u32 i = 0; i < n; i++) check_profile(k_prof[i], &g_set.p[i]);
    check(look_set_check(g_set), "D147: the four profiles form a LookSet (L1..L4 in order)");
    // a second parse of each profile gives the same profile and the same hash
    for (u32 i = 0; i < n; i++) {
        LookProfile again;
        char msg[96];
        check(look_parse_file(k_prof[i].path, &again), "D148: the profile parses twice");
        std::snprintf(msg, sizeof msg, "D148: L%u hashes the same on a second parse", i + 1);
        check(look_hash(again) == look_hash(g_set.p[i]), msg);
        std::printf("HASH look.l%u %016llx\n", i + 1, (unsigned long long)look_hash(g_set.p[i]));
    }
    // the same values in a different order parse to the same profile: the
    // profile's order in the file is not part of the profile.
    LookProfile reordered;
    check(look_parse_file("tests/look/good/look_reordered.klook", &reordered),
          "D145: a profile in any order after LOOK parses");
    check(look_hash(reordered) == look_hash(g_set.p[1]),
          "D145: the reordered L2 profile hashes as the shipped one");
    check(std::memcmp(&reordered, &g_set.p[1], sizeof(LookProfile)) == 0,
          "D145: the reordered L2 profile is byte-identical to the shipped one");
}

// ---------------------------------------------------------------------------
// D146: look_set_check
// ---------------------------------------------------------------------------
static void set_checks() {
    LookSet s = g_set;
    s.p[2] = g_set.p[1];                       // two L2s: slot 3 holds the L2 profile
    s.p[2].level = 2;
    check(!look_set_check(s), "D146: a set with two L2s fails look_set_check");
    LookSet t;
    for (u32 i = 0; i < LOOK_MAX_LEVEL; i++) t.p[i] = g_set.p[LOOK_MAX_LEVEL - 1 - i];
    check(!look_set_check(t), "D146: a set in the wrong order fails look_set_check");
    // and the shipped set still passes (the check above did not disturb it)
    check(look_set_check(g_set), "D146: the shipped set still passes");
}

// ---------------------------------------------------------------------------
// D146: the chapter and hub mapping tables
// ---------------------------------------------------------------------------
struct MapRow { u32 in; u32 chapter; u32 hub; };

static const MapRow k_map[] = {
    { 0, 0, 1 },      // before any chapter the hub is L1
    { 1, 1, 1 },
    { 2, 2, 2 },
    { 3, 3, 3 },
    { 4, 4, 4 },
    { 5, 4, 4 },      // Ch5 is output at L4 (art bible §2.1)
    { 6, 0, 0 },      // anything else is refused
};

static void map_tables() {
    for (u32 i = 0; i < sizeof k_map / sizeof k_map[0]; i++) {
        const MapRow& m = k_map[i];
        char msg[96];
        std::snprintf(msg, sizeof msg, "D146: look_for_chapter(%u) == %u", m.in, m.chapter);
        check(look_for_chapter(m.in) == m.chapter, msg);
        std::snprintf(msg, sizeof msg, "D146: look_for_hub(%u) == %u", m.in, m.hub);
        check(look_for_hub(m.in) == m.hub, msg);
    }
}

// ---------------------------------------------------------------------------
// D146: the resolve table, worked out by hand
// ---------------------------------------------------------------------------
// Each row: the profile, the tier, the window size, and the expected target.
// The displayed size is w * pw / m by h * ph / m with m = min(pw, ph), and the
// scale is the largest integer k that fits both sides of the window (at least
// 1); UPSCALE LINEAR leaves scale 0 and the renderer to fit it.
//
//   L1 (320x256, 1:1, NEAREST)      L2 (640x256, 1:2, NEAREST)
//     1280x1024: 320x256, k=4          1280x1024: disp 640x512, k=2
//     800x600:   k=min(2, 2) = 2       1920x1080: k=min(3, 2) = 2
//     300x200:   320 > 300, so k=1     800x600:   k=min(1, 1) = 1
//   L3 (640x512, 1:1, NEAREST)      L4 (640x512 / WINDOW 1920x1080, LINEAR)
//     1920x1080: k=min(3, 2) = 2        base 1920x1080: 640x512, scale 0, msaa 1
//     800x600:   k=min(1, 1) = 1        enh 2560x1440: capped 1920x1080, msaa 4
//                                     enh 1280x720: 1280x720 (under the cap), msaa 4
struct ResRow { const char* path; LookTier tier; u32 ww, wh; u32 w, h, scale, linear, msaa; };

static const ResRow k_res[] = {
    { "data/look/l1.klook", LOOK_BASE, 1280, 1024, 320, 256, 4, 0, 1 },
    { "data/look/l1.klook", LOOK_BASE,  800,  600, 320, 256, 2, 0, 1 },
    { "data/look/l1.klook", LOOK_BASE,  300,  200, 320, 256, 1, 0, 1 },
    { "data/look/l1.klook", LOOK_ENH,  1920, 1080, 320, 256, 4, 0, 1 },
    { "data/look/l2.klook", LOOK_BASE, 1280, 1024, 640, 256, 2, 0, 1 },
    { "data/look/l2.klook", LOOK_BASE, 1920, 1080, 640, 256, 2, 0, 1 },
    { "data/look/l2.klook", LOOK_BASE,  800,  600, 640, 256, 1, 0, 1 },
    { "data/look/l3.klook", LOOK_ENH,  1920, 1080, 640, 512, 2, 0, 1 },
    { "data/look/l3.klook", LOOK_BASE,  800,  600, 640, 512, 1, 0, 1 },
    { "data/look/l4.klook", LOOK_BASE, 1920, 1080, 640, 512, 0, 1, 1 },
    { "data/look/l4.klook", LOOK_ENH,  2560, 1440, 1920, 1080, 0, 1, 4 },
    { "data/look/l4.klook", LOOK_ENH,  1280,  720, 1280, 720, 0, 1, 4 },
};

static void resolve_table() {
    for (u32 i = 0; i < sizeof k_res / sizeof k_res[0]; i++) {
        const ResRow& r = k_res[i];
        LookProfile p;
        check(look_parse_file(r.path, &p), "D146: the profile parses for the resolve table");
        LookTarget t;
        bool ok = look_resolve(p, r.tier, r.ww, r.wh, &t);
        char msg[160];
        std::snprintf(msg, sizeof msg,
                      "D146: %s on %s in a %ux%u window resolves to %ux%u scale %u linear %u msaa %u",
                      r.path, r.tier == LOOK_BASE ? "LOOK_BASE" : "LOOK_ENH", r.ww, r.wh,
                      r.w, r.h, r.scale, r.linear, r.msaa);
        if (!ok) { std::printf("  %s refused\n", msg); check(false, msg); continue; }
        if (t.w != r.w || t.h != r.h || t.scale != r.scale || t.linear != r.linear ||
            t.msaa != r.msaa) {
            std::printf("  %s: got %ux%u scale %u linear %u msaa %u\n", msg,
                        t.w, t.h, t.scale, (unsigned)t.linear, (unsigned)t.msaa);
        }
        check(t.w == r.w && t.h == r.h && t.scale == r.scale && t.linear == r.linear &&
              t.msaa == r.msaa, msg);
    }
    // a window of 0 on either side is refused, and the target is zeroed
    struct { const char* path; u32 ww, wh; } k_zero[] = {
        { "data/look/l1.klook", 0, 1024 },
        { "data/look/l1.klook", 1280, 0 },
        { "data/look/l4.klook", 0, 0 },
    };
    for (u32 i = 0; i < sizeof k_zero / sizeof k_zero[0]; i++) {
        LookProfile p;
        check(look_parse_file(k_zero[i].path, &p), "D146: the profile parses for the zero window");
        LookTarget t;
        t.w = 1; t.h = 1; t.scale = 1; t.linear = 1; t.msaa = 1;   // pre-dirtied
        char msg[96];
        std::snprintf(msg, sizeof msg, "D146: look_resolve refuses a %ux%u window",
                      k_zero[i].ww, k_zero[i].wh);
        check(!look_resolve(p, LOOK_BASE, k_zero[i].ww, k_zero[i].wh, &t), msg);
        check(t.w == 0 && t.h == 0 && t.scale == 0 && t.linear == 0 && t.msaa == 0,
              "D146: a refused resolve zeroes the target");
    }
}

// ---------------------------------------------------------------------------
// D146: look_hash moves when any one field moves
// ---------------------------------------------------------------------------
static void hash_sensitivity() {
    const LookProfile& l1 = g_set.p[0];
    const u64 base = look_hash(l1);
    LookProfile m;

    m = l1; m.level += 1;
    check(look_hash(m) != base, "D146: look_hash changes when level changes");
    m = l1; m.name[0] = (char)(m.name[0] + 1);
    check(look_hash(m) != base, "D146: look_hash changes when a name byte changes");
    m = l1; m.base_w += 1;
    check(look_hash(m) != base, "D146: look_hash changes when the baseline width changes");
    m = l1; m.base_h += 1;
    check(look_hash(m) != base, "D146: look_hash changes when the baseline height changes");
    m = l1; m.res_kind = LOOK_RES_WINDOW;
    check(look_hash(m) != base, "D146: look_hash changes when the enh res kind changes");
    m = l1; m.enh_w += 1;
    check(look_hash(m) != base, "D146: look_hash changes when the enhanced width changes");
    m = l1; m.enh_h += 1;
    check(look_hash(m) != base, "D146: look_hash changes when the enhanced height changes");
    m = l1; m.pix_pw += 1;
    check(look_hash(m) != base, "D146: look_hash changes when the pixel aspect w changes");
    m = l1; m.pix_ph += 1;
    check(look_hash(m) != base, "D146: look_hash changes when the pixel aspect h changes");
    m = l1; m.upscale = LOOK_UP_LINEAR;
    check(look_hash(m) != base, "D146: look_hash changes when the upscale changes");
    m = l1; m.colour = LOOK_COL_TRUE;
    check(look_hash(m) != base, "D146: look_hash changes when the colour kind changes");
    m = l1; m.palette += 1;
    check(look_hash(m) != base, "D146: look_hash changes when the palette size changes");
    m = l1; m.shade = LOOK_SHADE_BEVEL;
    check(look_hash(m) != base, "D146: look_hash changes when the shading changes");
    m = l1; m.tex = LOOK_TEX_LINEAR;
    check(look_hash(m) != base, "D146: look_hash changes when the texture kind changes");
    m = l1; m.tex_value += 1;
    check(look_hash(m) != base, "D146: look_hash changes when the texture value changes");
    m = l1; m.transp = LOOK_TR_ALPHA;
    check(look_hash(m) != base, "D146: look_hash changes when the transparency changes");
    m = l1; m.shadow = LOOK_SH_CONTACT;
    check(look_hash(m) != base, "D146: look_hash changes when the shadow changes");
    m = l1; m.aa_base = LOOK_AA_MSAA4;
    check(look_hash(m) != base, "D146: look_hash changes when the baseline AA changes");
    m = l1; m.aa_enh = LOOK_AA_MSAA4;
    check(look_hash(m) != base, "D146: look_hash changes when the enhanced AA changes");
    m = l1; m.light_key = 1;
    check(look_hash(m) != base, "D146: look_hash changes when the key light changes");
    m = l1; m.light_points = 1;
    check(look_hash(m) != base, "D146: look_hash changes when the point lights change");
    m = l1; m.fx = LOOK_FX_CYCLE;
    check(look_hash(m) != base, "D146: look_hash changes when the effects change");
    m = l1; m.tris += 1;
    check(look_hash(m) != base, "D146: look_hash changes when the triangle budget changes");
    check(look_hash(l1) == base, "D146: the unmutated profile still hashes the same");
    // a name byte past the NUL is part of the profile's own storage, so it moves too
    m = l1; m.name[LOOK_MAX_NAME] = 1;
    check(look_hash(m) != base, "D146: look_hash changes when the name's last byte changes");
}

// ---------------------------------------------------------------------------
// M3g D150: the compiled record. Every shipped profile passes look_check and
// survives encode -> decode field for field with the same hash; every range and
// cross-field rule the grammar enforces is refused on a mutated copy; and
// look_decode refuses a damaged record. The refused byte strings are built in
// memory here (an encode of a shipped profile, then the damage), so the test
// needs no fixture directory and runs from any tree.
// ---------------------------------------------------------------------------

// The record's own seal, rebuilt here: FNV-1a 64 over bytes 0..111 with the
// sim's constants, the same sum look.cpp writes at LOOK_BIN_OFF_SUM. A mutated
// record is re-sealed with it, so nothing but the rule under test can refuse it.
static u64 bin_fnv(const u8* p, u32 n) {
    u64 h = 0xcbf29ce484222325ull;
    for (u32 i = 0; i < n; i++) { h ^= (u64)p[i]; h *= 0x100000001b3ull; }
    return h;
}

static void bin_seal(u8* bin) {
    u64 s = bin_fnv(bin, LOOK_BIN_OFF_SUM);
    for (u32 i = 0; i < 8; i++) bin[LOOK_BIN_OFF_SUM + i] = (u8)((s >> (8u * i)) & 0xffu);
}

static bool same_profile(const LookProfile& a, const LookProfile& b) {
    if (a.level != b.level) return false;
    if (std::memcmp(a.name, b.name, sizeof a.name) != 0) return false;
    if (a.res_kind != b.res_kind) return false;
    if (a.base_w != b.base_w || a.base_h != b.base_h) return false;
    if (a.enh_w != b.enh_w || a.enh_h != b.enh_h) return false;
    if (a.pix_pw != b.pix_pw || a.pix_ph != b.pix_ph) return false;
    if (a.upscale != b.upscale || a.colour != b.colour) return false;
    if (a.palette != b.palette || a.shade != b.shade) return false;
    if (a.tex != b.tex || a.tex_value != b.tex_value) return false;
    if (a.transp != b.transp || a.shadow != b.shadow) return false;
    if (a.aa_base != b.aa_base || a.aa_enh != b.aa_enh) return false;
    if (a.light_key != b.light_key || a.light_points != b.light_points) return false;
    if (a.fx != b.fx || a.tris != b.tris) return false;
    return true;
}

static void round_trip() {
    const u32 n = sizeof k_prof / sizeof k_prof[0];
    for (u32 i = 0; i < n; i++) {
        char msg[160];
        std::snprintf(msg, sizeof msg, "D150: L%u passes look_check", i + 1);
        check(look_check(g_set.p[i]), msg);
        u8 bin[LOOK_BIN_SIZE];
        u32 got = look_encode(g_set.p[i], bin, sizeof bin);
        std::snprintf(msg, sizeof msg, "D150: L%u encodes to the fixed record size", i + 1);
        check(got == LOOK_BIN_SIZE, msg);
        LookProfile back;
        std::snprintf(msg, sizeof msg, "D150: L%u decodes", i + 1);
        check(look_decode(bin, LOOK_BIN_SIZE, &back), msg);
        std::snprintf(msg, sizeof msg, "D150: L%u survives encode -> decode field for field", i + 1);
        check(same_profile(g_set.p[i], back), msg);
        std::snprintf(msg, sizeof msg, "D150: L%u survives encode -> decode with the same hash", i + 1);
        check(look_hash(back) == look_hash(g_set.p[i]), msg);
        // the record is little-endian on disk: the magic spells KLOK, the
        // version is 1, and the first field is the level.
        check(bin[0] == 'K' && bin[1] == 'L' && bin[2] == 'O' && bin[3] == 'K',
              "D150: the record's magic spells KLOK");
        check(bin[4] == 1 && bin[5] == 0 && bin[6] == 0 && bin[7] == 0,
              "D150: the record's version is 1, little-endian");
        check(bin[8] == (u8)(i + 1) && bin[9] == 0 && bin[10] == 0 && bin[11] == 0,
              "D150: the record's first field is the level, little-endian");
        // the seal covers every byte before it: one flipped bit anywhere in the
        // sealed range is a checksum mismatch, not a silent change.
        for (u32 b = 0; b < LOOK_BIN_OFF_SUM; b += 37) {
            u8 cut[LOOK_BIN_SIZE];
            for (u32 k = 0; k < LOOK_BIN_SIZE; k++) cut[k] = bin[k];
            cut[b] ^= 1u;
            std::snprintf(msg, sizeof msg, "D150: L%u refuses a flipped bit at byte %u", i + 1, b);
            LookProfile junk;
            check(!look_decode(cut, LOOK_BIN_SIZE, &junk), msg);
            for (u32 k = 0; k < (u32)sizeof(LookProfile); k++) ((u8*)&junk)[k] = 0xff;
            check(!look_decode(cut, LOOK_BIN_SIZE, &junk), msg);
            for (u32 k = 0; k < (u32)sizeof(LookProfile); k++)
                if (((u8*)&junk)[k]) { check(false, "D150: a refused decode zeroes the profile"); break; }
        }
    }
}

// One refusal per range the grammar enforces (D145) and one per cross-field
// rule, each a mutation of a shipped profile's copy: the same rules on the
// values that look_parse enforces on the text.
enum { M_LEVEL = 0, M_NAME_CHAR, M_NAME_LONG, M_NAME_EMPTY, M_NAME_GAP, M_RES_KIND,
       M_BASE_W, M_BASE_H, M_ENH_W, M_ENH_H, M_PIX_PW, M_PIX_PH, M_UPSCALE,
       M_COLOUR, M_PALETTE, M_SHADE, M_TEX, M_TEX_VALUE, M_TRANSP, M_SHADOW,
       M_AA_BASE, M_AA_ENH, M_LIGHT_KEY, M_LIGHT_POINTS, M_FX, M_TRIS, M_COUNT };
struct MutCase { const char* what; u32 from; u32 field; u32 value; };

static const MutCase k_mut[] = {
    // the ranges
    { "D150: look_check refuses level 0", 0, M_LEVEL, 0 },
    { "D150: look_check refuses level 5", 0, M_LEVEL, 5 },
    { "D150: look_check refuses a name with a space", 0, M_NAME_CHAR, (u32)' ' },
    { "D150: look_check refuses a name with a dash", 0, M_NAME_CHAR, (u32)'-' },
    { "D150: look_check refuses a 16th name character", 0, M_NAME_LONG, 0 },
    { "D150: look_check refuses an empty name", 0, M_NAME_EMPTY, 0 },
    { "D150: look_check refuses a byte past the name's NUL", 0, M_NAME_GAP, (u32)'x' },
    { "D150: look_check refuses an unknown res kind", 0, M_RES_KIND, 2 },
    { "D150: look_check refuses a baseline width of 0", 0, M_BASE_W, 0 },
    { "D150: look_check refuses a baseline width of 1921", 0, M_BASE_W, 1921 },
    { "D150: look_check refuses a baseline height of 0", 0, M_BASE_H, 0 },
    { "D150: look_check refuses a baseline height of 1081", 0, M_BASE_H, 1081 },
    { "D150: look_check refuses an enhanced width of 0", 0, M_ENH_W, 0 },
    { "D150: look_check refuses an enhanced width of 1921", 0, M_ENH_W, 1921 },
    { "D150: look_check refuses an enhanced height of 0", 0, M_ENH_H, 0 },
    { "D150: look_check refuses an enhanced height of 1081", 0, M_ENH_H, 1081 },
    { "D150: look_check refuses a pixel aspect w of 0", 0, M_PIX_PW, 0 },
    { "D150: look_check refuses a pixel aspect w of 5", 0, M_PIX_PW, 5 },
    { "D150: look_check refuses a pixel aspect h of 0", 0, M_PIX_PH, 0 },
    { "D150: look_check refuses a pixel aspect h of 5", 0, M_PIX_PH, 5 },
    { "D150: look_check refuses an unknown upscale", 0, M_UPSCALE, 2 },
    { "D150: look_check refuses an unknown colour kind", 0, M_COLOUR, 2 },
    { "D150: look_check refuses a palette of 1", 0, M_PALETTE, 1 },
    { "D150: look_check refuses a palette of 33", 0, M_PALETTE, 33 },
    { "D150: look_check refuses an unknown shading", 0, M_SHADE, 4 },
    { "D150: look_check refuses an unknown texture kind", 0, M_TEX, 3 },
    { "D150: look_check refuses TEX NONE with a value", 0, M_TEX, LOOK_TEX_NONE, },
    { "D150: look_check refuses a texture value of 0 with TEX NEAREST", 3, M_TEX_VALUE, 0 },
    { "D150: look_check refuses a texture count of 9", 0, M_TEX_VALUE, 9 },
    { "D150: look_check refuses a texture size of 8", 3, M_TEX_VALUE, 8 },
    { "D150: look_check refuses a texture size of 100", 3, M_TEX_VALUE, 100 },
    { "D150: look_check refuses a texture size of 512", 3, M_TEX_VALUE, 512 },
    { "D150: look_check refuses an unknown transparency", 0, M_TRANSP, 2 },
    { "D150: look_check refuses an unknown shadow", 0, M_SHADOW, 4 },
    { "D150: look_check refuses an unknown baseline AA", 0, M_AA_BASE, 2 },
    { "D150: look_check refuses an unknown enhanced AA", 3, M_AA_ENH, 2 },
    { "D150: look_check refuses a key light of 2", 3, M_LIGHT_KEY, 2 },
    { "D150: look_check refuses 5 point lights", 3, M_LIGHT_POINTS, 5 },
    { "D150: look_check refuses an unknown FX bit", 0, M_FX, 16 },
    { "D150: look_check refuses a triangle budget of 0", 0, M_TRIS, 0 },
    { "D150: look_check refuses a triangle budget of 65536", 0, M_TRIS, 65536 },
    // the cross-field rules (art bible §2), one per parser rule
    { "D150: look_check refuses AA on the baseline", 0, M_AA_BASE, LOOK_AA_MSAA4 },
    { "D150: look_check refuses PIXEL_LIGHT without true colour", 0, M_SHADE, LOOK_SHADE_PIXEL_LIGHT },
    { "D150: look_check refuses ALPHA without true colour", 0, M_TRANSP, LOOK_TR_ALPHA },
    { "D150: look_check refuses TEX LINEAR without true colour", 0, M_TEX, LOOK_TEX_LINEAR },
    { "D150: look_check refuses POOLS without true colour", 0, M_FX, LOOK_FX_POOLS },
    { "D150: look_check refuses FOG without true colour", 0, M_FX, LOOK_FX_FOG },
    { "D150: look_check refuses BLOOM_ENH without true colour", 0, M_FX, LOOK_FX_BLOOM_ENH },
    { "D150: look_check refuses GOURAUD_DITHER with true colour", 3, M_SHADE, LOOK_SHADE_GOURAUD_DITHER },
    { "D150: look_check refuses DITHER with true colour", 3, M_TRANSP, LOOK_TR_DITHER },
    { "D150: look_check refuses CYCLE with true colour", 3, M_FX, LOOK_FX_CYCLE },
    { "D150: look_check refuses LIGHTS above 0 without PIXEL_LIGHT", 0, M_LIGHT_KEY, 1 },
    { "D150: look_check refuses RES ENH WINDOW without UPSCALE LINEAR", 0, M_RES_KIND, LOOK_RES_WINDOW },
};

static void mutate(LookProfile* p, const MutCase& m) {
    switch (m.field) {
    case M_LEVEL:       p->level = m.value; break;
    case M_NAME_CHAR:   p->name[0] = (char)m.value; p->name[1] = 0; break;
    case M_NAME_LONG:
        for (u32 i = 0; i <= LOOK_MAX_NAME; i++) p->name[i] = (char)('a' + (int)(i % 26));
        p->name[LOOK_MAX_NAME + 1 - 1] = 'z';   // no NUL in the 16 bytes
        break;
    case M_NAME_EMPTY:  p->name[0] = 0; break;
    case M_NAME_GAP:    p->name[0] = 'A'; p->name[1] = 0; p->name[LOOK_MAX_NAME] = (char)m.value; break;
    case M_RES_KIND:    p->res_kind = m.value; break;
    case M_BASE_W:      p->base_w = m.value; break;
    case M_BASE_H:      p->base_h = m.value; break;
    case M_ENH_W:       p->enh_w = m.value; break;
    case M_ENH_H:       p->enh_h = m.value; break;
    case M_PIX_PW:      p->pix_pw = m.value; break;
    case M_PIX_PH:      p->pix_ph = m.value; break;
    case M_UPSCALE:     p->upscale = m.value; break;
    case M_COLOUR:      p->colour = m.value; break;
    case M_PALETTE:     p->palette = m.value; break;
    case M_SHADE:       p->shade = m.value; break;
    case M_TEX:
        p->tex = m.value;
        p->tex_value = (m.value == LOOK_TEX_NONE) ? 1 : ((m.value == LOOK_TEX_LINEAR) ? 256 : 4);
        break;
    case M_TEX_VALUE:   p->tex_value = m.value; break;
    case M_TRANSP:      p->transp = m.value; break;
    case M_SHADOW:      p->shadow = m.value; break;
    case M_AA_BASE:     p->aa_base = m.value; break;
    case M_AA_ENH:      p->aa_enh = m.value; break;
    case M_LIGHT_KEY:   p->light_key = m.value; break;
    case M_LIGHT_POINTS:p->light_points = m.value; break;
    case M_FX:          p->fx = m.value; break;
    case M_TRIS:        p->tris = m.value; break;
    default: break;
    }
}

static void check_refusals() {
    for (u32 i = 0; i < sizeof k_mut / sizeof k_mut[0]; i++) {
        const MutCase& m = k_mut[i];
        LookProfile bad = g_set.p[m.from];
        mutate(&bad, m);
        if (look_check(bad)) {
            std::printf("  %s: the mutation was accepted\n", m.what);
            check(false, m.what);
        } else {
            check(true, m.what);
        }
        // and the record of a refused profile never encodes
        u8 bin[LOOK_BIN_SIZE];
        LookProfile back;
        check(look_encode(bad, bin, sizeof bin) == 0, m.what);
        check(!look_decode(bin, LOOK_BIN_SIZE, &back), m.what);
    }
}

static void decode_refusals() {
    const LookProfile& l1 = g_set.p[0];
    u8 bin[LOOK_BIN_SIZE];
    check(look_encode(l1, bin, sizeof bin) == LOOK_BIN_SIZE,
          "D150: the L1 profile encodes for the refusal table");
    LookProfile back;

    // a wrong size, either way
    check(!look_decode(bin, LOOK_BIN_SIZE - 1, &back), "D150: look_decode refuses a record one byte short");
    check(!look_decode(bin, LOOK_BIN_SIZE + 1, &back), "D150: look_decode refuses a record one byte long");
    check(!look_decode(bin, 0, &back), "D150: look_decode refuses an empty record");
    check(!look_decode(0, LOOK_BIN_SIZE, &back), "D150: look_decode refuses a null record");

    // a wrong magic or version, re-sealed so only that rule can refuse it
    u8 bad[LOOK_BIN_SIZE];
    for (u32 k = 0; k < LOOK_BIN_SIZE; k++) bad[k] = bin[k];
    bad[0] = 'X';
    bin_seal(bad);
    check(!look_decode(bad, LOOK_BIN_SIZE, &back), "D150: look_decode refuses a bad magic");
    for (u32 k = 0; k < LOOK_BIN_SIZE; k++) bad[k] = bin[k];
    bad[4] = 2;
    bin_seal(bad);
    check(!look_decode(bad, LOOK_BIN_SIZE, &back), "D150: look_decode refuses version 2");

    // a flipped checksum bit: the seal itself catches it
    for (u32 k = 0; k < 8; k++) {
        for (u32 b = 0; b < LOOK_BIN_SIZE; b++) bad[b] = bin[b];
        bad[LOOK_BIN_OFF_SUM + k] ^= (u8)(1u << (k % 8));
        char msg[96];
        std::snprintf(msg, sizeof msg, "D150: look_decode refuses a flipped bit in checksum byte %u", k);
        check(!look_decode(bad, LOOK_BIN_SIZE, &back), msg);
    }

    // a flipped field bit, re-sealed so only look_check is left to refuse it
    // (the prompt's example: aa_base becomes MSAA4). The field offsets are the
    // record's own enum: aa_base is the 17th u32 field, level and TRIS the
    // first and the last.
    const u32 OFF_AA_BASE = LOOK_BIN_OFF_FIELDS + 16u * 4u;
    const u32 OFF_LEVEL   = LOOK_BIN_OFF_FIELDS + 0u;
    const u32 OFF_TRIS    = LOOK_BIN_OFF_FIELDS + 21u * 4u;
    for (u32 k = 0; k < LOOK_BIN_SIZE; k++) bad[k] = bin[k];
    bad[OFF_AA_BASE] = 1;                            // aa_base = LOOK_AA_MSAA4
    bin_seal(bad);
    check(!look_decode(bad, LOOK_BIN_SIZE, &back),
          "D150: look_decode refuses a re-sealed record with AA on the baseline");
    for (u32 k = 0; k < LOOK_BIN_SIZE; k++) bad[k] = bin[k];
    bad[OFF_LEVEL] = 5;                              // level 5
    bin_seal(bad);
    check(!look_decode(bad, LOOK_BIN_SIZE, &back),
          "D150: look_decode refuses a re-sealed record with level 5");
    for (u32 k = 0; k < LOOK_BIN_SIZE; k++) bad[k] = bin[k];
    for (u32 b = 0; b < 4; b++) bad[OFF_TRIS + b] = 0;   // TRIS 0
    bin_seal(bad);
    check(!look_decode(bad, LOOK_BIN_SIZE, &back),
          "D150: look_decode refuses a re-sealed record with a triangle budget of 0");

    // a name with a space, and one whose 16 bytes hold no NUL, both re-sealed
    for (u32 k = 0; k < LOOK_BIN_SIZE; k++) bad[k] = bin[k];
    bad[LOOK_BIN_OFF_NAME + 1] = ' ';
    bin_seal(bad);
    check(!look_decode(bad, LOOK_BIN_SIZE, &back),
          "D150: look_decode refuses a re-sealed record with a space in the name");
    for (u32 k = 0; k < LOOK_BIN_SIZE; k++) bad[k] = bin[k];
    for (u32 i = 0; i <= LOOK_MAX_NAME; i++) bad[LOOK_BIN_OFF_NAME + i] = 'A';
    bin_seal(bad);
    check(!look_decode(bad, LOOK_BIN_SIZE, &back),
          "D150: look_decode refuses a name whose 16 bytes hold no NUL");
    for (u32 k = 0; k < LOOK_BIN_SIZE; k++) bad[k] = bin[k];
    bad[LOOK_BIN_OFF_NAME + 2] = 0;
    bad[LOOK_BIN_OFF_NAME + 3] = 'x';                 // a byte past the NUL
    bin_seal(bad);
    check(!look_decode(bad, LOOK_BIN_SIZE, &back),
          "D150: look_decode refuses a re-sealed record with a byte past the name's NUL");

    // a refusal zeroes the profile, whatever was there
    LookProfile dirty;
    for (u32 k = 0; k < (u32)sizeof(LookProfile); k++) ((u8*)&dirty)[k] = 0xa5;
    check(!look_decode(bad, LOOK_BIN_SIZE, &dirty),
          "D150: the dirty profile is refused once more");
    for (u32 k = 0; k < (u32)sizeof(LookProfile); k++)
        if (((u8*)&dirty)[k]) { check(false, "D150: a refused decode zeroes the profile"); break; }

    // the cap: one byte short refuses, the exact size writes
    u8 small[LOOK_BIN_SIZE - 1];
    check(look_encode(l1, small, LOOK_BIN_SIZE - 1) == 0,
          "D150: look_encode refuses a cap one byte short");
    check(look_encode(l1, bin, LOOK_BIN_SIZE) == LOOK_BIN_SIZE,
          "D150: look_encode writes with the exact cap");
    check(look_decode(bin, LOOK_BIN_SIZE, &back) && same_profile(l1, back),
          "D150: the exact-cap record decodes back to L1");
}

// ---------------------------------------------------------------------------
// D154: the blit rectangle, worked out by hand and checked against the same
// pure function render_frame.cpp calls. The displayed size is w*pw/m by h*ph/m
// with m = min(pw, ph), so L2's 1:2 pixels display 640x512 from a 640x256
// image — the same rectangle L3 gives.
// ---------------------------------------------------------------------------
struct BlitRow { const char* what; RenderLook lk; u32 ww, wh; u32 x, y, w, h; };

static const BlitRow k_blit[] = {
    // the default target, and L1's — exactly the rectangle the renderer drew
    // before this round (integer nearest, 320x256 square pixels)
    { "D154: the default look blits to 1280x1024 in a 1280x1024 window",
      { 320, 256, 1, 1, 0 }, 1280, 1024, 0, 0, 1280, 1024 },
    { "D154: the default look blits to 1280x1024 in a 1920x1080 window",
      { 320, 256, 1, 1, 0 }, 1920, 1080, 320, 28, 1280, 1024 },
    { "D154: the default look blits 1:1 in a 300x200 window",
      { 320, 256, 1, 1, 0 }, 300, 200, 0, 0, 320, 256 },
    // L2: a 640x256 image with 1:2 pixels displays 640x512
    { "D154: L2 blits to 1280x1024 in a 1280x1024 window",
      { 640, 256, 1, 2, 0 }, 1280, 1024, 0, 0, 1280, 1024 },
    { "D154: L2 blits to 1280x1024 in a 1920x1080 window",
      { 640, 256, 1, 2, 0 }, 1920, 1080, 320, 28, 1280, 1024 },
    { "D154: L2 blits to 640x512 in a 700x700 window",
      { 640, 256, 1, 2, 0 }, 700, 700, 30, 94, 640, 512 },
    // L3: nearest, square pixels, the same numbers as L2
    { "D154: L3 blits to 1280x1024 in a 1280x1024 window",
      { 640, 512, 1, 1, 0 }, 1280, 1024, 0, 0, 1280, 1024 },
    { "D154: L3 blits to 1280x1024 in a 1920x1080 window",
      { 640, 512, 1, 1, 0 }, 1920, 1080, 320, 28, 1280, 1024 },
    // D279: 512 lines on a 768-line screen fill the height; L1 keeps whole steps
    { "D279: L1 blits to 960x768 in a 1366x768 window",
      { 320, 256, 1, 1, 0 }, 1366, 768, 203, 0, 960, 768 },
    { "D279: L2 fills the height of a 1366x768 window",
      { 640, 256, 1, 2, 0 }, 1366, 768, 203, 0, 960, 768 },
    { "D279: L3 fills the height of a 1366x768 window",
      { 640, 512, 1, 1, 0 }, 1366, 768, 203, 0, 960, 768 },
    { "D279: L3 fills the height of a 2560x1440 window",
      { 640, 512, 1, 1, 0 }, 2560, 1440, 380, 0, 1800, 1440 },
    { "D279: L1 keeps whole steps in an 800x600 window",
      { 320, 256, 1, 1, 0 }, 800, 600, 80, 44, 640, 512 },
    // L4: linear, the largest centred rectangle of the displayed aspect
    { "D154: L4 blits to 1280x1024 in a 1280x1024 window",
      { 640, 512, 1, 1, 1 }, 1280, 1024, 0, 0, 1280, 1024 },
    { "D154: L4 blits to 1350x1080 in a 1920x1080 window",
      { 640, 512, 1, 1, 1 }, 1920, 1080, 285, 0, 1350, 1080 },
    { "D154: L4 blits to 1000x800 in a 1000x1000 window",
      { 640, 512, 1, 1, 1 }, 1000, 1000, 0, 100, 1000, 800 },
    { "D154: L4 blits to 640x512 in a 640x1920 window",
      { 640, 512, 1, 1, 1 }, 640, 1920, 0, 704, 640, 512 },
};

static void blit_table() {
    for (u32 i = 0; i < sizeof k_blit / sizeof k_blit[0]; i++) {
        const BlitRow& b = k_blit[i];
        LookRect got;
        got.x = got.y = got.w = got.h = 1;            // pre-dirtied
        bool ok = look_blit_rect(b.lk, b.ww, b.wh, &got);
        if (!ok || got.x != b.x || got.y != b.y || got.w != b.w || got.h != b.h) {
            std::printf("  %s: got x=%u y=%u w=%u h=%u, want x=%u y=%u w=%u h=%u\n",
                        b.what, got.x, got.y, got.w, got.h, b.x, b.y, b.w, b.h);
        }
        check(ok, b.what);
        check(got.x == b.x && got.y == b.y && got.w == b.w && got.h == b.h, b.what);
    }
    // a zero window or a zero-sized look is refused, and the rectangle zeroed
    struct { RenderLook lk; u32 ww, wh; const char* what; } k_no[] = {
        { { 320, 256, 1, 1, 0 }, 0, 1024, "D154: look_blit_rect refuses a zero window width" },
        { { 320, 256, 1, 1, 0 }, 1280, 0, "D154: look_blit_rect refuses a zero window height" },
        { { 0, 256, 1, 1, 0 }, 1280, 1024, "D154: look_blit_rect refuses a zero look width" },
        { { 320, 0, 1, 1, 0 }, 1280, 1024, "D154: look_blit_rect refuses a zero look height" },
        { { 320, 256, 0, 1, 0 }, 1280, 1024, "D154: look_blit_rect refuses a zero pixel aspect w" },
        { { 320, 256, 1, 0, 0 }, 1280, 1024, "D154: look_blit_rect refuses a zero pixel aspect h" },
    };
    for (u32 i = 0; i < sizeof k_no / sizeof k_no[0]; i++) {
        LookRect got;
        got.x = got.y = got.w = got.h = 1;
        check(!look_blit_rect(k_no[i].lk, k_no[i].ww, k_no[i].wh, &got), k_no[i].what);
        check(got.x == 0 && got.y == 0 && got.w == 0 && got.h == 0, k_no[i].what);
    }
    // The invariants the renderer relies on, over a sweep of window sizes:
    // centred whenever the rectangle fits, and clamped to the top left (with
    // the integer factor held at 1) when it does not; a linear fit always fits,
    // because it is sized from the window.
    const RenderLook k_looks[] = { { 320, 256, 1, 1, 0 }, { 640, 256, 1, 2, 0 },
                                   { 640, 512, 1, 1, 0 }, { 640, 512, 1, 1, 1 } };
    for (u32 i = 0; i < 4; i++) {
        for (u32 ww = 200; ww <= 1400; ww += 197) {
            for (u32 wh = 160; wh <= 1000; wh += 173) {
                LookRect got;
                if (!look_blit_rect(k_looks[i], ww, wh, &got)) {
                    check(false, "D154: a fit is refused");
                    continue;
                }
                bool want_fit = k_looks[i].linear != 0;
                if (got.w == 0 || got.h == 0 || (want_fit && (got.x + got.w > ww || got.y + got.h > wh))) {
                    std::printf("  look %u in a %ux%u window: x=%u w=%u y=%u h=%u\n",
                                i, ww, wh, got.x, got.w, got.y, got.h);
                    check(false, "D154: the rectangle is sized from the window");
                    continue;
                }
                u32 want_x = got.w < ww ? (ww - got.w) / 2u : 0u;
                u32 want_y = got.h < wh ? (wh - got.h) / 2u : 0u;
                check(got.x == want_x && got.y == want_y, "D154: the rectangle is centred or clamped");
            }
        }
    }
}

// ---------------------------------------------------------------------------
// M3h D156/D159: the .kpal grammar and the compiled palette record. The M0
// palette is rv_palette's 16 colours as data (data/pal/m0.kpal), so loading
// the record changes no default frame; m0_hi.kpal fills the upper 16 entries
// the render gates read through the vertex index.
// ---------------------------------------------------------------------------

// The M0 palette's 16 colours, worked out from render_util.cpp's rv_palette.
static const u8 k_m0_rgb[16][3] = {
    {  36,  40,  56 },
    {  88,  96, 120 },
    { 148, 156, 172 },
    {  68,  74,  92 },
    { 232, 232, 224 },
    { 208, 120, 136 },
    { 104, 168, 128 },
    { 236, 196,  96 },
    {  56,  96, 148 },
    { 172, 120,  72 },
    { 120, 200, 208 },
    { 196, 148, 200 },
    {  24,  28,  40 },
    { 252, 252, 252 },
    { 144,  40,  56 },
    {  40,  72,  48 }
};

struct PalBadCase { const char* path; int line; const char* msg; };

static const PalBadCase k_pal_bad[] = {
    // the grammar's own refusals, one fixture each
    { "tests/pal/bad/bad_no_pal.kpal",        1, "missing PAL" },
    { "tests/pal/bad/bad_no_n.kpal",          1, "missing N" },
    { "tests/pal/bad/bad_n_zero.kpal",        2, "N outside 1..32" },
    { "tests/pal/bad/bad_n_33.kpal",          2, "N outside 1..32" },
    { "tests/pal/bad/bad_second_n.kpal",      3, "second N line" },
    { "tests/pal/bad/bad_c_index.kpal",       3, "C index 4 outside 0..3" },
    { "tests/pal/bad/bad_c_dup.kpal",         4, "second C line for index 0" },
    { "tests/pal/bad/bad_c_missing.kpal",     5, "missing C 3" },
    { "tests/pal/bad/bad_c_256.kpal",         3, "C takes an index and three 0..255 components" },
    { "tests/pal/bad/bad_c_negative.kpal",    3, "C takes an index and three 0..255 components" },
    { "tests/pal/bad/bad_c_word.kpal",        3, "C takes an index and three 0..255 components" },
    { "tests/pal/bad/bad_fields9.kpal",       2, "more than 8 fields on one line" },
    { "tests/pal/bad/bad_pal_name.kpal",      1, "PAL name is not 1..15 [A-Za-z0-9_] characters" },
    // the shape rules the grammar is built from
    { "tests/pal/bad/bad_second_pal.kpal",    2, "second PAL line" },
    { "tests/pal/bad/bad_c_before_n.kpal",    2, "N must come before C" },
    { "tests/pal/bad/bad_unknown.kpal",       2, "unknown keyword 'Q'" },
};

// The pal Guru capture, in capture_parse's shape: the round's build directory
// first, a temp path second, so the test runs from any tree.
static void make_pal_guru_dir() {
    static bool done = false;
    if (done) return;
    done = true;
    (void)pl_make_dir(g_plat, "build");
    (void)pl_make_dir(g_plat, "build/m3h");
}

static bool capture_pal_parse(const char* path, LookPalette* out, char* line, size_t cap) {
    static const char* k_pal_guru[] = { "build/m3h/t-look-pal-guru.txt", "/tmp/kitty-t-look-pal-guru.txt" };
    make_pal_guru_dir();
    std::fflush(stderr);
    const char* guru = 0;
    for (u32 i = 0; i < 2 && !guru; i++) {
        if (std::freopen(k_pal_guru[i], "w", stderr)) guru = k_pal_guru[i];
    }
    if (!guru) return false;
    bool ok = pal_parse_file(path, out);
    std::fflush(stderr);
    (void)std::freopen("/dev/null", "w", stderr);   // later FAILs go to stdout
    line[0] = 0;
    std::FILE* f = std::fopen(guru, "rb");
    if (!f) return ok;
    if (std::fgets(line, (int)cap, f)) {
        size_t n = std::strlen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
    }
    std::fclose(f);
    return ok;
}

static void pal_bad_fixtures() {
    u32 n = sizeof k_pal_bad / sizeof k_pal_bad[0];
    for (u32 i = 0; i < n; i++) {
        const PalBadCase& b = k_pal_bad[i];
        LookPalette d;
        char got[600];
        bool ok = capture_pal_parse(b.path, &d, got, sizeof got);
        check(!ok, b.path);
        char want[600];
        std::snprintf(want, sizeof want, "Software Failure. %s:%d: %s",
                      b.path, b.line, b.msg);
        if (std::strcmp(got, want) != 0) {
            std::printf("  %s guru got: %s\n       want: %s\n", b.path, got, want);
        }
        check(std::strcmp(got, want) == 0, want);
    }
}

static bool same_palette(const LookPalette& a, const LookPalette& b) {
    if (a.n != b.n) return false;
    if (std::memcmp(a.name, b.name, sizeof a.name) != 0) return false;
    if (std::memcmp(a.rgb, b.rgb, sizeof a.rgb) != 0) return false;
    return true;
}

static void pal_m0() {
    LookPalette p;
    check(pal_parse_file("data/pal/m0.kpal", &p), "D156: the M0 palette parses");
    check(p.n == 16u, "D156: the M0 palette holds 16 entries");
    check(std::strcmp(p.name, "m0") == 0, "D156: the M0 palette is named m0");
    for (u32 i = 0; i < 16u; i++) {
        char msg[96];
        std::snprintf(msg, sizeof msg, "D156: M0 entry %u is rv_palette's colour", i);
        check(p.rgb[i][0] == k_m0_rgb[i][0] && p.rgb[i][1] == k_m0_rgb[i][1] &&
              p.rgb[i][2] == k_m0_rgb[i][2], msg);
    }
    for (u32 i = 16; i < PAL_MAX_ENTRIES; i++) {
        char msg[96];
        std::snprintf(msg, sizeof msg, "D156: M0 entry %u past the count is zero", i);
        check(p.rgb[i][0] == 0 && p.rgb[i][1] == 0 && p.rgb[i][2] == 0, msg);
    }
    check(pal_check(p), "D156: the M0 palette passes pal_check");

    // the compiled record: fixed size, the magic spells KPAL, the fields sit
    // at their own offsets, and encode -> decode is field for field.
    u8 bin[PAL_BIN_SIZE];
    check(pal_encode(p, bin, sizeof bin) == PAL_BIN_SIZE, "D156: the M0 palette encodes to 132 bytes");
    check(bin[PAL_BIN_OFF_MAGIC] == 'K' && bin[PAL_BIN_OFF_MAGIC + 1] == 'P' &&
          bin[PAL_BIN_OFF_MAGIC + 2] == 'A' && bin[PAL_BIN_OFF_MAGIC + 3] == 'L',
          "D156: the record's magic spells KPAL");
    check(bin[PAL_BIN_OFF_VERSION] == 1 && bin[PAL_BIN_OFF_VERSION + 1] == 0 &&
          bin[PAL_BIN_OFF_VERSION + 2] == 0 && bin[PAL_BIN_OFF_VERSION + 3] == 0,
          "D156: the record's version is 1, little-endian");
    check(bin[PAL_BIN_OFF_COUNT] == 16 && bin[PAL_BIN_OFF_COUNT + 1] == 0 &&
          bin[PAL_BIN_OFF_COUNT + 2] == 0 && bin[PAL_BIN_OFF_COUNT + 3] == 0,
          "D156: the record's count is 16, little-endian");
    check(bin[PAL_BIN_OFF_NAME] == 'm' && bin[PAL_BIN_OFF_NAME + 1] == '0' &&
          bin[PAL_BIN_OFF_NAME + 2] == 0, "D156: the record's name is m0, NUL-padded");
    for (u32 i = 0; i < 16u; i++) {
        for (u32 c = 0; c < 3u; c++) {
            char msg[96];
            std::snprintf(msg, sizeof msg, "D156: the record carries M0 entry %u component %u", i, c);
            check(bin[PAL_BIN_OFF_RGB + i * 3u + c] == k_m0_rgb[i][c], msg);
        }
    }
    for (u32 i = 16; i < PAL_MAX_ENTRIES; i++) {
        for (u32 c = 0; c < 3u; c++) {
            char msg[96];
            std::snprintf(msg, sizeof msg, "D156: the record's entry %u past the count is zero", i);
            check(bin[PAL_BIN_OFF_RGB + i * 3u + c] == 0, msg);
        }
    }
    u64 sum = 0;
    for (u32 i = 0; i < 8; i++) sum |= (u64)bin[PAL_BIN_OFF_SUM + i] << (8u * i);
    check(sum == bin_fnv(bin, PAL_BIN_OFF_SUM), "D156: the record is sealed with the FNV-1a 64 of its own bytes");

    LookPalette back;
    check(pal_decode(bin, PAL_BIN_SIZE, &back), "D156: the M0 record decodes");
    check(same_palette(p, back), "D156: the M0 palette survives encode -> decode field for field");
    // a second parse of the text gives the same record
    LookPalette again;
    check(pal_parse_file("data/pal/m0.kpal", &again) && same_palette(p, again),
          "D156: the M0 palette parses twice to the same palette");
}

static void pal_m0_hi() {
    LookPalette p;
    check(pal_parse_file("tests/pal/good/m0_hi.kpal", &p), "D156: m0_hi parses");
    check(p.n == PAL_MAX_ENTRIES, "D156: m0_hi holds all 32 entries");
    check(std::strcmp(p.name, "m0_hi") == 0, "D156: m0_hi is named m0_hi");
    for (u32 i = 0; i < 16u; i++) {
        char msg[96];
        std::snprintf(msg, sizeof msg, "D156: m0_hi entry %u is magenta", i);
        check(p.rgb[i][0] == 255 && p.rgb[i][1] == 0 && p.rgb[i][2] == 255, msg);
    }
    for (u32 i = 16; i < PAL_MAX_ENTRIES; i++) {
        char msg[96];
        std::snprintf(msg, sizeof msg, "D156: m0_hi entry %u is M0 colour %u", i, i - 16u);
        check(p.rgb[i][0] == k_m0_rgb[i - 16u][0] && p.rgb[i][1] == k_m0_rgb[i - 16u][1] &&
              p.rgb[i][2] == k_m0_rgb[i - 16u][2], msg);
    }
    check(pal_check(p), "D156: m0_hi passes pal_check");
    u8 bin[PAL_BIN_SIZE];
    check(pal_encode(p, bin, sizeof bin) == PAL_BIN_SIZE, "D156: m0_hi encodes");
    LookPalette back;
    check(pal_decode(bin, PAL_BIN_SIZE, &back) && same_palette(p, back),
          "D156: m0_hi survives encode -> decode field for field");
}

static void pal_record_refusals() {
    LookPalette p;
    check(pal_parse_file("data/pal/m0.kpal", &p), "D156: the M0 palette parses for the refusal table");
    u8 bin[PAL_BIN_SIZE];
    check(pal_encode(p, bin, sizeof bin) == PAL_BIN_SIZE, "D156: the M0 palette encodes for the refusal table");
    LookPalette back;

    // a wrong size, either way, and a null record
    check(!pal_decode(bin, PAL_BIN_SIZE - 1, &back), "D156: pal_decode refuses a record one byte short");
    check(!pal_decode(bin, PAL_BIN_SIZE + 1, &back), "D156: pal_decode refuses a record one byte long");
    check(!pal_decode(bin, 0, &back), "D156: pal_decode refuses an empty record");
    check(!pal_decode(0, PAL_BIN_SIZE, &back), "D156: pal_decode refuses a null record");

    // a wrong magic or version, re-sealed so only that rule can refuse it
    u8 bad[PAL_BIN_SIZE];
    for (u32 k = 0; k < PAL_BIN_SIZE; k++) bad[k] = bin[k];
    bad[PAL_BIN_OFF_MAGIC] = 'X';
    bin_seal(bad);
    check(!pal_decode(bad, PAL_BIN_SIZE, &back), "D156: pal_decode refuses a bad magic");
    for (u32 k = 0; k < PAL_BIN_SIZE; k++) bad[k] = bin[k];
    bad[PAL_BIN_OFF_VERSION] = 2;
    bin_seal(bad);
    check(!pal_decode(bad, PAL_BIN_SIZE, &back), "D156: pal_decode refuses version 2");

    // a flipped checksum bit: the seal itself catches it
    for (u32 k = 0; k < 8; k++) {
        for (u32 b = 0; b < PAL_BIN_SIZE; b++) bad[b] = bin[b];
        bad[PAL_BIN_OFF_SUM + k] ^= (u8)(1u << (k % 8));
        char msg[96];
        std::snprintf(msg, sizeof msg, "D156: pal_decode refuses a flipped bit in checksum byte %u", k);
        check(!pal_decode(bad, PAL_BIN_SIZE, &back), msg);
    }

    // an entry past the count that is not zero, re-sealed so only pal_check is
    // left to refuse it
    for (u32 k = 0; k < PAL_BIN_SIZE; k++) bad[k] = bin[k];
    bad[PAL_BIN_OFF_RGB + 16u * 3u + 1] = 0x5a;         // entry 16, one byte
    bin_seal(bad);
    check(!pal_decode(bad, PAL_BIN_SIZE, &back),
          "D156: pal_decode refuses a re-sealed record with a live entry past the count");

    // a bad count, re-sealed: n 0 and n 33 both fail pal_check
    for (u32 k = 0; k < PAL_BIN_SIZE; k++) bad[k] = bin[k];
    bad[PAL_BIN_OFF_COUNT] = 0;
    bin_seal(bad);
    check(!pal_decode(bad, PAL_BIN_SIZE, &back), "D156: pal_decode refuses a count of 0");
    for (u32 k = 0; k < PAL_BIN_SIZE; k++) bad[k] = bin[k];
    bad[PAL_BIN_OFF_COUNT] = 33;
    bin_seal(bad);
    check(!pal_decode(bad, PAL_BIN_SIZE, &back), "D156: pal_decode refuses a count of 33");

    // a refusal zeroes the palette, whatever was there
    LookPalette dirty;
    for (u32 k = 0; k < (u32)sizeof(LookPalette); k++) ((u8*)&dirty)[k] = 0xa5;
    check(!pal_decode(bad, PAL_BIN_SIZE, &dirty), "D156: the dirty palette is refused once more");
    for (u32 k = 0; k < (u32)sizeof(LookPalette); k++)
        if (((u8*)&dirty)[k]) { check(false, "D156: a refused decode zeroes the palette"); break; }

    // the cap: one byte short refuses, the exact size writes
    u8 small[PAL_BIN_SIZE - 1];
    check(pal_encode(p, small, PAL_BIN_SIZE - 1) == 0, "D156: pal_encode refuses a cap one byte short");
    check(pal_encode(p, bin, PAL_BIN_SIZE) == PAL_BIN_SIZE, "D156: pal_encode writes with the exact cap");
    check(pal_decode(bin, PAL_BIN_SIZE, &back) && same_palette(p, back),
          "D156: the exact-cap record decodes back to the M0 palette");
}

// ---------------------------------------------------------------------------
// M3i D160/D164: look_is_lit, the rule the engine uses to set RenderLook::lit,
// is true only for an L4 profile (COLOUR TRUE with SHADE PIXEL_LIGHT, art bible
// §2.1), checked over each shipped profile parsed through look_parse_file (the
// parsed profile is field-for-field what load_look_file's decode gives, as
// round_trip above proves). No new HASH line.
// ---------------------------------------------------------------------------
static void lit_rule() {
    for (u32 i = 0; i < 4u; i++) {
        char msg[96];
        bool want = (i == 3u);                    // only L4 (slot index 3) is lit
        std::snprintf(msg, sizeof msg, "D160: L%u lit flag is %u", i + 1, want ? 1u : 0u);
        check(look_is_lit(g_set.p[i]) == want, msg);
    }
}

// ---------------------------------------------------------------------------
// M3j D165/D169: look_point_lights — the count of point lights a profile lights
// with. It is the profile's LIGHTS enhanced value for a profile that lights per
// pixel and 0 for everything else (art bible v2a §2.3's "point lights down to
// 1" cut, applied on the host), which is what the engine copies into
// RenderLook::points and what update_ubo caps the scene's lights by.
// ---------------------------------------------------------------------------
static void point_rule() {
    for (u32 i = 0; i < 4u; i++) {
        char msg[96];
        u32 want = (i == 3u) ? 4u : 0u;           // only L4 has LIGHTS 1 4
        std::snprintf(msg, sizeof msg, "D165: L%u look_point_lights is %u", i + 1, want);
        check(look_point_lights(g_set.p[i]) == want, msg);
    }
    // The count follows the profile, not the level: a lit profile with no point
    // lights lights with none, and one with two lights with two.
    LookProfile zero = g_set.p[3];
    zero.light_points = 0u;
    check(look_point_lights(zero) == 0u, "D165: a lit profile with LIGHTS 1 0 has no point lights");
    LookProfile two = g_set.p[3];
    two.light_points = 2u;
    check(look_point_lights(two) == 2u, "D165: a lit profile with LIGHTS 1 2 has two point lights");
    // ... and a profile that does not light per pixel has none whatever its
    // LIGHTS line says: look_is_lit is the gate (this is what the parser refuses
    // anyway — look_check refuses nonzero lights without SHADE PIXEL_LIGHT).
    LookProfile pal = g_set.p[2];                 // L3: palette, Gouraud dithered
    pal.light_points = 4u;
    check(look_point_lights(pal) == 0u, "D165: a non-lit profile has no point lights");
}

// ---------------------------------------------------------------------------
// M3k D170/D174: look_alpha_blend — the rule the engine uses to set
// RenderLook::alpha and the renderer uses to build PIPE_ALPHA and route every
// PIPE_DITHER draw through it (D171/D173). It is true only for a TRANSP ALPHA
// profile (L4 in the shipped set, art bible §2.1 L4) and follows the profile's
// TRANSP alone, just as hash_sensitivity shows the hash turns on it. No new
// HASH line.
// ---------------------------------------------------------------------------
static void alpha_rule() {
    for (u32 i = 0; i < 4u; i++) {
        char msg[96];
        bool want = (i == 3u);                    // only L4 (slot index 3) is TRANSP ALPHA
        std::snprintf(msg, sizeof msg, "D170: L%u look_alpha_blend is %u", i + 1, want ? 1u : 0u);
        check(look_alpha_blend(g_set.p[i]) == want, msg);
    }
    // The blend flag follows the profile's TRANSP line on the otherwise-identical
    // profile: an L4 copy with TRANSP ALPHA blends, one flipped to TRANSP DITHER
    // does not (look_check would refuse such a cross-field encode, but
    // look_alpha_blend reads the field directly).
    LookProfile a = g_set.p[3];
    a.transp = LOOK_TR_ALPHA;
    check(look_alpha_blend(a), "D170: an L4 copy with TRANSP ALPHA blends");
    LookProfile d = g_set.p[3];
    d.transp = LOOK_TR_DITHER;
    check(!look_alpha_blend(d), "D170: an L4 copy with TRANSP DITHER does not blend");
}

// ---------------------------------------------------------------------------
// M3l D175/D178: look_fog — the rule the engine uses to set RenderLook::fog and
// update_ubo uses to push the scene's fog into FS_lit's tail. It is true only
// for a profile that lights per pixel AND carries the FX FOG bit (art bible
// §2.1's L4 "soft fog", §2.3's first cut): the fog lives in FS_lit, so nothing
// else can have it. Only L4 ships it today, and clearing the bit on an L4 copy
// takes the fog away exactly as a profile that never had it — which is what
// keeps L1-L3, the default frames and an L4 profile without FOG byte-identical.
// No new HASH line.
// ---------------------------------------------------------------------------
static void fog_rule() {
    for (u32 i = 0; i < 4u; i++) {
        char msg[96];
        bool want = (i == 3u);                    // only L4 is lit and carries FX FOG
        std::snprintf(msg, sizeof msg, "D175: L%u look_fog is %u", i + 1, want ? 1u : 0u);
        check(look_fog(g_set.p[i]) == want, msg);
    }
    // The bit, not the level: an L4 copy with LOOK_FX_FOG cleared has no fog...
    LookProfile off = g_set.p[3];
    off.fx = (u32)LOOK_FX_NONE;
    check(!look_fog(off), "D175: an L4 copy with the FX FOG bit cleared has no fog");
    // ... and one carrying FOG alone (no POOLS, no BLOOM_ENH) still has it.
    LookProfile only = g_set.p[3];
    only.fx = (u32)LOOK_FX_FOG;
    check(look_fog(only), "D175: an L4 copy with fx = LOOK_FX_FOG alone fogs");
}

// D181: the three L4 cut profiles (art bible §2.3 steps 1-3, cumulative). Each
// must equal the shipped L4 in every field except the ones its cut names, so no
// cut touches readability ("never cut readability", §2.3).
struct CutRow { const char* path; const char* name; u32 points, w, h; };
static const CutRow k_cut[] = {
    { "data/look/l4c1.klook", "ModernCut1", 4, 640, 512 },
    { "data/look/l4c2.klook", "ModernCut2", 1, 640, 512 },
    { "data/look/l4c3.klook", "ModernCut3", 1, 480, 384 },
};

// The first field where a cut differs from L4, outside the fields cuts may
// change (name, fx, light_points, base_w, base_h); nullptr when none does.
static const char* cut_extra_field(const LookProfile& c, const LookProfile& l4) {
#define CUT_SAME(f) if (c.f != l4.f) return #f
    CUT_SAME(level); CUT_SAME(res_kind); CUT_SAME(enh_w); CUT_SAME(enh_h);
    CUT_SAME(pix_pw); CUT_SAME(pix_ph); CUT_SAME(upscale); CUT_SAME(colour);
    CUT_SAME(palette); CUT_SAME(shade); CUT_SAME(tex); CUT_SAME(tex_value);
    CUT_SAME(transp); CUT_SAME(shadow); CUT_SAME(aa_base); CUT_SAME(aa_enh);
    CUT_SAME(light_key); CUT_SAME(tris);
#undef CUT_SAME
    return nullptr;
}

static void cut_profiles() {
    const LookProfile& l4 = g_set.p[3];
    char msg[160];
    for (const CutRow& r : k_cut) {
        LookProfile c{};
        bool ok = look_parse_file(r.path, &c);
        std::snprintf(msg, sizeof msg, "D181: %s parses", r.path);
        check(ok, msg);
        if (!ok) continue;
        std::snprintf(msg, sizeof msg, "D181: %s is level 4", r.path);
        check(c.level == 4, msg);
        const char* extra = cut_extra_field(c, l4);
        if (extra) std::printf("  %s differs from l4 in %s\n", r.path, extra);
        std::snprintf(msg, sizeof msg, "D181: %s equals l4 outside its cut fields", r.path);
        check(extra == nullptr, msg);
        std::snprintf(msg, sizeof msg, "D181: %s FX is POOLS only", r.path);
        check(c.fx == LOOK_FX_POOLS, msg);
        std::snprintf(msg, sizeof msg, "D181: %s has no fog", r.path);
        check(!look_fog(c), msg);
        std::snprintf(msg, sizeof msg, "D181: %s has %u point light(s)", r.path, r.points);
        check(look_point_lights(c) == r.points, msg);
        std::snprintf(msg, sizeof msg, "D181: %s RES BASE %ux%u", r.path, r.w, r.h);
        check(c.base_w == r.w && c.base_h == r.h, msg);
        std::snprintf(msg, sizeof msg, "D181: %s is named %s", r.path, r.name);
        check(std::strcmp(c.name, r.name) == 0, msg);
    }
}

int main() {
    bad_fixtures();
    shipped_profiles();
    set_checks();
    map_tables();
    resolve_table();
    hash_sensitivity();
    round_trip();
    check_refusals();
    decode_refusals();
    blit_table();
    pal_bad_fixtures();
    pal_m0();
    pal_m0_hi();
    pal_record_refusals();
    lit_rule();
    point_rule();
    alpha_rule();
    fog_rule();
    cut_profiles();

    std::printf("t-look checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-look\n" : "PASS t-look\n");
    return g_fail ? 1 : 0;
}