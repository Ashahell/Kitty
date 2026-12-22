// t-palcheck — M3t D219: the off-palette checker (tools/pal_check) and the
// three era palettes (data/pal/ch1..ch3.kpal), in t-splash's style: its own
// check, a final `t-palcheck checks=<n> fails=<n>` line, then PASS t-palcheck
// or FAIL t-palcheck and rc 1 on any failure.
//
// The checker is pure host code: it links pal_check.o, splash.o, look.o and
// pal_parse.o — no platform object, no Vulkan. The test reads the committed
// splash art and the era palettes itself, the way the other host tests read
// their fixtures, and builds small in-memory .ksplash fixtures of its own to
// exercise the last-pixel, the System-colour and the slack cases.
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <vector>
#include "pal_check.h"
#include "pal_parse.h"
#include "look.h"

static int g_fail = 0;
static int g_checks = 0;

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

// The System's slots 24..31, the D216 values every era palette carries.
static const uint8_t k_sys[8][3] = {
    {221, 17, 17}, {0, 0, 0}, {0, 204, 204}, {221, 68, 221},
    {238, 221, 0}, {34, 187, 68}, {255, 102, 0}, {255, 238, 136},
};

static bool read_file(const char* path, std::vector<uint8_t>& out) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return false;
    std::fseek(f, 0, SEEK_END);
    long sz = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    if (sz < 0) { std::fclose(f); return false; }
    out.resize((size_t)sz);
    size_t rd = (sz > 0) ? std::fread(out.data(), 1, (size_t)sz, f) : 0;
    std::fclose(f);
    return rd == (size_t)sz;
}

// The trailing FNV-1a 64 of a palette's compiled record (pal_encode seals the
// record with it at PAL_BIN_OFF_SUM): read those eight little-endian bytes.
static uint64_t pal_record_hash(const LookPalette& p) {
    uint8_t bin[PAL_BIN_SIZE];
    if (pal_encode(p, bin, sizeof bin) != PAL_BIN_SIZE) return 0;
    uint64_t h = 0;
    for (int i = 0; i < 8; i++) h |= (uint64_t)bin[PAL_BIN_OFF_SUM + i] << (8 * i);
    return h;
}

// ---------------------------------------------------------------------------
// D216: each era palette parses, is a full 32-entry table, carries the D216
// System slots and zeroes its slack slots.
// ---------------------------------------------------------------------------
static void palette_checks() {
    struct Era { const char* path; const char* tag; uint32_t era_n; };
    const Era eras[] = {
        { "data/pal/ch1.kpal", "ch1", 4 },
        { "data/pal/ch2.kpal", "ch2", 16 },
        { "data/pal/ch3.kpal", "ch3", 24 },
    };
    for (const Era& e : eras) {
        LookPalette p;
        bool ok = pal_parse_file(e.path, &p);
        char what[128];
        std::snprintf(what, sizeof what, "%s parses", e.tag);
        check(ok, what);
        if (!ok) continue;
        std::snprintf(what, sizeof what, "%s n == 32", e.tag);
        check(p.n == 32u, what);
        for (int i = 0; i < 8; i++) {
            std::snprintf(what, sizeof what, "%s slot %d is the D216 System colour", e.tag, 24 + i);
            check(p.rgb[24 + i][0] == k_sys[i][0] && p.rgb[24 + i][1] == k_sys[i][1] &&
                  p.rgb[24 + i][2] == k_sys[i][2], what);
        }
        for (uint32_t s = e.era_n; s < 24u; s++) {
            std::snprintf(what, sizeof what, "%s slack slot %u is zero", e.tag, s);
            check(p.rgb[s][0] == 0 && p.rgb[s][1] == 0 && p.rgb[s][2] == 0, what);
        }
    }
}

// ---------------------------------------------------------------------------
// D217: pal_same_system is true for every pair and false once a System slot
// differs.
// ---------------------------------------------------------------------------
static void system_checks() {
    LookPalette ch1, ch2, ch3;
    check(pal_parse_file("data/pal/ch1.kpal", &ch1), "t-palcheck: ch1 parses for the system checks");
    check(pal_parse_file("data/pal/ch2.kpal", &ch2), "t-palcheck: ch2 parses for the system checks");
    check(pal_parse_file("data/pal/ch3.kpal", &ch3), "t-palcheck: ch3 parses for the system checks");
    check(pal_same_system(ch1, ch2), "t-palcheck: ch1 and ch2 share the System slots");
    check(pal_same_system(ch1, ch3), "t-palcheck: ch1 and ch3 share the System slots");
    check(pal_same_system(ch2, ch3), "t-palcheck: ch2 and ch3 share the System slots");

    LookPalette ch1b = ch1;
    ch1b.rgb[25][0] = 0; ch1b.rgb[25][1] = 0; ch1b.rgb[25][2] = 1;   // Guru black -> 0 0 1
    check(!pal_same_system(ch1, ch1b), "t-palcheck: ch1 against a copy with slot 25 changed differs");
}

