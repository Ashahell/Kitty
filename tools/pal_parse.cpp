// tools/pal_parse.cpp — the .kpal grammar (M3h D156), one item per line, `;`
// starts a comment, strict: a palette that fails schema does not exist [S18
// discipline], in look_parse's style. Grammar:
//
//   PAL <name>              ; 1..15 [A-Za-z0-9_]; the first non-comment line
//   N <count>               ; 1..32, exactly once, before any C line
//   C <index> <r> <g> <b>   ; index 0..count-1, each exactly once; 0..255 each
//
// Every index 0..count-1 must appear exactly once, so a palette is complete
// before it exists: one missing index is a refusal, not a hole. At most 8
// fields on a line (a 9th is "more than 8 fields on one line", never dropped
// words), and tabs are separators like spaces.
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include "pal_parse.h"

static const char* g_file = "?";
static int g_line = 0;

static bool fail(const char* fmt, ...) {
    std::fprintf(stderr, "Software Failure. %s:%d: ", g_file, g_line);
    va_list ap;
    va_start(ap, fmt);
    std::vfprintf(stderr, fmt, ap);
    va_end(ap);
    std::fprintf(stderr, "\n");
    return false;
}

// A uint that also proves it does not exceed `max` while it is still being
// read (an overflowing digit run fails instead of wrapping); a '-' or any
// other non-digit is not a uint at all.
static bool is_uint_max(const char* s, u32* out, u32 max) {
    if (!s || !*s) return false;
    u32 v = 0;
    for (const char* p = s; *p; p++) {
        if (*p < '0' || *p > '9') return false;
        u32 d = (u32)(*p - '0');
        if (v > (max - d) / 10u) return false;
        v = v * 10u + d;
    }
    *out = v;
    return true;
}

static bool is_uint(const char* s, u32* out) { return is_uint_max(s, out, 0xFFFFFFFFu); }

// The palette name: 1..15 characters of [A-Za-z0-9_].
static bool parse_name(const char* s, char* name, size_t n) {
    if (!s || !*s) return false;
    size_t len = std::strlen(s);
    if (len == 0 || len >= n) return false;
    for (size_t i = 0; i < len; i++) {
        bool okc = (s[i] >= 'a' && s[i] <= 'z') || (s[i] >= 'A' && s[i] <= 'Z') ||
                   (s[i] >= '0' && s[i] <= '9') || s[i] == '_';
        if (!okc) return false;
    }
    std::memcpy(name, s, len + 1);
    return true;
}

bool pal_parse_file(const char* path, LookPalette* out) {
    g_file = path ? path : "?";
    g_line = 0;
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return fail("cannot open palette file");
    LookPalette d;
    std::memset(&d, 0, sizeof d);
    bool have_pal = false;
    bool have_n = false;
    bool seen[PAL_MAX_ENTRIES];
    for (u32 i = 0; i < PAL_MAX_ENTRIES; i++) seen[i] = false;
    bool ok = true;

    char raw[600];
    while (ok && std::fgets(raw, sizeof raw, f)) {
        g_line++;
        char* nl = std::strchr(raw, '\n');
        if (nl) *nl = 0;
        char* semi = std::strchr(raw, ';');       // the only comment form
        if (semi) *semi = 0;
        char* tok[8];
        int nt = 0;
        char* p = raw;
        while (*p && nt < 8) {
            while (*p == ' ' || *p == '\t' || *p == '\r') p++;
            if (!*p) break;
            tok[nt++] = p;
            while (*p && *p != ' ' && *p != '\t' && *p != '\r') p++;
            if (*p) *p++ = 0;
        }
        while (*p == ' ' || *p == '\t' || *p == '\r') p++;
        if (*p) { ok = fail("more than 8 fields on one line"); break; }   // never drop words
        if (nt == 0) continue;

        // Every other line needs PAL first, and PAL comes exactly once.
        if (std::strcmp(tok[0], "PAL") != 0 && !have_pal) {
            ok = fail("PAL must be the first line");
            break;
        }

        if (std::strcmp(tok[0], "PAL") == 0) {
            if (have_pal) { ok = fail("second PAL line"); break; }
            if (nt != 2) { ok = fail("PAL takes a name"); break; }
            char name[LOOK_MAX_NAME + 1];
            std::memset(name, 0, sizeof name);          // the copy below is the full array
            if (!parse_name(tok[1], name, sizeof name)) {
                ok = fail("PAL name is not 1..15 [A-Za-z0-9_] characters");
                break;
            }
            std::memcpy(d.name, name, sizeof d.name);
            have_pal = true;
        } else if (std::strcmp(tok[0], "N") == 0) {
            if (have_n) { ok = fail("second N line"); break; }
            if (nt != 2) { ok = fail("N takes a count"); break; }
            u32 n = 0;
            if (!is_uint(tok[1], &n)) { ok = fail("N takes a count"); break; }
            if (n < 1u || n > PAL_MAX_ENTRIES) { ok = fail("N outside 1..32"); break; }
            d.n = n;
            have_n = true;
        } else if (std::strcmp(tok[0], "C") == 0) {
            if (!have_n) { ok = fail("N must come before C"); break; }
            if (nt != 5) { ok = fail("C takes an index and three 0..255 components"); break; }
            u32 idx = 0;
            u32 comp[3];
            if (!is_uint(tok[1], &idx)) { ok = fail("C takes an index and three 0..255 components"); break; }
            for (u32 i = 0; i < 3u; i++) {
                if (!is_uint(tok[2 + (int)i], &comp[i]) || comp[i] > 255u) {
                    ok = fail("C takes an index and three 0..255 components");
                    break;
                }
            }
            if (!ok) break;
            if (idx >= d.n) { ok = fail("C index %u outside 0..%u", idx, d.n - 1u); break; }
            if (seen[idx]) { ok = fail("second C line for index %u", idx); break; }
            d.rgb[idx][0] = (u8)comp[0];
            d.rgb[idx][1] = (u8)comp[1];
            d.rgb[idx][2] = (u8)comp[2];
            seen[idx] = true;
        } else {
            ok = fail("unknown keyword '%s'", tok[0]);
            break;
        }
    }
    std::fclose(f);
    if (!ok) return false;
    if (!have_pal) return fail("missing PAL");
    if (!have_n) return fail("missing N");
    for (u32 i = 0; i < d.n; i++) {
        if (!seen[i]) return fail("missing C %u", i);
    }
    *out = d;
    return true;
}