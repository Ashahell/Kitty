// t-flowfield — M3a D105/D107/D108. Golden hand-checked tables, agreement
// with the F4 goal field, gate cost, limits at and one past, and the cache
// rebuild contract across a restore. One HASH line per golden case (D99).
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "sim_types.h"
#include "flowfield.h"
#include "goalfield.h"
#include "room_parse.h"
#include "solve.h"

static int g_fail = 0;
static int g_checks = 0;

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

static u16 g_queue[GRID_W * GRID_H];

static void hash_case(const char* name, const FlowField& f) {
    HashState h;
    h.fnv = FNV_OFFSET;
    u32 cells = (u32)f.w * (u32)f.h;
    fnv1a_bytes(&h, f.dist, (size_t)cells * sizeof f.dist[0]);
    fnv1a_bytes(&h, f.dir, (size_t)cells);
    std::printf("HASH flowfield.%s %016llx\n", name, (unsigned long long)h.fnv);
}

// ---------------------------------------------------------------------------
// golden input: a small room, its goals, and the hand-checked tables
// ---------------------------------------------------------------------------
struct Golden {
    u16 w, h;
    u32 goals[FF_MAX_GOALS];
    u32 ngoals;
    u16 dist[GRID_W * GRID_H];
    u8 dir[GRID_W * GRID_H];
};

static char* trim(char* s) {
    size_t n = std::strlen(s);
    while (n && (s[n - 1] == '\n' || s[n - 1] == '\r' || s[n - 1] == ' ')) s[--n] = 0;
    return s;
}

static bool next_word(const char** pp, char* out, u32 cap) {
    const char* p = *pp;
    while (*p == ' ' || *p == '\t') p++;
    if (!*p) return false;
    u32 n = 0;
    while (*p && *p != ' ' && *p != '\t') {
        if (n + 1 < cap) out[n++] = *p;
        p++;
    }
    out[n] = 0;
    *pp = p;
    return n > 0;
}

static bool parse_pair(const char* s, u32* x, u32* y) {
    u32 a = 0, b = 0;
    const char* p = s;
    if (*p < '0' || *p > '9') return false;
    while (*p >= '0' && *p <= '9') { a = a * 10u + (u32)(*p - '0'); p++; }
    if (*p != ',') return false;
    p++;
    if (*p < '0' || *p > '9') return false;
    while (*p >= '0' && *p <= '9') { b = b * 10u + (u32)(*p - '0'); p++; }
    if (*p) return false;
    *x = a; *y = b;
    return true;
}

static bool load_golden(const char* path, Golden* g) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return false;
    std::memset(g, 0, sizeof *g);
    for (u32 i = 0; i < GRID_W * GRID_H; i++) g->dist[i] = FF_UNREACHED;
    char line[512];
    bool got_w = false, got_h = false, got_grid = false, got_goals = false;
    bool got_dist = false, got_dir = false;
    while (std::fgets(line, sizeof line, f)) {
        trim(line);
        if (!line[0] || line[0] == '#') continue;
        u32 v;
        if (std::sscanf(line, "W %u", &v) == 1) { g->w = (u16)v; got_w = true; continue; }
        if (std::sscanf(line, "H %u", &v) == 1) { g->h = (u16)v; got_h = true; continue; }
        if (std::strcmp(line, "GRID") == 0) {
            if (!got_w || !got_h) { std::fclose(f); return false; }
            for (u32 y = 0; y < g->h; y++) {
                if (!std::fgets(line, sizeof line, f)) { std::fclose(f); return false; }
                trim(line);
                if (std::strlen(line) != g->w) { std::fclose(f); return false; }
                for (u32 x = 0; x < g->w; x++) {
                    if (line[x] == '#') continue;
                    if (line[x] != '.') { std::fclose(f); return false; }
                }
            }
            got_grid = true;
            continue;
        }
        if (std::strncmp(line, "GOALS", 5) == 0) {
            const char* p = line + 5;
            char wd[32];
            while (next_word(&p, wd, sizeof wd)) {
                if (g->ngoals >= FF_MAX_GOALS) { std::fclose(f); return false; }
                u32 x, y;
                if (!parse_pair(wd, &x, &y)) { std::fclose(f); return false; }
                g->goals[g->ngoals++] = x | (y << 16);
            }
            got_goals = true;
            continue;
        }
        if (std::strcmp(line, "DIST") == 0) {
            for (u32 y = 0; y < g->h; y++) {
                if (!std::fgets(line, sizeof line, f)) { std::fclose(f); return false; }
                trim(line);
                const char* p = line;
                char wd[32];
                for (u32 x = 0; x < g->w; x++) {
                    if (!next_word(&p, wd, sizeof wd)) { std::fclose(f); return false; }
                    if (std::strcmp(wd, "X") == 0) g->dist[y * GRID_W + x] = FF_UNREACHED;
                    else g->dist[y * GRID_W + x] = (u16)std::strtoul(wd, 0, 10);
                }
            }
            got_dist = true;
            continue;
        }
        if (std::strcmp(line, "DIR") == 0) {
            for (u32 y = 0; y < g->h; y++) {
                if (!std::fgets(line, sizeof line, f)) { std::fclose(f); return false; }
                trim(line);
                const char* p = line;
                char wd[32];
                for (u32 x = 0; x < g->w; x++) {
                    if (!next_word(&p, wd, sizeof wd)) { std::fclose(f); return false; }
                    g->dir[y * GRID_W + x] = (u8)std::strtoul(wd, 0, 10);
                }
            }
            got_dir = true;
            continue;
        }
    }
    std::fclose(f);
    return got_w && got_h && got_grid && got_goals && got_dist && got_dir;
}

