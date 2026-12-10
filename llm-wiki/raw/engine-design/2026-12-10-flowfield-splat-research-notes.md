# Research notes: flowfields and splat maps for Kitty

> Source: web search 2026-12-10 (Red Blob Games "Flow field pathfinding", https://www.redblobgames.com/blog/2024-04-27-flow-field-pathfinding/; bevy_flowfield_tiles_plugin README, https://docs.rs/crate/bevy_flowfield_tiles_plugin/latest/source/README.md; Terrain3D shader design, https://terrain3d.readthedocs.io/en/stable/docs/shader_design.html; NVIDIA TextureArrayTerrain, https://developer.download.nvidia.com/SDK/10/direct3d/Source/TextureArrayTerrain/doc/TextureArrayTerrain.pdf; Wikipedia "Texture splatting"); Vulkan4AROS wiki (read-only) and Kitty sources, same day
> Collected: 2026-12-10
> Published: Unknown

## Flowfields (summary of the web sources)

- The usual pipeline has three stages: cost field, integration field, flow (direction) field.
- The integration field is filled outward from the goal cell with Dijkstra (BFS on uniform costs); each cell's direction points to its lowest-distance neighbour. Agents read the direction at the cell they stand on, so one field serves any number of agents with the same goal.
- Emerson's GameAI Pro chapter "Crowd Pathfinding and Steering Using Flow Field Tiles" splits large maps into sectors so only the sectors on a route are computed; the Bevy plugin README credits that design. Whether Supreme Commander 2 uses exactly this was not confirmed by the sources found.
- Dynamic obstacles: the field is rebuilt (whole or per sector) when the cost field changes.

## Splat maps (summary of the web sources)

- A splat (control) map stores blend weights, four per RGBA texel; more layers need more maps. Every map is sampled and the layers blended per pixel, so cost grows with the layer count.
- Texture arrays hold the layers in one image; index-map variants store a layer index instead of weights.
- No source measured splat cost on a software rasteriser; lavapipe pays per fragment per sample, so baking the blend once is the cheap path.

## Kitty and Vulkan4AROS facts checked

- `src/include/sim_types.h`: `GRID_W = 128`, `GRID_H = 128`, `GRID_BYTES = 2048`, `TICKS_PER_CELL = 8`, `MAX_ENTITIES  = 64`, `WORLD_BYTES = 10296`; `enum EntKind : u32 { E_NONE=0, E_BLOCK, E_PATROL };`; `Entity` is 96 B with spare `node, carried, timer, dir, held` and four pad words; direction bits `DIR_N = 1u << 0`, `DIR_E`, `DIR_S`, `DIR_W`.
- Greybox rooms in `tests/rooms/` are small: `ROOM r04_patrol 12 5 ch1`, `ROOM r05_two_patrols 12 7 ch1`.
- Art bible v2: textures on L1–L3 are "for signage, disk labels and screens on L1–L3, never for surface noise. Surface detail is allowed on L4 only."; L4 textures are "mipmapped, linear, ≤ 256×256".
- GDD v3: hub Nybbles "walk simple scripted routines"; disk FF #1154 *Marchers* is "Walking-crowd job assignment"; Ch5 shows "Every earlier look at once, one per region of the screen".
- Vulkan4AROS wiki: the lane guest runs with `-m 2048 -smp 4`; the interpreter ICD (not a Kitty target) profile shows `OpImageSampleImplicitLod` at "~10% of loop" with "bilinear is real work; nearest early-exits". lavapipe on AROS is upstream Mesa 26.2.2 llvmpipe; 2D-array images and RGBA8 sampling are core Vulkan, no extension needed.
