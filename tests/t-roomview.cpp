// t-roomview — M3w's suite (D233/D234/D236): the greybox room view. Pure:
// no Vulkan, no platform object. The layout pins, every room in
// tests/rooms/ drawn within its bound, the World untouched by room_frame,
// the UI_QUAD_MAX guard, the gate shrink, the pedestal colours, the wait
// lines, the borders, the key mapping and one replay of r22_fork_puzzle
// through a Session (the t-session suite's shape, minus the HASH lines).
#include <cstdio>
#include <cstring>
#include <cmath>
#include "roomview.h"
#include "session.h"
#include "room_parse.h"

static int g_fail = 0;
static int g_checks = 0;

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

// --- the layout pins (D233) -------------------------------------------------
static void test_layout() {
    RoomLayout l;
    l.cell = l.ox = l.oy = 0;
    check(room_layout(8, 3, &l) && l.cell == 24 && l.ox == 64 && l.oy == 92,
          "layout 8x3 is 24 at 64,92");
    check(room_layout(14, 5, &l) && l.cell == 21 && l.ox == 13 && l.oy == 75,
          "layout 14x5 is 21 at 13,75");
    check(room_layout(16, 5, &l) && l.cell == 18 && l.ox == 16 && l.oy == 83,
          "layout 16x5 is 18 at 16,83");
    check(!room_layout(0, 5, &l), "layout 0x5 refused");
    check(!room_layout(129, 5, &l), "layout 129x5 refused");
    check(!room_layout(128, 5, &l), "layout 128x5 refused (cell 2)");
}

// --- every room in tests/rooms/ (D236) --------------------------------------
static const char* k_rooms[] = {
    "r01_corridor", "r02_detour", "r03_block", "r04_patrol", "r05_two_patrols",
    "r06_forbid", "r07_sema", "r08_sema_series", "r09_mutex", "r10_requester",
    "r11_forbid_long", "r12_mixed", "r21_fork_intro", "r22_fork_puzzle",
    "r23_fork_timing", "r24_lock", "r25_two_locks", "r31_join_intro",
    "r32_join_wait", "r33_join_merge", "r43_forkjoin",
};

// The three exact pairs: quad count at tick 0 and the bound (D236).
struct Exact { const char* name; u32 count; u32 bound; };
static const Exact k_exact[] = {
    { "r22_fork_puzzle", 15, 35 },
    { "r25_two_locks", 13, 17 },
    { "r12_mixed", 15, 19 },
};

static void test_rooms() {
    for (const char* name : k_rooms) {
        char path[128];
        std::snprintf(path, sizeof path, "tests/rooms/%s.room", name);
        RoomSource src;
        if (!room_parse_file(path, &src)) {
            check(false, "room parses");
            continue;
        }
        RoomBin rb;
        room_compile(src, &rb, 0);
        World w;
        lv_world_from_room(w, rb);
        UiFrame uf;
        bool ok = room_frame(w, rb.w, rb.h, false, &uf);
        u32 bound = room_quads_max(w, rb.w, rb.h);
        char what[160];
        std::snprintf(what, sizeof what, "%s: room_frame true at tick 0", name);
        check(ok, what);
        std::snprintf(what, sizeof what, "%s: tick-0 count within bound", name);
        check(uf.nquad <= bound, what);
        std::snprintf(what, sizeof what, "%s: bound within UI_QUAD_MAX", name);
        check(bound <= UI_QUAD_MAX, what);
        std::snprintf(what, sizeof what, "%s: every quad is a rect", name);
        check(uf.nquad == uf.nrect, what);
        for (const Exact& e : k_exact) {
            if (std::strcmp(name, e.name) != 0) continue;
            std::snprintf(what, sizeof what, "%s: exact count %u", name, e.count);
            check(uf.nquad == e.count, what);
            std::snprintf(what, sizeof what, "%s: exact bound %u", name, e.bound);
            check(bound == e.bound, what);
        }
    }
}

