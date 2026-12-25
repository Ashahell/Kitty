#pragma once
// type.h — D341: the game's second lettering, for the pages of the later Cores. Our own drawing, as strokes: a letter
// is lines and arcs, and the font's texture holds how far each texel is from them (FS_text makes edges of it), so
// one drawing serves every size and weight. Pure: no platform, no render, no allocation.
#include "platform.h"

// The font texture: the 8x8 atlas (font.h) in its top left corner, under it 16 x 6 cells of 32x48.
constexpr u32 TYPE_TEX_W = 512, TYPE_TEX_H = 384, TYPE_TEX_BYTES = TYPE_TEX_W * TYPE_TEX_H * 4u;
constexpr u32 TYPE_TOP = 48, TYPE_CELL_W = 32, TYPE_CELL_H = 48, TYPE_COLS = 16;
constexpr float TYPE_SCALE = 1.4f;         // texels for a unit; a capital is 14 units high
constexpr float TYPE_X = 5.0f, TYPE_Y = 28.0f;   // a letter's origin in its cell: left, and the baseline

// How FS_text draws it; UiQuad's u is the place in the texture plus this. 0 is the 8x8 font.
constexpr float TYPE_BOLD_MORE = 1.0f;     // units a bold letter takes more
enum TypeStyle : u8 { TYPE_REGULAR = 1, TYPE_BOLD = 2, TYPE_HARD = 3, TYPE_HARD_BOLD = 4 };

// The last cell is no letter: what is outside a quarter of a circle, to round a corner with. In texels of its cell.
constexpr u32 TYPE_CORNER = 95;
constexpr float TYPE_CORNER_AT = 4.0f, TYPE_CORNER_R = 24.0f;

float type_advance(char c);                // units
float type_width(const char* s);           // units
void type_texture(u8* rgba);               // the whole texture, TYPE_TEX_BYTES
