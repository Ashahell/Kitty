# M3c rev 2: upstream vulkan.library only, on hold for the Vulkan4AROS alignment

> Source: the owner's messages and the Vulkan4AROS working tree, Kitty session, 2026-12-10
> Collected: 2026-12-10
> Published: 2026-12-10

Owner: "hold on. our vulkan4aros project is in the process of aligning with AROS upstream".

Read in the Vulkan4AROS working tree (uncommitted at the time):
`decisions/2026-12-10-comply-with-upstream-vulkan-library.md` and
`docs/superpowers/specs/2026-12-10-comply-with-upstream-vulkan-library-design.md`. The decision:
"AROS upstream's Vulkan stack is the platform. Applications use upstream `vulkan.library`
(`b75e6543c6`, 2026-11-14) through `libvulkan.a` / `<proto/vulkan.h>`". The project's
`vulkan_loader.library`, its "GIPA at slot 5 / base−40" layout and its WSI are retired once the
replacement passes the gates; its rasterizer and SPIR-V VM become a `vulkan.hidd` subclass
(`hidd.vulkan.v4a`). The spec's phase P4: "Kitty's fallback switches to "upstream library + our
driver"".

Owner: "Yes, rewrite and hold". The M3c prompt was rewritten (rev 2): D116 opens only
`vulkan.library` and logs its version and id string; D117 GIPA through the SDK stubs with the
slot-30 disassembly proof; D118 Kitty's own window and `VK_AROS_surface`; D119 removes the
Vulkan4AROS loader from Kitty (no `aros_window_surface.h`, `vulkan_loader`, `- 40` slot, and
`INC_WSI_AROS` out of `$(VK4A)/src/vulkan/loader`); D120 links `libvulkan.a` into the AROS engine.
Which driver runs is upstream's choice. The prompt is marked ON HOLD until the owner says the
alignment is far enough along; its HEAD pins are filled at dispatch.
