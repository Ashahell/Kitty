// type.cpp — D341: see type.h.
#include "type.h"
#include "font.h"
#include <cmath>

// The middle of the pen's way, y up from the baseline: "x,y" goes on to a point, "/" lifts the pen, and
// "(cx,cy,rx,ry,from,to)" is an arc in degrees. The pen is two units wide.
static const char* const k_stroke[FONT_COUNT] = {
    "", "1,13 1,5 / 1,1 1,1.1", "1,13 1,10 / 3.8,13 3.8,10", "3,1 4.6,13 / 7,1 8.6,13 / 1,9 10,9 / 0.8,5 9.6,5",
    "(4.9,9.6,3.4,2.6,35,270) (4.9,4.4,3.7,2.6,90,-145) / 4.9,14 4.9,0",
    "1,1 10.4,13 / (2.9,10.6,1.9,2.4,0,360) / (8.6,3.4,1.9,2.4,0,360)",
    "9.8,1 2.7,9 (4.6,10.8,2.1,2.2,215,-45) 2,5.8 (4.2,3.7,3.2,2.7,140,330) 9,6.5", "1,13 1,10",
    "(6,6,5,9,130,230)", "(-2,6,5,9,50,-50)", "3.5,13 3.5,7 / 1,11.5 6,8.5 / 6,11.5 1,8.5", "1,6 8,6 / 4.5,9.5 4.5,2.5",
    "1.6,1.2 1,-1.5", "1,5.5 5,5.5", "1,1 1,1.1", "0.8,-1 6,14",
    "(4.9,7,3.9,6,0,360)", "1,10.6 4,13 4,1", "(4.6,9.4,3.5,3.6,165,-35) 1,1 8.2,1", "(4.3,10,3.2,3,150,-90) (4.3,4,3.7,3,90,-150)",
    "6.4,1 6.4,13 0.9,4.2 8.6,4.2", "7.6,13 2,13 1.5,7.4 (4.4,4.9,3.7,3.9,135,-145)", "6.6,13 1.9,7.2 / (4.8,4.8,3.8,3.8,0,360)",
    "1,13 8.2,13 3.4,1", "(4.7,10,3.1,3,0,360) / (4.7,4,3.7,3,0,360)", "(4.8,9.2,3.8,3.8,0,360) / 3,1 7.8,6.9",
    "1,1 1,1.1 / 1,7.6 1,7.7", "1.6,1.2 1,-1.5 / 1.6,7.6 1.6,7.7", "7.5,10 1,6 7.5,2", "1,7.8 8,7.8 / 1,4.2 8,4.2", "1,10 7.5,6 1,2",
    "(4,10,3,3,165,-70) 4,4.8 / 4,1 4,1.1",
    "(6.4,6,2.5,2.8,0,360) / 8.9,8.6 8.9,4.4 (10.3,4.6,1.4,1.6,180,360) 11.8,6.5 (6.4,6.5,5.4,6.3,0,300)",
    "0.8,1 5.6,13 10.4,1 / 2.5,5 8.7,5", "1,7.4 5,7.4 (5,10.2,2.8,2.8,-90,90) 1,13 1,1 5.3,1 (5.3,4.2,3.4,3.2,-90,90)",
    "(7,7,6,6,48,312)", "1,1 1,13 4.5,13 (4.5,7,5.7,6,90,-90) 1,1", "8,13 1,13 1,1 8.2,1 / 1,7.2 7.2,7.2", "8,13 1,13 1,1 / 1,7 7,7",
    "(7,7,6,6,48,360) 8,7", "1,1 1,13 / 10,1 10,13 / 1,7.2 10,7.2", "1,1 1,13", "6.5,13 6.5,4.5 (3.7,4.5,2.8,3.5,0,-160)",
    "1,1 1,13 / 9,13 1,5.4 / 4,8.2 9.4,1", "1,13 1,1 7.8,1", "1,1 1,13 6.5,4.5 12,13 12,1", "1,1 1,13 10,1 10,13",
    "(7,7,6,6,0,360)", "1,1 1,13 5,13 (5,9.8,3.4,3.2,90,-90) 1,6.6", "(7,7,6,6,0,360) / 8.6,4 12.4,0.4",
    "1,1 1,13 5,13 (5,9.8,3.4,3.2,90,-90) 1,6.6 / 5,6.6 8.8,1", "(4.9,10,3.6,3,35,270) (4.9,4,3.9,3,90,-145)",
    "0.8,13 9.2,13 / 5,13 5,1", "1,13 1,5.5 (5.3,5.5,4.3,4.5,180,360) 9.6,13", "0.8,13 5.4,1 10,13",
    "0.8,13 4.2,1 7.8,12.4 11.4,1 14.8,13", "1,13 9,1 / 9,13 1,1", "0.8,13 5,7 9.2,13 / 5,7 5,1", "1,13 8.6,13 1,1 8.8,1",
    "4,14 1,14 1,-1.5 4,-1.5", "0.8,14 6,-1", "1,14 4,14 4,-1.5 1,-1.5", "1,9 4,13 7,9", "0,-1.5 8,-1.5", "1,13.5 3,11.5",
    "8,9 8,1 / (4.5,5,3.5,4,0,360)", "1,13 1,1 / (4.5,5,3.5,4,0,360)", "(4.8,5,3.8,4,45,315)", "8,13 8,1 / (4.5,5,3.5,4,0,360)",
    "1,5 8.2,5 (4.6,5,3.6,4,0,315)", "(5,10.5,2.5,2.5,75,180) 2.5,1 / 0.8,9 5,9", "8,9 8,0 (4.6,0,3.4,3,0,-140) / (4.5,5,3.5,4,0,360)",
    "1,13 1,1 / 1,5.5 (4.25,5.7,3.25,3.3,180,0) 7.5,1", "1,9 1,1 / 1,12.4 1,12.6", "2.5,9 2.5,-1 (0.9,-1,1.6,2,0,-90) / 2.5,12.4 2.5,12.6",
    "1,13 1,1 / 7,9 1,4.2 / 3.4,6 7.4,1", "1,13 1,1", "1,9 1,1 / 1,6 (3.5,6.2,2.5,2.8,180,0) 6,1 / 6,6 (8.5,6.2,2.5,2.8,180,0) 11,1",
    "1,9 1,1 / 1,5.5 (4.25,5.7,3.25,3.3,180,0) 7.5,1", "(4.8,5,3.8,4,0,360)", "1,9 1,-3 / (4.5,5,3.5,4,0,360)", "8,9 8,-3 / (4.5,5,3.5,4,0,360)",
    "1,9 1,1 / 1,5.5 (4.2,5.8,3.2,3.2,180,75)", "(4,7.05,2.7,1.95,35,270) (4,3.05,2.9,2.05,90,-145)", "2.6,12 2.6,3.5 (4.8,3.5,2.2,2.5,180,280) / 0.8,9 5.4,9",
    "1,9 1,4.3 (4.25,4.3,3.25,3.3,180,360) 7.5,9 / 7.5,9 7.5,1", "0.8,9 4.2,1 7.6,9", "0.8,9 3.4,1 6,8.6 8.6,1 11.2,9", "1,9 7.2,1 / 7.2,9 1,1",
    "0.8,9 4.4,1 / 8,9 4,-1.4 2.6,-3 1,-3", "1,9 7,9 1,1 7.2,1",
    "4.6,14 3.4,14 2.6,13 2.6,8 1,6.2 2.6,4.4 2.6,-0.6 3.4,-1.6 4.6,-1.6", "1,14 1,-2", "1,14 2.2,14 3,13 3,8 4.6,6.2 3,4.4 3,-0.6 2.2,-1.6 1,-1.6",
    "1,5 2.4,6.6 4,6.2 5.6,5 7.2,4.8 8.4,6.4",
};

