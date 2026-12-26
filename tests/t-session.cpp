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
#include "flowfield.h"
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

// --- M3v (D230): the lock-room test bed, built in memory like the patrol
// room above so the suite runs from a clean checkout -----------------------
// A 12x5 room with two mutex pedestals — A at (4,1) linked to the door at
// (7,2), B at (4,3) linked to the door at (8,2) — and a forkjoin gate at
// (9,2). The session offers the FORK gesture in any forkjoin room (the
// adjacency rule is the solver's), so the clones fork from the spawn cell
// (1,2); the pedestals sit three cells east and one cell north/south of it.
static void load_lock_room(Session& s, RoomBin* bin) {
    RoomSource src;
    std::memset(&src, 0, sizeof src);
    std::strncpy(src.name, "t_lockroom", sizeof src.name - 1);
    src.w = 12;
    src.h = 5;
    src.seed = 0x26;
    src.par_ticks = 130;
    src.par_verbs = 3;
    src.par_clones = 2;
    src.spawn_x = 1;
    src.spawn_y = 2;
    src.goal_x = 10;
    src.goal_y = 2;
    src.has_win = true;
    for (u32 y = 0; y < 5; y++) {
        for (u32 x = 0; x < 12; x++) {
            bool floor = (y == 2 && x >= 1 && x <= 10) ||
                         ((y == 1 || y == 3) && x >= 1 && x <= 6);
            if (floor) set_wall(src.grid, x, y, false);
            else set_wall(src.grid, x, y, true);
        }
    }
    src.gate_count = 3;
    std::strncpy(src.gate[0].name, "m1", sizeof src.gate[0].name - 1);
    src.gate[0].kind = G_MUTEX;
    src.gate[0].x = 7;
    src.gate[0].y = 2;
    src.gate[0].retry = 1;                 // the pedestal rides in the seal pair
    src.gate[0].seal_x = 4;
    src.gate[0].seal_y = 1;
    std::strncpy(src.gate[1].name, "m2", sizeof src.gate[1].name - 1);
    src.gate[1].kind = G_MUTEX;
    src.gate[1].x = 8;
    src.gate[1].y = 2;
    src.gate[1].retry = 1;
    src.gate[1].seal_x = 4;
    src.gate[1].seal_y = 3;
    std::strncpy(src.gate[2].name, "f1", sizeof src.gate[2].name - 1);
    src.gate[2].kind = G_FORKJOIN;
    src.gate[2].x = 9;
    src.gate[2].y = 2;
    room_compile(src, bin, 26);
    session_load_room(s, *bin);
}

// --- live play (M3z, D244..D247): rooms played from key lines alone ---------
static Session g_ps;
static RoomBin g_pbin;

// Feed "dirs[!]*count" words: dirs of NESW or -, ! = fire down.
static void feed(Session& s, const char* keys) {
    for (const char* c = keys; *c;) {
        InputLine l;
        std::memset(&l, 0, sizeof l);
        for (; *c != '*'; c++) {
            if (*c == 'N') l.dir |= DIR_N;
            if (*c == 'E') l.dir |= DIR_E;
            if (*c == 'S') l.dir |= DIR_S;
            if (*c == 'W') l.dir |= DIR_W;
            if (*c == '!') l.fire = 1;
        }
        int n = 0;
        for (c++; *c >= '0' && *c <= '9'; c++) n = n * 10 + (*c - '0');
        while (*c == ' ') c++;
        while (n-- > 0) session_tick_line(s, l);
    }
}

static Session& play(const char* room, const char* keys, u32 on) {
    char path[96];
    std::snprintf(path, sizeof path, "tests/rooms/%s.room", room);
    session_init(g_ps);
    g_ps.play = on;
    load_room(g_ps, path, &g_pbin);
    feed(g_ps, keys);
    return g_ps;
}

static void test_play_wins() {
    static const struct { const char* room; const char* keys; } k[] = {
        { "r03_block",       "E*16 -!*1 E*24" },
        { "r06_forbid",      "-*15 E*8 -!*25 E!*32 N!*16 E!*32" },
        { "r09_mutex",       "E*16 -!*1 E*24" },
        { "r10_requester",   "E*24 -*1 E*1 -!*1 E*32" },
        { "r11_forbid_long", "-!*25 E!*40 N!*16 E!*48" },
        { "r12_mixed",       "E*32 -*1 E*1 -!*1 E*24 -!*1 E*16" },
    };
    for (const auto& c : k) {
        char what[96];
        std::snprintf(what, sizeof what, "%s is not won by keys with play off", c.room);
        check(!play(c.room, c.keys, 0).world.player.win, what);
        std::snprintf(what, sizeof what, "%s is won by keys alone", c.room);
        check(play(c.room, c.keys, 1).world.player.win, what);
        hash_case(c.room, g_ps.world);
    }
}

static void test_play_fire() {
    check(play("r01_corridor", "-!*1", 1).world.player.jump_timer != 0, "D245: a tap jumps");
    check(play("r01_corridor", "-!*1", 0).world.player.jump_timer == 0, "D244: play off, no jump");
    check(!play("r01_corridor", "-!*24", 1).world.tasks.frozen, "D245: 24 ticks do not freeze");
    check(play("r01_corridor", "-!*25", 1).world.tasks.frozen == 1, "D245: 25 ticks freeze");
    check(!play("r01_corridor", "-!*30 -*1", 1).world.tasks.frozen, "D245: letting go thaws");
    check(!play("r01_corridor", "-!*60", 0).world.tasks.frozen, "D244: play off, no freeze");

    play("r09_mutex", "E*16 -!*1", 1);
    check(g_ps.world.gate[0].holders == 1 && g_ps.world.player.jump_timer == 0,
          "D245: a press beside a mutex door claims it and does not jump");
    feed(g_ps, "-!*40");
    check(!g_ps.world.tasks.frozen, "D245: the claiming press, held on, does not freeze");

    play("r24_lock", "E*8 -!*1", 1);
    check(g_ps.world.pad[2].state != 0 && g_ps.world.player.jump_timer == 0,
          "D245: a press on a pedestal takes the lock and does not jump");
    play("r24_lock", "E*16 -!*1", 1);                 // (3,1), beside the pedestal's door
    check(g_ps.world.gate[0].holders == 0 && g_ps.world.player.jump_timer != 0,
          "D245: a pedestal's door is not claimed by hand: the press jumps");

    play("r21_fork_intro", "-!*1", 1);
    check(g_ps.world.player.jump_timer == 0, "D244: no jump in a forkjoin room");
    feed(g_ps, "-!*40");
    check(!g_ps.world.tasks.frozen, "D244: no Forbid in a forkjoin room");
}

