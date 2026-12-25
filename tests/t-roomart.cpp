// t-roomart — M4l's suite (D275, D276): the flat rooms with artwork. Pure:
// no Vulkan, no platform object. The exact rect counts of every table room in
// both eras, the r01 pixels, the doors, the entities, the clones, the border
// and the refusals.
#include <cstdio>
#include <cstring>
#include "roomart.h"
#include "roomview.h"
#include "room_parse.h"

static int g_fail = 0;
static int g_checks = 0;

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

// The rects at the engine's size, far above a stack, static.
static UiQuad g_q[ART_QUADS_MAX];

// Load a room the way t-roomiso loads one: parse, compile, lay into the World.
static bool load_room(const char* name, World& w, u32& rw, u32& rh) {
    char path[128];
    std::snprintf(path, sizeof path, "tests/rooms/%s.room", name);
    RoomSource src;
    if (!room_parse_file(path, &src)) return false;
    RoomBin rb;
    room_compile(src, &rb, 0);
    lv_world_from_room(w, rb);
    rw = rb.w;
    rh = rb.h;
    return true;
}

// The topmost rect colour covering the logical pixel point (lx, ly): rects
// later in the frame are on top. 0 when nothing covers the point.
static u32 top_at(const ArtFrame& af, u32 lx, u32 ly) {
    for (u32 i = af.n; i > 0; i--) {
        const UiQuad& q = af.q[i - 1];
        if (q.x0 <= (float)lx && (float)lx < q.x1 &&
            q.y0 <= (float)ly && (float)ly < q.y1) return q.pal;
    }
    return 0;
}

// The topmost colour at art pixel (ax, ay) of cell (x, y).
static u32 top_cell(const ArtFrame& af, const RoomLayout& lay,
                    u32 x, u32 y, u32 ax, u32 ay) {
    u32 lx = lay.ox + x * lay.cell + (ax * lay.cell + 6) / 12;
    u32 ly = lay.oy + y * lay.cell + (ay * lay.cell + 6) / 12;
    return top_at(af, lx, ly);
}

// --- the exact rect counts (D276's table, tick 0, not recording) ----------------
struct Count { const char* name; u32 e1, e2; };
static const Count k_counts[] = {
    { "r01_corridor", 217, 259 },
    { "r02_detour", 300, 382 },
    { "r03_block", 286, 328 },
    { "r04_patrol", 376, 473 },
    { "r05_two_patrols", 487, 619 },
    { "r06_forbid", 377, 484 },
    { "r07_sema", 250, 292 },
    { "r08_sema_series", 307, 359 },
    { "r09_mutex", 283, 325 },
    { "r10_requester", 290, 342 },
    { "r11_forbid_long", 407, 530 },
    { "r12_mixed", 534, 633 },
    { "r21_fork_intro", 406, 505 },
    { "r22_fork_puzzle", 493, 607 },
    { "r23_fork_timing", 477, 607 },
};

static void test_counts() {
    for (const Count& c : k_counts) {
        World w;
        u32 rw, rh;
        if (!load_room(c.name, w, rw, rh)) { check(false, "room parses"); continue; }
        RoomLayout lay;
        check(room_layout(rw, rh, &lay), "room lays out");
        u32 x1 = lay.ox + rw * lay.cell, y1 = lay.oy + rh * lay.cell;
        for (u32 era = 1; era <= 2; era++) {
            ArtFrame af = { g_q, ART_QUADS_MAX, 0 };
            bool ok = art_room(w, rw, rh, era, false, &af);
            char what[160];
            std::snprintf(what, sizeof what, "%s era %u: true", c.name, era);
            check(ok, what);
            u32 want = (era == 1) ? c.e1 : c.e2;
            std::snprintf(what, sizeof what, "%s era %u: n %u want %u", c.name, era, af.n, want);
            check(ok && af.n == want, what);
            bool geo = true, col = true;
            for (u32 i = 0; i < af.n; i++) {
                const UiQuad& q = af.q[i];
                if (q.x0 != (float)(int)q.x0 || q.y0 != (float)(int)q.y0 ||
                    q.x1 != (float)(int)q.x1 || q.y1 != (float)(int)q.y1 ||
                    !(q.x1 > q.x0) || !(q.y1 > q.y0) ||
                    q.x0 < (float)lay.ox || q.x1 > (float)x1 ||
                    q.y0 < (float)lay.oy || q.y1 > (float)y1) geo = false;
                if (q.pal < 16 || q.pal > 31 ||
                    (era == 1 && q.pal >= 20 && q.pal <= 23)) col = false;
            }
            std::snprintf(what, sizeof what, "%s era %u: whole, sized, inside", c.name, era);
            check(geo, what);
            std::snprintf(what, sizeof what, "%s era %u: colours 16..31", c.name, era);
            check(col, what);
        }
    }
}

