// kitty-pal — compile a .kpal palette to its .palbin record (M3h D156), the
// way kitty-look compiles a .klook profile and kitty-cc a .room: the text is
// the source of truth, the binary is what the engine loads. The runtime never
// parses text, so a palette reaches it through this tool and pal_decode's
// validation.
//
//   kitty-pal IN.kpal OUT.palbin
//
// rc 0 on success; rc 1 with the parser's Guru line on any refusal (the same
// line pal_parse_file prints), or when the parsed palette fails its own
// encode check, or when the record cannot be written.
#include <cstdio>
#include <cstring>
#include "pal_parse.h"
#include "look.h"
#include "platform.h"

// The real fs/plat implementations ignore the Plat reference (pl_write_file
// takes it for symmetry with the save module), so a bare instance is enough.
struct Plat { int unused; };
static Plat g_plat;

int main(int argc, char** argv) {
    const char* in = 0;
    const char* out = 0;
    for (int i = 1; i < argc; i++) {
        if (!in) in = argv[i];
        else if (!out) out = argv[i];
        else {
            std::fprintf(stderr, "usage: kitty-pal in.kpal out.palbin\n");
            return 2;
        }
    }
    if (!in || !out) {
        std::fprintf(stderr, "usage: kitty-pal in.kpal out.palbin\n");
        return 2;
    }
    LookPalette p;
    if (!pal_parse_file(in, &p)) return 1;               // the Guru line is on stderr
    u8 bin[PAL_BIN_SIZE];
    u32 n = pal_encode(p, bin, sizeof bin);
    if (n != PAL_BIN_SIZE) {
        std::fprintf(stderr, "Software Failure. %s:1: the palette fails its own compile check\n", in);
        return 1;
    }
    if (!pl_write_file(g_plat, out, bin, n)) {
        std::fprintf(stderr, "kitty-pal: cannot write %s\n", out);
        return 1;
    }
    std::printf("kitty-pal name=%s entries=%u bytes=%u\n", p.name, p.n, n);
    return 0;
}