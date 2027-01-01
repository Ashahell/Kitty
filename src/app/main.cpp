#include <cstring>
#include <cstdlib>
#include "platform.h"
#include "modules.h"
#include "wsi.h"
#include "plat_priv.h"
#include "rt_fmt.h"
#include "render_internal.h"
#include "guru_internal.h"
#include "audio_internal.h"
#include "bench_internal.h"
#include "m0_scene.h"
#include "assets.h"
#include "splash.h"
#include "look.h"
#include "settings.h"
#include "menu.h"
#include "story.h"
#include "session.h"
#include "hub.h"
#include "hub_parse.h"
#include "roomview.h"
#include "roomiso.h"
#include "roomart.h"
#include "save.h"

#define LOGF(p_, ...) do { char logf_line_[512]; rt_fmt(logf_line_, sizeof logf_line_, __VA_ARGS__); pl_log((p_), logf_line_); } while (0)

#if defined(__AROS__) && defined(KITTY_DEBUG)
/* D37: aros platform-side plant, defined in src/platform/aros/plat.cpp. */
extern void plat_aros_plant_loader_fail(void);
#endif

struct Opts {
    bool headless;
    bool windowed;
    bool bench;
    bool plant_copy;
    bool plant_present;
    int frames;
    int seconds;
    int overdraw;
    const char* dump;
    const char* out;
    const char* spv;
    const char* music;
    bool tier_probe;
    bool plant_probe;
    bool plant_no_demote;
    const char* probe_candidate;
    int present_dump;   // D30: AROS-only presented-pixel proof (-1 = off)
    bool force_fifo;    // D30: debug-only FIFO present-mode plant
    int lp_threads;     // D27: debug-only LP_NUM_THREADS override (-1 = engine default)
    bool plant_loader_fail;  // D37: debug-only AROS plant (D24 failure path)
    const char* look;        // D152: a compiled .lookbin profile, or 0
    const char* palette;     // D157: a compiled .palbin palette, or 0
    int pal_shift;           // D158: debug-only palette-index plant (0 = off)
    bool plant_key_off;      // D163: debug-only key-off plant (FS_lit ambient only)
    bool plant_alpha_off;  // D173 (debug-only): draw PIPE_DITHER the M3j way under alpha
    float plant_alpha;     // D173 (debug-only): PIPE_DITHER alpha override in 0..1; <0 = unset
    bool menu_open;        // M3o D191: start with the settings menu open (render/test hook)
    const char* seq;         // M3q: play a .kseq cutscene (demo/test hook)
    const char* splash;      // M3r D208: a .ksplash boot splash to show before the game, or 0
    bool dig;                // D347: --game that opens the rough digging game, at dig_level
    u32 dig_level;
    bool screens;            // D353: --game that opens The Screens' rough version, at screens_level
    u32 screens_level;
    bool clicks;             // D356: --game that opens The Lost Clicks' rough version, at clicks_level
    u32 clicks_level;
    bool beam;               // D367: --game that opens The Beam's rough version, at beam_level
    u32 beam_level;
    bool no_story;           // D308: a fresh game without the story's pages (test hook)
    bool title;              // D306: started without arguments: the splash of the game's era, until a key
    const char* skin;        // M3s D214: a .kskin skin package to draw the kitties from, or 0
    const char* room;        // M3w D235: a room file to play (--room FILE)
    const char* room_log;    // M3w D235: a 4 B/tick record log to replay (--room-log FILE)
    const char* chapter;     // M4e D250: a chapter file to play (--chapter FILE)
    const char* save_root;   // M4f D254: the chapter's save root (--save-root DIR)
    bool game;               // M4i D266: the whole game (--game, or no arguments at all)
    bool iso;                // M4j D270: the room in isometric 3D (--iso)
};

static void usage(void) {
    plat_log_raw("usage: kitty [--headless | --windowed | --tier-probe] [--frames N | --seconds S] "
                  "[--dump i,j,..] [--out DIR] [--spv DIR] [--music FILE] [--look FILE] "
                  "[--palette FILE] [--bench] "
                  "[--overdraw 1|2|4] [--probe-candidate lavapipe] [--plant-bad-probe] [--plant-no-demote] [--seq FILE] "
                  "[--plant-loader-fail] [--menu-open] [--splash FILE] [--skin FILE] "
                  "[--room FILE] [--room-log FILE] [--chapter FILE] [--game] [--no-story] [--iso] [--save-root DIR]");
}

static int parse_dump(const char* s, u32* out, u32 max) {
    u32 n = 0;
    const char* p = s;
    while (*p && n < max) {
        char* end = 0;
        unsigned long v = strtoul(p, &end, 10);
        if (end == p) return -1;
        out[n++] = (u32)v;
        p = end;
        if (*p == ',') p++;
        else if (*p) return -1;
    }
    return (int)n;
}

static bool listed(const u32* list, int n, u32 f) {
    for (int i = 0; i < n; i++) if (list[i] == f) return true;
    return false;
}

static void write_frame(Plat& p, RendCtx& r, const char* dir, u32 f, const u8* px) {
    char path[512];
    rt_fmt(path, sizeof path, "%s/frame_%03u.bgra", dir, f);
    if (!pl_write_file(p, path, px, (size_t)r.look.w * r.look.h * 4u)) {
        char line_[1024];
        rt_fmt(line_, sizeof line_, "dump_failed path=%s", path);
        pl_log(p, line_);
    }
}

static void render_frame(RendCtx& r, RScene& s, u32 tick, const MenuState* menu, const Settings* set, HubState* hub, HubDef* hd, HubFields* hf, bool in_hub) {
    (void)hf;
    if (in_hub) {
        // M4e D251: the hub draws like the scene branch — r_begin, r_draw,
        // one r_append_ui (the menu frame while the menu is open, else the
        // hub frame), r_overlay and r_present — so the frame is not black
        // and an open menu is drawn.
        r_begin(r, 0, tick);
        r_draw(r, s.dl, 1);
        UiFrame uf;
        if (menu && menu->open && set) {
            menu_frame(*menu, *set, &uf);
        } else {
            hub_frame(hub, hd, &uf);
        }
        r_append_ui(r, uf);
        UIRects ui;
        memset(&ui, 0, sizeof ui);
        ui.quads = 1;
        r_overlay(r, ui, 1);
        r_present(r);
    } else {
        m0_scene_animate(&s, tick);
        r_begin(r, 0, tick);
        r_draw(r, s.dl, 1);
        // M3o D190/D191: the settings menu is an appended UI frame drawn after the
        // scene, only while open; a closed menu appends nothing and every frame
        // stays byte-identical to M3n's.
        if (menu && menu->open && set) {
            UiFrame uf;
            menu_frame(*menu, *set, &uf);
            r_append_ui(r, uf);
        }
        UIRects ui;
        memset(&ui, 0, sizeof ui);
        ui.quads = 1;
        r_overlay(r, ui, 1);
        r_present(r);
    }
}

[[gnu::noinline]] static int parse_args(int argc, char** argv, Opts& o) {
    memset(&o, 0, sizeof o);
    o.frames = -1;
    o.seconds = -1;
    o.overdraw = 1;
    o.out = ".";
    o.game = o.title = argc <= 1;
    o.present_dump = -1;
    o.lp_threads = -1;
    o.plant_alpha = -1.0f;   // D173: the alpha override is unset until --plant-alpha (a value in 0..1)

    for (int i = 1; i < argc; i++) {
        const char* a = argv[i];
        if (strcmp(a, "--headless") == 0) { o.headless = true; continue; }
        if (strcmp(a, "--windowed") == 0) { o.windowed = true; continue; }
        if (strcmp(a, "--bench") == 0) { o.bench = true; continue; }
        if (strcmp(a, "--plant-bad-copy") == 0) { o.plant_copy = true; continue; }
        if (strcmp(a, "--plant-bad-present") == 0) { o.plant_present = true; continue; }
        if (strcmp(a, "--tier-probe") == 0) { o.tier_probe = true; continue; }
        if (strcmp(a, "--plant-bad-probe") == 0) { o.plant_probe = true; continue; }
        if (strcmp(a, "--plant-no-demote") == 0) { o.plant_no_demote = true; continue; }
        if (strcmp(a, "--force-fifo") == 0) { o.force_fifo = true; continue; }
        if (strcmp(a, "--plant-key-off") == 0) { o.plant_key_off = true; continue; }  // D163
        if (strcmp(a, "--plant-alpha-off") == 0) { o.plant_alpha_off = true; continue; }  // D173 (debug)
        if (strcmp(a, "--plant-loader-fail") == 0) { o.plant_loader_fail = true; continue; }
        if (strcmp(a, "--dig") == 0) {
            o.game = o.dig = true;
            if (i + 1 < argc && argv[i + 1][0] >= '1' && argv[i + 1][0] <= '7' && !argv[i + 1][1]) o.dig_level = (u32)(argv[++i][0] - '1');
            continue;
        }   // D347
        if (strcmp(a, "--clicks") == 0) {
            o.game = o.clicks = true;
            if (i + 1 < argc && argv[i + 1][0] >= '1' && argv[i + 1][0] <= '7' && !argv[i + 1][1]) o.clicks_level = (u32)(argv[++i][0] - '1');
            continue;
        }
        if (strcmp(a, "--beam") == 0) {
            o.game = o.beam = true;
            if (i + 1 < argc && argv[i + 1][0] >= '1' && argv[i + 1][0] <= '4' && !argv[i + 1][1]) o.beam_level = (u32)(argv[++i][0] - '1');
            continue;
        }   // D367
        if (strcmp(a, "--screens") == 0) {
            o.game = o.screens = true;
            if (i + 1 < argc && argv[i + 1][0] >= '1' && argv[i + 1][0] <= '7' && !argv[i + 1][1]) o.screens_level = (u32)(argv[++i][0] - '1');
            continue;
        }   // D353
        if (strcmp(a, "--no-story") == 0) { o.no_story = true; continue; }   // D308
        if (strcmp(a, "--game") == 0) { o.game = true; continue; }   // M4i D266
        if (strcmp(a, "--iso") == 0) { o.iso = true; continue; }   // M4j D270
        if (strcmp(a, "--menu-open") == 0) { o.menu_open = true; continue; }
        if (strcmp(a, "--seq") == 0) { o.seq = argv[++i]; continue; }   // M3o D191
        if (strcmp(a, "--room") == 0 || strcmp(a, "--room-log") == 0) {   // M3w D235
            if (i + 1 >= argc) { usage(); return 2; }
            const char* v = argv[++i];
            if (strcmp(a, "--room") == 0) o.room = v;
            else o.room_log = v;
            continue;
        }
        if (strcmp(a, "--chapter") == 0) {   // M4e D250
            if (i + 1 >= argc) { usage(); return 2; }
            o.chapter = argv[++i];
            continue;
        }
        if (strcmp(a, "--save-root") == 0) {   // M4f D254
            if (i + 1 >= argc) { usage(); return 2; }
            o.save_root = argv[++i];
            continue;
        }
        if (strcmp(a, "--probe-candidate") == 0) {
            if (i + 1 >= argc) { usage(); return 2; }
            o.probe_candidate = argv[++i];
            continue;
        }
        if (strcmp(a, "--plant-alpha") == 0) {   // D173 (debug): --plant-alpha V, V a decimal in 0..1
            if (i + 1 >= argc) { usage(); return 2; }
            const char* v = argv[++i];
            char* end = 0;
            float f = strtof(v, &end);
            if (end == v || *end != '\0' || f < 0.0f || f > 1.0f) { usage(); return 2; }
            o.plant_alpha = f;
            continue;
        }
        if (strcmp(a, "--present-dump") == 0 || strcmp(a, "--lp-threads") == 0) {
            if (i + 1 >= argc) { usage(); return 2; }
            const char* v = argv[++i];
            if (strcmp(a, "--present-dump") == 0) o.present_dump = atoi(v);
            else o.lp_threads = atoi(v);
            continue;
        }
        if (strcmp(a, "--frames") == 0 || strcmp(a, "--seconds") == 0 ||
            strcmp(a, "--overdraw") == 0 || strcmp(a, "--dump") == 0 ||
            strcmp(a, "--out") == 0 || strcmp(a, "--spv") == 0 || strcmp(a, "--music") == 0 ||
            strcmp(a, "--look") == 0 || strcmp(a, "--palette") == 0 ||
            strcmp(a, "--splash") == 0 ||   // M3r D208
            strcmp(a, "--skin") == 0 ||     // M3s D214
            strcmp(a, "--plant-pal-shift") == 0) {
            if (i + 1 >= argc) { usage(); return 2; }
            const char* v = argv[++i];
            if (strcmp(a, "--frames") == 0) o.frames = atoi(v);
            else if (strcmp(a, "--seconds") == 0) o.seconds = atoi(v);
            else if (strcmp(a, "--overdraw") == 0) o.overdraw = atoi(v);
            else if (strcmp(a, "--dump") == 0) o.dump = v;
            else if (strcmp(a, "--out") == 0) o.out = v;
            else if (strcmp(a, "--spv") == 0) o.spv = v;
            else if (strcmp(a, "--look") == 0) o.look = v;
            else if (strcmp(a, "--palette") == 0) o.palette = v;
            else if (strcmp(a, "--splash") == 0) o.splash = v;   // M3r D208
            else if (strcmp(a, "--skin") == 0) o.skin = v;       // M3s D214
            else o.pal_shift = atoi(v);
            continue;
        }
        usage();
        return 2;
    }

    // M3w D235: --room plays a room and so conflicts with the probe, the
    // bench and the cutscene; a --room-log without a --room is a usage error.
    if (o.room_log && !o.room) { usage(); return 2; }
    if (o.room && (o.tier_probe || o.bench || o.seq)) { usage(); return 2; }
    // M4e D250: --chapter plays a chapter's rooms and so conflicts with the
    // room, the probe, the bench and the cutscene.
    if (o.chapter && (o.room || o.tier_probe || o.bench || o.seq)) { usage(); return 2; }
    // M4f D254: --save-root names the root the chapter's progress saves to;
    // only a chapter saves, so it needs --chapter or --game.
    if (o.game && (o.chapter || o.room || o.tier_probe || o.bench || o.seq)) { usage(); return 2; }
    if (o.save_root && !o.chapter && !o.game) { usage(); return 2; }
    // M4j D270: --iso shows a room in isometric 3D; it needs a room to show.
    if (o.iso && !o.room && !o.chapter && !o.game) { usage(); return 2; }

    if (o.tier_probe && (o.headless || o.windowed)) { usage(); return 2; }
    if (o.tier_probe) {
        /* The probe renders its own 64x64 scene (selftest), which no look
         * profile sizes: refuse --look here rather than ignore it silently.
         * D157: the probe fills its own uniform with the built-in palette
         * too, so --palette goes the same way. */
        if (o.frames >= 0 || o.seconds >= 0 || o.bench || o.dump || o.look || o.palette || o.menu_open || o.seq || o.splash || o.skin) { usage(); return 2; }
    } else {
        if (o.headless && o.windowed) { usage(); return 2; }   // M4g D255: neither = the DISPLAY setting
    }
    // M4g D256: a player's run has no end of its own; the menu's QUIT ends it.
    if (o.frames < 0 && o.seconds < 0 && (o.headless || o.tier_probe)) o.seconds = 1;
    if (o.overdraw != 1 && o.overdraw != 2 && o.overdraw != 4) o.overdraw = 1;

    /* D27/D30: --lp-threads and --force-fifo are debug-only plants;
     * --present-dump and --lp-threads exist only on AROS (Linux exits 2).
     * D37: --plant-loader-fail is an AROS-debug plant only. */
#if !defined(__AROS__)
    if (o.present_dump >= 0) { plat_log_raw("--present-dump is AROS-only"); return 2; }
    if (o.lp_threads >= 0) { plat_log_raw("--lp-threads is AROS-only"); return 2; }
    if (o.plant_loader_fail) { plat_log_raw("--plant-loader-fail is AROS-only"); return 2; }
#endif
#ifndef KITTY_DEBUG
    if (o.present_dump >= 0 || o.force_fifo || o.lp_threads >= 0) {
        plat_log_raw("present/lp options are debug-only");
        return 2;
    }
    if (o.plant_loader_fail) {
        plat_log_raw("--plant-loader-fail is debug-only");
        return 2;
    }
    if (o.pal_shift) {          // D158: the palette-index shift is a debug plant
        plat_log_raw("plant options are debug-only");
        return 2;
    }
#endif
#ifdef KITTY_DEBUG
    if (o.lp_threads >= 0 && o.lp_threads != 0 && o.lp_threads != 1 && o.lp_threads != 4) {
        usage();
        return 2;
    }
    /* D158: the shift keeps every shifted index inside the 32-entry uniform
     * (the M0 scene's own indices are 0..9, so 22 + 9 = 31). */
    if (o.pal_shift < 0 || o.pal_shift > 22) {
        usage();
        return 2;
    }
#endif

#ifndef KITTY_DEBUG
    if (o.plant_copy || o.plant_present || o.plant_key_off ||
        o.plant_alpha_off || o.plant_alpha >= 0.0f) {   // M3k D173: the alpha plants are debug-only too
        plat_log_raw("plant options are debug-only");
        return 2;
    }
    if (o.tier_probe || o.plant_probe || o.probe_candidate || o.plant_no_demote) {
        plat_log_raw("tier-probe options are debug-only");
        return 2;
    }
#endif
    return 0;
}

// M3r D208: the decoded splash's RGBA8 buffer, the largest image the decoder
// accepts (640x512). It is far above the AROS stack's 256 KiB, so it is static
// like the font atlas and the renderer's readback; zero-initialised, no
// non-trivial init (kitty-lint L5).
// M4g D260: the menu's background is decoded here too.
static u8 g_splash_rgba[640 * 512 * 4];
static Story g_story = {};            // D311: data/story/core_awakening.story

// M4j D270: the --iso room's vertices and indices — far above the AROS
// stack's 256 KiB, so static like the splash buffer; zero-initialised, no
// non-trivial init (kitty-lint L5). IsoVert has RVert's shape, as the
// static_assert pins.
static IsoVert g_iso_v[62000];
static u16 g_iso_i[93000];
// M4l D278: the flat rooms' rects, with room for the requester or the hint's
// quads behind them (r_append_quads draws rects first).
static UiQuad g_art_q[ART_QUADS_MAX + UI_QUAD_MAX];
static_assert(sizeof(IsoVert) == sizeof(RVert), "IsoVert must be RVert's shape");

