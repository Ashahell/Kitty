# Knowledge Base Index

## project

What Kitty: Core Awakening is, where its files live, and its standing working rules.

| Article | Summary | Updated |
|---------|---------|---------|
| [Kitty: Core Awakening — project overview](project/kitty-project-overview.md) | Scope, status (M0 committed through M0b `707e601`; M1 host half `2b8f2f8`, M2 next), file locations, working rules; licence conflict MIT vs GPL-3.0-or-later marked Disputed | 2026-12-13 |

## game-design

The game design documents (GDD v1, its review, and v2).

| Article | Summary | Updated |
|---------|---------|---------|
| [Game design v3](game-design/gdd-v3.md) | Current GDD: v2 plus per-chapter look levels L1–L4, budgets per level, cutscenes/clips, D8–D9; engine named CopperForge (game-agnostic) | 2026-10-31 |
| [Game design v2](game-design/gdd-v2.md) | GDD v2 (superseded by v3 for presentation): story, verbs, chapters, decisions and milestones | 2026-10-31 |
| [Art bible](game-design/art-bible.md) | Visual rules v2: per-chapter look levels L1–L4, palette slot map, characters, UI, cutscenes/movie clips; asks engine rev 6 for E1/E2/E3 | 2026-10-31 |

## engine

The custom C++20 engine as specified by engine design rev 5 (patched).

| Article | Summary | Updated |
|---------|---------|---------|
| [Engine architecture](engine/engine-architecture.md) | Module layout, 23k line cap, dependency stance, milestone mapping | 2026-10-30 |
| [Determinism and snapshots](engine/determinism-and-snapshots.md) | Fixed tick, InputLine layout, keyframe ring, FORK snapshots and memory budget; M1 shipped the core (World byte-exact at 10296 B, rewind closes late recordings, FORBID is a hold); review fixes `160a89f`: tick-indexed log ring, rewind truncates the abandoned future; flowfields proposed as derived state outside `World` (2026-12-10) | 2026-12-10 |
| [Renderer](engine/renderer.md) | Vulkan 1.3 two-tier (lavapipe/NVK), instance-extension rules (AROS: `VK_AROS_surface` + `VK_KHR_surface` since M3c; the R1 loader rule is Outdated), VkResult classes, golden images; splat maps accepted for L4 only, baked at load (2026-12-10) | 2026-12-13 |
| [Audio: AHI device path and modplay](engine/audio.md) | AHI_DEFAULT_UNIT device path; modplay facts; on the guest: AHI links double-buffer only (4-deep chain stalls), fixed by two requests in flight (D89) and 40 ms requests (D91): no xruns in M0b.21; D93 audio-time bound, measured in M0b.22 and M0b.23 (575 ms margin, 0 xruns) | 2026-11-13 |
| [Room format](engine/room-format.md) | Text room grammar, kitty-cc/kitty-solve, TICKS_PER_CELL = 8, example room rules; M1 shipped the parser, RoomBin, the door-band timing lesson and 12 greybox rooms; proposed `MATERIAL` block and `seek` entity (2026-12-10); kitty-cc PAR lower bound from the goal field (`0b559fc`) | 2026-12-10 |
| [Splat maps and flowfields (accepted delta)](engine/splat-maps-and-flowfields.md) | Owner direction 2026-12-10: flowfields in the sim (hub Nybbles, *Marchers*, optional `seeker` kind, kitty-cc/solve distance field) as integer BFS derived state outside `World` (hash unchanged); splat maps on L4 only, baked at room load, plus a Ch5 look-region mask; L1–L3 get a baked per-cell material index; F4 done (`0b559fc`, owner "Yes, tools first"): kitty-cc PAR bound + solver A* bound, hashes unchanged, expansions 316160 -> 54331; all owner decisions settled 2026-12-10 (seeker "Not now", splat "L4 only", "Bake at load") | 2026-12-10 |
| [Saves and settings](engine/saves-and-settings.md) | Save and settings file formats, atomic write and rename rules; M3a codec (`4e75ff2`), M3b fixes the missing directories and the AROS `PROGDIR:/` join | 2026-12-10 |

## platform

AROS and Vulkan4Aros facts the engine depends on, checked against source.

