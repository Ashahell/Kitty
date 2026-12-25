// t-hub — M3d D135–D138: the .hub grammar and its refusals (each bad fixture
// refused with its own Guru line), hand-checked goldens in small rooms drawn
// here as constants, the hub_v0 neighbourhood over 10000 ticks with the
// determinism and copy-and-run checks, and the hub hash's sensitivity. One
// HASH line per golden case (D99).
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "sim_types.h"
#include "hub.h"
#include "hub_parse.h"
#include "platform.h"
#include "solve.h"
#include "flowfield.h"
#include "menu.h"

static int g_fail = 0;
static int g_checks = 0;

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

// ---------------------------------------------------------------------------
// small rooms drawn for the test (constants, like t-flowfield's gate room)
// ---------------------------------------------------------------------------
// A 6x3 corridor: wall border, floor (1..4, 1).
static void room_corridor(World* w) {
    std::memset(w, 0, sizeof *w);
    for (u32 x = 0; x < 6; x++) { sim_wall_set(*w, x, 0, true); sim_wall_set(*w, x, 2, true); }
    for (u32 y = 0; y < 3; y++) { sim_wall_set(*w, 0, y, true); sim_wall_set(*w, 5, y, true); }
}

// A 7x3 room with a full wall column at x=4: the right pocket (5,1) is walled
// off until the test opens a gap.
static void room_walled(World* w) {
    std::memset(w, 0, sizeof *w);
    for (u32 x = 0; x < 7; x++) { sim_wall_set(*w, x, 0, true); sim_wall_set(*w, x, 2, true); }
    for (u32 y = 0; y < 3; y++) { sim_wall_set(*w, 0, y, true); sim_wall_set(*w, 6, y, true); }
    for (u32 y = 0; y < 3; y++) sim_wall_set(*w, 4, y, true);
}

struct Golden {                 // one place, one resident, one stop
    const char* place_name;
    u32 px, py, nx, ny, dwell;
};

static void def_one(HubDef* d, const char* name, const Golden& g) {
    std::memset(d, 0, sizeof *d);
    std::snprintf(d->name, sizeof d->name, "%s", name);
    d->place_count = 1;
    d->res_count = 1;
    std::snprintf(d->place[0].name, sizeof d->place[0].name, "%s", g.place_name);
    d->place[0].x = g.px;
    d->place[0].y = g.py;
    std::snprintf(d->res[0].name, sizeof d->res[0].name, "n");
    d->res[0].id = 1;
    d->res[0].x = g.nx;
    d->res[0].y = g.ny;
    d->res[0].stops = 1;
    d->res[0].stop[0].place = 0;
    d->res[0].stop[0].dwell = g.dwell;
}

// Two places, one resident, a two-stop route.
static void def_two(HubDef* d) {
    std::memset(d, 0, sizeof *d);
    std::snprintf(d->name, sizeof d->name, "wrap");
    d->place_count = 2;
    d->res_count = 1;
    std::snprintf(d->place[0].name, sizeof d->place[0].name, "a");
    d->place[0].x = 1; d->place[0].y = 1;
    std::snprintf(d->place[1].name, sizeof d->place[1].name, "b");
    d->place[1].x = 4; d->place[1].y = 1;
    std::snprintf(d->res[0].name, sizeof d->res[0].name, "n");
    d->res[0].id = 1;
    d->res[0].x = 1; d->res[0].y = 1;
    d->res[0].stops = 2;
    d->res[0].stop[0].place = 0; d->res[0].stop[0].dwell = 2;
    d->res[0].stop[1].place = 1; d->res[0].stop[1].dwell = 3;
}

// The walled room: place a at (1,1), place b at (5,1) behind the column, and a
// resident whose route leaves a for b.
static void def_walled(HubDef* d) {
    std::memset(d, 0, sizeof *d);
    std::snprintf(d->name, sizeof d->name, "walled");
    d->place_count = 2;
    d->res_count = 1;
    std::snprintf(d->place[0].name, sizeof d->place[0].name, "a");
    d->place[0].x = 1; d->place[0].y = 1;
    std::snprintf(d->place[1].name, sizeof d->place[1].name, "b");
    d->place[1].x = 5; d->place[1].y = 1;
    std::snprintf(d->res[0].name, sizeof d->res[0].name, "n");
    d->res[0].id = 1;
    d->res[0].x = 1; d->res[0].y = 1;
    d->res[0].stops = 2;
    d->res[0].stop[0].place = 0; d->res[0].stop[0].dwell = 1;
    d->res[0].stop[1].place = 1; d->res[0].stop[1].dwell = 5;
}

