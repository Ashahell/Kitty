// t-clicks.cpp — D356: The Lost Clicks: each level can be won and is lost without Kathy, and every picture fits.
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "screens.h"
#include "clicks.h"

static int g_fail = 0;
static void check(bool ok, const char* what) { if (!ok) { std::printf("FAIL %s\n", what); g_fail++; } }
static ClkGame g;
static UiQuad q[CLK_QUADS];
static u32 g_most, g_bad;
static bool g_draw = true;                       // off for the many fights
static void tick(u8 dir, bool fire, bool again = false) {
    clk_tick(g, dir, fire, again);
    if (!g_draw) return;
    u32 nr = 0, k = clk_frame(g, q, CLK_QUADS, &nr);
    if (!k || !nr || nr > k) g_bad++;
    if (k > g_most) g_most = k;
    for (u32 i = 0; i < k; i++) if (q[i].x0 < 0 || q[i].y0 < 0 || q[i].x1 > (float)UI_W || q[i].y1 > (float)UI_H || q[i].x1 <= q[i].x0 || q[i].pal > 15) g_bad++;
}

static bool over() { return g.out || g.over; }
static void rest(u32 n) { for (u32 t = 0; t < n && !over(); t++) tick(0, false); }
static void step(u8 d) { tick(d, false); rest(CLK_STEP - 1); }
static void press() { tick(0, true); rest(3); }
static bool walk(u8 x, u8 y, u32 steps = 200) {  // the shortest way there over floor
    for (u32 guard = 0; guard < steps && !over(); guard++) {
        if (g.kx == x && g.ky == y) return true;
        static u8 far[CLK_H][CLK_W];
        std::memset(far, 255, sizeof far);
        far[y][x] = 0;
        for (u32 n = 0; n < 100; n++) for (u32 r = 1; r + 1 < CLK_H; r++) for (u32 c = 1; c + 1 < CLK_W; c++) {
            char m = g.map[r][c];
            if (far[r][c] != 255 || m == '#' || m == 'O' || m == 'G' || m == 'A' || m == 'B' || m == 'S') continue;
            if (far[r - 1][c] == n || far[r + 1][c] == n || far[r][c - 1] == n || far[r][c + 1] == n) far[r][c] = (u8)(n + 1);
        }
        u8 h = far[g.ky][g.kx];
        if (h == 255) return false;
        step(far[g.ky - 1][g.kx] == h - 1 ? DIR_N : far[g.ky + 1][g.kx] == h - 1 ? DIR_S : far[g.ky][g.kx - 1] == h - 1 ? DIR_W : DIR_E);
    }
    return false;
}
static void set(u8 d) { tick(d, true); tick(d, true); rest(3); }
static void look(u8 d) { tick(d, false); rest(2); }

// D363: level 6. She thinks a few seconds ahead: of all switches she could set and places she could go to, the best one.
static void chase_do(u32 k, u32 slow) {
    static const u8 set_to[10][3] = { { 14, 3, DIR_N }, { 14, 3, DIR_S }, { 6, 3, DIR_E }, { 6, 3, DIR_S }, { 6, 7, DIR_E }, { 6, 7, DIR_S }, { 14, 7, DIR_W }, { 14, 7, DIR_E }, { 10, 7, DIR_E }, { 10, 7, DIR_S } };
    static const u8 go[8][2] = { { 10, 3 }, { 6, 5 }, { 14, 5 }, { 10, 8 }, { 8, 7 }, { 12, 7 }, { 16, 3 }, { 3, 7 } };
    if (k >= 18) { rest(12); return; }
    rest(slow);
    if (k >= 10) { walk(go[k - 10][0], go[k - 10][1]); rest(2); return; }
    walk(set_to[k][0], set_to[k][1], 40);
    if (g.kx == set_to[k][0] && g.ky == set_to[k][1]) set(set_to[k][2]);
}
static void chase(u32 slow) {
    static ClkGame now;
    const bool draw = g_draw;
    while (!over() && g.ticks < 6000) {
        now = g;
        i32 best = -99999;
        u32 what = 18;
        g_draw = false;
        for (u32 k = 0; k < 19; k++) {
            g = now;
            chase_do(k, slow);
            rest(230);
            i32 bugs = 0;
            for (const ClkBug& b : g.bug) bugs += b.state == BS_RUNS;
            i32 v = (i32)g.home * 10 - (i32)g.lost * 30 - bugs * 25 - (g.over ? 5000 : 0) - (clk_end(g) == CE_HOME ? 0 : 15) - (k < 18 ? 1 : 0);
            if (v > best) { best = v; what = k; }
        }
        g = now;
        g_draw = draw;
        chase_do(what, slow);
    }
}

