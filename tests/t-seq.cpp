// t-seq — M3e D140–D143: the .kseq grammar and its refusals (each bad fixture
// refused with its own Guru line), the hand-checked cue table of seq_v0 (a
// golden run: after each seq_tick the expected sub, camera, look and the
// fired cues' indices on the ticks around every cue), the replay path (a full
// play's World hash equals lv_replay of the same log padded with idle lines),
// the skip (same code path, same hashes, from tick 0 and from tick 137), and
// the sequence hash's sensitivity. One HASH line per golden case (D99).
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "sim_types.h"
#include "seq.h"
#include "seq_parse.h"
#include "platform.h"
#include "solve.h"

static int g_fail = 0;
static int g_checks = 0;

static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) { g_fail++; std::printf("FAIL %s\n", what); }
}

// ---------------------------------------------------------------------------
// D140: the bad fixtures, each refused with its own Guru line
// ---------------------------------------------------------------------------
struct BadCase { const char* path; int line; const char* msg; };

static const BadCase k_bad[] = {
    { "tests/seq/bad/bad_no_seq.kseq",          1,  "missing SEQ" },
    { "tests/seq/bad/bad_seq_late.kseq",        2,  "SEQ must be the first line" },
    { "tests/seq/bad/bad_no_room.kseq",         2,  "missing ROOM" },
    { "tests/seq/bad/bad_no_log.kseq",          3,  "missing LOG" },
    { "tests/seq/bad/bad_no_len.kseq",          4,  "missing LEN" },
    { "tests/seq/bad/bad_unknown_kw.kseq",      6,  "unknown keyword 'WINDOW'" },
    { "tests/seq/bad/bad_unknown_cue.kseq",     6,  "unknown cue kind 'FADE'" },
    { "tests/seq/bad/bad_len_zero.kseq",        5,  "LEN is 0" },
    { "tests/seq/bad/bad_len_big.kseq",         5,  "LEN above 3000" },
    { "tests/seq/bad/bad_log_missing.kseq",     4,  "cannot read log file" },
    { "tests/seq/bad/bad_log_odd.kseq",         4,  "log is not 2 B/tick pairs" },
    { "tests/seq/bad/bad_log_reserved.kseq",    4,  "reserved bit set at tick 0" },
    { "tests/seq/bad/bad_log_long.kseq",        5,  "log is longer than LEN" },
    { "tests/seq/bad/bad_cue_zero.kseq",        6,  "cue tick 0" },
    { "tests/seq/bad/bad_cue_above_len.kseq",  6,  "cue tick above LEN" },
    { "tests/seq/bad/bad_cue_down.kseq",        7,  "cue ticks go down" },
    { "tests/seq/bad/bad_cue_65.kseq",          70, "a 65th cue (SEQ_MAX_CUES)" },
    { "tests/seq/bad/bad_sub_zero.kseq",        6,  "SUB 0" },
    { "tests/seq/bad/bad_cam_oob.kseq",         6,  "CAM cell outside the room" },
    { "tests/seq/bad/bad_look_zero.kseq",       6,  "LOOK outside 1..4" },
    { "tests/seq/bad/bad_look_five.kseq",       6,  "LOOK outside 1..4" },
    { "tests/seq/bad/bad_second_room.kseq",     4,  "second ROOM line" },
    { "tests/seq/bad/bad_log_before_room.kseq", 3,  "LOG before ROOM" },
    { "tests/seq/bad/bad_len_before_log.kseq",  4,  "LEN before LOG" },
    { "tests/seq/bad/bad_cue_before_len.kseq",  5,  "CUE before LEN" },
};

// seq_parse_file prints its Guru line to stderr; capture it in a file and
// compare the whole line (the house style is one Guru line on the first error,
// so an exact match pins file and line). The round's build directory first, a
// temp path second, so the test runs from any tree (a plant copy, say). The
// build directory is made first with pl_make_dir (one level at a time, no shell),
// so a fresh tree, an AROS guest's RAM: copy included, needs no setup.
struct Plat { int unused; };   // the real fs.cpp ignores it (as in t-save)
static Plat g_plat;

