// boing.cpp — D316: see boing.h.
#include "boing.h"
#include "font.h"
#include <cstring>

namespace {

constexpr i32 ONE = 0x10000;
constexpr i32 R = 24, LEFT = 10, RIGHT = 310, TOP = 22, FLOOR = 226;    // the ball, and the room around it
constexpr i32 GRAVITY = ONE * 3 / 20, PUSH = ONE * 3 / 50;
constexpr i32 BOUNCE = 5 * ONE, KICK = 4 * ONE, VX_MAX = 3 * ONE, VY_MAX = 15 * ONE / 2;
constexpr u32 KICK_REST = 20;
constexpr i32 FLOPPY = 8;       // half its size

i32 clamp(i32 v, i32 lo, i32 hi) { return v < lo ? lo : v > hi ? hi : v; }

u32 isqrt(u32 v) {
    u32 r = 0;
    while ((r + 1) * (r + 1) <= v) r++;
    return r;
}

// sin of n/64 of a turn, times 256, for n 0..16.
constexpr i32 k_sin[17] = { 0, 25, 50, 74, 98, 121, 142, 162, 181, 198, 213, 226, 237, 245, 251, 255, 256 };

constexpr u8 PANEL = 0, GOLD = 7, EDGE = 12, WHITE = 13, RED = 14;

}  // namespace

void boing_init(BoingState& s) {
    std::memset(&s, 0, sizeof s);
    s.x = 90 * ONE;
    s.y = 120 * ONE;
    s.vx = 3 * ONE / 2;
}

bool boing_done(const BoingState& s) { return s.got >= BOING_GOAL; }

void boing_floppy(u32 n, i32* x, i32* y) {
    // Low ones first, that the ball reaches by itself; the high ones need a kick.
    static const i16 at[BOING_GOAL][2] = { { 220, 170 }, { 70, 180 }, { 160, 140 }, { 270, 150 }, { 40, 120 },
                                           { 200, 90 }, { 100, 70 }, { 285, 60 }, { 35, 50 }, { 160, 42 } };
    n %= BOING_GOAL;
    *x = at[n][0];
    *y = at[n][1];
}

void boing_tick(BoingState& s, u8 dirs, bool kick) {
    bool done = boing_done(s);
    if (!done) {
        s.tick++;
        if (dirs & DIR_E) s.vx += PUSH;
        if (dirs & DIR_W) s.vx -= PUSH;
        if (s.rest) s.rest--;
        else if (kick) { s.vy -= KICK; s.rest = KICK_REST; }
    }
    s.vx = clamp(s.vx, -VX_MAX, VX_MAX);
    s.vy = clamp(s.vy + GRAVITY, -VY_MAX, VY_MAX);
    s.x += s.vx;
    s.y += s.vy;
    if (s.x < (LEFT + R) * ONE) { s.x = (LEFT + R) * ONE; s.vx = -s.vx; }
    if (s.x > (RIGHT - R) * ONE) { s.x = (RIGHT - R) * ONE; s.vx = -s.vx; }
    if (s.y < (TOP + R) * ONE) { s.y = (TOP + R) * ONE; s.vy = 0; }
    if (s.y > (FLOOR - R) * ONE) {               // a hard landing jumps back a little higher, never lower
        s.y = (FLOOR - R) * ONE;
        s.vy = -(s.vy * 4 / 5 > BOUNCE ? s.vy * 4 / 5 : BOUNCE);
    }
    s.rot = (s.rot + (s.vx < 0 ? 63u : 1u)) & 63u;
    if (done) return;
    i32 fx = 0, fy = 0;
    boing_floppy(s.got, &fx, &fy);
    i32 dx = (s.x >> 16) - fx, dy = (s.y >> 16) - fy;
    if (dx * dx + dy * dy <= (R + FLOPPY) * (R + FLOPPY)) s.got++;
}

