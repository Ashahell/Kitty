// splash.cpp — M3r D206: the .ksplash decoder (splash.h). Two passes over the
// output buffer: first the PackBits stream (IFF ILBM ByteRun1: control 0..127
// a literal run of control+1 bytes, 129..255 the next byte repeated
// 257-control times, 128 a no-op) into out[0..w*h*pel), then the expansion to
// RGBA8 in place, backwards through the pixels — each pixel's source bytes are
// read before any later (lower-index) iteration can overwrite them, so the
// expansion needs no second buffer. No allocation, no stack buffer above
// 4 KiB, no platform, render or sim header: the host test links it alone.
#include "splash.h"
#include <cstring>

namespace {

// The bounds D206 sets: width at most 640 and height at most 512 (the largest
// internal target of art bible v2a §2.1), and ncolours 1..256 when indexed.
constexpr size_t k_max_w = 640;
constexpr size_t k_max_h = 512;

uint16_t rd_u16(const uint8_t* p) {
    return (uint16_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8));
}

uint32_t rd_u32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

}  // namespace

uint64_t splash_fnv1a64(const uint8_t* p, size_t n) {
    uint64_t h = 0xcbf29ce484222325ull;
    for (size_t i = 0; i < n; i++) {
        h ^= (uint64_t)p[i];
        h *= 0x100000001b3ull;
    }
    return h;
}

bool splash_decode(const uint8_t* data, size_t n, SplashInfo* info, uint8_t* out, size_t cap) {
    // The header: magic(4) version(1) level(1) width(2) height(2) ncolours(2).
    if (n < 12) return false;
    if (data[0] != 'K' || data[1] != 'S' || data[2] != 'P' || data[3] != 'L') return false;
    if (data[4] != 1) return false;
    uint8_t level = data[5];
    if (level < 1 || level > 4) return false;
    uint16_t w = rd_u16(data + 6);
    uint16_t h = rd_u16(data + 8);
    uint16_t ncol = rd_u16(data + 10);
    if (w == 0 || h == 0 || (size_t)w > k_max_w || (size_t)h > k_max_h) return false;
    if (ncol != 0 && ncol > 256) return false;

    size_t px = (size_t)w * (size_t)h;                  // pixels, at most 640*512
    size_t stream_px = (ncol == 0) ? px * 3 : px;       // stream bytes the image needs
    if (px * 4 > cap) return false;                     // the RGBA output must fit; before any write

    size_t off = 12;
    const uint8_t* pal = 0;
    if (ncol != 0) {
        pal = data + off;
        if (off + (size_t)ncol * 3 > n) return false;   // palette past the end
        off += (size_t)ncol * 3;
    }
    if (off + 4 > n) return false;                      // the packed-length field
    uint32_t packed = rd_u32(data + off);
    off += 4;
    if ((size_t)packed > n - off) return false;         // packed length past the end

    // Pass 1: the stream into out[0..stream_px). A run that would write past
    // the image, or past the stream, is malformed; so is a stream that ends
    // before the image is full, or bytes trailing the full image.
    const uint8_t* sp = data + off;
    size_t o = 0;      // image bytes written
    size_t used = 0;   // stream bytes consumed
    while (o < stream_px) {
        if (used >= (size_t)packed) return false;       // stream ends before the image is full
        uint8_t c = sp[used];
        if (c < 128) {
            size_t cnt = (size_t)c + 1;                 // 1..128 literal bytes
            if (used + 1 + cnt > (size_t)packed) return false;   // literal run past the stream end
            if (o + cnt > stream_px) return false;      // literal run overruns the image
            std::memcpy(out + o, sp + used + 1, cnt);
            used += 1 + cnt;
            o += cnt;
        } else if (c > 128) {
            size_t cnt = 257 - (size_t)c;               // 2..128 repeats
            if (used + 2 > (size_t)packed) return false;        // the repeated byte is missing
            if (o + cnt > stream_px) return false;      // repeat run overruns the image
            std::memset(out + o, sp[used + 1], cnt);
            used += 2;
            o += cnt;
        } else {
            used += 1;                                  // 128: no-op
        }
    }
    if (used != (size_t)packed) return false;           // trailing bytes past the image

    // Pass 2: the expansion, backwards. Indexed: each index byte must be
    // inside the palette. Direct: the RGB bytes become RGBA with alpha 255.
    if (ncol == 0) {
        for (size_t i = px; i-- > 0;) {
            uint8_t r = out[i * 3], g = out[i * 3 + 1], b = out[i * 3 + 2];
            out[i * 4] = r;
            out[i * 4 + 1] = g;
            out[i * 4 + 2] = b;
            out[i * 4 + 3] = 255;
        }
    } else {
        for (size_t i = px; i-- > 0;) {
            uint8_t ix = out[i];
            if (ix >= ncol) return false;               // a pixel index outside the palette
            out[i * 4] = pal[ix * 3];
            out[i * 4 + 1] = pal[ix * 3 + 1];
            out[i * 4 + 2] = pal[ix * 3 + 2];
            out[i * 4 + 3] = 255;
        }
    }
    if (info) {
        info->level = level;
        info->w = w;
        info->h = h;
    }
    return true;
}