// --- the World's bytes are unchanged by room_frame --------------------------
static void test_world_untouched() {
    RoomSource src;
    check(room_parse_file("tests/rooms/r12_mixed.room", &src), "r12 parses");
    RoomBin rb;
    room_compile(src, &rb, 0);
    World w;
    lv_world_from_room(w, rb);
    u8 before[sizeof(World)];
    std::memcpy(before, &w, sizeof w);
    UiFrame uf;
    check(room_frame(w, rb.w, rb.h, false, &uf), "r12 room_frame");
    check(std::memcmp(before, &w, sizeof w) == 0, "room_frame leaves the World's bytes");
}

// --- the UI_QUAD_MAX guard (D236) -------------------------------------------
static void test_cap() {
    // A 64x8 checkerboard: 32 wall runs in each of the 8 rows, far past the
    // 160-quad cap; the layout itself is accepted (cell 4).
    World w;
    std::memset(&w, 0, sizeof w);
    for (u32 y = 0; y < 8; y++) {
        for (u32 x = 0; x < 64; x++) {
            if ((x + y) & 1u) sim_wall_set(w, x, y, true);
        }
    }
    struct Guarded { UiFrame f; u8 guard[32]; };
    Guarded gf;
    std::memset(&gf.f, 0, sizeof gf.f);
    std::memset(gf.guard, 0xA5, sizeof gf.guard);
    bool ok = room_frame(w, 64, 8, false, &gf.f);
    check(!ok, "an over-cap room is refused");
    check(gf.f.nquad <= UI_QUAD_MAX, "nquad stays within UI_QUAD_MAX");
    bool guard_ok = true;
    for (u32 i = 0; i < 32; i++) if (gf.guard[i] != 0xA5) guard_ok = false;
    check(guard_ok, "nothing past the frame is written");
}

// --- helpers for the mark checks --------------------------------------------
// The first quad whose centre lands on (cx, cy); false when there is none.
static bool quad_at(const UiFrame& f, float cx, float cy, u8* pal, float* wid) {
    for (u32 i = 0; i < f.nquad; i++) {
        const UiQuad& q = f.quads[i];
        float qx = (q.x0 + q.x1) * 0.5f;
        float qy = (q.y0 + q.y1) * 0.5f;
        if (std::fabs(qx - cx) < 0.01f && std::fabs(qy - cy) < 0.01f) {
            *pal = q.pal;
            *wid = q.x1 - q.x0;
            return true;
        }
    }
    return false;
}

static u32 count_pal(const UiFrame& f, u8 pal) {
    u32 n = 0;
    for (u32 i = 0; i < f.nquad; i++) if (f.quads[i].pal == pal) n++;
    return n;
}

// --- a gate mark shrinks when its gate opens (D236) -------------------------
static void test_gate_shrink() {
    World w;
    std::memset(&w, 0, sizeof w);
    w.gate[0].kind = G_SEMA;
    w.gate[0].pos = 3u | (2u << 16);
    w.gate[0].count = 0;                       // closed
    UiFrame closed, open;
    check(room_frame(w, 14, 5, false, &closed), "gate world closed frame");
    w.gate[0].count = 1;                       // a semaphore with count > 0 is open
    check(room_frame(w, 14, 5, false, &open), "gate world open frame");
    float cx = 13.0f + 3.0f * 21.0f + 10.5f;   // the centre of cell (3, 2)
    float cy = 75.0f + 2.0f * 21.0f + 10.5f;
    u8 pal_c = 0, pal_o = 0;
    float wc = 0.0f, wo = 0.0f;
    check(quad_at(closed, cx, cy, &pal_c, &wc), "the closed gate mark is there");
    check(quad_at(open, cx, cy, &pal_o, &wo), "the open gate mark is there");
    check(pal_c == 10 && pal_o == 10, "a semaphore gate is palette 10");
    check(wc > 20.0f && std::fabs(wc - 21.0f) < 0.01f, "closed is mark 8/8 (a full cell)");
    check(wo > 5.0f && std::fabs(wo - 5.25f) < 0.01f, "open shrinks to mark 2/8");
}