// Around the last room: before it, once in a game, the swarm, the README and the Contribs (D301,
// D302); after it the warm reboot and the credits (D298, D299).
enum SceneId : u8 { SC_NONE = 0, SC_SWARM, SC_README, SC_CONTRIBS, SC_REBOOT, SC_CREDITS,
                    SC_DISK,                           // D316: one of Frederick's disks plays
                    SC_DIG,                            // D347: the digging game
                    SC_SHELF,                          // D351: which of Frederick's disks
                    SC_SCREENS,                        // D353: The Screens, a rough version (--screens)
                    SC_CLICKS,                         // D356: The Lost Clicks, a rough version (--clicks)
                    SC_BEAM,                           // D367: The Beam, a rough version (--beam)
                    SC_OPENING, SC_CORE, SC_FREED, SC_FRED, SC_BOSS,
                    SC_PUSH };                         // D308, D309, D315, D355: story_frame's pages
// D314: Progress.stripes has a bit for each of Frederick's disks that was found, authors for each played.
constexpr u32 DISK_1 = 1u, DISK_2 = 2u, DISK_3 = 4u, DISKS = DISK_1 | DISK_2 | DISK_3;   // FF #1121, Boing!; #1122, the digging game (D351); #1123, The Lost Clicks (D362)
constexpr u64 STORY_SEEN = 1ull << 60;    // progress flag: past the five chapters' twelve each
constexpr u32 SWARM_CLONES = 3, SWARM_TICKS = 200, CONTRIBS_TICKS = 450;

struct RunArgs {
    Plat* plat;
    RendCtx* r;
    RScene* scene;
    Audio* au;
    const u32* dump_list;
    int dump_n;
    const char* out;
    bool plant_present;
    int present_dump;
    bool splash_on;       // M3r D208: the --splash file decoded and uploaded
    bool splash_windowed; // M3r D208: the run is windowed (key/10 s end) or not (120-frame head)
    MenuState* menu;          // M3o D191: the settings menu state
    Settings* set;       // M3o D191: the settings it edits (written via settings_set)
    EventSink* sink;     // M3o D191: drained into the menu in run_seconds
    SeqState* seq;          // M3q: the cutscene state
    const SeqDef* seq_def;  // M3q: the cutscene definition
    u64 seq_tick;           // M3q: current sequence tick
    World seq_world;        // M3q: the sequence's private World
    Pie* pie;               // M4d: the pie menu (FORK/JOIN/REWIND verbs)
    Session* session;       // M4d: the session for pie FORK/JOIN
    HubState* hub;          // M4d: the hub state
    HubFields* hf;          // M4d: the hub fields
    HubDef* hd;             // M4d: the hub definition
    bool in_hub;            // M4d: true when the hub is active
    // M3w D235: the room the engine plays (--room FILE).
    bool room_mode;         // true when --room loaded a room
    u32 room_w, room_h;     // the room's size in cells
    const u8* room_log;     // the record log's bytes (4 B/tick), or 0
    u32 room_log_n;         // record count
    u32 room_log_i;         // the next record's index
    bool room_done;         // the replay is spent, or the room was won or lost
    RoomGlide* glide;       // D286: where Kitty and the clones are drawn
    RoomGhost* ghost;       // M3x D237: the preview's state, in the EngineState
    IsoScene* iso;          // M4j D270: the 3D room's scene; iso_on says when it is drawn
    bool iso_on;            // M4k D274: the room is drawn in 3D now
    bool iso_force, look_fixed;   // M4k D274: --iso and --look
    bool town_pal;                // D319: the palette is the village's
    u32 flat_era;                 // M4l D278: the flat rooms' era artwork (0 without)
    // M3x D238: R starts the room again.
    RoomBin* room_bin;      // the engine's compiled room (R reloads it)
    RoomSource* room_src;   // M4e D250: the engine's parsed room (chapter_room's name)
    bool retry_down;        // the retry key is down (a held key counts once)
    u32 retry_n;            // retries this run (the room_retry line's n)
    bool rewind_down;       // D287: the rewind key is down (a held key counts once)
    bool over;              // D330: the last life is gone; the next press starts the chapter again
    u32 safe_n;             // D336: how many Worlds g_safe holds
    // M4e D250: the chapter the engine plays (--chapter FILE), or 0.
    const ChapterDef* chapter;   // the chapter's rooms, in order
    u32 chapter_i;               // the current room's index in the chapter
    bool fire_down;              // the fire key is down (a held key counts once)
    bool chapter_end;            // the chapter_end line is logged (once)
    // M4i D266: the whole game: its chapters (0 without --game), and what the hub shows.
    // chapter then points into chaps, and in_hub says whether Kitty is in the hub.
    const ChapterDef* chaps;
    u32 chap_n;
    HubGame hub_game;
    const World* hub_world;
    // M4f D254: the chapter's progress save — the loaded Progress (flags,
    // with stripes and authors kept as loaded) and the root it saves to.
    Progress progress;
    const char* save_root;
    // M4g D259: ticks the "ESC: MENU" hint still shows. A room that a player starts
    // sets it, a restart does not, and once the menu was opened it stays away.
    u32 hint;
    bool hint_off;
    // M4g D260: the picture behind the menu in a room (a scene shows through
    // instead): data/menu/l<level>.ksplash, read when the menu first opens.
    u32 menu_level;
    bool sharp_look;                    // D320: the detailed village in its own look
    bool art_tried, art;
    bool art_fred;          // D315: it is Frederick's, data/fred, not the menu's
    KeySet* keys;           // M4h D261: the player's keys (Kitty/Keys)
    // M5b, M5c: the story's scene that shows, and its ticks. SC_SWARM is a room that is played;
    // the others have the screen or the hub to themselves.
    u8 scene_on;            // SceneId
    u32 scene_tick;
    u32 scene_page;
    BoingState boing;       // D316
    bool kick;              // a fresh FIRE for it
    DigGame dig;            // D347
    ScrGame scr;            // D353; dig_back and dig_again are its keys too
    ClkGame clk;                 // D356
    BeamGame beam;                       // D367: The Beam
    CopGame cop;                         // D369: its boss, beam.level BEAM_BOSS
    u32 shelf;              // D351: the disk that is chosen
    u8 shelf_dir;           // the arrow of the last tick
    bool scr_help, help_down;   // D354: H, for The Screens
    bool dig_back, dig_again;   // fresh presses for it
    u32 found;              // D314: ticks the line about the floppy still shows
    bool story;             // D308: a fresh game and the Cores have their pages
    bool sound;             // a windowed game has its own music (D304), until a sound device fails
    bool own_music;         // it is open, and plays only while a scene or the splash shows
    const char* song;       // the module that is loaded
    u8* song_data;
    bool title;             // D306: the splash waits for a key
    u32 game;               // M4h D262: which of the three saved games plays, 0..2
};
constexpr u32 HINT_TICKS = 200;           // 4 seconds
constexpr u32 FOUND_TICKS = 150;

static void hint_start(RunArgs& a) {
    if (a.room_log || !a.splash_windowed) return;
    a.hint = 0;
    if (!a.in_hub && a.room_src->hint[0]) { LOGF(*a.plat, "hint=room"); return; }   // M4n D283
    if (a.hint_off) return;
    a.hint = HINT_TICKS;
    LOGF(*a.plat, "hint=menu");
}

// The game's last room, whose win brings the ending (M5b D298).
static bool last_room(const RunArgs& a) {
    return a.chaps && a.chapter == &a.chaps[a.chap_n - 1] && a.chapter_i + 1 == a.chapter->count;
}

// A scene that is not played: the room and the hub stand still for it.
static bool scene_alone(const RunArgs& a) { return a.scene_on && a.scene_on != SC_SWARM; }

// D330: lives count in the game, in a chapter that is not finished yet. The story's own room and
// the rooms of a finished chapter are free.
static bool lives_count(const RunArgs& a) {
    return a.chaps && a.chapter && !a.in_hub && !a.room_log && !chapter_clicks(*a.chapter, a.chapter_i) && chapter_won(*a.chapter, a.progress.flags) < a.chapter->count;
}
static bool lives_on(const RunArgs& a) {
    return !a.scene_on && lives_count(a);
}

// M4n D283, D284: the line under the picture while a player plays, or 0. A room that is
// over says what FIRE does; else the room's own HINT, or how to end its recording; else
// "ESC: MENU" for its time.
static const char* bottom_line(const RunArgs& a) {
    if (a.room_log || !a.splash_windowed) return 0;
    if (a.scene_on == SC_CREDITS || a.scene_on == SC_CONTRIBS) return "fire: skip";
    if (a.scene_on == SC_SWARM && !session_recording(*a.session)) {
        static const char* const says[] = { "one is in. it holds the only place.", "one waits. make another.",
                                            "three of you, and nothing moves." };
        u32 n = a.session->joins;     // and only once someone has the gate's place
        if (n && a.session->world.pad[2].state) return says[n < SWARM_CLONES ? n - 1 : SWARM_CLONES - 1];
    }
    if (a.scene_on && a.scene_on != SC_SWARM) return 0;
    if (a.found) return "a floppy! frederick looks for these.";
    if (!a.in_hub) {
        const World& w = a.session->world;
        // D329: the rewind key by its name, after a loss and when she can no longer get out
        static char back[48];
        char key[24] = {};
        pl_key_name(*a.plat, a.keys->raw[KEY_REWIND], key, sizeof key);
        u32 left = lives_left(a.progress);
        if (a.over) return "out of lives. fire: start it again";
        if (w.player.lose && lives_on(a)) {
            rt_fmt(back, sizeof back, left > 1 ? "a life lost, %u left. fire: go on" : "a life lost, one left! fire: go on", left);
            return back;
        }
        if (w.player.lose) { rt_fmt(back, sizeof back, "fire: again  %s: go back", key); return back; }
        if (w.player.win) {
            if (!a.chapter) return "fire: play again";
            if (a.chapter_i + 1 < a.chapter->count) return "room done. fire: next";   // D366: not how many there are
            if (last_room(a)) return "fire: warm reboot";
            return a.chaps ? "room done. fire: go on" : "chapter finished";
        }
        u32 hits = session_boss_left(w);                                  // D335
        if (a.session->req_open && hits) return sim_boss_aim(w, a.session->req_open - 1) ? "now! fire!" : "fire when the x turns green";   // D345
        if (a.session->req_open) return "left/right: choose, fire: ok";   // D331
        if (session_shut_in(w)) { rt_fmt(back, sizeof back, !lives_on(a) ? (hits ? "it got away! %s: go back" : "shut in! %s: go back") : hits && left > 1 ? "it got away! %s: 1 life, back" : left > 1 ? "shut in! %s: 1 life, go back" : "shut in, last life! %s: give up", key); return back; }
        if (hits && sim_boss_shut(w)) return "it is shut in! go to the exit";   // D337
        if (hits && sim_boss(w)->dir) return "it is dazed! jump on it: fire";   // D339
        u32 doors = session_boss_doors(w);
        if (hits > doors * 2u) {
            rt_fmt(back, sizeof back, "shut it in! %u door%s left", doors, doors == 1 ? "" : "s");
            return back;
        }
        if (hits) {
            rt_fmt(back, sizeof back, "level seven: %u more hit%s", hits, hits == 1 ? "" : "s");
            return back;
        }
        if (session_on_keys(w)) return w.tasks.frozen ? "keep fire down and walk" : "hold fire: forbid";   // D300
        if (a.room_src->hint[0]) {
            if (!session_recording(*a.session)) return a.room_src->hint;
            return (w.head.flags & WF_LOCKS) ? "hold fire: stop recording" : "fire: stop recording";
        }
    }
    return a.hint ? "esc: menu" : 0;
}

// M3w D235: one frame of the room. r_begin, r_draw (the zeroed RScene: legal,
// draws nothing — the drawing trap: a frame without r_draw and r_overlay is
// black with rc 0 and no validation message), one r_append_ui (the room, or
// the settings menu alone while it is open), r_overlay, r_present.
// M3x D237: while a recording is open, the preview — a copy of the room at
// the fork moment with the clone acting out the recorded lines — is drawn
// instead of the real World; the Session and its World are never written.
static void render_room(RendCtx& r, RScene& scene, Session& sess, RoomGhost& ghost, const RoomGlide& glide,
                        u32 w, u32 h, u32 tick, const MenuState* menu, const Settings* set,
                        const char* line, bool art, const RunArgs* hub, IsoScene* is, u32 era, const RoomSource* disk, const Progress* lives) {
    bool back = art && menu && menu->open;   // M4g D260: the menu's picture
    // M4j D270: ghost_update and the view move up — --iso reads the view's
    // World before r_begin, and the scene's geometry is filled before the
    // frame begins.
    ghost_update(ghost, sess.world, sess.store.fork, sess.fork_slot, sess.rec_len,
                 sess.forks, session_recording(sess));
    const World& view = ghost.on ? ghost.w : sess.world;
    // D292: with the era's artwork the cat is the artwork's own, unless a skin is loaded.
    const AsMesh* cat = era && !as_skinned(as_instance()) ? 0 : as_get(as_instance(), 1);
    bool iso = is && !(menu && menu->open) &&
               (hub ? iso_hub(*hub->hub_world, *hub->hub, *hub->hf, *hub->hd, hub->hub_game, cat, tick, is, era)   // D282
                    : iso_room(view, w, h, cat, tick, is, &glide, era));
    std::memset(&scene.mood, 0, sizeof scene.mood);
    scene.nlight = 0;
    if (iso && is->at[3] > 0.0f) {       // D318: the Heart's light
        static_assert(sizeof scene.mood == sizeof is->at + sizeof is->portal + sizeof is->who && sizeof scene.lights == sizeof is->light);
        std::memcpy(scene.mood.at, is->at, sizeof is->at);
        std::memcpy(scene.mood.portal, is->portal, sizeof is->portal);
        std::memcpy(scene.mood.who, is->who, sizeof is->who);
        std::memcpy(scene.lights, is->light, sizeof is->light);
        scene.nlight = is->nlight;
    }
    if (iso) {
        scene.nv = is->nv;
        scene.ni = is->ni;
        scene.ndraw = is->ndraw;
        for (u32 i = 0; i < is->ndraw; i++) {
            RDraw& d = scene.draws[i];
            d.first = is->draw[i].first;
            d.count = is->draw[i].count;
            d.key = 0;
            d.pipe = 0;
            d.pad[0] = 0;
            d.pad[1] = 0;
            d.pad[2] = 0;
            d.w = is->draw[i].w;
            d.alpha = 1.0f;
        }
        if (hub) {                       // D342: a house before her does not hide her
            scene.draws[scene.ndraw] = scene.draws[scene.ndraw - 1];
            scene.draws[scene.ndraw++].pipe = PIPE_OUTLINE;
        }
    } else {
        scene.nv = 0;
        scene.ni = 0;
        scene.ndraw = 0;
    }
    r_splash_want(r, back);
    r_begin(r, 0, tick);
    r_draw(r, scene.dl, 1);
    if (back) r_splash_draw(r);
    r_splash_want(r, false);
    UiFrame uf;
    ArtFrame af = { g_art_q, ART_QUADS_MAX, 0 };   // M4l D278: the flat room's rects
    if (menu && menu->open && set) {
        menu_frame(*menu, *set, &uf);
        r_append_ui(r, uf);
    } else if (hub) {
        const HubGame& g = hub->hub_game;
        if (iso) uf.nrect = uf.nquad = 0;
        else hub_game_frame(*hub->hub, *hub->hd, g, &uf);
        if (line) line_frame(line, &uf);
        int p = hub_kitty_place(g.kitty, *hub->hd);
        if (!hub->scene_on && hub_at_fred(g.kitty, *hub->hd)) {
            caption_frame("Frederick", !(hub->progress.stripes & DISKS) ? "fire: talk" : hub->progress.stripes & DISKS & ~hub->progress.authors ? "fire: a floppy for him!" : "fire: play his disks", &uf);
        }
        if (hub->scene_on == SC_CREDITS) credits_frame(hub->scene_tick, &uf);
        else if (hub->scene_on == SC_CONTRIBS) {
            if (hub->scene_tick < CONTRIBS_TICKS / 2) caption_frame("The Contribs arrive", "They wrote the disks and READMEs", &uf);
            else caption_frame("Each will hold one lock", "All in the same order", &uf);
        } else if (p >= 0 && (u32)p < g.count) {
            char name[40], does[40] = {};            // D310: what is behind the door, and what for
            const StoryCore& sc = STORY_CORE[(u32)p % STORY_CORES];
            if (g.ch[p].open) {
                rt_fmt(name, sizeof name, "%s", sc.name);
                rt_fmt(does, sizeof does, g.ch[p].won < g.ch[p].rooms ? "fire: wake %s" : "%s is awake", sc.module);
            } else rt_fmt(name, sizeof name, "%s is closed", sc.name);
            caption_frame(name, does, &uf);
        }
        r_append_ui(r, uf);
    } else if (iso) {
        // M4j D270: the iso room adds its border, then the requester or the
        // hint exactly as the flat branch adds them.
        iso_border(view, session_recording(sess), &uf);
        if (lives) lives_frame(lives_left(*lives), LIVES, &uf);
        if (sess.req_open) requester_frame(sess.req_sel, &uf);
        if (line) line_frame(line, &uf);
        if (uf.nquad) r_append_ui(r, uf);
    } else if (era && art_room(view, w, h, era, session_recording(sess), &af, &glide)) {
        // M4l D278: the flat room with artwork — its rects first, then the
        // requester or the hint exactly as the other branches add them.
        uf.nrect = 0;
        uf.nquad = 0;
        if (lives) lives_frame(lives_left(*lives), LIVES, &uf);
        if (sess.req_open) requester_frame(sess.req_sel, &uf);
        if (line) line_frame(line, &uf);
        if (disk) {                                      // D314: a floppy on its cell, a little up and down
            RoomLayout l;
            room_layout(w, h, &l);
            float c = (float)l.cell, u = c / 16.0f, x = (float)l.ox + (float)disk->disk_x * c, y = (float)l.oy + (float)disk->disk_y * c + ((tick / 20u) & 1u ? u : 0.0f);
            const float part[4][4] = { { 3, 3, 13, 13 }, { 5, 3, 11, 6 }, { 8, 4, 10, 6 }, { 5, 8, 11, 13 } };
            const u8 pal[4] = { 7, 13, 0, 13 };
            for (u32 i = 0; i < 4 && af.n < ART_QUADS_MAX; i++) {
                UiQuad q = {};
                q.x0 = x + part[i][0] * u; q.y0 = y + part[i][1] * u; q.x1 = x + part[i][2] * u; q.y1 = y + part[i][3] * u;
                q.pal = pal[i];
                g_art_q[af.n++] = q;
            }
        }
        std::memcpy(g_art_q + af.n, uf.quads, uf.nquad * sizeof(UiQuad));
        r_append_quads(r, af.q, af.n + uf.nrect, af.n + uf.nquad);
    } else if (room_frame(view, w, h, session_recording(sess), &uf, &glide)) {
        if (sess.req_open) requester_frame(sess.req_sel, &uf);
        if (line) line_frame(line, &uf);
        r_append_ui(r, uf);
    }
    UIRects ui;
    std::memset(&ui, 0, sizeof ui);
    ui.quads = 1;
    r_overlay(r, ui, 1);
    r_present(r);
}

