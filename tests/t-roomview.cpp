// t-roomview — M3w's suite (D233/D234/D236): the greybox room view. Pure:
// no Vulkan, no platform object. The layout pins, every room in
// tests/rooms/ drawn within its bound, the World untouched by room_frame,
// the UI_QUAD_MAX guard, the gate shrink, the pedestal colours, the wait
// lines, the borders, the key mapping and one replay of r22_fork_puzzle
// through a Session (the t-session suite's shape, minus the HASH lines).
// M3x adds (D237/D239): the seal bound, the preview's ticks and its replay
// of the r22 and r26 logs, and the retry key (D238).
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
    "r23_fork_timing", "r24_lock", "r25_two_locks", "r26_clone_lock",
    "r31_join_intro", "r32_join_wait", "r33_join_merge", "r34_join_two", "r43_forkjoin", "r51_sema_intro",
    "r52_sema_return", "r53_sema_two", "r54_sema_lock", "r55_finale", "r02_gaps", "r07_one_pass", "r08_zigzag", "r10_two_doors",
};

// The three exact pairs: quad count at tick 0 and the bound (D236).
// M3x (D239): r12_mixed's bound counts its sealed requester's wall cell.
struct Exact { const char* name; u32 count; u32 bound; };
static const Exact k_exact[] = {
    { "r22_fork_puzzle", 15, 35 },
    { "r25_two_locks", 13, 17 },
    { "r12_mixed", 15, 20 },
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

// --- the seal bound (M3x D239) ------------------------------------------------
// Cancelling every requester walls its seal cell. The count with the
// recording border must stay within the bound taken before the cancels:
// D239 counts one more quad per sealed requester, and one walled cell adds
// at most one wall run.
static void test_seal_bound() {
    static RoomSource g_seal_src[1];        // static, not on the stack
    static RoomBin g_seal_rb[1];
    static World g_seal_w[1];
    RoomSource& src = g_seal_src[0];
    RoomBin& rb = g_seal_rb[0];
    World& w = g_seal_w[0];
    static const char* names[] = { "r10_requester", "r12_mixed" };
    for (const char* name : names) {
        char path[128];
        std::snprintf(path, sizeof path, "tests/rooms/%s.room", name);
        if (!room_parse_file(path, &src)) { check(false, "the seal room parses"); continue; }
        room_compile(src, &rb, 0);
        lv_world_from_room(w, rb);
        u32 bound = room_quads_max(w, rb.w, rb.h);
        u32 sealed = 0;
        for (u32 i = 0; i < MAX_REQUESTERS; i++) {
            if (w.req[i].id == 0) continue;
            check(verb_commit(w, V_REQUESTER_CANCEL, i) == OK, "the cancel commits");
            if (w.req[i].seal != 0) sealed++;
        }
        char what[160];
        std::snprintf(what, sizeof what, "%s: the room has a sealed requester", name);
        check(sealed > 0, what);
        UiFrame uf;
        bool ok = room_frame(w, rb.w, rb.h, true, &uf);   // the recording border
        std::snprintf(what, sizeof what, "%s: the cancelled room draws", name);
        check(ok, what);
        std::snprintf(what, sizeof what, "%s: the count stays within the bound taken before", name);
        check(uf.nquad <= bound, what);
    }
}

// --- the preview's own ticks (M3x D237) ---------------------------------------
// ghost_update on hand-made Worlds: off when not recording or the slot is
// out of range; line by line equals all at once; another recording id
// starts afresh; a patrol that walks over Kitty's cell does not stop it.

// A hand-made World: Kitty at cell (2,0), a patrol sweeping (0,0)-(4,0)
// with period 8, so it crosses her cell on tick 3.
static void patrol_world_setup(World& w) {
    std::memset(&w, 0, sizeof w);
    w.ent[0].kind = E_PATROL;
    w.ent[0].ax = 0;
    w.ent[0].ay = 0;
    w.ent[0].bx = (i32)(4 << 16);
    w.ent[0].by = 0;
    w.ent[0].period = 8;
    w.ent[0].phase = 0;
    w.player.cell_x = 2;
    w.player.cell_y = 0;
}

static void test_ghost() {
    static World g_gw[1];                 // the hand-made World
    static World g_raw[1];                // the patrol World, ticked raw
    static RoomGhost g_g[1], g_g2[1];     // static, not on the stack
    static ForkRec g_forks[MAX_CLONES];   // the records (16 KB, static)
    World& w = g_gw[0];
    World& raw = g_raw[0];
    RoomGhost& g = g_g[0];
    RoomGhost& g2 = g_g2[0];

    // off when not recording, and when the slot is out of range
    std::memset(&g, 0, sizeof g);
    ghost_update(g, w, g_forks, 0, 5, 1, false);
    check(!g.on, "the preview is off when not recording");
    ghost_update(g, w, g_forks, MAX_CLONES, 5, 1, true);
    check(!g.on, "the preview is off for a slot past MAX_CLONES");

    // ten lines east, line by line, then all at once: the same World
    for (int i = 0; i < 10; i++) {
        g_forks[0].input[i][0] = DIR_E;
        g_forks[0].input[i][1] = 0;
    }
    std::memset(&g, 0, sizeof g);
    std::memset(&g2, 0, sizeof g2);
    ghost_update(g, w, g_forks, 0, 2, 1, true);
    check(g.on && g.len == 2, "the preview is on after two lines");
    ghost_update(g, w, g_forks, 0, 10, 1, true);
    ghost_update(g2, w, g_forks, 0, 10, 1, true);
    check(std::memcmp(&g.w, &g2.w, sizeof w) == 0, "line by line equals all at once");
    check(g.w.head.tick == w.head.tick + 10, "ten ticks ran in the preview");
    check(g.w.clone[0].cursor == 10, "the preview's clone consumed ten lines");
    check(g.w.clone[0].cur_x == 1 && g.w.clone[0].cur_y == 0,
          "the preview's clone walked east one cell");

    // a second recording (another id) starts afresh: the same slot, ten
    // lines south — the World equals a fresh preview, not a continued one
    for (int i = 0; i < 10; i++) {
        g_forks[0].input[i][0] = DIR_S;
        g_forks[0].input[i][1] = 0;
    }
    ghost_update(g, w, g_forks, 0, 10, 2, true);
    std::memset(&g2, 0, sizeof g2);
    ghost_update(g2, w, g_forks, 0, 10, 2, true);
    check(std::memcmp(&g.w, &g2.w, sizeof w) == 0, "another id starts afresh");
    check(g.id == 2 && g.slot == 0 && g.len == 10, "the preview tracks the second recording");
    check(g.w.clone[0].cur_y == 1, "the afresh preview's clone walked south");

    // a patrol that walks over Kitty's cell does not stop it: the raw World
    // dies on the crossing and goes inert; the preview clears the death and
    // every tick runs. (The idle clone spawned on Kitty's cell dies on the
    // patrol too; that is the preview's own business, not Kitty's.)
    patrol_world_setup(raw);
    patrol_world_setup(w);
    InputLine idle = { 0, 0 };
    for (int i = 0; i < 6; i++) tick(raw, idle);
    check(raw.player.lose == 1, "the patrol crosses Kitty's cell in the raw World");
    check(raw.head.tick < 6, "the inert World stops ticking");
    std::memset(&g, 0, sizeof g);
    std::memset(&g_forks[1], 0, sizeof g_forks[1]);   // the clone idles
    ghost_update(g, w, g_forks, 1, 6, 1, true);
    check(g.w.head.tick == w.head.tick + 6, "every preview tick ran");
    check(g.w.player.lose == 0, "Kitty's death in the preview means nothing");
}

// --- the preview over a real log (M3x D237) -----------------------------------
// Replays a room's log through a Session up to the commit, updating the
// preview each tick: the Session's World is byte-identical before and after
// every update. Then the Session gets as many idle lines as were recorded:
// the real clone is in the preview's cell.
static void ghost_replay(const char* room, const char* log) {
    char path[128];
    std::snprintf(path, sizeof path, "tests/rooms/%s.room", room);
    static RoomSource g_pr_src[1];            // static, not on the stack
    static RoomBin g_pr_rb[1];
    static Session g_pr_sess[1];
    static RoomGhost g_pr_ghost[1];
    static u8 g_pr_before[sizeof(World)];
    RoomSource& src = g_pr_src[0];
    RoomBin& rb = g_pr_rb[0];
    Session& s = g_pr_sess[0];
    RoomGhost& g = g_pr_ghost[0];
    char what[160];
    if (!room_parse_file(path, &src)) {
        std::snprintf(what, sizeof what, "%s: the preview room parses", room);
        check(false, what);
        return;
    }
    room_compile(src, &rb, 0);
    session_init(s);
    session_load_room(s, rb);
    std::memset(&g, 0, sizeof g);
    std::FILE* f = std::fopen(log, "rb");
    if (!f) {
        std::snprintf(what, sizeof what, "%s: the preview log opens", room);
        check(false, what);
        return;
    }
    bool committed = false, world_ok = true;
    u32 nrec = 0;
    for (;;) {
        u8 rec[4];
        size_t got = std::fread(rec, 1, 4, f);
        if (got == 0) break;
        if (got != 4) break;
        nrec++;
        if (nrec > 200) break;               // a safety cap, as in test_replay
        bool rec_on = session_recording(s);
        InputLine l;
        l.dir = rec[0];
        l.fire = rec[1];
        session_tick_line(s, l);
        if (rec[2]) verb_commit(s.world, (VerbId)rec[2], rec[3]);
        std::memcpy(g_pr_before, &s.world, sizeof s.world);
        ghost_update(g, s.world, s.store.fork, s.fork_slot, s.rec_len, s.forks,
                     session_recording(s));
        if (std::memcmp(g_pr_before, &s.world, sizeof s.world) != 0) world_ok = false;
        if (rec_on && !session_recording(s)) { committed = true; break; }
    }
    std::fclose(f);
    std::snprintf(what, sizeof what, "%s: the preview log reaches its commit", room);
    check(committed, what);
    std::snprintf(what, sizeof what, "%s: the preview leaves the Session's World's bytes", room);
    check(world_ok, what);
    if (!committed) return;
    // Feed the Session as many idle lines as were recorded (the clone's
    // length is the record's line count): the real clone is in the
    // preview's cell.
    u32 slot = g.slot;
    u32 n = s.world.clone[slot].length;
    InputLine idle = { 0, 0 };
    for (u32 i = 0; i < n; i++) session_tick_line(s, idle);
    std::snprintf(what, sizeof what, "%s: the recording had lines", room);
    check(n > 0 && g.len >= n, what);
    std::snprintf(what, sizeof what, "%s: the real clone is alive", room);
    check(s.world.clone[slot].active == 1, what);
    std::snprintf(what, sizeof what, "%s: the real clone is in the preview's cell", room);
    check(s.world.clone[slot].cur_x == g.w.clone[slot].cur_x &&
          s.world.clone[slot].cur_y == g.w.clone[slot].cur_y, what);
}

// --- the retry key (M3x D238) -------------------------------------------------
// room_retry: press, repeated presses, release, press gives true, false,
// false, true; other keys give false. And a room played, then
// session_init and session_load_room, has the hash of a fresh one.
static void test_retry() {
    bool down = false;
    PlatEvent press = { PEV_KEY, PLK_RETRY, 1, 0, KEY_RAW_NONE };
    PlatEvent release = { PEV_KEY, PLK_RETRY, 0, 0, KEY_RAW_NONE };
    PlatEvent up = { PEV_KEY, PLK_UP, 1, 0, KEY_RAW_NONE };
    PlatEvent dir = { PEV_DIR, DIR_E, 1, 0, KEY_RAW_NONE };
    check(room_retry(&press, 1, &down), "the first press counts");
    check(!room_retry(&press, 1, &down), "a repeated press does not");
    check(!room_retry(&release, 1, &down), "the release does not");
    check(room_retry(&press, 1, &down), "the press after the release counts");
    check(!room_retry(&up, 1, &down), "another key does not");
    check(!room_retry(&dir, 1, &down), "a direction event does not");
    check(down, "the key is still down");
    check(!room_retry(&release, 0, &down), "an empty poll is false");
    check(!room_retry(&release, 1, &down), "the release that lifts the key is false");
    check(!down, "the key is up");
    check(room_retry(&press, 1, &down), "the press counts again");

    // a room played, then the reset, has the hash of a fresh one
    static RoomSource g_rt_src[1];            // static, not on the stack
    static RoomBin g_rt_rb[1];
    static Session g_play[1], g_fresh[1];
    RoomSource& src = g_rt_src[0];
    RoomBin& rb = g_rt_rb[0];
    Session& s = g_play[0];
    Session& fresh = g_fresh[0];
    if (!room_parse_file("tests/rooms/r01_corridor.room", &src)) {
        check(false, "the retry room parses");
        return;
    }
    room_compile(src, &rb, 0);
    session_init(s);
    session_load_room(s, rb);
    session_init(fresh);
    session_load_room(fresh, rb);
    u32 fresh_hash = session_hash(fresh);
    // play: hold Right for a few ticks — Kitty moves
    EventSink ks;
    std::memset(&ks, 0, sizeof ks);
    PlatEvent right = { PEV_KEY, PLK_RIGHT, 1, 0, KEY_RAW_NONE };
    room_keys(&right, 1, &ks);
    PlatEvents pe;
    pe.sink = &ks;
    session_poll(s, &pe);
    for (u32 i = 0; i < 12; i++) session_tick(s);
    check(session_hash(s) != fresh_hash, "playing moves the session's hash");
    // the reset R performs: session_init, then the engine's compiled room
    session_init(s);
    session_load_room(s, rb);
    check(session_hash(s) == fresh_hash, "the reset has the hash of a fresh one");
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
    // D247: a frozen room; winning, losing and recording come first
    w.tasks.frozen = 1;
    check(room_frame(w, 14, 5, false, &uf), "win over frozen frame");
    check(count_pal(uf, 6) == 4 && count_pal(uf, 11) == 0, "win wins over frozen");
    w.player.win = 0;
    check(room_frame(w, 14, 5, false, &uf), "frozen frame");
    check(uf.nquad == 6 && count_pal(uf, 11) == 4, "frozen draws four palette-11 rects");
}

// --- the keys (D234/D236) ----------------------------------------------------
static void key_case(u8 plk, u32 bit, bool down, bool is_fire) {
    EventSink ks;
    std::memset(&ks, 0, sizeof ks);
    PlatEvent e = { PEV_KEY, plk, (u16)(down ? 1 : 0), 0, KEY_RAW_NONE };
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
    PlatEvent e = { kind, a, b, 0, KEY_RAW_NONE };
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
    PlatEvent right = { PEV_KEY, PLK_RIGHT, 1, 0, KEY_RAW_NONE };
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

// --- the chapter parser (D249) ------------------------------------------------
static bool write_text(const char* path, const char* text) {
    std::FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    std::fputs(text, f);
    std::fclose(f);
    return true;
}

// Parse `path`; require it to be refused and *out to be left alone (still
// the 0xAB poison the caller filled it with).
static void chapter_refused(const char* what, const char* path) {
    ChapterDef poison;
    std::memset(&poison, 0xAB, sizeof poison);
    ChapterDef out = poison;
    check(!chapter_parse_file(path, &out), what);
    check(std::memcmp(&out, &poison, sizeof out) == 0, "the refusal leaves *out alone");
}

// Write `text` to build/tests/<name>, then require it to be refused.
static void chapter_refuses_text(const char* name, const char* text, const char* what) {
    char path[128];
    std::snprintf(path, sizeof path, "build/tests/%s", name);
    if (!write_text(path, text)) { check(false, "the refusal file writes"); return; }
    chapter_refused(what, path);
}

static void test_chapter_parse() {
    // ch1: twelve rooms, r01 first, r12 last, and every room parses.
    ChapterDef ch;
    std::memset(&ch, 0, sizeof ch);
    check(chapter_parse_file("data/chapters/ch1.chapter", &ch), "ch1 parses");
    check(std::strcmp(ch.name, "ch1") == 0, "ch1's name is ch1");
    check(ch.count == 12, "ch1 lists 12 rooms");
    check(std::strcmp(ch.room[0], "tests/rooms/r01_corridor.room") == 0, "r01 is first");
    check(std::strcmp(ch.room[11], "tests/rooms/r12_level_seven.room") == 0, "r12 is last");
    bool all_parse = true;
    for (u32 i = 0; i < ch.count; i++) {
        RoomSource src;
        if (!room_parse_file(ch.room[i], &src)) { all_parse = false; break; }
    }
    check(all_parse, "every ch1 room parses");

    // Comments and blank lines are skipped; an inline comment is cut.
    check(write_text("build/tests/ch_comments.chapter",
                     "; a comment\nCHAPTER chx\n\n; another\n"
                     "ROOM tests/rooms/r01_corridor.room\n\n"
                     "ROOM tests/rooms/r02_detour.room ; inline\n"),
          "the comment file writes");
    ChapterDef cx;
    std::memset(&cx, 0, sizeof cx);
    check(chapter_parse_file("build/tests/ch_comments.chapter", &cx), "comments and blanks parse");
    check(std::strcmp(cx.name, "chx") == 0, "the comment file's name");
    check(cx.count == 2, "the comment file has 2 rooms");
    check(std::strcmp(cx.room[0], "tests/rooms/r01_corridor.room") == 0, "the first room path");
    check(std::strcmp(cx.room[1], "tests/rooms/r02_detour.room") == 0, "the inline comment is cut");

    // A 95-char path is accepted; 96 is refused.
    char p95[CHAPTER_PATH_LEN + 1], p96[CHAPTER_PATH_LEN + 2];
    std::memset(p95, 'p', CHAPTER_PATH_LEN - 1); p95[CHAPTER_PATH_LEN - 1] = 0;
    std::memset(p96, 'p', CHAPTER_PATH_LEN); p96[CHAPTER_PATH_LEN] = 0;
    char f95[160], f96[160];
    std::snprintf(f95, sizeof f95, "CHAPTER c\nROOM %s\n", p95);
    std::snprintf(f96, sizeof f96, "CHAPTER c\nROOM %s\n", p96);
    check(write_text("build/tests/ch_p95.chapter", f95), "the 95-path file writes");
    ChapterDef c95;
    std::memset(&c95, 0, sizeof c95);
    check(chapter_parse_file("build/tests/ch_p95.chapter", &c95), "a 95-char path is accepted");
    check(c95.count == 1, "the 95-path file has 1 room");
    chapter_refuses_text("ch_p96.chapter", f96, "a 96-char path is refused");

    // Every refusal of D249, each leaving *out alone.
    chapter_refused("a missing file is refused", "build/tests/ch_no_such.chapter");

    char long_text[260];
    int lo = 0;
    for (int i = 0; i < 200; i++) long_text[lo++] = 'x';
    long_text[lo++] = '\n';
    long_text[lo] = 0;
    chapter_refuses_text("ch_long_line.chapter", long_text, "a line longer than its buffer is refused");

    chapter_refuses_text("ch_clicks_0.chapter", "CHAPTER c\nCLICKS 0\n", "D362: CLICKS 0 is refused");
    chapter_refuses_text("ch_clicks_12.chapter", "CHAPTER c\nCLICKS 12\n", "D362: CLICKS 12 is refused");
    chapter_refuses_text("ch_flags_late.chapter", "CHAPTER c\nCLICKS 1\nFLAGS 3\n", "D362: FLAGS after a room is refused");
    chapter_refuses_text("ch_chap_0.chapter", "CHAPTER\nROOM tests/rooms/r01_corridor.room\n",
                         "CHAPTER with no value is refused");
    chapter_refuses_text("ch_chap_2.chapter", "CHAPTER ch1 extra\nROOM tests/rooms/r01_corridor.room\n",
                         "CHAPTER with two values is refused");
    chapter_refuses_text("ch_room_0.chapter", "CHAPTER ch1\nROOM\n",
                         "ROOM with no value is refused");
    chapter_refuses_text("ch_unknown.chapter", "CHAPTER ch1\nBOGUS x\n",
                         "an unknown word is refused");
    chapter_refuses_text("ch_second.chapter",
                         "CHAPTER a\nCHAPTER b\nROOM tests/rooms/r01_corridor.room\n",
                         "a second CHAPTER is refused");
    chapter_refuses_text("ch_room_first.chapter",
                         "ROOM tests/rooms/r01_corridor.room\nCHAPTER a\n",
                         "a ROOM before CHAPTER is refused");
    chapter_refuses_text("ch_norooms.chapter", "CHAPTER a\n",
                         "a chapter with no rooms is refused");

    char many[1280];
    int mo = std::snprintf(many, sizeof many, "CHAPTER a\n");
    for (int i = 0; i < 33; i++) {
        mo += std::snprintf(many + mo, sizeof many - (size_t)mo,
                            "ROOM tests/rooms/r01_corridor.room\n");
    }
    many[mo] = 0;
    chapter_refuses_text("ch_toomany.chapter", many, "more than 32 rooms is refused");
}

// --- the chapter's flags (D253) ------------------------------------------------
// The flag functions read only the name and the count, so a def built by
// hand is enough; the room paths stay empty.
static ChapterDef chapter_named(const char* name, u32 rooms) {
    ChapterDef c;
    std::memset(&c, 0, sizeof c);
    std::snprintf(c.name, sizeof c.name, "%s", name);
    c.count = rooms;
    return c;
}

static void test_chapter_flags() {
    ChapterDef c1 = chapter_named("ch1", 12);
    check(chapter_bit(c1, 0) == 0, "ch1 room 0 is bit 0");
    check(chapter_bit(c1, 11) == 11, "ch1 room 11 is bit 11");
    check(chapter_bit(chapter_named("ch2", 12), 0) == 12, "ch2 room 0 is bit 12");
    check(chapter_bit(chapter_named("ch5", 12), 11) == 59, "ch5 room 11 is bit 59");
    // A room the chapter does not have, room 12 of a longer chapter, and
    // every name outside ch1..ch5: played, not remembered.
    check(chapter_bit(chapter_named("ch1", 3), 3) == -1, "a room the chapter lacks has no bit");
    check(chapter_bit(chapter_named("ch1", 13), 12) == -1, "room 12 of a longer chapter has no bit");
    check(chapter_bit(chapter_named("ch0", 12), 0) == -1, "ch0 has no bits");
    check(chapter_bit(chapter_named("ch6", 12), 0) == -1, "ch6 has no bits");
    check(chapter_bit(chapter_named("ch12", 12), 0) == -1, "ch12 has no bits");
    check(chapter_bit(chapter_named("ch", 12), 0) == -1, "ch has no bits");
    check(chapter_bit(chapter_named("t1", 12), 0) == -1, "t1 has no bits");

    // chapter_resume: the first room whose flag is not set.
    check(chapter_resume(c1, 0ull) == 0, "no flags resume at room 0");
    check(chapter_resume(c1, 0x7ull) == 3, "the first three won resume at room 3");
    check(chapter_resume(c1, 0x5ull) == 1, "a gap (0 and 2 won) resumes at room 1");
    check(chapter_resume(c1, 0xFFFull) == 0, "all won resumes at room 0");
    // Another chapter's flags (all of ch2's rooms, bits 12 to 23) change
    // nothing for ch1.
    check(chapter_resume(c1, 0xFFFull << 12) == 0, "another chapter's flags change nothing");
    // A chapter without flag bits resumes at room 0.
    check(chapter_resume(chapter_named("ch9", 12), 0xFFFull) == 0,
          "a chapter without flags resumes at 0");
    // A 13-room ch1 with its first twelve won: room 12 has no bit, so 0.
    check(chapter_resume(chapter_named("ch1", 13), 0xFFFull) == 0,
          "a 13-room ch1 with twelve won resumes at 0");

    // chapter_won (D264).
    check(chapter_won(c1, 0ull) == 0 && chapter_won(c1, 0x805ull) == 3, "chapter_won counts the set flags");
    check(chapter_won(c1, ~0ull) == 12 && chapter_won(c1, 0xFFFull << 12) == 0, "and only the chapter's own");
    check(chapter_won(chapter_named("ch2", 3), 0xF000ull) == 3, "ch2's three rooms are bits 12 to 14");
    check(chapter_won(chapter_named("ch1", 13), ~0ull) == 12, "a room without a flag never counts");
}

// --- the chapter files of the game (D264) --------------------------------------
static void test_game_chapters() {
    static const char* const first[] = { "r01_corridor", 0, "r31_join_intro", "r24_lock", "r51_sema_intro" };
    for (u32 i = 0; i < 5; i++) {
        char path[64], room[64];
        std::snprintf(path, sizeof path, "data/chapters/ch%u.chapter", i + 1);
        std::snprintf(room, sizeof room, "tests/rooms/%s.room", first[i]);
        ChapterDef c;
        check(chapter_parse_file(path, &c), path);
        if (!first[i]) {                             // D362: Chapter 2 is The Lost Clicks, after three flags of older rooms
            check(c.count == 7 && c.first == 3 && chapter_clicks(c, 0) == 1 && chapter_clicks(c, 6) == 7 && !chapter_clicks(c, 7), "D362: its levels");
            check(chapter_bit(c, 0) == 15 && chapter_bit(c, 6) == 21 && !chapter_won(c, 0x7fffull) && chapter_won(c, 0x3f8000ull) == 7, "D362: and their flags");
            continue;
        }
        check(!chapter_clicks(c, 0), "a room is no level");
        check(c.count == (i == 0 ? 12u : i == 2 ? 4u : i == 4 ? 5u : 3u) && !std::strcmp(c.room[0], room), "D264: its rooms");
        check(chapter_bit(c, 0) == (int)i * 12, "D264: its name gives it its own flags");
    }
}

// --- room_press (D250): room_retry's rule for any key -------------------------
static void test_room_press() {
    bool down = false;
    PlatEvent fire_press = { PEV_KEY, PLK_FIRE, 1, 0, KEY_RAW_NONE };
    PlatEvent fire_release = { PEV_KEY, PLK_FIRE, 0, 0, KEY_RAW_NONE };
    PlatEvent retry_press = { PEV_KEY, PLK_RETRY, 1, 0, KEY_RAW_NONE };
    check(room_press(&fire_press, 1, PLK_FIRE, &down), "a press counts");
    check(down, "the press sets down");
    check(!room_press(&fire_press, 1, PLK_FIRE, &down), "a held key's repeat does not");
    check(!room_press(&fire_release, 1, PLK_FIRE, &down), "a release does not");
    check(!down, "the release lifts the key");
    check(room_press(&fire_press, 1, PLK_FIRE, &down), "a second press counts");
    check(!room_press(&retry_press, 1, PLK_FIRE, &down), "another key does not");
    check(down, "another key leaves the fire key down");
}

// --- D286: the glide ----------------------------------------------------------
static void test_glide() {
    static World w;
    static ForkRec forks[MAX_CLONES];
    std::memset(&w, 0, sizeof w);
    std::memset(forks, 0, sizeof forks);
    RoomGlide g;
    std::memset(&g, 0, sizeof g);
    w.player.cell_x = 3; w.player.cell_y = 2;
    glide_step(g, w, forks);
    check(g.on[0] && g.x[0] == 3.0f && g.y[0] == 2.0f, "D286: a new room starts on the cell");
    bool even = true;
    float last = 3.0f;
    w.player.dir = DIR_E;
    for (u32 t = 1; t <= 16; t++) {
        w.player.state = t % 8;
        if (t % 8 == 0) w.player.cell_x++;
        glide_step(g, w, forks);
        if (g.x[0] - last != 0.125f) even = false;
        last = g.x[0];
    }
    check(even && g.x[0] == 5.0f && g.y[0] == 2.0f, "D286: walking glides 1/8 cell a tick");
    w.player.state = 3;
    for (u32 i = 0; i < 3; i++) glide_step(g, w, forks);
    w.player.state = 0;
    glide_step(g, w, forks);
    check(g.x[0] > 5.0f && g.x[0] < 5.2f, "D286: a step given up slides back");
    glide_step(g, w, forks);
    check(g.x[0] == 5.0f, "D286: to the cell");
    w.player.dir = 0;
    glide_step(g, w, forks);
    check(g.dir[0] == DIR_E, "D292: standing still she keeps looking the way she went");
    w.player.cell_x = 9;
    glide_step(g, w, forks);
    check(g.x[0] == 9.0f, "D286: a far move is no glide");
    CloneRec& c = w.clone[2];
    c.active = 1; c.cur_x = 4; c.cur_y = 4; c.length = 20; c.cursor = 0;
    glide_step(g, w, forks);
    check(g.on[3] && g.x[3] == 4.0f, "D286: a clone starts on its cell");
    forks[2].input[0][0] = DIR_S;
    c.cursor = 1; c.pad0 = 1;
    glide_step(g, w, forks);
    check(g.y[3] == 4.125f && g.x[3] == 4.0f, "D286: a clone glides along its record");
    check(g.dir[3] == DIR_S, "D292: and looks that way");
    c.cursor = 20; c.pad0 = 5;
    glide_step(g, w, forks);
    glide_step(g, w, forks);
    check(g.y[3] == 4.0f, "D286: a finished clone stands on its cell");
    c.active = 0;
    glide_step(g, w, forks);
    check(!g.on[3] && g.dir[3] == 0, "D286: a clone that is gone is not kept");
}

int main() {
    test_layout();
    test_glide();
    test_rooms();
    test_seal_bound();
    test_world_untouched();
    test_cap();
    test_gate_shrink();
    test_pedestal();
    test_waits();
    test_borders();
    test_keys();
    test_replay();
    test_ghost();
    ghost_replay("r22_fork_puzzle", "tests/replays/r22_fork_puzzle.krpl");
    ghost_replay("r26_clone_lock", "tests/replays/r26_clone_lock.krpl");
    test_retry();
    test_chapter_parse();
    test_chapter_flags();
    test_game_chapters();
    test_room_press();
    std::printf("t-roomview checks=%d fails=%d\n", g_checks, g_fail);
    if (g_fail) { std::printf("FAIL t-roomview\n"); return 1; }
    std::printf("PASS t-roomview\n");
    return 0;
}
