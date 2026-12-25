// t-save — M3a D109 and M3b D111-D114. The codec refuses every non-canonical
// file, the two-slot policy always keeps the newest valid generation, and a
// load never fills Progress partially. The file cases run under
// build/m3b/scratch/<case>/ with no shell: every directory is made with
// pl_make_dir and every leftover file is removed with pl_delete_file.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <ctime>
#include "sim_types.h"
#include "save.h"

// The test supplies its own tiny platform file layer, so t-save is also a
// self-contained AROS cross-build object (D110). The contract is the same as
// platform/linux and platform/aros: pl_read_file allocates, plat_free releases.
// pl_make_dir/pl_delete_file come from the real fs.cpp (linux on the host,
// aros in aros-m3a), which is what D114 verifies.
struct Plat { int unused; };

bool pl_read_file(Plat&, const char* path, Buf* out) {
    if (!path || !out) return false;
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return false;
    if (std::fseek(f, 0, SEEK_END) != 0) { std::fclose(f); return false; }
    long sz = std::ftell(f);
    if (sz < 0) { std::fclose(f); return false; }
    std::rewind(f);
    u8* d = (u8*)std::malloc((size_t)sz ? (size_t)sz : 1u);
    if (!d) { std::fclose(f); return false; }
    size_t got = std::fread(d, 1, (size_t)sz, f);
    std::fclose(f);
    out->data = d;
    out->n = got;
    out->cap = got;
    return got == (size_t)sz;
}

bool pl_write_file(Plat&, const char* path, const void* data, size_t n) {
    if (!path) return false;
    std::FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    size_t put = std::fwrite(data, 1, n, f);
    std::fclose(f);
    return put == n;
}

void plat_free(void* p) { std::free(p); }

static Plat g_plat;

static int g_fail = 0;
static int g_checks = 0;

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

static Progress mk(u64 flags, u32 stripes, u32 authors) {
    Progress p;
    p.flags = flags;
    p.stripes = stripes;
    p.authors = authors;
    return p;
}

static bool same(const Progress& a, const Progress& b) {
    return a.flags == b.flags && a.stripes == b.stripes && a.authors == b.authors;
}

static u64 fnv(const char* p, u32 n) {
    u64 h = FNV_OFFSET;
    for (u32 i = 0; i < n; i++) {
        h ^= (u64)(u8)p[i];
        h *= FNV_PRIME;
    }
    return h;
}

static void app(char* b, u32* p, const char* s) {
    while (*s) b[(*p)++] = *s++;
}

static void app_hex(char* b, u32* p, u64 v) {
    static const char hx[] = "0123456789abcdef";
    for (u32 i = 0; i < 16; i++) b[(*p)++] = hx[(v >> ((15u - i) * 4u)) & 0xFu];
}

// Build a six-line file with arbitrary (possibly invalid) field spellings.
// The sum is always recomputed over the raw bytes, so a refusal case fails for
// the field under test and not by accident on a bad checksum.
static u32 build_file(char* out, u32 cap, const char* magic, const char* gen,
                      const char* flags, const char* stripes, const char* authors) {
    u32 p = 0;
    app(out, &p, magic); out[p++] = '\n';
    app(out, &p, "gen "); app(out, &p, gen); out[p++] = '\n';
    app(out, &p, "flags "); app(out, &p, flags); out[p++] = '\n';
    app(out, &p, "stripes "); app(out, &p, stripes); out[p++] = '\n';
    app(out, &p, "authors "); app(out, &p, authors); out[p++] = '\n';
    u64 sum = fnv(out, p);
    app(out, &p, "sum "); app_hex(out, &p, sum); out[p++] = '\n';
    if (p > cap) return 0;
    return p;
}

// --- scratch roots (D114): build/m3b/scratch/<case>/ ------------------------
static const char* k_scratch = "build/m3b/scratch";

