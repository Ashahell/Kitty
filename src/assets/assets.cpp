// assets.cpp — M3s D210: the .kskin loader (assets.h). The record is walked
// twice: once to validate it without writing anywhere (so a failed load leaves
// the current skin and the pending slot exactly as they were, even when the
// failed record would have landed in the slot a queued skin waits in), and,
// only when the whole record validates, once more into the pending slot. The
// walk: the fixed header, then each mesh's 8-byte header, its 36-byte-per-
// vertex rows and its little-endian u16 indices, then the trailing 8-byte
// FNV-1a hash. Every read is bounds-checked against the buffer before it
// happens, so a truncated file stops at AS_TRUNC (or, once the meshes fit and
// only the hash is short or wrong, at AS_HASH — the two the t-assets
// truncation sweep sees); a float outside -4.0..4.0 (or NaN, which fails both
// comparisons) is AS_FLOAT; an index at or past nv is AS_INDEX. A queued skin
// waits for as_room_load (B16: skins swap only at room boundaries, atomically
// at the next room load).
//
// No allocation, no stack buffer above a few bytes, no platform, render or sim
// header: the host test links this TU alone. Includes nothing beyond assets.h
// and <cstring>.
#include "assets.h"
#include <cstring>

// D211: the built-in placeholder "Process 1", defined in placeholder.cpp.
const AsMesh* as_placeholder_mesh(u16 mesh_id);
const char* as_placeholder_name();

