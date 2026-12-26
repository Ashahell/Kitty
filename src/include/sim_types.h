#pragma once
#include <cstdint>
#include <cstddef>
#include "platform.h"

// sim_types.h — §3.1 types for the deterministic core (sim/, snapshot/, input/, level/).
// Integer and Q16.16 only: no floats, no libm, no STL, no exceptions [C06/C29].
// M1 lands these five interfaces; render/ and audio/ keep their own headers.

using Fixed = int32_t;   // Q16.16
using i32 = int32_t;
using i64 = int64_t;
using TickId = u32;
using Arg = u8;
// The file-read buffer lives here now (it was §3.2/modules.h in the design):
// sim/serialize needs the complete type, and sim/ must not include render's
// header to get it. One definition, shared by every module.
struct Buf { u8* data; size_t n; size_t cap; };
using ByteBuf = Buf;

// ---------------------------------------------------------------------------
// Q16.16 (§5.1): widened math only, saturating, flags out-of-band.
// qmul rounds toward -inf (>> on negative int64 is arithmetic floor in C++20);
// qdiv truncates toward zero. Both pinned by t-sim on the four sign quadrants.
// ---------------------------------------------------------------------------
constexpr u32 SIM_OVF  = 1u << 0;
constexpr u32 SIM_DIV0 = 1u << 1;

inline Fixed qmul(Fixed a, Fixed b, u32* flags) {
    int64_t r = (int64_t)a * (int64_t)b;
    int64_t res = r >> 16;
    if (res > INT32_MAX) { if (flags) *flags |= SIM_OVF; return INT32_MAX; }
    if (res < INT32_MIN) { if (flags) *flags |= SIM_OVF; return INT32_MIN; }
    return (Fixed)res;
}

inline Fixed qdiv(Fixed a, Fixed b, u32* flags) {
    if (b == 0) {
        if (flags) *flags |= SIM_DIV0;
        if (a == 0) return 0;
        return (a >= 0) ? INT32_MAX : INT32_MIN;
    }
    int64_t r = ((int64_t)a << 16) / (int64_t)b;
    if (r > INT32_MAX) { if (flags) *flags |= SIM_OVF; return INT32_MAX; }
    if (r < INT32_MIN) { if (flags) *flags |= SIM_OVF; return INT32_MIN; }
    return (Fixed)r;
}

// ---------------------------------------------------------------------------
// Fixed capacities (§5.5 field list; every total is asserted below).
// ---------------------------------------------------------------------------
constexpr u32 GRID_W = 128;
constexpr u32 GRID_H = 128;
constexpr u32 GRID_BYTES = (GRID_W * GRID_H) / 8;   // 2048
constexpr u32 TICKS_PER_CELL = 8;                   // player speed: 6.25 cells/s
constexpr u32 MAX_ENTITIES  = 64;
constexpr u32 MAX_CLONES    = 16;
constexpr u32 MAX_WINDOWS   = 8;
constexpr u32 MAX_REQUESTERS = 8;
constexpr u32 MAX_GATES     = 8;
constexpr u32 MAX_PADS      = 32;
constexpr u32 JOIN_COUNT_MAX = 4;                    // clones a forkjoin gate can ask for (D281)
constexpr u32 SEMA_COUNT_MAX = 4;                    // places of a gate with an exit pad (D293)
constexpr u32 RING_KEYFRAMES = 19;                  // ceil(450/25)+1
constexpr u32 KEYFRAME_PERIOD = 25;                 // 0.5 s
constexpr u32 REWIND_TICKS  = 450;                  // 9 s [S1 NINE LIVES]
constexpr u32 FORK_TICKS    = 500;                  // v2 caps a FORK recording at 10 s
constexpr u32 PIE_HOLD_TICKS = 25;                  // 0.5 s hold = pie menu
constexpr u32 STARVE_MAX    = 2500;                 // greybox: FORBID held this long starves
constexpr u32 JUMP_TICKS    = 16;                   // greybox: one airborne obstacle hop
constexpr u32 SIM_LOG_TICKS = 512;                  // per-tick input log capacity (>= 450 + period)
constexpr u32 SIM_RECORDS   = 64;                   // sparse TickRecord ring capacity