// Re-read only the map block into the World (the loader above already checked it).
static bool golden_map(const char* path, World* w, u16 ww, u16 hh) {
    std::memset(w, 0, sizeof *w);
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return false;
    char line[512];
    bool in_grid = false;
    u32 y = 0;
    while (std::fgets(line, sizeof line, f)) {
        trim(line);
        if (std::strcmp(line, "GRID") == 0) { in_grid = true; continue; }
        if (!in_grid) continue;
        if (std::strcmp(line, "ENDGRID") == 0 || std::strncmp(line, "GOALS", 5) == 0) break;
        if (std::strlen(line) != ww || y >= hh) { std::fclose(f); return false; }
        for (u32 x = 0; x < ww; x++) {
            if (line[x] == '#') sim_wall_set(*w, x, y, true);
        }
        y++;
    }
    std::fclose(f);
    return y == hh;
}

static void run_golden(const char* name, const char* path, const char* rule) {
    Golden g;
    bool loaded = load_golden(path, &g);
    check(loaded, rule);
    if (!loaded) return;
    World w;
    bool mapped = golden_map(path, &w, g.w, g.h);
    check(mapped, rule);
    if (!mapped) return;
    FlowField f;
    bool built = ff_build(w, g.w, g.h, g.goals, g.ngoals, &f, g_queue);
    check(built, rule);
    if (!built) return;

    u32 dist_bad = 0, dir_bad = 0;
    for (u32 y = 0; y < g.h; y++) {
        for (u32 x = 0; x < g.w; x++) {
            u32 i = y * GRID_W + x;
            if (f.dist[y * (u32)g.w + x] != g.dist[i]) {
                if (dist_bad < 3)
                    std::printf("  %s (%u,%u) dist got %u want %u\n", name, x, y,
                                f.dist[y * (u32)g.w + x], g.dist[i]);
                dist_bad++;
            }
            if (f.dir[y * (u32)g.w + x] != g.dir[i]) {
                if (dir_bad < 3)
                    std::printf("  %s (%u,%u) dir got %u want %u\n", name, x, y,
                                f.dir[y * (u32)g.w + x], g.dir[i]);
                dir_bad++;
            }
        }
    }
    check(dist_bad == 0, rule);
    check(dir_bad == 0, rule);
    hash_case(name, f);
}

// ---------------------------------------------------------------------------
// F4 agreement and gate cost on the greybox rooms
// ---------------------------------------------------------------------------
static const char* const k_rooms[] = {
    "tests/rooms/r01_corridor.room", "tests/rooms/r02_detour.room",
    "tests/rooms/r03_block.room", "tests/rooms/r04_patrol.room",
    "tests/rooms/r05_two_patrols.room", "tests/rooms/r06_forbid.room",
    "tests/rooms/r07_sema.room", "tests/rooms/r08_sema_series.room",
    "tests/rooms/r09_mutex.room", "tests/rooms/r10_requester.room",
    "tests/rooms/r11_forbid_long.room", "tests/rooms/r12_mixed.room",
};

static void open_all_gates(World& w) {
    for (u32 i = 0; i < MAX_GATES; i++) {
        if (w.gate[i].pos == 0) continue;
        w.gate[i].kind = G_SEMA;
        w.gate[i].count = 1;
        w.gate[i].holders = 1;
    }
}