// --- r01_corridor's pixels (D276's features, both eras) --------------------------
static void test_r01() {
    World w;
    u32 rw, rh;
    if (!load_room("r01_corridor", w, rw, rh)) { check(false, "room parses"); return; }
    RoomLayout lay;
    room_layout(rw, rh, &lay);
    // Era 1 (Kickstart 1.3): wall body and brick, floor, dot, shadow, the
    // goal's plate edge and its arrow, Kitty.
    ArtFrame af = { g_q, ART_QUADS_MAX, 0 };
    check(art_room(w, rw, rh, 1, false, &af), "r01 era 1 draws");
    check(top_cell(af, lay, 3, 0, 3, 3) == 17, "r01 era 1: wall body");
    check(top_cell(af, lay, 3, 0, 3, 5) == 16, "r01 era 1: brick");
    check(top_cell(af, lay, 3, 0, 3, 11) == 16, "r01 era 1: seam");
    check(top_cell(af, lay, 3, 1, 3, 3) == 16, "r01 era 1: floor");
    check(top_cell(af, lay, 3, 1, 5, 5) == 18, "r01 era 1: dot");
    check(top_cell(af, lay, 3, 1, 3, 0) == 18, "r01 era 1: shadow");
    check(top_cell(af, lay, 6, 1, 1, 1) == 17, "r01 era 1: plate edge");
    check(top_cell(af, lay, 6, 1, 5, 3) == 19, "r01 era 1: exit arrow");
    check(top_cell(af, lay, 1, 1, 3, 3) == 19, "r01 era 1: Kitty");
    // Era 2 (Workbench 2): the same features in the era's colours.
    af.n = 0;
    check(art_room(w, rw, rh, 2, false, &af), "r01 era 2 draws");
    check(top_cell(af, lay, 3, 0, 3, 5) == 16, "r01 era 2: wall body");
    check(top_cell(af, lay, 3, 0, 0, 5) == 20, "r01 era 2: brick");
    check(top_cell(af, lay, 3, 2, 11, 5) == 21, "r01 era 2: seam");
    check(top_cell(af, lay, 3, 1, 3, 3) == 21, "r01 era 2: floor");
    check(top_cell(af, lay, 3, 1, 0, 5) == 16, "r01 era 2: dot");
    check(top_cell(af, lay, 3, 1, 3, 0) == 17, "r01 era 2: shadow");
    check(top_cell(af, lay, 6, 1, 1, 1) == 18, "r01 era 2: plate edge");
    check(top_cell(af, lay, 6, 1, 5, 3) == 22, "r01 era 2: exit arrow");
    check(top_cell(af, lay, 1, 1, 3, 3) == 22, "r01 era 2: Kitty");
}

