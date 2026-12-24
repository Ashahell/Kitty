#pragma once
// roomart.h: M4l (D275, D276): the flat room with artwork, for the chapters before the 3D ones.
// Pure like roomview: it reads the World and fills an array of rects the caller owns.
#include "glide.h"
#include "menu.h"
#include "sim_types.h"

constexpr u32 ART_QUADS_MAX = 3000;

struct ArtFrame {
    UiQuad* q;
    u32 cap;      // set by the caller, with q
    u32 n;
};

// The whole room in the colours of era 1 (Kickstart 1.3) or 2 (Workbench 2). False when the
// room cannot be shown, the era has no artwork, or something did not fit; never writes past cap.
bool art_room(const World& w, u32 w_, u32 h_, u32 era, bool recording, ArtFrame* out,
              const RoomGlide* gl = 0);
