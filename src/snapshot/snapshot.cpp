#include <cstring>
#include "platform.h"
#include "sim_types.h"

// snapshot/ — one system, six features (§4.4): a ring of full keyframes plus
// the per-tick input log. Rollback replays from the nearest keyframe at or
// before the target tick (GGPO-style synctest, not delta rewind). All state is
// fixed arenas owned by the session's SnapStore; nothing here allocates.

void snap_ring_init(SnapRing& r, SnapStore& s) {
    std::memset(&r, 0, sizeof r);
    r.slot = s.kf;
    r.log = s.log;
    r.log_cap = SIM_LOG_TICKS;
    r.fork_base = &s.fork_base;
    r.fork = s.fork;
    r.rec = s.rec;
    r.fork_start = s.fork_start;
    r.fork_len = s.fork_len;
    r.fork_live = s.fork_live;
    r.period = KEYFRAME_PERIOD;
    r.next_kf_tick = KEYFRAME_PERIOD;
}

// Sparse annotation log (§3.1); circular, oldest annotations roll off.
void ring_push(SnapRing& r, const TickRecord& tr) {
    if (!r.rec) return;
    r.rec[r.rec_head % SIM_RECORDS] = tr;
    r.rec_head++;
    if (r.rec_count < SIM_RECORDS) r.rec_count++;
}

// Dense per-tick log (§4.4): a ring indexed by tick. The line for tick t
// lives at log[t % log_cap]; the window is [log_start, log_start + log_len).
// Once full, each incoming line overwrites the oldest and log_start advances
// (older restores clamp, §4.4 E).
void snap_log_input(SnapRing& r, const InputLine& in) {
    if (!r.log || r.log_cap == 0) return;
    r.log[(r.log_start + r.log_len) % r.log_cap] = in;
    if (r.log_len < r.log_cap) r.log_len++;
    else r.log_start++;
}

void keyframe(SnapRing& r, const World& w) {
    if (!r.slot) return;
    u32 idx = r.keyframes % RING_KEYFRAMES;
    r.slot[idx] = w;
    r.tick_of[idx] = w.head.tick;
    r.keyframes++;
    r.next_kf_tick = w.head.tick + r.period;
}

// Newest keyframe at or before target; -1 when none qualifies.
static i32 kf_before(const SnapRing& r, TickId target) {
    i32 best = -1;
    TickId best_tick = 0;
    u32 n = r.keyframes < RING_KEYFRAMES ? r.keyframes : RING_KEYFRAMES;
    for (u32 i = 0; i < n; i++) {
        if (r.tick_of[i] <= target && (best < 0 || r.tick_of[i] >= best_tick)) {
            best = (i32)i;
            best_tick = r.tick_of[i];
        }
    }
    return best;
}

// Rewind truncates the timeline at the target: keyframes and log lines past
// it belong to the abandoned future, and a later rewind must never replay
// them. Stale slots are always the newest writes, so the write cursor steps
// back over them; their tick is also poisoned in case the cursor had wrapped.
static const TickId KF_STALE = 0xFFFFFFFFu;

void snap_truncate(SnapRing& r, TickId target) {
    u32 n = r.keyframes < RING_KEYFRAMES ? r.keyframes : RING_KEYFRAMES;
    u32 stale = 0;
    for (u32 i = 0; i < n; i++) {
        if (r.tick_of[i] != KF_STALE && r.tick_of[i] > target) { r.tick_of[i] = KF_STALE; stale++; }
    }
    r.keyframes -= stale;
    if (target < r.log_start) r.log_len = 0;
    else if (target - r.log_start < r.log_len) r.log_len = target - r.log_start;
    if (r.period) r.next_kf_tick = (target / r.period + 1) * r.period;
    // Rewind closes any recording opened after the target tick (the M1 rule
    // for the rev-2 critique's fork/rewind state-ownership gap).
    snap_discard_recordings_after(r, target);
}

