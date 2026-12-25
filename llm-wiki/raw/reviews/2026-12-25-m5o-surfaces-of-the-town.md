# M5o: surface detail in the town (2026-12-25)

> Source: Kitty Claude Code session, 2026-12-25
> Collected: 2026-12-25
> Published: 2026-12-25

The owner on M5n: "More surface detail", with finer textures on walls, roofs and ground and the shapes as they are. Not committed when written; the
owner has not judged the result yet.

- **D321, materials with relief** (`surface` in `FS_lit`, only for the detailed village, `at.w` 3): round clay tiles with moss; bricks with chips
  and rain streaks; plaster with cracks and places where it has come off the bricks; cut stone; boards with grain, knots and seams; domed cobbles,
  some wet; slabs with cracks and moss in the joints; grass with tufts, clover and bare earth.
- **How:** worked out in the shader, no picture files. Each material gives a height; its slope on the screen bends the normal, so the light falls
  into the joints. What is finer than a pixel fades away. `uv[1]` marks plastered walls, so sills and corner stones stay stone.
- No shape, colour slot or other scene changed.

## Checks

- Eight of nine gates pass on the patch; `hashes` names only the four old splash pictures of M5j. Live gates m4g to m4l, m4n to m4p, m5g and m5j pass.
- Speed on this computer, software renderer, 14 s standing still: one thread 34 frames a second at 640x512 (M5n: 42), four threads 46 at 1280x1024
  (M5n: about 50). No tick lost, but the first start after a build stands still for about a quarter of a second.
- Compiles for AROS; not run there, neither in a guest nor on the Dell.