static void f4_agreement() {
    u32 bad = 0;
    for (u32 r = 0; r < sizeof k_rooms / sizeof k_rooms[0]; r++) {
        RoomBin rb;
        bool compiled = room_compile_file(k_rooms[r], &rb, 0);
        check(compiled, "D108 F4: every greybox room compiles for the field");
        if (!compiled) continue;
        Levels lv;
        lv_load_room(lv, &rb, sizeof rb);
        World w;
        lv_world_from_room(w, rb);
        open_all_gates(w);
        GoalField gf;
        goalfield_build(w, rb.goal_x, rb.goal_y, &gf);
        u32 goal = (u32)rb.goal_x | ((u32)rb.goal_y << 16);
        FlowField f;
        bool built = ff_build(w, rb.w, rb.h, &goal, 1, &f, g_queue);
        check(built, "D108 F4: the flowfield builds for every greybox room");
        if (!built) continue;
        for (u32 y = 0; y < rb.h; y++) {
            for (u32 x = 0; x < rb.w; x++) {
                if (ff_dist(f, x, y) != gf.dist[y * GRID_W + x]) bad++;
            }
        }
    }
    check(bad == 0, "D108 F4: ff_dist equals goalfield_build in every room cell (gates open)");
}

static void closed_gate_cost() {
    u32 bad = 0;
    for (u32 r = 0; r < sizeof k_rooms / sizeof k_rooms[0]; r++) {
        RoomBin rb;
        if (!room_compile_file(k_rooms[r], &rb, 0)) continue;
        if (rb.gate_count == 0) continue;
        Levels lv;
        lv_load_room(lv, &rb, sizeof rb);
        World w;
        lv_world_from_room(w, rb);
        for (u32 i = 0; i < MAX_GATES; i++) {
            if (w.gate[i].pos == 0) continue;
            w.gate[i].count = 0;
            w.gate[i].holders = 0;
        }
        GoalField gf;
        goalfield_build(w, rb.goal_x, rb.goal_y, &gf);
        u32 goal = (u32)rb.goal_x | ((u32)rb.goal_y << 16);
        FlowField f;
        if (!ff_build(w, rb.w, rb.h, &goal, 1, &f, g_queue)) { bad++; continue; }
        for (u32 i = 0; i < rb.gate_count; i++) {
            u32 gx = rb.gate[i].x, gy = rb.gate[i].y;
            if (ff_dist(f, gx, gy) != FF_UNREACHED) bad++;
            if (gf.dist[gy * GRID_W + gx] == GF_UNREACHED) bad++;
        }
    }
    check(bad == 0,
          "D108 gate: a closed gate cell is FF_UNREACHED in ff while F4 still passes through it");
}

// ---------------------------------------------------------------------------
// D108 gate cost: a semaphore at count 0 blocks its cell; count 1 passes.
// ---------------------------------------------------------------------------
static void gate_opens() {
    World w;
    std::memset(&w, 0, sizeof w);
    for (u32 x = 0; x < 6; x++) { sim_wall_set(w, x, 0, true); sim_wall_set(w, x, 2, true); }
    for (u32 y = 0; y < 3; y++) { sim_wall_set(w, 0, y, true); sim_wall_set(w, 5, y, true); }
    u32 gate_cell = 2u | (1u << 16);
    w.gate[0].kind = G_SEMA;
    w.gate[0].pos = gate_cell;
    w.gate[0].count = 0;
    static FfCache c;
    std::memset(&c, 0, sizeof c);
    u32 goal = 1u | (1u << 16);
    check(ff_cache_add(c, w, 6, 3, &goal, 1, g_queue) == 0,
          "D108 gate: the semaphore room caches one field");
    check(ff_dist(c.f[0], 2, 1) == FF_UNREACHED,
          "D108 gate: a semaphore at count 0 blocks its own cell");
    check(ff_dist(c.f[0], 3, 1) == FF_UNREACHED,
          "D108 gate: a semaphore at count 0 blocks the cells behind it");
    w.gate[0].count = 1;
    check(ff_cache_rebuild(c, w, 6, 3, g_queue),
          "D108 gate: rebuild after the semaphore opens succeeds");
    check(ff_dist(c.f[0], 2, 1) == 1,
          "D108 gate: a semaphore at count 1 passes (gate cell dist 1)");
    check(ff_dist(c.f[0], 3, 1) == 2 && ff_dist(c.f[0], 4, 1) == 3,
          "D108 gate: a semaphore at count 1 passes (cells behind reachable)");
}

