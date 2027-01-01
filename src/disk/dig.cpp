// dig.cpp — D347, D348: see dig.h.
#include "dig.h"
#include "font.h"
#include "../roomart/sprites.h"
#include <cstring>

namespace {

struct Level { const char* name; const char* tip; u8 need, all; const char* row[DIG_H]; };

// # wall, . memory, O block, * free byte, X the way out, K Kathy, g guard, B the boss at home, ~ the leak, = the exchange.
const Level k_level[DIG_LEVELS] = {
    { "Free bytes", "Dig. A block falls when it hangs", 6, 9, {
        "####################",
        "#K.....O......*....#",
        "#..*.......O.......#",
        "#......O......O....#",
        "#..O...*......*..O.#",
        "#...........O......#",
        "#..........O*O.....#",
        "#..O.......#####...#",
        "#..*.......#..*....#",
        "#......O...#.....O.#",
        "#...O..*...#..O....#",
        "#...........*.....X#",
        "####################" } },
    { "The guards", "A block on a guard leaves a byte", 8, 10, {
        "####################",
        "#K......O.....O....#",
        "#...O.........*....#",
        "#..       ..      .#",
        "#.. ..*.. .. .... .#",
        "#..g..... .. .*..g.#",
        "#.. ..... .. .... .#",
        "#..       ..      .#",
        "#...O...O....O..O..#",
        "#..*......*......*.#",
        "#####..      ..#####",
        "#*.... g    g ....X#",
        "####################" } },
    { "Rolling blocks", "Blocks roll off blocks. You can push", 8, 13, {
        "####################",
        "#K....O....O.......#",
        "#.....O...OO....*..#",
        "#..*..O...*O*......#",
        "#######..#####..O..#",
        "#.....O......#..O*.#",
        "#.*..OO.....*#.OO..#",
        "#....*O......#.*O..#",
        "#..#######..####..##",
        "#..*....O.....O....#",
        "#.....O*O....OO.*..#",
        "#.....###....*OO..X#",
        "####################" } },
    { "The leak", "It grows. Shut it in, wait, then open it", 20, 31, {
        "####################",
        "#K.................#",
        "#..*............*..#",
        "#...O ....... O....#",
        "#..## ####### ##...#",
        "#...#.........#....#",
        "#...#....~~...O....#",
        "#...#........#.....#",
        "#...##########.....#",
        "#..*.........O..*..#",
        "#.....O.....O......#",
        "#..O......*.......X#",
        "####################" } },
    { "The exchange", "A block that falls on it leaves a byte", 7, 9, {
        "####################",
        "#K.................#",
        "#...O.O.OO.OO.O.O..#",
        "#..................#",
        "#....O..O..O..O....#",
        "#..................#",
        "###.==##==##==##.###",
        "#...  ..  ..  .....#",
        "#...  ..  ..  .....#",
        "#...g         .....#",
        "#.....O....O....O..#",
        "#..*.......*......X#",
        "####################" } },
    { "Everything at once", "You know them all by now", 16, 24, {
        "####################",
        "#K....O.....*..O...#",
        "#..O.*O...O.......*#",
        "#..O.....O.O..    .#",
        "#...O ....O... .. .#",
        "##### ###==###g   .#",
        "#......#.  .#......#",
        "#..~...#.  .#.O..O.#",
        "#......#.  .#..*...#",
        "####O###....####.###",
        "#.......     g.....#",
        "#..*....O.....O.*.X#",
        "####################" } },
    { "Level Seven", "Hit it, or shut it in at its home", 0, 0, {
        "####################",
        "#K.................#",
        "#..O..O..OO..O..O..#",
        "#..................#",
        "#.                .#",
        "#. ..O...O....O.. .#",
        "#. .............. .#",
        "#.                .#",
        "#. .O..## ###..O. .#",
        "#. ....#   B#.... .#",
        "#. ....######.... .#",
        "#.                X#",
        "####################" } },
};

constexpr u32 GUARD_STEP = 12, OUT = 100, HOME_REST = 100, HIT_REST = 75, SHUT_TICKS = 50, PAUSE = 40, NEXT = 75;
constexpr u32 LEAK_MAX = 45, LOOT = 8, SUPPLY = 200, SUPPLY_MIN = 5;
constexpr u8 k_dir[4] = { DIR_N, DIR_E, DIR_S, DIR_W }, k_side[2] = { DIR_W, DIR_E };
constexpr u32 k_turn[4] = { 3, 0, 1, 2 };       // left, on, right, back

i32 dx_of(u8 d) { return d == DIR_E ? 1 : d == DIR_W ? -1 : 0; }
i32 dy_of(u8 d) { return d == DIR_S ? 1 : d == DIR_N ? -1 : 0; }

void put(DigMover& m, u32 x, u32 y) {
    std::memset(&m, 0, sizeof m);
    m.x = m.fx = (u8)x;
    m.y = m.fy = (u8)y;
    m.on = 1;
    m.face = DIR_E;
}

void go(DigMover& m, u8 d, u32 ticks) {
    m.fx = m.x;
    m.fy = m.y;
    m.x = (u8)((i32)m.x + dx_of(d));
    m.y = (u8)((i32)m.y + dy_of(d));
    m.left = m.len = (u8)ticks;
    m.face = d;
}

// Where it is drawn, in pixels of the field.
void at(const DigMover& m, i32* x, i32* y) {
    i32 back = m.left && m.len ? (i32)(DIG_CELL * m.left / m.len) : 0;
    *x = (i32)(m.x * DIG_CELL) + ((i32)m.fx - (i32)m.x) * back;
    *y = (i32)(m.y * DIG_CELL) + ((i32)m.fy - (i32)m.y) * back;
}

// The cell its middle is in.
bool stands(const DigMover& m, u32 x, u32 y) {
    if (!m.on) return false;
    i32 px = 0, py = 0;
    at(m, &px, &py);
    return (u32)(px + 8) / DIG_CELL == x && (u32)(py + 8) / DIG_CELL == y;
}

bool touch(const DigMover& a, const DigMover& b) {
    i32 ax = 0, ay = 0, bx = 0, by = 0;
    at(a, &ax, &ay);
    at(b, &bx, &by);
    i32 dx = ax - bx, dy = ay - by;
    return dx < 10 && dx > -10 && dy < 10 && dy > -10;
}

void noise(DigState& s, DigNoise n) { s.noise |= 1u << n; }
u32 chance(DigState& s, u32 n) { s.seed = s.seed * 1103515245u + 12345u; return (s.seed >> 16) % n; }

bool kathy_at(const DigState& s, u32 x, u32 y) { return s.kat.x == x && s.kat.y == y; }

// The first half is over: it breaks its home open, digs from now on, and drops free bytes.
void break_out(DigState& s) {
    s.stage = 1;
    s.hits = DIG_HITS;
    s.out = OUT;
    s.hurt = s.going = 0;
    s.rest = s.shut = s.got = 0;
    s.need = LOOT;
    for (u32 y = 1; y < DIG_H - 1; y++) for (u32 x = 1; x < DIG_W - 1; x++) if (s.cell[y][x] == D_WALL) s.cell[y][x] = D_MEMORY;
    u32 left = LOOT;
    for (u32 k = 0; k < 4000 && left; k++) {
        u32 x = 1 + chance(s, DIG_W - 2), y = 1 + chance(s, DIG_H - 2);
        if (s.cell[y][x] != D_MEMORY || (kathy_at(s, x, y))) continue;
        s.cell[y][x] = D_BYTE;
        left--;
    }
    s.need -= left;
    noise(s, DN_BREAK);
}

// A block comes into (x, y): true when it broke on somebody.
bool lands_on(DigState& s, u32 x, u32 y) {
    if (kathy_at(s, x, y)) { s.end = DIG_CRUSHED; noise(s, DN_CRUSH); return false; }
    for (DigMover& g : s.guard) {
        if (!stands(g, x, y)) continue;
        g.on = 0;
        s.cell[y][x] = D_BYTE;
        noise(s, DN_BURST);
        return true;
    }
    if (s.has_boss && stands(s.boss, x, y)) {
        s.hits++;
        s.out = OUT;
        s.hurt = !s.stage;                       // its home is gone in the second half
        noise(s, DN_HIT);
        s.cell[y][x] = D_EMPTY;
        if (!s.stage && s.hits >= DIG_HITS) break_out(s);
        else if (s.hits >= 2 * DIG_HITS) { s.boss.on = 0; s.has_boss = 0; s.won_by = 1; }
        return true;
    }
    return false;
}

void block_move(DigState& s, u32 x, u32 y, u32 nx, u32 ny, u8 d) {
    s.cell[y][x] = D_EMPTY;
    s.fall[y][x] = 0;
    s.fall[ny][nx] = 0;
    if (lands_on(s, nx, ny)) return;
    s.cell[ny][nx] = D_BLOCK;
    s.fall[ny][nx] = 2;
    s.from[ny][nx] = d;
}

// One beat of all blocks, the lowest first, so that each moves one cell at most.
void blocks(DigState& s) {
    std::memset(s.from, 0, sizeof s.from);
    for (u32 y = DIG_H - 2; y > 0; y--) {
        for (u32 x = 1; x < DIG_W - 1; x++) {
            if (s.cell[y][x] != D_BLOCK || s.from[y][x]) continue;
            u8& f = s.fall[y][x];
            u8 below = s.cell[y + 1][x];
            if (below == D_SWAP && f == 2) {                                  // out below, on the lowest free cell
                u32 to = y + 1;
                while (to + 1 < DIG_H && s.cell[to + 1][x] == D_EMPTY && !kathy_at(s, x, to + 1)) to++;
                s.cell[y][x] = D_EMPTY;
                f = 0;
                if (to > y + 1) s.cell[to][x] = D_BYTE;
                noise(s, DN_SWAP);
                continue;
            }
            if (below == D_EMPTY) {
                if (kathy_at(s, x, y + 1) && f != 2) { f = 0; continue; }     // she carries it
                if (f) block_move(s, x, y, x, y + 1, DIR_S);
                else f = 1;                                                   // loose: a beat to get away
                continue;
            }
            if (below == D_BLOCK && !s.fall[y + 1][x]) {
                u8 roll = 0;
                for (u8 d : k_side) {
                    u32 nx = (u32)((i32)x + dx_of(d));
                    if (!roll && s.cell[y][nx] == D_EMPTY && s.cell[y + 1][nx] == D_EMPTY && !kathy_at(s, nx, y)) roll = d;
                }
                if (roll) {
                    if (f) block_move(s, x, y, (u32)((i32)x + dx_of(roll)), y, roll);
                    else f = 1;
                    continue;
                }
            }
            if (f == 2) noise(s, DN_LAND);
            f = 0;
        }
    }
}

void kathy(DigState& s, u8 dir, bool fire) {
    DigMover& k = s.kat;
    if (s.dig) s.dig--;
    if (k.left) k.left--;
    if (k.left) return;
    k.fx = k.x;
    k.fy = k.y;
    if (!dir) { s.push = 0; return; }
    if (dir != k.face) s.push = 0;
    k.face = dir;
    u32 nx = (u32)((i32)k.x + dx_of(dir)), ny = (u32)((i32)k.y + dy_of(dir));
    u8& c = s.cell[ny][nx];
    if (fire) {                                  // dig there without going
        s.push = 0;
        if (s.dig || (c != D_MEMORY && c != D_BYTE)) return;
        if (c == D_BYTE) s.got++;
        noise(s, c == D_BYTE ? DN_BYTE : DN_DIG);
        c = D_EMPTY;
        s.dig = DIG_STEP;
        return;
    }
    if (s.dig) return;
    if (c == D_WALL || c == D_LEAK || c == D_SWAP) return;
    if (c == D_EXIT) {
        if (dig_open(s)) {
            go(k, dir, DIG_STEP);
            s.end = DIG_OUT;
            if (s.has_boss) s.won_by = 2;
            noise(s, DN_OUT);
        }
        return;
    }
    if (c == D_BLOCK) {
        u32 bx = (u32)((i32)nx + dx_of(dir));
        if (!dx_of(dir) || s.fall[ny][nx] || s.cell[ny][bx] != D_EMPTY) { s.push = 0; return; }
        if (++s.push < DIG_STEP) return;
        s.push = 0;
        block_move(s, nx, ny, bx, ny, dir);
        s.fall[ny][bx] = 0;
        noise(s, DN_PUSH);
    }
    if (c == D_BYTE) { s.got++; noise(s, DN_BYTE); }
    else if (c == D_MEMORY) noise(s, DN_DIG);
    c = D_EMPTY;
    go(k, dir, DIG_STEP);
}

bool free_at(const DigState& s, u32 x, u32 y, u8 d) {
    return s.cell[(u32)((i32)y + dy_of(d))][(u32)((i32)x + dx_of(d))] == D_EMPTY;
}

// A guard keeps a wall at its left hand.
void guard(DigState& s, DigMover& g) {
    if (!g.on) return;
    if (g.left) g.left--;
    if (g.left) return;
    g.fx = g.x;
    g.fy = g.y;
    u32 f = 0;
    while (f < 3 && k_dir[f] != g.face) f++;
    for (u32 turn : k_turn) {
        u8 d = k_dir[(f + turn) % 4u];
        if (free_at(s, g.x, g.y, d)) { go(g, d, GUARD_STEP); return; }
    }
}

// Every cell that can be reached from (x, y): over empty cells, or also through what can be dug.
void flood(const DigState& s, u32 x, u32 y, bool dug, u16 far_[DIG_H][DIG_W]) {
    static u16 q[DIG_W * DIG_H] = {};
    std::memset(far_, 0xFF, sizeof(u16) * DIG_W * DIG_H);
    u32 head = 0, tail = 0;
    far_[y][x] = 0;
    q[tail++] = (u16)(y * DIG_W + x);
    while (head < tail) {
        u32 cx = q[head] % DIG_W, cy = q[head] / DIG_W;
        head++;
        for (u8 d : k_dir) {
            u32 nx = (u32)((i32)cx + dx_of(d)), ny = (u32)((i32)cy + dy_of(d));
            if (nx >= DIG_W || ny >= DIG_H || far_[ny][nx] != 0xFFFF) continue;
            u8 c = s.cell[ny][nx];
            bool in = c == D_EMPTY || (dug && (c == D_MEMORY || c == D_BYTE || c == D_EXIT || (c == D_BLOCK && s.fall[ny][nx])));
            if (!in) continue;
            far_[ny][nx] = (u16)(far_[cy][cx] + 1);
            q[tail++] = (u16)(ny * DIG_W + nx);
        }
    }
}

// What its way costs when it digs: memory takes it longer, and it does not like to go below a block.
void dig_way(const DigState& s, u32 x, u32 y, u16 far_[DIG_H][DIG_W]) {
    std::memset(far_, 0xFF, sizeof(u16) * DIG_W * DIG_H);
    far_[y][x] = 0;
    for (bool more = true; more;) {
        more = false;
        for (u32 cy = 1; cy < DIG_H - 1; cy++) for (u32 cx = 1; cx < DIG_W - 1; cx++) {
            if (s.cell[cy][cx] != D_EMPTY && s.cell[cy][cx] != D_MEMORY) continue;
            u32 best = far_[cy][cx], cost = (s.cell[cy][cx] == D_MEMORY ? 2u : 1u) + (s.cell[cy - 1][cx] == D_BLOCK ? 3u : 0u);
            for (u8 d : k_dir) {
                u32 n = far_[(u32)((i32)cy + dy_of(d))][(u32)((i32)cx + dx_of(d))];
                if (n != 0xFFFF && n + cost < best) best = n + cost;
            }
            if (best < far_[cy][cx]) { far_[cy][cx] = (u16)best; more = true; }
        }
    }
}

// Too few blocks left to hit it with: another one comes out of the ceiling, never close over her.
void supply(DigState& s) {
    if (s.tick % SUPPLY) return;
    u32 n = 0;
    for (u32 y = 1; y < DIG_H - 1; y++) for (u32 x = 1; x < DIG_W - 1; x++) if (s.cell[y][x] == D_BLOCK) n++;
    if (n >= SUPPLY_MIN) return;
    for (u32 k = 0; k < 20; k++) {
        u32 x = 1 + chance(s, DIG_W - 2);
        i32 dx = (i32)x - (i32)s.kat.x;
        if ((dx < 3 && dx > -3) || s.cell[1][x] == D_BLOCK || s.cell[1][x] == D_BYTE) continue;
        s.cell[1][x] = D_BLOCK;
        s.fall[1][x] = 0;
        noise(s, DN_LAND);
        return;
    }
}

// The leak takes a cell beside it now and then.
void leak(DigState& s) {
    if (s.tick % DIG_STEP) return;
    u32 size = 0, edge = 0, pick = 0;
    for (u32 round = 0; round < 2; round++) {
        u32 n = 0;
        for (u32 y = 1; y < DIG_H - 1; y++) for (u32 x = 1; x < DIG_W - 1; x++) {
            if (s.cell[y][x] == D_LEAK) { if (!round) size++; continue; }
            if (s.cell[y][x] != D_MEMORY && s.cell[y][x] != D_EMPTY) continue;
            bool beside = false;
            for (u8 d : k_dir) if (s.cell[(u32)((i32)y + dy_of(d))][(u32)((i32)x + dx_of(d))] == D_LEAK) beside = true;
            if (!beside) continue;
            if (!round) edge++;
            else if (n++ == pick) {
                if (kathy_at(s, x, y)) return;
                s.cell[y][x] = D_LEAK;
                noise(s, DN_LEAK);
                return;
            }
        }
        if (!size) return;
        if (!edge || size > LEAK_MAX) {
            for (u32 y = 1; y < DIG_H - 1; y++) for (u32 x = 1; x < DIG_W - 1; x++) if (s.cell[y][x] == D_LEAK) s.cell[y][x] = edge ? D_BLOCK : D_BYTE;
            noise(s, edge ? DN_LAND : DN_SWAP);
            return;
        }
        if (s.tick % (size < 8 ? 64u : size < 16 ? 40u : 24u)) return;       // the bigger, the faster; whole beats
        pick = chance(s, edge);
    }
}

void boss(DigState& s) {
    if (!s.has_boss) return;
    supply(s);
    DigMover& b = s.boss;
    if (s.out) { if (!--s.out && s.hurt) { s.hurt = 0; s.going = 1; } return; }   // after a hit it goes home first
    if (b.left) b.left--;
    if (s.rest) { s.rest--; return; }
    if (b.left) return;
    b.fx = b.x;
    b.fy = b.y;
    if (s.going && b.x == s.home_x && b.y == s.home_y) { s.going = 0; s.rest = HIT_REST; return; }
    static u16 way[DIG_H][DIG_W] = {};
    if (s.going) flood(s, s.home_x, s.home_y, false, way);
    if (s.going && way[b.y][b.x] == 0xFFFF) s.going = 0;
    auto ways = [&](u32 x, u32 y) { if (s.stage) dig_way(s, x, y, way); else flood(s, x, y, false, way); };
    if (!s.going) ways(s.kat.x, s.kat.y);
    u32 best = way[b.y][b.x];
    u8 to = 0;
    if (best != 0xFFFF) {
        for (u8 d : k_dir) {
            u32 nx = (u32)((i32)b.x + dx_of(d)), ny = (u32)((i32)b.y + dy_of(d));
            if (way[ny][nx] < best) { best = way[ny][nx]; to = d; }
        }
    } else {                                     // no way to her: up and down its tunnels, as near as it gets
        ways(b.x, b.y);
        u32 near_ = 0xFFFF, gx = b.x, gy = b.y;
        for (u32 y = 1; y < DIG_H - 1; y++) for (u32 x = 1; x < DIG_W - 1; x++) {
            if (way[y][x] == 0xFFFF) continue;
            i32 dx = (i32)x - (i32)s.kat.x, dy = (i32)y - (i32)s.kat.y;
            u32 far_ = (u32)((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy));
            if (far_ < near_) { near_ = far_; gx = x; gy = y; }
        }
        if (gx == b.x && gy == b.y) return;
        ways(gx, gy);
        best = way[b.y][b.x];
        for (u8 d : k_dir) {
            u32 nx = (u32)((i32)b.x + dx_of(d)), ny = (u32)((i32)b.y + dy_of(d));
            if (way[ny][nx] < best) { best = way[ny][nx]; to = d; }
        }
    }
    if (!to) return;
    u32 ticks = s.stage ? 14 - (s.hits - DIG_HITS) : 14 - 2 * s.hits;
    u8& c = s.cell[(u32)((i32)b.y + dy_of(to))][(u32)((i32)b.x + dx_of(to))];
    if (c == D_MEMORY) { c = D_EMPTY; ticks += 6; noise(s, DN_DIG); }
    go(b, to, ticks);
}

// Shut in: it could not get to her or to the way out even if she dug everything away, and she can still leave.
bool shut_in(const DigState& s) {
    static u16 way[DIG_H][DIG_W] = {};
    flood(s, s.kat.x, s.kat.y, true, way);
    if (way[s.boss.y][s.boss.x] != 0xFFFF) return false;
    for (u32 y = 0; y < DIG_H; y++) for (u32 x = 0; x < DIG_W; x++) if (s.cell[y][x] == D_EXIT) return way[y][x] != 0xFFFF;
    return false;
}

// She can't get to the way out any more, whatever she digs.
bool stuck(const DigState& s) {
    static u16 way[DIG_H][DIG_W] = {};
    flood(s, s.kat.x, s.kat.y, true, way);
    for (u32 y = 0; y < DIG_H; y++) for (u32 x = 0; x < DIG_W; x++) if (s.cell[y][x] == D_EXIT) return way[y][x] == 0xFFFF;
    return true;
}

// The World of about three seconds ago.
void back_in_time(DigGame& g) {
    u32 now = g.s.tick, i = g.nhist;
    while (i > 1 && g.hist[i - 1].tick + DIG_BACK > now) i--;
    if (i) { g.s = g.hist[i - 1]; g.nhist = i; }
    if (g.s.has_boss && g.s.out < OUT) g.s.out = OUT;         // it is dazed for two seconds, where it was then
}

bool life(DigGame& g) {
    g.lives--;
    g.event = DE_LIFE;
    if (g.lives) return true;
    if (g.chapter) { g.over = 1; g.event = DE_OVER; return false; }
    g.lives = DIG_LIVES;
    g.nhist = 0;
    dig_load(g.s, g.s.level);
    g.event = DE_OVER;
    return false;
}

}  // namespace

