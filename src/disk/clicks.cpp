// clicks.cpp — D356: see clicks.h.
#include "clicks.h"
#include "font.h"
#include "../roomart/sprites.h"
#include <cstring>

namespace {

// One group of them: from the way in at x, y, n of them, `every` ticks apart, the first at `first`. who: a letter for
// each, c a click and k a key press; 0: all clicks.
constexpr u32 GROUPS = 6;                       // at most, in one level
struct Group { u8 x, y, dir, n; u16 first, every; const char* who; };
struct Chip { i16 x, y, w, h; const char* name; };
struct Mark { u8 x, y, how; };
struct Way { u8 x, y, dir; u16 first; };                               // a bug comes in here
struct Level { Chip chip[2]; const char* name; const char* tip[3]; u8 need, ngroup; Group group[GROUPS]; const char* row[CLK_H]; bool calm = false; Mark mark[9] = {}; Way bug[CLK_BUGS] = {}; };

const Level k_level[CLK_LEVELS] = {
    { { { 24, 168, 144, 40, "8520 CIA" }, { 240, 178, 32, 32, "" } }, "This way", { "FIRE turns the switch you stand on", "Lead the line to the blue arrow", "A broken line swallows the clicks" }, 10, 1, {
        { 0, 1, DIR_E, 16, 250, 60, 0 } }, {
        "####################",
        "S....>......>....O##",
        "#####.######.#######",
        "#####.######.#######",
        "##O..<...K..>....O##",
        "#####.######.#######",
        "#####.######.#######",
        "#O...>......<......#",
        "############.#####G#",
        "############.#####.#",
        "############O#####A#",
        "####################",
        "####################" }, true },
    { { { 220, 66, 76, 136, "8520 CIA" }, { 88, 160, 96, 40, "" } }, "Mind the gap", { "FIRE picks up the loose wire", "Look at a break: FIRE bridges it", "One wire, two breaks: take it along" }, 12, 4, {
        { 0, 2, DIR_E, 5, 150, 26, 0 }, { 0, 2, DIR_E, 5, 650, 26, 0 }, { 0, 2, DIR_E, 5, 1150, 26, 0 }, { 0, 2, DIR_E, 5, 1650, 26, 0 } }, {
        "####################",
        "####################",
        "S.....O.....########",
        "######.####.########",
        "######.pK.#.########",
        "#########.#.########",
        "###......O..########",
        "###.################",
        "###.################",
        "###.################",
        "###A################",
        "####################",
        "####################" } },
    { { { 116, 62, 88, 40, "8520 CIA" }, { 116, 142, 88, 40, "" } }, "Who gets what?", { "White clicks go up, to the arrow", "Yellow keys go down, to the key", "On a switch: FIRE + arrow sets it" }, 14, 2, {
        { 0, 6, DIR_E, 10, 150, 140, "cckkcckkkc" }, { 19, 6, DIR_W, 10, 220, 140, "kkkccckkcc" } }, {
        "####################",
        "#####....AA....#####",
        "#####.########.#####",
        "#####.########.#####",
        "#####.########.#####",
        "#####.########.#####",
        "S....>...K....<....S",
        "#####.########.#####",
        "#####.########.#####",
        "#####.########.#####",
        "#####.########.#####",
        "#####....BB....#####",
        "####################" } },
    // D364: four of them, by turns left and right, and there by turns up and down: the first two set right, the rest sorts itself.
    { { { 84, 64, 72, 40, "8520 CIA" }, { 112, 156, 96, 44, "68000" } }, "Every other one", { "White clicks go up, yellow keys go down", "A black switch flips after each one", "Set it for the first two, then watch" }, 24, 6, {
        { 0, 1, DIR_E, 4, 100, 48, "ckkc" }, { 0, 1, DIR_E, 4, 560, 48, "cckk" }, { 0, 1, DIR_E, 4, 1020, 48, "kcck" },
        { 0, 1, DIR_E, 8, 1480, 48, "kkcckkcc" }, { 0, 1, DIR_E, 4, 2130, 48, "ckkc" }, { 0, 1, DIR_E, 8, 2590, 48, "cckkcckk" } }, {
        "####################",
        "S..........#########",
        "##########.#########",
        "####A#####.#####A###",
        "####.#####.#####.###",
        "####.#####.#####.###",
        "####^..K..<.....^###",
        "####.###########.###",
        "####.###########.###",
        "####B###########B###",
        "####################",
        "####################",
        "####################" }, false, { { 4, 6, CH_FLIPS }, { 10, 6, CH_FLIPS }, { 16, 6, CH_FLIPS } } },
    { { { 82, 52, 76, 36, "8520 CIA" }, { 180, 116, 56, 36, "68000" } }, "Hand in hand", { "Switches of one colour turn together", "Clicks to the arrow, keys to the key", "Look at both lines, then turn" }, 18, 2, {
        { 0, 1, DIR_E, 12, 750, 60, 0 }, { 19, 9, DIR_W, 12, 780, 60, "kkkkkkkkkkkk" } }, {
        "####################",
        "S...^.....<....^..O#",
        "####.#####.####.####",
        "####.#####.####.####",
        "####.#####.####.####",
        "#O..<..K..>....<..O#",
        "####.#####.####.####",
        "####.#####.####.####",
        "####.#####.####.####",
        "#O..<.....>....>...S",
        "####.#####.####.####",
        "####A#####B####O####",
        "####################" }, true, { { 4, 1, CH_GREEN }, { 10, 1, CH_RED }, { 15, 1, CH_GREEN }, { 4, 5, CH_RED }, { 10, 5, CH_ORANGE }, { 15, 5, CH_ORANGE }, { 4, 9, CH_RED }, { 10, 9, CH_GREEN }, { 15, 9, CH_ORANGE } } },
    { { { 116, 76, 88, 40, "8520 CIA" }, { 184, 164, 100, 36, "68000" } }, "A bug in the line", { "A bug eats the clicks it meets", "It turns back when it sees Kathy", "Switches and breaks work on it too" }, 20, 1, {
        { 0, 3, DIR_E, 30, 100, 90, 0 } }, {
        "####################",
        "##############....O#",
        "##############.#####",
        "S.....>..K....v....S",
        "######.#######.#####",
        "######.#######.#####",
        "######.#######.#####",
        "S.....>...v...<..O##",
        "######.###.#########",
        "##O....###.#########",
        "##########A#########",
        "####################",
        "####################" }, false, {}, { { 19, 3, DIR_W, 500 }, { 0, 7, DIR_E, 1050 }, { 19, 3, DIR_W, 1600 }, { 0, 7, DIR_E, 2100 } } },
    { { { 24, 178, 104, 36, "8520 CIA" }, { 196, 196, 116, 26, "INTUITION" } }, "Wild Pointer", { "It writes over switches and clicks", "When it holds still, pounce with FIRE", "Put it right 5 times or get 5 clicks in" }, 5, 1, {
        { 0, 1, DIR_E, 12, 150, 110, 0 } }, {
        "####################",
        "S...>.....>.....>O##",
        "####.#####.#####.###",
        "####.#####.#####.###",
        "#O..<...K.>.....<O##",
        "####.#####.#####.###",
        "####.#####.#####.###",
        "#O..>.....<.....>..#",
        "####O#####.#####O#.#",
        "##########O#######.#",
        "##################A#",
        "####################",
        "####################" }, true },
};

i32 dx_of(u8 d) { return d == DIR_E ? 1 : d == DIR_W ? -1 : 0; }
i32 dy_of(u8 d) { return d == DIR_S ? 1 : d == DIR_N ? -1 : 0; }
u8 right_of(u8 d) { return d == DIR_N ? DIR_E : d == DIR_E ? DIR_S : d == DIR_S ? DIR_W : DIR_N; }
bool sign(char c) { return c == '<' || c == '>' || c == '^' || c == 'v'; }
u8 sign_dir(char c) { return c == '<' ? DIR_W : c == '>' ? DIR_E : c == '^' ? DIR_N : DIR_S; }
char opposite(char c) { return c == '<' ? '>' : c == '>' ? '<' : c == '^' ? 'v' : '^'; }
char sign_for(u8 d) { return d == DIR_W ? '<' : d == DIR_E ? '>' : d == DIR_N ? '^' : 'v'; }

char at(const ClkGame& g, i32 x, i32 y) { return x < 0 || y < 0 || x >= (i32)CLK_W || y >= (i32)CLK_H ? '#' : g.map[y][x]; }
bool shut(char c) { return c == '#' || c == 'G' || c == 'S'; }        // for Kathy
bool no_line(char c) { return c == '#' || c == 'S'; }                  // for them: a blocked register is on the line

// Where one goes from x, y that came in direction d: straight on, else to the right, the left or back; 0 when it is shut in.
u8 way_on(const ClkGame& g, i32 x, i32 y, u8 d) {
    const u8 r = right_of(d), b = right_of(r), l = right_of(b), way[4] = { d, r, l, b };
    for (u8 w : way) if (!no_line(at(g, x + dx_of(w), y + dy_of(w)))) return w;
    return 0;
}

// D357: its place in the queue before a blocked register at x, y; 0 when the way is free. In a ring without a register
// the places only grow, and past CLK_MAX it goes on.
u8 queue_at(const ClkGame& g, i32 x, i32 y) {
    if (at(g, x, y) == 'G') return 1;
    u32 best = 0;
    for (u32 i = 0; i < g.count; i++) {
        const ClkOne& o = g.one[i];
        if (o.state == CK_WALKS && o.held && o.x == x && o.y == y && (!best || o.held < best)) best = o.held;
    }
    return best && best < CLK_MAX ? (u8)(best + 1u) : (u8)0;
}

// It stands in the middle of a cell: that takes it, or sends it on.
void arrive(ClkGame& g, ClkOne& o) {
    char c = at(g, o.x, o.y);
    if (c == 'O' || c == 'A' || c == 'B' || o.cells >= CLK_OLD) {
        bool home = c == (o.key ? 'B' : 'A');
        o.state = home ? CK_HOME : CK_LOST;
        o.gone = 0;
        if (home) g.home++; else g.lost++;
        g.noise |= 1u << (home ? KN_HOME : c == 'O' ? KN_FALL : KN_WRONG);
        return;
    }
    if (sign(c)) o.dir = sign_dir(c);
    const bool flips = sign(c) && g.how[o.y][o.x] == CH_FLIPS;
    u8 d = way_on(g, o.x, o.y, o.dir);
    o.held = d ? queue_at(g, o.x + dx_of(d), o.y + dy_of(d)) : (u8)0;
    if (o.held) return;                          // it looks again on the next tick
    if (d) {
        if (flips) g.map[o.y][o.x] = opposite(c);
        o.dir = d;
        o.x = (u8)(o.x + dx_of(d));
        o.y = (u8)(o.y + dy_of(d));
        o.left = CLK_PACE;
        o.cells++;
        return;
    }
    o.left = CLK_PACE;                           // shut in: it waits where it is
    o.dir = 0;
}

// D358: a wire she can take back: before her, under her, or on any other side. She can't turn to one without walking onto it.
bool wire_by(const ClkGame& g, i32& x, i32& y) {
    const u8 way[6] = { g.face, 0, DIR_N, DIR_E, DIR_S, DIR_W };
    for (u8 w : way) {
        x = g.kx + dx_of(w);
        y = g.ky + dy_of(w);
        if (at(g, x, y) == '=') return !g.plank;
    }
    return false;
}

// D363: she turns the switch she stands on: one that flips over, or all of its colour as far as it.
void turn(ClkGame& g, u32 quarters) {
    const u8 how = g.how[g.ky][g.kx];
    if (how == CH_FLIPS) quarters = 2;
    for (u32 y = 0; y < CLK_H; y++) for (u32 x = 0; x < CLK_W; x++) {
        char& c = g.map[y][x];
        if (!sign(c) || !((x == g.kx && y == g.ky) || (how >= CH_RED && g.how[y][x] == how))) continue;
        for (u32 q = 0; q < quarters; q++) c = sign_for(right_of(sign_dir(c)));
    }
    g.started = 1;
    g.noise |= 1u << KN_SIGN;
}

void fire(ClkGame& g) {
    i32 wx = 0, wy = 0;
    char& c = g.map[g.ky][g.kx];
    i32 fx = g.kx + dx_of(g.face), fy = g.ky + dy_of(g.face);
    char f = at(g, fx, fy);
    if (c == 'p' && !g.plank) { c = '.'; g.plank = 1; g.noise |= 1u << KN_PLANK; }
    else if (sign(c)) turn(g, 1);
    else if (f == 'G') { g.map[fy][fx] = 'g'; g.noise |= 1u << KN_GATE; }
    else if (f == 'O' && g.plank) { g.map[fy][fx] = '='; g.plank = 0; g.noise |= 1u << KN_PLANK; }
    else if (wire_by(g, wx, wy)) {
        g.map[wy][wx] = 'O';
        g.plank = 1;
        g.noise |= 1u << KN_PLANK;
        if (wx != g.kx || wy != g.ky) return;
        const u8 back = right_of(right_of(g.face)), way[4] = { back, right_of(back), right_of(right_of(back)), right_of(g.face) };
        for (u8 w : way) {                       // she stood on it: a hop back, and she looks at the break
            char b = at(g, wx + dx_of(w), wy + dy_of(w));
            if (shut(b) || b == 'O' || b == 'A' || b == 'B') continue;
            g.kx = (u8)(wx + dx_of(w));
            g.ky = (u8)(wy + dy_of(w));
            g.dx = (u8)(dx_of(w) + 1);
            g.dy = (u8)(dy_of(w) + 1);
            g.left = CLK_STEP;
            g.face = right_of(right_of(w));
            return;
        }
    }
}

// --- the bugs ------------------------------------------------------------------------------------------------------
bool she_is(const ClkGame& g, i32 x, i32 y) { return g.kx == x && g.ky == y; }
void bug_mid(ClkGame& g, ClkBug& b) {            // in the middle of a cell
    char c = at(g, b.x, b.y);
    if (c == 'O') { b.state = BS_GONE; b.gone = 0; g.noise |= 1u << KN_POUNCE; return; }
    const u8 back = right_of(right_of(b.dir)), to = sign(c) && sign_dir(c) != back ? sign_dir(c) : b.dir;   // no switch sends it back
    const u8 d = way_on(g, b.x, b.y, to), r = right_of(d);
    const u8 way[5] = { d, back, r, right_of(right_of(r)), right_of(r) };
    for (u8 w : way) {
        i32 x = b.x + dx_of(w), y = b.y + dy_of(w);
        char n = at(g, x, y);
        if (!w || no_line(n) || n == 'G' || n == 'A' || n == 'B' || she_is(g, x, y) || (she_is(g, x + dx_of(w), y + dy_of(w)) && w != back)) continue;
        b.dir = w;
        b.x = (u8)x;
        b.y = (u8)y;
        b.left = BUG_PACE;
        return;
    }
    b.left = 4;                                  // cornered: it looks again
    b.dir = back;
}
void bug_at(const ClkBug& b, i32& x, i32& y) {   // pixels
    i32 back = (i32)(b.left * CLK_CELL / BUG_PACE);
    x = b.x * (i32)CLK_CELL - dx_of(b.dir) * back;
    y = b.y * (i32)CLK_CELL - dy_of(b.dir) * back;
}
void bugs_tick(ClkGame& g) {
    const Level& l = k_level[g.level];
    for (u32 i = 0; i < CLK_BUGS; i++) {
        ClkBug& b = g.bug[i];
        if (b.state == BS_GONE && b.gone < 255) b.gone++;
        if (b.state == BS_WAITS && l.bug[i].first && g.crowd >= l.bug[i].first) {
            const Way& w = l.bug[i];
            b = { BS_RUNS, (u8)(w.x + dx_of(w.dir)), (u8)(w.y + dy_of(w.dir)), w.dir, BUG_PACE, 0 };
        }
        if (b.state != BS_RUNS) continue;
        if (b.left > 1 && she_is(g, b.x, b.y) && b.left < BUG_PACE) {     // she steps in its way: back it goes
            const i32 px = b.x - dx_of(b.dir), py = b.y - dy_of(b.dir);
            if (!no_line(at(g, px, py))) { b.x = (u8)px; b.y = (u8)py; b.dir = right_of(right_of(b.dir)); b.left = (u8)(BUG_PACE - b.left); }
        }
        if (b.left) b.left--;
        if (!b.left) bug_mid(g, b);
        if (b.state != BS_RUNS) continue;
        i32 bx = 0, by = 0;
        bug_at(b, bx, by);
        for (u32 n = 0; n < g.count; n++) {
            ClkOne& o = g.one[n];
            if (o.state != CK_WALKS) continue;
            i32 back = (i32)(o.left * CLK_CELL / CLK_PACE), x = o.x * (i32)CLK_CELL - dx_of(o.dir) * back - bx, y = o.y * (i32)CLK_CELL - dy_of(o.dir) * back - by;
            if (x * x + y * y > 64) continue;
            o.state = CK_LOST;
            o.gone = 0;
            g.lost++;
            g.noise |= 1u << KN_WRONG;
        }
    }
}

// --- the pointer ---------------------------------------------------------------------------------------------------
u32 rnd(ClkGame& g, u32 n) { g.seed = g.seed * 1664525u + 1013904223u; return (g.seed >> 16) % n; }
i32 ptr_fast(const ClkPtr& p) { return 2 + p.hits / 2; }   // pixels a tick
i32 iabs(i32 v) { return v < 0 ? -v : v; }
i32 ptr_way(const ClkPtr& p, i32 cx, i32 cy) {   // ticks to fly there
    i32 dx = iabs(cx * (i32)CLK_CELL + 8 - p.x), dy = iabs(cy * (i32)CLK_CELL + 8 - p.y);
    return (dx > dy ? dx : dy) / ptr_fast(p);
}
u32 ptr_aim(const ClkPtr& p) { return 60u - 7u * p.hits; }
bool line_on(const ClkGame& g, i32& x, i32& y, u8& d) {   // from x, y, reached in direction d, to the next cell; false: it ends here
    char c = at(g, x, y);
    if (c == 'A' || c == 'B' || c == 'O' || c == 'G') return false;
    if (sign(c)) d = sign_dir(c);
    d = way_on(g, x, y, d);
    if (!d) return false;
    x += dx_of(d);
    y += dy_of(d);
    return true;
}
// Where it can hit that click: the first cell on its way that it reaches no sooner than the pointer.
bool ptr_meets(const ClkGame& g, const ClkOne& o, i32& x, i32& y) {
    x = o.x;
    y = o.y;
    u8 d = o.dir;
    for (i32 when = o.left, n = 0; n < 16; n++, when += (i32)CLK_PACE) {
        char c = at(g, x, y);
        if (c == 'A' || c == 'O') return false;
        if (when >= ptr_way(g.ptr, x, y) + (i32)ptr_aim(g.ptr)) return true;
        if (!line_on(g, x, y, d)) return false;
    }
    return false;
}
void ptr_wants(ClkGame& g) {
    ClkPtr& p = g.ptr;
    u32 best = 14;                               // a click that is almost there comes first
    i32 x = 0, y = 0;
    bool found = false;
    for (u32 i = 0; i < g.count; i++) {
        const ClkOne& o = g.one[i];
        if (o.state != CK_WALKS) continue;
        i32 lx = o.x, ly = o.y;
        u8 d = o.dir;
        u32 n = 0;
        while (n < best && line_on(g, lx, ly, d)) n++;
        if (n >= best || at(g, lx, ly) != 'A') continue;
        if (ptr_meets(g, o, x, y)) { best = n; p.cx = (u8)x; p.cy = (u8)y; found = true; }
    }
    if (!found) {                                // else a switch on the line, while the line is whole
        const Group& s = k_level[g.level].group[0];
        i32 lx = s.x + dx_of(s.dir), ly = s.y + dy_of(s.dir);
        u8 d = s.dir;
        u32 seen = 0;
        for (u32 n = 0; n < CLK_OLD; n++) {
            if (sign(at(g, lx, ly)) && rnd(g, ++seen) == 0) { p.cx = (u8)lx; p.cy = (u8)ly; }
            if (!line_on(g, lx, ly, d)) break;
        }
        found = seen && at(g, lx, ly) == 'A';
    }
    if (!found) {                                // else any click
        u32 seen = 0;
        for (u32 i = 0; i < g.count; i++) if (g.one[i].state == CK_WALKS && ptr_meets(g, g.one[i], x, y) && rnd(g, ++seen) == 0) { p.cx = (u8)x; p.cy = (u8)y; found = true; }
    }
    p.state = found ? PS_FLIES : PS_RESTS;
    p.t = 25;
}
void ptr_poke(ClkGame& g) {
    ClkPtr& p = g.ptr;
    g.noise |= 1u << KN_POKE;
    char& c = g.map[p.cy][p.cx];
    if (sign(c)) c = sign_for(right_of(sign_dir(c)));
    for (u32 i = 0; i < g.count; i++) {
        ClkOne& o = g.one[i];
        if (o.state != CK_WALKS) continue;
        i32 dx = iabs(o.x - p.cx), dy = iabs(o.y - p.cy);
        if (!dx && !dy) { o.state = CK_LOST; o.gone = 0; g.lost++; g.noise |= 1u << KN_FALL; }
        else if (dx + dy <= 2) {                 // it runs back to the cell it came from
            i32 bx = o.x - dx_of(o.dir), by = o.y - dy_of(o.dir);
            if (no_line(at(g, bx, by))) continue;
            o.x = (u8)bx;
            o.y = (u8)by;
            o.dir = right_of(right_of(o.dir));
            o.left = (u8)(CLK_PACE - o.left);
            if (!o.left) o.left = 1;
        }
    }
    if (g.kx == p.cx && g.ky == p.cy) g.stun = 40;
}
void ptr_tick(ClkGame& g) {
    ClkPtr& p = g.ptr;
    if (p.t) p.t--;
    if (p.state == PS_FLIES) {
        i32 tx = p.cx * (i32)CLK_CELL + 8, ty = p.cy * (i32)CLK_CELL + 8, v = ptr_fast(p);
        i32 dx = tx - p.x, dy = ty - p.y;
        p.x = (i16)(p.x + (dx > v ? v : dx < -v ? -v : dx));
        p.y = (i16)(p.y + (dy > v ? v : dy < -v ? -v : dy));
        if (p.x == tx && p.y == ty) { p.state = PS_AIMS; p.t = (u16)ptr_aim(p); }
    } else if (!p.t) {
        if (p.state == PS_AIMS && p.hits > 1 && rnd(g, 3) == 0) { p.state = PS_RESTS; p.t = 12; }   // a feint
        else if (p.state == PS_AIMS) { ptr_poke(g); p.state = PS_STUCK; p.t = (u16)(60u - 7u * p.hits); }
        else if (p.state == PS_STUCK) { p.state = PS_RESTS; p.t = (u16)(30u - 5u * p.hits); }
        else if (p.state == PS_RESTS || p.state == PS_DAZED) ptr_wants(g);
    }
}
bool ptr_near(const ClkGame& g) { return iabs(g.kx - g.ptr.cx) <= 1 && iabs(g.ky - g.ptr.cy) <= 1; }
bool pounce(ClkGame& g) {
    ClkPtr& p = g.ptr;
    if (g.level != CLK_BOSS || p.state != PS_STUCK || !ptr_near(g)) return false;
    p.hits++;
    if (g.lost) g.lost--;                        // D361: a catch gives a lost click back
    p.state = p.hits >= PTR_CATCHES ? PS_HELD : PS_DAZED;
    p.t = 60;
    g.noise |= 1u << (p.state == PS_HELD ? KN_HELD : KN_POUNCE);
    return true;
}
}  // namespace

