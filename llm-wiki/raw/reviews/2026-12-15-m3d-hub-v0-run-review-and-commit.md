# M3d (Hub v0): dispatch, run, review and commit (2026-12-15)

> Source: Claude Code session; prompt Docs/Development/dispatch/m3d_hub_v0_opencode_prompt.md; run output build/m3d-run/; review worktree build/m3d-verify/
> Collected: 2026-12-15
> Published: 2026-12-15

On 2026-12-15 the owner asked to "dispatch the next most logical task to Opencode, same rules".
Hub v0 was chosen: the M3 item the accepted splat/flowfield delta names as the flowfield's first
reader (F1: "one field per hub place, all residents read it"). The round was host only, pinned
at `d51d232` (tree `bc58591e`), dispatched with tools/h2/h2_dispatch_launch.sh on
nvidia/stepfun-ai/step-5-preview, output build/m3d-run/, deltas D135–D139.

Design in the prompt: a `.hub` file (HUB, ROOM, PLACE ×1..4, NYBBLE ×1..16 with route=
place:dwell, 1..8 stops), parsed host-side by tools/hub_parse in room_parse's Guru-line style;
residents in ascending id order step WALK → DWELL → next stop (wrapping), one cell per
TICKS_PER_CELL along ff_dir, STUCK when the place is unreachable until hub_rebuild; a resident
d cells away enters DWELL on tick d * 8 + 1; residents don't block each other in v0; hub_hash is
FNV-1a 64 over values, separate from hash_state; World unchanged.

Run: h2run exit 0, report written (the prompt asked for the report skeleton first, after M3b
and M4c timed out before their reports). Census: `CENSUS chain ok gates=11 pass=10 fails=0
blocked=1`. S-v4a was BLOCKED: the sandbox denied the Vulkan4AROS repo ("Permission denied:
external_directory"). Departures: the .PHONY line also gained the missing aros-m4a; engine
pattern rules for src/hub/; floors for PLACE and NYBBLE counts with their own fixtures.

The run also found that `make linux` / `make aros` already fail at `d51d232`:
`No rule to make target 'build/linux/obj/session/session.o', needed by 'build/linux/kitty'`.
Confirmed on main. A separate session was proposed and started for it.

Review changes before commit:
1. HubState held the derived field cache and the BFS queue (FfCache plus a GRID_W * GRID_H u16
   queue, about 230 KB) beside the residents, so every state copy carried them. They were split
   into `HubFields` (cache, queue, room size); `HubState` is the tick and the residents. API:
   hub_fields_build, hub_init(HubState&, HubFields&, ...), hub_tick(HubState&, const HubFields&),
   hub_rebuild(HubState&, HubFields&, const World&). The copy-at-5000 test now rebuilds its own
   fields from the World.
2. hub_init validates the HubDef (dwell 0, a stop's place out of range, a start cell outside the
   room, no stops), since a HubDef need not come from the parser; 6 new checks.

The four HASH lines were unchanged by the review changes: `HASH hub.corridor 770643b594d608e1`,
`HASH hub.wrap 3fa235176ee2001e`, `HASH hub.walled 7aa70fff90bc0dad`,
`HASH hub.v0k d716cff06d6a71d7`. The 5 plants re-run against the changed code:
`S-canfail plants total=5 failing=5`.

hub_v0: places clock 2,2, shop 9,2, well 2,6, gate 9,6; residents ada, bo, cy, dee, ed, fay, each
with a 4-stop route over all four places.

Gates on main after applying: make test rc 0; `t-hub checks=119 fails=0`; make test-ubsan rc 0;
kitty-lint src rc 0; `CENSUS rooms pass=45 fails=0 blocked=0`; the 60 existing HASH lines
identical to main before the patch; AROS-M2 PASS, AROS-M3A PASS, AROS-M4A PASS, AROS-M3D PASS,
every aros-gates line `und=0 r12=0`. Vulkan4AROS audit run here at `fc9f102c`:
`Audit complete: 0 error(s), 0 warning(s)`.

Committed on 2026-12-15 as `978ebd7` ("M3d: Hub v0 — residents walk the per-place flowfields").
