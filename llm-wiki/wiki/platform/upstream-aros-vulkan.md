# Upstream AROS Vulkan and the M3c port

> Sources: Upstream AROS Vulkan and Vulkan4AROS status, 2026-12-10; M3c rev 2 upstream-only, on hold, 2026-12-10; Vulkan4AROS alignment review, 2026-12-13; M3c port and the Dell run, 2026-12-13; the Dell's guest logs, 2026-12-13; gcc 16.2.0 and the Vulkan4AROS sync, 2026-12-23; gcc 16 build and rooms on the Dell, 2026-12-23
> Raw: [Upstream AROS Vulkan and V4A status](../../raw/platform/2026-12-10-upstream-aros-vulkan-and-v4a-status.md); [M3c rev 2, on hold](../../raw/platform/2026-12-10-m3c-rev2-upstream-only-on-hold.md); [Vulkan4AROS alignment review](../../raw/platform/2026-12-13-vk4a-alignment-review.md); [M3c port and the Dell run](../../raw/platform/2026-12-13-m3c-port-and-dell-run.md); [the Dell's guest logs](../../raw/platform/2026-12-13-dell-windowed-runs.md); [gcc 16.2.0 and the Vulkan4AROS sync](../../raw/platform/2026-12-23-gcc16-and-vulkan4aros-sync.md); [gcc 16 build and rooms on the Dell](../../raw/reviews/2026-12-23-gcc16-build-and-rooms-on-the-dell.md)
> Updated: 2026-12-23

## Overview

Kitty's AROS renderer was written against the Vulkan4AROS loader (`vulkan_loader.library` +
`vulkan_lavapipe.library`). On 2026-12-10 neither library exists on any of the owner's machines,
and Vulkan4AROS cannot build them here. Upstream AROS now has its own Vulkan stack, and the
owner's real hardware (the Dell E6320, ABI 1) runs it. The engine is being ported to it (M3c).

## The upstream stack

- `lavapipe.hidd` (`3dcd392a2b`, 2026-11-04) and `vulkan.library` (`b75e6543c6`, 2026-11-14:
  "Vulkan loader, dispatch and window system integration"), both by Nick Andrews, plus
  `vulkan.hidd`. The Dell has `vulkan.library 1.0 (24.11.2026)` and `lavapipe.hidd`,
  `llvmpipe.hidd`, `zink.hidd` in `DEVS:Drivers`.
- The local upstream build (`79f9976d5b`) builds `vulkan.library` and `vulkan.hidd` but not
  `lavapipe.hidd`; its SDK has `proto/vulkan.h`, `vulkan/vulkan_aros.h` and `libvulkan.a`.
- Interface: `vkGetInstanceProcAddr` is slot 30 (`vulkan.conf`); slot 5 is `vkACreateSurface`.
  Windows: the instance extension `VK_AROS_surface` (provisional numbering) with
  `vkCreateAROSSurfaceAROS` on an Intuition window, or the tag call `vkACreateSurface`;
  `VKSA_PresentPath` reports readback or flip.

## Why Kitty can't use it as it is

`pl_vk_gipa` reads the base minus 40 (slot 5, the Vulkan4AROS layout), and the window helpers are
the Vulkan4AROS loader's. On the upstream library slot 5 is `vkACreateSurface`, so the engine would
call the wrong function; the `RAM:vulkan.library` fallback makes that reachable.

## Vulkan4AROS on this box (2026-12-10)

- Active on the Linux host ICD and the dEQP-VK conformance run (HEAD `bc8233be`).
- Its audit: `4 error(s), 0 warning(s)`, all environment errors (three pin-vs-tree, one missing
  AROS toolchain); the vendored AROS tree is 1464 commits behind `origin/master` at the pin and
  sits at `10ff84d828`, unpatched.
- Its wiki stops tracking upstream Vulkan at 2026-10-11.

## Vulkan4AROS aligns with upstream (2026-12-10)

Vulkan4AROS decided that upstream's Vulkan stack is the platform: applications use upstream
`vulkan.library` through `libvulkan.a` / `<proto/vulkan.h>`; its own `vulkan_loader.library`, the
slot-5 GIPA and its WSI are retired once the replacement passes its gates; its rasterizer becomes a
driver behind upstream's loader (`hidd.vulkan.v4a`). For Kitty the spec says the fallback becomes
"upstream library + our driver".

### Since then (2026-12-23)

- **The switch is complete:** Vulkan4AROS retired its own app-facing `vulkan.library` (`4771e7cd`). Its
  code is only the driver `v4a.hidd` behind upstream's library, which Kitty has used since M3c.
- **Two Vulkan programs at once** crashed that driver. One recursive lock (`a016fb4b`) and separate
  handling of a second instance (`2986fd13`) fixed it; its Dell lane passes 17/17.
- **Memory copies in its GCC build** moved one byte per step; now 32 (`fb2b4af2`): juggler_rt in QEMU went
  from 279 s to 22.2 s. That build has not run on the Dell; the clang build there kept its speed.
