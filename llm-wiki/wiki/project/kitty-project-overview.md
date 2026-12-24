# Kitty: Core Awakening — project overview

> Sources: M2 AROS dispatch prompt, 2026-12-09; M2a committed, 2026-12-10; AGENTS.md, 2026-11-13; Kitty project AGENTS.md, 2026-10-30; GDD v2, 2026-10-28; Engine design rev 5, 2026-10-30; Engine design rev 5 critique, 2026-10-30; Engine licence decision, 2026-12-20; Basalt rounds and state after M4l, 2026-12-24
> Raw: [M2 AROS prompt](../../raw/dispatch/2026-12-09-m2-aros-prompt.md); [M2a committed](../../raw/reviews/2026-12-10-m2a-commit.md); [AGENTS.md, 2026-11-13](../../raw/project/2026-11-13-agents-md.md); [AGENTS.md](../../raw/project/2026-10-30-agents-md.md); [GDD v2](../../raw/game-design/2026-10-28-gdd-v2.md); [Engine design rev 5](../../raw/engine-design/2026-10-30-engine-design-rev5.md); [Rev 5 critique](../../raw/reviews/2026-10-30-engine-design-rev5-critique.md); [Rev 5 hand patches](../../raw/reviews/2026-10-30-rev5-hand-patches.md); [the Fork/Join decision](../../raw/project/2026-12-13-fork-join-decision.md); [Engine licence decision](../../raw/project/2026-12-20-engine-licence-mit-decision.md); [Basalt rounds and state after M4l](../../raw/process/2026-12-24-basalt-rounds-and-state-after-m4l.md)
> Updated: 2026-12-24

## Overview

New here? Read the [handoff](../process/handoff.md) first.

Kitty: Core Awakening is an AROS-only 3D isometric puzzle-platformer, to be built LLM-first on a small custom C++20 engine. As of 2026-10-30 the project is design-only. The local folder `~/Work/Kitty` is not a git repo. The upstream repo (https://github.com/Ashahell/Kitty) holds only `README.md` and an MIT `LICENSE`. The authoritative game design is GDD v2. The engine design document reached revision 5, which was accepted, and its remaining fixes were patched by hand on 2026-10-30. No engine code exists yet.

> **Status: Outdated** (2026-11-13)
> The project is no longer design-only. The engine is CopperForge, and the code lives in `~/Work/Kitty/repo`, a clone of the upstream repo. `main` holds M0a + M0a.1 (`38fc422`), the project LLM wiki (`b5f929d`), the wiki ingest of M0b.15–M0b.22 (`3eef068`), and M0b, the AROS half of M0 (`707e601`, pushed 2026-11-13).

> **Status: Outdated** (2026-12-09)
> M1's host-only half is committed (`2b8f2f8`): the deterministic core, the host tools, 12 greybox rooms and the H1/H2/H3 gates. The AROS half of M1 is **M2, next**. See [M1 implementation status](../process/m1-implementation.md) and [M0 implementation status](../process/m0-implementation.md).

The repo is now `~/Work/Kitty` itself (no `repo/` subdirectory); dispatch prompts sit in its ignored `Docs/Development/dispatch/`. The M2 prompt is written (2026-12-09) and pins `86f53cd`; M2a (host only, 0 boots) is next. See [M2 implementation status](../process/m2-implementation.md).

> **Status: Outdated** (2026-12-10)
> M2a is committed (`7446904`, corpus restamped in `dadf22d`, all 9 gates PASS). The prompt pins `dadf22d`; M2b (the guest run) waits on the owner's boot grant (M2a committed, 2026-12-10).

> **Status: Outdated** (2026-12-24)
> The game is playable from start to end of what exists: 22 rooms in Chapters 1 to 4, a hub, a main menu, three saved
> games, on Linux and on AROS (`b2b7db6`). `src` holds 15415 lines against the 23k cap. The chapters differ in look,
> and rooms are 3D from Chapter 3 ([record](../../raw/process/2026-12-24-basalt-rounds-and-state-after-m4l.md)). See
> [M4 implementation status](../process/m4-implementation.md) and [open questions](../process/open-questions.md).

## Platform and toolchain stance

- AROS x86-64 is the only target. Development and CI run on Linux Vulkan first; AROS cross-compiling starts only after a headless Vulkan smoke test passes (AGENTS.md).
- Rendering goes through the AROS Vulkan loader chain on two tiers: Mesa **lavapipe** as the baseline and **NVK** as the enhanced tier. The Vulkan4Aros interpreter ICD is not a target. See [renderer](../engine/renderer.md).
- The engine is its own code, not a port of Godot/Bevy/Fyrox/O3DE.

## Where things live

| Thing | Location |
|---|---|
| GDD v1, review, v2 | `Docs/Development/kitty_core_awakening_design*.md`, `kitty_core_awakening_review.md` |
| Engine design (rev 5) + sources list | `Docs/Development/kitty_engine_design.md`, `kitty_engine_design_sources.md` |
| Critiques rev 1–5 | `Docs/Development/kitty_engine_design*_critique.md` |
| opencode dispatch prompts rev 1–5 | `Docs/Development/dispatch/` |
| Platform evidence | `~/Work/projects/Vulkan4Aros` (read-only for this project) |

## Working rules

- One milestone per session (M0 triangle-on-Vulkan → M7 contribution pipeline), each with automated acceptance tests. Commit after every milestone.
- Fork/Join (clone replay) is the riskiest subsystem. Its deterministic core shipped at M1 and was verified across platforms at M2; the player-facing session wiring is M4a, M4's first slice (owner decision 2026-12-13). See [determinism](../engine/determinism-and-snapshots.md) and [open questions](../process/open-questions.md).
- Licensing is an architectural constraint: Kitty and AROS are trademarks, so all official art and names are swappable "skins" from day one.
- Never make write or destructive git calls in the Vulkan4Aros `src/abi/v1/AROS*` tree.

## Licence and stack conflicts between AGENTS.md and v2

> **Status: Outdated** (2026-12-20)
> Decided: the engine stays MIT ([decision](../../raw/project/2026-12-20-engine-licence-mit-decision.md)). Was disputed:
> AGENTS.md says the top-level MIT licence covers the engine layer. GDD v2 decision D3 says "Engine license | GPL-3.0-or-later (aligns with contributed-content options)". Nobody has reconciled the two.

> **Status: Outdated** (2026-10-28)
> AGENTS.md lists the deps "per GDD §8" as including volk/Vulkan-Hpp, miniaudio and libopenmpt, with a "~10–20k lines" engine. GDD v2 and the engine design reject volk and Vulkan-Hpp, and use an own MOD replayer instead of miniaudio/libopenmpt. On 2026-10-29 the owner raised the engine cap to 23k. See [engine architecture](../engine/engine-architecture.md).

## See Also

- [Game design v2](../game-design/gdd-v2.md)
- [Engine design revision history](../process/engine-design-revision-history.md)
- [Open questions](../process/open-questions.md)