// The keyframe a rewind to target starts from, in w and *from. False when the input
// lines in between are gone (w untouched), or when target is older than the ring: w is
// then the oldest keyframe, and *from its tick, past target.
bool snap_restore_base(SnapRing& r, TickId target, World& w, TickId* from_out) {
    *from_out = target;
    if (!r.slot || r.keyframes == 0) return false;
    i32 kf = kf_before(r, target);
    if (kf < 0) {
        // §4.4 E: ring underflow is clamped to the oldest keyframe by design.
        u32 n = r.keyframes < RING_KEYFRAMES ? r.keyframes : RING_KEYFRAMES;
        u32 oldest = 0;
        TickId oldest_tick = r.tick_of[0];
        for (u32 i = 1; i < n; i++) {
            if (r.tick_of[i] < oldest_tick) { oldest = i; oldest_tick = r.tick_of[i]; }
        }
        w = r.slot[oldest];
        *from_out = oldest_tick;
        return false;
    }
    TickId from = r.tick_of[kf];
    // The replay needs every line in [from, target); refuse before touching w.
    if (target > from && (from < r.log_start || target > r.log_start + r.log_len)) return false;
    w = r.slot[kf];
    *from_out = from;
    return true;
}

bool restore_to_tick(SnapRing& r, TickId target, World& w) {
    TickId from;
    if (!snap_restore_base(r, target, w, &from)) {
        if (from > target) snap_truncate(r, from);
        return false;
    }
    for (TickId t = from; t < target; t++) tick(w, r.log[t % r.log_cap]);
    snap_truncate(r, target);
    return true;
}

void snap_fork_base(SnapRing& r, const World& w) {
    if (r.fork_base) *r.fork_base = w;
}

// One recording open at a time in 1.0 (§5.3); slots keep it general.
void snap_fork_begin(SnapRing& r, u32 slot, const World& w, TickId start) {
    if (slot >= MAX_CLONES || !r.fork_live) return;
    if (r.fork_live[slot]) return;
    r.fork_live[slot] = 1;
    r.fork_start[slot] = start;
    r.fork_len[slot] = 0;
    r.forks++;
    if (r.fork_base) *r.fork_base = w;
    fork_open(r.fork[slot], w, start);
}

void snap_fork_put(SnapRing& r, u32 slot, const InputLine& in) {
    if (slot >= MAX_CLONES || !r.fork_live || !r.fork_live[slot]) return;
    if (r.fork_len[slot] >= FORK_TICKS) return;    // 10 s cap [S1 §5.1]
    r.fork[slot].input[r.fork_len[slot]][0] = in.dir;
    r.fork[slot].input[r.fork_len[slot]][1] = in.fire;
    r.fork_len[slot]++;
}

void snap_fork_end(SnapRing& r, u32 slot) {
    if (slot >= MAX_CLONES || !r.fork_live) return;
    if (r.fork_live[slot]) {
        r.fork_live[slot] = 0;
        if (r.forks > 0) r.forks--;
    }
}

void snap_discard_recordings_after(SnapRing& r, TickId target) {
    if (!r.fork_live) return;
    for (u32 i = 0; i < MAX_CLONES; i++) {
        if (r.fork_live[i] && r.fork_start[i] > target) snap_fork_end(r, i);
    }
}

// fork_open zeroes the input-only record; the start tick and length live in
// the ring's bookkeeping (and in CloneRec at spawn, R8).
void fork_open(ForkRec& rec, const World& w, TickId start) {
    (void)w;
    (void)start;
    std::memset(&rec, 0, sizeof rec);
}

// Design §3.1 read: offset is ticks since the recording start.
void fork_read(ForkRec& rec, TickId offset, InputLine& out) {
    out.dir = 0;
    out.fire = 0;
    if (offset >= FORK_TICKS) return;
    out.dir = rec.input[offset][0];
    out.fire = rec.input[offset][1];
}