// ---------------------------------------------------------------------------
// limits at and one past (D98)
// ---------------------------------------------------------------------------
static void field128() {
    World w;
    std::memset(&w, 0, sizeof w);
    static FlowField f;
    u32 goal = 127u | (127u << 16);
    bool built = ff_build(w, 128, 128, &goal, 1, &f, g_queue);
    check(built, "D105 limit: a 128x128 room is accepted");
    check(built && ff_dist(f, 127, 127) == 0, "D105 limit: goal at x=127,y=127 has dist 0");
    check(built && ff_dist(f, 0, 0) == 254, "D105 limit: opposite corner of 128x128 is 254");
    check(built && ff_dist(f, 128, 0) == FF_UNREACHED,
          "D105 limit: ff_dist outside the room is FF_UNREACHED");
    u32 outside = 128u;
    check(!ff_build(w, 128, 128, &outside, 1, &f, g_queue),
          "D105 limit: goal x=128 is refused (one past 127)");
    u32 outside_y = 128u << 16;
    check(!ff_build(w, 128, 128, &outside_y, 1, &f, g_queue),
          "D105 limit: goal y=128 is refused (one past 127)");
}

static void goals_limit() {
    World w;
    std::memset(&w, 0, sizeof w);
    static FlowField f;
    u32 goals[FF_MAX_GOALS + 1];
    for (u32 i = 0; i < FF_MAX_GOALS; i++) goals[i] = (i % 8u) | ((i / 8u) << 16);
    check(ff_build(w, 8, 8, goals, FF_MAX_GOALS, &f, g_queue),
          "D105 limit: 16 goals are accepted");
    goals[FF_MAX_GOALS] = 0;
    f.w = 0x1234; f.h = 0x5678;
    check(!ff_build(w, 8, 8, goals, FF_MAX_GOALS + 1, &f, g_queue),
          "D105 limit: 17 goals are refused (one past 16)");
    check(f.w == 0x1234 && f.h == 0x5678,
          "D105 limit: a refused build leaves the field untouched");
}

static void dims_limit() {
    World w;
    std::memset(&w, 0, sizeof w);
    static FlowField f;
    u32 goal = 0;
    check(!ff_build(w, 0, 4, &goal, 1, &f, g_queue), "D105 limit: width 0 is refused");
    check(!ff_build(w, 4, 0, &goal, 1, &f, g_queue), "D105 limit: height 0 is refused");
    check(!ff_build(w, 129, 4, &goal, 1, &f, g_queue),
          "D105 limit: width 129 is refused (one past 128)");
    check(!ff_build(w, 4, 129, &goal, 1, &f, g_queue),
          "D105 limit: height 129 is refused (one past 128)");
}

static void cache_limit() {
    World w;
    std::memset(&w, 0, sizeof w);
    static FfCache c;
    std::memset(&c, 0, sizeof c);
    for (u32 i = 0; i < FF_MAX_FIELDS; i++) {
        u32 goal = (i + 1u) | ((i + 1u) << 16);
        u32 slot = ff_cache_add(c, w, 8, 8, &goal, 1, g_queue);
        check(slot == i, "D107 limit: four cached fields are accepted, in order");
    }
    u32 extra = 0;
    check(ff_cache_add(c, w, 8, 8, &extra, 1, g_queue) == FF_MAX_FIELDS,
          "D107 limit: one cached field too many is refused");
    check(c.count == FF_MAX_FIELDS, "D107 limit: a refused add does not change the count");
}

static void cache_equality() {
    World w;
    std::memset(&w, 0, sizeof w);
    u32 goal = 5u | (1u << 16);
    static FfCache c;
    std::memset(&c, 0, sizeof c);
    check(ff_cache_add(c, w, 8, 3, &goal, 1, g_queue) == 0,
          "D107 cache: the first field is added at slot 0");
    FlowField fresh;
    check(ff_build(w, 8, 3, &goal, 1, &fresh, g_queue),
          "D107 cache: the fresh comparison field builds");
    check(std::memcmp(&c.f[0], &fresh, sizeof fresh) == 0,
          "D107 cache: a cached field equals a fresh build byte for byte");
}