static float number(const char*& s) {
    float sign = 1.0f, v = 0.0f, part = 0.1f;
    if (*s == '-') { sign = -1.0f; s++; }
    for (; *s >= '0' && *s <= '9'; s++) v = v * 10.0f + (float)(*s - '0');
    if (*s == '.') for (s++; *s >= '0' && *s <= '9'; s++, part *= 0.1f) v += part * (float)(*s - '0');
    return v * sign;
}

// Every piece of the pen's way: fn(x0, y0, x1, y1).
template <class F> static void walk(const char* s, F fn) {
    float x = 0.0f, y = 0.0f;
    bool down = false;
    auto to = [&](float nx, float ny) {
        if (down) fn(x, y, nx, ny);
        x = nx; y = ny; down = true;
    };
    while (*s) {
        if (*s == ' ') { s++; continue; }
        if (*s == '/') { s++; down = false; continue; }
        bool arc = *s == '(';
        float v[6] = {};
        if (arc) s++;
        for (u32 i = 0; i < (arc ? 6u : 2u); i++) { v[i] = number(s); if (*s == ',') s++; }
        if (!arc) { to(v[0], v[1]); continue; }
        if (*s == ')') s++;
        u32 n = (u32)(std::fabs(v[5] - v[4]) / 15.0f) + 1u;
        for (u32 i = 0; i <= n; i++) {
            float a = (v[4] + (v[5] - v[4]) * (float)i / (float)n) * 0.01745329f;
            to(v[0] + v[2] * std::cos(a), v[1] + v[3] * std::sin(a));
        }
    }
}

