// t-dig.cpp — D347, D348: every level of the digging game can be won, both ways to beat the boss work, losing
// takes a life and goes back in time, and every picture fits.
#include <cstdio>
#include <cstring>
#include "dig.h"

static int g_fail = 0;
static void check(bool ok, const char* what) { if (!ok) { std::printf("FAIL %s\n", what); g_fail++; } }

// One letter is eight ticks: L R U D goes, l r u d digs there with FIRE, . waits. Found by a search.
static const char* const k_run[DIG_LEVELS] = {
    "RRDDRDRRrDDDLDLlDRDRRRRDRRRUURRuRRDRRD",
    "RRRRDDDrLDdLlDrDDDRRRRRRRRRUUUUrRrURUduRulDDDDDDRrLLDDRRRR",
    "RRDDRRUUURRRDRRDrLDDRRDRrDDDRrDDrDUURRRDRUURULlRUUULUuDDDRDDDDDR",
    "RRDDRRURRRRRRRRRRRDLLRDDDDDDL..............................................................................................................RRuDDDDDdLLuRULULLDLLuLLLUlRrURRRDRRRRRRDDRDDD",
    "RDRDRDDRRRrURuRuDRRRUuDRRRRDDDLLDLrLLLLLuLLLLDDlRrRRURDrRR......DLRlUlURRDDRRRRRR",
    "RRRRDDRRRURURRRRRDRRRrDDDLDDDlDDdLLLDLLLLULLLDLLLrUL.ddlDllrRuRRurURlUDlRlRLDrrLRDRRRULRLLUDDrLDLrLULddUDLURUUlRUrULlDDDDRRRRRRRRRRRDRRR",
    "RRRRDDRRRDDDrURUurDRrUuRurDLLLDLlDDrlR.DlrLuL.LdL.LLLuuRldRurUDUlUuRuRuDlUuUDRLUuDRRDRRRDRRRRDDRRR",
};
// Level Seven again, but out with its bytes.
static const char* const k_away =
    "RRRRRRDDRRRDDrDLDLUlRRRDLRUURUUrUuRRuRDDDDDRDdRrUULLLLULLLLLLULLLLLuDDRDDDRRRDRRRRRRRDRRRRR";

static u8 dir_of(char c) {
    return c == 'L' || c == 'l' ? DIR_W : c == 'R' || c == 'r' ? DIR_E : c == 'U' || c == 'u' ? DIR_N : c == 'D' || c == 'd' ? DIR_S : (u8)0;
}

