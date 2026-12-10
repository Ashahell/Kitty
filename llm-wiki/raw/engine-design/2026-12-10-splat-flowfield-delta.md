# Engine design delta: splat maps and flowfields (proposal)

> Source: Docs/Development/kitty_engine_delta_splat_flowfield.md (gitignored; verbatim copy below), written for owner review after reading the Kitty wiki, engine design rev 5, GDD v3, art bible v2, the Vulkan4AROS wiki and web sources on flowfields and splat maps
> Collected: 2026-12-10
> Published: 2026-12-10

# Engine design delta: splat maps and flowfields (proposal, not implemented)

> Status: proposal for owner review, 2026-12-10. Nothing here is implemented; `src/` is unchanged.
> Owner direction: "where possible, we should use splat maps and flowfields."
> Base: engine design rev 5 (patched), GDD v3, art bible v2, M2 at `b5fc658` (`main` `5b8bf38`).

## 1. Summary

- **Flowfields** fit the simulation wherever many agents share a few goals and move on the
  room grid: hub Nybbles, the *Marchers* disk, a future crowd/chaser entity kind, and (host
  only) `kitty-solve`/`kitty-cc` distance checks. They do **not** fit FORK clones (clones are
  input replays by design) or the authored A→B patrols (a straight ping-pong needs no field).