static void make_guru_dir() {
    static bool done = false;
    if (done) return;
    done = true;
    (void)pl_make_dir(g_plat, "build");
    (void)pl_make_dir(g_plat, "build/m3e");
}

static bool capture_parse(const char* path, SeqDef* out, char* line, size_t cap) {
    static const char* k_guru[] = { "build/m3e/t-seq-guru.txt", "/tmp/kitty-t-seq-guru.txt" };
    make_guru_dir();
    std::fflush(stderr);
    const char* guru = 0;
    for (u32 i = 0; i < 2 && !guru; i++) {
        if (std::freopen(k_guru[i], "w", stderr)) guru = k_guru[i];
    }
    if (!guru) return false;
    bool ok = seq_parse_file(path, out);
    std::fflush(stderr);
    (void)std::freopen("/dev/null", "w", stderr);   // later FAILs go to stdout
    line[0] = 0;
    std::FILE* f = std::fopen(guru, "rb");
    if (!f) return ok;
    if (std::fgets(line, (int)cap, f)) {
        size_t n = std::strlen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
    }
    std::fclose(f);
    return ok;
}

static void bad_fixtures() {
    for (u32 i = 0; i < sizeof k_bad / sizeof k_bad[0]; i++) {
        const BadCase& b = k_bad[i];
        SeqDef d;
        char got[600];
        bool ok = capture_parse(b.path, &d, got, sizeof got);
        check(!ok, b.path);
        char want[600];
        std::snprintf(want, sizeof want, "Software Failure. %s:%d: %s",
                      b.path, b.line, b.msg);
        if (std::strcmp(got, want) != 0) {
            std::printf("  %s guru got: %s\n       want: %s\n", b.path, got, want);
        }
        check(std::strcmp(got, want) == 0, want);
    }
}

// The good sequence parses, and its definition is the shape the fixture
// authors: 600 ticks, a 320-tick log, ten cues over all four kinds, two of
// them on tick 200.
static void good_fixture(SeqDef* d, RoomBin* rb) {
    if (!seq_parse_file("tests/seq/seq_v0.kseq", d)) {
        check(false, "D140: seq_v0.kseq parses");
        return;
    }
    check(std::strcmp(d->name, "seq_v0") == 0, "D140: the sequence name");
    check(d->len == 600, "D140: LEN 600 (12 s at 50 Hz)");
    check(d->log_count == 320, "D140: the log is 320 ticks, shorter than LEN");
    check(d->cue_count == 10, "D140: ten cues");
    check(room_compile_file(d->room, rb, 0), "D140: its room compiles");
    check(rb->spawn_x == 1 && rb->spawn_y == 1, "D140: the room's spawn cell is (1,1)");

    static const SeqCue k_cues[] = {
        {   1, SEQ_CUE_SUB,   1001, 0 },
        {  50, SEQ_CUE_SUB,   1002, 0 },
        { 200, SEQ_CUE_CAM,      4, 2 },
        { 200, SEQ_CUE_LOOK,     2, 0 },
        { 201, SEQ_CUE_CLEAR,    0, 0 },
        { 350, SEQ_CUE_CAM,      7, 5 },
        { 351, SEQ_CUE_LOOK,     3, 0 },
        { 500, SEQ_CUE_SUB,      3, 0 },
        { 599, SEQ_CUE_CLEAR,    0, 0 },
        { 599, SEQ_CUE_LOOK,     4, 0 },
    };
    for (u32 i = 0; i < d->cue_count && i < sizeof(k_cues) / sizeof(k_cues[0]); i++) {
        const SeqCue& c = d->cue[i];
        const SeqCue& w = k_cues[i];
        bool ok = c.tick == w.tick && c.kind == w.kind && c.a == w.a && c.b == w.b;
        if (!ok) {
            std::printf("  cue %u: got tick=%u kind=%u a=%u b=%u, want tick=%u kind=%u a=%u b=%u\n",
                        i, c.tick, (unsigned)c.kind, c.a, c.b, w.tick, (unsigned)w.kind, w.a, w.b);
        }
        check(ok, "D140: the cue track is the fixture's schedule");
    }
    u32 kinds[4] = { 0, 0, 0, 0 };
    for (u32 i = 0; i < d->cue_count && i < sizeof(k_cues) / sizeof(k_cues[0]); i++) kinds[d->cue[i].kind]++;
    check(kinds[SEQ_CUE_SUB] == 3 && kinds[SEQ_CUE_CLEAR] == 2 &&
          kinds[SEQ_CUE_CAM] == 2 && kinds[SEQ_CUE_LOOK] == 3,
          "D140: all four cue kinds are used (3 SUB, 2 CLEAR, 2 CAM, 3 LOOK)");
    check(d->cue[2].tick == d->cue[3].tick && d->cue[2].tick == 200,
          "D140: two cues share tick 200 (file order kept)");
}

