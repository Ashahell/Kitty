// t-session — M4a's suite (D121–D124, D128): the session owns the arena, the
// FORK gesture pauses the World and records the thread, the JOIN gesture
// spawns it as a clone at the fork moment while Kitty continues, the rewind
// rules hold across the fork point, and the join is proven equivalent to a
// hand-fed clone (the synctest rule). One HASH line per case (D99).
//
// The forkjoin gate is the round's case (D130/D133): with the clone's
// exemption the recorded thread reaches the gate cell, the barrier opens and
// the room is won; the player alone stays blocked, and a dead clone keeps the
// gate shut.
#include <cstdio>
#include <cstring>
#include "session.h"
#include "room_parse.h"

static int g_fail = 0;
static int g_checks = 0;

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

static void hash_case(const char* name, const World& w) {
    HashState h;
    hash_state(w, &h);
    std::printf("HASH session.%s %016llx\n", name, (unsigned long long)h.fnv);
}

// --- the driver: synthetic physical events, exactly as t-input feeds them ---
struct Drv {
    EventSink sink;
    PlatEvents pe;
};

static void drv_init(Drv& d) {
    std::memset(&d, 0, sizeof d);
    d.pe.sink = &d.sink;
}

static void drv_fire(Drv& d, bool down) { sink_push(&d.sink, PEV_FIRE, down ? 1u : 0u, 0); }
static void drv_dir(Drv& d, u32 bit, bool down) {
    sink_push(&d.sink, PEV_DIR, (u8)bit, down ? 1u : 0u);
}

// One session tick with the pending events drained first (the platform's
// order: poll, then step).
static void step(Session& s, Drv& d) {
    session_poll(s, &d.pe);
    session_tick(s);
}

// Hold a direction for n ticks, then release (one extra tick lands the last
// cell's release; the release line is itself a logged line).
static void hold_dir(Session& s, Drv& d, u32 bit, u32 n) {
    drv_dir(d, bit, true);
    for (u32 i = 0; i < n; i++) step(s, d);
    drv_dir(d, bit, false);
    step(s, d);
}

// The 25-tick hold-fire gesture (the fork), then release fire.
static void hold_fire(Session& s, Drv& d, u32 n) {
    drv_fire(d, true);
    for (u32 i = 0; i < n; i++) step(s, d);
    drv_fire(d, false);
    step(s, d);
}

// A fire press edge (the commit gesture) — one tick down, one tick up.
static void tap_fire(Session& s, Drv& d) {
    drv_fire(d, true);
    step(s, d);
    drv_fire(d, false);
    step(s, d);
}

// Walk to the fork spot (4,2): south one cell, then east three. A cell costs
// TICKS_PER_CELL held ticks; hold_dir's release tick is the cell's last line.
static void walk_to_fork_spot(Session& s, Drv& d) {
    hold_dir(s, d, DIR_E, 3 * TICKS_PER_CELL);            // (1,1) -> (4,1)
    hold_dir(s, d, DIR_S, TICKS_PER_CELL);                // (4,1) -> (4,2)
}

// Record one cell of thread: 8 held lines plus the release line (9 lines).
static void record_cell(Session& s, Drv& d, u32 bit) {
    hold_dir(s, d, bit, TICKS_PER_CELL);
}

static void load_room(Session& s, const char* path, RoomBin* bin) {
    RoomSource src;
    if (!room_parse_file(path, &src)) { check(false, "r43 parses"); return; }
    room_compile(src, bin, 43);
    session_load_room(s, *bin);
}

// The fork room (D134): it joined the room census in M4c, once D130 let a
// clone step onto the forkjoin cell.
#define R43 "tests/rooms/r43_forkjoin.room"

// A second room for the dead-clone case, built in memory (room_compile takes a
// RoomSource, so no fixture file is needed): r43's passage with a patrol that
// sweeps the three cells from the gate eastward (period 24: 3 out, 3 back,
// dwelling 3 ticks at each end). The gate cell is on its sweep, so a clone
// standing there is swept into and despawns; the player's cell (4,2) is west
// of the sweep, so she is never touched by it. The timing is the same
// door-band shape the patrol rooms use: the sweep reaches the gate cell while
// the recorded thread is still replaying (a finished clone is a zombie idle
// slot, and a zombie cannot be killed).
// RoomSource.grid has the same bit layout as World.grid; the source is not a
// World, so the tiles are set here rather than through sim_wall_set.
static void set_wall(u8* grid, u32 x, u32 y, bool on) {
    u32 idx = y * GRID_W + x;
    if (on) grid[idx >> 3] = (u8)(grid[idx >> 3] | (1u << (idx & 7)));
    else grid[idx >> 3] = (u8)(grid[idx >> 3] & ~(1u << (idx & 7)));
}

