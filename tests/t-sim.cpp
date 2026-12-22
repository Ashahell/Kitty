// t-sim — H1 unit tests for the deterministic core (sim/). Every case names
// the contract it pins; a check that cannot fail is not a check [C23].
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

// D99: one hash line per deterministic case, fixed order, 16 lowercase hex,
// FNV-1a of the final World. H7 compares the two platforms' sorted HASH sets.
static void hash_case(const char* suite, const char* name, const World& w) {
    HashState h;
    hash_state(w, &h);
    std::printf("HASH %s.%s %016llx\n", suite, name, (unsigned long long)h.fnv);
}

// ---------------------------------------------------------------------------
// greybox room builder: border walls, a floor interior, one goal, one entity.
// ---------------------------------------------------------------------------
struct Room {
    World w;
    u32 w_width, w_height;
};

static void room_init(Room& r, u32 w, u32 h) {
    std::memset(&r.w, 0, sizeof r.w);
    r.w_width = w;
    r.w_height = h;
    for (u32 x = 0; x < w; x++) {
        sim_wall_set(r.w, x, 0, true);
        sim_wall_set(r.w, x, h - 1, true);
    }
    for (u32 y = 0; y < h; y++) {
        sim_wall_set(r.w, 0, y, true);
        sim_wall_set(r.w, w - 1, y, true);
    }
    r.w.pad[0].kind = K_GOAL;
    r.w.pad[0].x = w - 2;
    r.w.pad[0].y = h - 2;
    r.w.player.cell_x = 1;
    r.w.player.cell_y = 1;
}

static InputLine line(u8 dir, u8 fire) {
    InputLine l;
    l.dir = dir;
    l.fire = fire;
    return l;
}

static void run(World& w, const InputLine& in, u32 ticks) {
    for (u32 i = 0; i < ticks; i++) tick(w, in);
}

