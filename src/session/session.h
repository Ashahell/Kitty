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
};

void session_init(Session& s);
void session_load_room(Session& s, const RoomBin& r);
// M3z (D247): start the room again, keeping live play and the keys that are down.
void session_restart(Session& s, const RoomBin& r);
bool session_poll(Session& s, PlatEvents* pe);
void session_tick(Session& s);
// D132: the smallest additive seam for a replay — one entry that hands
// session_tick an InputLine instead of reading the physical channel. The
// caller's line is loaded into the channel first, so in_next derives exactly
// the line a poll would have produced and every gesture (the fork hold's
// threshold, the commit's press edge) is derived identically.
void session_tick_line(Session& s, const InputLine& line);
bool session_fork_open(Session& s);   // the FORK gesture (D122)
bool session_join(Session& s);        // the JOIN gesture (D123)
// D280: back to the moment tick `target` ended, before the verbs that followed it. A JOIN after
// it is undone; clones that had joined stand where they stood and go on with their threads. An
// open recording is dropped. False when target is too old: the World is then the oldest one held.
bool session_rewind(Session& s, TickId target);
u32  session_hash(const Session& s);
bool session_recording(const Session& s);
u32  session_fork_len(const Session& s);