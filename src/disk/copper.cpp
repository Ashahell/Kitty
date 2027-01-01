// copper.cpp — D369: Copper Run, a rough version.
#include "copper.h"
#include "font.h"
#include "../roomart/sprites.h"
#include <cstring>

namespace {
// The masterpiece: a cat. Nobody would let C draw one either.
const char* const k_picture[COP_H] = {
    "..r........r..",
    "..rb......br..",
    "..rrrrrrrrrr..",
    "..rbbrrrrbbr..",
    "..rbbrrrrbbr..",
    "b.rrrrbbrrrr.b",
    "bb.rrrrrrrr.bb",
    "..bbrrrrrrbb.." };
constexpr i32 SPEED = 2, SHOT = 5, HIT = 20 * 16, BACK = 8 * 16;
constexpr u32 SHOW = 200;
u32 rnd(CopGame& g, u32 n) { g.seed = g.seed * 1103515245u + 12345u; return (g.seed >> 16) % n; }
u32 stage(const CopGame& g) { u32 done = g.all - g.left; return done * 100u < g.all * 35u ? 0 : done * 100u < g.all * 70u ? 1 : 2; }
i32 col_x(const CopGame& g, u32 c) { return cop_left(g) + (i32)c * COP_TW + COP_TW / 2; }

void throw_blot(CopGame& g, i32 x, i32 vx, i32 vy, u8 colour) {
    for (CopBlot& b : g.blot) if (!b.live) { b = { x * 16, (COP_PIC - 4) * 16, vx, vy, colour, 1 }; return; }
}
void attack(CopGame& g) {
    const u32 s = stage(g);
    if (g.ticks % (s == 0 ? 36u : s == 1 ? 48u : 42u)) return;
    const u8 colour = (u8)rnd(g, 2);
    const i32 x = col_x(g, rnd(g, COP_W)), v = s == 2 ? 28 : 24, high = COP_PIC - g.y;
    i32 vx = high > 0 ? (g.x - x) * v / high : 0;          // at her
    vx = vx > 26 ? 26 : vx < -26 ? -26 : vx;
    throw_blot(g, x, vx, -v, colour);
    if (s) { throw_blot(g, x, vx - 11, -v, colour); throw_blot(g, x, vx + 11, -v, colour); }
}
void brush(CopGame& g) {                     // it wipes out what is finished
    if (g.brush_t) {
        if (--g.brush_t) return;
        for (i32 y = COP_H - 1; y >= 0; y--) if (g.tile[y][g.brush] == CT_DONE) {
            g.tile[y][g.brush] = CT_OPEN;
            g.left++;
            g.noise |= 1u << PN_WIPED;
            return;
        }
        return;
    }
    if (!stage(g) || g.ticks % (stage(g) == 1 ? 260u : 190u)) return;
    const u32 from = rnd(g, COP_W);
    for (u32 i = 0; i < COP_W; i++) {
        const u32 c = (from + i) % COP_W;
        for (u32 y = 0; y < COP_H; y++) if (g.tile[y][c] == CT_DONE) { g.brush = (u8)c; g.brush_t = 75; g.noise |= 1u << PN_BRUSH; return; }
    }
}
void lands(CopGame& g, CopShot& s) {
    const i32 dx = s.x - cop_left(g);
    if (dx < 0 || dx >= (i32)COP_W * COP_TW) { if (s.y > COP_PIC + (i32)COP_H * COP_TH) s.live = 0; return; }
    const u32 c = (u32)(dx / COP_TW);
    if (g.brush_t && g.brush == c && s.y >= COP_PIC - 10) { g.brush_t = 0; s.live = 0; g.noise |= 1u << PN_COLUMN; return; }
    const i32 y = cop_open(g, c);
    if (y < 0) { if (s.y > COP_PIC + (i32)COP_H * COP_TH) s.live = 0; return; }
    if (s.y < COP_PIC + y * COP_TH) return;
    s.live = 0;
    if (cop_wants(c, (u32)y) != s.colour) { g.noise |= 1u << PN_WRONG; return; }
    g.tile[y][c] = CT_DONE;
    g.left--;
    g.noise |= 1u << PN_TILE;
    if (cop_open(g, c) < 0) {                // a whole column: the beam goes back a little
        g.beam -= BACK;
        if (g.beam < COP_TOP * 16) g.beam = COP_TOP * 16;
        g.noise |= 1u << PN_COLUMN;
    }
}
}  // namespace

