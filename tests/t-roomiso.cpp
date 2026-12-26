// t-roomiso — M4j's suite (D268 to D270): the room in isometric 3D. Pure:
// no Vulkan, no platform object. The placement pins, the four exact rooms,
// every room's draws, the corner order, the middle, the gate shrink, the
// clones, the capacity guard, the mesh draw and the border.
#include <cstdio>
#include <cstring>
#include <cmath>
#include "roomiso.h"
#include "room_parse.h"
#include "hub_parse.h"
#include "solve.h"

static int g_fail = 0;
static int g_checks = 0;

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

// The scene's arrays at the engine's sizes, far above a stack, static.
static IsoVert g_v[62000];
static u16 g_ix[93000];

static void scene_init(IsoScene& s) {
    s.v = g_v;
    s.ix = g_ix;
    s.capv = 62000;
    s.capi = 93000;
    s.fine = false;
    s.nv = 0;
    s.ni = 0;
    s.ndraw = 0;
}

// --- the placement pins (D268) ------------------------------------------------
static void test_place() {
    IsoScene s;
    check(iso_place(8, 3, &s) && std::fabs(s.scale - 1.75f) < 0.0001f &&
          std::fabs(s.ox - 1.0f) < 0.0001f && std::fabs(s.oy - 2.375f) < 0.0001f,
          "place 8x3 is 1.75 at 1,2.375");
    check(iso_place(14, 5, &s) && std::fabs(s.scale - 26.0f / 19.0f) < 0.0001f &&
          std::fabs(s.ox + 30.0f / 19.0f) < 0.0001f &&
          std::fabs(s.oy - 30.0f / 19.0f) < 0.0001f,
          "place 14x5 is 26/19 at -30/19,30/19");
    check(iso_place(16, 5, &s) && std::fabs(s.scale - 26.0f / 21.0f) < 0.0001f &&
          std::fabs(s.ox + 40.0f / 21.0f) < 0.0001f &&
          std::fabs(s.oy - 40.0f / 21.0f) < 0.0001f,
          "place 16x5 is 26/21 at -40/21,40/21");
    check(!iso_place(0, 5, &s), "place 0x5 refused");
    check(!iso_place(5, 0, &s), "place 5x0 refused");
    check(!iso_place(129, 5, &s), "place 129x5 refused");
    check(!iso_place(30, 30, &s), "place 30x30 refused (w + h over 52)");
}

// --- the four exact rooms (D269) -------------------------------------------------
struct Exact { const char* name; u32 nv, ni, ndraw; float scale, ox, oy; };
static const Exact k_exact[] = {
    { "r01_corridor", 264, 396, 2, 1.7500f, 1.0000f, 2.3750f },
    { "r12_mixed", 624, 936, 2, 1.5294f, -1.1765f, 1.1765f },
    { "r22_fork_puzzle", 680, 1020, 2, 1.3684f, -1.5789f, 1.5789f },
    { "r25_two_locks", 392, 588, 2, 1.7500f, -0.7500f, 2.3750f },
};

static void test_exact() {
    for (const Exact& e : k_exact) {
        char path[128];
        std::snprintf(path, sizeof path, "tests/rooms/%s.room", e.name);
        RoomSource src;
        if (!room_parse_file(path, &src)) { check(false, "room parses"); continue; }
        RoomBin rb;
        room_compile(src, &rb, 0);
        World w;
        lv_world_from_room(w, rb);
        IsoScene s;
        scene_init(s);
        bool ok = iso_room(w, rb.w, rb.h, 0, 0, &s);
        char what[160];
        std::snprintf(what, sizeof what, "%s: exact nv %u", e.name, e.nv);
        check(ok && s.nv == e.nv, what);
        std::snprintf(what, sizeof what, "%s: exact ni %u", e.name, e.ni);
        check(s.ni == e.ni, what);
        std::snprintf(what, sizeof what, "%s: exact ndraw %u", e.name, e.ndraw);
        check(s.ndraw == e.ndraw, what);
        std::snprintf(what, sizeof what, "%s: scale %0.4f", e.name, e.scale);
        check(std::fabs(s.scale - e.scale) < 0.0001f, what);
        std::snprintf(what, sizeof what, "%s: origin %0.4f,%0.4f", e.name, e.ox, e.oy);
        check(std::fabs(s.ox - e.ox) < 0.0001f && std::fabs(s.oy - e.oy) < 0.0001f, what);
    }
}