void clk_load(ClkGame& g, u32 level) {
    const u8 chapter = g.chapter;                // the game goes on
    std::memset(&g, 0, sizeof g);
    g.chapter = chapter;
    g.level = (u8)(level < CLK_LEVELS ? level : CLK_LEVELS - 1u);
    const Level& l = k_level[g.level];
    for (u32 y = 0; y < CLK_H; y++) for (u32 x = 0; x < CLK_W; x++) {
        g.map[y][x] = l.row[y][x];
        if (l.row[y][x] == 'K') { g.kx = (u8)x; g.ky = (u8)y; g.map[y][x] = '.'; }
    }
    for (u32 i = 0; i < l.ngroup; i++) for (u32 n = 0; n < l.group[i].n; n++) {
        const Group& p = l.group[i];
        g.one[g.count++] = { CK_WAITS, (u8)(p.who && p.who[n] == 'k' ? 1 : 0), p.x, p.y, p.dir, 0, 0, 0, 0 };
    }
    g.need = l.need;
    for (const Mark& m : l.mark) if (m.how) g.how[m.y][m.x] = m.how;
    g.started = !l.calm;
    g.seed = 7;
    g.spawn = l.group[0].first;
    g.ptr = { 200, 90, PS_RESTS, 0, 0, 0, 100 };
    g.face = DIR_E;
}
void clk_init(ClkGame& g, u32 level) { g.chapter = 0; clk_load(g, level); }

