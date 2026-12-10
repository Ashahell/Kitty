# M3a: Harness2 run passes 11/11; a second desktop copy kept on a branch; committed as 4e75ff2

> Source: Harness2 output (`changes.patch`, `build/m3a/report.md`, `census.txt`), the owner's
> review and git output, Kitty session, 2026-12-10
> Collected: 2026-12-10
> Published: 2026-12-10

# Dispatch

Prompt `Docs/Development/dispatch/m3a_host_opencode_prompt.md`: PHASE M3a (host only),
`BOOTS GRANTED: 0`, HEAD `9c70df2`, deltas D105–D110 (flowfield module, the D106 export of
`gate_at`/`gate_open`, the `FfCache`, flowfield tests, the `KSAVE 1` two-slot save, the
`aros-m3a` target). Owner choices: "M3a: flowfield core + save tree (Recommended)" and
"Harness2, free model". Run with `h2dispatch.sh` and `model=opencode/big-pickle`.

# Result

Census 11/11 PASS. `changes.patch`: 12 files, 1548 insertions, 5 deletions. Departures recorded
by OpenCode: the D106 declarations went in `flowfield.h` because `sim_types.h` was not on the
WRITE list; the rooms census reads `pass=42`, not 41 (the prompt's count was wrong).

Independent re-run in a worktree: `make test` rc 0, ubsan rc 0, lint rc 0, `ROOMS PASS`, 46 HASH
lines identical to `main`, `t-flowfield checks=88 fails=0`, `t-save checks=156 fails=0`,
`AROS-M3A PASS` at `und=0 r12=0`, all 14 corpus replays `MATCH`.

# Review

Four findings: (1) `sv_save` never creates `Saves/Kitty/v1/` and the platform layer has no call
for it, hidden by the tests' shell `mkdir -p`; (2) t-save's file cases cannot run on AROS;
(3) `ff_cache_add`/`ff_cache_rebuild` put a ~48 KiB `FlowField` on the stack; (4) a refused
rebuild kept the old field. Owner: "Yes, apply and fix". Fixes 3 and 4 were made (build straight
into the cache slot; a refused rebuild empties the field; new test, `t-flowfield checks=93
fails=0`); 1 and 2 were left for M3b.

# The second copy

Before applying, `main`'s working tree already held a different uncommitted M3a, written between
16:27 and 18:09 by the OpenCode desktop app outside the sandbox (its report: 11/11 PASS,
`t-flowfield` 208 checks, `t-save` 384 checks, declarations in `sim_types.h`,
`ff_cache_rebuild` returning `void`). Owner: "Harness2 patch". That copy was committed to the
local branch `m3a-desktop-backup` as `3ce7cf6` (not pushed), then the Harness2 patch was applied.

On 2026-12-10, committed as `4e75ff2` ("M3a: integer flowfield core and two-slot save codec (Harness2)") and
pushed: `07fb74c..4e75ff2  main -> main`.
