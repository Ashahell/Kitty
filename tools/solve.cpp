// tools/solve.cpp — the puzzle solver core (H3/C22). Macro-move search over
// real Worlds; every edge is an achievable input sequence (8 ticks of a held
// direction, a 25-tick verb hold, a 1-tick wait), so a found solution is a
// replayable log. Budgeted: it reports INCONCLUSIVE, never hangs. Known-bad
// inputs it must catch: a walled-off goal (unsolvable, not a hang) and a room
// solvable with fewer verbs than PAR declares.
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "solve.h"
#include "room_parse.h"
#include "goalfield.h"
#include "session.h"     // D131: the fork edge's successor is the session's own

namespace {

constexpr u32 SOLVE_MEM = 1u << 20;      // memo slots (hash -> best cost)
constexpr u32 SOLVE_DEFAULT_BUDGET = 500000;

// D131 — the FORK/JOIN edges (M4a's deferred D127). In a room with a forkjoin
// gate the 25-tick fire hold is not a verb hold: it is the FORK gesture, the
// World pauses while the recording is open, and the commit's fire press spawns
// the recorded thread as a clone that replays it from the fork moment. That is
// the session's code, not the sim's, so the solver links session.o and drives
// the edge through it — the search's successor and kitty-hash --session's
// replay then cannot disagree. Rooms with no forkjoin gate take the plain
// macro path (verb holds included) exactly as before.
//
// The thread is capped in macro moves and by the recording's own FORK_TICKS,
// and the edge is offered only beside the forkjoin cell (the Fork Pad: the
// grammar has no pad object, so the gate's presence is the pad). With the cap
// the edge's branching stays bounded, so the budget and "INCONCLUSIVE, never
// hangs" are unchanged.
constexpr u32 FORK_THREAD_MACROS = 9;    // macro moves in a recorded thread, at most
static u32 g_thread_max = 4;             // and in this room (set in search)
constexpr u32 FORK_VERB_COMMITS = 2;     // V_FORK_COMMIT + V_JOIN_WAIT

// One recorded thread, as the macro moves whose InputLines the player held
// while the World was paused: a wait is one line, a held direction is
// TICKS_PER_CELL. The clone replays exactly these lines (Step 3), one per
// tick from the fork moment; the World holds each clone's cursor, so the
// thread's suffix from the cursor is what still matters.
struct ThreadSpec {
    u8 n;                          // macro moves in this thread (0 = none live)
    u8 mv[FORK_THREAD_MACROS];     // 0 = wait, 1..4 = hold N/E/S/W, 5 = tap (D229)
};

// M3v (D229): the room has both a pedestal and a forkjoin gate (set in search).
// Its recordings follow D227: a thread may tap a pedestal, a 25-line hold ends
// the recording, and every edge ends with fire up, so no edge depends on the
// fire state the one before it left. In any other room this stays false and the
// search is exactly as before.
static bool g_lock_room = false;
static bool g_counted = false;           // a join gate asks for a number of clones (D281)
// D293: the room has a counting semaphore. A clone has farther to go there, so a thread may be
// up to 9 moves long; to keep that searchable it has no waits (a full gate makes the clone wait
// by itself) and no steps into walls. In a room with a Fork Pad (D294) the fork edge is
// offered on the pad, wherever the gates are.
static bool g_sema_room = false;
static bool g_fork_pads = false;
constexpr u8 TMV_TAP = 5;                // a thread's pedestal tap: fire down, fire up

// mv 1..4 maps onto the direction bits N/E/S/W in order.
static u8 thread_dir(u8 mv) {
    return (mv == 0 || mv == TMV_TAP) ? 0 : (u8)(1u << (mv - 1));
}
static u32 thread_mv_lines(u8 mv) {
    return mv == 0 ? 1u : mv == TMV_TAP ? 2u : TICKS_PER_CELL;
}
static u8 thread_fire(u8 mv, u32 line) { return (mv == TMV_TAP && line == 0) ? 1 : 0; }

// A lock room's record starts with one idle line: the release of the fork hold.
static u32 thread_lines(const ThreadSpec& t) {
    u32 n = g_lock_room ? 1u : 0u;
    for (u32 i = 0; i < t.n; i++) n += thread_mv_lines(t.mv[i]);
    return n;
}

// The solver's Worlds are driven through a Session in a forkjoin room. The
// session is restored from a World plus the live threads (not re-initialised:
// the arenas it never reads — the keyframe ring, the input log, fork_base — are
// left as they are, and the fork records the live clones still replay are the
// only arena state the next ticks read).
static Session g_sess;
static bool g_sess_ready = false;

static void session_seed(const World& w, const ThreadSpec* thr) {
    if (!g_sess_ready) { session_init(g_sess); g_sess_ready = true; }
    g_sess.world = w;
    g_sess.has_world = true;
    g_sess.fork_slot = SESSION_NO_SLOT;
    g_sess.rec_len = 0;
    std::memset(g_sess.fed, 0, sizeof g_sess.fed);
    if (g_lock_room) {                                // every edge starts with fire up
        std::memset(&g_sess.in, 0, sizeof g_sess.in);
        g_sess.prev_fire = 0;
        g_sess.fire_spent = 0;
    }
    for (u32 i = 0; i < MAX_CLONES; i++) {
        const CloneRec& c = w.clone[i];
        g_sess.ring.fork_live[i] = 0;                 // no recording is open
        if (!c.active || c.length == 0 || c.cursor >= c.length || thr[i].n == 0) continue;
        // A clone an earlier fork spawned keeps replaying its record; the
        // record lives in the session, so it is rebuilt from the thread that
        // fork chose (the World's cursor picks the line Step 3 reads).
        g_sess.fed[i] = 1;
        u32 k = 0;
        if (g_lock_room) {                            // the leading idle line
            g_sess.store.fork[i].input[0][0] = 0;
            g_sess.store.fork[i].input[0][1] = 0;
            k = 1;
        }
        for (u32 m = 0; m < thr[i].n && k < FORK_TICKS; m++) {
            u8 d = thread_dir(thr[i].mv[m]);
            u32 lines = thread_mv_lines(thr[i].mv[m]);
            for (u32 t = 0; t < lines && k < FORK_TICKS; t++) {
                g_sess.store.fork[i].input[k][0] = d;
                g_sess.store.fork[i].input[k][1] = thread_fire(thr[i].mv[m], t);
                k++;
            }
        }
        g_sess.ring.fork_len[i] = k;
        g_sess.ring.fork_start[i] = c.start_tick;
    }
}

static void session_line(const InputLine& l) { session_tick_line(g_sess, l); }

struct MemoSlot {
    u64 key;
    u32 cost;
    u32 used;
};

MemoSlot g_memo[SOLVE_MEM];

// The goal-distance field of the room being searched (F4): its ticks are an
// admissible, consistent lower bound on the cost to WIN from a cell.
GoalField g_field;

bool memo_better(u64 key, u32 cost) {
    u32 i = (u32)(key % SOLVE_MEM);
    for (u32 probe = 0; probe < 64; probe++) {
        MemoSlot& s = g_memo[(i + probe) % SOLVE_MEM];
        if (!s.used) {
            s.used = 1;
            s.key = key;
            s.cost = cost;
            return true;
        }
        if (s.key == key) {
            if (cost < s.cost) { s.cost = cost; return true; }
            return false;
        }
    }
    return true;    // table hot: allow the expansion (bounded by the budget)
}

struct Best {
    u32 ticks;
    u32 verbs;
    bool found;
};

struct Ctx {
    const RoomBin* room;
    u32 budget;
    u32 bound;
    u64 expansions;
    Best best;
    // One search edge. The fork edge carries its recorded thread as the macro
    // moves that produce its InputLines, and the clone slot the session gave
    // the recording (the lowest slot whose recording was closed).
    struct Step { u8 kind; u8 dir; u8 arg; u8 slot; u8 tn; u8 tmv[FORK_THREAD_MACROS]; } path[4096];
    u32 path_len;
    struct Step cur[4096];
    u32 cur_len;
    // The live recorded threads by path depth: a clone spawned by a fork at
    // depth d keeps replaying its record, and the record lives in the session,
    // so the next edges rebuild it from here (the World holds the cursor).
    ThreadSpec thr[4096 + 1][MAX_CLONES];   // walk writes the child's level, cur_len + 1
};

// macro kinds
constexpr u8 M_WAIT = 0;      // 1 tick, no input
constexpr u8 M_HOLD = 1;      // 8 ticks holding a direction
constexpr u8 M_JUMP = 2;      // tap-fire + 8 ticks holding a direction
constexpr u8 M_VERB = 3;      // 25-tick hold-fire, then verb_commit(v, arg)
constexpr u8 M_UNFORBID = 4;  // 1 tick releasing fire
constexpr u8 M_FHOLD = 5;     // 8 ticks holding a direction with fire held (frozen)
constexpr u8 M_FORK = 6;      // D131: 25-tick fire hold, a recorded thread, the commit press
constexpr u8 M_TAP = 7;       // M3u (D224): 1 tick, fire pressed — the pedestal tap

struct World g_stack_worlds[4200];

// true in a room with a forkjoin gate: the search then runs through the
// session (the fork edge exists and the 25-tick fire hold is the FORK gesture,
// not a verb hold), and the memo's reduced key carries the clone array.
bool g_session_mode = false;

// Reduced state key: the parts of the World that decide the future. The dense
// hold counters and the sub-cell offsets are excluded so that states reached
// by different paths with the same meaning dedupe (that is what keeps the
// memo effective); the grid is hashed because cancel-seals mutate it.
// In a forkjoin room the key also carries the clone array (position, cursor,
// record length) and each live clone's recorded thread: the World holds the
// cursor but not the record's remaining lines, and two Worlds that differ
// only in a live clone's future are different states.
void state_key(const World& w, const ThreadSpec* thr, u64* key) {
    HashState h;
    h.fnv = FNV_OFFSET;
    u32 head[6];
    head[0] = w.head.tick;
    head[1] = w.player.cell_x;
    head[2] = w.player.cell_y;
    head[3] = w.player.state;
    head[4] = w.tasks.frozen;
    head[5] = w.player.jump_timer;
    fnv1a_bytes(&h, head, sizeof head);
    for (u32 i = 0; i < MAX_ENTITIES; i++) {
        u32 e[3];
        e[0] = w.ent[i].kind;
        e[1] = (u32)w.ent[i].x;
        e[2] = (u32)w.ent[i].y;
        fnv1a_bytes(&h, e, sizeof e);
        const u32 way[2] = { w.ent[i].phase, w.ent[i].period };      // D333: a wall can change them
        fnv1a_bytes(&h, way, sizeof way);
        const i32 to[2] = { w.ent[i].bx, w.ent[i].by };              // D335: where the boss is going
        if (w.ent[i].kind == E_BOSS) fnv1a_bytes(&h, to, sizeof to);
    }
    for (u32 i = 0; i < MAX_GATES; i++) {
        u32 g[3];
        g[0] = w.gate[i].kind;
        g[1] = w.gate[i].holders;
        g[2] = w.gate[i].count;
        fnv1a_bytes(&h, g, sizeof g);
    }
    for (u32 i = 0; i < MAX_REQUESTERS; i++) {
        u32 q[2];
        q[0] = w.req[i].state;
        q[1] = w.req[i].seal;
        fnv1a_bytes(&h, q, sizeof q);
    }
    // M3u (D224): in a lock room the pedestal states decide the future (the
    // linked doors follow them), so the key carries the ten pad states. In
    // any other room the key — and the whole search — is exactly as before.
    if (w.head.flags & WF_LOCKS) {
        u32 ps[10];
        for (u32 i = 0; i < 10; i++) ps[i] = w.pad[i].state;
        fnv1a_bytes(&h, ps, sizeof ps);
    }
    for (u32 g = 0; g < MAX_GATES; g++) {              // D293: who has a place
        if (sema_counts(w, g)) fnv1a_bytes(&h, &w.pad[2 + g].state, sizeof w.pad[2 + g].state);
    }
    fnv1a_bytes(&h, w.grid, GRID_BYTES);
    if (g_session_mode) {
        for (u32 i = 0; i < MAX_CLONES; i++) {
            const CloneRec& c = w.clone[i];
            u32 cl[6];
            cl[0] = c.active;
            cl[1] = c.state;
            cl[2] = c.cur_x;
            cl[3] = c.cur_y;
            cl[4] = c.cursor;
            cl[5] = c.length;
            fnv1a_bytes(&h, cl, sizeof cl);
            // the clone's wait and its last fire bit decide its next tick (D222)
            if (g_lock_room) fnv1a_bytes(&h, &c.flags, sizeof c.flags);
            if (!c.active || c.length == 0 || c.cursor >= c.length) continue;
            for (u32 m = 0; m < thr[i].n; m++) {
                u32 mv = thr[i].mv[m];
                fnv1a_bytes(&h, &mv, sizeof mv);
            }
        }
    }
    *key = h.fnv;
}

bool walk(Ctx& c, World& w, u32 cost, u32 verbs);

// The cells from every cell to a join gate that asks for clones, through walls never; and the
// ticks one recording for it takes at least (0 for any other gate). Set in search.
static u16 g_gate_far[MAX_GATES][GRID_W * GRID_H];
static u32 g_pad_far[MAX_GATES];
static u32 one_fork(u32 g) {
    return g_pad_far[g] ? PIE_HOLD_TICKS + g_pad_far[g] * TICKS_PER_CELL + 1u : 0u;
}

static void gate_far(const World& w) {
    static u16 todo[GRID_W * GRID_H];
    for (u32 g = 0; g < MAX_GATES; g++) {
        const GateRec& gr = w.gate[g];
        g_pad_far[g] = 0;
        if (gr.pos == 0 || gr.kind != G_FORKJOIN || gr.count == 0) continue;
        u16* far = g_gate_far[g];
        for (u32 i = 0; i < GRID_W * GRID_H; i++) far[i] = 0xFFFF;
        u32 n = 0, at = (gr.pos >> 16) * GRID_W + (gr.pos & 0xFFFFu);
        far[at] = 0;
        todo[n++] = (u16)at;
        for (u32 i = 0; i < n; i++) {
            u32 x = todo[i] % GRID_W, y = todo[i] / GRID_W;
            const u32 nx[4] = { x + 1, x - 1, x, x }, ny[4] = { y, y, y + 1, y - 1 };
            for (u32 d = 0; d < 4; d++) {
                if (nx[d] >= GRID_W || ny[d] >= GRID_H || sim_wall_at(w, nx[d], ny[d])) continue;
                u32 cell = ny[d] * GRID_W + nx[d];
                if (far[cell] == 0xFFFF) { far[cell] = (u16)(far[todo[i]] + 1); todo[n++] = (u16)cell; }
            }
        }
        u32 near = 0;
        for (u32 k = 2; g_fork_pads && k < 2 + MAX_GATES; k++) {
            if (w.pad[k].kind != K_FORKPAD) continue;
            u32 d = far[w.pad[k].y * GRID_W + w.pad[k].x];
            if (!near || d < near) near = d;
        }
        g_pad_far[g] = near ? near : 1u;
    }
}

// D281: ticks that must still go into recordings before a join gate that asks for clones
// opens. 0 unless every way to the goal leads through one that is short of clones. A fork is
// made beside the gate, or on the Fork Pad (D294), so its thread has the cells to the gate in
// it: hold, the cells, press. A clone counts while it is on the gate or has the lines left to
// get there; walls only grow, so g_gate_far never says too much. Clones never come from
// anywhere else, so the bound is admissible.
u32 clones_due(const World& w) {
    u32 due = 0;
    for (u32 g = 0; g < MAX_GATES; g++) {
        const GateRec& gr = w.gate[g];
        if (gr.pos == 0 || gr.kind != G_FORKJOIN || gr.count == 0) continue;
        u32 live = 0;
        for (u32 i = 0; i < MAX_CLONES; i++) {
            const CloneRec& c = w.clone[i];
            if (!c.active) continue;
            u32 left = c.length > c.cursor ? c.length - c.cursor + c.pad0 : 0u;   // pad0: into a step
            if (g_gate_far[g][c.cur_y * GRID_W + c.cur_x] * TICKS_PER_CELL <= left) live++;
        }
        if (gr.count <= live) continue;
        static u8 seen[GRID_W * GRID_H];
        static u16 todo[GRID_W * GRID_H];
        std::memset(seen, 0, sizeof seen);
        u32 n = 0, shut = (gr.pos >> 16) * GRID_W + (gr.pos & 0xFFFFu);
        u32 goal = w.pad[0].y * GRID_W + w.pad[0].x;
        u32 from = w.player.cell_y * GRID_W + w.player.cell_x;
        seen[shut] = 1;
        seen[from] = 1;
        todo[n++] = (u16)from;
        for (u32 i = 0; i < n && !seen[goal]; i++) {
            u32 x = todo[i] % GRID_W, y = todo[i] / GRID_W;
            const u32 nx[4] = { x + 1, x - 1, x, x }, ny[4] = { y, y, y + 1, y - 1 };
            for (u32 d = 0; d < 4; d++) {
                if (nx[d] >= GRID_W || ny[d] >= GRID_H || sim_wall_at(w, nx[d], ny[d])) continue;
                u32 cell = ny[d] * GRID_W + nx[d];
                if (!seen[cell]) { seen[cell] = 1; todo[n++] = (u16)cell; }
            }
        }
        u32 need = (gr.count - live) * one_fork(g);
        if (!seen[goal] && need > due) due = need;
    }
    return due;
}

// D131: the FORK edge. The World is handed to a Session, the 25-tick fire hold
// opens the recording, the thread's lines are appended while the World is
// paused, and the fire press commits it — session_join spawns the record as a
// clone at the fork-moment cell and feeds it from the fork moment, exactly as
// the live session does. The cost is the player's time: the hold, the paused
// recording's ticks and the commit press (the world pauses, the player's clock
// runs). The two verb commits are V_FORK_COMMIT and V_JOIN_WAIT. In a lock room
// (D229) the fork hold is released first, the thread's taps count as verbs, and
// a second 25-tick hold plus its release commits.
bool apply_fork(const World& in, World& out, const ThreadSpec* thr,
                const ThreadSpec& thread, u32* slot_out, u32* cost, u32* verbs) {
    session_seed(in, thr);
    InputLine hold;
    hold.dir = 0;
    hold.fire = 1;
    for (u32 t = 0; t < PIE_HOLD_TICKS; t++) session_line(hold);
    if (!session_recording(g_sess)) return false;        // no forkjoin pad: no edge
    u32 slot = g_sess.fork_slot;
    u32 lines = thread_lines(thread);
    u32 taps = 0;
    InputLine up;
    up.dir = 0;
    up.fire = 0;
    if (g_lock_room) session_line(up);
    for (u32 m = 0; m < thread.n; m++) {
        InputLine l;
        l.dir = thread_dir(thread.mv[m]);
        u32 n = thread_mv_lines(thread.mv[m]);
        if (thread.mv[m] == TMV_TAP) taps++;
        for (u32 t = 0; t < n; t++) {
            l.fire = thread_fire(thread.mv[m], t);
            session_line(l);
        }
    }
    InputLine press;                                    // the commit's press edge
    press.dir = 0;
    press.fire = 1;
    u32 press_lines = g_lock_room ? PIE_HOLD_TICKS : 1u;
    for (u32 t = 0; t < press_lines; t++) session_line(press);
    if (session_recording(g_sess)) return false;        // the press did not commit
    if (g_lock_room) session_line(up);
    out = g_sess.world;
    *cost = PIE_HOLD_TICKS + lines + press_lines + (g_lock_room ? 1u : 0u);
    *verbs = FORK_VERB_COMMITS + taps;
    // The slot the recording took, read from the session while it was open: in a
    // lock room a second fork takes its own slot (D228); in any other room it
    // replaces the first clone, since a join closes its recording.
    if (slot_out) *slot_out = slot;
    return !out.player.lose;
}

// Apply one macro to a copy of w; returns false when the macro is not legal.
// In a forkjoin room every macro runs through the session, so a live clone
// keeps replaying its record and the successor is the session's own.
bool apply_macro(const World& in, World& out, u8 kind, u8 dir, u8 arg,
                 const ThreadSpec* thr, u32* cost, u32* verbs) {
    out = in;
    *cost = 0;
    *verbs = 0;
    if (g_session_mode) {
        session_seed(in, thr);
        if (kind == M_WAIT || kind == M_UNFORBID) {
            InputLine l;
            l.dir = 0;
            l.fire = 0;
            session_line(l);
            *cost = 1;
            return !out.player.lose;
        }
        // M3u (D224): the pedestal tap works through the session too — one
        // fire line ticks the World, and the press lands in the tick itself; the
        // release line ends the edge with fire up (D229).
        if (kind == M_TAP) {
            InputLine l;
            l.dir = 0;
            l.fire = 1;
            session_line(l);
            l.fire = 0;
            session_line(l);
            out = g_sess.world;
            *cost = 2;
            *verbs = 1;
            return !out.player.lose;
        }
        if (kind == M_HOLD || kind == M_FHOLD) {
            InputLine l;
            l.dir = dir;
            l.fire = (kind == M_FHOLD) ? 1 : 0;
            for (u32 i = 0; i < TICKS_PER_CELL; i++) {
                session_line(l);
                if (g_sess.world.player.win || g_sess.world.player.lose) break;
            }
            *cost = TICKS_PER_CELL;
            out = g_sess.world;
            return !out.player.lose || out.player.win;
        }
        if (kind == M_JUMP) {
            InputLine tap;
            tap.dir = 0;
            tap.fire = 1;
            session_line(tap);                          // the tap-fire tick
            if (verb_commit(g_sess.world, V_JUMP, 0) != OK) return false;
            InputLine l;
            l.dir = dir;
            l.fire = 0;
            for (u32 i = 0; i < TICKS_PER_CELL; i++) {
                session_line(l);
                if (g_sess.world.player.win || g_sess.world.player.lose) break;
            }
            *cost = TICKS_PER_CELL + 1;
            out = g_sess.world;
            return !out.player.lose || out.player.win;
        }
        if (kind == M_VERB && arg == V_FORBID_HOLD) {    // D300: the hold on a keyboard node
            InputLine l;
            l.dir = 0;
            l.fire = 1;
            for (u32 i = 0; i < PIE_HOLD_TICKS; i++) session_line(l);
            out = g_sess.world;
            *cost = PIE_HOLD_TICKS;
            *verbs = 1;
            return out.tasks.frozen && !out.player.lose;
        }
        return false;    // no other M_VERB is offered in a forkjoin room (D131)
    }
    if (kind == M_WAIT || kind == M_UNFORBID) {
        InputLine l;
        l.dir = 0;
        l.fire = 0;
        *cost = kind == M_WAIT && arg ? arg : 1u;
        for (u32 i = 0; i < *cost; i++) tick(out, l);
        return !out.player.lose;
    }
    // M3u (D224): the pedestal tap — one tick of fire, the press lands in the
    // tick itself (hold[0] == 1); counted as one verb for the PAR check.
    if (kind == M_TAP) {
        InputLine l;
        l.dir = 0;
        l.fire = 1;
        tick(out, l);
        *cost = 1;
        *verbs = 1;
        return !out.player.lose;
    }
    if (kind == M_HOLD || kind == M_JUMP || kind == M_FHOLD) {
        if (kind == M_JUMP) {
            InputLine tap;
            tap.dir = 0;
            tap.fire = 1;
            tick(out, tap);                       // the tap-fire tick
            if (verb_commit(out, V_JUMP, 0) != OK) return false;
        }
        InputLine l;
        l.dir = dir;
        l.fire = (kind == M_FHOLD) ? 1 : 0;
        for (u32 i = 0; i < TICKS_PER_CELL; i++) {
            tick(out, l);
            if (out.player.win || out.player.lose) break;
        }
        *cost = (kind == M_JUMP) ? (TICKS_PER_CELL + 1) : TICKS_PER_CELL;
        return !out.player.lose || out.player.win;
    }
    if (kind == M_VERB) {
        InputLine l;
        l.dir = 0;
        l.fire = 1;
        for (u32 i = 0; i < PIE_HOLD_TICKS; i++) tick(out, l);
        u16 rc = verb_commit(out, (VerbId)arg, dir);   // dir carries the gate index
        if (rc != OK) return false;
        if (const Entity* b = sim_boss(in)) if (out.ent[b - in.ent].state == b->state) return false;
        *cost = PIE_HOLD_TICKS;
        *verbs = 1;
        return !out.player.lose;
    }
    return false;
}

// Which macros are legal from this state?
u32 legal_macros(const World& w, u8* kinds, u8* dirs, u8* args) {
    u32 n = 0;
    static const u8 d4[4] = { DIR_N, DIR_E, DIR_S, DIR_W };
    kinds[n] = M_WAIT; dirs[n] = 0; args[n] = sim_boss(w) ? 4 : 0; n++;       // D335: coarser there
    if (w.tasks.frozen) { kinds[n] = M_UNFORBID; dirs[n] = 0; args[n] = 0; n++; }
    for (u32 d = 0; d < 4; d++) {
        kinds[n] = w.tasks.frozen ? M_FHOLD : M_HOLD; dirs[n] = d4[d]; args[n] = 0; n++;
        // a jump is only useful over a block entity on the next cell
        i32 dx = 0, dy = 0;
        if (d4[d] & DIR_N) dy = -1;
        if (d4[d] & DIR_S) dy = 1;
        if (d4[d] & DIR_E) dx = 1;
        if (d4[d] & DIR_W) dx = -1;
        u32 nx = (u32)((i32)w.player.cell_x + dx);
        u32 ny = (u32)((i32)w.player.cell_y + dy);
        bool block = false;
        for (u32 e = 0; e < MAX_ENTITIES; e++) {
            if (w.ent[e].kind != E_BLOCK) continue;
            u32 ex = (u32)(w.ent[e].x >> 16);
            u32 ey = (u32)(w.ent[e].y >> 16);
            if (ex == nx && ey == ny) block = true;
        }
        if (block) { kinds[n] = M_JUMP; dirs[n] = d4[d]; args[n] = 0; n++; }
    }
    // gate verbs, only from next to the gate; dirs carries the gate index.
    // D131: in a forkjoin room there is no verb-hold edge at all — the 25-tick
    // fire hold IS the FORK gesture there (session_tick derives it), so a
    // M_VERB successor would not be the state the session reaches. The fork
    // edge below is the fire-hold edge such a room offers.
    if (!g_session_mode) {
        for (u32 g = 0; g < MAX_GATES; g++) {
            if (w.gate[g].pos == 0) continue;
            u32 gx = w.gate[g].pos & 0xFFFFu;
            u32 gy = (w.gate[g].pos >> 16) & 0xFFFFu;
            i32 dx = (i32)gx - (i32)w.player.cell_x;
            i32 dy = (i32)gy - (i32)w.player.cell_y;
            if (dx < -1 || dx > 1 || dy < -1 || dy > 1) continue;
            // M3u (D224): a linked gate — the one whose pedestal drives its
            // holders — is claimed through the pedestal tap, not the verb.
            if (w.gate[g].kind == G_MUTEX && w.gate[g].holders == 0 &&
                w.pad[2 + g].kind != K_PEDESTAL) {
                kinds[n] = M_VERB; dirs[n] = (u8)g; args[n] = V_MUTEX_CLAIM; n++;
            }
            if (w.gate[g].kind == G_SEMA && !sema_counts(w, g) && w.gate[g].count > 0) {
                kinds[n] = M_VERB; dirs[n] = (u8)g; args[n] = V_SEMA_PASS; n++;
            }
        }
        // requester verbs, only while standing on an unresolved requester
        for (u32 q = 0; q < MAX_REQUESTERS; q++) {
            if (w.req[q].id == 0) continue;
            if (w.req[q].x != w.player.cell_x || w.req[q].y != w.player.cell_y) continue;
            if (w.req[q].state & REQ_RESOLVED) continue;
            // Retry starts the room again (D245): never part of a solution
            // D335: while the boss lives, a wall that misses it is not tried: a win may be there, but no better one
            kinds[n] = M_VERB; dirs[n] = (u8)q; args[n] = V_REQUESTER_CANCEL; n++;
        }
        if (!w.tasks.frozen && !sim_boss(w)) { kinds[n] = M_VERB; dirs[n] = 0; args[n] = V_FORBID_HOLD; n++; }
    } else if (!w.tasks.frozen && session_on_keys(w)) {      // D300
        kinds[n] = M_VERB; dirs[n] = 0; args[n] = V_FORBID_HOLD; n++;
    }
    // M3u (D224): the pedestal tap — one fire press on the pedestal Kitty
    // stands on (take or return). Offered only in a lock room and only on a
    // free or Kitty-held pedestal (a clone's lock does not answer to a tap).
    // Works in both the plain and the session path, like M_WAIT.
    if (w.head.flags & WF_LOCKS) {
        for (u32 g = 0; g < MAX_GATES; g++) {
            if (w.gate[g].kind != G_MUTEX) continue;
            const PadRec& p = w.pad[2 + g];
            if (p.kind != K_PEDESTAL) continue;
            if (p.x != w.player.cell_x || p.y != w.player.cell_y) continue;
            if (p.state == 0 || p.state == 1) {
                kinds[n] = M_TAP; dirs[n] = 0; args[n] = 0; n++;
            }
        }
    }
    return n;
}

bool walk(Ctx& c, World& w, u32 cost, u32 verbs);

// D293: the thread's last move does something: a step not into a wall, a tap on a pedestal.
// D296: nor a step straight back, unless it was to an exit pad or a join gate; and a whole
// thread ends with a tap, on an exit pad or on a join gate: any steps after that do nothing.
static bool thread_goes(const World& w, const ThreadSpec& t, u32 n) {
    static const i32 dx[5] = { 0, 0, 1, 0, -1 }, dy[5] = { 0, -1, 0, 1, 0 };   // wait, N, E, S, W
    i32 x = (i32)w.player.cell_x, y = (i32)w.player.cell_y, px = x, py = y;
    for (u32 i = 0; i < n; i++) {
        px = x; py = y;
        if (t.mv[i] != TMV_TAP) { x += dx[t.mv[i]]; y += dy[t.mv[i]]; }
    }
    auto matters = [&](i32 cx, i32 cy) {
        for (u32 g = 0; g < MAX_GATES; g++) {
            if (w.gate[g].kind == G_FORKJOIN && w.gate[g].pos == ((u32)cx | ((u32)cy << 16))) return true;
        }
        for (u32 i = 2; i < 2 + MAX_GATES; i++) {
            if (w.pad[i].kind == K_LEAVE && w.pad[i].x == (u32)cx && w.pad[i].y == (u32)cy) return true;
        }
        return false;
    };
    u8 mv = t.mv[n - 1];
    if (mv != TMV_TAP) {
        if (sim_wall_at(w, (u32)x, (u32)y)) return false;
        if (n >= 2 && t.mv[n - 2] != TMV_TAP && (mv + 1) % 4 + 1 == t.mv[n - 2] && !matters(px, py)) return false;
        return n < t.n || matters(x, y);
    }
    for (u32 i = 2; i < 2 + MAX_GATES; i++) {
        if (w.pad[i].kind == K_PEDESTAL && w.pad[i].x == (u32)x && w.pad[i].y == (u32)y) return true;
    }
    return false;
}

// D131: enumerate the fork edge's threads. Every sequence of 1..
// FORK_THREAD_MACROS macro moves is a thread the player could have recorded;
// the cap keeps the edge's branching (and so the search) bounded. Each
// complete thread is one successor: the World after the session's join.
static void fork_thread(Ctx& c, World& w, u32 cost, u32 verbs, u32 gate,
                        ThreadSpec& t, u32 depth) {
    if (depth == t.n) {
        // Too long a thread for the bound: walk would refuse the state after it, so the
        // session need not run it (its cost is apply_fork's, Kitty stands still).
        u32 ends = cost + PIE_HOLD_TICKS + thread_lines(t) + (g_lock_room ? PIE_HOLD_TICKS + 1u : 1u) +
                   goalfield_ticks(g_field, w.player.cell_x, w.player.cell_y);
        if (g_counted) {
            u32 due = clones_due(w), one = 0;   // the thread at hand is one of them at most
            for (u32 g = 0; g < MAX_GATES; g++) if (one_fork(g) > one) one = one_fork(g);
            if (due > one) ends += due - one;
        }
        if (ends > c.bound || (c.best.found && ends > c.best.ticks)) return;
        u32 mcost = 0, mverbs = 0, slot = 0;
        World& next = g_stack_worlds[c.cur_len];
        if (!apply_fork(w, next, c.thr[c.cur_len], t, &slot, &mcost, &mverbs)) return;
        Ctx::Step& st = c.cur[c.cur_len];
        st.kind = M_FORK;
        st.dir = (u8)gate;
        st.arg = 0;
        st.slot = (u8)slot;
        st.tn = t.n;
        for (u32 i = 0; i < t.n; i++) st.tmv[i] = t.mv[i];
        // the child's threads: this slot's record is the thread just recorded
        for (u32 i = 0; i < MAX_CLONES; i++) c.thr[c.cur_len + 1][i] = c.thr[c.cur_len][i];
        c.thr[c.cur_len + 1][slot] = t;
        c.cur_len++;
        walk(c, next, cost + mcost, verbs + mverbs);
        c.cur_len--;
        return;
    }
    for (u32 mv = g_sema_room ? 1u : 0u; mv <= (g_lock_room ? (u32)TMV_TAP : 4u); mv++) {
        t.mv[depth] = (u8)mv;
        if (g_sema_room && !thread_goes(w, t, depth + 1)) continue;
        fork_thread(c, w, cost, verbs, gate, t, depth + 1);
        if (c.expansions >= c.budget) return;
    }
}

// D335: a room with a boss is searched in stages, each until one more wall has hit it, and the last
// to the exit. Each stage is the quickest one, the whole need not be: the solution shows that the
// room can be won, not in how few ticks. g_stage: the hits the stage waits for, 0 without a boss.
static u32 g_stage = 0;
static World g_stage_end;

static bool stage_done(const World& w) {
    if (!g_stage) return w.player.win != 0;
    for (u32 i = 0; i < MAX_ENTITIES; i++) if (w.ent[i].node && w.ent[i].state >= g_stage) return true;
    return false;
}

bool walk(Ctx& c, World& w, u32 cost, u32 verbs) {
    if (c.expansions >= c.budget) return false;
    if (cost > c.bound) return false;
    if (stage_done(w)) {
        g_stage_end = w;
        if (!c.best.found || cost < c.best.ticks ||
            (cost == c.best.ticks && verbs < c.best.verbs)) {
            c.best.found = true;
            c.best.ticks = cost;
            c.best.verbs = verbs;
            c.path_len = c.cur_len;
            std::memcpy(c.path, c.cur, sizeof(c.cur[0]) * c.cur_len);
        }
        return false;
    }
    // A* bound: a state that cannot reach WIN within the bound, or that can
    // only finish strictly worse than the best found, has no winning subtree
    // worth walking. Pruned before the memo, so no unwinnable state takes a
    // memo slot; the order of the states that survive is unchanged.
    u32 h = g_stage ? 0u : goalfield_ticks(g_field, w.player.cell_x, w.player.cell_y);
    if (h == GF_NO_BOUND) return false;
    if (g_counted) h += clones_due(w);
    if (cost + h > c.bound) return false;
    if (c.best.found && cost + h > c.best.ticks) return false;
    u64 key;
    state_key(w, c.thr[c.cur_len], &key);
    if (!memo_better(key, cost)) return false;
    c.expansions++;

    // D131: the fork edge, beside the macro edges. Offered from a cell
    // adjacent to the forkjoin cell (the Fork Pad), in a room whose gate the
    // search can use. The player does not move during the edge, so the F4
    // bound of the successor is this state's h and the edge's cost is the only
    // addition — the A* bound stays admissible.
    if (g_session_mode) {
        for (u32 g = 0; g < MAX_GATES; g++) {
            if (w.gate[g].pos == 0 || w.gate[g].kind != G_FORKJOIN) continue;
            u32 gx = w.gate[g].pos & 0xFFFFu;
            u32 gy = (w.gate[g].pos >> 16) & 0xFFFFu;
            i32 dx = (i32)gx - (i32)w.player.cell_x;
            i32 dy = (i32)gy - (i32)w.player.cell_y;
            if (g_fork_pads) {
                const PadRec& p = w.pad[2 + g];
                if (p.kind != K_FORKPAD || p.x != w.player.cell_x || p.y != w.player.cell_y) continue;
            } else if (dx < -1 || dx > 1 || dy < -1 || dy > 1) {
                continue;
            }
            for (u32 tn = 1; tn <= g_thread_max; tn++) {
                ThreadSpec t;
                std::memset(&t, 0, sizeof t);
                t.n = (u8)tn;
                fork_thread(c, w, cost, verbs, g, t, 0);
                if (c.expansions >= c.budget) break;
            }
        }
    }

    u8 kinds[24], dirs[24], args[24];
    u32 n = legal_macros(w, kinds, dirs, args);
    for (u32 i = 0; i < n; i++) {
        if (c.cur_len >= 4096) break;
        u32 mcost = 0, mverbs = 0;
        World& next = g_stack_worlds[c.cur_len];
        if (!apply_macro(w, next, kinds[i], dirs[i], args[i], c.thr[c.cur_len],
                         &mcost, &mverbs)) continue;
        c.cur[c.cur_len].kind = kinds[i];
        c.cur[c.cur_len].dir = dirs[i];
        c.cur[c.cur_len].arg = args[i];
        // D229: a macro records nothing, so the child keeps this level's threads.
        // Without the copy it would read whatever a sibling fork edge left there.
        // r22_fork_puzzle and r33_join_merge miss their one-fork minimum without it.
        std::memcpy(c.thr[c.cur_len + 1], c.thr[c.cur_len], sizeof c.thr[0]);
        c.cur_len++;
        walk(c, next, cost + mcost, verbs + mverbs);
        c.cur_len--;
        if (c.expansions >= c.budget) break;
    }
    return false;
}

// Replay the winning path into a 4 B/tick record log (dir, fire, verb, arg):
// each tick applies its line, then a nonzero verb commits at the boundary.
// D131: for a fork edge the log is the session-level stream — the 25 hold
// lines (the fork verb on the hold's last tick), the thread's lines while the
// World is paused, and the commit's press line (the join verb) — so
// kitty-hash --session drives the same session_tick over the same lines.
bool write_log(Ctx& c, const RoomBin& rb, const char* path, u64* final_hash) {
    World r;
    lv_world_from_room(r, rb);
    std::FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    // The live threads by path position, exactly as walk keeps them: the
    // session's replay of the log rebuilds them from the same edges.
    ThreadSpec thr[MAX_CLONES];
    std::memset(thr, 0, sizeof thr);
    for (u32 s = 0; s < c.path_len; s++) {
        const Ctx::Step& st = c.path[s];
        if (st.kind == M_FORK) {
            for (u32 t = 0; t < PIE_HOLD_TICKS; t++) {
                u8 rec[4] = { 0, 1, 0, 0 };
                if (t == PIE_HOLD_TICKS - 1) { rec[2] = V_FORK_COMMIT; rec[3] = 0; }
                std::fwrite(rec, 1, 4, f);
            }
            const u8 up[4] = { 0, 0, 0, 0 };
            const u8 down[4] = { 0, 1, 0, 0 };
            if (g_lock_room) std::fwrite(up, 1, 4, f);  // the fork hold's release
            for (u32 m = 0; m < st.tn; m++) {
                u8 d = thread_dir(st.tmv[m]);
                u32 n = thread_mv_lines(st.tmv[m]);
                for (u32 t = 0; t < n; t++) {
                    u8 rec[4] = { d, thread_fire(st.tmv[m], t), 0, 0 };
                    std::fwrite(rec, 1, 4, f);
                }
            }
            if (g_lock_room) {                         // the commit is a hold (D227)
                for (u32 t = 0; t + 1 < PIE_HOLD_TICKS; t++) std::fwrite(down, 1, 4, f);
            }
            u8 rec[4] = { 0, 1, V_JOIN_WAIT, 0 };      // the commit's press edge
            std::fwrite(rec, 1, 4, f);
            if (g_lock_room) std::fwrite(up, 1, 4, f);
            ThreadSpec t;
            std::memset(&t, 0, sizeof t);
            t.n = st.tn;
            for (u32 i = 0; i < st.tn; i++) t.mv[i] = st.tmv[i];
            thr[st.slot] = t;
            continue;
        }
        u32 ticks = 0;
        u8 fire = 0;
        u8 verb = 0;
        if (st.kind == M_WAIT || st.kind == M_UNFORBID) ticks = st.kind == M_WAIT && st.arg ? st.arg : 1u;
        else if (st.kind == M_TAP) {
            // M3u (D224): the pedestal tap. Through the session it is two lines,
            // fire down then up (D229); on the plain path the one press line.
            ticks = 1;
            fire = 1;
            if (g_session_mode) {
                const u8 down[4] = { 0, 1, 0, 0 };
                std::fwrite(down, 1, 4, f);
                fire = 0;
            }
        }
        else if (st.kind == M_HOLD) ticks = TICKS_PER_CELL;
        else if (st.kind == M_FHOLD) { ticks = TICKS_PER_CELL; fire = 1; }
        else if (st.kind == M_JUMP) {
            u8 rec[4] = { 0, 1, V_JUMP, 0 };
            std::fwrite(rec, 1, 4, f);
            ticks = TICKS_PER_CELL;
        }
        else ticks = PIE_HOLD_TICKS, fire = 1, verb = g_session_mode ? 0 : st.arg;   // D300: the session commits it
        InputLine l;
        l.dir = (st.kind == M_HOLD || st.kind == M_JUMP ||
                 st.kind == M_FHOLD) ? st.dir : 0;
        l.fire = fire;
        for (u32 t = 0; t < ticks; t++) {
            u8 rec[4] = { l.dir, l.fire, 0, 0 };
            if (verb && t == ticks - 1) { rec[2] = verb; rec[3] = st.dir; }
            std::fwrite(rec, 1, 4, f);
        }
    }
    std::fclose(f);
    // replay through the same macros to report the final hash
    for (u32 s = 0; s < c.path_len; s++) {
        u32 mcost = 0, mverbs = 0;
        World next;
        if (c.path[s].kind == M_FORK) {
            ThreadSpec t;
            std::memset(&t, 0, sizeof t);
            t.n = c.path[s].tn;
            for (u32 i = 0; i < c.path[s].tn; i++) t.mv[i] = c.path[s].tmv[i];
            u32 slot = 0;
            if (!apply_fork(r, next, thr, t, &slot, &mcost, &mverbs)) return false;
            thr[slot] = t;
        } else {
            apply_macro(r, next, c.path[s].kind, c.path[s].dir, c.path[s].arg,
                        thr, &mcost, &mverbs);
        }
        r = next;
    }
    HashState h;
    hash_state(r, &h);
    if (final_hash) *final_hash = h.fnv;
    return true;
}

bool search(const RoomSource& src, u32 budget, u32 bound, Ctx* c, SolveResult* out) {
    static RoomBin rb;
    room_compile(src, &rb, 0);
    std::memset(c, 0, sizeof *c);
    c->room = &rb;
    c->budget = budget;
    c->bound = bound > 0 ? bound : rb.par;
    std::memset(g_memo, 0, sizeof g_memo);
    // D131: a room with a forkjoin gate is searched through the session (the
    // FORK gesture, the pause and the join are the session's, not the sim's);
    // every other room searches exactly as before.
    g_session_mode = false;
    for (u32 g = 0; g < src.gate_count && g < MAX_GATES; g++) {
        if (src.gate[g].kind == G_FORKJOIN) { g_session_mode = true; break; }
    }
    g_sess_ready = false;
    World w;
    lv_world_from_room(w, rb);
    g_lock_room = g_session_mode && (w.head.flags & WF_LOCKS) != 0;
    g_sema_room = false;
    g_fork_pads = false;
    for (u32 g = 0; g < MAX_GATES; g++) {
        if (sema_counts(w, g)) g_sema_room = true;
        if (w.pad[2 + g].kind == K_FORKPAD) g_fork_pads = true;
    }
    g_thread_max = g_sema_room ? FORK_THREAD_MACROS : 4;
    g_counted = false;
    for (u32 g = 0; g < src.gate_count; g++) {
        if (src.gate[g].kind == G_FORKJOIN && src.gate[g].n > 0) g_counted = true;
    }
    gate_far(w);
    goalfield_build(w, rb.goal_x, rb.goal_y, &g_field);
    if (sim_boss(w)) {
        u32 whole = c->bound;
        for (u32 hit = 1; hit <= BOSS_HITS + 1u; hit++) {
            u32 from = c->path_len, at = c->best.ticks, verbs = c->best.verbs;
            World start = w;
            g_stage = hit <= BOSS_HITS ? hit : 0;
            c->best.found = false;
            for (c->bound = at + 16; !c->best.found && c->bound <= whole && c->expansions < c->budget; c->bound += 16) {
                std::memset(g_memo, 0, sizeof g_memo);
                std::memcpy(c->cur, c->path, sizeof(c->cur[0]) * from);
                c->cur_len = from;
                w = start;
                walk(*c, w, at, verbs);
            }
            if (!c->best.found) break;
            w = g_stage_end;
        }
        g_stage = 0;
        c->bound = whole;
    } else walk(*c, w, 0, 0);
    std::memset(out, 0, sizeof *out);
    out->found = c->best.found;
    out->exhausted = c->expansions >= c->budget;
    out->ticks = c->best.ticks;
    out->verbs = c->best.verbs;
    out->expansions = c->expansions;
    // D131: the solution's FORK count, so a room can be checked for exactly
    // one fork (the room file never asserts it).
    if (c->best.found) {
        for (u32 s = 0; s < c->path_len; s++) {
            if (c->path[s].kind == M_FORK) out->forks++;
        }
    }
    return true;
}

} // namespace

bool room_compile_file(const char* path, RoomBin* out, u16 room_id) {
    RoomSource src;
    if (!room_parse_file(path, &src)) return false;
    room_compile(src, out, room_id);
    return true;
}

bool solve_room_file(const char* path, u32 budget, u32 bound, SolveResult* out) {
    RoomSource src;
    if (!room_parse_file(path, &src)) return false;
    static Ctx c;
    return search(src, budget, bound, &c, out);
}

bool solve_room_log(const char* path, u32 budget, u32 bound, SolveResult* out,
                    const char* log_out, u64* final_hash) {
    RoomSource src;
    if (!room_parse_file(path, &src)) return false;
    Ctx c;
    if (!search(src, budget, bound, &c, out)) return false;
    if (log_out && c.best.found && c.expansions < c.budget) {
        static RoomBin rb;
        room_compile(src, &rb, 0);
        return write_log(c, rb, log_out, final_hash);
    }
    return false;
}