static void test_play_dialog() {
    const char* R = "r10_requester";
    play(R, "E*24", 1);
    check(g_ps.req_open == 1 && g_ps.req_sel == 0 && !g_ps.retry, "D246: the dialog opens on Retry");
    check(play(R, "E*24", 0).req_open == 0, "D244: play off, no dialog");
    play(R, "E*23 E!*1", 1);
    check(g_ps.req_open == 1 && !g_ps.retry, "D246: a press on the opening tick confirms nothing");
    play(R, "E*16 E!*10", 1);
    check(g_ps.req_open == 1 && !g_ps.retry, "D246: a fire held into the door confirms nothing");
    play(R, "E*30", 1);
    check(g_ps.req_sel == 0, "D246: a held direction moves nothing");
    feed(g_ps, "-*1 E*1");
    check(g_ps.req_sel == 1, "D246: right selects Cancel");
    feed(g_ps, "W*1");
    check(g_ps.req_sel == 0, "D246: left selects Retry");
    feed(g_ps, "-!*1");
    check(g_ps.retry == 1 && !(g_ps.world.req[0].state & REQ_RESOLVED),
          "D246: fire on Retry asks for a restart and leaves the door unresolved");
    play(R, "E*24 -*1 E*1 -!*1", 1);
    check(!g_ps.req_open && !g_ps.retry && (g_ps.world.req[0].state & REQ_RESOLVED),
          "D246: fire on Cancel resolves the door and closes the dialog");
    check(g_ps.world.player.jump_timer == 0, "D246: the confirming press does not jump");
    feed(g_ps, "-!*40");
    check(!g_ps.world.tasks.frozen, "D246: the confirming press, held on, does not freeze");
    feed(g_ps, "-*1 W*40");
    check(g_ps.world.player.cell_x == 3, "D248: Cancel closed the corridor behind her");
}

// --- D281: a join gate that asks for two clones ---------------------------------
static u32 h_now() { return session_hash(g_ps); }

// --- D293, D294: the counting semaphore and the Fork Pad ------------------------
static void test_semaphore() {
    // r52: the Fork Pad at (2,1), the gate at (3,1) with one place, its exit pad at (5,2), the
    // join gate at (7,1).
    const World& w = g_ps.world;
    play("r52_sema_return", "-!*30", 0);
    check(!session_recording(g_ps) && g_ps.forks == 0, "D294: off the Fork Pad the hold records nothing");
    check(sema_counts(w, 0) && !sema_counts(w, 1) && sema_places(w, 0) == 1 && sema_places(w, 1) == 0,
          "D293: gate 0 counts one place, a join gate none");
    const char* keep = "E*8 -!*25 -*1 E*40 -*1 -!*1 -*1";   // a thread straight to the join gate
    play("r52_sema_return", keep, 0);
    check(g_ps.joins == 1, "D294: on the pad it records");
    feed(g_ps, "-*48");
    check(w.clone[0].cur_x == 7 && w.gate[0].count == 0 && w.pad[2].state == 2,
          "D293: the clone went through and still has the place");
    feed(g_ps, "E*24");
    check(w.player.cell_x == 2, "D293: so the gate is a wall for Kitty");
    check(sema_places(w, 0) == 1, "D293: a taken place still counts as the gate's");
    World v = w;
    check(verb_commit(v, V_SEMA_PASS, 0) != OK && v.gate[0].count == 0, "D293: no verb takes a place");

    // Kitty first: they step onto the gate in the same tick, and she goes first.
    play("r52_sema_return", keep, 0);
    feed(g_ps, "E*8");
    check(w.player.cell_x == 3 && w.pad[2].state == 1 && w.clone[0].cur_x == 2, "D293: Kitty takes the place");
    u32 at = w.clone[0].cursor;
    feed(g_ps, "E*8 W*8 E*16");
    check(w.player.cell_x == 5 && w.gate[0].count == 0, "D293: with a place she passes back and forth");
    check(w.clone[0].cursor == at && w.clone[0].cur_x == 2, "D293: the clone waits and uses up no line");
    feed(g_ps, "S*8");
    check(w.clone[0].cur_x == 3 && w.pad[2].state == 2, "D293: on the exit pad the place goes to the clone");
    feed(g_ps, "N*8 S*8");
    check(w.gate[0].count == 0 && w.pad[2].state == 2, "D293: who has no place gives none back");

    // Alone: a place taken, given back, and a rewind between the two.
    play("r52_sema_return", "E*32", 0);
    check(w.gate[0].count == 0 && w.pad[2].state == 1, "D293: she has it until the exit pad");
    u32 before = h_now();
    TickId t = w.head.tick;
    feed(g_ps, "S*8 -*8");
    check(w.gate[0].count == 1 && w.pad[2].state == 0, "D293: the exit pad gives the place back");
    check(session_rewind(g_ps, t) && h_now() == before && w.pad[2].state == 1, "D293: a rewind takes it again");

    // r55, D300: on the keyboard node a hold is FORBID, on the Fork Pad a recording.
    play("r55_finale", "-*1", 0);
    v = w;
    v.player.cell_x = 9;
    v.player.cell_y = 3;
    g_ps.world = v;
    check(session_on_keys(w) && !session_can_fork(w), "D300: Kitty is on the keyboard");
    feed(g_ps, "-!*24");
    check(!w.tasks.frozen, "D300: not yet at 24 ticks");
    feed(g_ps, "-!*2");
    check(w.tasks.frozen && !session_recording(g_ps) && g_ps.forks == 0, "D300: FORBID, and no recording");
    i32 guard = w.ent[0].y;
    feed(g_ps, "-!*30");
    check(w.ent[0].y == guard && w.tasks.frozen, "D300: the guard stands still while fire is down");
    feed(g_ps, "-*6");
    check(!w.tasks.frozen && w.ent[0].y != guard, "D300: and walks on after it");

    // r53: two places, and the threads of two clones and Kitty.
    const char* two = "-!*25 -*1 E*24 -*1 -!*1 -*1";
    play("r53_sema_two", "E*8", 0);
    feed(g_ps, two);
    feed(g_ps, two);
    feed(g_ps, "-*32");
    check(w.gate[1].count == 2 && gate_open(w, 1) && w.gate[0].count == 0 && w.pad[2].state == 6,
          "D293: two clones have both places");
    feed(g_ps, "E*16");
    check(w.player.cell_x == 2, "D293: there is none for a third");
    v = w;
    v.clone[0].active = 0;
    g_ps.world = v;
    check(!session_fork_open(g_ps) || g_ps.fork_slot == 2, "D293: a lost clone's slot stays its own while it has a place");
}

static void test_join_count() {
    // r34: from (4,2) the gate is one cell east. Fork, one step, commit.
    const char* one = "E*24 S*8 -!*25 -*1 E*8 -*1 -!*1 -*1";
    const char* more = "-!*25 -*1 E*8 -*1 -!*1 -*1";
    play("r34_join_two", one, 0);
    feed(g_ps, "-*16");
    check(g_ps.joins == 1 && gate_clones(g_ps.world, 0) == 1 && !gate_open(g_ps.world, 0),
          "D281: one clone does not open a gate that asks for two");
    feed(g_ps, "E*16");
    check(g_ps.world.player.cell_x == 4, "D281: and Kitty stays out");
    feed(g_ps, "-*1");
    feed(g_ps, more);
    check(g_ps.world.clone[0].active && g_ps.world.clone[1].active,
          "D281: the second clone does not take the first one's place");
    feed(g_ps, "-*16");
    check(gate_clones(g_ps.world, 0) == 2 && gate_open(g_ps.world, 0), "D281: two clones open it");
    World w = g_ps.world;
    w.clone[2] = w.clone[0];
    w.clone[2].cur_x = 1;
    check(gate_open(w, 0), "D281: a third one elsewhere does not matter");
    w.clone[1].active = 0;
    check(!gate_open(w, 0), "D281: a lost one shuts it");
    w.clone[2].cur_x = w.clone[0].cur_x;
    check(gate_open(w, 0), "D281: and another can take its place");
    feed(g_ps, "E*16 N*8 E*40");
    check(g_ps.world.player.win == 1, "D281: the room is won");
}