// ---------------------------------------------------------------------------
// D141: the hand-checked cue table (the state after tick N, one row per tick
// around every cue, plus tick 0 and the last tick)
// ---------------------------------------------------------------------------
// seq_v0's track: SUB 1001 on tick 1, SUB 1002 on 50, CAM 4,2 and LOOK 2 both
// on 200, CLEAR on 201, CAM 7,5 on 350, LOOK 3 on 351, SUB 3 on 500, CLEAR and
// LOOK 4 both on 599. A cue at tick t is visible right after the t-th tick, so
// the row at t shows it and the row at t-1 does not. The camera starts on the
// spawn cell (1,1); the log ends at tick 320, so ticks 321..600 are idle.
struct CueSnap { u32 tick, sub, cam_x, cam_y, look, fired; u32 idx[2]; };

static const CueSnap k_seq_v0[] = {
    {   0,    0, 1, 1, 0, 0, { 0, 0 } },
    {   1, 1001, 1, 1, 0, 1, { 0, 0 } },
    {   2, 1001, 1, 1, 0, 0, { 0, 0 } },
    {  49, 1001, 1, 1, 0, 0, { 0, 0 } },
    {  50, 1002, 1, 1, 0, 1, { 1, 0 } },
    {  51, 1002, 1, 1, 0, 0, { 0, 0 } },
    { 199, 1002, 1, 1, 0, 0, { 0, 0 } },
    { 200, 1002, 4, 2, 2, 2, { 2, 3 } },
    { 201,    0, 4, 2, 2, 1, { 4, 0 } },
    { 202,    0, 4, 2, 2, 0, { 0, 0 } },
    { 349,    0, 4, 2, 2, 0, { 0, 0 } },
    { 350,    0, 7, 5, 2, 1, { 5, 0 } },
    { 351,    0, 7, 5, 3, 1, { 6, 0 } },
    { 352,    0, 7, 5, 3, 0, { 0, 0 } },
    { 499,    0, 7, 5, 3, 0, { 0, 0 } },
    { 500,    3, 7, 5, 3, 1, { 7, 0 } },
    { 501,    3, 7, 5, 3, 0, { 0, 0 } },
    { 598,    3, 7, 5, 3, 0, { 0, 0 } },
    { 599,    0, 7, 5, 4, 2, { 8, 9 } },
    { 600,    0, 7, 5, 4, 0, { 0, 0 } },
};

