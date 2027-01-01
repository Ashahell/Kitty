// beam.cpp — D367: The Beam, a rough version.
#include "beam.h"

#include <cstring>

#include "font.h"
#include "../roomart/sprites.h"

namespace {
#include "beam_levels.h"

constexpr i32 CELL = 16 * 16, WALK = 28, JUMP = 60, FALL = 3, FALL_MAX = 72;   // 1/16 pixels a tick
constexpr i32 FAR = 6 * CELL;            // the beam never is farther behind than this: just out of sight
constexpr u32 DEAD = 40, SHOW = 200;

char at(const BeamGame& g, i32 cx, i32 cy) { return cx < 0 || cx >= (i32)BEAM_W ? '#' : cy < 0 || cy >= g.rows ? '.' : g.map[cy][cx]; }
bool solid(const BeamGame& g, char c) { return c == '#' || (c == 'r' && g.colour == BC_RED) || (c == 'b' && g.colour == BC_BLUE); }
i32 cell_of(i32 v) { return v >= 0 ? v / CELL : -((CELL - 1 - v) / CELL); }
bool over(i32 x, i32 y, i32 cx, i32 cy) { return x < (cx + 1) * CELL && x + BEAM_KW > cx * CELL && y < (cy + 1) * CELL && y + BEAM_KH > cy * CELL; }

// A block she is already in does not hold her: it was not solid when she came.
bool blocked(const BeamGame& g, i32 x, i32 y, i32* bx, i32* by) {
    for (i32 cy = cell_of(y); cy <= cell_of(y + BEAM_KH - 1); cy++) for (i32 cx = cell_of(x); cx <= cell_of(x + BEAM_KW - 1); cx++)
        if (solid(g, at(g, cx, cy)) && !over(g.x, g.y, cx, cy)) { *bx = cx; *by = cy; return true; }
    return false;
}
void go_x(BeamGame& g, i32 dx) {
    i32 cx, cy;
    if (!dx) return;
    if (!blocked(g, g.x + dx, g.y, &cx, &cy)) g.x += dx;
    else g.x = dx > 0 ? cx * CELL - BEAM_KW : (cx + 1) * CELL;
}
i32 blit_x(const Blit& b, u32 ticks) {   // its left side
    if (!b.w) return 0;
    const i32 half = b.period / 2, p = (i32)(ticks % b.period), way = ((i32)b.to - (i32)b.from) * CELL;
    return ((i32)b.from + 1) * CELL + way * (p < half ? p : b.period - p) / half;
}
bool on_blit(const BeamGame& g, const Blit& b) {
    i32 x = blit_x(b, g.ticks);
    return b.w && g.x < x + b.w * CELL && g.x + BEAM_KW > x;
}
void stand(BeamGame& g) {                // at the last checkpoint
    i32 n = 0;
    for (i32 y = 0; y < g.rows; y++) for (i32 x = 0; x < (i32)BEAM_W; x++) if (k_level[g.level].map[y][x] == 'K' && n++ == g.save) {
        g.x = x * CELL + 3 * 16;
        g.y = (y + 1) * CELL - BEAM_KH;
    }
    g.vy = 0;
    g.ground = 1;
    g.coyote = g.wants = g.started = 0;
    g.colour = BC_RED;
    g.beam = g.y - FAR;
}
void saves(BeamGame& g) {
    i32 n = 0;
    for (i32 y = 0; y < g.rows; y++) for (i32 x = 0; x < (i32)BEAM_W; x++) if (k_level[g.level].map[y][x] == 'K') {
        if (n > g.save && g.ground && g.y >= y * CELL) g.save = (u8)n;
        n++;
    }
}
}  // namespace