static bool join2(char* out, u32 cap, const char* a, const char* b) {
    u32 p = 0;
    while (*a) { if (p + 1u >= cap) return false; out[p++] = *a++; }
    while (*b) { if (p + 1u >= cap) return false; out[p++] = *b++; }
    out[p] = 0;
    return true;
}

static bool case_root(char* out, u32 cap, const char* name) {
    if (!join2(out, cap, k_scratch, "/")) return false;
    u32 n = (u32)std::strlen(out);
    return join2(out + n, cap - n, name, "");
}

// Best effort: the D111 calls are under test separately, and a planted fs that
// treats an existing directory as failure must not stop the case from running.
static void mkdir_path(const char* path) {
    char tmp[400];
    u32 n = (u32)std::strlen(path);
    if (n == 0 || n >= sizeof tmp) return;
    std::memcpy(tmp, path, n + 1);
    for (u32 i = 1; i <= n; i++) {
        if (tmp[i] == '/' || tmp[i] == 0) {
            char c = tmp[i];
            tmp[i] = 0;
            pl_make_dir(g_plat, tmp);
            tmp[i] = c;
        }
    }
}

static bool slot_file(char* out, u32 cap, const char* root, const char* name) {
    char rel[64];
    if (!join2(rel, sizeof rel, "Saves/Kitty/v1/", name)) return false;
    char mid[80];
    if (!join2(mid, sizeof mid, "/", rel)) return false;
    return join2(out, cap, root, mid);
}

static bool read_path(const char* path, char* out, u32 cap, u32* n) {
    Buf b;
    b.data = 0; b.n = 0; b.cap = 0;
    if (!pl_read_file(g_plat, path, &b)) return false;
    if (b.n > cap) { if (b.data) plat_free(b.data); return false; }
    if (b.n) std::memcpy(out, b.data, b.n);
    *n = (u32)b.n;
    if (b.data) plat_free(b.data);
    return true;
}

static bool read_slot_file(const char* root, const char* name, char* out, u32 cap, u32* n) {
    char path[400];
    if (!slot_file(path, sizeof path, root, name)) return false;
    return read_path(path, out, cap, n);
}

static bool write_slot_file(const char* root, const char* name, const char* data, u32 n) {
    char path[400];
    if (!slot_file(path, sizeof path, root, name)) return false;
    return pl_write_file(g_plat, path, data, n);
}

static bool file_exists(const char* path) {
    char buf[8];
    u32 n = 0;
    return read_path(path, buf, sizeof buf, &n);
}

static bool dir_exists(const char* dir) {
    char probe[400];
    if (!join2(probe, sizeof probe, dir, "/.t-save-probe")) return false;
    const char one = 'x';
    bool ok = pl_write_file(g_plat, probe, &one, 1);
    if (ok) pl_delete_file(g_plat, probe);
    return ok;
}

static void clear_slots(const char* root) {
    char path[400];
    if (slot_file(path, sizeof path, root, "progress.a")) pl_delete_file(g_plat, path);
    if (slot_file(path, sizeof path, root, "progress.b")) pl_delete_file(g_plat, path);
}

// Each run gets an empty case directory of its own: scratch/<case>/-<k>, with
// k seeded from the wall clock so successive runs (and the plant rebuilds) do
// not have to walk every directory an earlier run left behind. The tree under
// it is then made level by level by pl_make_dir, so "the first save creates
// the three levels" is a real claim on every run, not just the first.
static bool fresh_run(char* out, u32 cap, const char* base) {
    mkdir_path(base);
    u32 seed = (u32)std::time(0) % 1000000u;
    for (u32 t = 0; t < 4096u; t++) {
        u32 k = seed + t + 1u;
        char tag[16];
        u32 p = 0;
        char dig[10];
        u32 d = 0;
        u32 v = k;
        tag[p++] = '-';
        do { dig[d++] = (char)('0' + (v % 10u)); v /= 10u; } while (v);
        while (d) tag[p++] = dig[--d];
        tag[p] = 0;
        char cand[400];
        if (!join2(cand, sizeof cand, base, tag)) return false;
        if (!dir_exists(cand)) {
            if (!join2(out, cap, cand, "")) return false;
            mkdir_path(out);
            clear_slots(out);
            return true;
        }
    }
    return false;
}

