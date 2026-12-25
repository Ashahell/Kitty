// session.h — M4a (D121): the player-facing session.
//
// The session owns the SnapStore arena and the recording bookkeeping — the
// promise the M1 additions made in sim_types.h ("the session owns the ForkRec
// (snapshot/); clone slots are attached and fed by it"). It is a pure router:
// no heap after init, no globals, no platform calls, no floats, no libm, no
// time reads, no RNG (D125). The World never moves; src/sim/ and
// src/snapshot/ are untouched, and S-hash proves it.
#pragma once
#include "sim_types.h"

enum { SESSION_NO_SLOT = 0xFFFFFFFFu };

// D280: what changed the World outside tick(), so a rewind can do it again: every verb the
// session committed, with the tick it followed. A JOIN also keeps its thread, because a later
// recording can take the same slot. Sized for the ring's reach (475 ticks): a press takes two
// ticks and a fork 25, so at most 238 verbs or 19 joins, plus one older thread per slot.
constexpr u32 SESS_EVENTS = 512;
constexpr u32 SESS_JOINS  = 40;
struct SessEvent { u32 tick; u8 verb, arg; u16 pad; u32 join; };     // join: SessJoin.seq
struct SessJoin  { u32 seq, slot, start, len; i32 x, y; ForkRec rec; };

// D285: the player's keys, live play only. A press shorter than a tick, or than a step, still
// moves one cell; D327: when all arrows are up she stops at the nearest cell, nothing waits; a replay's log holds the lines that came out, so it needs none of this.
struct SessKeys {
    u32 held, fire;                   // the keys that are down
    u32 served;                       // the held directions that have started a step
    u32 fire_tap;                     // fire was pressed since the last tick
    u32 step, first;                  // the step under way; it is its press's first
    u32 tap;                          // a press let go before its step could start
    u32 face;                         // the direction she last went or tried to go (D307)
    u32 last;                         // the direction pressed last (D326)
    u32 passed;                       // held when a step went another way: no tap when let go (D326)
    u32 dialog;                       // the requester dialog was open at the last tick
};

struct Session {
    SnapStore store;                  // fixed arenas (§5.3 BUDGET, unchanged)
    SnapRing  ring;
    World     world;

    Input     in;                     // the player's physical channel (input/)
    bool      has_world;

    u32       fork_slot;              // the open recording's slot, else NO_SLOT
    u32       rec_len;                // lines appended to the open recording
    u32       forks;                  // recordings opened this room (diagnostics)
    u32       joins;                  // commits this room (diagnostics)
    u32       fed[MAX_CLONES];        // 1 = this clone slot replays store.fork[slot]
    u32       prev_fire;              // the fire edge the commit gesture reads
    // M3v (D227): the lock-room recording bookkeeping. All three are cleared
    // by session_load_room; the first two also by session_fork_open.
    u32       rec_armed;              // fire was up since the recording opened
    u32       rec_hold;               // the record's trailing run of fire lines
    u32       fire_spent;             // the hold that ended a recording is still down
    // M3z (D244..D246): live play. Off after session_init: a replay's log carries its verbs.
    u32       play;                   // 1 = the gestures below commit verbs
    u32       prev_dir;               // the last line's directions (the dialog's edges)
    u32       req_open;               // 1 + the requester whose dialog shows, 0 = none
    u32       req_sel;                // 0 = Retry, 1 = Cancel
    u32       retry;                  // the player chose Retry: the engine starts the room again
    // D280: the journal of the rewind. ev_head counts every event, ev_len those still held.
    u32       ev_head, ev_len, join_n;
    SessEvent ev[SESS_EVENTS];
    SessJoin  join[SESS_JOINS];
    SessKeys  keys;                   // D285
};

void session_init(Session& s);
void session_load_room(Session& s, const RoomBin& r);
// M3z (D247): start the room again, keeping live play and the keys that are down.
void session_restart(Session& s, const RoomBin& r);
void session_put(Session& s, const RoomBin& r, const World& w);
bool session_poll(Session& s, PlatEvents* pe);
// D285: before each live tick, the directions and fire of its line, from the keys. `phase` is
// how far the moving actor is into its cell: 0 = between steps, else 1..TICKS_PER_CELL-1.
void session_keys(Session& s, u32 phase, bool room = true, u32 ways = 0);   // room: not the hub; ways: session_ways
u32 session_boss_left(const World& w);            // D335: walls that must still hit the boss, 0 without one
u32 session_boss_doors(const World& w);           // D337: doors that still have a wall to drop
bool session_shut_in(const World& w);             // D329: used-up green gates cut her off from the exit
u32 session_ways(const World& w, u32 x, u32 y);   // D326: the directions without a wall
// The menu or the splash shows: the keys are up, a step under way is finished afterwards.
void session_quiet(Session& s);
void session_tick(Session& s);
// D132: the smallest additive seam for a replay — one entry that hands
// session_tick an InputLine instead of reading the physical channel. The
// caller's line is loaded into the channel first, so in_next derives exactly
// the line a poll would have produced and every gesture (the fork hold's
// threshold, the commit's press edge) is derived identically.
void session_tick_line(Session& s, const InputLine& line);
bool session_fork_open(Session& s);   // the FORK gesture (D122)
bool session_join(Session& s);        // the JOIN gesture (D123)
bool session_on_keys(const World& w);    // Kitty stands on a keyboard node (D300)
bool session_can_fork(const World& w);   // the hold opens a recording where Kitty stands (D294)
// D280: back to the moment tick `target` ended, before the verbs that followed it. A JOIN after
// it is undone; clones that had joined stand where they stood and go on with their threads. An
// open recording is dropped. False when target is too old: the World is then the oldest one held.
bool session_rewind(Session& s, TickId target);
u32  session_hash(const Session& s);
bool session_recording(const Session& s);
u32  session_fork_len(const Session& s);