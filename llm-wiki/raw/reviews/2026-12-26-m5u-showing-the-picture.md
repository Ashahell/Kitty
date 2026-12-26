# M5u: the two timing faults in showing the picture

> Source: this session, 2026-12-26, after the owner: "Fix the timing faults"
> Collected: 2026-12-26
> Published: Unknown

- **D344**, in `blit_to_swapchain` (`src/render/render_frame.cpp`):
  - The swapchain image's first barrier started from `TOP_OF_PIPE`, but `r_present` waits for the acquire at `TRANSFER`. So the image could
    be changed while the window system still read it. It now starts from `TRANSFER`.
  - Nothing ordered the black clear and the blit of the picture after it. On hardware the black could land on top. There is a barrier
    between them now.
- **Checked from now on:** the live gates M4k and M4l run with the validation layer's synchronisation check
  (`VK_LAYER_VALIDATE_SYNC=1 VK_KHRONOS_VALIDATION_VALIDATE_SYNC=1`). M4k has 27 FAIL lines on the code before the fix and none after it;
  M4l was only run with the check after the fix. The gates are on this machine only (`Docs` is ignored by git).
- Nine gates 9 of 9; live gates M4g to M4l, M4n, M4o, M4p, M5g, M5j, M5q pass; M4m not run. AROS build passes, aros_lint 0 ERR 0 WARN.
- Speed of the detailed town, one 6 s run each: 183 frames, and 246 with four threads (189 and 247 before; not repeated).
- Never seen as a visible fault: lavapipe draws in order. Not run on AROS, the Dell or a real graphics card.
- The next free decision number is D345.