u8 cop_wants(u32 x, u32 y) { return k_picture[y][x] == 'b' ? 1 : 0; }
u8 cop_colour(const CopGame& g, i32 y) { return (u8)((u32)(y + (i32)(g.ticks / 3u)) / (u32)COP_BAND % 2u); }
i32 cop_left(const CopGame& g) {
    if (!stage(g) || g.out) return 48;
    const i32 p = (i32)(g.ticks / 2u % 160u);
    return 48 + (p < 40 ? p : p < 120 ? 80 - p : p - 160);
}
i32 cop_open(const CopGame& g, u32 x) {
    for (i32 y = 0; y < (i32)COP_H; y++) if (g.tile[y][x] == CT_OPEN) return y;
    return -1;
}

void cop_init(CopGame& g, u32 seed) {
    g = {};
    g.seed = seed;
    g.x = 160;
    g.y = 90;
    g.beam = COP_TOP * 16;
    g.face = DIR_E;
    for (u32 y = 0; y < COP_H; y++) for (u32 x = 0; x < COP_W; x++) if (k_picture[y][x] != '.') { g.tile[y][x] = CT_OPEN; g.left++; }
    g.all = g.left;
}

void cop_tick(CopGame& g, u32 held, bool fires, bool again) {
    g.noise = 0;
    g.event = PE_NONE;
    const bool press = fires && !g.fired;
    g.fired = fires;
    if (g.done) return;
    if (g.out) {
        if (++g.wait >= SHOW) { g.done = 1; g.event = PE_DONE; g.noise = 1u << PN_WON; }
        return;
    }
    if (again || (g.over && ++g.wait > 50 && press)) {
        const u32 seed = g.seed;
        cop_init(g, seed);
        g.fired = fires;
        g.event = PE_AGAIN;
        return;
    }
    if (g.over) return;
    if (held || press) g.started = 1;
    if (!g.started) return;                  // it waits for her, the bands too
    g.ticks++;

    if (held & DIR_W) { g.x -= SPEED; g.face = DIR_W; }
    if (held & DIR_E) { g.x += SPEED; g.face = DIR_E; }
    if (held & DIR_N) g.y -= SPEED;
    if (held & DIR_S) g.y += SPEED;
    if (g.ticks % 3u == 0) g.beam++;
    const i32 high = g.beam / 16 + 12;
    g.x = g.x < 10 ? 10 : g.x > (i32)UI_W - 10 ? (i32)UI_W - 10 : g.x;
    g.y = g.y > COP_PIC - 20 ? COP_PIC - 20 : g.y;
    g.y = g.y < high ? high : g.y;           // the beam pushes her on
    const u8 colour = cop_colour(g, g.y);

    if (g.reload) g.reload--;
    if (fires && !g.reload) {
        for (CopShot& s : g.shot) if (!s.live) { s = { (i16)g.x, (i16)(g.y + 8), colour, 1 }; g.reload = 8; g.noise |= 1u << PN_SHOT; break; }
    }
    for (CopShot& s : g.shot) if (s.live) { s.y = (i16)(s.y + SHOT); if (s.y >= COP_PIC - 10) lands(g, s); }

    attack(g);
    brush(g);
    if (g.safe) g.safe--;
    for (CopBlot& b : g.blot) if (b.live) {
        b.x += b.vx;
        b.y += b.vy;
        const i32 bx = b.x / 16, by = b.y / 16;
        if (by < g.beam / 16 || bx < 0 || bx > (i32)UI_W) { b.live = 0; continue; }
        const i32 dx = bx - g.x, dy = by - g.y;
        if (dx * dx + dy * dy > 81) continue;
        if (b.colour == colour) { b.live = 0; g.noise |= 1u << PN_SOAK; continue; }
        if (g.safe) continue;
        b.live = 0;
        g.safe = 50;
        if (g.hits < 255) g.hits++;
        g.beam += HIT;
        g.noise |= 1u << PN_HIT;
    }
    if (!g.left) { g.out = 1; g.wait = 0; g.event = PE_OUT; g.noise |= 1u << PN_OUT; }
    else if (g.beam / 16 > COP_PIC - COP_NEAR) { g.over = 1; g.wait = 0; g.event = PE_OVER; g.noise |= 1u << PN_OVER; }
}

// ---- drawing ----
const u8 COP_COLOUR[16][3] = {
    { 0, 0, 0 }, { 0, 0, 0 }, { 255, 255, 255 }, { 74, 136, 255 }, { 240, 66, 66 }, { 22, 38, 92 }, { 86, 24, 40 },
    { 74, 26, 92 }, { 122, 34, 104 }, { 170, 52, 92 }, { 208, 88, 72 }, { 230, 134, 66 }, { 246, 186, 92 }, { 255, 221, 85 }, { 255, 136, 0 }, { 146, 150, 170 } };

