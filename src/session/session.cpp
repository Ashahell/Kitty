// session.cpp — M4a (D121–D124, D128): the player-facing session.
//
// The GDD v2 verb table's FORK row is the normative semantics: "the world
// pauses, and Kitty records a thread of up to 10 s. On commit, a clone replays
// that thread on its own Core from the fork moment, while Kitty continues from
// the same moment". So while a recording is open the World does not advance —
// this module is the loop driver, so the pause is simply "do not call tick()"
// — and on the commit the record becomes a clone through the existing
// sim_clone_spawn/sim_clone_feed Step-3 path, with Kitty resuming from the
// fork moment. There is no rollback of the player's own post-fork inputs.
//
// Gestures (D122/D128, all derived from the InputLine stream and the World, so
// a replay reproduces them):
//   fork   — fire held PIE_HOLD_TICKS while the room has a forkjoin gate and no
//            recording is open -> verb_commit(V_FORK_COMMIT), recording opens.
//            The hold's ticks tick the World (the player stands still, exactly
//            as the solver's 25-tick M_VERB does) and the verb commits at the
//            boundary. The room's forkjoin gate is the "Fork Pad": the grammar
//            has no node object (rev5 §8.1's listing) and adding one is beyond
//            D126, so the gate's presence is the pad. A room with no forkjoin
//            gate never offers the gesture, so it cannot collide with FORBID's.
//   commit — a fire press edge while a recording is open ->
//            verb_commit(V_JOIN_WAIT), the clone spawns. The 500-tick ForkRec
//            cap (v2's 10 s) commits on its own.
//   pie    — fire held PIE_HOLD_TICKS with no fork gesture available ->
//            in_pie's choice; E (0) rewinds. The pie's depth and thread choices
//            are Ch3 content (D128, out of scope).
#include "session.h"
#include "flowfield.h"   // gate_at
#include <cstring>

// The fork gesture needs a forkjoin gate in the room (the Fork Pad).
static bool room_has_forkjoin(const World& w) {
    for (u32 g = 0; g < MAX_GATES; g++) {
        if (w.gate[g].pos != 0 && w.gate[g].kind == G_FORKJOIN) return true;
    }
    return false;
}

// D300: holding fire here is FORBID, also in a room with a join gate.
bool session_on_keys(const World& w) {
    for (u32 i = 2; i < 2 + MAX_GATES; i++) {
        const PadRec& p = w.pad[i];
        if (p.kind == K_NODE && p.x == w.player.cell_x && p.y == w.player.cell_y) return true;
    }
    return false;
}

// D294: Kitty can fork here: anywhere, or in a room with Fork Pads only on one.
bool session_can_fork(const World& w) {
    if (!room_has_forkjoin(w)) return false;
    if (session_on_keys(w)) return false;                 // D300: there it is FORBID
    bool pads = false;
    for (u32 i = 2; i < 2 + MAX_GATES; i++) {
        const PadRec& p = w.pad[i];
        if (p.kind != K_FORKPAD) continue;
        if (p.x == w.player.cell_x && p.y == w.player.cell_y) return true;
        pads = true;
    }
    return !pads;
}

// A live joined clone consumes one recorded line per tick from its record;
// the offset is the clone's cursor, which lives in the World (R8).
static void feed_clones(Session& s) {
    for (u32 i = 0; i < MAX_CLONES; i++) {
        if (!s.fed[i]) continue;
        CloneRec& c = s.world.clone[i];
        if (!c.active || c.cursor >= c.length) continue;
        InputLine in;
        fork_read(s.store.fork[i], c.cursor, in);
        sim_clone_feed(s.world, i, in);
    }
}

// D280: remember a verb that changed the World at this tick's boundary.
static void note(Session& s, u32 verb, u32 arg, u32 join) {
    SessEvent& e = s.ev[s.ev_head % SESS_EVENTS];
    e.tick = s.world.head.tick;
    e.verb = (u8)verb;
    e.arg = (u8)arg;
    e.pad = 0;
    e.join = join;
    s.ev_head++;
    if (s.ev_len < SESS_EVENTS) s.ev_len++;
}

