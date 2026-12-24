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
#include "settings.h"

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

// M3i D160: true only for a profile that lights per pixel in true colour
// (COLOUR TRUE with SHADE PIXEL_LIGHT, art bible §2.1 L4). The engine sets
// RenderLook::lit from it, and t-look checks it against the shipped profiles.
bool look_is_lit(const LookProfile&);

// M3j D165: the number of point lights this profile lights with, 0..4
// (LOOK_MAX_POINT_LIGHTS is art bible §2.1's "≤ 4 point lights"), and 0 for
// every profile that does not light per pixel. Art bible v2a §2.3 cuts "point
// lights down to 1" when L4 misses its frame budget, so the count comes from
// the profile rather than the scene. The engine copies it into
// RenderLook::points, and update_ubo caps the scene's lights by it.
u32 look_point_lights(const LookProfile& p);

// M3k D170: true only for a profile that draws see-through objects with an
// alpha blend rather than the ordered dither (TRANSP ALPHA, art bible §2.1 L4).
// The engine sets RenderLook::alpha from it, and the renderer then builds the
// PIPE_ALPHA pipeline and draws every PIPE_DITHER draw through it (D171/D173).
// Like look_is_lit and look_point_lights it is the one place the rule lives.
bool look_alpha_blend(const LookProfile& p);

// M3l D175: true only for a lit profile that carries the FX FOG bit (art bible
// §2.1's L4 "soft fog", listed first in §2.3's cut order). The fog lives in
// FS_lit, so a profile that does not light per pixel never has it; L1-L3 are not
// lit, and an L4 profile whose FX line drops FOG renders exactly as it did
// without the flag. The engine copies it into RenderLook::fog.
bool look_fog(const LookProfile& p);

// M3n D184: lowers p by the player's graphics settings (owner decision
// 2026-12-18: L4 ships at its full profile and the player lowers it through
// settings; a setting only ever lowers a look, never raises it, so L1-L3 keep
// their style). The three settings are art bible v2a §2.3's cut ladder in the
// player's hands:
//   fog 0    clears FX FOG and FX BLOOM_ENH together (§2.3 cuts "bloom and
//            fog" as one step; POOLS stays, art bible §4.1's energy budget);
//   points   light_points becomes the smaller of the profile's and the
//            setting's ("point lights down to 1");
//   reduced  a WINDOW profile's RES BASE becomes three quarters on each side
//            (640x512 -> 480x384, §2.3's third step). A FIXED profile keeps its
//            size: its pixel grid is its style.
// Nothing else changes, the name included: the profile a player lowers still
// reports the chapter it belongs to.
void look_apply_settings(LookProfile* p, const Settings& s);

// ---------------------------------------------------------------------------
// M3g D150: the compiled profile — a profile reaches the engine the way a
// compiled room does (a host tool compiles the text, the engine validates the
// binary). The record is fixed little-endian, no padding, no stdio, no
// allocation, written one byte at a time and sealed with the FNV-1a 64 of
// everything before it.
//
//   off  0  u32  magic 'KLOK' (the bytes spell KLOK: 0x4b4f4c4b little-endian)
//   off  4  u32  version, 1
//   off  8  u32  level
//   off 12  u32  base w            the baseline (lavapipe) internal width
//   off 16  u32  base h
//   off 20  u32  res kind          LookResKind, the ENH side's shape
//   off 24  u32  enh w
//   off 28  u32  enh h
//   off 32  u32  pixel w           PIXEL pw:ph, each 1..4
//   off 36  u32  pixel h
//   off 40  u32  upscale           LookUpscale
//   off 44  u32  colour kind       LookColour
//   off 48  u32  palette n         2..32 when the colour kind is PALETTE
//   off 52  u32  shade             LookShade
//   off 56  u32  tex kind          LookTex
//   off 60  u32  tex value         0 / 1..8 / 16..256
//   off 64  u32  transp            LookTransp
//   off 68  u32  shadow            LookShadow
//   off 72  u32  aa base           LookAa, the baseline tier
//   off 76  u32  aa enh            LookAa, the enhanced tier
//   off 80  u32  light key         0..1
//   off 84  u32  light points      0..4
//   off 88  u32  fx                the LookFx bit set
//   off 92  u32  tris              1..65535
//   off 96  16    the name, NUL-padded
//   off 112 u64  FNV-1a 64 of bytes 0..111, little-endian
// ---------------------------------------------------------------------------
enum {
    LOOK_BIN_OFF_MAGIC   = 0,
    LOOK_BIN_OFF_VERSION = 4,
    LOOK_BIN_OFF_FIELDS  = 8,    // the 22 u32 fields, look_hash's order
    LOOK_BIN_OFF_NAME    = 96,   // LOOK_MAX_NAME + 1 bytes
    LOOK_BIN_OFF_SUM     = 112   // the trailing FNV-1a 64
};
constexpr u32 LOOK_BIN_SIZE    = LOOK_BIN_OFF_SUM + 8;   // 120
constexpr u32 LOOK_BIN_VERSION = 1;
constexpr u32 LOOK_BIN_MAGIC   = 0x4b4f4c4bu;           // spelled 'K','L','O','K' on disk

