// kitty-skin — M3s D212: write the built-in "Process 1" placeholder skin as a
// .kskin package (the format D210 defines, the loader in src/assets/assets.cpp
// reads), and its --tall test variant. The geometry is the placeholder's
// (src/assets/placeholder.cpp, D211); the tool adds nothing to it — --tall
// multiplies every p[2] and q[2] by 1.25f and names the skin "Tall test".
//
//   kitty-skin OUT.kskin           the placeholder, name "Process 1"
//   kitty-skin --tall OUT.kskin    the same meshes, p[2] and q[2] x 1.25f,
//                                  name "Tall test"
//
// Host tool only: it links the assets loader and the placeholder objects,
// nothing else. rc 0 on success; rc 1 when the file cannot be written; rc 2 on
// bad usage. The record is built in one static buffer and hashed with the
// loader's own FNV-1a, so writing each variant twice gives byte-identical
// files and as_load accepts both (t-assets checks the committed ones).
#include <cstdio>
#include <cstring>
#include "assets.h"

// D211: the placeholder's meshes, defined in src/assets/placeholder.cpp.
const AsMesh* as_placeholder_mesh(u16 mesh_id);

namespace {

// The package's sizes (D210): 24 header + two meshes of 8 + 36*216 + 2*324
// (the placeholder, D211) + the 8-byte trailing hash = 16896 bytes.
constexpr size_t k_body = 24 + 2 * (8 + 36 * 216 + 2 * 324);
constexpr size_t k_file = k_body + 8;

void wr_u16(u8* p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); }

void wr_u64(u8* p, u64 v) {
    for (int i = 0; i < 8; i++) p[i] = (u8)(v >> (8 * i));
}

// A float as its exact bit pattern, little-endian.
void wr_f32(u8* p, float f) {
    u32 b;
    std::memcpy(&b, &f, 4);
    p[0] = (u8)b; p[1] = (u8)(b >> 8); p[2] = (u8)(b >> 16); p[3] = (u8)(b >> 24);
}

// The body — everything before the hash — of the package: header, the two
// meshes in id order, tall scaling p[2] and q[2] when asked.
void build_body(u8* buf, bool tall) {
    size_t o = 0;
    buf[o++] = 'K'; buf[o++] = 'S'; buf[o++] = 'K'; buf[o++] = 'N';
    buf[o++] = 1;                                   // version
    buf[o++] = 0;                                   // reserved
    wr_u16(buf + o, 2); o += 2;                     // mesh count
    const char* name = tall ? "Tall test" : "Process 1";
    std::memset(buf + o, 0, 16);
    std::memcpy(buf + o, name, std::strlen(name) + 1);
    o += 16;
    for (u32 mi = 0; mi < 2; mi++) {
        const AsMesh* m = as_placeholder_mesh((u16)(mi + 1));
        wr_u16(buf + o, m->id); o += 2;
        wr_u16(buf + o, m->nv); o += 2;
        wr_u16(buf + o, m->ni); o += 2;
        wr_u16(buf + o, 0); o += 2;                 // reserved
        for (u32 k = 0; k < m->nv; k++) {
            const AsVert& a = m->v[k];
            wr_f32(buf + o, a.p[0]);
            wr_f32(buf + o + 4, a.p[1]);
            float pz = a.p[2];
            if (tall) pz *= 1.25f;
            wr_f32(buf + o + 8, pz);
            wr_f32(buf + o + 12, a.q[0]);
            wr_f32(buf + o + 16, a.q[1]);
            float qz = a.q[2];
            if (tall) qz *= 1.25f;
            wr_f32(buf + o + 20, qz);
            buf[o + 24] = a.pal_off;
            buf[o + 25] = a.shade;
            buf[o + 26] = 0; buf[o + 27] = 0;       // reserved
            wr_f32(buf + o + 28, a.uv[0]);
            wr_f32(buf + o + 32, a.uv[1]);
            o += 36;
        }
        for (u32 k = 0; k < m->ni; k++) {
            wr_u16(buf + o, m->idx[k]);
            o += 2;
        }
    }
    if (o != k_body) std::fprintf(stderr, "kitty-skin: internal size error\n");
}

}  // namespace

int main(int argc, char** argv) {
    bool tall = false;
    const char* out = 0;
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--tall") == 0) tall = true;
        else if (!out) out = argv[i];
        else {
            std::fprintf(stderr, "usage: kitty-skin [--tall] OUT.kskin\n");
            return 2;
        }
    }
    if (!out) {
        std::fprintf(stderr, "usage: kitty-skin [--tall] OUT.kskin\n");
        return 2;
    }

    static u8 buf[k_file];
    build_body(buf, tall);
    wr_u64(buf + k_body, as_fnv1a64(buf, k_body));

    std::FILE* f = std::fopen(out, "wb");
    if (!f || std::fwrite(buf, 1, k_file, f) != k_file) {
        std::fprintf(stderr, "kitty-skin: cannot write %s\n", out);
        if (f) std::fclose(f);
        return 1;
    }
    std::fclose(f);
    std::printf("kitty-skin name=%s meshes=2 bytes=%zu\n",
                tall ? "Tall test" : "Process 1", k_file);
    return 0;
}