// World size (§5.5). The snapshot budget is stated once, from these numbers:
//   BUDGET keyframe=10296 B; ring=19*10296=195624 B; fork_base=10296 B;
//   fork=1000 B; forks=16*1000=16000 B; total=221920 B
constexpr u32 WORLD_BYTES = 10296;
constexpr u32 FORK_BYTES  = 1000;

// VerbId (§3.1). Every verb is one u8 in a logged Event.
enum VerbId : u8 { V_NONE=0, V_JUMP, V_FORBID_HOLD, V_WINDOW_GRAB, V_WINDOW_DEPTH,
                   V_FORK_COMMIT, V_JOIN_WAIT, V_MUTEX_CLAIM, V_SEMA_PASS,
                   V_REQUESTER_RETRY, V_REQUESTER_CANCEL, V_REWIND };

// Event kinds (§5.2/§4.10 routing): every World mutation that is not an
// InputLine is one of these, applied at its target tick, sorted by (kind, a).
enum EventKind : u8 { EV_NONE=0, EV_RETRY, EV_CANCEL, EV_REWIND, EV_WINDEPTH,
                      EV_THREADCYCLE, EV_VERB };

// Entity kinds (greybox M1: no RNG, authored patrol phases only).
enum EntKind : u32 { E_NONE=0, E_BLOCK, E_PATROL, E_BOSS };

// D335, a chapter's boss. It walks from cell (ax, ay) to the next, (bx, by): timer ticks of period are
// gone. phase: the ticks it still rests in its lair (node: x | y << 16), harmless. state: walls that hit it.
// D339: dir, of a boss or a patrol: the ticks it is still out, harmless and in its place.
constexpr u32 BOSS_HITS = 3, BOSS_REST = 75, OUT_TICKS = 150;
constexpr u32 BOSS_LONG_REST = 200;                // D346: after she went back in time

// Gate kinds (§8.1 gatetype; forkjoin joins at the FORK gate).
enum GateKind : u32 { G_SEMA=0, G_MUTEX, G_REQUESTER, G_FORKJOIN };

// Pad kinds: keyboard-nodes/pedestals. slot 0 is the room goal, slot 1 the spawn.
// M3u (D220): K_PEDESTAL is appended (value 4; every existing value unchanged).
// A mutex gate g whose room declared `pedestal=x,y` carries its Lock Pedestal
// (GDD v3 §5.1's MUTEX row) in w.pad[2 + g] (g = 0..7, slots 2..9): x, y the
// cell, kind = K_PEDESTAL, state the holder (0 free, 1 Kitty, 2 + c clone c).
// D293: a semaphore gate g whose room declared `leave=x,y` is a counting semaphore: its exit
// pad is w.pad[2 + g] with kind = K_LEAVE and state the threads that have one of its places
// (bit 0 Kitty, bit 1 + c clone c); gate.count is the number of free places.
// D294: a forkjoin gate g whose room declared `pad=x,y` has the GDD's Fork Pad in w.pad[2 + g],
// kind = K_FORKPAD: in a room with one, a recording starts only on it.
// D300: or, with `keys=x,y`, a keyboard node there, kind = K_NODE: in a room where holding fire
// makes a clone, holding it on the node is FORBID.
enum PadKind : u32 { K_NONE=0, K_GOAL, K_SPAWN, K_NODE, K_PEDESTAL, K_LEAVE, K_FORKPAD };

// Direction mask bits (InputLine byte 0, bits 0-3).
constexpr u32 DIR_N = 1u << 0;
constexpr u32 DIR_E = 1u << 1;
constexpr u32 DIR_S = 1u << 2;
constexpr u32 DIR_W = 1u << 3;
constexpr u32 DIR_MASK = 0x0Fu;
constexpr u32 FIRE_BIT = 1u << 0;

// Per-tick flags in the World header.
constexpr u32 WF_FORK_RECORDING = 1u << 0;
constexpr u32 WF_REWIND_PENDING  = 1u << 1;
// M3u (D220): set on a World only when its room has at least one Lock
// Pedestal. Every D222 lock rule runs only when this bit is set, so in any
// other World not one byte is written and every existing hash stays.
constexpr u32 WF_LOCKS = 1u << 2;
constexpr u32 WF_POUNCE = 1u << 3;                // D339: a boss room, where a jump can land on an enemy

