// tools/look_parse.cpp — the .klook grammar (M3f D145), one item per line, `;`
// starts a comment, strict: a profile that fails schema does not exist [S18
// discipline], in hub_parse's style. Grammar (every keyword exactly once, in
// any order after LOOK):
//
//   LOOK <level> <name>             ; 1..4; 1..15 [A-Za-z0-9_]; first line
//   RES BASE <w>x<h>                ; the baseline (lavapipe) internal res
//   RES ENH <w>x<h>                 ; the enhanced (NVK) internal res
//   RES ENH WINDOW <w>x<h>          ;   or: the window size, capped there
//   PIXEL <pw>:<ph>                 ; each 1..4 (1:2 = twice as tall)
//   UPSCALE NEAREST | LINEAR
//   COLOUR PALETTE <n> | COLOUR TRUE   ; n 2..32 (the E1 uniform holds 32)
//   SHADE FLAT | BEVEL | GOURAUD_DITHER | PIXEL_LIGHT
//   TEX NONE | TEX NEAREST <count> | TEX LINEAR <size>  ; 1..8 / 16..256 pow2
//   TRANSP DITHER | ALPHA
//   SHADOW NONE | CONTACT | BAKED | BLOB_AO
//   AA <base> <enh>                 ; each NONE or MSAA4
//   LIGHTS <key> <points>           ; 0..1 / 0..4, real-time lights only
//   FX NONE | FX <flag>...          ; CYCLE, POOLS, FOG, BLOOM_ENH, once each
//   TRIS <n>                        ; the triangle budget per frame, 1..65535
//
// A number out of its range gets its own Guru line naming the range; a
// malformed field gets the "takes ..." one. The cross-field rules are art
// bible §2's: AA is none on the baseline; PIXEL_LIGHT, ALPHA, TEX LINEAR,
// POOLS, FOG and BLOOM_ENH are true-colour only; GOURAUD_DITHER, DITHER and
// CYCLE are palette only; LIGHTS above 0 needs SHADE PIXEL_LIGHT (L1-L3 bake
// light into the palette indices); RES ENH WINDOW needs UPSCALE LINEAR (a
// window-sized target is fitted, not nearest-upscaled).
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include "look_parse.h"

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
// read (an overflowing digit run fails instead of wrapping).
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

// A plain uint (no range): the ranges are checked by the caller, so each one
// gets its own Guru line.
static bool is_uint(const char* s, u32* out) { return is_uint_max(s, out, 0xFFFFFFFFu); }

// <w>x<h> — the resolution and the window-cap form (format only).
static bool parse_res(const char* s, u32* w, u32* h) {
    const char* c = std::strchr(s, 'x');
    if (!c) return false;
    char buf[16];
    size_t n = (size_t)(c - s);
    if (n == 0 || n >= sizeof buf) return false;
    std::memcpy(buf, s, n);
    buf[n] = 0;
    if (!is_uint(buf, w)) return false;
    if (!is_uint(c + 1, h)) return false;
    return true;
}

// <pw>:<ph> — the pixel aspect (format only).
static bool parse_aspect(const char* s, u32* pw, u32* ph) {
    const char* c = std::strchr(s, ':');
    if (!c) return false;
    char buf[8];
    size_t n = (size_t)(c - s);
    if (n == 0 || n >= sizeof buf) return false;
    std::memcpy(buf, s, n);
    buf[n] = 0;
    if (!is_uint(buf, pw)) return false;
    if (!is_uint(c + 1, ph)) return false;
    return true;
}

// The profile name: 1..15 characters of [A-Za-z0-9_].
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

static bool parse_aa(const char* s, u32* v) {
    if (std::strcmp(s, "NONE") == 0) { *v = LOOK_AA_NONE; return true; }
    if (std::strcmp(s, "MSAA4") == 0) { *v = LOOK_AA_MSAA4; return true; }
    return false;
}