// ---------------------------------------------------------------------------
// D217/D216: the committed splash art is inside its own era palette, and the
// checker finds every off-palette, level, profile, slack and decode fault.
// ---------------------------------------------------------------------------
static void art_checks() {
    LookPalette ch1, ch2, ch3;
    check(pal_parse_file("data/pal/ch1.kpal", &ch1), "t-palcheck: ch1 parses for the art checks");
    check(pal_parse_file("data/pal/ch2.kpal", &ch2), "t-palcheck: ch2 parses for the art checks");
    check(pal_parse_file("data/pal/ch3.kpal", &ch3), "t-palcheck: ch3 parses for the art checks");

    std::vector<uint8_t> l1, l2, l3, l4;
    check(read_file("data/splash/l1.ksplash", l1), "t-palcheck: l1.ksplash reads");
    check(read_file("data/splash/l2.ksplash", l2), "t-palcheck: l2.ksplash reads");
    check(read_file("data/splash/l3.ksplash", l3), "t-palcheck: l3.ksplash reads");
    check(read_file("data/splash/l4.ksplash", l4), "t-palcheck: l4.ksplash reads");
    if (l1.empty() || l2.empty() || l3.empty() || l4.empty()) return;

    // The committed art is inside its own era: 0 off-palette, the era's own
    // colour count.
    PcResult r = pal_check_splash(ch1, 4, 1, l1.data(), l1.size());
    check(r.err == PC_OK && r.colours_used == 4u, "t-palcheck: l1 art is inside ch1 with 4 colours");
    r = pal_check_splash(ch2, 16, 2, l2.data(), l2.size());
    check(r.err == PC_OK && r.colours_used == 16u, "t-palcheck: l2 art is inside ch2 with 16 colours");
    r = pal_check_splash(ch3, 24, 3, l3.data(), l3.size());
    check(r.err == PC_OK && r.colours_used == 23u, "t-palcheck: l3 art is inside ch3 with 23 colours");

    // l1 art against ch1 with slot 3 moved off the orange: the orange pixels
    // are off-palette, the first at x=170 y=58, 1901 of them.
    LookPalette ch1o = ch1;
    ch1o.rgb[3][0] = 255; ch1o.rgb[3][1] = 136; ch1o.rgb[3][2] = 1;
    r = pal_check_splash(ch1o, 4, 1, l1.data(), l1.size());
    check(r.err == PC_OFF && r.x == 170u && r.y == 58u &&
          r.rgb[0] == 0xff && r.rgb[1] == 0x88 && r.rgb[2] == 0x00 &&
          r.off_pixels == 1901u,
          "t-palcheck: l1 art against ch1 with slot 3 changed is off at x=170 y=58 ff8800 x1901");

    // l1 art checked at level 2: the decoded level (1) is not the profile's.
    r = pal_check_splash(ch1, 4, 2, l1.data(), l1.size());
    check(r.err == PC_LEVEL, "t-palcheck: l1 art at level 2 is PC_LEVEL");

    // l4 art (true colour) against ch3 at level 4: never inside a 24+8 palette.
    r = pal_check_splash(ch3, 24, 4, l4.data(), l4.size());
    check(r.err == PC_OFF, "t-palcheck: l4 true-colour art against ch3 is PC_OFF");

    // era_n 0 (true colour) and 25 (past the era range) are both PC_PROFILE.
    r = pal_check_splash(ch1, 0, 1, l1.data(), l1.size());
    check(r.err == PC_PROFILE, "t-palcheck: era_n 0 is PC_PROFILE");
    r = pal_check_splash(ch1, 25, 1, l1.data(), l1.size());
    check(r.err == PC_PROFILE, "t-palcheck: era_n 25 is PC_PROFILE");

    // ch1 with a live slack slot (slot 10) is PC_SLACK.
    LookPalette ch1s = ch1;
    ch1s.rgb[10][0] = 1; ch1s.rgb[10][1] = 0; ch1s.rgb[10][2] = 0;
    r = pal_check_splash(ch1s, 4, 1, l1.data(), l1.size());
    check(r.err == PC_SLACK, "t-palcheck: ch1 with a live slack slot is PC_SLACK");

    // l1 art truncated to 100 bytes is PC_DECODE.
    std::vector<uint8_t> trunc(l1.begin(), l1.begin() + 100);
    r = pal_check_splash(ch1, 4, 1, trunc.data(), trunc.size());
    check(r.err == PC_DECODE, "t-palcheck: l1 art truncated to 100 bytes is PC_DECODE");
}

