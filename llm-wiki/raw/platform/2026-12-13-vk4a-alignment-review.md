# Vulkan4AROS alignment review: what the P-program changed and what it means for Kitty

> Source: read-only commands in the Kitty session on 2026-12-13 (`git log`/`git status`/
> `git show` in `~/Work/projects/Vulkan4Aros`, `~/Work/aros-up/AROS`, path checks, and the
> built-tree greps). The full document is `build/m3a/vk4a-review.md` in the Kitty repo.
> Collected: 2026-12-13
> Published: 2026-12-13

# Review: the Vulkan4AROS alignment, measured 2026-12-13

> Scope: what the Vulkan4AROS work since our M2b/M3a rounds (Dec 10–12) means
> for Kitty, and what would have to change here. Read-only on their tree
> (`~/Work/projects/Vulkan4Aros`, branch `t8-workgroup-size`, HEAD
> `e3e02306`) and on `~/Work/aros-up/AROS` (unchanged, `79f9976d5b`). Nothing in
> the Kitty tree was modified by this review — see §5 for why.

## 1. What Vulkan4AROS has done

Their decision record (`decisions/2026-12-10-comply-with-upstream-vulkan-library.md`)
makes AROS upstream's Vulkan stack the platform: applications use upstream
`vulkan.library` (`b75e6543c6`) through `libvulkan.a` / `<proto/vulkan.h>` and
upstream's WSI (`VK_KHR_surface`, `VK_AROS_surface`, `VK_KHR_swapchain`); their
`vulkan_loader.library`, its LVO layout (GIPA at slot 5 / base−40) and their WSI
retire once the replacement passes the gates; their rasterizer and SPIR-V VM
become a `vulkan.hidd` subclass (`hidd.vulkan.v4a`) whose only job is
`GetInstanceProcAddr` / `GetDeviceProcAddr`. The record also states the trap
that concern us directly: **"upstream slot 5 = `vkACreateSurface`"** — two
loaders with incompatible vector tables.

Progress measured today (their `git log`):

- **P0–P3 done**: audit 0/0; `hidd.vulkan.v4a` runs on a guest; `VK_DRIVER=<name>`
  selection; guest tests on upstream `vulkan.library` with parity on v4a and
  lavapipe; the ported lane runs on the Dell (26/26 AROS binaries pass the
  ET_REL + 0-unresolved-GLOBAL gate; the fleet sweep is 77/77 both modes).
- **P4 (retire the app-facing ABI) mid-flight**: slice 1 retired the stub loader
  and port scaffolding (Dec 11); **slice 3 (Dec 13, today) retired
  `vulkan_loader.library`**, the vendored stock loader, and the boundary host
  `vk_aros_loader.c`; their own plan says the driver's WSI is the last code
  retired (order 4 → 3 → 2 → 5).

## 2. What it means for each Kitty surface (measured)

### (a) The M2/M3a guest harness — immune, nothing to change