// --- a pedestal's inner colour for all three holders (D236) -----------------
static void test_pedestal() {
    World w;
    std::memset(&w, 0, sizeof w);
    w.pad[2].kind = K_PEDESTAL;
    w.pad[2].x = 3;
    w.pad[2].y = 2;
    float cx = 13.0f + 3.0f * 21.0f + 10.5f;
    float cy = 75.0f + 2.0f * 21.0f + 10.5f;
    struct Case { u32 state; u8 pal; const char* what; };
    const Case cases[] = {
        { 0, 0, "a free pedestal's inner mark is palette 0" },
        { 1, 7, "a Kitty-held pedestal's inner mark is palette 7" },
        { 2, 5, "a clone-held pedestal's inner mark is palette 5" },
    };
    for (const Case& c : cases) {
        w.pad[2].state = c.state;
        UiFrame uf;
        check(room_frame(w, 14, 5, false, &uf), "pedestal frame builds");
        // the base mark 8/8 is palette 9; the inner mark 6/8 carries the state
        u8 inner_pal = 0xFF;
        float base_w = 0.0f, inner_w = 0.0f;
        bool got_base = false, got_inner = false;
        for (u32 i = 0; i < uf.nquad; i++) {
            const UiQuad& q = uf.quads[i];
            float qx = (q.x0 + q.x1) * 0.5f;
            float qy = (q.y0 + q.y1) * 0.5f;
            if (std::fabs(qx - cx) > 0.01f || std::fabs(qy - cy) > 0.01f) continue;
            if (q.pal == 9) { got_base = true; base_w = q.x1 - q.x0; }
            else { got_inner = true; inner_pal = q.pal; inner_w = q.x1 - q.x0; }
        }
        check(got_base && std::fabs(base_w - 21.0f) < 0.01f, "the pedestal base is mark 8/8");
        check(got_inner && inner_pal == c.pal && std::fabs(inner_w - 15.75f) < 0.01f, c.what);
    }
}

// --- the wait lines (D236) ---------------------------------------------------
static void test_waits() {
    // Two clones waiting on each other: a deadlock, palette 14. Both in row 1,
    // so each pair gives one rect (the horizontal one), not two.
    {
        World w;
        std::memset(&w, 0, sizeof w);
        w.head.flags |= WF_LOCKS;
        w.clone[0].active = 1;
        w.clone[0].cur_x = 2;
        w.clone[0].cur_y = 1;
        w.clone[0].flags = 1u << 8;            // waiting on gate 0
        w.clone[1].active = 1;
        w.clone[1].cur_x = 5;
        w.clone[1].cur_y = 1;
        w.clone[1].flags = 2u << 8;            // waiting on gate 1
        w.pad[2].state = 3;                    // gate 0's pedestal: held by clone 1
        w.pad[3].state = 2;                    // gate 1's pedestal: held by clone 0
        UiFrame uf;
        check(room_frame(w, 14, 5, false, &uf), "deadlock frame builds");
        check(count_pal(uf, 14) == 2, "two clones waiting on each other draw in palette 14");
        check(count_pal(uf, 13) == 0, "a deadlock draws nothing in palette 13");
    }
    // One waiting clone on a Kitty-held pedestal: no deadlock, palette 13,
    // and waiter (2,1) to holder (0,0) spans rows and columns: two rects.
    {
        World w;
        std::memset(&w, 0, sizeof w);
        w.head.flags |= WF_LOCKS;
        w.clone[0].active = 1;
        w.clone[0].cur_x = 2;
        w.clone[0].cur_y = 1;
        w.clone[0].flags = 1u << 8;
        w.pad[2].state = 1;                    // Kitty holds it
        UiFrame uf;
        check(room_frame(w, 14, 5, false, &uf), "single-wait frame builds");
        check(count_pal(uf, 13) == 2, "one waiting clone draws in palette 13");
        check(count_pal(uf, 14) == 0, "no deadlock colour without a cycle");
    }
    // Waiter and holder in the same row: one rect, not two (covered by the
    // deadlock case above: two same-row pairs give exactly two rects).
}