bool dig_open(const DigState& s) {
    return s.has_boss ? s.stage && s.got >= s.need : s.won_by || s.got >= s.need;
}

bool dig_load(DigState& s, u32 level) {
    std::memset(&s, 0, sizeof s);
    if (level >= DIG_LEVELS) return false;
    const Level& l = k_level[level];
    s.level = (u8)level;
    s.need = l.need;
    s.all = l.all;
    s.seed = 7u + level;
    u32 n = 0;
    for (u32 y = 0; y < DIG_H; y++) {
        for (u32 x = 0; x < DIG_W; x++) {
            char c = l.row[y][x];
            s.cell[y][x] = c == '#' ? D_WALL : c == '.' ? D_MEMORY : c == 'O' ? D_BLOCK : c == '*' ? D_BYTE : c == 'X' ? D_EXIT : c == '~' ? D_LEAK : c == '=' ? D_SWAP : D_EMPTY;
            if (c == 'K') put(s.kat, x, y);
            if (c == 'g' && n < DIG_GUARDS) put(s.guard[n++], x, y);
            if (c == 'B') { put(s.boss, x, y); s.home_x = (u8)x; s.home_y = (u8)y; s.has_boss = 1; s.rest = HOME_REST; }
        }
    }
    return true;
}

void dig_step(DigState& s, u8 dir, bool fire) {
    if (s.end) return;
    s.tick++;
    s.noise = 0;
    bool was = dig_open(s);
    kathy(s, dir, fire);
    if (s.tick % DIG_STEP == 0) blocks(s);
    for (DigMover& g : s.guard) guard(s, g);
    leak(s);
    boss(s);
    if (!was && dig_open(s)) noise(s, DN_OPEN);
    if (s.end) return;
    for (const DigMover& g : s.guard) if (g.on && touch(g, s.kat)) s.end = DIG_CAUGHT;
    if (s.has_boss && !s.out && touch(s.boss, s.kat)) s.end = DIG_CAUGHT;
    if (s.end) noise(s, DN_CAUGHT);
    if (s.has_boss && !s.stage && !s.end && s.tick % DIG_STEP == 0) {
        s.shut = shut_in(s) ? s.shut + DIG_STEP : 0;
        if (s.shut >= SHUT_TICKS) break_out(s);
    }
}

