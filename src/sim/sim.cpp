#include <cstring>
#include "platform.h"
#include "sim_types.h"

// sim/ — the entire game logic at a fixed 50 Hz (§4.3). Integer and Q16.16
// only; the only AROS-vs-Linux difference is the compiler flags, pinned by §9.
// Greybox M1 rule set; the human gate (three unassisted players) tunes the
// constants. No RNG draw occurs in 1.0 (§5.1): patrol phases are authored.

// ---------------------------------------------------------------------------
// grid helpers
// ---------------------------------------------------------------------------
static bool in_bounds(u32 x, u32 y) { return x < GRID_W && y < GRID_H; }

bool sim_wall_at(const World& w, u32 x, u32 y) {
    if (!in_bounds(x, y)) return true;
    u32 idx = y * GRID_W + x;
    return (w.grid[idx >> 3] & (1u << (idx & 7))) != 0;
}

void sim_wall_set(World& w, u32 x, u32 y, bool on) {
    if (!in_bounds(x, y)) return;
    u32 idx = y * GRID_W + x;
    if (on) w.grid[idx >> 3] = (u8)(w.grid[idx >> 3] | (1u << (idx & 7)));
    else w.grid[idx >> 3] = (u8)(w.grid[idx >> 3] & ~(1u << (idx & 7)));
}

static u32 ent_cell(i32 fixed_pos) {
    if (fixed_pos < 0) return 0;
    return (u32)((u64)fixed_pos >> 16);
}

static bool ent_at(const Entity& e, u32 cx, u32 cy) {
    return e.kind != E_NONE && ent_cell(e.x) == cx && ent_cell(e.y) == cy;
}

// Opposing directions cancel (N+S -> neither), normalized before any step.
static u32 dir_normalize(u32 dir) {
    if ((dir & DIR_N) && (dir & DIR_S)) dir &= (u32)~(DIR_N | DIR_S);
    if ((dir & DIR_E) && (dir & DIR_W)) dir &= (u32)~(DIR_E | DIR_W);
    return dir & DIR_MASK;
}

static void dir_delta(u32 dir, i32* dx, i32* dy) {
    *dx = 0; *dy = 0;
    if (dir & DIR_N) *dy = -1;
    if (dir & DIR_S) *dy = 1;
    if (dir & DIR_E) *dx = 1;
    if (dir & DIR_W) *dx = -1;
}

static bool cell_blocked(const World& w, u32 cx, u32 cy, bool jumping) {
    if (sim_wall_at(w, cx, cy)) return true;
    for (u32 i = 0; i < MAX_ENTITIES; i++) {
        const Entity& e = w.ent[i];
        if (e.kind == E_NONE) continue;
        if (e.kind == E_BOSS) continue;                // D339: she can step onto it, dazed or not
        if (e.kind == E_PATROL && (w.head.flags & WF_POUNCE) && (jumping || e.dir)) continue;   // and onto him in a jump, or over him
        if (e.kind == E_BLOCK && jumping) continue;   // one airborne hop over an obstacle
        if (ent_at(e, cx, cy)) return true;
    }
    return false;
}

// A gate occupies its cell; a closed gate is a wall for the player until the
// verb that opens it has been committed (§5.2 rows: mutex/sema/requester).
// A gate occupies its cell; an empty slot has pos 0 (cell 0,0 is always a
// border wall, so no gate can legitimately sit there).
u32 gate_at(const World& w, u32 cx, u32 cy) {
    u32 packed = cx | (cy << 16);
    for (u32 i = 0; i < MAX_GATES; i++) {
        if (w.gate[i].pos != 0 && w.gate[i].pos == packed) return i;
    }
    return MAX_GATES;
}

static u32 requester_at(const World& w, u32 cx, u32 cy) {
    for (u32 i = 0; i < MAX_REQUESTERS; i++) {
        if (w.req[i].id != 0 && w.req[i].x == cx && w.req[i].y == cy) return i;
    }
    return MAX_REQUESTERS;
}

// The live clones standing on gate gi.
u32 gate_clones(const World& w, u32 gi) {
    u32 n = 0;
    for (u32 c = 0; c < MAX_CLONES; c++) {
        if (w.clone[c].active && (w.clone[c].cur_x | (w.clone[c].cur_y << 16)) == w.gate[gi].pos) n++;
    }
    return n;
}

bool gate_open(const World& w, u32 gi) {
    const GateRec& g = w.gate[gi];
    if (g.kind == G_SEMA) return g.count > 0;
    if (g.kind == G_MUTEX) return g.holders > 0;
    if (g.kind == G_FORKJOIN) {
        // Death clears `active`, so the dead check must come first; and a join
        // with no clone at all is closed (otherwise the gate is free).
        // D281: a gate that asks for a set number of clones is open while that many
        // live ones stand on it, whatever the others do.
        if (g.count > 0) return gate_clones(w, gi) >= g.count;
        u32 arrived = 0;
        for (u32 c = 0; c < MAX_CLONES; c++) {
            if (w.clone[c].state == 3) return false;               // died away: retry required
            if (!w.clone[c].active) continue;
            u32 packed = w.clone[c].cur_x | (w.clone[c].cur_y << 16);
            if (packed != g.pos) return false;                     // still walking
            arrived++;
        }
        return arrived > 0;
    }
    return false;
}