void beam_load(BeamGame& g, u32 level) {
    g = {};
    g.level = (u8)(level <= BEAM_BOSS ? level : 0);
    if (g.level == BEAM_BOSS) return;
    const Level& l = k_level[g.level];
    g.rows = l.rows;
    g.face = DIR_E;
    for (u32 y = 0; y < g.rows; y++) for (u32 x = 0; x < BEAM_W; x++) {
        char c = l.map[y][x];
        g.map[y][x] = c == 'K' ? '.' : c;
        if (c == '*') g.count++;
    }
    stand(g);
}

void beam_tick(BeamGame& g, u32 held, bool fires, bool again) {
    g.noise = 0;
    g.event = BE_NONE;
    const bool press = fires && !g.fired, up = (held & DIR_N) != 0;
    if (up && !g.up) g.wants = 6;
    g.fired = fires;
    g.up = up;
    if (g.out) {
        if (++g.wait < SHOW) return;
        beam_load(g, g.level + 1u);
        g.fired = fires;
        g.up = up;
        g.event = BE_LEVEL;
        return;
    }
    if (again) {
        beam_load(g, g.level);
        g.fired = fires;
        g.up = up;
        g.event = BE_AGAIN;
        g.noise = 1u << BN_AGAIN;
        return;
    }
    const Level& l = k_level[g.level];
    g.ticks++;
    if (g.dead) { if (!--g.dead) stand(g); return; }
    if (held || press) g.started = 1;
    if (g.started) g.run++;

    if (press) { g.colour ^= 1u; g.noise |= 1u << (g.colour ? BN_BLUE : BN_RED); }
    if (g.ground >= 2) {                         // it carries her
        const Blit& b = l.blit[g.ground - 2];
        go_x(g, blit_x(b, g.ticks) - blit_x(b, g.ticks - 1u));
    }
    i32 way = (held & DIR_E ? 1 : 0) - (held & DIR_W ? 1 : 0);
    if (way) g.face = way > 0 ? DIR_E : DIR_W;
    go_x(g, way * WALK);

    if (g.ground) g.coyote = 4;
    else if (g.coyote) g.coyote--;
    if (g.wants && g.coyote) { g.vy = -JUMP; g.wants = g.coyote = 0; g.noise |= 1u << BN_JUMP; }
    if (g.wants) g.wants--;
    g.vy += FALL;
    if (g.vy > FALL_MAX) g.vy = FALL_MAX;
    const i32 y0 = g.y;
    i32 to = g.y + g.vy, cx, cy;
    g.ground = 0;
    if (blocked(g, g.x, to, &cx, &cy)) {
        if (g.vy > 0) { to = cy * CELL - BEAM_KH; g.ground = 1; } else to = (cy + 1) * CELL;
        g.vy = 0;
    }
    for (u32 i = 0; i < BEAM_BLITS; i++) {       // only from above
        const Blit& b = l.blit[i];
        const i32 top = b.row * CELL - BEAM_KH;
        if (on_blit(g, b) && g.vy >= 0 && y0 <= top && to >= top) { to = top; g.vy = 0; g.ground = (u8)(2u + i); }
    }
    g.y = to;
    for (const Wait& w : l.wait) {               // she passes a Copper line
        const i32 line = w.row * CELL + CELL / 2 - BEAM_KH / 2;
        if (w.row && y0 < line && to >= line && g.colour != w.colour) { g.colour = w.colour; g.noise |= 1u << BN_COPPER; }
    }
    saves(g);

    bool hurt = false;
    for (i32 y = cell_of(g.y); y <= cell_of(g.y + BEAM_KH - 1); y++) for (i32 x = cell_of(g.x); x <= cell_of(g.x + BEAM_KW - 1); x++) {
        if (at(g, x, y) == '*') {
            u32 n = 0;
            for (i32 r = 0; r < g.rows; r++) for (i32 c = 0; c < (i32)BEAM_W; c++) if (l.map[r][c] == '*') { if (r == y && c == x) g.shown |= (u8)(1u << n); n++; }
            g.map[y][x] = '.';
            g.got++;
            g.noise |= 1u << BN_LINE;
        }
        if (at(g, x, y) == 's' && g.y + BEAM_KH > y * CELL + 48 && g.y + 32 < (y + 1) * CELL) hurt = true;
    }
    if (g.started) g.beam += l.speed;
    if (g.beam < g.y - FAR) g.beam = g.y - FAR;
    if (hurt || g.beam > g.y + 64) {
        g.dead = DEAD;
        if (g.caught < 255) g.caught++;
        g.event = BE_DEAD;
        g.noise |= 1u << BN_DEAD;
        return;
    }
    if (g.y > g.rows * CELL) { g.out = 1; g.wait = 0; g.event = BE_OUT; g.noise |= 1u << BN_OUT; }
}