// ---------------------------------------------------------------------------
// World (§5.5). One POD arena: snapshot = copy, hash = FNV-1a over the bytes.
// Every element struct is all-u32 so the layout is identical on both platforms.
// ---------------------------------------------------------------------------
struct Entity {          // 96 B
    u32 id, kind, state, flags;
    i32 x, y, vx, vy;             // Q16.16 position and velocity
    i32 ax, ay, bx, by;           // patrol endpoints, Q16.16
    u32 phase, period;            // authored phase (ticks) and period (ticks)
    Fixed speed;                  // Q16.16 cells per tick
    u32 node, carried, timer, dir, held;
    u32 pad0, pad1, pad2, pad3;
};

// CloneRec.flags (M3u, D220): bit 0 = the clone's fire bit on the last line
// it consumed; bit 1 = it pressed fire this tick (set in clone_step, consumed
// and cleared by the lock step); bits 8..15 = the gate index + 1 of the
// pedestal it is waiting on (0 = not waiting). Both bytes are written only in
// a World with WF_LOCKS, so no existing hash moves.
struct CloneRec {        // 52 B — inputs only; length/cursor/spawn live here (R8)
    u32 start_tick, length, cursor;
    i32 spawn_x, spawn_y;         // Q16.16 spawn position
    u32 carried, flags, active, state;
    u32 cur_x, cur_y, pad0, pad1; // current cell (derived state: replay of the record)
};

struct WindowRec { u32 id, x, y, depth, owner, state, flags, pad; };
// Requester state bits: dialog open, resolved, and which button was used.
constexpr u32 REQ_OPEN = 1u << 0;
constexpr u32 REQ_RESOLVED = 1u << 1;
constexpr u32 REQ_RETRY = 1u << 2;
constexpr u32 REQ_CANCEL = 1u << 3;
struct RequesterRec { u32 id, x, y, state, seal, pad; };   // seal = x | y<<16
// GateRec.pos packs the cell (x | y<<16). holders doubles as the forkjoin
// open flag (1 = every live clone has arrived), count as the semaphore count. On a
// forkjoin gate count is the number of clones it asks for (D281), 0 = every live one.
struct GateRec { u32 kind, holders, count, pos; };
struct TaskState { u32 frozen, starvation, forbid_ticks, pad; };
struct PadRec { u32 x, y, kind, state; };

struct PlayerRec {       // 64 B
    u32 cell_x, cell_y;
    Fixed off_x, off_y;           // Q16.16 sub-cell offset (render-only)
    u32 on_node, held_verb, dir, fire, jump_timer, state, win, lose;
    u32 prev_cell_x, prev_cell_y, carried, pad;
};

struct WorldHeader {
    u32 tick;
    u32 room_id;
    u64 seed;
    u64 rng;
    u32 flags;
    u32 pad;
};

struct World {
    WorldHeader head;
    Entity ent[MAX_ENTITIES];
    CloneRec clone[MAX_CLONES];
    WindowRec win[MAX_WINDOWS];
    RequesterRec req[MAX_REQUESTERS];
    GateRec gate[MAX_GATES];
    u8 grid[GRID_BYTES];
    TaskState tasks;
    PlayerRec player;
    PadRec pad[MAX_PADS];
    u32 hold[16];
    u32 per_tick_flags;
    u32 event_cursor;
};

static_assert(sizeof(Entity) == 96, "Entity must be 96 B");
static_assert(sizeof(CloneRec) == 52, "CloneRec must be 52 B");
static_assert(sizeof(WindowRec) == 32, "WindowRec must be 32 B");
static_assert(sizeof(RequesterRec) == 24, "RequesterRec must be 24 B");
static_assert(sizeof(GateRec) == 16, "GateRec must be 16 B");
static_assert(sizeof(TaskState) == 16, "TaskState must be 16 B");
static_assert(sizeof(PadRec) == 16, "PadRec must be 16 B");
static_assert(sizeof(PlayerRec) == 64, "PlayerRec must be 64 B");
static_assert(sizeof(WorldHeader) == 32, "WorldHeader must be 32 B");
static_assert(sizeof(World) == WORLD_BYTES, "World must stay one 10296 B keyframe");

