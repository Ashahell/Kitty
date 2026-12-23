# M4j the rooms in isometric 3D: run, review and commit

> Source: the Kitty Claude Code session, 2026-12-23; build/m4j-run and build/m4j-prep (gitignored)
> Collected: 2026-12-23
> Published: 2026-12-23

## The run

`basalt/qwen4` through Harness2, pin ffb0cf7. It finished the whole brief in about eight minutes: the module, its
test, the Makefile rules and the wiring. The brief was cut small after M4i came back empty: one pure module,
exact numbers, a fixed order of steps, "write files early".

Nine standard gates passed. The round's own gate failed because the gate runner copies only the script, so it
could not find its reference pictures. That was a mistake in the gate script, not in the code; with an
absolute path all 10 gates pass (CENSUS gates=10 pass=10 fails=0).

## The review

No change was needed to the model's code.

- Six rooms during their recorded solutions: 0 of 81920 pixels differ from the prototype.
- Every room at each step of its replay, with and without Kitty's mesh, plus made-up lock states: 4846 frames
  compared with the prototype's module, 0 different; 112 states had wait lines, 36 a deadlock. The most a room
  used was 1176 vertices and 1764 indices, of 12000 and 36000.
- `t-roomiso` (167 checks) passes against the prototype's module and fails against five broken ones: turned
  corners, a gate that never gets lower, no check on capv, a room off the middle, only the first clone drawn.
- The live gate of M4i (hub, chapters, menu, the way back) also passes with `--iso` added.
- archguard 0 ERROR; aros_lint 0 ERR on the AROS program.

## Not done

- Not run on AROS; the speed on the Dell is not measured.
- The hub is still flat, and Kitty is still the placeholder mesh.
- 3D is not the default. The right arrow moves Kitty down and right on the screen; the owner has yet to
  judge that.
