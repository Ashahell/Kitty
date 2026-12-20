#pragma once
// font.h — M3o D187: the engine's original 8x8 bitmap font, the lettering of
// the settings menu and every later overlay (art bible v2a §7: an original
// "8x8 bitmap font in the spirit of the Amiga system font" — Topaz is not
// copied). The glyphs cover printable ASCII 0x20..0x7E (95 glyphs); the art
// lives in build/m3o-run/font_design.py, the design source this table was
// generated from, and was read back from rendered PNGs glyph by glyph.
//
// The module is pure data + a pure atlas builder: no plat, no render, no
// allocation, no file I/O, so t-menu links it alone. The renderer uploads the
// atlas built by font_atlas_build() as the font texture (D190); the menu lays
// glyph quads out of 8x8 cells (D189).
#include "platform.h"

constexpr u32 FONT_GLYPH_W = 8;      // one cell, logical pixels
constexpr u32 FONT_GLYPH_H = 8;
constexpr u32 FONT_COLS = 16;        // cells per atlas row
constexpr u32 FONT_ROWS = 6;         // ceil(95 / 16)
constexpr u32 FONT_ATLAS_W = FONT_COLS * FONT_GLYPH_W;   // 128
constexpr u32 FONT_ATLAS_H = FONT_ROWS * FONT_GLYPH_H;   // 48
constexpr u32 FONT_ATLAS_BYTES = FONT_ATLAS_W * FONT_ATLAS_H * 4u;   // 24576
constexpr u32 FONT_FIRST = 0x20;
constexpr u32 FONT_LAST = 0x7E;
constexpr u32 FONT_COUNT = FONT_LAST - FONT_FIRST + 1u;  // 95

// The 8 row bytes of a glyph: row 0 is the cell's top, bit 7 its leftmost
// pixel. The cells use rows 0..6 for capitals (row 6 the baseline) and rows
// 2..6 for the x-height, with descenders reaching row 7. Any byte outside
// 0x20..0x7E — and a NUL — maps to '?' (0x3F) so a stray byte never draws
// nothing; the NUL itself is still refused by text layout (it ends a string).
const u8* font_glyph(u8 ch);

// The atlas cell of a glyph: tx, ty = its top-left texel (multiples of 8) in
// the FONT_ATLAS_W x FONT_ATLAS_H atlas.
void font_cell(u8 ch, u32* tx, u32* ty);

// Fill rgba (FONT_ATLAS_BYTES, RGBA8, row-major top to bottom) with the
// atlas: a glyph's lit pixel is opaque white (255,255,255,255), everything
// else is transparent black (0,0,0,0), so the text shader's alpha test is the
// glyph mask. The renderer uploads these bytes as the font texture, and the
// hash is the atlas's own FNV-1a 64.
void font_atlas_build(u8* rgba);

// FNV-1a 64 over rgba[0..FONT_ATLAS_BYTES), one of the sim's constants
// (FNV_OFFSET / FNV_PRIME in sim_types.h, restated here so this module does
// not pull in the sim's types).
u64 font_atlas_hash(const u8* rgba);
