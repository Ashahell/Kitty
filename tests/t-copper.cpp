// t-copper.cpp — D369: Copper Run can be won by a player who looks a little ahead, and not by doing nothing.
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "copper.h"

static int g_fail;
static void check(bool ok, const char* what) { if (!ok) { std::printf("FAIL %s\n", what); g_fail++; } }
static const u32 k_way[9] = { 0, DIR_W, DIR_E, DIR_N, DIR_S, DIR_W | DIR_N, DIR_W | DIR_S, DIR_E | DIR_N, DIR_E | DIR_S };

// Every `slow` ticks it picks one of nine ways: the one without a hit that brings it over a tile of its band's colour.
static u32 pick(const CopGame& g, bool dodges) {
    static CopGame t;
    i32 best = -1000000;
    u32 way = 0;
    for (u32 w = 0; w < 9; w++) {
        t = g;
        i32 worth = 0;
        for (u32 k = 0; k < 20 && !t.out && !t.over; k++) { cop_tick(t, k < 10 ? k_way[w] : 0, true, false); }
        if (dodges) worth -= (t.hits - g.hits) * 5000;
        i32 near = 400;
        for (u32 c = 0; c < COP_W; c++) {
            i32 y = cop_open(t, c);
            const bool brush = t.brush_t && t.brush == c;
            if (y < 0 && !brush) continue;
            i32 d = std::abs(cop_left(t) + (i32)c * COP_TW + 8 - t.x) + (!brush && cop_wants(c, (u32)y) != cop_colour(t, t.y) ? 60 : 0) - (brush ? 50 : 0);
            if (d < near) near = d;
        }
        worth -= near * 4 + std::abs(t.y - 110) / 4;
        if (worth > best) { best = worth; way = w; }
    }
    return k_way[way];
}

int main() {
    static CopGame g;
    static UiQuad q[3000];
    const struct { u32 slow; bool dodges; const char* who; } k_who[] = { { 5, true, "quick" }, { 12, true, "slow" }, { 20, true, "very slow" }, { 12, false, "never dodges" } };
    for (const auto& w : k_who) {
        u32 won = 0, ticks = 0, hits = 0, most = 0;
        for (u32 seed = 1; seed <= 20; seed++) {
            cop_init(g, seed * 7919u);
            u32 held = 0;
            for (u32 t = 0; t < 12000 && !g.out && !g.over; t++) {
                if (t % w.slow == 0) held = pick(g, w.dodges);
                cop_tick(g, held, true, false);
                if (t % 40 == 0) { u32 nr = 0; check(cop_frame(g, q, 3000, &nr) > nr, "all of it can be drawn"); }
            }
            won += g.out;
            ticks += g.ticks;
            hits += g.hits;
            most = g.ticks > most ? g.ticks : most;
        }
        std::printf("%s: %u of 20 won, %u ticks on average, %u at most, %u hits a fight\n", w.who, won, ticks / 20, most, hits / 20);
        if (w.slow <= 12 && w.dodges) check(won >= 14, "who looks ahead wins most fights");
        if (!w.dodges) check(won <= 12, "who never dodges loses many of them");
    }
    cop_init(g);
    for (u32 t = 0; t < 500; t++) cop_tick(g, 0, false, false);
    check(!g.ticks && !g.over, "it waits for her");
    for (u32 t = 0; t < 9000 && !g.over; t++) cop_tick(g, 0, true, false);
    check(g.over && !g.out, "who stays where she is loses");
    for (u32 t = 0; t < 60; t++) cop_tick(g, 0, false, false);
    cop_tick(g, 0, true, false);
    check(g.event == PE_AGAIN && g.left == g.all, "FIRE starts it again");
    {   // a tile takes its own colour only; a blot of her band's colour does no harm
        cop_init(g);
        const u8 mine = cop_colour(g, 90);
        cop_tick(g, 0, false, false);
        g.started = 1;
        g.blot[0] = { 160 * 16, 90 * 16, 0, 0, mine, 1 };
        cop_tick(g, 0, false, false);
        check(!g.hits && !g.blot[0].live, "her own colour does no harm");
        g.blot[0] = { 160 * 16, 90 * 16, 0, 0, (u8)(1 - mine), 1 };
        const i32 beam = g.beam;
        cop_tick(g, 0, false, false);
        check(g.hits == 1 && g.beam >= beam + 20 * 16, "the other one brings the beam closer");
        const u16 left = g.left;
        g.shot[0] = { (i16)(cop_left(g) + 2 * COP_TW + 8), COP_PIC - 2, 1, 1 };
        cop_tick(g, 0, false, false);
        check(g.left == left && (g.noise >> PN_WRONG & 1u), "the wrong colour does not stick");
        g.shot[0] = { (i16)(cop_left(g) + 2 * COP_TW + 8), COP_PIC - 2, 0, 1 };
        cop_tick(g, 0, false, false);
        check(g.left == left - 1, "the right one does");
    }
    std::printf("t-copper %s\n", g_fail ? "FAIL" : "PASS");
    return g_fail ? 1 : 0;
}
