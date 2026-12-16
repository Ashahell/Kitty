// kitty-look — compile a .klook profile to its .lookbin record (M3g D150), the
// way kitty-cc compiles a .room to a RoomBin: the text is the source of truth,
// the binary is what the engine loads. The runtime never parses text, so a
// profile reaches it through this tool and look_decode's validation.
//
//   kitty-look IN.klook OUT.lookbin
//
// rc 0 on success; rc 1 with the parser's Guru line on any refusal (the same
// line look_parse_file prints), or when the parsed profile fails its own
// encode check, or when the record cannot be written.
#include <cstdio>
#include <cstring>
#include "look_parse.h"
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
            std::fprintf(stderr, "usage: kitty-look in.klook out.lookbin\n");
            return 2;
        }
    }
    if (!in || !out) {
        std::fprintf(stderr, "usage: kitty-look in.klook out.lookbin\n");
        return 2;
    }
    LookProfile p;
    if (!look_parse_file(in, &p)) return 1;               // the Guru line is on stderr
    u8 bin[LOOK_BIN_SIZE];
    u32 n = look_encode(p, bin, sizeof bin);
    if (n != LOOK_BIN_SIZE) {
        std::fprintf(stderr, "Software Failure. %s:1: the profile fails its own compile check\n", in);
        return 1;
    }
    if (!pl_write_file(g_plat, out, bin, n)) {
        std::fprintf(stderr, "kitty-look: cannot write %s\n", out);
        return 1;
    }
    std::printf("kitty-look look=%u name=%s base=%ux%u pixel=%u:%u upscale=%s bytes=%u\n",
                p.level, p.name, p.base_w, p.base_h, p.pix_pw, p.pix_ph,
                p.upscale == LOOK_UP_LINEAR ? "linear" : "nearest", n);
    return 0;
}