static bool commit(Session& s, VerbId v, u32 arg) {
    if (verb_commit(s.world, v, (Arg)arg) != OK) return false;
    note(s, v, arg, 0);
    return true;
}

// The thread of join `seq` goes back into its slot. When the journal has dropped it, no
// later join took its place there, and the slot still holds it.
static const SessJoin* thread_back(Session& s, u32 seq) {
    const SessJoin& j = s.join[seq % SESS_JOINS];
    if (j.seq != seq) return 0;
    s.store.fork[j.slot] = j.rec;
    s.fed[j.slot] = 1;
    return &j;
}

void session_init(Session& s) {
    std::memset(&s, 0, sizeof s);
    // snap_ring_init wires the pointers but never zeroes the arenas, so the
    // owner (here: the session) zeroes the store first — the rule t-snapshot
    // documents.
    snap_ring_init(s.ring, s.store);
    s.fork_slot = SESSION_NO_SLOT;
}

void session_load_room(Session& s, const RoomBin& r) {
    lv_world_from_room(s.world, r);
    s.has_world = true;
    s.fork_slot = SESSION_NO_SLOT;
    s.rec_len = 0;
    s.forks = 0;
    s.joins = 0;
    std::memset(s.fed, 0, sizeof s.fed);
    s.prev_fire = 0;
    s.rec_armed = 0;
    s.rec_hold = 0;
    s.fire_spent = 0;
    s.prev_dir = 0;
    s.req_open = 0;
    s.req_sel = 0;
    s.retry = 0;
    s.ev_head = 0;
    s.ev_len = 0;
    s.join_n = 0;
    keyframe(s.ring, s.world);                        // D287: a rewind reaches the room's start
}

void session_restart(Session& s, const RoomBin& r) {
    u32 play = s.play, dir = s.in.dir, fire = s.in.fire & FIRE_BIT;
    u32 held = s.keys.held, down = s.keys.fire;
    session_init(s);
    session_load_room(s, r);
    s.keys.held = s.keys.served = held;
    s.keys.fire = down;
    s.play = play;
    s.in.dir = dir;
    s.in.fire = fire;
    s.prev_dir = dir;
    s.prev_fire = fire;                               // a press held across it is spent
    s.fire_spent = fire;
}

static u32 dialog_at(const World& w) {                // 1 + the open requester under Kitty
    for (u32 i = 0; i < MAX_REQUESTERS; i++) {
        const RequesterRec& q = w.req[i];
        if (q.id != 0 && q.x == w.player.cell_x && q.y == w.player.cell_y &&
            (q.state & REQ_OPEN) && !(q.state & REQ_RESOLVED)) return i + 1;
    }
    return 0;
}

static bool on_pedestal(const World& w) {
    for (u32 i = 2; i < 10; i++) {
        const PadRec& p = w.pad[i];
        if (p.kind == K_PEDESTAL && p.x == w.player.cell_x && p.y == w.player.cell_y) return true;
    }
    return false;
}

static u32 mutex_beside(const World& w) {             // a free, unlinked mutex door N, E, S or W
    static const i32 dx[4] = { 0, 1, 0, -1 };
    static const i32 dy[4] = { -1, 0, 1, 0 };
    for (u32 d = 0; d < 4; d++) {
        u32 g = gate_at(w, (u32)((i32)w.player.cell_x + dx[d]), (u32)((i32)w.player.cell_y + dy[d]));
        if (g < MAX_GATES && w.gate[g].kind == G_MUTEX && w.gate[g].holders == 0 &&
            w.pad[2 + g].kind != K_PEDESTAL) return g;
    }
    return MAX_GATES;
}

