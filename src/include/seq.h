#pragma once
// seq.h — M3e D140–D142: the in-engine cutscene player's simulation side (GDD
// v3 §4.2: in-engine cutscenes are "scripted sequences on the replay/input-log
// path", deterministic, skippable, subtitled from the locale catalogs). A
// .kseq text file names a room, Kitty's input log, a length in ticks and a
// timed cue track; the player (src/seq/seq.cpp) drives the World through the
// same tick the replay uses and fires the cues.
//
// The sequence definition and its state live outside World (the log rides
// beside the definition), so World stays 10296 B and hash_state is unchanged.
// seq_hash is the sequence's own FNV-1a, kept separate from the sim's.
//
// v0 is simulation only: no rendering, no audio, no locale catalog loading
// (subtitle ids are ids; the catalog lookup is a later round). Integer only,
// fixed arrays, no allocation, no globals with constructors, no libm.
#include <cstddef>
#include "sim_types.h"

// Grammar and capacity caps (D140).
constexpr u32 SEQ_MAX_TICKS = 3000;    // 60 s at the 50 Hz tick
constexpr u32 SEQ_MAX_CUES  = 64;
constexpr u32 SEQ_MAX_NAME  = 24;      // the room parser's id bound

// The cue kinds (D140). SUB shows a subtitle id, CLEAR hides it, CAM moves the
// camera focus to a cell, LOOK sets the look level (0 = unchanged).
enum SeqCueKind : u8 { SEQ_CUE_SUB = 0, SEQ_CUE_CLEAR = 1, SEQ_CUE_CAM = 2, SEQ_CUE_LOOK = 3 };

// One timed cue, in file order. `a` is the subtitle id (SUB), the camera cell
// x (CAM) or the look level (LOOK); `b` is the camera cell y (CAM), unused by
// the other kinds.
struct SeqCue { u32 tick; SeqCueKind kind; u32 a, b; };

// The parsed sequence definition (tools/seq_parse fills it). room is the path
// of an ordinary room file, so a caller can compile the RoomBin it names with
// room_compile_file; log holds the input log's 2 B/tick pairs (the kitty-hash
// default format) — ticks past log_count get the idle line {0,0}. Cue ticks
// are 1..len and never decrease (the parser refuses otherwise, and seq_start
// refuses a definition that breaks any of these limits).
struct SeqDef {
    char name[SEQ_MAX_NAME];
    char room[256];
    u32 len;                       // 1..SEQ_MAX_TICKS
    u32 log_count;                 // 0..len
    InputLine log[SEQ_MAX_TICKS];
    u32 cue_count;                 // 0..SEQ_MAX_CUES
    SeqCue cue[SEQ_MAX_CUES];
};

// The live sequence (D141): the player's own state, outside World. `cue` is
// the index of the next unfired cue, `sub` the current subtitle id (0 = none),
// `look` the current look level (0 = unchanged), `done` 1 once tick == len.
struct SeqState {
    u32 tick;
    u32 cue;
    u32 sub;
    u32 cam_x, cam_y;
    u32 look;
    u32 done;
};

// What one seq_tick fired (D141): the fired cues' indices in definition
// order, a fixed array with a count, so a renderer can react to each one. May
// be 0 — seq_skip discards the frames.
struct SeqFrame {
    u32 count;
    u32 idx[SEQ_MAX_CUES];
};

// Lay the room into the World (lv_world_from_room) and start the sequence at
// tick 0 with no cue fired, no subtitle, the camera on the room's spawn cell
// and the look level unchanged (0). Refused (false; the state is zeroed with
// done = 1, so seq_tick and seq_skip do nothing; the World is untouched) when
// the definition breaks a parser limit: len 0 or above SEQ_MAX_TICKS, a log
// longer than len, more than SEQ_MAX_CUES cues, a cue tick of 0, above len or
// going down, an unknown kind, SUB 0, or a LOOK outside 1..4. A SeqDef need
// not come from the parser.
bool seq_start(SeqState&, const SeqDef&, World&, const RoomBin&);

// One tick: apply the log's line for `tick` (the idle line {0,0} past its
// end) through the sim's own tick, advance, then fire — in file order — every
// cue whose tick equals the current tick, recording each fired cue's index
// in the frame when one is given. done is set when tick == len. Does nothing
// once done.
void seq_tick(SeqState&, const SeqDef&, World&, SeqFrame*);

// Run seq_tick until done, discarding the frames: skipping is the same code
// path, never a shortcut.
void seq_skip(SeqState&, const SeqDef&, World&);

// FNV-1a 64 over values (never raw struct bytes), in this order: tick, cue,
// sub, cam_x, cam_y, look, done. Separate from hash_state; nothing in World
// changes.
u64 seq_hash(const SeqState&);