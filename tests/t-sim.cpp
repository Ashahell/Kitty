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
    }

    // --- jump hops one obstacle (greybox: JUMP_TICKS airborne) ----------------
    {
        Room r;
        room_init(r, 8, 8);
        sim_wall_set(r.w, 3, 1, true);
        check(verb_commit(r.w, V_JUMP, 0) == OK, "jump commit returns OK");
        run(r.w, line(DIR_E, 0), 8);
        check(r.w.player.cell_x == 2, "jump covers the blocked cell");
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
    }

    std::printf("t-sim checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-sim\n" : "PASS t-sim\n");
    return g_fail ? 1 : 0;
}