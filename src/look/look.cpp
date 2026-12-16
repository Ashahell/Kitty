// look.cpp — M3f D146: the look module. Integer only, fixed arrays, no file
// I/O, no allocation, no globals with constructors, no libm.
//
// The FNV-1a 64 constants are restated here rather than taken from
// sim_types.h, so src/look/ stays independent of the deterministic core
// (gate S-iso greps this file's includes): the look is render-only data and
// nothing in World, hash_state or any existing hash moves because of it.
#include "look.h"

// The sim's FNV-1a 64 constants (§5.1 [S78]), verbatim.
constexpr u64 LOOK_FNV_OFFSET = 0xcbf29ce484222325ull;
constexpr u64 LOOK_FNV_PRIME  = 0x100000001b3ull;

static void look_fnv(u64* h, const void* data, size_t n) {
    const u8* p = (const u8*)data;
    for (size_t i = 0; i < n; i++) {
        *h ^= (u64)p[i];
        *h *= LOOK_FNV_PRIME;
    }
}

bool look_set_check(const LookSet& s) {
    for (u32 i = 0; i < LOOK_MAX_LEVEL; i++)
        if (s.p[i].level != i + 1) return false;
    return true;
}

u32 look_for_chapter(u32 chapter) {
    if (chapter >= 1 && chapter <= LOOK_MAX_LEVEL) return chapter;
    if (chapter == LOOK_MAX_LEVEL + 1) return LOOK_MAX_LEVEL;   // Ch5 is L4 out
    return 0;
}

u32 look_for_hub(u32 highest_completed) {
    if (highest_completed == 0) return 1;                       // before Ch1
    if (highest_completed <= LOOK_MAX_LEVEL + 1) return look_for_chapter(highest_completed);
    return 0;
}

bool look_resolve(const LookProfile& p, LookTier tier, u32 win_w, u32 win_h, LookTarget* t) {
    if (!t) return false;
    t->w = 0;
    t->h = 0;
    t->scale = 0;
    t->linear = 0;
    t->msaa = 0;
    if (win_w == 0 || win_h == 0) return false;
    // The parser refuses a pixel aspect or a resolution outside its range;
    // a hand-built profile can still arrive, and 0 there would make the
    // arithmetic below undefined.
    if (p.pix_pw == 0 || p.pix_ph == 0) return false;

    u32 w = 0, h = 0;
    if (tier == LOOK_ENH) {
        if (p.res_kind == LOOK_RES_WINDOW) {
            w = win_w < p.enh_w ? win_w : p.enh_w;              // capped at the profile's cap
            h = win_h < p.enh_h ? win_h : p.enh_h;
        } else {
            w = p.enh_w;
            h = p.enh_h;
        }
    } else {
        w = p.base_w;
        h = p.base_h;
    }
    if (w == 0 || h == 0) return false;

    t->w = w;
    t->h = h;
    t->linear = (p.upscale == LOOK_UP_LINEAR) ? 1 : 0;
    u32 aa = (tier == LOOK_ENH) ? p.aa_enh : p.aa_base;
    t->msaa = (aa == LOOK_AA_MSAA4) ? 4 : 1;
    if (p.upscale == LOOK_UP_LINEAR) return true;               // the renderer fits it

    // The displayed size with the pixel aspect: 1:2 means each pixel is twice
    // as tall, so both sides divide by the smaller component.
    u32 m = p.pix_pw < p.pix_ph ? p.pix_pw : p.pix_ph;
    u32 disp_w = w * p.pix_pw / m;
    u32 disp_h = h * p.pix_ph / m;
    u32 k = win_w / disp_w;
    if (win_h / disp_h < k) k = win_h / disp_h;
    t->scale = k < 1 ? 1 : k;                                   // at least 1
    return true;
}

u64 look_hash(const LookProfile& p) {
    u64 h = LOOK_FNV_OFFSET;
    // The grammar's order (D145), field values only: the fixed name bytes
    // (NUL-padded, like every field's own storage) and the rest as u32.
    look_fnv(&h, &p.level, sizeof p.level);
    look_fnv(&h, p.name, sizeof p.name);
    look_fnv(&h, &p.base_w, sizeof p.base_w);
    look_fnv(&h, &p.base_h, sizeof p.base_h);
    look_fnv(&h, &p.res_kind, sizeof p.res_kind);
    look_fnv(&h, &p.enh_w, sizeof p.enh_w);
    look_fnv(&h, &p.enh_h, sizeof p.enh_h);
    look_fnv(&h, &p.pix_pw, sizeof p.pix_pw);
    look_fnv(&h, &p.pix_ph, sizeof p.pix_ph);
    look_fnv(&h, &p.upscale, sizeof p.upscale);
    look_fnv(&h, &p.colour, sizeof p.colour);
    look_fnv(&h, &p.palette, sizeof p.palette);
    look_fnv(&h, &p.shade, sizeof p.shade);
    look_fnv(&h, &p.tex, sizeof p.tex);
    look_fnv(&h, &p.tex_value, sizeof p.tex_value);
    look_fnv(&h, &p.transp, sizeof p.transp);
    look_fnv(&h, &p.shadow, sizeof p.shadow);
    look_fnv(&h, &p.aa_base, sizeof p.aa_base);
    look_fnv(&h, &p.aa_enh, sizeof p.aa_enh);
    look_fnv(&h, &p.light_key, sizeof p.light_key);
    look_fnv(&h, &p.light_points, sizeof p.light_points);
    look_fnv(&h, &p.fx, sizeof p.fx);
    look_fnv(&h, &p.tris, sizeof p.tris);
    return h;
}