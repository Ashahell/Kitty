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

bool look_is_lit(const LookProfile& p) {
    return p.colour == LOOK_COL_TRUE && p.shade == LOOK_SHADE_PIXEL_LIGHT;
}

// D165: the profile's point count, and 0 for a profile that does not light per
// pixel at all (art bible §2.3's cut, and L1-L3 which never had lights).
u32 look_point_lights(const LookProfile& p) {
    if (!look_is_lit(p)) return 0;
    return p.light_points;
}

// D170: the profile's transparency is an alpha blend (TRANSP ALPHA, art bible
// §2.1 L4) rather than the ordered dither of L1-L3. The engine copies it into
// RenderLook::alpha, and the renderer builds PIPE_ALPHA and routes every
// PIPE_DITHER draw through it only when it is set (D171/D173).
bool look_alpha_blend(const LookProfile& p) {
    return p.transp == LOOK_TR_ALPHA;
}

// D175: soft fog, art bible §2.1's L4 effect and §2.3's first cut. It is a lit
// feature (the mix happens in FS_lit, after the point-light loop), so a profile
// that does not light per pixel never has it; of the shipped profiles only L4
// does, and only while its FX line carries FOG.
bool look_fog(const LookProfile& p) {
    return look_is_lit(p) && (p.fx & LOOK_FX_FOG) != 0;
}

