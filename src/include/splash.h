#pragma once
// splash.h — M3r D206: the .ksplash boot-splash asset decoder (D205's format,
// packed by tools/art/splash_eras.py --pack). The record is fixed
// little-endian: magic "KSPL", version 1, the level (1..4), width and height,
// ncolours (1..256 for an indexed image, 0 for direct RGB), the palette
// (3*n RGB bytes, absent when 0), the packed length, and a PackBits (IFF ILBM
// ByteRun1) stream of the image: width*height index bytes, or
// width*height*3 RGB bytes in row order when ncolours is 0.
//
// Pure data: includes no platform, render or sim header, so tests/t-splash.cpp
// links this TU alone. No allocation, no stack buffer above 4 KiB — the caller
// owns the output buffer (the engine hands a static one: the AROS stack is
// 256 KiB).
#include <cstdint>
#include <cstddef>

struct SplashInfo { uint8_t level; uint16_t w, h; };

// Decodes a .ksplash file held in memory into RGBA8 (row order, alpha 255) in
// out, which has room for cap bytes. Returns false, writing nothing past cap,
// when the data is malformed: bad magic or version, level outside 1..4, width
// or height 0 or above 640/512, w*h*4 > cap, a palette or packed length
// running past the end, a PackBits run overrunning the image, or a stream that
// ends before the image is full. On success *info holds the level and size and
// out[0..w*h*4) holds the image.
bool splash_decode(const uint8_t* data, size_t n, SplashInfo* info, uint8_t* out, size_t cap);

// FNV-1a 64 (offset 0xcbf29ce484222325, prime 0x100000001b3) over n bytes —
// the hash data/splash/manifest.txt carries over each decoded image.
uint64_t splash_fnv1a64(const uint8_t* p, size_t n);