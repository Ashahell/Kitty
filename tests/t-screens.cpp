// t-screens.cpp — D353: every level of The Screens can be won, none without moving a window, undo goes all
// the way back, and every picture fits.
#include <cstdio>
#include <cstring>
#include "screens.h"

static int g_fail = 0;
static void check(bool ok, const char* what) { if (!ok) { std::printf("FAIL %s\n", what); g_fail++; } }


static u8 dir_of(char c) {
    return c == 'L' || c == 'l' ? DIR_W : c == 'R' || c == 'r' ? DIR_E : c == 'U' || c == 'u' ? DIR_N : c == 'D' || c == 'd' ? DIR_S : (u8)0;
}
static bool same(const ScrState& a, const ScrState& b, u32 n) {
    bool s = a.slide == b.slide && a.kx == b.kx && a.ky == b.ky && a.got == b.got;
    for (u32 i = 0; i < n; i++) s = s && a.x[i] == b.x[i] && a.y[i] == b.y[i] && a.order[i] == b.order[i];
    return s;
}

// D354: does as the hint says, on foot where she can really walk, until she is out. The number of hints, 0: it
// said "too far", -1: it said something she can't do. `most` is the longest search.
static bool walk_to(u32 level, ScrState& s, u8 x, u8 y) {
    static ScrState to[SCR_W * SCR_H];
    static bool seen[SCR_H][SCR_W];
    std::memset(seen, 0, sizeof seen);
    u32 n = 0;
    to[n++] = s;
    seen[s.ky][s.kx] = true;
    for (u32 i = 0; i < n; i++) {
        if (to[i].kx == x && to[i].ky == y) { s = to[i]; return true; }
        const u8 dirs[4] = { DIR_N, DIR_S, DIR_W, DIR_E };
        for (u8 d : dirs) {
            ScrState t = to[i];
            if (!scr_walk(level, t, d) || seen[t.ky][t.kx]) continue;
            seen[t.ky][t.kx] = true;
            to[n++] = t;
        }
    }
    return false;
}
static i32 follow(ScrGame& g, u32* most) {
    for (i32 n = 1; n < 200; n++) {
        g.hint.kind = SH_NONE;
        scr_hint(g);
        u32 t = 0;
        while (g.hint.kind == SH_SEARCH) { scr_hint_tick(g); t++; }
        if (t > *most) *most = t;
        ScrHint h = g.hint;
        if (h.kind == SH_FAR) return 0;
        ScrState s = g.s;
        if (h.kind == SH_NONE || !walk_to(g.level, s, h.x, h.y)) return -1;
        if (h.kind == SH_OUT) return n;
        if (h.kind == SH_MSG) { if (s.got == g.s.got) return -1; g.s = s; continue; }
        char c = 0;
        if (scr_top(g.level, s, s.kx, s.ky, &c) != h.win || c != (h.kind == SH_DEPTH ? 'D' : '=')) return -1;
        ScrState first = s;
        if (h.kind == SH_DEPTH ? !scr_depth(g.level, s) : !scr_drag(g.level, first, h.dir)) return -1;
        g.s = h.kind == SH_DEPTH ? s : h.to;
    }
    return -1;
}

