#pragma once
// copper.h — D369: Copper Run, the boss of The Beam, a rough version (--beam 4). Graphics' masterpiece never wants to
// be finished. Kathy flies between the beam and the picture and shoots paint down at it. The Copper paints the field in
// red and blue bands, line by line: her paint has the colour of the band she is in, and blots of that colour do her no
// harm. A blot of the other colour lets the beam come closer. When it reaches the picture before that is finished, she
// has lost. Pure: pixels, 1/16 pixels and ticks, no platform.
#include "sim_types.h"
#include "menu.h"

constexpr u32 COP_W = 14, COP_H = 8, COP_SHOTS = 24, COP_BLOTS = 40;
constexpr i32 COP_TW = 16, COP_TH = 7, COP_TOP = 19, COP_PIC = 168, COP_BAND = 36, COP_NEAR = 44;   // a tile; the field; the picture; a band; how near it may come

enum CopTile : u8 { CT_NONE = 0, CT_OPEN, CT_DONE };
struct CopShot { i16 x, y; u8 colour, live; };
struct CopBlot { i32 x, y, vx, vy; u8 colour, live; };      // 1/16 pixels
struct CopGame {
    u8 tile[COP_H][COP_W];
    CopShot shot[COP_SHOTS];
    CopBlot blot[COP_BLOTS];
    i32 x, y, beam;              // Kathy's middle, pixels; the beam, 1/16 pixels
    u32 ticks, seed, wait;
    u16 left, all;               // tiles still open; of
    u8 face, fired, started, safe, reload, hits, over, out, done;
    u8 brush, brush_t;           // a brush over a column, and the ticks until it wipes a tile out
    u32 noise;
    u8 event;
};
enum CopNoise : u8 { PN_SHOT = 0, PN_TILE, PN_WRONG, PN_COLUMN, PN_SOAK, PN_HIT, PN_BRUSH, PN_WIPED, PN_OVER, PN_OUT, PN_WON, PN_COUNT };
enum CopEvent : u8 { PE_NONE = 0, PE_OUT, PE_OVER, PE_AGAIN, PE_DONE };

void cop_init(CopGame& g, u32 seed = 1);
void cop_tick(CopGame& g, u32 held, bool fire, bool again);
u8 cop_colour(const CopGame& g, i32 y);      // of the band at y: 0 red, 1 blue
i32 cop_left(const CopGame& g);              // the picture's left side: it sways
u8 cop_wants(u32 x, u32 y);                  // a tile's colour
i32 cop_open(const CopGame& g, u32 x);       // the first open tile of a column, or -1

u32 cop_frame(const CopGame& g, UiQuad* out, u32 cap, u32* nrect);   // as beam_frame, at most BEAM_QUADS
extern const u8 COP_COLOUR[16][3];