// Dense input log line (§5.1): 2 B/tick, the replay currency.
struct InputLine { u8 dir; u8 fire; };
struct TickRecord { u32 tick; u8 action; u8 arg; };
struct Event { u32 tick; u8 kind; u8 a; u16 b; };
struct HashState { u64 fnv; };
struct ForkRec { u8 input[FORK_TICKS][2]; };

// SnapRing is the §3.1 facade; the M1 storage wiring points into a
// session-owned SnapStore (§4.4/§5.3: fixed arenas, no heap). log_start is the
// tick of log[0]; lines older than that have rolled out of the rewind window.
struct SnapStore {
    World kf[RING_KEYFRAMES];
    InputLine log[SIM_LOG_TICKS];
    World fork_base;
    ForkRec fork[MAX_CLONES];
    TickRecord rec[SIM_RECORDS];
    TickId fork_start[MAX_CLONES];   // recording bookkeeping (beside the record)
    u32 fork_len[MAX_CLONES];
    u32 fork_live[MAX_CLONES];
};
struct SnapRing {
    u32 keyframes;
    TickId tick_of[RING_KEYFRAMES];
    World* slot;
    InputLine* log;
    u32 log_len, log_cap, log_start;
    World* fork_base;
    ForkRec* fork;
    TickRecord* rec;
    TickId* fork_start;
    u32* fork_len;
    u32* fork_live;
    u32 rec_head, rec_count;
    u32 forks;             // open recordings
    u32 period;            // keyframe period in ticks (25)
    u32 next_kf_tick;      // tick at which the next keyframe is due
};

// Normalized platform events input/ consumes; platform/ maps IDCMP/SDL to
// these (kind 1 = quit/raw key stays platform-internal).
constexpr u8 PEV_DIR  = 3;   // a = direction bitmask, b = 1 pressed / 0 released
constexpr u8 PEV_FIRE = 4;   // a = 0 up / 1 down
constexpr u8 PEV_AXIS = 5;   // joystick: a = axis (0=x, 1=y), b = -1/0/1
// M3o D191: platform events of kind 1 with a = PLK_* carry menu keys
// (platform.h); b = 1 pressed / 0 released. main drains them into the menu
// before input/ ever sees them, so input/ still drops kind 1 as unknown.
constexpr u8 PEV_KEY = 1;

// input/ state (§4.7): hold counters answer the pie threshold; the pie choice
// comes from the held direction, so no extra byte enters the dense log.
struct Input {
    u32 dir;             // current direction bitmask (edges accumulated)
    u32 fire;            // current fire state
    u32 fire_hold;       // ticks fire has been held
    u32 dir_hold;        // ticks the current direction has been held
    u32 pie_open;        // 1 while the pie menu is up
    u32 pie_choice;      // 0..3 once open
    u32 dropped;         // unknown physical events, rate-limited by the caller
    u32 tick;            // ticks consumed by in_next
};
struct PieResult { u8 choice; };

// TickRecord action codes (sparse annotation log).
constexpr u8 TA_INPUT = 0;      // dense log line appended
constexpr u8 TA_KEYFRAME = 1;   // keyframe written at this tick
constexpr u8 TA_VERB = 2;       // verb committed (arg = VerbId)
constexpr u8 TA_WIN = 3;
constexpr u8 TA_LOSE = 4;

// ---------------------------------------------------------------------------
// FNV-1a 64 (§5.1 state hash) [S78 constants].
// ---------------------------------------------------------------------------
constexpr u64 FNV_OFFSET = 0xcbf29ce484222325ull;
constexpr u64 FNV_PRIME  = 0x100000001b3ull;

inline void fnv1a_bytes(HashState* h, const void* data, size_t n) {
    const u8* p = (const u8*)data;
    for (size_t i = 0; i < n; i++) {
        h->fnv ^= (u64)p[i];
        h->fnv *= FNV_PRIME;
    }
}

