# M4d dispatch — Window verbs, Marchers disk, level-upgrade cutscenes, L2/L3 rooms

> Source: GDD v3 §11 milestone table (M4: "Chapters 2–3: FORK/JOIN chapters at L2/L3, Window verbs, disk *Marchers*, level-upgrade cutscenes. Solver-verified rooms")
> M4a-c complete: session FORK/JOIN, Dell verification, forkjoin gate fix (`dd43462`).
> Pin: `bf68ccad9dee54c7a5214861b8b3e41e1df7b82a` (same as M3o/p/q).
> Host lavapipe only; no AROS guest boot; no NVIDIA/RADV.

## Scope (M4d)

### 1. Window verbs — FORK and JOIN (GDD v2 verb table)
- **FORK** (Ch2): step on Fork Pad → world pauses, Kitty records thread (≤500 ticks), commit spawns clone from fork moment via `sim_clone_spawn`/`sim_clone_feed`; player continues from fork moment.
- **JOIN** (Ch3): Join Gates open only when all live threads have arrived; arriving clones merge back, carried items transfer to Kitty.
- UI: the pie menu's fire-hold (25 ticks) opens recording; fire press edge commits; 500-tick cap auto-commits; rewind during recording discards it.
- Visual: Fork Pad text *"A fork copies you as you are right now. From here, you are two."*

### 2. Disk *Marchers* (FF #1122)
- Walking-crowd job assignment; reuses clone/task sim directly; teaches scheduling.
- One field per job site (F2 delta): derived integer BFS state rebuilt after every `World` restore, stepping cell-to-cell in entity-ID order.
- Uses `CloneRec` — inside `World`, part of state hash — driven by `sim_clone_spawn`/`sim_clone_feed`.
- M4a's join added a caller of those two functions; no new machinery.

### 3. Level-upgrade cutscenes (GDD v3 §4.2)
- In-engine cutscenes (default): scripted sequences on replay/input-log path, rendered at chapter's look level, deterministic, identical on both tiers.
- Each chapter opens with one that upgrades the look from the previous level.
- Reuses the M3q cutscene player (`seq/`) with `.kseq` files per chapter.

### 4. Chapter 2 (L2, PPC Core / the Mirror) and Chapter 3 (L3, x86 Core / the Foundry) rooms
- 12 rooms per chapter × 2 = 24 solver-verified rooms.
- L2 look: Workbench 2.x gray-blue, 640×256 hi-res, 3D bevels.
- L3 look: MagicWB-style 8-color plus ramps, 640×512, dithered smooth shading.
- Rooms must use FORK (Ch2) and JOIN (Ch3) gates; solver must solve each with exactly one fork (Ch2) and proper join (Ch3).

### 5. Hub v0 flowfield reader (carried from M3d)
- Hub uses look level of highest completed chapter (art bible §2.1).

## Deliverables

| Item | Artifact |
|------|----------|
| Window verb handlers | `src/window/` or `src/session/` extensions for FORK/JOIN gestures |
| Fork/Join room grammar | Add `forkjoin` gate validation to room parser (already in M4a) |
| *Marchers* disk | `src/disk/marchers.cpp` + `.disk` file format |
| Level-upgrade cutscenes | `.kseq` files per chapter + cutscene player integration |
| L2/L3 rooms | 24 `.room` files under `tests/rooms/` with FORK/JOIN gates |
| Solver FORK/JOIN edges | `tools/solve.cpp` fork join logic (M4c D131 started) |

## Gates (host lavapipe + AROS cross-compile)

- `make test` — all 20 suites pass (new: t-window-verbs, t-marchers, t-cutscene, t-level-rooms)
- `make test-ubsan` — all pass
- `build/tools/kitty-lint src` — pass
- Hash baseline — 72 HASH lines byte-identical to `bf68cca`
- ROOMS — 45+ pass (including new L2/L3 rooms)
- Render frames — all 8 profiles deterministic, `validation_messages=0`
- AROS cross-compile — `make aros` + 6 `aros-m*` targets pass; 12 `aros-gates` at `und=0 r12=0`
- Vulkan4AROS audit — `0 error(s), 0 warning(s)` (baseline `34e730f5`)

## Plants (copies only, `build/m4d-run/plant/`)

- Fork-recording gesture broken → t-session fails
- Join gate never opens → t-session fails  
- Marchers field not rebuilt on restore → t-marchers fails
- Cutscene skip shortcut → t-cutscene fails
- Room unsolvable (missing fork) → solver fails

## Questions for Owner

1. **Window verb location**: Add FORK/JOIN to existing `src/window/` or new `src/window_verbs/`?
2. **Marchers disk format**: Extend `.disk` format (FF #1122) or new format?
3. **Cutscene authoring**: `.kseq` files per chapter — who authors them?
4. **Room count**: 12 per chapter (GDD) or start with a subset?
4. **L2/L3 look implementation**: Full look profiles now, or placeholder + later art pass?

**Recommended**: Start with Window verb handlers + 2-3 L2 rooms for FORK, then JOIN + Marchers + cutscenes.