// --- D280: a rewind past joins, forks and the player's verbs --------------------
static void test_rewind_joins() {
    const char* more = "-!*25 -*1 E*8 -*1 -!*1 -*1";
    // The state at three moments: before the first fork, between the joins, after both.
    play("r34_join_two", "E*24 S*8", 0);
    u32 t0 = g_ps.world.head.tick, h0 = h_now();
    feed(g_ps, more);
    feed(g_ps, "-*4");                                   // the first clone is halfway its step
    u32 t1 = g_ps.world.head.tick, h1 = h_now();
    feed(g_ps, "-*20");
    feed(g_ps, more);
    feed(g_ps, "-*3");
    u32 t2 = g_ps.world.head.tick, h2 = h_now();
    feed(g_ps, "-*30");
    u32 t3 = g_ps.world.head.tick, h3 = h_now();
    static Session end;
    end = g_ps;
    check(session_rewind(g_ps, t2) && h_now() == h2, "D280: back to just after the second join");
    feed(g_ps, "-*30");
    check(g_ps.world.head.tick == t3 && h_now() == h3, "D280: the clones go on with their threads");
    check(session_rewind(g_ps, t1) && h_now() == h1, "D280: back to between the joins");
    check(g_ps.world.clone[0].active && !g_ps.world.clone[1].active, "D280: the second clone is gone");
    feed(g_ps, "-*20");
    check(gate_clones(g_ps.world, 0) == 1, "D280: the first one arrives again");
    feed(g_ps, more);
    feed(g_ps, "-*33");
    check(h_now() == h3, "D280: and the same keys lead to the same end");
    g_ps = end;
    check(session_rewind(g_ps, t0) && h_now() == h0, "D280: back to before the first fork");
    check(!g_ps.world.clone[0].active && !g_ps.world.clone[1].active, "D280: without clones");
    feed(g_ps, "-*20");
    check(!g_ps.world.clone[0].active, "D280: and none comes back");

    // A plain fork room gives every clone the same slot: each rewind finds the right thread.
    play("r43_forkjoin", "E*24 S*8", 0);
    feed(g_ps, "-!*25 -*1 E*8 -*1 -!*1 -*3");
    u32 ta = g_ps.world.head.tick, ha = h_now();
    feed(g_ps, "-*14");
    u32 tb = g_ps.world.head.tick, hb = h_now();
    feed(g_ps, "-!*25 -*1 W*16 -*1 -!*1 -*20");        // the second thread goes west
    check(session_rewind(g_ps, ta) && h_now() == ha, "D280: back to the clone the second one replaced");
    feed(g_ps, "-*14");
    check(g_ps.world.head.tick == tb && h_now() == hb, "D280: it walks its own thread, not the later one");

    // A verb that followed the target is forgotten: a later rewind does not bring it back.
    play("r43_forkjoin", "E*24 S*8", 0);
    feed(g_ps, "-!*25 -*1 E*8 -*1");
    u32 tj = g_ps.world.head.tick;                       // the join follows this tick
    feed(g_ps, "-!*1 -*10");
    session_rewind(g_ps, tj);
    check(!g_ps.world.clone[0].active, "D280: to the tick of a join is to before it");
    feed(g_ps, "-*4");
    session_rewind(g_ps, tj + 2);
    check(!g_ps.world.clone[0].active, "D280: a second rewind does not redo the undone join");

    // Undone joins take no room: after 45 of them the first clone still has its thread.
    play("r43_forkjoin", "E*24 S*8", 0);
    feed(g_ps, "-!*25 -*1 E*8 -*1 -!*1 -*3");
    ta = g_ps.world.head.tick;
    ha = h_now();
    bool same = true;
    for (u32 i = 0; i < 45 && same; i++) {
        feed(g_ps, "-*1 -!*25 -*1 W*8 -*1 -!*1 -*3");
        same = session_rewind(g_ps, ta) && h_now() == ha;
    }
    feed(g_ps, "-*14");
    check(same && g_ps.world.head.tick == tb && h_now() == hb, "D280: 45 forks undone leave no trace");

    // A rewind while fire is down opens nothing until fire is let go.
    play("r43_forkjoin", "E*24 S*8 -!*20", 0);
    session_rewind(g_ps, g_ps.world.head.tick - 10);
    feed(g_ps, "-!*40");
    check(!session_recording(g_ps), "D280: the press that rewinds does not go on to fork");

    // Too far back: the oldest World held, and the session agrees with it.
    play("r34_join_two", "-*600 E*24 S*8", 0);
    feed(g_ps, more);
    feed(g_ps, "-*20");
    check(!session_rewind(g_ps, 3), "D280: a tick older than the ring is refused");
    check(g_ps.world.head.tick > 3 && !g_ps.world.clone[0].active && !g_ps.fed[0],
          "D280: and leaves the oldest World, without clones");

    // D287: the room's start is held too, and the undone step does not go on.
    play("r43_forkjoin", "", 0);
    u32 hs = h_now();
    feed(g_ps, "E*10");
    g_ps.keys.held = DIR_E;
    g_ps.keys.step = g_ps.keys.first = DIR_N;
    g_ps.keys.tap = DIR_N;
    check(session_rewind(g_ps, 0) && h_now() == hs && g_ps.world.head.tick == 0, "D287: back to the start of the room");
    session_keys(g_ps, 3);
    check(g_ps.in.dir == DIR_E, "D287: only a key that is down moves Kitty on");
}

static void test_play_restart() {
    play("r10_requester", "E*24 -*1 E!*1", 1);
    session_restart(g_ps, g_pbin);
    check(g_ps.play == 1 && g_ps.world.head.tick == 0 && !g_ps.retry && !g_ps.req_open,
          "D247: restart starts the room again and keeps live play");
    check(g_ps.in.fire == 1 && (g_ps.in.dir & DIR_E), "D247: the keys that are down stay down");
    feed(g_ps, "-!*40");
    check(!g_ps.world.tasks.frozen && g_ps.world.player.jump_timer == 0,
          "D247: a press held across a restart does nothing");
    feed(g_ps, "-*1 -!*1");
    check(g_ps.world.player.jump_timer != 0, "D247: the next press works again");
    session_init(g_ps);
    check(g_ps.play == 0, "D244: live play is off after session_init");
}

// --- D285: the live keys -------------------------------------------------------
// A script of key changes and ticks: "+E" down, "-E" up ("!" is fire), a number = that many
// ticks. Several changes without a number between them fall in one tick.
static Session& keys(const char* room, const char* script) {
    if (room) play(room, "", 1);
    Session& s = g_ps;
    EventSink ks;
    std::memset(&ks, 0, sizeof ks);
    PlatEvents pe;
    pe.sink = &ks;
    for (const char* p = script; *p; ) {
        if (*p == ' ') { p++; continue; }
        if (*p == '+' || *p == '-') {
            u16 down = *p == '+';
            u8 d = p[1] == 'E' ? DIR_E : p[1] == 'W' ? DIR_W : p[1] == 'N' ? DIR_N : DIR_S;
            if (p[1] == '!') sink_push(&ks, PEV_FIRE, (u8)down, 0);
            else sink_push(&ks, PEV_DIR, d, down);
            p += 2;
            continue;
        }
        u32 n = 0;
        while (*p >= '0' && *p <= '9') n = n * 10 + (u32)(*p++ - '0');
        for (; n; n--) {
            session_poll(s, &pe);
            session_keys(s, s.world.player.state, true, session_ways(s.world, s.world.player.cell_x, s.world.player.cell_y));
            session_tick(s);
        }
    }
    session_poll(s, &pe);
    return s;
}
static u32 kx() { return g_ps.world.player.cell_x; }

