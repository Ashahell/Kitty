#include <cstring>
#include "platform.h"
#include "modules.h"
#include "plat_svc.h"
#include "audio_internal.h"

void aud_open(Audio& a, u32 rate, u16 channels) {
    a.rate = rate ? rate : 48000u;
    a.channels = channels ? channels : 2u;
    a.mp.rate = a.rate;
    a.opened = a.p ? pl_audio_open(*a.p, a.rate, a.channels) : false;
}

void aud_fill(Audio& a, i16* buf, size_t frames) {
    if (a.mp.loaded) {
        mod_render(a.mp, buf, (u32)frames);
    } else {
        memset(buf, 0, frames * 2u * sizeof(i16));
    }
}

void mod_mute(Audio& a, u8 channel, bool muted) {
    if (channel < 4u) a.mp.ch[channel].muted = muted;
}

void mod_seek(Audio& a, u32 position) {
    mod_reset(a.mp);
    mod_advance(a.mp, position);
}

void mod_order(Audio& a, u8 order) {
    mod_reset(a.mp);
    if (order < a.mp.song_len) a.mp.order_i = order;
}

void sfx_play(Audio& a, const Sfx& s) {
    if (!s.n || s.n > 5 || !s.ms) return;
    u32 v = 0;
    while (v < SFX_VOICES && a.voice[v].s && a.voice[v].s != &s) v++;    // the same sound again starts over
    if (v == SFX_VOICES) v = a.sfx_n % SFX_VOICES;
    a.voice[v].s = &s;
    a.voice[v].at = a.voice[v].phase = 0;
    a.voice[v].noise = 0x5EEDu;
    a.sfx_n++;
}

void sfx_mix(Audio& a, i16* buf, u32 frames) {
    for (SfxVoice& v : a.voice) {
        if (!v.s) continue;
        const Sfx& s = *v.s;
        u32 len = a.rate * s.ms / 1000u, all = len * s.n;
        for (u32 i = 0; i < frames; i++, v.at++) {
            if (!len || v.at >= all) { v.s = 0; break; }
            u32 k = v.at / len, in = v.at % len, hz = s.hz[k];
            if (s.slide && k + 1u < s.n) hz = (u32)((i32)hz + ((i32)s.hz[k + 1u] - (i32)hz) * (i32)(in / 16u) / (i32)(len / 16u + 1u));
            u32 was = v.phase;
            v.phase += (u32)(((u64)hz << 32) / a.rate);
            i32 w = 0;
            if (s.wave == SW_NOISE) {                    // a fresh value every eighth of a wave
                if ((was ^ v.phase) >> 29) v.noise = v.noise * 1103515245u + 12345u;
                w = (i32)(v.noise >> 16 & 0xFFFFu) - 32768;
            } else if (s.wave == SW_TRI) {
                u32 p = v.phase >> 15;                   // 0..131071
                w = p < 65536u ? (i32)p - 32768 : 98303 - (i32)p;
            } else w = v.phase >> 31 ? 20000 : -20000;
            u32 gone = s.slide ? v.at : in, of = s.slide ? all : len;
            u32 env = 256u - (u32)((u64)gone * 256u / of);
            if (gone < 48u) env = env * gone / 48u;      // no click
            w = w * (i32)s.vol / 64 * (i32)env / 256;
            for (u32 c = 0; c < 2; c++) {
                i32 o = (i32)buf[i * 2u + c] + w;
                buf[i * 2u + c] = (i16)(o > 32767 ? 32767 : o < -32768 ? -32768 : o);
            }
        }
    }
}

/* Top up to the high-water mark (at most four buffers per tick), so the
   device's clock, not the tick rate, decides how much is rendered. */
void aud_tick(Audio& a) {
    if (!a.opened || !a.mp.loaded || !a.p) return;
    i16 buf[960 * 2];
    for (u32 k = 0; k < 4u && pl_audio_queued_frames(*a.p) < 3840u; k++) {
        mod_render(a.mp, buf, 960);
        if (a.fade) {                            // a buffer is a tick long
            for (u32 i = 0; i < 960 * 2; i++) buf[i] = (i16)((i32)buf[i] * (i32)(a.fade - 1u) / (i32)FADE_TICKS);
            if (a.fade > 1u) a.fade--;
        }
        sfx_mix(a, buf, 960);
        pl_audio_queue(*a.p, buf, 960u);
    }
}