static bool prep(char* root, u32 cap, const char* name) {
    char base[400];
    if (!case_root(base, sizeof base, name)) return false;
    if (fresh_run(root, cap, base)) return true;
    // Never leave a caller with an uninitialised path: fall back to the case
    // directory itself (the checks may then fail, but nothing is written to a
    // garbage path).
    u32 i = 0;
    while (base[i] && i + 1u < cap) { root[i] = base[i]; i++; }
    root[i] = 0;
    return false;
}

static bool make_tree(const char* root) {
    char dir[400];
    if (!join2(dir, sizeof dir, root, "/Saves/Kitty/v1")) return false;
    mkdir_path(dir);
    return dir_exists(dir);
}

static bool decode_file(const char* root, const char* name, Progress* p, u32* gen) {
    char buf[SV_MAX_BYTES];
    u32 n = 0;
    if (!read_slot_file(root, name, buf, sizeof buf, &n)) return false;
    return sv_decode(buf, n, p, gen) == 0;
}

static void refuses(const char* what, const char* buf, u32 n, u32 line) {
    Progress sentinel = mk(0xA5A5A5A5A5A5A5A5ull, 0xDEADBEEFu, 0xFEEDFACEu);
    Progress got = sentinel;
    u32 gen = 0x12345678u;
    u32 rc = sv_decode(buf, n, &got, &gen);
    check(rc == line, what);
    check(same(got, sentinel) && gen == 0x12345678u,
          "D109 decode: a refused file never writes Progress or gen");
    if (rc != line)
        std::printf("  %s: got line %u want %u\n", what, rc, line);
}

