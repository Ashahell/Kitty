// t-snapshot — H1/H2 tests for the snapshot ring, rewind replay and FORK
// records. The known-bad input is a log with one flipped bit [C23].
#include <cstdio>
#include <cstring>
#include "platform.h"
#include "sim_types.h"

static int g_fail = 0;
static int g_checks = 0;

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

static void room_border(World& w, u32 wd, u32 ht) {
    std::memset(&w, 0, sizeof w);
    for (u32 x = 0; x < wd; x++) { sim_wall_set(w, x, 0, true); sim_wall_set(w, x, ht - 1, true); }
    for (u32 y = 0; y < ht; y++) { sim_wall_set(w, 0, y, true); sim_wall_set(w, wd - 1, y, true); }
    w.pad[0].kind = K_GOAL;
    w.pad[0].x = wd - 2;
    w.pad[0].y = ht - 2;
    w.player.cell_x = 1;
    w.player.cell_y = 1;
}

static InputLine line_zero() {
    InputLine l;
    l.dir = 0;
    l.fire = 0;
    return l;
}

// Drive n ticks: each tick logs its line and takes a keyframe every period.
static void drive(SnapRing& r, World& w, u32 n, u32 period, u32 start_tick) {
    for (u32 i = 0; i < n; i++) {
        InputLine in;
        in.dir = DIR_E;
        in.fire = 0;
        snap_log_input(r, in);
        tick(w, in);
        if (w.head.tick % period == 0) keyframe(r, w);
    }
    (void)start_tick;
}

