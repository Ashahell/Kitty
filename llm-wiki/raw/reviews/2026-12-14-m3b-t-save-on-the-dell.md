# M3b's t-save on the Dell: checks=182 fails=0, twice

> Source: the Dell run in the Kitty session, 2026-12-14: jobs against the owner's `dellvm` spike
> server (spool `~/Work/Opencode/build/dellvm/spool`), agent `e6320`, session 3017. Logs under
> `build/m3b-dell/` in the Kitty repo.
> Collected: 2026-12-14
> Published: 2026-12-14

Owner's go-ahead: "Yes, run it". Binary: `build/aros-m3a/t-save` from the M3b test worktree
(`main` plus the second run's patch, not applied to `main`), sha256
`9fe5b67781d80ef46885fdf090582dbf4a05b35602180a494620723bf020d1e1`, put to `RAM:m3b/t-save`
(`sha_ok=True`). Script `m3b.aros`: `Stack 1048576`, `CD RAM:m3b`, t-save run twice, each
redirecting to its own log, then `List` of the scratch tree. No reboot; everything in `RAM:m3b/`,
which nothing created beforehand except `RAM:m3b/out`.

Result: `Execute RAM:m3b/m3b.aros` rc=0 (223 ms). Both runs: `t-save checks=182 fails=0`,
`PASS t-save`, `rc=0`; the host's count is the same (182). t-save made its own scratch tree
through `pl_make_dir` (`CreateDir`) starting from `RAM:m3b` with no `build/` folder; the fresh-install
case left `RAM:m3b/build/m3b/scratch/fresh-install-253854/Saves/Kitty/v1/progress.a`.

Each run adds a new suffixed scratch folder per case (`fresh-install-253854`, then
`fresh-install-253855`): the platform layer has no directory delete, so old scratch folders are
not removed. The host worktree held 60 such entries after its runs.
