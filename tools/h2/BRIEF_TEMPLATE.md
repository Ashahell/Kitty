# opencode prompt: Kitty, **<ROUND>** (<one line: what the player or the code gets>) (<date>)

Keep a brief under about 150 lines. The model writes code; `tools/gates.sh` checks it after the
session, so no gate table and no census belong here. Delete this paragraph.

## Owner authorization (read first; opencode never edits this block)

    PHASE: <ROUND> (host only). <why this round>
    BOOTS GRANTED: 0
    GPU: host lavapipe only: VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command
           that creates a Vulkan instance.
    WRITE: ~/Work/Kitty/ at <commit>, only: <files>. Anything else goes under build/<round>/.
    DO NOT EDIT: everything else, in particular <the near misses>.
    GIT: read-only. PACKAGES: install nothing. WEB: read-only.

Don't ask for, infer, widen or grant any authorization yourself. If the work needs something
outside this block, stop that item and say so in the report.

## How to work

- Read at most 20 minutes before the first edit: <three to six files or wiki pages>.
- One small working step at a time. The session can end at any moment; what is on disk counts.
- **Quick check, after each step** (seconds, not minutes):
  `make -s linux tools tests && build/tools/kitty-lint src && build/tests/<suite>`
- Don't run the full gates (`tools/gates.sh`, `make test-ubsan`, `make replays`, `make aros`, the
  room check). They run by themselves on your patch after the session.
- Every file ends with a newline. No comment in `src/` has the word "new" or "delete" before a space (L7).

## Facts (measured, with the commit)

| Fact | Measured |
|---|---|

## Design (D<n> to D<m>: implement exactly)

## Tests to write (in the suite of the quick check)

## Report (`build/<round>/report.md`, at most 40 lines)

1. What is done, per D number, and what is not.
2. Departures from this prompt, or "none".
3. Anything found in existing code that looks wrong: file and line; don't fix it.

<!-- For the owner, not part of the brief:
- A check only this round needs goes in <round>_gates.sh beside the brief: a bash script, run in the
  built tree after the session, exit 0 = pass. Try it first on a prototype or a known-bad copy.
- Launch: tools/h2/h2_dispatch_launch.sh --task <brief> --out build/<round>-run --ref <commit> --model <model>
- Results: build/<round>-run/gates/census.txt, before anyone reads the patch. -->
