// t-fuzz.cpp — M3y's suite (D241–D243): random play checks the rules of every
// room. The defects of the last days passed every hand-written test and were
// found by accident; this test plays at random on purpose. Pure: no Vulkan,
// no platform object, no time, no address — the only source of chance is the
// per-play generator state (D241), so a play can be repeated alone with
// --room NAME --play K (K is the 0-based play index).
//
// A defect this test finds in src/ is reported, never fixed here (M3y).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "session.h"
#include "roomview.h"
#include "room_parse.h"

// --- options (D241) ----------------------------------------------------------
static u64 g_seed = 0;                 // --seed S (default 0)
static u32 g_plays = 300;              // --plays N (default 300)
static const char* g_room = nullptr;   // --room NAME: only that room
static u32 g_live = 0;                 // --live: the player's gestures commit verbs
static long g_play = -1;               // --play K: only that play (0-based)

// --- suite counters (D243) ----------------------------------------------------
static u64 g_checks = 0;
static u64 g_fails = 0;
static bool g_load_fail = false;       // a room or its committed log failed

// The rooms of tests/rooms/, in table order. keys_win: the room can be won
// from keys alone. The M3w fact: r03, r06, r09, r10, r11 and r12 cannot —
// their committed logs carry verbs no gesture commits (JUMP, FORBID_HOLD,
// MUTEX_CLAIM, REQUESTER_RETRY), and the test commits no verb (D241).
struct RoomEntry { const char* name; bool keys_win; };
static const RoomEntry k_rooms[] = {
    { "r01_corridor",    true  },
    { "r02_detour",      true  },
    { "r03_block",       false },
    { "r04_patrol",      true  },
    { "r05_two_patrols", true  },
    { "r06_forbid",      false },
    { "r07_sema",        true  },
    { "r08_sema_series", true  },
    { "r09_mutex",       false },
    { "r10_requester",   false },
    { "r11_forbid_long", false },
    { "r12_mixed",       false },
    { "r21_fork_intro",  true  },
    { "r22_fork_puzzle", true  },
    { "r23_fork_timing", true  },
    { "r24_lock",        true  },
    { "r25_two_locks",   true  },
    { "r26_clone_lock",  true  },
    { "r31_join_intro",  true  },
    { "r32_join_wait",   true  },
    { "r33_join_merge",  true  },
    { "r34_join_two",    true  },
    { "r43_forkjoin",    true  },
    { "r51_sema_intro",  true  },
    { "r52_sema_return", true  },
    { "r53_sema_two",    true  },
    { "r54_sema_lock",   true  },
    { "r55_finale",      true  },
    { "r08_zigzag",      true  },
    { "r10_two_doors",   false },   // D331: needs its doors answered
    { "r07_one_pass",    false },   // D328: likewise
    { "r02_gaps",        false },   // D323: its shortest log freezes the guards; t-level wins it by walking
};

// --- the generator (D241) ----------------------------------------------------
// One generator state per play: splitmix64 folds the seed, the room's index
// and the play's index into it; xorshift64star (sim_types.h) then draws from
// it. The same (seed, room, play) always replays the same play.
static u64 play_state(u64 seed, u32 room, u32 play) {
    u64 st = seed;
    u64 v = splitmix64(&st);
    v ^= (u64)(room + 1u) * 0x9E3779B97F4A7C15ull;
    v ^= (u64)(play + 1u) * 0xC2B2AE3D27D4EB4Full;
    return splitmix64(&v);
}

struct Rng { u64 st; };
static u32 rnd(Rng& r, u32 n) { return (u32)(xorshift64star(&r.st) % n); }