// ---------------------------------------------------------------------------
// D293, the counting semaphore (GDD v3 5.1: "Up to N threads pass, and the N+1th waits until
// one leaves"). A thread that steps onto the gate takes a place, and gives it back when it
// steps onto the gate's exit pad. A thread has at most one place at a gate, and passes freely
// while it has it. With no place free the gate is a wall for Kitty, and a clone waits before
// it: its line stays, its cursor does not advance. A place stays taken when its thread ends or
// dies, as a held lock does. `who` is 0 for Kitty, 1 + c for clone c. A World without an exit
// pad gains no byte.
// ---------------------------------------------------------------------------
bool sema_counts(const World& w, u32 g) {
    return g < MAX_GATES && w.gate[g].kind == G_SEMA && w.pad[2 + g].kind == K_LEAVE;
}

u32 sema_places(const World& w, u32 g) {
    if (!sema_counts(w, g)) return 0;
    u32 n = w.gate[g].count;
    for (u32 held = w.pad[2 + g].state; held; held &= held - 1) n++;
    return n;
}

static bool sema_shut(const World& w, u32 g, u32 who) {
    return w.gate[g].count == 0 && !(w.pad[2 + g].state & (1u << who));
}

// The thread has just stepped onto cell (cx, cy).
static void sema_step(World& w, u32 who, u32 cx, u32 cy) {
    u32 bit = 1u << who;
    for (u32 g = 0; g < MAX_GATES; g++) {
        if (!sema_counts(w, g)) continue;
        PadRec& p = w.pad[2 + g];
        if (w.gate[g].pos == (cx | (cy << 16)) && !(p.state & bit) && w.gate[g].count > 0) {
            w.gate[g].count--;
            p.state |= bit;
        } else if (p.x == cx && p.y == cy && (p.state & bit)) {
            w.gate[g].count++;
            p.state &= ~bit;
        }
    }
}

// The clone's next line walks into a gate with no free place.
bool sema_waits(const World& w, u32 who, u32 cx, u32 cy, u32 dir) {
    i32 dx, dy;
    dir_delta(dir_normalize(dir), &dx, &dy);
    if (dx == 0 && dy == 0) return false;
    u32 g = gate_at(w, (u32)((i32)cx + dx), (u32)((i32)cy + dy));
    return sema_counts(w, g) && sema_shut(w, g, who);
}

// One 1/8-cell of movement per held tick; the cell change lands when the
// phase completes (TICKS_PER_CELL = 8 -> 6.25 cells/s, §5.1).
//
// D130 (the owner's 2026-12-15 rule): a closed gate still blocks every actor,
// except that a CLONE moving onto a G_FORKJOIN cell is not blocked. The
// forkjoin barrier is where the threads meet — the GDD's JOIN row, "Join Gates
// open only when every live thread has arrived" — so the clone that must arrive
// there is not turned away by the gate it arrives at; the player stays blocked
// until the gate opens. No other gate kind, no other actor, no other rule.
// who: 0 Kitty, 1 + c clone c.
static void move_actor(World& w, u32* cx, u32* cy, u32* phase, const InputLine& in,
                       bool jumping, u32 who) {
    u32 dir = dir_normalize(in.dir);
    if (dir == 0) { *phase = 0; return; }
    u32 held = requester_at(w, *cx, *cy);
    if (held < MAX_REQUESTERS && (w.req[held].state & REQ_OPEN) &&
        !(w.req[held].state & REQ_RESOLVED)) {
        *phase = 0; return;                       // dialog open: hold at the requester
    }
    i32 dx, dy;
    dir_delta(dir, &dx, &dy);
    i32 nx = (i32)*cx + dx;
    i32 ny = (i32)*cy + dy;
    if (nx < 0 || ny < 0) return;
    if (cell_blocked(w, (u32)nx, (u32)ny, jumping)) { *phase = 0; return; }
    u32 gi = gate_at(w, (u32)nx, (u32)ny);
    bool shut = sema_counts(w, gi) ? sema_shut(w, gi, who) : gi < MAX_GATES && !gate_open(w, gi);
    if (shut && !(who && w.gate[gi].kind == G_FORKJOIN)) {
        *phase = 0; return;
    }
    *phase += 1;
    if (*phase >= TICKS_PER_CELL) {
        *cx = (u32)nx;
        *cy = (u32)ny;
        *phase = 0;
        sema_step(w, who, *cx, *cy);
    }
}

// ---------------------------------------------------------------------------
// tick (§5.1 order). Step 0 (events) is applied by the session at the tick
// boundary through verb_commit, in (kind, a) order by input/ derivation.
// ---------------------------------------------------------------------------

// Step 4: entities in fixed ID order. Patrols ping-pong A->B with authored
// phase/period and dwell ticks at each extreme (a dwell of period/8), so a
// timing crossing always has a window. Positions stay Q16.16; while the world
// is frozen the patrol clock accumulates in e.held, so a resumed sweep
// continues from where it stopped instead of snapping back.
// The ticks of a patrol's dwell at an end and of one leg.
static void patrol_legs(const Entity& e, u32* dwell, u32* sweep) {
    u32 d = e.period / 8;
    if (d * 2u + 2u >= e.period) d = e.period / 8 ? e.period / 8 : 1;
    *dwell = d;
    *sweep = (e.period - 2 * d) / 2;
}

