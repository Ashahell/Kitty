// tools/hub_parse.cpp — the .hub grammar (M3d D135), one item per line, `;`
// starts a comment, strict: a hub that fails schema does not exist [S18
// discipline], in room_parse's style. Grammar:
//
//   HUB <name>
//   ROOM <path>                                  ; an ordinary room file
//   PLACE <name> <x>,<y>                         ; 1..4, in file order
//   NYBBLE <id> <x>,<y> route=<place>:<dwell>[,<place>:<dwell>]...
//
// Places a route names must already be declared (file order, like the room
// grammar's fixed field order). The room is compiled with room_compile_file.
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include "hub_parse.h"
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

// The §8.1 id production, and the binary room's u32 id (the FNV-1a 32 of the
// name, as room objects use): the same rule for hub places and residents.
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

static u32 id_hash(const char* s) {
    HashState h;
    h.fnv = FNV_OFFSET;
    fnv1a_bytes(&h, s, std::strlen(s));
    return (u32)(h.fnv ^ (h.fnv >> 32));
}

// The compiled room's grid: same 128-wide bit layout as World.grid.
static bool floor_at(const RoomBin& rb, u32 x, u32 y) {
    if (x >= rb.w || y >= rb.h) return false;
    u32 idx = y * GRID_W + x;
    return (rb.grid[idx >> 3] & (1u << (idx & 7))) == 0;
}

static int find_place(const HubDef& d, const char* name) {
    for (u32 i = 0; i < d.place_count; i++)
        if (std::strcmp(d.place[i].name, name) == 0) return (int)i;
    return -1;
}

static bool place_taken(const HubDef& d, const char* name) {
    return find_place(d, name) >= 0;
}

static bool resident_taken(const HubDef& d, const char* name) {
    for (u32 i = 0; i < d.res_count; i++)
        if (std::strcmp(d.res[i].name, name) == 0) return true;
    return false;
}

