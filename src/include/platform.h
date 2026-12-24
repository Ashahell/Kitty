#pragma once
#include <cstdint>
#include <cstddef>

// platform.h — one interface, two implementations (platform/aros, platform/linux)
using u8 = uint8_t; using u16 = uint16_t; using u32 = uint32_t; using u64 = uint64_t;
using i16 = int16_t;
using Alloc = void*(*)(size_t);     // AllocVec-backed on AROS, malloc-backed on Linux
struct Buf;                         // file read buffer; defined in §3.2
struct Plat;                        // opaque, initialized explicitly in main
// M4h D261: raw is a key event's own code (an SDL scancode, or an Intuition rawkey
// code), or KEY_RAW_NONE; the player's key table (settings.h) reads it.
constexpr u16 KEY_RAW_NONE = 0xFFFF;
struct PlatEvent { u8 kind; u8 a; u16 b; u32 tick; u16 raw; };
struct EventSink { PlatEvent ev[64]; u32 head, tail; };
// Indices run free (u32, wrapping); the slot is index % 64, as in_poll reads
// it. Full at 64 unread events: the push is refused, never written past.
inline bool sink_push(EventSink* s, u8 kind, u8 a, u16 b, u16 raw = KEY_RAW_NONE) {
    if (s->head - s->tail >= 64u) return false;
    PlatEvent& e = s->ev[s->head % 64u];
    e.kind = kind;
    e.a = a;
    e.b = b;
    e.tick = 0;
    e.raw = raw;
    s->head++;
    return true;
}
struct PlatEvents { EventSink* sink; };
// M3o D191: the keys the UI consumes, carried in platform events of kind 1
// (PEV_KEY) as a = PlKey, b = 1 pressed / 0 released. 0 is "not a menu key"
// (and a close event's a); the menu ignores it. Linux maps SDL scancodes and
// AROS maps Intuition rawkey codes onto these in pl_poll_events.
enum : u8 {
    PLK_NONE  = 0,
    PLK_ESC   = 1,
    PLK_UP    = 2,
    PLK_DOWN  = 3,
    PLK_LEFT  = 4,
    PLK_RIGHT = 5,
    PLK_H     = 6,    // M4d: toggle hub menu
    PLK_FIRE  = 7,    // M3w D234: Space — the room's fire button
    PLK_RETRY = 8,    // M3x D238: R — start the room again
    PLK_REWIND = 9,   // M4p D287: Backspace — one second back
};
struct PlatArgs { const char* renderer_override; const char* save_root; int lp_threads; const char* lp_src; };
enum ErrCode : u16 { OK=0, E_IO, E_VK, E_SCHEMA, E_SIM_OVF, E_SIM_DIV0,
                     E_SNAP_UNDERFLOW, E_AUDIO, E_TIER_FALLBACK };
void pl_init(Plat&, const PlatArgs&);
void pl_step(Plat&, u64& due_us);
u32  pl_poll_events(Plat&, EventSink*);
bool pl_read_file(Plat&, const char* path, Buf* out);
bool pl_write_file(Plat&, const char* path, const void* data, size_t n);
bool pl_make_dir(Plat&, const char* path);    // create ONE directory; true if created or it
                                              // already exists as a directory; false otherwise
                                              // (parent missing, a file in the way, I/O error)
bool pl_delete_file(Plat&, const char* path); // true if deleted or already absent
void pl_env_get(Plat&, const char* key, char* v, size_t n);
// M3o D188: write key=value to the settings variable (Linux: setenv on the
// mapped name; AROS: SetVar with GVF_GLOBAL_ONLY|GVF_SAVE_VAR, which mirrors
// it into ENVARC:). True on success; a refused write logs nothing here.
bool pl_env_set(Plat&, const char* key, const char* value);
// M4h D261: the raw code of a PLK_* key's default place, and a key's name in capitals
// (at most n - 1 bytes; "KEY 7F" for a key without one).
u16  pl_key_code(u8 plk);
void pl_key_name(Plat&, u16 raw, char* out, size_t n);
void pl_log(Plat&, const char* line);
void pl_shutdown(Plat&, int code);