static u32 patrol_clock(const World& w, const Entity& e) {
    i64 tt = ((i64)w.head.tick + (i64)e.phase - (i64)e.held) % (i64)e.period;
    return (u32)(tt < 0 ? tt + (i64)e.period : tt);
}

// D333: a wall has come down on cell (x, y). A patrol whose way it crosses keeps the side it is on:
// its way ends at the wall, and it walks on from where it is, at the pace it had. One
// that stands under the wall steps back the way it came; with one cell left it stands still.
static void patrol_cut(World& w, u32 x, u32 y) {
    for (u32 i = 0; i < MAX_ENTITIES; i++) {
        Entity& e = w.ent[i];
        if (e.kind != E_PATROL || e.period <= 1) continue;
        bool flat = e.ay == e.by;
        if (flat == (e.ax == e.bx) || (flat ? e.ay >> 16 != (i32)y : e.ax >> 16 != (i32)x)) continue;
        i32 a = flat ? e.ax : e.ay, b = flat ? e.bx : e.by, at = flat ? e.x : e.y, one = b > a ? 65536 : -65536;
        i32 len = (b - a) / one, k = ((i32)(flat ? x : y) * 65536 - a) / one;     // in cells from A
        if (k < 0 || k > len) continue;
        u32 dwell, sweep, t = patrol_clock(w, e);
        patrol_legs(e, &dwell, &sweep);
        bool out = t < e.period / 2 + dwell;                                      // from A to B, or waiting
        i32 gone = b > a ? at - a : a - at, wall = k * 65536;                     // from A, Q16.16
        bool near = k > 0 && (gone < wall || (gone == wall && out) || k == len);
        if (near) { b = a + (k - 1) * one; len = k - 1; }
        else { a += (k + 1) * one; len -= k + 1; gone -= wall + 65536; }
        if (gone < 0) gone = 0;
        if (gone > len * 65536) gone = len * 65536;
        u32 pace = e.period / (u32)(((flat ? e.bx - e.ax : e.by - e.ay) / one));  // ticks for a cell, there and back
        (flat ? e.ax : e.ay) = a;
        (flat ? e.bx : e.by) = b;
        (flat ? e.x : e.y) = a + (one > 0 ? gone : -gone);
        e.period = pace * (u32)len;
        if (e.period <= 1) continue;
        u32 was = dwell;
        patrol_legs(e, &dwell, &sweep);
        i64 whole = (i64)len * 65536;               // rounded so that the next tick is one step at most
        u32 num = (u32)(((i64)gone * (i64)sweep + (out ? 0 : whole - 1)) / whole);
        u32 now = t < was && near ? (t < dwell ? t : dwell) : out ? dwell + num : e.period - num;
        i64 ph = ((i64)now - (i64)w.head.tick + (i64)e.held) % (i64)e.period;
        e.phase = (u32)(ph < 0 ? ph + (i64)e.period : ph);
    }
}

// D335: the boss. Its way to Kitty is the shortest one; walls, blocks and doors that nobody has
// answered are in its way, but not the door she stands in. Forbid does not stop it: it is an interrupt.
const Entity* sim_boss(const World& w) {
    for (u32 i = 0; i < MAX_ENTITIES; i++) if (w.ent[i].kind == E_BOSS) return &w.ent[i];
    return 0;
}

static bool boss_barred(const World& w, u32 x, u32 y) {
    if (sim_wall_at(w, x, y)) return true;
    for (u32 i = 0; i < MAX_ENTITIES; i++) if (w.ent[i].kind == E_BLOCK && ent_at(w.ent[i], x, y)) return true;
    u32 q = requester_at(w, x, y), g = gate_at(w, x, y);
    return (q < MAX_REQUESTERS && !(w.req[q].state & REQ_RESOLVED)) || (g < MAX_GATES && !gate_open(w, g));
}

