#include <cstring>
#include "platform.h"
#include "modules.h"
#include "rt_fmt.h"
#include "audio_internal.h"

void plat_free(void* p);

static u16 be16(const u8* p) { return (u16)((p[0] << 8) | p[1]); }

static u32 calc_step(u32 period, u32 rate) {
    if (!period || !rate) return 0;
    u64 a = (u64)3546895u << 16;
    return (u32)(a / ((u64)period * (u64)rate));
}

static void reject(Audio& a, const char* why) {
    a.mp.loaded = false;
    if (a.g) guru_report(*a.g, "src/audio/modplay.cpp", __LINE__, why);
}

void mod_reset(ModState& m) {
    bool mu[4];
    for (u32 i = 0; i < 4; i++) mu[i] = m.ch[i].muted;
    m.speed = 6;
    m.tempo = 125;
    m.acc = 0;
    m.order_i = 0;
    m.row = 0;
    m.tick_in_row = 0;
    m.tick_left = 0;
    m.tick = 0;
    m.pos_jump = false;
    m.row_break = false;
    m.jump_order = 0;
    m.break_row = 0;
    for (u32 i = 0; i < 4; i++) {
        m.ch[i].period = 0;
        m.ch[i].step = 0;
        m.ch[i].pos = 0;
        m.ch[i].volume = 0;
        m.ch[i].sample = 0;
        m.ch[i].active = false;
        m.ch[i].muted = mu[i];
        m.ch[i].eff = m.ch[i].param = 0;
        m.ch[i].slide_to_speed = m.ch[i].vib_speed = m.ch[i].vib_depth = m.ch[i].vib_pos = 0;
        m.ch[i].target = m.ch[i].delayed = 0;
    }
}

// D305: the effects of the ProTracker tunes: 0xy arpeggio, 1xx and 2xx slides, 3xx slide to a
// note, 4xy vibrato, 5xy and 6xy those two with a volume slide, 9xx sample offset, Axy volume
// slide, E1x E2x EAx EBx fine slides, E9x retrigger, ECx cut, EDx delay. Finetune is not read.
static const u16 k_period[36] = {
    856, 808, 762, 720, 678, 640, 604, 570, 538, 508, 480, 453, 428, 404, 381, 360, 339, 320,
    302, 285, 269, 254, 240, 226, 214, 202, 190, 180, 170, 160, 151, 143, 135, 127, 120, 113 };
static const u8 k_sine[32] = { 0, 24, 49, 74, 97, 120, 141, 161, 180, 197, 212, 224, 235, 244, 250, 253,
                               255, 253, 250, 244, 235, 224, 212, 197, 180, 161, 141, 120, 97, 74, 49, 24 };
static constexpr u32 PERIOD_MIN = 113, PERIOD_MAX = 856;

static void volume_slide(ModCh& c, u32 up, u32 down) {
    if (up) c.volume = c.volume + up > 64u ? 64u : c.volume + up;
    else c.volume = c.volume > down ? c.volume - down : 0u;
}

static void period_slide(ModCh& c, u32 up, u32 down) {     // up in pitch is down in period
    if (!c.period) return;
    if (up) c.period = c.period > PERIOD_MIN + up ? c.period - up : PERIOD_MIN;
    else c.period = c.period + down < PERIOD_MAX ? c.period + down : PERIOD_MAX;
}

static bool effect_known(u8 eff, u8 par) {
    if (eff == 0xE) {
        u32 x = par >> 4;
        return x == 1 || x == 2 || x == 9 || x == 0xA || x == 0xB || x == 0xC || x == 0xD;
    }
    return eff != 7 && eff != 8;
}