- **Kitty has not run on the new driver.** Its engine run on the Dell of 2026-12-23 used lavapipe
  (`VK_DRIVER` unset), as did those of 2026-12-18.

## M3c — the port (rev 2, implemented 2026-12-13)

> **Status: Outdated** (2026-12-13)
> This section described the port as on hold: "the prompt is on hold until the owner says the
> alignment is far enough along; the Dell run comes after the owner's review". The owner released
> it; the port is built and runs on the Dell (below).

Rev 2: D116 opens only `vulkan.library` and logs its version; D117 reaches `vkGetInstanceProcAddr`
through the SDK's own stubs (a disassembly proof of slot 30), never a hand-computed slot; D118 has
Kitty open its own window and create a `VK_AROS_surface` surface, and logs the present path; D119
removes the Vulkan4AROS loader from Kitty; D120 links `libvulkan.a` into the AROS engine only.
Which driver runs underneath is upstream's choice.

## The port as built (2026-12-13)

- **GIPA (D117)**: `cf_aros_gipa()` in `src/platform/aros/aros_wsi.c` calls the SDK's inline stub
  `vkGetInstanceProcAddr` (`-D__INLINE_VULKAN_STACKCALL__`), which reads `__VulkanBaseA[-30]` —
  the disassembly of the object shows `mov -0xf0(%rax),%rax`, i.e. LVO 30 × 8 bytes. The stub is
  C, not C++: the header assigns `APTR` to a function pointer, which C++ rejects.
- **D120 was deliberately not followed**: linking `libvulkan.a` (the import library) would let its
  `vulkan_autoinit.o` open `vulkan.library` at startup and define `VulkanBase` itself — taking the
  engine's own `OpenLibrary`, and with it the D37 loader-failure path and its
  `--plant-loader-fail` diagnostic. `VulkanBase` is therefore defined in `aros_wsi.c` and set by
  `pl_init`.
- **D119**: `INC_WSI_AROS` no longer points into the Vulkan4AROS tree; our own
  `src/platform/aros/aros_wsi.{c,h}` is the whole boundary.
- **Instance extensions**: `pl_wsi_instance_extensions` names `VK_AROS_surface` (the surface is
  made from our own window through `vkCreateAROSSurfaceAROS`) *and* `VK_KHR_surface` (the shared
  renderer queries it through `vkGetPhysicalDeviceSurface*KHR`); `VK_KHR_swapchain` stays the
  device extension.
- The retired `vulkan_loader.library` is gone from the path: at slice 3 (commit `e3e02306`,
  2026-12-13) Vulkan4AROS deleted the boundary host, the vendored stock loader and the old-lane
  programs; P1–P3 (its `hidd.vulkan.v4a` driver and `VK_DRIVER=` selection) already ran on the
  Dell under both drivers.

## Two defects the Dell run found (both fixed)

1. **The instance named only `VK_KHR_surface`** — the retired loader's name. The engine logged the
   device, then died *inside the loader* calling `vkCreateAROSSurfaceAROS` on an instance without
   `VK_AROS_surface` enabled (a kernel alert).
2. **`intuition.library` is opened lazily (D25), so the base was NULL** when `OpenWindowTags` ran:
   the stub jumped through a NULL vector (the same kernel alert). Found by per-statement markers
   written with `Output()+Write` (`PutStr` bypasses the redirect): the log stopped between
   `wsi: window=open` and `wsi: window=ok`. Fixed by opening it exactly as the window walk does;
   the event line `wsi: intuition=opened` now records it.

## The Dell run (the evidence)

`build/aros/kitty --windowed --frames 3 --spv RAM:spv` on the Dell E6320 (`agent e6320`) against
upstream `vulkan.library` v1.0 + lavapipe, `rc=0`, three frames presented:

```
vk_loader="RAM:vulkan.library" v1.0 id="vulkan.library 1.0 (10.12.2026) …" open_count=2
instance_extension=VK_AROS_surface / instance_extension=VK_KHR_surface
surface_create=begin w=320 h=256 → wsi: intuition=opened → surface_create=done result=0
surface=ok window_w=320 window_h=256
swapchain=320x256 images=2  present_mode=IMMEDIATE  ticks=3 frames=3
elapsed_us=1232179  validation_messages=0
surface_destroy=aros_surface
```

`make aros` gates `type=REL osabi=AROS abi=1 und=0 r12=0 (linked image 3; SDK glue exempt)`; the
M3a gate suite reads `gates=11 pass=10 fails=1 blocked=0` — the single FAIL is `S0.pin`
(`head=4cf223a… pin=9c70df2`), because the owner's commits moved HEAD past that round's pin after
the round.

## See Also

- [AROS platform facts](aros-platform-facts.md)
- [Renderer](../engine/renderer.md)
- [M3 implementation status](../process/m3-implementation.md)