static void play(u32 l, u32 slow) {              // slow: ticks she stands still before each thing she does
    if (l == 0) {
        walk(12, 4); rest(slow); set(DIR_S);
        walk(12, 1); rest(slow); set(DIR_S);
        walk(12, 7); rest(slow); set(DIR_E);
        walk(18, 7); look(DIR_S); rest(slow); press();
    } else if (l == 1) {
        walk(7, 4); press();
        for (u32 w = 0; w < 4 && !over(); w++) {
            walk(6, 3); look(DIR_N); rest(slow); press();
            while (!over() && g.ticks < 150u + w * 500u + 4u * 26u + 7u * CLK_PACE + 2u) rest(1);
            rest(slow); press();
            walk(9, 5); look(DIR_S); rest(slow); press();
            while (!over() && g.ticks < 150u + w * 500u + 4u * 26u + 18u * CLK_PACE + 2u) rest(1);
            rest(slow); press();
        }
    } else if (l == 3) {                         // D364: each side switch is set for the next one that comes to it
        while (!over()) {
            u32 side = 2;
            for (u32 s = 0; s < 2 && side == 2; s++) {
                const u8 cx = s ? 16 : 4;
                for (u32 i = s; i < g.count; i += 2) {
                    const ClkOne& o = g.one[i];
                    if (o.state == CK_WAITS) break;
                    if (o.state != CK_WALKS || (o.x == cx && o.y != 6)) continue;     // it has passed
                    if (g.map[6][cx] != (o.key ? 'v' : '^')) side = s;
                    break;
                }
            }
            if (side == 2) { rest(1); continue; }
            rest(slow);
            const u8 cx = side ? 16 : 4;
            walk(cx, 6);
            press();
        }
    } else if (l == 4) {
        walk(4, 1); rest(slow); set(DIR_E);
        walk(10, 1); rest(slow); set(DIR_S);
        walk(10, 5); rest(slow); set(DIR_W);
    } else if (l == 5) {
        chase(slow);
    } else {
        while (!over()) {                        // to the one that comes to a sign first
            u32 best = 1000;
            const ClkOne* b = 0;
            for (u32 i = 0; i < g.count; i++) {
                const ClkOne& o = g.one[i];
                if (o.state != CK_WALKS || o.y != 6) continue;
                bool left = o.dir == DIR_E && o.x <= 5, right = o.dir == DIR_W && o.x >= 14;
                u32 t = left ? (5u - o.x) * CLK_PACE + o.left : right ? (o.x - 14u) * CLK_PACE + o.left : 1000u;
                u8 sx = left ? 5 : 14;
                if (t < best && g.map[6][sx] != (o.key ? 'v' : '^')) { best = t; b = &o; }
            }
            if (!b) { rest(1); continue; }
            u8 want = b->key ? DIR_S : DIR_N, sx = b->dir == DIR_E ? 5 : 14;
            // the one before it must be over the sign already
            walk(sx, 6);
            u32 id = (u32)(b - g.one);
            while (!over() && g.one[id].state == CK_WALKS && g.one[id].left > 20 && g.one[id].x != sx) rest(1);
            rest(slow);
            set(want);
        }
    }
    while (!over() && g.ticks < 9000) rest(1);
}

