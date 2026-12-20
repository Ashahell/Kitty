#pragma once
#include "flowfield.h"
// marchers.h — M4d: the Marchers disk (FF #1122). Walking-crowd job
// assignment. Reuses the clone/task sim directly; teaches scheduling.
// One field per job site (delta F2 row): derived integer BFS state rebuilt
// after every World restore, stepping cell to cell in entity-ID order.

#include "disk.h"

// Marchers state: a grid of agents, each assigned to a job site.
// The field is a cached flowfield per job site, rebuilt after each restore.
struct MarchersState {
    // Job sites (max 4 per room, per delta F2)
    static constexpr u32 MAX_SITES = 4;
    static constexpr u32 MAX_AGENTS = 16;
    
    struct Site {
        u32 x, y;           // job site cell
        u32 agent_count;    // agents assigned
    } sites[MAX_SITES];
    u32 site_count;
    
    struct Agent {
        u32 x, y;           // current cell
        u32 site_idx;       // assigned site (0..site_count-1)
        u32 state;          // 0=idle, 1=walking, 2=working
        u32 timer;
    } agents[MAX_AGENTS];
    u32 agent_count;
    
    // Cached flowfields (one per site)
    FfCache field_cache;
    u16 queue[GRID_W * GRID_H];
    u16 rw, rh;
    
    u32 tick;
};

void marchers_init(MarchersState& m, u32 room_w, u32 room_h);
void marchers_tick(MarchersState& m);
void marchers_render(const MarchersState& m, RendCtx& r);