void clk_tick(ClkGame& g, u8 dir, bool fires, bool again) {
    g.event = KE_NONE;
    g.noise = 0;
    bool press = fires && !g.fired;
    g.fired = fires;
    if (g.done) return;
    if (g.out) {
        if (g.level == CLK_BOSS && g.wait == 40) g.noise = 1u << KN_WAKE;
        if (++g.wait < (g.level == CLK_BOSS ? CLK_WAKE : 75u)) return;
        if (g.chapter || g.level + 1u >= CLK_LEVELS) { g.done = 1; g.event = KE_DONE; if (g.level == CLK_BOSS) g.noise = 1u << KN_WON; return; }
        clk_load(g, g.level + 1u);
        g.fired = fires;
        g.event = KE_LEVEL;
        return;
    }
    if (again || (g.over && ++g.wait > 50 && press)) {
        clk_load(g, g.level);
        g.fired = fires;
        g.event = KE_AGAIN;
        g.noise = 1u << KN_AGAIN;
        return;
    }
    g.ticks++;

    // Kathy
    if (g.left) g.left--;
    if (g.stun) g.stun--;
    if (!g.over && !g.stun) {
        char c = at(g, g.kx, g.ky);
        u8 d = !dir ? (u8)0 : dir & DIR_N ? DIR_N : dir & DIR_S ? DIR_S : dir & DIR_W ? DIR_W : DIR_E;
        if (press && !pounce(g)) fire(g);
        if (!g.left && d) {
            g.face = d;
            char f = at(g, g.kx + dx_of(d), g.ky + dy_of(d));
            if (fires && sign(c)) {              // FIRE and an arrow set the sign at once
                u32 quarters = 0;
                for (u8 to = sign_dir(g.map[g.ky][g.kx]); to != d; to = right_of(to)) quarters++;
                if (quarters && (g.how[g.ky][g.kx] != CH_FLIPS || quarters == 2)) turn(g, quarters);
            } else if (!shut(f) && f != 'O' && f != 'A' && f != 'B') {
                g.kx = (u8)(g.kx + dx_of(d));
                g.ky = (u8)(g.ky + dy_of(d));
                g.left = CLK_STEP;
                g.dx = (u8)(dx_of(d) + 1);
                g.dy = (u8)(dy_of(d) + 1);
            }
        }
    }

    // The crowd
    if (g.started) g.crowd++;
    const bool boss = g.level == CLK_BOSS;
    if (boss && g.started && !g.over) ptr_tick(g);
    if (!g.over) bugs_tick(g);
    const Level& l = k_level[g.level];
    const u32 first = l.group[0].first;          // D363: a long wait is over once the lines are whole
    if (g.started && first > 300 && g.crowd + 40u < first && clk_end(g) == CE_HOME) g.crowd = first - 40u;
    u32 at_one = 0;
    for (u32 i = 0; i < l.ngroup; i++) for (u32 n = 0; n < l.group[i].n; n++) {
        ClkOne& o = g.one[at_one++];
        if (o.state >= CK_HOME) {
            if (o.gone < 255) o.gone++;
            if (boss && o.state == CK_LOST && o.gone > 40) { const Group& p = l.group[i]; o = { CK_WAITS, 0, p.x, p.y, p.dir, 0, 0, 0, 0 }; }   // they keep coming
            continue;
        }
        if (o.state == CK_WAITS) {
            if (g.crowd < (boss ? g.spawn : l.group[i].first + n * l.group[i].every)) continue;
            if (boss) g.spawn = g.crowd + l.group[i].every;
            o.state = CK_WALKS;
            o.x = (u8)(o.x + dx_of(o.dir));
            o.y = (u8)(o.y + dy_of(o.dir));
            o.left = CLK_PACE;
            continue;
        }
        if (o.left) o.left--;
        if (!o.left) {
            if (!o.dir) o.dir = DIR_E;           // it was shut in
            arrive(g, o);
        }
    }
    if (g.over) return;
    const bool one = boss && g.ptr.state == PS_HELD && (g.noise >> KN_HOME & 1u);   // she has the pointer: one click is enough
    if (g.home >= g.need || one) { g.out = 1; g.wait = 0; g.event = KE_OUT; g.noise |= 1u << KN_OUT; }
    else if (boss ? g.lost >= CLK_LOSE : g.count - g.lost < g.need) { g.over = 1; g.wait = 0; g.event = KE_OVER; g.noise |= 1u << KN_OVER; }
}