static void boss_home(Entity& e);
static void boss_step(World& w, Entity& e) {
    if (e.dir) { if (!--e.dir) boss_home(e); return; }     // D339: dazed, then home
    if (e.phase) {
        // The first rest lasts until she has left the start.
        if (e.state || w.player.cell_x != w.pad[1].x || w.player.cell_y != w.pad[1].y) e.phase--;
        return;
    }
    if (e.timer == 0) {
        // The cells from her outwards, until its own is reached: the one before it is the next step.
        static u8 seen[GRID_BYTES] = {};
        static u16 todo[GRID_W * GRID_H] = {};
        std::memset(seen, 0, sizeof seen);
        u32 n = 0, own = (u32)(e.ay >> 16) * GRID_W + (u32)(e.ax >> 16);
        u32 her = w.player.cell_y * GRID_W + w.player.cell_x, next = own;
        auto put = [&](u32 c) { seen[c >> 3] = (u8)(seen[c >> 3] | (1u << (c & 7u))); todo[n++] = (u16)c; };
        put(her);
        for (u32 i = 0; i < n && next == own; i++) {
            u32 at = todo[i], x = at % GRID_W, y = at / GRID_W;
            const u32 nx[4] = { x, x + 1, x, x - 1 }, ny[4] = { y - 1, y, y + 1, y };
            for (u32 d = 0; d < 4; d++) {
                if (!in_bounds(nx[d], ny[d])) continue;
                u32 c = ny[d] * GRID_W + nx[d];
                if (c == own) { next = at; break; }
                if ((seen[c >> 3] >> (c & 7u) & 1u) || boss_barred(w, nx[d], ny[d])) continue;
                put(c);
            }
        }
        if (next == own) return;                    // no way to her: it waits
        e.bx = (i32)(next % GRID_W) << 16;
        e.by = (i32)(next / GRID_W) << 16;
    }
    e.timer++;
    e.x = e.ax + (e.bx - e.ax) / (i32)e.period * (i32)e.timer;
    e.y = e.ay + (e.by - e.ay) / (i32)e.period * (i32)e.timer;
    if (e.timer < e.period) return;
    e.timer = 0;
    e.x = e.ax = e.bx;
    e.y = e.ay = e.by;
}

// D337: no way is left from the boss to the exit. A door still to be answered counts as open.
bool sim_boss_shut(const World& w) {
    const Entity* b = sim_boss(w);
    if (!b || w.pad[0].kind != K_GOAL) return false;
    static u8 seen[GRID_BYTES] = {};
    static u16 todo[GRID_W * GRID_H] = {};
    std::memset(seen, 0, sizeof seen);
    u32 n = 0, exit = w.pad[0].y * GRID_W + w.pad[0].x;
    auto put = [&](u32 c) { seen[c >> 3] = (u8)(seen[c >> 3] | (1u << (c & 7u))); todo[n++] = (u16)c; };
    put(b->dir ? (b->node >> 16) * GRID_W + (b->node & 0xFFFFu) : (u32)(b->by >> 16) * GRID_W + (u32)(b->bx >> 16));
    for (u32 i = 0; i < n; i++) {
        u32 at = todo[i], x = at % GRID_W, y = at / GRID_W;
        if (at == exit) return false;
        const u32 nx[4] = { x, x + 1, x, x - 1 }, ny[4] = { y - 1, y, y + 1, y };
        for (u32 d = 0; d < 4; d++) {
            if (!in_bounds(nx[d], ny[d])) continue;
            u32 c = ny[d] * GRID_W + nx[d];
            if ((seen[c >> 3] >> (c & 7u) & 1u) || sim_wall_at(w, nx[d], ny[d])) continue;
            put(c);
        }
    }
    return true;
}

static bool boss_near(const Entity& e, u32 cx, u32 cy, i32 reach) {
    i32 dx = e.x - ((i32)cx << 16), dy = e.y - ((i32)cy << 16);
    return e.kind == E_BOSS && !e.phase && !e.dir && dx < reach && dx > -reach && dy < reach && dy > -reach;
}

static void boss_home(Entity& e) {
    e.timer = 0;
    e.x = e.ax = e.bx = (i32)(e.node & 0xFFFFu) << 16;
    e.y = e.ay = e.by = (i32)(e.node >> 16) << 16;
    e.phase = BOSS_REST;
    e.dir = 0;
}

void sim_boss_home(World& w) {
    for (u32 i = 0; i < MAX_ENTITIES; i++) if (w.ent[i].kind == E_BOSS) {
        boss_home(w.ent[i]);
        w.ent[i].phase = BOSS_LONG_REST;
    }
}

bool sim_boss_aim(const World& w, u32 i) {
    const RequesterRec& q = w.req[i];
    const Entity* b = sim_boss(w);
    return b && q.id && q.seal && !(q.state & REQ_RESOLVED) && w.player.cell_x == q.x && w.player.cell_y == q.y &&
           boss_near(*b, q.seal & 0xFFFFu, q.seal >> 16, 65536);
}

static void boss_hurt(Entity& e) {
    e.period -= e.period / 5u;
    if (++e.state >= BOSS_HITS) { e.kind = E_NONE; e.dir = 0; }
}

// D339: it lies dazed beside the wall on (x, y), on the side she can reach first.
static void boss_daze(World& w, Entity& e, u32 x, u32 y) {
    static u8 seen[GRID_BYTES] = {};
    static u16 todo[GRID_W * GRID_H] = {};
    std::memset(seen, 0, sizeof seen);
    u32 n = 0;
    auto put = [&](u32 c) { seen[c >> 3] = (u8)(seen[c >> 3] | (1u << (c & 7u))); todo[n++] = (u16)c; };
    put(w.player.cell_y * GRID_W + w.player.cell_x);
    boss_home(e);
    for (u32 i = 0; i < n; i++) {
        u32 cx = todo[i] % GRID_W, cy = todo[i] / GRID_W;
        const u32 nx[4] = { cx, cx + 1, cx, cx - 1 }, ny[4] = { cy - 1, cy, cy + 1, cy };
        for (u32 d = 0; d < 4; d++) {
            if (nx[d] == x && ny[d] == y) {
                e.x = e.ax = e.bx = (i32)cx << 16;
                e.y = e.ay = e.by = (i32)cy << 16;
                e.phase = 0;
                e.dir = OUT_TICKS;
                return;
            }
            if (!in_bounds(nx[d], ny[d])) continue;
            u32 c = ny[d] * GRID_W + nx[d];
            if (!(seen[c >> 3] >> (c & 7u) & 1u) && !sim_wall_at(w, nx[d], ny[d])) put(c);
        }
    }
}

