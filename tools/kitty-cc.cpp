// kitty-cc — room compile+validate (§4.13): text in, binary RoomBin out,
// line-numbered Guru errors on any schema failure. Host tool only.
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "room_parse.h"
#include "sim_types.h"

int main(int argc, char** argv) {
    const char* in = 0;
    const char* out = 0;
    u16 room_id = 0;
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--id") == 0 && i + 1 < argc) {
            room_id = (u16)std::strtoul(argv[++i], 0, 10);
        } else if (!in) {
            in = argv[i];
        } else if (!out) {
            out = argv[i];
        } else {
            std::fprintf(stderr, "usage: kitty-cc in.txt out.bin [--id N]\n");
            return 2;
        }
    }
    if (!in || !out) {
        std::fprintf(stderr, "usage: kitty-cc in.txt out.bin [--id N]\n");
        return 2;
    }
    RoomSource src;
    if (!room_parse_file(in, &src)) return 1;
    RoomBin rb;
    room_compile(src, &rb, room_id);

    // self-check: the compiled room must load back through level/ [C23]
    Levels lv;
    lv_load_room(lv, &rb, sizeof rb);
    if (!lv.loaded || !lv.crc_ok) {
        std::fprintf(stderr, "Software Failure. %s:1: compiled room fails its own load check\n", in);
        return 1;
    }
    std::FILE* f = std::fopen(out, "wb");
    if (!f) {
        std::fprintf(stderr, "kitty-cc: cannot write %s\n", out);
        return 1;
    }
    size_t n = std::fwrite(&rb, 1, sizeof rb, f);
    std::fclose(f);
    if (n != sizeof rb) {
        std::fprintf(stderr, "kitty-cc: short write to %s\n", out);
        return 1;
    }
    std::printf("kitty-cc room=%s %ux%u ents=%u gates=%u panes=%u requesters=%u par=%u bytes=%u\n",
                src.name, rb.w, rb.h, rb.ent_count, rb.gate_count, rb.win_count,
                rb.req_count, rb.par, (unsigned)sizeof(RoomBin));
    return 0;
}