static void play_gestures(Session& s, u32 dir, bool press) {
    World& w = s.world;
    if (w.player.win || w.player.lose) return;
    u32 was = s.req_open;
    s.req_open = dialog_at(w);
    if (s.req_open) {
        if (s.req_open != was) {
            s.req_sel = (w.head.flags & WF_POUNCE) ? 1 : 0;   // D335: no hurried Retry; D339: nor once the boss is gone
            if (s.in.fire) s.fire_spent = 1;
            return;
        }
        u32 hit = dir & ~s.prev_dir;
        if (hit & DIR_W) s.req_sel = 0;
        if (hit & DIR_E) s.req_sel = 1;
        if (press) {
            s.fire_spent = 1;
            if (s.req_sel == 0) { s.retry = 1; return; }
            commit(s, V_REQUESTER_CANCEL, s.req_open - 1);
            s.req_open = 0;
        }
        return;
    }
    if (press) {
        if (on_pedestal(w)) return;                   // the lock step took the press
        u32 g = mutex_beside(w);
        if (g < MAX_GATES) { commit(s, V_MUTEX_CLAIM, g); s.fire_spent = 1; }
        else commit(s, V_JUMP, 0);
        return;
    }
    if (s.in.fire_hold >= PIE_HOLD_TICKS && !s.fire_spent && !w.tasks.frozen) {
        commit(s, V_FORBID_HOLD, 0);
    }
}

static void keys_event(SessKeys& k, const PlatEvent& e) {
    if (e.kind == PEV_FIRE) {
        k.fire = e.a & FIRE_BIT;
        if (k.fire) k.fire_tap = 1;
    } else if (e.kind == PEV_DIR) {
        u32 d = (u32)(e.a & DIR_MASK);
        if (e.b) {
            k.held |= d;
            k.last = d;
            k.passed &= ~d;
            k.served &= ~d;
        } else {
            if ((k.held & d & ~k.served & ~k.passed)) k.tap = d;
            k.held &= ~d;
        }
    }
}

static bool block_at(const World& w, u32 cx, u32 cy) {
    for (u32 i = 0; i < MAX_ENTITIES; i++) {
        const Entity& e = w.ent[i];
        if (e.kind == E_BLOCK && (u32)(e.x >> 16) == cx && (u32)(e.y >> 16) == cy) return true;
    }
    return false;
}

// D339: somebody she can jump on stands there.
static bool prey_at(const World& w, u32 cx, u32 cy) {
    if (!(w.head.flags & WF_POUNCE)) return false;
    for (u32 i = 0; i < MAX_ENTITIES; i++) {
        const Entity& e = w.ent[i];
        if ((e.kind == E_PATROL && !e.dir) || (e.kind == E_BOSS && e.dir))
            if ((u32)((e.x + 32768) >> 16) == cx && (u32)((e.y + 32768) >> 16) == cy) return true;
    }
    return false;
}

// D307: FIRE beside a block carries her over it, without an arrow: onto it while the jump
// lasts, and on to the cell behind it. 0 when there is nothing to jump.
static u32 hop_dir(const Session& s) {
    const World& w = s.world;
    const PlayerRec& p = w.player;
    if (!s.keys.face || session_recording(s) || p.win || p.lose) return 0;
    if (block_at(w, p.cell_x, p.cell_y)) return s.keys.face;
    i32 dx = (s.keys.face & DIR_E) ? 1 : (s.keys.face & DIR_W) ? -1 : 0;
    i32 dy = (s.keys.face & DIR_S) ? 1 : (s.keys.face & DIR_N) ? -1 : 0;
    // A step that starts too late would not land before the jump ends.
    if (p.jump_timer <= TICKS_PER_CELL) return 0;
    u32 nx = (u32)((i32)p.cell_x + dx), ny = (u32)((i32)p.cell_y + dy);
    return block_at(w, nx, ny) || prey_at(w, nx, ny) ? s.keys.face : 0;
}

// Only a semaphore gate without an exit pad shuts for good; every other gate can still open.
static bool gate_spent(const World& w, u32 g) {
    return w.gate[g].pos && w.gate[g].kind == G_SEMA && !sema_counts(w, g) && !w.gate[g].count;
}

// D336: the room goes on from this World; a rewind reaches back no further than here.
void session_put(Session& s, const RoomBin& r, const World& w) {
    static World to = {};                             // w may be the session's own
    to = w;
    session_restart(s, r);
    s.world = to;
    s.ring.keyframes = 0;
    s.ring.log_len = 0;
    s.ring.log_start = to.head.tick;
    keyframe(s.ring, s.world);
}