// D339: she jumps onto the guard, and he is out; onto the dazed boss, and that is a hit.
static void pounce(World& w) {
    u32 cx = w.player.cell_x, cy = w.player.cell_y;
    for (u32 i = 0; i < MAX_ENTITIES; i++) {
        Entity& e = w.ent[i];
        if (e.kind == E_PATROL && !e.dir && ent_at(e, cx, cy)) e.dir = OUT_TICKS;
        if (e.kind == E_BOSS && e.dir && ent_at(e, cx, cy)) { boss_home(e); boss_hurt(e); }
    }
}

// A wall has come down on (x, y). When any of it is there it is hit: dazed, and faster afterwards.
static void boss_hit(World& w, u32 x, u32 y) {
    for (u32 i = 0; i < MAX_ENTITIES; i++) {
        Entity& e = w.ent[i];
        if (!boss_near(e, x, y, 65536)) continue;
        boss_daze(w, e, x, y);
        boss_hurt(e);
    }
}

static void entity_step(World& w) {
    for (u32 i = 0; i < MAX_ENTITIES; i++) {
        Entity& e = w.ent[i];
        if (e.kind == E_NONE) continue;
        if (e.kind == E_BOSS) boss_step(w, e);
        if (e.kind != E_PATROL || e.period <= 1) continue;
        if (e.dir) { e.dir--; e.held++; continue; }                // D339
        if (w.tasks.frozen) { e.held++; continue; }
        u32 t = patrol_clock(w, e), half = e.period / 2, dwell, sweep;
        patrol_legs(e, &dwell, &sweep);
        u32 num;
        if (t < dwell) num = 0;                     // dwelling at A
        else if (t < dwell + sweep) num = t - dwell;
        else if (t < half + dwell) num = sweep;     // dwelling at B
        else num = e.period - t;                    // running back to A
        if (num > sweep) num = sweep;               // odd period: never past B
        int64_t dx = (int64_t)e.bx - (int64_t)e.ax;
        int64_t dy = (int64_t)e.by - (int64_t)e.ay;
        i64 den = (i64)(sweep > 0 ? sweep : 1);
        e.x = (i32)((int64_t)e.ax + (dx * (int64_t)num) / den);
        e.y = (i32)((int64_t)e.ay + (dy * (int64_t)num) / den);
    }
}