// ---------------------------------------------------------------------------
// hand-checked golden tables (state after tick N)
// ---------------------------------------------------------------------------
struct Snap { u32 tick, x, y, stop, timer, mode; };

// Corridor, resident (1,1) -> place (4,1): d = 3 cells, dwell 5.
// Walk: timer 1..8 steps at tick 8 (x=2), 16 (x=3), 24 (x=4); dist 0 on tick
// 24, so HUB_DWELL on tick 3*8+1 = 25 with timer 5. Dwell 5 decrements on
// 26..30, wraps to stop 0 (a one-stop route) at 30; standing on the place, it
// re-enters HUB_DWELL at 31 — a 6-tick cycle from there.
static const Snap k_corridor[] = {
    {  1, 1, 1, 0, 1, HUB_WALK },
    {  8, 2, 1, 0, 0, HUB_WALK },
    { 16, 3, 1, 0, 0, HUB_WALK },
    { 24, 4, 1, 0, 0, HUB_WALK },
    { 25, 4, 1, 0, 5, HUB_DWELL },
    { 30, 4, 1, 0, 0, HUB_WALK },
    { 31, 4, 1, 0, 5, HUB_DWELL },
    { 36, 4, 1, 0, 0, HUB_WALK },
    { 37, 4, 1, 0, 5, HUB_DWELL },
};

// Wrap, route a:2,b:3, resident starts on a (1,1); b is 3 cells east.
// Dwell at a: enters tick 1 (timer 2), wraps at tick 3. Walk 3 cells: steps at
// 11, 19, 27; dwell at b on tick 28 (timer 3); wraps at 31 back to stop 0.
// Walk back to a from tick 32 (timer 1): steps at 39, 47, 55; dwell at a on
// tick 56, and the route continues around.
static const Snap k_wrap[] = {
    {  1, 1, 1, 0, 2, HUB_DWELL },
    {  3, 1, 1, 1, 0, HUB_WALK },
    {  4, 1, 1, 1, 1, HUB_WALK },
    { 11, 2, 1, 1, 0, HUB_WALK },
    { 19, 3, 1, 1, 0, HUB_WALK },
    { 27, 4, 1, 1, 0, HUB_WALK },
    { 28, 4, 1, 1, 3, HUB_DWELL },
    { 31, 4, 1, 0, 0, HUB_WALK },
    { 32, 4, 1, 0, 1, HUB_WALK },
    { 39, 3, 1, 0, 0, HUB_WALK },
    { 55, 1, 1, 0, 0, HUB_WALK },
    { 56, 1, 1, 0, 2, HUB_DWELL },
};

// Walled, route a:1,b:5, resident on a (1,1). Dwell at a is 1 tick, so the
// wrap to b happens at tick 2 and the resident finds FF_UNREACHED on tick 3:
// HUB_STUCK, and nothing moves (ticks 3..8 unchanged). The test then opens the
// gap at (4,1) and rebuilds: d = 4 cells, so dwell at b on tick 8+4*8+1 = 41.
static const Snap k_walled_before[] = {
    { 1, 1, 1, 0, 1, HUB_DWELL },
    { 2, 1, 1, 1, 0, HUB_WALK },
    { 3, 1, 1, 1, 0, HUB_STUCK },
    { 8, 1, 1, 1, 0, HUB_STUCK },
};
static const Snap k_walled_after[] = {
    { 16, 2, 1, 1, 0, HUB_WALK },
    { 24, 3, 1, 1, 0, HUB_WALK },
    { 32, 4, 1, 1, 0, HUB_WALK },
    { 40, 5, 1, 1, 0, HUB_WALK },
    { 41, 5, 1, 1, 5, HUB_DWELL },
    { 46, 5, 1, 0, 0, HUB_WALK },    // dwell 5 elapsed: wraps back to stop 0
    { 47, 5, 1, 0, 1, HUB_WALK },
};