static void load_patrol_room(Session& s, RoomBin* bin) {
    RoomSource src;
    std::memset(&src, 0, sizeof src);
    std::strncpy(src.name, "r43_patrol", sizeof src.name - 1);
    src.w = 12;
    src.h = 5;
    src.seed = 0x7;
    src.par_ticks = 130;
    src.par_verbs = 1;
    src.par_clones = 1;
    src.spawn_x = 1;
    src.spawn_y = 1;
    src.goal_x = 10;
    src.goal_y = 1;
    src.has_win = true;
    // a wall box with the wall at x=5 and the passage at row 2
    for (u32 y = 0; y < 5; y++) {
        for (u32 x = 0; x < 12; x++) {
            bool floor = (x > 0 && x < 11 && y > 0 && y < 4) &&
                         !(x == 5 && y != 2);
            if (floor) set_wall(src.grid, x, y, false);
            else set_wall(src.grid, x, y, true);
        }
    }
    src.gate_count = 1;
    std::strncpy(src.gate[0].name, "g1", sizeof src.gate[0].name - 1);
    src.gate[0].kind = G_FORKJOIN;
    src.gate[0].x = 5;
    src.gate[0].y = 2;
    src.ent_count = 1;
    std::strncpy(src.ent[0].name, "p1", sizeof src.ent[0].name - 1);
    src.ent[0].kind = E_PATROL;
    src.ent[0].x = 5;
    src.ent[0].y = 2;
    src.ent[0].ax = 5;                         // the sweep starts on the gate cell
    src.ent[0].ay = 2;
    src.ent[0].bx = 8;
    src.ent[0].by = 2;
    src.ent[0].phase = 0;
    src.ent[0].period = 24;
    room_compile(src, bin, 43);
    session_load_room(s, *bin);
}

