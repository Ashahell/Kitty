// t-input — input/ tests: event draining, the dense 2 B/tick contract, the
// pie-hold boundary (0.5 s = 25 ticks) and replay determinism (§4.7 Test).
// M2 (D98/D99): the EventSink limit cases and one hash line per case.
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

// D99: input/'s deterministic artifact is the dense 2 B/tick log, so the case
// hash is FNV-1a over the emitted InputLine sequence (fixed order, 16 lowercase
// hex), the same shape on both platforms.
static u64 g_log[512];
static u32 g_log_n;

static void log_reset() { g_log_n = 0; }

static void log_add(const InputLine& l) {
    if (g_log_n < 512) {
        g_log[g_log_n] = (u64)l.dir | ((u64)l.fire << 8);
        g_log_n++;
    }
}

static void hash_case(const char* name) {
    HashState h;
    h.fnv = FNV_OFFSET;
    fnv1a_bytes(&h, g_log, g_log_n * sizeof(u64));
    std::printf("HASH input.%s %016llx\n", name, (unsigned long long)h.fnv);
}

int main() {
    // --- direction edges accumulate into the mask ---------------------------
    log_reset();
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
        log_add(l);
        push(s, PEV_DIR, DIR_E, 0);
        in_poll(in, &pe);
        in_next(in, &l);
        log_add(l);
        check(l.dir == 0 && l.fire == 1, "a direction release clears the bit");
        // reserved bits never leak into the dense log (§5.1 R14)
        check((l.dir & 0xF0u) == 0, "byte 0 bits 4-7 stay zero");
        check((l.fire & 0xFEu) == 0, "byte 1 bits 1-7 stay zero");
        // unknown events are dropped and counted
        push(s, 99, 1, 1);
        in_poll(in, &pe);
        check(in.dropped == 1, "an unknown event is dropped and counted");
        hash_case("dir_edges");
    }

    // --- opposing directions cancel -----------------------------------------
    log_reset();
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
        log_add(l);
        check(l.dir == 0, "N+S cancel to neither");
        push(s, PEV_DIR, DIR_N, 0);
        in_poll(in, &pe);
        in_next(in, &l);
        log_add(l);
        check(l.dir == DIR_S, "releasing one side leaves the other");
        hash_case("opposing_cancel");
    }

    // --- pie: hold-fire 25 ticks opens the menu -------------------------------
    log_reset();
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
            log_add(l);
            check(in_pie(in, &pr) == 0, "the pie stays closed before 25 ticks");
        }
        in_next(in, &l);
        log_add(l);
        check(in_pie(in, &pr) == 1, "the pie opens on tick 25");
        check(pr.choice == 0, "E maps to the Rewind choice");
        push(s, PEV_FIRE, 0, 0);
        in_poll(in, &pe);
        in_next(in, &l);
        log_add(l);
        check(in_pie(in, &pr) == 0, "releasing fire closes the pie");
        check(l.fire == 0, "the released fire reaches the dense log");
        hash_case("pie_hold");
    }

    // --- determinism: the same events give the same log ----------------------
    log_reset();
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
            log_add(la);
            if (la.dir != lb.dir || la.fire != lb.fire) same = false;
        }
        check(same, "two channels fed the same events produce identical logs");
        hash_case("determinism");
    }

    // --- hold counters ---------------------------------------------------------
    log_reset();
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
        for (int i = 0; i < 30; i++) { in_next(in, &l); log_add(l); }
        check(in.fire_hold == 30, "fire_hold counts held ticks");
        check(in.dir_hold == 30, "dir_hold counts held ticks");
        push(s, PEV_FIRE, 0, 0);
        in_poll(in, &pe);
        in_next(in, &l);
        log_add(l);
        check(in.fire_hold == 0, "fire_hold resets on release");
        hash_case("hold_counters");
    }

    // ---------------------------------------------------------------------------
    // D98 — the EventSink limit (64 unread events), at the limit and one past,
    // through sink_push, the producer both platforms call. A guard region after
    // the ring must stay untouched either way.
    // ---------------------------------------------------------------------------
    {
        static u8 buf[sizeof(EventSink) + 64];
        std::memset(buf, 0, sizeof buf);
        const u8 CANARY = 0xA5;
        for (size_t i = sizeof(EventSink); i < sizeof buf; i++) buf[i] = CANARY;
        EventSink& s = *(EventSink*)buf;
        Input in;
        std::memset(&in, 0, sizeof in);
        PlatEvents pe;
        pe.sink = &s;
        u32 pushed = 0;
        for (u32 i = 0; i < 64; i++) pushed += sink_push(&s, PEV_DIR, DIR_E, 1) ? 1u : 0u;
        check(pushed == 64 && s.head == 64, "limit EventSink=64: 64 events accepted");
        check(!sink_push(&s, PEV_DIR, DIR_E, 1) && s.head == 64,
              "limit EventSink=64: the 65th unread event is refused");
        bool canary_ok = true;
        for (size_t i = sizeof(EventSink); i < sizeof buf; i++) {
            if (buf[i] != CANARY) canary_ok = false;
        }
        check(canary_ok, "limit EventSink=64: nothing is written outside the ring");
        in_poll(in, &pe);
        check(s.head == s.tail, "limit EventSink=64: all 64 events drain");
        check(in.dir == DIR_E, "limit EventSink=64: the drained events reach the channel");
        check(sink_push(&s, PEV_DIR, DIR_E, 1), "limit EventSink=64: a drained ring accepts again");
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