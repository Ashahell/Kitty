// screens_hint.cpp — D354: the hint of The Screens. A search over windows, not steps: a node is where every
// window and the screen are, what she has, and the piece of floor she can walk. It ends at the way out or on
// the way that scr_run knows, whichever is nearer.
#include "screens.h"
#include <cstring>

namespace {
constexpr u32 CELLS = SCR_W * SCR_H, N = SCR_HINT_NODES, HASH = 2 * N, WAY = 96, RUN = 64, NIL = ~0u;
constexpr u8 k_dirs[4] = { DIR_N, DIR_S, DIR_W, DIR_E }, DEPTH = 4;
constexpr i32 k_step[4] = { -(i32)SCR_W, (i32)SCR_W, -1, 1 };

struct Map { u8 own[CELLS]; char c[CELLS]; };
struct Way { u64 key; u8 got, move; };           // a place on scr_run's way: its key without the messages, and the move from it

struct Search {
    u64 key[N];
    u32 par[N];
    u8 move[N];                                  // the window (7: the screen) * 8 + the arrow, or DEPTH
    u32 hash[HASH];
    u32 n, at, way_n;
    u8 level;                                    // of the way, + 1
    ScrShape sh;
    Way way[WAY];
    ScrState from;
    const ScrGame* who;
};
Search g_s = {};

void draw(const ScrShape& sh, u32 level, const ScrState& s, Map& m) {
    std::memset(m.own, SCR_BACK, sizeof m.own);
    std::memset(m.c, 0, sizeof m.c);
    for (u32 screen = 0; screen < (sh.two ? 2u : 1u); screen++) {
        i32 top = screen ? s.slide : 0;
        if (screen) {
            for (u32 k = (u32)top * SCR_W; k < CELLS; k++) { m.own[k] = SCR_FRONT; m.c[k] = k < (u32)(top + 1) * SCR_W ? '=' : (char)0; }
        }
        for (u32 i = sh.n; i-- > 0;) {
            u8 w = s.order[i];
            if (sh.screen[w] != screen) continue;
            for (i32 r = 0; r < sh.h[w]; r++) {
                i32 y = top + s.y[w] + r;
                if (y >= (i32)SCR_H) break;
                std::memcpy(m.c + y * (i32)SCR_W + s.x[w], scr_rows(level, w, (u32)r), sh.w[w]);
                std::memset(m.own + y * (i32)SCR_W + s.x[w], w, sh.w[w]);
            }
        }
    }
}

struct Flood { u16 cell[CELLS]; bool in[CELLS]; u32 n, first; bool out; };
void flood(u32 level, const Map& m, ScrState& s, u32 from, Flood& f) {    // she takes all messages she can walk to
    std::memset(f.in, 0, sizeof f.in);
    f.n = 0;
    f.first = from;
    f.out = false;
    f.cell[f.n++] = (u16)from;
    f.in[from] = true;
    for (u32 i = 0; i < f.n; i++) {
        u32 k = f.cell[i];
        if (k < f.first) f.first = k;
        if (m.c[k] == 'X') f.out = true;
        if (m.c[k] == '*') { ScrState t = s; t.kx = (u8)(k % SCR_W); t.ky = (u8)(k / SCR_W); scr_take(level, t); s.got = t.got; }
        for (u32 d = 0; d < 4; d++) {
            if ((d == 0 && k < SCR_W) || (d == 1 && k >= CELLS - SCR_W) || (d == 2 && k % SCR_W == 0) || (d == 3 && k % SCR_W == SCR_W - 1)) continue;
            u32 t = (u32)((i32)k + k_step[d]);
            char c = m.c[t];
            if (f.in[t] || !c || c == '#' || c == 't') continue;
            f.in[t] = true;
            f.cell[f.n++] = (u16)t;
        }
    }
}

// 5 + 4 bits a window that moves (two at most), 3 bits a place in the order, the slide, the messages, the floor.
u64 pack(const ScrShape& sh, const ScrState& s, u32 first) {
    u64 k = first;
    for (u32 i = 0; i < sh.n; i++) k = k << 3 | s.order[i];
    k = k << 4 | (u64)s.slide;
    for (u32 i = 0; i < sh.n; i++) if (sh.drag[i]) k = (k << 5 | (u64)s.x[i]) << 4 | (u64)s.y[i];
    return k << 4 | s.got;
}
void unpack(const ScrShape& sh, u64 k, ScrState& s) {
    s.got = (u8)(k & 15u);
    k >>= 4;
    for (u32 i = sh.n; i-- > 0;) if (sh.drag[i]) { s.y[i] = (i16)(k & 15u); k >>= 4; s.x[i] = (i16)(k & 31u); k >>= 5; }
    s.slide = (i16)(k & 15u);
    k >>= 4;
    for (u32 i = sh.n; i-- > 0;) { s.order[i] = (u8)(k & 7u); k >>= 3; }
    s.kx = (u8)(k % SCR_W);
    s.ky = (u8)(k / SCR_W);
}

bool add(u64 key, u32 par, u8 move) {            // false: it is full
    u32 h = (u32)((key * 0x9E3779B97F4A7C15ull) >> 40) % HASH;
    while (g_s.hash[h]) {
        if (g_s.key[g_s.hash[h] - 1u] == key) return true;
        h = h + 1u == HASH ? 0u : h + 1u;
    }
    if (g_s.n == N) return false;
    g_s.key[g_s.n] = key;
    g_s.par[g_s.n] = par;
    g_s.move[g_s.n] = move;
    g_s.hash[h] = ++g_s.n;
    return true;
}
u32 cell_of(const ScrState& s) { return (u32)s.ky * SCR_W + s.kx; }
u8 move_of(u8 win, u32 d) { return (u8)((win == SCR_FRONT ? 7u : win) * 8u + d); }

// scr_run's way as places and moves.
void lay_way(u32 level) {
    static Map m = {};
    static Flood f = {};
    if (g_s.level == level + 1u) return;
    g_s.level = (u8)(level + 1u);
    scr_shape(level, &g_s.sh);
    g_s.way_n = 0;
    ScrState s;
    scr_start(level, s);
    for (const char* c = scr_run(level); *c; c++) {
        u32 d = 0;
        while (d < 4u && "udlr"[d] != (*c | 32)) d++;
        if (*c >= 'A' && *c <= 'Z') { scr_walk(level, s, k_dirs[d]); continue; }
        char on = 0;
        u8 w = scr_top(level, s, s.kx, s.ky, &on);
        ScrState t = s;
        draw(g_s.sh, level, t, m);
        flood(level, m, t, cell_of(t), f);
        if (g_s.way_n < WAY) g_s.way[g_s.way_n++] = { pack(g_s.sh, t, f.first) >> 4, t.got, move_of(w, d) };
        if (*c == 'f') scr_depth(level, s);
        else scr_drag(level, s, k_dirs[d]);
    }
}

u32 way_at(u64 key) {                            // the farthest place of the way that this is, or NIL
    for (u32 i = g_s.way_n; i-- > 0;) if (g_s.way[i].key == key >> 4 && !(g_s.way[i].got & ~(u32)key & 15u)) return i;
    return NIL;
}

// The moves are known: what she does first, as far as the same window goes in one go.
void tell(ScrGame& g, const u8* run, u32 n) {
    static Map m = {};
    static Flood f = {}, f2 = {};
    ScrHint& h = g.hint;
    u8 w = (u8)(run[0] / 8u);
    if (w == 7u) w = SCR_FRONT;
    u32 same = 1;
    while (same < n && run[same] / 8u == run[0] / 8u && run[same] % 8u != DEPTH) same++;
    ScrState s = g.s;
    draw(g_s.sh, g.level, s, m);
    flood(g.level, m, s, cell_of(s), f);
    u32 best = 0;
    for (u32 i = 0; i < f.n; i++) {
        u32 k = f.cell[i];
        if (m.own[k] != w || m.c[k] != (run[0] % 8u == DEPTH ? 'D' : '=')) continue;
        ScrState t = s;
        t.kx = (u8)(k % SCR_W);
        t.ky = (u8)(k / SCR_W);
        if (run[0] % 8u == DEPTH) {
            if (!scr_depth(g.level, t)) continue;
            h.kind = SH_DEPTH; h.win = w; h.x = (u8)(k % SCR_W); h.y = (u8)(k / SCR_W); h.dir = 0; h.to = t;
            return;
        }
        u32 done = 0;
        while (done < same && scr_drag(g.level, t, k_dirs[run[done] % 8u])) {
            done++;
            if (done > best) {
                best = done;
                h.kind = w == SCR_FRONT ? SH_SCREEN : SH_WINDOW;
                h.win = w; h.x = (u8)(k % SCR_W); h.y = (u8)(k / SCR_W); h.dir = k_dirs[run[0] % 8u]; h.to = t;
            }
            static Map m2 = {};
            ScrState u = t;
            draw(g_s.sh, g.level, u, m2);
            flood(g.level, m2, u, cell_of(u), f2);
            if (u.got != s.got) break;           // a message comes in reach: that first
        }
    }
    if (!best) h.kind = SH_FAR;
}

void found(ScrGame& g, u32 node, u32 way) {
    static u8 back[N] = {};                      // no more moves than nodes
    static u8 run[RUN] = {};
    u32 n = 0, k = 0;
    for (u32 i = node; g_s.par[i] != NIL; i = g_s.par[i]) back[n++] = g_s.move[i];
    while (n && k < RUN) run[k++] = back[--n];
    for (; way != NIL && way < g_s.way_n && k < RUN; way++) run[k++] = g_s.way[way].move;
    if (k) tell(g, run, k);
    else g.hint.kind = SH_FAR;
}
bool same(const ScrState& a, const ScrState& b, u32 n) {
    bool s = a.slide == b.slide && a.got == b.got;
    for (u32 i = 0; i < n; i++) s = s && a.x[i] == b.x[i] && a.y[i] == b.y[i] && a.order[i] == b.order[i];
    return s;
}
}  // namespace

