/* aros_wsi.h — the AROS window/surface boundary (M3c, D118). The engine's C++
 * platform layer sees the helpers through this header only; they live in
 * aros_wsi.c, the one C11 TU on this path.
 *
 * AROS upstream's vulkan.library is the loader (Vulkan4AROS' decision
 * 2026-12-10-comply-with-upstream-vulkan-library). The application opens its
 * own Intuition window and the surface comes from VK_AROS_surface
 * (<vulkan/vulkan_aros.h>); every Vulkan entry the helpers need is resolved
 * through vkGetInstanceProcAddr, whose pointer the platform layer fetches with
 * the SDK's own stub (LVO 30 in <defines/vulkan_LVO.h>). Nothing here reads a
 * library's private vector, and nothing is taken from the Vulkan4AROS tree:
 * their vulkan_loader.library, its LVO layout and its xcb surface route are
 * retired on their side (P4 slices 1-3).
 */
#pragma once
#include <vulkan/vulkan.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The SDK inline stub's base, defined in aros_wsi.c: pl_init assigns it when
 * it opens vulkan.library, and the C TU reads the GIPA vector from it. */
extern struct Library* VulkanBase;

/* The window + its VK_AROS_surface. *full 0: a window with an inner (drawing)
 * size of *w x *h. *full 1 (M4g D255): a borderless window over a screen of our
 * own in Workbench's mode; *w and *h become its size. If the screen or its window
 * cannot open, *full becomes 0 and a window opens instead.
 * Returns the Vulkan result; *out is set on success. */
VkResult cf_aros_create_surface(PFN_vkGetInstanceProcAddr gipa, VkInstance inst,
                                unsigned* w, unsigned* h, int* full, const char* title,
                                VkSurfaceKHR* out);

/* Drain the window's events: fills *nkeys key events into keys[0..max) as
 * (rawkey code & 0x7F) | 0x100 for a key-up; the left and right mouse buttons are
 * 0x68 and 0x69, their input.device codes, and *mx, *my get the position in the
 * drawing area when one goes down (M4g D258). And it returns non-zero when the
 * window should close (a close request was seen, latched per window). */
int cf_aros_poll(VkSurfaceKHR surf, unsigned short* keys, unsigned max, unsigned* nkeys,
                 int* mx, int* my);

/* Show the system's pointer over the window, or none (M4g D258). */
void cf_aros_pointer(VkSurfaceKHR surf, int show);

/* The surface's window, or NULL. */
struct Window* cf_aros_window(VkSurfaceKHR surf);

/* Destroy the surface, its window and its screen. */
VkResult cf_aros_destroy_surface(PFN_vkGetInstanceProcAddr gipa, VkInstance inst,
                                 VkSurfaceKHR surf);

/* The GIPA bootstrap: the SDK's inline stub for vkGetInstanceProcAddr over the
 * VulkanBase pl_init set (LVO 30 in <defines/vulkan_LVO.h>). */
PFN_vkGetInstanceProcAddr cf_aros_gipa(void);

/* The window walk the present path uses (pure Intuition, no Vulkan). */
struct Window* find_titled_window(const char* title);
void close_titled_windows(const char* title);

#ifdef __cplusplus
}
#endif