- **Splat maps** fit the renderer only on **L4** (Ch4 Garden, Ch5's L4 frame, the hub at L4),
  and as a **look-region mask** for the Ch5 composite. On L1–L3 the art bible forbids texture
  surface noise, so there the "splat" is a per-cell *material index* layer baked into vertex
  palette indices at room build: zero shader cost, no new pipeline.
- The look is render-only, so no splat proposal touches the state hash. Flowfields are sim
  state readers; they stay hash-neutral by being **derived** data outside `World` (§3.2).

## 2. Candidate sites

| # | Site | Now | Proposal | Determinism / H7 | AROS cost | When |
|---|---|---|---|---|---|---|
| F1 | Hub Nybbles ("simple scripted routines", GDD v3 §7) | not built | one flowfield per hub place (≤ 4 per room, the §3.3 cap), all residents read it | integer BFS, fixed tie-break; derived, not in `World` | 128×128 field 32 KiB dist + 8 KiB dirs; one BFS pass over ≤ 16384 cells, only when the grid changes | M3 (hub v0) |
| F2 | *Marchers* disk FF #1154 ("walking-crowd job assignment") | not built | one field per job site; marchers step cell to cell at `TICKS_PER_CELL` | same; agent order = entity ID order (Step 4) | same as F1, ≤ 4 fields | M4 |
| F3 | New entity kind `seeker` (crowd/chaser toward the player or a pad) | `kind = nybble` patrol only | `ENTITY id nybble seek goal=player\|pad:<id> speed=` reads one shared field | new grammar + `EntKind`; existing rooms and hashes unchanged | one field per goal, rebuilt when the goal cell or the grid changes | after M3, if a chapter asks for it (owner/GDD call) |
| F4 | `kitty-cc` PAR check and `kitty-solve` search | shortest path computed per check | one BFS distance field from `WIN` (gates open) = the PAR lower bound and an admissible A\* heuristic; gates-closed field = the "needs a verb" check | host tools only; same code object as F1–F3 so the field the game uses is the one the tools test | host only | any time (cheapest first step) |
| F5 | Hint / ghost-path overlay ("where do I go") | none | render the F4 field as arrows | render-only | one 2-bit-per-cell read | defer (design question) |
| — | FORK clones | input replay | **no change**: a clone that followed a field would stop being a replay of what the player did | — | — | never |
| — | Patrols A→B | authored ping-pong | **no change**; a multi-waypoint route patrol could later use per-waypoint fields | — | — | defer |
| S1 | L4 floors (Ch4 Garden: "foliage greens, soft greys") | L4 path not built (E3) | RGBA8 splat, 4 texels per cell, 4 layers in one `VK_IMAGE_VIEW_TYPE_2D_ARRAY` (≤ 256×256, mipmapped, linear: the art bible L4 limit); **composited once at room load** into one floor texture | render-only; goldens per level | lavapipe pays 1 texture sample per floor fragment at runtime (not 5); load-time compose on the CPU ~ room cells × 16 texels × 4 layers | with E3, before Ch4 art (M3 L4 test room measures it) |
| S2 | Ch5 composite ("every earlier look at once, one per region") | E3 proposes per-level render targets + composite | a per-cell u8 **look-region mask** (L1–L4) authored in the room, uploaded as an R8 texture; the composite pass samples mask → picks the level's render target, with a dithered seam | render-only | 1 mask sample + 1 RT fetch per output pixel; 16 KiB mask at 128×128 | with E3/Ch5 (M5) |
| S3 | L1–L3 materials (Ch3 "grey metal, warm beige rust") | vertex palette indices, `kitty-pal` | optional `MATERIAL` grid block in the room text: one material index per cell, baked by the mesh builder into vertex palette indices | render-only, not in `World`; `RoomBin` CRC covers it, `World.grid` does not | zero runtime cost | with art for Ch1–Ch3 (M3/M4) |
| S4 | Ch4 light pools ("every clone costs light") | E3 lists ≤ 4 point lights | optional: a per-cell R8 light mask updated from sim state each frame (≤ 16 KiB upload), as a cheaper alternative to point lights on lavapipe | render-only reader of `World` | one buffer→image copy per frame | defer; decide after the M3 L4 measurement |
| S5 | Hub Guru-red district freeze | not built | a district mask fading to Guru red | render-only | trivial | defer |

## 3. Flowfield design (sim)

### 3.1 Algorithm (integer only)

- **Cost field:** from `World.grid` (wall bit), gate states (a closed semaphore/mutex/requester
  cell is impassable; a sealed Cancel cell is a wall) and, for F3, blocking entities if the
  chapter wants it. Uniform cost 1 per step in 1.0; a `u8` cost per cell is reserved.
- **Integration field:** breadth-first search from the goal cell(s) over 4-neighbours (the
  player and every grid agent move N/E/S/W only). `u16` distance, `0xFFFF` = unreachable.
  The queue is a fixed array of `u16` cell indices sized `w*h`; cells are expanded in FIFO
  order and neighbours pushed in the fixed order **N, E, S, W** (the `DIR_*` bit order). With
  non-uniform costs later, a bucket queue (Dial's algorithm) with FIFO buckets keeps the same
  property: integer only, one defined order, no heap comparisons on ties.
- **Direction field:** per cell, the neighbour with the smallest distance; ties broken in the
  fixed order N, E, S, W. Stored as a 4-bit `DIR_*` mask (0 = none / goal / unreachable).
- No floats, no libm, no hashing of pointers; `kitty-lint`'s `sim/` rules apply unchanged.

### 3.2 Where the field lives (hash neutrality)

- The field is **derived state**: a pure function of `World` (grid + gates + goal). It lives in
  a per-room arena outside `World`, so `World` stays 10296 B, the keyframe ring and FORK
  budgets do not move, and `hash_state` is unchanged.
- It is rebuilt (a) at room load, (b) at Step 0 after any event that changes the grid or a gate
  (Cancel seal, gate state change), and (c) after **every** `World` restore (rewind, FORK
  start, save load). (c) is what makes it safe: the cache can never carry a timeline the
  restore discarded. A debug build also rebuilds every tick and asserts equality.
- Agents use existing `Entity` fields (`node` = field slot, `dir`, `timer`), so the 96 B
  struct does not change. Agents step one cell per `speed` ticks in entity ID order; an agent
  whose next cell holds a lower-ID agent waits that tick (no local steering, no floats).

### 3.3 Budgets

- Room ≤ 128×128 (`GRID_W`×`GRID_H`): distance 32 KiB + directions 8 KiB per field, plus one
  shared 32 KiB BFS queue (scratch). Greybox rooms (≤ 12×7) need a few hundred bytes.
  Proposal: size the arena to the room's `w*h`, cap at 4 fields per room → 4×40 + 32 = 192 KiB
  worst case on a 128×128 room, next to the 221920 B snapshot budget.
- CPU: one BFS touches each cell once (16384 cells max). Rebuilds happen only on grid/gate
  change or restore, never per agent. Per-agent cost per tick: one array read.
- **Sectors / hierarchical flowfields** (Emerson's flow-field tiles) pay off on maps far larger
  than one flip-screen room. Defer: not needed at 128×128.

### 3.4 Tests (when implemented)

- Golden field tables in `tests/sim/` (hand-checked distances and directions, including a tie).
- A rewind-then-continue test across a Cancel seal (the M1 review rule: a test at each limit
  and a rewind-then-continue sequence per stateful module).
- H7 corpus gains one room per new entity kind; the existing 62 rows must keep their hashes.

## 4. Splat design (render)

- **L4 only** for texture splats (art bible: textures "never for surface noise" on L1–L3).
- Format: splat `R8G8B8A8_UNORM` (4 weights summing to 255, normalised at build by
  `kitty-pal`'s L4 colour-script checker); layers in one 2D-array image, ≤ 256×256 per layer.
  Both are core Vulkan 1.0 features of lavapipe and NVK; no extension needed.
- **Baked at room load** on both tiers (NVK spends its headroom on resolution and frame rate,
  never on a different look, so the bake is the same picture on both). Runtime floor shading
  stays `FS_tex`-class: one sample. A live 4-layer blend is a later NVK-only option only if
  the owner relaxes the "same look on both tiers" rule.
- No new pipeline beyond E3's L4 set; the Ch5 mask (S2) is one more composite-pass input.
- Goldens: per level, per E3; the baked floor is part of the golden frame.

## 5. Defer list

F5 hint overlay; route patrols; sector/hierarchical fields; weighted costs; S4 light mask; S5
district mask; live (unbaked) splat blending on NVK.

## 6. Owner decisions asked

1. Is a `seeker`/crowd entity kind (F3) wanted in any chapter, or are flowfields limited to the
   hub, *Marchers* and the host tools?
2. Accept "splat = L4 only; L1–L3 get a per-cell material index baked to vertex colours"?
3. Bake-at-load for L4 splats on both tiers (recommended) vs a live blend on NVK.
4. First step: F4 in the host tools (no runtime change) as the proving ground for the BFS code?