// Step 3: clones replay the fed input line against the current world
// (divergence by design, §5.2 window-depth row). Frozen clones consume no
// tick: the pending line stays and the cursor does not advance.
// M3u (D222): a clone waiting on a held pedestal (flags bits 8..15) is
// skipped like a frozen one — its line stays, its cursor does not advance —
// and the lock step re-checks the wait. The press bookkeeping (bit 1 = the
// line just consumed pressed fire, bit 0 = that line's fire bit) is written
// only in a WF_LOCKS World, so no other World gains a byte.
static void clone_step(World& w) {
    for (u32 i = 0; i < MAX_CLONES; i++) {
        CloneRec& c = w.clone[i];
        if (!c.active) continue;
        if (c.cursor >= c.length) { c.state = 2; continue; }   // finished: zombie idles
        if (w.tasks.frozen) continue;                          // input clock frozen too
        if ((w.head.flags & WF_LOCKS) && ((c.flags >> 8) & 0xFFu)) continue;  // waiting: consume nothing
        InputLine in;
        in.dir = (u8)(c.pad1 & 0xFFu);
        in.fire = (u8)((c.pad1 >> 8) & 0xFFu);
        if (sema_waits(w, 1 + i, c.cur_x, c.cur_y, in.dir)) continue;   // D293: consume nothing
        c.pad1 = 0;
        c.cursor++;
        if (w.head.flags & WF_LOCKS) {
            u32 fire = in.fire & 1u;
            if (fire && !(c.flags & 1u)) c.flags |= 2u;        // a press: fire up from down
            c.flags = (c.flags & ~1u) | fire;                  // bit 0: the line's fire bit
        }
        u32 phase = c.pad0;
        move_actor(w, &c.cur_x, &c.cur_y, &phase, in, false, 1 + i);
        c.pad0 = phase;
        c.state = 1;
        for (u32 e = 0; e < MAX_ENTITIES; e++) {
            if (w.ent[e].kind == E_PATROL && ent_at(w.ent[e], c.cur_x, c.cur_y)) {
                c.active = 0;                                   // clone death: despawn
                c.state = 3;
                break;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// M3u (D222): the lock step — the Lock Pedestal rules in one fixed order,
// called from tick() between Step 4 (entities, after the patrol death check)
// and Step 5, only in a World whose room has pedestals (WF_LOCKS). In any
// other World tick() writes no byte at all.
//
// Order (D222 rule 3):
//   1. Kitty's fire press (hold[0] == 1 is the press tick) on the pedestal
//      she stands on: free -> she takes it; hers -> she returns it; a clone's
//      lock -> nothing (Kitty never waits).
//   2. Clones in slot order whose consumed line pressed fire (flags bit 1,
//      cleared here) on the pedestal they stand on: free -> they take it;
//      theirs -> they return it; anyone else's -> they wait (bits 8..15).
//   3. Waiters in slot order (the lowest slot wins a freed lock) take a
//      pedestal that has just become free and resume.
//   4. The linked doors (D222 rule 1): a mutex gate's holders mirror its
//      pedestal's state, so the door is solid exactly while its lock is held.
//
// A held lock stays held when its holder finishes its recording, dies or idles
// as a zombie (GDD §5.3: the room then needs Retry). Rewind and Retry restore
// the whole World, pedestals included; nothing else is needed for them.
// ---------------------------------------------------------------------------
static void lock_step(World& w) {
    // 1. Kitty: a press on the pedestal under her.
    if (w.player.fire && w.hold[0] == 1) {
        for (u32 g = 0; g < MAX_GATES; g++) {
            if (w.gate[g].kind != G_MUTEX) continue;
            PadRec& p = w.pad[2 + g];
            if (p.kind != K_PEDESTAL) continue;
            if (p.x != w.player.cell_x || p.y != w.player.cell_y) continue;
            if (p.state == 0) p.state = 1;          // free: Kitty takes it
            else if (p.state == 1) p.state = 0;     // hers: she returns it
            // held by a clone: nothing (Kitty never waits)
            break;
        }
    }
    // 2. Clones in slot order: the press their consumed fire line made.
    for (u32 c = 0; c < MAX_CLONES; c++) {
        CloneRec& cr = w.clone[c];
        if (!(cr.flags & 2u)) continue;
        cr.flags &= ~2u;                            // consumed and cleared here
        if (!cr.active) continue;                   // died this tick: it takes nothing new
        for (u32 g = 0; g < MAX_GATES; g++) {
            if (w.gate[g].kind != G_MUTEX) continue;
            PadRec& p = w.pad[2 + g];
            if (p.kind != K_PEDESTAL) continue;
            if (p.x != cr.cur_x || p.y != cr.cur_y) continue;
            if (p.state == 0) p.state = 2 + c;      // free: the clone takes it
            else if (p.state == 2 + c) p.state = 0; // its own: it returns it
            else cr.flags |= (g + 1) << 8;          // anyone else's: it waits
            break;
        }
    }
    // 3. Waiters in slot order: a freed pedestal goes to the lowest slot.
    for (u32 c = 0; c < MAX_CLONES; c++) {
        CloneRec& cr = w.clone[c];
        if (!cr.active) continue;
        u32 wg = (cr.flags >> 8) & 0xFFu;           // gate index + 1; 0 = not waiting
        if (wg == 0) continue;
        PadRec& p = w.pad[2 + (wg - 1)];
        if (p.kind == K_PEDESTAL && p.state == 0) {
            p.state = 2 + c;                        // the waiter takes the freed lock
            cr.flags &= ~0xFF00u;                   // and resumes consuming
        }
    }
    // 4. The linked doors: solid exactly while the pedestal is held.
    for (u32 g = 0; g < MAX_GATES; g++) {
        if (w.gate[g].kind != G_MUTEX) continue;
        const PadRec& p = w.pad[2 + g];
        if (p.kind != K_PEDESTAL) continue;
        w.gate[g].holders = (p.state != 0) ? 1u : 0u;
    }
}

void tick(World& w, const InputLine& in) {
    if (w.player.win || w.player.lose) return;    // a finished World is inert
    w.head.tick++;

    // Step 1: player verb resolution and movement.
    w.player.dir = dir_normalize(in.dir);
    w.player.fire = in.fire & FIRE_BIT;
    if (!w.player.fire) w.tasks.frozen = 0;    // FORBID is a hold: release unfreezes
    if (w.player.jump_timer > 0) w.player.jump_timer--;
    w.player.prev_cell_x = w.player.cell_x;
    w.player.prev_cell_y = w.player.cell_y;
    if (w.player.fire) w.hold[0]++;
    else w.hold[0] = 0;
    if (w.player.dir) w.hold[1]++;
    else w.hold[1] = 0;
    move_actor(w, &w.player.cell_x, &w.player.cell_y, &w.player.state, in,
               w.player.jump_timer > 0, 0);
    w.player.off_x = (Fixed)((u32)w.player.state << 13);   // render-only, derived
    w.player.off_y = 0;

    // Step 2: FORBID task-switch fiction (C28: never the real Forbid()).
    if (w.tasks.frozen) {
        w.tasks.forbid_ticks++;
        w.tasks.starvation++;
        if (w.tasks.starvation > STARVE_MAX) { w.player.lose = 1; return; }
    }

    // Step 3: clones.
    clone_step(w);

    // Step 4: entities in fixed ID order.
    entity_step(w);
    if ((w.head.flags & WF_POUNCE) && w.player.jump_timer) pounce(w);
    for (u32 i = 0; i < MAX_ENTITIES; i++) {
        const Entity& e = w.ent[i];
        if ((e.kind == E_PATROL && !e.dir && ent_at(e, w.player.cell_x, w.player.cell_y)) ||
            boss_near(e, w.player.cell_x, w.player.cell_y, 40000)) {
            w.player.lose = 1;                             // touched a patrol, or the boss: dead
            return;
        }
    }

    // Step 4.5: M3u (D222) — the Lock Pedestal rules, only in a World whose
    // room has pedestals (WF_LOCKS); every other World is untouched here.
    if (w.head.flags & WF_LOCKS) lock_step(w);

    // Step 5: locks/gates/window-depth evaluation. Gate cells stay closed
    // until their verb commits (§5.2); entering a semaphore cell spends one
    // permit (permits are consumed, never returned; a gate with an exit pad
    // did its own count in the move, D293); a requester opens its
    // dialog on enter; a forkjoin gate opens when every live clone arrived.
    u32 now_gi = gate_at(w, w.player.cell_x, w.player.cell_y);
    bool entered = w.player.cell_x != w.player.prev_cell_x ||
                   w.player.cell_y != w.player.prev_cell_y;
    if (entered && now_gi < MAX_GATES && w.gate[now_gi].kind == G_SEMA &&
        !sema_counts(w, now_gi) && w.gate[now_gi].count > 0) {
        w.gate[now_gi].count--;
    }
    u32 ri = requester_at(w, w.player.cell_x, w.player.cell_y);
    if (ri < MAX_REQUESTERS && !(w.req[ri].state & REQ_RESOLVED)) w.req[ri].state |= REQ_OPEN;
    for (u32 g = 0; g < MAX_GATES; g++) {
        if (w.gate[g].kind == G_FORKJOIN) w.gate[g].holders = gate_open(w, g) ? 1u : 0u;
    }

    // Step 6: win/lose evaluation.
    const PadRec& goal = w.pad[0];
    if (goal.kind == K_GOAL && w.player.cell_x == goal.x && w.player.cell_y == goal.y && (!sim_boss(w) || sim_boss_shut(w))) {
        w.player.win = 1;
    }
}

// ---------------------------------------------------------------------------
// serialize / hash (§5.1): the World is one POD arena, so a keyframe is a copy
// and the state hash is FNV-1a over the canonical byte order.
// ---------------------------------------------------------------------------
void serialize(const World& w, ByteBuf* buf, size_t* n) {
    if (!buf || !n) return;
    if (!buf->data || buf->cap < sizeof(World)) { *n = 0; return; }
    std::memcpy(buf->data, &w, sizeof(World));
    *n = sizeof(World);
}

void hash_state(const World& w, HashState* h) {
    if (!h) return;
    h->fnv = FNV_OFFSET;
    fnv1a_bytes(h, &w, sizeof(World));
}

// ---------------------------------------------------------------------------
// verb_commit (§3.1): every resolution returns a result code recorded into
// the tick result, never an abort (§4.3 E). Illegal combos return E_SCHEMA.
// V_REWIND / V_REQUESTER_RETRY set a pending flag; the session performs the
// restore through snapshot/ at the tick boundary.
// ---------------------------------------------------------------------------
u16 verb_commit(World& w, VerbId v, Arg a) {
    switch (v) {
    case V_NONE:
        return OK;
    case V_JUMP:
        w.player.jump_timer = JUMP_TICKS;
        w.player.held_verb = V_JUMP;
        return OK;
    case V_FORBID_HOLD:
        w.tasks.frozen = 1;
        w.player.held_verb = V_FORBID_HOLD;
        return OK;
    case V_WINDOW_GRAB: {
        for (u32 i = 0; i < MAX_WINDOWS; i++) {
            WindowRec& win = w.win[i];
            if (win.id == 0) continue;
            i32 dx = (i32)win.x - (i32)w.player.cell_x;
            i32 dy = (i32)win.y - (i32)w.player.cell_y;
            if (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1) {
                win.owner = 1;
                w.player.carried++;
                w.player.held_verb = V_WINDOW_GRAB;
                return OK;
            }
        }
        return E_SCHEMA;
    }
    case V_WINDOW_DEPTH:
        if (a > 2) return E_SCHEMA;
        for (u32 i = 0; i < MAX_WINDOWS; i++) {
            if (w.win[i].id != 0) { w.win[i].depth = a; break; }
        }
        w.player.held_verb = V_WINDOW_DEPTH;
        return OK;
    case V_FORK_COMMIT:
        w.head.flags |= WF_FORK_RECORDING;
        w.player.held_verb = V_FORK_COMMIT;
        return OK;
    case V_JOIN_WAIT:
        w.player.held_verb = V_JOIN_WAIT;
        return OK;
    case V_MUTEX_CLAIM: {
        if (a >= MAX_GATES) return E_SCHEMA;
        GateRec& g = w.gate[a];
        if (g.kind != G_MUTEX) return E_SCHEMA;
        // M3u (D222): a linked gate — the one whose pedestal drives its
        // holders — is claimed and released through the pedestal, never
        // through the verb. An unlinked gate (like r09's) keeps the old verb.
        if ((w.head.flags & WF_LOCKS) && w.pad[2 + a].kind == K_PEDESTAL) return E_SCHEMA;
        if (g.holders != 0) return E_SCHEMA;
        g.holders = 1;
        return OK;
    }
    case V_SEMA_PASS: {
        if (a >= MAX_GATES) return E_SCHEMA;
        GateRec& g = w.gate[a];
        if (g.kind != G_SEMA || sema_counts(w, a)) return E_SCHEMA;   // D293: only by walking in
        if (g.count == 0) return E_SCHEMA;
        g.count--;
        return OK;
    }
    case V_REQUESTER_RETRY: {
        if (a >= MAX_REQUESTERS) return E_SCHEMA;
        RequesterRec& r = w.req[a];
        if (r.id == 0) return E_SCHEMA;
        r.state |= REQ_RETRY | REQ_RESOLVED;
        w.player.held_verb = V_REQUESTER_RETRY;
        return OK;
    }
    case V_REQUESTER_CANCEL: {
        if (a >= MAX_REQUESTERS) return E_SCHEMA;
        RequesterRec& r = w.req[a];
        if (r.id == 0) return E_SCHEMA;
        r.state |= REQ_CANCEL | REQ_RESOLVED;
        if (r.seal != 0) {
            sim_wall_set(w, r.seal & 0xFFFFu, (r.seal >> 16) & 0xFFFFu, true);
            patrol_cut(w, r.seal & 0xFFFFu, (r.seal >> 16) & 0xFFFFu);
            boss_hit(w, r.seal & 0xFFFFu, (r.seal >> 16) & 0xFFFFu);
        }
        w.player.held_verb = V_REQUESTER_CANCEL;
        return OK;
    }
    case V_REWIND:
        w.head.flags |= WF_REWIND_PENDING;
        w.player.held_verb = V_REWIND;
        return OK;
    }
    return E_SCHEMA;
}

// ---------------------------------------------------------------------------
// M1 additions to the §3.1 interface: the session owns the ForkRec (snapshot/);
// these attach and feed clone slots so tick() can run Step 3 without a pointer
// inside the byte-fixed World.
// ---------------------------------------------------------------------------
void sim_clone_spawn(World& w, u32 slot, TickId start_tick, u32 length,
                     i32 spawn_x, i32 spawn_y) {
    if (slot >= MAX_CLONES) return;
    CloneRec& c = w.clone[slot];
    c.start_tick = start_tick;
    c.length = length;
    c.cursor = 0;
    c.spawn_x = spawn_x;
    c.spawn_y = spawn_y;
    c.cur_x = (u32)(spawn_x >> 16);
    c.cur_y = (u32)(spawn_y >> 16);
    c.carried = 0;
    c.flags = 0;
    c.active = 1;
    c.state = 0;
    c.pad0 = 0;
    c.pad1 = 0;
}

void sim_clone_feed(World& w, u32 slot, const InputLine& in) {
    if (slot >= MAX_CLONES) return;
    w.clone[slot].pad1 = (u32)(in.dir & DIR_MASK) | ((u32)(in.fire & FIRE_BIT) << 8);
}

// ---------------------------------------------------------------------------
// M3u (D223): the Lock Pedestal wait-for graph as a pure query. Both are
// read-only. lock_waits lists every waiting clone in slot order — the edges a
// renderer round will draw as wait arrows — with waiter/holder in the
// pedestal-state encoding (1 = Kitty, 2 + c = clone c). lock_deadlock follows
// each waiting clone to its pedestal's holder, continues while that holder is
// a clone that is itself waiting, and reports a cycle when the chain returns
// to the starting clone within 16 steps (MAX_CLONES).
// ---------------------------------------------------------------------------
static u32 wait_gate_of(const World& w, u32 slot) {
    if (!w.clone[slot].active) return 0;            // a dead clone waits for nothing
    return (w.clone[slot].flags >> 8) & 0xFFu;      // gate index + 1; 0 = not waiting
}

u32 lock_waits(const World& w, LockWait* out, u32 cap) {
    u32 n = 0;
    for (u32 c = 0; c < MAX_CLONES && n < cap; c++) {
        u32 wg = wait_gate_of(w, c);
        if (wg == 0) continue;
        out[n].waiter = 2 + c;
        out[n].gate = wg - 1;
        out[n].holder = w.pad[2 + (wg - 1)].state;  // 0 free, 1 Kitty, 2 + holder clone
        n++;
    }
    return n;
}

bool lock_deadlock(const World& w) {
    for (u32 s = 0; s < MAX_CLONES; s++) {
        u32 wg = wait_gate_of(w, s);
        if (wg == 0) continue;                      // the chain starts at a waiting clone
        for (u32 step = 0; step < MAX_CLONES; step++) {
            u32 holder = w.pad[2 + (wg - 1)].state;
            if (holder <= 1) break;                 // free or Kitty: the chain ends
            u32 next = holder - 2;                  // the holder is a clone
            if (next == s) return true;             // a return to the starting clone
            u32 nwg = wait_gate_of(w, next);
            if (nwg == 0) break;                    // the holder is not waiting
            wg = nwg;
        }
    }
    return false;
}
