#pragma once
// flowfield.h — M3a D105: one shared integer direction field per goal.
// Derived state only: a field is a pure function of World (grid + gate state)
// and its goal cells, so it lives outside World and never reaches hash_state.
#include "sim_types.h"

constexpr u16 FF_UNREACHED = 0xFFFFu;
constexpr u32 FF_MAX_FIELDS = 4;
constexpr u32 FF_MAX_GOALS  = 16;

struct FlowField {
    u16 w, h;
    u16 dist[GRID_W * GRID_H];
    u8  dir[GRID_W * GRID_H];
};

// D106 exports (the round's WRITE list does not include sim_types.h, so the
// two declarations the flowfield needs live here next to the module).
u32  gate_at(const World&, u32 x, u32 y);    // gate index, MAX_GATES if none
u32  gate_clones(const World&, u32 gi);      // live clones standing on it (D281)
bool gate_open(const World&, u32 gi);        // semaphore/mutex/forkjoin state

// Build a multi-source field from n goals packed x | y<<16. Refused (out and
// queue untouched) on n == 0, n > 16, a goal outside w*h, or w/h of 0 or > 128.
bool ff_build(const World&, u16 w, u16 h, const u32* goals, u32 n,
              FlowField* out, u16* queue);

// DIR_* bit toward the goal; 0 at a goal, unreachable, or outside the room.
u32 ff_dir(const FlowField&, u32 x, u32 y);
// Distance in cells; FF_UNREACHED outside the room or when walled off.
u16 ff_dist(const FlowField&, u32 x, u32 y);

// D107: the derived cache. goals/n are the build inputs, f the current fields.
struct FfCache {
    u32 count;
    u32 goals[FF_MAX_FIELDS][FF_MAX_GOALS];
    u32 n[FF_MAX_FIELDS];
    FlowField f[FF_MAX_FIELDS];
};

// Returns the assigned slot index, or FF_MAX_FIELDS when the cache is full or the
// field itself would be refused (a refused add never consumes a slot).
u32  ff_cache_add(FfCache&, const World&, u16 w, u16 h,
                  const u32* goals, u32 n, u16* queue);
// Rebuild every cached field from the given World. Call at room load, after a
// gate/grid change, and after every World restore. True when every field built.
bool ff_cache_rebuild(FfCache&, const World&, u16 w, u16 h, u16* queue);