// --- the doors (D276's gate and requester rules) ----------------------------------
static void test_doors() {
    World w;
    u32 rw, rh;
    RoomLayout lay;
    // r07_sema: shut with count 0, open with count 1.
    if (load_room("r07_sema", w, rw, rh)) {
        room_layout(rw, rh, &lay);
        ArtFrame af = { g_q, ART_QUADS_MAX, 0 };
        for (u32 era = 1; era <= 2; era++) {
            w.gate[0].count = 0;
            af.n = 0;
            check(art_room(w, rw, rh, era, false, &af), "r07 era draws");
            check(top_cell(af, lay, 4, 1, 5, 3) == 24, "r07 shut: the System's red");
            w.gate[0].count = 1;
            af.n = 0;
            check(art_room(w, rw, rh, era, false, &af), "r07 open era draws");
            u32 floor = (era == 1) ? 16 : 21;
            check(top_cell(af, lay, 4, 1, 5, 3) == floor, "r07 open: the floor shows");
            check(top_cell(af, lay, 4, 1, 1, 1) == 29, "r07 open: the semaphore's own");
        }
    } else check(false, "room parses");
    // D328: a jump is seen: she is half a cell higher at its top, and her shadow is on the floor.
    if (load_room("r01_corridor", w, rw, rh)) {
        room_layout(rw, rh, &lay);
        ArtFrame af = { g_q, ART_QUADS_MAX, 0 };
        u32 row[2];
        for (u32 k = 0; k < 2; k++) {
            w.player.jump_timer = k ? JUMP_TICKS / 2 : 0;
            af.n = 0;
            check(art_room(w, rw, rh, 1, false, &af), "D328: draws");
            row[k] = af.q[af.n - 1].y0;
        }
        check(row[0] - row[1] == (lay.cell + 1) / 2, "D328: half a cell up");
    } else check(false, "room parses");
    // r09_mutex and r21_fork_intro: shut at tick 0.
    if (load_room("r09_mutex", w, rw, rh)) {
        room_layout(rw, rh, &lay);
        ArtFrame af = { g_q, ART_QUADS_MAX, 0 };
        for (u32 era = 1; era <= 2; era++) {
            af.n = 0;
            check(art_room(w, rw, rh, era, false, &af), "r09 era draws");
            u32 a = (era == 1) ? 19 : 22;
            check(top_cell(af, lay, 4, 1, 5, 6) == a, "r09 shut: the mutex's accent");
        }
    } else check(false, "room parses");
    if (load_room("r21_fork_intro", w, rw, rh)) {
        room_layout(rw, rh, &lay);
        ArtFrame af = { g_q, ART_QUADS_MAX, 0 };
        for (u32 era = 1; era <= 2; era++) {
            af.n = 0;
            check(art_room(w, rw, rh, era, false, &af), "r21 era draws");
            u32 a = (era == 1) ? 19 : 22;
            check(top_cell(af, lay, 5, 2, 5, 5) == a, "r21 shut: the join's accent");
        }
    } else check(false, "room parses");
    // r10_requester: the requester's mark, then resolved.
    if (load_room("r10_requester", w, rw, rh)) {
        room_layout(rw, rh, &lay);
        ArtFrame af = { g_q, ART_QUADS_MAX, 0 };
        check(w.req[0].id != 0, "r10 carries the requester");
        for (u32 era = 1; era <= 2; era++) {
            w.req[0].state = 0;
            af.n = 0;
            check(art_room(w, rw, rh, era, false, &af), "r10 era draws");
            u32 a = (era == 1) ? 19 : 22;
            check(top_cell(af, lay, 4, 1, 1, 1) == a, "r10 unresolved: the ask");
            w.req[0].state |= REQ_RESOLVED;
            af.n = 0;
            check(art_room(w, rw, rh, era, false, &af), "r10 resolved era draws");
            u32 light = (era == 1) ? 17 : 18;
            check(top_cell(af, lay, 4, 1, 1, 1) == light, "r10 resolved: the open");
            w.req[0].state = 0;
        }
    } else check(false, "room parses");
}