int main() {
    SnapStore store;
    SnapRing ring;
    snap_ring_init(ring, store);
    check(ring.log_cap == SIM_LOG_TICKS, "ring wiring: log capacity");
    check(ring.period == 25, "ring wiring: keyframe period 25");

    // --- keyframes land on their period ------------------------------------
    {
        World w;
        room_border(w, 12, 8);
        drive(ring, w, 100, 25, 0);
        check(ring.keyframes == 4, "four keyframes in 100 ticks");
        check(ring.tick_of[3] == 100, "the newest keyframe is at tick 100");
        check(ring.tick_of[0] == 25, "the oldest keyframe is at tick 25");
    }

    // --- rewind replays to an identical hash --------------------------------
    {
        SnapStore s2;
        SnapRing r2;
        snap_ring_init(r2, s2);
        World w;
        room_border(w, 12, 8);
        drive(r2, w, 100, 25, 0);
        HashState at60;
        // recompute the state at tick 60 from scratch: a fresh world, same log
        World fresh;
        room_border(fresh, 12, 8);
        for (TickId t = 0; t < 60; t++) {
            InputLine in;
            in.dir = DIR_E;
            in.fire = 0;
            tick(fresh, in);
        }
        hash_state(fresh, &at60);
        World back;
        bool ok = restore_to_tick(r2, 60, back);
        HashState hb;
        hash_state(back, &hb);
        check(ok, "restore_to_tick(60) succeeds");
        check(back.head.tick == 60, "the restored world is at tick 60");
        check(hb.fnv == at60.fnv, "rewind replay reproduces the exact hash");
        check(back.player.cell_x == fresh.player.cell_x,
              "the player position agrees after rewind");
    }

    // --- H2 known-bad: one flipped bit in the log must move the hash ---------
    {
        SnapStore s3;
        SnapRing r3;
        snap_ring_init(r3, s3);
        World w;
        room_border(w, 12, 8);
        drive(r3, w, 100, 25, 0);
        World good;
        restore_to_tick(r3, 60, good);
        HashState hg;
        hash_state(good, &hg);
        s3.log[55].dir = (u8)(s3.log[55].dir ^ 0x01u);   // one flipped bit
        World bad;
        restore_to_tick(r3, 60, bad);
        HashState hbad;
        hash_state(bad, &hbad);
        check(hg.fnv != hbad.fnv, "a flipped log bit fails the synctest");
    }

    // --- the ring wraps at 19 keyframes --------------------------------------
    {
        SnapStore s4;
        SnapRing r4;
        snap_ring_init(r4, s4);
        World w;
        room_border(w, 12, 8);
        drive(r4, w, 500, 25, 0);
        check(r4.keyframes == 20, "20 keyframes are tracked");
        u32 n = r4.keyframes < RING_KEYFRAMES ? r4.keyframes : RING_KEYFRAMES;
        TickId oldest = r4.tick_of[0];
        for (u32 i = 1; i < n; i++) if (r4.tick_of[i] < oldest) oldest = r4.tick_of[i];
        check(oldest == 50, "the ring keeps the newest 19 (oldest is tick 50)");
        World old_back;
        bool ok = restore_to_tick(r4, 30, old_back);
        check(!ok, "a rewind past the window fails");
        check(old_back.head.tick == 50, "and clamps to the oldest keyframe");
    }

    // --- the dense log rolls off: a rewind past 512 ticks replays the right lines
    // and a rewind truncates the abandoned future (keyframes and log lines).
    {
        static SnapStore s7;
        static World hist[720];
        SnapRing r7;
        snap_ring_init(r7, s7);
        static const u8 dirs[4] = { DIR_N, DIR_E, DIR_S, DIR_W };
        World w;
        room_border(w, 40, 40);
        w.player.cell_x = 20;
        w.player.cell_y = 20;
        for (u32 t = 0; t < 700; t++) {
            hist[t] = w;
            InputLine in;
            in.dir = dirs[(t / 9) % 4];
            in.fire = 0;
            snap_log_input(r7, in);
            tick(w, in);
            if (w.head.tick % 25 == 0) keyframe(r7, w);
        }
        check(r7.log_start == 700 - SIM_LOG_TICKS, "the log window advances once full");
        World back;
        bool ok = restore_to_tick(r7, 662, back);
        HashState hb, hh;
        hash_state(back, &hb);
        hash_state(hist[662], &hh);
        check(ok && hb.fnv == hh.fnv, "a rewind after log roll-off replays the right lines");

        // Rewind to 600, play a different future to 690, rewind to 640: the
        // replay must follow the new timeline, not the abandoned one.
        ok = restore_to_tick(r7, 600, w);
        check(ok && r7.log_len == 600 - r7.log_start, "a rewind truncates the log at the target");
        World ref = w;
        for (u32 t = 600; t < 690; t++) {
            hist[t] = ref;
            InputLine in;
            in.dir = dirs[(t / 9 + 1) % 4];
            in.fire = 0;
            snap_log_input(r7, in);
            tick(w, in);
            tick(ref, in);
            if (w.head.tick % 25 == 0) keyframe(r7, w);
        }
        ok = restore_to_tick(r7, 640, back);
        hash_state(back, &hb);
        hash_state(hist[640], &hh);
        check(ok && hb.fnv == hh.fnv, "a second rewind replays the new timeline, not the abandoned one");
    }

    // --- FORK: record, read back, cap at 500, discard on rewind --------------
    {
        SnapStore s5;
        SnapRing r5;
        snap_ring_init(r5, s5);
        World w;
        room_border(w, 12, 8);
        snap_fork_begin(r5, 0, w, 7);
        check(r5.forks == 1, "one recording is open");
        for (u32 i = 0; i < 40; i++) {
            InputLine in;
            in.dir = (u8)(i % 3 == 0 ? DIR_S : DIR_E);
            in.fire = (u8)(i % 5 == 0);
            snap_fork_put(r5, 0, in);
        }
        InputLine rd;
        fork_read(r5.fork[0], 3, rd);
        check(rd.dir == DIR_S && rd.fire == 0, "fork_read returns the recorded line");
        fork_read(r5.fork[0], 5, rd);
        check(rd.fire == 1, "fork_read returns the recorded fire bit");
        for (u32 i = 40; i < 600; i++) {
            InputLine in;
            in.dir = DIR_E;
            in.fire = 0;
            snap_fork_put(r5, 0, in);
        }
        check(r5.fork_len[0] == FORK_TICKS, "a recording caps at 500 ticks");
        snap_discard_recordings_after(r5, 6);
        check(r5.forks == 0, "rewind before the start discards the recording");
        snap_fork_begin(r5, 1, w, 100);
        snap_discard_recordings_after(r5, 200);
        check(r5.forks == 1, "rewind after the start keeps the recording");
        snap_fork_end(r5, 1);
        check(r5.forks == 0, "closing a recording frees the slot");
    }

    // --- the fork-moment world is one keyframe outside the ring --------------
    {
        SnapStore s6;
        SnapRing r6;
        snap_ring_init(r6, s6);
        World w;
        room_border(w, 12, 8);
        tick(w, line_zero());
        HashState before;
        hash_state(w, &before);
        snap_fork_base(r6, w);
        HashState base;
        hash_state(*r6.fork_base, &base);
        check(base.fnv == before.fnv, "fork_base holds the fork-moment world");
    }

    std::printf("t-snapshot checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-snapshot\n" : "PASS t-snapshot\n");
    return g_fail ? 1 : 0;
}