# Splat maps and flowfields (accepted delta)

> Sources: Engine design delta proposal, 2026-12-10; Flowfield and splat research notes, 2026-12-10; F4 goal-field implementation record, 2026-12-10; Owner decisions on the splat/flowfield delta, 2026-12-10; M3d Hub v0 run, review and commit, 2026-12-15
> Raw: [Splat/flowfield delta](../../raw/engine-design/2026-12-10-splat-flowfield-delta.md); [Research notes](../../raw/engine-design/2026-12-10-flowfield-splat-research-notes.md); [F4 goal field in the tools](../../raw/process/2026-12-10-f4-goal-field-tools.md); [Owner decisions 1–3](../../raw/process/2026-12-10-splat-flowfield-owner-decisions-1-3.md); [M3d Hub v0](../../raw/reviews/2026-12-15-m3d-hub-v0-run-review-and-commit.md)
> Updated: 2026-12-15

## Overview

On 2026-12-10 the owner asked: "where possible, we should use splat maps and flowfields." The answer is a design delta for owner review in `Docs/Development/kitty_engine_delta_splat_flowfield.md`, not implemented; `src/` is unchanged. `Docs/` is gitignored, so the raw copy is the committed record. In short (accepted by the owner, 2026-12-10), flowfields go in the sim wherever many agents share a few goals on the room grid, and splat maps go in the renderer on L4 only. L1–L3 get a per-cell material index baked into vertex palette indices instead.

## Candidate sites

| # | Site | Proposal | When |
|---|---|---|---|
| F1 | Hub Nybbles | one field per hub place, all residents read it | M3 (hub v0) |
| F2 | *Marchers* disk FF #1154 | one field per job site | M4 |
| F3 | new `seeker` entity kind | crowd or chaser toward the player or a pad; new grammar and `EntKind` | **"Not now"**: only if a chapter's design asks for chasers or crowds |
| F4 | `kitty-cc` / `kitty-solve` | one BFS distance field from `WIN` = PAR lower bound and A\* heuristic | **done** `0b559fc` (owner: "Yes, tools first") |
| F5 | hint overlay | draw the F4 field | defer |
| S1 | L4 floors (Ch4 Garden) | RGBA8 splat, 4 layers in one 2D-array image, composited once at room load | with E3, before Ch4 art |
| S2 | Ch5 composite | per-cell u8 look-region mask picks the level's render target | with E3/Ch5 (M5) |
| S3 | L1–L3 materials | optional `MATERIAL` grid block, baked to vertex palette indices | with Ch1–Ch3 art |
| S4 | Ch4 light pools | per-cell R8 light mask instead of point lights | defer until the M3 L4 measurement |
| S5 | hub Guru-red freeze | district mask | defer |

Not changed: FORK clones stay input replays ("a clone that followed a field would stop being a replay of what the player did"), and authored A→B patrols stay as they are.

## Determinism rules for the flowfield

- Integer only: BFS over 4-neighbours, `u16` distance, neighbours pushed in the fixed order **N, E, S, W** (the `DIR_*` bit order), direction ties broken in the same order; a bucket queue with FIFO buckets if costs ever vary.
- The field is **derived state** outside `World`, so `World` stays 10296 B and `hash_state` is unchanged. It is rebuilt at room load, at Step 0 after a grid or gate change, and after **every** `World` restore (rewind, FORK start, save load).
- Agents reuse existing `Entity` fields (`node`, `dir`, `timer`) and move in entity ID order; there is no local steering and no float.
- Budget: 32 KiB distance + 8 KiB directions per field on a 128×128 room, plus one shared 32 KiB queue; with a cap of 4 fields, "4×40 + 32 = 192 KiB worst case". Sector or hierarchical fields are deferred because they are not needed at 128×128.

## Splat rules

- L4 only, because the art bible says L1–L3 textures are "never for surface noise".
- The blend is baked at room load on both tiers, so lavapipe pays one sample per floor fragment and NVK shows the same look. No source measured splat cost on a software rasteriser.
- The format is core Vulkan (RGBA8 splat plus a 2D-array layer image). No extension is needed, and the engine design's feature floor does not change.

## Owner decisions (all settled 2026-12-10)

The delta is accepted. Only F4 is implemented; the rest is accepted but not implemented.

1. F3 `seeker` kind: **"Not now".** Flowfields stay limited to the hub (F1), *Marchers* (F2) and the host tools (F4). A seeker comes back only if a chapter's design asks for chasers or crowds.
2. Splat scope: **"L4 only".** Texture splats go on L4 floors and the Ch5 look-region mask (S1, S2). L1–L3 get the optional per-cell `MATERIAL` index, baked into vertex palette indices (S3).
3. Splat blend: **"Bake at load"** on both tiers. A live NVK blend stays on the defer list.
4. **"Yes, tools first"** (F4, done in `0b559fc`).

## F4 shipped in the host tools (2026-12-10, `0b559fc`)

- `tools/goalfield.{h,cpp}` is the shared field: BFS from WIN over the walls the sim sees (`sim_wall_at`), N,E,S,W order, `u16`. `kitty-cc` refuses a PAR below the bound or an unreachable WIN, e.g. `PAR 32 below goal-distance bound 40`. `kitty-solve` prunes a state when cost + h exceeds the bound or the best found so far.
- The hash constraint held: the `t-level` HASH lines, `kitty-hash` over the corpus, every `.krpl` and `make replays` are identical before and after, and so are min_ticks and min_verbs.
- Solver expansions over the 14 corpus rooms went from 316160 to 54331 (-82.8%).
- Known-bad tests: `tests/rooms-bad/bad_par_below_bound.room` (a `check.sh` gate and a `t-level` check), and a planted 2× heuristic that fails the admissibility check along each solution. `t-level checks=234 fails=0`; `CENSUS rooms pass=42 fails=0 blocked=0`; `AROS-M2 PASS`. `src/` is unchanged.

## F1 shipped: Hub v0 (2026-12-15, `978ebd7`)

The hub's Nybbles read one cached field per place (`ff_cache_add`, slot = place index), as F1
proposed. The fields live in `HubFields`, apart from the hub's state, and are rebuilt with
`hub_rebuild`; `World` and `hash_state` are unchanged. See
[M3 implementation status](../process/m3-implementation.md).

## See Also

- [Renderer](renderer.md)
- [Room format](room-format.md)
- [Determinism and snapshots](determinism-and-snapshots.md)
- [Art bible](../game-design/art-bible.md)
- [Open owner questions](../process/open-questions.md)