// --- the entities (D276's rule 4) --------------------------------------------------
static void test_entities() {
    World w;
    u32 rw, rh;
    if (!load_room("r04_patrol", w, rw, rh)) { check(false, "room parses"); return; }
    RoomLayout lay;
    room_layout(rw, rh, &lay);
    check(w.ent[0].kind == E_PATROL, "r04 carries the patrol");
    // The nybble at its authored cell: the System's red at art pixel (2, 3).
    ArtFrame af = { g_q, ART_QUADS_MAX, 0 };
    for (u32 era = 1; era <= 2; era++) {
        af.n = 0;
        check(art_room(w, rw, rh, era, false, &af), "r04 era draws");
        u32 cx = (u32)((i64)lay.ox + ((i64)w.ent[0].x * (i64)lay.cell >> 16));
        u32 cy = (u32)((i64)lay.oy + ((i64)w.ent[0].y * (i64)lay.cell >> 16));
        u32 rx = cx + (2 * lay.cell + 6) / 12, ry = cy + (3 * lay.cell + 6) / 12;
        check(top_at(af, rx, ry) == 24, "r04: the patrol's red");
    }
    // Moved half a cell on (x 3.5): the red lands half a cell further west.
    w.ent[0].x = (i32)(3.5 * 65536.0);
    for (u32 era = 1; era <= 2; era++) {
        af.n = 0;
        check(art_room(w, rw, rh, era, false, &af), "r04 moved era draws");
        u32 cx = (u32)((i64)lay.ox + ((i64)w.ent[0].x * (i64)lay.cell >> 16));
        u32 cy = (u32)((i64)lay.oy + ((i64)w.ent[0].y * (i64)lay.cell >> 16));
        u32 rx = cx + (2 * lay.cell + 6) / 12, ry = cy + (3 * lay.cell + 6) / 12;
        check(top_at(af, rx, ry) == 24, "r04 moved: the red half a cell on");
        u32 k = (era == 1) ? 18 : 17;
        check(top_at(af, rx + lay.cell / 2, ry) == k, "r04 moved: the old red is gone");
    }
    // The same entity as a block: the crate.
    w.ent[0].kind = E_BLOCK;
    w.ent[0].x = (i32)(4 * 65536);
    for (u32 era = 1; era <= 2; era++) {
        af.n = 0;
        check(art_room(w, rw, rh, era, false, &af), "r04 block era draws");
        u32 cx = (u32)((i64)lay.ox + ((i64)w.ent[0].x * (i64)lay.cell >> 16));
        u32 cy = (u32)((i64)lay.oy + ((i64)w.ent[0].y * (i64)lay.cell >> 16));
        u32 bx = cx + (10 * lay.cell + 6) / 12, by = cy + (1 * lay.cell + 6) / 12;
        u32 b = (era == 1) ? 18 : 23;
        check(top_at(af, bx, by) == b, "r04 block: the crate's shade");
    }
}

// --- the clones (D276's rule 5) ------------------------------------------------------
static void test_clones() {
    World w;
    u32 rw, rh;
    if (!load_room("r23_fork_timing", w, rw, rh)) { check(false, "room parses"); return; }
    RoomLayout lay;
    room_layout(rw, rh, &lay);
    sim_clone_spawn(w, 0, 0, 4, (i32)(2 * 65536), (i32)(1 * 65536));
    sim_clone_spawn(w, 6, 0, 4, (i32)(3 * 65536), (i32)(1 * 65536));
    ArtFrame af = { g_q, ART_QUADS_MAX, 0 };
    check(art_room(w, rw, rh, 2, false, &af), "r23 era 2 draws");
    u32 cx0 = lay.ox + 2 * lay.cell, cy = lay.oy + 1 * lay.cell;
    u32 cx6 = lay.ox + 3 * lay.cell;
    u32 hx = (3 * lay.cell + 6) / 12, hy = (3 * lay.cell + 6) / 12;
    check(top_at(af, cx0 + hx, cy + hy) == 26, "clone 0: hair colour 26");
    check(top_at(af, cx6 + hx, cy + hy) == 27, "clone 6: hair colour 27");
}