int main() {
    Progress p = mk(0x0123456789abcdefull, 305419896u, 2596069104u);
    char canonical[SV_MAX_BYTES];
    u32 clen = sv_encode(p, 42, canonical, sizeof canonical);
    check(clen > 0, "D109 encode: a valid Progress encodes");

    // --- D330: lives in stripes' top byte; Frederick's bits stay -------------
    {
        Progress q = mk(7, 5, 1);
        check(lives_left(q) == 9, "D330: a save from before has nine lives");
        for (u32 n = 0; n <= 12; n++) {
            lives_set(q, n);
            check(lives_left(q) == (n < 9 ? n : 9) && (q.stripes & 0xFFFFFFu) == 5 && q.flags == 7 && q.authors == 1, "D330: set, and nothing else moves");
        }
        q.stripes = 0xFF000005u;
        check(lives_left(q) == 0, "D330: a wrong count is none, not many");
    }

    // --- round trip and canonical shape ------------------------------------
    {
        Progress q = mk(0, 0, 0);
        u32 gen = 0;
        check(sv_decode(canonical, clen, &q, &gen) == 0,
              "D109 round trip: decode accepts what encode wrote");
        check(same(p, q) && gen == 42, "D109 round trip: every field and gen survive");
        check(clen >= 6 && std::memcmp(canonical, "KSAVE 1\ngen 42\nflags ", 20) == 0,
              "D109 format: line order and lowercase hex are canonical");
        check(canonical[clen - 1] == '\n', "D109 format: the sixth line ends in LF");
        char small[8];
        check(sv_encode(p, 42, small, (u32)sizeof small) == 0,
              "D109 encode: a short buffer is refused");
        Progress q2 = mk(0, 0, 0);
        u32 g2 = 0;
        check(sv_decode(canonical, clen - 1, &q2, &g2) == 6,
              "D109 decode: a missing final LF is refused on line 6");
    }

    // --- every refusal, one case each --------------------------------------
    {
        char b[SV_MAX_BYTES + 32];
        refuses("D109 decode: bad magic is refused on line 1",
                b, build_file(b, sizeof b, "KSAVE 2", "5", "0123456789abcdef",
                              "1", "2"), 1);
        refuses("D109 decode: leading zero gen is refused on line 2",
                b, build_file(b, sizeof b, "KSAVE 1", "05", "0123456789abcdef",
                              "1", "2"), 2);
        refuses("D109 decode: out-of-range gen is refused on line 2",
                b, build_file(b, sizeof b, "KSAVE 1", "4294967296", "0123456789abcdef",
                              "1", "2"), 2);
        refuses("D109 decode: non-decimal gen is refused on line 2",
                b, build_file(b, sizeof b, "KSAVE 1", "5x", "0123456789abcdef",
                              "1", "2"), 2);
        refuses("D109 decode: upper-case flags are refused on line 3",
                b, build_file(b, sizeof b, "KSAVE 1", "5", "0123456789ABCDEF",
                              "1", "2"), 3);
        refuses("D109 decode: a short flags field is refused on line 3",
                b, build_file(b, sizeof b, "KSAVE 1", "5", "1234",
                              "1", "2"), 3);
        refuses("D109 decode: leading zero stripes is refused on line 4",
                b, build_file(b, sizeof b, "KSAVE 1", "5", "0123456789abcdef",
                              "01", "2"), 4);
        refuses("D109 decode: out-of-range stripes is refused on line 4",
                b, build_file(b, sizeof b, "KSAVE 1", "5", "0123456789abcdef",
                              "4294967296", "2"), 4);
        refuses("D109 decode: leading zero authors is refused on line 5",
                b, build_file(b, sizeof b, "KSAVE 1", "5", "0123456789abcdef",
                              "1", "02"), 5);
        // CR in a line, with a recomputed sum so only the CR is wrong
        refuses("D109 decode: CR in a line is refused on that line",
                b, build_file(b, sizeof b, "KSAVE 1", "5\r", "0123456789abcdef",
                              "1", "2"), 2);

        // bad sum: canonical text with one sum digit changed
        char bad[SV_MAX_BYTES];
        std::memcpy(bad, canonical, clen);
        u32 sum_at = clen - 17;   // first hex digit after "sum "
        bad[sum_at] = (bad[sum_at] == '0') ? '1' : '0';
        refuses("D109 decode: a bad sum is refused on line 6", bad, clen, 6);

        // extra line and trailing byte
        std::memcpy(b, canonical, clen);
        std::memcpy(b + clen, "extra\n", 6);
        refuses("D109 decode: an extra line is refused on line 7", b, clen + 6, 7);
        std::memcpy(b, canonical, clen);
        b[clen] = 'x';
        refuses("D109 decode: a trailing byte is refused on line 7", b, clen + 1, 7);

        // reordered gen and flags lines
        {
            const char* p1 = canonical;
            const char* p2 = (const char*)std::memchr(p1, '\n', clen) + 1;
            const char* p3 = (const char*)std::memchr(p2, '\n', clen - (u32)(p2 - p1)) + 1;
            const char* p4 = (const char*)std::memchr(p3, '\n', clen - (u32)(p3 - p1)) + 1;
            u32 n = 0;
            std::memcpy(b, p1, (size_t)(p2 - p1)); n += (u32)(p2 - p1);
            std::memcpy(b + n, p3, (size_t)(p4 - p3)); n += (u32)(p4 - p3);
            std::memcpy(b + n, p2, (size_t)(p3 - p2)); n += (u32)(p3 - p2);
            std::memcpy(b + n, p4, (size_t)(canonical + clen - p4)); n += (u32)(canonical + clen - p4);
            refuses("D109 decode: reordered lines are refused on line 2", b, n, 2);
        }
        // missing gen line
        {
            const char* p1 = canonical;
            const char* p2 = (const char*)std::memchr(p1, '\n', clen) + 1;
            const char* p3 = (const char*)std::memchr(p2, '\n', clen - (u32)(p2 - p1)) + 1;
            u32 n = 0;
            std::memcpy(b, p1, (size_t)(p2 - p1)); n += (u32)(p2 - p1);
            std::memcpy(b + n, p3, (size_t)(canonical + clen - p3)); n += (u32)(canonical + clen - p3);
            // Dropping any one of the first five lines shifts the rest up, so
            // the first absent line is 6; the decoder refuses there.
            refuses("D109 decode: a missing line is refused on line 6", b, n, 6);
        }
        // empty file
        refuses("D109 decode: an empty file is refused on line 1", b, 0, 1);
    }

    // --- sv_pick: newest valid, equal picks a, none is a refusal ------------
    check(sv_pick(false, 0, false, 0) == SV_NONE,
          "D109 pick: no valid slot is a refusal");
    check(sv_pick(true, 3, false, 0) == SV_A && sv_pick(false, 0, true, 3) == SV_B,
          "D109 pick: a single valid slot wins");
    check(sv_pick(true, 7, true, 7) == SV_A,
          "D109 pick: equal generations pick a");
    check(sv_pick(true, 7, true, 8) == SV_B && sv_pick(true, 9, true, 8) == SV_A,
          "D109 pick: the newest generation wins");

    // --- D112: the AROS-safe join ----------------------------------------
    {
        char out[64];
        check(sv_path(out, sizeof out, "PROGDIR:", "Saves") &&
              std::strcmp(out, "PROGDIR:Saves") == 0,
              "D112 join: a root ending in ':' gets no slash (PROGDIR:Saves)");
        check(sv_path(out, sizeof out, "build/x", "Saves") &&
              std::strcmp(out, "build/x/Saves") == 0,
              "D112 join: an ordinary root gains one slash (build/x/Saves)");
        check(sv_path(out, sizeof out, "build/x/", "Saves") &&
              std::strcmp(out, "build/x/Saves") == 0,
              "D112 join: a root ending in '/' gains no second slash");
        check(sv_path(out, sizeof out, "", "Saves") &&
              std::strcmp(out, "Saves") == 0,
              "D112 join: an empty root starts the result (Saves)");
        check(sv_path(out, sizeof out, "RAM:k/", "a") &&
              std::strcmp(out, "RAM:k/a") == 0,
              "D112 join: a device-dir root joins once (RAM:k/a)");
        // "build/x/Saves" is 13 bytes + NUL.
        check(sv_path(out, 14, "build/x", "Saves") &&
              std::strcmp(out, "build/x/Saves") == 0,
              "D112 join: a buffer of exactly the needed size is accepted");
        check(!sv_path(out, 13, "build/x", "Saves"),
              "D112 join: one byte short is refused");
    }

    // --- D111: make_dir and delete_file ----------------------------------
    {
        char root[400];
        prep(root, sizeof root, "platform");
        check(pl_make_dir(g_plat, root),
              "D111 make_dir: an existing directory is success");
        char child[400];
        join2(child, sizeof child, root, "/no-parent/child");
        check(!pl_make_dir(g_plat, child),
              "D111 make_dir: a missing parent is refused");

        char f[400];
        join2(f, sizeof f, root, "/delete-me");
        const char payload[] = "x";
        check(pl_write_file(g_plat, f, payload, 1),
              "D111 delete_file: the test file is planted");
        check(pl_delete_file(g_plat, f),
              "D111 delete_file: deleting a present file returns true");
        check(!file_exists(f),
              "D111 delete_file: the deleted file is gone");
        check(pl_delete_file(g_plat, f),
              "D111 delete_file: an absent file is still success");
    }

    // --- D113: a fresh install makes the three levels --------------------
    {
        char root[400];
        prep(root, sizeof root, "fresh-install");
        Progress p1 = mk(0x51, 7, 9);
        check(sv_save(g_plat, root, p1),
              "D113 fresh install: the first save into a fresh root succeeds");
        char d[400];
        join2(d, sizeof d, root, "/Saves");
        check(dir_exists(d), "D113 fresh install: Saves exists");
        join2(d, sizeof d, root, "/Saves/Kitty");
        check(dir_exists(d), "D113 fresh install: Saves/Kitty exists");
        join2(d, sizeof d, root, "/Saves/Kitty/v1");
        check(dir_exists(d), "D113 fresh install: Saves/Kitty/v1 exists");
        Progress cur = mk(0, 0, 0);
        check(sv_load(g_plat, root, &cur, 0) && same(cur, p1),
              "D113 fresh install: the saved Progress loads back");
    }

    // --- D113: a missing root is never created ---------------------------
    {
        char parent[400], root[400], base[400];
        case_root(base, sizeof base, "missing-root");
        fresh_run(parent, sizeof parent, base);
        join2(root, sizeof root, parent, "/root");
        Progress p1 = mk(1, 2, 3);
        check(!sv_save(g_plat, root, p1),
              "D113 missing root: a save with no root directory is refused");
        check(!dir_exists(root),
              "D113 missing root: the root is not created");
        char d[400];
        join2(d, sizeof d, root, "/Saves");
        check(!dir_exists(d),
              "D113 missing root: nothing is created under it");
    }

    // --- D111: a file named Saves is in the way --------------------------
    {
        char root[400];
        prep(root, sizeof root, "saves-is-a-file");
        char s[400];
        join2(s, sizeof s, root, "/Saves");
        pl_delete_file(g_plat, s);              // a previous run's file
        const char payload[] = "not a directory";
        check(pl_write_file(g_plat, s, payload, 15),
              "D111 Saves is a file: the file is planted");
        Progress p1 = mk(4, 5, 6);
        check(!sv_save(g_plat, root, p1),
              "D111 Saves is a file: a save over a file is refused");
        char after[32];
        u32 n = 0;
        check(read_path(s, after, sizeof after, &n) && n == 15 &&
              std::memcmp(after, payload, 15) == 0,
              "D111 Saves is a file: the file is left untouched");
    }

    // --- D111: a second save into an existing tree succeeds --------------
    {
        char root[400];
        prep(root, sizeof root, "second-save");
        Progress p1 = mk(7, 7, 7), p2 = mk(8, 8, 8);
        check(sv_save(g_plat, root, p1),
              "D111 existing tree: the first save creates the tree");
        check(sv_save(g_plat, root, p2),
              "D111 existing tree: a second save into an existing tree succeeds");
        Progress cur = mk(0, 0, 0);
        check(sv_load(g_plat, root, &cur, 0) && same(cur, p2),
              "D111 existing tree: the second save carries the next generation");
    }

    // --- M3a D109: file policy under its own scratch root ----------------
    {
        char root[400];
        prep(root, sizeof root, "policy");
        Progress p1 = mk(1, 11, 111);
        Progress p2 = mk(2, 22, 222);
        Progress p3 = mk(3, 33, 333);
        check(sv_save(g_plat, root, p1), "D109 save: the first save succeeds");
        Progress ra = mk(0, 0, 0);
        u32 ga = 0;
        check(decode_file(root, "progress.a", &ra, &ga) && ga == 1 && same(ra, p1),
              "D109 save: with no valid slot the first save writes slot a at gen 1");
        Progress cur = mk(0, 0, 0);
        check(sv_load(g_plat, root, &cur, 0) && same(cur, p1),
              "D109 load: the first save loads back");

        check(sv_save(g_plat, root, p2), "D109 save: the second save succeeds");
        Progress rb = mk(0, 0, 0);
        u32 gb = 0;
        check(decode_file(root, "progress.b", &rb, &gb) && gb == 2 && same(rb, p2),
              "D109 save: the second save writes the other slot at the next gen");
        check(sv_load(g_plat, root, &cur, 0) && same(cur, p2),
              "D109 load: the newest valid slot loads");

        check(sv_save(g_plat, root, p3), "D109 save: the third save succeeds");
        check(decode_file(root, "progress.a", &ra, &ga) && ga == 3 && same(ra, p3),
              "D109 save: the slot policy alternates at gen 3");
        check(sv_load(g_plat, root, &cur, 0) && same(cur, p3),
              "D109 load: gen 3 is newest");
    }

    // --- equal generations: a wins, the next save goes to b --------------
    {
        char root[400];
        prep(root, sizeof root, "equal-gen");
        make_tree(root);
        Progress pa = mk(0xAA, 1, 1), pb = mk(0xBB, 2, 2), pc = mk(0xCC, 3, 3);
        char buf[SV_MAX_BYTES];
        u32 na = sv_encode(pa, 7, buf, sizeof buf);
        check(write_slot_file(root, "progress.a", buf, na),
              "D109 equal gen: slot a is written");
        u32 nb = sv_encode(pb, 7, buf, sizeof buf);
        check(write_slot_file(root, "progress.b", buf, nb),
              "D109 equal gen: slot b is written");
        Progress cur = mk(0, 0, 0);
        check(sv_load(g_plat, root, &cur, 0) && same(cur, pa),
              "D109 equal gen: load picks slot a");
        check(sv_save(g_plat, root, pc), "D109 equal gen: the next save succeeds");
        u32 gb = 0;
        Progress rb = mk(0, 0, 0);
        check(decode_file(root, "progress.b", &rb, &gb) && gb == 8 && same(rb, pc),
              "D109 equal gen: the next save writes b at gen 8");
        check(sv_load(g_plat, root, &cur, 0) && same(cur, pc),
              "D109 equal gen: the new gen 8 loads");
    }

    // --- both slots bad: refusal, no partial Progress --------------------
    {
        char root[400];
        prep(root, sizeof root, "both-bad");
        make_tree(root);
        const char* junk = "garbage\n";
        check(write_slot_file(root, "progress.a", junk, 8),
              "D109 both-bad: slot a is written");
        check(write_slot_file(root, "progress.b", junk, 8),
              "D109 both-bad: slot b is written");
        Progress sentinel = mk(0x1111111111111111ull, 2, 3);
        Progress cur = sentinel;
        SvError err;
        std::memset(&err, 0, sizeof err);
        check(!sv_load(g_plat, root, &cur, &err),
              "D109 both-bad: a load with no valid slot is refused");
        check(same(cur, sentinel), "D109 both-bad: a refused load never fills Progress");
        check(err.line != 0 && std::strcmp(err.file, "progress.a") == 0,
              "D109 both-bad: SvError names the file and line for the Guru report");
    }

    // --- torn write: every truncation is refused, the other slot still loads
    {
        char root[400];
        prep(root, sizeof root, "torn");
        Progress oldp = mk(0x1111, 1, 1), newp = mk(0x2222, 2, 2);
        check(sv_save(g_plat, root, oldp), "D109 torn: the old slot is saved");
        check(sv_save(g_plat, root, newp), "D109 torn: the newest slot is saved");
        char full[SV_MAX_BYTES];
        u32 n = sv_encode(newp, 2, full, sizeof full);
        check(n > 0, "D109 torn: the newest file encodes");
        u32 refused = 0, old_loaded = 0;
        for (u32 k = 0; k < n; k++) {
            Progress q = mk(0, 0, 0);
            u32 g = 0;
            if (sv_decode(full, k, &q, &g) != 0) refused++;
            check(write_slot_file(root, "progress.b", full, k),
                  "D109 torn: the truncated slot is written");
            Progress cur = mk(0, 0, 0);
            if (sv_load(g_plat, root, &cur, 0) && same(cur, oldp)) old_loaded++;
        }
        check(refused == n, "D109 torn: every truncation of a valid file is refused");
        check(old_loaded == n, "D109 torn: the other slot still loads at every truncation");
        check(write_slot_file(root, "progress.b", full, n),
              "D109 torn: the newest slot is restored");
        Progress cur = mk(0, 0, 0);
        check(sv_load(g_plat, root, &cur, 0) && same(cur, newp),
              "D109 torn: after the restore the newest slot loads again");
    }

    // --- generation 0xFFFFFFFE then the refused 0xFFFFFFFF save ----------
    {
        char root[400];
        prep(root, sizeof root, "max-gen");
        make_tree(root);
        Progress pa = mk(0xAAAA, 4, 4), pb = mk(0xBBBB, 5, 5), pc = mk(0xCCCC, 6, 6);
        char buf[SV_MAX_BYTES];
        u32 n = sv_encode(pa, 0xFFFFFFFEu, buf, sizeof buf);
        check(n > 0 && write_slot_file(root, "progress.a", buf, n),
              "D109 max gen: a valid 0xFFFFFFFE slot is planted");
        check(sv_save(g_plat, root, pb), "D109 max gen: the save to 0xFFFFFFFF succeeds");
        Progress rb = mk(0, 0, 0);
        u32 gb = 0;
        check(decode_file(root, "progress.b", &rb, &gb) && gb == 0xFFFFFFFFu && same(rb, pb),
              "D109 max gen: the new slot carries 0xFFFFFFFF");
        char before[SV_MAX_BYTES];
        u32 before_n = 0;
        check(read_slot_file(root, "progress.b", before, sizeof before, &before_n),
              "D109 max gen: the 0xFFFFFFFF slot is readable");
        check(!sv_save(g_plat, root, pc),
              "D109 max gen: a newest of 0xFFFFFFFF refuses the next save");
        char after[SV_MAX_BYTES];
        u32 after_n = 0;
        check(read_slot_file(root, "progress.b", after, sizeof after, &after_n) &&
              before_n == after_n && std::memcmp(before, after, before_n) == 0,
              "D109 max gen: a refused save leaves the newest slot untouched");
        Progress cur = mk(0, 0, 0);
        check(sv_load(g_plat, root, &cur, 0) && same(cur, pb),
              "D109 max gen: the 0xFFFFFFFF slot still loads");
    }

    // --- M4h D262: three games beside each other, and the one played last ---
    {
        char root[400], path[480];
        prep(root, sizeof root, "games");
        const char* const files[3] = { "Saves/Kitty/v1/progress.a", "Saves/Kitty2/v1/progress.a", "Saves/Kitty3/v1/progress.a" };
        for (const char* f : files) if (sv_path(path, sizeof path, root, f)) pl_delete_file(g_plat, path);
        sv_path(path, sizeof path, root, "Saves/current");
        pl_delete_file(g_plat, path);
        check(sv_current(g_plat, root) == 0, "D262: no file is game 0");
        Progress cur = mk(0, 0, 0);
        for (u32 g = 0; g < SV_GAMES; g++) check(sv_save(g_plat, root, mk(g + 1, g, g), g), "D262: a game saves");
        for (u32 g = 0; g < SV_GAMES; g++) {
            check(sv_load(g_plat, root, &cur, 0, g) && same(cur, mk(g + 1, g, g)), "D262: and loads its own");
            char f[480];
            Buf b = {};
            check(sv_path(f, sizeof f, root, files[g]) && pl_read_file(g_plat, f, &b), "D262: from its own drawer");
            if (b.data) plat_free(b.data);
        }
        check(!sv_save(g_plat, root, cur, SV_GAMES) && !sv_load(g_plat, root, &cur, 0, SV_GAMES), "D262: no fourth game");
        for (u32 g = SV_GAMES; g-- > 0;) check(sv_set_current(g_plat, root, g) && sv_current(g_plat, root) == g, "D262: the game played last");
        check(!sv_set_current(g_plat, root, SV_GAMES), "D262: which is never a fourth");
        for (const char* bad : { "", "2", "0\n", "4\n", "2\n\n", "x\n" })
            check(pl_write_file(g_plat, path, bad, std::strlen(bad)) && sv_current(g_plat, root) == 0, "D262: a bad file is game 0");
    }

    std::printf("t-save checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-save\n" : "PASS t-save\n");
    return g_fail ? 1 : 0;
}
