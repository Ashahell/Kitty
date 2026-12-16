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

int main() {
    bad_fixtures();
    shipped_profiles();
    set_checks();
    map_tables();
    resolve_table();
    hash_sensitivity();

    std::printf("t-look checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-look\n" : "PASS t-look\n");
    return g_fail ? 1 : 0;
}