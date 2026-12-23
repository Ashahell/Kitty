#pragma once
// roomview.h — M3w (D233/D234): the greybox room view. A pure module: it
// reads the World and fills a UiFrame (menu.h); no platform call, no Vulkan,
// no allocation, no write to the World. The engine hands the key mapping's
// output to session_poll, never to the World directly (D234).
#include "sim_types.h"
#include "menu.h"

// The room's layout on the 320x256 logical grid (menu.h): the cell size in
// whole pixels and the top-left origin of the room's floor rect.
struct RoomLayout {
    u32 cell, ox, oy;
};

// Fill *out from the room size. Refused (false, out untouched) on a zero
// size, a size above GRID_W x GRID_H, or a cell below 4 pixels.
//   cell = min(300 / w, 236 / h, 24)
//   ox   = (320 - w * cell) / 2,  oy = (256 - h * cell) / 2
bool room_layout(u32 w, u32 h, RoomLayout* out);

// An upper bound for every later tick of that room: floor, wall runs, goal,
// Kitty and 4 border rects; 1 for each gate, requester and entity; 2 for
// each pedestal; MAX_CLONES more with a forkjoin gate (the clones), and
// 2 * MAX_CLONES more when WF_LOCKS is set with a forkjoin gate (the wait
// lines — only a forkjoin room can hold clones, and only clones wait).
u32 room_quads_max(const World& w, u32 w_, u32 h_);

// Build one frame of the room into *out: every quad is a rect (nrect ==
// nquad), in the order floor, walls, goal, gates, pedestals, requesters,
// entities, clones, Kitty, wait lines, border — later ones on top. `recording`
// is the session's open-recording flag (the border's third colour). Returns
// false when the layout is refused or a quad did not fit; it never writes
// past UI_QUAD_MAX.
bool room_frame(const World& w, u32 w_, u32 h_, bool recording, UiFrame* out);

// M3w (D234): the room's key mapping. PEV_KEY events of the four arrows
// become PEV_DIR with N/E/S/W and the same press/release; PLK_FIRE becomes
// PEV_FIRE with a 1 or 0; everything else is dropped. `out` must be a zeroed
// EventSink; the engine hands it to session_poll.
void room_keys(const PlatEvent* ev, u32 count, EventSink* out);