static void expect_row(const HubResident& r, const Snap& s, const char* what) {
    bool ok = r.x == s.x && r.y == s.y && r.stop == s.stop &&
              r.timer == s.timer && r.mode == s.mode;
    if (!ok) {
        std::printf("  %s tick %u: got x=%u y=%u stop=%u timer=%u mode=%u, "
                    "want x=%u y=%u stop=%u timer=%u mode=%u\n",
                    what, s.tick, r.x, r.y, r.stop, r.timer, r.mode,
                    s.x, s.y, s.stop, s.timer, s.mode);
    }
    check(ok, what);
}

// One golden run: tick from the state's next tick to `upto`, comparing the
// table rows at their ticks (the state after that tick), holding `want_mode`
// for every tick in [mode_from, mode_to] (disabled when mode_to < mode_from),
// and keeping the resident inside the given box (a runaway step is a failure).
struct RunCtl {
    u32 upto, mode_from, mode_to;
    u8 want_mode;
    u32 xlo, xhi, ylo, yhi;
};

static void run_case(HubState& h, const HubFields& hf, const RunCtl& c, const Snap* t, u32 n, const char* what) {
    u32 row = 0;
    for (u32 tick = h.tick + 1; tick <= c.upto; tick++) {
        hub_tick(h, hf);
        const HubResident& r = h.res[0];
        if (c.mode_to >= c.mode_from && tick >= c.mode_from && tick <= c.mode_to &&
            r.mode != c.want_mode) {
            std::printf("  %s: mode %u at tick %u, want %u\n", what, r.mode, tick, c.want_mode);
            check(false, what);
        }
        if (r.x < c.xlo || r.x > c.xhi || r.y < c.ylo || r.y > c.yhi) {
            std::printf("  %s: left the box at tick %u (x=%u y=%u)\n", what, tick, r.x, r.y);
            check(false, what);
            return;
        }
        while (row < n && h.tick == t[row].tick) { expect_row(r, t[row], what); row++; }
    }
    for (; row < n; row++) {          // a row past the run end is a table bug
        std::printf("  %s: tick %u row past the run end %u\n", what, t[row].tick, c.upto);
        check(false, what);
    }
}

static void hash_case(const char* name, const HubState& h) {
    std::printf("HASH hub.%s %016llx\n", name, (unsigned long long)hub_hash(h));
}

// ---------------------------------------------------------------------------
// D135: the bad fixtures, each refused with its own Guru line
// ---------------------------------------------------------------------------
struct BadCase { const char* path; int line; const char* msg; };

static const BadCase k_bad[] = {
    { "tests/hub/bad/bad_no_hub.hub",        2,  "HUB must be the first line" },
    { "tests/hub/bad/bad_no_room.hub",       2,  "missing ROOM" },
    { "tests/hub/bad/bad_unknown_kw.hub",    4,  "unknown keyword 'WINDOW'" },
    { "tests/hub/bad/bad_sixth_place.hub",   9,  "a 6th place (FF_MAX_FIELDS)" },
    { "tests/hub/bad/bad_dup_place.hub",     5,  "duplicate place name plaza" },
    { "tests/hub/bad/bad_dup_nybble.hub",    6,  "duplicate resident id n1" },
    { "tests/hub/bad/bad_place_oob.hub",     4,  "PLACE out of bounds" },
    { "tests/hub/bad/bad_place_wall.hub",    4,  "PLACE on a wall" },
    { "tests/hub/bad/bad_nybble_oob.hub",    5,  "NYBBLE out of bounds" },
    { "tests/hub/bad/bad_nybble_wall.hub",   5,  "NYBBLE on a wall" },
    { "tests/hub/bad/bad_route_unknown.hub", 5,  "route names an unknown place 'nope'" },
    { "tests/hub/bad/bad_dwell_zero.hub",    5,  "dwell 0" },
    { "tests/hub/bad/bad_dwell_big.hub",     5,  "dwell above 65535" },
    { "tests/hub/bad/bad_stops.hub",         8,  "more than 8 stops" },
    { "tests/hub/bad/bad_17th_nybble.hub",   21, "a 17th resident (HUB_MAX_RESIDENTS)" },
    { "tests/hub/bad/bad_no_place.hub",      3,  "no PLACE line" },
    { "tests/hub/bad/bad_no_nybble.hub",     4,  "no NYBBLE line" },
    { "tests/hub/bad/bad_map_differs.hub",   7,  "the map and the room differ at 3,2" },
    { "tests/hub/bad/bad_map_row.hub",       6,  "a map row is not 12 wide" },
    { "tests/hub/bad/bad_map_letter.hub",    5,  "unknown map letter '?'" },
    { "tests/hub/bad/bad_map_short.hub",     13, "the map has 8 rows, the room 9" },
    { "tests/hub/bad/bad_map_open.hub",      13, "missing ENDMAP" },
};