// The first tick of a row, after its note.
void mod_row_effect(ModState& m, u8 ch, u8 eff, u8 param) {
    ModCh& c = m.ch[ch & 3u];
    u32 x = param >> 4, y = param & 15u;
    c.eff = eff;
    c.param = param;
    if (eff == 3 && param) c.slide_to_speed = param;
    if (eff == 4) { if (x) c.vib_speed = (u8)x; if (y) c.vib_depth = (u8)y; }
    if (eff == 9 && c.pos == 0) c.pos = (u32)param << 24;      // 256 bytes a step
    if (eff == 0xE) {
        if (x == 1) period_slide(c, y, 0);
        else if (x == 2) period_slide(c, 0, y);
        else if (x == 0xA) volume_slide(c, y, 0);
        else if (x == 0xB) volume_slide(c, 0, y);
        else if (x == 0xC && y == 0) c.volume = 0;
    }
    if (eff == 1 || eff == 2 || eff == 0xE) c.step = calc_step(c.period, m.rate);
}

// The other ticks of a row.
static void process_tick(ModState& m) {
    for (u32 i = 0; i < 4; i++) {
        ModCh& c = m.ch[i];
        u32 x = c.param >> 4, y = c.param & 15u, t = m.tick_in_row, period = c.period;
        switch (c.eff) {
        case 0x0:
            if (!c.param) continue;
            if (t % 3u) {
                u32 n = 0;
                while (n < 35u && k_period[n] > c.period) n++;
                n += t % 3u == 1u ? x : y;
                period = k_period[n > 35u ? 35u : n];
            }
            break;
        case 0x1: period_slide(c, c.param, 0); period = c.period; break;
        case 0x2: period_slide(c, 0, c.param); period = c.period; break;
        case 0x3: case 0x5:
            if (c.target > c.period) c.period = c.period + c.slide_to_speed < c.target ? c.period + c.slide_to_speed : c.target;
            else if (c.target && c.target < c.period) c.period = c.period > c.target + c.slide_to_speed ? c.period - c.slide_to_speed : c.target;
            period = c.period;
            if (c.eff == 0x5) volume_slide(c, x, y);
            break;
        case 0x4: case 0x6: {
            c.vib_pos = (u8)((c.vib_pos + c.vib_speed) & 63u);
            u32 d = (u32)k_sine[c.vib_pos & 31u] * c.vib_depth / 128u;
            period = c.vib_pos < 32u ? c.period + d : c.period > d ? c.period - d : c.period;
            if (c.eff == 0x6) volume_slide(c, x, y);
            break;
        }
        case 0xA: volume_slide(c, x, y); continue;
        case 0xE:
            if (x == 0x9 && y && t % y == 0) { c.pos = 0; c.active = c.step != 0; }
            if (x == 0xC && t == y) c.volume = 0;
            if (x == 0xD && t == y && c.delayed) {
                c.period = c.delayed;
                c.delayed = 0;
                c.step = calc_step(c.period, m.rate);
                c.pos = 0;
                c.active = c.step != 0;
            }
            continue;
        default: continue;
        }
        if (period) c.step = calc_step(period, m.rate);
    }
}

void mod_apply_effect(ModState& m, u8 ch, u8 eff, u8 param) {
    switch (eff) {
    case 0xF:
        if (param == 0) break;
        if (param < 0x20) m.speed = param;
        else m.tempo = param;
        break;
    case 0xC:
        m.ch[ch & 3u].volume = param > 64u ? 64u : param;
        break;
    case 0xB:
        m.pos_jump = true;
        m.jump_order = param;
        break;
    case 0xD: {
        u32 r = (u32)(param >> 4) * 10u + (u32)(param & 15u);
        if (r > 63u) r = 0;
        m.row_break = true;
        m.break_row = r;
        break;
    }
    default:
        break;
    }
}

u32 mod_tick_frames(ModState& m) {
    m.acc += 120000u;
    u32 f = m.acc / (m.tempo ? m.tempo : 125u);
    m.acc %= (m.tempo ? m.tempo : 125u);
    return f;
}