void dig_init(DigGame& g, u32 level) {
    std::memset(&g, 0, sizeof g);
    g.lives = DIG_LIVES;
    if (!dig_load(g.s, level)) dig_load(g.s, 0);
}

void dig_boss(DigGame& g, u32 lives, bool count) {
    dig_init(g, DIG_LEVELS - 1);
    g.lives = lives && lives < DIG_LIVES ? lives : DIG_LIVES;
    g.alone = 1;
    g.chapter = count ? 1 : 0;
}

void dig_tick(DigGame& g, u8 dir, bool fire, bool back, bool again) {
    g.event = DE_NONE;
    g.s.noise = 0;
    if (g.done || g.over) return;
    g.ticks++;
    DigState& s = g.s;
    if (s.end) {
        if (s.kat.left) s.kat.left--;
        if (++g.wait < (s.end == DIG_OUT ? NEXT : PAUSE)) return;
        g.wait = 0;
        if (s.end != DIG_OUT) { if (life(g)) back_in_time(g); return; }
        g.nhist = 0;
        if (s.level + 1u >= DIG_LEVELS) { g.done = 1; g.event = DE_DONE; noise(s, DN_WON); return; }
        dig_load(s, s.level + 1u);
        g.event = DE_LEVEL;
        return;
    }
    if (back || again) {
        // The last life: only the level over again, with nine; in a chapter only when she is stuck, so that no slip ends it.
        if (!s.tick || (g.lives < 2 && (g.chapter ? !stuck(s) : !again))) return;
        if (!life(g)) return;
        if (again) { g.nhist = 0; dig_load(s, s.level); g.event = DE_AGAIN; }
        else back_in_time(g);
        return;
    }
    if (s.tick % DIG_HIST_EVERY == 0) {
        if (g.nhist == DIG_HIST) { std::memmove(g.hist, g.hist + 1, sizeof(DigState) * (DIG_HIST - 1)); g.nhist--; }
        g.hist[g.nhist++] = s;
    }
    u32 hits = s.hits;
    u8 stage = s.stage;
    dig_step(s, dir, fire);
    if (s.stage != stage && !(s.noise & (1u << DN_HIT))) g.event = DE_SHUT;
    else if (s.hits != hits) g.event = DE_HIT;
    if (s.all && s.got >= s.all && !(g.paid & (1u << s.level))) {
        g.paid = (u8)(g.paid | (1u << s.level));
        if (g.lives < DIG_LIVES) g.lives++;
        g.event = DE_ALL;
        noise(s, DN_LIFE);
    }
}