// D351: a disk she has and he has not told about yet, or 0.
static u32 disk_told(const RunArgs& a) {
    u32 d = a.progress.stripes & DISKS & ~a.progress.authors;
    return d & (~d + 1u);                // the lowest
}

// D311: the pages' part that shows, and its page.
static u32 scene_part(const RunArgs& a) {
    u32 c = (u32)(a.chapter - a.chaps);
    if (a.scene_on == SC_FRED) { u32 d = disk_told(a); return d == DISK_1 ? PART_DISK1 : d == DISK_2 ? PART_DISK2 : d ? PART_DISK3 : PART_FRED; }
    if (a.scene_on == SC_README) return PART_README;
    if (a.scene_on == SC_BOSS) return c == 1u ? PART_BOSS2 : PART_BOSS1;
    if (a.scene_on == SC_PUSH) return a.scr.done ? PART_MOVES : PART_PUSH;
    return a.scene_on == SC_CORE ? PART_CORE + c : a.scene_on == SC_FREED ? PART_FREE + c : (u32)PART_OPENING;
}

static void menu_art(RunArgs& a, bool fred = false);

// D298, D302, D308: the warm reboot, the README and the story's pages have the screen to themselves.
static void render_page(RunArgs& a, u32 tick) {
    RendCtx& r = *a.r;
    const StoryPage* page = a.scene_on >= SC_OPENING || a.scene_on == SC_README ? story_page(g_story, scene_part(a), a.scene_page) : 0;
    bool back = page && (page->picture == PIC_KATHY || page->picture == PIC_FRED);   // the menu's picture of her, or his, in the era's style
    if (back) { menu_art(a, page->picture == PIC_FRED); back = a.art; }
    a.scene->nv = a.scene->ni = a.scene->ndraw = 0;
    r_splash_want(r, back);
    r_begin(r, 0, tick);
    r_draw(r, a.scene->dl, 1);
    if (back) r_splash_draw(r);
    r_splash_want(r, false);
    UiFrame uf;
    if (page) {
        u32 era = story_era(scene_part(a), a.menu_level);    // D341
        r_page_colours(r, STORY_COLOUR[era - 1]);
        u32 nr = 0, nq = story_frame(*page, era, a.scene_page, story_count(g_story, scene_part(a)), a.chapter->count, g_art_q, ART_QUADS_MAX, &nr);
        r_append_quads(r, g_art_q, nr, nq);
    } else if (a.scene_on == SC_DISK) {
        u32 nr = 0, nq = boing_frame(a.boing, g_art_q, ART_QUADS_MAX, &nr);
        r_append_quads(r, g_art_q, nr, nq);
    } else if (a.scene_on == SC_DIG) {
        u32 nr = 0, nq = dig_frame(a.dig, g_art_q, ART_QUADS_MAX, &nr);
        r_append_quads(r, g_art_q, nr, nq);
    } else if (a.scene_on == SC_SCREENS) {
        r_page_colours(r, SCR_COLOUR);
        u32 nr = 0, nq = scr_frame(a.scr, g_art_q, ART_QUADS_MAX, &nr);
        r_append_quads(r, g_art_q, nr, nq);
    } else if (a.scene_on == SC_CLICKS) {
        r_page_colours(r, CLK_COLOUR);
        u32 nr = 0, nq = clk_frame(a.clk, g_art_q, ART_QUADS_MAX, &nr);
        r_append_quads(r, g_art_q, nr, nq);
    } else if (a.scene_on == SC_BEAM) {
        const bool boss = a.beam.level == BEAM_BOSS;
        r_page_colours(r, boss ? COP_COLOUR : BEAM_COLOUR);
        u32 nr = 0, nq = boss ? cop_frame(a.cop, g_art_q, ART_QUADS_MAX, &nr) : beam_frame(a.beam, g_art_q, ART_QUADS_MAX, &nr);
        r_append_quads(r, g_art_q, nr, nq);
    } else if (a.scene_on == SC_SHELF) {
        shelf_frame(a.progress.stripes, a.shelf, &uf);
        r_append_ui(r, uf);
    } else if (reboot_frame(a.scene_tick, &uf)) r_append_ui(r, uf);
    UIRects ui;
    std::memset(&ui, 0, sizeof ui);
    ui.quads = 1;
    r_overlay(r, ui, 1);
    r_present(r);
}

static bool disk_lies(const RunArgs& a);

// The room, or the hub while Kitty is in it.
static void render_play(RunArgs& a, u32 tick) {
    if ((a.scene_on == SC_REBOOT || a.scene_on == SC_README || a.scene_on >= SC_DISK) && !(a.menu && a.menu->open)) { render_page(a, tick); return; }
    render_room(*a.r, *a.scene, *a.session, *a.ghost, *a.glide, a.room_w, a.room_h, tick, a.menu, a.set,
                bottom_line(a), a.art, a.in_hub ? &a : 0, a.iso_on ? a.iso : 0, a.flat_era, disk_lies(a) ? a.room_src : 0,
                lives_on(a) ? &a.progress : 0);
}

// M3w D235: one step of the room. With a log it is the next record through
// session_tick_line, then verb_commit when its verb is not 0 — the record
// form kitty-hash --session replays. After the last record, or after a win
// or a loss, the replay steps no more. Without a log it is session_tick.
static void room_reset(RunArgs& a);
static void life_lose(RunArgs& a, const char* why);
static void game_era(RunArgs& a);
// The World that is drawn: the preview's while a recording is open.
static const World& drawn_world(RunArgs& a) {
    Session& s = *a.session;
    ghost_update(*a.ghost, s.world, s.store.fork, s.fork_slot, s.rec_len, s.forks, session_recording(s));
    return a.ghost->on ? a.ghost->w : s.world;
}

static bool disk_lies(const RunArgs& a) {      // only in the game, and until it is found
    return a.chaps && a.room_src->disk && !(a.progress.stripes & DISK_1);
}

// M4f D254: a win in a chapter remembers the room — its flag is set once and the save written. A
// failure keeps the flag in memory, so the next win writes it too; a bit already set writes nothing.
static void room_won(RunArgs& a) {
    int bit = chapter_bit(*a.chapter, a.chapter_i);
    if (bit < 0 || (a.progress.flags >> bit) & 1ull) return;
    a.progress.flags |= 1ull << (u32)bit;
    if (a.scene_on == SC_DIG && !(a.progress.stripes & DISK_2)) {     // D351
        a.progress.stripes |= DISK_2;
        a.dig.prize = 1;
        LOGF(*a.plat, "disk_found n=2");
    }
    if (a.scene_on == SC_CLICKS && a.clk.level == CLK_BOSS && !(a.progress.stripes & DISK_3)) {   // D362
        a.progress.stripes |= DISK_3;
        a.clk.prize = 1;
        LOGF(*a.plat, "disk_found n=3");
    }
    if (chapter_won(*a.chapter, a.progress.flags) == a.chapter->count) lives_set(a.progress, LIVES);   // D330
    if (sv_save(*a.plat, a.save_root, a.progress, a.game)) {
        LOGF(*a.plat, "progress_saved flags=%016llx", (unsigned long long)a.progress.flags);
    } else {
        LOGF(*a.plat, "progress_save_failed root=%s", a.save_root);
    }
}

static void room_safe(RunArgs& a);
static void room_step(RunArgs& a) {
    Session& s = *a.session;
    if (a.room_log) {
        if (a.room_log_i >= a.room_log_n) { a.room_done = true; return; }
        const u8* rec = a.room_log + (size_t)a.room_log_i * 4u;
        a.room_log_i++;
        InputLine l;
        l.dir = rec[0];
        l.fire = rec[1];
        session_tick_line(s, l);
        if (rec[2]) verb_commit(s.world, (VerbId)rec[2], rec[3]);
    } else {
        // D285: the phase of the one who walks: Kitty, or the clone that is being recorded.
        const World& w = drawn_world(a);
        const CloneRec* c = a.ghost->on ? &w.clone[a.ghost->slot] : 0;
        u32 ways = c ? session_ways(w, c->cur_x, c->cur_y) : session_ways(w, w.player.cell_x, w.player.cell_y);
        session_keys(s, c ? c->pad0 : w.player.state, true, ways);
        session_tick(s);
        if (a.hint) a.hint--;
        if (s.retry) room_reset(a);
    }
    if (s.world.player.win && a.chapter) room_won(a);
    // D314: she walks over the floppy; the save has it at once, also when the room is lost after it.
    const RoomSource& src = *a.room_src;
    if (disk_lies(a) && s.world.player.cell_x == src.disk_x && s.world.player.cell_y == src.disk_y) {
        a.progress.stripes |= DISK_1;
        a.found = FOUND_TICKS;
        bool ok = !a.save_root || sv_save(*a.plat, a.save_root, a.progress, a.game);
        LOGF(*a.plat, ok ? "disk_found n=1" : "disk_found n=1 save=failed");
    }
    if (a.found) a.found--;
    room_safe(a);
    // D337: the log tells how the fight went.
    static u32 fight = 0;
    const World& bw = s.world;
    const Entity* b = sim_boss(bw);
    u32 now = b ? 1u + session_boss_left(bw) * 100u + session_boss_doors(bw) * 10u + (sim_boss_shut(bw) ? 2u : 0u) : 0u;
    if (now != fight && (b || fight)) LOGF(*a.plat, "boss tick=%u hits_left=%u doors_left=%u shut=%u", bw.head.tick, session_boss_left(bw), session_boss_doors(bw), b && sim_boss_shut(bw) ? 1u : 0u);
    fight = now;
    static u32 out = 0;                                // D339
    u32 lie = 0;
    for (const Entity& e : bw.ent) if (e.dir) lie |= e.kind == E_BOSS ? 1u : 2u;
    if (lie & ~out) LOGF(*a.plat, "out tick=%u who=%s", bw.head.tick, (lie & ~out) & 1u ? "boss" : "guard");
    out = lie;
    if (b && bw.player.lose) {
        i32 dx = b->x - (i32)(bw.player.cell_x << 16), dy = b->y - (i32)(bw.player.cell_y << 16);
        bool it = dx < 40000 && dx > -40000 && dy < 40000 && dy > -40000;
        LOGF(*a.plat, "caught tick=%u by=%s", bw.head.tick, it ? "boss" : "guard");
    }
    if (s.world.player.lose && lives_on(a)) life_lose(a, "caught");
    if (s.world.player.win || s.world.player.lose) a.room_done = true;
    // A replay of a log shows the World itself, on whole cells: its pictures are compared.
    if (!a.room_log) glide_step(*a.glide, drawn_world(a), s.store.fork);
}

// A scene ends whatever way the game goes on: the music has its channels back (D301), and the
// residents their routes.
static void scene_end(RunArgs& a) {
    if (!a.scene_on) return;
    if (a.scene_on == SC_SWARM && a.au->opened) for (u8 c = 0; c < 4; c++) mod_mute(*a.au, c, false);
    if (a.scene_on == SC_CONTRIBS) hub_init(*a.hub, *a.hf, *a.hd, *a.hub_world, a.hf->rw, a.hf->rh);
    if (a.scene_on >= SC_OPENING && a.own_music) a.au->fade = FADE_TICKS;
    a.scene_on = SC_NONE;
}

// M4i D266: what the hub shows, from the progress.
static void hub_fill(RunArgs& a) {
    HubGame& g = a.hub_game;
    g.count = a.chap_n;
    for (u32 i = 0; i < a.chap_n; i++) {
        g.ch[i].rooms = (u8)a.chaps[i].count;
        g.ch[i].won = (u8)chapter_won(a.chaps[i], a.progress.flags);
        g.ch[i].open = i == 0 || g.ch[i - 1].won == g.ch[i - 1].rooms;
    }
}

// D362: Chapter 2 was three clone rooms, with its first three flags. Who won those has the chapter.
static void progress_old(const RunArgs& a, Progress& p) {
    if (a.chap_n < 2 || !a.chaps[1].first) return;
    const ChapterDef& c = a.chaps[1];
    u64 old = ((1ull << c.first) - 1u) << 12;
    if ((p.flags & old) == old) for (u32 i = 0; i < c.count; i++) p.flags |= 1ull << (u32)chapter_bit(c, i);
    if (chapter_won(c, p.flags) == c.count) p.stripes |= DISK_3;
}

// Kitty in the hub, at the first open chapter that is not finished (the last one when
// all are).
static void hub_enter(RunArgs& a) {
    a.over = false;
    if (!lives_left(a.progress)) lives_set(a.progress, LIVES);
    if (a.chaps[0].count > 11 && a.progress.flags >> 11 & 1u) a.progress.stripes |= DISK_2;   // D351: won before it left one
    progress_old(a, a.progress);
    hub_fill(a);
    u32 at = 0;
    while (at + 1 < a.chap_n && a.hub_game.ch[at].won == a.hub_game.ch[at].rooms) at++;
    hub_kitty_init(a.hub_game.kitty, *a.hd, at);
    a.in_hub = true;
    scene_end(a);
    LOGF(*a.plat, "hub=open at=%s", a.hd->place[at].name);
    game_era(a);
}

// One tick of the hub.
static void hub_step(RunArgs& a) {
    hub_tick(*a.hub, *a.hf);
    if (a.scene_on == SC_CONTRIBS) {     // D302: they all come to the Heart and stand around it
        const FlowField& f = a.hf->cache.f[a.hd->place_count - 1];
        for (u32 i = 0; i < a.hub->res_count; i++) {
            HubResident& r = a.hub->res[i];
            if (r.timer == 0 && ff_dist(f, r.x, r.y) <= 1 + i % 2) { r.mode = HUB_DWELL; r.timer = CONTRIBS_TICKS; }
        }
    }
    if (a.scene_on) return;              // Kitty rests while a scene shows
    // Kitty may leave the cell in the tick that ends the timer; no step is given up here.
    const HubKitty& k = a.hub_game.kitty;
    session_keys(*a.session, k.timer > 1 ? TICKS_PER_CELL - 1 : 0, false, session_ways(*a.hub_world, k.x, k.y));
    hub_kitty_tick(a.hub_game.kitty, *a.hub_world, a.hf->rw, a.hf->rh, a.session->in.dir);
    if (a.hint) a.hint--;
}

// M4e D250: open a room — parse, layout, compile with id 0 and the quad
// bound (REQ_QUADS beside the bound for a room that has a requester). The
// scratch World is filled from the compiled room for the bound; it is the
// preview's World, never one on the stack. Returns 0, or the refusal's
// reason: parse, size or quads.
static const char* room_open(const char* path, RoomSource& src, RoomBin& bin, World& scratch) {
    if (!room_parse_file(path, &src)) return "parse";
    RoomLayout lay;
    if (!room_layout(src.w, src.h, &lay)) return "size";
    room_compile(src, &bin, 0);
    lv_world_from_room(scratch, bin);
    u32 dialog = scratch.req[0].id != 0 ? REQ_QUADS : 0u;
    if (room_quads_max(scratch, src.w, src.h) + dialog > UI_QUAD_MAX) return "quads";
    return 0;
}

// M3x D238: R starts the room again — after a win, after a loss, and while
// recording. The session is re-initialised and the engine's compiled room
// reloaded; the preview goes off and the replay flag clears. room_keys
// keeps dropping the key, so the session never sees it.
static void room_reset(RunArgs& a) {
    Session& s = *a.session;
    a.safe_n = 0;
    session_restart(s, *a.room_bin);
    a.ghost->on = false;
    std::memset(a.glide, 0, sizeof *a.glide);
    a.room_done = false;
    a.retry_n++;
    LOGF(*a.plat, "room_retry n=%u", a.retry_n);
}

// M4p D287: a press of the rewind key goes one second back, also after a loss or a win and
// out of a recording (D280). The session holds nine seconds; past them it stays at the oldest.
constexpr u32 REWIND_STEP = 50, SAFE_TICKS = 100;
static World g_safe[2] = {};
static void room_rewind(RunArgs& a, u32 back = REWIND_STEP) {
    Session& s = *a.session;
    u32 now = s.world.head.tick;
    session_rewind(s, now > back ? now - back : 0);
    a.ghost->on = false;
    std::memset(a.glide, 0, sizeof *a.glide);
    a.room_done = false;
    while (a.safe_n && g_safe[a.safe_n - 1].head.tick > s.world.head.tick) a.safe_n--;
    LOGF(*a.plat, "room_rewind from=%u to=%u", now, s.world.head.tick);
}

// D336: every two seconds, while the room can still be won, the last two Worlds are kept. When it can
// no longer be won she goes back to the older one, however long ago it was lost.
static void room_safe(RunArgs& a) {
    const World& w = a.session->world;
    if (w.head.tick % SAFE_TICKS || a.session->req_open || w.player.win || w.player.lose || session_shut_in(w)) return;
    for (u32 c = 0; c < MAX_CLONES; c++) if (w.clone[c].active) return;      // their records are the session's
    if (session_recording(*a.session) || (a.safe_n && g_safe[a.safe_n - 1].head.tick == w.head.tick)) return;
    if (a.safe_n == 2) g_safe[0] = g_safe[--a.safe_n];
    g_safe[a.safe_n++] = w;
}

