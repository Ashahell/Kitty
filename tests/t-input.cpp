// t-input — input/ tests: event draining, the dense 2 B/tick contract, the
// pie-hold boundary (0.5 s = 25 ticks) and replay determinism (§4.7 Test).
#include <cstdio>
#include <cstring>
#include "platform.h"
#include "sim_types.h"

static int g_fail = 0;
static int g_checks = 0;

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

static void push(EventSink& s, u8 kind, u8 a, u16 b) {
    s.ev[s.head % 64].kind = kind;
    s.ev[s.head % 64].a = a;
    s.ev[s.head % 64].b = b;
    s.ev[s.head % 64].tick = 0;
    s.head++;
}

int main() {
    // --- direction edges accumulate into the mask ---------------------------
    {
        Input in;
        std::memset(&in, 0, sizeof in);
        EventSink s;
        std::memset(&s, 0, sizeof s);
        PlatEvents pe;
        pe.sink = &s;
        push(s, PEV_DIR, DIR_E, 1);
        push(s, PEV_FIRE, 1, 0);
        in_poll(in, &pe);
        check(in.dir == DIR_E, "a direction press sets the bit");
        check(in.fire == 1, "fire is an absolute state");
        InputLine l;
        check(in_next(in, &l), "in_next always yields a dense line");
        check(l.dir == DIR_E && l.fire == 1, "the line carries the channel state");
        push(s, PEV_DIR, DIR_E, 0);
        in_poll(in, &pe);
        in_next(in, &l);
        check(l.dir == 0 && l.fire == 1, "a direction release clears the bit");
        // reserved bits never leak into the dense log (§5.1 R14)
        check((l.dir & 0xF0u) == 0, "byte 0 bits 4-7 stay zero");
        check((l.fire & 0xFEu) == 0, "byte 1 bits 1-7 stay zero");
        // unknown events are dropped and counted
        push(s, 99, 1, 1);
        in_poll(in, &pe);
        check(in.dropped == 1, "an unknown event is dropped and counted");
    }

    // --- opposing directions cancel -----------------------------------------
    {
        Input in;
        std::memset(&in, 0, sizeof in);
        EventSink s;
        std::memset(&s, 0, sizeof s);
        PlatEvents pe;
        pe.sink = &s;
        push(s, PEV_DIR, DIR_N, 1);
        push(s, PEV_DIR, DIR_S, 1);
        in_poll(in, &pe);
        InputLine l;
        in_next(in, &l);
        check(l.dir == 0, "N+S cancel to neither");
        push(s, PEV_DIR, DIR_N, 0);
        in_poll(in, &pe);
        in_next(in, &l);
        check(l.dir == DIR_S, "releasing one side leaves the other");
    }

    // --- pie: hold-fire 25 ticks opens the menu -------------------------------
    {
        Input in;
        std::memset(&in, 0, sizeof in);
        EventSink s;
        std::memset(&s, 0, sizeof s);
        PlatEvents pe;
        pe.sink = &s;
        push(s, PEV_FIRE, 1, 0);
        push(s, PEV_DIR, DIR_E, 1);
        in_poll(in, &pe);
        PieResult pr;
        pr.choice = 255;
        InputLine l;
        for (int i = 0; i < 24; i++) {
            in_next(in, &l);
            check(in_pie(in, &pr) == 0, "the pie stays closed before 25 ticks");
        }
        in_next(in, &l);
        check(in_pie(in, &pr) == 1, "the pie opens on tick 25");
        check(pr.choice == 0, "E maps to the Rewind choice");
        push(s, PEV_FIRE, 0, 0);
        in_poll(in, &pe);
        in_next(in, &l);
        check(in_pie(in, &pr) == 0, "releasing fire closes the pie");
        check(l.fire == 0, "the released fire reaches the dense log");
    }

    // --- determinism: the same events give the same log ----------------------
    {
        Input a, b;
        std::memset(&a, 0, sizeof a);
        std::memset(&b, 0, sizeof b);
        EventSink sa, sb;
        std::memset(&sa, 0, sizeof sa);
        std::memset(&sb, 0, sizeof sb);
        PlatEvents pa, pb;
        pa.sink = &sa;
        pb.sink = &sb;
        bool same = true;
        for (u32 t = 0; t < 100; t++) {
            if (t % 7 == 0) { push(sa, PEV_DIR, DIR_E, 1); push(sb, PEV_DIR, DIR_E, 1); }
            if (t % 11 == 0) { push(sa, PEV_DIR, DIR_E, 0); push(sb, PEV_DIR, DIR_E, 0); }
            if (t % 13 == 0) { push(sa, PEV_FIRE, 1, 0); push(sb, PEV_FIRE, 1, 0); }
            if (t % 17 == 0) { push(sa, PEV_FIRE, 0, 0); push(sb, PEV_FIRE, 0, 0); }
            in_poll(a, &pa);
            in_poll(b, &pb);
            InputLine la, lb;
            in_next(a, &la);
            in_next(b, &lb);
            if (la.dir != lb.dir || la.fire != lb.fire) same = false;
        }
        check(same, "two channels fed the same events produce identical logs");
    }

    // --- hold counters ---------------------------------------------------------
    {
        Input in;
        std::memset(&in, 0, sizeof in);
        EventSink s;
        std::memset(&s, 0, sizeof s);
        PlatEvents pe;
        pe.sink = &s;
        push(s, PEV_DIR, DIR_S, 1);
        push(s, PEV_FIRE, 1, 0);
        in_poll(in, &pe);
        InputLine l;
        for (int i = 0; i < 30; i++) in_next(in, &l);
        check(in.fire_hold == 30, "fire_hold counts held ticks");
        check(in.dir_hold == 30, "dir_hold counts held ticks");
        push(s, PEV_FIRE, 0, 0);
        in_poll(in, &pe);
        in_next(in, &l);
        check(in.fire_hold == 0, "fire_hold resets on release");
    }

    // --- the ring wraps: sink_push (the platforms' producer) and in_poll ----
    // agree on free-running u32 indices, slot = index % 64. Before this, the
    // producer wrapped head at 64 while in_poll let tail run free, so the first
    // wrap made in_poll spin ~2^32 times replaying stale events.
    {
        EventSink s;
        std::memset(&s, 0, sizeof s);
        Input in;
        std::memset(&in, 0, sizeof in);
        PlatEvents pe;
        pe.sink = &s;
        u32 pushed = 0;
        for (int i = 0; i < 64; i++) pushed += sink_push(&s, PEV_DIR, DIR_E, 1) ? 1u : 0u;
        check(pushed == 64, "sink_push accepts 64 unread events");
        check(!sink_push(&s, PEV_DIR, DIR_E, 1), "the 65th unread event is refused");
        check(s.head - s.tail == 64, "a refused push leaves the ring as it was");
        in_poll(in, &pe);
        check(s.tail == s.head && in.dir == DIR_E, "in_poll drains a full ring");
        for (int round = 0; round < 3; round++) {
            for (int i = 0; i < 40; i++) sink_push(&s, PEV_DIR, DIR_E, (u16)(i & 1));
            const u32 t0 = s.tail;
            in_poll(in, &pe);
            check(s.tail - t0 == 40, "in_poll drains exactly the 40 pushed, wrap after wrap");
            check(in.dir == DIR_E, "the last of the 40 (a press) wins");
        }
        s.head = s.tail = 0xFFFFFFF0u;      // indices cross the u32 wrap
        for (int i = 0; i < 32; i++) sink_push(&s, PEV_DIR, DIR_E, 0);
        sink_push(&s, PEV_FIRE, FIRE_BIT, 0);
        const u32 t0 = s.tail;
        in_poll(in, &pe);
        check(s.tail - t0 == 33 && s.tail == 17u, "the indices run across the u32 wrap");
        check(in.dir == 0 && in.fire == 1, "events across the u32 wrap arrive in order");
    }

    std::printf("t-input checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-input\n" : "PASS t-input\n");
    return g_fail ? 1 : 0;
}