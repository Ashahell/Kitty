// tools/seq_parse.cpp — the .kseq grammar (M3e D140), one item per line, `;`
// starts a comment, strict: a sequence that fails schema does not exist [S18
// discipline], in room_parse's style. Grammar (fixed order, like the room
// grammar's):
//
//   SEQ <name>
//   ROOM <path>                                  ; an ordinary room file
//   LOG <path>                                   ; Kitty's input: 2 B/tick pairs
//   LEN <ticks>                                  ; 1..3000
//   CUE <tick> SUB <id>                          ; show subtitle id 1..65535
//   CUE <tick> CLEAR                             ; hide the subtitle
//   CUE <tick> CAM <x>,<y>                       ; camera focus cell, in the room
//   CUE <tick> LOOK <level>                      ; look level 1..4
//
// The room is compiled with room_compile_file; the log is read whole (its
// pairs and reserved bits are checked here, so the runtime never opens a game
// file). Ticks past the log's end are idle input {0,0} — the player's rule,
// not the log's.
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include "seq_parse.h"
#include "room_parse.h"
#include "solve.h"

static const char* g_file = "?";
static int g_line = 0;

static bool fail(const char* fmt, ...) {
    std::fprintf(stderr, "Software Failure. %s:%d: ", g_file, g_line);
    va_list ap;
    va_start(ap, fmt);
    std::vfprintf(stderr, fmt, ap);
    va_end(ap);
    std::fprintf(stderr, "\n");
    return false;
}

// A uint that also proves it does not exceed `max` while it is still being
// read (an overflowing digit run fails instead of wrapping).
static bool is_uint_max(const char* s, u32* out, u32 max) {
    if (!s || !*s) return false;
    u32 v = 0;
    for (const char* p = s; *p; p++) {
        if (*p < '0' || *p > '9') return false;
        u32 d = (u32)(*p - '0');
        if (v > (max - d) / 10u) return false;
        v = v * 10u + d;
    }
    *out = v;
    return true;
}

static bool parse_pos(const char* s, u32* x, u32* y) {
    const char* c = std::strchr(s, ',');
    if (!c) return false;
    char buf[32];
    size_t n = (size_t)(c - s);
    if (n >= sizeof buf) return false;
    std::memcpy(buf, s, n);
    buf[n] = 0;
    if (!is_uint_max(buf, x, 0xFFFFFFFFu)) return false;
    if (!is_uint_max(c + 1, y, 0xFFFFFFFFu)) return false;
    return true;
}