// ---- the picture: Kickstart 1.3's four colours (16..19) and the System's own (24..31) -----------------

namespace {
constexpr u8 BLUE = 16, WHITE = 17, DARK = 18, ORANGE = 19, RED = 24, CYAN = 26, YELLOW = 28, GREEN = 29;
constexpr i32 TOP = 18;

u8 ink(char c, u8 own) { return c == 'k' ? DARK : c == 'w' ? WHITE : c == 'm' ? BLUE : c == 'a' ? ORANGE : c == 'b' ? DARK : c == 'r' ? RED : own; }

struct Pen {
    UiQuad* out;
    u32 cap, n, nrect;
    bool fits;
    UiFrame* f;
};
void flush(Pen& p) {
    if (p.n + p.f->nquad > p.cap) p.fits = false;
    else { std::memcpy(p.out + p.n, p.f->quads, p.f->nquad * sizeof(UiQuad)); p.n += p.f->nquad; }
    p.f->nrect = p.f->nquad = 0;
}
void rect(Pen& p, i32 x0, i32 y0, i32 x1, i32 y1, u8 pal) {
    frame_rect(p.f, (float)x0, (float)y0, (float)x1, (float)y1, pal);
    if (p.f->nquad == UI_QUAD_MAX) flush(p);
}
void text(Pen& p, float x, float y, const char* t, u8 pal) { page_text(p.f, x, y, t, pal); flush(p); }
void mid(Pen& p, float y, const char* t, u8 pal) { text(p, 160.0f - (float)std::strlen(t) * (float)FONT_GLYPH_W / 2.0f, y, t, pal); }

void sprite(Pen& p, i32 x, i32 y, const char* const* rows, u8 own, bool flip) {
    for (i32 r = 0; r < 12; r++) {
        i32 c = 0;
        while (c < 12) {
            char ch = rows[r][flip ? 11 - c : c];
            i32 c0 = c;
            while (c < 12 && rows[r][flip ? 11 - c : c] == ch) c++;
            if (ch != '.') rect(p, x + (c0 * 16 + 6) / 12, y + (r * 16 + 6) / 12, x + (c * 16 + 6) / 12, y + ((r + 1) * 16 + 6) / 12, ink(ch, own));
        }
    }
}

void number(char* t, u32 v) {                    // two digits, no zero in front
    t[0] = v > 9u ? (char)('0' + v / 10u % 10u) : (char)('0' + v);
    t[1] = v > 9u ? (char)('0' + v % 10u) : (char)0;
    t[2] = 0;
}

void block(Pen& p, i32 x, i32 y) {
    rect(p, x + 3, y, x + 13, y + 16, ORANGE);
    rect(p, x + 1, y + 2, x + 15, y + 14, ORANGE);
    rect(p, x, y + 4, x + 16, y + 12, ORANGE);
    rect(p, x + 3, y + 2, x + 8, y + 4, WHITE);
    rect(p, x + 2, y + 4, x + 4, y + 8, WHITE);
    rect(p, x + 5, y + 12, x + 13, y + 14, DARK);
    rect(p, x + 12, y + 7, x + 14, y + 12, DARK);
}
}  // namespace

