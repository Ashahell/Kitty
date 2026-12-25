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

// D330: the lives lost in the chapter that is open, in stripes' top byte: a save from before
// them has all nine.
constexpr u32 LIVES = 9;
inline u32 lives_left(const Progress& p) {
    u32 lost = p.stripes >> 24;
    return lost < LIVES ? LIVES - lost : 0;
}
inline void lives_set(Progress& p, u32 left) {
    p.stripes = (p.stripes & 0xFFFFFFu) | (LIVES - (left < LIVES ? left : LIVES)) << 24;
}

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

// D112: join root and rel with one '/' unless root ends in ':' or '/'.
// Refuses (false) when the result does not fit in cap (including the NUL).
bool sv_path(char* out, u32 cap, const char* root, const char* rel);

// Both use only the platform file calls. D113: sv_save creates Saves, then
// Saves/Kitty, then Saves/Kitty/v1 with pl_make_dir and refuses if one fails;
// it never creates root. sv_load creates nothing. M4h D262: three games. Game 0 is the
// one above; games 1 and 2 have a drawer of their own, Saves/Kitty2 and Saves/Kitty3.
constexpr u32 SV_GAMES = 3;
bool sv_save(Plat&, const char* root, const Progress&, u32 game = 0);
bool sv_load(Plat&, const char* root, Progress*, SvError*, u32 game = 0);

// The game played last: the one digit 1..3 in Saves/current. Anything else is game 0.
u32  sv_current(Plat&, const char* root);
bool sv_set_current(Plat&, const char* root, u32 game);