u32 scr_hint_size() { return g_s.n; }

void scr_hint(ScrGame& g) {
    static Map m = {};
    static Flood f = {};
    if (g.out || g.done || g.left || g.hint.kind == SH_SEARCH) return;
    std::memset(&g.hint, 0, sizeof g.hint);
    lay_way(g.level);
    ScrState s = g.s;
    draw(g_s.sh, g.level, s, m);
    flood(g.level, m, s, cell_of(s), f);
    bool open = scr_open(g.level, s);
    for (u32 i = 0; i < f.n; i++) {              // on foot: a message, or the way out
        u32 k = f.cell[i];
        ScrState t = g.s;
        t.kx = (u8)(k % SCR_W);
        t.ky = (u8)(k / SCR_W);
        bool msg = m.c[k] == '*' && (scr_take(g.level, t), t.got != g.s.got), out = open && s.got == g.s.got && m.c[k] == 'X';
        if (!msg && !out) continue;
        g.hint.kind = msg ? SH_MSG : SH_OUT;
        g.hint.x = t.kx;
        g.hint.y = t.ky;
        return;
    }
    std::memset(g_s.hash, 0, sizeof g_s.hash);
    g_s.n = g_s.at = 0;
    g_s.from = g.s;
    g_s.who = &g;
    add(pack(g_s.sh, s, f.first), NIL, 0);
    g.hint.kind = SH_SEARCH;
}