u32 dig_frame(const DigGame& g, UiQuad* out, u32 cap, u32* nrect) {
    static UiFrame f = {};                       // off the AROS stack
    const DigState& s = g.s;
    f.nrect = f.nquad = 0;
    Pen p = { out, cap, 0, 0, true, &f };
    rect(p, 0, 0, (i32)UI_W, (i32)UI_H, DARK);
    bool open = dig_open(s);
    for (u32 y = 0; y < DIG_H; y++) {
        for (u32 x = 0; x < DIG_W; x++) {
            i32 px = (i32)(x * DIG_CELL), py = TOP + (i32)(y * DIG_CELL);
            u8 c = s.cell[y][x];
            if (c == D_MEMORY || c == D_WALL) {
                u32 x1 = x;
                while (x1 < DIG_W && s.cell[y][x1] == c) x1++;
                rect(p, px, py, (i32)(x1 * DIG_CELL), py + 16, c == D_WALL ? WHITE : BLUE);
                for (; x < x1; x++) {
                    px = (i32)(x * DIG_CELL);
                    if (c == D_WALL) {
                        rect(p, px, py + 7, px + 16, py + 8, BLUE);
                        rect(p, px, py + 15, px + 16, py + 16, BLUE);
                        rect(p, px + 7, py, px + 8, py + 7, BLUE);
                        rect(p, px + 15, py + 8, px + 16, py + 15, BLUE);
                    } else {                     // bits, a little different in every cell
                        i32 k = (i32)((x * 7u + y * 5u) % 4u);
                        rect(p, px + 2 + k, py + 3, px + 4 + k, py + 5, DARK);
                        rect(p, px + 10 - k, py + 7, px + 12 - k, py + 9, DARK);
                        rect(p, px + 5 + k * 2, py + 12, px + 7 + k * 2, py + 14, DARK);
                    }
                }
                x--;
            } else if (c == D_LEAK) {
                i32 k = (i32)((g.ticks / 8u + x * 3u + y * 5u) % 4u);
                rect(p, px, py, px + 16, py + 16, GREEN);
                rect(p, px + 2 + k, py + 3, px + 6 + k, py + 7, DARK);
                rect(p, px + 9 - k, py + 10, px + 12 - k, py + 13, DARK);
                rect(p, px + 11, py + 2 + k, px + 13, py + 4 + k, WHITE);
            } else if (c == D_SWAP) {
                i32 k = (i32)(g.ticks / 4u % 8u);
                rect(p, px, py, px + 16, py + 16, YELLOW);
                rect(p, px, py + 2, px + 16, py + 14, DARK);
                rect(p, px + 7, py + 3 + k, px + 9, py + 6 + k, CYAN);
                rect(p, px + 2, py + 3 + (k + 4) % 8, px + 4, py + 6 + (k + 4) % 8, CYAN);
                rect(p, px + 12, py + 3 + (k + 4) % 8, px + 14, py + 6 + (k + 4) % 8, CYAN);
            } else if (c == D_BYTE) {
                bool lit = (g.ticks / 10u + x + y) % 4u == 0;
                rect(p, px + 6, py + 2, px + 10, py + 14, CYAN);
                rect(p, px + 4, py + 4, px + 12, py + 12, CYAN);
                rect(p, px + 2, py + 6, px + 14, py + 10, CYAN);
                rect(p, px + 5, py + 5, px + 8, py + 8, lit ? YELLOW : WHITE);
            } else if (c == D_EXIT) {
                rect(p, px, py, px + 16, py + 16, open && g.ticks / 12u % 2u ? GREEN : WHITE);
                rect(p, px + 2, py + 2, px + 14, py + 16, open ? DARK : BLUE);
                if (open) { rect(p, px + 4, py + 8, px + 12, py + 10, GREEN); rect(p, px + 8, py + 5, px + 10, py + 13, GREEN); }
                else { rect(p, px + 5, py + 7, px + 11, py + 12, WHITE); rect(p, px + 7, py + 4, px + 9, py + 7, WHITE); }
            }
        }
    }
    u32 beat = s.tick % DIG_STEP;
    for (u32 y = 0; y < DIG_H; y++) for (u32 x = 0; x < DIG_W; x++) {
        if (s.cell[y][x] != D_BLOCK) continue;
        i32 back = s.from[y][x] ? (i32)((DIG_STEP - beat) * DIG_CELL / DIG_STEP) : 0;
        i32 px = (i32)(x * DIG_CELL) - dx_of(s.from[y][x]) * back, py = TOP + (i32)(y * DIG_CELL) - dy_of(s.from[y][x]) * back;
        if (s.fall[y][x] == 1) px += (s.tick / 2u) & 1u ? 1 : -1;        // loose
        block(p, px, py);
    }
    i32 x = 0, y = 0;
    for (const DigMover& m : s.guard) if (m.on) { at(m, &x, &y); sprite(p, x, TOP + y + 2, k_nybble, WHITE, m.face == DIR_W); }
    if (s.boss.on) {
        at(s.boss, &x, &y);
        sprite(p, x, TOP + y, k_boss, RED, false);
        if (s.out) for (i32 k = 0; k < 3; k++) {                         // dazed: stars over its head
            i32 sx = x + (i32)((g.ticks / 3u + (u32)k * 6u) % 16u);
            rect(p, sx, TOP + y - 3, sx + 2, TOP + y - 1, YELLOW);
        }
    }
    at(s.kat, &x, &y);
    bool lost = s.end == DIG_CAUGHT || s.end == DIG_CRUSHED;
    if (!lost || g.wait / 4u % 2u) sprite(p, x, TOP + y, k_kitty, ORANGE, s.kat.face == DIR_W);
    if (g.done) rect(p, 24, 84, 296, g.prize ? 172 : 140, BLUE);
    if (g.done && g.prize) {                     // the floppy
        rect(p, 40, 122, 64, 146, ORANGE);
        rect(p, 46, 122, 58, 131, WHITE);
        rect(p, 53, 124, 56, 129, DARK);
        rect(p, 44, 135, 60, 146, WHITE);
    }
    flush(p);
    p.nrect = p.n;                               // rects first, then text
    if (!p.fits) { *nrect = 0; return 0; }
    const Level& l = k_level[s.level];
    char n[32], v[4];
    text(p, 4, 5, l.name, ORANGE);
    std::memcpy(n, "lives ", 7);
    number(v, g.lives);
    std::memcpy(n + 6, v, 3);
    text(p, 256, 5, n, WHITE);
    n[0] = 0;
    bool fight = !s.all, clean = s.all && s.got >= s.all;
    if (fight) {
        std::strcat(n, "hits ");
        number(v, s.hits);
        std::strcat(n, v);
        std::strcat(n, s.stage ? "/6 " : "/3");
    }
    if (s.need) {
        std::strcat(n, "bytes ");
        number(v, s.got);
        std::strcat(n, v);
        std::strcat(n, "/");
        number(v, open && !fight ? s.all : s.need);     // enough: now all of them, for a life
        std::strcat(n, v);
    }
    text(p, fight ? 104 : 158, 5, n, clean ? YELLOW : open ? GREEN : CYAN);
    if (g.done) {
        mid(p, 94, g.alone ? "You beat Level Seven!" : "All seven levels done!", ORANGE);
        mid(p, 110, s.won_by == 2 ? "You got away with its bytes." : "Level Seven is gone.", WHITE);
        if (g.prize) {
            text(p, 76, 124, "It leaves a floppy!", ORANGE);
            text(p, 76, 138, "Take it to Frederick.", WHITE);
        }
        mid(p, g.prize ? 158.0f : 126.0f, g.alone ? "fire: go on" : "fire: to the village", WHITE);
    }
    const char* line = l.tip;
    if (g.over) line = "Out of lives. fire: start again";
    else    if (s.end == DIG_CRUSHED) line = "Crushed! Back in time...";
    else if (s.end == DIG_CAUGHT) line = "Caught! Back in time...";
    else if (s.end == DIG_OUT) line = "Out!";
    else if (clean) line = "Every byte! A life for that";
    else if (open) line = s.all ? "The way out is open. All bytes: a life" : "The way out is open";
    else if (s.stage) line = s.tick / 100u % 2u ? "It digs now! Hit it three times more," : "or take its eight bytes and get out";
    else if (s.out) line = "It is dazed! Then it goes home";
    mid(p, 231, line, s.end || g.over ? ORANGE : open ? GREEN : WHITE);
    mid(p, 243, g.ticks / 200u % 2u ? "R: the level again   Esc: menu" : "fire+arrow: dig   Backspace: go back", CYAN);
    *nrect = p.nrect;
    return p.fits ? p.n : 0u;
}