// --- the picture: a circuit board --------------------------------------------------------
const u8 CLK_COLOUR[16][3] = {
    { 34, 98, 72 }, { 0, 0, 0 }, { 255, 255, 255 }, { 40, 92, 170 }, { 18, 62, 48 }, { 142, 100, 52 }, { 214, 170, 96 }, { 26, 78, 58 },
    { 12, 46, 38 }, { 255, 136, 0 }, { 90, 230, 130 }, { 255, 221, 85 }, { 230, 60, 60 }, { 255, 204, 170 }, { 130, 190, 170 }, { 24, 26, 32 } };

namespace {
constexpr u8 BLACK = 1, WHITE = 2, BLUE = 3, EDGE = 4, COPPER = 5, TIN = 6, LINE = 7, BOARD = 8, ORANGE = 9, GREEN = 10, YELLOW = 11, RED = 12, CREAM = 13, SOFT = 14, CHIP = 15;
constexpr i32 TOP = 18, C = (i32)CLK_CELL;

struct Pen { UiQuad* out; u32 cap, n; bool fits; UiFrame* f; };
void flush(Pen& p) {
    if (p.n + p.f->nquad > p.cap) p.fits = false;
    else { std::memcpy(p.out + p.n, p.f->quads, p.f->nquad * sizeof(UiQuad)); p.n += p.f->nquad; }
    p.f->nrect = p.f->nquad = 0;
}
void rect(Pen& p, i32 x0, i32 y0, i32 x1, i32 y1, u8 pal) {
    x0 = x0 < 0 ? 0 : x0;
    y0 = y0 < 0 ? 0 : y0;
    x1 = x1 > (i32)UI_W ? (i32)UI_W : x1;
    y1 = y1 > (i32)UI_H ? (i32)UI_H : y1;
    if (x1 <= x0 || y1 <= y0) return;
    frame_rect(p.f, (float)x0, (float)y0, (float)x1, (float)y1, pal);
    if (p.f->nquad == UI_QUAD_MAX) flush(p);
}
void text(Pen& p, float x, float y, const char* t, u8 pal) { page_text(p.f, x, y, t, pal); flush(p); }
void mid(Pen& p, float y, const char* t, u8 pal) { text(p, 160.0f - (float)std::strlen(t) * (float)FONT_GLYPH_W / 2.0f, y, t, pal); }
void sprite(Pen& p, i32 x, i32 y, const char* const* row, i32 w, i32 h, bool flip) {   // k black, w white, y yellow, o orange, r red
    for (i32 r = 0; r < h; r++) for (i32 k = 0; k < w;) {
        i32 k0 = k;
        char ch = row[r][flip ? w - 1 - k : k];
        while (k < w && row[r][flip ? w - 1 - k : k] == ch) k++;
        if (ch != '.') rect(p, x + k0, y + r, x + k, y + r + 1, ch == 'k' ? BLACK : ch == 'w' ? WHITE : ch == 'y' ? YELLOW : ch == 'r' ? RED : ORANGE);
    }
}

// A click is the pointer's arrow on two legs, a key press is a key on two legs.
const char* const k_click[2][11] = {
    { "kk......", "kwkk....", "kwwwkk..", ".kwwwwkk", ".kwkwkwk", "..kwwwk.", "..kwwk..", "...kk...", "..k..k..", "..k..k..", ".kk.kk.." },
    { "kk......", "kwkk....", "kwwwkk..", ".kwwwwkk", ".kwkwkwk", "..kwwwk.", "..kwwk..", "...kk...", "...kk...", "..k..k..", ".kk..kk." } };
const char* const k_key[2][11] = {
    { ".kkkkkk.", "kyyyyyyk", "kykyykyk", "kyyyyyyk", "kyykkyyk", "kyyyyyyk", ".kkkkkk.", "..k..k..", "..k..k..", "..k..k..", ".kk.kk.." },
    { ".kkkkkk.", "kyyyyyyk", "kykyykyk", "kyyyyyyk", "kyykkyyk", "kyyyyyyk", ".kkkkkk.", "...kk...", "...kk...", "..k..k..", ".kk..kk." } };

void arrow(Pen& p, i32 x, i32 y, u8 d, u8 pal) {   // 12 by 12, from x + 2
    for (i32 i = 0; i < 6; i++) {
        if (d == DIR_E) rect(p, x + 8 + i, y + 2 + i, x + 9 + i, y + 14 - i, pal);
        if (d == DIR_W) rect(p, x + 7 - i, y + 2 + i, x + 8 - i, y + 14 - i, pal);
        if (d == DIR_S) rect(p, x + 2 + i, y + 8 + i, x + 14 - i, y + 9 + i, pal);
        if (d == DIR_N) rect(p, x + 2 + i, y + 7 - i, x + 14 - i, y + 8 - i, pal);
    }
    if (d == DIR_E) rect(p, x + 2, y + 6, x + 8, y + 10, pal);
    if (d == DIR_W) rect(p, x + 8, y + 6, x + 14, y + 10, pal);
    if (d == DIR_S) rect(p, x + 6, y + 2, x + 10, y + 8, pal);
    if (d == DIR_N) rect(p, x + 6, y + 8, x + 10, y + 14, pal);
}
// The light: from each way in, along the switches as they stand now. A bit per side a cell's light runs to; whole: it
// ends in a program; round: it goes round in a circle.
struct Light { u8 side[CLK_H][CLK_W], whole[CLK_H][CLK_W], round[CLK_H][CLK_W], end[GROUPS], ex[GROUPS], ey[GROUPS]; };
void trace(const ClkGame& g, Light& li) {
    std::memset(&li, 0, sizeof li);
    const Level& l = k_level[g.level];
    for (u32 pass = 0; pass < 2; pass++) for (u32 i = 0; i < l.ngroup; i++) {
        i32 x = l.group[i].x, y = l.group[i].y;
        u8 d = l.group[i].dir, end = CE_CIRCLE;
        auto mark = [&](u8 side) {
            li.side[y][x] |= side;
            if (pass && li.end[i] == CE_HOME) li.whole[y][x] = 1;
            if (pass && li.end[i] == CE_CIRCLE) li.round[y][x] = 1;
        };
        for (u32 n = 0; n < CLK_OLD; n++) {
            u8 from = right_of(right_of(d));
            mark(d);
            x += dx_of(d);
            y += dy_of(d);
            mark(from);
            char c = at(g, x, y);
            if (c == 'A' || c == 'B') {          // D363: a line for one kind only
                const char* who = l.group[i].who ? l.group[i].who : "c";
                const bool clicks = std::strchr(who, 'c') != 0, keys = std::strchr(who, 'k') != 0;
                end = (c == 'A' ? clicks : keys) ? CE_HOME : CE_WRONG;
                break;
            }
            if (c == 'O') { end = CE_BREAK; break; }
            if (c == 'G') { end = CE_REGISTER; break; }
            if (sign(c)) d = sign_dir(c);
            d = way_on(g, x, y, d);
            if (!d) break;
        }
        li.end[i] = end;
        li.ex[i] = (u8)x;
        li.ey[i] = (u8)y;
    }
}
u32 worst(const ClkGame& g, const Light& li) {
    u32 w = 0;
    for (u32 i = 1; i < k_level[g.level].ngroup; i++) if (li.end[i] > li.end[w]) w = i;
    return w;
}

void pins(Pen& p, i32 x0, i32 y0, i32 x1, i32 y1) {   // a chip's body and its legs
    for (i32 k = x0 + 4; k + 3 < x1; k += 8) { rect(p, k, y0 - 3, k + 3, y0, TIN); rect(p, k, y1, k + 3, y1 + 3, TIN); }
    rect(p, x0, y0, x1, y1, CHIP);
    rect(p, x0, y0, x1, y0 + 1, SOFT);
}
void cell(Pen& p, const ClkGame& g, const Light& li, u32 cx, u32 cy) {
    char c = g.map[cy][cx];
    i32 x = (i32)cx * C, y = TOP + (i32)cy * C;
    if (c == '#') return;
    const u8 dirs[4] = { DIR_N, DIR_S, DIR_W, DIR_E };
    auto arm = [&](u8 d, i32 half, u8 pal, i32 to) {      // from the middle to a side
        i32 a = 8 - half, b = 8 + half;
        if (d == DIR_N) rect(p, x + a, y + 8 - to, x + b, y + b, pal);
        if (d == DIR_S) rect(p, x + a, y + a, x + b, y + 8 + to, pal);
        if (d == DIR_W) rect(p, x + 8 - to, y + a, x + b, y + b, pal);
        if (d == DIR_E) rect(p, x + a, y + a, x + 8 + to, y + b, pal);
    };
    for (u32 pass = 0; pass < 2; pass++) for (u8 d : dirs) if (at(g, (i32)cx + dx_of(d), (i32)cy + dy_of(d)) != '#') arm(d, pass ? 5 : 6, pass ? COPPER : EDGE, 8);
    u8 lit = li.side[cy][cx], pal = li.round[cy][cx] ? RED : li.whole[cy][cx] ? GREEN : TIN;
    for (u8 d : dirs) if (lit & d) {
        arm(d, 1, pal, 8);
        i32 q = (i32)((g.ticks / 2u) % 8u);      // data runs along it
        bool dark = (cx + cy + g.ticks / 16u) % 3u != 0;
        if (!dark) rect(p, x + 7 + dx_of(d) * q, y + 7 + dy_of(d) * q, x + 9 + dx_of(d) * q, y + 9 + dy_of(d) * q, WHITE);
    }
    if (sign(c)) {                               // a switch
        rect(p, x, y, x + C, y + C, TIN);
        const u8 how = g.how[cy][cx];
        rect(p, x + 1, y + 1, x + 15, y + 15, how == CH_FLIPS ? BLACK : how == CH_RED ? RED : how == CH_ORANGE ? ORANGE : how == CH_GREEN ? EDGE : BLUE);
        if (how == CH_FLIPS) arrow(p, x, y, sign_dir(opposite(c)), LINE);      // where the next but one goes
        arrow(p, x, y, sign_dir(c), how == CH_FLIPS ? YELLOW : WHITE);
        for (i32 i = 0; i + CH_RED <= how; i++) rect(p, x + 2 + i * 3, y + 2, x + 4 + i * 3, y + 4, WHITE);   // the colour's number, in dots
    } else if (c == 'O' || c == '=') {           // a break: the ends are burnt, and it sparks
        rect(p, x + 2, y + 1, x + 14, y + 15, BLACK);
        rect(p, x + 1, y + 4, x + 15, y + 12, BLACK);
        if (c == 'O') {
            u32 k = g.ticks / 5u + cx * 3u;
            if (k % 4u == 0) { rect(p, x + 4, y + 7, x + 7, y + 8, YELLOW); rect(p, x + 6, y + 8, x + 10, y + 9, WHITE); rect(p, x + 9, y + 6, x + 12, y + 8, YELLOW); }
            if (k % 4u == 1u) { rect(p, x + 7, y + 3, x + 8, y + 7, YELLOW); rect(p, x + 8, y + 7, x + 9, y + 12, WHITE); }
            rect(p, x + 3, y + 3, x + 5, y + 5, RED);
            rect(p, x + 11, y + 11, x + 13, y + 13, RED);
        } else {                                 // bridged by the wire
            rect(p, x, y + 5, x + C, y + 11, ORANGE);
            rect(p, x, y + 7, x + C, y + 8, YELLOW);
            rect(p, x, y + 4, x + 3, y + 12, TIN);
            rect(p, x + 13, y + 4, x + C, y + 12, TIN);
        }
    } else if (c == 'p') {                       // the loose wire
        rect(p, x + 1, y + 6, x + 15, y + 10, ORANGE);
        rect(p, x, y + 5, x + 3, y + 11, TIN);
        rect(p, x + 13, y + 5, x + C, y + 11, TIN);
    } else if (c == 'G' || c == 'g') {           // a register, two rows of four bits
        rect(p, x, y, x + C, y + C, TIN);
        rect(p, x + 1, y + 1, x + 15, y + 15, CHIP);
        for (i32 i = 0; i < 8; i++) {
            i32 bx = x + 2 + i % 4 * 3, by = y + 3 + i / 4 * 6;
            bool on = c == 'G' && (g.ticks / 20u + (u32)i) % 5u != 0;
            rect(p, bx, by, bx + 2, by + 4, c == 'g' ? GREEN : on ? RED : ORANGE);
        }
    } else if (c == 'S') {                       // the port outside: two rows of pins
        rect(p, x, y, x + C, y + C, SOFT);
        rect(p, x + 1, y + 1, x + 15, y + 15, BLACK);
        for (i32 i = 0; i < 5; i++) rect(p, x + 5, y + 2 + i * 3, x + 7, y + 4 + i * 3, YELLOW);
        for (i32 i = 0; i < 4; i++) rect(p, x + 9, y + 3 + i * 3, x + 11, y + 5 + i * 3, YELLOW);
    } else if (c == 'A' || c == 'B') {           // a program
        rect(p, x, y, x + C, y + C, li.whole[cy][cx] ? GREEN : TIN);
        rect(p, x + 1, y + 1, x + 15, y + 15, c == 'A' ? BLUE : BLACK);
        sprite(p, x + 4, y + (c == 'A' ? 4 : 5), c == 'A' ? k_click[0] : k_key[0], 8, c == 'A' ? 8 : 7, false);
    }
}
// Workbench's own mouse pointer, pixel for pixel as AROS keeps it (images/pointers/Normal/classic.png), in the red of
// Workbench 1.x: r red, w the light edge, k the dark one. Twice as large; its tip at x, y.
const char* const k_pointer[11] = {
    "rw..........",
    "krww........",
    ".krrww......",
    ".krrrrww....",
    "..krrrrrww..",
    "..krrrrrrr..",
    "...krrrw....",
    "...krrkrw...",
    "....kr.krw..",
    "....kr..krw.",
    ".........kr." };
void big_arrow(Pen& p, i32 x, i32 y, u8 pal) {
    for (i32 r = 0; r < 11; r++) for (i32 k = 0; k < 12;) {
        i32 k0 = k;
        char ch = k_pointer[r][k];
        while (k < 12 && k_pointer[r][k] == ch) k++;
        if (ch != '.') rect(p, x + k0 * 2, y + r * 2, x + k * 2, y + r * 2 + 2, ch == 'k' ? BLACK : ch == 'w' ? CREAM : pal);
    }
}
void draw_ptr(Pen& p, const ClkGame& g, i32 kx, i32 ky) {
    const ClkPtr& t = g.ptr;
    i32 x = t.x, y = TOP + t.y;
    if (t.state == PS_HELD) { big_arrow(p, kx + 12, ky - 14, RED); return; }
    if (t.state == PS_AIMS || t.state == PS_STUCK) {     // the cell it wants
        i32 cx = t.cx * C, cy = TOP + t.cy * C;
        u8 pal = t.state == PS_STUCK || t.t / 6u % 2u ? YELLOW : RED;
        for (i32 k = 1; k < 3; k++) {
            rect(p, cx - k, cy - k, cx + C + k, cy - k + 1, pal); rect(p, cx - k, cy + C + k - 1, cx + C + k, cy + C + k, pal);
            rect(p, cx - k, cy - k, cx - k + 1, cy + C + k, pal); rect(p, cx + C + k - 1, cy - k, cx + C + k, cy + C + k, pal);
        }
    }
    i32 up = t.state == PS_STUCK || t.state == PS_DAZED ? 0 : t.state == PS_AIMS && t.t < 8 ? t.t * 2 : 16;
    if (up) rect(p, x - 5, y - 2, x + 6, y + 3, BLACK);  // its shadow
    if (t.state == PS_STUCK) x += (i32)(t.t / 3u % 2u) * 2 - 1;
    big_arrow(p, x, y - up, t.state == PS_DAZED ? SOFT : RED);
    if (t.state == PS_DAZED) for (i32 i = 0; i < 3; i++) {       // stars
        i32 a = (i32)((g.ticks / 5u + (u32)i * 4u) % 12u), sx = x + 4 + (a < 6 ? a * 4 - 10 : 34 - a * 4), sy = y - 6 + (a < 6 ? 0 : 5);
        rect(p, sx, sy + 1, sx + 5, sy + 3, YELLOW);
        rect(p, sx + 1, sy, sx + 3, sy + 5, YELLOW);
    }
}
// D359: Intuition wakes: the click that came through takes the first window by its title bar and moves it.
void draw_wake(Pen& p, const ClkGame& g) {
    i32 t = (i32)g.wait - 40;
    if (g.done) t = (i32)CLK_WAKE;
    if (t < 0) return;
    i32 go = t < 90 ? 0 : t < 170 ? (t - 90) / 2 : 40, x = 60 + go, y = 74 + go / 4;
    rect(p, 0, TOP - 2, (i32)UI_W, 227, BLUE);
    rect(p, 0, TOP - 2, (i32)UI_W, TOP + 10, WHITE);
    rect(p, x, y, x + 150, y + 84, WHITE);
    rect(p, x + 2, y + 13, x + 148, y + 82, BLUE);
    if (t >= 70) for (i32 i = 0; i < 4; i++) rect(p, x + 16, y + 2 + i * 3, x + 118, y + 3 + i * 3, BLUE);
    rect(p, x + 2, y + 2, x + 12, y + 11, BLUE);
    rect(p, x + 5, y + 5, x + 9, y + 8, ORANGE);
    rect(p, x + 122, y + 2, x + 134, y + 11, BLUE);
    rect(p, x + 136, y + 2, x + 148, y + 11, BLUE);
    i32 in = t < 60 ? 60 - t : 0;                // the real mouse pointer: Intuition moves it again
    big_arrow(p, x + 60 + in * 3, y + 6 + in * 2, RED);
}
void put2(char* t, u32 v) { t[0] = (char)(v > 9u ? '0' + v / 10u : ' '); t[1] = (char)('0' + v % 10u); }
}  // namespace