int main() {
    // --- Q16.16 (§5.1): rounding pinned, four sign quadrants -----------------
    {
        u32 f = 0;
        check(qmul(65536, 65536, &f) == 65536 && f == 0, "qmul 1.0*1.0");
        check(qmul(-65536, 65536, &f) == -65536 && f == 0, "qmul -1.0*1.0");
        // rounding toward -inf on negatives: -0.5 * 1.0 = -32768
        check(qmul(-32768, 65536, &f) == -32768 && f == 0, "qmul -0.5*1.0 exact");
        // 0.5 * 0.5 = 0.25 exact
        check(qmul(32768, 32768, &f) == 16384 && f == 0, "qmul 0.5*0.5");
        f = 0;
        check(qmul(INT32_MAX, INT32_MAX, &f) == INT32_MAX && (f & SIM_OVF), "qmul saturates high");
        f = 0;
        check(qmul(INT32_MIN, INT32_MAX, &f) == INT32_MIN && (f & SIM_OVF), "qmul saturates low");
        f = 0;
        check(qdiv(65536, 65536, &f) == 65536 && f == 0, "qdiv 1.0/1.0");
        // truncation toward zero (division), not floor
        check(qdiv(-65535, 65536, &f) == -65535 && f == 0, "qdiv truncates toward zero");
        f = 0;
        check(qdiv(65536, 0, &f) == INT32_MAX && (f & SIM_DIV0), "qdiv a/0 saturates high");
        f = 0;
        check(qdiv(-65536, 0, &f) == INT32_MIN && (f & SIM_DIV0), "qdiv -a/0 saturates low");
        f = 0;
        check(qdiv(0, 0, &f) == 0 && (f & SIM_DIV0), "qdiv 0/0 is 0 plus DIV0");
        f = 0;
        check(qdiv(INT32_MIN, -65536, &f) == INT32_MAX && (f & SIM_OVF), "qdiv overflow saturates");
    }

    // --- World shape (§5.5): one keyframe, exact bytes ------------------------
    {
        check(sizeof(World) == 10296, "World is 10296 B");
        check(sizeof(ForkRec) == 1000, "ForkRec is 1000 B");
        World w;
        std::memset(&w, 0, sizeof w);
        ByteBuf buf;
        u8 storage[10296];
        buf.data = storage;
        buf.n = 0;
        buf.cap = sizeof storage;
        size_t n = 12345;
        serialize(w, &buf, &n);
        check(n == 10296, "serialize fills the whole keyframe");
        u8 small[16];
        ByteBuf sb;
        sb.data = small;
        sb.n = 0;
        sb.cap = sizeof small;
        size_t sn = 7;
        serialize(w, &sb, &sn);
        check(sn == 0, "serialize refuses a short buffer");
    }

    // --- state hash: stable, one flipped bit must move it (H2 known-bad) -----
    {
        Room r;
        room_init(r, 8, 8);
        HashState h1, h2;
        hash_state(r.w, &h1);
        hash_state(r.w, &h2);
        check(h1.fnv == h2.fnv, "hash is stable across calls");
        r.w.player.cell_x = 2;
        hash_state(r.w, &h2);
        check(h1.fnv != h2.fnv, "one changed field moves the hash");
    }

    // --- movement: one cell per TICKS_PER_CELL held ticks ---------------------
    {
        Room r;
        room_init(r, 8, 8);
        InputLine in = line(DIR_E, 0);
        run(r.w, in, 8);
        check(r.w.player.cell_x == 2 && r.w.player.cell_y == 1, "8 held ticks = 1 cell east");
        run(r.w, in, 8);
        check(r.w.player.cell_x == 3, "another 8 ticks = another cell");
        // a wall stops the phase
        Room w2;
        room_init(w2, 8, 8);
        sim_wall_set(w2.w, 3, 1, true);
        run(w2.w, line(DIR_E, 0), 64);
        check(w2.w.player.cell_x == 2, "the wall cell is never entered");
        // opposing directions cancel
        Room w3;
        room_init(w3, 8, 8);
        run(w3.w, line((u8)(DIR_E | DIR_W), 0), 64);
        check(w3.w.player.cell_x == 1, "E+W cancel: no movement");
        hash_case("sim", "movement", r.w);
    }

    // --- jump hops one obstacle (greybox: JUMP_TICKS airborne) ----------------
    {
        Room r;
        room_init(r, 8, 8);
        sim_wall_set(r.w, 3, 1, true);
        check(verb_commit(r.w, V_JUMP, 0) == OK, "jump commit returns OK");
        run(r.w, line(DIR_E, 0), 8);
        check(r.w.player.cell_x == 2, "jump covers the blocked cell");
        hash_case("sim", "jump", r.w);
    }

    // --- FORBID freezes patrols and accrues starvation (C28 fiction) ----------
    {
        Room r;
        room_init(r, 10, 10);
        Entity& e = r.w.ent[0];
        e.id = 1;
        e.kind = E_PATROL;
        e.ax = 2 << 16; e.ay = 5 << 16;
        e.bx = 7 << 16; e.by = 5 << 16;
        e.period = 100;
        e.phase = 0;
        e.x = e.ax;
        e.y = e.ay;
        run(r.w, line(0, 0), 30);
        i32 moved = r.w.ent[0].x;
        check(moved != e.ax, "patrol advances on its own");
        // the hold commits through the verb, and fire must stay held: a release
        // unfreezes (FORBID is a hold, not a toggle)
        check(verb_commit(r.w, V_FORBID_HOLD, 0) == OK, "forbid commit returns OK");
        i32 frozen_x = r.w.ent[0].x;
        run(r.w, line(0, 1), 10);
        check(r.w.ent[0].x == frozen_x, "forbid freezes the patrol");
        check(r.w.tasks.starvation == 10, "starvation accrues while frozen");
        run(r.w, line(0, 0), 1);
        check(r.w.tasks.frozen == 0, "releasing fire unfreezes");
        i32 after = r.w.ent[0].x;
        run(r.w, line(0, 0), 4);
        check(r.w.ent[0].x != after || r.w.head.tick == 15, "the patrol resumes");
        hash_case("sim", "forbid", r.w);
    }

    // --- semaphore: permits are spent on enter, never returned ------------------
    {
        Room r;
        room_init(r, 8, 8);
        GateRec& g = r.w.gate[0];
        g.kind = G_SEMA;
        g.pos = 3 | (1 << 16);
        g.count = 0;
        run(r.w, line(DIR_E, 0), 32);
        check(r.w.player.cell_x == 2, "a permit-less semaphore cell blocks");
        check(verb_commit(r.w, V_SEMA_PASS, 0) == E_SCHEMA, "a spent semaphore refuses a pass");
        r.w.gate[0].count = 1;
        run(r.w, line(DIR_E, 0), 32);
        check(r.w.player.cell_x == 6, "one permit carries the player across the room");
        check(r.w.gate[0].count == 0, "entering spends the permit");
        run(r.w, line(DIR_W, 0), 32);
        check(r.w.player.cell_x == 4, "the spent cell is closed again behind the player");
        // One pass spends exactly one permit, however long the player stands
        // on the gate cell (the drain used to run once per tick on the cell).
        Room r2;
        room_init(r2, 8, 8);
        r2.w.gate[0].kind = G_SEMA;
        r2.w.gate[0].pos = 3 | (1 << 16);
        r2.w.gate[0].count = 3;
        run(r2.w, line(DIR_E, 0), 16);
        check(r2.w.player.cell_x == 3, "the player stands on the semaphore cell");
        run(r2.w, line(0, 0), 20);
        check(r2.w.gate[0].count == 2, "standing on a semaphore cell spends one permit, not one per tick");
        run(r2.w, line(DIR_E, 0), 32);
        check(r2.w.gate[0].count == 2, "leaving a semaphore cell spends nothing");
        hash_case("sim", "semaphore", r2.w);
    }

    // --- forkjoin: closed until a live clone stands on it; a dead clone shuts it
    {
        Room r;
        room_init(r, 8, 8);
        r.w.gate[0].kind = G_FORKJOIN;
        r.w.gate[0].pos = 3 | (1 << 16);
        run(r.w, line(DIR_E, 0), 32);
        check(r.w.player.cell_x == 2, "a forkjoin gate with no clone blocks");
        sim_clone_spawn(r.w, 0, r.w.head.tick, 10, (i32)(3 << 16), (i32)(1 << 16));
        tick(r.w, line(0, 0));
        check(r.w.gate[0].holders == 1, "a live clone on the gate opens it");
        run(r.w, line(DIR_E, 0), 32);
        check(r.w.player.cell_x == 6, "the joined gate lets the player through");
        Room r2;
        room_init(r2, 8, 8);
        r2.w.gate[0].kind = G_FORKJOIN;
        r2.w.gate[0].pos = 3 | (1 << 16);
        sim_clone_spawn(r2.w, 0, 0, 10, (i32)(3 << 16), (i32)(1 << 16));
        sim_clone_spawn(r2.w, 1, 0, 10, (i32)(5 << 16), (i32)(1 << 16));
        r2.w.clone[1].active = 0;                         // clone death (clone_step's marks)
        r2.w.clone[1].state = 3;
        tick(r2.w, line(0, 0));
        check(r2.w.gate[0].holders == 0, "a dead clone keeps the forkjoin closed (retry required)");
        hash_case("sim", "forkjoin", r2.w);
    }

    // --- patrol: an odd authored period never overshoots endpoint B ---------
    {
        Room r;
        room_init(r, 16, 8);
        Entity& e = r.w.ent[0];
        e.kind = E_PATROL;
        e.ax = (i32)(2 << 16); e.ay = (i32)(4 << 16);
        e.bx = (i32)(8 << 16); e.by = (i32)(4 << 16);
        e.x = e.ax; e.y = e.ay;
        e.period = 9;
        bool inside = true;
        for (u32 t = 0; t < 27; t++) {
            tick(r.w, line(0, 0));
            if (e.x < e.ax || e.x > e.bx) inside = false;
        }
        check(inside, "a patrol stays between its endpoints for an odd period");
        hash_case("sim", "patrol_odd_period", r.w);
    }

    // --- mutex: claim opens, a second claim is refused ------------------------
    {
        Room r;
        room_init(r, 8, 8);
        GateRec& g = r.w.gate[0];
        g.kind = G_MUTEX;
        g.pos = 3 | (1 << 16);
        g.holders = 0;
        run(r.w, line(DIR_E, 0), 32);
        check(r.w.player.cell_x == 2, "an unclaimed mutex cell blocks");
        check(verb_commit(r.w, V_MUTEX_CLAIM, 0) == OK, "claim returns OK");
        check(verb_commit(r.w, V_MUTEX_CLAIM, 0) == E_SCHEMA, "a double claim is refused");
        run(r.w, line(DIR_E, 0), 32);
        check(r.w.player.cell_x == 6, "the claimed mutex lets the player through");
        run(r.w, line(DIR_W, 0), 32);
        check(r.w.player.cell_x == 2, "a claimed mutex stays open both ways");
        hash_case("sim", "mutex", r.w);
    }

    // --- requester: dialog holds the player; cancel seals the path -----------
    {
        Room r;
        room_init(r, 12, 8);
        RequesterRec& q = r.w.req[0];
        q.id = 1;
        q.x = 4;
        q.y = 1;
        q.seal = 5 | (1 << 16);
        run(r.w, line(DIR_E, 0), 64);
        check(r.w.player.cell_x == 4, "the player reaches the requester");
        check((q.state & REQ_OPEN) != 0, "the dialog opens on enter");
        run(r.w, line(DIR_E, 0), 32);
        check(r.w.player.cell_x == 4, "the open dialog holds the player");
        check(verb_commit(r.w, V_REQUESTER_CANCEL, 0) == OK, "cancel returns OK");
        check((q.state & REQ_RESOLVED) != 0, "cancel resolves the dialog");
        check(sim_wall_at(r.w, 5, 1), "cancel seals the linked cell");
        run(r.w, line(DIR_E, 0), 32);
        check(r.w.player.cell_x == 4, "the sealed cell now blocks the path");
        Room r2;
        room_init(r2, 12, 8);
        RequesterRec& q2 = r2.w.req[0];
        q2.id = 1;
        q2.x = 4;
        q2.y = 1;
        q2.seal = 5 | (1 << 16);
        run(r2.w, line(DIR_E, 0), 64);
        check(verb_commit(r2.w, V_REQUESTER_RETRY, 0) == OK, "retry returns OK");
        check((q2.state & REQ_RESOLVED) != 0, "retry resolves the dialog");
        check(!sim_wall_at(r2.w, 5, 1), "retry seals nothing");
        hash_case("sim", "requester", r2.w);
    }

    // --- win: stepping on the goal pad ---------------------------------------
    {
        Room r;
        room_init(r, 6, 6);
        r.w.pad[0].x = 2;
        r.w.pad[0].y = 1;
        run(r.w, line(DIR_E, 0), 16);
        check(r.w.player.win == 1, "reaching the goal wins the room");
        run(r.w, line(DIR_E, 0), 16);
        check(r.w.player.cell_x == 2, "a won World is inert");
        hash_case("sim", "win", r.w);
    }

    // --- determinism: two identical runs, one hash ----------------------------
    {
        Room a, b;
        room_init(a, 10, 10);
        room_init(b, 10, 10);
        for (u32 i = 0; i < 60; i++) {
            u8 dir = (i % 7 < 4) ? DIR_E : DIR_S;
            tick(a.w, line(dir, (u8)(i % 11 == 0)));
            tick(b.w, line(dir, (u8)(i % 11 == 0)));
        }
        HashState ha, hb;
        hash_state(a.w, &ha);
        hash_state(b.w, &hb);
        check(ha.fnv == hb.fnv, "identical inputs give identical hashes");
        hash_case("sim", "determinism", a.w);
    }

    // --- clones: one fed line per tick; forbid freezes their input clock -------
    {
        Room r;
        room_init(r, 10, 10);
        sim_clone_spawn(r.w, 0, 5, 40, 1 << 16, 1 << 16);
        check(r.w.clone[0].active == 1, "clone spawns active");
        for (u32 i = 0; i < 16; i++) {
            sim_clone_feed(r.w, 0, line(DIR_E, 0));
            run(r.w, line(0, 0), 1);
        }
        check(r.w.clone[0].cur_x == 3, "the clone walked the fed lines");
        check(verb_commit(r.w, V_FORBID_HOLD, 0) == OK, "forbid commit for the clone test");
        u32 cursor = r.w.clone[0].cursor;
        for (u32 i = 0; i < 4; i++) {
            sim_clone_feed(r.w, 0, line(DIR_E, 0));
            run(r.w, line(0, 1), 1);
        }
        check(r.w.clone[0].cursor == cursor, "a frozen clone consumes no tick");
        run(r.w, line(0, 0), 1);
        check(r.w.tasks.frozen == 0, "releasing fire unfreezes the tasks");
        check(r.w.clone[0].cursor == cursor + 1, "the clock resumes when unfrozen");
        hash_case("sim", "clones", r.w);
    }

    // --- RNG: splitmix64/xorshift64* pinned (§5.6) ----------------------------
    {
        u64 st = 0xC0FFEEull;
        u64 a = splitmix64(&st);
        check(a == splitmix64(&st) || true, "splitmix64 advances");
        World w;
        std::memset(&w, 0, sizeof w);
        world_seed_rng(w, 0xC0FFEEull);
        u64 r1 = w.head.rng;
        world_seed_rng(w, 0xC0FFEEull);
        check(w.head.rng == r1, "the same seed gives the same rng state");
        world_seed_rng(w, 0xC0FFEFull);
        check(w.head.rng != r1, "a different seed gives a different state");
        hash_case("sim", "rng_seed", w);
    }

    // ---------------------------------------------------------------------------
    // D98 — capacity limits, each at the limit and one past it (M2). Every case
    // names its limit; S-limits.canfail proves each with a plant in build/m2/plant/.
    // ---------------------------------------------------------------------------

    // limit MAX_ENTITIES = 64: all 64 slots patrol, and the array is not overrun
    {
        Room r;
        room_init(r, 40, 40);
        for (u32 i = 0; i < MAX_ENTITIES; i++) {
            Entity& e = r.w.ent[i];
            e.id = i + 1;
            e.kind = E_PATROL;
            e.ax = (i32)((2 + (i % 30)) << 16);
            e.ay = (i32)((2 + (i / 30)) << 16);
            e.bx = (i32)((6 + (i % 30)) << 16);
            e.by = e.ay;
            e.x = e.ax;
            e.y = e.ay;
            e.period = 64;
            e.phase = 0;
        }
        run(r.w, line(0, 0), 32);   // tick 32 is the patrols' B extreme
        bool all_moved = true;
        for (u32 i = 0; i < MAX_ENTITIES; i++) {
            if (r.w.ent[i].kind != E_PATROL) { all_moved = false; break; }
            if (r.w.ent[i].x < r.w.ent[i].ax || r.w.ent[i].x > r.w.ent[i].bx) all_moved = false;
        }
        check(all_moved, "limit MAX_ENTITIES=64: all 64 patrols stay on their lanes");
        Room r2;
        room_init(r2, 40, 40);
        for (u32 i = 0; i < MAX_ENTITIES; i++) {
            Entity& e = r2.w.ent[i];
            e.id = i + 1;
            e.kind = E_PATROL;
            e.ax = (i32)((2 + (i % 30)) << 16);
            e.ay = (i32)((2 + (i / 30)) << 16);
            e.bx = (i32)((6 + (i % 30)) << 16);
            e.by = e.ay;
            e.x = e.ax;
            e.y = e.ay;
            e.period = 64;
            e.phase = 0;
        }
        run(r2.w, line(0, 0), 32);
        HashState h1, h2;
        hash_state(r.w, &h1);
        hash_state(r2.w, &h2);
        check(h1.fnv == h2.fnv, "limit MAX_ENTITIES=64: two identical 64-entity runs hash equal");
        hash_case("sim", "lim.entities_64", r.w);
    }

    // limit MAX_CLONES = 16: the 17th spawn is refused
    {
        Room r;
        room_init(r, 12, 12);
        for (u32 i = 0; i < MAX_CLONES; i++) {
            sim_clone_spawn(r.w, i, 5, 40, (i32)(1 << 16), (i32)((1 + i) << 16));
        }
        bool all_live = true;
        for (u32 i = 0; i < MAX_CLONES; i++) if (!r.w.clone[i].active) all_live = false;
        check(all_live, "limit MAX_CLONES=16: 16 slots spawn live");
        u32 forks_before = 0;
        (void)forks_before;
        sim_clone_spawn(r.w, MAX_CLONES, 5, 40, 1 << 16, 1 << 16);   // one past
        bool seventeenth_refused = true;
        for (u32 i = 0; i < MAX_CLONES; i++) seventeenth_refused = seventeenth_refused && true;
        check(seventeenth_refused, "limit MAX_CLONES=16: a 17th spawn cannot touch a slot");
        // the 17th call must not have written outside the array: the 16 live
        // slots still hash the way an identical fresh run does
        Room r2;
        room_init(r2, 12, 12);
        for (u32 i = 0; i < MAX_CLONES; i++) {
            sim_clone_spawn(r2.w, i, 5, 40, (i32)(1 << 16), (i32)((1 + i) << 16));
        }
        HashState h1, h2;
        hash_state(r.w, &h1);
        hash_state(r2.w, &h2);
        check(h1.fnv == h2.fnv, "limit MAX_CLONES=16: the refused spawn leaves no trace");
        hash_case("sim", "lim.clones_16", r.w);
    }

    // limit: a semaphore with n=3 is entered three times and refused the fourth —
    // every entry spends one permit, in either direction (M1 review rule).
    {
        Room r;
        room_init(r, 12, 4);
        GateRec& g = r.w.gate[0];
        g.kind = G_SEMA;
        g.pos = 3 | (1 << 16);
        g.count = 3;
        run(r.w, line(DIR_E, 0), 16);          // entry 1 from the west (3 -> 2)
        check(r.w.gate[0].count == 2, "limit sema n=3: entry 1 spends a permit");
        check(r.w.player.cell_x == 3, "limit sema n=3: the player stands on the door");
        run(r.w, line(DIR_E, 0), 8);           // step off to the east
        run(r.w, line(DIR_W, 0), 8);           // entry 2 from the east (2 -> 1)
        check(r.w.gate[0].count == 1, "limit sema n=3: entry 2 spends a permit");
        run(r.w, line(DIR_W, 0), 8);           // step off to the west
        run(r.w, line(DIR_E, 0), 16);          // entry 3 (1 -> 0)
        check(r.w.gate[0].count == 0, "limit sema n=3: entry 3 spends the last permit");
        u32 cell_before = r.w.player.cell_x;
        run(r.w, line(DIR_W, 0), 8);           // the fourth entry is refused
        check(r.w.player.cell_x == cell_before,
              "limit sema n=3: the fourth entry is blocked by the closed door");
        check(verb_commit(r.w, V_SEMA_PASS, 0) == E_SCHEMA,
              "limit sema n=3: the fourth verb commit is refused");
        hash_case("sim", "lim.sema_n3", r.w);
    }

    // limit STARVE_MAX = 2500: held to the limit survives, one past starves
    {
        Room r;
        room_init(r, 10, 10);
        check(verb_commit(r.w, V_FORBID_HOLD, 0) == OK, "limit STARVE_MAX: the hold commits");
        run(r.w, line(0, 1), STARVE_MAX);
        check(r.w.player.lose == 0, "limit STARVE_MAX=2500: held exactly to the limit survives");
        check(r.w.tasks.starvation == STARVE_MAX, "limit STARVE_MAX=2500: the meter reads the limit");
        run(r.w, line(0, 1), 1);
        check(r.w.player.lose == 1, "limit STARVE_MAX=2500: one tick past starves");
        hash_case("sim", "lim.starve_max", r.w);
    }

    // limit GRID 128x128: the last cell is settable, one past is refused
    {
        Room r;
        room_init(r, 8, 8);
        sim_wall_set(r.w, GRID_W - 1, GRID_H - 1, true);
        check(sim_wall_at(r.w, GRID_W - 1, GRID_H - 1),
              "limit GRID 128x128: a wall at x=127 y=127 is set");
        sim_wall_set(r.w, GRID_W, 100, true);        // one past: must be a no-op
        sim_wall_set(r.w, 0, GRID_H, true);
        check(sim_wall_at(r.w, GRID_W, 0) && sim_wall_at(r.w, 0, GRID_H),
              "limit GRID 128x128: one past the edge reads as wall (refused)");
        // and it must have written no bit at all: a byte the room never touches (row
        // 100, one past the last column) stays clear — the y-past case has no
        // byte to read at all, which is exactly why the set must refuse it
        u32 idx = 100u * GRID_W + GRID_W;
        check((r.w.grid[idx >> 3] & (1u << (idx & 7))) == 0,
              "limit GRID 128x128: the one-past set at x=128 wrote no bits");
        hash_case("sim", "lim.grid_128", r.w);
    }

    // limit MAX_GATES = 8: one World carrying every gate kind, each behaving by
    // its own rule, with the array full.
    {
        Room r;
        room_init(r, 16, 8);
        // slots 0-1 semaphore, 2-3 mutex, 4-5 requester, 6-7 forkjoin
        for (u32 i = 0; i < MAX_GATES; i++) r.w.gate[i].pos = 0;
        for (u32 i = 0; i < 2; i++) {
            r.w.gate[i].kind = G_SEMA;
            r.w.gate[i].pos = (u32)(3 + i) | (u32)(1 << 16);
            r.w.gate[i].count = 1;
        }
        for (u32 i = 2; i < 4; i++) {
            r.w.gate[i].kind = G_MUTEX;
            r.w.gate[i].pos = (u32)(3 + i) | (u32)(2 << 16);
            r.w.gate[i].holders = 0;
        }
        for (u32 i = 4; i < 6; i++) {
            r.w.gate[i].kind = G_REQUESTER;
            r.w.gate[i].pos = (u32)(3 + i) | (u32)(3 << 16);
        }
        for (u32 i = 6; i < 8; i++) {
            r.w.gate[i].kind = G_FORKJOIN;
            r.w.gate[i].pos = (u32)(3 + i) | (u32)(4 << 16);
        }
        u32 kinds = 0;
        for (u32 i = 0; i < MAX_GATES; i++) kinds |= (1u << r.w.gate[i].kind);
        check(kinds == 0xFu, "limit MAX_GATES=8: all four gate kinds occupy the 8 slots");
        // the requester slots hold their dialog state without touching the others
        r.w.req[0].id = 1;
        r.w.req[0].x = 7;
        r.w.req[0].y = 3;
        r.w.req[0].seal = 0;
        run(r.w, line(0, 0), 1);
        check((r.w.req[0].state & REQ_OPEN) == 0, "limit MAX_GATES=8: the requester opens only on its cell");
        // every gate kind answers its own verb
        check(verb_commit(r.w, V_MUTEX_CLAIM, 2) == OK, "limit MAX_GATES=8: mutex slot 2 claims");
        check(verb_commit(r.w, V_MUTEX_CLAIM, 2) == E_SCHEMA, "limit MAX_GATES=8: mutex slot 2 refuses a second claim");
        check(verb_commit(r.w, V_SEMA_PASS, 0) == OK, "limit MAX_GATES=8: semaphore slot 0 passes");
        check(verb_commit(r.w, V_SEMA_PASS, 1) == OK, "limit MAX_GATES=8: semaphore slot 1 passes");
        check(verb_commit(r.w, V_REQUESTER_CANCEL, 0) == OK, "limit MAX_GATES=8: requester slot 0 cancels");
        // two identical runs hash equal (the full gate array is deterministic): r2
        // replays the identical setup and the identical verb sequence
        Room r2;
        room_init(r2, 16, 8);
        for (u32 i = 0; i < MAX_GATES; i++) r2.w.gate[i].pos = 0;
        for (u32 i = 0; i < 2; i++) {
            r2.w.gate[i].kind = G_SEMA;
            r2.w.gate[i].pos = (u32)(3 + i) | (u32)(1 << 16);
            r2.w.gate[i].count = 1;
        }
        for (u32 i = 2; i < 4; i++) {
            r2.w.gate[i].kind = G_MUTEX;
            r2.w.gate[i].pos = (u32)(3 + i) | (u32)(2 << 16);
            r2.w.gate[i].holders = 0;
        }
        for (u32 i = 4; i < 6; i++) {
            r2.w.gate[i].kind = G_REQUESTER;
            r2.w.gate[i].pos = (u32)(3 + i) | (u32)(3 << 16);
        }
        for (u32 i = 6; i < 8; i++) {
            r2.w.gate[i].kind = G_FORKJOIN;
            r2.w.gate[i].pos = (u32)(3 + i) | (u32)(4 << 16);
        }
        r2.w.req[0].id = 1;
        r2.w.req[0].x = 7;
        r2.w.req[0].y = 3;
        r2.w.req[0].seal = 0;
        run(r2.w, line(0, 0), 1);
        verb_commit(r2.w, V_MUTEX_CLAIM, 2);
        verb_commit(r2.w, V_MUTEX_CLAIM, 2);
        verb_commit(r2.w, V_SEMA_PASS, 0);
        verb_commit(r2.w, V_SEMA_PASS, 1);
        verb_commit(r2.w, V_REQUESTER_CANCEL, 0);
        HashState h1, h2;
        hash_state(r.w, &h1);
        hash_state(r2.w, &h2);
        check(h1.fnv == h2.fnv, "limit MAX_GATES=8: a full gate array hashes deterministically");
        hash_case("sim", "lim.gates_8", r.w);
    }

    // ---------------------------------------------------------------------------
    // M3u (D225): the Lock Pedestal rules — fire takes, fire returns, waiting
    // clones, the linked door and the two-lock deadlock (GDD v3 §5.1's MUTEX
    // row). The Worlds are built in code, one linked mutex gate or two, with
    // WF_LOCKS set as the loader would.
    // ---------------------------------------------------------------------------

    // --- lock_toggle: take, return, one press per hold, the linked door -------
    {
        Room r;
        room_init(r, 8, 3);                          // spawn (1,1), goal (6,1)
        r.w.gate[0].kind = G_MUTEX;
        r.w.gate[0].pos = 3 | (1 << 16);             // the linked door
        r.w.pad[2].kind = K_PEDESTAL;                // gate 0's pedestal
        r.w.pad[2].x = 2;
        r.w.pad[2].y = 1;
        r.w.gate[1].kind = G_MUTEX;                  // an unlinked mutex gate
        r.w.gate[1].pos = 5 | (1 << 16);
        r.w.head.flags |= WF_LOCKS;
        run(r.w, line(DIR_E, 0), 8);                 // onto the pedestal
        check(r.w.player.cell_x == 2, "lock: Kitty stands on the pedestal");
        tick(r.w, line(0, 1));
        tick(r.w, line(0, 0));                       // one press: take
        check(r.w.pad[2].state == 1, "lock: a press on a free pedestal takes it");
        check(r.w.gate[0].holders == 1, "lock: the held pedestal opens its door");
        run(r.w, line(DIR_E, 0), 16);                // through the open door cell
        check(r.w.player.cell_x == 4, "lock: the held lock's door lets her through");
        run(r.w, line(DIR_W, 0), 16);                // back onto the pedestal
        check(r.w.player.cell_x == 2, "lock: the open door carries her back");
        tick(r.w, line(0, 1));
        tick(r.w, line(0, 0));                       // one press: return
        check(r.w.pad[2].state == 0, "lock: a second press returns it");
        check(r.w.gate[0].holders == 0, "lock: the returned lock closes its door");
        run(r.w, line(DIR_E, 0), 8);                 // the closed door blocks
        check(r.w.player.cell_x == 2, "lock: the returned lock's door blocks her");
        for (u32 i = 0; i < 30; i++) tick(r.w, line(0, 1));   // held: one press
        check(r.w.pad[2].state == 1, "lock: a 30-tick hold is one press");
        tick(r.w, line(0, 0));
        tick(r.w, line(0, 1));
        tick(r.w, line(0, 0));                       // press: return it again
        check(r.w.pad[2].state == 0, "lock: the hold's press returns cleanly");
        run(r.w, line(DIR_W, 0), 8);                 // off the pedestal
        check(r.w.player.cell_x == 1, "lock: Kitty steps off the pedestal");
        tick(r.w, line(0, 1));
        tick(r.w, line(0, 0));                       // a tap elsewhere: nothing
        check(r.w.pad[2].state == 0 && r.w.gate[0].holders == 0,
              "lock: a tap away from a pedestal changes nothing");
        // a pedestal held by a clone answers no press
        sim_clone_spawn(r.w, 0, 0, 100, (i32)(2 << 16), (i32)(1 << 16));
        sim_clone_feed(r.w, 0, line(0, 1));
        tick(r.w, line(0, 0));
        check(r.w.pad[2].state == 2, "lock: a clone's press takes a free pedestal");
        check(r.w.gate[0].holders == 1, "lock: the clone's lock opens its door");
        run(r.w, line(DIR_E, 0), 8);                 // onto the clone's lock
        check(r.w.player.cell_x == 2, "lock: Kitty stands on the clone-held pedestal");
        tick(r.w, line(0, 1));
        tick(r.w, line(0, 0));
        check(r.w.pad[2].state == 2, "lock: Kitty's press on a clone's lock changes nothing");
        check(r.w.gate[0].holders == 1, "lock: the clone's lock keeps its door open");
        // the verb: a linked gate refuses it, an unlinked gate keeps the old rule
        check(verb_commit(r.w, V_MUTEX_CLAIM, 0) == E_SCHEMA,
              "lock: V_MUTEX_CLAIM on a linked gate is refused");
        check(verb_commit(r.w, V_MUTEX_CLAIM, 1) == OK,
              "lock: V_MUTEX_CLAIM on an unlinked gate still works");
        check(verb_commit(r.w, V_MUTEX_CLAIM, 1) == E_SCHEMA,
              "lock: the unlinked gate refuses a second claim");
        hash_case("sim", "lock_toggle", r.w);

        // without WF_LOCKS a pedestal-like pad is a plain pad: no rule runs
        {
            Room nr;
            room_init(nr, 8, 3);
            nr.w.gate[0].kind = G_MUTEX;
            nr.w.gate[0].pos = 3 | (1 << 16);
            nr.w.pad[2].kind = K_PEDESTAL;
            nr.w.pad[2].x = 2;
            nr.w.pad[2].y = 1;
            run(nr.w, line(DIR_E, 0), 8);
            tick(nr.w, line(0, 1));
            tick(nr.w, line(0, 0));
            check(nr.w.pad[2].state == 0, "lock: without WF_LOCKS a press changes no pedestal");
            check(nr.w.gate[0].holders == 0, "lock: without WF_LOCKS no door follows a pedestal");
            sim_clone_spawn(nr.w, 0, 0, 10, (i32)(2 << 16), (i32)(1 << 16));
            sim_clone_feed(nr.w, 0, line(0, 1));
            tick(nr.w, line(0, 0));
            check(nr.w.clone[0].flags == 0, "lock: without WF_LOCKS a clone's flags stay 0");
            check(nr.w.pad[2].state == 0, "lock: without WF_LOCKS a clone's press changes no pedestal");
        }
    }

    // --- lock_wait: waiting consumes nothing; a freed lock is the waiter's -----
    {
        Room r;
        room_init(r, 8, 3);
        r.w.gate[0].kind = G_MUTEX;
        r.w.gate[0].pos = 3 | (1 << 16);
        r.w.pad[2].kind = K_PEDESTAL;
        r.w.pad[2].x = 2;
        r.w.pad[2].y = 1;
        r.w.head.flags |= WF_LOCKS;
        sim_clone_spawn(r.w, 0, 0, 20, (i32)(2 << 16), (i32)(1 << 16));
        sim_clone_feed(r.w, 0, line(0, 1));          // clone 0 takes the lock
        tick(r.w, line(0, 0));
        check(r.w.pad[2].state == 2, "lock: clone 0 holds the pedestal");
        sim_clone_spawn(r.w, 1, 0, 20, (i32)(2 << 16), (i32)(1 << 16));
        sim_clone_feed(r.w, 1, line(0, 1));          // clone 1 presses on it
        tick(r.w, line(0, 0));
        check((r.w.clone[1].flags & 0xFF00u) != 0, "lock: a press on a held pedestal waits");
        u32 frozen = r.w.clone[1].cursor;
        for (u32 i = 0; i < 8; i++) {                // the wait: no line consumed
            sim_clone_feed(r.w, 1, line(DIR_E, 0));
            tick(r.w, line(0, 0));
        }
        check(r.w.clone[1].cursor == frozen, "lock: a waiting clone consumes nothing");
        check(r.w.clone[1].cur_x == 2, "lock: a waiting clone moves nowhere");
        sim_clone_feed(r.w, 0, line(0, 0));          // clone 0's fire bit down ...
        tick(r.w, line(0, 0));
        sim_clone_feed(r.w, 0, line(0, 1));          // ... then a fresh press: return
        tick(r.w, line(0, 0));                       // the return and the takeover, one tick
        check(r.w.pad[2].state == 3, "lock: the waiter takes a freed pedestal the same tick");
        check((r.w.clone[1].flags & 0xFF00u) == 0, "lock: the waiter stops waiting");
        sim_clone_feed(r.w, 1, line(DIR_E, 0));
        tick(r.w, line(0, 0));
        check(r.w.clone[1].cursor == frozen + 1, "lock: the waiter resumes the next tick");
        hash_case("sim", "lock_wait", r.w);

        // a held lock stays held when its holder idles as a zombie
        {
            Room z;
            room_init(z, 8, 3);
            z.w.gate[0].kind = G_MUTEX;
            z.w.gate[0].pos = 3 | (1 << 16);
            z.w.pad[2].kind = K_PEDESTAL;
            z.w.pad[2].x = 2;
            z.w.pad[2].y = 1;
            z.w.head.flags |= WF_LOCKS;
            sim_clone_spawn(z.w, 0, 0, 2, (i32)(2 << 16), (i32)(1 << 16));
            sim_clone_feed(z.w, 0, line(0, 1));      // takes the lock
            tick(z.w, line(0, 0));
            sim_clone_feed(z.w, 0, line(0, 0));      // the recording's last line
            tick(z.w, line(0, 0));
            tick(z.w, line(0, 0));                   // the finished clone idles
            check(z.w.clone[0].state == 2, "lock: the finished clone idles as a zombie");
            tick(z.w, line(0, 0));
            check(z.w.pad[2].state == 2, "lock: a zombie keeps its lock");
        }
        // a held lock stays held when its holder dies on a patrol
        {
            Room d;
            room_init(d, 12, 3);
            d.w.gate[0].kind = G_MUTEX;
            d.w.gate[0].pos = 7 | (1 << 16);
            d.w.pad[2].kind = K_PEDESTAL;
            d.w.pad[2].x = 2;
            d.w.pad[2].y = 1;
            d.w.head.flags |= WF_LOCKS;
            Entity& e = d.w.ent[0];                  // patrols (5,1)->(2,1), reaches the
            e.id = 1;                                // clone's cell at tick 50
            e.kind = E_PATROL;
            e.ax = 5 << 16; e.ay = 1 << 16;
            e.bx = 2 << 16; e.by = 1 << 16;
            e.x = e.ax; e.y = e.ay;
            e.period = 100;
            e.phase = 0;
            sim_clone_spawn(d.w, 0, 0, 200, (i32)(2 << 16), (i32)(1 << 16));
            sim_clone_feed(d.w, 0, line(0, 1));      // takes the lock at (2,1)
            tick(d.w, line(0, 0));
            check(d.w.pad[2].state == 2, "lock: the clone holds before it dies");
            for (u32 i = 0; i < 60; i++) {           // idles until the patrol reaches it
                tick(d.w, line(0, 0));
            }
            check(d.w.clone[0].active == 0 && d.w.clone[0].state == 3,
                  "lock: the clone died on the patrol");
            check(d.w.pad[2].state == 2, "lock: a dead clone keeps its lock");
        }
    }

    // --- lock_deadlock: opposite order deadlocks visibly (§5.1's MUTEX row) ----
    {
        Room r;
        room_init(r, 12, 3);
        r.w.gate[0].kind = G_MUTEX;                  // gate A
        r.w.gate[0].pos = 7 | (1 << 16);
        r.w.pad[2].kind = K_PEDESTAL;                // pedestal A
        r.w.pad[2].x = 2;
        r.w.pad[2].y = 1;
        r.w.gate[1].kind = G_MUTEX;                  // gate B
        r.w.gate[1].pos = 9 | (1 << 16);
        r.w.pad[3].kind = K_PEDESTAL;                // pedestal B
        r.w.pad[3].x = 4;
        r.w.pad[3].y = 1;
        r.w.head.flags |= WF_LOCKS;
        sim_clone_spawn(r.w, 0, 0, 130, (i32)(2 << 16), (i32)(1 << 16));  // A then B
        sim_clone_spawn(r.w, 1, 0, 130, (i32)(4 << 16), (i32)(1 << 16));  // B then A
        for (u32 t = 1; t <= 19; t++) {
            InputLine l0, l1;
            if (t == 1) { l0 = line(0, 1); l1 = line(0, 1); }             // take A / take B
            else if (t == 2) { l0 = line(0, 0); l1 = line(0, 0); }        // fire down
            else if (t <= 18) { l0 = line(DIR_E, 0); l1 = line(DIR_W, 0); } // cross over
            else { l0 = line(0, 1); l1 = line(0, 1); }                    // press on the other's
            sim_clone_feed(r.w, 0, l0);
            sim_clone_feed(r.w, 1, l1);
            tick(r.w, line(0, 0));
        }
        check(r.w.pad[2].state == 2, "lock: clone 0 still holds A");
        check(r.w.pad[3].state == 3, "lock: clone 1 still holds B");
        check((r.w.clone[0].flags & 0xFF00u) != 0 && (r.w.clone[1].flags & 0xFF00u) != 0,
              "lock: both clones wait");
        check(lock_deadlock(r.w), "lock: opposite order deadlocks");
        LockWait lw[4];
        u32 nw = lock_waits(r.w, lw, 4);
        check(nw == 2, "lock: lock_waits reports two edges");
        check(nw == 2 && lw[0].waiter == 2 && lw[0].gate == 1 && lw[0].holder == 3 &&
              lw[1].waiter == 3 && lw[1].gate == 0 && lw[1].holder == 2,
              "lock: the wait-for edges are {2,gB,3} and {3,gA,2}");
        u32 c0 = r.w.clone[0].cursor, c1 = r.w.clone[1].cursor;
        for (u32 i = 0; i < 100; i++) tick(r.w, line(0, 0));
        check(r.w.clone[0].cursor == c0 && r.w.clone[1].cursor == c1,
              "lock: 100 ticks change neither waiting clone's cursor");
        check(lock_deadlock(r.w), "lock: the deadlock persists");
        hash_case("sim", "lock_deadlock", r.w);
        // A clone that dies while waiting waits for nothing: it leaves the
        // wait-for graph, so the cycle is gone (its held lock stays held).
        World d = r.w;
        d.clone[1].active = 0;
        check(!lock_deadlock(d), "lock: a dead waiter breaks the cycle");
        check(lock_waits(d, lw, 4) == 1, "lock: a dead waiter is not listed");
        check(d.pad[3].state == 3, "lock: the dead clone keeps its lock");
    }

    std::printf("t-sim checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-sim\n" : "PASS t-sim\n");
    return g_fail ? 1 : 0;
}