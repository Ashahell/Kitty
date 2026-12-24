// t-assets — M3s D215: the .kskin loader (D210) and the built-in "Process 1"
// placeholder (D211), in t-splash's style: its own check, a final
// `t-assets checks=<n> fails=<n>` line, then PASS t-assets or FAIL t-assets
// and rc 1 on any failure.
//
// The loader and the placeholder are pure data: assets.o and placeholder.o
// link alone, with no platform object and no Vulkan. The test reads the two
// committed packages itself, the way the other host tests read their
// fixtures, and checks every malformed case D215 lists: a refusal must leave
// the current skin as it was (compared by pointer, since the placeholder and
// a loaded process1.kskin hold the same geometry and only the slot differs).
#include <cstdio>
#include <cstring>
#include "assets.h"

static int g_fail = 0;
static int g_checks = 0;

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

// The committed packages: the placeholder (16896 bytes: 24 header + two
// meshes of 8 + 36*216 + 2*324 + 8 hash) and its --tall variant. The work
// buffers hold a copy each plus room for the edits and the appended byte.
static const size_t k_p1_size = 24 + 2 * (8 + 36 * 216 + 2 * 324) + 8;
static u8 g_p1[k_p1_size + 64];      // data/skins/process1.kskin
static u8 g_tall[k_p1_size + 64];    // tests/skins/tall.kskin
static u8 g_work[k_p1_size + 64];    // the edited copy a case runs on

static bool read_file(const char* path, u8* dst, size_t cap, size_t* n_out) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return false;
    size_t n = std::fread(dst, 1, cap, f);
    std::fclose(f);
    *n_out = n;
    return n > 0;
}

// A float compared by its bit pattern (the loader stores exact patterns).
static bool f_bits(float x, float y) {
    u32 a, b;
    std::memcpy(&a, &x, 4);
    std::memcpy(&b, &y, 4);
    return a == b;
}

// One vertex, field by field (the struct's padding is never compared).
static bool vert_eq(const AsVert& a, const AsVert& b) {
    return std::memcmp(&a.p, &b.p, sizeof a.p) == 0 &&
           std::memcmp(&a.q, &b.q, sizeof a.q) == 0 &&
           a.pal_off == b.pal_off && a.shade == b.shade &&
           std::memcmp(&a.uv, &b.uv, sizeof a.uv) == 0;
}

// The trailing FNV-1a the file carries, printed as its HASH line.
static void print_hash(const char* what, const u8* f, size_t n) {
    u64 h = 0;
    for (int i = 7; i >= 0; i--) h = (h << 8) | (u64)f[n - 8 + i];
    std::printf("HASH %s %016llx\n", what, (unsigned long long)h);
}

// Re-write the 8-byte hash over [0, body) so the field check, not the hash,
// is what a case fails on.
static void fix_hash(u8* f, size_t body) {
    u64 h = as_fnv1a64(f, body);
    for (int i = 0; i < 8; i++) f[body + i] = (u8)(h >> (8 * i));
}

// The placeholder's mesh 1, captured before any skin loads: the pointer into
// placeholder.o's statics stays valid for the whole run.
static const AsMesh* g_ph1 = 0;
static const AsMesh* g_ph2 = 0;

// ---------------------------------------------------------------------------
// D211: the placeholder is current before any skin loads
// ---------------------------------------------------------------------------
static void placeholder_checks() {
    Assets& as = as_instance();
    const AsMesh* m1 = as_get(as, 1);
    const AsMesh* m2 = as_get(as, 2);
    check(m1 != 0 && m2 != 0, "D215: the placeholder holds meshes 1 and 2");
    check(as_get(as, 3) == 0, "D215: the placeholder has no mesh 3");
    if (m1 && m2) {
        check(m1->id == 1 && m2->id == 2, "D215: the placeholder mesh ids are 1 and 2");
        check(m1->nv == 216 && m1->ni == 324, "D215: mesh 1 is 216 vertices and 324 indices");
        check(m2->nv == 216 && m2->ni == 324, "D215: mesh 2 is 216 vertices and 324 indices");
        g_ph1 = m1;
        g_ph2 = m2;
    }
    check(std::strcmp(as_skin_name(as), "Process 1") == 0,
          "D215: the placeholder's name is Process 1");
    check(as_mesh_count(as) == 2, "D215: the placeholder holds two meshes");
    // The reason strings S-bad logs.
    check(std::strcmp(as_err_name(AS_TRUNC), "trunc") == 0 &&
          std::strcmp(as_err_name(AS_MAGIC), "magic") == 0 &&
          std::strcmp(as_err_name(AS_HASH), "hash") == 0 &&
          std::strcmp(as_err_name(AS_MISSING), "missing") == 0,
          "D215: as_err_name names the errors");
}