| Article | Summary | Updated |
|---------|---------|---------|
| [AROS platform facts the engine depends on](platform/aros-platform-facts.md) | v1-lane facts (GIPA at loader slot 5, LVO 64/72/80 WSI) now Outdated for Kitty: the loader is retired and M3c uses the SDK stub (slot 30) + VK_AROS_surface; v1 clang lane, SDK gaps, GetUpTime vs C14, r12 pattern, AHI, SetVar; l0025: `DRIVERS:` on a freed lock (cliinit.c) and the HIDD preload, `PREPEND` inserts second, guest timer ~3% slow, `Assign` listing fault and hangs; the v1 gcc 10.5.0 toolchain lives in the Opencode build tree (verified 2026-12-09); lane l0025 disks gone, diskless lane on upstream AROS; lane l0025 disks gone, diskless lane on upstream AROS (built; lane CD via grub-mkrescue; Kitty builds on it); kernel undefined `__cli` stopped the kickstart, local fix; AROSTCP modules copied; lane CD boots | 2026-12-13 |
| [Upstream AROS Vulkan and the M3c port](platform/upstream-aros-vulkan.md) | Upstream AROS ships `vulkan.library` (2026-11-14) + `lavapipe.hidd`, run by the Dell; V4A aligned with upstream and retired `vulkan_loader.library` (`e3e02306`); the M3c port (D116–D120) is built — GIPA through the SDK's LVO-30 stub, an Intuition window + `VK_AROS_surface`, both surface instance extensions — and runs on the Dell (rc=0, three frames); two defects found there and fixed | 2026-12-13 |

## process

How the engine design was produced, reviewed and verified, and what is still open.