// hub_parse_file prints its Guru line to stderr; capture it in a file and
// compare the whole line (the house style is one Guru line on the first error,
// so an exact match pins file and line). The round's build directory first, a
// temp path second, so the test runs from any tree (a plant copy, say). The
// build directory is made first with pl_make_dir (one level at a time, no shell),
// so a fresh tree, an AROS guest's RAM: copy included, needs no setup.
struct Plat { int unused; };   // the real fs.cpp ignores it (as in t-save)
static Plat g_plat;

static void make_guru_dir() {
    static bool done = false;
    if (done) return;
    done = true;
    (void)pl_make_dir(g_plat, "build");
    (void)pl_make_dir(g_plat, "build/m3d");
}

static bool capture_parse(const char* path, HubDef* out, char* line, size_t cap) {
    static const char* k_guru[] = { "build/m3d/t-hub-guru.txt", "/tmp/kitty-t-hub-guru.txt" };
    make_guru_dir();
    std::fflush(stderr);
    const char* guru = 0;
    for (u32 i = 0; i < 2 && !guru; i++) {
        if (std::freopen(k_guru[i], "w", stderr)) guru = k_guru[i];
    }
    if (!guru) return false;
    bool ok = hub_parse_file(path, out);
    std::fflush(stderr);
    (void)std::freopen("/dev/null", "w", stderr);   // later FAILs go to stdout
    line[0] = 0;
    std::FILE* f = std::fopen(guru, "rb");
    if (!f) return ok;
    if (std::fgets(line, (int)cap, f)) {
        size_t n = std::strlen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
    }
    std::fclose(f);
    return ok;
}

static void bad_fixtures() {
    for (u32 i = 0; i < sizeof k_bad / sizeof k_bad[0]; i++) {
        const BadCase& b = k_bad[i];
        HubDef d;
        char got[600];
        bool ok = capture_parse(b.path, &d, got, sizeof got);
        check(!ok, b.path);
        char want[600];
        std::snprintf(want, sizeof want, "Software Failure. %s:%d: %s",
                      b.path, b.line, b.msg);
        if (std::strcmp(got, want) != 0) {
            std::printf("  %s guru got: %s\n       want: %s\n", b.path, got, want);
        }
        check(std::strcmp(got, want) == 0, want);
    }
    // The good hub parses, and its room compiles through the same path.
    HubDef d;
    check(hub_parse_file("tests/hub/hub_v0.hub", &d), "D135: hub_v0.hub parses");
}

// ---------------------------------------------------------------------------
// D136: the golden cases
// ---------------------------------------------------------------------------
static void golden_corridor() {
    World w;
    room_corridor(&w);
    HubDef d;
    Golden g = { "p", 4, 1, 1, 1, 5 };
    def_one(&d, "corridor", g);
    static HubState h;
    static HubFields hf;
    check(hub_init(h, hf, d, w, 6, 3), "D136 golden corridor: hub_init");
    check(h.res[0].x == 1 && h.res[0].y == 1 && h.res[0].stop == 0 &&
          h.res[0].timer == 0 && h.res[0].mode == HUB_WALK,
          "D136 golden corridor: the resident starts on its cell toward stop 0");
    // d = 3 cells: HUB_WALK on every tick 1..24, HUB_DWELL on exactly 3*8+1 = 25.
    RunCtl c = { 40, 1, 24, HUB_WALK, 1, 4, 1, 1 };
    run_case(h, hf, c, k_corridor, sizeof k_corridor / sizeof k_corridor[0],
             "D136 golden corridor: d cells away enters HUB_DWELL on tick d*8+1");
    hash_case("corridor", h);
    check(h.res[0].x == 4 && h.res[0].y == 1,
          "D136 golden corridor: the resident stays on its place after the cycle");
}