// --- every room in tests/rooms/ (D269) ------------------------------------------
static const char* k_rooms[] = {
    "r01_corridor", "r02_detour", "r03_block", "r04_patrol", "r05_two_patrols",
    "r06_forbid", "r07_sema", "r08_sema_series", "r09_mutex", "r10_requester",
    "r11_forbid_long", "r12_mixed", "r21_fork_intro", "r22_fork_puzzle",
    "r23_fork_timing", "r24_lock", "r25_two_locks", "r26_clone_lock",
    "r31_join_intro", "r32_join_wait", "r33_join_merge", "r34_join_two", "r43_forkjoin", "r51_sema_intro",
    "r52_sema_return", "r53_sema_two", "r54_sema_lock", "r55_finale", "r02_gaps", "r07_one_pass", "r08_zigzag", "r10_two_doors",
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
        IsoScene s;
        scene_init(s);
        bool ok = iso_room(w, rb.w, rb.h, 0, 0, &s);
        char what[160];
        std::snprintf(what, sizeof what, "%s: iso_room true at tick 0", name);
        check(ok, what);
        std::snprintf(what, sizeof what, "%s: every index below nv", name);
        bool idx_ok = true;
        for (u32 i = 0; i < s.ni; i++) {
            if (s.ix[i] >= s.nv) { idx_ok = false; break; }
        }
        check(idx_ok, what);
        std::snprintf(what, sizeof what, "%s: ni is a multiple of 3", name);
        check(s.ni % 3 == 0, what);
        std::snprintf(what, sizeof what, "%s: the draws cover 0 to ni without a gap", name);
        bool cover = s.ndraw > 0 && s.draw[0].first == 0;
        u32 end = 0;
        for (u32 i = 0; cover && i < s.ndraw; i++) {
            if (s.draw[i].first != end) { cover = false; break; }
            end = s.draw[i].first + s.draw[i].count;
        }
        check(cover && end == s.ni, what);
        // The corner order (D268): every triangle of draw 0 faces the
        // camera — n = (b - a) x (c - a) has n.x + n.y + n.z < 0.
        std::snprintf(what, sizeof what, "%s: every draw-0 triangle faces the camera", name);
        bool wind = true;
        u32 n0 = s.draw[0].count;
        for (u32 t = 0; t + 2 < n0; t += 3) {
            const IsoVert& va = g_v[s.ix[t]];
            const IsoVert& vb = g_v[s.ix[t + 1]];
            const IsoVert& vc = g_v[s.ix[t + 2]];
            float u[3] = { vb.p[0] - va.p[0], vb.p[1] - va.p[1], vb.p[2] - va.p[2] };
            float vv[3] = { vc.p[0] - va.p[0], vc.p[1] - va.p[1], vc.p[2] - va.p[2] };
            float n[3] = { u[1] * vv[2] - u[2] * vv[1],
                           u[2] * vv[0] - u[0] * vv[2],
                           u[0] * vv[1] - u[1] * vv[0] };
            if (!(n[0] + n[1] + n[2] < 0.0f)) { wind = false; break; }
        }
        check(wind, what);
    }
}

// --- the room is in the middle (D268) --------------------------------------------
static void test_middle() {
    char path[128];
    std::snprintf(path, sizeof path, "tests/rooms/r01_corridor.room");
    RoomSource src;
    if (!room_parse_file(path, &src)) { check(false, "room parses"); return; }
    RoomBin rb;
    room_compile(src, &rb, 0);
    World w;
    lv_world_from_room(w, rb);
    IsoScene s;
    scene_init(s);
    check(iso_room(w, rb.w, rb.h, 0, 0, &s), "the middle room draws");
    // Every face is 4 vertices and 6 indices, so draw 0 holds (count / 6) * 4
    // of them. The camera looks at world (8, 5): min x + max x is 16 and
    // min y + max y is 10 over those vertices.
    u32 nv0 = (s.draw[0].count / 6u) * 4u;
    float minx = 1e30f, maxx = -1e30f, miny = 1e30f, maxy = -1e30f;
    for (u32 i = 0; i < nv0; i++) {
        const IsoVert& v = g_v[i];
        if (v.p[0] < minx) minx = v.p[0];
        if (v.p[0] > maxx) maxx = v.p[0];
        if (v.p[1] < miny) miny = v.p[1];
        if (v.p[1] > maxy) maxy = v.p[1];
    }
    check(std::fabs(minx + maxx - 16.0f) < 0.001f &&
          std::fabs(miny + maxy - 10.0f) < 0.001f,
          "the room sits in the middle of the camera");
}

// --- the gate that opens gets lower (D269) ---------------------------------------
static void test_gate() {
    char path[128];
    std::snprintf(path, sizeof path, "tests/rooms/r07_sema.room");
    RoomSource src;
    if (!room_parse_file(path, &src)) { check(false, "room parses"); return; }
    RoomBin rb;
    room_compile(src, &rb, 0);
    World w;
    lv_world_from_room(w, rb);
    check(w.gate[0].kind == G_SEMA && w.gate[0].pos != 0, "the room carries its semaphore");
    // Closed: the semaphore gate's block tops at 0.7 cells.
    w.gate[0].count = 0;
    IsoScene s;
    scene_init(s);
    check(iso_room(w, rb.w, rb.h, 0, 0, &s), "the closed gate room draws");
    float zc = -1e30f;
    bool found = false;
    for (u32 i = 0; i < s.nv; i++) {
        if (s.v[i].c[0] != 10) continue;
        found = true;
        if (s.v[i].p[2] > zc) zc = s.v[i].p[2];
    }
    check(found, "the closed gate holds palette-10 vertices");
    check(std::fabs(zc - 0.7f * s.scale) < 0.0001f, "the closed gate tops at 0.7 times the scale");
    // Open: the same block tops at 0.05 cells.
    w.gate[0].count = 1;
    scene_init(s);
    check(iso_room(w, rb.w, rb.h, 0, 0, &s), "the open gate room draws");
    float zo = -1e30f;
    found = false;
    for (u32 i = 0; i < s.nv; i++) {
        if (s.v[i].c[0] != 10) continue;
        found = true;
        if (s.v[i].p[2] > zo) zo = s.v[i].p[2];
    }
    check(found, "the open gate holds palette-10 vertices");
    check(std::fabs(zo - 0.05f * s.scale) < 0.0001f, "the open gate tops at 0.05 times the scale");
    check(zo < zc, "the open gate is lower than the closed one");
}