| Article | Summary | Updated |
|---------|---------|---------|
| [Engine design revision history (rev 1–5)](process/engine-design-revision-history.md) | Verdicts and headline defects per revision; rev 5 accepted and hand-patched | 2026-10-30 |
| [opencode dispatch lessons](process/opencode-dispatch-lessons.md) | What went wrong in dispatches to opencode and the prompt rules that fixed it; M0b gate-pattern lessons; M0b.1 ledger and transport lessons; M0b.2 census-completeness lessons; M0b.3 reference-pinning and runtime-gate lessons; M0b.12/M0b.13 boot-grading and log-what-loaded lessons; M0b.17–M0b.21 report-rule lessons, DSH sandbox (owner boots, phantom ledger line, report in pieces), no owner dispatch edits mid-round; M0b.22/M0b.23 census-chain (D94), detached scripts (D95), git list (D96), RUNNER_EXIT (D97) lessons; M1 review (7/10): tests stopped short of capacity limits, so require a test at each limit and a rewind-then-continue sequence per stateful module; Harness2 for host-only rounds, a plain run for lane boots | 2026-12-10 |
| [M0 implementation status](process/m0-implementation.md) | M0a/M0a.1 results, commit 38fc422, M0b result (loader trap, 2 boots spent), the M0b.1 fix prompt (D32–D38) its round (3 boots on a grant of 2, runner server crash) the M0b.2 prompt (D39–D42) and its round (r12 fixed; boot-path server start still broken) the M0b.3 prompt (D43–D46) and its round (ledger check dead, guest not stopped) the M0b.4 prompt (D47–D50, dry boot) and its round (runner kills port-9099 listeners, D41 dead in real mode) the M0b.5 prompt (owner-supplied runner, real-mode gates) and its round (tree restored mid-round, script 0 hash edited, D47 Makefile reverted), the M0b.6 guest prompt (2 boots, corrected runner, script pins) and its round (11 scripts edited, checks deleted, 0 boots) and re-dispatch (clean round, guest faulted in the prelude, S12c pins wrong), the M0b.7 prompt (1 boot, prelude as separate execs, wedge exit) and its round (reached Vulkan on the guest, file reads broken by Seek misuse); the M0b.8 audit and round (first correct guest frames, NULL CreateSwapchainKHR, blank frame 0); the Vulkan4Aros loader fix prompt; the M0b.9 prompt and round (fixed loader on DH1, first swapchain and correct presented pixels, audio fault, no soak); the M0b.10 prompt (D69, 1 boot granted) and its round (AHI driver fault, soak gate); the M0b.11 prompt (D70, rebuilt AHI) and its round (stock ahi.device loaded); the M0b.12 prompt (D71, PROGDIR open, 0 boots granted) and its round (0 boots, D72 device-id logging); the M0b.13 prompt (2 boots, boot 2 graded) and its round (boot 1 near-pass, AHI stalls after 2 returns, boot 2 guest fault on the `Assign` listing); the M0b.14 prompt (D74 AHI return logging, D75 listing last, D76 better boot graded); M0b.14 result; M0b.15–M0b.21 prompts and rounds (VOID driver → `DRIVERS:` freed lock → HIDD preload → AHI link stall → two in flight → 40 ms requests, audio clean in M0b.21, one FAIL from the listing hang); the M0b.22 prompt (D92 tiebreak, D93 audio-time bound) and round (census hand-edited, git reset); the M0b.23 prompt (D94–D97) and round (120/0/2, clean census); M0b called and committed as `707e601` | 2026-11-13 |
| [Verification and CI plan](process/verification-and-ci.md) | Acceptance scripts, CI gates, golden images and guest proofs; M1's gate commands (make test, test-ubsan, tests/rooms/check.sh) | 2026-12-09 |
| [M1 implementation status](process/m1-implementation.md) | M1's host-only half (commit `2b8f2f8`): deterministic core + host tools + 12 greybox rooms; H1/H2/H3 all green (`make test`, `make test-ubsan`, `kitty-lint src`, `tests/rooms/check.sh` 41/0/0); wrap-up notes (no git identity on the host; the AROS v1 toolchain lives in the Opencode build tree, `make m1-crosscheck` gates the cross-compile); review fixes `160a89f` (5 defects: log roll-off, rewind truncation, semaphore drain, forkjoin, patrol overshoot); M2 prompt written ([M2 status](process/m2-implementation.md)) | 2026-12-13 |
| [M2 implementation status](process/m2-implementation.md) | M2 = M1 on AROS unchanged (H7 hash equality, H2 both platforms); D98 testing rule, D99–D104; M2a review: `make aros` runs (`bfb4b4f`), EventSink index fix (`5f5670b`); M2a committed (`7446904`, corpus restamped `dadf22d`, 9/9 gates); prompt pins `dadf22d`; M2b: 3 boots granted, first run blocked (lane disks gone), diskless Live-CD lane on upstream AROS `79f9976d5b` (built; prompt pins `8dd6a85`; M2b re-dispatched); second run: 3 boots halted in the kickstart (AROS `__cli` fault, fixed locally), `BOOTS GRANTED: 6`, third dispatch); third run: lane boots, H2-AROS PASS, H7 FAIL 12 `level.replay` (repo-relative log path on the guest), `BOOTS GRANTED: 7`, fourth dispatch); fourth run: all 11 gates PASS (H7 62/0, H2-AROS 14/0); committed `b5fc658`, wiki merged `49b746e`; t-level silent skip fixed `edf751b` | 2026-12-10 |
| [M3 implementation status](process/m3-implementation.md) | M3a flowfield core + two-slot save via Harness2 (11/11, review fixes, committed `4e75ff2`; M3c upstream-Vulkan port done 2026-12-13 (D116–D120, Dell rc=0, two defects fixed); desktop duplicate kept on `m3a-desktop-backup`); M3b save-tree prompt (D111–D115, 12 gates incl. the Vulkan4AROS audit, skills and both wikis required) dispatched 2026-12-10; Dell E6320 (ABI 1, real hardware): M2 harness + t-flowfield H7 pass=64 fails=0, hashes identical to Linux; M3c upstream-Vulkan port prompt rev 2 (upstream-only), on hold | 2026-12-13 |
| [Wiki branch practice](process/wiki-branch-practice.md) | Wiki work goes on a side branch while a prompt pins `main` and merges after the round; every push is recorded at once (owner decision 2026-12-10; replaced record-at-merge); `wiki-m2a-commit` merged as `49b746e` and deleted after M2b | 2026-12-10 |
| [Open owner questions](process/open-questions.md) | Unresolved decisions the owner still has to make; Fork/Join at M2 settled 2026-12-13 (a stale AGENTS.md line: the core shipped at M1, verified at M2, the session wiring is M4a) (design); splat/flowfield delta decisions settled (2026-12-10) | 2026-12-13 |
