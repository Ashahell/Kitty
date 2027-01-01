// Host test for the MOD replayer: effects, tick length, determinism hash, rejects.
// Uses the engine's own modplay code (no re-implementation).
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <initializer_list>
#include "platform.h"
#include "modules.h"
#include "plat_priv.h"
#include "guru_internal.h"
#include "audio_internal.h"

struct Mod {
    Plat p;
    GuruCtx g;
    Audio au;
    u8* data;
    size_t n;
};

static int g_fail;

static void check(const char* name, bool ok) {
    std::printf("CASE %s %s\n", name, ok ? "PASS" : "FAIL");
    if (!ok) g_fail = 1;
}

static void setup(Mod& m) {
    PlatArgs pa;
    std::memset(&pa, 0, sizeof pa);
    pl_init(m.p, pa);
    guru_init(m.g, &m.p);
    std::memset(&m.au, 0, sizeof m.au);
    m.au.p = &m.p;
    m.au.g = &m.g;
    m.au.rate = 48000;
    m.au.channels = 2;
    m.au.mp.rate = 48000;
    m.au.alloc = plat_alloc_fn(m.p);
    m.data = 0;
    m.n = 0;
}

static bool load(Mod& m, const char* path) {
    setup(m);
    if (!plat_read_path(path, &m.data, &m.n, plat_alloc_fn(m.p))) return false;
    mod_load(m.au, m.data, m.n);
    return m.au.mp.loaded;
}

static u64 hash_render(const ModState& src, u32 frames, bool* silent) {
    ModState m = src;
    mod_reset(m);
    i16 buf[960 * 2];
    u64 h = 14695981039346656037ull;
    u32 left = frames;
    bool zero = true;
    while (left) {
        u32 n = left > 960u ? 960u : left;
        mod_render(m, buf, n);
        for (u32 i = 0; i < n * 2u; i++) {
            u16 v = (u16)buf[i];
            u8 lo = (u8)(v & 0xFFu);
            u8 hi = (u8)(v >> 8);
            h ^= (u64)lo;
            h *= 1099511628211ull;
            h ^= (u64)hi;
            h *= 1099511628211ull;
            if (buf[i] != 0) zero = false;
        }
        left -= n;
    }
    if (silent) *silent = zero;
    return h;
}

