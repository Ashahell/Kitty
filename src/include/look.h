#pragma once
// look.h — M3f D145/D146: the look profile (art bible §2.1) as data, the
// chapter and hub mapping onto it, the resolution of a profile for a device
// tier and a window, and the profile hash. Art bible v2a §11 E3 asks engine
// rev 6 for "a look profile per chapter, loaded as data (internal resolution,
// pixel aspect, colour mode, shading, transparency, texture filter, light
// count, AA)"; this is that profile's type.
//
// The look is render-only (art bible v2a §2, GDD v3 §4): it never reaches
// World, hash_state or any existing hash — look_hash is its own FNV-1a, kept
// separate from the sim's, like seq_hash and hub_hash before it.
//
// This header includes no sim header and no render_types.h (which includes
// vulkan.h): the look module builds for the host tests, for the engine and
// for the AROS cross-compile without a Vulkan header in sight (gate S-iso).
// LookTier is its own enum; mapping TIER_LAVAPIPE/TIER_NVK onto it is the
// renderer's job in a later round.
//
// Integer only, fixed arrays, no pointers, no file I/O (the parser is
// tools/look_parse), no allocation, no libm: kitty-lint's engine rules.
#include <cstddef>
#include "platform.h"

// The look levels (art bible §2.1): Ch1..Ch4, and the hub's level.
constexpr u32 LOOK_MAX_LEVEL = 4;

// The profile name's length (the room parser's id bound).
constexpr u32 LOOK_MAX_NAME = 15;

// The grammar's capacity caps (D145). The baseline (lavapipe) internal
// resolution and the enhanced (NVK) one share the range; the E1 palette
// uniform holds 32 (art bible §11 E1), so a palette profile is 2..32.
constexpr u32 LOOK_MAX_RES_W = 1920;
constexpr u32 LOOK_MAX_RES_H = 1080;
constexpr u32 LOOK_MIN_PALETTE = 2;
constexpr u32 LOOK_MAX_PALETTE = 32;
constexpr u32 LOOK_MAX_TEX_COUNT = 8;      // textures per room, nearest levels
constexpr u32 LOOK_MIN_TEX_SIZE = 16;      // linear levels: powers of two only
constexpr u32 LOOK_MAX_TEX_SIZE = 256;
constexpr u32 LOOK_MAX_POINT_LIGHTS = 4;   // art bible §2.1: 1 key + <= 4
constexpr u32 LOOK_MAX_TRIS = 65535;

// The device tier, as the look module sees it (D146): the renderer maps
// render_types.h's TIER_LAVAPIPE onto LOOK_BASE and TIER_NVK onto LOOK_ENH.
// A tier changes resolution and anti-aliasing only, never the look (art bible
// §2: both device tiers show the same look level in each chapter).
enum LookTier : u8 { LOOK_BASE = 0, LOOK_ENH = 1 };

// The enhanced (NVK) side of the profile: a fixed internal resolution, or the
// window's size capped at the profile's cap (art bible §2.1: "window
// resolution, up to 1920x1080").
enum LookResKind : u8 { LOOK_RES_FIXED = 0, LOOK_RES_WINDOW = 1 };

// The upscale to the window: an integer factor (nearest) or the renderer's
// own fit (linear, art bible §2.1: L4 only).
enum LookUpscale : u8 { LOOK_UP_NEAREST = 0, LOOK_UP_LINEAR = 1 };

// The colour mode: an indexed palette or true colour (RGBA8, sRGB).
enum LookColour : u8 { LOOK_COL_PALETTE = 0, LOOK_COL_TRUE = 1 };

// The shading rule of the level (art bible §2.1).
enum LookShade : u8 {
    LOOK_SHADE_FLAT = 0,             // L1: one index per face
    LOOK_SHADE_BEVEL = 1,            // L2: flat, geometry bevels
    LOOK_SHADE_GOURAUD_DITHER = 2,   // L3: ordered-dithered back to the palette
    LOOK_SHADE_PIXEL_LIGHT = 3       // L4: per-pixel, 1 key + <= 4 points
};

// The texture filtering of the level, with its value: NONE, NEAREST <count>
// per room, or LINEAR <size> (mipmapped, a power of two).
enum LookTex : u8 { LOOK_TEX_NONE = 0, LOOK_TEX_NEAREST = 1, LOOK_TEX_LINEAR = 2 };

// Transparency: an ordered dither or an alpha blend.
enum LookTransp : u8 { LOOK_TR_DITHER = 0, LOOK_TR_ALPHA = 1 };

// Shadows of the level.
enum LookShadow : u8 {
    LOOK_SH_NONE = 0,      // L1
    LOOK_SH_CONTACT = 1,   // L2: baked contact darkening
    LOOK_SH_BAKED = 2,     // L3: baked
    LOOK_SH_BLOB_AO = 3    // L4: blob shadow per entity, baked room AO
};