// True only when every range the grammar enforces (D145) holds and every
// cross-field rule of art bible §2 holds, applied to the values: a profile
// that came from look_parse passes, and so does a hand-built one that respects
// the same rules, so decode cannot be fooled by a record the parser would have
// refused.
bool look_check(const LookProfile&);

// Write the compiled record of `p` into `out` (little-endian, byte by byte).
// Returns the byte count (LOOK_BIN_SIZE), or 0 when `cap` is too small or the
// profile fails look_check. Nothing is written on a refusal.
u32 look_encode(const LookProfile& p, u8* out, u32 cap);

// Read a compiled record. Refuses (false, *out zeroed) a wrong size, magic or
// version, a checksum mismatch, a name that is not NUL-padded [A-Za-z0-9_], and
// anything failing look_check; a profile the parser would refuse never loads.
bool look_decode(const u8* in, u32 n, LookProfile* out);

// ---------------------------------------------------------------------------
// M3h D156: the compiled palette — the E1 palette as data (art bible §3.2's
// slot map: 0..23 the chapter, 24/25 Guru red/black, 26..30 clone stripes, 31
// UI highlight). A chapter's 16 colours are text (data/pal/*.kpal), compiled
// by tools/kitty-pal into a fixed little-endian record the engine loads; the
// runtime never parses text. The same shape as the profile record: a magic, a
// version, the fields, the name, then the FNV-1a 64 of everything before it.
//
//   off   0  u32  magic 'KPAL' (the bytes spell KPAL: 0x4c41504b little-endian)
//   off   4  u32  version, 1
//   off   8  u32  count            1..32; entries at index >= count are zero
//   off  12  16   the name, NUL-padded
//   off  28  96   32 x 3 colour bytes, RGB 0..255, row-major
//   off 124  u64  FNV-1a 64 of bytes 0..123, little-endian
// ---------------------------------------------------------------------------
// The palette's entry capacity: art bible §11 E1's 32-entry uniform, the same
// bound LOOK_MAX_PALETTE carries on the profile side.
constexpr u32 PAL_MAX_ENTRIES = 32;
enum {
    PAL_BIN_OFF_MAGIC   = 0,
    PAL_BIN_OFF_VERSION = 4,
    PAL_BIN_OFF_COUNT   = 8,
    PAL_BIN_OFF_NAME    = 12,     // LOOK_MAX_NAME + 1 bytes
    PAL_BIN_OFF_RGB     = 28,     // PAL_MAX_ENTRIES * 3 bytes
    PAL_BIN_OFF_SUM     = 124     // the trailing FNV-1a 64
};
constexpr u32 PAL_BIN_SIZE    = PAL_BIN_OFF_SUM + 8;   // 132
constexpr u32 PAL_BIN_VERSION = 1;
constexpr u32 PAL_BIN_MAGIC   = 0x4c41504bu;           // spelled 'K','P','A','L' on disk