// D241 even play: 600 lines made from pieces — a direction held for 1 to 4
// cells of 8 ticks, now and then one tick short; nothing for 1 to 12 ticks;
// a tap of 1 to 3 ticks and its release; a hold of 25 to 30 ticks.
// Directions are most of them, about 7 in 10. Returns the line count (600).
static u32 gen_pieces(Rng& r, InputLine* out) {
    static const u8 k_dirs[4] = { (u8)DIR_N, (u8)DIR_E, (u8)DIR_S, (u8)DIR_W };
    u32 n = 0;
    while (n < 600) {
        u32 v = rnd(r, 10);
        u32 ticks;
        u8 dir = 0, fire = 0;
        if (v < 7) {                        // a direction held 1..4 cells
            ticks = (1 + rnd(r, 4)) * 8;
            if (rnd(r, 8) == 0) ticks--;    // now and then one tick short
            dir = k_dirs[rnd(r, 4)];
        } else if (v < 8) {                 // nothing for 1..12 ticks
            ticks = 1 + rnd(r, 12);
        } else if (v < 9) {                 // a tap of 1..3 ticks ...
            ticks = 1 + rnd(r, 3);
            fire = (u8)FIRE_BIT;
        } else {                            // ... a hold of 25..30 ticks
            ticks = 25 + rnd(r, 6);
            fire = (u8)FIRE_BIT;
        }
        for (u32 i = 0; i < ticks && n < 600; i++, n++) {
            out[n].dir = dir;
            out[n].fire = fire;
        }
        if (v == 8 && n < 600) {            // the tap's release: one line
            out[n].dir = 0;
            out[n].fire = 0;
            n++;
        }
    }
    return n;
}

// D241 odd play (a room keys can win): the committed log with 1 to 4 changes,
// each one a run of 1 to 9 lines removed or one line repeated 1 to 9 times
// (the repeat inserts 1 to 9 more copies of the line right after it).
// Returns the line count.
static u32 gen_log_changed(Rng& r, const InputLine* log, u32 log_n,
                           InputLine* out) {
    u32 n = log_n;
    std::memcpy(out, log, log_n * sizeof(InputLine));
    u32 changes = 1 + rnd(r, 4);
    for (u32 c = 0; c < changes && n > 0; c++) {
        u32 pos = rnd(r, n);
        if (rnd(r, 2) == 0) {               // remove a run of 1..9 lines
            u32 run = 1 + rnd(r, 9);
            if (run > n - pos) run = n - pos;
            std::memmove(out + pos, out + pos + run,
                         (n - pos - run) * sizeof(InputLine));
            n -= run;
        } else {                            // repeat one line 1..9 times
            u32 times = 1 + rnd(r, 9);
            InputLine line = out[pos];
            std::memmove(out + pos + 1 + times, out + pos + 1,
                         (n - pos - 1) * sizeof(InputLine));
            for (u32 i = 0; i < times; i++) out[pos + 1 + i] = line;
            n += times;
        }
    }
    return n;
}

// --- the checks (D242) --------------------------------------------------------
// D242: the first failure of each check in a room prints
// "FAIL <check> room=<name> seed=<S> play=<K> line=<i> <what was seen>";
// later ones are only counted. line is the 1-based line index; for the two
// end-of-play checks (same, rewind) it is the play's last line.
enum { CK_WALL, CK_HOLDER, CK_BOUND, CK_SAME, CK_REWIND };
static const char* const k_ck_names[] = {
    "wall", "holder", "bound", "same", "rewind"
};

struct RoomState {
    u32 wins, losses, joins, rewinds, refused, joined;
    u32 best_lines;          // fewest lines to a win in the room, 0 = none
    u32 best_play;           // the play index of the best win
    bool printed[5];         // one print slot per check (D242)
};

static void fail(RoomState& rs, int ck, const char* room, u32 play, u32 line,
                 const char* seen) {
    g_fails++;
    if (rs.printed[ck]) return;
    rs.printed[ck] = true;
    std::printf("FAIL %s room=%s seed=%llu play=%u line=%u %s\n",
                k_ck_names[ck], room, (unsigned long long)g_seed, play, line,
                seen);
}

// D242.1 wall: Kitty and every active clone stand in the room, on no wall.
static void check_wall(const Session& s, const RoomBin& rb, RoomState& rs,
                       const char* room, u32 play, u32 line) {
    g_checks++;
    const World& w = s.world;
    char seen[96];
    u32 x = w.player.cell_x, y = w.player.cell_y;
    if (x >= rb.w || y >= rb.h || sim_wall_at(w, x, y)) {
        std::snprintf(seen, sizeof seen, "kitty=(%u,%u) %s", x, y,
                      (x >= rb.w || y >= rb.h) ? "out of room" : "in a wall");
        fail(rs, CK_WALL, room, play, line, seen);
        return;
    }
    for (u32 c = 0; c < MAX_CLONES; c++) {
        if (!w.clone[c].active) continue;
        u32 cx = w.clone[c].cur_x, cy = w.clone[c].cur_y;
        if (cx >= rb.w || cy >= rb.h || sim_wall_at(w, cx, cy)) {
            std::snprintf(seen, sizeof seen, "clone %u=(%u,%u) %s", c, cx, cy,
                          (cx >= rb.w || cy >= rb.h) ? "out of room"
                                                     : "in a wall");
            fail(rs, CK_WALL, room, play, line, seen);
            return;
        }
    }
}