// D184: the player's graphics settings lower the profile, never raise it
// (owner decision 2026-12-18). The three steps are art bible v2a §2.3's cut
// ladder applied to a loaded profile, in the order §2.3 lists them, and each
// one only ever clears or shrinks a value:
//
//   fog 0    "bloom and fog" is §2.3's first cut and the two travel together,
//            so both FX bits go; POOLS is not in that cut and stays.
//   points   "point lights down to 1": the profile's count and the setting's,
//            whichever is smaller, so a profile with fewer lights than the
//            setting asks for keeps them.
//   reduced  "internal resolution down to 480x384": the baseline side only,
//            and only for a WINDOW profile, because RES ENH WINDOW is a cap
//            rather than a size (§2.1: the tier changes resolution only).
//
// Every step is a min or a mask, so a default Settings (fog 1, points 4,
// full) leaves any profile byte-identical, and an unprofiled run — which has
// no LookProfile to lower — never calls this.
void look_apply_settings(LookProfile* p, const Settings& s) {
    if (!p) return;
    if (s.fog == 0) {
        u32 fx = (u32)(p->fx & ~(u32)(LOOK_FX_FOG | LOOK_FX_BLOOM_ENH));
        p->fx = fx;
    }
    if ((u32)s.points < p->light_points) p->light_points = s.points;
    if (s.res == SET_RES_REDUCED && p->res_kind == LOOK_RES_WINDOW) {
        p->base_w = p->base_w * 3u / 4u;          // 640 -> 480 (§2.3 step 3)
        p->base_h = p->base_h * 3u / 4u;          // 512 -> 384
    }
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

// ---------------------------------------------------------------------------
// D150: the compiled record. The field order below is look_hash's order, the
// name as its 16 NUL-padded bytes, and the FNV-1a 64 of everything before the
// trailing sum. Bytes are put and taken one at a time with shifts, so the
// record is fixed little-endian whatever the host's alignment or endianness,
// and no struct is ever memcpy'd into or out of it.
// ---------------------------------------------------------------------------

// A zeroed profile, without <cstring> and without assuming sizeof round-trips.
static void look_zero(LookProfile* p) {
    if (!p) return;
    u8* b = (u8*)p;
    for (u32 i = 0; i < (u32)sizeof(LookProfile); i++) b[i] = 0;
}

static void look_put_u32(u8* out, u32 v) {
    out[0] = (u8)(v & 0xffu);
    out[1] = (u8)((v >> 8) & 0xffu);
    out[2] = (u8)((v >> 16) & 0xffu);
    out[3] = (u8)((v >> 24) & 0xffu);
}

static void look_put_u64(u8* out, u64 v) {
    for (u32 i = 0; i < 8; i++) out[i] = (u8)((v >> (8u * i)) & 0xffu);
}

static u32 look_get_u32(const u8* in) {
    return (u32)in[0] | ((u32)in[1] << 8) | ((u32)in[2] << 16) | ((u32)in[3] << 24);
}

static u64 look_get_u64(const u8* in) {
    u64 v = 0;
    for (u32 i = 0; i < 8; i++) v |= (u64)in[i] << (8u * i);
    return v;
}

// The name's storage: 1..15 [A-Za-z0-9_] characters, then NULs to the end. The
// same rule the parser's LOOK line enforces, so a record with a space in the
// name, or a 16th character, or a byte past the NUL, never decodes.
static bool look_name_ok(const char* name) {
    u32 n = 0;
    while (n <= LOOK_MAX_NAME && name[n]) {
        char c = name[n];
        bool okc = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                   (c >= '0' && c <= '9') || c == '_';
        if (!okc) return false;
        n++;
    }
    if (n == 0 || n > LOOK_MAX_NAME) return false;         // 1..15 characters
    for (u32 i = n; i <= LOOK_MAX_NAME; i++) if (name[i]) return false;   // NUL-padded
    return true;
}

bool look_check(const LookProfile& p) {
    if (p.level < 1u || p.level > LOOK_MAX_LEVEL) return false;
    if (!look_name_ok(p.name)) return false;
    if (p.res_kind != LOOK_RES_FIXED && p.res_kind != LOOK_RES_WINDOW) return false;
    if (p.base_w < 1u || p.base_w > LOOK_MAX_RES_W) return false;
    if (p.base_h < 1u || p.base_h > LOOK_MAX_RES_H) return false;
    if (p.enh_w < 1u || p.enh_w > LOOK_MAX_RES_W) return false;
    if (p.enh_h < 1u || p.enh_h > LOOK_MAX_RES_H) return false;
    if (p.pix_pw < 1u || p.pix_pw > 4u) return false;
    if (p.pix_ph < 1u || p.pix_ph > 4u) return false;
    if (p.upscale != LOOK_UP_NEAREST && p.upscale != LOOK_UP_LINEAR) return false;
    if (p.colour != LOOK_COL_PALETTE && p.colour != LOOK_COL_TRUE) return false;
    if (p.colour == LOOK_COL_PALETTE &&
        (p.palette < LOOK_MIN_PALETTE || p.palette > LOOK_MAX_PALETTE)) return false;
    if (p.shade > LOOK_SHADE_PIXEL_LIGHT) return false;
    if (p.tex > LOOK_TEX_LINEAR) return false;
    if (p.tex == LOOK_TEX_NONE) {
        if (p.tex_value != 0u) return false;
    } else if (p.tex == LOOK_TEX_NEAREST) {
        if (p.tex_value < 1u || p.tex_value > LOOK_MAX_TEX_COUNT) return false;
    } else {
        if (p.tex_value < LOOK_MIN_TEX_SIZE || p.tex_value > LOOK_MAX_TEX_SIZE ||
            (p.tex_value & (p.tex_value - 1u)) != 0) return false;
    }
    if (p.transp != LOOK_TR_DITHER && p.transp != LOOK_TR_ALPHA) return false;
    if (p.shadow > LOOK_SH_BLOB_AO) return false;
    if (p.aa_base != LOOK_AA_NONE && p.aa_base != LOOK_AA_MSAA4) return false;
    if (p.aa_enh != LOOK_AA_NONE && p.aa_enh != LOOK_AA_MSAA4) return false;
    if (p.light_key > 1u) return false;
    if (p.light_points > LOOK_MAX_POINT_LIGHTS) return false;
    if (p.fx & ~(u32)LOOK_FX_ALL) return false;           // no unknown FX bit
    if (p.tris < 1u || p.tris > LOOK_MAX_TRIS) return false;

    // The art bible §2 cross-field rules, the same set look_parse enforces
    // (D145): each one is a refusal, so the parser and the binary gate agree.
    if (p.aa_base != LOOK_AA_NONE) return false;
    if (p.colour != LOOK_COL_TRUE) {
        if (p.shade == LOOK_SHADE_PIXEL_LIGHT) return false;
        if (p.transp == LOOK_TR_ALPHA) return false;
        if (p.tex == LOOK_TEX_LINEAR) return false;
        if (p.fx & (LOOK_FX_POOLS | LOOK_FX_FOG | LOOK_FX_BLOOM_ENH)) return false;
    } else {
        if (p.shade == LOOK_SHADE_GOURAUD_DITHER) return false;
        if (p.transp == LOOK_TR_DITHER) return false;
        if (p.fx & LOOK_FX_CYCLE) return false;
    }
    if ((p.light_key != 0u || p.light_points != 0u) && p.shade != LOOK_SHADE_PIXEL_LIGHT) return false;
    if (p.res_kind == LOOK_RES_WINDOW && p.upscale != LOOK_UP_LINEAR) return false;
    return true;
}

u32 look_encode(const LookProfile& p, u8* out, u32 cap) {
    if (!out || cap < LOOK_BIN_SIZE) return 0;
    if (!look_check(p)) return 0;
    for (u32 i = 0; i < LOOK_BIN_SIZE; i++) out[i] = 0;   // never leave stale bytes
    look_put_u32(out + LOOK_BIN_OFF_MAGIC, LOOK_BIN_MAGIC);
    look_put_u32(out + LOOK_BIN_OFF_VERSION, LOOK_BIN_VERSION);
    u32 o = LOOK_BIN_OFF_FIELDS;
    look_put_u32(out + o, p.level);         o += 4;
    look_put_u32(out + o, p.base_w);        o += 4;
    look_put_u32(out + o, p.base_h);        o += 4;
    look_put_u32(out + o, p.res_kind);      o += 4;
    look_put_u32(out + o, p.enh_w);         o += 4;
    look_put_u32(out + o, p.enh_h);         o += 4;
    look_put_u32(out + o, p.pix_pw);        o += 4;
    look_put_u32(out + o, p.pix_ph);        o += 4;
    look_put_u32(out + o, p.upscale);       o += 4;
    look_put_u32(out + o, p.colour);        o += 4;
    look_put_u32(out + o, p.palette);       o += 4;
    look_put_u32(out + o, p.shade);         o += 4;
    look_put_u32(out + o, p.tex);           o += 4;
    look_put_u32(out + o, p.tex_value);     o += 4;
    look_put_u32(out + o, p.transp);        o += 4;
    look_put_u32(out + o, p.shadow);        o += 4;
    look_put_u32(out + o, p.aa_base);       o += 4;
    look_put_u32(out + o, p.aa_enh);        o += 4;
    look_put_u32(out + o, p.light_key);     o += 4;
    look_put_u32(out + o, p.light_points);  o += 4;
    look_put_u32(out + o, p.fx);            o += 4;
    look_put_u32(out + o, p.tris);          o += 4;
    for (u32 i = 0; i <= LOOK_MAX_NAME; i++) out[LOOK_BIN_OFF_NAME + i] = (u8)p.name[i];
    u64 sum = LOOK_FNV_OFFSET;
    look_fnv(&sum, out, LOOK_BIN_OFF_SUM);
    look_put_u64(out + LOOK_BIN_OFF_SUM, sum);
    return LOOK_BIN_SIZE;
}

bool look_decode(const u8* in, u32 n, LookProfile* out) {
    if (!out) return false;
    look_zero(out);
    if (!in || n != LOOK_BIN_SIZE) return false;
    if (look_get_u32(in + LOOK_BIN_OFF_MAGIC) != LOOK_BIN_MAGIC) return false;
    if (look_get_u32(in + LOOK_BIN_OFF_VERSION) != LOOK_BIN_VERSION) return false;
    u64 sum = LOOK_FNV_OFFSET;
    look_fnv(&sum, in, LOOK_BIN_OFF_SUM);
    if (sum != look_get_u64(in + LOOK_BIN_OFF_SUM)) return false;

    LookProfile p;
    look_zero(&p);
    u32 o = LOOK_BIN_OFF_FIELDS;
    p.level        = look_get_u32(in + o); o += 4;
    p.base_w       = look_get_u32(in + o); o += 4;
    p.base_h       = look_get_u32(in + o); o += 4;
    p.res_kind     = look_get_u32(in + o); o += 4;
    p.enh_w        = look_get_u32(in + o); o += 4;
    p.enh_h        = look_get_u32(in + o); o += 4;
    p.pix_pw       = look_get_u32(in + o); o += 4;
    p.pix_ph       = look_get_u32(in + o); o += 4;
    p.upscale      = look_get_u32(in + o); o += 4;
    p.colour       = look_get_u32(in + o); o += 4;
    p.palette      = look_get_u32(in + o); o += 4;
    p.shade        = look_get_u32(in + o); o += 4;
    p.tex          = look_get_u32(in + o); o += 4;
    p.tex_value    = look_get_u32(in + o); o += 4;
    p.transp       = look_get_u32(in + o); o += 4;
    p.shadow       = look_get_u32(in + o); o += 4;
    p.aa_base      = look_get_u32(in + o); o += 4;
    p.aa_enh       = look_get_u32(in + o); o += 4;
    p.light_key    = look_get_u32(in + o); o += 4;
    p.light_points = look_get_u32(in + o); o += 4;
    p.fx           = look_get_u32(in + o); o += 4;
    p.tris         = look_get_u32(in + o); o += 4;
    for (u32 i = 0; i <= LOOK_MAX_NAME; i++) p.name[i] = (char)in[LOOK_BIN_OFF_NAME + i];
    if (!look_check(p)) return false;                      // the name lives here too
    *out = p;
    return true;
}

// ---------------------------------------------------------------------------
// M3h D156: the compiled palette, in the compiled profile's shape: a fixed
// little-endian record written and read one byte at a time, sealed with the
// FNV-1a 64 of everything before the trailing sum. The name is checked the
// same way the profile's is (look_name_ok), and every entry past the count
// must be zero, so a record with a live entry the parser would not have
// written never decodes.
// ---------------------------------------------------------------------------

// A zeroed palette, without <cstring> and without assuming sizeof round-trips.
static void pal_zero(LookPalette* p) {
    if (!p) return;
    u8* b = (u8*)p;
    for (u32 i = 0; i < (u32)sizeof(LookPalette); i++) b[i] = 0;
}

bool pal_check(const LookPalette& p) {
    if (!look_name_ok(p.name)) return false;
    if (p.n < 1u || p.n > PAL_MAX_ENTRIES) return false;
    for (u32 i = p.n; i < PAL_MAX_ENTRIES; i++) {
        if (p.rgb[i][0] || p.rgb[i][1] || p.rgb[i][2]) return false;
    }
    return true;
}

u32 pal_encode(const LookPalette& p, u8* out, u32 cap) {
    if (!out || cap < PAL_BIN_SIZE) return 0;
    if (!pal_check(p)) return 0;
    for (u32 i = 0; i < PAL_BIN_SIZE; i++) out[i] = 0;   // never leave stale bytes
    look_put_u32(out + PAL_BIN_OFF_MAGIC, PAL_BIN_MAGIC);
    look_put_u32(out + PAL_BIN_OFF_VERSION, PAL_BIN_VERSION);
    look_put_u32(out + PAL_BIN_OFF_COUNT, p.n);
    for (u32 i = 0; i <= LOOK_MAX_NAME; i++) out[PAL_BIN_OFF_NAME + i] = (u8)p.name[i];
    for (u32 i = 0; i < PAL_MAX_ENTRIES; i++) {
        for (u32 c = 0; c < 3u; c++) out[PAL_BIN_OFF_RGB + i * 3u + c] = p.rgb[i][c];
    }
    u64 sum = LOOK_FNV_OFFSET;
    look_fnv(&sum, out, PAL_BIN_OFF_SUM);
    look_put_u64(out + PAL_BIN_OFF_SUM, sum);
    return PAL_BIN_SIZE;
}

bool pal_decode(const u8* in, u32 n, LookPalette* out) {
    if (!out) return false;
    pal_zero(out);
    if (!in || n != PAL_BIN_SIZE) return false;
    if (look_get_u32(in + PAL_BIN_OFF_MAGIC) != PAL_BIN_MAGIC) return false;
    if (look_get_u32(in + PAL_BIN_OFF_VERSION) != PAL_BIN_VERSION) return false;
    u64 sum = LOOK_FNV_OFFSET;
    look_fnv(&sum, in, PAL_BIN_OFF_SUM);
    if (sum != look_get_u64(in + PAL_BIN_OFF_SUM)) return false;

    LookPalette p;
    pal_zero(&p);
    p.n = look_get_u32(in + PAL_BIN_OFF_COUNT);
    for (u32 i = 0; i <= LOOK_MAX_NAME; i++) p.name[i] = (char)in[PAL_BIN_OFF_NAME + i];
    for (u32 i = 0; i < PAL_MAX_ENTRIES; i++) {
        for (u32 c = 0; c < 3u; c++) p.rgb[i][c] = in[PAL_BIN_OFF_RGB + i * 3u + c];
    }
    if (!pal_check(p)) return false;                      // the name lives here too
    *out = p;
    return true;
}

// ---------------------------------------------------------------------------
// D154: the blit rectangle, one pure function shared by the renderer and the
// test. The displayed size is look_resolve's (w*pw/m by h*ph/m with
// m = min(pw, ph), so 1:2 pixels display twice as tall); the nearest path
// takes the largest integer factor, the linear path the largest fitted
// rectangle of the same aspect.
// ---------------------------------------------------------------------------
bool look_blit_rect(const RenderLook& lk, u32 win_w, u32 win_h, LookRect* out) {
    if (!out) return false;
    out->x = out->y = out->w = out->h = 0;
    if (lk.w == 0 || lk.h == 0 || lk.pw == 0 || lk.ph == 0) return false;
    if (win_w == 0 || win_h == 0) return false;
    u32 m = lk.pw < lk.ph ? lk.pw : lk.ph;
    u32 dw = lk.w * lk.pw / m;
    u32 dh = lk.h * lk.ph / m;
    u32 fit_w = win_h * dw / dh;
    u32 fit_h = win_w * dh / dw;
    if (win_w < fit_w) fit_w = win_w;
    if (win_h < fit_h) fit_h = win_h;
    u32 rw = 0, rh = 0;
    if (lk.linear) {
        rw = fit_w;
        rh = fit_h;
    } else {
        u32 k = win_w / dw;
        if (win_h / dh < k) k = win_h / dh;
        if (k < 1u) k = 1u;                                // at least 1, as before
        rw = dw * k;
        rh = dh * k;
        // D279: a 512-line picture (looks 2 and 3) fills the window when whole
        // steps would leave it under 7/8 of the size that fits.
        if (dh >= 512u && rh < fit_h && rh * 8u < fit_h * 7u) {
            rw = fit_w;
            rh = fit_h;
        }
    }
    out->w = rw;
    out->h = rh;
    // Centred, and clamped at the window's top left exactly as the renderer
    // did before this round: nearest keeps the factor at 1, so the rectangle
    // can be wider than the window, and the offset is 0 rather than negative.
    out->x = win_w > rw ? (win_w - rw) / 2u : 0u;
    out->y = win_h > rh ? (win_h - rh) / 2u : 0u;
    return true;
}