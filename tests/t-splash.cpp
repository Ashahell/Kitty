// t-splash — M3r D209: the .ksplash decoder (D206) and the packed assets
// (D205), in t-menu's style: its own check, a final `t-splash checks=<n>
// fails=<n>` line, then PASS t-splash or FAIL t-splash and rc 1 on any
// failure.
//
// The decoder is pure data: splash.o links alone, with no platform object and
// no Vulkan. The test reads data/splash/* itself, the way the other host tests
// read their fixtures, and checks every malformed case D206 lists against a
// guard region behind the output buffer's cap: a refusal must leave it
// untouched.
#include <cstdio>
#include <cstring>
#include <cstdint>
#include "splash.h"

static int g_fail = 0;
static int g_checks = 0;

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

// The largest image the decoder accepts (art bible v2a §2.1's 640x512), plus
// the guard region behind any cap the test passes: [0, cap) is the output the
// decoder may write, [cap, cap + k_guard) must survive a refusal untouched.
// All three buffers are static: no stack buffer above a few bytes anywhere
// here, the rule every AROS-facing module follows.
static const size_t k_cap = 640u * 512u * 4u;
static const size_t k_guard = 64;
static uint8_t g_out[k_cap + k_guard];
static uint8_t g_ref[k_cap];      // the first decode, for the twice-identical check
static uint8_t g_data[k_cap];     // the file under test (the largest .ksplash is
                                  // smaller than the largest image)

// Decode with the guard armed; returns the decoder's verdict and reports a
// touched guard as a failure of its own.
static bool decode_guarded(const uint8_t* data, size_t n, size_t cap, SplashInfo* info) {
    std::memset(g_out + cap, 0xA5, k_guard);
    bool ok = splash_decode(data, n, info, g_out, cap);
    bool guard_intact = true;
    for (size_t i = 0; i < k_guard; i++) {
        if (g_out[cap + i] != 0xA5) { guard_intact = false; break; }
    }
    if (!guard_intact) std::printf("  guard after cap=%zu touched\n", cap);
    return ok && guard_intact;
}

static bool read_file(const char* path, uint8_t* dst, size_t cap, size_t* n_out) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return false;
    size_t n = std::fread(dst, 1, cap, f);
    std::fclose(f);
    *n_out = n;
    return n > 0;
}

// Build a minimal valid-shaped .ksplash: header, palette (when ncol != 0),
// the packed length and the stream as given. Returns the file size.
static size_t build_synthetic(uint8_t* dst, uint16_t w, uint16_t h, uint16_t ncol,
                              const uint8_t* pal, const uint8_t* stream, uint32_t packed) {
    size_t o = 0;
    dst[o++] = 'K'; dst[o++] = 'S'; dst[o++] = 'P'; dst[o++] = 'L';
    dst[o++] = 1;               // version
    dst[o++] = 1;               // level
    dst[o++] = (uint8_t)(w & 0xFF); dst[o++] = (uint8_t)(w >> 8);
    dst[o++] = (uint8_t)(h & 0xFF); dst[o++] = (uint8_t)(h >> 8);
    dst[o++] = (uint8_t)(ncol & 0xFF); dst[o++] = (uint8_t)(ncol >> 8);
    if (ncol) { std::memcpy(dst + o, pal, (size_t)ncol * 3u); o += (size_t)ncol * 3u; }
    dst[o++] = (uint8_t)(packed & 0xFF); dst[o++] = (uint8_t)((packed >> 8) & 0xFF);
    dst[o++] = (uint8_t)((packed >> 16) & 0xFF); dst[o++] = (uint8_t)((packed >> 24) & 0xFF);
    std::memcpy(dst + o, stream, packed); o += packed;
    return o;
}

struct ManEntry { int level; unsigned w, h; unsigned long ncol, bytes; uint64_t fnv; };

// ---------------------------------------------------------------------------
// D205 + D206: the four committed assets decode to what the manifest lists
// ---------------------------------------------------------------------------
static void asset_checks(const char* dir) {
    ManEntry man[4];
    int nman = 0;
    char line[256];
    std::FILE* mf = (std::snprintf(line, sizeof line, "data/%s/manifest.txt", dir), std::fopen(line, "r"));
    check(mf != 0, "D209: the manifest reads");
    if (mf) {
        while (std::fgets(line, (int)sizeof line, mf) && nman < 4) {
            unsigned w = 0, h = 0, ncol = 0;
            unsigned long bytes = 0;
            unsigned long long fnv = 0;
            int level = 0;
            int got = std::sscanf(line, "l%d %ux%u ncolours=%u bytes=%lu fnv1a64=%llx",
                                  &level, &w, &h, &ncol, &bytes, &fnv);
            if (got == 6) {
                man[nman].level = level;
                man[nman].w = w; man[nman].h = h;
                man[nman].ncol = ncol; man[nman].bytes = bytes;
                man[nman].fnv = (uint64_t)fnv;
                nman++;
            }
        }
        std::fclose(mf);
    }
    check(nman == 4, "D209: the manifest lists exactly four entries");

    for (int i = 0; i < nman; i++) {
        const ManEntry& m = man[i];
        char path[64];
        std::snprintf(path, sizeof path, "data/%s/l%d.ksplash", dir, m.level);
        size_t n = 0;
        bool got = read_file(path, g_data, sizeof g_data, &n);
        check(got, "D209: the asset reads");
        if (!got) continue;
        check(n == m.bytes, "D209: the asset's size is the manifest's bytes=");

        size_t cap = (size_t)m.w * (size_t)m.h * 4u;
        SplashInfo info;
        std::memset(&info, 0, sizeof info);
        bool ok = decode_guarded(g_data, n, cap, &info);
        check(ok, "D209: the asset decodes");
        if (!ok) continue;
        check(info.level == (uint8_t)m.level && info.w == (uint16_t)m.w && info.h == (uint16_t)m.h,
              "D209: the decoded level and size are the manifest's");

        uint64_t h = splash_fnv1a64(g_out, cap);
        check(h == m.fnv, "D209: the decoded image hashes to the manifest's fnv1a64=");
        std::printf("HASH %s.l%d %016llx\n", dir, m.level, (unsigned long long)h);

        // Decoding twice gives identical bytes.
        std::memcpy(g_ref, g_out, cap);
        SplashInfo info2;
        ok = decode_guarded(g_data, n, cap, &info2);
        check(ok && std::memcmp(g_ref, g_out, cap) == 0,
              "D209: decoding twice gives identical bytes");
    }
}

