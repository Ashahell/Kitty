#pragma once
// settings.h — M3n D183: the player's graphics settings (owner decision
// 2026-12-18, llm-wiki/raw/project/2026-12-18-settings-menu-decision.md): fog
// on or off, point lights 0 to 4, internal resolution full or reduced. Engine
// design rev 5 §3.2 declared this module as `struct Settings;` with
// settings_load/settings_set through the platform ENV API, and §4.15 makes the
// settings literally `ENV:`/`ENVARC:` variables ("Missing key → default value
// + log once"). M3n builds the load side only; settings_set, which the in-game
// menu (M3o) writes through, is not declared here yet.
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

struct Settings { u8 fog; u8 points; u8 res; };    // fog 0/1, points 0..4, res SetRes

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
// one digit 0..4. Kitty/Resolution: FULL or REDUCED. Anything else — an empty
// value, "2" for fog, "5", "-1", "04", "FULLL", an unknown key, a null
// pointer — is refused.
bool settings_parse(Settings* s, const char* key, const char* value);