// ---- drawing ----
const u8 BEAM_COLOUR[16][3] = {
    { 0, 0, 0 }, { 0, 0, 0 }, { 255, 255, 255 }, { 62, 120, 235 }, { 226, 62, 62 }, { 44, 50, 104 }, { 66, 74, 138 },
    { 74, 26, 92 }, { 122, 34, 104 }, { 170, 52, 92 }, { 208, 88, 72 }, { 230, 134, 66 }, { 246, 186, 92 }, { 255, 221, 85 }, { 255, 136, 0 }, { 146, 150, 170 } };

namespace {
constexpr u8 BLACK = 1, WHITE = 2, BLUE = 3, RED = 4, DARK = 5, GRID = 6, BAR = 7, YELLOW = 13, ORANGE = 14, STONE = 15;
constexpr i32 C = 16, TOP = 19, BOTTOM = 227;
static UiFrame g_uf = {};                // off the stack

struct Pen { UiQuad* out; u32 cap, n; bool fits; UiFrame* f; };
void flush(Pen& p) {
    if (p.n + p.f->nquad > p.cap) p.fits = false;
    else { std::memcpy(p.out + p.n, p.f->quads, p.f->nquad * sizeof(UiQuad)); p.n += p.f->nquad; }
    p.f->nrect = p.f->nquad = 0;
}
void rect(Pen& p, i32 x0, i32 y0, i32 x1, i32 y1, u8 pal) {
    x0 = x0 < 0 ? 0 : x0;
    y0 = y0 < TOP - 19 ? 0 : y0;
    x1 = x1 > (i32)UI_W ? (i32)UI_W : x1;
    y1 = y1 > (i32)UI_H ? (i32)UI_H : y1;
    if (x1 <= x0 || y1 <= y0) return;
    frame_rect(p.f, (float)x0, (float)y0, (float)x1, (float)y1, pal);
    if (p.f->nquad == UI_QUAD_MAX) flush(p);
}
void text(Pen& p, float x, float y, const char* t, u8 pal) { page_text(p.f, x, y, t, pal); flush(p); }
void mid(Pen& p, float y, const char* t, u8 pal) { text(p, 160.0f - (float)std::strlen(t) * (float)FONT_GLYPH_W / 2.0f, y, t, pal); }
u8 bar_of(i32 y) { i32 k = (y / 8) % 10; return (u8)(BAR + (k < 6 ? k : 10 - k)); }   // the colours the Copper sets, line by line

void block(Pen& p, const BeamGame& g, char c, i32 x0, i32 x1, i32 y) {   // a run of the same cells
    if (c == '#') {
        rect(p, x0, y, x1, y + C, STONE);
        rect(p, x0, y, x1, y + 2, WHITE);
        rect(p, x0, y + C - 2, x1, y + C, GRID);
        return;
    }
    const u8 pal = c == 'r' ? RED : BLUE;
    if (solid(g, c)) {
        rect(p, x0, y, x1, y + C, pal);
        rect(p, x0, y, x1, y + 2, WHITE);
        for (i32 x = x0; x < x1; x += C) {       // red has bars, blue has dots
            if (c == 'r') rect(p, x + 2, y + 7, x + 14, y + 9, BLACK);
            else { rect(p, x + 4, y + 7, x + 6, y + 9, BLACK); rect(p, x + 10, y + 7, x + 12, y + 9, BLACK); }
        }
    } else for (i32 x = x0; x < x1; x += C) {    // only its corners are left
        rect(p, x + 1, y + 1, x + 4, y + 2, pal); rect(p, x + 12, y + 1, x + 15, y + 2, pal);
        rect(p, x + 1, y + 14, x + 4, y + 15, pal); rect(p, x + 12, y + 14, x + 15, y + 15, pal);
        if (c == 'r') rect(p, x + 6, y + 7, x + 10, y + 8, pal); else rect(p, x + 7, y + 7, x + 9, y + 9, pal);
    }
}
void noise_cell(Pen& p, i32 x, i32 y, u32 seed) {
    rect(p, x, y + 2, x + C, y + 14, BLACK);
    for (u32 i = 0; i < 6; i++) {
        seed = seed * 1103515245u + 12345u;
        i32 a = (i32)(seed >> 16 & 11u), b = (i32)(i * 2u + 2u);
        rect(p, x + a, y + b, x + a + 5, y + b + 1, i & 1u ? STONE : WHITE);
    }
}
void kathy(Pen& p, i32 x, i32 y, bool flip) {
    for (i32 r = 0; r < 12; r++) for (i32 k = 0; k < 12;) {
        char ch = k_kitty[r][flip ? 11 - k : k];
        i32 k0 = k;
        while (k < 12 && k_kitty[r][flip ? 11 - k : k] == ch) k++;
        if (ch != '.') rect(p, x + (k0 * 16 + 6) / 12, y + (r * 16 + 6) / 12, x + (k * 16 + 6) / 12, y + ((r + 1) * 16 + 6) / 12, ch == 'k' ? BLACK : ch == 'w' ? WHITE : ORANGE);
    }
}
void picture(Pen& p, const BeamGame& g) {    // the end: the beam draws it once, with the lines she found
    const i32 h = (BOTTOM - TOP + 1) / (g.count ? g.count : 1), beam = TOP + (i32)g.wait * 2;
    rect(p, 0, TOP, (i32)UI_W, BOTTOM, DARK);
    for (i32 i = 0; i < g.count; i++) for (i32 k = 0; k < 11; k++) {
        i32 y0 = TOP + i * h + k * h / 11, y1 = TOP + i * h + (k + 1) * h / 11;
        if (y1 > beam) y1 = beam;
        if (y1 > y0) rect(p, 0, y0, (i32)UI_W, y1, g.shown >> i & 1u ? (u8)(BAR + (k < 6 ? k : 10 - k)) : k % 4 ? DARK : GRID);
    }
    if (beam < BOTTOM) rect(p, 0, beam, (i32)UI_W, beam + 2, WHITE);
}
}  // namespace

