#pragma once
// assets.h — M3s D210: the .kskin mesh package (engine design rev 5 §4.8:
// "All Kitty/AROS-branded assets are a skin package; the game boots with
// placeholder 'Process 1' skin"; B16: "Skins swap only at room boundaries,
// atomically at the next room load"). The record is fixed little-endian:
// magic "KSKN", version 1, reserved 0, the mesh count (1..16), the 16-byte
// NUL-padded ASCII skin name, then per mesh: id (1..65535, unique), vertex
// count nv (1..1024), index count ni (3..3072, a multiple of 3), reserved 0,
// 36*nv vertex bytes (p[3] f32, q[3] f32, pal_off u8 0..3, shade u8,
// reserved u16 0, uv[2] f32 — every float finite with |x| <= 4.0) and 2*ni
// little-endian u16 indices, each < nv. The file ends with an 8-byte FNV-1a
// 64 (offset 0xcbf29ce484222325, prime 0x100000001b3) over every byte before
// it; the file ends exactly after the hash. Totals per skin: at most 4096
// vertices and 12288 indices. A skin must hold mesh ids 1 and 2.
//
// Pure data: includes no platform, render or sim header, so tests/t-assets.cpp
// links assets.o and placeholder.o alone. No allocation, no stack buffer above
// 4 KiB — the storage is the two static slots in assets.cpp.
#include <cstdint>
#include <cstddef>

// The integer aliases the API uses — the same ones platform.h declares (an
// identical re-declaration is legal); assets.h stays free of the platform
// header so the host test links this TU's object alone.
using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;

// One vertex of a skin mesh: the rest pose p and the second key pose q (the
// renderer blends p -> q by the draw's w — §4.8's "keyframed vertex
// animation"), the palette offset (0..3) and shade byte, and the texture
// coordinates.
struct AsVert { float p[3]; float q[3]; u8 pal_off; u8 shade; float uv[2]; };

// One mesh of a loaded skin: the id, the counts, and the arrays. The arrays
// live in the Assets slot and stay valid until the next room load replaces
// the current skin.
struct AsMesh { u16 id; u16 nv; u16 ni; const AsVert* v; const u16* idx; };

enum AsErr : u8 { AS_OK = 0, AS_TRUNC, AS_MAGIC, AS_VERSION, AS_COUNT, AS_RANGE,
                  AS_INDEX, AS_FLOAT, AS_DUP, AS_HASH, AS_TRAIL, AS_MISSING };

struct Assets;                       // defined in assets.cpp; one static instance per process

Assets& as_instance();
const char* as_err_name(AsErr);      // "trunc", "magic", … "missing"

// Validates and loads a .kskin held in memory into the pending slot. Returns
// AS_OK or the first error; on error the pending slot is left empty. A skin
// must hold mesh ids 1 and 2 (AS_MISSING otherwise).
AsErr as_load(Assets&, const u8* data, size_t n);

// Queues a loaded pending skin for the next room load; as_get keeps returning
// the current one.
void as_skin_swap(Assets&);

// At a room load: a queued skin becomes current, atomically. Without one,
// nothing changes.
void as_room_load(Assets&);

// The current skin's mesh with this id, or 0. Before any skin is current, the
// built-in placeholder "Process 1" (D211) is current.
const AsMesh* as_get(Assets&, u16 mesh_id);

const char* as_skin_name(Assets&);   // "Process 1" for the placeholder

// D292: whether a loaded skin is current, not the built-in placeholder.
bool as_skinned(const Assets&);

// M3s: the mesh count of the current skin (2 for the placeholder). D214 logs
// it in the `skin name=... meshes=...` line, which the D210 API above cannot
// answer from the outside.
u32 as_mesh_count(Assets&);

u64 as_fnv1a64(const u8* p, size_t n);
