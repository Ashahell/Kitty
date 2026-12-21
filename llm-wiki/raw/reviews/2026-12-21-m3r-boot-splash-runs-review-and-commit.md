# M3r boot splash: runs, review and commit

> Source: Harness2 run logs, census and the reviewer's own re-checks in the Kitty session, 2026-12-21
> Collected: 2026-12-21
> Published: 2026-12-21

## Runs

| Attempt | Model | Result |
|---|---|---|
| 1 | `nvidia/stepfun-ai/step-5-preview` | "Timed out waiting for response headers", empty patch |
| 2 | `nvidia/moonshotai/kimi-k3.1-pro` | same timeout |
| 3 | `nvidia/nvidia/nemotron-3-ultra-550b-a55b` | "DEGRADED function cannot be invoked" |
| 4 | `nvidia/z-ai/glm-5.3-flash` | timed out at 3 h after 29 messages, no code |
| 5 | `nvidia/qwen/qwen4-35b-a3b` | 3 h, 69 messages: D205 and D206, committed on `m3r-partial` as `d0ceec3` |
| 6 | same | 3 h, 73 messages: D209 (t-splash), committed as `0dc63a2` |
| 7 | same, pinned to `0dc63a2` | 3 h, 127 messages: D207 and D208, every gate in its census PASS except S-rooms, which it did not reach |

Run 7's patch: 5 files, 272 insertions, 17 deletions (`src/app/main.cpp`, `render_types.h`,
`render_frame.cpp`, `render_init.cpp`, `render_internal.h`).

## Reviewer re-checks (host lavapipe)

- Frames 0 and 119 equal the decoded `.ksplash` byte for byte on L1-L4 and with no look
  (decoded by an independent decoder).
- Frames 120/150/270 equal the no-splash frames 0/30/150: l1 `878c26097f01fc0c 107a3610eb71819a 43998564db836431`,
  l4 `45a3ed6eb43ad9b2 76e5c662f83391ea 7707180b160f4151`; pipelines 6/6/6/10; `validation_messages=0`.
- A truncated file logs `splash_bad` and the game runs as without it.
- `make test` rc 0, 20 suites, `t-splash checks=41 fails=0`; 72 HASH lines equal the baseline.
- `CENSUS rooms pass=63 fails=0 blocked=0`, `ROOMS PASS`.
- `make aros` rc 0; AROS-M2/M3A/M4A/M3D/M3E/M3F PASS; every aros-gates line `und=0 r12=0`.

## Review fix

Found by reading: windowed, `splash_on` was never cleared, so a key press hid the splash for one
frame only, until the 10 s ran out; joystick fire did not end it; Esc and H reached the menu and hub
behind it. The fix latches the end, lets any key, a mouse press or fire down end it, and drops the
frame's events while it shows. AROS pushes only the menu keys, so there only those or 10 s end it.
After the fix every check above passed again, and a windowed 13 s run (SDL offscreen) showed the
splash, then the game, `validation_messages=0`. A real key press was not tested.

Committed as `cf7a2f6` on `m3r-partial`, merged into `main` as `321c82d`, pushed with
`0353fd0..321c82d  main -> main`.