// --- the borders (D236) ------------------------------------------------------
static void test_borders() {
    World w;
    std::memset(&w, 0, sizeof w);              // no walls, no goal: floor + Kitty
    const float ox = 13.0f, oy = 75.0f;        // the 14x5 layout
    UiFrame uf;
    check(room_frame(w, 14, 5, false, &uf), "border base frame");
    check(uf.nquad == 2, "no border without win, lose or recording");
    check(room_frame(w, 14, 5, true, &uf), "recording frame");
    check(uf.nquad == 6 && count_pal(uf, 5) == 4, "recording draws four palette-5 rects");
    // the top rect: from 4 to 1 pixels above the room, full width
    bool top_ok = false;
    for (u32 i = 0; i < uf.nquad; i++) {
        const UiQuad& q = uf.quads[i];
        if (q.pal == 5 && std::fabs(q.y0 - (oy - 4.0f)) < 0.01f &&
            std::fabs(q.y1 - (oy - 1.0f)) < 0.01f &&
            std::fabs(q.x0 - (ox - 4.0f)) < 0.01f &&
            std::fabs(q.x1 - (ox + 14.0f * 21.0f + 4.0f)) < 0.01f) top_ok = true;
    }
    check(top_ok, "the recording top border spans the room");
    w.player.win = 1;
    check(room_frame(w, 14, 5, false, &uf), "win frame");
    check(uf.nquad == 6 && count_pal(uf, 6) == 4, "win draws four palette-6 rects");
    w.player.win = 0;
    w.player.lose = 1;
    check(room_frame(w, 14, 5, false, &uf), "lose frame");
    check(uf.nquad == 6 && count_pal(uf, 14) == 4, "lose draws four palette-14 rects");
    w.player.lose = 0;
    w.player.win = 1;
    check(room_frame(w, 14, 5, true, &uf), "win over recording frame");
    check(uf.nquad == 6 && count_pal(uf, 6) == 4 && count_pal(uf, 5) == 0,
          "win wins over recording");
}

// --- the keys (D234/D236) ----------------------------------------------------
static void key_case(u8 plk, u32 bit, bool down, bool is_fire) {
    EventSink ks;
    std::memset(&ks, 0, sizeof ks);
    PlatEvent e = { PEV_KEY, plk, (u16)(down ? 1 : 0), 0 };
    room_keys(&e, 1, &ks);
    char what[96];
    std::snprintf(what, sizeof what, "key %u %s makes one event", (unsigned)plk,
                  down ? "press" : "release");
    check(ks.head - ks.tail == 1, what);
    if (ks.head - ks.tail != 1) return;
    const PlatEvent& o = ks.ev[0];
    if (is_fire) {
        std::snprintf(what, sizeof what, "key %u press/release is PEV_FIRE a=%u",
                      (unsigned)plk, down ? 1u : 0u);
        check(o.kind == PEV_FIRE && o.a == (down ? 1u : 0u), what);
    } else {
        std::snprintf(what, sizeof what, "key %u maps to PEV_DIR %u", (unsigned)plk, bit);
        check(o.kind == PEV_DIR && o.a == bit && o.b == (down ? 1 : 0), what);
    }
}

static void drop_case(u8 kind, u8 a, u16 b) {
    EventSink ks;
    std::memset(&ks, 0, sizeof ks);
    PlatEvent e = { kind, a, b, 0 };
    room_keys(&e, 1, &ks);
    check(ks.head == ks.tail, "an unmapped event is dropped");
}

