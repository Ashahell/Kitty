#include "platform.h"
#include "sim_types.h"

// input/ — physical channels to the verb set (§4.7). Read-only to sim/; the
// dense 2 B/tick InputLine is the whole truth (§5.1): pie and verb commits are
// derived from hold ticks, never extra bytes. No wall-time is read here.

// Pie choices (§4.7: hold-fire 0.5 s, 4-way). E = Rewind, N = window-depth
// toggle, S = cycle thread, W = nothing.
static u32 pie_choice_for(u32 dir) {
    if (dir & DIR_E) return 0;
    if (dir & DIR_N) return 1;
    if (dir & DIR_S) return 2;
    if (dir & DIR_W) return 3;
    return 3;
}

void in_poll(Input& in, PlatEvents* pe) {
    if (!pe || !pe->sink) return;
    EventSink* s = pe->sink;
    while (s->head != s->tail) {
        PlatEvent& e = s->ev[s->tail % 64];
        u8 kind = e.kind;
        u8 a = e.a;
        u16 b = e.b;
        s->tail++;
        if (kind == PEV_DIR) {
            if (b) in.dir |= (u32)(a & DIR_MASK);
            else in.dir &= (u32)~(a & DIR_MASK);
        } else if (kind == PEV_FIRE) {
            in.fire = (a & FIRE_BIT) ? 1u : 0u;
        } else {
            in.dropped++;    // unknown physical event: dropped, counted
        }
    }
}

bool in_next(Input& in, InputLine* out) {
    in.tick++;
    if (in.fire) in.fire_hold++;
    else in.fire_hold = 0;
    if (in.dir) in.dir_hold++;
    else in.dir_hold = 0;
    if (!out) return false;
    // Opposing directions cancel before logging (§5.1 R14); reserved bits stay
    // zero so a non-zero reserved bit in a loaded log means E_SCHEMA.
    u32 dir = in.dir;
    if ((dir & DIR_N) && (dir & DIR_S)) dir &= (u32)~(DIR_N | DIR_S);
    if ((dir & DIR_E) && (dir & DIR_W)) dir &= (u32)~(DIR_E | DIR_W);
    out->dir = (u8)(dir & DIR_MASK);
    out->fire = (u8)(in.fire & FIRE_BIT);
    return true;
}

u32 in_pie(Input& in, PieResult* out) {
    if (in.fire_hold >= PIE_HOLD_TICKS && !in.pie_open) {
        in.pie_open = 1;
        in.pie_choice = pie_choice_for(in.dir);
        if (out) out->choice = (u8)in.pie_choice;
        return 1;
    }
    if (!in.fire && in.pie_open) in.pie_open = 0;
    return 0;
}