static void golden_wrap() {
    World w;
    room_corridor(&w);
    HubDef d;
    def_two(&d);
    static HubState h;
    static HubFields hf;
    check(hub_init(h, hf, d, w, 6, 3), "D136 golden wrap: hub_init");
    RunCtl c = { 60, 0, 0, HUB_WALK, 1, 4, 1, 1 };   // no mode range: the table pins it
    run_case(h, hf, c, k_wrap, sizeof k_wrap / sizeof k_wrap[0],
             "D136 golden wrap: the two-stop route wraps on the tick the arithmetic says");
    hash_case("wrap", h);
}

static void golden_walled() {
    World w;
    room_walled(&w);
    HubDef d;
    def_walled(&d);
    static HubState h;
    static HubFields hf;
    check(hub_init(h, hf, d, w, 7, 3), "D136 golden walled: hub_init");
    RunCtl before = { 8, 3, 8, HUB_STUCK, 1, 3, 1, 1 };
    run_case(h, hf, before, k_walled_before, sizeof k_walled_before / sizeof k_walled_before[0],
             "D136 golden walled: a walled-off place gives HUB_STUCK and nothing moves");
    check(h.res[0].mode == HUB_STUCK, "D136 golden walled: still stuck before the rebuild");
    // open the gap and rebuild: the resident walks again and arrives
    sim_wall_set(w, 4, 1, false);
    check(hub_rebuild(h, hf, w), "D136 golden walled: hub_rebuild after the wall opens");
    check(h.res[0].mode == HUB_WALK && h.res[0].timer == 0 && h.res[0].x == 1,
          "D136 golden walled: the stuck resident is back to HUB_WALK with timer 0");
    // d = 4 cells from the reopened path: tick 8 + 4*8 + 1 = 41 at the place.
    RunCtl after = { 47, 0, 0, HUB_WALK, 1, 5, 1, 1 };
    run_case(h, hf, after, k_walled_after, sizeof k_walled_after / sizeof k_walled_after[0],
             "D136 golden walled: after the rebuild the resident walks and arrives");
    hash_case("walled", h);
}

// ---------------------------------------------------------------------------
// D138: hub_v0 for 10000 ticks
// ---------------------------------------------------------------------------
static bool g_v0_stuck = false;      // any HUB_STUCK in the 10000-tick run

static u32 run_ticks(HubState& h, const HubFields& hf, u32 n, u32* completions, bool track) {
    u32 prev_stop[16], prev_mode[16];
    for (u32 i = 0; i < h.res_count; i++) { prev_stop[i] = h.res[i].stop; prev_mode[i] = h.res[i].mode; }
    for (u32 t = 0; t < n; t++) {
        hub_tick(h, hf);
        for (u32 i = 0; i < h.res_count; i++) {
            if (h.res[i].mode == HUB_STUCK) g_v0_stuck = true;
            if (track && prev_mode[i] == HUB_DWELL && h.res[i].mode == HUB_WALK &&
                h.res[i].stop == 0 &&
                (h.res[i].stops == 1 || prev_stop[i] == h.res[i].stops - 1)) {
                completions[i]++;
            }
            prev_stop[i] = h.res[i].stop;
            prev_mode[i] = h.res[i].mode;
        }
    }
    return h.tick;
}