u32 session_boss_left(const World& w) {
    const Entity* b = sim_boss(w);
    return b ? BOSS_HITS - b->state : 0u;
}

u32 session_boss_doors(const World& w) {
    u32 walls = 0;
    for (u32 i = 0; i < MAX_REQUESTERS; i++) walls += w.req[i].id && w.req[i].seal && !(w.req[i].state & REQ_RESOLVED) ? 1u : 0u;
    return walls;
}

// D337: the last wall is down, and the boss is neither gone nor shut in. While a door is left the
// fight can be won: a wall that hits sends it home, and with all walls down its home is shut.
static bool boss_away(const World& w) {
    return sim_boss(w) && !session_boss_doors(w) && !sim_boss_shut(w);
}

bool session_shut_in(const World& w) {
    if (boss_away(w)) return true;
    bool any = false;
    for (u32 g = 0; g < MAX_GATES; g++) any = any || gate_spent(w, g);
    for (u32 i = 0; i < MAX_REQUESTERS; i++) any = any || (w.req[i].seal && (w.req[i].state & REQ_CANCEL));   // D331
    if (!any || w.pad[0].kind != K_GOAL) return false;
    static bool seen[GRID_W * GRID_H] = {};
    static u16 todo[GRID_W * GRID_H] = {};
    std::memset(seen, 0, sizeof seen);
    u32 n = 0, exit = w.pad[0].y * GRID_W + w.pad[0].x;
    todo[n++] = (u16)(w.player.cell_y * GRID_W + w.player.cell_x);
    seen[todo[0]] = true;
    for (u32 i = 0; i < n; i++) {
        u32 at = todo[i], x = at % GRID_W, y = at / GRID_W, ways = session_ways(w, x, y);
        if (at == exit) return false;
        const u32 to[4] = { at - GRID_W, at + 1, at + GRID_W, at - 1 };
        for (u32 d = 0; d < 4; d++) {
            if (!(ways >> d & 1u) || seen[to[d]]) continue;
            u32 g = gate_at(w, to[d] % GRID_W, to[d] / GRID_W);
            if (g < MAX_GATES && gate_spent(w, g)) continue;
            seen[to[d]] = true;
            todo[n++] = (u16)to[d];
        }
    }
    return true;
}

u32 session_ways(const World& w, u32 x, u32 y) {
    return (y && !sim_wall_at(w, x, y - 1u) ? DIR_N : 0u) | (!sim_wall_at(w, x + 1u, y) ? DIR_E : 0u) |
           (!sim_wall_at(w, x, y + 1u) ? DIR_S : 0u) | (x && !sim_wall_at(w, x - 1u, y) ? DIR_W : 0u);
}

// D326: of several arrows that are down, the last one pressed, as soon as that way is open; until
// then another that is. Two at once were a diagonal step, and a wall there held her in place.
static u32 one_way(const SessKeys& k, u32 ways) {
    u32 last = k.held & k.last, rest = k.held & ~k.last;
    if (!ways || !rest) return k.held;
    if (last & ways) return last;
    u32 pick = rest & ways ? rest & ways : k.held;
    return pick & (0u - pick);
}

static u32 keys_dir(SessKeys& k, u32 phase, u32 hop, u32 ways) {
    if (phase && !k.held) k.tap = 0;                  // D327: all let go in a step: no other follows
    if (k.step && phase) {
        // The press's first step always ends in the next cell; a later one only when it is
        // halfway there, else she steps back: the shorter way to a stop (D327).
        if ((k.held & k.step) || k.first || phase >= TICKS_PER_CELL / 2) return k.step;
        k.step = 0;
        return 0;
    }
    // Arrived, or the way is shut: the next step.
    if (k.tap) {
        k.step = k.tap;
        k.first = 1;
        k.tap = 0;
    } else if (hop && !k.held) {
        k.step = hop;
        k.first = 1;
    } else {
        k.step = one_way(k, ways);
        k.first = (k.step & ~k.served) != 0;
        k.served |= k.step;
        k.passed = k.held & ~k.step;
    }
    if (k.step) k.face = k.step;
    return k.step;
}

