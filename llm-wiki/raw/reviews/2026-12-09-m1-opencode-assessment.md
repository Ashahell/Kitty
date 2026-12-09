# Assessment of OpenCode's M1 work, and the testing rule it earned

> Source: Claude Code assessment given to the owner after the M1 review (fixes `160a89f`), 2026-12-09
> Collected: 2026-12-09
> Published: 2026-12-09

# Rating

7/10: careful, honest engineering, but the tests mostly confirmed what the code already did
rather than hunting for what could break.

# Strengths

- Disciplined process: each change came with a written record, a wiki entry and repeatable
  checks.
- Honest about failures: OpenCode tested whether its own AROS cross-compile check could fail,
  found that a check which never ran was reported as FAIL rather than BLOCKED, and fixed it.
  It marked the earlier wrong "toolchain absent" claim as outdated rather than rewriting it.
- Solid core design: fixed-size game state checked at compile time, a room compiler with
  line-numbered errors, and every solver move replayable.
- The Vulkan4AROS fix (`739b9ce4`) found the root cause, added a test that crashed before the
  fix and passes after, added a new audit check, and reported the four existing audit errors
  truthfully.

# Weaknesses

- Tests stopped just short of the edge cases. The snapshot tests ran 500 ticks against a
  512-tick input log, so the full-log code never ran, and that was where the bug was. No test
  rewound twice. Every room's permit door had exactly one permit, so the drain bug could not
  show up.
- Dead code went unnoticed: the fork-join gate's dead-clone check could never run, and the
  gate opened with no clones at all.
- Ten seconds of play would have broken rewind, the game's central mechanic.
- One overstated claim: "audit passes" in the Vulkan4AROS commit depended on the host ICD
  having been built first; without it the new check is skipped with only a warning.

# Advice for future dispatches

Require one test at each capacity limit and one rewind-then-continue sequence for every new
stateful module.
