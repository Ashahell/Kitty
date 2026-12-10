#pragma once
// save.h — M3a D109: the two-slot progress save (engine design §4.12).
// The on-disk file is ASCII with LF line ends, exactly six lines:
//   KSAVE 1 / gen / flags / stripes / authors / sum
// sum is FNV-1a 64 over every byte before the sum line.
#include "platform.h"

struct Progress {
    u64 flags;
    u32 stripes;
    u32 authors;
};

struct SvError {
    char file[64];   // slot file name, e.g. "progress.a"
    u32  line;       // failing line number, 0 for an I/O refusal
};

constexpr u32 SV_MAX_BYTES = 128;
constexpr int SV_NONE = -1;
constexpr int SV_A = 0;
constexpr int SV_B = 1;

// Pure codec. encode returns the byte count written, or 0 when cap is too
// small. decode returns 0 on success, otherwise the failing line number
// (7 = bytes after the sixth line).
u32  sv_encode(const Progress&, u32 gen, char* buf, u32 cap);
u32  sv_decode(const char* buf, u32 n, Progress*, u32* gen);

// Newest valid slot; equal generations pick a; none valid is a refusal.
int  sv_pick(bool a_ok, u32 a_gen, bool b_ok, u32 b_gen);

// Both use only pl_read_file/pl_write_file under <root>/Saves/Kitty/v1/.
bool sv_save(Plat&, const char* root, const Progress&);
bool sv_load(Plat&, const char* root, Progress*, SvError*);