ClkEnd clk_end(const ClkGame& g, u8* x, u8* y) {
    static Light li = {};                        // off the AROS stack
    trace(g, li);
    u32 w = worst(g, li);
    if (x) *x = li.ex[w];
    if (y) *y = li.ey[w];
    return (ClkEnd)li.end[w];
}

// D365: 20 bits, an address in the first megabyte. A cell has its own address, so the same frame shows the same one.
void clk_address(const ClkPtr& p, char out[7]) {
    static const char hex[] = "0123456789ABCDEF", home[] = "05C38";
    out[0] = '$';
    for (u32 i = 0; i < 5; i++) {
        u32 v = ((p.cx * 73u + p.cy * 151u + i * 41u + 7u) * 2654435761u) >> 28;
        if (!i) v = 1u + v % 7u;                 // chip memory
        if (hex[v] == home[i]) v = (v + 1u) % 16u;
        out[1 + i] = i < p.hits ? home[i] : hex[v];
    }
    out[6] = 0;
}

u32 clk_frame(const ClkGame& g, UiQuad* out, u32 cap, u32* nrect) {
    static UiFrame f = {};                       // off the AROS stack
    static Light li = {};
    trace(g, li);
    const Level& l = k_level[g.level];
    f.nrect = f.nquad = 0;
    Pen p = { out, cap, 0, true, &f };
    rect(p, 0, 0, (i32)UI_W, (i32)UI_H, BOARD);
    for (i32 i = 0; i < 12; i++) {               // thin lines of the board, and the holes at their ends
        i32 x = 10 + i * 27, y0 = TOP + 8 + i * 37 % 90, y1 = y0 + 50 + i * 53 % 70;
        rect(p, x, y0, x + 1, y1, LINE);
        rect(p, x, y1, x + 18, y1 + 1, LINE);
        rect(p, x - 1, y0 - 2, x + 2, y0 + 1, SOFT);
        rect(p, x + 17, y1 - 1, x + 20, y1 + 2, SOFT);
    }
    for (const Chip& h : l.chip) pins(p, h.x, h.y, h.x + h.w, h.y + h.h);
    for (u32 y = 0; y < CLK_H; y++) for (u32 x = 0; x < CLK_W; x++) cell(p, g, li, x, y);
    rect(p, 0, 0, (i32)UI_W, TOP - 2, CHIP);
    rect(p, 0, 227, (i32)UI_W, (i32)UI_H, CHIP);
    for (u32 i = 0; i < g.count; i++) {
        const ClkOne& o = g.one[i];
        i32 x = o.x * C + 4, y = TOP + o.y * C + 2;
        if (o.state == CK_WALKS) {
            i32 back = (i32)(o.left * CLK_CELL / CLK_PACE);
            u32 pace = o.held ? 20u : 6u;        // in a queue they shuffle their feet
            const char* const* s = o.key ? k_key[(g.ticks / pace + i) % 2u] : k_click[(g.ticks / pace + i) % 2u];
            sprite(p, x - dx_of(o.dir) * back, y - dy_of(o.dir) * back, s, 8, 11, o.dir == DIR_W);
        } else if (o.state >= CK_HOME && o.gone < 30u) {   // a plus over the program, or a cross
            i32 up = o.gone / 3;
            u8 pal = o.state == CK_HOME ? GREEN : RED;
            y -= 8 + up;
            if (o.state == CK_HOME) { rect(p, x + 3, y, x + 6, y + 9, pal); rect(p, x, y + 3, x + 9, y + 6, pal); }
            else for (i32 k = 0; k < 8; k++) { rect(p, x + k, y + k, x + k + 2, y + k + 1, pal); rect(p, x + 7 - k, y + k, x + 9 - k, y + k + 1, pal); }
        }
    }
    static const char* const bug[2][9] = {
        { ".k......k.", "..k.rr.k..", "k..rrrr..k", ".krrwwrrk.", "..rrrrrr..", "kkrrrrrrrkk", "..rrrrrr..", ".k.rrrr.k.", "k........k" },
        { "..k....k..", "..k.rr.k..", ".k.rrrr.k.", "..rrwwrr..", "kkrrrrrrrkk", "..rrrrrr..", ".krrrrrrrk.", "k..rrrr..k", "..k....k.." } };
    for (u32 i = 0; i < CLK_BUGS; i++) {
        const ClkBug& b = g.bug[i];
        i32 x = b.x * C, y = b.y * C;
        if (b.state == BS_RUNS) { bug_at(b, x, y); sprite(p, x + 3, TOP + y + 3, bug[g.ticks / 4u % 2u], 10, 9, false); }
        if (b.state == BS_GONE && b.gone < 30u) { i32 up = TOP + y - b.gone / 3; rect(p, x + 7, up, x + 10, up + 9, GREEN); rect(p, x + 4, up + 3, x + 13, up + 6, GREEN); }
    }
    i32 back = g.left * C / (i32)CLK_STEP, kx = g.kx * C - ((i32)g.dx - 1) * back, ky = TOP + g.ky * C - ((i32)g.dy - 1) * back;
    if (!g.left) { kx = g.kx * C; ky = TOP + g.ky * C; }
    char fc = at(g, g.kx + dx_of(g.face), g.ky + dy_of(g.face));
    i32 hx = g.kx + dx_of(g.face), hy = g.ky + dy_of(g.face);
    bool hole = !g.left && ((fc == 'O' && g.plank) || fc == 'G');
    if (!g.left && !hole && at(g, g.kx, g.ky) != 'p' && !sign(at(g, g.kx, g.ky))) hole = wire_by(g, hx, hy);
    const u32 bad = worst(g, li);
    const u8 end = li.end[bad];
    if ((end == CE_BREAK || end == CE_REGISTER || end == CE_WRONG) && !g.out && g.ticks / 12u % 2u) {   // D357: here the line stops
        i32 x = li.ex[bad] * C, y = TOP + li.ey[bad] * C;
        for (i32 k = 2; k < 4; k++) {
            rect(p, x - k, y - k, x + C + k, y - k + 1, WHITE); rect(p, x - k, y + C + k - 1, x + C + k, y + C + k, WHITE);
            rect(p, x - k, y - k, x - k + 1, y + C + k, WHITE); rect(p, x + C + k - 1, y - k, x + C + k, y + C + k, WHITE);
        }
    }
    if (hole) {                                  // what FIRE would do it to
        i32 x = hx * C, y = TOP + hy * C;
        rect(p, x, y, x + C, y + 1, YELLOW); rect(p, x, y + C - 1, x + C, y + C, YELLOW);
        rect(p, x, y, x + 1, y + C, YELLOW); rect(p, x + C - 1, y, x + C, y + C, YELLOW);
    }
    for (i32 r = 0; r < 12; r++) for (i32 k = 0; k < 12;) {      // Kathy
        bool flip = g.face == DIR_W;
        char ch = k_kitty[r][flip ? 11 - k : k];
        i32 k0 = k;
        while (k < 12 && k_kitty[r][flip ? 11 - k : k] == ch) k++;
        if (ch != '.') rect(p, kx + (k0 * 16 + 6) / 12, ky + (r * 16 + 6) / 12, kx + (k * 16 + 6) / 12, ky + ((r + 1) * 16 + 6) / 12, ch == 'k' ? BLACK : ch == 'w' ? WHITE : ORANGE);
    }
    if (!g.left && sign(at(g, g.kx, g.ky))) {    // she hides the sign she stands on: it shows over her head
        rect(p, kx - 1, ky - 18, kx + 17, ky, YELLOW);
        rect(p, kx, ky - 17, kx + 16, ky - 1, BLUE);
        arrow(p, kx, ky - 17, sign_dir(g.map[g.ky][g.kx]), g.how[g.ky][g.kx] == CH_FLIPS ? YELLOW : WHITE);
    }
    if (g.stun && g.stun / 4u % 2u) { rect(p, kx + 2, ky - 5, kx + 6, ky - 2, YELLOW); rect(p, kx + 10, ky - 7, kx + 14, ky - 4, YELLOW); }
    i32 ax = 0, ay = 0;                          // D365: its address goes beside it
    if (g.level == CLK_BOSS) {
        draw_ptr(p, g, kx, ky);
        const ClkPtr& t = g.ptr;
        const bool held = t.state == PS_HELD;
        ax = held ? kx + 8 : t.x;
        ay = (held ? ky + 8 : TOP + t.y) + 12;    // under the row it is on, so it hides no switch
        ax += ax + 78 > (i32)UI_W ? -52 : 27;
        if (ay < TOP) ay = TOP;
        if (ay > 215) ay = 215;
        rect(p, ax - 2, ay - 2, ax + 50, ay + 10, BLACK);
    }
    const bool wake = g.level == CLK_BOSS && (g.done || g.wait >= 40u) && g.out;
    if (wake) draw_wake(p, g);
    if (g.plank) { rect(p, kx - 1, ky - 6, kx + 17, ky, BLACK); rect(p, kx, ky - 5, kx + 16, ky - 1, ORANGE); rect(p, kx, ky - 5, kx + 3, ky - 1, TIN); rect(p, kx + 13, ky - 5, kx + 16, ky - 1, TIN); }
    if (g.done) { rect(p, 40, 182, 280, 220, BLACK); rect(p, 42, 184, 278, 218, CHIP); }
    flush(p);
    *nrect = p.n;                                // rects first, then text
    text(p, 4, 5, l.name, ORANGE);
    if (g.level == CLK_BOSS && !wake) {          // the digits she put right are green
        char a[7], right[7];
        clk_address(g.ptr, a);
        std::memcpy(right, a, 7);
        right[g.ptr.hits ? 1 + g.ptr.hits : 0] = 0;
        text(p, (float)ax, (float)ay, a, YELLOW);
        if (right[0]) text(p, (float)ax, (float)ay, right, GREEN);
    }
    if (!wake) for (const Chip& h : l.chip) text(p, (float)(h.x + h.w / 2) - (float)std::strlen(h.name) * (float)FONT_GLYPH_W / 2.0f, (float)(h.y + h.h / 2 - 4), h.name, SOFT);
    char n[24] = "home   /    lost   ", b[29];
    put2(n + 5, g.home);
    put2(n + 8, g.need);
    put2(n + 17, g.lost);
    if (g.level == CLK_BOSS) {
        std::memcpy(b, "hits  /5 in  /5 lost   /12", 27);
        b[5] = (char)('0' + g.ptr.hits);
        b[12] = (char)('0' + g.home);
        put2(b + 21, g.lost);
    }
    text(p, g.level == CLK_BOSS ? 110.0f : 156.0f, 5, g.level == CLK_BOSS ? b : n, g.out ? GREEN : g.over ? RED : WHITE);
    if (g.done) { mid(p, 189, g.prize ? "A floppy falls out of it!" : "Intuition is awake!", WHITE); mid(p, 205, g.chapter ? "fire: go on" : "fire: to the village", YELLOW); }
    char c = at(g, g.kx, g.ky);
    bool wire = g.plank;                         // this level has a wire
    for (u32 y = 0; y < CLK_H; y++) for (u32 x = 0; x < CLK_W; x++) if (g.map[y][x] == 'p' || g.map[y][x] == '=') wire = true;
    const char* wrong = end == CE_CIRCLE ? "They go round in circles! Turn a switch" : end == CE_REGISTER ? "Stops at the red register. Go there!" :
                        end == CE_BREAK ? (!wire ? "The line ends in a break! Turn a switch" : g.plank ? "A break in the line! Bridge it" : "A break in the line! Get the wire") :
                        end == CE_WRONG ? "That is not where these belong" :
                        l.group[0].who ? l.tip[0] : "The line is whole! Let them come";
    u32 bugs = 0;
    for (const ClkBug& b : g.bug) bugs += b.state == BS_RUNS ? 1u : 0u;
    if (bugs) wrong = "A bug! Chase it into a break";
    const u8 how = g.how[g.ky][g.kx];
    u32 k = g.ticks / 150u % 4u;
    const char* act = hole ? (fc == 'G' ? "FIRE: clear the register" : g.plank ? "FIRE: bridge it" : "FIRE: take the wire") :
                      sign(c) ? (how == CH_FLIPS ? "FIRE: flip it over" : how ? "FIRE: turn all of this colour" : "FIRE: turn it  FIRE + arrow: set it") : c == 'p' ? "FIRE: take the wire" :
                      !g.started && k % 2u ? "No clicks come until you turn a switch" : k < 3 ? l.tip[!k && wrong == l.tip[0] ? 1 : k] : "R: start the level again";
    if (g.level == CLK_BOSS && g.started) {
        u8 s = g.ptr.state;
        if (s == PS_HELD) act = end == CE_HOME ? "It points to Intuition! Now one click" : "It points to Intuition! Mend the line";
        else if (s == PS_STUCK) act = ptr_near(g) ? "FIRE: pounce on it!" : "It holds still! Get to it";
        else if (s == PS_AIMS) act = "It aims! Wait beside the frame";
        else if (s == PS_DAZED) act = "One digit right! A lost click is back";
    }
    if (g.level == CLK_BOSS && g.out) mid(p, 231, g.wait < 40u && !g.done ? "A click is through!" : "The first window moves", GREEN);
    else mid(p, 231, g.out ? "Enough of them are home!" : g.over ? "Too many got lost. FIRE: again" : wrong, g.out || (!g.over && end == CE_HOME && !bugs) ? GREEN : g.over ? RED : YELLOW);
    if (!g.out) mid(p, 243, g.over ? wrong : act, WHITE);
    if (!p.fits) { *nrect = 0; return 0; }
    return p.n;
}