static void test_keys() {
    key_case(PLK_UP, DIR_N, true, false);
    key_case(PLK_UP, DIR_N, false, false);
    key_case(PLK_RIGHT, DIR_E, true, false);
    key_case(PLK_RIGHT, DIR_E, false, false);
    key_case(PLK_DOWN, DIR_S, true, false);
    key_case(PLK_DOWN, DIR_S, false, false);
    key_case(PLK_LEFT, DIR_W, true, false);
    key_case(PLK_LEFT, DIR_W, false, false);
    key_case(PLK_FIRE, 0, true, true);
    key_case(PLK_FIRE, 0, false, true);
    drop_case(PEV_KEY, PLK_ESC, 1);
    drop_case(PEV_KEY, PLK_H, 1);
    drop_case(PEV_KEY, PLK_NONE, 1);
    drop_case(2, 1, 1);                        // a mouse press
    drop_case(PEV_DIR, DIR_E, 1);              // a pre-mapped direction
    drop_case(PEV_FIRE, 1, 0);

    // Through session_poll and 8 session_ticks in r01_corridor: holding Right
    // moves Kitty exactly one cell (TICKS_PER_CELL is 8).
    RoomSource src;
    check(room_parse_file("tests/rooms/r01_corridor.room", &src), "r01 parses");
    RoomBin rb;
    room_compile(src, &rb, 0);
    static Session g_key_sess[1];              // static, not on the stack
    Session& s = g_key_sess[0];
    session_init(s);
    session_load_room(s, rb);
    u32 x0 = s.world.player.cell_x;
    EventSink ks;
    std::memset(&ks, 0, sizeof ks);
    PlatEvent right = { PEV_KEY, PLK_RIGHT, 1, 0 };
    room_keys(&right, 1, &ks);
    PlatEvents pe;
    pe.sink = &ks;
    session_poll(s, &pe);
    for (u32 i = 0; i < 8; i++) session_tick(s);
    check(s.world.player.cell_x == x0 + 1, "holding Right moves Kitty exactly one cell");
    check(s.world.player.cell_y == 1, "Kitty stays in her row");
}

// --- one replay in the test itself (D236) ------------------------------------
static void test_replay() {
    RoomSource src;
    check(room_parse_file("tests/rooms/r22_fork_puzzle.room", &src), "r22 parses");
    RoomBin rb;
    room_compile(src, &rb, 0);
    static Session g_replay[1];                // static, not on the stack
    Session& s = g_replay[0];
    session_init(s);
    session_load_room(s, rb);
    std::FILE* f = std::fopen("tests/replays/r22_fork_puzzle.krpl", "rb");
    if (!f) { check(false, "the r22 log opens"); return; }
    u32 bound = room_quads_max(s.world, rb.w, rb.h);
    u32 nrec = 0;
    bool frames_ok = true, bound_ok = true;
    for (;;) {
        u8 rec[4];
        size_t got = std::fread(rec, 1, 4, f);
        if (got == 0) break;
        if (got != 4) { frames_ok = false; break; }
        nrec++;
        InputLine l;
        l.dir = rec[0];
        l.fire = rec[1];
        session_tick_line(s, l);
        if (rec[2]) verb_commit(s.world, (VerbId)rec[2], rec[3]);
        UiFrame uf;
        if (!room_frame(s.world, rb.w, rb.h, session_recording(s), &uf)) frames_ok = false;
        if (uf.nquad > bound) bound_ok = false;
        if (s.world.player.win || s.world.player.lose) break;
    }
    std::fclose(f);
    check(nrec > 0 && nrec <= 180, "the r22 log replays within its 180 records");
    check(frames_ok, "room_frame is true on every tick of the replay");
    check(bound_ok, "the replay never goes above the bound");
    check(s.world.player.win == 1, "the r22 replay wins");
}

int main() {
    test_layout();
    test_rooms();
    test_world_untouched();
    test_cap();
    test_gate_shrink();
    test_pedestal();
    test_waits();
    test_borders();
    test_keys();
    test_replay();
    std::printf("t-roomview checks=%d fails=%d\n", g_checks, g_fail);
    if (g_fail) { std::printf("FAIL t-roomview\n"); return 1; }
    std::printf("PASS t-roomview\n");
    return 0;
}
