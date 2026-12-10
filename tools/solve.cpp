// tools/solve.cpp — the puzzle solver core (H3/C22). Macro-move search over
// real Worlds; every edge is an achievable input sequence (8 ticks of a held
// direction, a 25-tick verb hold, a 1-tick wait), so a found solution is a
// replayable log. Budgeted: it reports INCONCLUSIVE, never hangs. Known-bad
// inputs it must catch: a walled-off goal (unsolvable, not a hang) and a room
// solvable with fewer verbs than PAR declares.
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "solve.h"
#include "room_parse.h"
#include "goalfield.h"

namespace {

constexpr u32 SOLVE_MEM = 1u << 20;      // memo slots (hash -> best cost)
constexpr u32 SOLVE_DEFAULT_BUDGET = 500000;

struct MemoSlot {
    u64 key;
    u32 cost;
    u32 used;
};

MemoSlot g_memo[SOLVE_MEM];

// The goal-distance field of the room being searched (F4): its ticks are an
// admissible, consistent lower bound on the cost to WIN from a cell.
GoalField g_field;

bool memo_better(u64 key, u32 cost) {
    u32 i = (u32)(key % SOLVE_MEM);
    for (u32 probe = 0; probe < 64; probe++) {
        MemoSlot& s = g_memo[(i + probe) % SOLVE_MEM];
        if (!s.used) {
            s.used = 1;
            s.key = key;
            s.cost = cost;
            return true;
        }
        if (s.key == key) {
            if (cost < s.cost) { s.cost = cost; return true; }
            return false;
        }
    }
    return true;    // table hot: allow the expansion (bounded by the budget)
}

struct Best {
    u32 ticks;
    u32 verbs;
    bool found;
};

struct Ctx {
    const RoomBin* room;
    u32 budget;
    u32 bound;
    u64 expansions;
    Best best;
    struct Step { u8 kind; u8 dir; u8 arg; } path[4096];
    u32 path_len;
    struct Step cur[4096];
    u32 cur_len;
};

// macro kinds
constexpr u8 M_WAIT = 0;      // 1 tick, no input
constexpr u8 M_HOLD = 1;      // 8 ticks holding a direction
constexpr u8 M_JUMP = 2;      // tap-fire + 8 ticks holding a direction
constexpr u8 M_VERB = 3;      // 25-tick hold-fire, then verb_commit(v, arg)
constexpr u8 M_UNFORBID = 4;  // 1 tick releasing fire
constexpr u8 M_FHOLD = 5;     // 8 ticks holding a direction with fire held (frozen)

struct World g_stack_worlds[4200];

// Reduced state key: the parts of the World that decide the future. The dense
// hold counters and the sub-cell offsets are excluded so that states reached
// by different paths with the same meaning dedupe (that is what keeps the
// memo effective); the grid is hashed because cancel-seals mutate it.
void state_key(const World& w, u64* key) {
    HashState h;
    h.fnv = FNV_OFFSET;
    u32 head[6];
    head[0] = w.head.tick;
    head[1] = w.player.cell_x;
    head[2] = w.player.cell_y;
    head[3] = w.player.state;
    head[4] = w.tasks.frozen;
    head[5] = w.player.jump_timer;
    fnv1a_bytes(&h, head, sizeof head);
    for (u32 i = 0; i < MAX_ENTITIES; i++) {
        u32 e[3];
        e[0] = w.ent[i].kind;
        e[1] = (u32)w.ent[i].x;
        e[2] = (u32)w.ent[i].y;
        fnv1a_bytes(&h, e, sizeof e);
    }
    for (u32 i = 0; i < MAX_GATES; i++) {
        u32 g[3];
        g[0] = w.gate[i].kind;
        g[1] = w.gate[i].holders;
        g[2] = w.gate[i].count;
        fnv1a_bytes(&h, g, sizeof g);
    }
    for (u32 i = 0; i < MAX_REQUESTERS; i++) {
        u32 q[2];
        q[0] = w.req[i].state;
        q[1] = w.req[i].seal;
        fnv1a_bytes(&h, q, sizeof q);
    }
    fnv1a_bytes(&h, w.grid, GRID_BYTES);
    *key = h.fnv;
}

bool walk(Ctx& c, World& w, u32 cost, u32 verbs);

// Apply one macro to a copy of w; returns false when the macro is not legal.
bool apply_macro(const World& in, World& out, u8 kind, u8 dir, u8 arg,
                 u32* cost, u32* verbs) {
    out = in;
    *cost = 0;
    *verbs = 0;
    if (kind == M_WAIT || kind == M_UNFORBID) {
        InputLine l;
        l.dir = 0;
        l.fire = 0;
        tick(out, l);
        *cost = 1;
        return !out.player.lose;
    }
    if (kind == M_HOLD || kind == M_JUMP || kind == M_FHOLD) {
        if (kind == M_JUMP) {
            InputLine tap;
            tap.dir = 0;
            tap.fire = 1;
            tick(out, tap);                       // the tap-fire tick
            if (verb_commit(out, V_JUMP, 0) != OK) return false;
        }
        InputLine l;
        l.dir = dir;
        l.fire = (kind == M_FHOLD) ? 1 : 0;
        for (u32 i = 0; i < TICKS_PER_CELL; i++) {
            tick(out, l);
            if (out.player.win || out.player.lose) break;
        }
        *cost = (kind == M_JUMP) ? (TICKS_PER_CELL + 1) : TICKS_PER_CELL;
        return !out.player.lose || out.player.win;
    }
    if (kind == M_VERB) {
        InputLine l;
        l.dir = 0;
        l.fire = 1;
        for (u32 i = 0; i < PIE_HOLD_TICKS; i++) tick(out, l);
        u16 rc = verb_commit(out, (VerbId)arg, dir);   // dir carries the gate index
        if (rc != OK) return false;
        *cost = PIE_HOLD_TICKS;
        *verbs = 1;
        return !out.player.lose;
    }
    return false;
}

// Which macros are legal from this state?
u32 legal_macros(const World& w, u8* kinds, u8* dirs, u8* args) {
    u32 n = 0;
    static const u8 d4[4] = { DIR_N, DIR_E, DIR_S, DIR_W };
    kinds[n] = M_WAIT; dirs[n] = 0; args[n] = 0; n++;
    if (w.tasks.frozen) { kinds[n] = M_UNFORBID; dirs[n] = 0; args[n] = 0; n++; }
    for (u32 d = 0; d < 4; d++) {
        kinds[n] = w.tasks.frozen ? M_FHOLD : M_HOLD; dirs[n] = d4[d]; args[n] = 0; n++;
        // a jump is only useful over a block entity on the next cell
        i32 dx = 0, dy = 0;
        if (d4[d] & DIR_N) dy = -1;
        if (d4[d] & DIR_S) dy = 1;
        if (d4[d] & DIR_E) dx = 1;
        if (d4[d] & DIR_W) dx = -1;
        u32 nx = (u32)((i32)w.player.cell_x + dx);
        u32 ny = (u32)((i32)w.player.cell_y + dy);
        bool block = false;
        for (u32 e = 0; e < MAX_ENTITIES; e++) {
            if (w.ent[e].kind != E_BLOCK) continue;
            u32 ex = (u32)(w.ent[e].x >> 16);
            u32 ey = (u32)(w.ent[e].y >> 16);
            if (ex == nx && ey == ny) block = true;
        }
        if (block) { kinds[n] = M_JUMP; dirs[n] = d4[d]; args[n] = 0; n++; }
    }
    // gate verbs, only from next to the gate; dirs carries the gate index
    for (u32 g = 0; g < MAX_GATES; g++) {
        if (w.gate[g].pos == 0) continue;
        u32 gx = w.gate[g].pos & 0xFFFFu;
        u32 gy = (w.gate[g].pos >> 16) & 0xFFFFu;
        i32 dx = (i32)gx - (i32)w.player.cell_x;
        i32 dy = (i32)gy - (i32)w.player.cell_y;
        if (dx < -1 || dx > 1 || dy < -1 || dy > 1) continue;
        if (w.gate[g].kind == G_MUTEX && w.gate[g].holders == 0) {
            kinds[n] = M_VERB; dirs[n] = (u8)g; args[n] = V_MUTEX_CLAIM; n++;
        }
        if (w.gate[g].kind == G_SEMA && w.gate[g].count > 0) {
            kinds[n] = M_VERB; dirs[n] = (u8)g; args[n] = V_SEMA_PASS; n++;
        }
    }
    // requester verbs, only while standing on an unresolved requester
    for (u32 q = 0; q < MAX_REQUESTERS; q++) {
        if (w.req[q].id == 0) continue;
        if (w.req[q].x != w.player.cell_x || w.req[q].y != w.player.cell_y) continue;
        if (w.req[q].state & REQ_RESOLVED) continue;
        kinds[n] = M_VERB; dirs[n] = (u8)q; args[n] = V_REQUESTER_RETRY; n++;
        kinds[n] = M_VERB; dirs[n] = (u8)q; args[n] = V_REQUESTER_CANCEL; n++;
    }
    if (!w.tasks.frozen) { kinds[n] = M_VERB; dirs[n] = 0; args[n] = V_FORBID_HOLD; n++; }
    return n;
}

bool walk(Ctx& c, World& w, u32 cost, u32 verbs) {
    if (c.expansions >= c.budget) return false;
    if (cost > c.bound) return false;
    if (w.player.win) {
        if (!c.best.found || cost < c.best.ticks ||
            (cost == c.best.ticks && verbs < c.best.verbs)) {
            c.best.found = true;
            c.best.ticks = cost;
            c.best.verbs = verbs;
            c.path_len = c.cur_len;
            std::memcpy(c.path, c.cur, sizeof(c.cur[0]) * c.cur_len);
        }
        return false;
    }
    // A* bound: a state that cannot reach WIN within the bound, or that can
    // only finish strictly worse than the best found, has no winning subtree
    // worth walking. Pruned before the memo, so no unwinnable state takes a
    // memo slot; the order of the states that survive is unchanged.
    u32 h = goalfield_ticks(g_field, w.player.cell_x, w.player.cell_y);
    if (h == GF_NO_BOUND || cost + h > c.bound) return false;
    if (c.best.found && cost + h > c.best.ticks) return false;
    u64 key;
    state_key(w, &key);
    if (!memo_better(key, cost)) return false;
    c.expansions++;

    u8 kinds[24], dirs[24], args[24];
    u32 n = legal_macros(w, kinds, dirs, args);
    for (u32 i = 0; i < n; i++) {
        if (c.cur_len >= 4096) break;
        u32 mcost = 0, mverbs = 0;
        World& next = g_stack_worlds[c.cur_len];
        if (!apply_macro(w, next, kinds[i], dirs[i], args[i], &mcost, &mverbs)) continue;
        c.cur[c.cur_len].kind = kinds[i];
        c.cur[c.cur_len].dir = dirs[i];
        c.cur[c.cur_len].arg = args[i];
        c.cur_len++;
        walk(c, next, cost + mcost, verbs + mverbs);
        c.cur_len--;
        if (c.expansions >= c.budget) break;
    }
    return false;
}

// Replay the winning path into a 4 B/tick record log (dir, fire, verb, arg):
// each tick applies its line, then a nonzero verb commits at the boundary.
bool write_log(Ctx& c, const RoomBin& rb, const char* path, u64* final_hash) {
    World r;
    lv_world_from_room(r, rb);
    std::FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    for (u32 s = 0; s < c.path_len; s++) {
        u32 ticks = 0;
        u8 fire = 0;
        u8 verb = 0;
        if (c.path[s].kind == M_WAIT || c.path[s].kind == M_UNFORBID) ticks = 1;
        else if (c.path[s].kind == M_HOLD) ticks = TICKS_PER_CELL;
        else if (c.path[s].kind == M_FHOLD) { ticks = TICKS_PER_CELL; fire = 1; }
        else if (c.path[s].kind == M_JUMP) {
            u8 rec[4] = { 0, 1, V_JUMP, 0 };
            std::fwrite(rec, 1, 4, f);
            ticks = TICKS_PER_CELL;
        }
        else ticks = PIE_HOLD_TICKS, fire = 1, verb = c.path[s].arg;
        InputLine l;
        l.dir = (c.path[s].kind == M_HOLD || c.path[s].kind == M_JUMP ||
                 c.path[s].kind == M_FHOLD) ? c.path[s].dir : 0;
        l.fire = fire;
        for (u32 t = 0; t < ticks; t++) {
            u8 rec[4] = { l.dir, l.fire, 0, 0 };
            if (verb && t == ticks - 1) { rec[2] = verb; rec[3] = c.path[s].dir; }
            std::fwrite(rec, 1, 4, f);
        }
    }
    std::fclose(f);
    // replay through the same macros to report the final hash
    for (u32 s = 0; s < c.path_len; s++) {
        u32 mcost = 0, mverbs = 0;
        World next;
        apply_macro(r, next, c.path[s].kind, c.path[s].dir, c.path[s].arg,
                    &mcost, &mverbs);
        r = next;
    }
    HashState h;
    hash_state(r, &h);
    if (final_hash) *final_hash = h.fnv;
    return true;
}

bool search(const RoomSource& src, u32 budget, u32 bound, Ctx* c, SolveResult* out) {
    static RoomBin rb;
    room_compile(src, &rb, 0);
    std::memset(c, 0, sizeof *c);
    c->room = &rb;
    c->budget = budget;
    c->bound = bound > 0 ? bound : rb.par;
    std::memset(g_memo, 0, sizeof g_memo);
    World w;
    lv_world_from_room(w, rb);
    goalfield_build(w, rb.goal_x, rb.goal_y, &g_field);
    walk(*c, w, 0, 0);
    std::memset(out, 0, sizeof *out);
    out->found = c->best.found;
    out->exhausted = c->expansions >= c->budget;
    out->ticks = c->best.ticks;
    out->verbs = c->best.verbs;
    out->expansions = c->expansions;
    return true;
}

} // namespace

bool room_compile_file(const char* path, RoomBin* out, u16 room_id) {
    RoomSource src;
    if (!room_parse_file(path, &src)) return false;
    room_compile(src, out, room_id);
    return true;
}

bool solve_room_file(const char* path, u32 budget, u32 bound, SolveResult* out) {
    RoomSource src;
    if (!room_parse_file(path, &src)) return false;
    Ctx c;
    return search(src, budget, bound, &c, out);
}

bool solve_room_log(const char* path, u32 budget, u32 bound, SolveResult* out,
                    const char* log_out, u64* final_hash) {
    RoomSource src;
    if (!room_parse_file(path, &src)) return false;
    Ctx c;
    if (!search(src, budget, bound, &c, out)) return false;
    if (log_out && c.best.found && c.expansions < c.budget) {
        static RoomBin rb;
        room_compile(src, &rb, 0);
        return write_log(c, rb, log_out, final_hash);
    }
    return false;
}