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

// Dense per-tick log (§4.4). Line i is tick log_start + i; once the window is
// full the oldest line rolls off and older restores clamp (§4.4 E).
void snap_log_input(SnapRing& r, const InputLine& in) {
    if (!r.log || r.log_cap == 0) return;
    if (r.log_len >= r.log_cap) r.log_start += r.log_len - r.log_cap + 1;
    if (r.log_len < r.log_cap) r.log[r.log_len] = in;
    else r.log[r.log_cap - 1] = in;
    if (r.log_len < r.log_cap) r.log_len++;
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

bool restore_to_tick(SnapRing& r, TickId target, World& w) {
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
        return false;
    }
    w = r.slot[kf];
    TickId from = r.tick_of[kf];
    if (target <= from) return true;
    if (target > r.log_start + r.log_len || target < r.log_start) return false;
    for (TickId t = from; t < target; t++) {
        InputLine& in = r.log[(t - r.log_start) % r.log_cap];
        tick(w, in);
    }
    // Rewind closes any recording opened after the target tick (the M1 rule
    // for the rev-2 critique's fork/rewind state-ownership gap).
    snap_discard_recordings_after(r, target);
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