u32 beam_frame(const BeamGame& g, UiQuad* out, u32 cap, u32* nrect) {
    Pen p = { out, cap, 0, true, &g_uf };
    g_uf.nrect = g_uf.nquad = 0;
    const Level& l = k_level[g.level];
    if (g.out) picture(p, g);
    else {
        const i32 cam = g.y / 16 - 88, beam = TOP + g.beam / 16 - cam;   // she stays at the same height, and sees what comes
        rect(p, 0, TOP, (i32)UI_W, BOTTOM, DARK);
        for (i32 y = TOP - (cam & 31); y < BOTTOM; y += 32) if (y >= TOP) rect(p, 0, y, (i32)UI_W, y + 1, GRID);
        for (i32 y = TOP - (cam & 7); y < beam && y < BOTTOM; y += 8) {  // what the beam has drawn
            i32 a = y < TOP ? TOP : y, b = y + 8 > beam ? beam : y + 8;
            if (b > a) rect(p, 0, a, (i32)UI_W, b, bar_of(cam + y - TOP + 800));
        }
        const i32 first = cell_of(cam * 16);
        for (i32 cy = first; cy <= first + 14; cy++) {
            const i32 y = TOP + cy * C - cam;
            for (i32 cx = 0; cx < (i32)BEAM_W;) {
                char c = cy < 0 ? (cx && cx < (i32)BEAM_W - 1 ? '.' : '#') : at(g, cx, cy);
                i32 x0 = cx++;
                if (c == '#' || c == 'r' || c == 'b') {
                    while (cx < (i32)BEAM_W && (cy < 0 ? (cx < (i32)BEAM_W - 1 ? '.' : '#') : at(g, cx, cy)) == c) cx++;
                    block(p, g, c, x0 * C, cx * C, y);
                } else if (c == 's') noise_cell(p, x0 * C, y, (u32)(cy * 31 + x0 * 17) + g.ticks / 3u * 7919u);
                else if (c == '*') {             // a line of the list
                    const i32 up = (i32)(g.ticks / 12u % 2u);
                    rect(p, x0 * C + 2, y + 3 - up, x0 * C + 14, y + 13 - up, BLACK);
                    rect(p, x0 * C + 3, y + 4 - up, x0 * C + 13, y + 12 - up, YELLOW);
                    rect(p, x0 * C + 5, y + 6 - up, x0 * C + 11, y + 7 - up, BLACK);
                    rect(p, x0 * C + 5, y + 9 - up, x0 * C + 9, y + 10 - up, BLACK);
                }
            }
        }
        for (const Wait& w : l.wait) if (w.row) {
            const i32 y = TOP + w.row * C + 8 - cam;
            const u8 pal = w.colour ? BLUE : RED;
            rect(p, 16, y - 1, (i32)UI_W - 16, y + 1, pal);
            for (i32 x = 16 + (i32)(g.ticks % 16u); x < (i32)UI_W - 20; x += 16) rect(p, x, y - 1, x + 4, y + 1, WHITE);
        }
        for (const Blit& b : l.blit) if (b.w) {
            const i32 x = blit_x(b, g.ticks) / 16, y = TOP + b.row * C - cam;
            rect(p, x, y, x + b.w * C, y + 8, YELLOW);
            rect(p, x, y, x + b.w * C, y + 2, WHITE);
            rect(p, x + 4, y + 4, x + b.w * C - 4, y + 5, BLACK);
        }
        if (beam > TOP - 3) { rect(p, 0, beam - 3, (i32)UI_W, beam, YELLOW); rect(p, 0, beam, (i32)UI_W, beam + 2, WHITE); }
        const i32 kx = g.x / 16 - 3, ky = TOP + 88 - 2;
        if (!g.dead) kathy(p, kx, ky, g.face == DIR_W);
        else for (u32 i = 0; i < 4; i++) noise_cell(p, kx + (i32)(i % 2u) * 8 - 4, ky + (i32)(i / 2u) * 8 - 4, g.ticks * 31u + i);
    }
    rect(p, 0, 0, (i32)UI_W, TOP - 1, BLACK);
    rect(p, 0, BOTTOM, (i32)UI_W, (i32)UI_H, BLACK);
    if (!g.out) { rect(p, 300, 4, 314, 14, WHITE); rect(p, 301, 5, 313, 13, g.colour ? BLUE : RED); }
    flush(p);
    *nrect = p.n;                                // rects first, then text
    text(p, 4, 5, l.name, ORANGE);
    char n[16] = "list 0/0";
    n[5] = (char)('0' + g.got);
    n[7] = (char)('0' + g.count);
    text(p, 218, 5, n, g.got == g.count ? YELLOW : WHITE);
    const u32 k = g.ticks / 150u % 3u;
    mid(p, 231, g.out ? (g.got == g.count ? "The whole picture!" : "Some lines of the list are missing") : g.dead ? "Caught! Back to the last safe floor" : l.tip[k], g.dead ? RED : YELLOW);
    mid(p, 243, g.out ? "Each line of the list is one colour" : "UP: jump   FIRE: change   R: again", WHITE);
    if (!p.fits) { *nrect = 0; return 0; }
    return p.n;
}
