# M5l: the SMP Heart is a stone hall (2026-12-25)

> Source: Kitty Claude Code session, 2026-12-25
> Collected: 2026-12-25
> Published: 2026-12-25

The owner, with a picture of an isometric room that `basalt/glimmer` drew in the Vulkan4AROS model test (seed 3, tries 3 and 4): "for the
SMP heart, we actually really like what Glimmer produced in the vulkan4aros project (not the cat)". Not committed when written.
The owner approved it the same day: "Keep this look".

- **D318:** the rooms of Chapter 5 are a hall of stone: brick walls with a pale edge, floor slabs, blocks, crates, crystals on posts, and a turning
  portal as the exit. It replaces the four regions of D295 (every earlier look at once, GDD v3 3.2). The village keeps its own look.
- **Drawn by:** `FS_lit`, from the palette slots 16 to 23 (`data/pal/ch5.kpal`) and the place in the room; the materials follow Glimmer's
  C program (`~/.cache/qwen4-repeats/pic/room6/glimmer_s3/room4.d/a.c`), written anew for the shader. No texture files.
- **Light:** a warm light from the upper left, its shadows of walls and shut gates in the floor's vertices, those of Kathy and the clones in
  the shader; the portal and the crystals are point lights (D167). `RMood` carries it at the end of the Ubo block (1440 bytes). It is
  zero everywhere else, so no other room changes.
- **Readable:** blocks are dark on top with a pale edge, the floor is light. Signs, gates and pads keep the System's colours and glow a little.
  Crates stand only where nobody can walk behind them.

## Checks

- Eight of nine gates pass on the patch; `hashes` names only the four old splash pictures of M5j. Live gates m4g to m4l, m4n to m4p, m5g and
  m5j pass. After that the crates were thinned out, and t-roomiso, m4j and m4l ran again.
- Tests: every material is there, the light comes and goes with the Heart, the floor has light and shadow, the budget of 4400 triangles holds.
- Cost on lavapipe, 12 s standing still: 2.7 s of processor time, against 1.3 s for a Chapter 3 room and 5.7 s for the village. No frame dropped.
- Limits: the software renderer uses one point light (`LIGHTS 1 4`), the portal's; the crystals light the stone only on the NVK tier. The flat view and
  the looks without light show plain colours. Not run on AROS: neither a guest nor the Dell.