static void rewind_once(const World& base, u16 hh, u32 goal, u32 gate_cell, u32 kind) {
    World w = base;
    w.gate[0].kind = kind;
    w.gate[0].pos = gate_cell;
    w.gate[0].count = 1;
    w.gate[0].holders = 1;
    static FfCache c;
    std::memset(&c, 0, sizeof c);
    check(ff_cache_add(c, w, 8, hh, &goal, 1, g_queue) == 0,
          "D107 rewind: the cache starts from the snapshot world");
    World snap = w;
    // close the gate, then rebuild: the derived field must follow the change
    w.gate[0].count = 0;
    w.gate[0].holders = 0;
    check(ff_cache_rebuild(c, w, 8, hh, g_queue),
          "D107 rewind: rebuild after a gate change succeeds");
    u32 gx = gate_cell & 0xFFFFu, gy = gate_cell >> 16;
    check(ff_dist(c.f[0], gx, gy) == FF_UNREACHED,
          "D107 rewind: a closed gate becomes unreachable in the rebuilt field");
    // restore, rebuild, and require byte equality with a fresh build
    w = snap;
    check(ff_cache_rebuild(c, w, 8, hh, g_queue),
          "D107 rewind: rebuild after a World restore succeeds");
    FlowField fresh;
    check(ff_build(w, 8, hh, &goal, 1, &fresh, g_queue),
          "D107 rewind: a fresh build from the restored World succeeds");
    check(std::memcmp(&c.f[0], &fresh, sizeof fresh) == 0,
          "D107 rewind: the rebuilt cache equals a fresh build after restore");
}

// A refused rebuild (a goal outside the new room) must empty the field, not
// keep the old one: after a restore that would be the discarded timeline.
static void rebuild_refused_empties() {
    World w;
    std::memset(&w, 0, sizeof w);
    static FfCache c;
    std::memset(&c, 0, sizeof c);
    u32 goal = 6u | (6u << 16);
    check(ff_cache_add(c, w, 8, 8, &goal, 1, g_queue) == 0,
          "D107 refused: the field builds in an 8x8 room");
    check(ff_dist(c.f[0], 1, 1) != FF_UNREACHED,
          "D107 refused: the built field reaches (1,1)");
    check(!ff_cache_rebuild(c, w, 4, 4, g_queue),
          "D107 refused: a goal outside the 4x4 room refuses the rebuild");
    bool empty = c.f[0].w == 0 && c.f[0].h == 0;
    for (u32 k = 0; k < GRID_W * GRID_H && empty; k++)
        empty = c.f[0].dist[k] == FF_UNREACHED && c.f[0].dir[k] == 0;
    check(empty, "D107 refused: the refused field is emptied, not kept");
    check(ff_dist(c.f[0], 1, 1) == FF_UNREACHED && ff_dir(c.f[0], 1, 1) == 0,
          "D107 refused: lookups on the emptied field give nothing");
}

static void rewind_twice() {
    World base;
    std::memset(&base, 0, sizeof base);
    for (u32 x = 0; x < 8; x++) { sim_wall_set(base, x, 0, true); sim_wall_set(base, x, 2, true); }
    for (u32 y = 0; y < 3; y++) { sim_wall_set(base, 0, y, true); sim_wall_set(base, 7, y, true); }
    rewind_once(base, 3, 6u | (1u << 16), 3u | (1u << 16), G_SEMA);
    rewind_once(base, 3, 1u | (1u << 16), 4u | (1u << 16), G_MUTEX);
}

int main() {
    run_golden("open", "tests/flowfield/open.txt",
               "D105 golden open: dist and dir tables match");
    run_golden("pocket", "tests/flowfield/pocket.txt",
               "D105 golden pocket: walled-off cells are FF_UNREACHED with dir 0");
    run_golden("tie", "tests/flowfield/tie.txt",
               "D105 golden tie: N wins over E when both neighbours are minimal");
    run_golden("twogoal", "tests/flowfield/twogoal.txt",
               "D105 golden two-goal: multi-source BFS picks the nearer goal");

    // Pin the tie rule directly, so the case fails if a later refactor only
    // happens to produce the same table by accident.
    {
        Golden g;
        World w;
        if (load_golden("tests/flowfield/tie.txt", &g) &&
            golden_map("tests/flowfield/tie.txt", &w, g.w, g.h)) {
            FlowField f;
            if (ff_build(w, g.w, g.h, g.goals, g.ngoals, &f, g_queue)) {
                check(f.dist[1 * (u32)g.w + 1] == 1 && f.dist[2 * (u32)g.w + 2] == 1,
                      "D105 tie: both N and E are minimal at (1,2)");
                check(ff_dir(f, 1, 2) == DIR_N,
                      "D105 tie: the minimal N neighbour wins over E");
            }
        }
    }

    f4_agreement();
    closed_gate_cost();
    gate_opens();

    field128();
    goals_limit();
    dims_limit();
    cache_limit();
    cache_equality();
    rewind_twice();
    rebuild_refused_empties();

    std::printf("t-flowfield checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-flowfield\n" : "PASS t-flowfield\n");
    return g_fail ? 1 : 0;
}