// D242.2 holder: a pedestal (pad[2 + g], K_PEDESTAL) is free, Kitty's, or
// belongs to a clone slot that has been spawned (length != 0); a mutex gate
// that has a pedestal is open exactly while the pedestal is held. lock_step
// changes the two in a fixed order inside a tick — the pedestal state in its
// steps 1-3, the linked door's holders mirroring it in step 4 — so after a
// whole tick the two agree; this check runs after every line.
static void check_holder(const Session& s, const RoomBin& rb, RoomState& rs, const char* room,
                         u32 play, u32 line) {
    g_checks++;
    const World& w = s.world;
    char seen[96];
    for (u32 g = 0; g < MAX_GATES; g++) {
        // D293: a counting semaphore never loses or gains a place: those free and those taken
        // are the room's n.
        if (sema_counts(w, g) && sema_places(w, g) != rb.gate[g].n) {
            std::snprintf(seen, sizeof seen, "semaphore g=%u free=%u holders=%x n=%u", g,
                          w.gate[g].count, w.pad[2 + g].state, (u32)rb.gate[g].n);
            fail(rs, CK_HOLDER, room, play, line, seen);
            return;
        }
        if (w.gate[g].kind != G_MUTEX) continue;
        const PadRec& p = w.pad[2 + g];
        if (p.kind != K_PEDESTAL) continue;
        u32 st = p.state;                    // 0 free, 1 Kitty, 2 + c clone c
        bool ok = (st == 0 || st == 1);
        if (!ok && st >= 2) {
            u32 c = st - 2;
            ok = (c < MAX_CLONES && w.clone[c].length != 0);
        }
        if (!ok) {
            std::snprintf(seen, sizeof seen, "pedestal g=%u state=%u "
                          "holder never spawned", g, st);
            fail(rs, CK_HOLDER, room, play, line, seen);
            return;
        }
        if ((w.gate[g].holders != 0) != (st != 0)) {
            std::snprintf(seen, sizeof seen, "gate g=%u holders=%u "
                          "pedestal state=%u", g, w.gate[g].holders, st);
            fail(rs, CK_HOLDER, room, play, line, seen);
            return;
        }
    }
}

// D242.3 bound: room_frame succeeds with at most room_quads_max quads; the
// bound is taken before the first line (the room's layout is fixed).
static void check_bound(const Session& s, const RoomBin& rb, u32 bound,
                        RoomState& rs, const char* room, u32 play, u32 line) {
    g_checks++;
    UiFrame uf;
    char seen[96];
    if (!room_frame(s.world, rb.w, rb.h, session_recording(s), &uf)) {
        std::snprintf(seen, sizeof seen, "room_frame refused");
        fail(rs, CK_BOUND, room, play, line, seen);
        return;
    }
    if (uf.nquad > bound) {
        std::snprintf(seen, sizeof seen, "nquad=%u bound=%u", uf.nquad, bound);
        fail(rs, CK_BOUND, room, play, line, seen);
    }
}