// ---------------------------------------------------------------------------
// D210/D211: data/skins/process1.kskin loads to the placeholder, bit for bit
// ---------------------------------------------------------------------------
static void process1_checks() {
    Assets& as = as_instance();
    size_t n = 0;
    check(read_file("data/skins/process1.kskin", g_p1, sizeof g_p1, &n),
          "D215: data/skins/process1.kskin reads");
    if (n != k_p1_size) {
        check(false, "D215: process1.kskin is the placeholder package's size");
        return;
    }
    check(true, "D215: process1.kskin is the placeholder package's size");
    print_hash("skin.process1", g_p1, n);
    check(!as_skinned(as), "D292: the placeholder is no loaded skin");
    check(as_load(as, g_p1, n) == AS_OK, "D215: process1.kskin loads");
    as_skin_swap(as);
    as_room_load(as);
    check(as_skinned(as), "D292: a skin that is current is");
    const AsMesh* m1 = as_get(as, 1);
    const AsMesh* m2 = as_get(as, 2);
    check(m1 != 0 && m2 != 0, "D215: the loaded skin holds meshes 1 and 2");
    if (!m1 || !m2 || !g_ph1 || !g_ph2) return;
    check(m1->id == g_ph1->id && m2->id == g_ph2->id &&
          m1->nv == g_ph1->nv && m1->ni == g_ph1->ni &&
          m2->nv == g_ph2->nv && m2->ni == g_ph2->ni,
          "D215: the loaded meshes keep the placeholder's ids and counts");
    bool v_ok = true, i_ok = true;
    for (u32 k = 0; k < m1->nv && v_ok; k++)
        if (!vert_eq(m1->v[k], g_ph1->v[k])) v_ok = false;
    for (u32 k = 0; k < m2->nv && v_ok; k++)
        if (!vert_eq(m2->v[k], g_ph2->v[k])) v_ok = false;
    for (u32 k = 0; k < m1->ni && i_ok; k++)
        if (m1->idx[k] != g_ph1->idx[k]) i_ok = false;
    for (u32 k = 0; k < m2->ni && i_ok; k++)
        if (m2->idx[k] != g_ph2->idx[k]) i_ok = false;
    check(v_ok, "D215: the loaded vertices equal the placeholder's, bit for bit");
    check(i_ok, "D215: the loaded indices equal the placeholder's");
    check(std::strcmp(as_skin_name(as), "Process 1") == 0,
          "D215: the loaded skin's name is Process 1");
}

// ---------------------------------------------------------------------------
// D212: tests/skins/tall.kskin is the placeholder with p[2] and q[2] x 1.25
// ---------------------------------------------------------------------------
static void tall_checks() {
    Assets& as = as_instance();
    size_t n = 0;
    check(read_file("tests/skins/tall.kskin", g_tall, sizeof g_tall, &n),
          "D215: tests/skins/tall.kskin reads");
    if (n != k_p1_size) {
        check(false, "D215: tall.kskin is the placeholder package's size");
        return;
    }
    check(true, "D215: tall.kskin is the placeholder package's size");
    print_hash("skin.tall", g_tall, n);
    check(as_load(as, g_tall, n) == AS_OK, "D215: tall.kskin loads");
    as_skin_swap(as);
    as_room_load(as);
    const AsMesh* m1 = as_get(as, 1);
    const AsMesh* m2 = as_get(as, 2);
    check(m1 != 0 && m2 != 0, "D215: the tall skin holds meshes 1 and 2");
    if (!m1 || !m2 || !g_ph1 || !g_ph2) return;
    check(std::strcmp(as_skin_name(as), "Tall test") == 0,
          "D215: the tall skin's name is Tall test");
    // p[2] and q[2] are the placeholder's times 1.25f; every other field is
    // equal bit for bit.
    bool ok = true;
    for (u32 k = 0; k < m1->nv && ok; k++) {
        const AsVert& a = m1->v[k];
        const AsVert& b = g_ph1->v[k];
        ok = f_bits(a.p[2], b.p[2] * 1.25f) && f_bits(a.q[2], b.q[2] * 1.25f);
        for (int c = 0; c < 3 && ok; c++) {
            if (c == 2) continue;
            ok = f_bits(a.p[c], b.p[c]) && f_bits(a.q[c], b.q[c]);
        }
        ok = ok && a.pal_off == b.pal_off && a.shade == b.shade &&
             f_bits(a.uv[0], b.uv[0]) && f_bits(a.uv[1], b.uv[1]);
    }
    for (u32 k = 0; k < m2->nv && ok; k++) {
        const AsVert& a = m2->v[k];
        const AsVert& b = g_ph2->v[k];
        ok = f_bits(a.p[2], b.p[2] * 1.25f) && f_bits(a.q[2], b.q[2] * 1.25f);
        for (int c = 0; c < 3 && ok; c++) {
            if (c == 2) continue;
            ok = f_bits(a.p[c], b.p[c]) && f_bits(a.q[c], b.q[c]);
        }
        ok = ok && a.pal_off == b.pal_off && a.shade == b.shade &&
             f_bits(a.uv[0], b.uv[0]) && f_bits(a.uv[1], b.uv[1]);
    }
    check(ok, "D215: the tall skin's p[2]/q[2] are the placeholder's x 1.25f, the rest equal");
    bool i_ok = true;
    for (u32 k = 0; k < m1->ni && i_ok; k++) i_ok = m1->idx[k] == g_ph1->idx[k];
    for (u32 k = 0; k < m2->ni && i_ok; k++) i_ok = m2->idx[k] == g_ph2->idx[k];
    check(i_ok, "D215: the tall skin keeps the placeholder's indices");
}

