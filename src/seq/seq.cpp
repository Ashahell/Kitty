// seq.cpp — M3e D141/D142: the cutscene player and its hash. Integer only,
// fixed arrays, no allocation, no globals with constructors, no libm.
//
// The player rides the replay path: every tick applies the input log's line
// through the sim's own tick(lv_replay's step), then the cue track fires. A
// skip is the same loop run to the end — never a shortcut — so a skipped
// cutscene lands in exactly the state a full play reaches.
#include <cstring>
#include "seq.h"

static bool def_valid(const SeqDef& d) {
    if (d.len == 0 || d.len > SEQ_MAX_TICKS) return false;
    if (d.log_count > d.len || d.cue_count > SEQ_MAX_CUES) return false;
    u32 prev = 1;
    for (u32 i = 0; i < d.cue_count; i++) {
        const SeqCue& c = d.cue[i];
        if (c.tick < prev || c.tick > d.len) return false;   // 1..len, never down
        prev = c.tick;
        if (c.kind == SEQ_CUE_SUB) { if (c.a == 0 || c.a > 65535u) return false; }
        else if (c.kind == SEQ_CUE_LOOK) { if (c.a < 1 || c.a > 4) return false; }
        else if (c.kind != SEQ_CUE_CLEAR && c.kind != SEQ_CUE_CAM) return false;
    }
    return true;
}

bool seq_start(SeqState& s, const SeqDef& d, World& w, const RoomBin& rb) {
    std::memset(&s, 0, sizeof s);
    if (!def_valid(d)) { s.done = 1; return false; }
    lv_world_from_room(w, rb);
    s.cam_x = rb.spawn_x;
    s.cam_y = rb.spawn_y;
    return true;
}

void seq_tick(SeqState& s, const SeqDef& d, World& w, SeqFrame* f) {
    if (s.done) return;
    InputLine line = (s.tick < d.log_count) ? d.log[s.tick] : InputLine{0, 0};
    tick(w, line);
    s.tick += 1;
    if (f) f->count = 0;
    // Cue ticks never decrease (the parser refuses otherwise), so the next
    // unfired cue is the only one that can match the current tick.
    while (s.cue < d.cue_count && d.cue[s.cue].tick == s.tick) {
        const SeqCue& c = d.cue[s.cue];
        if (c.kind == SEQ_CUE_SUB) s.sub = c.a;
        else if (c.kind == SEQ_CUE_CLEAR) s.sub = 0;
        else if (c.kind == SEQ_CUE_CAM) { s.cam_x = c.a; s.cam_y = c.b; }
        else s.look = c.a;                          // SEQ_CUE_LOOK
        if (f && f->count < SEQ_MAX_CUES) f->idx[f->count++] = s.cue;
        s.cue++;
    }
    if (s.tick == d.len) s.done = 1;
}

void seq_skip(SeqState& s, const SeqDef& d, World& w) {
    while (!s.done) seq_tick(s, d, w, 0);
}

u64 seq_hash(const SeqState& s) {
    HashState hs;
    hs.fnv = FNV_OFFSET;
    fnv1a_bytes(&hs, &s.tick, sizeof s.tick);
    fnv1a_bytes(&hs, &s.cue, sizeof s.cue);
    fnv1a_bytes(&hs, &s.sub, sizeof s.sub);
    fnv1a_bytes(&hs, &s.cam_x, sizeof s.cam_x);
    fnv1a_bytes(&hs, &s.cam_y, sizeof s.cam_y);
    fnv1a_bytes(&hs, &s.look, sizeof s.look);
    fnv1a_bytes(&hs, &s.done, sizeof s.done);
    return hs.fnv;
}