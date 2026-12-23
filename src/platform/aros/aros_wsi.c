/* aros_wsi.c — the one C11 TU that owns the AROS window/surface path (M3c).
 *
 * Upstream AROS's vulkan.library is the loader: this file opens the
 * application's own Intuition window and takes its surface from
 * VK_AROS_surface (<vulkan/vulkan_aros.h>), resolving the two entries it needs
 * through vkGetInstanceProcAddr. The Vulkan4AROS route these three calls used
 * to ride — arosCreateWindowSurfaceVia over vulkan_loader.library's LVO
 * 64/72/80 slots, whose create path ended in vkCreateXcbSurfaceKHR, with the
 * whole helper header compiled out of $(VK4A)/src/vulkan/loader — is retired
 * on their side (P4 slices 1-3), and their header is no longer part of this
 * build (INC_WSI_AROS's -I is gone).
 *
 * VulkanBase is defined HERE: the SDK's proto stub for vkGetInstanceProcAddr,
 * which plat.cpp calls to fetch the GIPA pointer, reads the vector at LVO 30
 * from this base. pl_init opens vulkan.library and assigns it once; the
 * library is never closed while the process runs (C12).
 */
#include <proto/exec.h>
#include <proto/dos.h>   /* wsi_mark: Output()+Write */
#include <proto/intuition.h>
#include <intuition/intuition.h>
#include <devices/inputevent.h>
#include <devices/rawkeycodes.h>
#include <proto/vulkan.h>   /* M3c (D117): the SDK's inline stub, C route */
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_aros.h>
#include <string.h>

#include "aros_wsi.h"

/* One guest-side event line, written with Output()+Write so it lands in the
 * run's redirected log (the engine's own alog_line route). */
static void wsi_mark(const char* what) {
    /* Output()+Write(): the same route the engine's alog_line uses, so the
     * marker lands in the run's redirected log (PutStr may bypass it). */
    BPTR out = Output();
    size_t n = 0;
    while (what[n]) n++;
    if (out) Write(out, (APTR)what, (LONG)n);
}

#define AROS_WSI_MAX_SURFACES 8

/* The SDK stub's base for the inline (stackcall) route: pl_init opens
 * vulkan.library and assigns this once; the library is never closed while the
 * process runs (C12). The import-library route (libvulkan.a) is deliberately
 * NOT used: its autoinit opens vulkan.library at startup and defines this
 * symbol itself, which would take the engine's own open — and with it the D37
 * loader-failure path and its plant — away. */
struct Library* VulkanBase = 0;

/* The GIPA bootstrap, through the SDK's own inline stub: it reads the vector
 * at LVO 30 (<defines/vulkan_LVO.h>: LVOvkGetInstanceProcAddr 30) from
 * VulkanBase, which is what every AROS library call does underneath. This is
 * the only place the vector is read, it is the SDK's slot (not a private
 * offset), and the stub lives in C because the header's void*-to-function
 * assignment is a C construct. */
PFN_vkGetInstanceProcAddr cf_aros_gipa(void) {
    return (PFN_vkGetInstanceProcAddr)vkGetInstanceProcAddr(0, "vkGetInstanceProcAddr");
}

/* The drawing size is the window's inner size, and upstream's WSI blits at the
 * inner RastPort's (BorderLeft, BorderTop), so the surface's extent is exactly
 * the w x h the caller asked for — no border arithmetic on this side. */
static const char* aros_wsi_default_title = "CopperForge";

struct ArosWsiSlot {
    VkSurfaceKHR surface;
    struct Window* win;
    struct Screen* scr;      /* our own screen (M4g D255), or NULL in a window */
    int closing;
};
static struct ArosWsiSlot aros_wsi_slots[AROS_WSI_MAX_SURFACES];

static struct Window* window_of(VkSurfaceKHR surface) {
    int i;
    for (i = 0; i < AROS_WSI_MAX_SURFACES; i++)
        if (aros_wsi_slots[i].win && aros_wsi_slots[i].surface == surface)
            return aros_wsi_slots[i].win;
    return NULL;
}

struct Window* cf_aros_window(VkSurfaceKHR surf) { return window_of(surf); }

/* M4g D255: our own screen in Workbench's mode, and a borderless backdrop window
 * over all of it. The way AROS's own programs do it: SA_LikeWorkbench with
 * WA_CustomScreen (developer/debug/test/cgxvideo/vlayerplay.c:218, :268) and the
 * window flags of developer/debug/test/gl/glcustomscreen.c:83. No WA_Title: a
 * title would bring a title bar. Left Amiga+M still goes to the next screen. */
