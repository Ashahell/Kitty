// marchers.cpp — M4d: Marchers disk (FF #1122). Walking-crowd job assignment.
// Reuses clone/task sim; one flowfield per job site.

#include "marchers.h"
#include "render_internal.h"
#include "menu.h"
#include <cstring>

constexpr u32 WORK_TICKS = 50;   // ticks spent working at site


void marchers_init(MarchersState& m, u32 room_w, u32 room_h) {
    std::memset(&m, 0, sizeof m);
    m.rw = room_w;
    m.rh = room_h;
    m.tick = 0;
    // Example: 3 job sites
    m.site_count = 3;
    m.sites[0] = { 4, 4, 0 };
    m.sites[1] = { 12, 4, 0 };
    m.sites[2] = { 8, 8, 0 };
    
    // 12 agents
    m.agent_count = 12;
    for (u32 i = 0; i < m.agent_count; i++) {
        m.agents[i] = { (u32)(i % 4) * 4 + 2, (u32)(i / 4) * 4 + 2, i % 3, 0, 0 };
    }
}

void marchers_tick(MarchersState& m) {
    m.tick++;
    
    // Each agent walks to their site
    for (u32 i = 0; i < m.agent_count; i++) {
        auto& a = m.agents[i];
        if (a.site_idx >= m.site_count) continue;
        MarchersState::Site& site = m.sites[a.site_idx];
        
        u32 cx = a.x, cy = a.y;
        if (cx == site.x && cy == site.y) {
            // At site - work
            if (a.state == 0) a.state = 1;  // start working
            if (a.state == 1) {
                a.timer++;
                if (a.timer >= 50) {
                    a.timer = 0;
                    a.state = 0;  // done, go idle
                    site.agent_count++;
                }
            }
        } else {
            // Walk to site (simple step towards target)
            a.state = 1;
            if (cx < site.x) cx++;
            else if (cx > site.x) cx--;
            if (cy < site.y) cy++;
            else if (cy > site.y) cy--;
            a.x = cx;
            a.y = cy;
        }
    }
}

void marchers_render(const MarchersState& m, RendCtx& r) {
    UiFrame uf = {};
    
    // Draw job sites as squares
    for (u32 i = 0; i < m.site_count; i++) {
        const auto& s = m.sites[i];
        if (uf.nquad >= UI_QUAD_MAX) continue;
        UiQuad& q = uf.quads[uf.nquad++];
        q.x0 = (float)s.x * 16;
        q.y0 = (float)s.y * 16;
        q.x1 = q.x0 + 16;
        q.y1 = q.y0 + 16;
        q.u0 = 0; q.v0 = 0; q.u1 = 0; q.v1 = 0;
        q.pal = 4; q.pad[0] = q.pad[1] = q.pad[2] = 0;
        uf.nrect++;
    }
    
    // Draw agents as small dots
    for (u32 i = 0; i < m.agent_count; i++) {
        const auto& a = m.agents[i];
        u8 pal = (a.state == 1) ? 7 : 13;  // working = highlight, else text
        if (uf.nquad >= UI_QUAD_MAX) continue;
        UiQuad& q = uf.quads[uf.nquad++];
        q.x0 = (float)a.x * 16;
        q.y0 = (float)a.y * 16;
        q.x1 = q.x0 + 8;
        q.y1 = q.y0 + 8;
        q.u0 = 0; q.v0 = 0; q.u1 = 0; q.v1 = 0;
        q.pal = pal; q.pad[0] = q.pad[1] = q.pad[2] = 0;
        uf.nrect++;
    }
    
    r_append_ui(r, uf);
}