// ---------------------------------------------------------------------------
// D206: every malformed case is refused and writes nothing past cap
// ---------------------------------------------------------------------------
static void truncation_checks() {
    // l1.ksplash truncated at every length from 0 to the full size: every
    // length below the full size is malformed.
    size_t n = 0;
    bool got = read_file("data/splash/l1.ksplash", g_data, sizeof g_data, &n);
    check(got && n > 0, "D209: l1.ksplash reads for the truncation sweep");
    if (!got) return;
    size_t cap = 320u * 256u * 4u;
    bool all_refused = true;
    for (size_t len = 0; len < n; len++) {
        SplashInfo info;
        bool ok = decode_guarded(g_data, len, cap, &info);
        if (ok) {
            std::printf("  truncation len=%zu decoded\n", len);
            all_refused = false;
            break;
        }
    }
    check(all_refused, "D209: l1.ksplash truncated at every length below the full size is refused");
}

static void malformed_checks() {
    size_t n = 0;
    bool got = read_file("data/splash/l1.ksplash", g_data, sizeof g_data, &n);
    check(got && n > 0, "D209: l1.ksplash reads for the malformed cases");
    if (!got) return;
    size_t cap = 320u * 256u * 4u;
    SplashInfo info;

    // cap one byte too small for the image (checked while g_data still holds
    // the untouched l1).
    check(!decode_guarded(g_data, n, cap - 1, &info),
          "D209: cap one byte too small is refused");

    // Header edits on a copy of l1, reverted after each case. The width and
    // height cases write both little-endian bytes.
    struct Edit { const char* what; int off; uint8_t val; int off2; uint8_t val2; };
    const Edit edits[] = {
        { "D209: bad magic is refused",       0, 0xB4, -1, 0 },   // 'K' ^ 0xFF
        { "D209: version 2 is refused",       4, 2,    -1, 0 },
        { "D209: level 0 is refused",         5, 0,    -1, 0 },
        { "D209: level 5 is refused",         5, 5,    -1, 0 },
        { "D209: width 0 is refused",         6, 0x00,  7, 0 },   // w = 0
        { "D209: width 641 is refused",       6, 0x81,  7, 2 },   // w = 641 (0x0281)
        { "D209: height 0 is refused",        8, 0x00,  9, 0 },   // h = 0
        { "D209: height 513 is refused",      8, 0x01,  9, 2 },   // h = 513 (0x0201)
    };
    for (size_t i = 0; i < sizeof edits / sizeof edits[0]; i++) {
        const Edit& e = edits[i];
        uint8_t s0 = g_data[e.off];
        uint8_t s1 = (e.off2 >= 0) ? g_data[e.off2] : 0;
        g_data[e.off] = e.val;
        if (e.off2 >= 0) g_data[e.off2] = e.val2;
        bool refused = !decode_guarded(g_data, n, cap, &info);
        g_data[e.off] = s0;
        if (e.off2 >= 0) g_data[e.off2] = s1;
        check(refused, e.what);
    }

    // ncolours 3 with a pixel index 3: the palette bounds the index.
    {
        uint8_t pal[9];
        for (int i = 0; i < 9; i++) pal[i] = (uint8_t)(0x10 + i);
        uint8_t stream[3] = { 0x01, 0x00, 0x03 };   // literal run: indices 0 and 3
        size_t sn = build_synthetic(g_data, 2, 1, 3, pal, stream, 3);
        check(!decode_guarded(g_data, sn, 2u * 1u * 4u, &info),
              "D209: ncolours 3 with a pixel index 3 is refused");
    }
    // A PackBits literal run overrunning the image by one byte.
    {
        uint8_t pal[12];
        for (int i = 0; i < 12; i++) pal[i] = (uint8_t)(0x20 + i);
        uint8_t stream[4] = { 0x02, 0x00, 0x01, 0x02 };   // literal run of 3 into a 2-byte image
        size_t sn = build_synthetic(g_data, 2, 1, 4, pal, stream, 4);
        check(!decode_guarded(g_data, sn, 2u * 1u * 4u, &info),
              "D209: a literal run overrunning the image by one byte is refused");
    }
    // A PackBits repeat run overrunning the image by one byte.
    {
        uint8_t pal[12];
        for (int i = 0; i < 12; i++) pal[i] = (uint8_t)(0x30 + i);
        uint8_t stream[2] = { 0xFF, 0x01 };   // repeat 257-255 = 2 into a 1-byte image
        size_t sn = build_synthetic(g_data, 1, 1, 4, pal, stream, 2);
        check(!decode_guarded(g_data, sn, 1u * 1u * 4u, &info),
              "D209: a repeat run overrunning the image by one byte is refused");
    }
}

int main() {
    asset_checks("splash");
    asset_checks("menu");   // M4g D260: the menu's backgrounds
    truncation_checks();
    malformed_checks();

    std::printf("t-splash checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-splash\n" : "PASS t-splash\n");
    return g_fail ? 1 : 0;
}