static void hub_v0_case() {
    HubDef d;
    check(hub_parse_file("tests/hub/hub_v0.hub", &d), "D138 hub_v0: the hub parses");
    check(d.place_count == 5, "D138 hub_v0: five places (D293: the Heart)");
    check(d.res_count == 6, "D138 hub_v0: six residents");
    RoomBin rb;
    check(room_compile_file(d.room, &rb, 0), "D138 hub_v0: its room compiles");
    World w;
    lv_world_from_room(w, rb);

    static HubState h1;
    static HubFields hf1;
    check(hub_init(h1, hf1, d, w, rb.w, rb.h), "D138 hub_v0: hub_init");
    check(hf1.cache.count == 5, "D138 hub_v0: one cached field per place");
    check(h1.res_count == 6, "D138 hub_v0: six residents in the state");
    for (u32 i = 0; i < h1.res_count; i++) {
        check(h1.res[i].stop == 0 && h1.res[i].timer == 0 && h1.res[i].mode == HUB_WALK,
              "D138 hub_v0: every resident starts in HUB_WALK toward stop 0");
        check(h1.res[i].id <= (i + 1 < h1.res_count ? h1.res[i + 1].id : 0xFFFFFFFFu),
              "D138 hub_v0: residents in ascending id order");
    }

    // Run 1: 10000 ticks, no resident ever stuck, every route completed.
    u32 completions[16];
    for (u32 i = 0; i < 16; i++) completions[i] = 0;
    run_ticks(h1, hf1, 10000, completions, true);
    check(h1.tick == 10000, "D138 hub_v0: 10000 ticks run");
    check(!g_v0_stuck, "D138 hub_v0: no resident is ever HUB_STUCK in 10000 ticks");
    for (u32 i = 0; i < h1.res_count; i++) {
        check(completions[i] >= 1, "D138 hub_v0: every resident completes its route at least once");
    }
    u64 hash1 = hub_hash(h1);
    std::printf("HASH hub.v0k %016llx\n", (unsigned long long)hash1);

    // Run 2: independent, byte-identical hash; a copy at tick 5000 run on to
    // 10000 gives the same hash (the state is self-contained).
    static HubState h2;
    static HubFields hf2;
    check(hub_init(h2, hf2, d, w, rb.w, rb.h), "D138 hub_v0: the second run inits");
    run_ticks(h2, hf2, 5000, 0, false);
    static HubState hcopy;
    hcopy = h2;                                   // the copy at tick 5000
    check(hcopy.tick == 5000, "D138 hub_v0: the copy is taken at tick 5000");
    // the copy gets its own fields, rebuilt from the World: fields are derived
    static HubFields hfc;
    check(hub_fields_build(hfc, d, w, rb.w, rb.h),
          "D138 hub_v0: the copy's fields rebuild from the World");
    run_ticks(h2, hf2, 5000, 0, false);
    check(hub_hash(h2) == hash1, "D138 hub_v0: two runs give the same hub_hash");
    run_ticks(hcopy, hfc, 5000, 0, false);
    check(hcopy.tick == 10000, "D138 hub_v0: the copy runs on to tick 10000");
    check(hub_hash(hcopy) == hash1,
          "D138 hub_v0: the copy taken at tick 5000 reaches the same hash");

    // D137: the hash moves when any one resident field moves.
    static HubState m;
    m = h1;
    m.res[0].x++;
    check(hub_hash(m) != hash1, "D137: hub_hash changes when x changes");
    m = h1;
    m.res[0].y++;
    check(hub_hash(m) != hash1, "D137: hub_hash changes when y changes");
    m = h1;
    m.res[0].stop = (m.res[0].stop + 1u) % (m.res[0].stops ? m.res[0].stops : 1u);
    check(hub_hash(m) != hash1, "D137: hub_hash changes when stop changes");
    m = h1;
    m.res[0].timer++;
    check(hub_hash(m) != hash1, "D137: hub_hash changes when timer changes");
    m = h1;
    m.res[0].mode = (u8)((m.res[0].mode + 1u) % 3u);
    check(hub_hash(m) != hash1, "D137: hub_hash changes when mode changes");
    check(hub_hash(h1) == hash1, "D137: the unmutated state still hashes the same");
}

// hub_init refuses a HubDef the parser would have refused (a HubDef can come
// from elsewhere than the parser): dwell 0, a stop's place out of range, a
// start cell outside the room, no stops.
static void init_refusals() {
    World w;
    room_corridor(&w);
    static HubState h;
    static HubFields hf;
    Golden g = { "p", 4, 1, 1, 1, 5 };
    HubDef d;
    def_one(&d, "ok", g);
    check(hub_init(h, hf, d, w, 6, 3), "hub_init accepts the valid one-stop def");
    def_one(&d, "dwell0", g);
    d.res[0].stop[0].dwell = 0;
    check(!hub_init(h, hf, d, w, 6, 3), "hub_init refuses a dwell of 0");
    def_one(&d, "place", g);
    d.res[0].stop[0].place = 1;
    check(!hub_init(h, hf, d, w, 6, 3), "hub_init refuses a stop naming no place");
    def_one(&d, "cell", g);
    d.res[0].x = 6;
    check(!hub_init(h, hf, d, w, 6, 3), "hub_init refuses a start cell outside the room");
    def_one(&d, "stops", g);
    d.res[0].stops = 0;
    check(!hub_init(h, hf, d, w, 6, 3), "hub_init refuses a resident with no stops");
}

