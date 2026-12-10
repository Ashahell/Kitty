#pragma once
// tools/goalfield.h — the goal-distance field (splat/flowfield delta F4).
// One integer BFS from the room's WIN cell over the walls the sim itself
// sees (sim_wall_at, 4 neighbours, fixed N,E,S,W order, u16 distances).
// Host tools only: kitty-cc uses it as the PAR lower bound, kitty-solve as
// its search heuristic. Gates, entities and cancel-seals are ignored, and
// seals only add walls, so dist * TICKS_PER_CELL never overestimates.
#include "sim_types.h"

constexpr u16 GF_UNREACHED = 0xFFFFu;
constexpr u32 GF_NO_BOUND = 0xFFFFFFFFu;

struct GoalField {
    u16 dist[GRID_W * GRID_H];    // cells from the goal; GF_UNREACHED if walled off
};

// Build the field for World w's static grid with the goal at (gx, gy).
void goalfield_build(const World& w, u32 gx, u32 gy, GoalField* out);

// The heuristic: a lower bound on the ticks from cell (x, y) to the goal,
// GF_NO_BOUND when the goal cannot be reached from there.
u32 goalfield_ticks(const GoalField& f, u32 x, u32 y);

typedef u32 (*GoalHeuristic)(const GoalField& f, u32 x, u32 y);

// The PAR lower bound of a compiled room: goalfield_ticks at SPAWN, built
// from the room's own World (lv_world_from_room). GF_NO_BOUND = unreachable.
u32 goalfield_room_bound(const RoomBin& rb, GoalField* scratch);

// Admissibility check along a recorded solution (4 B/tick records, the
// kitty-hash --verbs format): with n records, h(player cell) must be at most
// n - t after every tick t that leaves no move part-way, and at most n at the
// start. Returns 0 when h never overestimates on this path, otherwise the
// first failing tick + 1.
u32 goalfield_check_log(const RoomBin& rb, const GoalField& f, GoalHeuristic h,
                        const u8* log, u32 n_records);