// --- one play (D241/D242) ----------------------------------------------------
// Two sessions are fed the same lines: the first with every per-line check
// (D242.1-3), the second for the end-of-play checks (D242.4 same, and the
// rewind reference: the hash at the target tick, recorded on the way — one
// full-World hash per play, not per line, the World's hash being too dear
// every tick).
static void play_one(u32 ri, const RoomEntry& re, u32 play, const RoomBin& rb,
                     const InputLine* log, u32 log_n, RoomState& rs) {
    Rng rng;
    rng.st = play_state(g_seed, ri, play);
    static InputLine lines[640];            // even: 600; odd: log + 4x9
    u32 nlines;
    bool odd = (play & 1u) && re.keys_win;
    if (odd) nlines = gen_log_changed(rng, log, log_n, lines);
    else     nlines = gen_pieces(rng, lines);

    static Session s1[1];                   // Session is 234 KB: static
    session_init(*s1);
    session_load_room(*s1, rb);
    s1->play = g_live;
    u32 bound = room_quads_max(s1->world, rb.w, rb.h);   // before the first line
    u32 fed = 0;
    for (u32 i = 0; i < nlines; i++) {
        session_tick_line(*s1, lines[i]);   // D241: no verb is committed
        fed = i + 1;
        check_wall(*s1, rb, rs, re.name, play, fed);
        check_holder(*s1, rb, rs, re.name, play, fed);
        check_bound(*s1, rb, bound, rs, re.name, play, fed);
        if (s1->world.player.win || s1->world.player.lose) break;
    }
    u32 ticks = s1->world.head.tick;
    rs.joins += s1->joins;
    if (s1->world.player.win) {
        rs.wins++;
        if (rs.best_lines == 0 || fed < rs.best_lines) {
            rs.best_lines = fed;
            rs.best_play = play;
        }
    } else if (s1->world.player.lose) {
        rs.losses++;
    }

    // D242.5 rewind target: a random earlier tick, at most 400 back. Since D280 also
    // when clones have joined.
    u32 target = 0;
    if (ticks > 0) {
        u32 span = ticks < 400 ? ticks : 400;
        target = ticks - (1 + rnd(rng, span));
    }

    // A rewind goes to the moment a tick ended, before any verb that followed it, so the
    // reference is the last tick up to the target that no verb followed.
    static Session s2[1];
    struct { Input in; u32 prev_fire, prev_dir, fire_spent, req_open, req_sel; } ref = {};
    session_init(*s2);
    session_load_room(*s2, rb);
    s2->play = g_live;
    u32 hash_target = session_hash(*s2), at_tick = 0, at_line = 0, seen_tick = 0;
    for (u32 i = 0; i < nlines; i++) {
        session_tick_line(*s2, lines[i]);
        u32 t = s2->world.head.tick;
        bool verb = s2->ev_len && s2->ev[(s2->ev_head - 1) % SESS_EVENTS].tick == t;
        if (t != seen_tick && t <= target && !verb) {
            hash_target = session_hash(*s2);
            at_tick = t;
            at_line = i + 1;
            ref = { s2->in, s2->prev_fire, s2->prev_dir, s2->fire_spent, s2->req_open, s2->req_sel };
        }
        seen_tick = t;
        if (s2->world.player.win || s2->world.player.lose) break;
    }

    g_checks++;                             // D242.4 same
    u32 h1 = session_hash(*s1), h2 = session_hash(*s2);
    if (h1 != h2) {
        char seen[96];
        std::snprintf(seen, sizeof seen, "first=%#x second=%#x", h1, h2);
        fail(rs, CK_SAME, re.name, play, fed, seen);
    }

    // D242.5 rewind: the World is the one of that tick, and the same keys from there on
    // lead to the same end (the clones' threads are the right ones too).
    if (!session_rewind(*s1, at_tick)) {
        rs.refused++;                       // older than the first keyframe: counted, not failed
        return;
    }
    char seen[96];
    g_checks++;
    u32 hr = session_hash(*s1);
    if (hr != hash_target) {
        std::snprintf(seen, sizeof seen, "target=%u want=%#x got=%#x", at_tick, hash_target, hr);
        fail(rs, CK_REWIND, re.name, play, fed, seen);
        return;
    }
    s1->in = ref.in;                       // the player's keys as they were then
    s1->prev_fire = ref.prev_fire;
    s1->prev_dir = ref.prev_dir;
    s1->fire_spent = ref.fire_spent;
    s1->req_open = ref.req_open;
    s1->req_sel = ref.req_sel;
    for (u32 i = at_line; i < nlines; i++) {
        session_tick_line(*s1, lines[i]);
        if (s1->world.player.win || s1->world.player.lose) break;
    }
    g_checks++;
    hr = session_hash(*s1);
    if (hr != h2) {
        std::snprintf(seen, sizeof seen, "again from=%u want=%#x got=%#x", at_tick, h2, hr);
        fail(rs, CK_REWIND, re.name, play, fed, seen);
        return;
    }
    rs.rewinds++;
    if (s2->joins) rs.joined++;
}