bool seq_parse_file(const char* path, SeqDef* out) {
    g_file = path ? path : "?";
    g_line = 0;
    if (out) std::memset(out, 0, sizeof *out);
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return fail("cannot open sequence file");
    SeqDef d;
    std::memset(&d, 0, sizeof d);
    bool have_seq = false, have_room = false, have_log = false, have_len = false;
    RoomBin rb;
    std::memset(&rb, 0, sizeof rb);
    bool ok = true;

    char raw[600];
    while (ok && std::fgets(raw, sizeof raw, f)) {
        g_line++;
        char* nl = std::strchr(raw, '\n');
        if (nl) *nl = 0;
        char* semi = std::strchr(raw, ';');       // the only comment form
        if (semi) *semi = 0;
        char* tok[16];
        int nt = 0;
        char* p = raw;
        while (*p && nt < 16) {
            while (*p == ' ' || *p == '\t' || *p == '\r') p++;
            if (!*p) break;
            tok[nt++] = p;
            while (*p && *p != ' ' && *p != '\t' && *p != '\r') p++;
            if (*p) *p++ = 0;
        }
        if (nt == 0) continue;

        if (std::strcmp(tok[0], "SEQ") == 0) {
            if (have_seq || have_room || have_log || have_len || d.cue_count) {
                ok = fail("SEQ must be the first line");
                break;
            }
            if (nt != 2) { ok = fail("SEQ takes a name"); break; }
            if (std::strlen(tok[1]) >= sizeof d.name) { ok = fail("sequence name too long"); break; }
            std::snprintf(d.name, sizeof d.name, "%s", tok[1]);
            have_seq = true;
        } else if (std::strcmp(tok[0], "ROOM") == 0) {
            if (!have_seq) { ok = fail("SEQ must be the first line"); break; }
            if (have_room) { ok = fail("second ROOM line"); break; }
            if (nt != 2) { ok = fail("ROOM takes a path"); break; }
            if (std::strlen(tok[1]) >= sizeof d.room) { ok = fail("room path too long"); break; }
            if (!room_compile_file(tok[1], &rb, 0)) { ok = false; break; }  // its Guru line stands
            std::snprintf(d.room, sizeof d.room, "%s", tok[1]);
            have_room = true;
        } else if (std::strcmp(tok[0], "LOG") == 0) {
            if (!have_seq) { ok = fail("SEQ must be the first line"); break; }
            if (!have_room) { ok = fail("LOG before ROOM"); break; }
            if (have_log) { ok = fail("second LOG line"); break; }
            if (nt != 2) { ok = fail("LOG takes a path"); break; }
            // The log is the kitty-hash default form: 2 B/tick (dir, fire)
            // pairs, reserved bits zero, read whole into the definition.
            std::FILE* lf = std::fopen(tok[1], "rb");
            if (!lf) { ok = fail("cannot read log file"); break; }
            u32 n = 0;
            for (;;) {
                u8 pair[2];
                size_t got = std::fread(pair, 1, 2, lf);
                if (got == 0) break;
                if (got != 2) { ok = fail("log is not 2 B/tick pairs"); break; }
                if (n >= SEQ_MAX_TICKS) { ok = fail("log above 3000 ticks"); break; }
                if ((pair[0] & 0xF0u) || (pair[1] & 0xFEu)) {
                    ok = fail("reserved bit set at tick %u", n);
                    break;
                }
                d.log[n].dir = pair[0];
                d.log[n].fire = pair[1];
                n++;
            }
            std::fclose(lf);
            if (!ok) break;
            d.log_count = n;
            have_log = true;
        } else if (std::strcmp(tok[0], "LEN") == 0) {
            if (!have_seq) { ok = fail("SEQ must be the first line"); break; }
            if (!have_log) { ok = fail("LEN before LOG"); break; }
            if (have_len) { ok = fail("second LEN line"); break; }
            if (nt != 2) { ok = fail("LEN takes ticks"); break; }
            u32 len = 0;
            if (!is_uint_max(tok[1], &len, 0xFFFFFFFFu)) { ok = fail("LEN takes ticks"); break; }
            if (len > SEQ_MAX_TICKS) { ok = fail("LEN above 3000"); break; }
            if (len == 0) { ok = fail("LEN is 0"); break; }
            if (d.log_count > len) { ok = fail("log is longer than LEN"); break; }
            d.len = len;
            have_len = true;
        } else if (std::strcmp(tok[0], "CUE") == 0) {
            if (!have_seq) { ok = fail("SEQ must be the first line"); break; }
            if (!have_len) { ok = fail("CUE before LEN"); break; }
            if (nt < 3) { ok = fail("CUE takes tick kind [args]"); break; }
            u32 ct = 0;
            if (!is_uint_max(tok[1], &ct, 0xFFFFFFFFu)) { ok = fail("CUE takes tick kind [args]"); break; }
            if (ct == 0) { ok = fail("cue tick 0"); break; }
            if (ct > d.len) { ok = fail("cue tick above LEN"); break; }
            if (d.cue_count && ct < d.cue[d.cue_count - 1].tick) { ok = fail("cue ticks go down"); break; }
            if (d.cue_count >= SEQ_MAX_CUES) { ok = fail("a 65th cue (SEQ_MAX_CUES)"); break; }
            SeqCue& c = d.cue[d.cue_count];
            c.tick = ct;
            c.a = 0;
            c.b = 0;
            if (std::strcmp(tok[2], "SUB") == 0) {
                if (nt != 4) { ok = fail("SUB takes an id"); break; }
                u32 id = 0;
                if (!is_uint_max(tok[3], &id, 0xFFFFFFFFu)) { ok = fail("SUB takes an id"); break; }
                if (id > 65535u) { ok = fail("SUB above 65535"); break; }
                if (id == 0) { ok = fail("SUB 0"); break; }
                c.kind = SEQ_CUE_SUB;
                c.a = id;
            } else if (std::strcmp(tok[2], "CLEAR") == 0) {
                if (nt != 3) { ok = fail("CLEAR takes no fields"); break; }
                c.kind = SEQ_CUE_CLEAR;
            } else if (std::strcmp(tok[2], "CAM") == 0) {
                if (nt != 4) { ok = fail("CAM takes pos x,y"); break; }
                u32 cx, cy;
                if (!parse_pos(tok[3], &cx, &cy)) { ok = fail("CAM takes pos x,y"); break; }
                if (cx >= rb.w || cy >= rb.h) { ok = fail("CAM cell outside the room"); break; }
                c.kind = SEQ_CUE_CAM;
                c.a = cx;
                c.b = cy;
            } else if (std::strcmp(tok[2], "LOOK") == 0) {
                if (nt != 4) { ok = fail("LOOK takes a level"); break; }
                u32 lv = 0;
                if (!is_uint_max(tok[3], &lv, 0xFFFFFFFFu)) { ok = fail("LOOK takes a level"); break; }
                if (lv < 1u || lv > 4u) { ok = fail("LOOK outside 1..4"); break; }
                c.kind = SEQ_CUE_LOOK;
                c.a = lv;
            } else {
                ok = fail("unknown cue kind '%s'", tok[2]);
                break;
            }
            d.cue_count++;
        } else {
            ok = fail("unknown keyword '%s'", tok[0]);
            break;
        }
    }
    std::fclose(f);
    if (!ok) return false;
    if (!have_seq) return fail("missing SEQ");
    if (!have_room) return fail("missing ROOM");
    if (!have_log) return fail("missing LOG");
    if (!have_len) return fail("missing LEN");
    *out = d;
    return true;
}