int main() {
    static UiQuad q[SCR_QUADS];
    static ScrGame g, h;
    u32 most = 0, bad = 0;
    auto look = [&]() {
        u32 nr = 0, k = scr_frame(g, q, SCR_QUADS, &nr);
        if (!k || !nr || nr > k) bad++;
        if (k > most) most = k;
        for (u32 i = 0; i < k; i++) if (q[i].x0 < 0 || q[i].y0 < 0 || q[i].x1 > (float)UI_W || q[i].y1 > (float)UI_H || q[i].x1 <= q[i].x0 || q[i].pal > 15) bad++;
    };
    auto step = [&](char c) {
        bool f = c >= 'a' && c <= 'z';
        for (u32 t = 0; t < (c == 'f' ? SCR_SHOVE : SCR_STEP); t++) { scr_tick(g, dir_of(c), f && (c != 'f' || !t), false, false); look(); }
    };
    scr_init(g);
    for (u32 l = 0; l < SCR_LEVELS; l++) {
        check(g.level == l && !g.out, "the level opens");
        for (const char* c = scr_run(l); *c; c++) {
            check(!g.out, "not out before the last step");
            step(*c);
        }
        check(g.out, scr_run(l));
        for (u32 t = 0; t < 60 + SCR_WAKE + 5 && g.out && !g.done; t++) { scr_tick(g, 0, false, false, false); look(); }
    }
    check(g.done && g.wake == SCR_WAKE, "all levels: Intuition wakes and the game is won");
    look();

    for (u32 l = 0; l < SCR_LEVELS; l++) {
        // On foot alone nobody gets out: a flood over the cells she can reach with every window where it is.
        scr_init(g, l);
        static bool seen[SCR_H][SCR_W];
        std::memset(seen, 0, sizeof seen);
        static ScrState to[SCR_W * SCR_H];
        u32 n = 0;
        to[n++] = g.s;
        seen[g.s.ky][g.s.kx] = true;
        bool out = false;
        for (u32 i = 0; i < n; i++) {
            const u8 dirs[4] = { DIR_N, DIR_S, DIR_W, DIR_E };
            for (u8 d : dirs) {
                ScrState s = to[i];
                if (!scr_walk(l, s, d) || seen[s.ky][s.kx]) continue;
                seen[s.ky][s.kx] = true;
                to[n++] = s;
                char c = 0;
                scr_top(l, s, s.kx, s.ky, &c);
                out = out || c == 'X';
            }
        }
        check(!out, "the way out can't be reached on foot alone");

        // Backspace takes back every move of a window or a screen.
        scr_init(g, l);
        h = g;
        for (const char* c = scr_run(l); c[1]; c++) step(*c);
        u32 undone = 0;
        while (g.nundo) { scr_tick(g, 0, false, true, false); undone += g.event == SE_UNDO ? 1u : 0u; }
        check(undone > 0, "there was something to undo");
        ScrState first = g.s;
        first.kx = h.s.kx; first.ky = h.s.ky; first.got = h.s.got;
        check(same(first, h.s, SCR_WINS), "Backspace: every window is where it was");
        scr_tick(g, 0, false, false, true);
        check(g.event == SE_AGAIN && same(g.s, h.s, SCR_WINS), "R: the level again");
        for (u32 t = 0; t < 400; t++) scr_tick(g, 0, t & 1u, false, false);
        check(!g.out && same(g.s, h.s, SCR_WINS), "FIRE alone moves nothing");
    }
    // Any keys at all: she always stands on a floor, and the picture always fits.
    u32 seed = 5, off = 0;
    for (u32 l = 0; l < SCR_LEVELS; l++) {
        scr_init(g, l);
        for (u32 t = 0; t < 40000; t++) {
            seed = seed * 1664525u + 1013904223u;
            u32 r = seed >> 16;
            static u8 dir = 0;
            static bool fire = false;
            if (t % 8u == 0) { dir = (u8)(r % 5u == 0 ? 0u : r % 5u == 1 ? DIR_N : r % 5u == 2 ? DIR_S : r % 5u == 3 ? DIR_W : DIR_E); fire = r / 5u % 2u; }
            scr_tick(g, dir, fire, r % 997u == 0, false);
            char c = 0;
            scr_top(g.level, g.s, g.s.kx, g.s.ky, &c);
            if (!c || c == '#' || c == 't') off++;
            if (t % 16u == 0) look();
        }
    }
    check(off == 0, "she never stands in a wall or beside a window");
    // Hints: from the start of each level, and from wherever random play brings her.
    for (u32 l = 0; l < SCR_LEVELS; l++) {
        u32 longest = 0, far = 0, wrong = 0, asked = 0;
        i32 hints = 0;
        scr_init(g, l);
        i32 n = follow(g, &longest);
        check(n > 0, "the hints lead out from the start");
        for (u32 k = 0; k < 60; k++) {
            scr_init(g, l);
            for (u32 t = 0; t < 40u + k * 60u; t++) {
                seed = seed * 1664525u + 1013904223u;
                u32 r = seed >> 16;
                static u8 dir = 0;
                static bool fire = false;
                if (t % 8u == 0) { dir = (u8)(r % 5u == 0 ? 0u : r % 5u == 1 ? DIR_N : r % 5u == 2 ? DIR_S : r % 5u == 3 ? DIR_W : DIR_E); fire = r / 5u % 2u; }
                scr_tick(g, dir, fire, false, false);
            }
            if (g.level != l || g.out) continue;
            g.left = 0;
            asked++;
            i32 m = follow(g, &longest);
            if (m < 0) wrong++;
            if (m == 0) far++;
            if (m > hints) hints = m;
        }
        std::printf("hints level %u: %d from the start, at most %d; asked %u, too far %u, wrong %u, longest search %u ticks, %u places\n", l + 1u, n, hints, asked, far, wrong, longest, scr_hint_size());
        check(wrong == 0, "every hint can be done and they lead out");
        check(far * 10u <= asked, "a hint is found nearly always");
    }
    if (SCR_LEVELS == 7) {                       // where the owner was stuck on 2026-12-27
        scr_init(g, 6);
        g.s.x[2] = 7; g.s.y[2] = 5; g.s.slide = 0; g.s.kx = 10; g.s.ky = 7; g.s.got = 7;
        u32 t = 0;
        i32 n = follow(g, &t);
        std::printf("stuck in level 7: out with %d hints, %u ticks\n", n, t);
        check(n > 0, "a way out of where the owner was stuck");
    }
    std::printf("screens: at most %u quads\n", most);
    check(bad == 0, "every picture fits");
    std::printf(g_fail ? "FAIL t-screens\n" : "PASS t-screens\n");
    return g_fail ? 1 : 0;
}
