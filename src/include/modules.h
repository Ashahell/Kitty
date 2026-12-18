#pragma once
#include <cstddef>
#include "platform.h"
#include "render_types.h"
#include "sim_types.h"   // Buf (the §3.2 buffer type) now lives in sim_types.h
// M3n D183: the §3.2 settings/ interface. Engine design rev 5 §3.2 forward
// declared `struct Settings;` here; this is the full struct from settings.h,
// because settings_load's whole job is filling one in. settings_set, which the
// M3o in-game menu writes through, is not declared yet.
#include "settings.h"
struct Audio;
void aud_open(Audio&, u32 rate, u16 channels);
void aud_fill(Audio&, i16* buf, size_t frames);
void mod_load(Audio&, const u8* mod, size_t n);
void mod_mute(Audio&, u8 channel, bool muted);
void mod_seek(Audio&, u32 position);
struct GuruCtx;
void guru_report(GuruCtx&, const char* file, u32 line, const char* msg);
struct Bench;
void bench_lite(Bench&, RendCtx&, u32 frames);
// M3n D183: the settings' loader (engine design rev 5 §4.15). Reads the three
// graphics settings from the platform ENV API into s, defaulting silently and
// logging once per refused value; the AROS/environment split lives behind
// pl_env_get. settings_set is M3o's.
void settings_load(Settings&, Plat&);