u32 boing_frame(const BoingState& s, UiQuad* out, u32 cap, u32* nrect) {
    static UiFrame f = {};                       // off the AROS stack
    u32 total = 0;
    bool fits = true;
    auto flush = [&]() {
        if (total + f.nquad > cap) fits = false;
        else { std::memcpy(out + total, f.quads, f.nquad * sizeof(UiQuad)); total += f.nquad; }
        f.nrect = f.nquad = 0;
    };
    auto rect = [&](i32 x0, i32 y0, i32 x1, i32 y1, u8 pal) {
        frame_rect(&f, (float)x0, (float)y0, (float)x1, (float)y1, pal);
        if (f.nquad == UI_QUAD_MAX) flush();
    };
    f.nrect = f.nquad = 0;
    rect(0, 0, (i32)UI_W, (i32)UI_H, PANEL);
    // The wall's grid and the floor's edge.
    for (i32 x = LEFT; x <= RIGHT; x += 20) rect(x, TOP, x + 1, FLOOR, EDGE);
    for (i32 y = TOP; y < FLOOR; y += 20) rect(LEFT, y, RIGHT, y + 1, EDGE);
    rect(LEFT, FLOOR, RIGHT, FLOOR + 2, WHITE);
    i32 bx = s.x >> 16, by = s.y >> 16;
    // Its shadow on the floor is where it will land.
    i32 sw = R - (FLOOR - R - by) / 12;
    rect(bx - sw, FLOOR + 3, bx + sw, FLOOR + 6, EDGE);
    if (!boing_done(s)) {
        i32 x = 0, y = 0;
        boing_floppy(s.got, &x, &y);
        rect(x - FLOPPY, y - FLOPPY, x + FLOPPY, y + FLOPPY, GOLD);
        rect(x - 4, y - FLOPPY, x + 4, y - 3, WHITE);
        rect(x + 1, y - 7, x + 3, y - 4, PANEL);
        rect(x - 6, y, x + 6, y + FLOPPY, WHITE);
    }
    // The ball: rows of two pixels, cut where the checks of a turning globe change. It leans.
    for (i32 row = -R; row < R; row += 2) {
        i32 half = (i32)isqrt((u32)(R * R - (row + 1) * (row + 1)));
        u32 band = (u32)(row + R) / 6u, turn = (s.rot + (u32)(row + R) / 4u) & 63u;
        i32 from = -half;
        // Longitudes -16..16 of 64; a check is 8 wide.
        for (i32 lon = -16; lon < 16;) {
            i32 next = lon + 8 - (i32)((u32)(lon + 64 + (i32)turn) & 7u);
            if (next > 16) next = 16;
            i32 to = next < 0 ? -(half * k_sin[-next] / 256) : half * k_sin[next] / 256;
            u32 check = ((u32)(lon + 64 + (i32)turn) >> 3) + band;
            if (to > from) rect(bx + from, by + row, bx + to, by + row + 2, check & 1u ? RED : WHITE);
            from = to;
            lon = next;
        }
    }
    flush();
    *nrect = total;
    auto text = [&](float x, float y, const char* t, u8 pal) { page_text(&f, x, y, t, pal); flush(); };
    auto mid = [&](float y, const char* t, u8 pal) { text(160.0f - (float)std::strlen(t) * (float)FONT_GLYPH_W / 2.0f, y, t, pal); };
    text(12, 7, "Boing!  FF #1121", GOLD);
    char n[8] = "0/10";
    n[0] = (char)('0' + s.got % 10u);
    if (boing_done(s)) std::memcpy(n, "10/10", 6);
    text(308.0f - (float)std::strlen(n) * (float)FONT_GLYPH_W, 7, n, WHITE);
    if (boing_done(s)) {
        char t[24] = "All ten, in 000 seconds";
        u32 sec = s.tick / 50u > 999u ? 999u : s.tick / 50u;
        t[12] = (char)('0' + sec / 100u);
        t[13] = (char)('0' + sec / 10u % 10u);
        t[14] = (char)('0' + sec % 10u);
        if (sec < 100u) std::memmove(t + 12, t + 13, 11);
        if (sec < 10u) std::memmove(t + 12, t + 13, 10);
        mid(104, t, GOLD);
        mid(240, "fire: back to Frederick", GOLD);
    } else mid(240, "arrows: push   fire: kick", GOLD);
    return fits ? total : 0u;
}
