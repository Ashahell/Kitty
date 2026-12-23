// save.cpp — M3a D109, M3b D112/D113. Pure codec plus the two-slot file policy.
// The platform I/O is pl_read_file/pl_write_file plus the D111 tree calls;
// buffers are returned to the platform with its matching plat_free.
#include <cstring>
#include "sim_types.h"
#include "save.h"

// platform's file buffers are allocated by pl_read_file; both platform
// implementations export plat_free for the matching release.
void plat_free(void* p);

namespace {

u64 fnv_bytes(const char* p, u32 n) {
    u64 h = FNV_OFFSET;
    for (u32 i = 0; i < n; i++) {
        h ^= (u64)(u8)p[i];
        h *= FNV_PRIME;
    }
    return h;
}

void put_lit(char* b, u32* p, const char* s) {
    while (*s) b[(*p)++] = *s++;
}

u32 put_dec(char* b, u32 p, u32 v) {
    char tmp[10];
    u32 n = 0;
    do { tmp[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    while (n) b[p++] = tmp[--n];
    return p;
}

u32 put_hex(char* b, u32 p, u64 v) {
    static const char hx[] = "0123456789abcdef";
    for (u32 i = 0; i < 16; i++) {
        u32 shift = (15u - i) * 4u;
        b[p++] = hx[(v >> shift) & 0xFu];
    }
    return p;
}

bool parse_dec(const char* s, u32 n, u32* out) {
    if (n == 0) return false;
    if (n > 1 && s[0] == '0') return false;       // no leading zeros
    u64 v = 0;
    for (u32 i = 0; i < n; i++) {
        char c = s[i];
        if (c < '0' || c > '9') return false;
        v = v * 10u + (u64)(c - '0');
        if (v > 0xFFFFFFFFull) return false;
    }
    *out = (u32)v;
    return true;
}

bool parse_hex16(const char* s, u32 n, u64* out) {
    if (n != 16) return false;
    u64 v = 0;
    for (u32 i = 0; i < n; i++) {
        char c = s[i];
        u32 d;
        if (c >= '0' && c <= '9') d = (u32)(c - '0');
        else if (c >= 'a' && c <= 'f') d = (u32)(c - 'a') + 10u;
        else return false;                         // upper-case is refused
        v = (v << 4) | (u64)d;
    }
    *out = v;
    return true;
}

static const char* const k_drawer[SV_GAMES] = { "Saves/Kitty", "Saves/Kitty2", "Saves/Kitty3" };
static const char* const k_version[SV_GAMES] = { "Saves/Kitty/v1", "Saves/Kitty2/v1", "Saves/Kitty3/v1" };

bool slot_rel(char* out, u32 cap, const char* name, u32 game) {
    const char* mid = k_version[game];
    size_t ml = std::strlen(mid), nl = std::strlen(name);
    if (ml + nl + 2u > (size_t)cap) return false;
    std::memcpy(out, mid, ml);
    out[ml] = '/';
    std::memcpy(out + ml + 1u, name, nl);
    out[ml + nl + 1u] = 0;
    return true;
}

void set_error(SvError* e, const char* name, u32 line) {
    if (!e) return;
    u32 i = 0;
    while (name[i] && i + 1 < sizeof e->file) { e->file[i] = name[i]; i++; }
    e->file[i] = 0;
    e->line = line;
}

bool read_slot(Plat& p, const char* root, const char* name,
               Progress* pr, u32* gen, SvError* err, u32 game) {
    char rel[64];
    if (!slot_rel(rel, sizeof rel, name, game)) {
        set_error(err, name, 0);
        return false;
    }
    char path[512];
    if (!sv_path(path, sizeof path, root, rel)) {
        set_error(err, name, 0);
        return false;
    }
    Buf b;
    b.data = 0; b.n = 0; b.cap = 0;
    if (!pl_read_file(p, path, &b)) {
        set_error(err, name, 0);
        return false;
    }
    u32 bad;
    if (b.n > SV_MAX_BYTES) bad = 7;
    else bad = sv_decode((const char*)b.data, (u32)b.n, pr, gen);
    if (b.data) plat_free(b.data);
    if (bad) {
        set_error(err, name, bad);
        return false;
    }
    return true;
}

}  // namespace

u32 sv_encode(const Progress& pr, u32 gen, char* buf, u32 cap) {
    char tmp[SV_MAX_BYTES];
    u32 p = 0;
    put_lit(tmp, &p, "KSAVE 1\n");
    put_lit(tmp, &p, "gen ");
    p = put_dec(tmp, p, gen);
    put_lit(tmp, &p, "\n");
    put_lit(tmp, &p, "flags ");
    p = put_hex(tmp, p, pr.flags);
    put_lit(tmp, &p, "\n");
    put_lit(tmp, &p, "stripes ");
    p = put_dec(tmp, p, pr.stripes);
    put_lit(tmp, &p, "\n");
    put_lit(tmp, &p, "authors ");
    p = put_dec(tmp, p, pr.authors);
    put_lit(tmp, &p, "\n");
    u64 sum = fnv_bytes(tmp, p);
    put_lit(tmp, &p, "sum ");
    p = put_hex(tmp, p, sum);
    put_lit(tmp, &p, "\n");
    if (!buf || cap < p) return 0;
    std::memcpy(buf, tmp, p);
    return p;
}

u32 sv_decode(const char* buf, u32 n, Progress* out, u32* gen) {
    if (!buf || !out || !gen) return 1;
    const char* line[6];
    u32 len[6];
    u32 pos = 0;
    for (u32 i = 0; i < 6; i++) {
        if (pos >= n) return i + 1;
        const char* s = buf + pos;
        const char* nl = 0;
        for (u32 j = pos; j < n; j++) {
            if (buf[j] == '\n') { nl = buf + j; break; }
        }
        if (!nl) return i + 1;
        u32 l = (u32)(nl - s);
        for (u32 j = 0; j < l; j++) {
            if (s[j] == '\r') return i + 1;
        }
        line[i] = s;
        len[i] = l;
        pos = (u32)(nl - buf) + 1u;
        if (i == 5 && pos != n) return 7;          // trailing bytes
    }

    if (len[0] != 7 || std::memcmp(line[0], "KSAVE 1", 7) != 0) return 1;
    if (len[1] <= 4 || std::memcmp(line[1], "gen ", 4) != 0) return 2;
    if (len[2] != 22 || std::memcmp(line[2], "flags ", 6) != 0) return 3;
    if (len[3] <= 8 || std::memcmp(line[3], "stripes ", 8) != 0) return 4;
    if (len[4] <= 8 || std::memcmp(line[4], "authors ", 8) != 0) return 5;
    if (len[5] != 20 || std::memcmp(line[5], "sum ", 4) != 0) return 6;

    Progress p;
    u32 g = 0;
    if (!parse_dec(line[1] + 4, len[1] - 4, &g)) return 2;
    if (!parse_hex16(line[2] + 6, 16, &p.flags)) return 3;
    if (!parse_dec(line[3] + 8, len[3] - 8, &p.stripes)) return 4;
    if (!parse_dec(line[4] + 8, len[4] - 8, &p.authors)) return 5;
    u64 want = 0;
    if (!parse_hex16(line[5] + 4, 16, &want)) return 6;
    u32 sum_start = (u32)(line[5] - buf);
    if (fnv_bytes(buf, sum_start) != want) return 6;

    *out = p;
    *gen = g;
    return 0;
}

int sv_pick(bool a_ok, u32 a_gen, bool b_ok, u32 b_gen) {
    if (a_ok && b_ok) return (b_gen > a_gen) ? SV_B : SV_A;
    if (a_ok) return SV_A;
    if (b_ok) return SV_B;
    return SV_NONE;
}

bool sv_path(char* out, u32 cap, const char* root, const char* rel) {
    if (!out) return false;
    const char* r = root ? root : "";
    const char* s = rel ? rel : "";
    size_t rl = std::strlen(r), sl = std::strlen(s);
    bool sep = rl > 0 && r[rl - 1] != ':' && r[rl - 1] != '/';
    if (rl + (sep ? 1u : 0u) + sl + 1u > (size_t)cap) return false;
    u32 p = 0;
    for (size_t i = 0; i < rl; i++) out[p++] = r[i];
    if (sep) out[p++] = '/';
    for (size_t i = 0; i < sl; i++) out[p++] = s[i];
    out[p] = 0;
    return true;
}

bool sv_save(Plat& p, const char* root, const Progress& pr, u32 game) {
    if (!root || game >= SV_GAMES) return false;
    Progress pa, pb;
    u32 ga = 0, gb = 0;
    bool a_ok = read_slot(p, root, "progress.a", &pa, &ga, 0, game);
    bool b_ok = read_slot(p, root, "progress.b", &pb, &gb, 0, game);
    int newest = sv_pick(a_ok, ga, b_ok, gb);
    u32 base = 0;
    if (newest == SV_A) base = ga;
    else if (newest == SV_B) base = gb;
    if (newest != SV_NONE && base == 0xFFFFFFFFu) return false;
    u32 gen = (newest == SV_NONE) ? 1u : base + 1u;
    const char* name = (newest == SV_B) ? "progress.a" : "progress.b";
    if (newest == SV_NONE) name = "progress.a";

    char buf[SV_MAX_BYTES];
    u32 n = sv_encode(pr, gen, buf, (u32)sizeof buf);
    if (!n) return false;
    char dir[512];
    if (!sv_path(dir, sizeof dir, root, "Saves")) return false;
    if (!pl_make_dir(p, dir)) return false;
    if (!sv_path(dir, sizeof dir, root, k_drawer[game])) return false;
    if (!pl_make_dir(p, dir)) return false;
    if (!sv_path(dir, sizeof dir, root, k_version[game])) return false;
    if (!pl_make_dir(p, dir)) return false;
    char rel[64];
    if (!slot_rel(rel, sizeof rel, name, game)) return false;
    char path[512];
    if (!sv_path(path, sizeof path, root, rel)) return false;
    return pl_write_file(p, path, buf, n);
}

bool sv_load(Plat& p, const char* root, Progress* out, SvError* err, u32 game) {
    if (!root || !out || game >= SV_GAMES) {
        set_error(err, "", 0);
        return false;
    }
    Progress pa, pb;
    u32 ga = 0, gb = 0;
    SvError ea, eb;
    ea.file[0] = 0; ea.line = 0;
    eb.file[0] = 0; eb.line = 0;
    bool a_ok = read_slot(p, root, "progress.a", &pa, &ga, &ea, game);
    bool b_ok = read_slot(p, root, "progress.b", &pb, &gb, &eb, game);
    int pick = sv_pick(a_ok, ga, b_ok, gb);
    if (pick == SV_NONE) {
        if (err) *err = a_ok ? eb : ea;
        return false;
    }
    *out = (pick == SV_A) ? pa : pb;
    return true;
}

u32 sv_current(Plat& p, const char* root) {
    char path[512];
    if (!root || !sv_path(path, sizeof path, root, "Saves/current")) return 0;
    Buf b;
    b.data = 0; b.n = 0; b.cap = 0;
    if (!pl_read_file(p, path, &b)) return 0;
    const char* c = (const char*)b.data;
    u32 game = 0;
    if (b.n == 2 && c[0] >= '1' && c[0] < (char)('1' + SV_GAMES) && c[1] == '\n') game = (u32)(c[0] - '1');
    if (b.data) plat_free(b.data);
    return game;
}

bool sv_set_current(Plat& p, const char* root, u32 game) {
    char path[512];
    if (!root || game >= SV_GAMES || !sv_path(path, sizeof path, root, "Saves")) return false;
    if (!pl_make_dir(p, path) || !sv_path(path, sizeof path, root, "Saves/current")) return false;
    char text[2] = { (char)('1' + game), '\n' };
    return pl_write_file(p, path, text, sizeof text);
}
