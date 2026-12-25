// boing.cpp — D316: see boing.h.
#include "boing.h"
#include "font.h"
#include <cstring>

namespace {

constexpr i32 ONE = 0x10000;
constexpr i32 R = 30, LEFT = 10, RIGHT = 310, TOP = 22, FLOOR = 226;    // the ball, and the room around it
constexpr i32 GRAVITY = ONE * 3 / 20, PUSH = ONE * 3 / 50;
constexpr i32 BOUNCE = 5 * ONE, KICK = 4 * ONE, VX_MAX = 3 * ONE, VY_MAX = 15 * ONE / 2;
constexpr u32 KICK_REST = 20;
constexpr i32 FLOPPY = 8;       // half its size

i32 clamp(i32 v, i32 lo, i32 hi) { return v < lo ? lo : v > hi ? hi : v; }

float root(float v) {                        // no library call on AROS
    if (v <= 0.0f) return 0.0f;
    float r = v > 1.0f ? v : 1.0f;
    for (u32 i = 0; i < 8; i++) r = 0.5f * (r + v / r);
    return r;
}

// The angle of (x, z), z not below 0, in turns: -0.25 to 0.25.
float angle(float x, float z) {
    float a = x < 0.0f ? -x : x;
    bool steep = a > z;
    float t = steep ? z / a : (z > 0.0f ? a / z : 0.0f);
    float r = t / (1.0f + 0.28125f * t * t) * 0.15915494f;
    if (steep) r = 0.25f - r;
    return x < 0.0f ? -r : r;
}

constexpr u8 PANEL = 0, SHADE = 1, WALL = 2, PALE = 4, GOLD = 7, EDGE = 12, WHITE = 13, DARK_RED = 14, RED = 24, LINE = 27;
constexpr i32 BACK = 204;       // where the wall meets the floor

// D334: the ball as the demo of 1984 had it: a globe of eight by sixteen checks on a leaning axis,
// lit from the upper left. The colour at a point of it, each from -1 to 1, y up.
u8 ball_at(float x, float y, u32 rot) {
    float z = root(1.0f - x * x - y * y);
    float ax = x * 0.940f - y * 0.342f, ay = x * 0.342f + y * 0.940f, up = ay < 0.0f ? -ay : ay;
    u32 band = up < 0.3827f ? 0u : up < 0.7071f ? 1u : up < 0.9239f ? 2u : 3u;
    if (ay < 0.0f) band++;                                  // the checks change at the equator too
    u32 check = (u32)((angle(ax, z) + 1.0f + (float)rot / 64.0f) * 16.0f);
    bool red = ((check + band) & 1u) != 0, lit = z * 0.75f - x * 0.45f + y * 0.45f > 0.12f;
    return red ? (lit ? RED : DARK_RED) : lit ? WHITE : PALE;
}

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
    // The grey wall with its purple grid, and the floor that comes towards us.
    rect(LEFT, TOP, RIGHT + 1, FLOOR + 1, WALL);
    for (i32 x = LEFT; x <= RIGHT; x += 20) rect(x, TOP, x + 1, BACK, LINE);
    for (i32 y = TOP + 2; y <= BACK; y += 20) rect(LEFT, y, RIGHT + 1, y + 1, LINE);
    rect(LEFT, BACK + 8, RIGHT + 1, BACK + 9, LINE);
    rect(LEFT, FLOOR, RIGHT + 1, FLOOR + 1, LINE);
    for (i32 x = LEFT; x <= RIGHT; x += 20) {
        for (i32 y = BACK; y < FLOOR; y += 2) {
            i32 at = x + (x - 160) * (y - BACK) / 90;
            if (at >= LEFT && at <= RIGHT) rect(at, y, at + 1, y + 2, LINE);
        }
    }
    i32 bx = s.x >> 16, by = s.y >> 16;
    // Its shadow on the wall, to the right of it.
    for (i32 row = -R; row < R; row += 2) {
        i32 half = (i32)root((float)(R * R - (row + 1) * (row + 1))), x0 = bx + 14 - half, x1 = bx + 14 + half;
        if (x1 > RIGHT) x1 = RIGHT;
        if (x1 > x0) rect(x0, by + row, x1, by + row + 2, SHADE);
    }
    if (!boing_done(s)) {
        i32 x = 0, y = 0;
        boing_floppy(s.got, &x, &y);
        if (s.tick / 12u % 2u) rect(x - FLOPPY - 3, y - FLOPPY - 3, x + FLOPPY + 3, y + FLOPPY + 3, WHITE);
        rect(x - FLOPPY - 1, y - FLOPPY - 1, x + FLOPPY + 1, y + FLOPPY + 1, EDGE);
        rect(x - FLOPPY, y - FLOPPY, x + FLOPPY, y + FLOPPY, GOLD);
        rect(x - 4, y - FLOPPY, x + 4, y - 3, WHITE);
        rect(x + 1, y - 7, x + 3, y - 4, PANEL);
        rect(x - 6, y, x + 6, y + FLOPPY, WHITE);
    }
    for (i32 row = 0; row < 2 * R; row++) {
        float y = ((float)(R - row) - 0.5f) / (float)R;
        i32 half = (i32)(root(1.0f - y * y) * (float)R + 0.5f), from = -half;
        u8 was = 0;
        for (i32 x = -half; x <= half; x++) {
            u8 c = x < half ? ball_at(((float)x + 0.5f) / (float)R, y, s.rot) : (u8)0;
            if (c == was) continue;
            if (was) rect(bx + from, by - R + row, bx + x, by - R + row + 1, was);
            from = x;
            was = c;
        }
    }
    bool ask = !s.got && s.tick < 300;           // what it is about, until the first is caught
    if (ask) rect(52, 84, 268, 118, PANEL);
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
        rect(52, 96, 268, 120, PANEL);
        flush();
        *nrect = total;
        mid(104, t, GOLD);
        mid(240, "fire: back to Frederick", GOLD);
    } else {
        if (ask) { mid(90, "Ten floppies are lost.", WHITE); mid(104, "Hit each with the ball!", WHITE); }
        mid(231, "Hit the floppy with the ball", WHITE);
        mid(243, "arrows: push   fire: kick up", GOLD);
    }
    return fits ? total : 0u;
}