namespace {

// The format's totals (D210): at most 16 meshes, 4096 vertices and 12288
// indices per skin. Each slot carries its own arrays, so a loaded pending
// skin and the current one never share storage.
constexpr u32 k_max_meshes = 16;
constexpr u32 k_max_verts = 4096;
constexpr u32 k_max_idx = 12288;

// One skin's storage: the name, the mesh table (whose v/idx point into this
// slot's own arrays) and the two arrays.
struct AsSlot {
    char name[16];
    u16 nmesh;
    AsMesh meshes[k_max_meshes];
    AsVert v[k_max_verts];
    u16 idx[k_max_idx];
};

// The little-endian readers. The floats go through a u32 bit pattern and a
// memcpy, so the record reads the same on any host byte order.
u16 rd_u16(const u8* p) {
    return (u16)((u32)p[0] | ((u32)p[1] << 8));
}

u64 rd_u64(const u8* p) {
    u64 v = 0;
    for (int i = 7; i >= 0; i--) v = (v << 8) | (u64)p[i];
    return v;
}

float rd_f32(const u8* p) {
    u32 b = (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
    float f;
    std::memcpy(&f, &b, 4);
    return f;
}

// A coordinate the format accepts: finite and |x| <= 4.0. NaN fails both
// comparisons, and both infinities fail the upper bound, so one test covers
// every refused float.
bool coord_ok(float f) {
    return f >= -4.0f && f <= 4.0f;
}

// The whole record, in order: header, name, every mesh, the trailing hash.
// `t` is the slot to write into; 0 validates without writing. The mesh ids
// are tracked in a local array so the duplicate check works in both passes.
AsErr as_walk(const u8* data, size_t n, AsSlot* t) {
    // The fixed header: magic(4) version(1) reserved(1) mesh count(2) name(16).
    if (n < 24) return AS_TRUNC;
    if (data[0] != 'K' || data[1] != 'S' || data[2] != 'K' || data[3] != 'N')
        return AS_MAGIC;
    if (data[4] != 1) return AS_VERSION;
    if (data[5] != 0) return AS_RANGE;
    u16 m = rd_u16(data + 6);
    if (m < 1 || m > k_max_meshes) return AS_COUNT;
    // The name is ASCII, NUL-padded, with at least one NUL.
    bool has_nul = false;
    for (int i = 0; i < 16; i++) {
        if (data[8 + i] == 0) { has_nul = true; break; }
    }
    if (!has_nul) return AS_RANGE;

    u32 off = 24;
    u32 tot_v = 0, tot_i = 0;
    bool seen1 = false, seen2 = false;
    u16 ids[k_max_meshes];
    for (u32 mi = 0; mi < m; mi++) {
        if (off + 8 > n) return AS_TRUNC;
        u16 id = rd_u16(data + off);
        u16 nv = rd_u16(data + off + 2);
        u16 ni = rd_u16(data + off + 4);
        u16 res = rd_u16(data + off + 6);
        off += 8;
        if (id == 0) return AS_RANGE;
        for (u32 k = 0; k < mi; k++) {
            if (ids[k] == id) return AS_DUP;
        }
        ids[mi] = id;
        if (res != 0) return AS_RANGE;
        if (nv < 1 || nv > 1024) return AS_COUNT;
        if (ni < 3 || ni > 3072 || (ni % 3) != 0) return AS_COUNT;
        if (tot_v + nv > k_max_verts) return AS_COUNT;
        if (tot_i + ni > k_max_idx) return AS_COUNT;
        if (id == 1) seen1 = true;
        if (id == 2) seen2 = true;

        // The vertices: 36 bytes each, p[3] q[3] pal_off shade reserved uv[2].
        if ((size_t)off + (size_t)nv * 36u > n) return AS_TRUNC;
        u32 voff = tot_v;
        for (u32 k = 0; k < nv; k++) {
            const u8* vp = data + off + (size_t)k * 36u;
            float p0 = rd_f32(vp), p1 = rd_f32(vp + 4), p2 = rd_f32(vp + 8);
            float q0 = rd_f32(vp + 12), q1 = rd_f32(vp + 16), q2 = rd_f32(vp + 20);
            if (!coord_ok(p0) || !coord_ok(p1) || !coord_ok(p2) ||
                !coord_ok(q0) || !coord_ok(q1) || !coord_ok(q2))
                return AS_FLOAT;
            u8 pal_off = vp[24];
            u8 shade = vp[25];
            if (pal_off > 3) return AS_RANGE;
            if (vp[26] != 0 || vp[27] != 0) return AS_RANGE;
            float u0 = rd_f32(vp + 28), u1 = rd_f32(vp + 32);
            if (!coord_ok(u0) || !coord_ok(u1)) return AS_FLOAT;
            if (t) {
                AsVert& w = t->v[voff + k];
                w.p[0] = p0; w.p[1] = p1; w.p[2] = p2;
                w.q[0] = q0; w.q[1] = q1; w.q[2] = q2;
                w.pal_off = pal_off;
                w.shade = shade;
                w.uv[0] = u0; w.uv[1] = u1;
            }
        }
        off += (u32)nv * 36u;

        // The indices: little-endian u16, each inside the mesh's vertices.
        if ((size_t)off + (size_t)ni * 2u > n) return AS_TRUNC;
        u32 ioff = tot_i;
        for (u32 k = 0; k < ni; k++) {
            u16 ix = rd_u16(data + off + (size_t)k * 2u);
            if (ix >= nv) return AS_INDEX;
            if (t) t->idx[ioff + k] = ix;
        }
        off += (u32)ni * 2u;

        if (t) {
            t->meshes[mi].id = id;
            t->meshes[mi].nv = nv;
            t->meshes[mi].ni = ni;
            t->meshes[mi].v = &t->v[voff];
            t->meshes[mi].idx = &t->idx[ioff];
        }
        tot_v += nv;
        tot_i += ni;
    }

    // The file ends exactly after the hash: the 8 bytes before the end are
    // the FNV-1a over everything before them. More bytes than that are
    // trailing; fewer cannot happen once the meshes parsed (off <= n), but a
    // short hash is refused as truncation, and any mismatch is AS_HASH — the
    // truncation sweep's two refusals.
    if (n - off > 8) return AS_TRAIL;
    if (n - off < 8) return AS_TRUNC;
    if (as_fnv1a64(data, off) != rd_u64(data + off)) return AS_HASH;

    // A skin must hold mesh ids 1 and 2.
    if (!seen1 || !seen2) return AS_MISSING;
    return AS_OK;
}

}  // namespace

// The process's one Assets instance (assets.h forward-declares it at global
// scope): the two slots, current and pending, and the queue state.
struct Assets {
    AsSlot s0, s1;      // the two slots: current and pending
    AsSlot* cur;        // 0 until the first as_room_load with a queued skin
    AsSlot* pend;       // the slot as_load wrote last, 0 when none
    bool queued;        // pend waits for the next as_room_load
};

// Zero-initialised, no non-trivial init (kitty-lint L5).
static Assets g_assets = {};

Assets& as_instance() { return g_assets; }

const char* as_err_name(AsErr e) {
    switch (e) {
        case AS_OK:      return "ok";
        case AS_TRUNC:   return "trunc";
        case AS_MAGIC:   return "magic";
        case AS_VERSION: return "version";
        case AS_COUNT:   return "count";
        case AS_RANGE:   return "range";
        case AS_INDEX:   return "index";
        case AS_FLOAT:   return "float";
        case AS_DUP:     return "dup";
        case AS_HASH:    return "hash";
        case AS_TRAIL:   return "trail";
        case AS_MISSING: return "missing";
    }
    return "?";
}

u64 as_fnv1a64(const u8* p, size_t n) {
    u64 h = 0xcbf29ce484222325ull;
    for (size_t i = 0; i < n; i++) {
        h ^= (u64)p[i];
        h *= 0x100000001b3ull;
    }
    return h;
}

AsErr as_load(Assets& a, const u8* data, size_t n) {
    // Validate first: nothing is written, and no state changes, until the
    // whole record checks out — a failed load leaves the current skin and the
    // pending slot untouched (D210/D215).
    AsErr e = as_walk(data, n, 0);
    if (e != AS_OK) return e;
    // The slot a successful load fills: never the current one.
    AsSlot* t = (a.cur == &a.s0) ? &a.s1 : &a.s0;
    as_walk(data, n, t);
    // Commit: the name and the mesh count, then the pending slot.
    std::memcpy(t->name, data + 8, 16);
    t->nmesh = (u16)rd_u16(data + 6);
    a.pend = t;
    return AS_OK;
}

void as_skin_swap(Assets& a) {
    // Queue the loaded pending skin for the next room load; as_get keeps
    // returning the current one until then.
    if (a.pend) a.queued = true;
}

void as_room_load(Assets& a) {
    // A queued skin becomes current in one pointer write; without one,
    // nothing changes.
    if (a.queued && a.pend) {
        a.cur = a.pend;
        a.pend = 0;
        a.queued = false;
    }
}

const AsMesh* as_get(Assets& a, u16 mesh_id) {
    // Before any skin is current, the built-in placeholder is current.
    if (!a.cur) return as_placeholder_mesh(mesh_id);
    for (u32 i = 0; i < a.cur->nmesh; i++) {
        if (a.cur->meshes[i].id == mesh_id) return &a.cur->meshes[i];
    }
    return 0;
}

const char* as_skin_name(Assets& a) {
    return a.cur ? a.cur->name : as_placeholder_name();
}

u32 as_mesh_count(Assets& a) {
    // The placeholder holds exactly two meshes (D211).
    return a.cur ? a.cur->nmesh : 2u;
}

bool as_skinned(const Assets& a) { return a.cur != 0; }
