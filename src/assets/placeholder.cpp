// placeholder.cpp — M3s D211: the built-in "Process 1" placeholder skin, the
// M0 scene's old cat() geometry moved out of m0_scene.cpp (engine design rev
// 5 §4.8: the game boots with a placeholder skin). Mesh id 1 is cat()'s
// variant 0, mesh id 2 variant 1; each is the same nine boxes in local space
// (cx = cy = 0) — body, head, ear, ear, tail, four legs — 9 x 24 = 216
// vertices and 9 x 36 = 324 indices (108 triangles; six kitties = 648, the
// kitty_tris= value, unchanged). The arithmetic is today's cat() with
// cx = 0.0f and cy = 0.0f: the body_a .. tail_b arrays and their +=/-= steps
// kept exactly, the same kFace corner order and kShade values, pal_off 0
// where cat() passes pal and 1 where it passes pal + 1, uv 0.
//
// Pure data: includes assets.h and <cstring> only. The arrays are static and
// zero-initialised; the build below is plain writes on first use, so nothing
// here has non-trivial init (kitty-lint L5) and no stack buffer is involved.
#include "assets.h"
#include <cstring>

namespace {

// The M0 scene's box corner order and face shades (m0_scene.cpp's kFace /
// kShade, copied verbatim — the placeholder is that geometry, moved).
const u8 kFace[6][4] = {
    { 0, 1, 3, 2 },
    { 2, 3, 1, 0 },
    { 0, 4, 6, 2 },
    { 1, 3, 7, 5 },
    { 0, 1, 5, 4 },
    { 3, 2, 6, 7 }
};
const u8 kShade[6] = { 235, 110, 165, 195, 215, 150 };

// The two meshes' vertices and the one index set (both variants order their
// 216 vertices the same way, so the 324 indices are shared).
static AsVert g_v[2][216];
static u16 g_ix[324];

void corner(const float* a, u32 i, float* out) {
    out[0] = (i & 1u) ? a[3] : a[0];
    out[1] = (i & 2u) ? a[4] : a[1];
    out[2] = (i & 4u) ? a[5] : a[2];
}

// One box, in m0_scene.cpp's box() order: six faces of four vertices, p from
// a's corner, q from b's corner, the face's shade, pal_off as given.
void put_box(AsVert* out, u32& vo, const float* a, const float* b, u8 pal_off) {
    for (u32 f = 0; f < 6; f++) {
        for (u32 k = 0; k < 4; k++) {
            float pa[3], pb[3];
            corner(a, kFace[f][k], pa);
            corner(b, kFace[f][k], pb);
            AsVert& w = out[vo++];
            w.p[0] = pa[0]; w.p[1] = pa[1]; w.p[2] = pa[2];
            w.q[0] = pb[0]; w.q[1] = pb[1]; w.q[2] = pb[2];
            w.pal_off = pal_off;
            w.shade = kShade[f];
            w.uv[0] = 0.0f; w.uv[1] = 0.0f;
        }
    }
}

// The index set: per box, per face, the same two triangles box() emits, base
// at the face's first vertex (box b starts at vertex b*24, face f of a box at
// four more vertices each: box b, face f starts at b*24 + f*4).
void put_indices() {
    u32 o = 0;
    for (u32 b = 0; b < 9; b++) {
        for (u32 f = 0; f < 6; f++) {
            u16 base = (u16)(b * 24u + f * 4u);
            g_ix[o++] = base;
            g_ix[o++] = (u16)(base + 1u);
            g_ix[o++] = (u16)(base + 2u);
            g_ix[o++] = base;
            g_ix[o++] = (u16)(base + 2u);
            g_ix[o++] = (u16)(base + 3u);
        }
    }
}

// cat()'s body, verbatim, with cx = cy = 0: the same arrays, the same steps.
void build_variant(AsVert* out, bool variant) {
    const float cx = 0.0f, cy = 0.0f;
    float body_a[6] = { cx - 0.35f, cy - 0.25f, 0.30f, cx + 0.35f, cy + 0.25f, 0.90f };
    float head_a[6] = { cx - 0.25f, cy - 0.20f, 0.90f, cx + 0.25f, cy + 0.20f, 1.30f };
    float ear_a[6] = { cx - 0.20f, cy - 0.12f, 1.30f, cx - 0.06f, cy + 0.02f, 1.52f };
    float ear_b[6] = { cx + 0.06f, cy - 0.12f, 1.30f, cx + 0.20f, cy + 0.02f, 1.52f };
    float tail_a[6] = { cx + 0.30f, cy + 0.10f, 0.55f, cx + 0.62f, cy + 0.30f, 0.80f };
    float leg0[6] = { cx - 0.30f, cy - 0.20f, 0.00f, cx - 0.10f, cy - 0.02f, 0.32f };
    float leg1[6] = { cx + 0.10f, cy - 0.20f, 0.00f, cx + 0.30f, cy - 0.02f, 0.32f };
    float leg2[6] = { cx - 0.30f, cy + 0.02f, 0.00f, cx - 0.10f, cy + 0.20f, 0.32f };
    float leg3[6] = { cx + 0.10f, cy + 0.02f, 0.00f, cx + 0.30f, cy + 0.20f, 0.32f };

    float body_b[6], head_b[6], ear_ab[6], ear_bb[6], tail_b[6];
    std::memcpy(body_b, body_a, sizeof body_b);
    std::memcpy(head_b, head_a, sizeof head_a);
    std::memcpy(ear_ab, ear_a, sizeof ear_ab);
    std::memcpy(ear_bb, ear_b, sizeof ear_bb);
    std::memcpy(tail_b, tail_a, sizeof tail_b);
    body_b[5] += 0.10f;
    head_b[2] += 0.10f;
    head_b[5] += 0.14f;
    head_b[0] -= 0.05f;
    head_b[3] -= 0.05f;
    ear_ab[2] += 0.24f;
    ear_ab[5] += 0.22f;
    ear_bb[2] += 0.24f;
    ear_bb[5] += 0.22f;
    tail_b[2] += 0.26f;
    tail_b[4] += 0.24f;
    tail_b[5] += 0.30f;

    if (variant) {
        leg0[4] += 0.10f;
        leg1[4] -= 0.10f;
        leg2[4] += 0.08f;
        leg3[4] -= 0.08f;
    }

    u32 vo = 0;
    put_box(out, vo, body_a, body_b, 0);
    put_box(out, vo, head_a, head_b, 0);
    put_box(out, vo, ear_a, ear_ab, 1);
    put_box(out, vo, ear_b, ear_bb, 1);
    put_box(out, vo, tail_a, tail_b, 1);
    put_box(out, vo, leg0, leg0, 0);
    put_box(out, vo, leg1, leg1, 0);
    put_box(out, vo, leg2, leg2, 0);
    put_box(out, vo, leg3, leg3, 0);
}

}  // namespace

// The two placeholder meshes: id 1 variant 0, id 2 variant 1. Built on first
// use (the engine's first as_get, the tool, or the test); the build is plain
// writes into the static arrays above.
static AsMesh g_mesh[2] = {
    { 1, 216, 324, g_v[0], g_ix },
    { 2, 216, 324, g_v[1], g_ix }
};
static bool g_built = false;

const AsMesh* as_placeholder_mesh(u16 mesh_id) {
    if (!g_built) {
        put_indices();
        build_variant(g_v[0], false);
        build_variant(g_v[1], true);
        g_built = true;
    }
    if (mesh_id == 1) return &g_mesh[0];
    if (mesh_id == 2) return &g_mesh[1];
    return 0;
}

const char* as_placeholder_name() {
    return "Process 1";
}