static void expect_row(const SeqState& s, const SeqFrame& f, const CueSnap& c, const char* what) {
    bool ok = s.sub == c.sub && s.cam_x == c.cam_x && s.cam_y == c.cam_y &&
              s.look == c.look && f.count == c.fired;
    if (ok) {
        for (u32 i = 0; i < c.fired; i++) if (f.idx[i] != c.idx[i]) ok = false;
    }
    if (!ok) {
        std::printf("  %s tick %u: got sub=%u cam=%u,%u look=%u fired=%u [",
                    what, c.tick, s.sub, s.cam_x, s.cam_y, s.look, f.count);
        for (u32 i = 0; i < f.count; i++) std::printf("%u ", f.idx[i]);
        std::printf("], want sub=%u cam=%u,%u look=%u fired=%u [",
                    c.sub, c.cam_x, c.cam_y, c.look, c.fired);
        for (u32 i = 0; i < c.fired; i++) std::printf("%u ", c.idx[i]);
        std::printf("]\n");
    }
    check(ok, what);
}

// One golden run: tick the whole sequence, comparing the table rows at their
// ticks and recording which ticks fired anything (a tick that fires but has
// no row, or a row with fired=0 on a tick that fired, is a failure).
struct PlayOut { SeqState s; u64 world_hash; };

static void play_full(const SeqDef& d, const RoomBin& rb, PlayOut* out) {
    World w;
    seq_start(out->s, d, w, rb);
    SeqFrame f;
    for (u32 i = 0; i < d.len; i++) seq_tick(out->s, d, w, &f);
    HashState h;
    hash_state(w, &h);
    out->world_hash = h.fnv;
}

static void golden_seq_v0(const SeqDef& d, const RoomBin& rb) {
    World w;
    SeqState s;
    check(seq_start(s, d, w, rb), "D141: seq_start accepts seq_v0");
    check(s.tick == 0 && s.cue == 0 && s.sub == 0 && s.cam_x == rb.spawn_x &&
          s.cam_y == rb.spawn_y && s.look == 0 && s.done == 0,
          "D141: seq_start puts the sequence at tick 0, camera on the spawn cell");

    bool fired_at[SEQ_MAX_TICKS + 1];
    std::memset(fired_at, 0, sizeof fired_at);
    u32 row = 0;
    const u32 nrows = sizeof k_seq_v0 / sizeof k_seq_v0[0];
    SeqFrame f;                                    // the state before the first tick
    f.count = 0;
    while (row < nrows && k_seq_v0[row].tick == s.tick) {
        expect_row(s, f, k_seq_v0[row], "D141 seq_v0: the cue table");
        row++;
    }
    for (u32 t = 1; t <= d.len; t++) {
        seq_tick(s, d, w, &f);
        if (f.count) fired_at[s.tick] = true;
        while (row < nrows && k_seq_v0[row].tick == s.tick) {
            expect_row(s, f, k_seq_v0[row], "D141 seq_v0: the cue table");
            row++;
        }
    }
    for (; row < nrows; row++) {   // a row past the end is a table bug
        std::printf("  D141 seq_v0: tick %u row past the run end %u\n", k_seq_v0[row].tick, d.len);
        check(false, "D141 seq_v0: the cue table ends inside the run");
    }
    check(s.tick == d.len && s.done == 1, "D141: the sequence is done at tick == LEN");
    check(s.cue == d.cue_count, "D141: every cue fired exactly once");
    static const u32 k_fire_ticks[] = { 1, 50, 200, 201, 350, 351, 500, 599 };
    bool fire_ok = true;
    for (u32 t = 1; t <= d.len; t++) {
        bool want = false;
        for (u32 i = 0; i < sizeof k_fire_ticks / sizeof k_fire_ticks[0]; i++)
            if (k_fire_ticks[i] == t) want = true;
        if (fired_at[t] != want) { fire_ok = false; std::printf("  fire tick %u got %d want %d\n", t, (int)fired_at[t], (int)want); }
    }
    check(fire_ok, "D141: exactly the table's ticks fire, and nothing else does");

    PlayOut p;
    play_full(d, rb, &p);
    std::printf("HASH seq.play %016llx\n", (unsigned long long)seq_hash(p.s));
    std::printf("HASH seq.world %016llx\n", (unsigned long long)p.world_hash);
    // a second, independent play is byte-identical
    PlayOut q;
    play_full(d, rb, &q);
    check(seq_hash(q.s) == seq_hash(p.s) && q.world_hash == p.world_hash &&
          q.s.tick == p.s.tick && q.s.done == p.s.done,
          "D141: two full plays give the same hashes");
}

