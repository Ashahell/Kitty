// kitty-hash — replay->hash checker (§4.13, C27/H2): the tool links the same
// sim/snapshot/level objects as the shipped app, so the proof that a log
// reproduces a stored hash is the same binary code path on Linux and AROS.
// The known-bad input is a log with one flipped bit (must FAIL).
//
// D132 (`--session`): the fork-aware replay. The GDD's FORK pauses the World
// while the recording is open, and the JOIN spawns and feeds the recorded
// thread — neither is expressible by ticking the log's lines, so a forked
// timeline cannot round-trip through the plain paths. `--session` loads the
// room into a Session and drives session_tick with each log line instead:
// the pause is the session's own loop and the join is the session's own
// spawn/feed, so the replay and the solver (which searches through the same
// session code) cannot disagree. On a fork-free room the session path is
// exactly tick+verb_commit, so the two replays agree there too.
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "sim_types.h"
#include "session.h"

int main(int argc, char** argv) {
    const char* room_path = 0;
    const char* log_path = 0;
    const char* case_name = 0;
    u64 want = 0;
    bool have_want = false;
    bool verbs = false;
    bool session_mode = false;
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--check") == 0 && i + 1 < argc) {
            want = std::strtoull(argv[++i], 0, 16);
            have_want = true;
        } else if (std::strcmp(argv[i], "--name") == 0 && i + 1 < argc) {
            case_name = argv[++i];
        } else if (std::strcmp(argv[i], "--verbs") == 0) {
            verbs = true;
        } else if (std::strcmp(argv[i], "--session") == 0) {
            session_mode = true;
        } else if (!room_path) {
            room_path = argv[i];
        } else if (!log_path) {
            log_path = argv[i];
        } else {
            std::fprintf(stderr, "usage: kitty-hash room.bin logfile [--verbs] [--session] [--name CASE] [--check HASH]\n");
            return 2;
        }
    }
    if (!room_path || !log_path) {
        std::fprintf(stderr, "usage: kitty-hash room.bin logfile [--verbs] [--session] [--name CASE] [--check HASH]\n");
        return 2;
    }
    RoomBin rb;
    std::FILE* rf = std::fopen(room_path, "rb");
    if (!rf) { std::fprintf(stderr, "kitty-hash: cannot read %s\n", room_path); return 2; }
    size_t rn = std::fread(&rb, 1, sizeof rb, rf);
    std::fclose(rf);
    Levels lv;
    lv_load_room(lv, &rb, rn);
    if (!lv.loaded || !lv.crc_ok) {
        std::fprintf(stderr, "kitty-hash: room fails its load check (magic/version/bytes/crc)\n");
        return 2;
    }

    // --- D132: the session-driven replay (the fork-aware path) --------------
    // Taken before the 2 B/tick pair read: the solver's solution log is the
    // 4 B/tick record form (dir, fire, verb, arg), one record per
    // session_tick, the paused recording's lines included. Each record's
    // InputLine is handed to session_tick_line; a nonzero verb is committed at
    // the tick boundary, exactly as the record's own replay rule says.
    if (session_mode) {
        static Session sess;                  // about 300 KB: not on an AROS stack
        session_init(sess);
        session_load_room(sess, rb);
        std::FILE* vf = std::fopen(log_path, "rb");
        if (!vf) { std::fprintf(stderr, "kitty-hash: cannot read %s\n", log_path); return 2; }
        u32 verb_count = 0;
        for (;;) {
            u8 rec[4];
            size_t got = std::fread(rec, 1, 4, vf);
            if (got == 0) break;
            if (got != 4) {
                std::fprintf(stderr, "kitty-hash: record log is not 4 B/tick\n");
                std::fclose(vf);
                return 2;
            }
            if ((rec[0] & 0xF0u) || (rec[1] & 0xFEu)) {
                std::fprintf(stderr, "kitty-hash: reserved bit set at tick %u\n",
                             sess.world.head.tick);
                std::fclose(vf);
                return 2;
            }
            InputLine l;
            l.dir = rec[0];
            l.fire = rec[1];
            session_tick_line(sess, l);
            if (rec[2]) {
                verb_commit(sess.world, (VerbId)rec[2], rec[3]);
                verb_count++;
            }
            if (sess.world.player.win || sess.world.player.lose) break;
        }
        std::fclose(vf);
        HashState h;
        hash_state(sess.world, &h);
        std::printf("hash=%016llx ticks=%u win=%u lose=%u verbs=%u room=%s\n",
                    (unsigned long long)h.fnv, sess.world.head.tick,
                    sess.world.player.win, sess.world.player.lose, verb_count,
                    room_path);
        if (case_name) {
            std::printf("HASH replay.%s %016llx\n", case_name, (unsigned long long)h.fnv);
        }
        if (have_want && h.fnv != want) {
            std::printf("kitty-hash: MISMATCH want=%016llx got=%016llx\n",
                        (unsigned long long)want, (unsigned long long)h.fnv);
            return 1;
        }
        if (have_want) std::printf("kitty-hash: MATCH\n");
        return 0;
    }

    static InputLine lines[1 << 16];
    std::FILE* lf = std::fopen(log_path, "rb");
    if (!lf) { std::fprintf(stderr, "kitty-hash: cannot read %s\n", log_path); return 2; }
    u32 n = 0;
    u32 verb_count = 0;
    for (;;) {
        u8 pair[2];
        size_t got = std::fread(pair, 1, 2, lf);
        if (got == 0) break;
        if (got != 2 || n >= (1 << 16)) {
            std::fprintf(stderr, "kitty-hash: log is not 2 B/tick pairs\n");
            std::fclose(lf);
            return 2;
        }
        // reserved bits must be zero on load (§5.1): a non-zero bit is E_SCHEMA
        // D331: the 4 B/tick records are checked below; here a verb's arg over 1 is not a fire line
        if (!verbs && ((pair[0] & 0xF0u) || (pair[1] & 0xFEu))) {
            std::fprintf(stderr, "kitty-hash: reserved bit set at tick %u\n", n);
            std::fclose(lf);
            return 2;
        }
        lines[n].dir = pair[0];
        lines[n].fire = pair[1];
        n++;
    }
    std::fclose(lf);

    if (verbs) {
        // 4 B/tick records (dir, fire, verb, arg): each tick applies its line,
        // then a nonzero verb commits at the boundary (the solver's log form).
        std::FILE* vf = std::fopen(log_path, "rb");
        if (!vf) { std::fprintf(stderr, "kitty-hash: cannot read %s\n", log_path); return 2; }
        lv_world_from_room(lv.world, rb);
        for (;;) {
            u8 rec[4];
            size_t got = std::fread(rec, 1, 4, vf);
            if (got == 0) break;
            if (got != 4) {
                std::fprintf(stderr, "kitty-hash: record log is not 4 B/tick\n");
                std::fclose(vf);
                return 2;
            }
            if ((rec[0] & 0xF0u) || (rec[1] & 0xFEu)) {
                std::fprintf(stderr, "kitty-hash: reserved bit set at tick %u\n", lv.world.head.tick);
                std::fclose(vf);
                return 2;
            }
            InputLine l;
            l.dir = rec[0];
            l.fire = rec[1];
            tick(lv.world, l);
            if (rec[2]) {
                verb_commit(lv.world, (VerbId)rec[2], rec[3]);
                verb_count++;
            }
            n = lv.world.head.tick;
            if (lv.world.player.win || lv.world.player.lose) break;
        }
        std::fclose(vf);
        HashState h;
        hash_state(lv.world, &h);
        lv.final_hash = h.fnv;
        lv.ticks = lv.world.head.tick;
        std::printf("hash=%016llx ticks=%u win=%u lose=%u verbs=%u room=%s\n",
                    (unsigned long long)lv.final_hash, lv.ticks,
                    lv.world.player.win, lv.world.player.lose, verb_count, room_path);
        if (case_name) {
            std::printf("HASH replay.%s %016llx\n", case_name, (unsigned long long)lv.final_hash);
        }
        if (have_want && lv.final_hash != want) {
            std::printf("kitty-hash: MISMATCH want=%016llx got=%016llx\n",
                        (unsigned long long)want, (unsigned long long)lv.final_hash);
            return 1;
        }
        if (have_want) std::printf("kitty-hash: MATCH\n");
        return 0;
    }

    InputLog log;
    log.lines = lines;
    log.count = n;
    lv_replay(lv, 0, &log);
    std::printf("hash=%016llx ticks=%u win=%u lose=%u room=%s\n",
                (unsigned long long)lv.final_hash, lv.ticks,
                lv.world.player.win, lv.world.player.lose, room_path);
    if (case_name) {
        std::printf("HASH replay.%s %016llx\n", case_name, (unsigned long long)lv.final_hash);
    }
    if (have_want) {
        if (lv.final_hash != want) {
            std::printf("kitty-hash: MISMATCH want=%016llx got=%016llx\n",
                        (unsigned long long)want, (unsigned long long)lv.final_hash);
            return 1;
        }
        std::printf("kitty-hash: MATCH\n");
    }
    return 0;
}