namespace {
constexpr u8 BLACK = 1, WHITE = 2, BLUE = 3, RED = 4, IN_BLUE = 5, IN_RED = 6, BAR = 7, YELLOW = 13, ORANGE = 14, STONE = 15;
constexpr i32 BOTTOM = 227;
static UiFrame g_uf = {};                    // off the stack

struct Pen { UiQuad* out; u32 cap, n; bool fits; UiFrame* f; };
void flush(Pen& p) {
    if (p.n + p.f->nquad > p.cap) p.fits = false;
    else { std::memcpy(p.out + p.n, p.f->quads, p.f->nquad * sizeof(UiQuad)); p.n += p.f->nquad; }
    p.f->nrect = p.f->nquad = 0;
}
void rect(Pen& p, i32 x0, i32 y0, i32 x1, i32 y1, u8 pal) {
    x0 = x0 < 0 ? 0 : x0;
    y0 = y0 < 0 ? 0 : y0;
    x1 = x1 > (i32)UI_W ? (i32)UI_W : x1;
    y1 = y1 > (i32)UI_H ? (i32)UI_H : y1;
    if (x1 <= x0 || y1 <= y0) return;
    frame_rect(p.f, (float)x0, (float)y0, (float)x1, (float)y1, pal);
    if (p.f->nquad == UI_QUAD_MAX) flush(p);
}
void text(Pen& p, float x, float y, const char* t, u8 pal) { page_text(p.f, x, y, t, pal); flush(p); }
void mid(Pen& p, float y, const char* t, u8 pal) { text(p, 160.0f - (float)std::strlen(t) * (float)FONT_GLYPH_W / 2.0f, y, t, pal); }
void blob(Pen& p, i32 x, i32 y, u8 colour, i32 r, u8 edge) {     // red has a bar, blue has a dot
    rect(p, x - r, y - r + 2, x + r, y + r - 2, edge);
    rect(p, x - r + 2, y - r, x + r - 2, y + r, edge);
    rect(p, x - r + 1, y - r + 2, x + r - 1, y + r - 2, colour ? BLUE : RED);
    rect(p, x - r + 2, y - r + 1, x + r - 2, y + r - 1, colour ? BLUE : RED);
    if (colour) rect(p, x - 1, y - 1, x + 1, y + 1, WHITE); else rect(p, x - r + 2, y - 1, x + r - 2, y + 1, WHITE);
}
void kathy(Pen& p, i32 x, i32 y, bool flip) {
    for (i32 r = 0; r < 12; r++) for (i32 k = 0; k < 12;) {
        char ch = k_kitty[r][flip ? 11 - k : k];
        i32 k0 = k;
        while (k < 12 && k_kitty[r][flip ? 11 - k : k] == ch) k++;
        if (ch != '.') rect(p, x + (k0 * 16 + 6) / 12, y + (r * 16 + 6) / 12, x + (k * 16 + 6) / 12, y + ((r + 1) * 16 + 6) / 12, ch == 'k' ? BLACK : ch == 'w' ? WHITE : ORANGE);
    }
}
void bars(Pen& p, i32 y0, i32 y1, u32 t) {   // what the beam has drawn
    for (i32 y = y0; y < y1; y += 4) {
        const i32 k = (i32)((u32)(y / 4) + t / 6u) % 10;
        rect(p, 0, y, (i32)UI_W, y + 4 > y1 ? y1 : y + 4, (u8)(BAR + (k < 6 ? k : 10 - k)));
    }
}
}  // namespace

