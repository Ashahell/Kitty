// tools/room_parse.cpp — the §8.1 room grammar: EBNF order is fixed
// (header seed par grid spawn { object } exit), field order is fixed, and every
// schema failure carries (file, line, token) as a Guru line. Strict: a room
// that fails schema does not exist [S18 discipline].
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cstdarg>
#include "room_parse.h"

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

static bool is_uint(const char* s, u32* out) {
    if (!s || !*s) return false;
    u32 v = 0;
    for (const char* p = s; *p; p++) {
        if (*p < '0' || *p > '9') return false;
        v = v * 10u + (u32)(*p - '0');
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
    if (!is_uint(buf, x)) return false;
    if (!is_uint(c + 1, y)) return false;
    return true;
}

static bool parse_hex(const char* s, u64* out) {
    if (!s || s[0] != '0' || (s[1] != 'x' && s[1] != 'X') || !s[2]) return false;
    u64 v = 0;
    for (const char* p = s + 2; *p; p++) {
        v <<= 4;
        if (*p >= '0' && *p <= '9') v |= (u64)(*p - '0');
        else if (*p >= 'a' && *p <= 'f') v |= (u64)(*p - 'a' + 10);
        else if (*p >= 'A' && *p <= 'F') v |= (u64)(*p - 'A' + 10);
        else return false;
    }
    *out = v;
    return true;
}

static bool floor_at(const RoomSource& r, u32 x, u32 y) {
    if (x >= r.w || y >= r.h) return false;
    u32 idx = y * GRID_W + x;
    return (r.grid[idx >> 3] & (1u << (idx & 7))) == 0;
}

// §8.1 id production: letter { letter | digit | "_" }. The binary room keeps
// the FNV-1a hash of the name as its u32 id; the file-facing name travels too.
static bool parse_id(const char* s, char* name, size_t n) {
    if (!s || !*s) return false;
    if (!((s[0] >= 'a' && s[0] <= 'z') || (s[0] >= 'A' && s[0] <= 'Z'))) return false;
    for (const char* p = s + 1; *p; p++) {
        bool okc = (*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
                   (*p >= '0' && *p <= '9') || *p == '_';
        if (!okc) return false;
    }
    if (std::strlen(s) >= n) return false;
    std::snprintf(name, n, "%s", s);
    return true;
}

// The gate has a pad of its own: a mutex gate its pedestal (D221), a semaphore gate its exit
// pad (D293), a forkjoin gate a Fork Pad (D294) or a
// keyboard node (D300). They ride in the seal pair, marked by retry: 1, or 2 for the node.
static bool has_pad(const RoomSrcGate& g) {
    return (g.kind == G_MUTEX || g.kind == G_SEMA || g.kind == G_FORKJOIN) && g.retry;
}

static const char* pad_name(u32 kind) {
    return kind == G_SEMA ? "exit pad" : kind == G_FORKJOIN ? "fork pad or keyboard" : "pedestal";
}

static u32 id_hash(const char* s) {
    HashState h;
    h.fnv = FNV_OFFSET;
    fnv1a_bytes(&h, s, std::strlen(s));
    return (u32)(h.fnv ^ (h.fnv >> 32));
}

static bool id_taken(const RoomSource& r, const char* name) {
    for (u32 i = 0; i < r.ent_count; i++) if (std::strcmp(r.ent[i].name, name) == 0) return true;
    for (u32 i = 0; i < r.win_count; i++) if (std::strcmp(r.win[i].name, name) == 0) return true;
    for (u32 i = 0; i < r.req_count; i++) if (std::strcmp(r.req[i].name, name) == 0) return true;
    return false;
}

bool room_parse_file(const char* path, RoomSource* out) {
    g_file = path ? path : "?";
    g_line = 0;
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return fail("cannot open room file");
    RoomSource r;
    std::memset(&r, 0, sizeof r);
    r.has_win = false;

    enum Section { S_NONE, S_GRID, S_OBJECTS } sec = S_NONE;
    char raw[600];
    u32 rows = 0;
    bool ok = true;

    while (ok && std::fgets(raw, sizeof raw, f)) {
        g_line++;
        char* nl = std::strchr(raw, '\n');
        if (nl) *nl = 0;
        char* semi = std::strchr(raw, ';');       // the only comment form
        if (semi) *semi = 0;
        if (sec == S_GRID) {
            // grid rows are raw tile text: exactly w tiles, '#' or '.'. While
            // rows remain, every line is a row; once h rows are in, only
            // ENDGRID (or a blank) may follow — anything else is an extra row.
            size_t n = std::strlen(raw);
            while (n > 0 && (raw[n - 1] == ' ' || raw[n - 1] == '\t' || raw[n - 1] == '\r')) raw[--n] = 0;
            char trimmed[600];
            size_t tn = 0;
            for (size_t i = 0; i <= n; i++) {
                char c = raw[i];
                if (c == ' ' || c == '\t' || c == '\r' || c == 0) continue;
                trimmed[tn++] = c;
            }
            trimmed[tn] = 0;
            if (rows >= r.h) {
                if (tn == 0) continue;
                if (std::strcmp(trimmed, "ENDGRID") == 0) { sec = S_NONE; continue; }
                ok = fail("row count %u != declared %u", rows + 1, r.h);
                break;
            }
            if (n != r.w) { ok = fail("row width %u != declared %u", (u32)n, r.w); break; }
            for (u32 x = 0; x < r.w; x++) {
                char t = raw[x];
                if (t != '#' && t != '.') { ok = fail("illegal tile '%c' in row %u", t, rows); break; }
                if (t == '#') {
                    u32 idx = rows * GRID_W + x;
                    r.grid[idx >> 3] = (u8)(r.grid[idx >> 3] | (1u << (idx & 7)));
                }
            }
            if (!ok) break;
            rows++;
            continue;
        }
        // tokenize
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

        if (std::strcmp(tok[0], "ROOM") == 0) {
            if (sec != S_NONE || r.name[0]) { ok = fail("ROOM must be the first line"); break; }
            if (nt != 5) { ok = fail("ROOM takes id w h era"); break; }
            if (std::strlen(tok[1]) >= sizeof r.name) { ok = fail("room id too long"); break; }
            std::snprintf(r.name, sizeof r.name, "%s", tok[1]);
            if (!is_uint(tok[2], &r.w) || !is_uint(tok[3], &r.h)) { ok = fail("ROOM w/h must be uints"); break; }
            if (r.w < 2 || r.h < 2 || r.w > GRID_W || r.h > GRID_H) {
                ok = fail("room size %ux%u outside 2..%u", r.w, r.h, GRID_W);
                break;
            }
        } else if (std::strcmp(tok[0], "SEED") == 0) {
            if (!r.name[0]) { ok = fail("SEED before ROOM"); break; }
            if (nt != 2 || !parse_hex(tok[1], &r.seed)) { ok = fail("SEED takes 0xHEX"); break; }
        } else if (std::strcmp(tok[0], "PAR") == 0) {
            if (!r.name[0] || r.seed == 0) { ok = fail("PAR before SEED"); break; }
            if (nt != 4) { ok = fail("PAR takes ticks verb-commits clones-max"); break; }
            if (!is_uint(tok[1], &r.par_ticks) || !is_uint(tok[2], &r.par_verbs) ||
                !is_uint(tok[3], &r.par_clones)) { ok = fail("PAR fields must be uints"); break; }
            if (r.par_ticks == 0) { ok = fail("PAR ticks must be > 0"); break; }
            r.par_line = (u32)g_line;
        } else if (std::strcmp(tok[0], "HINT") == 0) {
            // M4n (D283): what the player is told here, words with one space between them.
            if (r.par_ticks == 0 || r.hint[0]) { ok = fail("HINT comes once, between PAR and GRID"); break; }
            if (nt < 2) { ok = fail("HINT takes a text"); break; }
            size_t n = 0;
            for (int i = 1; ok && i < nt; i++) {
                size_t len = std::strlen(tok[i]) + (i > 1 ? 1u : 0u);
                if (nt == 16 || n + len >= sizeof r.hint) { ok = fail("HINT is longer than %u letters", ROOM_HINT_LEN - 1); break; }
                if (i > 1) r.hint[n++] = ' ';
                std::memcpy(r.hint + n, tok[i], std::strlen(tok[i]));
                n += std::strlen(tok[i]);
            }
            for (size_t i = 0; ok && i < n; i++) {
                if (r.hint[i] < ' ' || r.hint[i] > '~') ok = fail("HINT takes plain letters only");
            }
            if (!ok) break;
        } else if (std::strcmp(tok[0], "GRID") == 0) {
            if (!r.name[0] || r.seed == 0 || r.par_ticks == 0) { ok = fail("GRID before PAR"); break; }
            if (nt != 1) { ok = fail("GRID takes no fields"); break; }
            sec = S_GRID;
        } else if (std::strcmp(tok[0], "ENDGRID") == 0) {
            if (sec != S_GRID) { ok = fail("ENDGRID outside GRID"); break; }
            if (rows != r.h) { ok = fail("row count %u != declared %u", rows, r.h); break; }
            sec = S_NONE;
        } else if (std::strcmp(tok[0], "SPAWN") == 0) {
            if (sec != S_NONE || rows != r.h) { ok = fail("SPAWN after GRID only"); break; }
            if (nt != 2 || !parse_pos(tok[1], &r.spawn_x, &r.spawn_y)) { ok = fail("SPAWN takes pos x,y"); }
            else if (r.spawn_x >= r.w || r.spawn_y >= r.h) { ok = fail("SPAWN out of bounds"); }
            else if (!floor_at(r, r.spawn_x, r.spawn_y)) { ok = fail("SPAWN not on floor"); }
            else sec = S_OBJECTS;
        } else if (std::strcmp(tok[0], "DISK") == 0) {
            // D314: the floppy that Frederick looks for.
            if (sec != S_OBJECTS || r.disk) { ok = fail("DISK comes once, after SPAWN"); break; }
            if (nt != 2 || !parse_pos(tok[1], &r.disk_x, &r.disk_y)) { ok = fail("DISK takes pos x,y"); }
            else if (r.disk_x >= r.w || r.disk_y >= r.h || !floor_at(r, r.disk_x, r.disk_y)) { ok = fail("DISK not on floor"); }
            else r.disk = true;
        } else if (std::strcmp(tok[0], "ENTITY") == 0) {
            if (sec != S_OBJECTS) { ok = fail("ENTITY before SPAWN"); break; }
            // ENTITY id kind patrol ax,ay->bx,by speed=s phase=p
            if (nt != 7) { ok = fail("ENTITY takes id kind patrol pos->pos speed= phase="); break; }
            u32 kind;
            if (std::strcmp(tok[2], "nybble") == 0) kind = E_PATROL;
            else if (std::strcmp(tok[2], "block") == 0) kind = E_BLOCK;   // M1 addition to the kind set
            else if (std::strcmp(tok[2], "boss") == 0) kind = E_BOSS;     // D335: speed is its first pace, phase its first rest
            else { ok = fail("unknown entity kind '%s'", tok[2]); break; }
            if (std::strcmp(tok[3], "patrol") != 0) { ok = fail("ENTITY expects 'patrol'"); break; }
            char* arrow = std::strstr(tok[4], "->");
            if (!arrow) { ok = fail("ENTITY patrol expects pos->pos"); break; }
            *arrow = 0;
            u32 ax, ay, bx, by, speed = 0, phase = 0;
            if (!parse_pos(tok[4], &ax, &ay) || !parse_pos(arrow + 2, &bx, &by)) {
                ok = fail("ENTITY patrol endpoints must be pos,pos");
                break;
            }
            if (std::strncmp(tok[5], "speed=", 6) != 0 || !is_uint(tok[5] + 6, &speed) ||
                std::strncmp(tok[6], "phase=", 6) != 0 || !is_uint(tok[6] + 6, &phase)) {
                ok = fail("ENTITY expects speed=uint phase=uint");
                break;
            }
            (void)speed;
            if (r.ent_count >= MAX_ENTITIES) { ok = fail("too many entities"); break; }
            RoomSrcEnt& e = r.ent[r.ent_count];
            if (!parse_id(tok[1], e.name, sizeof e.name)) { ok = fail("ENTITY id is not an id"); break; }
            if (id_taken(r, e.name)) { ok = fail("duplicate object id %s", e.name); break; }
            e.id = id_hash(e.name);
            e.kind = kind;
            e.x = ax; e.y = ay; e.ax = ax; e.ay = ay; e.bx = bx; e.by = by;
            e.phase = phase;
            // speed is ticks per cell; the full A->B->A cycle is twice the
            // sweep distance at that pace. speed=4 is faster than the player.
            u32 dist = bx > ax ? bx - ax : ax - bx;
            u32 disty = by > ay ? by - ay : ay - by;
            if (disty > dist) dist = disty;
            e.period = kind == E_BLOCK ? 1 : kind == E_BOSS ? (speed > 0 ? speed : 1u) : 2u * (dist > 0 ? dist : 1u) * (speed > 0 ? speed : 1u);
            bool inb = ax < r.w && ay < r.h && bx < r.w && by < r.h;
            if (!inb) { ok = fail("ENTITY endpoint out of bounds"); break; }
            if (!floor_at(r, ax, ay) || !floor_at(r, bx, by)) {
                ok = fail("ENTITY endpoint not on floor");
                break;
            }
            r.ent_count++;
        } else if (std::strcmp(tok[0], "GATE") == 0) {
            if (sec != S_OBJECTS) { ok = fail("GATE before SPAWN"); break; }
            if (nt < 4) { ok = fail("GATE takes id type pos= [n=] [flags]"); break; }
            GateKind k;
            if (std::strcmp(tok[2], "semaphore") == 0) k = G_SEMA;
            else if (std::strcmp(tok[2], "mutex") == 0) k = G_MUTEX;
            // M4a (D126): the forkjoin gate. The GateKind and the sim's
            // Step-5 evaluation already exist (rev5 §5.2's "forkjoin joins at
            // the FORK gate"); only the grammar lacked the token, so no room
            // could author one. Additive: r01–r42 compile byte-identically.
            else if (std::strcmp(tok[2], "forkjoin") == 0) k = G_FORKJOIN;
            else if (std::strcmp(tok[2], "requester") == 0) k = G_REQUESTER;
            else { ok = fail("unknown gate type '%s'", tok[2]); break; }
            u32 gx = 0, gy = 0, n = 0, retry = 0, sx = 0, sy = 0;
            u32 px = 0, py = 0;
            bool have_pos = false;
            bool have_ped = false, have_keys = false;
            for (int i = 3; i < nt; i++) {
                if (std::strncmp(tok[i], "pos=", 4) == 0) {
                    if (!parse_pos(tok[i] + 4, &gx, &gy)) { ok = fail("GATE pos must be x,y"); break; }
                    have_pos = true;
                } else if (std::strncmp(tok[i], "n=", 2) == 0) {
                    if (!is_uint(tok[i] + 2, &n)) { ok = fail("GATE n= must be a uint"); break; }
                } else if (std::strcmp(tok[i], "retry") == 0) {
                    // M3u: on a mutex gate the retry flag marks its pedestal
                    // (see below), so a bare retry there is refused.
                    if (k == G_MUTEX) { ok = fail("retry not on a mutex gate"); break; }
                    if (k == G_SEMA) { ok = fail("retry not on a semaphore gate"); break; }
                    if (k == G_FORKJOIN) { ok = fail("retry not on a forkjoin gate"); break; }
                    retry = 1;
                } else if (std::strncmp(tok[i], "cancel-seals=", 13) == 0) {
                    if (!parse_pos(tok[i] + 13, &sx, &sy)) { ok = fail("cancel-seals must be x,y"); break; }
                } else if (std::strncmp(tok[i], "pedestal=", 9) == 0) {
                    // M3u (D221): the Lock Pedestal of a mutex gate (GDD v3
                    // §5.1's MUTEX row) — the cell its lock is claimed and
                    // released from by standing on it and pressing fire.
                    if (k != G_MUTEX) { ok = fail("pedestal= only on a mutex gate"); break; }
                    if (!parse_pos(tok[i] + 9, &px, &py)) { ok = fail("GATE pedestal must be x,y"); break; }
                    have_ped = true;
                    if (px >= r.w || py >= r.h) { ok = fail("pedestal out of bounds"); break; }
                    if (!floor_at(r, px, py)) { ok = fail("pedestal not on floor"); break; }
                } else if (std::strncmp(tok[i], "leave=", 6) == 0) {
                    // D293: the exit pad of a counting semaphore: a thread gives its place
                    // back by stepping onto it.
                    if (k != G_SEMA) { ok = fail("leave= only on a semaphore gate"); break; }
                    if (!parse_pos(tok[i] + 6, &px, &py)) { ok = fail("GATE leave must be x,y"); break; }
                    have_ped = true;
                    if (px >= r.w || py >= r.h) { ok = fail("exit pad out of bounds"); break; }
                    if (!floor_at(r, px, py)) { ok = fail("exit pad not on floor"); break; }
                } else if (std::strncmp(tok[i], "pad=", 4) == 0) {
                    // D294: the Fork Pad: with one in the room, recordings start only there.
                    if (k != G_FORKJOIN) { ok = fail("pad= only on a forkjoin gate"); break; }
                    if (have_ped) { ok = fail("keys= not beside pad="); break; }
                    if (!parse_pos(tok[i] + 4, &px, &py)) { ok = fail("GATE pad must be x,y"); break; }
                    have_ped = true;
                    if (px >= r.w || py >= r.h) { ok = fail("fork pad out of bounds"); break; }
                    if (!floor_at(r, px, py)) { ok = fail("fork pad not on floor"); break; }
                } else if (std::strncmp(tok[i], "keys=", 5) == 0) {
                    // D300: a keyboard node (GDD v3 5.1's FORBID row) for a room with clones.
                    if (k != G_FORKJOIN) { ok = fail("keys= only on a forkjoin gate"); break; }
                    if (have_ped) { ok = fail("keys= not beside pad="); break; }
                    if (!parse_pos(tok[i] + 5, &px, &py)) { ok = fail("GATE keys must be x,y"); break; }
                    have_ped = have_keys = true;
                    if (px >= r.w || py >= r.h) { ok = fail("keyboard out of bounds"); break; }
                    if (!floor_at(r, px, py)) { ok = fail("keyboard not on floor"); break; }
                } else {
                    ok = fail("unknown GATE field '%s'", tok[i]);
                    break;
                }
            }
            if (!ok) break;
            if (!have_pos) { ok = fail("GATE needs pos="); break; }
            if (k == G_FORKJOIN && n > JOIN_COUNT_MAX) { ok = fail("forkjoin n= must be 1 to 4"); break; }   // D281
            if (k == G_SEMA && have_ped && (n == 0 || n > SEMA_COUNT_MAX)) { ok = fail("semaphore n= must be 1 to 4 with leave="); break; }
            if (gx >= r.w || gy >= r.h) { ok = fail("GATE pos out of bounds"); break; }
            if (!floor_at(r, gx, gy)) { ok = fail("GATE pos not on floor"); break; }
            if (r.gate_count + r.req_count >= MAX_GATES + MAX_REQUESTERS) { ok = fail("too many gates"); break; }
            if (k == G_REQUESTER) {
                if (r.req_count >= MAX_REQUESTERS) { ok = fail("too many requesters"); break; }
                RoomSrcReq& q = r.req[r.req_count];
                if (!parse_id(tok[1], q.name, sizeof q.name)) { ok = fail("GATE id is not an id"); break; }
                if (id_taken(r, q.name)) { ok = fail("duplicate object id %s", q.name); break; }
                q.id = id_hash(q.name);
                q.x = gx; q.y = gy;
                q.retry = retry;
                q.seal_x = sx; q.seal_y = sy;
                if (sx >= r.w || sy >= r.h) { ok = fail("cancel-seals out of bounds"); break; }
                r.req_count++;
            } else {
                RoomSrcGate& g = r.gate[r.gate_count];
                if (!parse_id(tok[1], g.name, sizeof g.name)) { ok = fail("GATE id is not an id"); break; }
                if (id_taken(r, g.name)) { ok = fail("duplicate object id %s", g.name); break; }
                g.id = id_hash(g.name);
                g.kind = k;
                g.x = gx; g.y = gy; g.n = n; g.retry = retry;
                g.seal_x = sx; g.seal_y = sy;
                // M3u (D221): the pedestal rides in the gate's seal pair,
                // marked by retry — RoomSrcGate has no pedestal field of its
                // own, and the seal pair is parsed-but-never-compiled on a
                // non-requester gate. A pedestal wins over a cancel-seals on
                // the same gate (cancel-seals is inert there anyway). No
                // existing room puts retry on a mutex gate, so rooms without
                // pedestal= keep compiling byte-identically.
                if (have_ped) { g.retry = have_keys ? 2 : 1; g.seal_x = px; g.seal_y = py; }
                r.gate_count++;
                // The pedestal cell may carry nothing: not any gate (this one
                // included), requester, window or spawn, nor another gate's
                // pedestal. The goal is checked when WIN is parsed — the exit
                // line comes after the object list.
                if (have_ped) {
                    bool taken = false;
                    for (u32 j = 0; j < r.gate_count; j++) {
                        if (r.gate[j].x == px && r.gate[j].y == py) { taken = true; break; }
                    }
                    if (!taken) {
                        for (u32 j = 0; j < r.req_count; j++) {
                            if (r.req[j].x == px && r.req[j].y == py) { taken = true; break; }
                        }
                    }
                    if (!taken) {
                        for (u32 j = 0; j < r.win_count; j++) {
                            if (r.win[j].x == px && r.win[j].y == py) { taken = true; break; }
                        }
                    }
                    if (!taken && r.spawn_x == px && r.spawn_y == py) taken = true;
                    if (!taken) {
                        for (u32 j = 0; j + 1 < r.gate_count; j++) {
                            if (has_pad(r.gate[j]) &&
                                r.gate[j].seal_x == px && r.gate[j].seal_y == py) {
                                taken = true; break;
                            }
                        }
                    }
                    if (taken) ok = fail("%s cell taken", pad_name(k));
                    if (!ok) break;
                }
            }
        } else if (std::strcmp(tok[0], "PANE") == 0) {
            if (sec != S_OBJECTS) { ok = fail("PANE before SPAWN"); break; }
            if (nt != 5) { ok = fail("PANE takes id pos= depth="); break; }
            u32 px, py, depth;
            if (std::strncmp(tok[2], "pos=", 4) != 0 || !parse_pos(tok[2] + 4, &px, &py)) {
                ok = fail("PANE expects pos=x,y");
                break;
            }
            if (std::strcmp(tok[3], "depth=") != 0) { ok = fail("PANE expects depth="); break; }
            if (std::strcmp(tok[4], "front") == 0) depth = 2;
            else if (std::strcmp(tok[4], "mid") == 0) depth = 1;
            else if (std::strcmp(tok[4], "back") == 0) depth = 0;
            else { ok = fail("unknown depth '%s'", tok[4]); break; }
            if (px >= r.w || py >= r.h) { ok = fail("PANE pos out of bounds"); break; }
            if (!floor_at(r, px, py)) { ok = fail("PANE pos not on floor"); break; }
            if (r.win_count >= MAX_WINDOWS) { ok = fail("too many panes"); break; }
            RoomSrcWin& pw = r.win[r.win_count];
            if (!parse_id(tok[1], pw.name, sizeof pw.name)) { ok = fail("PANE id is not an id"); break; }
            if (id_taken(r, pw.name)) { ok = fail("duplicate object id %s", pw.name); break; }
            pw.id = id_hash(pw.name);
            pw.x = px; pw.y = py; pw.depth = depth;
            r.win_count++;
        } else if (std::strcmp(tok[0], "WIN") == 0) {
            if (sec != S_OBJECTS) { ok = fail("WIN before SPAWN"); break; }
            if (nt != 3 || std::strcmp(tok[1], "exit") != 0 || std::strncmp(tok[2], "pos=", 4) != 0) {
                ok = fail("WIN takes 'exit' pos=x,y");
                break;
            }
            if (!parse_pos(tok[2] + 4, &r.goal_x, &r.goal_y)) { ok = fail("WIN pos must be x,y"); break; }
            if (r.goal_x >= r.w || r.goal_y >= r.h) { ok = fail("WIN pos out of bounds"); break; }
            if (!floor_at(r, r.goal_x, r.goal_y)) { ok = fail("WIN pos not on floor"); break; }
            // M3u (D221): a pedestal may not sit on the goal — the goal is
            // known only now, after the object list.
            for (u32 j = 0; j < r.gate_count; j++) {
                if (has_pad(r.gate[j]) &&
                    r.gate[j].seal_x == r.goal_x && r.gate[j].seal_y == r.goal_y) {
                    ok = fail("%s cell taken", pad_name(r.gate[j].kind));
                    break;
                }
            }
            if (!ok) break;
            r.has_win = true;
            sec = S_NONE;                     // exit ends the object list
        } else {
            ok = fail("unknown keyword '%s'", tok[0]);
            break;
        }
    }
    std::fclose(f);
    if (!ok) return false;
    if (!r.has_win) return fail("missing WIN exit");
    // M3u (D221): the checks at each GATE line see only the objects declared
    // before it; this pass also catches a gate, requester or pane declared
    // after the pedestal on its cell.
    for (u32 i = 0; i < r.gate_count; i++) {
        const RoomSrcGate& pg = r.gate[i];
        if (!has_pad(pg)) continue;
        u32 px = pg.seal_x, py = pg.seal_y;
        for (u32 j = 0; j < r.gate_count; j++) {
            if (r.gate[j].x == px && r.gate[j].y == py) return fail("%s cell taken", pad_name(pg.kind));
            if (j != i && has_pad(r.gate[j]) &&
                r.gate[j].seal_x == px && r.gate[j].seal_y == py) return fail("%s cell taken", pad_name(pg.kind));
        }
        for (u32 j = 0; j < r.req_count; j++)
            if (r.req[j].x == px && r.req[j].y == py) return fail("%s cell taken", pad_name(pg.kind));
        for (u32 j = 0; j < r.win_count; j++)
            if (r.win[j].x == px && r.win[j].y == py) return fail("%s cell taken", pad_name(pg.kind));
    }
    if (!floor_at(r, r.goal_x, r.goal_y)) return fail("WIN pos not on floor");
    *out = r;
    return true;
}

void room_compile(const RoomSource& src, RoomBin* out, u16 room_id) {
    RoomBin rb;
    std::memset(&rb, 0, sizeof rb);
    rb.magic = ROOMBIN_MAGIC;
    rb.version = ROOMBIN_VERSION;
    rb.bytes = (u32)sizeof(RoomBin);
    rb.w = (u16)src.w;
    rb.h = (u16)src.h;
    rb.room_id = room_id;
    rb.seed = (u32)src.seed;
    rb.par = src.par_ticks;
    rb.par_verbs = (u16)src.par_verbs;
    rb.par_clones = (u16)src.par_clones;
    rb.spawn_x = (u16)src.spawn_x;
    rb.spawn_y = (u16)src.spawn_y;
    rb.goal_x = (u16)src.goal_x;
    rb.goal_y = (u16)src.goal_y;
    std::memcpy(rb.grid, src.grid, GRID_BYTES);
    rb.ent_count = (u16)src.ent_count;
    for (u32 i = 0; i < src.ent_count; i++) {
        rb.ent[i].id = (u16)src.ent[i].id;
        rb.ent[i].kind = (u16)src.ent[i].kind;
        rb.ent[i].x = (u16)src.ent[i].x;
        rb.ent[i].y = (u16)src.ent[i].y;
        rb.ent[i].ax = (u16)src.ent[i].ax;
        rb.ent[i].ay = (u16)src.ent[i].ay;
        rb.ent[i].bx = (u16)src.ent[i].bx;
        rb.ent[i].by = (u16)src.ent[i].by;
        rb.ent[i].phase = (u16)src.ent[i].phase;
        rb.ent[i].period = (u16)src.ent[i].period;
    }
    rb.gate_count = (u16)src.gate_count;
    for (u32 i = 0; i < src.gate_count; i++) {
        rb.gate[i].kind = (u16)src.gate[i].kind;
        rb.gate[i].x = (u16)src.gate[i].x;
        rb.gate[i].y = (u16)src.gate[i].y;
        rb.gate[i].n = (u16)src.gate[i].n;
        // M3u (D221): a mutex gate with a pedestal carries it in the gate's
        // pad fields (pad0 = x, pad1 = y, pad2 = 1). Rooms without pedestal=
        // keep pad0..pad3 = 0 and compile byte-identically.
        if (has_pad(src.gate[i])) {   // D293, D294: the other pads the same way
            rb.gate[i].pad0 = (u16)src.gate[i].seal_x;
            rb.gate[i].pad1 = (u16)src.gate[i].seal_y;
            rb.gate[i].pad2 = (u16)src.gate[i].retry;
        }
    }
    rb.win_count = (u16)src.win_count;
    for (u32 i = 0; i < src.win_count; i++) {
        rb.win[i].id = (u16)src.win[i].id;
        rb.win[i].x = (u16)src.win[i].x;
        rb.win[i].y = (u16)src.win[i].y;
        rb.win[i].depth = (u16)src.win[i].depth;
    }
    rb.req_count = (u16)src.req_count;
    for (u32 i = 0; i < src.req_count; i++) {
        rb.req[i].id = (u16)src.req[i].id;
        rb.req[i].x = (u16)src.req[i].x;
        rb.req[i].y = (u16)src.req[i].y;
        rb.req[i].seal_x = (u16)src.req[i].seal_x;
        rb.req[i].seal_y = (u16)src.req[i].seal_y;
        rb.req[i].flags = (u16)(src.req[i].retry ? 1u : 0u);
    }
    rb.crc32c = crc32c_update(0, (const u8*)&rb + 16, sizeof(RoomBin) - 16);
    *out = rb;
}

// M4e (D249): the chapter grammar — CHAPTER name first and once (the id
// rule above), then ROOM path, 1 to 32 times. `;` starts a comment and
// blank lines are skipped. A refusal carries the Guru line and leaves *out
// alone; the definition is built in a static copy, not on the stack
// (ChapterDef is 3 KB and the AROS stack is small).
bool chapter_parse_file(const char* path, ChapterDef* out) {
    g_file = path ? path : "?";
    g_line = 0;
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return fail("cannot open chapter file");
    static ChapterDef r;
    std::memset(&r, 0, sizeof r);
    bool ok = true;
    bool seen = false;
    char raw[128];
    while (ok && std::fgets(raw, sizeof raw, f)) {
        g_line++;
        size_t n = std::strlen(raw);
        if (n + 1 >= sizeof raw && raw[n - 1] != '\n') {
            // The buffer filled without a newline: the line is longer than
            // it unless it ends exactly here (no trailing newline at EOF).
            int c = std::fgetc(f);
            if (c != '\n' && c != EOF) { ok = fail("line too long"); break; }
        }
        char* nl = std::strchr(raw, '\n');
        if (nl) *nl = 0;
        char* semi = std::strchr(raw, ';');       // the only comment form
        if (semi) *semi = 0;
        // tokenize (the room parser's shape)
        char* tok[8];
        int nt = 0;
        char* p = raw;
        while (*p && nt < 8) {
            while (*p == ' ' || *p == '\t' || *p == '\r') p++;
            if (!*p) break;
            tok[nt++] = p;
            while (*p && *p != ' ' && *p != '\t' && *p != '\r') p++;
            if (*p) *p++ = 0;
        }
        if (nt == 0) continue;
        if (std::strcmp(tok[0], "CHAPTER") == 0) {
            if (seen) { ok = fail("second CHAPTER"); break; }
            seen = true;
            if (nt != 2) { ok = fail("CHAPTER takes name"); break; }
            if (!parse_id(tok[1], r.name, sizeof r.name)) {
                ok = fail("CHAPTER name is not an id");
                break;
            }
        } else if (std::strcmp(tok[0], "ROOM") == 0) {
            if (!seen) { ok = fail("ROOM before CHAPTER"); break; }
            if (nt != 2) { ok = fail("ROOM takes path"); break; }
            if (r.count >= CHAPTER_MAX_ROOMS) { ok = fail("too many rooms"); break; }
            if (std::strlen(tok[1]) >= CHAPTER_PATH_LEN) {
                ok = fail("room path too long");
                break;
            }
            std::snprintf(r.room[r.count++], CHAPTER_PATH_LEN, "%s", tok[1]);
        } else if (std::strcmp(tok[0], "CLICKS") == 0) {     // D362
            if (!seen) { ok = fail("CLICKS before CHAPTER"); break; }
            if (nt != 2 || tok[1][0] < '1' || tok[1][0] > '9' || tok[1][1]) { ok = fail("CLICKS takes a level, 1 to 9"); break; }
            if (r.count >= CHAPTER_MAX_ROOMS) { ok = fail("too many rooms"); break; }
            std::snprintf(r.room[r.count++], CHAPTER_PATH_LEN, "clicks:%c", tok[1][0]);
        } else if (std::strcmp(tok[0], "FLAGS") == 0) {
            if (!seen || r.count) { ok = fail("FLAGS comes after CHAPTER, before its rooms"); break; }
            if (nt != 2 || tok[1][0] < '1' || tok[1][0] > '9' || tok[1][1]) { ok = fail("FLAGS takes 1 to 9"); break; }
            r.first = (u32)(tok[1][0] - '0');
        } else {
            ok = fail("unknown word '%s'", tok[0]);
            break;
        }
    }
    std::fclose(f);
    if (!ok) return false;
    if (r.count == 0) return fail("chapter has no rooms");
    *out = r;
    return true;
}

// M4f (D253): which progress flag a room's win sets. Only the names ch1 to
// ch5, exactly those, carry flags; a room past 11 — or one the chapter does
// not have — is played but not remembered.
int chapter_bit(const ChapterDef& c, u32 room) {
    if (std::strlen(c.name) != 3 || c.name[0] != 'c' || c.name[1] != 'h') return -1;
    int ch = c.name[2] - '0';
    if (ch < 1 || ch > 5) return -1;
    if (c.first + room > 11 || room >= c.count) return -1;
    return (ch - 1) * 12 + (int)(c.first + room);
}

// M4f (D253): the room a chapter resumes at — the first whose flag is not
// set. A room before it without a flag bit ends the chapter's memory: the
// resume is 0, as it is when every room is won.
u32 chapter_resume(const ChapterDef& c, u64 flags) {
    for (u32 i = 0; i < c.count; i++) {
        int bit = chapter_bit(c, i);
        if (bit < 0) return 0;
        if (!((flags >> bit) & 1ull)) return i;
    }
    return 0;
}

u32 chapter_won(const ChapterDef& c, u64 flags) {
    u32 n = 0;
    for (u32 i = 0; i < c.count; i++) {
        int bit = chapter_bit(c, i);
        if (bit >= 0 && ((flags >> bit) & 1ull)) n++;
    }
    return n;
}

u32 chapter_clicks(const ChapterDef& c, u32 room) {
    return room < c.count && std::strncmp(c.room[room], "clicks:", 7) == 0 ? (u32)(c.room[room][7] - '0') : 0u;
}