// ---------------------------------------------------------------------------
// D217: small in-memory .ksplash fixtures (level 1, 8x4, 4 colours, one
// PackBits literal run per row) — the all-slot-0 image, the last pixel off,
// and a System colour allowed in every era.
// ---------------------------------------------------------------------------
static const uint8_t k_fix_pal[12] = {
    0, 85, 170,        // slot 0: ch1's blue (allowed)
    18, 52, 86,        // slot 1: not in ch1 (off-palette)
    221, 17, 17,       // slot 2: Guru red, ch1's slot 24 (System, allowed)
    7, 7, 7,           // slot 3: unused
};

// Build an 8x4 level-1 .ksplash: 4 colours, the palette k_fix_pal, and the
// 32 pixel indices idx[y*8+x], packed as one literal run per row.
static size_t build_fix(uint8_t* dst, const uint8_t* idx) {
    size_t o = 0;
    dst[o++] = 'K'; dst[o++] = 'S'; dst[o++] = 'P'; dst[o++] = 'L';
    dst[o++] = 1;                    // version
    dst[o++] = 1;                    // level
    dst[o++] = 8; dst[o++] = 0;      // width 8
    dst[o++] = 4; dst[o++] = 0;      // height 4
    dst[o++] = 4; dst[o++] = 0;      // ncolours 4
    std::memcpy(dst + o, k_fix_pal, 12); o += 12;
    const uint32_t packed = 4u * (1u + 8u);   // one literal run of 8 per row
    dst[o++] = (uint8_t)(packed & 0xff);
    dst[o++] = (uint8_t)((packed >> 8) & 0xff);
    dst[o++] = (uint8_t)((packed >> 16) & 0xff);
    dst[o++] = (uint8_t)((packed >> 24) & 0xff);
    for (int y = 0; y < 4; y++) {
        dst[o++] = 7;                // literal run of 8 bytes
        for (int x = 0; x < 8; x++) dst[o++] = idx[y * 8 + x];
    }
    return o;
}

static void fixture_checks() {
    LookPalette ch1;
    check(pal_parse_file("data/pal/ch1.kpal", &ch1), "t-palcheck: ch1 parses for the fixtures");
    if (!ch1.n) return;

    static uint8_t buf[256];
    uint8_t idx[32];

    // All pixels slot 0: PC_OK.
    std::memset(idx, 0, sizeof idx);
    size_t n = build_fix(buf, idx);
    PcResult r = pal_check_splash(ch1, 4, 1, buf, n);
    check(r.err == PC_OK && r.colours_used == 1u, "t-palcheck: fixture all slot 0 is PC_OK");

    // The last pixel (x=7, y=3) off-palette: PC_OFF at x=7 y=3.
    std::memset(idx, 0, sizeof idx);
    idx[3 * 8 + 7] = 1;
    n = build_fix(buf, idx);
    r = pal_check_splash(ch1, 4, 1, buf, n);
    check(r.err == PC_OFF && r.x == 7u && r.y == 3u && r.off_pixels == 1u,
          "t-palcheck: fixture last pixel off is PC_OFF at x=7 y=3");

    // One pixel the System's Guru red: PC_OK (System colours are allowed).
    std::memset(idx, 0, sizeof idx);
    idx[0] = 2;
    n = build_fix(buf, idx);
    r = pal_check_splash(ch1, 4, 1, buf, n);
    check(r.err == PC_OK, "t-palcheck: fixture with a System-colour pixel is PC_OK");
}

int main() {
    palette_checks();
    system_checks();
    art_checks();
    fixture_checks();

    // The three era palettes' compiled-record hashes (D216).
    LookPalette ch1, ch2, ch3;
    if (pal_parse_file("data/pal/ch1.kpal", &ch1)) std::printf("HASH pal.ch1 %016llx\n", (unsigned long long)pal_record_hash(ch1));
    if (pal_parse_file("data/pal/ch2.kpal", &ch2)) std::printf("HASH pal.ch2 %016llx\n", (unsigned long long)pal_record_hash(ch2));
    if (pal_parse_file("data/pal/ch3.kpal", &ch3)) std::printf("HASH pal.ch3 %016llx\n", (unsigned long long)pal_record_hash(ch3));

    std::printf("t-palcheck checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-palcheck\n" : "PASS t-palcheck\n");
    return g_fail ? 1 : 0;
}