// ---------------------------------------------------------------------------
// D210: the swap rule and the failed-load rule
// ---------------------------------------------------------------------------
static void swap_checks() {
    Assets& as = as_instance();
    // Current: the tall skin (from tall_checks).
    const AsMesh* tl1 = as_get(as, 1);
    // The swap rule: a queued skin waits for the room load — as_get keeps
    // returning the current one until then.
    check(as_load(as, g_p1, k_p1_size) == AS_OK, "D215: the pending load succeeds");
    as_skin_swap(as);
    check(as_get(as, 1) == tl1, "D215: the queued skin waits for the room load");
    as_room_load(as);
    const AsMesh* m1 = as_get(as, 1);
    check(m1 != tl1 && m1 != 0 && g_ph1 != 0,
          "D215: the queued skin becomes current at the room load");
    if (m1 && g_ph1) {
        bool ok = true;
        for (u32 k = 0; k < m1->nv && ok; k++)
            ok = vert_eq(m1->v[k], g_ph1->v[k]);
        check(ok, "D215: the skin the room load made current is the queued one");
    }
    // A failed load leaves the current skin as it was, and a pending skin
    // loaded before it survives: current is the process1 skin, the pending
    // one the tall skin — distinguishable from the current by its p[2].
    const AsMesh* p1m = as_get(as, 1);
    check(as_load(as, g_tall, k_p1_size) == AS_OK, "D215: the tall pending load succeeds");
    std::memcpy(g_work, g_p1, k_p1_size);
    g_work[0] ^= 0xFF;
    check(as_load(as, g_work, k_p1_size) == AS_MAGIC, "D215: the bad load is refused");
    check(as_get(as, 1) == p1m, "D215: a failed load leaves the current skin");
    as_skin_swap(as);
    as_room_load(as);
    const AsMesh* m2 = as_get(as, 1);
    check(m2 != p1m && m2 != 0 && g_ph1 != 0,
          "D215: the queued skin survives the failed load");
    if (m2 && g_ph1) {
        bool ok = true;
        for (u32 k = 0; k < m2->nv && ok; k++)
            ok = f_bits(m2->v[k].p[2], g_ph1->v[k].p[2] * 1.25f);
        check(ok, "D215: the skin the room load made current is the tall one");
    }
    // A failed load with an empty pending slot queues nothing: the swap and
    // the room load change nothing.
    const AsMesh* before = as_get(as, 1);
    std::memcpy(g_work, g_p1, k_p1_size);
    g_work[4] = 2;
    check(as_load(as, g_work, k_p1_size) == AS_VERSION, "D215: the version case is refused");
    check(as_get(as, 1) == before, "D215: a failed load with an empty pending leaves the current");
    as_skin_swap(as);
    as_room_load(as);
    check(as_get(as, 1) == before, "D215: nothing queued, nothing swapped");
}

