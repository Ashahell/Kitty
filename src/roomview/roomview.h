#pragma once
// roomview.h — M3w (D233/D234): the greybox room view. A pure module: it
// reads the World and fills a UiFrame (menu.h); no platform call, no Vulkan,
// no allocation, no write to the World. The engine hands the key mapping's
// output to session_poll, never to the World directly (D234).
#include "sim_types.h"
#include "menu.h"
#include "glide.h"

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
// each pedestal; one more for each requester whose seal is not 0 (M3x D239:
// a cancelled requester seals its cell, and one walled cell adds at most
// one wall run); MAX_CLONES more with a forkjoin gate (the clones), and
// 2 * MAX_CLONES more when WF_LOCKS is set with a forkjoin gate (the wait
// lines — only a forkjoin room can hold clones, and only clones wait).
u32 room_quads_max(const World& w, u32 w_, u32 h_);

// Build one frame of the room into *out: every quad is a rect (nrect ==
// nquad), in the order floor, walls, goal, gates, pedestals, requesters,
// entities, clones, Kitty, wait lines, border — later ones on top. `recording`
// is the session's open-recording flag (the border's third colour). Returns
// false when the layout is refused or a quad did not fit; it never writes
// past UI_QUAD_MAX.
// With `gl` Kitty and the clones stand where they glide, else on their cells.
bool room_frame(const World& w, u32 w_, u32 h_, bool recording, UiFrame* out,
                const RoomGlide* gl = 0);


// M3w (D234): the room's key mapping. PEV_KEY events of the four arrows
// become PEV_DIR with N/E/S/W and the same press/release; PLK_FIRE becomes
// PEV_FIRE with a 1 or 0; everything else is dropped. `out` must be a zeroed
// EventSink; the engine hands it to session_poll.
void room_keys(const PlatEvent* ev, u32 count, EventSink* out);

// M3x (D237): the preview. While a recording is open the engine draws a
// second World: a copy of the room at the fork moment in which the clone
// acts out the lines recorded so far, Kitty standing still. When the
// recording ends, the drawing goes back to the real World. The Session and
// its World are never written: g.w is the preview's own copy.
struct RoomGhost {
    World w;                  // the preview's World (a copy of the room)
    u32 slot, len, id;        // the recording's clone slot, lines played, recording id
    bool on;                  // the preview is drawn while true
};

// Update the preview for one frame. `forks` is the Session's store.fork,
// `slot` and `len` the open recording's clone slot and line count, `id` the
// recording id (Session::forks, up by one with each recording opened),
// `recording` the Session's open-recording flag. Not recording, or
// slot >= MAX_CLONES: off. Off, a changed id or slot, or len < g.len: start
// afresh — copy w, spawn the clone at Kitty's cell in Q16.16 — then one
// tick per line from g.len to len: every active clone with cursor < length
// is fed its line at cursor from forks[i], the World ticks with an idle
// line, and the preview's lose is cleared (Kitty stands still in the
// preview; her death there means nothing).
void ghost_update(RoomGhost& g, const World& w, ForkRec* forks,
                  u32 slot, u32 len, u32 id, bool recording);

// M3x (D238): R starts the room again. True when the events hold a press
// of the retry key (PLK_RETRY) while *down is false; *down is kept up to
// date, so a held key — repeated presses with no release between them —
// counts once. room_keys keeps dropping the key.
bool room_retry(const PlatEvent* ev, u32 count, bool* down);

// M4e (D250): room_retry's rule for any key: true when the events hold a
// fresh press of `plk` while *down is false; *down is kept up to date, so
// a held key counts once and a release makes the next press count again.
bool room_press(const PlatEvent* ev, u32 count, u8 plk, bool* down);