static void process_row(ModState& m) {
    const u8* base = m.pat + (u32)m.order[m.order_i] * 1024u + m.row * 16u;
    for (u32 ch = 0; ch < 4; ch++) {
        u8 b0 = base[ch * 4 + 0], b1 = base[ch * 4 + 1];
        u8 b2 = base[ch * 4 + 2], b3 = base[ch * 4 + 3];
        u32 period = ((u32)(b0 & 0x0Fu) << 8) | b1;
        u8 smp = (u8)((b0 & 0xF0u) | (b2 >> 4));
        u8 eff = (u8)(b2 & 0x0Fu);
        // A bent or an arpeggio's pitch ends with its row.
        if (m.ch[ch].eff == 0x4 || m.ch[ch].eff == 0x6 || (m.ch[ch].eff == 0x0 && m.ch[ch].param))
            m.ch[ch].step = calc_step(m.ch[ch].period, m.rate);
        bool slides = (eff == 0x3 || eff == 0x5) && m.ch[ch].active;
        bool waits = eff == 0xE && (b3 >> 4) == 0xD && (b3 & 15u) != 0;
        if (period && slides) m.ch[ch].target = period;
        else if (period && waits) m.ch[ch].delayed = period;
        else if (period) {
            m.ch[ch].period = period;
            m.ch[ch].step = calc_step(period, m.rate);
            m.ch[ch].pos = 0;
            m.ch[ch].active = m.ch[ch].step != 0;
        }
        if (smp > 0 && smp <= 31) {
            m.ch[ch].sample = (u8)(smp - 1u);
            if (m.smp[smp - 1].volume) m.ch[ch].volume = m.smp[smp - 1].volume;
        }
        mod_apply_effect(m, (u8)ch, eff, b3);
        mod_row_effect(m, (u8)ch, eff, b3);
    }
}

static void advance_row(ModState& m) {
    if (m.pos_jump) {
        m.order_i = m.jump_order;
        m.row = 0;
        m.pos_jump = false;
        m.row_break = false;
    } else if (m.row_break) {
        m.order_i++;
        m.row = m.break_row;
        m.row_break = false;
    } else {
        m.row++;
        if (m.row >= 64u) { m.row = 0; m.order_i++; }
    }
    if (m.order_i >= m.song_len) {
        m.order_i = m.restart < m.song_len ? m.restart : 0u;
        m.row = 0;
    }
}

static i16 clip16(i32 v) {
    if (v > 32767) return 32767;
    if (v < -32768) return -32768;
    return (i16)v;
}

static void mix(ModState& m, i16* out, u32 n) {
    for (u32 f = 0; f < n; f++) {
        i32 l = 0, r = 0;
        for (u32 c = 0; c < 4; c++) {
            ModCh& ch = m.ch[c];
            if (!ch.active || ch.muted || !ch.step) continue;
            const ModSample& s = m.smp[ch.sample];
            u32 idx = ch.pos >> 16;
            if (s.loop && s.loop_len && idx >= s.loop_start + s.loop_len) {
                u32 edge = s.loop_start + s.loop_len;
                u32 over = idx - edge;
                ch.pos -= ((over / s.loop_len) + 1u) * (s.loop_len << 16);
                idx = ch.pos >> 16;
            }
            if (idx >= s.len) { ch.active = false; continue; }
            i32 v = ((i32)s.data[idx] * (i32)ch.volume) / 64;
            if (c == 0 || c == 3) l += v; else r += v;
            ch.pos += ch.step;
        }
        out[f * 2 + 0] = clip16(l);
        out[f * 2 + 1] = clip16(r);
    }
}

void mod_render(ModState& m, i16* out, u32 frames) {
    u32 done = 0;
    while (done < frames) {
        if (m.tick_left == 0) {
            if (m.tick_in_row == 0) process_row(m); else process_tick(m);
            m.tick_left = mod_tick_frames(m);
            if (!m.tick_left) m.tick_left = 1;
        }
        u32 n = frames - done;
        if (n > m.tick_left) n = m.tick_left;
        mix(m, out + done * 2, n);
        done += n;
        m.tick_left -= n;
        if (!m.tick_left) {
            m.tick++;
            m.tick_in_row++;
            if (m.tick_in_row >= m.speed) {
                m.tick_in_row = 0;
                advance_row(m);
            }
        }
    }
}