// ---------------------------------------------------------------------------
// RNG (§5.6): xorshift64* seeded from the room SEED via splitmix64.
// No draw occurs in 1.0; the state stays in the World header and is hashed.
// ---------------------------------------------------------------------------
constexpr u64 XS_MULT = 0x2545F4914F6CDD1Dull;

inline u64 splitmix64(u64* state) {
    u64 z = (*state += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

inline u64 xorshift64star(u64* state) {
    u64 x = *state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    *state = x;
    return x * XS_MULT;
}

inline void world_seed_rng(World& w, u64 seed) {
    w.head.seed = seed;
    u64 st = seed;
    w.head.rng = splitmix64(&st);
    xorshift64star(&w.head.rng);   // one draw to advance (§5.6)
}

// ---------------------------------------------------------------------------
// CRC-32C (Castagnoli, reflected) — RoomBin content checksum [S79].
// ---------------------------------------------------------------------------
constexpr u32 CRC32C_POLY = 0x82F63B78u;   // reflected 0x1EDC6F41

inline u32 crc32c_update(u32 crc, const void* data, size_t n) {
    const u8* p = (const u8*)data;
    for (size_t i = 0; i < n; i++) {
        crc ^= (u32)p[i];
        for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (CRC32C_POLY & (u32)(-(int32_t)(crc & 1u)));
    }
    return crc;
}

// Grid accessors: the room compiler (tools/kitty-cc) and the tests lay rooms
// out through these; the bit layout is 128x128, row-major, 1 = wall.
bool sim_wall_at(const World&, u32 x, u32 y);
const Entity* sim_boss(const World&);              // D335: the boss while it lives, or 0
bool sim_boss_shut(const World&);                  // D337: walls keep it from the exit for good
void sim_boss_home(World&);                        // D336: into its lair, for the long rest (D346)
bool sim_boss_aim(const World&, u32 i);            // D345: she stands at door i, and its wall would hit now
void sim_wall_set(World&, u32 x, u32 y, bool on);

// ---------------------------------------------------------------------------
// sim/ interface (§3.1).
// ---------------------------------------------------------------------------
void tick(World&, const InputLine&);
u16  verb_commit(World&, VerbId, Arg);       // returns an ErrCode value
void hash_state(const World&, HashState*);
void serialize(const World&, ByteBuf*, size_t*);

// M1 additions (the §3.1 list is a floor): the session owns the ForkRec
// (snapshot/); clone slots are attached and fed by it so tick() can run
// Step 3 without a pointer inside the byte-fixed World.
void sim_clone_spawn(World&, u32 slot, TickId start_tick, u32 length,
                     i32 spawn_x, i32 spawn_y);
void sim_clone_feed(World&, u32 slot, const InputLine&);

// M3u (D223): the Lock Pedestal wait-for graph as a pure query (read-only;
// a renderer round will draw the wait arrows from lock_waits).
// LockWait: waiter/holder are the same encoding as a pedestal's state —
// 1 = Kitty, 2 + c = clone c; gate is the linked gate's index.
struct LockWait { u32 waiter; u32 gate; u32 holder; };
u32 lock_waits(const World& w, LockWait* out, u32 cap);   // every waiting clone, slot order
bool lock_deadlock(const World& w);                       // a cycle in the wait-for graph

// D293: gate g is a counting semaphore (a semaphore gate with an exit pad), and the number of
// places it has, taken or free (0 for any other gate).
bool sema_counts(const World& w, u32 g);
u32  sema_places(const World& w, u32 g);
// Thread `who` (0 Kitty, 1 + c clone c) at (cx, cy) going dir finds no free place: a clone waits.
bool sema_waits(const World& w, u32 who, u32 cx, u32 cy, u32 dir);

// ---------------------------------------------------------------------------
// snapshot/ interface (§3.1).
// ---------------------------------------------------------------------------
void ring_push(SnapRing&, const TickRecord&);
void keyframe(SnapRing&, const World&);
bool restore_to_tick(SnapRing&, TickId, World&);
bool snap_restore_base(SnapRing&, TickId target, World&, TickId* from);   // D280: its two halves,
void snap_truncate(SnapRing&, TickId target);                             // for the session's rewind
void fork_open(ForkRec&, const World&, TickId);
void fork_read(ForkRec&, TickId, InputLine&);

// M1 additions: the session owns the SnapStore arena and the recording
// bookkeeping (ForkRec stays the 1000 B input-only slice of §5.5).
void snap_ring_init(SnapRing&, SnapStore&);
void snap_log_input(SnapRing&, const InputLine&);
void snap_fork_base(SnapRing&, const World&);
void snap_fork_begin(SnapRing&, u32 slot, const World&, TickId start);
void snap_fork_put(SnapRing&, u32 slot, const InputLine&);
void snap_fork_end(SnapRing&, u32 slot);
void snap_discard_recordings_after(SnapRing&, TickId);

// ---------------------------------------------------------------------------
// input/ interface (§3.2).
// ---------------------------------------------------------------------------
// `struct Input`: on AROS <proto/dos.h> declares a function Input() that hides
// the bare type name, so these spell the elaborated type.
void in_poll(struct Input&, PlatEvents*);
bool in_next(struct Input&, InputLine* out);
u32  in_pie(struct Input&, PieResult* out);

// ---------------------------------------------------------------------------
// level/ interface (§3.2). RoomBin is the compiled binary room; InputLog a
// borrowed view of a dense log; Levels owns one loaded room plus the World it
// produces (lv_replay leaves it there for the tools' hash checks).
// ---------------------------------------------------------------------------

// Compiled binary room (§4.9/§8.1): flat tables, little-endian fields, grid
// rows 8-byte aligned (row stride GRID_W/8 = 16 B, same layout as World.grid),
// content checksum CRC-32C over the bytes after the crc field [S79].
struct RoomEntityBin { u16 id, kind, x, y, ax, ay, bx, by, phase, period, pad0, pad1; };
struct RoomGateBin { u16 kind, x, y, n, pad0, pad1, pad2, pad3; };
struct RoomWindowBin { u16 id, x, y, depth, pad0, pad1, pad2, pad3; };
struct RoomRequesterBin { u16 id, x, y, seal_x, seal_y, flags, pad0, pad1, pad2; };

struct RoomBin {
    u32 magic;      // 'RMB1'
    u32 version;    // 1
    u32 bytes;      // sizeof(RoomBin)
    u32 crc32c;     // over everything after this field
    u16 w, h;
    u16 room_id;    // index in the level table (kitty-cc --id; 0 for one-room files)
    u16 pad_id;     // explicit: keeps seed 4-aligned with no compiler padding in the file
    u32 seed;
    u32 par;        // ticks
    u16 par_verbs, par_clones;
    u16 spawn_x, spawn_y, goal_x, goal_y;
    u16 ent_count, gate_count, win_count, req_count;
    u8 grid[GRID_BYTES];
    RoomEntityBin ent[MAX_ENTITIES];
    RoomGateBin gate[MAX_GATES];
    RoomWindowBin win[MAX_WINDOWS];
    RoomRequesterBin req[MAX_REQUESTERS];
};

// The compiled file is the struct's bytes, CRC'd and loaded on both
// platforms: pin the layout so a field change cannot shift it silently.
static_assert(offsetof(RoomBin, seed) == 24 && offsetof(RoomBin, grid) == 52,
              "RoomBin header layout is the on-disk format");
static_assert(sizeof(RoomBin) == 4036, "RoomBin is the on-disk format");

struct InputLog { const InputLine* lines; u32 count; };

struct Levels {
    RoomBin room;
    u32 loaded;
    u32 crc_ok;
    World world;      // lv_replay leaves the final world here
    u64 final_hash;
    u32 ticks;
};

constexpr u32 ROOMBIN_MAGIC = 0x314D4252u;   // 'RMB1'
constexpr u32 ROOMBIN_VERSION = 1;

// M1 addition used by lv_replay, the solver and the tests.
void lv_world_from_room(World&, const RoomBin&);

void lv_load_room(Levels&, const RoomBin*, size_t n);
void lv_replay(Levels&, u16 room_id, const InputLog*);