// --- the clones (D269) -----------------------------------------------------------
static void test_clones() {
    char path[128];
    std::snprintf(path, sizeof path, "tests/rooms/r23_fork_timing.room");
    RoomSource src;
    if (!room_parse_file(path, &src)) { check(false, "room parses"); return; }
    RoomBin rb;
    room_compile(src, &rb, 0);
    World w;
    lv_world_from_room(w, rb);
    sim_clone_spawn(w, 0, 0, 8, (i32)(1 << 16), (i32)(1 << 16));
    sim_clone_spawn(w, 1, 0, 8, (i32)(2 << 16), (i32)(2 << 16));
    IsoScene s;
    scene_init(s);
    check(iso_room(w, rb.w, rb.h, 0, 0, &s), "the cloned room draws");
    check(s.ndraw == 4, "the two clones add two draws (room, clones, Kitty)");
    // The clones' blocks: 12 vertices each, in slot order, before Kitty's
    // own 12. Both draws hold palette-5 vertices.
    bool pal5 = s.nv >= 36u;
    for (u32 i = s.nv - 36u; pal5 && i < s.nv - 12u; i++) {
        if (s.v[i].c[0] != 5) pal5 = false;
    }
    check(pal5, "both clone draws hold palette-5 vertices");
}

// --- too small (D268) ---------------------------------------------------------------
static void test_small() {
    char path[128];
    std::snprintf(path, sizeof path, "tests/rooms/r01_corridor.room");
    RoomSource src;
    if (!room_parse_file(path, &src)) { check(false, "room parses"); return; }
    RoomBin rb;
    room_compile(src, &rb, 0);
    World w;
    lv_world_from_room(w, rb);
    // capv 101: the vertices stop within it and v[101] stays untouched.
    IsoScene s;
    scene_init(s);
    s.capv = 101;
    g_v[101].c[0] = 77;
    check(!iso_room(w, rb.w, rb.h, 0, 0, &s), "capv 101 refuses");
    check(s.nv <= 101, "nv stays within capv");
    check(g_v[101].c[0] == 77, "v[101] untouched");
    // capi 101: the indices stop within it and ix[101] stays untouched.
    scene_init(s);
    s.capi = 101;
    g_ix[101] = 4321;
    check(!iso_room(w, rb.w, rb.h, 0, 0, &s), "capi 101 refuses");
    check(s.ni <= 101, "ni stays within capi");
    check(g_ix[101] == 4321, "ix[101] untouched");
}