// ---------------------------------------------------------------------------
// D141: the replay path — a full play's World hash is lv_replay's, with the
// log padded to LEN with idle lines
// ---------------------------------------------------------------------------
static void replay_path(const SeqDef& d, const RoomBin& rb) {
    World w;
    SeqState s;
    seq_start(s, d, w, rb);
    for (u32 i = 0; i < d.len; i++) seq_tick(s, d, w, 0);
    HashState h;
    hash_state(w, &h);

    static InputLine padded[SEQ_MAX_TICKS];
    for (u32 i = 0; i < d.len; i++)
        padded[i] = (i < d.log_count) ? d.log[i] : InputLine{0, 0};
    InputLog log;
    log.lines = padded;
    log.count = d.len;
    Levels lv;
    lv_load_room(lv, &rb, sizeof rb);
    check(lv.loaded && lv.crc_ok, "D141: the cutscene room loads for lv_replay");
    lv_replay(lv, rb.room_id, &log);
    check(lv.ticks == d.len, "D141: lv_replay runs the padded log's ticks");
    check(lv.final_hash == h.fnv,
          "D141: a full play's hash_state equals lv_replay of the log padded with idle lines");
}

// ---------------------------------------------------------------------------
// D141: the skip — the same code path, from tick 0 and from tick 137
// ---------------------------------------------------------------------------
static void skip_cases(const SeqDef& d, const RoomBin& rb) {
    PlayOut full;
    play_full(d, rb, &full);
    const u64 want_world = full.world_hash;
    const u64 want_seq = seq_hash(full.s);

    // skip from tick 0
    World w;
    SeqState s;
    seq_start(s, d, w, rb);
    seq_skip(s, d, w);
    check(s.tick == d.len && s.done == 1, "D141: seq_skip runs to done");
    HashState h;
    hash_state(w, &h);
    check(h.fnv == want_world, "D141: a skip from tick 0 reaches the full play's World hash");
    check(seq_hash(s) == want_seq, "D141: a skip from tick 0 reaches the full play's seq_hash");
    std::printf("HASH seq.skip %016llx\n", (unsigned long long)seq_hash(s));

    // 137 ticks, then skip
    World w2;
    SeqState s2;
    seq_start(s2, d, w2, rb);
    for (u32 i = 0; i < 137; i++) seq_tick(s2, d, w2, 0);
    check(s2.tick == 137 && !s2.done, "D141: 137 ticks played before the skip");
    seq_skip(s2, d, w2);
    hash_state(w2, &h);
    check(h.fnv == want_world, "D141: 137 ticks then a skip reaches the full play's World hash");
    check(seq_hash(s2) == want_seq, "D141: 137 ticks then a skip reaches the full play's seq_hash");
    std::printf("HASH seq.late %016llx\n", (unsigned long long)seq_hash(s2));

    // a second skip, and a tick, after done change nothing
    seq_skip(s, d, w);
    seq_tick(s, d, w, 0);
    hash_state(w, &h);
    check(h.fnv == want_world && seq_hash(s) == want_seq && s.tick == d.len,
          "D141: a second skip or tick after done changes nothing");
}

