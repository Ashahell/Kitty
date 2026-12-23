# AROS platform facts the engine depends on

> Sources: M0b dispatch prompt, 2026-11-01; Vulkan4Aros source checks, 2026-10-30; Engine design rev 5, 2026-10-30; Engine design sources rev 5, 2026-10-30; Engine design rev 2 critique, 2026-10-29; M0b.13 critique, 2026-11-09; M0b.14 dispatch prompt, 2026-11-09; M0b.16–M0b.18 critiques, 2026-11-10; M0b.19 critique, 2026-11-11; M0b.20 and M0b.21 critiques, 2026-11-12; The AROS v1 cross-toolchain is on this host, 2026-12-09; M2a review and EventSink fix, 2026-12-10; Lane l0025 gone and AROS updated, 2026-12-10; AROS 79f9976d5b built, 2026-12-10; AROS kernel __cli fix, 2026-12-10; Vulkan4AROS alignment review, 2026-12-13; M3c port and the Dell run, 2026-12-13; gcc 16.2.0 and the Vulkan4AROS sync, 2026-12-23; gcc 16 build and rooms on the Dell, 2026-12-23
> Raw: [M0b prompt](../../raw/dispatch/2026-11-01-m0b-aros-prompt.md); [VK source checks](../../raw/platform/2026-10-30-vulkan4aros-source-checks.md); [Engine design rev 5](../../raw/engine-design/2026-10-30-engine-design-rev5.md); [Sources rev 5](../../raw/engine-design/2026-10-30-engine-design-sources-rev5.md); [Rev 2 critique](../../raw/reviews/2026-10-29-engine-design-rev2-critique.md); [Rev 3 critique](../../raw/reviews/2026-10-29-engine-design-rev3-critique.md); [M0b.13 critique](../../raw/reviews/2026-11-09-m0b13-aros-critique.md); [M0b.14 prompt](../../raw/dispatch/2026-11-09-m0b14-aros-guest-prompt.md); [M0b.16 critique](../../raw/reviews/2026-11-10-m0b16-aros-critique.md); [M0b.17 critique](../../raw/reviews/2026-11-10-m0b17-aros-critique.md); [M0b.18 critique](../../raw/reviews/2026-11-10-m0b18-aros-critique.md); [M0b.19 critique](../../raw/reviews/2026-11-11-m0b19-aros-critique.md); [M0b.20 critique](../../raw/reviews/2026-11-12-m0b20-aros-critique.md); [M0b.21 critique](../../raw/reviews/2026-11-12-m0b21-aros-critique.md); [The AROS v1 cross-toolchain is on this host](../../raw/process/2026-12-09-aros-v1-toolchain-located-2.md); [M2a review and EventSink fix](../../raw/reviews/2026-12-10-m2a-review-eventsink-fix.md); [l0025 gone, AROS updated](../../raw/platform/2026-12-10-l0025-gone-aros-upstream-update.md); [AROS 79f9976d5b built](../../raw/platform/2026-12-10-aros-79f9976d5b-build-and-lane-cd.md); [AROS kernel __cli fix](../../raw/platform/2026-12-10-aros-kernel-cli-fix-lane-boots.md); [Vulkan4AROS alignment review](../../raw/platform/2026-12-13-vk4a-alignment-review.md); [M3c port and the Dell run](../../raw/platform/2026-12-13-m3c-port-and-dell-run.md); [the Dell's guest logs](../../raw/platform/2026-12-13-dell-windowed-runs.md); [gcc 16.2.0 and the Vulkan4AROS sync](../../raw/platform/2026-12-23-gcc16-and-vulkan4aros-sync.md); [gcc 16 build and rooms on the Dell](../../raw/reviews/2026-12-23-gcc16-build-and-rooms-on-the-dell.md)
> Updated: 2026-12-23

## Overview

These are the platform facts checked against the Vulkan4Aros tree (read-only) during the engine-design reviews. Facts derived from code are marked "inferred". Runtime behaviour stays **UNVERIFIED** until an M0 boot probe, because no boots were run during design.

## Facts checked in source

| Fact | Evidence |
|---|---|
| The loader adds `VK_KHR_surface`/`VK_KHR_xcb_surface` only when the ICD advertises them. Appending them unconditionally made NVK fail with `rc=-7 (VK_ERROR_EXTENSION_NOT_PRESENT)` | `vk_aros_loader.c:415`–`:424` (`boundary_r7_create_instance`, `:406`) |
| `AHI_DEFAULT_UNIT` is `(0U)` and `AHI_NO_UNIT` is `(255U)`; `io_Unit` is NULL for `AHI_NO_UNIT`; `CMD_WRITE` dereferences `io_Unit->unit_MsgPort` | `ahi.h:354-355`, `device.c:331-332`, `devcommands.c:109` |
| `Rename` onto an existing name: `ERROR_OBJECT_EXISTS` is raised in the FAT and AFS handlers, not in `rom/dos/rename.c` | `fat/ops.c:574`, `afs/filehandles2.c:503` |
| `PT-AHIPlay.s` (Protracker V2.3A playroutine adapted for `ahi.device`) splits speed and tempo at 32 and computes pitch from `#3546895` | `PT-AHIPlay.s:1202-1203`, `:354-356`, `:414-415` |
| `vkpal_setenv` calls `SetVar(..., GVF_LOCAL_ONLY)`; posixc builds `environ` from `GVF_LOCAL_ONLY` variables | [S84]: `vkpal_aros.c:720-726`, `__env.c:208-222` |

## v1 lane facts measured for M0b (2026-11-01)

| Fact | Value |
|---|---|
| Toolchain | The v1 lane is clang 20.1.0 (`AROS_TOOLCHAIN_FAMILY=llvm`), target flags `--target=x86_64-unknown-aros -mcmodel=large -mno-red-zone`. A v11-gcc binary dies on the v1 guest. clang rejects `-ffixed-r12`. |
| Link | The plain clang driver (no `-nostartfiles`, no manual stamp) produces `Type: REL`, `OS/ABI: AROS`, `ABI Version: 1`, 0 undefined GLOBAL, no `.got` section. Every shared Kitty TU cross-compiles with 0 warnings. |
| GIPA | The engine's static `vkGetInstanceProcAddr` (`src/render/vk_ctx.cpp:28`) is the one non-platform undefined symbol on AROS; GIPA must come from the loader base at `-40`. |
| SDK gaps | The v1 SDK has no `devices/ahi.h` and no `liblowlevel.a`; `ReadJoyPort` still links through the proto inline. |
| WSI | `arosCreateWindowSurfaceVia` (LVO 64), `arosPollWindowEventsVia` (LVO 72, 0 = close), `arosDestroyWindowSurfaceVia` (LVO 80). The library opens the window and calls `vkCreateXcbSurfaceKHR` itself. The header is C-only. |

> **Status: Outdated** (2026-12-13)
> The GIPA and WSI rows above describe the Vulkan4AROS `vulkan_loader.library` layout. That
> library is retired (Vulkan4AROS deleted it on 2026-12-13, commit `e3e02306`) and Kitty no longer
> uses it: since the M3c port the engine reaches `vkGetInstanceProcAddr` through the SDK's own
> stub (upstream slot 30, `mov -0xf0(%rax),%rax` in `cf_aros_gipa`) and makes its surface from its
> own Intuition window via `VK_AROS_surface`. The v1-lane facts stay as the historical record of
> that tree; see [Upstream AROS Vulkan and the M3c port](upstream-aros-vulkan.md).
| Clock | `timer.device` `GetUpTime` (timer LVO 12) is built for pc and used by the shipping PAL (`vkpal_aros.c:1020`); the `TR_GETSYSTIME` command is not implemented on pc. |
| Stack | AROS startup has no `__stack` cookie; the Shell's `Stack` command sets it. |
| r12 pattern | `llvm-objdump` prints the move as `movq\t%rax, %r12`. The pattern `mov[[:space:]]*%rax,%r12` (`build_deqp_vk.sh:74`) never matches it: a planted move counts 0 with it and 1 with `movq?[[:space:]]+%rax,[[:space:]]*%r12`. |

## Rules carried from the Vulkan4Aros records

- **Pacing:** never call `WaitTOF()`, which hangs forever on headless QEMU; pace with `timer.device` `UNIT_MICROHZ` (C13).

> **Status: Disputed** (2026-11-01)
> Design C14 says pc-x86-64 AROS has no clock API, so the only time units are `Delay()` ticks and `timer.device` wakeups. The M0b check found `GetUpTime` built for pc and used by the shipping PAL; only the `TR_GETSYSTIME` command is missing. Whether `GetUpTime` advances correctly on the guest is UNVERIFIED until the M0b timer probe runs.

- **Library lifetime:** open the Vulkan loader once and keep it resident. Never `Avail FLUSH`; deploy a fix by rebooting (C12/C24).
- **Toolchain:** cross-compile against the ABI-patched v1 SDK and gate on an r12 count of 0 (C05), using a pattern that matches `llvm-objdump` output (table above). Never strip beyond `--strip-debug`, and use `-fno-pic -fno-pie` on app binaries (C25).
- **Windowing:** the loader library owns the one AROS window; SDL2 must not open a second one (C08).

> **Status: Outdated** (2026-11-01)
> The design names `vkCreateArosSurfaceKHR` / `vkPollArosEventsKHR` as the window entry points. They are retired; the current API is the LVO 64/72/80 set in the table above.

- **NVK:** lane-only today. Its present path has never been exercised on the lane, so H8 stays BLOCKED until it is.

## Lane l0025 guest flake: the `Assign` listing (2026-11-09)

- A bare `Assign` redirected to a file faulted the guest on two boots: M0b.6 (`serial-20261102-2244.log`) and M0b.13 boot 2 (`serial-20261109-1828.log:360`). Both: `core_IRQHandle(14)`, `ERR=00000005`, `CR2=0000000000000088`, `IP=0000000001bf8d25`.
- The other six prelude boots on l0025 ran it clean. The IP is not symbolized; neither the Vulkan4Aros nor the ReIncarnation wiki names it.
- Kitty's runner sends it last from M0b.14 on, so a fault there costs only S15b.wiring.
- **The held listing later hung, rather than faulted,** on M0b.17 boot 1, M0b.18 boot 2 and M0b.21 boot 2: the runner exits 11 (`guest agent wedged at the Assign listing`). The M0b.18 review names `NameFromLock` walking `DRIVERS:`'s freed lock as a credible suspect; this is unproven.

## Lane l0025: `DRIVERS:` left on a freed lock (M0b.16–M0b.18)

- **The AROS bug.** `rom/dos/cliinit.c:644-647` locks `DEVS:Drivers` once and passes that one lock to both `AssignLock("DRIVERS", lock)` and `AssignAdd("LIBS", lock)`. The prelude's `Assign LIBS: DH1:Libs` replaces `LIBS:` and unlocks every old element, so `DRIVERS:` points at a reused, freed lock.
- **Confirmed directly in M0b.18:** `ahi_drivers hidd_lock=0 hidd_err=205`, with `dir=` different every time. 205 is `ERROR_OBJECT_NOT_FOUND`.
- **Consequence:** `hdaudio.audio`'s `OpenLibrary("DRIVERS:hdaudio.hidd", 0)` fails, the HDA mode is dropped, and AHI falls back to VOID.
- **Workaround (D86):** LDDemon finds a resident library by its bare name before it loads anything (`lddemon.c:360, 434`). The game opens `SYS:Devs/Drivers/hdaudio.hidd` first and holds it, which gives `ahi_best id=0x3e0001`.
- **Not possible:** any prelude line that replaces or removes the shared lock (re-pointing `DRIVERS:`, `REMOVE`, `PATH`), since those free it a second time.

## `PREPEND` inserts in second place (M0b.17)

- `AssignAddToList(…, 0)` in `rom/dos/assignaddtolist.c` advances once on a non-empty list, so `Assign LIBS: DH1:Libs PREPEND` gave `LIBS AROS:Libs + AROS:Devs/Drivers + L25DATA:Libs + AROS:Classes`.
- `DH1:Libs` came out third, and the Vulkan loader didn't open (both boots exited 8). D84 was withdrawn.

## Guest clock against the host

- The guest timer runs about 3 % slow against the host (1800 s against 1857 s, M0b.20 soak). Measured in the device's clock, a 20 ms tick lasts about 20.6 ms.

## Where the v1 cross-toolchain actually lives (2026-12-09)

- The gnu-family v1 toolchain is in the **Opencode build tree**:
  `/home/miller/Work/Opencode/build/sdk/tools/crosstools` — `x86_64-aros-gcc`/`g++` **10.5.0**,
  plus `collect-aros` and the full binutils. Its default sysroot is the v1 AROS tree's own
  build output, `~/Work/projects/Vulkan4Aros/src/abi/v1/AROS/bin/pc-x86_64/AROS/Developer`.
- `scripts/aros_build_env.sh` with `AROS_ABI=v1` still exports the *provisioned* path
  `src/abi/v1/toolchain-core-x86_64/…`, which does not exist; a consumer points
  `AROS_TOOLCHAIN`/`AROS_CXX`/`AROS_CC` at the Opencode crosstools explicitly. The v11 default
  `src/toolchain-core-x86_64` has binutils but no gcc.
- The v1 SDK does not appear at `$(VK4A)/src/abi/v1/sdk/Developer/include` (the Makefile's
  `aros-precheck` realpath compare), so a full `make aros` still needs the lane's `sdk`
  provisioning stage; writing the symlinks here is forbidden by the read-only rule on the
  `src/abi/v1/AROS*` tree.
- Verified with it: M1's four new modules cross-compile with 0 warnings, link through the
  plain driver, and pass the ELF gate (`REL`/`AROS`/`1`, 0 UND GLOBAL), all r12-clean. See
  [M1 implementation status](../process/m1-implementation.md).

> **Status: Outdated** (2026-12-09)
> The toolchain table above (and the M0b prompt's facts table) describes the v1 lane as clang
> 20.1.0 with `--target=x86_64-unknown-aros`. The lane runner provided that toolchain in its
> own environment; on this host the available v1 compiler is the gcc 10.5.0 crosstools above.
> Both produce `Type: REL` / `OS/ABI: AROS` / `ABI Version: 1`; the flag sets differ
> (`-ffixed-r12` is gnu-only, and the r12 print differs between objdump and llvm-objdump, as
> the table's last row already records).

## `make aros` on lane l0025 (2026-12-10)

> **Status: Outdated** (2026-12-10)
> The section above says `make aros` still needs the lane's `sdk` provisioning. The owner
> provisioned it on 2026-12-10, and `make aros` passes (below).

- **No gcc-16 here.** A whole-disk search found two AROS C++ compilers, both
  `x86_64-aros-g++ (GCC) 10.5.0`: the Opencode crosstools and Vulkan4AROS's
  `src/abi/v1/AROS/bin/linux-x86_64/tools/crosstools`. gcc-16 is the v11 (deadwood2) ABI, so it
  is the wrong compiler for lane l0025 anyway.
- **SDK symlink.** `src/abi/v1/sdk/Developer -> ../AROS/bin/pc-x86_64/AROS/Developer` in
  Vulkan4AROS (gitignored) satisfies `aros-precheck`. `AROS_ABI_EXPECT_MAJOR` must be exported
  as 1: Vulkan4AROS's `src/abi/v1/ABI` reads -1. The variables are in
  `Docs/Development/aros-env.sh`.
- **`Input` is taken.** AROS `<proto/dos.h>` declares a function `Input()`, which hides a bare
  C++ type named `Input`; use the elaborated `struct Input`.
- **The SDK glue carries 3 stale r12 sites** (CallHook, ___showerror, DupFH). The r12 gate
  counts the link's own objects; the image total is printed and exempt:
  `aros-gates: type=REL osabi=AROS abi=1 und=0 r12=0 (linked image 3; SDK glue exempt)`.

> **Status: Outdated** (2026-12-23)
> "No gcc-16 here" and "gcc-16 is the v11 (deadwood2) ABI" no longer hold: Kitty builds with gcc 16.2.0
> for ABIv1 (next section).

## gcc 16.2.0, and ABIv1 only (2026-12-23)

- **Compiler:** `Docs/Development/aros-env.sh` takes gcc 16.2.0 and its matching ABIv1 SDK from
  Vulkan4AROS (`src/abi/v1/toolchain-core-x86_64`, `src/abi/v1/sdk/Developer/include`). The compiler
  version does not decide the ABI: the link is still `type=REL osabi=AROS abi=1`, `und=0 r12=0`.
- **Checked:** all 9 gates pass; the stack need is 63664 of 262144 bytes. It ran on the Dell on
  2026-12-23, and its hashes equal Linux ([record](../../raw/reviews/2026-12-23-gcc16-build-and-rooms-on-the-dell.md)).
- **Fallback:** gcc 10.5.0 with `79f9976d5b` still builds; set `AROS_TREE=$HOME/Work/aros-up/AROS`
  before sourcing the file.
- **Target:** ABIv11 is no longer a target for any AROS project (owner decision, 2026-12-22). It stops
  as a full system release; its programs run on ABIv1 through the "Eleven" add-on, which is not meant
  for drivers. The Dell E6320 runs ABIv1.
- `aros-env.sh` is not in git; the
  [record](../../raw/platform/2026-12-23-gcc16-and-vulkan4aros-sync.md) describes the change.

## Lane l0025 is gone; a diskless lane on upstream AROS (2026-12-10)

- **The disks are gone.** `~/Work/vms` (with `aros_l0025_dh0.img` and `aros_l0025_dh1.img`)
  no longer exists on this host, and no copy was found on the mounted drives, in snapper or on
  GitHub. The launcher `lane_l0025_boot.sh` is only on Vulkan4AROS `origin/master`.
- **No lane rebuild.** Kitty's M2 harness runs from `RAM:kitty`, so M2b boots a Live CD with
  no disks: `~/Work/lanes/l0025/diskless/boot.sh` (master's launcher, one IDE CD, same unit,
  monitor 4479 and ports) and an ISO remastered with the agent (`S/User-Startup` starts
  `CD0:ATCPBIN agent 10.0.2.2 9099`).
- **AROS moves to upstream `79f9976d5b`** in `~/Work/aros-up/AROS`, 381 commits past the old
  tree's `10ff84d828`, for fixes such as posixc's exit-time faults and dos closing a process's
  streams at exit. Same compiler (gcc 10.5.0, binutils 2.32). Upstream's catalogs are git
  submodules: without `git submodule update --init --recursive` the build stops in
  `rom/security` (`'MSG_BADENTRY_PASSWD' undeclared`).
- **Built.** `make` and `make distfiles` finish on `79f9976d5b` (Live ISO 705445888 bytes).
  The lane CD is not a remaster: `xorriso -boot_image any replay` failed with `Premature end of
  input`, so `make_iso.sh` runs the tree's `grub-mkrescue` on the system tree plus the overlay
  (`lane_iso sha256=221c0fc2…`, `ISO-MANIFEST.txt`).
- **Kitty builds on it.** `aros-env.sh` picks the tree with `AROS_TREE`; `aros-precheck` follows it
  since `8dd6a85` (SDK and compiler must come from that tree). `make aros-m2`: five times `r12=0`,
  `AROS-M2 PASS`; `make aros` passes. The stale `-idirafter` into the `core-pc-x86_64` build
  was removed on 2026-12-22; `make aros` and `make aros-debug` still pass (gates r12=0, ABI 1).

## The kernel's undefined `__cli`; the lane CD boots (2026-12-10)

- **Every boot of the `79f9976d5b` build halted** in `bootstrap_halt` (`EIP=0030ca11`, no serial
  output), the stock upstream ISO too. With `debug=serial`: `[ELF Loader] Undefined symbol
  '__cli'`, `Failed to load the kickstart`.
- **Cause, as far as known:** `arch/x86_64-pc/kernel/kernel_debug.c:25` calls `__cli()`, a macro
  from `arch/all-pc/kernel/kernel_debug.h:32`, but gcc sees it as an implicit function, so the
  kernel object carries `U __cli`. The old v1 tree and the SMP variant have the same `U __cli`.
  Why the macro is not visible is not established.
- **Local fix** in `~/Work/aros-up/AROS` (uncommitted, not sent upstream): `kernel_debug.c`
  defines `__cli()` itself when it is not defined. The kickstart then loads.
- **AROSTCP 5.5x loads its modules** (`netconfig.atcp`, …) from the `Libs` directory next to its
  `C` directory. The lane's `NETUP` now copies `Libs` to `RAM:net/Libs` as well as `C`.
- **Result:** lane CD `cfa57788…`; an owner test boot outside the lane brought `net0` up at
  `10.0.2.15` and the agent connected to the host server on 9099.

## UNVERIFIED (each with its M0 probe)

- Whether lavapipe in the same process reads a process-local `LP_NUM_THREADS`. The probe logs the `GetVar` result and lavapipe's worker-thread count.
- AHI device-API xrun behaviour, and chains deeper than the documented pair. Settled by an xrun probe at 960-frame passes.

> **Status: Outdated** (2026-11-12)
> Settled on the lane: chains deeper than two never start (M0b.18), and two 40 ms requests give no xruns (M0b.21). See [Audio](../engine/audio.md).
- `lowlevel.library ReadJoyPort` availability and port numbers on pc-x86-64. Settled by probing all 4 ports.
- `locale.library` runtime catalogs on x86-64. Settled by a boot probe at M3.

> **Status: Outdated** (2026-10-29)
> Revisions 2–3 called the process-local `SetVar` "NOT visible" to Mesa and prescribed a launcher `ENV:` file. Rev 2 had also marked it "Verified 2026-10-29" without a boot. The current text is the UNVERIFIED probe above.

## See Also

- [Upstream AROS Vulkan and the M3c port](upstream-aros-vulkan.md)
- [Renderer](../engine/renderer.md)
- [Audio](../engine/audio.md)
- [Saves and settings](../engine/saves-and-settings.md)