float type_advance(char c) {
    if (c < (char)FONT_FIRST || c > (char)FONT_LAST) c = '?';
    if (c == ' ') return 5.0f;
    static float w[FONT_COUNT] = {};
    u32 i = (u32)c - FONT_FIRST;
    if (w[i] == 0.0f) {
        float most = 0.0f;
        walk(k_stroke[i], [&](float x0, float, float x1, float) { most = x0 > most ? x0 : most; most = x1 > most ? x1 : most; });
        w[i] = std::floor(most + 2.7f);
    }
    return w[i];
}

float type_width(const char* s) {
    float w = 0.0f;
    for (; *s; s++) w += type_advance(*s);
    return w;
}

// The alpha is 255 on the middle of the pen's way, and 32 less for each texel away from it.
static void cell(u8* rgba, u32 i) {
    struct Piece { float x0, y0, dx, dy, len2; };
    static Piece p[160] = {};
    u32 n = 0;
    walk(k_stroke[i], [&](float x0, float y0, float x1, float y1) {
        if (n == 160u) return;
        Piece& q = p[n++];
        q.x0 = TYPE_X + x0 * TYPE_SCALE; q.y0 = TYPE_Y - y0 * TYPE_SCALE;
        q.dx = (x1 - x0) * TYPE_SCALE; q.dy = (y0 - y1) * TYPE_SCALE;
        q.len2 = q.dx * q.dx + q.dy * q.dy;
    });
    for (u32 y = 0; n && y < TYPE_CELL_H; y++) for (u32 x = 0; x < TYPE_CELL_W; x++) {
        float best = 1e9f, px = (float)x + 0.5f, py = (float)y + 0.5f;
        for (u32 k = 0; k < n; k++) {
            float ax = px - p[k].x0, ay = py - p[k].y0;
            float t = p[k].len2 > 0.0f ? (ax * p[k].dx + ay * p[k].dy) / p[k].len2 : 0.0f;
            t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
            ax -= t * p[k].dx; ay -= t * p[k].dy;
            float d = ax * ax + ay * ay;
            if (d < best) best = d;
        }
        float a = 255.0f - 32.0f * std::sqrt(best);
        u8* o = rgba + ((TYPE_TOP + i / TYPE_COLS * TYPE_CELL_H + y) * TYPE_TEX_W + i % TYPE_COLS * TYPE_CELL_W + x) * 4u;
        o[3] = a > 0.0f ? (u8)a : 0u;
    }
}

void type_texture(u8* rgba) {
    static u8 old[FONT_ATLAS_BYTES] = {};
    font_atlas_build(old);
    for (u32 i = 0; i < TYPE_TEX_BYTES; i++) rgba[i] = 0;
    for (u32 y = 0; y < FONT_ATLAS_H; y++)
        for (u32 x = 0; x < FONT_ATLAS_W * 4u; x++) rgba[y * TYPE_TEX_W * 4u + x] = old[y * FONT_ATLAS_W * 4u + x];
    for (u32 i = 0; i < FONT_COUNT; i++) cell(rgba, i);
    for (u32 y = 0; y < TYPE_CELL_H; y++) for (u32 x = 0; x < TYPE_CELL_W; x++) {      // TYPE_CORNER
        float dx = TYPE_CORNER_AT + TYPE_CORNER_R - (float)x - 0.5f, dy = TYPE_CORNER_AT + TYPE_CORNER_R - (float)y - 0.5f;
        float a = 255.0f - 32.0f * (1.55f + TYPE_CORNER_R - std::sqrt(dx * dx + dy * dy));
        rgba[((TYPE_TOP + TYPE_CORNER / TYPE_COLS * TYPE_CELL_H + y) * TYPE_TEX_W + TYPE_CORNER % TYPE_COLS * TYPE_CELL_W + x) * 4u + 3u] =
            a <= 0.0f ? 0u : a >= 255.0f ? 255u : (u8)a;
    }
}