static struct Window* open_full(const char* title, struct Screen** out) {
    struct Window* win;
    struct Screen* scr = OpenScreenTags(NULL,
        SA_LikeWorkbench, TRUE,
        SA_Title, (IPTR)title,
        SA_ShowTitle, FALSE,
        SA_Quiet, TRUE,
        TAG_DONE);
    if (!scr) return NULL;
    win = OpenWindowTags(NULL,
        WA_CustomScreen, (IPTR)scr,
        WA_Left, 0, WA_Top, 0,
        WA_Width, scr->Width,
        WA_Height, scr->Height,
        WA_Flags, WFLG_ACTIVATE | WFLG_BACKDROP | WFLG_BORDERLESS | WFLG_RMBTRAP |
                  WFLG_NOCAREREFRESH,
        WA_IDCMP, IDCMP_RAWKEY | IDCMP_MOUSEBUTTONS,
        TAG_DONE);
    if (!win) { CloseScreen(scr); return NULL; }
    *out = scr;
    return win;
}

static void close_display(struct Window* win, struct Screen* scr) {
    CloseWindow(win);
    if (scr) CloseScreen(scr);
}

VkResult cf_aros_create_surface(PFN_vkGetInstanceProcAddr gipa, VkInstance inst,
                                unsigned* w, unsigned* h, int* full, const char* title,
                                VkSurfaceKHR* out) {
    VkAROSSurfaceCreateInfoAROS sci;
    struct Window* win = NULL;
    struct Screen* scr = NULL;
    VkResult r;
    int slot;
    PFN_vkCreateAROSSurfaceAROS create;

    if (!gipa || !inst || !out || !w || !h || !full) return VK_ERROR_INITIALIZATION_FAILED;
    for (slot = 0; slot < AROS_WSI_MAX_SURFACES && aros_wsi_slots[slot].win; slot++)
        ;
    if (slot == AROS_WSI_MAX_SURFACES) return VK_ERROR_OUT_OF_HOST_MEMORY;

    /* D25: the engine opens intuition.library lazily (the window walk does it),
     * so the base can still be NULL here. The SDK stub for OpenWindowTags jumps
     * through IntuitionBase, and a NULL base is a wild call through a near-NULL
     * vector — measured on the Dell 2026-12-13 as a kernel alert in
     * OpenWindowTags. Open it here exactly as find_titled_window does. */
    if (!IntuitionBase) {
        IntuitionBase = (struct IntuitionBase*)OpenLibrary((CONST_STRPTR)"intuition.library", 0);
        wsi_mark("wsi: intuition=opened\n");
    }
    if (!IntuitionBase) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    if (!title || !*title) title = aros_wsi_default_title;
    if (*full) {
        win = open_full(title, &scr);
        if (win) { *w = (unsigned)win->Width; *h = (unsigned)win->Height; }
        else *full = 0;
    }
    if (!win) win = OpenWindowTags(NULL,
        WA_Left, 10, WA_Top, 10,
        WA_InnerWidth, *w ? (IPTR)*w : 640,
        WA_InnerHeight, *h ? (IPTR)*h : 480,
        WA_Title, (IPTR)title,
        WA_Flags, WFLG_CLOSEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET |
                  WFLG_ACTIVATE | WFLG_GIMMEZEROZERO | WFLG_NOCAREREFRESH |
                  WFLG_RMBTRAP,
        WA_IDCMP, IDCMP_CLOSEWINDOW | IDCMP_RAWKEY | IDCMP_MOUSEBUTTONS,
        TAG_DONE);
    if (!win) return VK_ERROR_INITIALIZATION_FAILED;

    memset(&sci, 0, sizeof sci);
    sci.sType = VK_STRUCTURE_TYPE_AROS_SURFACE_CREATE_INFO_AROS;
    sci.window = win;
    create = (PFN_vkCreateAROSSurfaceAROS)gipa(inst, "vkCreateAROSSurfaceAROS");
    if (!create) { close_display(win, scr); return VK_ERROR_EXTENSION_NOT_PRESENT; }
    r = create(inst, &sci, NULL, out);
    if (r != VK_SUCCESS) { close_display(win, scr); return r; }
    aros_wsi_slots[slot].surface = *out;
    aros_wsi_slots[slot].win = win;
    aros_wsi_slots[slot].scr = scr;
    aros_wsi_slots[slot].closing = 0;
    return VK_SUCCESS;
}