// D332: room 10. Below, the first door shuts its own lane, so she changes lanes; the upper lane's
// second door shuts the way ahead, and the way above is still open then. Above, there is a guard.
// D335: Level Seven, the boss of Chapter 1.
static void test_boss() {
    const char* room = "r12_level_seven";
    World& w = g_ps.world;
    play(room, "-*300", 1);
    const Entity* b = sim_boss(w);
    check(b && b->x == 7 * 65536 && b->y == 4 * 65536 && b->phase == 70 && !w.player.lose, "D335: it rests until she leaves the start");
    u32 hits = 0, first = 0, last = 0, lost = 0;
    for (u32 wait = 60; wait < 260; wait++) {          // at door a, one answer at every moment
        char go[48];
        std::snprintf(go, sizeof go, "E*40 -*%u E*1 -!*1 -*1", wait);
        play(room, go, 1);
        lost += w.player.lose;
        b = &w.ent[0];
        if (b->state != 1) continue;
        if (!hits++) first = wait;
        last = wait;
        check(b->x == 10 * 65536 && b->y == 65536 && b->dir && b->period == 15, "D339: hit, it lies dazed on her side of the wall, and is faster");
        check(sim_wall_at(w, 10, 2) && session_boss_left(w) == 2, "D335: the wall is down, two to go");
    }
    std::printf("boss: door a hits in %u moments, %u to %u, caught in %u\n", hits, first, last, lost);
    check(hits == last - first + 1 && hits >= 33 && hits <= 36 && lost > 0, "D335: one window of 0.7 s, then it has her");
    // D345: the x is green while the wall would hit. FIRE counts a tick after it is pressed, so both ends
    // are one tick late; pressed 0.3 s after it turned, it hits.
    u32 wrong = 0, green = 0;
    bool before = false;                               // the press of one tick earlier hit
    for (u32 wait = 60; wait < 260; wait++) {
        char go[48];
        std::snprintf(go, sizeof go, "E*40 -*%u E*1", wait);
        play(room, go, 1);
        bool aim = !w.player.lose && sim_boss_aim(w, 0);
        if (aim && !green++) {
            feed(g_ps, "-*15 -!*1 -*1");
            check(session_boss_left(w) == 2, "D345: 0.3 s later it still hits");
            play(room, go, 1);
        }
        feed(g_ps, "-!*1 -*1");
        wrong += aim != before;
        before = session_boss_left(w) == 2;
    }
    check(!wrong && green == hits, "D345: green is a hit, red is a miss");
    play(room, "E*30 -*1", 1);
    w.ent[0].x = 10 << 16;
    w.ent[0].y = 2 << 16;
    w.ent[0].phase = 0;
    check(!sim_boss_aim(w, 0), "D345: not green while she is not at the door");
    // D346: after going back it rests four seconds, not one and a half.
    sim_boss_home(w);
    check(w.ent[0].phase == 200 && w.ent[0].x == 7 * 65536 && w.ent[0].y == 4 * 65536, "D346: the long rest");
    // Forbid stops the task beside it, not the boss.
    play(room, "E*8 -!*60", 1);
    i32 task = w.ent[1].y;
    check(w.tasks.frozen, "D335: the tasks are frozen");
    feed(g_ps, "!*60");
    check(w.ent[1].y == task && (w.ent[0].x != 7 * 65536 || w.ent[0].y != 4 * 65536), "D335: the boss comes all the same");
    // D339: a pounce. Onto the dazed boss: one more hit, and it is home. Not in time: it goes home by itself.
    play(room, "E*40 -*125 E*1 -!*1 E*9 E!*1 E*9", 1);
    check(!w.player.lose && session_boss_left(w) == 1 && !w.ent[0].dir && w.ent[0].phase && w.ent[0].x == 7 * 65536, "D339: she jumps on it, a second hit");
    play(room, "E*40 -*125 E*1 -!*1 E*24 -*20", 1);
    check(!w.player.lose && session_boss_left(w) == 2 && w.ent[0].dir, "D339: walking over it does nothing");
    feed(g_ps, "-*120");
    check(session_boss_left(w) == 2 && !w.ent[0].dir && w.ent[0].x == 7 * 65536, "D339: after three seconds it is home");
    // A whole fight: a wall, a pounce on it, one on the guard, and a second wall. FIRE at the last doors goes on.
    play(room, "E*40 -*125 E*1 -!*1 E*9 E!*1 E*32 -*1 S*1 S!*1 S*48 -*50 -!*1 -*1", 1);
    check(!sim_boss(w) && !w.player.lose, "D339: two walls and a pounce, and it is gone");
    feed(g_ps, "S*8 W*56 -!*1 -*1 W*40 N*32 -!*1 -*1 N*16 -*4");
    check(w.player.win, "D339: and she walks out");
    // An awake boss is not to be jumped on.
    play(room, "-*1", 1);
    w.ent[0].phase = 0;
    w.ent[0].x = w.ent[0].ax = w.ent[0].bx = 5 << 16;
    w.ent[0].y = w.ent[0].ay = w.ent[0].by = 1 << 16;
    feed(g_ps, "E*4 E!*1 E*12");
    check(w.player.lose && session_boss_left(w) == 3, "D339: awake, it catches her in the air");
    // Onto the guard: he is out for OUT_TICKS, then walks on; without a jump he catches her.
    u32 outs = 0;
    for (u32 jump = 0; jump < 2; jump++) {
        play(room, "-*1", 1);
        w.ent[0].kind = E_NONE;
        w.player.cell_x = 13;
        w.player.cell_y = 1;
        for (u32 i = 0; i < 400 && !w.player.lose && !w.ent[1].dir; i++)
            feed(g_ps, w.ent[1].y < 3 * 65536 && w.ent[1].y > 2 * 65536 && i > 60 ? (jump ? "S!*1 S*9" : "S*10") : "-*1");
        check(!w.player.lose && (w.ent[1].dir != 0) == (jump != 0), "D339: a jump knocks the guard out, a step does not");
        if (!jump) continue;
        i32 lies = w.ent[1].y;
        feed(g_ps, "S*8");                            // on over him, down the corridor
        check(w.player.cell_y > (u32)(lies >> 16), "D339: he is not in the way");
        w.player.cell_x = w.player.cell_y = 1;
        for (; outs < 400 && w.ent[1].dir; outs++) { check(w.ent[1].y == lies, "D339: he lies still"); feed(g_ps, "-*1"); }
        feed(g_ps, "-*4");
        i32 d = w.ent[1].y - lies;
        check(outs > 100 && d < 5 * 65536 / 20 && d > -5 * 65536 / 20, "D339: and walks on from there");
    }
    // Nowhere else is a jump a pounce.
    play("r04_patrol", "-*1", 1);
    check(!(w.head.flags & WF_POUNCE), "D339: only in a boss room");
    // The exit stays shut while it lives.
    play(room, "-*1", 1);
    w.player.cell_x = 1;
    w.player.cell_y = 1;
    feed(g_ps, "-*2");
    check(!w.player.win, "D335: no way out while it lives");
    w.ent[0].kind = E_NONE;
    feed(g_ps, "-*1");
    check(w.player.win, "D335: and out once it is gone");
    // D337: walls that miss may still shut it in; it is lost only when the last one is down.
    play(room, "-*1", 1);
    check(!session_shut_in(w), "D337: four doors");
    w.req[0].state = REQ_CANCEL | REQ_RESOLVED;
    check(!session_shut_in(w), "D337: one may miss");
    w.req[1].state = REQ_CANCEL | REQ_RESOLVED;
    check(!session_shut_in(w), "D337: and so may two");
    for (u32 out = 0; out < 2; out++) for (u32 set = 0; set < 16; set++) {      // every set of walls, it inside or outside
        play(room, "-*1", 1);
        w.player.cell_x = w.player.cell_y = 1;
        Entity& e = w.ent[0];
        if (out) { e.x = e.ax = e.bx = 9 << 16; e.y = e.ay = e.by = 7 << 16; }
        for (u32 i = 0; i < 4; i++) if (set >> i & 1u) {
            w.req[i].state = REQ_CANCEL | REQ_RESOLVED;
            sim_wall_set(w, w.req[i].seal & 0xFFFFu, w.req[i].seal >> 16, true);
        }
        bool shut = set == 15 && !out;
        check(sim_boss_shut(w) == shut && session_shut_in(w) == (set == 15 && out), "D337: shut in by all four walls, lost only outside them");
        feed(g_ps, "-*2");
        check((w.player.win != 0) == shut, "D337: the exit opens when it is shut in");
    }
    // Played from the start, past the guard: one wall hits, the others miss, and it is shut in.
    play(room, "E*40 -*54 E*1 -!*1 -*1 -*21 E*40 S*16 W*8 -*46 E*8 S*24 -*17", 1);
    feed(g_ps, "S*1 -!*1 -*1 S*8 W*56 -*188 -!*1 -*1 W*40 N*32 -*53 -!*1 -*1 N*16 -*4");
    check(w.player.win && sim_boss(w) && session_boss_left(w) == 2, "D337: won by shutting it in");
    // The hunt goes round what is in the way: no wall is ever entered.
    u32 bad = 0;
    play(room, "E*16 S*16", 1);
    for (u32 i = 0; i < 400 && !w.player.lose; i++) {
        i32 ox = w.ent[0].x, oy = w.ent[0].y;
        feed(g_ps, i % 64 < 32 ? "E*1" : "W*1");
        i32 dx = w.ent[0].x - ox, dy = w.ent[0].y - oy;
        if (sim_wall_at(w, (u32)(w.ent[0].x + 32768) >> 16, (u32)(w.ent[0].y + 32768) >> 16)) bad++;
        if (dx > 5000 || dx < -5000 || dy > 5000 || dy < -5000 || (dx && dy)) bad++;
    }
    check(!bad && w.player.lose, "D335: it walks cell by cell round the walls, and catches her");
    // D336: put back into an earlier World the room goes on as it did, and a rewind stops there.
    play(room, "E*8 S*32 W*8", 1);
    static World then = {};
    then = w;
    feed(g_ps, "S*16 E*24");
    HashState one, two;
    hash_state(w, &one);
    session_put(g_ps, g_pbin, then);
    check(w.head.tick == 48 && !session_rewind(g_ps, 10) && w.head.tick == 48, "D336: no further back than there");
    feed(g_ps, "S*16 E*24");
    hash_state(w, &two);
    check(one.fnv == two.fnv, "D336: it goes on as before");
    check(session_rewind(g_ps, 60) && w.head.tick == 60, "D336: and rewinds from there on");
    // No order of walls shuts her in: with all of them down she still gets from the start to the exit.
    play(room, "-*1", 1);
    w.ent[0].kind = E_NONE;
    for (u32 i = 0; i < 4; i++) {
        w.req[i].state = REQ_CANCEL | REQ_RESOLVED;
        sim_wall_set(w, w.req[i].seal & 0xFFFFu, w.req[i].seal >> 16, true);
    }
    check(!session_shut_in(w), "D336: the walls shut the lair, not her");
    // Down the right column past the guard, by the niche.
    u32 past = 0;
    for (u32 t = 0; t < 96; t += 3) for (u32 n = 0; n < 96; n += 6) {
        char go[80];
        std::snprintf(go, sizeof go, "E*40 -*125 E*1 -!*1 -*%u E*40 S*16 W*8 -*%u E*8 S*24", t + 1, n + 1);
        play(room, go, 1);
        past += g_ps.req_open == 2 && !w.player.lose;
    }
    std::printf("boss: past the guard in %u of 512 tries\n", past);
    check(past > 20, "D335: the guard can be passed");
}