void scr_hint_tick(ScrGame& g, u32 nodes) {
    static Map m = {}, m2 = {};
    static Flood f = {}, f2 = {};
    static bool did[SCR_WINS + 2][5][CELLS] = {};
    if (g.hint.kind != SH_SEARCH) return;
    if (g_s.who != &g || g_s.level != g.level + 1u || !same(g_s.from, g.s, g_s.sh.n)) { g.hint.kind = SH_NONE; return; }
    const ScrShape& sh = g_s.sh;
    for (; nodes && g_s.at < g_s.n; nodes--, g_s.at++) {
        u64 key = g_s.key[g_s.at];
        ScrState s = g.s;
        unpack(sh, key, s);
        draw(sh, g.level, s, m);
        flood(g.level, m, s, cell_of(s), f);
        u32 way = way_at(key);
        if (way != NIL || (f.out && scr_open(g.level, s))) { found(g, g_s.at, way); return; }
        std::memset(did, 0, sizeof did);
        for (u32 i = 0; i < f.n; i++) {
            u32 k = f.cell[i];
            char c = m.c[k];
            if (c != '=' && c != 'D') continue;
            u8 w = m.own[k];
            u32 slot = w == SCR_FRONT ? SCR_WINS : w;
            for (u32 d = c == 'D' ? 4u : 0u; d < (c == 'D' ? 5u : 4u); d++) {
                ScrState t = s;
                t.kx = (u8)(k % SCR_W);
                t.ky = (u8)(k / SCR_W);
                u32 to = d == 4u ? k : (u32)((i32)k + k_step[d]);
                if (to < CELLS && did[slot][d][to]) continue;      // the same floor as from another cell of the bar
                if (!(d == 4u ? scr_depth(g.level, t) : scr_drag(g.level, t, k_dirs[d]))) continue;
                draw(sh, g.level, t, m2);
                flood(g.level, m2, t, cell_of(t), f2);
                for (u32 j = 0; j < CELLS; j++) did[slot][d][j] = did[slot][d][j] || f2.in[j];
                if (!add(pack(sh, t, f2.first), g_s.at, move_of(w, d))) { g.hint.kind = SH_FAR; return; }
            }
        }
    }
    if (g_s.at == g_s.n) g.hint.kind = SH_FAR;
}