// --- the border (D276's rule 6) -------------------------------------------------------
static void test_border() {
    World w;
    u32 rw, rh;
    if (!load_room("r01_corridor", w, rw, rh)) { check(false, "room parses"); return; }
    RoomLayout lay;
    room_layout(rw, rh, &lay);
    u32 base = 217, x1 = lay.ox + rw * lay.cell, y1 = lay.oy + rh * lay.cell;
    ArtFrame af = { g_q, ART_QUADS_MAX, 0 };
    // None at tick 0: no rect outside the room.
    af.n = 0;
    check(art_room(w, rw, rh, 1, false, &af), "border: none draws");
    bool inside = true;
    for (u32 i = 0; i < af.n; i++) {
        const UiQuad& q = af.q[i];
        if (q.x0 < (float)lay.ox || q.x1 > (float)x1 ||
            q.y0 < (float)lay.oy || q.y1 > (float)y1) inside = false;
    }
    check(inside && af.n == base, "border: none is the room alone");
    // Recording: four rects in 28.
    af.n = 0;
    check(art_room(w, rw, rh, 1, true, &af), "border: recording draws");
    check(af.n == base + 4 && top_at(af, lay.ox - 2, lay.oy - 2) == 28 &&
          top_at(af, lay.ox - 2, lay.oy + 2) == 28 &&
          top_at(af, lay.ox + 2, y1 + 2) == 28 &&
          top_at(af, x1 + 2, lay.oy + 2) == 28, "border: recording is 28 on four sides");
    // Frozen: 26.
    w.tasks.frozen = 1;
    af.n = 0;
    check(art_room(w, rw, rh, 1, false, &af), "border: frozen draws");
    check(af.n == base + 4 && top_at(af, lay.ox - 2, lay.oy - 2) == 26,
          "border: frozen is 26");
    // Recording before frozen: 28 wins.
    af.n = 0;
    check(art_room(w, rw, rh, 1, true, &af), "border: recording and frozen draw");
    check(af.n == base + 4 && top_at(af, lay.ox - 2, lay.oy - 2) == 28,
          "border: recording comes before frozen");
    // Lost before recording: 24 wins.
    w.player.lose = 1;
    af.n = 0;
    check(art_room(w, rw, rh, 1, true, &af), "border: lost and recording draw");
    check(af.n == base + 4 && top_at(af, lay.ox - 2, lay.oy - 2) == 24,
          "border: lost comes before recording");
    // Won before lost: 29 wins.
    w.player.win = 1;
    af.n = 0;
    check(art_room(w, rw, rh, 1, true, &af), "border: won and lost draw");
    check(af.n == base + 4 && top_at(af, lay.ox - 2, lay.oy - 2) == 29,
          "border: won comes before lost");
}

// --- the refusals and the capacity (D276's rules) --------------------------------------
static void test_refuse() {
    World w;
    u32 rw, rh;
    if (!load_room("r01_corridor", w, rw, rh)) { check(false, "room parses"); return; }
    RoomLayout lay;
    room_layout(rw, rh, &lay);
    ArtFrame af = { g_q, ART_QUADS_MAX, 0 };
    af.n = 0;
    check(!art_room(w, rw, rh, 0, false, &af) && af.n == 0, "era 0 refused, n 0");
    af.n = 0;
    check(!art_room(w, rw, rh, 3, false, &af) && af.n == 0, "era 3 refused, n 0");
    // A room with pedestals is a 3D one: refused.
    World lw;
    u32 lw_w, lw_h;
    if (load_room("r24_lock", lw, lw_w, lw_h)) {
        ArtFrame lf = { g_q, ART_QUADS_MAX, 0 };
        lf.n = 0;
        check(!art_room(lw, lw_w, lw_h, 1, false, &lf) && lf.n == 0,
              "r24_lock refused, n 0");
    } else check(false, "room parses");
    // A cap exactly the needed number passes, in both eras.
    for (u32 era = 1; era <= 2; era++) {
        u32 want = (era == 1) ? 217 : 259;
        ArtFrame cf = { g_q, want, 0 };
        check(art_room(w, rw, rh, era, false, &cf) && cf.n == want,
              "cap exactly the count passes");
    }
    // A cap of 100: false, n 100, and q[100] untouched.
    g_q[100].x0 = -123.0f;
    g_q[100].pal = 77;
    ArtFrame sf = { g_q, 100, 0 };
    check(!art_room(w, rw, rh, 1, false, &sf), "cap 100 refused");
    check(sf.n == 100, "cap 100: n is 100");
    check(g_q[100].x0 == -123.0f && g_q[100].pal == 77, "cap 100: q[100] untouched");
}

int main() {
    test_counts();
    test_r01();
    test_doors();
    test_entities();
    test_clones();
    test_border();
    test_refuse();
    std::printf("t-roomart checks=%d fails=%d\n", g_checks, g_fail);
    if (g_fail) { std::printf("FAIL t-roomart\n"); return 1; }
    std::printf("PASS t-roomart\n");
    return 0;
}