u32 cop_frame(const CopGame& g, UiQuad* out, u32 cap, u32* nrect) {
    Pen p = { out, cap, 0, true, &g_uf };
    g_uf.nrect = g_uf.nquad = 0;
    const i32 beam = g.done ? BOTTOM : g.out ? (g.beam / 16 + (i32)g.wait * 2 > BOTTOM ? BOTTOM : g.beam / 16 + (i32)g.wait * 2) : g.beam / 16;
    rect(p, 0, COP_TOP, (i32)UI_W, BOTTOM, BLACK);
    for (i32 y = COP_TOP; y < COP_PIC - 6;) {                    // the bands, and a Copper line between two
        const u8 c = cop_colour(g, y);
        i32 y0 = y;
        while (y < COP_PIC - 6 && cop_colour(g, y) == c) y++;
        rect(p, 0, y0, (i32)UI_W, y, c ? IN_BLUE : IN_RED);
        if (y0 > COP_TOP) rect(p, 0, y0, (i32)UI_W, y0 + 1, STONE);
    }
    bars(p, COP_TOP, beam, g.ticks);
    const i32 left = cop_left(g);
    rect(p, left - 6, COP_PIC - 6, left + (i32)COP_W * COP_TW + 6, COP_PIC + (i32)COP_H * COP_TH + 3, YELLOW);   // its frame
    rect(p, left - 3, COP_PIC - 3, left + (i32)COP_W * COP_TW + 3, COP_PIC + (i32)COP_H * COP_TH, BLACK);
    for (u32 y = 0; y < COP_H; y++) for (u32 x = 0; x < COP_W; x++) {
        if (g.tile[y][x] == CT_NONE) continue;
        const i32 tx = left + (i32)x * COP_TW, ty = COP_PIC + (i32)y * COP_TH;
        const u8 c = cop_wants(x, y);
        if (g.tile[y][x] == CT_DONE) { rect(p, tx, ty, tx + COP_TW, ty + COP_TH, c ? BLUE : g.out ? ORANGE : RED); continue; }
        rect(p, tx + 1, ty + 1, tx + COP_TW - 1, ty + COP_TH - 1, c ? IN_BLUE : IN_RED);
        const bool next = cop_open(g, x) == (i32)y;              // the one that is hit next
        if (c) rect(p, tx + 7, ty + 2, tx + 9, ty + 5, next ? WHITE : BLUE); else rect(p, tx + 4, ty + 3, tx + 12, ty + 4, next ? WHITE : RED);
    }
    if (g.brush_t) {
        const i32 x = left + g.brush * COP_TW, y = COP_PIC - 22 + (75 - g.brush_t) / 6;
        rect(p, x + 6, y - 6, x + 10, y + 4, ORANGE);
        rect(p, x + 2, y + 4, x + 14, y + 8, STONE);
        rect(p, x + 3, y + 8, x + 13, y + 12, g.brush_t / 5u % 2u ? WHITE : BLACK);
    }
    for (const CopShot& s : g.shot) if (s.live && !g.out) { rect(p, s.x - 2, s.y - 5, s.x + 2, s.y + 3, WHITE); rect(p, s.x - 1, s.y - 4, s.x + 1, s.y + 2, s.colour ? BLUE : RED); }
    for (const CopBlot& b : g.blot) if (b.live && !g.out) blob(p, b.x / 16, b.y / 16, b.colour, 6, b.colour == cop_colour(g, g.y) ? STONE : WHITE);
    if (!g.done && beam > COP_TOP) { rect(p, 0, beam - 2, (i32)UI_W, beam, YELLOW); rect(p, 0, beam, (i32)UI_W, beam + 2, WHITE); }
    if (!(g.safe / 4u % 2u)) kathy(p, g.x - 8, g.y - 8, g.face == DIR_W);
    rect(p, 0, 0, (i32)UI_W, COP_TOP - 1, BLACK);
    rect(p, 0, BOTTOM, (i32)UI_W, (i32)UI_H, BLACK);
    if (!g.out) { rect(p, 300, 4, 314, 14, WHITE); rect(p, 301, 5, 313, 13, cop_colour(g, g.y) ? BLUE : RED); }
    if (g.done) { rect(p, 40, 100, 280, 138, BLACK); rect(p, 42, 102, 278, 136, IN_BLUE); }
    flush(p);
    *nrect = p.n;                                // rects first, then text
    text(p, 4, 5, "The Masterpiece", ORANGE);
    char n[16] = "to do   ";
    const u32 v = g.left > 99 ? 99u : g.left;
    n[6] = v > 9 ? (char)('0' + v / 10) : ' ';
    n[7] = (char)('0' + v % 10);
    n[8] = 0;
    text(p, 218, 5, n, WHITE);
    static const char* const tip[4] = { "Your paint has the colour of your band", "Blots of your own colour do no harm", "Other blots bring the beam closer", "Finish the picture before the beam comes" };
    if (g.done) { mid(p, 107, "Graphics is awake!", WHITE); mid(p, 123, "fire: to the village", YELLOW); }
    mid(p, 231, g.out ? "The picture is whole!" : g.over ? "The beam is there, and it is not done" : g.brush_t ? "A brush! Shoot it before it wipes" : tip[g.ticks / 200u % 4u], g.over ? RED : YELLOW);
    mid(p, 243, g.out ? "\"One more line?\" No. It is finished." : g.over ? "FIRE: again" : "Arrows: fly   FIRE: paint   R: again", WHITE);
    if (!p.fits) { *nrect = 0; return 0; }
    return p.n;
}
