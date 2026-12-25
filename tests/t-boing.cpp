// t-boing.cpp — D316: Boing! can be won, stays in its room, and every picture fits.
#include <cstdio>
#include "boing.h"

static int g_fail = 0;
static void check(bool ok, const char* what) { if (!ok) { std::printf("FAIL %s\n", what); g_fail++; } }

int main() {
    static UiQuad q[BOING_QUADS];
    BoingState s;
    boing_init(s);
    // Left alone it bounces for ever, at the same height.
    i32 top = 1 << 30, low = 0;
    for (u32 i = 0; i < 3000; i++) {
        boing_tick(s, 0, false);
        i32 y = s.y >> 16;
        if (i > 200 && y < top) top = y;
        if (y > low) low = y;
        check((s.x >> 16) >= 34 && (s.x >> 16) <= 286 && y >= 46 && y <= 202, "the ball stays in the room");
    }
    check(low == 202 && top > 100 && top < 135, "it bounces by itself");
    check(!boing_done(s), "it does not win by itself");

    // Someone who pushes it to the floppy and kicks when it is higher wins.
    boing_init(s);
    u32 most = 0, bad = 0, n = 0;
    for (; n < 20000 && !boing_done(s); n++) {
        i32 fx = 0, fy = 0;
        boing_floppy(s.got, &fx, &fy);
        i32 dx = fx - (s.x >> 16) - (s.vx >> 16) * 12;
        boing_tick(s, dx > 4 ? DIR_E : dx < -4 ? DIR_W : (u8)0, (s.y >> 16) > fy && s.vy < 0);
        u32 nr = 0, k = boing_frame(s, q, BOING_QUADS, &nr);
        if (!k || !nr) bad++;
        if (k > most) most = k;
        for (u32 i = 0; i < k; i++) if (q[i].x0 < 0 || q[i].y0 < 0 || q[i].x1 > (float)UI_W || q[i].y1 > (float)UI_H || q[i].x1 <= q[i].x0) bad++;
    }
    std::printf("boing: won after %u ticks, at most %u quads\n", n, most);
    check(boing_done(s) && s.got == BOING_GOAL, "it can be won");
    check(bad == 0, "every picture fits");
    u32 t = s.tick, nr = 0;
    for (u32 i = 0; i < 500; i++) boing_tick(s, DIR_E, true);
    check(s.tick == t && s.got == BOING_GOAL, "after the last one the time stands");
    check(boing_frame(s, q, 20, &nr) == 0, "too few quads: nothing");
    std::printf(g_fail ? "FAIL t-boing\n" : "PASS t-boing\n");
    return g_fail != 0;
}
