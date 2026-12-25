#pragma once
// hub.h — M3d D135–D137: the hub (GDD v3 §7, delta F1 "one field per hub
// place, all residents read it") and its simulation. A .hub file names the
// room (an ordinary room file: the hub's grid), 1..5 places and 1..16
// residents, each walking a route of places with dwell times over the room's
// cached flowfields (M3a D105/D107 — one field per place, slot == place index).
//
// Hub state lives outside World (and the fields outside the hub state), so
// World stays 10296 B and hash_state is unchanged. hub_hash is the hub's own
// FNV-1a, kept separate from the sim's.
//
// Residents do not block each other in v0: two may share a cell, and no
// resident waits for another. One field per place, one shared rule.
#include <cstddef>
#include "sim_types.h"
#include "flowfield.h"

// Grammar and capacity caps (D135). Places are capped by the field cache
// itself (FF_MAX_FIELDS); dwell is bounded so timer stays a small u32.
constexpr u32 HUB_MAX_PLACES   = FF_MAX_FIELDS;   // 5
constexpr u32 HUB_MAX_RESIDENTS = 16;
constexpr u32 HUB_MAX_STOPS    = 8;
constexpr u32 HUB_MAX_DWELL    = 65535u;
constexpr u32 HUB_MAP_W = 32, HUB_MAP_H = 24;     // D317: the largest map
constexpr u32 HUB_NAME_LEN     = 24;              // the room parser's id bound

// One route stop: a place index into HubDef.place[] plus the dwell there.
struct HubStop { u32 place, dwell; };

struct HubPlace { char name[HUB_NAME_LEN]; u32 x, y; };
struct HubResidentDef {
    char name[HUB_NAME_LEN];
    u32 id;                        // FNV-1a 32 of the name (the room id rule)
    u32 x, y;                      // start cell
    u32 stops;                     // 1..HUB_MAX_STOPS
    HubStop stop[HUB_MAX_STOPS];
};

// The parsed hub definition (tools/hub_parse fills it). room is the path the
// room was compiled from, so a caller can rebuild the World it describes.
struct HubDef {
    char name[HUB_NAME_LEN];
    char room[256];
    u32 place_count;               // 1..HUB_MAX_PLACES
    u32 res_count;                 // 1..HUB_MAX_RESIDENTS
    HubPlace place[HUB_MAX_PLACES];
    HubResidentDef res[HUB_MAX_RESIDENTS];
    // D317: what the village looks like, a letter a cell (village.hub explains them). The parser
    // checks it against the room's grid. map_w 0: a hub without a map, and without Frederick.
    u32 map_w, map_h;
    u32 fred_x, fred_y;            // D313: his cell, closed to walkers; 0,0 when he is not there
    char map[HUB_MAP_H][HUB_MAP_W];
};

// Resident mode (D136).
enum HubMode : u8 { HUB_WALK = 0, HUB_DWELL = 1, HUB_STUCK = 2 };

// The live resident: route stops are carried here, so a HubState copy is a
// self-contained timeline (the copy-and-run determinism check needs no def).
struct HubResident {
    u32 id;
    u32 x, y;                      // cell
    u32 stop;                      // route index
    u32 timer;                     // cell timer (WALK) or dwell countdown
    u32 stops;
    HubStop route[HUB_MAX_STOPS];
    u8  mode;
};

// The derived fields (delta §3.2): one cached field per place, the shared BFS
// queue, and the room size they were built with. A pure function of the World
// grid and the places, so it is never copied with the state and never hashed:
// rebuild it at hub load, after a grid change, and after any state restore.
struct HubFields {
    FfCache cache;                 // slot == place index, place order
    u16 queue[GRID_W * GRID_H];    // the shared BFS scratch (delta §3.3)
    u16 rw, rh;                    // room dimensions the fields were built with
};

// Hub v0 state: the tick and the residents in ascending id order (hub_tick's
// order, and hub_hash's). Small and self-contained: a copy is a timeline.
struct HubState {
    u32 tick;
    u32 res_count;
    HubResident res[HUB_MAX_RESIDENTS];
};

// D317: one can walk on this letter of the map.
inline bool hub_open(char c) { return c == '.' || c == ':' || c == '='; }

// Build a UI frame for the hub (places as squares, residents as dots).
// Reuses UiFrame/UiQuad from menu.h. Called by the renderer when in_hub.
struct UiFrame;
void hub_frame(const HubState* h, const HubDef* hd, UiFrame* out);

// M4i D265: Kitty in the hub. She walks from cell to cell like a resident, but by the
// player's direction keys, and passes through residents. Outside HubState, so hub_hash
// is unchanged. dir is the last step's index (N, E, S, W).
struct HubKitty { u32 x, y, timer, dir; };

// D313: she stands still beside Frederick.
bool hub_at_fred(const HubKitty& k, const HubDef& hd);

// Kitty on a place's cell, standing still.
void hub_kitty_init(HubKitty& k, const HubDef& hd, u32 place);

// One tick: a step under way goes on (TICKS_PER_CELL ticks); when none is, the first
// set bit of dirs in N, E, S, W order starts one, unless a wall or the edge is there.
void hub_kitty_tick(HubKitty& k, const World& w, u32 rw, u32 rh, u8 dirs);

// The place whose cell Kitty stands still on, or -1.
int hub_kitty_place(const HubKitty& k, const HubDef& hd);

// M4i D266: what the hub shows of the game: place i is chapter i + 1.
struct HubGame {
    HubKitty kitty;
    u32 count;                                   // chapters, 1..HUB_MAX_PLACES
    struct { u8 open, won, rooms; } ch[HUB_MAX_PLACES];
};

// hub_frame, with closed places dark, and Kitty (rects only).
void hub_game_frame(const HubState& h, const HubDef& hd, const HubGame& g, UiFrame* out);

// Build one cached field per place (place order, goal = the place's cell).
// False when the definition is out of range or a field add is refused; the
// cache is then left empty.
bool hub_fields_build(HubFields&, const HubDef&, const World&, u16 rw, u16 rh);

// hub_fields_build, then put every resident at its start cell in HUB_WALK
// toward stop 0, timer = 0, sorted by ascending id. False when the definition
// is invalid (a count, stop, place index, dwell or start cell out of range:
// the parser refuses all of these, but a HubDef can come from elsewhere) or a
// field is refused.
bool hub_init(HubState&, HubFields&, const HubDef&, const World&, u16 rw, u16 rh);

// One tick: residents in ascending id order, each per D136. Integer only.
void hub_tick(HubState&, const HubFields&);

// Rebuild every cached field from the (possibly changed) World and return
// every HUB_STUCK resident to HUB_WALK with timer = 0. False when a field is
// refused (ff_cache_rebuild empties it; those residents step into HUB_STUCK
// again on their next tick).
bool hub_rebuild(HubState&, HubFields&, const World&);

// FNV-1a 64 over values (never raw struct bytes), in this order: tick, the
// resident count, then per resident in id order id, x, y, stop, timer, mode.
// Separate from hash_state; nothing in World changes.
u64 hub_hash(const HubState&);