// D359: the boss. Kathy goes beside the cell it aims at and pounces `slow` ticks after it is stuck; else she mends the line.
// miss: of so many chances she takes one.
static void fight(u32 slow, u32 seed, u32 miss = 1) {
    clk_init(g, CLK_BOSS);
    g.seed = seed;
    static const u8 want[5][3] = { { 4, 1, DIR_E }, { 10, 1, DIR_E }, { 16, 1, DIR_S }, { 16, 4, DIR_S }, { 16, 7, DIR_E } };
    u32 stuck = 0, n = seed;
    bool was = false, takes = true;
    while (!over() && g.ticks < 12000) {
        const ClkPtr& p = g.ptr;
        bool aims = p.state == PS_AIMS || p.state == PS_STUCK;
        if (aims && !was) { n = n * 1664525u + 1013904223u; takes = (n >> 16) % miss == 0; }
        was = aims;
        aims = aims && takes;
        i32 dx = (i32)g.kx - p.cx, dy = (i32)g.ky - p.cy;
        bool beside = dx * dx + dy * dy == 1;
        if (p.state != PS_STUCK) stuck = 0;
        if (aims && !beside) {
            u32 best = 99;
            u8 tx = 0, ty = 0;
            for (i32 k = 0; k < 4; k++) {
                i32 x = p.cx + (k == 0) - (k == 1), y = p.cy + (k == 2) - (k == 3);
                char m = g.map[y][x];
                if (m == '#' || m == 'O' || m == 'A' || m == 'S') continue;
                u32 d = (u32)((x > g.kx ? x - g.kx : g.kx - x) + (y > g.ky ? y - g.ky : g.ky - y));
                if (d < best) { best = d; tx = (u8)x; ty = (u8)y; }
            }
            if (best < 99) walk(tx, ty, 1); else rest(1);
        } else if (aims && p.state == PS_STUCK) { if (stuck++ >= slow) press(); else rest(1); }
        else if (aims) rest(1);
        else {
            const u8* w = 0;
            for (const u8* k : want) if (g.map[k[1]][k[0]] != (k[2] == DIR_E ? '>' : 'v')) { w = k; break; }
            if (!w) rest(1);
            else if (g.kx == w[0] && g.ky == w[1]) { rest(slow); set(w[2]); }
            else walk(w[0], w[1], 1);
        }
    }
}

static void boss() {
    g_draw = false;
    for (u32 slow : { 0u, 6u, 12u, 20u, 30u }) {
        u32 won = 0, ticks = 0, least = 99999, most = 0, lost = 0, held = 0;
        for (u32 s = 1; s <= 40; s++) {
            fight(slow, s * 7919u);
            if (g.out) { won++; ticks += g.ticks; least = g.ticks < least ? g.ticks : least; most = g.ticks > most ? g.ticks : most; lost += g.lost; held += g.ptr.state == PS_HELD; }
        }
        std::printf("boss, %u ticks slower: %u of 40 won, %u with it caught, %u to %u ticks, %u on average, %u lost\n", slow, won, held, least, most, won ? ticks / won : 0u, won ? lost / won : 0u);
        if (slow <= 12u) check(won >= 30, "the boss can be beaten");
    }
    for (u32 miss : { 2u, 3u, 4u }) {
        u32 won = 0, ticks = 0, held = 0, lost = 0;
        for (u32 s = 1; s <= 40; s++) { fight(20, s * 7919u, miss); if (g.out) { won++; ticks += g.ticks; lost += g.lost; held += g.ptr.state == PS_HELD; } }
        std::printf("boss, she takes one chance in %u: %u of 40 won, %u with it caught, %u ticks on average, %u lost\n", miss, won, held, won ? ticks / won : 0u, won ? lost / won : 0u);
        if (miss == 2) check(won >= 20, "the boss can be beaten with half the chances");
    }
    clk_init(g, CLK_BOSS);                       // D361: a catch gives a lost click back
    g.lost = 5;
    g.ptr.state = PS_STUCK;
    g.ptr.cx = (u8)(g.kx + 1u);
    g.ptr.cy = g.ky;
    g.ptr.t = 30;
    press();
    check(g.ptr.hits == 1 && g.lost == 4, "a catch gives a lost click back");
    u32 sneaks = 0;                              // D360: she mends the line all the time, and never means to pounce
    for (u32 s = 1; s <= 40; s++) { fight(20, s * 7919u, 1000003u); sneaks += g.out; }
    std::printf("boss, only sneaking: %u of 40 won\n", sneaks);
    check(sneaks > 0 && sneaks <= 20, "sneaking past it can be done, but is the harder way");
    u32 through = 0, over_n = 0;                 // the line mended once, and never a pounce
    for (u32 s = 1; s <= 40; s++) {
        clk_init(g, CLK_BOSS);
        g.seed = s * 7919u;
        walk(16, 1); set(DIR_S); walk(16, 4); set(DIR_S); walk(12, 7);
        while (!over() && g.ticks < 12000) rest(1);
        through += g.out;
        over_n += g.over;
    }
    std::printf("boss, only the line mended: %u of 40 won, %u lost\n", through, over_n);
    check(through <= 8, "without fighting it is lost");
    g_draw = true;
    fight(0, 7919);
    check(g.out && !g.done, "a click is through");
    for (u32 t = 0; t < CLK_WAKE + 5u; t++) tick(0, false);
    check(g.done, "Intuition wakes, and it is over");
}