static bool parse_fx(const char* s, u32* fx) {
    if (std::strcmp(s, "CYCLE") == 0) { *fx |= LOOK_FX_CYCLE; return true; }
    if (std::strcmp(s, "POOLS") == 0) { *fx |= LOOK_FX_POOLS; return true; }
    if (std::strcmp(s, "FOG") == 0) { *fx |= LOOK_FX_FOG; return true; }
    if (std::strcmp(s, "BLOOM_ENH") == 0) { *fx |= LOOK_FX_BLOOM_ENH; return true; }
    return false;
}

// The grammar items, in the order the missing ones are reported.
enum { K_LOOK = 0, K_RES_BASE, K_RES_ENH, K_PIXEL, K_UPSCALE, K_COLOUR, K_SHADE,
       K_TEX, K_TRANSP, K_SHADOW, K_AA, K_LIGHTS, K_FX, K_TRIS, K_COUNT };

static const char* const k_item[K_COUNT] = {
    "LOOK", "RES BASE", "RES ENH", "PIXEL", "UPSCALE", "COLOUR", "SHADE",
    "TEX", "TRANSP", "SHADOW", "AA", "LIGHTS", "FX", "TRIS"
};

// The cross-field rules, each reporting the line of the item it is about
// (art bible §2 and its §2.1 light rule).
static bool cross_rules(const LookProfile& d, const int* at) {
    if (d.aa_base != LOOK_AA_NONE) { g_line = at[K_AA]; return fail("AA on the baseline must be NONE"); }
    if (d.colour != LOOK_COL_TRUE) {
        if (d.shade == LOOK_SHADE_PIXEL_LIGHT) { g_line = at[K_SHADE]; return fail("PIXEL_LIGHT needs COLOUR TRUE"); }
        if (d.transp == LOOK_TR_ALPHA) { g_line = at[K_TRANSP]; return fail("ALPHA needs COLOUR TRUE"); }
        if (d.tex == LOOK_TEX_LINEAR) { g_line = at[K_TEX]; return fail("TEX LINEAR needs COLOUR TRUE"); }
        if (d.fx & LOOK_FX_POOLS) { g_line = at[K_FX]; return fail("POOLS needs COLOUR TRUE"); }
        if (d.fx & LOOK_FX_FOG) { g_line = at[K_FX]; return fail("FOG needs COLOUR TRUE"); }
        if (d.fx & LOOK_FX_BLOOM_ENH) { g_line = at[K_FX]; return fail("BLOOM_ENH needs COLOUR TRUE"); }
    } else {
        if (d.shade == LOOK_SHADE_GOURAUD_DITHER) { g_line = at[K_SHADE]; return fail("GOURAUD_DITHER needs COLOUR PALETTE"); }
        if (d.transp == LOOK_TR_DITHER) { g_line = at[K_TRANSP]; return fail("DITHER needs COLOUR PALETTE"); }
        if (d.fx & LOOK_FX_CYCLE) { g_line = at[K_FX]; return fail("CYCLE needs COLOUR PALETTE"); }
    }
    if ((d.light_key != 0 || d.light_points != 0) && d.shade != LOOK_SHADE_PIXEL_LIGHT) {
        g_line = at[K_LIGHTS];
        return fail("LIGHTS above 0 needs SHADE PIXEL_LIGHT");
    }
    if (d.res_kind == LOOK_RES_WINDOW && d.upscale != LOOK_UP_LINEAR) {
        g_line = at[K_RES_ENH];
        return fail("RES ENH WINDOW needs UPSCALE LINEAR");
    }
    return true;
}