static void room_unlose(RunArgs& a) {
    if (!a.safe_n) { room_reset(a); return; }
    u32 now = a.session->world.head.tick;
    sim_boss_home(g_safe[0]);                         // D337: nor does it wait there
    session_put(*a.session, *a.room_bin, g_safe[0]);
    a.safe_n = 1;
    a.ghost->on = false;
    std::memset(a.glide, 0, sizeof *a.glide);
    a.room_done = false;
    LOGF(*a.plat, "room_back from=%u to=%u", now, a.session->world.head.tick);
}

// The room that room_open read is played from its start.
static void room_begin(RunArgs& a) {
    a.over = false;
    a.safe_n = 0;
    if (!lives_left(a.progress)) lives_set(a.progress, LIVES);
    session_restart(*a.session, *a.room_bin);
    a.ghost->on = false;
    std::memset(a.glide, 0, sizeof *a.glide);
    a.room_done = false;
    a.room_w = a.room_bin->w;
    a.room_h = a.room_bin->h;
}

static void room_goto(RunArgs& a, u32 i);

// D304, D306: the game's own music: the splash's theme, and the scenes' file. The sound device is
// opened for the first; without it, or without the file, they are silent. A --music file plays
// on instead.
static bool music_play(RunArgs& a, const char* path) {
    Audio& au = *a.au;
    if (au.mp.loaded && !a.own_music) a.sound = false;
    if (!a.sound) return false;
    au.fade = 0;
    if (a.song == path) return true;
    if (a.song_data) { mod_free(au); plat_free(a.song_data); a.song_data = 0; }
    a.song = 0;
    size_t n = 0;
    if (plat_read_path(path, &a.song_data, &n, plat_alloc_fn(*a.plat))) mod_load(au, a.song_data, n);
    if (!au.mp.loaded) { LOGF(*a.plat, "song_bad path=%s", path); return false; }
    if (!au.opened) aud_open(au, 48000, 2);
    a.sound = a.own_music = au.opened;
    a.song = path;
    return au.opened;
}

static void scene_music(RunArgs& a) {
    static const char* const file = "data/music/ending.mod";
    if (!a.scene_on || a.splash_on) return;      // after the splash, not over it
    bool first = a.sound && a.song != file, on = music_play(a, file);
    if (first) LOGF(*a.plat, "scene_music=%s", on ? "on" : "off");
    const u8 order[] = { 8, 0, 2, 3, 4, 5, 3, 0, 3, 3, 3, 2, 2, 5, 3, 0, 3 };   // by SceneId, see tools/gen_ending_mod.py
    if (on) mod_order(*a.au, order[a.scene_on]);
}

// D334: Frederick has told about Boing!; from now on he starts it at once.
static void disk_mine(RunArgs& a, u32 disk) {
    if (a.progress.authors & disk) return;
    a.progress.authors |= disk;
    if (a.save_root && !sv_save(*a.plat, a.save_root, a.progress, a.game)) LOGF(*a.plat, "progress_save_failed root=%s", a.save_root);
}

static void scene_go(RunArgs& a, u8 id) {
    static const char* const name[] = { "none", "swarm", "readme", "contribs", "reboot", "credits", "disk", "dig", "shelf", "screens", "clicks", "beam", "opening", "core", "freed", "fred", "boss", "push" };
    if (id == SC_SWARM) {
        const char* why = room_open("data/story/swarm.room", *a.room_src, *a.room_bin, a.ghost->w);
        if (why) {
            LOGF(*a.plat, "room_refused path=data/story/swarm.room reason=%s", why);
            id = SC_README;
        } else {
            room_begin(a);
            game_era(a);
        }
    }
    if (id == SC_README && !story_count(g_story, PART_README)) id = SC_CONTRIBS;   // no story file
    if (id == SC_CONTRIBS || id == SC_CREDITS) hub_enter(a);
    if (id == SC_CONTRIBS) {
        for (u32 i = 0; i < a.hub->res_count; i++) {
            HubResident& r = a.hub->res[i];
            r.stops = 1;
            r.stop = 0;
            r.route[0].place = a.hd->place_count - 1;
            r.route[0].dwell = CONTRIBS_TICKS;
            r.mode = HUB_WALK;
            r.timer = 0;
        }
    }
    bool plays = (id == SC_CORE && a.scene_on == SC_OPENING) || (a.scene_on == SC_FRED && (id == SC_DISK || id == SC_SHELF)) || (a.scene_on == SC_SHELF && id == SC_DISK) ||
                 (a.scene_on == SC_PUSH && id == SC_SCREENS) || (a.scene_on == SC_SCREENS && id == SC_PUSH);   // one piece for both
    scene_end(a);
    a.scene_on = id;
    a.scene_tick = a.scene_page = 0;
    if (id == SC_DISK) boing_init(a.boing);
    if (id == SC_DIG) dig_init(a.dig);
    if (id == SC_CLICKS) clk_init(a.clk);
    if (id == SC_BEAM) { beam_load(a.beam, 0); cop_init(a.cop); }
    if (id == SC_SHELF) {                        // the one played last, or the first she has
        while (a.shelf < SHELF_DISKS && !(a.progress.stripes >> a.shelf & 1u)) a.shelf++;
        if (a.shelf >= SHELF_DISKS) a.shelf = a.progress.stripes & DISK_1 ? 0 : a.progress.stripes & DISK_2 ? 1 : 2;
        a.shelf_dir = 0xFF;                      // an arrow held on the way in counts when it is let go
    }
    a.kick = false;
    LOGF(*a.plat, "scene=%s", name[id]);
    if (plays) a.au->fade = 0;
    else scene_music(a);
}

// D350: a chapter's last room with a boss is the digging game's Level Seven, with the chapter's lives.
static void boss_go(RunArgs& a) {
    scene_go(a, SC_DIG);
    dig_boss(a.dig, lives_left(a.progress), lives_count(a));
}

// D362: a level of The Lost Clicks as the chapter's room. The music plays on from level to level.
static void clicks_go(RunArgs& a, u32 level) {
    if (a.scene_on != SC_CLICKS) scene_go(a, SC_CLICKS);
    clk_init(a.clk, level - 1);
    a.clk.chapter = 1;
}

static void dig_leave(RunArgs& a);
// What comes after the scene that shows: by itself, or by FIRE.
static void scene_next(RunArgs& a) {
    if (a.scene_on == SC_SWARM) scene_go(a, SC_README);
    else if (a.scene_on == SC_README) scene_go(a, SC_CONTRIBS);
    else if (a.scene_on == SC_REBOOT) scene_go(a, SC_CREDITS);
    else if (a.scene_on == SC_CONTRIBS) {
        a.progress.flags |= STORY_SEEN;
        if (!sv_save(*a.plat, a.save_root, a.progress, a.game)) LOGF(*a.plat, "progress_save_failed root=%s", a.save_root);
        scene_go(a, SC_NONE);
        a.in_hub = false;
        room_goto(a, a.chapter->count - 1);
    } else if (a.scene_on >= SC_OPENING && a.scene_page + 1 < story_count(g_story, scene_part(a))) {
        a.scene_page++;
    } else if (a.scene_on == SC_OPENING) {
        scene_go(a, SC_CORE);
    } else if (a.scene_on == SC_CORE) {
        scene_go(a, SC_NONE);
        room_goto(a, chapter_resume(*a.chapter, a.progress.flags));
    } else if (a.scene_on == SC_FRED && disk_told(a)) {
        u32 d = disk_told(a);
        disk_mine(a, d);                             // D334: from now on it is on his shelf
        a.shelf = d == DISK_1 ? 0 : d == DISK_2 ? 1 : 2;
        scene_go(a, d == DISK_1 ? SC_DISK : d == DISK_2 ? SC_DIG : SC_CLICKS);
    } else if (a.scene_on == SC_SHELF) {
        if (a.shelf < SHELF_DISKS && !(a.progress.stripes >> a.shelf & 1u)) return;   // still lost
        scene_go(a, a.shelf == 0 ? SC_DISK : a.shelf == 1 ? SC_DIG : a.shelf == 2 ? SC_CLICKS : SC_NONE);
    } else if (a.scene_on == SC_FREED) {
        scene_go(a, SC_NONE);
        hub_enter(a);
    } else if (a.scene_on == SC_BOSS && chapter_clicks(*a.chapter, a.chapter_i)) clicks_go(a, chapter_clicks(*a.chapter, a.chapter_i));
    else if (a.scene_on == SC_BOSS) boss_go(a);
    else if (a.scene_on == SC_PUSH) { if (a.scr.done) dig_leave(a); else scene_go(a, SC_SCREENS); }
    else scene_go(a, SC_NONE);
}

// FIRE in a scene that is not played: on to the next. In Boing! it kicks the ball until all are caught.
static void game_start(RunArgs& a);
static void room_next(RunArgs& a);
static void life_lose(RunArgs& a, const char* why);
// Out of the digging game: to the village she plays it from.
static void dig_leave(RunArgs& a) {
    scene_go(a, SC_NONE);
    if (!a.in_hub) game_start(a);
}

constexpr u32 WON_TICKS = 60;            // D351: a kick just after the last floppy does not leave Boing!
static void scene_fire(RunArgs& a) {
    if (a.scene_on == SC_SCREENS) { if (a.scr.done) dig_leave(a); return; }
    if (a.scene_on == SC_BEAM) { if (a.beam.level == BEAM_BOSS && a.cop.done) dig_leave(a); return; }
    if (a.scene_on == SC_CLICKS) {
        if (a.clk.done && a.clk.chapter) { scene_end(a); room_next(a); }
        else if (a.clk.done) dig_leave(a);
        return;
    }
    if (a.scene_on == SC_DIG) {
        if (a.dig.over) room_goto(a, 0);             // D330: the chapter's rooms are to be won again
        else if (a.dig.done && a.dig.alone) { scene_end(a); room_next(a); }
        else if (a.dig.done) dig_leave(a);
        return;
    }
    if (a.scene_on == SC_DISK && !boing_done(a.boing)) a.kick = true;
    else if (a.scene_on == SC_DISK && a.scene_tick < WON_TICKS) return;
    else scene_next(a);
}

// D349: a sound per DigNoise. Square, triangle or noise; the pitches in Hz.
static const Sfx k_dig_sfx[DN_COUNT] = {
    { SW_NOISE, 1, 9, 2, 25, { 900, 500 } },                    // dig
    { SW_SQUARE, 0, 14, 2, 45, { 988, 1319 } },                 // byte
    { SW_TRI, 1, 40, 2, 55, { 150, 55 } },                      // a block lands
    { SW_NOISE, 1, 14, 2, 50, { 260, 180 } },                   // push
    { SW_NOISE, 1, 34, 3, 130, { 900, 300, 60 } },              // crushed
    { SW_SQUARE, 0, 18, 4, 90, { 440, 370, 311, 220 } },        // caught
    { SW_NOISE, 1, 28, 2, 100, { 1500, 200 } },                 // a guard bursts
    { SW_SQUARE, 1, 24, 3, 90, { 620, 180, 90 } },              // the boss is hit
    { SW_SQUARE, 1, 26, 5, 160, { 70, 180, 80, 240, 60 } },     // it breaks out
    { SW_SQUARE, 0, 16, 3, 90, { 659, 784, 1047 } },            // the way out opens
    { SW_SQUARE, 0, 18, 4, 100, { 523, 659, 784, 1047 } },      // out
    { SW_TRI, 1, 12, 2, 45, { 110, 170 } },                     // the leak grows
    { SW_SQUARE, 0, 16, 3, 40, { 523, 1047, 1568 } },           // the exchange
    { SW_SQUARE, 0, 18, 5, 80, { 784, 988, 1175, 1568, 1976 } },// a life
    { SW_SQUARE, 0, 20, 5, 170, { 523, 659, 784, 1047, 1319 } } // won
};

// D353: a sound per ScrNoise.
static const Sfx k_scr_sfx[SN_COUNT] = {
    { SW_NOISE, 1, 14, 4, 32, { 190, 420, 300, 150 } },         // she pushes: it sticks, and scrapes on
    { SW_SQUARE, 1, 10, 2, 40, { 130, 98 } },                   // it can not
    { SW_NOISE, 1, 24, 4, 65, { 260, 420, 120, 70 } },          // she lifts it, and it falls behind or before the others
    { SW_SQUARE, 0, 14, 2, 45, { 988, 1319 } },                 // a message
    { SW_SQUARE, 0, 16, 3, 90, { 659, 784, 1047 } },            // the way out opens
    { SW_SQUARE, 0, 18, 4, 100, { 523, 659, 784, 1047 } },      // out
    { SW_TRI, 0, 10, 2, 45, { 440, 330 } },                     // undo
    { SW_SQUARE, 0, 20, 5, 170, { 523, 659, 784, 1047, 1319 } },// won
    { SW_SQUARE, 0, 12, 2, 30, { 1760, 1319 } }                 // D355: a click, and the window goes by itself
};

static void scr_play(RunArgs& a) {
    static const char* const name[] = { "", "level", "out", "undo", "again", "won", "hint", "wakes" };
    session_keys(*a.session, scr_phase(a.scr), false);
    scr_tick(a.scr, a.session->in.dir, (a.session->in.fire & FIRE_BIT) != 0, a.dig_back, a.dig_again, a.scr_help);
    a.dig_back = a.dig_again = a.scr_help = false;
    if (a.au->opened) for (u32 n = 0; n < SN_COUNT; n++) if (a.scr.noise >> n & 1u) sfx_play(*a.au, k_scr_sfx[n]);
    if (a.scr.event) LOGF(*a.plat, "screens level=%u ticks=%u %s moves=%u", a.scr.level + 1u, a.scr.ticks, name[a.scr.event], a.scr.moves);
    if (a.scr.done && a.story) scene_go(a, SC_PUSH);   // D355: Intuition wakes
}

// D356: a sound per ClkNoise.
static const Sfx k_clk_sfx[KN_COUNT] = {
    { SW_TRI, 0, 14, 2, 40, { 330, 440 } },                     // a sign turns
    { SW_NOISE, 1, 18, 2, 45, { 300, 160 } },                   // the plank
    { SW_SQUARE, 1, 12, 3, 50, { 196, 262, 330 } },             // the gate
    { SW_SQUARE, 0, 12, 2, 40, { 1319, 1760 } },                // one is home
    { SW_TRI, 1, 24, 2, 130, { 700, 90 } },                     // one falls
    { SW_SQUARE, 1, 10, 2, 80, { 196, 147 } },                  // the wrong program
    { SW_SQUARE, 0, 18, 4, 100, { 523, 659, 784, 1047 } },      // enough of them
    { SW_SQUARE, 0, 16, 4, 110, { 330, 262, 220, 165 } },       // too many lost
    { SW_TRI, 0, 10, 2, 45, { 440, 330 } },                     // again
    { SW_SQUARE, 0, 20, 5, 170, { 523, 659, 784, 1047, 1319 } }, // won
    { SW_NOISE, 1, 24, 2, 60, { 500, 120 } },                   // D359: the pointer pokes the board
    { SW_SQUARE, 0, 18, 3, 45, { 392, 523, 880 } },             // she pounces
    { SW_SQUARE, 0, 20, 5, 80, { 392, 523, 659, 784, 1047 } },  // she has it
    { SW_TRI, 0, 24, 4, 200, { 262, 392, 523, 784 } }           // Intuition wakes
};

static void clk_play(RunArgs& a) {
    static const char* const name[] = { "", "level", "out", "over", "again", "won" };
    session_keys(*a.session, clk_phase(a.clk), false);
    u32 lvl = a.clk.level, home = a.clk.home, lost = a.clk.lost, ticks = a.clk.ticks, caught = a.clk.ptr.hits;
    clk_tick(a.clk, a.session->in.dir, (a.session->in.fire & FIRE_BIT) != 0, a.dig_again);
    a.dig_back = a.dig_again = a.scr_help = false;
    if (a.au->opened) for (u32 n = 0; n < KN_COUNT; n++) if (a.clk.noise >> n & 1u) sfx_play(*a.au, k_clk_sfx[n]);
    if (a.clk.event) LOGF(*a.plat, "clicks level=%u %s home=%u lost=%u ticks=%u caught=%u", lvl + 1u, name[a.clk.event], home, lost, ticks, caught);
    if (a.clk.chapter && a.clk.event == KE_OUT) room_won(a);                               // D362
    if (a.clk.chapter && a.clk.event == KE_DONE && a.clk.level != CLK_BOSS) room_next(a);   // the boss waits for FIRE
}

// D367: a sound per BeamNoise.
static const Sfx k_beam_sfx[BN_COUNT] = {
    { SW_SQUARE, 1, 10, 2, 30, { 523, 392 } },                  // red
    { SW_SQUARE, 1, 10, 2, 30, { 392, 523 } },                  // blue
    { SW_TRI, 0, 10, 2, 40, { 294, 440 } },                     // a jump
    { SW_SQUARE, 0, 14, 3, 45, { 784, 988, 1319 } },            // a line of the list
    { SW_TRI, 0, 14, 3, 35, { 880, 1175, 880 } },               // the Copper
    { SW_NOISE, 1, 26, 3, 90, { 420, 240, 100 } },              // caught
    { SW_SQUARE, 0, 18, 4, 100, { 523, 659, 784, 1047 } },      // out
    { SW_TRI, 0, 10, 2, 45, { 440, 330 } }                      // again
};