int main() {
    static UiQuad q[DIG_QUADS];
    static DigGame g;
    u32 most = 0, bad = 0;
    auto look = [&]() {
        u32 nr = 0, k = dig_frame(g, q, DIG_QUADS, &nr);
        if (!k || !nr || nr > k) bad++;
        if (k > most) most = k;
        for (u32 i = 0; i < k; i++) if (q[i].x0 < 0 || q[i].y0 < 0 || q[i].x1 > (float)UI_W || q[i].y1 > (float)UI_H || q[i].x1 <= q[i].x0) bad++;
    };

    // The whole game, level by level, to the end.
    dig_init(g);
    u32 hits = 0;
    for (u32 l = 0; l < DIG_LEVELS; l++) {
        check(g.s.level == l && g.lives == DIG_LIVES, "the level opens, no life lost");
        for (const char* c = k_run[l]; *c && !g.s.end; c++) {
            for (u32 t = 0; t < DIG_STEP && !g.s.end; t++) {
                dig_tick(g, dir_of(*c), *c >= 'a' && *c <= 'z', false, false);
                if (g.event == DE_HIT) hits++;
                look();
            }
        }
        check(g.s.end == DIG_OUT, k_run[l]);
        for (u32 t = 0; t < 200 && g.s.end && !g.done; t++) { dig_tick(g, 0, false, false, false); look(); }
    }
    check(g.done && hits == 2 * DIG_HITS && g.s.won_by == 1, "six hits and out: the game is won");

    // Without a move nothing is won, and the guards do not come to her.
    for (u32 l = 0; l < DIG_LEVELS; l++) {
        dig_init(g, l);
        for (u32 t = 0; t < 1500; t++) dig_tick(g, 0, false, false, false);
        check(!g.done && g.s.level == l && g.lives == DIG_LIVES, "standing still neither wins nor loses");
    }

    // Shut in at home: one block down its only door.
    static DigState s;
    u32 t2 = 0;
    dig_load(s, 6);
    s.hits = 1;
    s.rest = 60;
    s.kat.x = s.kat.fx = 8;
    s.kat.y = s.kat.fy = 6;
    s.cell[6][8] = D_EMPTY;
    for (u32 t = 0; t < 200 && !s.stage && !s.end; t++) dig_step(s, t < 8 ? DIR_E : (u8)0, t < 8);
    u32 loot = 0, walls = 0;
    for (u32 y = 1; y < DIG_H - 1; y++) for (u32 x = 1; x < DIG_W - 1; x++) { loot += s.cell[y][x] == D_BYTE; walls += s.cell[y][x] == D_WALL; }
    check(!s.end && s.stage == 1 && s.has_boss, "shut in at home, it breaks out");
    check(loot == s.need && loot == 8 && !walls && !dig_open(s), "with eight bytes to take, and no walls left");

    // The other way out of the second half.
    dig_load(s, 6);
    for (const char* c = k_away; *c && !s.end; c++) for (t2 = 0; t2 < DIG_STEP && !s.end; t2++) dig_step(s, dir_of(*c), *c >= 'a' && *c <= 'z');
    check(s.end == DIG_OUT && s.has_boss && s.won_by == 2, "out with its bytes, and it still there");

    // The leak: left alone it grows too big and turns into blocks.
    dig_load(s, 3);
    u32 leaks = 1;
    for (t2 = 0; t2 < 4000 && leaks; t2++) {
        dig_step(s, 0, false);
        leaks = 0;
        for (auto& r : s.cell) for (u8 v : r) leaks += v == D_LEAK;
    }
    check(!leaks && s.got == 0 && !dig_open(s), "a leak let go turns into blocks");

    // Every byte of a level: a life back, once.
    dig_init(g, 0);
    g.lives = 5;
    g.s.got = 9;
    dig_tick(g, 0, false, false, false);
    check(g.lives == 6 && g.event == DE_ALL, "every byte gives a life");
    dig_tick(g, 0, false, false, false);
    check(g.lives == 6, "but once");

    // Under a loose block she carries it; when she digs on below, it comes down on her.
    dig_load(s, 0);
    s.kat.x = s.kat.fx = 7;
    s.kat.y = s.kat.fy = 2;                              // right under the block at (7, 1)
    s.cell[2][7] = D_EMPTY;
    s.cell[3][7] = D_MEMORY;
    for (u32 t = 0; t < 100; t++) dig_step(s, 0, false);
    check(!s.end && s.cell[1][7] == D_BLOCK, "she carries a block");
    for (u32 t = 0; t < 8; t++) dig_step(s, DIR_S, false);
    for (u32 t = 0; t < 100 && !s.end; t++) dig_step(s, 0, false);
    check(s.end == DIG_CRUSHED, "it falls on her when she stops below it");

    // Caught: a life, and about three seconds back, the boss dazed where it was.
    dig_init(g, 6);
    u32 t = 0, when = 0;
    for (; t < 3000 && g.lives == DIG_LIVES; t++) {
        dig_tick(g, t < 24 ? DIR_S : DIR_E, false, false, false);
        if (g.s.end && !when) when = g.s.tick;
    }
    check(g.lives == DIG_LIVES - 1 && when && g.s.tick + DIG_BACK <= when + DIG_HIST_EVERY && g.s.out == 100, "caught: back in time, one life");
    check(!g.s.end, "and she plays on");
    u32 now = g.s.tick;
    dig_tick(g, 0, false, true, false);
    check(g.lives == DIG_LIVES - 2 && g.s.tick <= now, "Backspace costs a life");
    g.lives = 1;
    dig_tick(g, 0, false, true, false);
    check(g.lives == 1, "but never the last one");
    dig_tick(g, 0, false, false, true);
    check(g.lives == DIG_LIVES && g.s.level == 6 && g.s.tick == 0, "the level again on the last life: nine new ones");
    dig_tick(g, 0, false, false, false);
    g.lives = 1;
    g.s.end = DIG_CAUGHT;
    for (t = 0; t < 60; t++) dig_tick(g, 0, false, false, false);
    check(g.lives == DIG_LIVES && g.s.level == 6 && !g.s.end, "none left: the level starts over with nine");

    // D350: as Chapter 1's last room her own lives count; without any it is over and stands still.
    dig_boss(g, 2, true);
    check(g.s.level == 6 && g.lives == 2 && g.chapter && g.alone, "Level Seven alone, with her lives");
    for (t = 0; t < 20; t++) dig_tick(g, 0, false, false, false);
    dig_tick(g, 0, false, true, false);
    check(g.lives == 1 && g.event == DE_LIFE, "Backspace costs one there too");
    for (t = 0; t < 20; t++) dig_tick(g, 0, false, false, false);
    dig_tick(g, 0, false, false, true);
    check(g.lives == 1 && !g.over && g.s.tick > 1, "no key takes the last one while she can get out");
    static const u8 around[4][2] = { { 1, 2 }, { 2, 1 }, { 2, 2 }, { 1, 3 } };
    for (auto& c : around) { g.s.cell[c[1]][c[0]] = D_BLOCK; g.s.fall[c[1]][c[0]] = 0; }
    static DigGame shut;
    shut = g;
    dig_tick(shut, 0, false, true, false);
    check(shut.over && shut.lives == 0 && shut.event == DE_OVER, "stuck on the last life: it may be given up");
    dig_boss(g, 1, true);
    g.s.end = DIG_CAUGHT;
    for (t = 0; t < 60 && !g.over; t++) { dig_tick(g, 0, false, false, false); look(); }
    check(g.over && g.event == DE_OVER, "caught on the last life: over");
    u32 at = g.s.tick;
    dig_tick(g, DIR_E, false, false, true);
    look();
    check(g.over && g.s.tick == at, "and nothing moves");
    dig_boss(g, 0, false);
    check(g.lives == DIG_LIVES && !g.chapter, "in a finished chapter: nine that do not count");
    g.s.has_boss = 0;
    g.s.won_by = 1;
    g.s.end = DIG_OUT;
    for (t = 0; t < 100; t++) { dig_tick(g, 0, false, false, false); look(); }
    check(g.done, "and it ends after the boss");

    std::printf("dig: at most %u quads\n", most);
    check(bad == 0, "every picture fits");
    std::printf(g_fail ? "FAIL t-dig\n" : "PASS t-dig\n");
    return g_fail ? 1 : 0;
}