bool hub_parse_file(const char* path, HubDef* out) {
    g_file = path ? path : "?";
    g_line = 0;
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return fail("cannot open hub file");
    HubDef d;
    std::memset(&d, 0, sizeof d);
    bool have_hub = false, have_room = false, in_map = false;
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

        // D317: the rows of the map, each cell open or closed as in the room.
        if (in_map) {
            if (std::strcmp(tok[0], "ENDMAP") == 0) {
                if (d.map_h != rb.h) { ok = fail("the map has %u rows, the room %u", d.map_h, rb.h); break; }
                in_map = false;
                continue;
            }
            if (nt != 1 || std::strlen(tok[0]) != rb.w) { ok = fail("a map row is not %u wide", rb.w); break; }
            if (d.map_h >= rb.h) { ok = fail("too many map rows"); break; }
            for (u32 x = 0; ok && x < rb.w; x++) {
                char c = tok[0][x];
                if (!std::strchr(".:=,*THL-~F", c) && !(c >= 'a' && c <= 'z')) ok = fail("unknown map letter '%c'", c);
                else if (hub_open(c) != floor_at(rb, x, d.map_h)) ok = fail("the map and the room differ at %u,%u", x, d.map_h);
                else if (c == 'F' && (d.fred_x || !x)) ok = fail("one Frederick, not in column 0");
                else if (c == 'F') { d.fred_x = x; d.fred_y = d.map_h; }
                d.map[d.map_h][x] = c;
            }
            d.map_h++;
            continue;
        }

        if (std::strcmp(tok[0], "HUB") == 0) {
            if (have_hub || have_room || d.place_count || d.res_count) {
                ok = fail("HUB must be the first line");
                break;
            }
            if (nt != 2) { ok = fail("HUB takes a name"); break; }
            if (std::strlen(tok[1]) >= sizeof d.name) { ok = fail("hub name too long"); break; }
            std::snprintf(d.name, sizeof d.name, "%s", tok[1]);
            have_hub = true;
        } else if (std::strcmp(tok[0], "ROOM") == 0) {
            if (!have_hub) { ok = fail("HUB must be the first line"); break; }
            if (have_room) { ok = fail("second ROOM line"); break; }
            if (nt != 2) { ok = fail("ROOM takes a path"); break; }
            if (std::strlen(tok[1]) >= sizeof d.room) { ok = fail("room path too long"); break; }
            if (!room_compile_file(tok[1], &rb, 0)) { ok = false; break; }  // its Guru line stands
            std::snprintf(d.room, sizeof d.room, "%s", tok[1]);
            have_room = true;
        } else if (std::strcmp(tok[0], "MAP") == 0) {
            if (!have_room || d.map_w) { ok = fail("MAP comes once, after ROOM"); break; }
            if (nt != 1) { ok = fail("MAP takes nothing"); break; }
            if (rb.w > HUB_MAP_W || rb.h > HUB_MAP_H) { ok = fail("the room is too large for a map"); break; }
            d.map_w = rb.w;
            in_map = true;
        } else if (std::strcmp(tok[0], "PLACE") == 0) {
            if (!have_room) { ok = fail("PLACE before ROOM"); break; }
            if (nt != 3) { ok = fail("PLACE takes name x,y"); break; }
            if (d.place_count >= HUB_MAX_PLACES) { ok = fail("a 6th place (FF_MAX_FIELDS)"); break; }
            HubPlace& pl = d.place[d.place_count];
            if (!parse_id(tok[1], pl.name, sizeof pl.name)) { ok = fail("PLACE name is not an id"); break; }
            if (place_taken(d, pl.name)) { ok = fail("duplicate place name %s", pl.name); break; }
            u32 px, py;
            if (!parse_pos(tok[2], &px, &py)) { ok = fail("PLACE takes pos x,y"); break; }
            if (px >= rb.w || py >= rb.h) { ok = fail("PLACE out of bounds"); break; }
            if (!floor_at(rb, px, py)) { ok = fail("PLACE on a wall"); break; }
            pl.x = px;
            pl.y = py;
            d.place_count++;
        } else if (std::strcmp(tok[0], "NYBBLE") == 0) {
            if (!have_room) { ok = fail("NYBBLE before ROOM"); break; }
            if (nt != 4) { ok = fail("NYBBLE takes id x,y route=..."); break; }
            if (d.res_count >= HUB_MAX_RESIDENTS) { ok = fail("a 17th resident (HUB_MAX_RESIDENTS)"); break; }
            HubResidentDef& r = d.res[d.res_count];
            if (!parse_id(tok[1], r.name, sizeof r.name)) { ok = fail("NYBBLE id is not an id"); break; }
            if (resident_taken(d, r.name)) { ok = fail("duplicate resident id %s", r.name); break; }
            u32 nx, ny;
            if (!parse_pos(tok[2], &nx, &ny)) { ok = fail("NYBBLE takes pos x,y"); break; }
            if (nx >= rb.w || ny >= rb.h) { ok = fail("NYBBLE out of bounds"); break; }
            if (!floor_at(rb, nx, ny)) { ok = fail("NYBBLE on a wall"); break; }
            if (std::strncmp(tok[3], "route=", 6) != 0) { ok = fail("NYBBLE expects route="); break; }
            r.id = id_hash(r.name);
            r.x = nx;
            r.y = ny;
            r.stops = 0;
            const char* p = tok[3] + 6;
            while (*p) {
                char pname[HUB_NAME_LEN];
                u32 n = 0;
                while (*p && *p != ':' && *p != ',') {
                    if (n + 1 < sizeof pname) pname[n++] = *p;
                    p++;
                }
                pname[n] = 0;
                if (*p != ':') { ok = fail("route stop needs place:dwell"); break; }
                p++;
                u32 dwell = 0;
                while (*p >= '0' && *p <= '9') {
                    if (dwell <= HUB_MAX_DWELL) dwell = dwell * 10u + (u32)(*p - '0');  // capped
                    p++;
                }
                if (dwell > HUB_MAX_DWELL) { ok = fail("dwell above %u", HUB_MAX_DWELL); break; }
                if (r.stops >= HUB_MAX_STOPS) { ok = fail("more than 8 stops"); break; }
                int slot = find_place(d, pname);
                if (slot < 0) { ok = fail("route names an unknown place '%s'", pname); break; }
                if (dwell == 0) { ok = fail("dwell 0"); break; }
                r.stop[r.stops].place = (u32)slot;
                r.stop[r.stops].dwell = dwell;
                r.stops++;
                if (*p == ',') {
                    p++;
                    if (!*p) { ok = fail("route ends with ','"); break; }
                    continue;
                }
                if (*p) { ok = fail("unknown route token '%s'", p); break; }
                break;
            }
            if (!ok) break;
            if (r.stops == 0) { ok = fail("route needs at least one stop"); break; }
            d.res_count++;
        } else {
            ok = fail("unknown keyword '%s'", tok[0]);
            break;
        }
    }
    std::fclose(f);
    if (!ok) return false;
    if (!have_hub) return fail("missing HUB");
    if (!have_room) return fail("missing ROOM");
    if (in_map) return fail("missing ENDMAP");
    if (d.place_count == 0) return fail("no PLACE line");
    if (d.res_count == 0) return fail("no NYBBLE line");
    *out = d;
    return true;
}