// The palette: a name, the entry count (1..32) and 32 RGB entries, the entries
// past the count zeroed (pal_check refuses anything else).
struct LookPalette {
    char name[LOOK_MAX_NAME + 1];
    u32 n;
    u8 rgb[PAL_MAX_ENTRIES][3];
};

// True only when the name is 1..15 [A-Za-z0-9_] characters NUL-padded, n is
// 1..32 and every entry at index >= n is all zero.
bool pal_check(const LookPalette&);

// Write the compiled record of `p` into `out` (little-endian, byte by byte).
// Returns the byte count (PAL_BIN_SIZE), or 0 when `cap` is too small or the
// palette fails pal_check. Nothing is written on a refusal.
u32 pal_encode(const LookPalette& p, u8* out, u32 cap);

// Read a compiled record. Refuses (false, *out zeroed) a wrong size, magic or
// version, a checksum mismatch, and anything failing pal_check; a palette the
// parser would refuse never loads.
bool pal_decode(const u8* in, u32 n, LookPalette* out);

// ---------------------------------------------------------------------------
// M3g D151: the renderer's look target — the baseline target of the loaded
// profile, with its pixel aspect, handed to renderer init. Without a profile
// the engine uses the M3f-and-earlier target, 320x256 square-pixel nearest,
// so an unprofiled run is byte-identical to before.
// ---------------------------------------------------------------------------
// M3i D160: lit is 1 only when the loaded profile is COLOUR TRUE with SHADE
// PIXEL_LIGHT (art bible §2.1 L4), else 0. The default target keeps it 0, so
// an unprofiled run (and every L1-L3 profile) builds the same five pipelines it
// always did; only an L4 profile adds the FS_lit twins (D162). The `= 0` default
// lets every existing 5-value RenderLook literal stay as it was under
// -Wmissing-field-initializers (g_look, t-look's blit rows); load_look_file sets
// it explicitly from the profile.
// M3j D165: points is the profile's LIGHTS enhanced value (0..4) for a lit
// profile and 0 for everything else, set by load_look_file from
// look_point_lights; like `lit` it defaults to `= 0`, so an unprofiled run and
// every L1-L3 profile light with no point lights and render exactly as they did
// without it. update_ubo caps the scene's lights by it (D167).
// M3k D170: alpha is 1 only when the profile draws see-through objects with an
// alpha blend (TRANSP ALPHA, art bible §2.1 L4), else 0, set by load_look_file
// from look_alpha_blend. Like `lit` and `points` it defaults to `= 0`, so an
// unprofiled run and every L1-L3 profile build the pipelines they always did
// and stay byte-identical; only a TRANSP ALPHA profile adds PIPE_ALPHA (D171).
// M3l D175: fog is 1 only for a profile that lights per pixel and carries the FX
// FOG bit (art bible §2.1's L4 "soft fog", §2.3's first cut), else 0, set by
// load_look_file from look_fog. Like `lit`, `points` and `alpha` it defaults to
// `= 0`, so an unprofiled run, every L1-L3 profile and an L4 profile without
// FOG take no fog path at all and stay byte-identical.
struct RenderLook { u32 w, h; u32 pw, ph; u8 linear; u8 lit = 0; u8 points = 0; u8 alpha = 0; u8 fog = 0; };

// The destination rectangle of the internal image inside a window of win_w by
// win_h, and nothing else: one small pure function so the renderer and the
// test check the same numbers. Nearest (linear == 0) takes the largest integer
// k >= 1 that fits the displayed size w*pw/m by h*ph/m (m = min(pw, ph),
// look_resolve's rule), but a 512-line picture that would cover less than 7/8 of
// what fits is stretched to fit instead (D279: looks 2 and 3 on a 768-line
// screen); linear takes the largest centred rectangle of that
// displayed aspect that fits the window, rounding down. Both are centred, and
// both refuse (false, the rectangle zeroed) a zero window or a zero-sized look.
struct LookRect { u32 x, y, w, h; };

bool look_blit_rect(const RenderLook& lk, u32 win_w, u32 win_h, LookRect* out);