static void fixture_path(const char* argv1, const char* name, char* out, size_t cap) {
    const char* slash = std::strrchr(argv1, '/');
    size_t dirlen = slash ? (size_t)(slash - argv1) : 0;
    if (dirlen) std::snprintf(out, cap, "%.*s/%s", (int)dirlen, argv1, name);
    else std::snprintf(out, cap, "%s", name);
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: t-modplay FILE.mod\n");
        return 2;
    }
    Mod md;
    if (!load(md, argv[1])) {
        std::fprintf(stderr, "t-modplay: cannot load %s\n", argv[1]);
        return 1;
    }
    const ModState base = md.au.mp;

    {
        ModState m = base;
        mod_reset(m);
        u32 speed0 = m.speed, tempo0 = m.tempo;
        mod_apply_effect(m, 0, 0xF, 0x00);
        check("F00_ignored", m.speed == speed0 && m.tempo == tempo0);
    }
    {
        ModState m = base;
        mod_reset(m);
        mod_apply_effect(m, 0, 0xF, 0x01);
        check("F01_speed1", m.speed == 1u && m.tempo == 125u);
    }
    {
        ModState m = base;
        mod_reset(m);
        mod_apply_effect(m, 0, 0xF, 0x1F);
        check("F1F_speed31", m.speed == 31u && m.tempo == 125u);
    }
    {
        ModState m = base;
        mod_reset(m);
        mod_apply_effect(m, 0, 0xF, 0x20);
        check("F20_tempo32", m.tempo == 32u && m.speed == 6u);
    }
    {
        ModState m = base;
        mod_reset(m);
        mod_apply_effect(m, 2, 0xF, 0x7D);
        u32 first = mod_tick_frames(m);
        check("F7D_tempo125_960", m.tempo == 125u && first == 960u);
    }
    {
        ModState m = base;
        mod_reset(m);
        mod_apply_effect(m, 3, 0xF, 0xFF);
        check("FFF_tempo255", m.tempo == 255u);
    }
    {
        ModState m = base;
        mod_reset(m);
        mod_apply_effect(m, 0, 0xF, 0x7D);
        u32 total = 0;
        for (u32 i = 0; i < 125u; i++) total += mod_tick_frames(m);
        check("tick_total_125", total == 120000u);
    }
    {
        ModState m = base;
        mod_reset(m);
        mod_apply_effect(m, 0, 0xF, 0xFF);
        u32 total = 0;
        for (u32 i = 0; i < 255u; i++) total += mod_tick_frames(m);
        check("tick_total_255", total == 120000u);
    }
    {
        ModState m = base;
        mod_reset(m);
        mod_apply_effect(m, 3, 0xC, 0x40);
        check("C40_vol64", m.ch[3].volume == 64u);
    }
    {
        ModState m = base;
        mod_reset(m);
        mod_apply_effect(m, 1, 0xC, 0x41);
        check("C41_clamp64", m.ch[1].volume == 64u);
    }
    {
        ModState m = base;
        mod_reset(m);
        m.order_i = 1;
        m.row = 1;
        m.speed = 1;
        m.tick_in_row = 0;
        mod_apply_effect(m, 1, 0xD, 0x15);
        mod_advance(m, 1);
        check("D15_row15", m.row == 15u && m.order_i == 2u);
    }
    {
        ModState m = base;
        mod_reset(m);
        m.order_i = 1;
        m.row = 1;
        m.speed = 1;
        m.tick_in_row = 0;
        mod_apply_effect(m, 0, 0xD, 0x64);
        mod_advance(m, 1);
        check("D64_row0", m.row == 0u && m.order_i == 2u);
    }
    {
        ModState m = base;
        mod_reset(m);
        m.order_i = 1;
        m.row = 1;
        m.speed = 1;
        m.tick_in_row = 0;
        mod_apply_effect(m, 2, 0xB, 0x02);
        mod_advance(m, 1);
        check("B_jump", m.order_i == 2u && m.row == 0u && !m.pos_jump);
    }

    ModState step_src = base;
    u32 step428 = mod_step_at(step_src, 0);
    std::printf("step_428=%u\n", step428);
    check("step_428", step428 == 11314u);

    bool silent_a = false, silent_b = false;
    u64 h_all = hash_render(base, 480000u, &silent_a);
    {
        Audio muted = md.au;
        mod_mute(muted, 0, true);
        u64 h_mute = hash_render(muted.mp, 480000u, 0);
        check("mute_changes_hash", h_mute != h_all);
    }
    {
        Audio muted = md.au;
        for (u8 c = 0; c < 4; c++) mod_mute(muted, c, true);
        u64 h_mute = hash_render(muted.mp, 480000u, &silent_b);
        (void)h_mute;
        check("mute_all_silent", silent_b);
    }
    if (silent_a) {
        std::printf("t-modplay: base render is silent\n");
        g_fail = 1;
    }

    {   // D349: a sound is heard, ends by itself, and never wraps round
        static const Sfx loud = { 0, 0, 64, 2, 40, { 440, 880 } }, slide = { 2, 1, 64, 5, 20, { 900, 60, 700, 80, 400 } }, tri = { 1, 1, 64, 2, 40, { 1000, 50 } };
        static Audio fx;
        static i16 out[960 * 2];
        std::memset(&fx, 0, sizeof fx);
        fx.rate = 48000;
        static Audio low;
        static i16 under[960 * 2];
        std::memset(&low, 0, sizeof low);
        low.rate = 48000;
        for (Audio* x : { &fx, &low }) { sfx_play(*x, loud); sfx_play(*x, slide); sfx_play(*x, tri); }
        u32 heard = 0, wrapped = 0, ticks = 0;
        for (; ticks < 20; ticks++) {                    // the same sounds over a high and over no level
            for (i16& v : out) v = 30000;
            for (i16& v : under) v = 0;
            sfx_mix(fx, out, 960);
            sfx_mix(low, under, 960);
            u32 other = 0;
            for (u32 i = 0; i < 960 * 2; i++) { other += out[i] != 30000; wrapped += out[i] < under[i]; }
            if (!other) break;
            heard++;
        }
        check("sfx_heard_and_over", heard == 5 && ticks == 5);
        check("sfx_no_wrap", wrapped == 0);
        for (i16& v : out) v = 123;
        sfx_mix(fx, out, 960);
        check("sfx_silent_adds_nothing", out[0] == 123 && out[1919] == 123);
    }

    const char* bad[4] = { "bad_len0.mod", "bad_len129.mod",
                           "bad_trunc_pattern.mod", "bad_trunc_sample.mod" };
    const char* names[4] = { "reject_len0", "reject_len129",
                             "reject_trunc_pattern", "reject_trunc_sample" };
    for (u32 i = 0; i < 4; i++) {
        char path[512];
        fixture_path(argv[1], bad[i], path, sizeof path);
        u8* data = 0;
        size_t n = 0;
        bool read_ok = plat_read_path(path, &data, &n, plat_alloc_fn(md.p));
        u32 before = guru_ring_count(md.g);
        Audio probe;
        std::memset(&probe, 0, sizeof probe);
        probe.p = &md.p;
        probe.g = &md.g;
        probe.rate = 48000;
        probe.channels = 2;
        probe.mp.rate = 48000;
        probe.alloc = plat_alloc_fn(md.p);
        if (read_ok) mod_load(probe, data, n);
        u32 after = guru_ring_count(md.g);
        bool ok = read_ok && !probe.mp.loaded && after == before + 1u;
        check(names[i], ok);
        if (data) plat_free(data);
    }

    // D304: the ending's music keeps the scenes' times. A tick of the module is one of the game.
    {
        Mod e;
        setup(e);
        bool got = plat_read_path("data/music/ending.mod", &e.data, &e.n, plat_alloc_fn(e.p));
        if (got) mod_load(e.au, e.data, e.n);
        ModState& m = e.au.mp;
        check("ending_loads", got && m.loaded && m.song_len == 9 && m.effects_ignored == 0);
        // The tick at which a row of an order starts, or 0xffffffff when it is not reached by the end.
        auto starts = [&](u8 order, u8 at_order, u32 row, u32 end) {
            mod_order(e.au, order);
            for (u32 t = 0; t <= end; t++) {
                if (m.tick_in_row == 0 && m.order_i == at_order && m.row == row) return t;
                mod_advance(m, 1);
            }
            return 0xffffffffu;
        };
        bool sync = true;                                   // reboot_frame's times
        for (u32 i = 0; i < 4; i++) sync = sync && starts(4, 4, 5 + 2 * i, REBOOT_TICKS) == 25 + 12 * i;
        sync = sync && starts(4, 4, 12, REBOOT_TICKS) == 90;
        for (u32 i = 0; i < 7; i++) sync = sync && starts(4, 4, 13 + i, REBOOT_TICKS) == 110 + 20 * i;
        check("ending_reboot_in_step", sync);
        check("ending_contribs_length", starts(3, 8, 0, 450) == 448);
        check("ending_credits_last_chord", starts(5, 7, 48, CREDITS_TICKS) == 880 && starts(5, 8, 0, CREDITS_TICKS) == 960);
        check("ending_swarm_loops", starts(0, 1, 63, 2000) == 762 && m.pos_jump == false);
        mod_order(e.au, 0);
        mod_advance(m, 768);
        check("ending_swarm_back", m.order_i == 0 && m.row == 0);
        const u8 order[6] = { 0, 2, 3, 4, 5, 8 };
        const u32 len[6] = { 768, 384, 450, REBOOT_TICKS, CREDITS_TICKS, 50 };
        bool loud = true, clipped = false;
        for (u32 s = 0; s < 6; s++) {
            mod_order(e.au, order[s]);
            i32 top = 0;
            for (u32 t = 0; t < len[s]; t++) {
                i16 buf[960 * 2];
                mod_render(m, buf, 960);
                for (u32 i = 0; i < 960 * 2; i++) if (buf[i] > top || -buf[i] > top) top = buf[i] < 0 ? -buf[i] : buf[i];
            }
            std::printf("ending order=%u peak=%d\n", (u32)order[s], (int)top);
            if (order[s] == 8 ? top != 0 : top < 3000) loud = false;
            if (top >= 32767) clipped = true;
        }
        check("ending_heard", loud);
        check("ending_not_clipped", !clipped);
        for (u8 c = 1; c < 4; c++) mod_mute(e.au, c, true);
        mod_order(e.au, 0);
        bool silent = true;
        hash_render(m, 48000u * 3u, &silent);
        check("ending_heart_left", !silent);
    }

    // D305: the ProTracker effects, on a pattern of one's own. Periods 428 and 214 are C-2 and C-3.
    {
        static u8 pat[1024];
        auto play = [&](std::initializer_list<u32> cells, u32 ticks) {      // channel 1, a cell a row
            std::memset(pat, 0, sizeof pat);
            u32 r = 0;
            for (u32 c : cells) {
                for (u32 b = 0; b < 4; b++) pat[r * 16 + b] = (u8)(c >> (24 - 8 * b));
                r++;
            }
            ModState m = base;
            mod_reset(m);
            m.pat = pat;
            m.order[0] = 0;
            mod_advance(m, ticks);
            return m;
        };
        auto cell = [](u32 smp, u32 period, u32 fx) { return ((smp & 0xF0u) << 24) | (period << 16) | ((smp & 15u) << 12) | fx; };
        auto at = [&](u32 period) { return play({ cell(1, period, 0) }, 1).ch[0].step; };
        const u32 arp = cell(1, 428, 0x047);
        check("arpeggio", play({ arp }, 1).ch[0].step == at(428) && play({ arp }, 2).ch[0].step == at(339) &&
                          play({ arp }, 3).ch[0].step == at(285) && play({ arp }, 4).ch[0].step == at(428));
        check("arpeggio_ends", play({ arp, 0 }, 7).ch[0].step == at(428));
        check("slide_up", play({ cell(1, 428, 0x104) }, 6).ch[0].period == 408u);
        check("slide_down", play({ cell(1, 428, 0x204) }, 6).ch[0].period == 448u);
        check("slide_stops", play({ cell(1, 120, 0x1FF) }, 6).ch[0].period == 113u && play({ cell(1, 850, 0x2FF) }, 6).ch[0].period == 856u);
        const u32 to = cell(1, 214, 0x330);
        check("slide_to_note", play({ cell(1, 428, 0), to }, 7).ch[0].period == 428u &&
                               play({ cell(1, 428, 0), to }, 8).ch[0].period == 380u && play({ cell(1, 428, 0), to }, 12).ch[0].period == 214u);
        const ModState v = play({ cell(1, 428, 0x484) }, 3);
        check("vibrato", v.ch[0].period == 428u && v.ch[0].step < at(428) && play({ cell(1, 428, 0x484), 0 }, 7).ch[0].step == at(428));
        check("volume_slide", play({ cell(1, 428, 0xA04) }, 6).ch[0].volume == 44u && play({ cell(1, 428, 0xA0F) }, 6).ch[0].volume == 0u &&
                              play({ cell(1, 428, 0xAF0) }, 6).ch[0].volume == 64u);
        check("sample_offset", play({ cell(1, 428, 0x902) }, 1).ch[0].pos == 512u << 16);
        check("note_cut", play({ cell(1, 428, 0xEC3) }, 3).ch[0].volume == 64u && play({ cell(1, 428, 0xEC3) }, 4).ch[0].volume == 0u);
        check("note_delay", !play({ cell(1, 428, 0xED3) }, 3).ch[0].active && play({ cell(1, 428, 0xED3) }, 4).ch[0].active);
        check("fine_slides", play({ cell(1, 428, 0xE14) }, 6).ch[0].period == 424u && play({ cell(1, 428, 0xEB4) }, 6).ch[0].volume == 60u);
    }

    // D306: the splash's theme.
    {
        Mod e;
        setup(e);
        bool got = plat_read_path("data/music/theme.mod", &e.data, &e.n, plat_alloc_fn(e.p));
        if (got) mod_load(e.au, e.data, e.n);
        ModState& m = e.au.mp;
        check("theme_loads", got && m.loaded && m.effects_ignored == 0);
        mod_order(e.au, 0);
        i32 top = 0;
        u32 quiet = 0, still = 0, back = 0;
        for (u32 t = 0; t < 3000; t++) {
            if (t && !back && m.order_i == 1 && m.row == 0 && m.tick_in_row == 0 && t > 192) back = t;
            i16 buf[960 * 2];
            mod_render(m, buf, 960);
            bool any = false;
            for (u32 i = 0; i < 960 * 2; i++) {
                i32 x = buf[i] < 0 ? -(i32)buf[i] : buf[i];
                if (x > top) top = x;
                if (x > 200) any = true;
            }
            still = any ? 0 : still + 1;
            if (still > quiet) quiet = still;
        }
        std::printf("theme peak=%d quiet=%u loop=%u\n", (int)top, quiet, back);
        check("theme_not_clipped", top < 32767 && top > 16000);
        check("theme_no_gap", quiet < 10);
        check("theme_goes_round", back == 192u + 6u * 384u);
        mod_free(e.au);
        check("theme_freed", !m.loaded && !m.smp[0].data);
    }

    std::printf("hash10s=%016llx\n", (unsigned long long)h_all);
    std::printf(g_fail ? "FAIL t-modplay\n" : "PASS t-modplay\n");
    return g_fail;
}
