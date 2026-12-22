// tools/pal_check.cpp — M3t D217: the off-palette check. Pure host code: the
// caller reads the .ksplash and hands the bytes; this decodes them with
// splash_decode and compares every pixel's RGB against the era's allowed
// colours (slots 0..era_n-1) or the System's (slots 24..31). No platform, no
// file I/O, no engine change. The decode target is the largest image the
// decoder accepts (640x512 RGBA8); a static buffer is fine, the tool and the
// test are both single-threaded and run one check at a time.
#include "pal_check.h"
#include "splash.h"

const char* pc_err_name(PcErr e) {
    switch (e) {
        case PC_OK:      return "ok";
        case PC_PROFILE: return "profile";
        case PC_SLACK:   return "slack";
        case PC_DECODE:  return "decode";
        case PC_LEVEL:   return "level";
        case PC_OFF:     return "off";
    }
    return "?";
}

static u8 g_rgba[640u * 512u * 4u];

bool pal_same_system(const LookPalette& a, const LookPalette& b) {
    for (u32 i = 24; i < PAL_MAX_ENTRIES; i++) {
        if (a.rgb[i][0] != b.rgb[i][0] || a.rgb[i][1] != b.rgb[i][1] ||
            a.rgb[i][2] != b.rgb[i][2]) {
            return false;
        }
    }
    return true;
}

PcResult pal_check_splash(const LookPalette& pal, u32 era_n, u8 level,
                          const u8* data, size_t n) {
    PcResult r;
    r.err = PC_OK;
    r.x = 0;
    r.y = 0;
    r.rgb[0] = r.rgb[1] = r.rgb[2] = 0;
    r.off_pixels = 0;
    r.colours_used = 0;

    // 1. era_n outside 1..24 (a true-colour profile is passed as 0).
    if (era_n < 1u || era_n > 24u) {
        r.err = PC_PROFILE;
        return r;
    }

    // 2. the palette must be a full 32-entry table whose slack slots era_n..23
    //    are zero (an unused slot holding a colour is a refusal, not a hole).
    if (pal.n != PAL_MAX_ENTRIES) {
        r.err = PC_SLACK;
        return r;
    }
    for (u32 i = era_n; i < 24u; i++) {
        if (pal.rgb[i][0] || pal.rgb[i][1] || pal.rgb[i][2]) {
            r.err = PC_SLACK;
            return r;
        }
    }

    // 3. decode; a malformed .ksplash is PC_DECODE.
    SplashInfo info;
    if (!splash_decode(data, n, &info, g_rgba, sizeof g_rgba)) {
        r.err = PC_DECODE;
        return r;
    }

    // 4. the decoded level must be the profile's level.
    if ((u32)info.level != (u32)level) {
        r.err = PC_LEVEL;
        return r;
    }

    // The allowed colours: the era's slots 0..era_n-1 and the System's
    // 24..31, deduplicated (an era slot and a System slot may share a value,
    // e.g. black). The slack slots era_n..23 are not allowed. At most 32.
    u8 av[PAL_MAX_ENTRIES][3];
    u32 nav = 0;
    for (u32 s = 0; s < PAL_MAX_ENTRIES; s++) {
        if (s >= era_n && s < 24u) continue;
        bool dup = false;
        for (u32 i = 0; i < nav; i++) {
            if (av[i][0] == pal.rgb[s][0] && av[i][1] == pal.rgb[s][1] &&
                av[i][2] == pal.rgb[s][2]) {
                dup = true;
                break;
            }
        }
        if (!dup) {
            av[nav][0] = pal.rgb[s][0];
            av[nav][1] = pal.rgb[s][1];
            av[nav][2] = pal.rgb[s][2];
            nav++;
        }
    }

    // 5. every pixel, the last row and column included. A pixel outside the
    //    allowed colours is off-palette: the first in row order (y outer, x
    //    inner) is reported, off_pixels counts all of them. A pixel inside is
    //    marked, so colours_used (PC_OK only) is the distinct count.
    const u32 w = info.w;
    const u32 h = info.h;
    bool seen[PAL_MAX_ENTRIES] = {};
    for (u32 y = 0; y < h; y++) {
        for (u32 x = 0; x < w; x++) {
            const u8* px = g_rgba + ((size_t)y * w + x) * 4u;
            u8 pr = px[0], pg = px[1], pb = px[2];
            int mi = -1;
            for (u32 i = 0; i < nav; i++) {
                if (av[i][0] == pr && av[i][1] == pg && av[i][2] == pb) {
                    mi = (int)i;
                    break;
                }
            }
            if (mi < 0) {
                r.off_pixels++;
                if (r.off_pixels == 1u) {
                    r.x = x;
                    r.y = y;
                    r.rgb[0] = pr;
                    r.rgb[1] = pg;
                    r.rgb[2] = pb;
                }
            } else {
                seen[mi] = true;
            }
        }
    }
    if (r.off_pixels > 0u) {
        r.err = PC_OFF;
        return r;
    }
    for (u32 i = 0; i < nav; i++) {
        if (seen[i]) r.colours_used++;
    }
    r.err = PC_OK;
    return r;
}