// ---------------------------------------------------------------------------
// M4i D265: Kitty in the hub
// ---------------------------------------------------------------------------
static void walk(HubKitty& k, const World& w, u32 ticks, u8 dirs) {
    for (u32 i = 0; i < ticks; i++) hub_kitty_tick(k, w, 12, 9, dirs);
}

static void hub_kitty_case() {
    static HubDef d;
    static RoomBin rb;
    static World w;
    static HubState h;
    static HubFields hf;
    check(hub_parse_file("tests/hub/hub_v0.hub", &d) && room_compile_file(d.room, &rb, 0), "D265: the hub loads");
    lv_world_from_room(w, rb);
    check(hub_init(h, hf, d, w, rb.w, rb.h), "D265: hub_init");
    HubKitty k;
    hub_kitty_init(k, d, 0);
    check(k.x == 2 && k.y == 2 && k.timer == 0 && hub_kitty_place(k, d) == 0, "D265: she starts at the clock");
    walk(k, w, 5, 0);
    check(k.x == 2 && k.y == 2 && k.timer == 0, "D265: no key, no step");
    walk(k, w, 1, DIR_E);
    check(k.x == 3 && k.timer == TICKS_PER_CELL && k.dir == 1 && hub_kitty_place(k, d) == -1, "D265: a step starts at once");
    walk(k, w, 7, 0);
    check(k.x == 3 && k.timer == 1, "D265: and goes on without the key");
    walk(k, w, 1, 0);
    check(k.timer == 0 && k.x == 3, "D265: for 8 ticks");
    hub_kitty_init(k, d, 0);
    walk(k, w, 24, DIR_E);
    check(k.x == 5 && k.timer == 1, "D265: a held key takes 8 ticks a cell");
    walk(k, w, 25, DIR_E);
    check(k.x == 9 && hub_kitty_place(k, d) == -1, "D265: a place does not count during the step");
    walk(k, w, 7, 0);
    check(k.timer == 1 && hub_kitty_place(k, d) == -1, "D265: until its last tick");
    walk(k, w, 1, 0);
    check(hub_kitty_place(k, d) == 1, "D265: then she is at the shop");
    walk(k, w, 80, DIR_E);
    check(k.x == 10 && k.y == 2 && k.timer == 0, "D265: the wall stops her");
    walk(k, w, 1, (u8)(DIR_N | DIR_E | DIR_S | DIR_W));
    check(k.x == 10 && k.y == 1 && k.dir == 0, "D265: north comes first");
    walk(k, w, 9, DIR_N);
    check(k.y == 1 && k.timer == 0, "D265: the wall in the north too");
    HubKitty edge = { 0, 0, 0, 0 };
    static World open;
    std::memset(&open, 0, sizeof open);
    hub_kitty_tick(edge, open, 1, 1, DIR_N); hub_kitty_tick(edge, open, 1, 1, DIR_E);
    hub_kitty_tick(edge, open, 1, 1, DIR_S); hub_kitty_tick(edge, open, 1, 1, DIR_W);
    check(edge.x == 0 && edge.y == 0 && edge.timer == 0, "D265: the edge of the room stops her");

    // The picture.
    HubGame g;
    std::memset(&g, 0, sizeof g);
    g.count = 3;
    g.ch[0].open = g.ch[1].open = 1;
    hub_kitty_init(g.kitty, d, 1);
    static UiFrame base, f;
    u64 before = hub_hash(h);
    hub_frame(&h, &d, &base);
    hub_game_frame(h, d, g, &f);
    check(f.nrect == f.nquad && f.nquad == base.nquad + 2 && f.nquad <= UI_QUAD_MAX, "D265: two rects more, no text");
    check(f.quads[2].pal == 4 && f.quads[3].pal == 4 && f.quads[4].pal == 12 && f.quads[5].pal == 12,
          "D265: a closed place, or one without a chapter, is dark");
    const UiQuad& out = f.quads[base.nquad];
    const UiQuad& in = f.quads[base.nquad + 1];
    check(out.x0 == 223.0f && out.y0 == 81.0f && out.x1 == 237.0f && out.y1 == 95.0f && out.pal == 13 &&
          in.x0 == 225.0f && in.y0 == 83.0f && in.x1 == 235.0f && in.y1 == 93.0f && in.pal == 7, "D265: Kitty in her cell");
    g.kitty.timer = 4;
    g.kitty.dir = 1;
    hub_game_frame(h, d, g, &f);
    check(f.quads[base.nquad].x0 == 213.0f && f.quads[base.nquad].y0 == 81.0f, "D265: half a step back, from the west");
    g.kitty.dir = 0;
    hub_game_frame(h, d, g, &f);
    check(f.quads[base.nquad].x0 == 223.0f && f.quads[base.nquad].y0 == 91.0f, "D265: or from the south");
    check(hub_hash(h) == before, "D265: the residents are untouched");
}