// --- the mesh draw (D269) -----------------------------------------------------------
static const AsVert g_mesh_v[3] = {
    { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, 1, 200, { 0.0f, 0.0f } },
    { { 1.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 1.0f }, 1, 120, { 0.0f, 0.0f } },
    { { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, 1, 60, { 0.0f, 0.0f } },
};
static const u16 g_mesh_i[3] = { 0, 1, 2 };

static void test_mesh() {
    char path[128];
    std::snprintf(path, sizeof path, "tests/rooms/r01_corridor.room");
    RoomSource src;
    if (!room_parse_file(path, &src)) { check(false, "room parses"); return; }
    RoomBin rb;
    room_compile(src, &rb, 0);
    World w;
    lv_world_from_room(w, rb);
    AsMesh cat;
    cat.id = 1;
    cat.nv = 3;
    cat.ni = 3;
    cat.v = g_mesh_v;
    cat.idx = g_mesh_i;
    IsoScene s;
    scene_init(s);
    check(iso_room(w, rb.w, rb.h, &cat, 24, &s), "the meshed room draws");
    check(s.ndraw == 2, "the meshed room holds the room and Kitty");
    const IsoDraw& k = s.draw[s.ndraw - 1];   // Kitty is drawn last
    check(k.count == 3, "Kitty's draw has 3 indices");
    check(std::fabs(k.w - 0.5f) < 0.0001f, "w is 0.5 at tick 24");
    // Kitty's vertices are the mesh's three: palette 7 + pal_off, the shade
    // from the vertex, and p and q differ as the mesh's do, times the scale.
    bool ok = s.nv >= 3u;
    for (u32 i = 0; ok && i < 3u; i++) {
        const IsoVert& v = g_v[s.nv - 3u + i];
        const AsVert& a = g_mesh_v[i];
        if (v.c[0] != (u8)(7 + a.pal_off)) { ok = false; break; }
        if (v.c[1] != a.shade) { ok = false; break; }
        for (int j = 0; j < 3; j++) {
            if (std::fabs((v.p[j] - v.q[j]) - s.scale * (a.p[j] - a.q[j])) > 0.0001f) {
                ok = false;
                break;
            }
        }
    }
    check(ok, "Kitty's draw carries the mesh");
}

// --- the border (D269) ---------------------------------------------------------------
static bool border_ok(const UiFrame& uf, u8 pal) {
    if (uf.nrect != 4 || uf.nquad != 4) return false;
    static const float k_exp[4][4] = {
        { 2.0f, 2.0f, 318.0f, 5.0f },
        { 2.0f, 251.0f, 318.0f, 254.0f },
        { 2.0f, 5.0f, 5.0f, 251.0f },
        { 315.0f, 5.0f, 318.0f, 251.0f },
    };
    for (u32 i = 0; i < 4; i++) {
        const UiQuad& q = uf.quads[i];
        if (q.pal != pal) return false;
        if (q.x0 != k_exp[i][0] || q.y0 != k_exp[i][1] ||
            q.x1 != k_exp[i][2] || q.y1 != k_exp[i][3]) return false;
        if (q.u0 != 0.0f || q.v0 != 0.0f || q.u1 != 0.0f || q.v1 != 0.0f) return false;
        if (q.pad[0] || q.pad[1] || q.pad[2]) return false;
    }
    return true;
}

static void test_border() {
    static World g_w[1];
    World& w = g_w[0];
    std::memset(&w, 0, sizeof w);
    UiFrame uf;
    iso_border(w, false, &uf);
    check(uf.nquad == 0 && uf.nrect == 0, "a plain World has no border");
    w.player.win = 1;
    iso_border(w, false, &uf);
    check(border_ok(uf, 6), "won draws four palette-6 rects");
    w.player.win = 0;
    w.player.lose = 1;
    iso_border(w, false, &uf);
    check(border_ok(uf, 14), "lost draws four palette-14 rects");
    w.player.lose = 0;
    iso_border(w, true, &uf);
    check(border_ok(uf, 5), "recording draws four palette-5 rects");
    w.tasks.frozen = 1;
    iso_border(w, false, &uf);
    check(border_ok(uf, 11), "frozen draws four palette-11 rects");
    w.tasks.frozen = 0;
    w.player.win = 1;
    w.player.lose = 1;
    iso_border(w, false, &uf);
    check(border_ok(uf, 6), "won comes before lost");
}

// --- the hub (D282) --------------------------------------------------------------
static bool box_of(const IsoScene& s, const IsoDraw& d, float* x, float* y) {
    float lo[2] = { 1e9f, 1e9f }, hi[2] = { -1e9f, -1e9f };
    for (u32 i = d.first; i < d.first + d.count; i++) {
        const IsoVert& v = s.v[s.ix[i]];
        for (u32 k = 0; k < 2; k++) {
            float p = (v.p[k] - (k ? s.oy : s.ox)) / s.scale;
            if (p < lo[k]) lo[k] = p;
            if (p > hi[k]) hi[k] = p;
        }
    }
    *x = (lo[0] + hi[0]) / 2;
    *y = (lo[1] + hi[1]) / 2;
    return d.count > 0;
}
static u32 of_pal(const IsoScene& s, u8 pal) {
    u32 n = 0;
    for (u32 i = 0; i < s.nv; i++) n += s.v[i].c[0] == pal;
    return n;
}

static void test_hub() {
    static HubDef d;
    static RoomBin rb;
    static World w;
    static HubState h;
    static HubFields hf;
    check(hub_parse_file("tests/hub/hub_v0.hub", &d) && room_compile_file(d.room, &rb, 0), "D282: the hub loads");
    lv_world_from_room(w, rb);
    check(hub_init(h, hf, d, w, rb.w, rb.h), "D282: hub_init");
    HubGame g;
    std::memset(&g, 0, sizeof g);
    g.count = 4;
    for (u32 i = 0; i < 4; i++) g.ch[i].rooms = 3;
    g.ch[0].open = g.ch[1].open = 1;
    g.ch[0].won = 3;
    hub_kitty_init(g.kitty, d, 1);
    IsoScene s;
    scene_init(s);
    check(iso_hub(w, h, hf, d, g, 0, 0, &s) && s.ndraw == 2, "D282: the hub draws, Kitty last");
    u32 dark = of_pal(s, 12), lit = of_pal(s, 4);
    check(dark > 0 && lit > 0, "D282: two buildings are lit and the others dark");
    float x = 0, y = 0;
    check(box_of(s, s.draw[1], &x, &y) && std::fabs(x - 9.5f) < 0.01f && std::fabs(y - 2.5f) < 0.01f,
          "D282: she stands at the shop");
    g.kitty.timer = 4;
    g.kitty.dir = 1;
    scene_init(s);
    iso_hub(w, h, hf, d, g, 0, 0, &s);
    check(box_of(s, s.draw[1], &x, &y) && std::fabs(x - 9.0f) < 0.01f && std::fabs(y - 2.5f) < 0.01f,
          "D282: halfway a step she is between the cells");
    g.count = d.place_count;
    for (u32 i = 0; i < g.count; i++) g.ch[i].open = g.ch[i].rooms = 1;
    scene_init(s);
    iso_hub(w, h, hf, d, g, 0, 0, &s);
    check(of_pal(s, 12) == 0 && of_pal(s, 4) > lit, "D282: all open, none is dark");
    u32 nv = s.nv, ni = s.ni;
    u64 before = hub_hash(h);
    for (u32 t = 0; t < 500; t++) {
        hub_tick(h, hf);
        scene_init(s);
        if (!iso_hub(w, h, hf, d, g, 0, t, &s) || s.nv != nv || s.ni != ni) { check(false, "D282: every tick draws the same parts"); break; }
    }
    check(hub_hash(h) != before, "D282: the residents walk");
    scene_init(s);
    s.capv = nv - 1;
    check(!iso_hub(w, h, hf, d, g, 0, 0, &s) && s.nv < nv, "D282: too little room is refused");
}

// --- the marks of a counted gate (D281) --------------------------------------------
static void test_count_marks() {
    RoomSource src;
    RoomBin rb;
    check(room_parse_file("tests/rooms/r34_join_two.room", &src), "D281: r34 parses");
    room_compile(src, &rb, 0);
    static World w;
    lv_world_from_room(w, rb);
    IsoScene s;
    u32 green[3] = {}, red[3] = {};
    for (u32 n = 0; n < 3; n++) {
        if (n) sim_clone_spawn(w, n - 1, 0, 1, 5 << 16, 2 << 16);
        scene_init(s);
        iso_room(w, rb.w, rb.h, 0, 0, &s);
        green[n] = of_pal(s, 6);
        red[n] = of_pal(s, 14);
    }
    check(red[0] == 24 && red[1] == 12 && red[2] == 0, "D281: a red mark for each clone still missing");
    check(green[1] == green[0] + 12 && green[2] == green[0] + 24, "D281: a green one for each that is there");
}

// --- the counting semaphore and its pads (D293, D294) ------------------------------
static void test_sema_marks() {
    RoomSource src;
    RoomBin rb;
    check(room_parse_file("tests/rooms/r53_sema_two.room", &src), "D293: r53 parses");
    room_compile(src, &rb, 0);
    static World w;
    lv_world_from_room(w, rb);
    IsoScene s;
    u32 green[3] = {}, red[3] = {}, kitty[2] = {};
    for (u32 n = 0; n < 3; n++) {        // free places: 2, 1, 0; Kitty has the first taken one
        w.gate[0].count = 2 - n;
        w.pad[2].state = (1u << n) - 1;
        scene_init(s);
        check(iso_room(w, rb.w, rb.h, 0, 0, &s), "D293: it draws");
        green[n] = of_pal(s, 6);
        red[n] = of_pal(s, 14);
    }
    check(green[0] == green[1] + 12 && green[1] == green[2] + 12, "D293: a green mark for each free place");
    check(red[1] == red[0] + 12 && red[2] == red[1] + 12, "D293: a red one for each that is taken");
    for (u32 n = 0; n < 2; n++) {
        w.pad[2].state = n;
        scene_init(s);
        iso_room(w, rb.w, rb.h, 0, 0, &s, 0, 5);
        kitty[n] = of_pal(s, 7);
    }
    check(kitty[1] == kitty[0] + 12, "D293: the exit pad shows that Kitty has a place");
    // D318: the Heart is a hall of stone: its materials, its light, and nothing of it elsewhere.
    u32 used = 0;
    for (u32 i = 0; i < s.nv; i++) used |= 1u << s.v[i].c[0];
    check((used >> 16 & 0xE7u) == 0xE7u, "D318: floor, brick, edge, blocks, portal and crystals are in the picture");
    check(s.at[3] == 1.0f && s.at[2] == s.scale && s.nlight >= 2 && s.nlight <= 4, "D318: it brings its light");
    check(s.portal[3] == 1.0f && s.who[0][0] == (float)w.player.cell_x + 0.5f, "D318: and Kathy's shadow");
    u32 lit = 0, dim = 0;                // a wall keeps the light from a part of the floor
    for (u32 i = 0; i < s.nv; i++)
        if (s.v[i].c[0] == 16) (s.v[i].c[1] > 200 ? lit : dim)++;
    check(lit > 50 && dim > 50, "D318: the floor has light and shadow");
    scene_init(s);
    s.at[3] = 1.0f;
    s.nlight = 3;
    check(iso_room(w, rb.w, rb.h, 0, 0, &s, 0, 4) && s.at[3] == 0.0f && s.nlight == 0, "D318: only in the Heart");

    // D297: lock 1 has one gold cube on its pedestal and one over its door, lock 2 two of each.
    check(room_parse_file("tests/rooms/r55_finale.room", &src), "D297: r55 parses");
    room_compile(src, &rb, 0);
    lv_world_from_room(w, rb);
    u32 gold[2] = {};
    for (u32 n = 0; n < 2; n++) {
        if (n) w.pad[6].kind = 0;        // lock 2's pedestal gone: one lock left, no numbers
        w.tasks.frozen = 0;
        scene_init(s);
        iso_room(w, rb.w, rb.h, 0, 0, &s, 0, 5);
        gold[n] = of_pal(s, 7);
    }
    check(rb.gate[4].kind == G_MUTEX && gold[0] == gold[1] + 6 * 12, "D297: two locks are numbered, one is not");
    w.tasks.frozen = 1;
    scene_init(s);
    iso_room(w, rb.w, rb.h, 0, 0, &s, 0, 5);
    check(of_pal(s, 7) == gold[1] + 11 * 12, "D300: the keyboard's 11 keys light up while the world is frozen");

    // D301: the swarm's room loads and fits the picture.
    check(room_parse_file("data/story/swarm.room", &src), "D301: the swarm parses");
    room_compile(src, &rb, 0);
    lv_world_from_room(w, rb);
    scene_init(s);
    check(iso_room(w, rb.w, rb.h, 0, 0, &s, 0, 5), "D301: and draws");
}

// --- the artwork (D291) ------------------------------------------------------------
static bool faces_camera(const IsoScene& s, u32 d = 0, u32 spare = 0) {   // spare: how many may turn away: halves of bent leaves
    for (u32 t = s.draw[d].first; t + 2 < s.draw[d].first + s.draw[d].count; t += 3) {
        const float *a = s.v[s.ix[t]].p, *b = s.v[s.ix[t + 1]].p, *c = s.v[s.ix[t + 2]].p;
        float u[3], v[3];
        for (int k = 0; k < 3; k++) { u[k] = b[k] - a[k]; v[k] = c[k] - a[k]; }
        float n = u[1] * v[2] - u[2] * v[1] + u[2] * v[0] - u[0] * v[2] + u[0] * v[1] - u[1] * v[0];
        if (n > 0.00001f && !spare--) return false;     // a gable's second triangle has no area
    }
    return true;
}

static void test_art_rooms() {
    for (const char* name : k_rooms) {
        char path[128], what[160];
        std::snprintf(path, sizeof path, "tests/rooms/%s.room", name);
        RoomSource src;
        if (!room_parse_file(path, &src)) { check(false, "D291: room parses"); continue; }
        RoomBin rb;
        room_compile(src, &rb, 0);
        World w;
        lv_world_from_room(w, rb);
        IsoScene s;
        scene_init(s);
        for (u32 era = 1; era <= 5; era++) {
            scene_init(s);
            bool ok = iso_room(w, rb.w, rb.h, 0, 0, &s, 0, era);
            for (u32 i = 0; i < s.ni; i++) ok = ok && s.ix[i] < s.nv;
            for (u32 i = 0; i < s.draw[0].count / 6 * 4; i++) ok = ok && s.v[i].c[0] < 24;
            std::snprintf(what, sizeof what, "D291: %s era %u draws, in its colours", name, era);
            check(ok, what);
            std::snprintf(what, sizeof what, "D291: %s era %u faces the camera", name, era);
            check(faces_camera(s), what);
            // Art bible 2.3: the room and its things, 4400 triangles in L3.
            std::snprintf(what, sizeof what, "D291: %s era %u within the budget", name, era);
            check(s.draw[0].count / 3 <= 4400, what);
        }
        scene_init(s);
        s.capv = 301;
        g_v[301].c[0] = 77;
        check(!iso_room(w, rb.w, rb.h, 0, 0, &s, 0, 3) && s.nv <= 301 && g_v[301].c[0] == 77, "D291: too little room is refused");
    }
}

static float top_of(const IsoScene& s, u8 pal) {
    float z = -1.0f;
    for (u32 i = 0; i < s.nv; i++) if (s.v[i].c[0] == pal && s.v[i].p[2] > z) z = s.v[i].p[2];
    return z / s.scale;
}

static void test_art_gate() {
    RoomSource src;
    RoomBin rb;
    static World w;
    check(room_parse_file("tests/rooms/r07_sema.room", &src), "D291: r07 parses");
    room_compile(src, &rb, 0);
    lv_world_from_room(w, rb);
    for (u32 era = 1; era <= 4; era++) {
        IsoScene s;
        w.gate[0].count = 0;
        scene_init(s);
        iso_room(w, rb.w, rb.h, 0, 0, &s, 0, era);
        check(std::fabs(top_of(s, 10) - 0.7f) < 0.001f && of_pal(s, 14) == 24, "D291: a closed gate is up, two red lamps");
        w.gate[0].count = 1;
        scene_init(s);
        iso_room(w, rb.w, rb.h, 0, 0, &s, 0, era);
        check(std::fabs(top_of(s, 10) - 0.05f) < 0.001f && of_pal(s, 14) == 0, "D291: an open one is down, none red");
    }
}

// What the renderer keeps (rv_build_vp): x + y + 2z from -2 to 32. The sea's far ends may go past
// it, they are off the screen.
static bool in_depth(const IsoScene& s) {
    for (u32 i = 0; i < s.nv; i++) {
        const float* p = s.v[i].p;
        float d = p[0] + p[1] + 2.0f * p[2], sx = (p[0] - p[1] - 3.0f) * 0.8944272f, sy = (p[0] + p[1]) * 0.4472136f - p[2] - 4.708204f;
        if (sx > -12.5f && sx < 12.5f && sy > -10.0f && sy < 10.0f && (d < -2.0f || d > 32.0f)) return false;
    }
    return true;
}

// D320: the last style in detail: from every open cell and as the residents walk, it fits, faces the camera, and is round.
static void fine_case(const World& w, HubState& h, const HubFields& hf, const HubDef& d, HubGame& g) {
    IsoScene s;
    u32 most = 0, most_v = 0, n = 0;
    bool same = true, round_ = true, worn = true;
    for (u32 y = 0; y < d.map_h; y++)
        for (u32 x = 0; x < d.map_w; x++) {
            if (!hub_open(d.map[y][x])) continue;
            g.kitty = { x, y, 0, 2 };
            for (u32 t = 0; t < 40; t++) hub_tick(h, hf);
            scene_init(s);
            s.fine = true;
            const bool draws = iso_hub(w, h, hf, d, g, 0, 40 * ++n, &s, 4), seen = faces_camera(s, 0, s.draw[0].count / 3 / 25), deep = in_depth(s);
            if (same && !(draws && seen && deep)) std::printf("fine at %u,%u: draws=%u faces=%u depth=%u\n", x, y, draws, seen, deep);
            same = same && draws && seen && deep && s.at[3] == 3.0f;
            if (s.ni / 3 > most) most = s.ni / 3;
            if (s.nv > most_v) most_v = s.nv;
            u32 with = 0;
            for (u32 i = 0; i < s.nv; i++) with += s.v[i].c[2] != 0;
            round_ = round_ && with * 10 > s.nv * 9;
            // D322: Kathy's hair, by palette 7, says for every point how many strands go round and where it is among them.
            u32 hair = 0;
            for (u32 i = s.draw[1].first; i < s.draw[1].first + s.draw[1].count; i++) {
                const IsoVert& v = s.v[s.ix[i]];
                if (v.uv[1] != 3.0f) continue;
                hair++;
                worn = worn && v.c[0] == 7 && v.q[2] >= 1.0f && v.q[0] >= 0.0f && v.q[0] <= v.q[2] && v.q[1] >= 0.0f;
            }
            worn = worn && hair > 300;
        }
    std::printf("village fine most=%u vertices=%u\n", most, most_v);
    check(same && most <= 31000, "D320: the detailed village fits from everywhere");
    check(round_, "D320: nearly every point has a normal of its own");
    check(worn, "D322: Kathy has strands of hair");
    g.kitty = { d.fred_x, d.fred_y, 0, 2 };
    scene_init(s);
    s.fine = true;
    u32 scales = 0, fins = 0;
    bool drawn = iso_hub(w, h, hf, d, g, 0, 0, &s, 4);
    for (u32 i = 0; i < s.nv; i++) { scales += s.v[i].uv[1] == 2.0f && s.v[i].c[0] == 30; fins += s.v[i].uv[1] == 4.0f && s.v[i].c[0] == 30; }
    check(drawn && scales > 100 && fins > 50, "D322: Frederick has scales and fins");
    hub_kitty_init(g.kitty, d, 0);
    scene_init(s);
    check(iso_hub(w, h, hf, d, g, 0, 0, &s, 4) && s.at[3] == 2.0f && s.ni / 3 < 6000, "D320: without `fine` the plain village stays");
    for (u32 era = 1; era <= 3; era++) {
        scene_init(s);
        s.fine = true;
        bool ok = iso_hub(w, h, hf, d, g, 0, 0, &s, era) && s.at[3] == 0.0f && s.draw[0].count / 3 <= 4400;
        for (u32 i = 0; i < s.draw[0].count; i++) ok = ok && s.v[s.ix[i]].c[3] == 0 && s.v[s.ix[i]].uv[1] == 0.0f;
        check(ok, "D320: the earlier styles stay as they are");
    }
}

static void test_art_hub() {
    static HubDef d;
    static RoomBin rb;
    static World w;
    static HubState h;
    static HubFields hf;
    check(hub_parse_file("tests/hub/village.hub", &d) && room_compile_file(d.room, &rb, 0), "D291: the hub loads");
    lv_world_from_room(w, rb);
    hub_init(h, hf, d, w, rb.w, rb.h);
    HubGame g;
    std::memset(&g, 0, sizeof g);
    g.count = 5;
    for (u32 i = 0; i < 5; i++) g.ch[i].rooms = 3;
    hub_kitty_init(g.kitty, d, 0);
    for (u32 era = 1; era <= 4; era++) {
        const u32 most_tris = era == 4 ? 5600 : 4400;    // D319: L4's own budget is 17000, the arrays hold 6000
        IsoScene s;
        u32 dark[2];
        for (u32 all = 0; all < 2; all++) {
            for (u32 i = 0; i < 5; i++) g.ch[i].open = i == 0 || all;
            scene_init(s);
            check(iso_hub(w, h, hf, d, g, 0, 0, &s, era) && s.ndraw == 2, "D291: the hub draws, Kitty last");
            check(faces_camera(s) && s.draw[0].count / 3 <= most_tris, "D291: it faces the camera, within the budget");
            dark[all] = of_pal(s, 12);
        }
        check(dark[1] < dark[0], "D291: closed places are dark");
        // D319: the last style brings the Heart's light, its shadows and the lamps; the others nothing.
        u32 shade = 0, lamp = 0, portal = of_pal(s, 22);
        for (u32 i = 0; i < s.nv; i++) {
            shade += s.v[i].c[0] == 2 && s.v[i].c[1] < 200;
            lamp += s.v[i].uv[0] > 0.3f;
        }
        check(era == 4 ? s.at[3] == 2.0f && s.nlight == 1 && shade > 20 && lamp > 100 && portal >= 16 : s.at[3] == 0.0f && s.nlight == 0 && lamp == 0, "D319: the light of the last style");
        u32 n0 = s.draw[0].count;        // Kitty blinks and sways
        bool same = true;
        for (u32 t = 0; t < 500; t++) {
            hub_tick(h, hf);
            scene_init(s);
            same = same && iso_hub(w, h, hf, d, g, 0, t, &s, era) && s.draw[0].count == n0;
        }
        check(same, "D291: every tick draws the same parts");
        std::printf("hub era=%u tris=%u\n", era, s.draw[0].count / 3);
        // D317: from every open cell of the village.
        u32 most = 0;
        same = true;
        for (u32 y = 0; y < d.map_h; y++)
            for (u32 x = 0; x < d.map_w; x++) {
                if (!hub_open(d.map[y][x])) continue;
                g.kitty = { x, y, 0, 2 };
                scene_init(s);
                same = same && iso_hub(w, h, hf, d, g, 0, 0, &s, era) && faces_camera(s) && in_depth(s);
                if (s.draw[0].count / 3 > most) most = s.draw[0].count / 3;
            }
        std::printf("village era=%u most=%u\n", era, most);
        check(same && most <= most_tris, "D317: from everywhere it fits the arrays, the budget and the depth range");
        // D342: the house at 2,5 is as high with her behind it as with her in the square. put's half way back is undone.
        float high[2] = {};
        for (u32 at = 0; at < 2; at++) {
            g.kitty.x = at ? 1 : 6;
            g.kitty.y = at ? 4 : 6;
            iso_hub(w, h, hf, d, g, 0, 0, &s, era);
            for (u32 i = 0; i < s.nv; i++) {
                const float* q = s.v[i].p;
                float back = (q[0] + q[1] + 2.0f * q[2] - 15.0f) / 3.7888544f;
                float x = (q[0] + back - s.ox) / s.scale, y = (q[1] + back - s.oy) / s.scale, z = (q[2] + 0.8944272f * back) / s.scale;
                if (x > 2.1f && x < 3.9f && y > 5.1f && y < 6.9f && z > high[at]) high[at] = z;
            }
        }
        check(high[0] > 1.4f && high[1] > high[0] - 0.01f && high[1] < high[0] + 0.01f, "D342: a house stays put when it hides her");
        hub_kitty_init(g.kitty, d, 0);
    }
    fine_case(w, h, hf, d, g);
}

// --- Kitty (D292) --------------------------------------------------------------------
// The box around palette entry `pal` in draw d, in cells: x0 y0 z0 x1 y1 z1.
static bool span(const IsoScene& s, u32 d, u8 pal, float o[6]) {
    bool any = false;
    for (u32 i = s.draw[d].first; i < s.draw[d].first + s.draw[d].count; i++) {
        const IsoVert& v = s.v[s.ix[i]];
        if (v.c[0] != pal) continue;
        const float p[3] = { (v.p[0] - s.ox) / s.scale, (v.p[1] - s.oy) / s.scale, v.p[2] / s.scale };
        for (u32 k = 0; k < 3; k++) {
            if (!any || p[k] < o[k]) o[k] = p[k];
            if (!any || p[k] > o[3 + k]) o[3 + k] = p[k];
        }
        any = true;
    }
    return any;
}

static void test_cat() {
    RoomSource src;
    RoomBin rb;
    static World w;
    static RoomGlide g;
    check(room_parse_file("tests/rooms/r24_lock.room", &src), "D292: r24 parses");
    room_compile(src, &rb, 0);
    lv_world_from_room(w, rb);
    IsoScene s;
    float o[6];
    u32 most = 0;
    std::memset(&g, 0, sizeof g);
    g.on[0] = true;
    // Every way she can look, all along a step, with her eyes open and shut.
    bool faces = true, fits = true;
    for (u32 dir = 0; dir < 16; dir++) {
        for (u32 t = 0; t < 400; t++) {
            g.dir[0] = (u8)dir;
            g.x[0] = 2.0f + (float)(t % 16u) / 8.0f;
            g.y[0] = 1.0f;
            scene_init(s);
            fits = fits && iso_room(w, rb.w, rb.h, 0, t, &s, &g, 4);
            const IsoDraw& k = s.draw[s.ndraw - 1];
            faces = faces && k.count > 0 && k.w == 0.0f && faces_camera(s, s.ndraw - 1);
            if (k.count / 3 > most) most = k.count / 3;
            for (u32 i = k.first; i < k.first + k.count; i++) {
                const IsoVert& v = s.v[s.ix[i]];
                float dx = (v.p[0] - s.ox) / s.scale - g.x[0] - 0.5f, dy = (v.p[1] - s.oy) / s.scale - 1.5f;
                fits = fits && std::fabs(dx) < 0.5f && std::fabs(dy) < 0.5f && v.p[2] >= 0.0f;
            }
        }
    }
    check(faces, "D292: every triangle of hers faces the camera");
    check(fits, "D292: she stays within her cell and above the floor");
    check(most <= 300, "D292: within the art bible's 300 triangles");
    std::printf("kitty tris=%u\n", most);
    // Her eyes (28) show when she comes towards the camera, on the side she goes to.
    const u32 dirs[4] = { DIR_N, DIR_E, DIR_S, DIR_W };
    g.x[0] = 5.0f;
    for (u32 d = 0; d < 4; d++) {
        g.dir[0] = (u8)dirs[d];
        scene_init(s);
        iso_room(w, rb.w, rb.h, 0, 0, &s, &g, 4);
        bool eyes = span(s, s.ndraw - 1, 28, o);
        check(eyes == (dirs[d] == DIR_E || dirs[d] == DIR_S), "D292: she looks where she walks");
        if (eyes) check(dirs[d] == DIR_E ? o[0] > 5.6f : o[1] > 1.6f, "D292: her eyes are ahead");
    }
    // Before the first step, and without a glide, she looks to the player.
    g.dir[0] = 0;
    scene_init(s);
    iso_room(w, rb.w, rb.h, 0, 0, &s, &g, 4);
    check(span(s, s.ndraw - 1, 28, o) && o[1] > 1.6f, "D292: at first she looks to the player");
    // She stands on a pedestal, not in it.
    u32 p = 2;
    while (p < 10 && w.pad[p].kind != K_PEDESTAL) p++;
    check(p < 10, "D292: r24 has a pedestal");
    g.x[0] = (float)w.pad[p].x;
    g.y[0] = (float)w.pad[p].y;
    scene_init(s);
    iso_room(w, rb.w, rb.h, 0, 0, &s, &g, 4);
    check(span(s, s.ndraw - 1, 13, o) && std::fabs(o[2] - 0.16f) < 0.001f, "D292: she stands on the pedestal");
    // A clone wears its stripe's colour and none of Kitty's.
    sim_clone_spawn(w, 0, 0, 8, 1 << 16, 1 << 16);
    sim_clone_spawn(w, 1, 0, 8, 2 << 16, 1 << 16);
    scene_init(s);
    iso_room(w, rb.w, rb.h, 0, 0, &s, 0, 3);
    check(s.ndraw == 4 && span(s, 1, 26, o) && span(s, 2, 27, o), "D292: each clone has its stripe's colour");
    check(!span(s, 1, 7, o) && !span(s, 1, 28, o) && span(s, 3, 7, o) && !span(s, 3, 26, o), "D292: no clone looks like Kitty");
    // A skin's mesh is drawn as before.
    AsMesh cat = { 1, 3, 3, g_mesh_v, g_mesh_i };
    scene_init(s);
    iso_room(w, rb.w, rb.h, &cat, 24, &s, 0, 4);
    check(s.draw[3].count == 3 && s.draw[3].w == 0.5f, "D292: a loaded skin takes her place");
    // Too little room.
    scene_init(s);
    iso_room(w, rb.w, rb.h, 0, 0, &s, 0, 4);
    u32 nv = s.nv;
    scene_init(s);
    s.capv = nv - 1;
    check(!iso_room(w, rb.w, rb.h, 0, 0, &s, 0, 4) && s.nv < nv, "D292: too little room is refused");
}

int main() {
    test_cat();
    test_art_rooms();
    test_art_gate();
    test_art_hub();
    test_hub();
    test_sema_marks();
    test_count_marks();
    test_place();
    test_exact();
    test_rooms();
    test_middle();
    test_gate();
    test_clones();
    test_small();
    test_mesh();
    test_border();
    std::printf("t-roomiso checks=%d fails=%d\n", g_checks, g_fail);
    if (g_fail) { std::printf("FAIL t-roomiso\n"); return 1; }
    std::printf("PASS t-roomiso\n");
    return 0;
}
