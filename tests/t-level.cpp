// t-level — the room-format gates in one binary: kitty-cc validation (with
// the design's three negative examples and their exact Guru lines), the
// solver on all 12 greybox rooms (H3), the known-bad rooms (walled goal,
// verb-shortcut) and the H2 replay round-trip: a solved room's log replayed
// through kitty-hash must reproduce the solver's hash.
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "sim_types.h"
#include "room_parse.h"
#include "solve.h"
#include "goalfield.h"

static int g_fail = 0;
static int g_checks = 0;

// F4 known-bad: a planted heuristic that overestimates (twice the field).
static u32 h_planted_over(const GoalField& f, u32 x, u32 y) {
    u32 t = goalfield_ticks(f, x, y);
    return t == GF_NO_BOUND ? t : t * 2;
}

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

// Capture a Guru line: room_parse_file prints to stderr, so this reads the
// fixtures through a child process is overkill — instead the negative rooms
// are checked for a clean parse refusal here and their exact lines are
// asserted in the lane gates (s-cc.sh). What this test pins: every bad room
// is refused, and every good room compiles, loads and solves.
static bool parses(const char* path) {
    RoomSource src;
    return room_parse_file(path, &src);
}

// D99 case name: the room basename without its extension, fixed order.
static const char* case_name_of(const char* path) {
    static char name[64];
    const char* base = path;
    for (const char* p = path; *p; p++) if (*p == '/') base = p + 1;
    size_t n = 0;
    for (const char* p = base; *p && *p != '.' && n + 1 < sizeof name; p++) name[n++] = *p;
    name[n] = 0;
    return name;
}