static void test_two_doors() {
    static const char* const yes = "-*1 E*1 -!*1";
    play("r10_two_doors", "S*24 E*24", 1);
    feed(g_ps, yes);
    check((g_ps.world.req[1].state & REQ_CANCEL) && sim_wall_at(g_ps.world, 9, 4), "D332: b shuts its own lane");
    feed(g_ps, "-*1 E*24 S*16 E*32");
    feed(g_ps, yes);
    check(sim_wall_at(g_ps.world, 7, 5) && !session_shut_in(g_ps.world), "D332: across, e shuts the crossing behind her");
    feed(g_ps, "-*1 E*16 N*40 -*2");
    check(g_ps.world.player.win, "D332: and the exit is reached");
    play("r10_two_doors", "S*40 E*24", 1);
    feed(g_ps, yes);
    feed(g_ps, "-*1 E*24 N*16 E*32");
    check(g_ps.req_open == 4, "D332: the upper lane's second door asks");
    feed(g_ps, yes);
    check(sim_wall_at(g_ps.world, 12, 4) && !session_shut_in(g_ps.world), "D332: it shuts the way ahead, and the short way is left");
    u32 won = 0, straight = 0;                        // the short way, an answer in a second
    for (u32 wait = 0; wait < 252; wait += 6) {
        char go[64];
        std::snprintf(go, sizeof go, "-*%u E*32 -*48 E*1 -!*1 -*1 E*64", wait + 1);
        play("r10_two_doors", go, 1);
        straight += g_ps.world.player.win;
        std::snprintf(go, sizeof go, "-*%u E*32 -*48 E*1 -!*1 -*1 E*16 S*8 -*120 N*8 E*48", wait + 1);
        play("r10_two_doors", go, 1);
        won += g_ps.world.player.win;
    }
    check(!straight && won >= 5, "D332: the short way needs the gap and the right moment");
}

// D333: a wall that comes down on a guard's way, at every moment of his walk and at every cell of it:
// he never stands in it, stays on his side, and does not jump.
static void test_patrol_wall() {
    play("r10_two_doors", "", 1);
    static World start = {};
    start = g_ps.world;
    u32 in_wall = 0, jumps = 0, crossed = 0, still = 0, idle = 0;
    for (u32 cell = 3; cell <= 12; cell++) {
        for (u32 when = 1; when <= 252; when += 3) {
            static World w = {};
            w = start;
            w.req[0].seal = cell | (1u << 16);
            InputLine none = {};
            for (u32 t = 0; t < when; t++) tick(w, none);
            i32 was = w.ent[0].x, wall = (i32)cell * 65536;
            verb_commit(w, V_REQUESTER_CANCEL, 0);
            i32 at = w.ent[0].x, side = at < wall ? -1 : 1, lo = at, hi = at;
            if (at - was > 65536 || was - at > 65536) jumps++;
            for (u32 t = 0; t < 300; t++) {
                i32 old = w.ent[0].x;
                tick(w, none);
                i32 x = w.ent[0].x, d = x - wall;
                if (d < 65536 && d > -65536) in_wall++;
                if ((d < 0 ? -1 : 1) != side) crossed++;
                if (x - old > 9400 || old - x > 9400) jumps++;     // his pace, 1/14 cell and the dwell's share
                if (x < lo) lo = x;
                if (x > hi) hi = x;
            }
            // his whole side is walked: from the wall to the end he had
            i32 a = side < 0 ? 3 * 65536 : wall + 65536, b = side < 0 ? wall - 65536 : 12 * 65536;
            if (a == b) still++;
            else if (lo != a || hi != b) idle++;
        }
    }
    check(!in_wall && !crossed, "D333: never in the wall, never past it");
    check(!jumps, "D333: he goes on from where he is, at his pace");
    check(!idle && still, "D333: he walks what is left, and stands where that is one cell");
}

