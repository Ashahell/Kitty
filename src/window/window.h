#pragma once
// window.h — M4d: the pie menu (Window) and its verbs (FORK/JOIN).
// The pie is the player's modal overlay: fire held PIE_HOLD_TICKS opens it,
// its choices are keyboard arrows, and fire press commits.
// M4d: FORK (Ch2) and JOIN (Ch3) are the two verbs exposed here.
// The pie also drives the rewind (E/0) for abandoned recordings.

#include "sim_types.h"
#include "menu.h"    // reuses UiFrame/UiQuad for the pie layout

enum PieVerb : u8 {
    PIE_NONE   = 0,
    PIE_FORK   = 1,   // Ch2: fork a clone from the current moment
    PIE_JOIN   = 2,   // Ch3: commit a recording, spawn the clone
    PIE_REWIND = 3,   // abandon a recording (the pie's E)
    PIE_MAX    = 4
};

struct Pie {
    u8 open;          // 1 = pie is visible
    u8 sel;           // selected index 0..PIE_MAX-1
    u8 pad[2];
};


// Initialize the pie (closed, first choice).
void pie_init(Pie* p);

// Feed one PLK_* key (from platform.h). Returns true if a verb was
// committed (stores the verb in *verb when verb is non-null).
// A closed pie ignores all keys except the hold threshold, which
// the caller checks before calling pie_key.
bool pie_key(Pie& p, u8 plk, PieVerb* verb);

// Build the pie's visual frame (logical 320x256 grid, same as Menu).
// The caller renders it only when p.open is set.
void pie_frame(const Pie& p, UiFrame* out);

