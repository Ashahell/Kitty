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
        pl_audio_queue(*a.p, buf, 960u);
    }
}