// D329: a green gate she stepped back out of cuts her off, and the rewind undoes it.
static void test_shut_in() {
    play("r08_zigzag", "", 1);
    check(!session_shut_in(g_ps.world), "D329: not at the start");
    feed(g_ps, "E*16 S*8");
    check(g_ps.world.gate[0].count == 0 && !session_shut_in(g_ps.world), "D329: not while she stands in the gate");
    u32 t = g_ps.world.head.tick;
    feed(g_ps, "N*8");
    check(session_shut_in(g_ps.world), "D329: back out of the gate, the exit cannot be reached");
    check(session_rewind(g_ps, t) && !session_shut_in(g_ps.world), "D329: the rewind opens it again");
    play("r51_sema_intro", "", 1);
    check(!session_shut_in(g_ps.world), "D329: a gate with an exit pad does not count");
}

static void test_live_keys() {
    const char* R = "r01_corridor";
    for (u32 n = 0; n <= 11; n++) {                   // 0 = down and up within one tick
        char k[32], what[64];
        if (n) std::snprintf(k, sizeof k, "+E %u -E 40", n);
        else std::snprintf(k, sizeof k, "+E -E 40");
        std::snprintf(what, sizeof what, "D285: a tap of %u ticks is one cell", n);
        keys(R, k);
        check(kx() == 2 && g_ps.world.player.state == 0, what);
    }
    // D326: two arrows down are not a diagonal: the last one pressed goes as soon as its way is open.
    const char* G = "r02_gaps";
    auto at = [&](const char* k, u32 x, u32 y) { const PlayerRec& p = keys(G, k).world.player; return p.cell_x == x && p.cell_y == y && !p.lose; };
    check(at("50 +S 8 -S +E 10 +N 40", 5, 1), "D326: up pressed early, right still down: she turns in at the gap");
    check(at("50 +S 8 -S +E 32 +N 8", 5, 1), "D326: up pressed at the gap: she goes at once");
    check(at("50 +S 8 -S +E 10 +N 22 -N 20", 7, 2), "D326: up let go before the gap: she walks on");
    check(at("50 +S 8 -S +N 8 +S 8 -S -N 1", 1, 2), "D326: down over up: the last one wins");
    check(keys(R, "+E 14 -E 40").world.player.cell_x == 3, "D285: nearly into the next cell, she goes on");
    keys(R, "+E 24 -E 1");
    check(kx() == 4, "D285: holding walks a cell in 8 ticks");
    // D327: let go is stop. She never ends more than half a step from where she was.
    for (u32 n = 9; n <= 40; n++) {
        char k[32], what[64];
        std::snprintf(k, sizeof k, "+E %u -E 4", n);
        std::snprintf(what, sizeof what, "D327: right let go after %u ticks: at rest in 4", n);
        keys(R, k);
        check(kx() == 1 + (n + 4) / 8 && g_ps.world.player.state == 0, what);
    }
    keys(R, "+E 2 -E 2 +E 2 -E 40");
    check(kx() == 2, "D327: a tap within a step does not wait when all keys are up");
    keys(R, "+E 2 -E 8 +E 2 -E 8 +E 2 -E 8");
    check(kx() == 4, "D327: three taps, each after the last step, are three cells");
    check(at("50 +S 8 -S +E 27 +N 2 -N 12", 5, 1), "D327: up tapped just before the gap, right still down: she turns in");
    keys(R, "+W 3 -W +E 2 -E 40");
    check(kx() == 2, "D285: a tap at a wall does not eat the next");
    keys(R, "+E 24 -E 40 +W 2 -W 40");
    check(kx() == 3, "D285: a tap back is one cell back");
    keys(R, "+E 2");
    session_quiet(g_ps);
    keys(0, "40");
    check(kx() == 2 && g_ps.world.player.state == 0, "D285: a menu opened in a step: the step ends, no more");
    keys(R, "+E 20 -E +E -E +E -E");
    session_restart(g_ps, g_pbin);
    keys(0, "20");
    check(kx() == 1, "D285: taps do not reach into the next room");
    check(keys(R, "+! -! 1").world.player.jump_timer != 0, "D285: a fire tap within a tick jumps");

    // D307: the block is at 4; she walks up to it and stands at 3.
    const char* B = "r03_block";
    keys(B, "+E 30 -E 10");
    check(kx() == 3, "D307: a block stops her");
    keys(0, "+! 4 -! 40");
    check(kx() == 5 && g_ps.world.player.state == 0, "D307: fire alone carries her over the block, and no further");
    keys(0, "+! 4 -! 40");
    check(kx() == 5, "D307: a jump with nothing before her is on the spot");
    keys(0, "+W 2 -W 10 +! 4 -! 40");
    check(kx() == 3, "D307: and back over it");
    for (u32 n = 0; n <= 40; n += 5) {
        char k[64], what[64];
        std::snprintf(k, sizeof k, "+E 30 -E 10 +! 2 -! %u +E 60", n + 1);
        std::snprintf(what, sizeof what, "D307: fire, then right %u ticks later", n);
        keys(B, k);
        check(g_ps.world.player.win == 1, what);
    }
    keys(B, "+E 30 -E 10 +W 2 -W 20 +! 2 -! 40");
    check(kx() == 2, "D307: turned away from the block she stays");
    keys(B, "+E 30 -E 10 +! 2 -!");
    check(session_rewind(g_ps, g_ps.world.head.tick), "D307: a rewind in the jump");
    keys(0, "40");
    check(kx() == 3, "D307: does not go on with it");

    keys("r10_requester", "+E 24 1");
    check(g_ps.req_open == 1 && g_ps.req_sel == 0, "D285: walking in leaves the dialog on Retry");
    keys("r10_requester", "+E 23 -E +W -W +E -E 40");
    check(g_ps.req_open == 1 && g_ps.req_sel == 0, "D285: nor do taps left over from the walk");
    keys(0, "+E 1 -E 5");
    check(g_ps.req_sel == 1, "D285: a tap in the dialog picks Cancel");
    keys(0, "+W -W 5");
    check(g_ps.req_sel == 0, "D285: also within one tick");
}