- The harness binaries (`t-sim`, `t-snapshot`, `t-input`, `t-level`,
  `kitty-hash`, and M3a's `t-flowfield`, `t-save`) open no Vulkan library. The
  owner's Dell run (`e37835d`) recorded H7 `pass=64 fails=0`.
- Our lane runner drives `scripts/spike_server.py`: **no commit has touched it
  since `8c07843d`** — the state our Dec-10/12 runs used — so the submit/ping
  answer formats `lane_run.sh` greps are unchanged. The Dec-12 "stale-reply fix
  in spike rpc" (`cd19bdb5`) touched `scripts/spike_control.py`, which we do not
  use.
- The lane CD is pinned (`l0025-diskless.iso`, sha256 recorded in the M2b
  report) and unchanged.

### (b) The game's AROS platform layer — on the retired ABI (the finding)

Three measured sites in `src/platform/aros/`:

1. `plat.cpp` (D37) opens `RAM:vulkan_loader.library`, then
   `vulkan_loader.library` — **the library slice 3 deleted**. On a guest without
   it, `OpenLibrary` fails.
2. `pl_vk_gipa` jumps through the vector at **handle − 40** ("the loader's
   proc-address entry"). Their decision record: upstream's vector is
   incompatible (slot 5 is `vkACreateSurface`), and their lane runner's comment
   says the same — "jump through LVO -40 of vulkan.library, which on upstream's
   library is not GIPA … a wild call on real hardware".
3. `aros_wsi.c`'s surface route (`arosCreateWindowSurfaceVia` →
   `vkCreateXcbSurfaceKHR` inside the loader) — the exact entry their slice 4b
   ported their `surface_probe` off.

Plus the compile-side coupling: `INC_WSI_AROS` compiles `aros_wsi.c` with
`-I$(VK4A)/src/vulkan/loader`, taking `aros_window_surface.h` **from their
tree** (their old-lane helper, last touched Dec 11). It is still present, so we
build — but a later slice could delete it and break `make aros` at compile time.

**New fact beyond the owner's M3c note:** the lane CD we already boot has
`/Libs` = 92 entries whose only Vulkan match is `vulkan.library` — it does **not**
carry `vulkan_loader.library`. So the game's lane path is not future-stale: it
is already unable to start on the image our lane boots from.

### (c) Our AROS cross-build — green, nothing to change

Measured today, after every Dec-11..13 commit in their tree:

```
make test         13 suites rc=0 (incl. t-flowfield, t-save)
make aros-m2      AROS-M2 PASS
make aros-m3a     AROS-M3A PASS
make aros         aros-gates: type=REL osabi=AROS abi=1 und=0 r12=0 (linked image 3; SDK glue exempt)
```

One stale detail, report-only: `ARO_CORE_INC`'s comment ("devices/ahi.h is
missing from the v1 SDK but present in the core-pc include tree") is doubly
obsolete — `devices/ahi.h` is present in the v1 lane's own SDK include **and**
in the aros-up SDK our builds actually use. The `-idirafter` is now a harmless
extra search path; removing it would change an existing rule's flags.

### (d) The gates' informational dependencies — intact

`src/abi-patches/v1/AROS_PIN` (read for the H7 stamp's `aros_pin=` field and the
corpus stamp) still exists; the ISO-MANIFEST pin (`79f9976d5b`) is unchanged.
D102 requires only `head` and `tree` to match, so nothing breaks. The P4
deletions since `909298d6` are the vendored `src/vulkan/loader/stock/*` headers
only — none of the paths our tree names.

## 3. Is the alignment far enough to release the M3c hold? Compile side: yes

All four enablers the owner's M3c rev 2 dispatch (D116–D120) needs are present
in the sysroot our `aros-env.sh` selects (`~/Work/aros-up/AROS`):

| Enabler | Measured |
|---|---|
| D117 GIPA via SDK stubs | `<proto/vulkan.h>`, `<inline/vulkan.h>`, `<clib/vulkan_protos.h>` all present |
| D117 slot evidence | the SDK's own `<defines/vulkan_LVO.h>` pins `LVOvkGetInstanceProcAddr 30` — the disassembly-grade confirmation of "upstream GIPA is slot 30"; slot 5 is `vkACreateSurface` |
| D118 our window + `VK_AROS_surface` | `<vulkan/vulkan_aros.h>` present with `vkCreateAROSSurfaceAROS` / `VK_AROS_surface` |
| D120 `libvulkan.a` | `libvulkan.a` + `libvulkan_rel.a` in the Developer lib directory |

The reference port to copy is theirs: `src/vulkan/test_upstream/aros_window_surface_upstream.c`
— the same three calls on the upstream route (open an Intuition window, then
`vkCreateAROSSurfaceAROS`), keeping `aros_window_surface.h`'s API so its callers
do not change.

The guest side is the other end of the hold and is the owner's call: their
retirement is mid-flight (slices 2/4/5 outstanding; their own condition is
"retired once the replacement passes the gates"), and which driver answers on
our lane (`lavapipe.hidd` vs `hidd.vulkan.v4a`) is upstream's choice through
the driver HIDDs, not ours.

## 4. The adaptation, per site (ready to dispatch)

| Site | Change |
|---|---|
| `plat.cpp` D37 | open `vulkan.library` only (drop `RAM:vulkan_loader.library` and the bare loader name), log its version/id string (D116) |
| `pl_vk_gipa` | resolve `vkGetInstanceProcAddr` through the SDK stubs (`<proto/vulkan.h>`), not a handle−40 jump; keep the slot-30 disassembly proof as evidence (D117) |
| `aros_wsi.c` | own Intuition window + `vkCreateAROSSurfaceAROS` (D118) — port from their `test_upstream` copy, vendored into our tree |
| `Makefile` `INC_WSI_AROS` | drop `-I$(VK4A)/src/vulkan/loader`; link `libvulkan.a` for the AROS engine (D119/D120) |
| `Makefile` `ARO_CORE_INC` | (optional) the ahi.h gap is closed upstream; the `-idirafter` can go |

## 5. What this review changed in the tree: nothing, and why

The standing M3a authorization (PHASE: M3a host only, `BOOTS GRANTED: 0`) writes
only the flowfield/save list, forbids editing `src/` outside it, and lists
`tests/aros/` and `Docs/` as DO NOT EDIT. The adaptation above needs
`src/platform/aros/` plus two Makefile lines — outside that list — so per the
prompt's stop rule it is reported here, not done. The owner's M3c rev 2 dispatch
already prescribes exactly this port; the measurements in §3 say its
compile-side prerequisites are met, and §2(b) says the guest side already
demands it.