// D369: a sound per CopNoise.
static const Sfx k_cop_sfx[PN_COUNT] = {
    { SW_TRI, 1, 6, 2, 22, { 900, 600 } },                      // paint
    { SW_SQUARE, 1, 9, 2, 28, { 660, 880 } },                   // a tile
    { SW_SQUARE, 1, 7, 1, 30, { 165 } },                        // the wrong colour
    { SW_SQUARE, 0, 14, 3, 45, { 784, 988, 1319 } },            // a column, or the brush
    { SW_TRI, 1, 10, 2, 30, { 440, 587 } },                     // a blot of her colour
    { SW_NOISE, 1, 26, 3, 80, { 420, 240, 100 } },              // one of the other
    { SW_SQUARE, 0, 12, 3, 60, { 1175, 880, 1175 } },           // a brush comes
    { SW_NOISE, 1, 18, 2, 60, { 240, 420 } },                   // it wipes a tile
    { SW_SQUARE, 0, 16, 4, 110, { 330, 262, 220, 165 } },       // the beam is there
    { SW_SQUARE, 0, 18, 4, 100, { 523, 659, 784, 1047 } },      // finished
    { SW_SQUARE, 0, 20, 5, 170, { 523, 659, 784, 1047, 1319 } } // won
};

static void cop_play(RunArgs& a) {
    static const char* const name[] = { "", "out", "over", "again", "won" };
    const u32 held = a.session->keys.held, left = a.cop.left, ticks = a.cop.ticks, hits = a.cop.hits;
    cop_tick(a.cop, held ? held : a.session->in.dir, (a.session->in.fire & FIRE_BIT) != 0, a.dig_again);
    a.dig_back = a.dig_again = a.scr_help = false;
    if (a.au->opened) for (u32 n = 0; n < PN_COUNT; n++) if (a.cop.noise >> n & 1u) sfx_play(*a.au, k_cop_sfx[n]);
    if (a.cop.event) LOGF(*a.plat, "copper %s left=%u ticks=%u hits=%u", name[a.cop.event], left, ticks, hits);
}

static void beam_play(RunArgs& a) {
    static const char* const name[] = { "", "level", "out", "caught", "again" };
    session_keys(*a.session, 0, false);
    if (a.beam.level == BEAM_BOSS) { cop_play(a); return; }
    const u32 lvl = a.beam.level, run = a.beam.run, got = a.beam.got, all = a.beam.count, held = a.session->keys.held;
    beam_tick(a.beam, held ? held : a.session->in.dir, (a.session->in.fire & FIRE_BIT) != 0, a.dig_again);   // two arrows at a time
    a.dig_back = a.dig_again = a.scr_help = false;
    if (a.au->opened) for (u32 n = 0; n < BN_COUNT; n++) if (a.beam.noise >> n & 1u) sfx_play(*a.au, k_beam_sfx[n]);
    if (a.beam.event) LOGF(*a.plat, "beam level=%u %s list=%u/%u ticks=%u caught=%u row=%d", lvl + 1u, name[a.beam.event], got, all, run, a.beam.caught, a.beam.y / 256);
}

static void dig_play(RunArgs& a) {
    static const char* const name[] = { "", "life_lost", "lives_out", "level", "boss_hit", "boss_shut_in", "won", "again", "all_bytes" };
    session_keys(*a.session, dig_phase(a.dig), false);
    u8 end = a.dig.s.end;
    bool was = end != 0;
    dig_tick(a.dig, a.session->in.dir, (a.session->in.fire & FIRE_BIT) != 0, a.dig_back, a.dig_again);
    a.dig_back = a.dig_again = false;
    const DigState& s = a.dig.s;
    if (a.au->opened) for (u32 n = 0; n < DN_COUNT; n++) if (s.noise >> n & 1u) sfx_play(*a.au, k_dig_sfx[n]);
    if (s.end && !end) LOGF(*a.plat, "dig level=%u tick=%u end=%s", s.level + 1u, s.tick, s.end == DIG_OUT ? "out" : s.end == DIG_CRUSHED ? "crushed" : "caught");
    if (a.dig.event) LOGF(*a.plat, "dig level=%u tick=%u %s lives=%u bytes=%u hits=%u stage=%u sounds=%u", s.level + 1u, s.tick, name[a.dig.event], a.dig.lives, s.got, s.hits, s.stage + 1u, a.au->sfx_n);
    if (!a.dig.alone) return;
    u8 ev = a.dig.event;
    if (a.dig.chapter && (ev == DE_LIFE || ev == DE_OVER || ev == DE_AGAIN)) life_lose(a, ev == DE_AGAIN ? "again" : was ? "caught" : "back");
    if (s.end == DIG_OUT && !end) room_won(a);
}