int main() {
    // --- good rooms: parse, compile, load, replay ---------------------------
    static const char* good[] = {
        "tests/rooms/r01_corridor.room", "tests/rooms/r02_detour.room",
        "tests/rooms/r03_block.room", "tests/rooms/r04_patrol.room",
        "tests/rooms/r05_two_patrols.room", "tests/rooms/r06_forbid.room",
        "tests/rooms/r07_sema.room", "tests/rooms/r08_sema_series.room",
        "tests/rooms/r09_mutex.room", "tests/rooms/r10_requester.room",
        "tests/rooms/r11_forbid_long.room", "tests/rooms/r12_mixed.room",
    };
    const u32 good_n = sizeof good / sizeof good[0];
    for (u32 i = 0; i < good_n; i++) {
        check(parses(good[i]), good[i]);
        RoomBin rb;
        bool compiled = room_compile_file(good[i], &rb, 0);
        check(compiled, "a known-good room compiles");
        if (!compiled) continue;
        Levels lv;
        lv_load_room(lv, &rb, sizeof rb);
        check(lv.loaded && lv.crc_ok, "compiled room loads with a valid checksum");
        // a corrupted copy must fail its load check (known-bad: flipped crc)
        RoomBin bad = rb;
        bad.grid[0] = (u8)(bad.grid[0] ^ 0x01u);
        Levels lv2;
        lv_load_room(lv2, &bad, sizeof bad);
        check(!lv2.loaded, "a flipped content byte fails the checksum");
    }

    // --- solver: every room solvable within par, no verb-shortcut -----------
    for (u32 i = 0; i < good_n; i++) {
        SolveResult r;
        std::memset(&r, 0, sizeof r);
        bool solved = solve_room_file(good[i], 500000, 0, &r);
        check(solved, "the solver runs on a known-good room");
        if (!solved) continue;
        bool ok = r.found && !r.exhausted;
        check(ok, "solver terminates with a proven minimum");
        if (!ok) continue;
        RoomBin rb;
        room_compile_file(good[i], &rb, 0);
        check(r.ticks <= rb.par, "min_ticks within par");
        check(r.verbs >= rb.par_verbs, "no verb-shortcut below par");
    }

    // --- F4: the goal-distance field is a PAR lower bound ----------------------
    static GoalField field;
    for (u32 i = 0; i < good_n; i++) {
        RoomBin rb;
        if (!room_compile_file(good[i], &rb, 0)) continue;
        u32 bound = goalfield_room_bound(rb, &field);
        check(bound != GF_NO_BOUND, "a known-good room's WIN is reachable in the goal field");
        check(bound <= rb.par, "a known-good room's PAR meets the goal-distance bound");
    }
    {
        RoomBin rb;
        bool compiled = room_compile_file("tests/rooms-bad/bad_par_below_bound.room", &rb, 0);
        check(compiled, "the PAR-below-bound room parses");
        u32 bound = compiled ? goalfield_room_bound(rb, &field) : 0;
        check(compiled && bound == 40 && rb.par < bound,
              "a PAR below the goal-distance bound is flagged (known-bad)");
        compiled = room_compile_file("tests/rooms-bad/bad_walled_goal.room", &rb, 0);
        check(compiled && goalfield_room_bound(rb, &field) == GF_NO_BOUND,
              "a walled-off WIN has no goal-distance bound (known-bad)");
    }

    // --- D314: the floppy is read, stays out of the RoomBin, and lies on floor -
    {
        static RoomSource src;
        check(room_parse_file("tests/rooms/r11_forbid_long.room", &src) && src.disk && src.disk_x == 12 && src.disk_y == 4,
              "D314: r11 has the floppy at 12,4");
        RoomBin with, without;
        room_compile(src, &with, 0);
        src.disk = false; src.disk_x = src.disk_y = 0;
        room_compile(src, &without, 0);
        check(std::memcmp(&with, &without, sizeof with) == 0, "D314: the RoomBin does not know it");
        check(room_parse_file("tests/rooms/r01_corridor.room", &src) && !src.disk, "D314: r01 has none");
        check(!room_parse_file("tests/rooms-bad/bad_disk_on_wall.room", &src), "D314: not in a wall");
    }

    // --- D323: room 2 is won by walking alone, also a little early or late; not without waiting -
    static const u8 GAPS[][2] = { { 0, 52 }, { 4, 8 }, { 2, 64 }, { 1, 8 }, { 0, 84 }, { 4, 8 }, { 2, 40 },
                                  { 4, 24 }, { 8, 64 }, { 1, 8 }, { 0, 55 }, { 4, 8 }, { 8, 40 } };   // N 1, E 2, S 4, W 8
    // D328: room 7 the same way; a green gap that was used once is shut.
    static const u8 PASS[][2] = {
        { 0, 164 }, { 4, 8 }, { 2, 32 }, { 1, 8 }, { 0, 176 }, { 4, 8 }, { 2, 8 },
        { 0, 2 }, { 2, 8 }, { 0, 3 }, { 2, 8 }, { 0, 2 }, { 2, 8 }, { 0, 3 },
        { 1, 8 }, { 0, 151 }, { 4, 8 }, { 2, 24 }, { 1, 8 } };
    static const u8 TWICE[][2] = {
        { 0, 164 }, { 4, 8 }, { 2, 32 }, { 1, 8 }, { 0, 176 }, { 4, 8 }, { 1, 9 } };
    static const u8 ZIGZAG[][2] = {   // D329: room 8
        { 0, 200 }, { 2, 16 }, { 4, 16 }, { 2, 8 }, { 0, 1 }, { 2, 8 }, { 0, 1 },
        { 2, 8 }, { 0, 1 }, { 2, 8 }, { 0, 1 }, { 2, 8 }, { 0, 1 }, { 1, 8 },
        { 0, 102 }, { 1, 8 }, { 2, 40 }, { 4, 16 }, { 2, 8 } };
    {
        RoomBin rb;
        static Levels lv;
        auto go = [&](const u8 (*route)[2], u32 steps, u32 early, u32 late, bool waits) {
            lv_load_room(lv, &rb, sizeof rb);
            lv_world_from_room(lv.world, rb);
            for (u32 i = 0; i < steps; i++) {
                u32 n = route[i][0] || waits ? route[i][1] : 0u;
                if (i == 0) n = n + late - (n ? early : 0u);
                InputLine l = {};
                l.dir = route[i][0];
                for (u32 k = 0; k < n && !lv.world.player.win && !lv.world.player.lose; k++) tick(lv.world, l);
            }
            return lv.world.player.win && !lv.world.player.lose;
        };
        auto walk = [&](u32 early, u32 late, bool waits) { return go(GAPS, 13, early, late, waits); };
        check(room_compile_file("tests/rooms/r02_gaps.room", &rb, 0), "D323: r02_gaps compiles");
        check(walk(0, 0, true) && walk(20, 0, true) && walk(0, 28, true), "D323: r02_gaps is won by walking, with time to spare");
        check(!walk(0, 0, false), "D323: r02_gaps is not won without waiting");
        check(room_compile_file("tests/rooms/r07_one_pass.room", &rb, 0), "D328: r07_one_pass compiles");
        check(go(PASS, 19, 0, 0, true) && go(PASS, 19, 24, 0, true) && go(PASS, 19, 0, 24, true), "D328: room 7 is won by walking, with time to spare");
        check(!go(PASS, 19, 0, 0, false), "D328: room 7 is not won without waiting");
        go(TWICE, 7, 0, 0, true);
        check(!lv.world.player.lose && lv.world.player.cell_y == 2 && lv.world.gate[0].count == 0 && lv.world.gate[1].count == 1, "D328: a green gap lets her in once");
        check(room_compile_file("tests/rooms/r08_zigzag.room", &rb, 0), "D329: r08_zigzag compiles");
        check(go(ZIGZAG, 19, 0, 0, true) && go(ZIGZAG, 19, 18, 0, true) && go(ZIGZAG, 19, 0, 18, true), "D329: room 8 is won by walking, with time to spare");
        check(!go(ZIGZAG, 19, 0, 0, false), "D329: room 8 is not won without waiting");
    }

    // --- known-bad: the walled-off goal reports unsolvable -------------------
    {
        SolveResult r;
        std::memset(&r, 0, sizeof r);
        bool ok = solve_room_file("tests/rooms-bad/bad_walled_goal.room",
                                  500000, 0, &r);
        check(ok && !r.found && !r.exhausted,
              "the walled-off goal is reported unsolvable, not hung");
    }

    // --- known-bad: the verb-shortcut is reported -----------------------------
    {
        SolveResult r;
        std::memset(&r, 0, sizeof r);
        solve_room_file("tests/rooms-bad/bad_cheese.room", 500000, 0, &r);
        RoomBin rb;
        room_compile_file("tests/rooms-bad/bad_cheese.room", &rb, 0);
        bool cheese = r.found && !r.exhausted && r.verbs < rb.par_verbs;
        check(cheese, "the verb-shortcut below par is reported");
    }

    // --- H2 round-trip: the solver's log replays to the solver's hash --------
    for (u32 i = 0; i < good_n; i++) {
        SolveResult r;
        std::memset(&r, 0, sizeof r);
        u64 hash = 0;
        const char* log = "build/tests/t-level.replay.log";
        // a known-good room must solve and write its log: a skip here once hid
        // all 12 level.replay cases on AROS (no build/tests under the CWD)
        bool logged = solve_room_log(good[i], 500000, 0, &r, log, &hash);
        check(logged, "the solver writes a replayable log");
        if (!logged) continue;
        check(r.found && !r.exhausted, "the solved room has a replayable log");
        if (!r.found) continue;
        // replay the log through the same path kitty-hash uses
        RoomBin rb;
        room_compile_file(good[i], &rb, 0);
        Levels lv;
        lv_load_room(lv, &rb, sizeof rb);
        check(lv.loaded, "the solved room loads for its replay");
        if (!lv.loaded) continue;
        lv_world_from_room(lv.world, rb);
        std::FILE* f = std::fopen(log, "rb");
        if (!f) { check(false, "the replay log exists"); continue; }
        u32 verbs = 0;
        bool dead = false;
        for (;;) {
            u8 rec[4];
            if (std::fread(rec, 1, 4, f) != 4) break;
            InputLine l;
            l.dir = rec[0];
            l.fire = rec[1];
            tick(lv.world, l);
            if (rec[2] && rec[2] != V_JUMP) verbs++;   // jumps are taps, not commits
            if (rec[2]) verb_commit(lv.world, (VerbId)rec[2], rec[3]);
            if (lv.world.player.win || lv.world.player.lose) { dead = lv.world.player.lose; break; }
        }
        std::fclose(f);
        // F4: the heuristic never overestimates along the proven solution, and
        // a planted overestimating heuristic fails the same check
        {
            static u8 recs[4u * 8192u];
            std::FILE* g = std::fopen(log, "rb");
            u32 n = g ? (u32)(std::fread(recs, 1, sizeof recs, g) / 4u) : 0u;
            if (g) std::fclose(g);
            goalfield_room_bound(rb, &field);
            check(n > 0 && goalfield_check_log(rb, field, goalfield_ticks, recs, n) == 0,
                  "the goal-field heuristic never overestimates on the solution");
            check(n > 0 && goalfield_check_log(rb, field, h_planted_over, recs, n) != 0,
                  "a planted overestimating heuristic fails the check (known-bad)");
        }
        HashState h;
        hash_state(lv.world, &h);
        check(!dead, "the replay log finishes without dying");
        check(lv.world.player.win == 1, "the replay log wins the room");
        check(h.fnv == hash, "the replayed hash matches the solver's hash");
        check(verbs == r.verbs, "the replayed verb count matches");
        std::printf("HASH level.replay.%s %016llx\n", case_name_of(good[i]), (unsigned long long)h.fnv);
    }

    // --- D100 known-bad: uninitialised padding must reach the hash -------------
    // World is all-u32, so there is no compiler padding — but its reserved
    // fields are still hashed, and a hash that skipped them could not tell a
    // zeroed world from one carrying garbage. This case fails if serialize/
    // hash_state ever narrows to the used fields.
    {
        RoomBin rb;
        room_compile_file("tests/rooms/r01_corridor.room", &rb, 0);
        Levels lv;
        lv_load_room(lv, &rb, sizeof rb);
        lv_world_from_room(lv.world, rb);
        HashState clean;
        hash_state(lv.world, &clean);
        World dirty = lv.world;
        for (u32 i = 0; i < MAX_PADS; i++) dirty.pad[i].state = 0xDEADBEEFu;   // reserved
        for (u32 i = 0; i < 16; i++) dirty.hold[i] = 0x12345678u;              // reserved
        HashState dirtied;
        hash_state(dirty, &dirtied);
        check(clean.fnv != dirtied.fnv,
              "the hash covers the reserved fields (uninitialised padding reaches it)");
    }

    std::printf("t-level checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-level\n" : "PASS t-level\n");
    return g_fail ? 1 : 0;
}