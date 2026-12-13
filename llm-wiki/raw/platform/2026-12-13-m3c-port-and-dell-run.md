# M3c: the AROS platform port to upstream vulkan.library, and the two defects the Dell run found

> Source: the Kitty session's round document `build/m3a/vk4a-adaptation.md` (written 2026-12-13;
> the AROS builds, the gate runs and the Dell guest runs are its evidence) plus the Dell guest logs.
> Collected: 2026-12-13
> Published: 2026-12-13

# M3c adaptation — the AROS platform layer on upstream's vulkan.library

> Date: 2026-12-13. Scope: the port the Vulkan4AROS alignment demands (their
> decision `2026-12-10-comply-with-upstream-vulkan-library`, P4 slices 1-3
> measured in `build/m3a/vk4a-review.md`), executed under the owner's "do what
> needs to be done" with the standing rules: git read-only, `aros-env.sh`
> sourced for every AROS build, no guest (`BOOTS GRANTED: 0`), everything
> outside the four touched files written under `build/m3a/`.

## 1. What changed (four files)

| File | Change |
|---|---|
| `src/platform/aros/aros_wsi.h` | **new** — our own boundary header (D118): the `cf_aros_*` trio's new signatures, `cf_aros_gipa`, the window-walk helpers, and the `VulkanBase` declaration |
| `src/platform/aros/aros_wsi.c` | rewritten — the surface path is our own Intuition window + `VK_AROS_surface` (`vkCreateAROSSurfaceAROS`, resolved through GIPA), `VulkanBase` is defined **here** (so the engine's own `OpenLibrary` stays the only open), and `cf_aros_gipa` bootstraps through the SDK's inline stub |
| `src/platform/aros/plat.cpp` | D116: opens `vulkan.library` only (the two RAM:/bare loader names are gone) and logs version/revision/id string; D117: `pl_vk_gipa` calls `cf_aros_gipa` instead of reading a private vector at handle−40; the three WSI call sites pass GIPA instead of the raw library handle; the border probe is gone from surface creation (the drawing size is the inner size on the new route) |
| `Makefile` | `INC_WSI_AROS` loses `-I$(VK4A)/src/vulkan/loader` (D119 — their retired helper header) and gains `-D__INLINE_VULKAN_STACKCALL__` so the SDK's inline stub compiles in the C TU |

## 2. The route, and why each choice

**GIPA (D117).** The SDK's own inline stub: `aros_wsi.c` includes
`<proto/vulkan.h>` with `__INLINE_VULKAN_STACKCALL__` and its `vkGetInstanceProcAddr`
reads `__VulkanBaseA[-30]` — the SDK's declared `LVOvkGetInstanceProcAddr 30`
(`<defines/vulkan_LVO.h>; slot 5 in the same header is `vkACreateSurface`,
the incompatibility their decision record names). The disassembly from the
clean build:

```
0000000000000000 <cf_aros_gipa>:
   0: movabs 0x0,%rax          <- VulkanBase (ET_REL load-time relocation)
  14: mov    -0xf0(%rax),%rax  <- LVO 30: 30 pointers x 8 bytes = 0xf0
  1d: jmpq   *%rax             <- tail-call GIPA(0, "vkGetInstanceProcAddr")
```

The route is compiled in C, not C++, for one measured reason: the header's
vector read assigns `APTR` to a function pointer, which C++ rejects — and the
C++ fallback (the external `clib` prototype) forces `libvulkan.a` into the
link, whose `vulkan_autoinit.o` **opens vulkan.library at startup and defines
`VulkanBase` itself**: that would take the engine's own open, the D37
loader-failure path and its `--plant-loader-fail` diagnostic with it. The
import library is therefore not linked; the vector is read exactly once, at the
SDK's slot, in the SDK's stub, from the base this engine opens.

**Surface (D118).** `cf_aros_create_surface` opens the Intuition window
(`WA_InnerWidth/Height` = the 320x256 drawing area, so the surface's extent is
exactly that and the old border arithmetic on the C++ side is gone) and takes
its surface from `vkCreateAROSSurfaceAROS`, resolved through the GIPA the
platform hands it. Poll and destroy drain IDCMP and call
`vkDestroySurfaceKHR` + `CloseWindow` on the registered slot. The window-walk
helpers the present path uses (`find_titled_window`, `close_titled_windows`)
are carried over byte-for-byte, including the `volatile` spills that keep
values out of the reserved `%r12`.

**Loader (D116).** `pl_init` opens `RAM:vulkan.library`, then
`vulkan.library`, sets `VulkanBase`, and logs
`vk_loader="vulkan.library" v<major>.<minor> id="<lib_IdString>" open_count=<n>`
— the library is never closed while the process runs (C12).

## 3. Evidence

```
make aros         aros-gates: type=REL osabi=AROS abi=1 und=0 r12=0 (linked image 3; SDK glue exempt)
make aros-debug   aros-gates: type=REL osabi=AROS abi=1 und=0 r12=0 (linked image 3; SDK glue exempt)
make aros-m2      AROS-M2 PASS
make aros-m3a     AROS-M3A PASS
```

(both after `rm -rf build/aros build/aros-debug build/aros-m3a`, so no stale
object masks the result.) Host-side, nothing the port touches: `make test`
13 suites rc 0 (t-flowfield, t-save included), `make test-ubsan` rc 0,
`kitty-lint src` rc 0, `tests/rooms/check.sh` `ROOMS PASS`.

## 4. The M3a gate suite, re-run after the adaptation

```
GATE S0.pin FAIL GATE S0.pin FAIL head=4cf223aa59b8e1b6ca84a362d63c049dd143fb72 pin=9c70df2
GATE S-host PASS GATE S-host PASS every suite rc=0 (13 suites, the two new ones included)
GATE S-ubsan PASS GATE S-ubsan PASS make test-ubsan rc=0 (t-flowfield and t-save both run)
GATE S-lint PASS GATE S-lint PASS kitty-lint src rc=0
GATE S-rooms PASS ROOMS PASS
GATE S-hash PASS GATE S-hash PASS hash lines and corpus byte-identical to 9c70df2; sizeof(World)=10296
GATE S-ff PASS GATE S-ff PASS t-flowfield rc=0 fails=0 with 4 HASH lines in case order
GATE S-ff.canfail PASS CENSUS ff.canfail proved=5 planted=5
GATE S-save PASS GATE S-save PASS t-save rc=0 fails=0
GATE S-save.canfail PASS CENSUS save.canfail proved=5 planted=5
GATE S-aros-m3a PASS GATE S-aros-m3a PASS AROS-M3A PASS (2 aros-gates lines at und=0 r12=0; compile and link only, no guest)
CENSUS chain ok gates=11 pass=10 fails=1 blocked=0
```

The FAIL is the pin gate, and its cause is not this port: the M3a round's
script 0 pins `9c70df2`, and the owner has since committed that round
(`4e75ff2`) plus wiki commits, so `HEAD` is `4cf223a`. The round's own final
census is preserved untouched at `build/m3a/census.m3a-final.txt`
(`gates=11 pass=11 fails=0 blocked=0`).

## 5. The can-fail scripts, re-pinned to the committed sources

The owner's M3a commit reworked the modules' internals (`ff_validate`, a
count-honouring `ff_cache_add`, a `SV_A/SV_B` pick, the refusal path), and
trimmed some refusal cases from `tests/t-save.cpp` — so the plant scripts'
patches and needles no longer matched. Both were rewritten against the
committed sources; a patch that fails to apply is now a gate FAIL instead of a
silent "passed". The `t-save` plant no longer links `plat.o` (the committed
test carries its own tiny file layer — linking the platform duplicated
`pl_read_file`/`pl_write_file`/`plat_free`), and the `t-flowfield` plant links
`solve.o` (the test reads its rooms through `room_compile_file`). The
refusal-per-line cases the owner's edit trimmed have no case left to prove, so
they have no plant (5 proved each, not the previous 5+7).

## 6. What was not done, and what needs a guest

- Nothing ran on a guest: the AROS side is compile-and-link evidence plus the
  D117 disassembly. The runtime proof (the game opening `vulkan.library`,
  logging its version, creating a `VK_AROS_surface`, and presenting) needs a
  lane boot, which `BOOTS GRANTED: 0` withholds; the M2 harness is unaffected
  either way (it opens no Vulkan library).
- The D37 `--plant-loader-fail` diagnostic keeps its meaning by construction
  (it still skips this engine's only opens and falls through to the real
  failure path), but its runtime behaviour is not measured here for the same
  reason.
- `ARO_CORE_INC`'s `-idirafter` and its now-doubly-stale comment (the ahi.h
  gap is closed in both SDKs) are left alone: removing a search path from an
  existing rule is a change this port does not need.
- No commit: the four files stay uncommitted for the owner's review
  (`git status`: ` M Makefile`, ` M src/platform/aros/aros_wsi.c`,
  ` M src/platform/aros/plat.cpp`, `?? src/platform/aros/aros_wsi.h`).
---

# Part 2 — the Dell run: two real defects found in the M3c port and fixed

> 2026-12-13. Lane: the Dell E6320 (`agent e6320`, Kickstart 51.51), served by
> the live `dellvm` spike server. The test: `build/aros/kitty --windowed
> --frames 3 --spv RAM:spv`, delivered to the Dell's `RAM:` with the log
> redirected to the boot disk `Arostest:` (a RAM: log cannot be read while the
> crashed task holds it; a disk log survives).

## The two defects

**1. The instance extensions named the retired loader's surface extension.**
`pl_wsi_instance_extensions` requested `VK_KHR_surface` — the Vulkan4AROS
loader's name. AROS upstream makes a surface through the `VK_AROS_surface`
*instance* extension (`vulkan/vulkan_aros.h`: "the form ported code expects"),
and the shared renderer queries it through the VK_KHR_surface functions. The
engine logged the device and then died **inside the loader** (a kernel alert):
`vkCreateAROSSurfaceAROS` on an instance without VK_AROS_surface enabled.

**2. `intuition.library` is opened lazily (D25), so the base was NULL.**
`pl_init` never opens it (the window walk does, on demand); `IntuitionBase`
was still NULL when `cf_aros_create_surface` called `OpenWindowTags`, so the
SDK stub jumped through a NULL vector — the wild call the kernel alert showed.
Found with per-statement markers written through `Output()+Write` (which ride
the run's redirect) after `PutStr` turned out to bypass it: the log stopped
between `wsi: window=open` and `wsi: window=ok`. The fix opens the library
exactly as `find_titled_window` does.

Both fixes are in `src/platform/aros/plat.cpp` (both surface extensions) and
`src/platform/aros/aros_wsi.c` (the lazy `intuition.library` open, plus an
event line `wsi: intuition=opened` when it happens).

## The evidence (the Dell's own log, `build/m3a/dell-windowed-final.log`)

```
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
```

`rc=0` from the exec, three frames presented. The M3c port (D116/D117/D118)
runs end-to-end on the Dell against upstream's `vulkan.library` v1.0 + lavapipe.

Also preserved: `build/m3a/dell-headless.log` (the headless run: the same
platform path without a window, `RC=0`) and
`build/m3a/dell-windowed-traced.log` (the run that proved the intuition fix,
with the per-statement markers).

## Lane operations notes (for the owner)

- A crashed guest task holds every file it has open, so its log is unreadable
  until the task dies: redirect the run's log to a *disk* path (`Arostest:`),
  not RAM:, or a reboot loses it (one log was lost that way).
- Each crash leaves a suspended task and a queued "Software Failure!"
  requester; after several, ATCPBIN's execs start returning rc=None. A reboot
  through the requester's "Reboot" button (the agent's UI injection) clears
  them, and ATCPBIN comes back by itself.
- AROS's alert requester is `More...|Suspend|Reboot|Power off`; the first
  click on "More..." expands the dump, and the buttons' positions move with
  the active requester — measure them from a capture each time.
- The malformed `--ui-click 885,458` (the button argument is `l|r|m[,X,Y]`)
  poisoned the job queue until it was quarantined; a click that appears to do
  nothing is usually a wrong coordinate, not an unclickable button.

## Gate state after the fixes

`build/m3a/run_all.sh`: `gates=11 pass=10 fails=1 blocked=0` — the single FAIL is `S0.pin` (`head=4cf223a… pin=9c70df2`):
the owner committed the M3a round plus wiki commits, so HEAD moved past this
round's pin. `make aros` gates `type=REL osabi=AROS abi=1 und=0 r12=0 (linked
image 3; SDK glue exempt)`; `make aros-m2` AROS-M2 PASS; the host gates
(`make test` 13 suites, ubsan, lint, rooms, S-hash) all unchanged.

## The owner's direction (the messages that drove this round)

Verbatim, from the owner in this session:

- "We've done a lot of work in vulkan4aros, review and adapt to that work"
- "do waht needs to be done. same rules"  [sic — "do what needs to be done"]
- "test it on the Dell"
- "There's a software failure on the Dell. investigate and fix. same rules"
- "ingest recent progress and findings in to the llm-wiki. commit. use all relevant skills"

The owner released the M3c hold ("do what needs to be done") after the review measured that
Vulkan4AROS had retired `vulkan_loader.library` and already ran its ported lane on the Dell.