int main() {
    boss();
    for (u32 l = 0; l < CLK_BOSS; l++) {
        clk_init(g, l);
        if (l == 0) {
            while (!over() && g.ticks < 5000) rest(1);
            check(!g.over && !g.lost && g.one[0].state == CK_WAITS, "level 1 waits until she turns a switch");
            walk(12, 4); press();
        }
        if (l == 4) { walk(4, 1); press(); }     // it waits too
        while (!over() && g.ticks < 20000) rest(1);
        check(g.over, "without Kathy too many get lost");
        std::printf("level %u: alone %u home, %u lost, over after %u ticks\n", l + 1u, g.home, g.lost, g.ticks);
        for (u32 t = 0; t < 60; t++) tick(0, false);
        tick(0, true);
        check(g.event == KE_AGAIN && !g.over && !g.home && !g.lost, "FIRE: the level again");
        for (u32 slow : { 0u, 6u, 12u, 25u }) {
            clk_init(g, l);
            play(l, slow);
            std::printf("  %u ticks slower: %s, %u home of %u, %u lost, %u ticks\n", slow, g.out ? "won" : "lost", g.home, g.need, g.lost, g.ticks);
            if (slow <= 6u) check(g.out, "the level can be won");
        }
        clk_init(g, l);
        play(l, 0);
        for (u32 t = 0; t < 80 && g.out && !g.done; t++) tick(0, false);
        check(l + 1u < CLK_LEVELS ? g.level == l + 1u && !g.out : g.done, "on to the next, or done");
    }
    tick(0, false);                              // the last picture

    // D358: the wire comes back after she walked away: from every side of it, and from on top of it
    static const u8 by[5][3] = { { 5, 2, DIR_W }, { 7, 2, DIR_E }, { 6, 3, DIR_S }, { 6, 2, DIR_E }, { 6, 2, DIR_N } };
    for (const u8* b : by) {
        clk_init(g, 1);
        walk(7, 4); press();
        walk(6, 3); look(DIR_N); press();
        check(!g.plank && g.map[2][6] == '=', "the wire bridges the break");
        walk(8, 2); walk(4, 2); walk(6, 2);      // over it and back
        if (b[0] != 6 || b[1] != 2) walk(b[0], b[1]);
        g.face = b[2];
        rest(3); press(); rest(CLK_STEP);
        check(g.plank && g.map[2][6] == 'O' && (g.kx != 6 || g.ky != 2), "she takes it back and stands beside the break");
    }

    // D363: a switch that flips over, switches of one colour, and a bug that is afraid of her
    for (u32 l = 0; l < CLK_LEVELS; l++) { clk_init(g, l); check(clk_end(g) <= CE_CIRCLE, "D364: every line of every level leads somewhere"); }
    clk_init(g, 3);
    while (g.one[0].x == 10 ? g.one[0].y <= 6 : g.one[0].x > 10 || g.one[0].y < 6) rest(1);
    check(g.map[6][10] == '>' && g.map[6][4] == '^', "it flips over after the first one, the next one does not yet");
    walk(10, 6);
    const char was = g.map[6][10];
    press();
    check(g.map[6][10] == (was == '>' ? '<' : '>'), "FIRE flips it back");
    set(DIR_N);
    check(g.map[6][10] == '<' || g.map[6][10] == '>', "it knows two ways only");
    set(DIR_W);
    check(g.map[6][10] == '<', "FIRE and an arrow set it");
    clk_init(g, 4);
    walk(10, 5); press();
    check(g.map[5][10] == 'v' && g.map[5][15] == '^' && g.map[9][15] == 'v' && g.map[1][10] == '<' && g.map[1][4] == '^', "all of one colour turn, and no other");
    u32 whole = 0;
    static const u8 at5[3][2] = { { 4, 1 }, { 10, 1 }, { 10, 5 } };
    for (u32 m = 0; m < 64; m++) {
        clk_init(g, 4);
        for (u32 c = 0; c < 3; c++) { g.kx = at5[c][0]; g.ky = at5[c][1]; for (u32 n = 0; n < (m >> (2u * c) & 3u); n++) press(); }
        whole += clk_end(g) == CE_HOME;
    }
    check(whole == 1, "one setting of the colours brings both home");
    clk_init(g, 5);
    g.map[3][14] = '^';                          // nothing for it but the break
    walk(16, 3);
    while (g.bug[0].state == BS_WAITS) rest(1);
    bool met = false;
    for (u32 n = 0; n < 200; n++) { rest(1); met = met || g.bug[0].x <= 16; }
    check(!met && g.bug[0].state == BS_RUNS, "it does not pass her");
    walk(9, 3);
    for (u32 n = 0; n < 300; n++) rest(1);
    check(g.bug[0].state == BS_GONE, "without her it runs on, into the break");

    // D357: level 1 in every setting of its six switches: what the board says is what happens
    u32 ends[5] = {}, wrong = 0;
    for (u32 m = 0; m < 8192; m++) {
        clk_init(g, 0);
        static const u8 sx[6] = { 5, 12, 5, 12, 5, 12 }, sy[6] = { 1, 1, 4, 4, 7, 7 };
        for (u32 i = 0; i < 6; i++) g.map[sy[i]][sx[i]] = "><^v"[m >> (2u * i) & 3u];
        if (m >> 12) g.map[8][18] = 'g';
        g.started = 1;
        ClkEnd e = clk_end(g);
        ends[e]++;
        while (!over() && g.ticks < 4000) clk_tick(g, 0, false, false);
        if (e == CE_HOME ? !g.out : e == CE_REGISTER ? g.out || g.over || g.lost : !g.over || g.home) wrong++;
        if (e != CE_REGISTER) continue;          // all in the queue, each in a cell of its own; cleared, all come home
        for (u32 i = 0; i < g.count; i++) for (u32 k = 0; k < i; k++) if (g.one[i].x == g.one[k].x && g.one[i].y == g.one[k].y) wrong++;
        g.map[8][18] = 'g';
        while (!over() && g.ticks < 9000) clk_tick(g, 0, false, false);
        if (!g.out || g.lost) wrong++;
    }
    std::printf("level 1, 8192 settings: %u home, %u in a break, %u at the register, %u in a circle, %u wrong\n", ends[CE_HOME], ends[CE_BREAK], ends[CE_REGISTER], ends[CE_CIRCLE], wrong);
    check(!wrong && ends[CE_HOME] && !ends[CE_WRONG] && ends[CE_BREAK] && ends[CE_REGISTER] && ends[CE_CIRCLE], "the board says what will happen");
    u32 seed = 5, off = 0;                       // any keys at all
    for (u32 l = 0; l < CLK_LEVELS; l++) {
        clk_init(g, l);
        u8 dir = 0;
        bool fire = false;
        for (u32 t = 0; t < 20000; t++) {
            seed = seed * 1664525u + 1013904223u;
            u32 r = seed >> 16;
            if (t % 8u == 0) { dir = (u8)(r % 5u == 0 ? 0u : r % 5u == 1 ? DIR_N : r % 5u == 2 ? DIR_S : r % 5u == 3 ? DIR_W : DIR_E); fire = r / 5u % 2u; }
            tick(dir, fire, r % 997u == 0);
            char c = g.map[g.ky][g.kx];
            if (c == '#' || c == 'O' || c == 'A' || c == 'B' || c == 'S') off++;
            u32 n = 0;
            for (u32 i = 0; i < g.count; i++) n += g.one[i].state >= CK_HOME ? 1u : 0u;
            if (l != CLK_BOSS && n != (u32)g.home + g.lost) off++;
        }
    }
    check(off == 0, "she stands on floor, and all are counted");
    std::printf("clicks: at most %u quads\n", g_most);
    check(g_bad == 0, "every picture fits");
    std::printf(g_fail ? "FAIL t-clicks\n" : "PASS t-clicks\n");
    {   // D365: every catch puts one digit of its address right, and only the fifth the last
        char a[7];
        bool ok = true, moves = false;
        for (u32 h = 0; h <= 5; h++) for (u32 y = 0; y < CLK_H; y++) for (u32 x = 0; x < CLK_W; x++) {
            ClkPtr w = {};
            w.hits = (u8)h; w.cx = (u8)x; w.cy = (u8)y;
            clk_address(w, a);
            ok = ok && std::strlen(a) == 6 && a[0] == '$' && !std::strncmp(a + 1, "05C38", h) && (h == 5 || a[1 + h] != "05C38"[h]);
            char b[7];
            w.cx = (u8)((x + 1) % CLK_W);
            clk_address(w, b);
            moves = moves || std::strcmp(a, b);
        }
        check(ok && moves, "D365: the wild pointer's address comes right digit by digit");
    }
    return g_fail ? 1 : 0;
}
