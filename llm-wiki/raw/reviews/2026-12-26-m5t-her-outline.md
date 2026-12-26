# M5t: houses stay put, Kathy's outline shows through

> Source: Kitty session with the owner, 2026-12-26
> Collected: 2026-12-26
> Published: 2026-12-26

The owner, with a picture of the village: "why do houses sink in the ground as Kathy approaches them?" It was D317's rule to keep her in
view, and it looked like a fault. Their choice: "Show her outline. Houses stay put; Kathy shows through in one bright colour, in all
chapter styles".

## Decision

- **D342:** nothing in the village sinks any more (D317's `stands` is gone; the Heart's portal stays put too). Where something stands before
  Kathy, her outline is drawn over it in pink (1, 0.25, 0.75), a pixel of 320x256 wide, in all four styles. Also over a lamp or a tree.
  - `draw_outline` in `src/render/render_frame.cpp`, after her own draw: her shape goes far back into the depth buffer without colour
    where it is behind something (`PIPE_HIDDEN`, depth test GREATER); then eight copies a pixel aside are drawn where they too are behind
    something (`PIPE_OUTLINE`), so the edge is left. No stencil, no change of the depth format.
  - The copies come 0.18 nearer along the line of sight, or the clock tower at her back would get specks.
  - Two more pipelines, 8 in a normal run. `r_relook` must destroy them too: the m4k gate caught that.
  - Only in the village, not in the rooms.
- **D343, a subtler colour**, after the owner: "The outline is fine, but the color should be a bit more subtle. it only needs to contrast
  with whatever color is in front of her". Pink is gone. The outline is half way to white from what stands there, or 0.55 of it where that
  is light (luminance over 0.5); the mean of nine places, so roof tiles do not make it spotted (`FS_behind.frag`).
  - `take_behind`: before her own draw the render pass closes, the middle of the picture is copied to binding 3, and a second pass (`rp_on`)
    goes on without clearing. Only in frames with an outline. The two passes need the same dependencies, or the framebuffer is not theirs.
- **Approved:** the owner saw D343 in all four styles (2026-12-26): "Keep it like this".
- The next free decision number is D344.

## Checks

- `t-roomiso`: a house is as high with her behind it as with her in the square, in all styles.
- Nine of nine gates; live gates m4g to m4l, m4n to m4p, m5g, m5j, m5q pass. m4l's `hub` reference is new: 44 pixels differ, all of them
  outline (the same 44 with D343). m5j failed once while the machine was busy with a build and passed twice alone. m4m not run.
- Seen in the running game in all four styles and at 1280x1024, no validation messages.
- Speed of the detailed town on lavapipe, 6 s runs: 202 frames without the outline, 192 with the pink one, 189 with D343; four threads
  268, 255 and 247.
- The AROS build links, `aros_lint` 0 ERR. Not run on AROS or the Dell.
- **Open, older than this round:** with the layer's synchronisation check on (`VK_LAYER_VALIDATE_SYNC=1`; no gate has it), every frame reports
  two hazards in showing the finished picture in the window: `vkCmdBlitImage` after `vkCmdClearColorImage` without a barrier, and the
  swapchain image's first transition not waiting for the acquire. Seen on a build without the outline too. Fixed in M5u (D344).

## Level Seven, played by hand (the owner, same day)

Won with one life of nine left, by shutting the boss in. Seven times caught by the boss, once by the guard; the guard knocked out four times.
Nine walls dropped: eight missed, so the boss was never dazed and its pounce is still untried by hand. Offered, not decided: the cross
lights up when a wall would hit, and a longer rest after a catch. Both built in M5v.
