// kitty-pal — compile a .kpal palette to its .palbin record (M3h D156), the
// way kitty-look compiles a .klook profile and kitty-cc a .room: the text is
// the source of truth, the binary is what the engine loads. The runtime never
// parses text, so a palette reaches it through this tool and pal_decode's
// validation. M3t D218 adds the two check forms the art bible v2a §10 and
// engine rev 5 §4.13 ask of it ("kitty-pal rejects off-palette art"): --check
// tests a .ksplash against an era palette, --system tests that palettes share
// the System's slots 24..31.
//
//   kitty-pal IN.kpal OUT.palbin
//   kitty-pal --check LOOK.klook PAL.kpal ART.ksplash...
//   kitty-pal --system A.kpal B.kpal...
//
// rc 0 on success; rc 1 with the parser's Guru line on any refusal (the same
// line pal_parse_file prints), or when the parsed palette fails its own
// encode check, or when the record cannot be written, or (for --check and
// --system) when a check fails; rc 2 with the usage line on anything else.
#include <cstdio>
#include <cstring>
#include <vector>
#include "pal_parse.h"
#include "look_parse.h"
#include "pal_check.h"
#include "look.h"
#include "platform.h"

// The real fs/plat implementations ignore the Plat reference (pl_write_file
// takes it for symmetry with the save module), so a bare instance is enough.
struct Plat { int unused; };
static Plat g_plat;

static void usage() {
    std::fprintf(stderr,
        "usage: kitty-pal in.kpal out.palbin\n"
        "       kitty-pal --check look.klook pal.kpal art.ksplash...\n"
        "       kitty-pal --system pal.kpal pal.kpal...\n");
}

// Read a whole file into `out`; false when it cannot be opened or read. Host
// tool, so the bytes live in a vector (the .ksplash files are at most ~1 MiB).
static bool read_file(const char* path, std::vector<u8>& out) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return false;
    std::fseek(f, 0, SEEK_END);
    long sz = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    if (sz < 0) { std::fclose(f); return false; }
    out.clear();
    out.resize((size_t)sz);
    size_t rd = (sz > 0) ? std::fread(out.data(), 1, (size_t)sz, f) : 0;
    std::fclose(f);
    return rd == (size_t)sz;
}

// kitty-pal --check LOOK.klook PAL.kpal ART.ksplash... : one line per art
// file, rc 0 only when every line is ok.
static int run_check(int argc, char** argv) {
    if (argc < 5) { usage(); return 2; }            // LOOK, PAL, >=1 ART
    LookProfile prof;
    if (!look_parse_file(argv[2], &prof)) return 1; // the Guru line is on stderr
    LookPalette pal;
    if (!pal_parse_file(argv[3], &pal)) return 1;
    // era_n is the profile's palette count, or 0 for COLOUR TRUE (which
    // pal_check_splash refuses as PC_PROFILE).
    u32 era_n = (prof.colour == LOOK_COL_TRUE) ? 0u : prof.palette;
    u8 level = (u8)prof.level;
    bool ok = true;
    for (int i = 4; i < argc; i++) {
        const char* art = argv[i];
        std::vector<u8> data;
        if (!read_file(art, data)) {
            std::printf("palcheck bad art=%s reason=read\n", art);
            ok = false;
            continue;
        }
        PcResult r = pal_check_splash(pal, era_n, level, data.data(), data.size());
        if (r.err == PC_OK) {
            std::printf("palcheck ok art=%s level=%u colours=%u\n",
                        art, (unsigned)level, (unsigned)r.colours_used);
        } else if (r.err == PC_OFF) {
            std::printf("palcheck off art=%s x=%u y=%u rgb=%02x%02x%02x pixels=%u\n",
                        art, (unsigned)r.x, (unsigned)r.y,
                        r.rgb[0], r.rgb[1], r.rgb[2], (unsigned)r.off_pixels);
            ok = false;
        } else {
            std::printf("palcheck bad art=%s reason=%s\n", art, pc_err_name(r.err));
            ok = false;
        }
    }
    return ok ? 0 : 1;
}

// kitty-pal --system A.kpal B.kpal... (at least two): rc 0 when every file's
// slots 24..31 equal the first's, else the first differing file and slot.
static int run_system(int argc, char** argv) {
    if (argc < 4) { usage(); return 2; }            // at least two palettes
    LookPalette first;
    if (!pal_parse_file(argv[2], &first)) return 1;
    for (int i = 3; i < argc; i++) {
        LookPalette p;
        if (!pal_parse_file(argv[i], &p)) return 1;
        if (!pal_same_system(first, p)) {
            int slot = -1;
            for (u32 s = 24; s < PAL_MAX_ENTRIES; s++) {
                if (first.rgb[s][0] != p.rgb[s][0] || first.rgb[s][1] != p.rgb[s][1] ||
                    first.rgb[s][2] != p.rgb[s][2]) {
                    slot = (int)s;
                    break;
                }
            }
            std::printf("palsystem diff file=%s slot=%d\n", argv[i], slot);
            return 1;
        }
    }
    std::printf("palsystem ok files=%d\n", argc - 2);
    return 0;
}

int main(int argc, char** argv) {
    if (argc >= 2 && std::strcmp(argv[1], "--check") == 0) return run_check(argc, argv);
    if (argc >= 2 && std::strcmp(argv[1], "--system") == 0) return run_system(argc, argv);

    const char* in = 0;
    const char* out = 0;
    for (int i = 1; i < argc; i++) {
        if (!in) in = argv[i];
        else if (!out) out = argv[i];
        else {
            usage();
            return 2;
        }
    }
    if (!in || !out) {
        usage();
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
