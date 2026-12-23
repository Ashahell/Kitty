#pragma once
#include "render_types.h"

u32 pl_wsi_instance_extensions(Plat&, const char** names, u32 max);
bool pl_wsi_create_surface(Plat&, VkInstance, VkSurfaceKHR* out);
void pl_wsi_extent(Plat&, u32* w, u32* h);
// M4g D255: ask for full screen or a window; the next pl_wsi_create_surface obeys.
// pl_wsi_full: what the surface really is (a screen that cannot open is a window).
void pl_wsi_want_full(Plat&, bool full);
bool pl_wsi_full(Plat&);
// M4g D258: show or hide the mouse pointer over the game, and where the last mouse
// button went down, in the pixels pl_wsi_extent counts.
void pl_pointer(Plat&, bool show);
void pl_mouse(Plat&, i32* x, i32* y);
// That point on the menu's 320x256 grid; false when it is beside the picture.
bool r_ui_point(RendCtx&, i32 x, i32 y, float* ux, float* uy);
// Replace the surface and its swapchain with one of the wanted kind.
void r_display(RendCtx&, bool full);
RendCtx* r_init_wsi(Alloc, Tier, TierPick*, Plat&);
