// kitty-solve — the puzzle solver CLI (§4.13, H3): reports the minimum ticks
// and verb-commits for a room and checks them against its PAR line. Status:
// PASS (solvable within par, no verb-shortcut), FAIL (unsolvable, over par, or
// solvable with fewer verbs than PAR declares), INCONCLUSIVE (budget spent).
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "solve.h"

int main(int argc, char** argv) {
    const char* path = 0;
    const char* log_out = 0;
    u32 budget = 500000;
    u32 bound = 0;
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--budget") == 0 && i + 1 < argc) {
            budget = (u32)std::strtoul(argv[++i], 0, 10);
        } else if (std::strcmp(argv[i], "--bound") == 0 && i + 1 < argc) {
            bound = (u32)std::strtoul(argv[++i], 0, 10);
        } else if (std::strcmp(argv[i], "--log") == 0 && i + 1 < argc) {
            log_out = argv[++i];
        } else if (!path) {
            path = argv[i];
        } else {
            std::fprintf(stderr, "usage: kitty-solve room.txt [--budget N] [--bound T] [--log out.bin]\n");
            return 2;
        }
    }
    if (!path) {
        std::fprintf(stderr, "usage: kitty-solve room.txt [--budget N] [--bound T] [--log out.bin]\n");
        return 2;
    }
    SolveResult r;
    std::memset(&r, 0, sizeof r);
    u64 final_hash = 0;
    bool logged = false;
    if (log_out) logged = solve_room_log(path, budget, bound, &r, log_out, &final_hash);
    else solve_room_file(path, budget, bound, &r);

    // the room's own PAR, for the report
    RoomBin rb;
    bool compiled = room_compile_file(path, &rb, 0);
    if (!compiled) return 1;

    const char* status = "FAIL";
    int rc = 1;
    if (r.exhausted) {
        status = "INCONCLUSIVE";     // the minimum is not proven; never guess
        rc = 3;
    } else if (r.found) {
        bool under_par = r.ticks <= rb.par;
        bool no_cheese = r.verbs >= rb.par_verbs;
        if (under_par && no_cheese) { status = "PASS"; rc = 0; }
        else status = "FAIL";
    }
    std::printf("solve room=%s min_ticks=%u min_verbs=%u min_forks=%u par_ticks=%u par_verbs=%u "
                "expansions=%llu status=%s\n",
                path, r.ticks, r.verbs, r.forks, rb.par, rb.par_verbs,
                (unsigned long long)r.expansions, status);
    if (logged && final_hash) {
        std::printf("solve-log ticks=%u win=1 hash=%016llx\n", r.ticks,
                    (unsigned long long)final_hash);
    }
    return rc;
}