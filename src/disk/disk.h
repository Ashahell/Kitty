#pragma once
// disk.h — M3p: the disk mini-game system (GDD v3 §6, §9). Each Fred Fish disk
// (FF #1121...) holds one mini-game; collecting a disk unlocks its cabinet in
// the hub. The engine provides the loader/validator and the common mini-game
// runtime; each disk supplies its own sim/render/audio entry points.
//
// Boing! (FF #1121) is the first disk: the Amiga ball demo as a physics toy.
// Tutorial; tiny; iconic and generic. Reuses the 50 Hz sim/ physics.
//
// Disk files are byte-identical on Linux and AROS. The validator checks schema,
// resource limits, and that every room passes the puzzle solver. Failures
// produce a Guru Meditation with the exact file and line.

#include <cstddef>
#include <cstdint>
#include "sim_types.h"
#include "platform.h"

constexpr u32 DISK_MAGIC      = 0x4449534b;           // 'DISK'
constexpr u32 DISK_VERSION    = 1;
constexpr u32 DISK_MAX_SIZE   = 64 * 1024;            // 64 KiB per disk
constexpr u32 DISK_NAME_LEN   = 32;
constexpr u32 DISK_AUTHOR_LEN = 32;

enum DiskKind : u8 {
    DISK_BOING     = 1,    // FF #1121: physics toy
    DISK_MARCHERS  = 2,    // FF #1154: walking-crowd job assignment (M4)
    DISK_GRAVITY   = 3,    // FF #1187: Gravity Marble (M5)
};

struct DiskHeader {
    u32 magic;             // DISK_MAGIC
    u32 version;           // DISK_VERSION
    u32 kind;              // DiskKind
    u32 size;              // total file size including header
    u32 crc32;             // CRC32 of payload (after header)
    char name[DISK_NAME_LEN];
    char author[DISK_AUTHOR_LEN];
    u32 room_count;        // number of rooms in this disk (0 for pure mini-games)
    u32 payload_offset;    // offset from file start to payload
};

// Boing! physics state (reuses sim/ gravity/bounce logic)
struct BoingState {
    // Ball position in Q16.16 (fixed point)
    i32 bx, by;
    // Ball velocity in Q16.16 per tick
    i32 vx, vy;
    // Rotation angle (0-255 for 256 steps = full turn)
    u8 rot;
    // Rotation direction (+1/-1)
    int8_t rot_dir;
    // Room bounds in Q16.16
    i32 left, right, floor, ceiling;
    // Ball radius in Q16.16
    i32 radius;
    // Gravity constant (Q16.16 per tick^2)
    i32 gravity;
    // Wall elasticity (Q16.16, 1.0 = perfectly elastic)
    i32 elasticity;
    // Tick counter
    u32 tick;
};

struct Disk {
    DiskHeader hdr;
    const u8* payload;     // disk-specific data (owned by loader)
    size_t payload_size;
};

// Load a disk from a file. Returns false on validation failure (logs Guru).
bool disk_load(Disk* out, Plat& plat, const char* path);

// Validate a disk header and payload. Returns false on failure (logs Guru).
bool disk_validate(const DiskHeader* hdr, const u8* payload, size_t size);

// Run one tick of a disk's mini-game. Returns false if the disk should close.
bool disk_tick(Disk& d, Plat& plat, const InputLine& in, struct Audio& aud);

// Render a disk's mini-game frame.
void disk_render(Disk& d, struct RendCtx& r);

// Boing!-specific API
void boing_init(BoingState& s, u32 room_w, u32 room_h);
void boing_tick(BoingState& s, const InputLine& in);
void boing_render(const BoingState& s, struct RendCtx& r);

// Gravity Marble disk API (FF #1123, M5)
// A marble rolls under gravity; pressing fire flips gravity direction.
// Collect all targets before time runs out.
struct GravityState {
    // Marble position in Q16.16 (fixed point)
    i32 mx, my;
    // Marble velocity in Q16.16 per tick
    i32 vx, vy;
    // Gravity direction: 0=down, 1=up, 2=left, 3=right
    u8 grav_dir;
    // Last gravity flip tick (to prevent rapid flipping)
    u32 flip_cooldown;
    // Room bounds in Q16.16
    i32 left, right, floor, ceiling;
    // Marble radius in Q16.16
    i32 radius;
    // Friction damping (Q16.16, 1.0 = no damping)
    i32 friction;
    // Wall bounce elasticity (Q16.16, 1.0 = perfectly elastic)
    i32 elasticity;
    // Collected targets count
    u32 collected;
    // Total targets to collect
    u32 target_count;
    // Target positions (max 8)
    i32 tx[8], ty[8];
    // Tick counter
    u32 tick;
};

void gravity_marble_init(GravityState& s, u32 room_w, u32 room_h);
void gravity_marble_tick(GravityState& s, const InputLine& in);
void gravity_marble_render(const GravityState& s, struct RendCtx& r);