int main() {
    // --- the arena is wired and zeroed --------------------------------------
    {
        Session s;
        session_init(s);
        check(s.ring.log_cap == SIM_LOG_TICKS, "ring wiring: log capacity");
        check(s.ring.period == 25, "ring wiring: keyframe period 25");
        check(s.ring.fork != nullptr, "ring wiring: fork records");
        check(s.fork_slot == SESSION_NO_SLOT, "no recording at init");
        check(!session_recording(s), "session_recording is false at init");
        // the §5.3 arenas are fixed: 16 fork records, 16 live flags, and a
        // zeroed store the session owns (t-snapshot's zeroing rule)
        check(s.ring.fork_len != nullptr && s.ring.fork_live != nullptr,
              "ring wiring: the fork bookkeeping");
        check(s.ring.fork_live[0] == 0 && s.ring.fork_len[0] == 0,
              "the store starts zeroed (the session zeroes it)");
        hash_case("arena", s.world);
    }

    // --- FORK: the gesture pauses the World and opens the recording ---------
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_room(s, R43, &bin);
        check(s.has_world, "r43 loaded");
        walk_to_fork_spot(s, d);                        // stand on (4,2)
        TickId fork_tick = s.world.head.tick;
        hold_fire(s, d, 25);                            // the gesture
        check(session_recording(s), "the 25-tick hold opens the recording");
        check(s.world.head.tick == fork_tick + 25, "the hold's ticks advance the world");
        // the pause: ten recorded ticks do not move the world clock
        TickId paused = s.world.head.tick;
        record_cell(s, d, DIR_E);                       // the thread: one cell east
        check(s.world.head.tick == paused, "the world is paused while recording");
        check(session_fork_len(s) == 10,
              "the recording holds the gesture's release line and the held thread");
        hash_case("fork_pause", s.world);
    }

    // --- JOIN: the clone spawns at the fork moment, Kitty continues ---------
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_room(s, R43, &bin);
        walk_to_fork_spot(s, d);
        hold_fire(s, d, 25);                            // fork
        record_cell(s, d, DIR_E);                       // record: E one cell
        tap_fire(s, d);                                 // commit edge
        check(!session_recording(s), "the commit edge closes the recording");
        check(s.joins == 1, "one join this room");
        check(s.world.clone[0].active == 1, "the recorded thread is a live clone");
        check(s.world.clone[0].length == 10, "the clone carries the recorded length");
        check(s.world.clone[0].cursor == 1,
              "the clone starts at its first line (the release tick fed it)");
        check(s.world.clone[0].cur_x == 4 && s.world.clone[0].cur_y == 2,
              "the clone spawns at the fork-moment cell");
        // the clone replays its thread on its own ticks (Step 3), in parallel
        // with Kitty continuing from the fork moment. tap_fire's release tick
        // is already the clone's first fed line, so one cell of thread (9
        // lines) finishes within the next 8 ticks.
        for (u32 i = 0; i < 10; i++) step(s, d);
        check(s.world.clone[0].cursor == 10, "the clone replayed its whole record");
        check(s.world.clone[0].state == 2, "a finished clone is a zombie idle slot");
        hash_case("join_spawn", s.world);
    }

    // --- the synctest: the joined timeline equals a hand-fed clone ----------
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_room(s, R43, &bin);
        walk_to_fork_spot(s, d);
        hold_fire(s, d, 25);                            // fork at tick T
        record_cell(s, d, DIR_E);                       // the thread: one cell east
        tap_fire(s, d);                                 // commit
        // The equivalent World: the fork-moment state, the same post-commit
        // player lines, and the record hand-fed to the clone each tick, in the
        // same feed-before-tick order the session uses. tap_fire's release
        // tick is the session's first post-commit tick and the equivalent's
        // first, so the comparison loop runs over the ticks after it.
        World expect;
        std::memcpy(&expect, &s.store.fork_base, sizeof expect);
        u32 rlen = s.ring.fork_len[0];
        sim_clone_spawn(expect, 0, s.ring.fork_start[0], rlen,
                        (i32)(expect.player.cell_x << 16),
                        (i32)(expect.player.cell_y << 16));
        // the release tick on both sides, after the same verb commit the
        // session applies at the commit boundary (held_verb is hashed world
        // state, so the equivalent must carry it too)
        verb_commit(expect, V_JOIN_WAIT, 0);
        {
            InputLine in;
            fork_read(s.store.fork[0], expect.clone[0].cursor, in);
            sim_clone_feed(expect, 0, in);
            InputLine zero;
            zero.dir = 0;
            zero.fire = 0;
            tick(expect, zero);
        }
        // the post-commit player lines: one cell east, then idling
        InputLine lines[16];
        u32 n = 0;
        for (u32 i = 0; i < TICKS_PER_CELL; i++) { lines[n].dir = DIR_E; lines[n].fire = 0; n++; }
        for (u32 i = 0; i < 8; i++) { lines[n].dir = 0; lines[n].fire = 0; n++; }
        bool same = true;
        for (u32 i = 0; i < n; i++) {
            if (lines[i].dir) drv_dir(d, lines[i].dir, true);
            step(s, d);
            if (lines[i].dir) drv_dir(d, lines[i].dir, false);
            if (expect.clone[0].active &&
                expect.clone[0].cursor < expect.clone[0].length) {
                InputLine in;
                fork_read(s.store.fork[0], expect.clone[0].cursor, in);
                sim_clone_feed(expect, 0, in);
            }
            tick(expect, lines[i]);
            HashState hs, he;
            hash_state(s.world, &hs);
            hash_state(expect, &he);
            if (hs.fnv != he.fnv) { same = false; break; }
        }
        check(same, "the joined timeline matches a hand-fed clone tick by tick");
        hash_case("forkhash", s.world);
    }

    // --- the rewind across the fork point -----------------------------------
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_room(s, R43, &bin);
        walk_to_fork_spot(s, d);
        // the pre-fork hash at the tick the walk ended on (the fork gesture's
        // first held tick is the next one)
        TickId target = s.world.head.tick;
        HashState h_pre;
        hash_state(s.world, &h_pre);
        hold_fire(s, d, 25);
        record_cell(s, d, DIR_E);
        tap_fire(s, d);
        for (u32 i = 0; i < 6; i++) step(s, d);
        // the rewind across the fork point restores the pre-fork world exactly
        // (the verb commit is not in the dense log, so the rewind lands on the
        // timeline as if the fork never happened) and the abandoned future is
        // gone: walking east again from here is a new timeline.
        check(session_rewind(s, target), "the rewind across the fork point succeeds");
        HashState h_now;
        hash_state(s.world, &h_now);
        check(h_now.fnv == h_pre.fnv, "the rewind restores the pre-fork world");
        check(s.ring.fork_live[0] == 0, "the recording is not open after the rewind");
        hash_case("rewindfork", s.world);
    }

    // --- a rewind during a recording discards it (M1's rule) ----------------
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_room(s, R43, &bin);
        walk_to_fork_spot(s, d);
        hold_fire(s, d, 25);
        check(session_recording(s), "recording open before the rewind");
        TickId fork_tick = s.world.head.tick;
        record_cell(s, d, DIR_E);                       // record a line (paused)
        check(session_rewind(s, fork_tick - 1), "the rewind during a recording succeeds");
        check(!session_recording(s), "the rewind closes the recording opened after the target");
        check(s.ring.fork_live[0] == 0, "the ring's recording flag is closed too");
        hash_case("rewind_recording", s.world);
    }

    // --- D124: the limits are FAIL states, not traps ------------------------
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_room(s, R43, &bin);
        walk_to_fork_spot(s, d);
        hold_fire(s, d, 25);
        check(session_recording(s), "recording open");
        // a second fork gesture while recording is refused (one at a time)
        check(!session_fork_open(s), "a second open recording is refused");
        // a commit with no open recording is refused
        Session t;
        session_init(t);
        check(!session_join(t), "a join with no recording is refused");
        // the 500-tick cap commits the recording on its own
        for (u32 i = 0; i < 63; i++) hold_dir(s, d, DIR_E, 8);   // 63*9 > 500
        check(!session_recording(s), "the 500-tick cap commits by itself");
        check(s.joins == 1, "the cap produced exactly one join");
        hash_case("join_limits", s.world);
    }

    // --- the forkjoin gate opens: the clone arrives, Kitty walks through ---
    // D130 (the owner's rule): a clone moving onto a G_FORKJOIN cell is exempt
    // from the closed-gate block, so the recorded thread reaches the barrier
    // the open-check requires, the gate opens, and the player — blocked until
    // then — walks through. The old M4a forkjoin_defect case drove the same
    // path with a one-line thread and found the clone stuck west of the gate.
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_room(s, R43, &bin);
        walk_to_fork_spot(s, d);                        // stand on (4,2)
        hold_fire(s, d, 25);                            // fork
        record_cell(s, d, DIR_E);                       // the thread: one cell east
        tap_fire(s, d);                                 // commit
        // the clone replays its thread on its own ticks and arrives
        for (u32 i = 0; i < 10; i++) step(s, d);
        check(s.world.clone[0].cur_x == 5 && s.world.clone[0].cur_y == 2,
              "the recorded thread walks the clone onto the gate cell");
        check(s.world.gate[0].holders == 1,
              "the forkjoin gate opens when the clone arrives");
        // the barrier is open, so the passage the wall left is usable
        hold_dir(s, d, DIR_E, 2 * TICKS_PER_CELL);      // (4,2) -> (6,2)
        hold_dir(s, d, DIR_N, TICKS_PER_CELL);          // (6,2) -> (6,1)
        hold_dir(s, d, DIR_E, 4 * TICKS_PER_CELL);      // (6,1) -> (10,1) = WIN
        check(s.world.player.win == 1, "the room is won through the opened barrier");
        hash_case("forkjoin_join", s.world);
    }

    // --- the exemption is the clone's: the player alone is still blocked ----
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_room(s, R43, &bin);
        walk_to_fork_spot(s, d);                        // stand on (4,2)
        check(s.world.gate[0].holders == 0, "the forkjoin gate is closed before any fork");
        // no fork at all: holding east for longer than several cells needs
        // does not move the player onto the closed gate cell
        drv_dir(d, DIR_E, true);
        for (u32 i = 0; i < 4 * TICKS_PER_CELL; i++) step(s, d);
        drv_dir(d, DIR_E, false);
        step(s, d);
        check(s.world.player.cell_x == 4 && s.world.player.cell_y == 2,
              "the player alone stays west of the closed forkjoin gate");
        check(s.world.player.win == 0, "the room is not won without the clone");
        hash_case("forkjoin_blocked", s.world);
    }

    // --- a dead clone keeps the forkjoin gate shut (retry required) ---------
    // The gate's open-check shuts on a clone that died away (§5.2's Clone
    // death row: "any waiting gate keeps waiting"). The recorded thread walks
    // the clone onto the gate cell, the barrier opens for a window, and the
    // sweeping patrol then despawns the clone and the gate shuts again.
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_patrol_room(s, &bin);
        walk_to_fork_spot(s, d);                        // stand on (4,2)
        hold_fire(s, d, 25);                            // fork
        hold_dir(s, d, DIR_E, 2 * TICKS_PER_CELL);      // the thread: two cells east
        tap_fire(s, d);                                 // commit
        // the clone crosses the gate cell (the gate opens) and the sweeping
        // patrol, still inside the thread, despawns it
        for (u32 i = 0; i < 30; i++) step(s, d);
        check(s.world.clone[0].active == 0, "the clone died on the patrol");
        check(s.world.clone[0].state == 3, "a dead clone is marked despawned");
        check(s.world.gate[0].holders == 0,
              "a dead clone keeps the forkjoin gate shut");
        // the player, still west of the gate, cannot get through
        drv_dir(d, DIR_E, true);
        for (u32 i = 0; i < 4 * TICKS_PER_CELL; i++) step(s, d);
        drv_dir(d, DIR_E, false);
        step(s, d);
        check(s.world.player.cell_x == 4 && s.world.player.cell_y == 2,
              "the player is still blocked after the clone's death");
        check(s.world.player.win == 0, "the room is not won with a dead clone");
        hash_case("forkjoin_dead_clone", s.world);
    }

    std::printf("t-session checks=%d fails=%d\n", g_checks, g_fail);
    if (g_fail) { std::printf("FAIL t-session\n"); return 1; }
    std::printf("PASS t-session\n");
    return 0;
}