bool look_parse_file(const char* path, LookProfile* out) {
    g_file = path ? path : "?";
    g_line = 0;
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return fail("cannot open look file");
    LookProfile d;
    std::memset(&d, 0, sizeof d);
    bool have[K_COUNT];
    int at[K_COUNT];
    for (u32 i = 0; i < K_COUNT; i++) { have[i] = false; at[i] = 0; }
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

        // Every keyword but LOOK needs LOOK first, and LOOK comes exactly once.
        if (std::strcmp(tok[0], "LOOK") != 0 && !have[K_LOOK]) {
            ok = fail("LOOK must be the first line");
            break;
        }

        if (std::strcmp(tok[0], "LOOK") == 0) {
            if (have[K_LOOK]) { ok = fail("second LOOK line"); break; }
            if (nt != 3) { ok = fail("LOOK takes level and name"); break; }
            u32 lv = 0;
            if (!is_uint(tok[1], &lv)) { ok = fail("LOOK takes level and name"); break; }
            if (lv < 1u || lv > LOOK_MAX_LEVEL) { ok = fail("LOOK level outside 1..4"); break; }
            char name[LOOK_MAX_NAME + 1];
            std::memset(name, 0, sizeof name);          // the copy below is the full array
            if (!parse_name(tok[2], name, sizeof name)) {
                ok = fail("LOOK name is not 1..15 [A-Za-z0-9_] characters");
                break;
            }
            d.level = lv;
            std::memcpy(d.name, name, sizeof d.name);
            have[K_LOOK] = true;
            at[K_LOOK] = g_line;
        } else if (std::strcmp(tok[0], "RES") == 0) {
            if (nt < 3 || nt > 4) { ok = fail("RES takes BASE, ENH or ENH WINDOW, then wxh"); break; }
            bool enhanced = std::strcmp(tok[1], "ENH") == 0;
            if (!enhanced && std::strcmp(tok[1], "BASE") != 0) {
                ok = fail("RES takes BASE, ENH or ENH WINDOW, then wxh");
                break;
            }
            bool window = false;
            if (nt == 4) {
                if (!enhanced || std::strcmp(tok[2], "WINDOW") != 0) {
                    ok = fail("RES takes BASE, ENH or ENH WINDOW, then wxh");
                    break;
                }
                window = true;
            }
            if (nt == 3 && enhanced && std::strcmp(tok[2], "WINDOW") == 0) {
                ok = fail("RES ENH WINDOW takes wxh");
                break;
            }
            u32 w = 0, h = 0;
            if (!parse_res(tok[nt - 1], &w, &h)) { ok = fail("RES takes wxh"); break; }
            if (w < 1u || w > LOOK_MAX_RES_W) { ok = fail("RES w outside 1..1920"); break; }
            if (h < 1u || h > LOOK_MAX_RES_H) { ok = fail("RES h outside 1..1080"); break; }
            if (enhanced) {
                if (have[K_RES_ENH]) { ok = fail("second RES ENH line"); break; }
                d.res_kind = window ? LOOK_RES_WINDOW : LOOK_RES_FIXED;
                d.enh_w = w;
                d.enh_h = h;
                have[K_RES_ENH] = true;
                at[K_RES_ENH] = g_line;
            } else {
                if (have[K_RES_BASE]) { ok = fail("second RES BASE line"); break; }
                d.base_w = w;
                d.base_h = h;
                have[K_RES_BASE] = true;
                at[K_RES_BASE] = g_line;
            }
        } else if (std::strcmp(tok[0], "PIXEL") == 0) {
            if (have[K_PIXEL]) { ok = fail("second PIXEL line"); break; }
            if (nt != 2) { ok = fail("PIXEL takes pw:ph"); break; }
            u32 pw = 0, ph = 0;
            if (!parse_aspect(tok[1], &pw, &ph)) { ok = fail("PIXEL takes pw:ph"); break; }
            if (pw < 1u || pw > 4u || ph < 1u || ph > 4u) { ok = fail("PIXEL aspect outside 1..4"); break; }
            d.pix_pw = pw;
            d.pix_ph = ph;
            have[K_PIXEL] = true;
            at[K_PIXEL] = g_line;
        } else if (std::strcmp(tok[0], "UPSCALE") == 0) {
            if (have[K_UPSCALE]) { ok = fail("second UPSCALE line"); break; }
            if (nt != 2) { ok = fail("UPSCALE takes NEAREST or LINEAR"); break; }
            if (std::strcmp(tok[1], "NEAREST") == 0) d.upscale = LOOK_UP_NEAREST;
            else if (std::strcmp(tok[1], "LINEAR") == 0) d.upscale = LOOK_UP_LINEAR;
            else { ok = fail("UPSCALE takes NEAREST or LINEAR"); break; }
            have[K_UPSCALE] = true;
            at[K_UPSCALE] = g_line;
        } else if (std::strcmp(tok[0], "COLOUR") == 0) {
            if (have[K_COLOUR]) { ok = fail("second COLOUR line"); break; }
            if (nt == 2 && std::strcmp(tok[1], "TRUE") == 0) {
                d.colour = LOOK_COL_TRUE;
                d.palette = 0;
            } else if (nt == 3 && std::strcmp(tok[1], "PALETTE") == 0) {
                u32 n = 0;
                if (!is_uint(tok[2], &n)) { ok = fail("COLOUR PALETTE takes a count"); break; }
                if (n < LOOK_MIN_PALETTE || n > LOOK_MAX_PALETTE) { ok = fail("COLOUR PALETTE outside 2..32"); break; }
                d.colour = LOOK_COL_PALETTE;
                d.palette = n;
            } else {
                ok = fail("COLOUR takes PALETTE n or TRUE");
                break;
            }
            have[K_COLOUR] = true;
            at[K_COLOUR] = g_line;
        } else if (std::strcmp(tok[0], "SHADE") == 0) {
            if (have[K_SHADE]) { ok = fail("second SHADE line"); break; }
            if (nt != 2) { ok = fail("SHADE takes FLAT, BEVEL, GOURAUD_DITHER or PIXEL_LIGHT"); break; }
            if (std::strcmp(tok[1], "FLAT") == 0) d.shade = LOOK_SHADE_FLAT;
            else if (std::strcmp(tok[1], "BEVEL") == 0) d.shade = LOOK_SHADE_BEVEL;
            else if (std::strcmp(tok[1], "GOURAUD_DITHER") == 0) d.shade = LOOK_SHADE_GOURAUD_DITHER;
            else if (std::strcmp(tok[1], "PIXEL_LIGHT") == 0) d.shade = LOOK_SHADE_PIXEL_LIGHT;
            else { ok = fail("SHADE takes FLAT, BEVEL, GOURAUD_DITHER or PIXEL_LIGHT"); break; }
            have[K_SHADE] = true;
            at[K_SHADE] = g_line;
        } else if (std::strcmp(tok[0], "TEX") == 0) {
            if (have[K_TEX]) { ok = fail("second TEX line"); break; }
            if (nt == 2 && std::strcmp(tok[1], "NONE") == 0) {
                d.tex = LOOK_TEX_NONE;
                d.tex_value = 0;
            } else if (nt == 3 && std::strcmp(tok[1], "NEAREST") == 0) {
                u32 n = 0;
                if (!is_uint(tok[2], &n)) { ok = fail("TEX NEAREST takes a count"); break; }
                if (n < 1u || n > LOOK_MAX_TEX_COUNT) { ok = fail("TEX NEAREST count outside 1..8"); break; }
                d.tex = LOOK_TEX_NEAREST;
                d.tex_value = n;
            } else if (nt == 3 && std::strcmp(tok[1], "LINEAR") == 0) {
                u32 n = 0;
                if (!is_uint(tok[2], &n)) { ok = fail("TEX LINEAR takes a size"); break; }
                if (n < LOOK_MIN_TEX_SIZE || n > LOOK_MAX_TEX_SIZE || (n & (n - 1u)) != 0) {
                    ok = fail("TEX LINEAR size is not a power of 2 in 16..256");
                    break;
                }
                d.tex = LOOK_TEX_LINEAR;
                d.tex_value = n;
            } else {
                ok = fail("TEX takes NONE, NEAREST count or LINEAR size");
                break;
            }
            have[K_TEX] = true;
            at[K_TEX] = g_line;
        } else if (std::strcmp(tok[0], "TRANSP") == 0) {
            if (have[K_TRANSP]) { ok = fail("second TRANSP line"); break; }
            if (nt != 2) { ok = fail("TRANSP takes DITHER or ALPHA"); break; }
            if (std::strcmp(tok[1], "DITHER") == 0) d.transp = LOOK_TR_DITHER;
            else if (std::strcmp(tok[1], "ALPHA") == 0) d.transp = LOOK_TR_ALPHA;
            else { ok = fail("TRANSP takes DITHER or ALPHA"); break; }
            have[K_TRANSP] = true;
            at[K_TRANSP] = g_line;
        } else if (std::strcmp(tok[0], "SHADOW") == 0) {
            if (have[K_SHADOW]) { ok = fail("second SHADOW line"); break; }
            if (nt != 2) { ok = fail("SHADOW takes NONE, CONTACT, BAKED or BLOB_AO"); break; }
            if (std::strcmp(tok[1], "NONE") == 0) d.shadow = LOOK_SH_NONE;
            else if (std::strcmp(tok[1], "CONTACT") == 0) d.shadow = LOOK_SH_CONTACT;
            else if (std::strcmp(tok[1], "BAKED") == 0) d.shadow = LOOK_SH_BAKED;
            else if (std::strcmp(tok[1], "BLOB_AO") == 0) d.shadow = LOOK_SH_BLOB_AO;
            else { ok = fail("SHADOW takes NONE, CONTACT, BAKED or BLOB_AO"); break; }
            have[K_SHADOW] = true;
            at[K_SHADOW] = g_line;
        } else if (std::strcmp(tok[0], "AA") == 0) {
            if (have[K_AA]) { ok = fail("second AA line"); break; }
            if (nt != 3) { ok = fail("AA takes base and enh"); break; }
            u32 b = 0, e = 0;
            if (!parse_aa(tok[1], &b) || !parse_aa(tok[2], &e)) { ok = fail("AA takes NONE or MSAA4 on each side"); break; }
            d.aa_base = b;
            d.aa_enh = e;
            have[K_AA] = true;
            at[K_AA] = g_line;
        } else if (std::strcmp(tok[0], "LIGHTS") == 0) {
            if (have[K_LIGHTS]) { ok = fail("second LIGHTS line"); break; }
            if (nt != 3) { ok = fail("LIGHTS takes key and points"); break; }
            u32 key = 0, pts = 0;
            if (!is_uint(tok[1], &key)) { ok = fail("LIGHTS key outside 0..1"); break; }
            if (key > 1u) { ok = fail("LIGHTS key outside 0..1"); break; }
            if (!is_uint(tok[2], &pts)) { ok = fail("LIGHTS points outside 0..4"); break; }
            if (pts > LOOK_MAX_POINT_LIGHTS) { ok = fail("LIGHTS points outside 0..4"); break; }
            d.light_key = key;
            d.light_points = pts;
            have[K_LIGHTS] = true;
            at[K_LIGHTS] = g_line;
        } else if (std::strcmp(tok[0], "FX") == 0) {
            if (have[K_FX]) { ok = fail("second FX line"); break; }
            if (nt < 2) { ok = fail("FX takes NONE or flags"); break; }
            if (nt == 2 && std::strcmp(tok[1], "NONE") == 0) {
                d.fx = 0;
            } else {
                u32 fx = 0;
                for (int i = 1; i < nt; i++) {
                    u32 before = fx;
                    if (!parse_fx(tok[i], &fx)) { ok = fail("unknown FX flag '%s'", tok[i]); break; }
                    if (fx == before) { ok = fail("FX repeats flag %s", tok[i]); break; }
                }
                if (!ok) break;
                d.fx = fx;
            }
            have[K_FX] = true;
            at[K_FX] = g_line;
        } else if (std::strcmp(tok[0], "TRIS") == 0) {
            if (have[K_TRIS]) { ok = fail("second TRIS line"); break; }
            if (nt != 2) { ok = fail("TRIS takes a count"); break; }
            u32 n = 0;
            if (!is_uint(tok[1], &n)) { ok = fail("TRIS takes a count"); break; }
            if (n < 1u || n > LOOK_MAX_TRIS) { ok = fail("TRIS outside 1..65535"); break; }
            d.tris = n;
            have[K_TRIS] = true;
            at[K_TRIS] = g_line;
        } else {
            ok = fail("unknown keyword '%s'", tok[0]);
            break;
        }
    }
    std::fclose(f);
    if (!ok) return false;
    for (u32 i = 0; i < K_COUNT; i++) {
        if (!have[i]) return fail("missing %s", k_item[i]);
    }
    if (!cross_rules(d, at)) return false;
    *out = d;
    return true;
}