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

bool gate_open(const World& w, u32 gi) {
    const GateRec& g = w.gate[gi];
    if (g.kind == G_SEMA) return g.count > 0;
    if (g.kind == G_MUTEX) return g.holders > 0;
    if (g.kind == G_FORKJOIN) {
        // Death clears `active`, so the dead check must come first; and a join
        // with no clone at all is closed (otherwise the gate is free).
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

// One 1/8-cell of movement per held tick; the cell change lands when the
// phase completes (TICKS_PER_CELL = 8 -> 6.25 cells/s, §5.1).
//
// D130 (the owner's 2026-12-15 rule): a closed gate still blocks every actor,
// except that a CLONE moving onto a G_FORKJOIN cell is not blocked. The
// forkjoin barrier is where the threads meet — the GDD's JOIN row, "Join Gates
// open only when every live thread has arrived" — so the clone that must arrive
// there is not turned away by the gate it arrives at; the player stays blocked
// until the gate opens. No other gate kind, no other actor, no other rule.
static void move_actor(World& w, u32* cx, u32* cy, u32* phase, const InputLine& in,
                       bool jumping, bool clone) {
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
    if (gi < MAX_GATES && !gate_open(w, gi) &&
        !(clone && w.gate[gi].kind == G_FORKJOIN)) {
        *phase = 0; return;
    }
    *phase += 1;
    if (*phase >= TICKS_PER_CELL) {
        *cx = (u32)nx;
        *cy = (u32)ny;
        *phase = 0;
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
static void entity_step(World& w) {
    for (u32 i = 0; i < MAX_ENTITIES; i++) {
        Entity& e = w.ent[i];
        if (e.kind == E_NONE) continue;
        if (e.kind != E_PATROL || e.period <= 1) continue;
        if (w.tasks.frozen) { e.held++; continue; }
        i64 tt = ((i64)w.head.tick + (i64)e.phase - (i64)e.held) % (i64)e.period;
        if (tt < 0) tt += (i64)e.period;
        u32 t = (u32)tt;
        u32 half = e.period / 2;
        u32 dwell = e.period / 8;
        if (dwell * 2u + 2u >= e.period) dwell = e.period / 8 ? e.period / 8 : 1;
        u32 sweep = (e.period - 2 * dwell) / 2;     // ticks of motion per leg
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
static void clone_step(World& w) {
    for (u32 i = 0; i < MAX_CLONES; i++) {
        CloneRec& c = w.clone[i];
        if (!c.active) continue;
        if (c.cursor >= c.length) { c.state = 2; continue; }   // finished: zombie idles
        if (w.tasks.frozen) continue;                          // input clock frozen too
        InputLine in;
        in.dir = (u8)(c.pad1 & 0xFFu);
        in.fire = (u8)((c.pad1 >> 8) & 0xFFu);
        c.pad1 = 0;
        c.cursor++;
        u32 phase = c.pad0;
        move_actor(w, &c.cur_x, &c.cur_y, &phase, in, false, true);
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
               w.player.jump_timer > 0, false);
    // M5: MUTEX pedestal - toggle lock when player presses fire on a MUTEX gate cell.
    // Pressing fire on a MUTEX gate cell toggles holders: 0->1 (lock, gate closes),
    // 1->0 (release, gate opens). This lets the player open/close MUTEX gates.
    // M5: MUTEX pedestal - toggle all MUTEX gates when player presses fire on a pedestal cell
    if (w.player.fire & FIRE_BIT && w.hold[0] == 1) {
        for (u32 i = 0; i < MAX_ENTITIES; i++) {
            const Entity& e = w.ent[i];
            if (e.kind == E_MUTEX && ent_at(e, w.player.cell_x, w.player.cell_y)) {
                for (u32 gi = 0; gi < MAX_GATES; gi++) {
                    if (w.gate[gi].pos != 0 && w.gate[gi].kind == G_MUTEX) {
                        w.gate[gi].holders = w.gate[gi].holders > 0 ? 0 : 1;
                    }
                }
            }
        }
    }
    // M5: SEMAPHORE pedestal - toggle all SEMAPHORE gates when player presses fire on a pedestal cell
    if (w.player.fire & FIRE_BIT && w.hold[0] == 1) {
        for (u32 i = 0; i < MAX_ENTITIES; i++) {
            const Entity& e = w.ent[i];
            if (e.kind == E_SEMA && ent_at(e, w.player.cell_x, w.player.cell_y)) {
                for (u32 gi = 0; gi < MAX_GATES; gi++) {
                    if (w.gate[gi].pos != 0 && w.gate[gi].kind == G_SEMA) {
                        w.gate[gi].count = w.gate[gi].count > 0 ? 0 : 1;
                    }
                }
            }
        }
    }
    w.player.off_x = (Fixed)((u32)w.player.state << 13);   // render-only, derived
    w.player.off_y = 0;

    // M5: MUTEX/SEMAPHORE gate interaction via verb (adjacency, like V_WINDOW_GRAB).
    // Entities block movement, so the player can never stand on a pedestal cell.
    // Instead, pressing fire adjacent to a gate commits V_MUTEX_CLAIM/V_SEMA_PASS
    // for that gate. V_MUTEX_CLAIM sets holders=1 (gate opens); V_SEMA_PASS
    // decrements count (gate closes when it reaches 0).
    if (w.player.fire & FIRE_BIT && w.hold[0] == 1) {
        static const i32 dx[4] = { -1, 1, 0, 0 };
        static const i32 dy[4] = { 0, 0, -1, 1 };
        for (u32 d = 0; d < 4; d++) {
            i32 nx = (i32)w.player.cell_x + dx[d];
            i32 ny = (i32)w.player.cell_y + dy[d];
            if (nx < 0 || ny < 0) continue;
            u32 gi = gate_at(w, (u32)nx, (u32)ny);
            if (gi >= MAX_GATES) continue;
            GateRec& g = w.gate[gi];
            if (g.kind == G_MUTEX) {
                if (verb_commit(w, V_MUTEX_CLAIM, (Arg)gi) == OK) break;
            } else if (g.kind == G_SEMA) {
                if (verb_commit(w, V_SEMA_PASS, (Arg)gi) == OK) break;
            }
        }
    }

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
    for (u32 i = 0; i < MAX_ENTITIES; i++) {
        const Entity& e = w.ent[i];
        if (e.kind == E_PATROL && ent_at(e, w.player.cell_x, w.player.cell_y)) {
            w.player.lose = 1;                             // touched a patrol: dead
            return;
        }
    }

    // Step 5: locks/gates/window-depth evaluation. Gate cells stay closed
    // until their verb commits (§5.2); entering a semaphore cell spends one
    // permit (permits are consumed, never returned); a requester opens its
    // dialog on enter; a forkjoin gate opens when every live clone arrived.
    u32 now_gi = gate_at(w, w.player.cell_x, w.player.cell_y);
    bool entered = w.player.cell_x != w.player.prev_cell_x ||
                   w.player.cell_y != w.player.prev_cell_y;
    if (entered && now_gi < MAX_GATES && w.gate[now_gi].kind == G_SEMA &&
        w.gate[now_gi].count > 0) {
        w.gate[now_gi].count--;
    }
    u32 ri = requester_at(w, w.player.cell_x, w.player.cell_y);
    if (ri < MAX_REQUESTERS && !(w.req[ri].state & REQ_RESOLVED)) w.req[ri].state |= REQ_OPEN;
    for (u32 g = 0; g < MAX_GATES; g++) {
        if (w.gate[g].kind == G_FORKJOIN) w.gate[g].holders = gate_open(w, g) ? 1u : 0u;
    }

    // Step 6: win/lose evaluation.
    const PadRec& goal = w.pad[0];
    if (goal.kind == K_GOAL && w.player.cell_x == goal.x && w.player.cell_y == goal.y) {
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
        if (g.holders != 0) return E_SCHEMA;
        g.holders = 1;
        return OK;
    }
    case V_SEMA_PASS: {
        if (a >= MAX_GATES) return E_SCHEMA;
        GateRec& g = w.gate[a];
        if (g.kind != G_SEMA) return E_SCHEMA;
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
        if (r.seal != 0) sim_wall_set(w, r.seal & 0xFFFFu, (r.seal >> 16) & 0xFFFFu, true);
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