# Upstream AROS Vulkan and the M3c port

> Sources: Upstream AROS Vulkan and Vulkan4AROS status, 2026-12-10; M3c rev 2 upstream-only, on hold, 2026-12-10
> Raw: [Upstream AROS Vulkan and V4A status](../../raw/platform/2026-12-10-upstream-aros-vulkan-and-v4a-status.md); [M3c rev 2, on hold](../../raw/platform/2026-12-10-m3c-rev2-upstream-only-on-hold.md)
> Updated: 2026-12-10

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

## M3c — the port (rev 2, on hold)

> **Status: Outdated** (2026-12-10)
> Rev 1 kept the Vulkan4AROS loader as a fallback (D116 classified the library as `v4a` or
> `upstream`; D119 kept two header sets in separate translation units). Rev 2 replaced it after
> the Vulkan4AROS alignment decision.

Rev 2: D116 opens only `vulkan.library` and logs its version; D117 reaches `vkGetInstanceProcAddr`
through the SDK's own stubs (a disassembly proof of slot 30), never a hand-computed slot; D118 has
Kitty open its own window and create a `VK_AROS_surface` surface, and logs the present path; D119
removes the Vulkan4AROS loader from Kitty; D120 links `libvulkan.a` into the AROS engine only.
Which driver runs underneath is upstream's choice. The prompt is on hold until the owner says the
alignment is far enough along; the Dell run comes after the owner's review.

## See Also

- [AROS platform facts](aros-platform-facts.md)
- [Renderer](../engine/renderer.md)
- [M3 implementation status](../process/m3-implementation.md)
