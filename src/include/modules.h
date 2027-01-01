#pragma once
#include <cstddef>
#include "platform.h"
#include "render_types.h"
#include "sim_types.h"   // Buf (the §3.2 buffer type) now lives in sim_types.h
// M3n D183: the §3.2 settings/ interface. Engine design rev 5 §3.2 forward
// declared `struct Settings;` here; this is the full struct from settings.h,
// because settings_load's whole job is filling one in. M3o adds settings_set,
// the write side the in-game menu calls.
#include "settings.h"
#include "disk.h"         // M3p: disk header (DiskHeader, Disk, BoingState)
#include "menu.h"         // M3o: Menu, UiFrame, menu_init/key/frame
#include "font.h"      // M3o: font API
struct Audio;
void aud_open(Audio&, u32 rate, u16 channels);
void aud_fill(Audio&, i16* buf, size_t frames);
void mod_load(Audio&, const u8* mod, size_t n);
void mod_mute(Audio&, u8 channel, bool muted);
void mod_seek(Audio&, u32 position);
void mod_free(Audio&);
struct Sfx { u8 wave, slide, vol, n; u16 ms; u16 hz[5]; };   // n notes of ms each; vol 0..64 (D349)
void sfx_play(Audio&, const Sfx& s);       // s stays where it is until it is over
void sfx_mix(Audio&, i16* buf, u32 frames);
void mod_order(Audio&, u8 order);          // from the start of a place in the order table (D304)
struct GuruCtx;
void guru_report(GuruCtx&, const char* file, u32 line, const char* msg);
struct Bench;
void bench_lite(Bench&, RendCtx&, u32 frames);
// M3n D183: the settings' loader (engine design rev 5 §4.15). Reads the three
// graphics settings from the platform ENV API into s, defaulting silently and
// logging once per refused value; the AROS/environment split lives behind
// pl_env_get.
void settings_load(Settings&, Plat&);
// M3o D188: the settings' writer (engine design rev 5 §3.2/§4.15): parse
// value for key with settings_parse, update s and write the canonical
// spelling to the variable through pl_env_set. A value the grammar refuses
// leaves s unchanged and logs settings_bad; a refused write logs
// env_write_failed (the cached s still follows the menu's choice).
void settings_set(Settings&, Plat&, const char* key, const char* value);
struct KeySet;
void keys_default(KeySet&);          // M4h D261: Kitty/Keys
void keys_load(KeySet&, Plat&);
void keys_save(const KeySet&, Plat&);

// M3p: the disk mini-game system (disk/).
// DiskHeader, Disk, BoingState are defined in disk.h (included above).
bool disk_load(Disk*, Plat&, const char*);
bool disk_validate(const DiskHeader*, const u8*, size_t);
bool disk_tick(Disk&, Plat&, const InputLine&, Audio&);
void disk_render(Disk&, RendCtx&);


// M3q: the in-engine cutscene player (seq/). Drives the World through a
// .kseq's input log and fires timed cues (subtitles, camera, look changes).
// Deterministic, skippable, identical on both tiers.
#include "seq.h"
bool seq_start(SeqState&, const SeqDef&, World&, const RoomBin&);
void seq_tick(SeqState&, const SeqDef&, World&, SeqFrame*);
void seq_skip(SeqState&, const SeqDef&, World&);
u64 seq_hash(const SeqState&);

// M3e: the sequence player's room parser and the level loader.
#include "seq_parse.h"
bool seq_parse_file(const char*, SeqDef*);

// Room compiler: parses a .room text file into a RoomBin.
#include "room_parse.h"
// RoomSource is defined in room_parse.h (included above).
void room_compile(const RoomSource&, RoomBin*, u16);

// Level loader: lays a RoomBin into a World.
void lv_world_from_room(World&, const RoomBin&);

// M4d: the Window module (pie menu, FORK/JOIN verbs).
#include "window.h"
void pie_init(Pie* p);
bool pie_key(Pie& p, u8 plk, u8 fire_press_edge, PieVerb* verb);
void pie_frame(const Pie& p, UiFrame* out);

// M4d: the Marchers disk (FF #1122).
#include "marchers.h"
void marchers_init(MarchersState&, u32, u32);
void marchers_tick(MarchersState&, const World&);
void marchers_render(const MarchersState&, RendCtx&);

// M5: the Gravity Marble disk (FF #1123).
void gravity_marble_init(GravityState&, u32, u32);
void gravity_marble_tick(GravityState&, const InputLine&);
void gravity_marble_render(const GravityState&, RendCtx&);
