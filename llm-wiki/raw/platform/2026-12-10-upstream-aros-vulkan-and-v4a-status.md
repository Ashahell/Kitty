# Upstream AROS ships vulkan.library + lavapipe.hidd; Vulkan4AROS on this box cannot build its AROS loader; Kitty ports (M3c)

> Source: commands run in the Kitty session (Dell agent queries, `git log` in
> `~/Work/aros-up/AROS` and `~/Work/projects/Vulkan4Aros`, `strings` on the Dell's library, the
> Vulkan4AROS audit), 2026-12-10
> Collected: 2026-12-10
> Published: 2026-12-10

# The Dell's Vulkan

Owner: "anything else we can test on the Dell? The current state of the engine?"

The Dell (agent `e6320`, `Kickstart 51.51, Workbench 40.0`) has `LIBS:vulkan.library`, 218512
bytes, `Version`: `vulkan.library 1.0 (11/24/26)`; `$VER: vulkan.library 1.0 (24.11.2026)
Copyright (C) 2026 The AROS Development Team`. Its strings include `hidd.vulkan.lavapipe`,
`lavapipe.hidd`, `vkl_icds_init`, `vkGetInstanceProcAddr`. `DEVS:Drivers` lists `vulkan.hidd`,
`lavapipe.hidd`, `llvmpipe.hidd`, `softpipe.hidd`, `zink.hidd`, `gallium.hidd`, `nouveau.nvdd`,
`amdgpu.hidd`. There is no `vulkan_loader.library` or `vulkan_lavapipe.library`. `DEVS:ahi.device`
179000 bytes and `DEVS:AHI/hdaudio.audio` are present.

# Upstream history (~/Work/aros-up/AROS)

- `3dcd392a2b` 2026-11-04 Nick Andrews: "nvgfx: rename nouveau.hidd, split 3D into
  nouveau.nvdd/nvk.nvdd; add zink, NVK, lavapipe"
- `1e962a5d64` 2026-11-05 JKN: "lavapipe.hidd: build libz before linking (#2106)"
- `b75e6543c6` 2026-11-14 Nick Andrews: "vulkan.library: Vulkan loader, dispatch and window system
  integration"
- `c3cce36356` 2026-12-08 Nick Andrews: lavapipe ray-tracing stubs for Mesa 26.3, vkfluid test.

The local upstream build (`79f9976d5b`) has `Libs/vulkan.library` (203464 bytes) and
`Devs/Drivers/vulkan.hidd`, no `lavapipe.hidd`; its SDK has `include/proto/vulkan.h`,
`include/defines/vulkan.h`, `include/vulkan/vulkan_aros.h`, `lib/libvulkan.a`.

`workbench/libs/vulkan/vulkan.conf` function list: slot 5 `vkACreateSurface`, 6
`vkAGetSurfaceAttr`, 7 `vkCreateAROSSurfaceAROS`, `.skip 13`, then `vkCreateInstance` (21) …
`vkGetInstanceProcAddr` (30). `vulkan_aros.h`: instance extension `VK_AROS_surface`
("PROVISIONAL … Use the names, never the values"), `VkAROSSurfaceCreateInfoAROS` with a `struct
Window *window`, and `VKSA_PresentPath` (`VKPP_Readback`, `VKPP_Flip`).

# Kitty's AROS Vulkan path

`src/platform/aros/plat.cpp` opens `RAM:vulkan_loader.library`, `vulkan_loader.library`, then
`RAM:vulkan.library`, and `pl_vk_gipa` reads `*(void**)((u8*)p.vk_lib - 40)` (slot 5, the
Vulkan4AROS loader). On the upstream library slot 5 is `vkACreateSurface`. `aros_wsi.c` uses the
Vulkan4AROS loader's window helpers (create ends in `vkCreateXcbSurfaceKHR`).

# Vulkan4AROS on this box

- Branch `t8-workgroup-size`, HEAD `bc8233be` (2026-12-10); one uncommitted file,
  `src/vulkan/library/icd_draw.c` (+11, a Linux-only `VK4A_DBG_TVC` debug print).
- Status line 2026-12-10 (5): the CTS box's first dEQP-VK 1.3.9 run found two defects, fixed in
  `a4e55d23` and `750b0141`; the work is on the Linux host ICD.
- `bash scripts/aros_audit.sh`: rc 1, `4 error(s), 0 warning(s)` — `AUXF_DEVICE fast-BPTR protocol
  FAILED`, two `alert dump symaddr` lines, `no resolved AROS toolchain at
  …/src/toolchain-core-x86_64/bin/x86_64-aros-gcc`. Its status line calls the first three a
  pin-vs-tree provisioning mismatch.
- `aros_pin.py show`: pin `a7102948cd…` (2026-10-10); `origin/master is ahead by 1464 commit(s)`;
  the vendored `src/abi/v1/AROS` is at `10ff84d828` (2026-11-16).
- `src/toolchain-core-x86_64/bin` does not exist. No `vulkan_loader.library` or
  `vulkan_lavapipe.library` file of any size above 100k exists under `~/Work`.
- Its wiki article `upstream-aros-vulkan-hidd.md` ends at 2026-10-11 and does not mention the
  upstream `vulkan.library`.

# Decision

Owner: "Yes, port and wiki". The port is M3c, host only, `BOOTS GRANTED: 0`, prompt
`Docs/Development/dispatch/m3c_aros_vulkan_port_opencode_prompt.md`, to run after M3b is applied
(both edit the Makefile). Deltas D116 (classify the opened library, log `kind`), D117 (GIPA through
the SDK's `proto/vulkan.h`/`libvulkan.a`, with a disassembly proof of slot 30), D118 (Kitty opens
its own window, `VK_AROS_surface` + `vkCreateAROSSurfaceAROS`, `present_path` logged), D119 (the
two header sets in separate TUs), D120 (Makefile, AROS engine links only). The Vulkan4AROS path
stays as the fallback. The Dell run is the owner's, after review.