void session_keys(Session& s, u32 phase, bool room, u32 ways) {
    SessKeys& k = s.keys;
    if (s.req_open && !k.dialog) k.tap = 0;          // steps never answer the dialog
    k.dialog = s.req_open;
    s.in.dir = keys_dir(k, phase, room ? hop_dir(s) : 0, ways);
    s.in.fire = k.fire | k.fire_tap;
    k.fire_tap = 0;
}

void session_quiet(Session& s) {
    SessKeys& k = s.keys;
    k.held = k.fire = k.served = k.fire_tap = k.tap = 0;
    s.in.dir = 0;
    s.in.fire = 0;
}

bool session_poll(Session& s, PlatEvents* pe) {
    if (pe && pe->sink) {
        for (u32 i = pe->sink->tail; i != pe->sink->head; i++) keys_event(s.keys, pe->sink->ev[i % 64]);
    }
    in_poll(s.in, pe);
    return true;
}

bool session_recording(const Session& s) {
    return s.fork_slot != SESSION_NO_SLOT;
}

u32 session_fork_len(const Session& s) {
    return s.rec_len;
}

// The FORK gesture: the recording opens on the fork-moment World, which
// snap_fork_begin itself stashes into fork_base (one keyframe outside the
// ring, §5.3). The lowest free slot is used; one recording is open at a
// time. M3v (D228): in a lock room a slot is free only when it holds no
// open recording AND no active clone — a joined clone keeps its slot, so a
// second fork lands beside the first instead of overwriting it. With no
// such slot the fork is refused, as at the 16-slot cap. In any other room
// the rule is the one it has always been (a join closes its recording, so
// the next fork reuses that slot).
bool session_fork_open(Session& s) {
    if (s.fork_slot != SESSION_NO_SLOT) return false;         // one at a time
    if (!s.has_world || s.world.player.win || s.world.player.lose) return false;
    bool locks = (s.world.head.flags & WF_LOCKS) != 0;
    u32 held = 0;                                             // places taken at a semaphore
    for (u32 g = 0; g < MAX_GATES; g++) {                     // D281: a gate that counts clones
        if (s.world.gate[g].kind == G_FORKJOIN && s.world.gate[g].count > 0) locks = true;
        if (sema_counts(s.world, g)) { locks = true; held |= s.world.pad[2 + g].state; }   // D293
    }
    u32 slot = SESSION_NO_SLOT;
    for (u32 i = 0; i < MAX_CLONES; i++) {
        if (s.ring.fork_live[i]) continue;
        if (locks && s.world.clone[i].active) continue;       // D228
        if (held & (2u << i)) continue;                       // D293: a lost clone still has its place
        slot = i; break;
    }
    if (slot == SESSION_NO_SLOT) return false;                // the 16-slot cap
    snap_fork_begin(s.ring, slot, s.world, s.world.head.tick);
    s.fork_slot = slot;
    s.rec_len = 0;
    s.rec_armed = 0;                                          // D227: the fork
    s.rec_hold = 0;                                           // hold is still down
    s.forks++;
    return true;
}

// The JOIN gesture: the recorded thread becomes a clone at the fork-moment
// player position, Kitty continues from the fork moment. The verb commits
// first, at the tick boundary, as a record-log replay applies its verbs.
bool session_join(Session& s) {
    if (s.fork_slot == SESSION_NO_SLOT) return false;
    u32 slot = s.fork_slot;
    u32 len = s.rec_len;
    TickId start = s.ring.fork_start[slot];
    s.fork_slot = SESSION_NO_SLOT;
    s.rec_len = 0;
    if (!s.has_world || s.world.player.win || s.world.player.lose ||
        verb_commit(s.world, V_JOIN_WAIT, 0) != OK) {
        snap_fork_end(s.ring, slot);              // an inert world keeps no thread
        return false;
    }
    // The fork-moment player position, from the stashed fork_base keyframe
    // (a World inside the store; SnapRing::fork_base is its wired pointer).
    const PlayerRec& fp = s.store.fork_base.player;
    SessJoin& j = s.join[s.join_n % SESS_JOINS];
    j.seq = s.join_n++;
    j.slot = slot;
    j.start = start;
    j.len = len;
    j.x = (i32)(fp.cell_x << 16);
    j.y = (i32)(fp.cell_y << 16);
    j.rec = s.store.fork[slot];
    note(s, V_JOIN_WAIT, 0, j.seq);
    sim_clone_spawn(s.world, slot, start, len, j.x, j.y);
    s.fed[slot] = 1;                              // Step 3 replays it
    snap_fork_end(s.ring, slot);
    s.joins++;
    return true;
}