// D317: the village: its map, its streets, and Frederick on the quay.
static void village_case() {
    static HubDef d;
    static RoomBin rb;
    check(hub_parse_file("tests/hub/village.hub", &d) && room_compile_file(d.room, &rb, 0), "D317: the village loads");
    check(d.place_count == 5 && d.map_w == rb.w && d.map_h == rb.h && d.map_w == 28, "D317: it has five places and a map of the room's size");
    static World w;
    lv_world_from_room(w, rb);
    static HubState h;
    static HubFields hf;
    check(hub_init(h, hf, d, w, rb.w, rb.h), "D317: hub_init");
    // Every open cell can be reached, and every resident goes on for 10000 ticks.
    u32 lost = 0, open = 0;
    for (u32 y = 0; y < d.map_h; y++)
        for (u32 x = 0; x < d.map_w; x++)
            if (hub_open(d.map[y][x])) { open++; lost += ff_dist(hf.cache.f[0], x, y) == FF_UNREACHED; }
    check(open > 150 && !lost, "D317: from the clock one can walk to every open cell");
    bool stuck = false;
    for (u32 i = 0; i < 10000; i++) {
        hub_tick(h, hf);
        for (u32 k = 0; k < h.res_count; k++) stuck = stuck || h.res[k].mode == HUB_STUCK;
    }
    check(!stuck, "D317: no resident is stuck in 10000 ticks");
    // D313: Frederick stands in her way, and she can talk to him from beside him.
    check(d.fred_x == 6 && d.fred_y == 13, "D313: Frederick is on the quay");
    HubKitty by = { d.fred_x - 1, d.fred_y, 0, 2 };
    check(hub_at_fred(by, d), "D313: beside Frederick");
    hub_kitty_tick(by, w, rb.w, rb.h, DIR_E);
    check(by.x == d.fred_x - 1 && by.timer == 0, "D313: not through him");
    hub_kitty_tick(by, w, rb.w, rb.h, DIR_W);
    check(!hub_at_fred(by, d), "D313: not while she walks");
    by.x = d.fred_x - 1; by.y = d.fred_y - 1; by.timer = 0;
    check(!hub_at_fred(by, d), "D313: nor across a corner");
    // The flat picture of it.
    static HubGame g;
    g.count = 5;
    g.ch[0].open = 1;
    hub_kitty_init(g.kitty, d, 0);
    static UiFrame f;
    hub_game_frame(h, d, g, &f);
    bool in = true;
    for (u32 i = 0; i < f.nquad; i++) in = in && f.quads[i].x0 >= 0 && f.quads[i].y0 >= 0 && f.quads[i].x1 <= 320 && f.quads[i].y1 <= 256;
    check(in && f.nquad == f.nrect && f.nquad < UI_QUAD_MAX && f.quads[f.nquad - 1].pal == 7, "D317: the flat village fits, Kathy last");
}

int main() {
    bad_fixtures();
    golden_corridor();
    golden_wrap();
    golden_walled();
    init_refusals();
    hub_v0_case();
    village_case();
    hub_kitty_case();

    std::printf("t-hub checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-hub\n" : "PASS t-hub\n");
    return g_fail ? 1 : 0;
}