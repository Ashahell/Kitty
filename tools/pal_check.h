#pragma once
// tools/pal_check.h — M3t D217: the off-palette check (art bible v2a §10,
// engine rev 5 §4.13: kitty-pal "rejects off-palette art"). Pure host code: no
// platform header, no file I/O, the caller reads the .ksplash and hands the
// bytes. It answers one question — does every pixel of a .ksplash use only its
// era's slots or the System's slots of a 32-entry palette? — and nothing else;
// no engine change rides on it. The .kpal grammar is tools/pal_parse, the
// profile is tools/look_parse, the record and its checks are src/look.
#include "look.h"

// The verdict of one check, in the order pal_check_splash tests them: the first
// failure wins. PC_PROFILE is a true-colour profile (era_n 0); PC_SLACK a
// palette that is not a full 32-entry table with zero slack slots; PC_DECODE a
// malformed .ksplash; PC_LEVEL a decoded level that is not the profile's; PC_OFF
// a pixel outside the allowed colours.
enum PcErr : u8 { PC_OK = 0, PC_PROFILE, PC_SLACK, PC_DECODE, PC_LEVEL, PC_OFF };

// The error's name for the command line: "ok", "profile", "slack", "decode",
// "level", "off".
const char* pc_err_name(PcErr);

// The result of one check. On PC_OK, colours_used is the number of distinct RGB
// values in the image and x/y/rgb/off_pixels are zero. On PC_OFF, x/y/rgb are
// the first off-palette pixel in row order (y outer, x inner) and off_pixels
// counts every off-palette pixel. On any other error the rest is zero.
struct PcResult {
    PcErr err;
    u32 x, y;
    u8 rgb[3];
    u32 off_pixels;
    u32 colours_used;
};

// Check one .ksplash (the bytes the caller read) against an era palette. era_n
// is the profile's palette count — 0 for COLOUR TRUE, which the caller passes as
// 0 — and level its look level. The allowed colours are slots 0..era_n-1 (the
// era) and 24..31 (the System's own colours, art bible v2a §3.2) of pal. Every
// pixel is checked, the last row and column included.
PcResult pal_check_splash(const LookPalette& pal, u32 era_n, u8 level,
                          const u8* data, size_t n);

// True when slots 24..31 of a and b are equal (the System's colours match).
bool pal_same_system(const LookPalette& a, const LookPalette& b);
