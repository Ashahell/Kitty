// t-session — M4a's suite (D121–D124, D128): the session owns the arena, the
// FORK gesture pauses the World and records the thread, the JOIN gesture
// spawns it as a clone at the fork moment while Kitty continues, the rewind
// rules hold across the fork point, and the join is proven equivalent to a
// hand-fed clone (the synctest rule). One HASH line per case (D99).
//
// The forkjoin defect in existing src/sim/ is characterized here and kept:
// the clone cannot enter the closed gate cell the forkjoin open-check
// requires, so the gate never opens. It is outside this round's WRITE list;
// the round's report carries the lines and the fix decision for the owner.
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

// The fork room: tracked here, not in tests/rooms/ (unsolvable until the forkjoin-gate
// defect is fixed, so it stays out of the room census).
#define R43 "tests/session/r43_forkjoin.room"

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

    // --- the forkjoin defect, characterized and kept ------------------------
    // The room's only passage is the forkjoin gate; the gate opens only when a
    // live clone stands on its cell; and move_actor (existing src/sim/) blocks
    // every actor at a closed gate cell — so the clone can never arrive, the
    // gate never opens, and the win is unreachable. kitty-solve reports the
    // same room unsolvable (min_ticks=0 status=FAIL), which is the cross-check.
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_room(s, R43, &bin);
        walk_to_fork_spot(s, d);                        // stand on (4,2)
        hold_fire(s, d, 25);                            // fork
        hold_dir(s, d, DIR_E, 1);                       // the thread: east onto the gate
        tap_fire(s, d);                                 // commit
        // the clone walks east toward the gate cell for far longer than one
        // cell needs, and stays where it is: the closed gate blocks it.
        for (u32 i = 0; i < 64; i++) step(s, d);
        check(s.world.clone[0].active == 1, "the clone is still live");
        check(s.world.clone[0].cur_x == 4 && s.world.clone[0].cur_y == 2,
              "the clone is blocked west of the gate cell (the defect)");
        check(s.world.player.win == 0, "the room cannot be won while the gate never opens");
        hash_case("forkjoin_defect", s.world);
    }

    std::printf("t-session checks=%d fails=%d\n", g_checks, g_fail);
    if (g_fail) { std::printf("FAIL t-session\n"); return 1; }
    std::printf("PASS t-session\n");
    return 0;
}