// Anti-aliasing per tier: none, or 4x MSAA (L4, enhanced only).
enum LookAa : u8 { LOOK_AA_NONE = 0, LOOK_AA_MSAA4 = 1 };

// The effects flags (art bible §2.1): one bit each, so a profile's effects
// are a bit set. CYCLE is palette cycling (heat shimmer), POOLS light pools,
// FOG soft fog, BLOOM_ENH bloom on the enhanced tier only.
enum LookFx : u8 {
    LOOK_FX_NONE  = 0,
    LOOK_FX_CYCLE = 1u << 0,
    LOOK_FX_POOLS = 1u << 1,
    LOOK_FX_FOG   = 1u << 2,
    LOOK_FX_BLOOM_ENH = 1u << 3,
    LOOK_FX_ALL = LOOK_FX_CYCLE | LOOK_FX_POOLS | LOOK_FX_FOG | LOOK_FX_BLOOM_ENH
};

// One look profile: the art bible §2.1 row as data. Plain integers and enums,
// no pointers, no padding ambiguity (every field's byte size is fixed), so a
// profile is copyable, comparable field by field and hashable by value.
struct LookProfile {
    u32 level;                    // 1..4
    char name[LOOK_MAX_NAME + 1]; // 1..15 [A-Za-z0-9_], NUL-padded
    u32 res_kind;                 // LookResKind: the ENH side's shape
    u32 base_w, base_h;           // RES BASE: the baseline internal resolution
    u32 enh_w, enh_h;             // RES ENH, or the cap when res_kind is WINDOW
    u32 pix_pw, pix_ph;           // PIXEL <pw>:<ph>, each 1..4
    u32 upscale;                  // LookUpscale
    u32 colour;                   // LookColour
    u32 palette;                  // 2..32 when colour is PALETTE
    u32 shade;                    // LookShade
    u32 tex;                      // LookTex
    u32 tex_value;                // 1..8 (NEAREST), 16..256 (LINEAR), 0 (NONE)
    u32 transp;                   // LookTransp
    u32 shadow;                   // LookShadow
    u32 aa_base, aa_enh;          // LookAa, one per tier
    u32 light_key, light_points;  // LIGHTS: real-time lights only, 0..1 / 0..4
    u32 fx;                       // the LookFx bit set
    u32 tris;                     // the triangle budget per frame, 1..65535
};

// The four shipped profiles, one slot per level (D147): the set a caller
// loads from data/look/ and hands to the renderer.
struct LookSet { LookProfile p[LOOK_MAX_LEVEL]; };

// True only when every slot holds its own level (p[i].level == i + 1), so a
// set is exactly L1, L2, L3, L4 in order.
bool look_set_check(const LookSet&);

// The look level of a chapter: 1..4 -> 1..4, 5 -> 4 (Ch5 is output at L4, art
// bible §2.1: "the full frame is output at L4 resolution"), anything else 0.
u32 look_for_chapter(u32 chapter);

// The hub's look level from the highest completed chapter (art bible §2.1:
// "the hub uses the level of the highest completed chapter"): 0 -> 1 (before
// any chapter the hub is L1), 1..5 -> look_for_chapter of it, else 0.
u32 look_for_hub(u32 highest_completed);

// What a profile resolves to on one tier for one window size. w/h are the
// internal resolution, scale the integer upscale factor (0 when the renderer
// fits it), linear the upscale filter, msaa the sample count (1 or 4).
struct LookTarget {
    u32 w, h;
    u32 scale;
    u8 linear;
    u8 msaa;
};

// Fill `t` from a profile for a tier and a window size. w/h are RES BASE on
// LOOK_BASE; on LOOK_ENH, RES ENH, or for RES ENH WINDOW the window size
// capped at the profile's cap. For UPSCALE NEAREST, scale is the largest
// integer k with k * (w * pw / m) <= win_w and k * (h * ph / m) <= win_h
// (m = min(pw, ph): 1:2 pixels display twice as tall), and at least 1; for
// UPSCALE LINEAR, scale is 0. msaa is 1 or 4 from the tier's AA field.
// Refuses (false, the target zeroed) a window of 0 on either side, or a
// profile whose own fields would make the arithmetic undefined (the parser
// refuses those; a LookProfile need not come from the parser).
bool look_resolve(const LookProfile&, LookTier, u32 win_w, u32 win_h, LookTarget*);

// FNV-1a 64 (the sim's constants) over the field values, never raw struct
// bytes, in the grammar's order: level, name bytes, base w, h, enh kind, w,
// h, pw, ph, upscale, colour kind, palette n, shade, tex kind, tex value,
// transp, shadow, aa base, aa enh, key, points, fx flags as a bit set, tris.
// Separate from hash_state; nothing in World changes.
u64 look_hash(const LookProfile&);