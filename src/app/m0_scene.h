#pragma once
#include "render_internal.h"
#include "assets.h"

// M3s D213: the scene builds its six kitties from the loaded skin's meshes
// (the built-in "Process 1" placeholder until one is current); `as` is the
// process's one Assets instance.
void m0_scene_build(Alloc, RScene*, Assets&);
void m0_scene_animate(RScene*, u32 tick);
u32 m0_room_tris(void);
u32 m0_kitty_tris(void);
