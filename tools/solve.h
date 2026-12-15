#pragma once
// tools/solve.h — the puzzle solver core (H3/C22), linkable by the tests as
// well as the kitty-solve CLI. It links the same sim/ objects as the shipped
// app, so a found solution is a replayable input sequence.
#include <cstddef>
#include "sim_types.h"

struct SolveResult {
    bool found;
    bool exhausted;      // the budget ran out: the minimum is not proven
    u32 ticks;
    u32 verbs;
    u32 forks;           // D131: FORK gestures in the solution (0 without one)
    u64 expansions;
};

// Parse + search a room text file. bound caps the ticks explored (0 = the
// room's PAR budget).
bool solve_room_file(const char* path, u32 budget, u32 bound, SolveResult* out);

// Search and write the winning input sequence as a 4 B/tick record log
// (dir, fire, verb, arg) — the replayable proof for kitty-hash (H2/H3).
bool solve_room_log(const char* path, u32 budget, u32 bound, SolveResult* out,
                    const char* log_out, u64* final_hash);

// Compile a room text file to a binary room (false on any schema failure).
bool room_compile_file(const char* path, RoomBin* out, u16 room_id);