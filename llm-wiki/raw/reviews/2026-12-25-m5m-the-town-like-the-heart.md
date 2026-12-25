# M5m: the town in the look of the Heart (2026-12-25)

> Source: Kitty Claude Code session, 2026-12-25
> Collected: 2026-12-25
> Published: 2026-12-25

The owner on M5l: "Keep this look, adjust the town accordingly". That approves the stone hall (D318). Not committed when written; the owner has
not judged the town yet.

- **D319, the last style of the village:** cobbles, slabs, brick and plaster houses, tiled and wooden roofs, dark water with a glitter, the shadows
  of the hall's warm light, and lit windows and street lamps. Colours in `data/pal/town.kpal`, materials in `FS_lit` (`at.w` 2).
- **The Heart in the square** is a portal in a stone frame, in every style; it replaces the column with the heart. Dark while closed. When open it
  turns and lights the square. It sinks when it would hide Kathy.
- **The earlier styles stay** plain: the hub has the look of the last chapter finished (art bible 2.1), and looks 1 to 3 have no light. So the new town
  shows once Chapter 4 is finished. Showing it earlier is the owner's choice and not asked for in so many words.
- **How:** the village is squeezed in depth (D317), so the shader first undoes that. Lamp light is worked out per vertex (`uv[0]`, unused before) and
  costs no point light; the one point light is the portal's. Shadows are in the ground's vertices, Kathy's in the shader.

## Checks

- Eight of nine gates pass on the patch; `hashes` names only the four old splash pictures of M5j. Live gates m4g to m4l, m4n to m4p, m5g and
  m5j pass; m4i now looks for the blue portal instead of the red heart.
- Budget: at most 4656 triangles from any cell in the last style (its own limit in the test is 5600), 4376 in the others.
- Cost on lavapipe, 12 s standing still: 7.4 s of processor time, against 5.7 s for the last style in M5k and 1.7 s for the style before it. No
  frame dropped. Not run on AROS, neither a guest nor the Dell.