u32 mod_step_at(ModState& src, u32 tick) {
    ModState m = src;
    mod_reset(m);
    for (u32 i = 0; i <= tick; i++) {
        if (m.tick_in_row == 0) process_row(m); else process_tick(m);
        if (i == tick) return m.ch[0].step;
        m.tick_in_row++;
        if (m.tick_in_row >= m.speed) { m.tick_in_row = 0; advance_row(m); }
    }
    return m.ch[0].step;
}

void mod_advance(ModState& m, u32 ticks) {
    for (u32 i = 0; i < ticks; i++) {
        if (m.tick_in_row == 0) process_row(m); else process_tick(m);
        m.tick++;
        m.tick_in_row++;
        if (m.tick_in_row >= m.speed) { m.tick_in_row = 0; advance_row(m); }
    }
}

void mod_free(Audio& a) {
    for (u32 i = 0; i < 31; i++) {
        if (a.mp.smp[i].data) plat_free(a.mp.smp[i].data);
        a.mp.smp[i].data = 0;
    }
    a.mp.loaded = false;
}

void mod_load(Audio& a, const u8* mod, size_t n) {
    ModState& m = a.mp;
    u32 rate = m.rate ? m.rate : a.rate;
    bool mu[4];
    for (u32 i = 0; i < 4; i++) mu[i] = m.ch[i].muted;
    memset(&m, 0, sizeof m);
    m.rate = rate ? rate : 48000u;
    for (u32 i = 0; i < 4; i++) m.ch[i].muted = mu[i];
    m.loaded = false;
    if (!mod || n < 1084u) { reject(a, "module shorter than header"); return; }
    u8 sl = mod[950];
    if (sl == 0) { reject(a, "song length 0"); return; }
    if (sl > 128) { reject(a, "song length above 128"); return; }
    if (memcmp(mod + 1080, "M.K.", 4) != 0) { reject(a, "not a 4-channel M.K. module"); return; }
    u32 maxp = 0;
    for (u32 i = 0; i < sl; i++) {
        m.order[i] = mod[952 + i];
        if (m.order[i] > maxp) maxp = m.order[i];
    }
    m.song_len = sl;
    m.restart = mod[951];
    if (m.restart >= m.song_len) m.restart = 0;
    u32 npat = maxp + 1u;
    u32 pat_bytes = npat * 1024u;
    if (1084u + pat_bytes > n) { reject(a, "pattern data shorter than the order table needs"); return; }
    u32 off = 1084u + pat_bytes;
    for (u32 i = 0; i < 31; i++) {
        const u8* s = mod + 20u + i * 30u;
        u32 words = be16(s + 22);
        u32 bytes = words * 2u;
        u32 lstart = be16(s + 26) * 2u;
        u32 llen = be16(s + 28) * 2u;
        if (off + bytes > n) { reject(a, "sample data past the end of the file"); return; }
        ModSample& d = m.smp[i];
        d.len = bytes;
        d.volume = s[25] > 64u ? 64u : s[25];
        d.loop_start = lstart;
        d.loop_len = llen;
        d.loop = (llen > 2u && lstart + llen <= bytes);
        d.data = 0;
        if (bytes) {
            d.data = (i16*)a.alloc((size_t)bytes * sizeof(i16));
            if (!d.data) { reject(a, "sample allocation failed"); return; }
            for (u32 j = 0; j < bytes; j++) d.data[j] = (i16)((i16)(i8)mod[off + j] << 8);
        }
        off += bytes;
    }
    m.pat = mod + 1084;
    m.npat = npat;
    m.tick = 0;
    m.effects_ignored = 0;
    for (u32 p = 0; p < npat; p++) {
        for (u32 r = 0; r < 64; r++) {
            for (u32 c = 0; c < 4; c++) {
                const u8* cell = m.pat + p * 1024u + r * 16u + c * 4u;
                u8 eff = (u8)(cell[2] & 0x0Fu);
                u8 par = cell[3];
                if (!effect_known(eff, par)) m.effects_ignored++;
            }
        }
    }
    if (a.p) {
        char line[64];
        rt_fmt(line, sizeof line, "effects_ignored=%u", m.effects_ignored);
        pl_log(*a.p, line);
    }
    m.loaded = true;
    mod_reset(m);
}