int cf_aros_poll(VkSurfaceKHR surf, unsigned short* keys, unsigned max, unsigned* nkeys,
                 int* mx, int* my) {
    struct Window* win = window_of(surf);
    struct IntuiMessage* msg;
    int i;
    int closing = 0;
    unsigned n = 0;
    if (nkeys) *nkeys = 0;
    if (!win) return 1;               /* no surface: "close", never spin */
    while ((msg = (struct IntuiMessage*)GetMsg(win->UserPort))) {
        if (msg->Class == IDCMP_CLOSEWINDOW) {
            closing = 1;
        } else if (msg->Class == IDCMP_RAWKEY) {
            /* M3o D191: the window now takes IDCMP_RAWKEY so the settings menu
             * sees ESC/arrows. Low 7 bits are the rawkey code (rawkeycodes.h);
             * IECODE_UP_PREFIX marks a release, carried as bit 0x100 so the
             * platform layer maps both to PLK_* without the Intuition header. */
            if (keys && n < max && !(msg->Qualifier & IEQUALIFIER_REPEAT)) {   /* M4h D261 */
                unsigned short k = (unsigned short)(msg->Code & 0x7Fu);
                if (msg->Code & IECODE_UP_PREFIX) k |= 0x100u;
                keys[n++] = k;
            }
        } else if (msg->Class == IDCMP_MOUSEBUTTONS) {
            /* The message counts from the window's corner, borders included. */
            unsigned short k = (unsigned short)(msg->Code & 0x7Fu);
            if (msg->Code & IECODE_UP_PREFIX) k |= 0x100u;
            else {
                if (mx) *mx = msg->MouseX - win->BorderLeft;
                if (my) *my = msg->MouseY - win->BorderTop;
            }
            if (keys && n < max) keys[n++] = k;
        }
        ReplyMsg((struct Message*)msg);
    }
    if (nkeys) *nkeys = n;
    for (i = 0; i < AROS_WSI_MAX_SURFACES; i++) {
        if (aros_wsi_slots[i].win == win) {
            if (closing) aros_wsi_slots[i].closing = 1;
            return aros_wsi_slots[i].closing;
        }
    }
    return 1;
}

/* A blank image, as rom/dosboot/bootscreen.c:129 does: position words, one empty
 * row, end words. */
void cf_aros_pointer(VkSurfaceKHR surf, int show) {
    static const UWORD blank[6] = { 0, 0, 0, 0, 0, 0 };
    struct Window* win = window_of(surf);
    if (!win) return;
    if (show) ClearPointer(win);
    else SetPointer(win, (UWORD*)blank, 1, 16, 0, 0);
}

VkResult cf_aros_destroy_surface(PFN_vkGetInstanceProcAddr gipa, VkInstance inst,
                                 VkSurfaceKHR surf) {
    PFN_vkDestroySurfaceKHR d;
    int i;
    if (!surf) return VK_SUCCESS;
    d = gipa ? (PFN_vkDestroySurfaceKHR)gipa(inst, "vkDestroySurfaceKHR") : 0;
    if (!d) return VK_ERROR_INITIALIZATION_FAILED;
    d(inst, surf, NULL);               /* vkDestroySurfaceKHR returns void */
    for (i = 0; i < AROS_WSI_MAX_SURFACES; i++)
        if (aros_wsi_slots[i].win && aros_wsi_slots[i].surface == surf) {
            close_display(aros_wsi_slots[i].win, aros_wsi_slots[i].scr);
            aros_wsi_slots[i].win = NULL;
            aros_wsi_slots[i].scr = NULL;
            aros_wsi_slots[i].surface = 0;
            aros_wsi_slots[i].closing = 0;
        }
    return VK_SUCCESS;
}

/* Helper: search one screen's window list for a matching title.
 * Kept separate to limit live register count in find_titled_window. */
static struct Window* find_on_screen(struct Screen* scr, const char* title) {
    for (struct Window* w = scr->FirstWindow; w; w = w->NextWindow) {
        const char* t = w->Title ? (const char*)w->Title : "";
        if (strcmp(t, title) == 0) return w;
    }
    return 0;
}

/* The AROS x86-64 ABI reserves %r12; this function must not keep a
 * value in a callee-saved GPR across the LockIBase/UnlockIBase calls.
 * Use volatile for IntuitionBase to force stack spill and avoid %r12. */
struct Window* find_titled_window(const char* title) {
    if (!IntuitionBase) {
        IntuitionBase = (struct IntuitionBase*)OpenLibrary((CONST_STRPTR)"intuition.library", 0);
    }
    struct IntuitionBase* volatile ib = IntuitionBase;
    if (!ib || !title) return 0;
    struct Window* found = 0;
    const ULONG lock = LockIBase(0);
    for (struct Screen* scr = ib->FirstScreen; scr && !found; scr = scr->NextScreen) {
        found = find_on_screen(scr, title);
    }
    UnlockIBase(lock);
    return found;
}

void close_titled_windows(const char* title) {
    for (;;) {
        struct Window* volatile w = find_titled_window(title);
        if (!w) break;
        CloseWindow(w);
    }
}