// --- one room (D241/D243) ----------------------------------------------------
static void run_room(u32 ri, const RoomEntry& re) {
    char path[128];
    std::snprintf(path, sizeof path, "tests/rooms/%s.room", re.name);
    RoomSource src;
    if (!room_parse_file(path, &src)) {
        std::printf("FAIL t-fuzz room=%s cannot parse its room\n", re.name);
        g_load_fail = true;
        return;
    }
    RoomBin rb;
    room_compile(src, &rb, 0);
    // The committed log (tests/replays/<room>.krpl, 4 bytes a tick: dir,
    // fire, verb, arg). The test feeds only dir and fire through
    // session_tick_line and commits no verb (D241); verbs 5 and 6 are FORK
    // and JOIN, which the session makes from the fire line itself.
    static InputLine log[512];
    u32 log_n = 0;
    std::snprintf(path, sizeof path, "tests/replays/%s.krpl", re.name);
    std::FILE* f = std::fopen(path, "rb");
    if (!f) {
        std::printf("FAIL t-fuzz room=%s cannot open its log\n", re.name);
        g_load_fail = true;
        return;
    }
    u8 rec[4];
    while (log_n < 512 && std::fread(rec, 1, 4, f) == 4) {
        log[log_n].dir = rec[0];
        log[log_n].fire = rec[1];
        log_n++;
    }
    std::fclose(f);

    RoomState rs = {};
    u32 played = 0;
    // --play K plays K alone, also when K lies beyond --plays.
    u32 first = g_play >= 0 ? (u32)g_play : 0;
    u32 end = g_play >= 0 ? first + 1 : g_plays;
    for (u32 k = first; k < end; k++) {
        play_one(ri, re, k, rb, log, log_n, rs);
        played++;
    }

    // D243: one line per room.
    char best[16];
    if (rs.best_lines != 0) std::snprintf(best, sizeof best, "%u", rs.best_lines);
    else std::snprintf(best, sizeof best, "-");
    std::printf("fuzz room=%s plays=%u wins=%u losses=%u joins=%u rewinds=%u "
                "refused=%u after_join=%u best=%s\n",
                re.name, played, rs.wins, rs.losses, rs.joins, rs.rewinds,
                rs.refused, rs.joined, best);
    // D243: a win in fewer lines than the committed log — news, not a
    // failure; once per room, for the best one.
    if (rs.best_lines != 0 && rs.best_lines < log_n) {
        std::printf("shorter room=%s lines=%u log=%u seed=%llu play=%u\n",
                    re.name, rs.best_lines, log_n,
                    (unsigned long long)g_seed, rs.best_play);
    }
}

int main(int argc, char** argv) {
    // D241 options: --plays N, --seed S, --room NAME, --play K.
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--live") == 0) g_live = 1;
        else if (std::strcmp(argv[i], "--plays") == 0 && i + 1 < argc) {
            g_plays = (u32)std::strtoul(argv[++i], nullptr, 10);
        } else if (std::strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            g_seed = (u64)std::strtoull(argv[++i], nullptr, 10);
        } else if (std::strcmp(argv[i], "--room") == 0 && i + 1 < argc) {
            g_room = argv[++i];
        } else if (std::strcmp(argv[i], "--play") == 0 && i + 1 < argc) {
            g_play = std::strtol(argv[++i], nullptr, 10);
        } else {
            std::printf("t-fuzz: unknown option %s\n", argv[i]);
            return 1;
        }
    }

    bool found = false;
    u32 nrooms = sizeof k_rooms / sizeof k_rooms[0];
    for (u32 ri = 0; ri < nrooms; ri++) {
        if (g_room != nullptr && std::strcmp(g_room, k_rooms[ri].name) != 0)
            continue;
        found = true;
        run_room(ri, k_rooms[ri]);
    }
    if (!found) {
        std::printf("t-fuzz: no such room: %s\n", g_room);
        return 1;
    }

    // D243: the end. No HASH lines.
    std::printf("t-fuzz checks=%llu fails=%llu\n",
                (unsigned long long)g_checks, (unsigned long long)g_fails);
    if (g_fails != 0 || g_load_fail || g_checks == 0) {   // no play is no pass
        std::printf("FAIL t-fuzz\n");
        return 1;
    }
    std::printf("PASS t-fuzz\n");
    return 0;
}
