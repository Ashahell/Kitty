#pragma once
#include <cstddef>
#define VK_NO_PROTOTYPES 1
#include <vulkan/vulkan.h>
#include "platform.h"

struct RendCtx;
struct RenderState { u32 tick; };
struct DrawList { u32 items; };
struct UIRects { u32 quads; };
struct TierPick { bool nvk; const char* reason; };
enum Tier { TIER_LAVAPIPE, TIER_NVK };
struct GoldenImg { u8 rgba[64*64*4]; };
struct MatchResult { bool ok; u32 mismatched_px; };
RendCtx* r_init(Alloc, Tier, TierPick*);
void r_begin(RendCtx&, const RenderState*, u32 frame_index);
void r_draw(RendCtx&, const DrawList&, size_t n);
void r_overlay(RendCtx&, const UIRects&, size_t n);
VkResult r_present(RendCtx&);
// M3r D207: the boot splash (the .ksplash asset of D205, decoded by splash.cpp).
// r_splash_upload uploads an RGBA8 image (w x h, at most 640x512) as the one
// splash texture; false on a null image, a zero or oversized dimension, or a
// second upload. It creates the splash image, its memory, its view and nothing
// else — a run that never calls it creates no splash object and no frame moves.
// r_splash_draw draws the uploaded splash over the whole render target in the
// current frame, through PIPE_TEX (FS_tex, the nearest-filtered texture x
// vertex-colour pipeline): no shader and no pipeline of its own, and FS_tex
// has no light or fog term, so the splash is unlit and fog-free whatever the
// look.
bool r_splash_upload(RendCtx&, const u8* rgba, u32 w, u32 h);
void r_splash_draw(RendCtx&);
void r_page_colours(RendCtx&, const u8 (*rgb)[3]);     // D340: a story page's 16 colours, for this frame
// M4g D260: whether the next frames may draw the uploaded image; call it before
// r_begin, which points the descriptor at the image or back at the checker.
void r_splash_want(RendCtx&, bool);
void r_tier_probe(Alloc, GoldenImg*, MatchResult*);