static void scene_step(RunArgs& a) {
    if (a.scene_on == SC_SHELF) {
        session_keys(*a.session, 0, false);
        u8 d = a.session->in.dir;
        if (d && a.shelf_dir == 0) {
            const u32 step = d & DIR_S ? 1u : d & DIR_N ? SHELF_DISKS : 0u;
            do a.shelf = (a.shelf + step) % (SHELF_DISKS + 1); while (step && a.shelf < SHELF_DISKS && !(a.progress.stripes >> a.shelf & 1u));   // D364
        }
        if (!d || a.shelf_dir != 0xFF) a.shelf_dir = d;
    }
    if (a.scene_on == SC_DIG) dig_play(a);
    if (a.scene_on == SC_SCREENS) scr_play(a);
    if (a.scene_on == SC_CLICKS) clk_play(a);
    if (a.scene_on == SC_BEAM) beam_play(a);
    if (a.scene_on == SC_DISK) {
        bool before = boing_done(a.boing);
        session_keys(*a.session, 0, false);
        boing_tick(a.boing, a.session->in.dir, a.kick);
        a.kick = false;
        if (!before && boing_done(a.boing)) {
            LOGF(*a.plat, "disk_won n=1 ticks=%u", a.boing.tick);
            disk_mine(a, DISK_1);
            a.scene_tick = 0;
        }
    }
    if (a.scene_on == SC_SWARM) {        // it goes on once three of her are in, and time to see it
        const Session& s = *a.session;
        for (u32 c = 0; c < 4 && a.au->opened; c++) mod_mute(*a.au, (u8)c, c + s.joins >= 4);
        if (s.joins < SWARM_CLONES || session_recording(s)) { a.scene_tick = 0; return; }
    }
    a.scene_tick++;
    const u32 len[] = { 0, SWARM_TICKS, 0, CONTRIBS_TICKS, REBOOT_TICKS, CREDITS_TICKS, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    if (len[a.scene_on] && a.scene_tick >= len[a.scene_on]) scene_next(a);
}

// The chapter goes on in room i.
static void room_goto(RunArgs& a, u32 i) {
    const ChapterDef& ch = *a.chapter;
    a.chapter_i = i;
    if (u32 level = chapter_clicks(ch, i)) {         // D362
        a.chapter_end = a.over = a.room_done = false;
        LOGF(*a.plat, "chapter_room n=%u of=%u name=clicks_%u", i + 1, ch.count, level);
        game_era(a);
        int won = chapter_bit(ch, i);
        if (a.story && level == CLK_BOSS + 1u && won >= 0 && !(a.progress.flags >> won & 1u)) scene_go(a, SC_BOSS);
        else clicks_go(a, level);
        return;
    }
    scene_end(a);
    a.chapter_end = false;
    if (last_room(a) && !(a.progress.flags & STORY_SEEN)) { scene_go(a, SC_SWARM); return; }   // D301
    // Every room was opened before the window opened; a file that went away
    // since ends the chapter here, and the finished room stays.
    const char* why = room_open(ch.room[a.chapter_i], *a.room_src, *a.room_bin, a.ghost->w);
    if (why) {
        LOGF(*a.plat, "room_refused path=%s reason=%s", ch.room[a.chapter_i], why);
        if (a.chaps) hub_enter(a);   // M4i D266: the game goes on in the hub
        else a.chapter = 0;
        return;
    }
    room_begin(a);
    LOGF(*a.plat, "chapter_room n=%u of=%u name=%s", a.chapter_i + 1, ch.count,
         a.room_src->name);
    game_era(a);
    hint_start(a);
    int bit = chapter_bit(ch, i);                     // D335: a boss is told about until it is beaten
    if (a.story && sim_boss(a.session->world) && bit >= 0 && !(a.progress.flags >> bit & 1u)) scene_go(a, SC_BOSS);
    else if (sim_boss(a.session->world)) boss_go(a);
}

// M4e D250: a win in a chapter starts the next room — open it, restart the
// session on its bin, the preview goes off, the room's done flag clears and
// its size updates. After the last room the chapter ends once, and nothing
// more happens.
static void room_next(RunArgs& a) {
    const ChapterDef& ch = *a.chapter;
    if (a.chapter_i + 1 >= ch.count) {
        if (!a.chapter_end) {
            a.chapter_end = true;
            LOGF(*a.plat, "chapter_end name=%s rooms=%u", ch.name, ch.count);
        }
        if (last_room(a)) scene_go(a, SC_REBOOT);   // M5b D298
        else if (a.story) scene_go(a, SC_FREED);
        else if (a.chaps) hub_enter(a);
        return;
    }
    room_goto(a, a.chapter_i + 1);
}

// D330: one life less, saved at once. With the last one the chapter's rooms are to be won again;
// that is saved too, so that leaving the game does not undo it. What Frederick has stays.
static void life_lose(RunArgs& a, const char* why) {
    u32 left = lives_left(a.progress);
    left = left ? left - 1 : 0;
    lives_set(a.progress, left);
    LOGF(*a.plat, "life_lost why=%s left=%u", why, left);
    Progress p = a.progress;
    if (!left) {
        a.over = a.room_done = true;
        for (u32 i = 0; i < a.chapter->count; i++) {
            int bit = chapter_bit(*a.chapter, i);
            if (bit >= 0) p.flags &= ~(1ull << (u32)bit);
        }
        lives_set(p, LIVES);
        LOGF(*a.plat, "lives_out chapter=%s", a.chapter->name);
    }
    if (a.save_root && !sv_save(*a.plat, a.save_root, p, a.game)) LOGF(*a.plat, "progress_save_failed root=%s", a.save_root);
    if (left) return;
    a.progress.flags = p.flags;      // the picture still shows no life; the next room_begin or hub_enter fills them
}

// D330: the keys of a room. Caught costs a life by itself, and FIRE then goes three seconds back.
// Going back or starting again by one's own wish costs one too; the last one only when there is
// no way out, so that no slip ends a chapter.
constexpr u32 CAUGHT_BACK = 150;
static void room_key(RunArgs& a, bool retry, bool rewind, bool fire) {
    const World& w = a.session->world;
    if (!(retry || rewind || (fire && a.room_done))) return;
    if (a.over) { room_goto(a, 0); return; }
    if (fire && a.room_done && a.chapter && w.player.win) { room_next(a); return; }
    bool lives = lives_on(a), lost = !w.player.win && !w.player.lose && session_shut_in(w);
    if (lives && w.player.lose) {
        if (retry) room_reset(a);
        else {
            room_rewind(a, CAUGHT_BACK);
            if (sim_boss(w) && session_shut_in(w)) room_unlose(a);   // D337: home would shut it in for nothing
            else if (sim_boss(w)) {                   // D336: it does not wait where she comes back
                static World rest = {};
                rest = w;
                sim_boss_home(rest);
                session_put(*a.session, *a.room_bin, rest);
            }
        }
        return;
    }
    if (lives && !w.player.win && (retry || rewind)) {
        if (!w.head.tick || (lives_left(a.progress) == 1 && !lost)) return;
        life_lose(a, retry ? "again" : "back");
        if (a.over) return;
    }
    if (rewind && !retry && lost) room_unlose(a);
    else if (rewind && !retry) room_rewind(a);
    else room_reset(a);
}

// M4i D266: a fresh fire press in the hub enters the open chapter Kitty stands at.
static void hub_fire(RunArgs& a) {
    if (hub_at_fred(a.hub_game.kitty, *a.hd)) {        // D315, D334: he talks once about a disk, and then just starts it
        if (a.story && (disk_told(a) || !(a.progress.stripes & DISKS))) scene_go(a, SC_FRED);
        else if (a.progress.stripes & DISKS) scene_go(a, SC_SHELF);
        return;
    }
    int p = hub_kitty_place(a.hub_game.kitty, *a.hd);
    if (p < 0 || (u32)p >= a.chap_n || !a.hub_game.ch[p].open) return;
    a.in_hub = false;
    a.chapter = &a.chaps[p];
    LOGF(*a.plat, "hub=close chapter=%s", a.chapter->name);
    if (a.story && !chapter_won(*a.chapter, a.progress.flags)) { game_era(a); scene_go(a, SC_CORE); return; }   // D309
    room_goto(a, chapter_resume(*a.chapter, a.progress.flags));
}

// M4i D266: the game from its progress: the first room when nothing is won, else the hub.
static void game_start(RunArgs& a) {
    a.chapter = &a.chaps[0];
    a.in_hub = false;
    if (a.progress.flags) hub_enter(a);
    else if (a.story) { a.chapter_i = 0; game_era(a); scene_go(a, SC_OPENING); }   // D308
    else room_goto(a, 0);
}

// M3o D191: feed already-polled platform events into the settings menu. Only
// kind-1 key presses (PLK_*) are the menu's; releases, close events and unknown
// keys are consumed here and ignored. A toggle logs menu=open/close; a setting
// change writes the canonical value through settings_set, which logs
// settings_set or env_write_failed. `ev`/`count` are the events polled once per
// frame by the caller — every consumer sees every event, so no consumer eats
// another's keys.
static void display_log(Plat& plat, Settings& set, bool menu_open) {
    // M4g D255: a screen that could not open is a window, and the menu says so.
    set.full = pl_wsi_full(plat) ? 1 : 0;
    u32 w = 0, h = 0;
    pl_wsi_extent(plat, &w, &h);
    pl_pointer(plat, !set.full || menu_open);
    LOGF(plat, "display=%s size=%ux%u", set.full ? "screen" : "window", w, h);
}

// M4h: what the menu shows of the game: the keys' names, and the three saved games. The
// one being played counts from memory: its last save may have failed.
static void menu_fill(RunArgs& a) {
    MenuState& m = *a.menu;
    for (u8 i = 0; i < KEY_COUNT; i++) pl_key_name(*a.plat, a.keys->raw[i], m.key[i], sizeof m.key[i]);
    m.saves = a.chapter && a.save_root && chapter_bit(*a.chapter, 0) >= 0 ? 1 : 0;
    m.hub = a.chaps && (!a.in_hub || a.scene_on == SC_DISK || a.scene_on == SC_DIG || a.scene_on == SC_SHELF || a.scene_on == SC_SCREENS || a.scene_on == SC_CLICKS || a.scene_on == SC_BEAM || a.scene_on == SC_PUSH) ? 1 : 0;
    if (!m.saves) return;
    const ChapterDef& ch = *a.chapter;
    m.game = (u8)a.game;
    for (u32 g = 0; g < SV_GAMES; g++) {
        Progress p = {};
        SvError err = {};
        bool ok = sv_load(*a.plat, a.save_root, &p, &err, g);
        if (g == a.game) { p = a.progress; ok = ok || p.flags; }
        progress_old(a, p);
        m.state[g] = ok ? (p.flags ? MENU_GAME_USED : MENU_GAME_EMPTY) : err.line ? MENU_GAME_BAD : MENU_GAME_EMPTY;
        m.at[g] = (u8)(ch.name[2] - '0');        // D366: the chapter it is in, not how many rooms
        if (a.chaps) for (m.at[g] = 1; m.at[g] < a.chap_n && chapter_won(a.chaps[m.at[g] - 1], p.flags) == a.chaps[m.at[g] - 1].count;) m.at[g]++;
    }
}

// M4h D262: play another saved game, or start one over. Starting over in a used slot
// writes an empty save at once, so quitting before the first win does not bring it back.
static void menu_do(RunArgs& a) {
    MenuState& m = *a.menu;
    u8 act = m.act;
    m.act = MENU_DO_NONE;
    if (act == MENU_DO_KEYS) {
        keys_default(*a.keys);
        keys_save(*a.keys, *a.plat);
        menu_fill(a);
        return;
    }
    if (act == MENU_DO_HUB && (a.scene_on == SC_DISK || a.scene_on == SC_SHELF)) { scene_go(a, SC_NONE); return; }
    if (act == MENU_DO_HUB && ((a.scene_on == SC_DIG && !a.dig.alone) || a.scene_on == SC_SCREENS || a.scene_on == SC_CLICKS || a.scene_on == SC_BEAM || a.scene_on == SC_PUSH)) { dig_leave(a); return; }
    if (act == MENU_DO_HUB && a.chaps && !a.in_hub) { hub_enter(a); return; }   // M4i D267
    if ((act != MENU_DO_LOAD && act != MENU_DO_NEW) || !a.chapter || m.arg >= SV_GAMES) return;
    Progress p = {};
    if (act == MENU_DO_LOAD) {
        SvError err = {};
        if (m.arg == a.game) p = a.progress;
        else if (!sv_load(*a.plat, a.save_root, &p, &err, m.arg)) {
            LOGF(*a.plat, "progress_refused file=%s line=%u", err.file, err.line);
            return;
        }
    } else if (m.state[m.arg] != MENU_GAME_EMPTY && !sv_save(*a.plat, a.save_root, p, m.arg)) {
        LOGF(*a.plat, "progress_save_failed root=%s", a.save_root);
    }
    a.game = m.arg;
    a.progress = p;
    if (!sv_set_current(*a.plat, a.save_root, a.game)) LOGF(*a.plat, "progress_save_failed root=%s", a.save_root);
    LOGF(*a.plat, "game_%s n=%u flags=%016llx", act == MENU_DO_LOAD ? "load" : "new", a.game + 1,
         (unsigned long long)p.flags);
    if (a.chaps) game_start(a);
    else room_goto(a, chapter_resume(*a.chapter, p.flags));
}

// True when the menu had any of these events: they are not the room's.
static bool menu_poll(RunArgs& a, const PlatEvent* ev, u32 count) {
    if (!a.menu || !a.set) return false;
    RendCtx& r = *a.r;
    Plat& plat = *a.plat;
    MenuState& menu = *a.menu;
    Settings& set = *a.set;
    bool wsi = a.splash_windowed;
    bool had = menu.open != 0;
    for (u32 i = 0; i < count; i++) {
        PlatEvent e = ev[i];
        if (menu.wait && e.kind == PEV_KEY && e.raw != KEY_RAW_NONE) {   // M4h D261
            if (menu_raw(menu, a.keys, e.raw, e.b != 0, pl_key_code(PLK_ESC))) {
                keys_save(*a.keys, plat);
                menu_fill(a);
            }
            continue;
        }
        if (e.b == 0) continue;
        u8 was_open = menu.open;
        u8 field = 0xFF;
        bool changed = false;
        if (e.kind == 2 && wsi) {     // M4g D258: right opens and closes, left clicks
            i32 x = 0, y = 0;
            float ux = 0.0f, uy = 0.0f;
            pl_mouse(plat, &x, &y);
            if (e.a == 3) menu_key(menu, set, PLK_ESC, 0);
            else if (e.a == 1 && r_ui_point(r, x, y, &ux, &uy)) changed = menu_click(menu, set, ux, uy, &field);
        } else {
            if (e.kind != PEV_KEY) continue;
            if ((e.a < PLK_ESC || e.a > PLK_RIGHT) && e.a != PLK_FIRE) continue;
            changed = menu_key(menu, set, e.a, &field);
        }
        if (menu.open != was_open) {
            had = true;
            if (menu.open) menu_fill(a);
            if (wsi && set.full) pl_pointer(plat, menu.open != 0);   // no pointer while playing
            LOGF(plat, "menu=%s", menu.open ? "open" : "close");
        }
        if (menu.act) menu_do(a);
        if (changed && field < SET_COUNT) {
            settings_set(set, plat, settings_key(field), settings_value(set, field));
            if (field == SET_DISPLAY && wsi) {
                r_display(r, set.full != 0);
                display_log(plat, set, menu.open);
            }
        }
        if (menu.quit && !plat.quit) {   // M4g D256
            LOGF(plat, "menu=quit");
            plat.quit = true;
        }
    }
    if (menu.open) { a.hint = 0; a.hint_off = true; menu_art(a); }   // M4g D259, D260
    return had;
}

// M4h D261: the events as the room reads them. The player's keys become PLK_* keys and
// every other key nothing; a press the menu had is not the room's either, or the FIRE
// that chose CONTINUE would jump.
static void room_events(const RunArgs& a, PlatEvent* ev, u32 count, bool menu_had) {
    for (u32 i = 0; i < count; i++) {
        PlatEvent& e = ev[i];
        if (e.kind != PEV_KEY) continue;
        if (e.raw != KEY_RAW_NONE) {
            u8 k = keys_lookup(*a.keys, e.raw);
            e.a = k == PLK_NONE && e.a == PLK_H ? (u8)PLK_H : k;   // D354: H stays H, unless the player gave it a task
        }
        if (menu_had && e.b) e.a = PLK_NONE;
    }
}

// M4d: feed already-polled platform events into the pie menu. `ev`/`count` are
// the events polled once per frame by the caller — every consumer sees every
// event, so no consumer eats another's keys.
static void pie_poll(Plat& plat, const PlatEvent* ev, u32 count, Pie& pie) {
    for (u32 i = 0; i < count; i++) {
        PlatEvent e = ev[i];
        if (e.kind != PEV_KEY || e.b == 0) continue;
        if (e.a < PLK_ESC || e.a > PLK_RIGHT) continue;
        u8 was_open = pie.open;
        PieVerb verb = PIE_NONE;
        // fire press edge is detected from the event's fire bit (e.b == 1 for press)
        bool changed = pie_key(pie, e.a, e.b == 1 ? 1 : 0, &verb);
        if (pie.open != was_open) {
            LOGF(plat, "pie=%s", pie.open ? "open" : "close");
        }
        if (changed && verb != PIE_NONE) {
            // The engine's Session holds no room yet (session_load_room is never
            // called here), so a verb has nothing to act on. Log it only: a verb
            // must reach the sim through the input log (session_tick_line) once
            // the engine plays a room, never by a direct session_* call.
            LOGF(plat, "pie_verb=%u", (u32)verb);
        }
    }
}

// M3r D208: the boot splash. A headless run shows it for the first
// SPLASH_HEAD frames, so frame i >= SPLASH_HEAD equals frame i - SPLASH_HEAD
// of the same run without --splash and the game starts at tick 0. A windowed
// run shows it until any key press (Return included; Linux carries non-menu
// keys as PLK_NONE presses, AROS too), a mouse press
// (kind 2), fire down (PEV_FIRE), or SPLASH_US wall-clock microseconds. `ev`/`count` are the frame's polled events; `frame_i` the frame
// index; `t0_us` the run's start clock.
static const u32 SPLASH_HEAD = 120;
static const u64 SPLASH_US = 10000000ull;

static bool splash_over(Plat& plat, const PlatEvent* ev, u32 count, u32 frame_i, u64 t0_us, bool windowed, bool title) {
    if (!windowed) return frame_i >= SPLASH_HEAD;
    for (u32 k = 0; k < count; k++) {
        // Any key press (Return included), a mouse press, or fire down ends it.
        if (ev[k].kind == PEV_KEY && ev[k].b == 1) return true;
        if (ev[k].kind == 2 && ev[k].b == 1) return true;
        if (ev[k].kind == PEV_FIRE && ev[k].a == 1) return true;
    }
    return !title && (pl_now_us(plat) - t0_us) >= SPLASH_US;
}

// M3r D208: true while the splash still shows this frame. The end latches
// (splash_on goes false), so a press ends the splash for good, not for one
// frame; while it shows, the caller drops the frame's events so no key opens
// the menu or the hub behind it, and the key that ends it is consumed too.
static bool splash_showing(bool& on, Plat& plat, const PlatEvent* ev, u32& count,
                           u32 frame_i, u64 t0_us, bool windowed, bool title) {
    if (!on) return false;
    bool over = splash_over(plat, ev, count, frame_i, t0_us, windowed, title);
    count = 0;
    if (over) on = false;
    return !over;
}

// M3r D208: one splash-only frame — the splash over the whole target, no scene,
// no menu; the sim does not tick around it, like the menu's paused redraw.
static void render_splash(RendCtx& r, u32 frame_i) {
    r_splash_want(r, true);
    r_begin(r, 0, frame_i);
    r_splash_draw(r);
    r_splash_want(r, false);
    r_present(r);
}

// D306: the splash of the era the game is in, for a start without arguments.
static void title_splash(RunArgs& a) {
    char path[32];
    rt_fmt(path, sizeof path, "data/splash/l%u.ksplash", a.menu_level ? a.menu_level : 1u);
    Buf b;
    SplashInfo si;
    a.splash_on = a.title = pl_read_file(*a.plat, path, &b) &&
                            splash_decode((const u8*)b.data, b.n, &si, g_splash_rgba, sizeof g_splash_rgba) &&
                            r_splash_upload(*a.r, g_splash_rgba, si.w, si.h);
    LOGF(*a.plat, a.title ? "title=%s" : "splash_bad path=%s", path);
}

// M4g D260: read the menu's picture once. Without it the menu is on black, as before.
static void menu_art(RunArgs& a, bool fred) {
    if (a.art_fred != fred) { a.art_fred = fred; a.art_tried = a.art = false; }
    if (a.art_tried || !a.room_mode || a.splash_on) return;
    a.art_tried = true;
    char path[32];
    rt_fmt(path, sizeof path, "data/%s/l%u.ksplash", fred ? "fred" : "menu", a.menu_level);
    Buf b;
    SplashInfo si;
    a.art = pl_read_file(*a.plat, path, &b) &&
            splash_decode((const u8*)b.data, b.n, &si, g_splash_rgba, sizeof g_splash_rgba) &&
            r_splash_upload(*a.r, g_splash_rgba, si.w, si.h);
    LOGF(*a.plat, a.art ? "menu_art=%s" : "menu_art_bad path=%s", path);
}

[[gnu::noinline]] static void run_frames(RunArgs& a, u32 n, u64& ticks, u64& frames) {
    u32 sim_tick = 0;
    u64 t0_us = pl_now_us(*a.plat);
    for (u32 i = 0; i < n; i++) {
        // Poll events once per frame; every consumer sees every event so no
        // consumer eats another's keys (M3o D191 / M4d).
        pl_poll_events(*a.plat, a.sink);
        u32 ev_count = a.sink->head - a.sink->tail;
        static PlatEvent ev_copy[64];
        for (u32 k = 0; k < ev_count; k++) {
            ev_copy[k] = a.sink->ev[(a.sink->tail + k) % 64u];
        }
        a.sink->tail = a.sink->head;
        bool splash_now = splash_showing(a.splash_on, *a.plat, ev_copy, ev_count, i,
                                         t0_us, a.splash_windowed, a.title);

        // Hub toggle (M3w D235: in room mode the h key does nothing)
        if (!a.room_mode) {
            for (u32 k = 0; k < ev_count; k++) {
                const PlatEvent& e = ev_copy[k];
                if (e.kind == PEV_KEY && e.b == 1 && e.a == PLK_H) {
                    a.in_hub = !a.in_hub;
                    LOGF(*a.plat, "hub=%s", a.in_hub ? "open" : "close");
                }
            }
        }

        // Menu and pie both see every event.
        bool menu_had = menu_poll(a, ev_copy, ev_count);
        if (a.room_mode) room_events(a, ev_copy, ev_count, menu_had);
        if (a.pie && !a.room_mode) pie_poll(*a.plat, ev_copy, ev_count, *a.pie);   // M3w D235: in room mode the pie does nothing

        bool advance = false;
        if (a.room_mode) {
            // M3w D235: the room — frame i shows the World after i ticks:
            // draw, then step. An open menu or a showing splash pauses the
            // room, and while either shows the session's channel is zeroed
            // so no key sticks.
            bool paused = splash_now || (a.menu && a.menu->open);
            // M3x D238: R starts the room again. Its state is followed while paused
            // too, or a release behind the menu would swallow the next press.
            bool retry = !a.room_log && room_retry(ev_copy, ev_count, &a.retry_down);
            bool rewind = room_press(ev_copy, ev_count, PLK_REWIND, &a.rewind_down);   // D287
            // M4e D250: in a chapter a fresh fire press after the room is
            // done starts the next room — or the same one after a loss. Its
            // state is followed while paused too, or a fire held since
            // before the win would count.
            bool fire = room_press(ev_copy, ev_count, PLK_FIRE, &a.fire_down);
            bool help = room_press(ev_copy, ev_count, PLK_H, &a.help_down);
            if (paused) {
                session_quiet(*a.session);
            } else if (!a.room_log) {
                // D234: the arrows and Space become PEV_DIR/PEV_FIRE; the
                // engine hands the sink to session_poll, never to the World
                // directly. With a log the keys are ignored.
                EventSink rks;
                std::memset(&rks, 0, sizeof rks);
                room_keys(ev_copy, ev_count, &rks);
                PlatEvents pe;
                pe.sink = &rks;
                session_poll(*a.session, &pe);
                if (a.scene_on == SC_DIG || a.scene_on == SC_SCREENS || a.scene_on == SC_CLICKS || a.scene_on == SC_BEAM) { a.dig_back |= rewind; a.dig_again |= retry; a.scr_help |= help; }   // D347
                if (scene_alone(a)) { if (fire) scene_fire(a); }   // M5b D298: skip
                else if (a.in_hub) { if (fire) hub_fire(a); }   // M4i D266
                else room_key(a, retry, rewind, fire);   // M4e D250: win -> next, loss -> again
            }
            if (splash_now) {
                render_splash(*a.r, i);
            } else {
                render_play(a, sim_tick);
                if (!paused && (a.in_hub || a.scene_on)) {
                    if (a.in_hub) hub_step(a);
                    else if (!scene_alone(a)) room_step(a);
                    if (a.scene_on) scene_step(a);
                    advance = true;
                } else if (!paused && !a.room_done) {
                    room_step(a);
                    advance = true;
                }
            }
        } else if (splash_now) {
            // M3r D208: while the boot splash shows, the frame is the splash alone
            // and the sim does not tick, like an open menu; the sequence and the
            // hub wait for it, so the game starts at tick 0 after the splash.
            render_splash(*a.r, i);
        } else {
            // M3q: if a sequence is playing, tick it instead of the normal sim
            if (a.seq && a.seq_def && a.seq_tick < a.seq_def->len) {
                SeqFrame sf = {};
                // The sequence drives its own World; we tick it for side effects (cues)
                seq_tick(*a.seq, *a.seq_def, a.seq_world, &sf);
                a.seq_tick++;
                if (a.seq->done) {
                    LOGF(*a.plat, "seq=done ticks=%u", a.seq->tick);
                }
            } else if (a.in_hub) {
                // M4e D251: an open menu pauses the hub like the sim.
                if (!a.menu || !a.menu->open) hub_tick(*a.hub, *a.hf);
            } else if (!a.menu || !a.menu->open) {
                advance = true;
            }
            // Frame i shows tick i, as before M3o (render first, then advance);
            // an open menu pauses the sim (M3o D191), so the tick does not move.
            render_frame(*a.r, *a.scene, sim_tick, a.menu, a.set, a.hub, a.hd, a.hf, a.in_hub);
        }
        if (advance) sim_tick++;
        frames++;
        if (listed(a.dump_list, a.dump_n, i)) write_frame(*a.plat, *a.r, a.out, i, r_pixels(*a.r));
        if (a.present_dump >= 0 && (u32)a.present_dump == i) pl_present_dump(*a.plat, i, a.out);
    }
    ticks = sim_tick;
}

[[gnu::noinline]] static void run_seconds(RunArgs& a, u64 target, u64& ticks, u64& dropped, u64& frames) {
    if (a.plant_present) plat_exit_watchdog_ms(*a.plat, 2000, r_validation_counter(*a.r));
    if (a.splash_on && music_play(a, "data/music/theme.mod")) LOGF(*a.plat, "splash_music=on");   // D306
    u64 t0_us = pl_now_us(*a.plat);
    while (ticks + dropped < target && !a.plat->quit) {
        // Poll events once per frame; every consumer sees every event so no
        // consumer eats another's keys (M3o D191 / M4d).
        pl_poll_events(*a.plat, a.sink);
        u32 ev_count = a.sink->head - a.sink->tail;
        static PlatEvent ev_copy[64];
        for (u32 k = 0; k < ev_count; k++) {
            ev_copy[k] = a.sink->ev[(a.sink->tail + k) % 64u];
        }
        a.sink->tail = a.sink->head;
        bool splash_was = a.splash_on;
        bool splash_now = splash_showing(a.splash_on, *a.plat, ev_copy, ev_count, (u32)frames,
                                         t0_us, a.splash_windowed, a.title);
        if (splash_was && !splash_now) {
            if (a.scene_on) scene_music(a);          // D308: the theme stops dead: the System has frozen
            else if (a.own_music) a.au->fade = FADE_TICKS;
        }

        // Hub toggle (M3w D235: in room mode the h key does nothing)
        if (!a.room_mode) {
            for (u32 k = 0; k < ev_count; k++) {
                const PlatEvent& e = ev_copy[k];
                if (e.kind == PEV_KEY && e.b == 1 && e.a == PLK_H) {
                    a.in_hub = !a.in_hub;
                    LOGF(*a.plat, "hub=%s", a.in_hub ? "open" : "close");
                }
            }
        }

        // Menu and pie both see every event.
        bool menu_had = menu_poll(a, ev_copy, ev_count);
        if (a.room_mode) room_events(a, ev_copy, ev_count, menu_had);
        if (a.pie && !a.room_mode) pie_poll(*a.plat, ev_copy, ev_count, *a.pie);   // M3w D235: in room mode the pie does nothing

        // M3w D235: the room's channel, as in run_frames — zeroed while the
        // menu or the splash shows, fed from the keys only without a log.
        if (a.room_mode) {
            bool paused = splash_now || (a.menu && a.menu->open);
            // M3x D238: R starts the room again. Its state is followed while paused
            // too, or a release behind the menu would swallow the next press.
            bool retry = !a.room_log && room_retry(ev_copy, ev_count, &a.retry_down);
            bool rewind = room_press(ev_copy, ev_count, PLK_REWIND, &a.rewind_down);   // D287
            // M4e D250: the chapter's fire press, as in run_frames — its
            // state is followed while paused too.
            bool fire = room_press(ev_copy, ev_count, PLK_FIRE, &a.fire_down);
            bool help = room_press(ev_copy, ev_count, PLK_H, &a.help_down);
            if (paused) {
                session_quiet(*a.session);
            } else if (!a.room_log) {
                EventSink rks;
                std::memset(&rks, 0, sizeof rks);
                room_keys(ev_copy, ev_count, &rks);
                PlatEvents pe;
                pe.sink = &rks;
                session_poll(*a.session, &pe);
                if (a.scene_on == SC_DIG || a.scene_on == SC_SCREENS || a.scene_on == SC_CLICKS || a.scene_on == SC_BEAM) { a.dig_back |= rewind; a.dig_again |= retry; a.scr_help |= help; }   // D347
                if (scene_alone(a)) { if (fire) scene_fire(a); }   // M5b D298: skip
                else if (a.in_hub) { if (fire) hub_fire(a); }   // M4i D266
                else room_key(a, retry, rewind, fire);   // M4e D250: win -> next, loss -> again
            }
        }

        u64 due = 0;
        pl_step(*a.plat, due);
        // M3r D208: the boot splash pauses the sim like an open menu — draw it,
        // drop the due ticks so the wall time spent showing it does not burst
        // through afterwards, and end it on its condition (120 frames headless,
        // a key or 10 seconds windowed).
        if (splash_now) {
            render_splash(*a.r, (u32)frames);
            if (a.own_music) aud_tick(*a.au);
            frames++;
            plat_sleep_us(16000);
            continue;
        }
        if (a.menu && a.menu->open) {
            // M3o D191: the menu pauses the simulation. Redraw the paused
            // state at ~60 Hz and drop the due ticks so closing the menu does
            // not burst through the paused wall time. M3w D235: in room mode
            // the paused frame is the room's (the menu alone, per D235).
            if (a.room_mode) {
                render_play(a, (u32)ticks);
            } else {
                render_frame(*a.r, *a.scene, (u32)ticks, a.menu, a.set, a.hub, a.hd, a.hf, a.in_hub);
            }
            frames++;
            plat_sleep_us(16000);
            continue;
        }
        if (a.seq && a.seq_def && a.seq_tick < a.seq_def->len) {
            SeqFrame sf = {};
            // The sequence drives its own World; we tick it for side effects (cues)
            seq_tick(*a.seq, *a.seq_def, a.seq_world, &sf);
            a.seq_tick++;
            if (a.seq->done) {
                LOGF(*a.plat, "seq=done ticks=%u", a.seq->tick);
            }
        } else if (!due) {
            plat_sleep_us(500);
            continue;
        }
        PaceOut po = pace_step((u32)due);
        if (po.dropped) {
            dropped += po.dropped;
            LOGF(*a.plat, "catchup_drop ticks=%u", po.dropped);
        }
        for (u32 k = 0; k < po.stepped; k++) {
            u32 tick = (u32)ticks;
            // M4g D257: behind by more than one tick, draw only the last one. A
            // picture per tick made a slow display slow the game down as well.
            bool show = k + 1 == po.stepped || listed(a.dump_list, a.dump_n, tick);
            if (a.room_mode) {
                // M3w D235: draw, then step; the tick counter moves either
                // way so the run ends (the windowed run is not tested here).
                if (show) render_play(a, tick);
                if (a.in_hub) hub_step(a);
                else if (!scene_alone(a) && !a.room_done) room_step(a);
                if (a.scene_on) scene_step(a);
                ticks++;
            } else {
                // M4e D251: the hub steps once per due tick — and not at
                // all when no tick is due (the loop above waits for one).
                if (a.in_hub) hub_tick(*a.hub, *a.hf);
                ticks++;
                if (show) render_frame(*a.r, *a.scene, tick, a.menu, a.set, a.hub, a.hd, a.hf, a.in_hub);
            }
            if (show) frames++;
            if (listed(a.dump_list, a.dump_n, tick)) write_frame(*a.plat, *a.r, a.out, tick, r_pixels(*a.r));
            if ((ticks % 3000ull) == 0ull) plat_soak_sample(*a.plat);
            if (a.au->opened && (!a.own_music || a.scene_on || a.au->fade > 1u)) aud_tick(*a.au);
            if (a.plant_present) break;
        }
        if (a.plant_present) break;
    }
    if (a.plant_present) plat_exit_watchdog_cancel();
}

[[gnu::noinline]] static int run_probe(Plat& plat, const Opts& o) {
    if (o.probe_candidate) r_set_probe_candidate(o.probe_candidate);
    if (o.plant_probe) r_set_probe_plant(true);
    if (o.plant_no_demote) r_set_probe_no_demote(true);
    GoldenImg ref = {};
    MatchResult res;
    res.ok = false;
    res.mismatched_px = 0;
    r_tier_probe(plat_alloc_fn(plat), &ref, &res);
    u32 coverage = 0;
    for (u32 i = 0; i < 64u * 64u; i++) if (ref.rgba[i * 4u + 3u]) coverage++;
    const char* cname = r_probe_candidate();
    if (!cname) cname = "none";
    char log_line[512];
    if (res.ok) {
        rt_fmt(log_line, sizeof log_line,
               "probe draws=5 pipelines=5 candidate=%s coverage_px=%u mismatched_px=%u ok=1",
               cname, coverage, res.mismatched_px);
    } else {
        const char* why = r_probe_reason();
        if (!why) why = "unknown";
        rt_fmt(log_line, sizeof log_line,
               "probe draws=5 pipelines=5 candidate=%s coverage_px=%u mismatched_px=%u ok=0 reason=\"%s\"",
               cname, coverage, res.mismatched_px, why);
    }
    pl_log(plat, log_line);
    char path[512];
    rt_fmt(path, sizeof path, "%s/probe_ref.bgra", o.out);
    if (!pl_write_file(plat, path, ref.rgba, 64u * 64u * 4u)) {
        char bad[512];
        rt_fmt(bad, sizeof bad, "dump_failed path=%s", path);
        pl_log(plat, bad);
    }
    const u8* cand = r_probe_cand_bytes();
    if (cand) {
        rt_fmt(path, sizeof path, "%s/probe_cand.bgra", o.out);
        if (!pl_write_file(plat, path, cand, 64u * 64u * 4u)) {
            char bad[512];
            rt_fmt(bad, sizeof bad, "dump_failed path=%s", path);
            pl_log(plat, bad);
        }
    }
    pl_shutdown(plat, 0);
    return 0;
}

// D152: a compiled profile, read and validated before Vulkan starts. The
// baseline target of LOOK_BASE is the RenderLook; the window size does not
// enter it (RES BASE is the profile's own), so the internal size is passed.
struct LookLoad { LookProfile p; RenderLook lk; };

[[gnu::noinline]] static bool load_look_file(Plat& plat, const char* path, const Settings& set, LookLoad* out) {
    Buf buf;
    if (!pl_read_file(plat, path, &buf) || buf.n < (size_t)LOOK_BIN_SIZE) return false;
    LookProfile p;
    if (!look_decode((const u8*)buf.data, (u32)buf.n, &p)) return false;
    // M3n D185 (owner decision 2026-12-18): the player's graphics settings lower
    // the profile after it is decoded and before it is resolved, so the target
    // the renderer builds (and every `internal=`, `points=`, `fog=` number the
    // look= line and the BENCH line print) already carries the lowered look.
    // The settings only ever lower a field, so with no setting set this is a
    // no-op and every frame stays byte-identical.
    look_apply_settings(&p, set);
    LookTarget t;
    if (!look_resolve(p, LOOK_BASE, p.base_w, p.base_h, &t)) return false;
    out->p = p;
    out->lk.w = t.w;
    out->lk.h = t.h;
    out->lk.pw = p.pix_pw;
    out->lk.ph = p.pix_ph;
    out->lk.linear = (p.upscale == LOOK_UP_LINEAR) ? 1 : 0;
    // M3i D160: lit is 1 only for an L4 profile (COLOUR TRUE with SHADE
    // PIXEL_LIGHT, art bible §2.1 "true colour (RGBA8, sRGB)" + "per-pixel: 1 key
    // light"), else 0. The renderer builds the FS_lit twins (D162) only when lit
    // is 1; L1-L3 keep the base five and stay byte-identical.
    out->lk.lit = look_is_lit(p) ? 1 : 0;
    // M3j D165: the profile's point count, 0 for every non-lit profile (L1-L3
    // and an unprofiled run), so the point lights only ever appear on L4 and
    // only as many as the profile asks for (art bible §2.3's "point lights down
    // to 1" cut). update_ubo caps the scene's lights by it (D167).
    out->lk.points = (u8)look_point_lights(p);
    // M3k D170: alpha is 1 for a TRANSP ALPHA profile (L4), else 0, so the
    // renderer builds PIPE_ALPHA and blends PIPE_DITHER draws only on L4; L1-L3
    // and an unprofiled run keep alpha 0 and draw exactly as they did.
    out->lk.alpha = look_alpha_blend(p) ? 1 : 0;
    // M3l D175: fog is 1 for a lit profile whose FX line carries FOG (art bible
    // §2.1's L4 "soft fog"), else 0. update_ubo only pushes the scene's fog when
    // it is 1, so L1-L3, an unprofiled run and an L4 profile without FOG keep
    // the fog floats zero and FS_lit's fog branch never runs.
    out->lk.fog = look_fog(p) ? 1 : 0;
    return true;
}

// M4l D278, M4r D291: the era's artwork, flat and in 3D. Chapter n draws its
// rooms in the era's colours, and the hub in those of its look: r_set_era fills the renderer's 16..23 with the
// palette's first eight entries and 24..31 with the System's own. era 0
// keeps the plain rooms; a palette that cannot be read
// is logged and the room stays the plain one.
static void flat_art(RunArgs& a, u32 era) {
    bool town = a.in_hub && era == 4;    // D319: the village in its last style has its own
    if (a.flat_era == era && a.town_pal == town) return;
    a.town_pal = town;
    a.flat_era = 0;
    if (era == 0) return;
    char path[32];
    if (town) rt_fmt(path, sizeof path, "build/pal/town.palbin");
    else rt_fmt(path, sizeof path, "build/pal/ch%u.palbin", era);
    Buf buf;
    LookPalette p;
    if (!pl_read_file(*a.plat, path, &buf) ||
        !pal_decode((const u8*)buf.data, (u32)buf.n, &p)) {
        LOGF(*a.plat, "palette_refused path=%s", path);
        return;
    }
    r_set_era(*a.r, p);
    a.flat_era = era;
}

// M4k D274: the look and the view of the story's time. Chapter n has look n, and 3D rooms
// from chapter 3 on (D272); the hub has the look of the last chapter finished, and is
// always 3D (D282). Only the game does this. A profile that cannot be read leaves the look as it is.
// D320: the detailed village gets four times look 4's pixels where they come cheap: from a graphics card, or
// from a software renderer with four threads or more. One thread draws 18 such frames a second, or 42 of look 4's.
static bool sharp_town(RunArgs& a) {
    if (!r_software(*a.r)) return true;
    char b[16];
    pl_env_get(*a.plat, "LP_NUM_THREADS", b, sizeof b);
    return b[0] >= '1' && b[0] <= '9' && (b[1] || b[0] >= '4');
}

static void game_era(RunArgs& a) {
    if (!a.chaps) return;
    u32 n = 0;
    if (a.in_hub) while (n < a.chap_n && a.hub_game.ch[n].won == a.hub_game.ch[n].rooms) n++;
    else n = (u32)(a.chapter - a.chaps) + 1;
    a.iso_on = a.in_hub || a.iso_force || n >= 3;
    u32 level = a.in_hub ? look_for_hub(n) : look_for_chapter(n);
    flat_art(a, a.in_hub ? level : n);   // M4l D278, M4r D291: the era's artwork; chapter 5 has its own (D295)
    const bool fine = a.in_hub && level == 4 && a.set->res != SET_RES_REDUCED;
    if (a.iso) a.iso->fine = fine;
    const bool sharp = fine && sharp_town(a);
    if (a.look_fixed || (level == a.menu_level && sharp == a.sharp_look)) return;
    a.menu_level = level;
    a.sharp_look = sharp;
    a.art_tried = false; a.art = false;   // the menu reads its picture again
    char path[32];
    if (sharp) rt_fmt(path, sizeof path, "build/look/town.lookbin");
    else rt_fmt(path, sizeof path, "build/look/l%u.lookbin", level);
    LookLoad l;
    if (!load_look_file(*a.plat, path, *a.set, &l) || !r_relook(*a.r, l.lk)) {
        LOGF(*a.plat, "look_refused path=%s", path);
        return;
    }
    LOGF(*a.plat, "era look=%u internal=%ux%u view=%s", level, l.lk.w, l.lk.h,
         a.iso_on ? "3d" : "flat");
}

// D232: the engine's large state, off the AROS stack. One struct, allocated
// once in run_engine through plat_alloc_fn(plat), zeroed with memset, and
// never freed (AROS frees nothing at exit). Every field here was a run_engine
// local at M3v: the Session (234 KB of snap arenas alone), the hub's state,
// fields and definition, both RoomBins, both RoomSources, both Worlds (the
// hub's and the sequence's), SeqState, SeqDef and RunArgs (which carries its
// own World). A failed allocation logs engine_state=failed and ends with
// rc 4; nothing else changes.
struct EngineState {
    Session sess;
    HubState hub_state;
    HubFields hub_fields;
    HubDef hd;
    RoomBin hrb;
    RoomSource hsrc;
    World hworld;
    RoomBin srb;
    RoomSource ssrc;
    ChapterDef chap[HUB_MAX_PLACES];   // M4e D250: --chapter's rooms; M4i D266: --game's chapters
    World seq_world;
    SeqState seq;
    SeqDef seq_def;
    RunArgs ra;
    RoomGlide glide;   // D286
    RoomGhost ghost;   // M3x D237: the room preview's World (10 KB, off the stack)
};

[[gnu::noinline]] static int run_engine(Plat& plat, const Opts& o) {
    EngineState* es = (EngineState*)plat_alloc_fn(plat)(sizeof(EngineState));
    if (!es) {
        LOGF(plat, "engine_state=failed");
        pl_shutdown(plat, 4);
        return 4;
    }
    std::memset(es, 0, sizeof *es);
    TierPick pick = {};
    RendCtx* r = 0;
    r_set_force_fifo(o.force_fifo);   // read by r_init_wsi, before the first swapchain
    // D152: --look is read and validated before any Vulkan object exists, so a
    // file that cannot be read or decoded never reaches the renderer. Without
    // --look the target stays the default and nothing else changes.
    // M3n D185 (owner decision 2026-12-18): the player's graphics settings, read
    // once through the platform ENV API and logged once. They are applied to the
    // profile in load_look_file; without --look there is no profile to lower, so
    // an unprofiled run renders exactly as it did before, whatever the settings
    // say. With no setting set the defaults leave every shipped profile alone.
    Settings set;
    settings_load(set, plat);
    LOGF(plat, "settings fog=%u points=%u res=%s", (unsigned)set.fog, (unsigned)set.points,
         set.res == SET_RES_REDUCED ? "reduced" : "full");
    // M3o D191: the menu starts closed unless --menu-open raised it; the
    // settings it edits are the ones just loaded, and every change is written
    // back through settings_set.
    MenuState menu;
    menu_init(&menu);
    if (o.menu_open) menu.open = 1;
    KeySet keys;
    keys_load(keys, plat);
    if (menu.open) LOGF(plat, "menu=open");

    // M4d: the pie menu (FORK/JOIN/REWIND verbs)
    Pie pie;
    pie_init(&pie);
    // D232: the Session, the hub state and the hub's room live in the
    // heap-allocated EngineState; the references keep the code below as it
    // was when these were locals.
    Session& sess = es->sess;
    session_init(sess);
    // M4d: the hub (M3's first flowfield reader). Load village.hub (D317) and build
    // cached flowfields for each place.
    HubState& hub_state = es->hub_state;
    HubFields& hub_fields = es->hub_fields;
    HubDef& hd = es->hd;
    if (!hub_parse_file("tests/hub/village.hub", &hd)) {
        LOGF(plat, "hub_refused path=tests/hub/village.hub");
        pl_shutdown(plat, 2);
        return 2;
    }
    RoomBin& hrb = es->hrb;
    RoomSource& hsrc = es->hsrc;
    if (!room_parse_file("tests/hub/village.room", &hsrc)) {
        LOGF(plat, "hub_room_refused path=tests/hub/village.room");
        pl_shutdown(plat, 2);
        return 2;
    }
    room_compile(hsrc, &hrb, 0);
    World& hworld = es->hworld;
    lv_world_from_room(hworld, hrb);
    if (!hub_init(hub_state, hub_fields, hd, hworld, hrb.w, hrb.h)) {
        LOGF(plat, "hub_init_refused");
        pl_shutdown(plat, 2);
        return 2;
    }

    // M3w D235: --room FILE [--room-log FILE]: open the room (M4e D250's
    // room_open) and load it into the engine's Session before any Vulkan
    // object exists. A refusal logs room_refused and ends with rc 2.
    bool room_mode = false;
    if (o.room) {
        const char* why = room_open(o.room, es->ssrc, es->srb, es->ghost.w);
        if (why) {
            LOGF(plat, "room_refused path=%s reason=%s", o.room, why);
            pl_shutdown(plat, 2);
            return 2;
        }
        session_load_room(sess, es->srb);
        sess.play = o.room_log ? 0u : 1u;
        u32 rec_n = 0;
        if (o.room_log) {
            Buf lbuf;
            if (!pl_read_file(plat, o.room_log, &lbuf) || lbuf.n == 0 ||
                (lbuf.n % 4u) != 0) {
                LOGF(plat, "room_refused path=%s reason=log", o.room_log);
                pl_shutdown(plat, 2);
                return 2;
            }
            const u8* p = (const u8*)lbuf.data;
            for (size_t k = 0; k + 4u <= lbuf.n; k += 4u) {
                if ((p[k] & 0xF0u) || (p[k + 1] & 0xFEu)) {
                    LOGF(plat, "room_refused path=%s reason=log", o.room_log);
                    pl_shutdown(plat, 2);
                    return 2;
                }
            }
            rec_n = (u32)(lbuf.n / 4u);
            es->ra.room_log = (const u8*)lbuf.data;   // the EngineState owns it; never freed
            es->ra.room_log_n = rec_n;
        }
        room_mode = true;
        es->ra.room_mode = true;
        es->ra.room_w = es->srb.w;
        es->ra.room_h = es->srb.h;
        LOGF(plat, "room name=%s size=%ux%u log=%u", es->ssrc.name,
             es->ssrc.w, es->ssrc.h, rec_n);
    }

    // M4e D250: --chapter FILE — the chapter's rooms in order. A bad file
    // logs chapter_refused and ends with rc 2; then every room is opened
    // once, so a bad one ends the run with room_refused before the window
    // opens; then the first room loads as with --room.
    // M4i D266: --game does the same for data/chapters/ch1 to ch5, one per hub place.
    if (o.chapter || o.game) {
        u32 chap_n = o.game ? hd.place_count : 1u;
        for (u32 c = 0; c < chap_n; c++) {
            ChapterDef& chap = es->chap[c];
            char path[40];
            rt_fmt(path, sizeof path, "data/chapters/ch%u.chapter", c + 1u);
            const char* file = o.game ? path : o.chapter;
            if (!chapter_parse_file(file, &chap)) {
                LOGF(plat, "chapter_refused path=%s", file);
                pl_shutdown(plat, 2);
                return 2;
            }
            for (u32 i = 0; i < chap.count; i++) {
                u32 clicks = chapter_clicks(chap, i);        // D362: no file, and only in the game
                const char* why = clicks ? (o.game && c && clicks <= CLK_LEVELS ? 0 : "clicks") : room_open(chap.room[i], es->ssrc, es->srb, es->ghost.w);
                if (why) {
                    LOGF(plat, "room_refused path=%s reason=%s", chap.room[i], why);
                    pl_shutdown(plat, 2);
                    return 2;
                }
            }
        }
        const ChapterDef& first_chap = es->chap[0];
        if (o.game) {
            es->ra.chaps = es->chap;
            es->ra.chap_n = chap_n;
        }
        // M4f D254: the save root — --save-root DIR, or the platform's
        // default — then the progress load. A refusal is not fatal: sv_load
        // leaves the Progress alone, so it stays empty and the chapter
        // starts at its first room.
        const char* root = o.save_root;
        if (!root) {
#ifdef __AROS__
            root = "PROGDIR:";
#else
            root = ".";
#endif
        }
        es->ra.save_root = root;
        SvError serr = {};
        es->ra.game = sv_current(plat, root);   // M4h D262
        if (es->ra.game) LOGF(plat, "game n=%u", es->ra.game + 1);
        if (sv_load(plat, es->ra.save_root, &es->ra.progress, &serr, es->ra.game)) {
            LOGF(plat, "progress_loaded flags=%016llx",
                 (unsigned long long)es->ra.progress.flags);
        } else if (serr.line > 0) {
            LOGF(plat, "progress_refused file=%s line=%u", serr.file, serr.line);
        } else {
            LOGF(plat, "progress_none");
        }
        // The first room loads as with --room: the resume room, opened
        // again — it cannot fail, every room was just opened — and loaded
        // into the Session.
        u32 first = chapter_resume(first_chap, es->ra.progress.flags);
        room_open(first_chap.room[first], es->ssrc, es->srb, es->ghost.w);
        session_load_room(sess, es->srb);
        sess.play = 1u;
        room_mode = true;
        es->ra.room_mode = true;
        es->ra.chapter = &first_chap;
        es->ra.chapter_i = first;
        es->ra.room_w = es->srb.w;
        es->ra.room_h = es->srb.h;
        LOGF(plat, "room name=%s size=%ux%u log=0", es->ssrc.name,
             es->ssrc.w, es->ssrc.h);
        if (!o.game || !es->ra.progress.flags)
            LOGF(plat, "chapter_room n=%u of=%u name=%s", first + 1, first_chap.count,
                 es->ssrc.name);
    }

    LookLoad loaded = {};   // M3i D160: value-initialised (no --look leaves p/lk zero, lit 0)
    u32 look_level = 0;
    if (o.look) {
        if (!load_look_file(plat, o.look, set, &loaded)) {
            LOGF(plat, "look_refused path=%s", o.look);
            pl_shutdown(plat, 2);
            return 2;
        }
        look_level = loaded.p.level;
        r_set_look(loaded.lk);
    }
    const RenderLook& lk = r_look();
    LOGF(plat, "look=%u internal=%ux%u pixel=%u:%u upscale=%s lit=%u points=%u alpha=%u fog=%u",
         look_level, lk.w, lk.h, lk.pw, lk.ph, lk.linear ? "linear" : "nearest", lk.lit, lk.points, lk.alpha, lk.fog);
    // D163: the key-off plant only has meaning with a lit (L4) profile; without
    // --look, or with an L1-L3 profile, it is refused with usage (rc 2).
    if (o.plant_key_off && !lk.lit) { usage(); pl_shutdown(plat, 2); return 2; }
    // M3k D173: the alpha plants only have meaning with a TRANSP ALPHA (L4)
    // profile; without --look, or with an L1-L3 profile, they are refused with
    // usage (rc 2), the same rule that refuses --plant-key-off without a lit
    // profile — blending is an L4-only look feature (art bible §2.1).
    if ((o.plant_alpha_off || o.plant_alpha >= 0.0f) && !lk.alpha) { usage(); pl_shutdown(plat, 2); return 2; }
    // D157: --palette is read and validated before any Vulkan object exists,
    // the way --look is. Art bible §11 E1 is the indexed levels' uniform
    // (L1-L3 only): a true-coloured profile (COLOUR TRUE) has none to fill, so
    // the pair is refused. A profile's palette count is the art budget of its
    // chapter's rooms, not of the M0 scene: it is not enforced here, and a
    // chapter's palette loads whatever it carries. Without --palette the
    // uniform keeps the built-in 16 colours, so a default frame does not move.
    if (o.palette && o.look && loaded.p.colour == LOOK_COL_TRUE) {
        LOGF(plat, "palette_refused look=%u colour=true", loaded.p.level);
        pl_shutdown(plat, 2);
        return 2;
    }
    LookPalette pal_buf;
    std::memset(&pal_buf, 0, sizeof pal_buf);
    bool have_palette = false;
    if (o.palette) {
        Buf pbuf;
        if (!pl_read_file(plat, o.palette, &pbuf) ||
            !pal_decode((const u8*)pbuf.data, (u32)pbuf.n, &pal_buf)) {
            LOGF(plat, "palette_refused path=%s", o.palette);
            pl_shutdown(plat, 2);
            return 2;
        }
        have_palette = true;
        r_set_palette(pal_buf);
    }
    LOGF(plat, "palette=%s n=%u", have_palette ? pal_buf.name : "builtin",
         have_palette ? pal_buf.n : 16u);
    if (o.headless) r = r_init(plat_alloc_fn(plat), TIER_LAVAPIPE, &pick);
    else {
        if (o.windowed) set.full = 0;     // M4g D255: for this run; not written back
        pl_wsi_want_full(plat, set.full != 0);
        r = r_init_wsi(plat_alloc_fn(plat), TIER_LAVAPIPE, &pick, plat);
        if (r) display_log(plat, set, menu.open);
    }
    if (!r) return 4;
    plat_lp_worker_tasks(plat);   // D27: after vkCreateDevice, which r_init* just did

    if (o.plant_copy) r_set_plant_bad_copy(*r, true);
    if (o.plant_present) r_set_plant_bad_present(*r, true);
    if (o.pal_shift) r_set_pal_shift(*r, (u32)o.pal_shift);   // D158 (debug)
    if (o.plant_key_off) r_set_key_off(*r, true);             // D163 (debug)
    if (o.plant_alpha_off) r_set_alpha_off(*r, true);      // D173 (debug)
    if (o.plant_alpha >= 0.0f) r_set_alpha_override(*r, o.plant_alpha);   // D173 (debug)

    // M3r D208: --splash FILE: read it, decode it into the static RGBA buffer
    // and upload it; the loops show it before the game with the sim paused. A
    // read or decode failure, or a refused upload, logs one splash_bad line and
    // the run goes on without a splash (rc unchanged).
    bool have_splash = false;
    if (o.splash) {
        Buf sbuf;
        SplashInfo si;
        if (!pl_read_file(plat, o.splash, &sbuf) ||
            !splash_decode((const u8*)sbuf.data, sbuf.n, &si, g_splash_rgba, sizeof g_splash_rgba) ||
            !r_splash_upload(*r, g_splash_rgba, si.w, si.h)) {
            LOGF(plat, "splash_bad path=%s", o.splash);
        } else {
            have_splash = true;
            LOGF(plat, "splash level=%u size=%ux%u", (unsigned)si.level, (unsigned)si.w, (unsigned)si.h);
        }
    }

    // M3s D214: --skin FILE: read it, load it into the pending slot, queue it
    // for the room load and make it current with the scene build below (the
    // scene build is the room load). A read failure logs one skin_bad line
    // with reason=read, a load failure one with the loader's reason, and the
    // run goes on with the placeholder (rc unchanged); without --skin nothing
    // is logged and the placeholder is used.
    if (o.skin) {
        Buf kbuf;
        if (!pl_read_file(plat, o.skin, &kbuf)) {
            LOGF(plat, "skin_bad path=%s reason=read", o.skin);
        } else {
            AsErr e = as_load(as_instance(), (const u8*)kbuf.data, kbuf.n);
            if (e != AS_OK) {
                LOGF(plat, "skin_bad path=%s reason=%s", o.skin, as_err_name(e));
            } else {
                as_skin_swap(as_instance());
                as_room_load(as_instance());
                LOGF(plat, "skin name=%s meshes=%u",
                     as_skin_name(as_instance()), as_mesh_count(as_instance()));
            }
        }
    }

    RScene scene;
    if (room_mode) {
        // M3w D235: the room's scene is a zeroed RScene — no vertices, no
        // draws. r_draw on it is legal and draws nothing itself; the room's
        // quads go through r_append_ui and r_overlay. The room_tris line is
        // not logged in room mode.
        std::memset(&scene, 0, sizeof scene);
        r_set_scene(*r, &scene);
        // M4j D270: --iso fills the scene's vertices and indices with the
        // room; without it the counts stay 0 and r_draw draws nothing.
        scene.verts = (RVert*)g_iso_v;
        scene.idx = g_iso_i;
    } else {
        m0_scene_build(plat_alloc_fn(plat), &scene, as_instance());
        m0_scene_animate(&scene, 0);
        r_set_scene(*r, &scene);
        LOGF(plat, "room_tris=%u kitty_tris=%u kitties=6", m0_room_tris(), m0_kitty_tris());
    }

    GuruCtx guru;
    guru_init(guru, &plat);
    Audio au = {};
    au.p = &plat;
    au.g = &guru;
    au.rate = 48000;
    au.channels = 2;
    au.mp.rate = 48000;
    au.alloc = plat_alloc_fn(plat);

    if (o.music) {
        u8* md = 0;
        size_t mn = 0;
        if (!plat_read_path(o.music, &md, &mn, plat_alloc_fn(plat))) {
            guru_report(guru, o.music, 1, "music file not readable");
            LOGF(plat, "music=off");
        } else {
            mod_load(au, md, mn);
            if (au.mp.loaded) {
                aud_open(au, 48000, 2);
                if (au.opened) LOGF(plat, "music=on");
                else { LOGF(plat, "audio_open=failed"); LOGF(plat, "music=off"); }
            } else {
                LOGF(plat, "music=off");
            }
        }
    }

    // M3q: if --seq is given, play the cutscene before the main loop
    // (or instead of it if no frames/seconds specified). The sequence
    // drives the World through its input log and fires cues (camera,
    // look, subtitles). When done, we either exit or continue to the
    // normal frame loop with the final World state.
    // D232: the sequence state, its definition and its room live in the
    // EngineState; the references keep the code below as it was.
    SeqState& seq = es->seq;
    SeqDef& seq_def = es->seq_def;
    bool have_seq = false;
    if (o.seq) {
        if (!seq_parse_file(o.seq, &seq_def)) {
            guru_report(guru, o.seq, 1, "sequence parse failed");
            LOGF(plat, "seq_refused path=%s", o.seq);
            r_shutdown(*r);
            pl_shutdown(plat, 2);
            return 2;
        }
        // Compile the room for the sequence
        RoomSource& rsrc = es->ssrc;
        if (!room_parse_file(seq_def.room, &rsrc)) {
            guru_report(guru, seq_def.room, 1, "sequence room parse failed");
            LOGF(plat, "seq_room_refused path=%s", seq_def.room);
            r_shutdown(*r);
            pl_shutdown(plat, 2);
            return 2;
        }
        RoomBin& rb = es->srb;
        room_compile(rsrc, &rb, 0);  // room_id = 0 for sequences
        // Start the sequence (uses the EngineState's World; the sequence
        // drives its own World)
        World& seq_world = es->seq_world;
        if (!seq_start(seq, seq_def, seq_world, rb)) {
            guru_report(guru, o.seq, 1, "sequence start refused");
            LOGF(plat, "seq_start_refused path=%s", o.seq);
            r_shutdown(*r);
            pl_shutdown(plat, 2);
            return 2;
        }
        have_seq = true;
        LOGF(plat, "seq=start name=%s len=%u log_ticks=%u cues=%u",
             seq_def.name, seq_def.len, seq_def.log_count, seq_def.cue_count);
    }

    if (o.bench) {
        Bench b;
        memset(&b, 0, sizeof b);
        b.overdraw = (u32)o.overdraw;
        b.p = &plat;
        bench_lite(b, *r, (u32)(o.frames > 0 ? o.frames : 300));
        LOGF(plat, "validation_messages=%u", r_validation_count(*r));
        r_shutdown(*r);
        pl_shutdown(plat, 0);
    }

    u32 dump_list[32];
    int dump_n = 0;
    if (o.dump) {
        int got = parse_dump(o.dump, dump_list, 32);
        if (got < 0) { usage(); return 2; }
        dump_n = got;
        r_set_readback(*r, dump_n > 0);   // D290
    }

    u64 ticks = 0;
    u64 dropped = 0;
    u64 frames = 0;

    // M4j D270: the --iso room's scene — the file-level arrays, capv 62000,
    // capi 93000. RunArgs carries it only with --iso.
    IsoScene iso_scene;
    std::memset(&iso_scene, 0, sizeof iso_scene);
    iso_scene.v = g_iso_v;
    iso_scene.ix = g_iso_i;
    iso_scene.capv = 62000;
    iso_scene.capi = 93000;
    // D232: RunArgs (with its World member) is part of the EngineState too.
    RunArgs& ra = es->ra;
    ra.plat = &plat;
    ra.r = r;
    ra.scene = &scene;
    ra.au = &au;
    ra.sound = o.game && !o.headless;
    ra.dump_list = dump_list;
    ra.dump_n = dump_n;
    ra.out = o.out;
    ra.plant_present = o.plant_present;
    ra.present_dump = o.present_dump;
    ra.splash_on = have_splash;             // M3r D208
    ra.splash_windowed = !o.headless;        // M3r D208
    EventSink sink;
    memset(&sink, 0, sizeof sink);
    ra.menu = &menu;
    ra.keys = &keys;
    ra.menu_level = o.look ? loaded.p.level : (o.game ? 0u : 1u);   // M4k D274: the game's era sets it
    ra.set = &set;
    ra.sink = &sink;
    ra.seq = have_seq ? &seq : 0;
    ra.seq_def = have_seq ? &seq_def : 0;
    ra.seq_tick = 0;
    ra.seq_world = World{};
    ra.pie = &pie;
    ra.session = &sess;
    ra.glide = &es->glide;
    ra.ghost = &es->ghost;   // M3x D237: the preview lives in the EngineState
    ra.iso = &iso_scene;   // M4j D270: the iso room's scene; M4k D274: always, iso_on says when
    ra.iso_on = ra.iso_force = o.iso;   // M4k D274: --iso forces the 3D rooms
    ra.look_fixed = o.look != 0;        // M4k D274: --look keeps the startup profile
    ra.flat_era = 0;                    // M4l D278: the flat rooms' era; game_era sets it
    ra.room_bin = &es->srb;   // M3x D238: R reloads the engine's compiled room
    ra.room_src = &es->ssrc;  // M4e D250: chapter_room's name comes from it
    ra.hub = &hub_state;
    ra.hf = &hub_fields;
    ra.hd = &hd;
    ra.hub_world = &hworld;
    ra.in_hub = false;
    if (ra.chaps && ra.progress.flags) hub_enter(ra);   // M4i D266
    else game_era(ra);                                  // M4k D274: the fresh game's era
    if (o.iso && o.look && !ra.chaps) flat_art(ra, ra.menu_level);   // M4r D291: a 3D room in the look's era
    if (menu.open) menu_fill(ra);
    if (o.title) title_splash(ra);                       // D306
    if (o.game && !o.headless) {                         // D311: without a good file the game has no pages
        const char* path = "data/story/core_awakening.story";
        Buf b;
        u32 bad = pl_read_file(plat, path, &b) ? story_parse(g_story, (const char*)b.data, b.n) : 0;
        ra.story = g_story.count > 0 && !o.no_story;
        if (!g_story.count) LOGF(plat, "story_bad path=%s line=%u", path, bad);
    }
    ra.seq_tick = 0;
    if (room_mode) hint_start(ra);
    if (o.dig || o.screens || o.clicks || o.beam) {                // D347, D353, D356
        ra.chapter = &ra.chaps[0];
        ra.in_hub = false;
        game_era(ra);
        scr_init(ra.scr, o.screens_level);
        scene_go(ra, o.dig ? SC_DIG : o.clicks ? SC_CLICKS : o.beam ? SC_BEAM : ra.story && !o.screens_level ? SC_PUSH : SC_SCREENS);
        if (o.dig) dig_init(ra.dig, o.dig_level);
        else if (o.clicks) clk_init(ra.clk, o.clicks_level);
        else if (o.beam) beam_load(ra.beam, o.beam_level);
    } else if (ra.story && !ra.progress.flags) game_start(ra);  // D308

    if (o.frames >= 0) {
        run_frames(ra, (u32)o.frames, ticks, frames);
    } else {
        u64 target = o.seconds < 0 ? ~0ull : (u64)(o.seconds > 0 ? o.seconds : 1) * 50ull;
        run_seconds(ra, target, ticks, dropped, frames);
    }

    LOGF(plat, "ticks=%llu catchup_dropped=%llu frames=%llu",
              (unsigned long long)ticks, (unsigned long long)dropped,
              (unsigned long long)frames);
    // M3w D235: the room's end state, after the ticks line.
    if (room_mode) {
        HashState h;
        hash_state(sess.world, &h);
        LOGF(plat, "room_end ticks=%u win=%u lose=%u hash=%016llx",
              sess.world.head.tick, sess.world.player.win, sess.world.player.lose,
              (unsigned long long)h.fnv);
    }
    if (ra.song_data) { mod_free(au); plat_free(ra.song_data); }
    plat_exit_stats(plat);
    if (o.music || au.opened) {
        LOGF(plat, "audio_device=%s audio_frames_queued=%llu",
                  plat_audio_driver(plat), (unsigned long long)plat_audio_total_frames(plat));
    }
    u32 vc = r_validation_count(*r);
    LOGF(plat, "validation_messages=%u", vc);

    int code = 0;
#ifdef KITTY_DEBUG
    if (vc) code = 3;
#endif
    r_shutdown(*r);   // AROS frees nothing at exit: the window and the device go now
    pl_shutdown(plat, code);
    return code;
}

int main(int argc, char** argv) {
    Opts o;
    int arc = parse_args(argc, argv, o);
    if (arc) return arc;

    Plat plat;
    PlatArgs pa;
    memset(&pa, 0, sizeof pa);
    pa.lp_threads = o.lp_threads;
    pa.lp_src = "flag";
#if defined(__AROS__) && defined(KITTY_DEBUG)
    /* D37: the plant is a platform-side switch; only the AROS debug build
     * can reach this (parse_args returns 2 everywhere else). */
    if (o.plant_loader_fail) plat_aros_plant_loader_fail();
#endif
    pl_init(plat, pa);
    r_set_plat(plat);
    if (o.spv) r_set_spv_dir(o.spv);

    if (o.tier_probe) return run_probe(plat, o);
    return run_engine(plat, o);
}
