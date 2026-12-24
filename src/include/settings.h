#pragma once
// settings.h — M3n D183: the player's graphics settings (owner decision
// 2026-12-18, llm-wiki/raw/project/2026-12-18-settings-menu-decision.md): fog
// on or off, point lights 0 to 4, internal resolution full or reduced. Engine
// design rev 5 §3.2 declared this module as `struct Settings;` with
// settings_load/settings_set through the platform ENV API, and §4.15 makes the
// settings literally `ENV:`/`ENVARC:` variables ("Missing key → default value
// + log once"). M3n builds the load side; M3o adds the write side,
// settings_set (declared in modules.h beside settings_load, since it takes a
// Plat), and the canonical spelling and cycle helpers the menu below uses.
//
// The struct is the module's whole state: three bytes, no pointers, no
// allocation, no file I/O, no globals with constructors — the engine rules
// kitty-lint enforces. platform.h is an interface header (typedefs, one inline
// sink_push, declarations), so src/settings/settings.cpp pulls in no platform
// implementation and the host test links it alone. settings_load, the one
// function that touches Plat, lives in settings_env.cpp and is declared in
// modules.h with the other §3.2 interfaces.
#include "platform.h"

// The resolution setting (art bible v2a §2.3's third cut): the profile's own
// internal resolution, or three quarters of it on each side (640x512 becomes
// 480x384). A fixed-resolution profile (L1-L3) keeps its size either way: its
// pixel grid is its style.
enum SetRes : u8 { SET_RES_FULL = 0, SET_RES_REDUCED = 1 };

// M3o D188: the three settings in the menu's row order — the same order
// settings_load reads them and the env keys are named below.
enum SetField : u8 { SET_FOG = 0, SET_POINTS = 1, SET_RES = 2, SET_DISPLAY = 3, SET_COUNT = 4 };

// M4g D255: full 1 = full screen (the default), 0 = a window.
struct Settings { u8 fog; u8 points; u8 res; u8 full; };    // fog 0/1, points 0..4, res SetRes, full 0/1

// The defaults: the shipped profiles are already the full look, so with no
// setting set every one of them is left exactly as it is (L4 ships at its full
// profile and the player lowers it — owner decision 2026-12-18).
Settings settings_default();

// key is "Kitty/Fog", "Kitty/PointLights" or "Kitty/Resolution" (the AROS
// variable names; the Linux platform maps them onto KITTY_FOG,
// KITTY_POINTLIGHTS and KITTY_RESOLUTION). Returns true and sets that one
// field when value is valid for key; returns false and leaves *s unchanged
// otherwise.
//
// Values are matched case-insensitively after trimming leading and trailing
// spaces, tabs, CR and LF. Kitty/Fog: ON or 1, OFF or 0. Kitty/PointLights:
// one digit 0..4. Kitty/Resolution: FULL or REDUCED. Kitty/Display (M4g D255;
// KITTY_DISPLAY on Linux): SCREEN or WINDOW. Anything else — an empty
// value, "2" for fog, "5", "-1", "04", "FULLL", an unknown key, a null
// pointer — is refused.
bool settings_parse(Settings* s, const char* key, const char* value);

// M3o D188: the variable name of a field, in the menu's row order:
// "Kitty/Fog", "Kitty/PointLights", "Kitty/Resolution", "Kitty/Display"; ""
// out of range.
const char* settings_key(u8 field);

// The field a key names (false for any other key).
bool settings_field(const char* key, u8* field);

// The canonical spelling of a field's current value, the bytes settings_set
// writes into the variable: "ON"/"OFF", one digit "0".."4", "FULL"/"REDUCED";
// "" out of range. The menu shows these and the load grammar accepts them.
const char* settings_value(const Settings& s, u8 field);

// Cycle a field one step in the menu: dir > 0 right (next value), dir < 0
// left (previous value). Fog and resolution flip between their two values;
// the point count wraps 0..4. Returns the canonical spelling (also stored
// in *s) — "" for a null pointer or an unknown field, leaving *s unchanged.
const char* settings_cycle(Settings* s, u8 field, int dir);

// M4h D261: the player's keys. A room's seven actions each have one raw key code
// (PlatEvent.raw); the menu itself always takes the arrows, Space and Esc.
enum KeyAct : u8 { KEY_UP = 0, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_FIRE, KEY_RESTART, KEY_REWIND, KEY_COUNT };
struct KeySet { u16 raw[KEY_COUNT]; };

// The PLK_* an action stands for, and the one a raw code gives (PLK_NONE: no action).
u8 keys_plk(u8 act);
u8 keys_lookup(const KeySet& k, u16 raw);

// Give an action a key. When another action has that key, the two trade keys, so
// every action always has one of its own.
void keys_bind(KeySet* k, u8 act, u16 raw);

// The text of the variable Kitty/Keys: seven codes in hexadecimal, in KeyAct order, with
// one space between them. keys_parse refuses, leaving *k alone, anything else, a code
// twice, and `reserved` (Esc). M4p D287: a text of six codes is from before KEY_REWIND, which
// then gets the key it has in *k, or when the six use that, another key of *k that they do not.
constexpr u32 KEYS_TEXT = KEY_COUNT * 5;
void keys_format(const KeySet& k, char out[KEYS_TEXT]);
bool keys_parse(KeySet* k, const char* text, u16 reserved);