// The rewind (D280). The World's input log alone is not enough: a join, a fork and the player's
// verbs change the World between two ticks. So the ticks since the keyframe run again as
// session_tick ran them: the verbs that followed tick t, the clones' lines, then the tick.
bool session_rewind(Session& s, TickId target) {
    if (!s.has_world) return false;
    TickId from;
    bool ok = snap_restore_base(s.ring, target, s.world, &from);
    if (!ok && from <= target) return false;                  // nothing was touched
    if (!ok) target = from;                                   // clamped to the oldest keyframe

    if (s.fork_slot != SESSION_NO_SLOT) {                     // the World stood still since it opened
        snap_fork_end(s.ring, s.fork_slot);
        s.fork_slot = SESSION_NO_SLOT;
        s.rec_len = 0;
    }
    while (s.ev_len && s.ev[(s.ev_head - 1) % SESS_EVENTS].tick >= target) {
        s.ev_head--;
        s.ev_len--;
        if (s.ev[s.ev_head % SESS_EVENTS].verb == V_JOIN_WAIT) s.join_n--;
    }
    std::memset(s.fed, 0, sizeof s.fed);
    for (u32 i = 0; i < MAX_CLONES; i++) s.fed[i] = s.world.clone[i].active;
    u32 i = s.ev_head - s.ev_len;
    for (; i != s.ev_head && s.ev[i % SESS_EVENTS].tick < from; i++) {
        const SessEvent& e = s.ev[i % SESS_EVENTS];
        if (e.verb == V_JOIN_WAIT) thread_back(s, e.join);
    }
    for (TickId t = from; t < target; t++) {
        for (; i != s.ev_head && s.ev[i % SESS_EVENTS].tick == t; i++) {
            const SessEvent& e = s.ev[i % SESS_EVENTS];
            verb_commit(s.world, (VerbId)e.verb, e.arg);
            const SessJoin* j = e.verb == V_JOIN_WAIT ? thread_back(s, e.join) : 0;
            if (j) sim_clone_spawn(s.world, j->slot, j->start, j->len, j->x, j->y);
        }
        feed_clones(s);
        tick(s.world, s.ring.log[t % s.ring.log_cap]);
    }
    snap_truncate(s.ring, target);
    // Keys that are down stay down, but the press that asked for the rewind is spent.
    s.prev_fire = s.in.fire & FIRE_BIT;
    s.fire_spent = s.prev_fire;
    s.prev_dir = s.in.dir;
    s.req_open = 0;
    // D287: the step and the taps under way belong to the undone future.
    s.keys.face = 0;                                  // D307: an undone jump does not go on
    s.keys.step = s.keys.first = s.keys.tap = s.keys.fire_tap = 0;
    s.keys.served = s.keys.held;
    return ok;
}

u32 session_hash(const Session& s) {
    HashState h;
    hash_state(s.world, &h);
    return (u32)(h.fnv ^ (h.fnv >> 32));
}

// D132: the replay seam. A caller with a recorded session-level input stream
// (one InputLine per session_tick, the paused recording's lines included)
// hands each line here. The line is written into the physical channel first,
// so session_tick derives it through in_next exactly as a poll would, and the
// gestures it derives from the stream (the 25-tick fire hold, the commit's
// press edge, the 500-tick cap) are the same ones the live player reached.
// No other entry changes: this is the only additive one.
void session_tick_line(Session& s, const InputLine& line) {
    s.in.fire = (line.fire & FIRE_BIT) ? 1u : 0u;
    s.in.dir = (u32)(line.dir & DIR_MASK);
    session_tick(s);
}

