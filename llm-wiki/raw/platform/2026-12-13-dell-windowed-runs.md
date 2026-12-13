# The Dell's runs of the ported engine: the guest's own logs (verbatim)

> Source: the Dell E6320 (agent `e6320`), through the live `dellvm` spike server; the engine is
> `build/aros/kitty` (the M3c-ported AROS build) run with `--windowed --frames 3 --spv RAM:spv`,
> `Stack 1048576`, its stdout redirected to the boot disk (`Arostest:`). Collected 2026-12-13.
> Also preserved at `build/m3a/dell-headless.log` and `build/m3a/dell-windowed-final.log`.
> Collected: 2026-12-13
> Published: 2026-12-13

## The headless run (the platform path without a window), rc=0

```
lp_num_threads set=0 getvar="0" getvar_rc=1
lp_threads=0 lp_threads_source=engine-default
stack_bytes=1048576
uptime_probe delta_us=100030
joy port=0 state=0x00000000
joy port=1 state=0x00000000
joy port=2 state=0x00000000
joy port=3 state=0x00000000
vk_loader="RAM:vulkan.library" v1.0 id="vulkan.library 1.0 (10.12.2026) Copyright (C) 2026 The AROS Development Team
" open_count=3
api=1.3 instance_extensions=0
debug_utils=0
tier=lavapipe
device="llvmpipe (LLVM 20.1.0, 256 bits)"
features10_true=0 features13_true=1
shaders=5 pipelines=5 pipeline_ms=21.770
lp_worker_tasks=0
room_tris=3168 kitty_tris=648 kitties=6
ticks=3 catchup_dropped=0 frames=3
elapsed_us=1141956
events_drained=0
validation_messages=0
vk_loader_open_count=3
RC=0
```

## The windowed run, first fixed attempt (rc=0, with the per-statement trace)

```
vk_loader="RAM:vulkan.library" v1.0 id="vulkan.library 1.0 (10.12.2026) Copyright (C) 2026 The AROS Development Team
" open_count=3
api=1.3 instance_extensions=2
instance_extension=VK_AROS_surface
instance_extension=VK_KHR_surface
debug_utils=0
tier=lavapipe
device="llvmpipe (LLVM 20.1.0, 256 bits)"
surface_create=begin w=320 h=256
wsi: intuition=opened
wsi: window=open
wsi: window=ok
wsi: gipa=ok
wsi: create=call
wsi: create=returned
surface_create=done result=0
surface=ok window_w=320 window_h=256
features10_true=0 features13_true=1
shaders=5 pipelines=5 pipeline_ms=7.105
swapchain_min=2 swapchain_max=8 swapchain_request=2 images=2
present_mode=IMMEDIATE swapchain_format=44 swapchain=320x256 images=2
lp_worker_tasks=0
room_tris=3168 kitty_tris=648 kitties=6
ticks=3 catchup_dropped=0 frames=3
elapsed_us=9207046
events_drained=0
validation_messages=0
surface_destroy=aros_surface
vk_loader_open_count=3
RC=0
```

## The final windowed run (the shipped logging), rc=0

```
lp_num_threads set=0 getvar="0" getvar_rc=1
lp_threads=0 lp_threads_source=engine-default
stack_bytes=1048576
uptime_probe delta_us=100031
joy port=0 state=0x00000000
joy port=1 state=0x00000000
joy port=2 state=0x00000000
joy port=3 state=0x00000000
vk_loader="RAM:vulkan.library" v1.0 id="vulkan.library 1.0 (10.12.2026) Copyright (C) 2026 The AROS Development Team
" open_count=2
api=1.3 instance_extensions=2
instance_extension=VK_AROS_surface
instance_extension=VK_KHR_surface
debug_utils=0
tier=lavapipe
device="llvmpipe (LLVM 20.1.0, 256 bits)"
surface_create=begin w=320 h=256
wsi: intuition=opened
surface_create=done result=0
surface=ok window_w=320 window_h=256
features10_true=0 features13_true=1
shaders=5 pipelines=5 pipeline_ms=21.836
swapchain_min=2 swapchain_max=8 swapchain_request=2 images=2
present_mode=IMMEDIATE swapchain_format=44 swapchain=320x256 images=2
lp_worker_tasks=0
room_tris=3168 kitty_tris=648 kitties=6
ticks=3 catchup_dropped=0 frames=3
elapsed_us=1232179
events_drained=0
validation_messages=0
surface_destroy=aros_surface
vk_loader_open_count=2
RC=0
```

## The failing trace (the second defect: the NULL intuition base)

The run before the fix stops between the two markers — the fault is inside
`OpenWindowTags`, whose SDK stub jumps through the NULL `IntuitionBase`:

```
surface_create=begin w=320 h=256
wsi: window=open
```