// ---------------------------------------------------------------------------
// D210/D215: every malformed case returns its error and leaves the current
// ---------------------------------------------------------------------------
static void malformed_checks() {
    Assets& as = as_instance();
    const AsMesh* tm = as_get(as, 1);   // current: the process1 skin
    size_t n = k_p1_size;

    // Truncation at every length from 0 to the full size: AS_TRUNC or
    // AS_HASH, never AS_OK.
    bool trunc_ok = true;
    for (size_t len = 0; len < n && trunc_ok; len++) {
        AsErr e = as_load(as, g_p1, len);
        if (e == AS_OK || (e != AS_TRUNC && e != AS_HASH)) {
            std::printf("  truncation len=%zu gave %s\n", len, as_err_name(e));
            trunc_ok = false;
        }
    }
    check(trunc_ok, "D215: process1.kskin truncated at every length is refused");
    check(as_get(as, 1) == tm, "D215: the truncation sweep leaves the current skin");

    // Each case edits a copy of process1.kskin; the hash-fixed cases re-write
    // the hash so the field check is what fails.
    struct Edit { const char* what; AsErr want; size_t off; u8 v0, v1; bool fix; };
    const Edit edits[] = {
        { "D215: bad magic is refused",            AS_MAGIC,   0,    0xB4, 0,   false },
        { "D215: version 2 is refused",            AS_VERSION, 4,    2,    0,   false },
        { "D215: mesh count 0 is refused",         AS_COUNT,   6,    0,    0,   false },
        { "D215: mesh count 17 is refused",        AS_COUNT,   6,    17,   0,   false },
        { "D215: nv 0 is refused",                 AS_COUNT,   26,   0,    0,   false },
        { "D215: nv 1025 is refused",              AS_COUNT,   26,   0x01, 4,   false },
        { "D215: ni 325 is refused",               AS_COUNT,   28,   0x45, 1,   false },
        { "D215: an index equal to nv is refused", AS_INDEX,   7808, 0xD8, 0,   false },
        { "D215: a NaN coordinate is refused",     AS_FLOAT,   32,   0x00, 0,   true  },
        { "D215: a 5.0 coordinate is refused",     AS_FLOAT,   32,   0x00, 0,   true  },
        { "D215: two meshes with the same id are refused", AS_DUP, 8456, 1, 0, false },
    };
    // The NaN and 5.0 cases write their four bytes below, then fix the hash.
    static const u8 k_nan[4]   = { 0x00, 0x00, 0xC0, 0x7F };   // 0x7FC00000
    static const u8 k_five[4]  = { 0x00, 0x00, 0xA0, 0x40 };   // 0x40A00000
    for (size_t i = 0; i < sizeof edits / sizeof edits[0]; i++) {
        const Edit& e = edits[i];
        std::memcpy(g_work, g_p1, n);
        if (i == 8) { std::memcpy(g_work + e.off, k_nan, 4); }
        else if (i == 9) { std::memcpy(g_work + e.off, k_five, 4); }
        else { g_work[e.off] = e.v0; if (e.v1) g_work[e.off + 1] = e.v1; }
        if (e.fix) fix_hash(g_work, n - 8);
        AsErr got = as_load(as, g_work, n);
        if (got != e.want)
            std::printf("  %s gave %s\n", e.what, as_err_name(got));
        check(got == e.want, e.what);
        check(as_get(as, 1) == tm, "D215: a refused load leaves the current skin");
    }

    // A flipped hash byte: the record is untouched otherwise, so the hash is
    // the only thing that fails.
    std::memcpy(g_work, g_p1, n);
    g_work[n - 1] ^= 0xFF;
    check(as_load(as, g_work, n) == AS_HASH, "D215: a flipped hash byte is refused");
    check(as_get(as, 1) == tm, "D215: the hash case leaves the current skin");

    // One byte of trailing data.
    std::memcpy(g_work, g_p1, n);
    g_work[n] = 0x00;
    check(as_load(as, g_work, n + 1) == AS_TRAIL, "D215: one trailing byte is refused");
    check(as_get(as, 1) == tm, "D215: the trailing case leaves the current skin");

    // A skin with only mesh id 1: the count drops to 1, mesh 2 is cut, and
    // the hash is re-written over what is left.
    std::memcpy(g_work, g_p1, n);
    g_work[6] = 1;
    g_work[7] = 0;
    size_t body = 24 + 8 + 36 * 216 + 2 * 324;   // the end of mesh 1
    fix_hash(g_work, body);
    check(as_load(as, g_work, body + 8) == AS_MISSING, "D215: a skin with only mesh id 1 is refused");
    check(as_get(as, 1) == tm, "D215: the missing case leaves the current skin");
}

int main() {
    placeholder_checks();
    process1_checks();
    tall_checks();
    swap_checks();
    malformed_checks();

    std::printf("t-assets checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-assets\n" : "PASS t-assets\n");
    return g_fail ? 1 : 0;
}