// One tick of the player path. The order mirrors a record-log replay: the
// line is applied (tick), then a verb commits at the boundary.
void session_tick(Session& s) {
    if (!s.has_world) return;
    if (s.world.player.win || s.world.player.lose) return;    // an inert world

    InputLine line;
    in_next(s.in, &line);
    u32 fire_now = s.in.fire & FIRE_BIT;

    // D227 rule 5: the first fire-up line, in every state, releases the hold
    // that ended a recording. While it is set the FORK gesture below does not
    // open a recording, so the hold that ends one never starts the next.
    if (s.fire_spent && !fire_now) s.fire_spent = 0;

    if (s.fork_slot != SESSION_NO_SLOT) {
        // RECORDING (the pause): the line programs the thread; the World does
        // not advance. The commit edge's own tick is not recorded — the thread
        // is what the player held before confirming.
        if (!(s.world.head.flags & WF_LOCKS)) {
            // The commit gesture of every room but a lock room: a fire press
            // edge while a recording is open (D123, unchanged).
            if (fire_now && !s.prev_fire) {
                s.prev_fire = fire_now;
                session_join(s);
                return;
            }
            s.prev_fire = fire_now;
            snap_fork_put(s.ring, s.fork_slot, line);
            s.rec_len++;
            if (s.rec_len >= FORK_TICKS) session_join(s);     // the 10 s cap
            return;
        }
        // M3v (D227): the lock-room recording. A fire press is a tap the clone
        // replays (the pedestal rule, GDD v3 §5.2: "Tap fire = jump"), not a
        // commit; the recording ends on a half-second hold — the hold itself
        // is cut from the record — or on the cap. The fork hold is still down
        // when the recording opens, so its lines are recorded with fire = 0
        // until the first release: the opening hold is never a press in the
        // clone's thread.
        InputLine rec = line;
        if (!s.rec_armed && fire_now) {
            rec.fire = 0;
        } else if (fire_now) {
            s.rec_hold++;
            if (s.rec_hold >= PIE_HOLD_TICKS) {
                // The 25th fire line: not recorded, and the 24 fire lines
                // before it are cut from the record and from the ring's count
                // (directions held during the hold go with them). The hold
                // that ends the recording commits it.
                s.rec_len -= s.rec_hold - 1;
                s.ring.fork_len[s.fork_slot] -= s.rec_hold - 1;
                s.fire_spent = 1;
                s.prev_fire = fire_now;
                session_join(s);
                return;
            }
        } else {
            s.rec_armed = 1;
            s.rec_hold = 0;
        }
        s.prev_fire = fire_now;
        snap_fork_put(s.ring, s.fork_slot, rec);
        s.rec_len++;
        if (s.rec_len >= FORK_TICKS) {
            if (fire_now) s.fire_spent = 1;                   // D227 rule 4
            session_join(s);                                  // the 10 s cap
        }
        return;
    }

    // The clones are fed BEFORE the tick that consumes their line: clone_step
    // (Step 3) takes c.pad1 and advances the cursor whatever the line holds,
    // so a feed after the tick would burn the record's first line on a zero.
    feed_clones(s);
    snap_log_input(s.ring, line);
    tick(s.world, line);
    if (s.ring.period && s.world.head.tick % s.ring.period == 0) {
        keyframe(s.ring, s.world);
    }
    bool press = fire_now && !s.prev_fire;
    s.prev_fire = fire_now;
    if (s.play && !room_has_forkjoin(s.world)) play_gestures(s, line.dir, press);
    s.prev_dir = line.dir;

    // The fork gesture's boundary: the hold's 25th tick has ticked, the verb
    // commits here and the recording opens. D227 rule 5: not while the hold
    // that ended a recording is still down (fire_spent).
    if (s.in.fire_hold >= PIE_HOLD_TICKS && !s.fire_spent &&
        session_can_fork(s.world)) {
        if (commit(s, V_FORK_COMMIT, 0)) session_fork_open(s);
    } else if (s.in.fire_hold >= PIE_HOLD_TICKS && !s.fire_spent && !s.world.tasks.frozen &&
               session_on_keys(s.world)) {
        commit(s, V_FORBID_HOLD, 0);
    }
}