int main() {
    test_live_keys();
    test_shut_in();
    test_boss();
    test_two_doors();
    test_patrol_wall();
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

    // --- M3v (D230): the lock-room recording ---------------------------------
    // In a lock room a fire press is a tap the clone replays, not a commit;
    // the recording ends on a half-second hold (the hold itself cut from the
    // record) or on the cap, and the fork hold still down at the opening is
    // recorded with fire = 0 (D227).
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_lock_room(s, &bin);
        check((s.world.head.flags & WF_LOCKS) != 0, "the lock room carries WF_LOCKS");
        check(s.world.gate[0].kind == G_MUTEX && s.world.pad[2].kind == K_PEDESTAL,
              "m1 is linked to pedestal A");
        // the tap is recorded and leaves the recording open
        hold_fire(s, d, 25);                            // the recording opens
        check(session_recording(s), "the hold opens the recording in a lock room");
        hold_dir(s, d, DIR_E, 3 * TICKS_PER_CELL);      // (1,2) -> (4,2)
        hold_dir(s, d, DIR_N, TICKS_PER_CELL);          // (4,2) -> (4,1) = A
        tap_fire(s, d);                                // the pedestal tap
        check(session_recording(s), "the pedestal tap leaves the recording open");
        u32 len = session_fork_len(s);
        u32 fires = 0;
        for (u32 k = 0; k < len; k++) {
            if (s.store.fork[0].input[k][1] & 1u) fires++;
        }
        check(fires == 1, "the tap's fire line is in the record, and nothing else");
        hold_fire(s, d, 25);                            // the closing hold commits
        check(!session_recording(s), "the closing hold commits the recording");
        check(s.world.clone[0].active == 1, "the clone spawned from the record");
        check(s.world.clone[0].length == len, "the clone carries the record's length");
        // the clone replays the thread, takes pedestal A, and the door opens
        for (u32 i = 0; i < 40; i++) step(s, d);
        check(s.world.pad[2].state == 2, "the clone takes pedestal A");
        check(s.world.gate[0].holders == 1, "the clone's lock opens its door");
        hash_case("lock_record", s.world);
    }

    // --- the hold ends the recording (D227 rules 3 and 5) --------------------
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_lock_room(s, &bin);
        hold_fire(s, d, 25);
        check(session_recording(s), "the recording is open");
        hold_dir(s, d, DIR_E, TICKS_PER_CELL);          // one cell of thread
        u32 before = session_fork_len(s);
        drv_fire(d, true);
        for (u32 i = 0; i < 24; i++) step(s, d);
        check(session_recording(s), "24 fire lines leave the recording open");
        check(session_fork_len(s) == before + 24, "the hold's lines are recorded so far");
        step(s, d);                                    // the 25th closes it
        check(!session_recording(s), "the 25th fire line closes the recording");
        check(s.joins == 1, "the hold committed exactly one join");
        check(s.world.clone[0].length == before,
              "the record's length is the length before the hold");
        check(s.ring.fork_len[0] == before, "the ring's count is cut with it");
        for (u32 i = 0; i < 40; i++) step(s, d);       // fire still down
        check(!session_recording(s),
              "the hold that ended a recording opens no next one");
        check(s.fire_spent == 1, "fire_spent is set while the hold is down");
        drv_fire(d, false);
        step(s, d);
        check(s.fire_spent == 0, "the first release clears fire_spent");
        hold_fire(s, d, 25);
        check(session_recording(s), "after a release a 25-tick hold does open one");
        check(s.fork_slot == 1, "the second recording takes the next free slot");
    }

    // --- the opening hold is not a press (D227 rule 2) -----------------------
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_lock_room(s, &bin);
        // fork while standing on nothing: the spawn cell carries no pedestal.
        // The fire stays down through the opening — the hold that opened the
        // recording is still down when it opens.
        drv_fire(d, true);
        for (u32 i = 0; i < 25; i++) step(s, d);       // the hold: opens on the 25th
        check(session_recording(s), "the recording is open");
        for (u32 i = 0; i < 10; i++) step(s, d);       // fire kept down
        bool clean = session_fork_len(s) == 10;
        for (u32 k = 0; k < session_fork_len(s); k++) {
            if (s.store.fork[0].input[k][1] & 1u) clean = false;
        }
        check(clean, "the opening hold's lines are recorded with fire 0");
        drv_fire(d, false);
        step(s, d);                                    // the release line
        hold_fire(s, d, 25);                           // the closing hold commits
        check(!session_recording(s), "the recording closed");
        for (u32 i = 0; i < 15; i++) step(s, d);       // the clone replays
        check(s.world.clone[0].cursor == s.world.clone[0].length,
              "the clone replayed its whole record");
        check(s.world.pad[2].state == 0 && s.world.pad[3].state == 0,
              "the clone presses nothing");
    }

    // --- the limits (one test at each) ---------------------------------------
    {
        // the 500-line cap still commits by itself in a lock room, also when
        // fire is down at the cap
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_lock_room(s, &bin);
        hold_fire(s, d, 25);                           // opens; the release line
        check(session_recording(s), "the recording is open");
        for (u32 i = 0; i < 249; i++) tap_fire(s, d);  // 498 lines, no run of 25
        check(session_fork_len(s) == 499, "499 lines so far");
        drv_fire(d, true);
        step(s, d);                                    // the 500th, fire down
        check(!session_recording(s), "the 500-line cap commits by itself in a lock room");
        check(s.joins == 1, "the cap produced exactly one join");
        check(s.fire_spent == 1, "fire is down at the cap: fire_spent is set");
        check(s.world.clone[0].length == FORK_TICKS, "the clone carries the full record");
    }
    {
        // with 16 active clones a further fork is refused and no clone's
        // record or cell changes
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_lock_room(s, &bin);
        for (u32 i = 0; i < MAX_CLONES; i++) {
            hold_fire(s, d, 25);                       // opens; the release line is all of it
            hold_fire(s, d, 25);                       // the closing hold commits
        }
        check(s.joins == 16, "16 one-line clones joined");
        for (u32 i = 0; i < 3; i++) step(s, d);        // the last clone settles
        u32 active = 0;
        for (u32 i = 0; i < MAX_CLONES; i++) {
            if (s.world.clone[i].active) active++;
        }
        check(active == 16, "16 clones are alive");
        struct Cap { u32 active, state, cursor, length, cx, cy, flen; };
        Cap cap[MAX_CLONES];
        for (u32 i = 0; i < MAX_CLONES; i++) {
            const CloneRec& c = s.world.clone[i];
            cap[i] = { c.active, c.state, c.cursor, c.length, c.cur_x, c.cur_y,
                       s.ring.fork_len[i] };
        }
        hold_fire(s, d, 25);                           // the 17th fork gesture
        check(!session_recording(s), "a further fork is refused with 16 active clones");
        bool same = true;
        for (u32 i = 0; i < MAX_CLONES; i++) {
            const CloneRec& c = s.world.clone[i];
            if (c.active != cap[i].active || c.state != cap[i].state ||
                c.cursor != cap[i].cursor || c.length != cap[i].length ||
                c.cur_x != cap[i].cx || c.cur_y != cap[i].cy ||
                s.ring.fork_len[i] != cap[i].flen) same = false;
        }
        check(same, "no clone's record or cell changes");
    }

    // --- a rewind before the fork discards the lock-room recording -----------
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_lock_room(s, &bin);
        for (u32 i = 0; i < 30; i++) step(s, d);       // a keyframe at tick 25
        TickId target = s.world.head.tick;             // before the fork gesture
        hold_fire(s, d, 25);
        check(session_recording(s), "the recording is open");
        hold_dir(s, d, DIR_E, TICKS_PER_CELL);         // some recorded content
        check(session_rewind(s, target), "the rewind before the fork succeeds");
        check(!session_recording(s), "the rewind discards the lock-room recording");
        check(s.ring.fork_live[0] == 0, "the ring's recording flag is closed too");
        drv_fire(d, true);
        for (u32 i = 0; i < 25; i++) step(s, d);       // the fresh hold opens
        check(session_recording(s), "a fresh recording opens after the rewind");
        check(s.rec_armed == 0, "the fresh recording starts unarmed");
        check(s.rec_hold == 0, "the fresh recording starts with no fire run");
    }

    // --- a played two-clone deadlock (D228 + D222) ---------------------------
    // Clone 0 is recorded to take A (4,1), wait, walk to B (4,3) and tap;
    // clone 1 to take B, wait, walk to A and tap. Both clones are alive in
    // slots 0 and 1 at once; the waits close the cycle.
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_lock_room(s, &bin);
        // clone 0: take A, wait, walk to B, tap
        hold_fire(s, d, 25);
        check(session_recording(s), "the first fork opens");
        hold_dir(s, d, DIR_E, 3 * TICKS_PER_CELL);     // (1,2) -> (4,2)
        hold_dir(s, d, DIR_N, TICKS_PER_CELL);         // (4,2) -> (4,1) = A
        tap_fire(s, d);                                // take A
        for (u32 i = 0; i < 40; i++) step(s, d);       // wait: clone 1 takes B
        hold_dir(s, d, DIR_S, 2 * TICKS_PER_CELL);     // (4,1) -> (4,3) = B
        tap_fire(s, d);                                // tap B: clone 1 holds it
        hold_fire(s, d, 25);                           // the closing hold commits
        check(!session_recording(s), "the first clone committed");
        check(s.fork_slot == SESSION_NO_SLOT, "no recording is open");
        // clone 1: take B, wait, walk to A, tap
        hold_fire(s, d, 25);
        check(session_recording(s), "the second fork opens beside the first");
        check(s.fork_slot == 1, "the second clone takes slot 1 (D228)");
        hold_dir(s, d, DIR_E, 3 * TICKS_PER_CELL);     // (1,2) -> (4,2)
        hold_dir(s, d, DIR_S, TICKS_PER_CELL);         // (4,2) -> (4,3) = B
        tap_fire(s, d);                                // take B
        for (u32 i = 0; i < 40; i++) step(s, d);       // wait: clone 0 holds A
        hold_dir(s, d, DIR_N, 2 * TICKS_PER_CELL);     // (4,3) -> (4,1) = A
        tap_fire(s, d);                                // tap A: clone 0 holds it
        hold_fire(s, d, 25);                           // the closing hold commits
        check(s.world.clone[0].active && s.world.clone[1].active,
              "both clones are alive at once");
        bool dead = false;
        for (u32 i = 0; i < 200 && !dead; i++) {
            step(s, d);
            dead = lock_deadlock(s.world) != 0;
        }
        check(dead, "the two clones deadlock within 200 idle ticks");
        check(s.world.clone[0].active && s.world.clone[1].active,
              "both clones are still alive in the deadlock");
        LockWait w[4];
        u32 n = lock_waits(s.world, w, 4);
        check(n == 2, "two waiters");
        check(n == 2 && w[0].waiter == 2 && w[0].gate == 1 && w[0].holder == 3 &&
                      w[1].waiter == 3 && w[1].gate == 0 && w[1].holder == 2,
              "lock_waits returns {2,1,3} and {3,0,2}");
        u32 cur0 = s.world.clone[0].cursor;
        u32 cur1 = s.world.clone[1].cursor;
        for (u32 i = 0; i < 100; i++) step(s, d);
        check(s.world.clone[0].cursor == cur0 && s.world.clone[1].cursor == cur1,
              "100 more ticks change neither cursor");
        hash_case("lock_deadlock", s.world);
    }

    // --- lock order avoids the deadlock --------------------------------------
    // The same two clones, both taking A before B and both returning B then
    // A (a tap only reaches the pedestal the clone stands on, so each thread
    // walks back to A to return it): only one clone can ever be waiting, and
    // its holder never waits, so the wait-for graph has no cycle on any tick.
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_lock_room(s, &bin);
        // clone 0: take A, take B, return B, walk back, return A
        hold_fire(s, d, 25);
        hold_dir(s, d, DIR_E, 3 * TICKS_PER_CELL);     // (1,2) -> (4,2)
        hold_dir(s, d, DIR_N, TICKS_PER_CELL);         // (4,2) -> (4,1) = A
        tap_fire(s, d);                                // take A
        hold_dir(s, d, DIR_S, 2 * TICKS_PER_CELL);     // (4,1) -> (4,3) = B
        tap_fire(s, d);                                // take B
        tap_fire(s, d);                                // return B
        hold_dir(s, d, DIR_N, 2 * TICKS_PER_CELL);     // (4,3) -> (4,1) = A
        tap_fire(s, d);                                // return A
        hold_fire(s, d, 25);                           // the closing hold commits
        check(s.world.clone[0].active == 1, "clone 0 spawned");
        // clone 1: the same order; its tap on A waits for clone 0's return
        hold_fire(s, d, 25);
        check(s.fork_slot == 1, "clone 1 takes slot 1");
        hold_dir(s, d, DIR_E, 3 * TICKS_PER_CELL);     // (1,2) -> (4,2)
        hold_dir(s, d, DIR_N, TICKS_PER_CELL);         // (4,2) -> (4,1) = A
        tap_fire(s, d);                                // A: clone 0's, or free
        hold_dir(s, d, DIR_S, 2 * TICKS_PER_CELL);     // (4,1) -> (4,3) = B
        tap_fire(s, d);                                // take B
        tap_fire(s, d);                                // return B
        hold_dir(s, d, DIR_N, 2 * TICKS_PER_CELL);     // (4,3) -> (4,1) = A
        tap_fire(s, d);                                // return A
        hold_fire(s, d, 25);                           // the closing hold commits
        check(s.world.clone[1].active == 1, "clone 1 spawned");
        bool ever_dead = false;
        for (u32 i = 0; i < 400; i++) {
            step(s, d);
            if (lock_deadlock(s.world)) { ever_dead = true; break; }
        }
        check(!ever_dead, "the ordered clones never deadlock");
        check(s.world.pad[2].state == 0 && s.world.pad[3].state == 0,
              "both locks are free at the end");
        hash_case("lock_order", s.world);
    }

    // --- other rooms are unchanged: in r43 a fire press still commits --------
    {
        Session s;
        Drv d;
        session_init(s);
        drv_init(d);
        RoomBin bin;
        load_room(s, R43, &bin);
        walk_to_fork_spot(s, d);
        hold_fire(s, d, 25);
        check(session_recording(s), "the recording opens in r43");
        record_cell(s, d, DIR_E);
        tap_fire(s, d);                                // the press edge
        check(!session_recording(s),
              "in r43 a fire press during a recording still commits on that press");
        check(s.joins == 1, "the press produced the join");
        check(s.world.clone[0].active == 1, "the clone spawned");
    }

    test_play_wins();
    test_play_fire();
    test_play_dialog();
    test_play_restart();
    test_semaphore();
    test_join_count();
    test_rewind_joins();

    std::printf("t-session checks=%d fails=%d\n", g_checks, g_fail);
    if (g_fail) { std::printf("FAIL t-session\n"); return 1; }
    std::printf("PASS t-session\n");
    return 0;
}