// ---------------------------------------------------------------------------
// D142: the sequence hash moves when any one field moves
// ---------------------------------------------------------------------------
static void hash_sensitivity(const SeqDef& d, const RoomBin& rb) {
    PlayOut p;
    play_full(d, rb, &p);
    const u64 base = seq_hash(p.s);

    SeqState m = p.s; m.tick += 1;
    check(seq_hash(m) != base, "D142: seq_hash changes when tick changes");
    m = p.s; m.cue += 1;
    check(seq_hash(m) != base, "D142: seq_hash changes when cue changes");
    m = p.s; m.sub = 7;
    check(seq_hash(m) != base, "D142: seq_hash changes when sub changes");
    m = p.s; m.cam_x += 1;
    check(seq_hash(m) != base, "D142: seq_hash changes when cam_x changes");
    m = p.s; m.cam_y += 1;
    check(seq_hash(m) != base, "D142: seq_hash changes when cam_y changes");
    m = p.s; m.look = 1;
    check(seq_hash(m) != base, "D142: seq_hash changes when look changes");
    m = p.s; m.done = 0;
    check(seq_hash(m) != base, "D142: seq_hash changes when done changes");
    check(seq_hash(p.s) == base, "D142: the unmutated state still hashes the same");
}

// seq_start refuses a SeqDef that breaks a parser limit (a SeqDef need not
// come from the parser): the state is left done, so seq_skip ends at once.
// A cue at tick LEN is allowed and fires on the last tick.
static void start_limits(const SeqDef& d, const RoomBin& rb) {
    static SeqDef b;
    World w;
    SeqState s;
    struct { const char* what; } k[] = { {"len 0"}, {"len above 3000"}, {"log longer than len"},
        {"cue tick 0"}, {"cue tick above len"}, {"cue ticks going down"}, {"SUB 0"},
        {"LOOK 5"}, {"unknown cue kind"} };
    for (u32 i = 0; i < sizeof k / sizeof k[0]; i++) {
        b = d;
        switch (i) {
        case 0: b.len = 0; break;
        case 1: b.len = SEQ_MAX_TICKS + 1; break;
        case 2: b.log_count = b.len + 1; break;
        case 3: b.cue[0].tick = 0; break;
        case 4: b.cue[b.cue_count - 1].tick = b.len + 1; break;
        case 5: b.cue[0].tick = 10; b.cue[1].tick = 5; break;
        case 6: b.cue[0].kind = SEQ_CUE_SUB; b.cue[0].a = 0; break;
        case 7: b.cue[0].kind = SEQ_CUE_LOOK; b.cue[0].a = 5; break;
        default: b.cue[0].kind = (SeqCueKind)9; break;
        }
        bool ok = seq_start(s, b, w, rb);
        char msg[96];
        std::snprintf(msg, sizeof msg, "seq_start refuses %s", k[i].what);
        check(!ok && s.done == 1 && s.tick == 0, msg);
        seq_skip(s, b, w);
        check(s.tick == 0, "seq_skip on a refused sequence does nothing");
    }
    // a cue at LEN fires on the last tick
    b = d;
    if (b.cue_count < SEQ_MAX_CUES) {
        b.cue[b.cue_count].tick = b.len;
        b.cue[b.cue_count].kind = SEQ_CUE_SUB;
        b.cue[b.cue_count].a = 4242;
        b.cue[b.cue_count].b = 0;
        b.cue_count++;
    }
    check(seq_start(s, b, w, rb), "seq_start accepts a cue at LEN");
    seq_skip(s, b, w);
    check(s.done == 1 && s.sub == 4242 && s.cue == b.cue_count,
          "a cue at LEN fires on the last tick");
}

int main() {
    bad_fixtures();

    SeqDef d;
    RoomBin rb;
    good_fixture(&d, &rb);

    golden_seq_v0(d, rb);
    replay_path(d, rb);
    skip_cases(d, rb);
    hash_sensitivity(d, rb);
    start_limits(d, rb);

    std::printf("t-seq checks=%d fails=%d\n", g_checks, g_fail);
    std::printf(g_fail ? "FAIL t-seq\n" : "PASS t-seq\n");
    return g_fail ? 1 : 0;
}