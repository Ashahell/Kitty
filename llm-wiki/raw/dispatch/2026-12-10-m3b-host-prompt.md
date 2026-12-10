# M3b dispatch prompt: the save tree on disk (host only)

> Source: `Docs/Development/dispatch/m3b_host_opencode_prompt.md` and the Harness2 launch, Kitty
> session, 2026-12-10
> Collected: 2026-12-10
> Published: 2026-12-10

Owner request: "dispatch the next most logical task to Opencode, use harness2 if possible. make
sure opencode uses allrelevant skills, consults the llm-wiki, consults the vulkan4aros llm-wiki,
uses the vulkan4aros audit script and does research on the internet if needed".

Authorization: PHASE M3b (host only), `BOOTS GRANTED: 0`, HEAD `1765eb5` (tree `627f990`).
WRITE: `src/include/platform.h` (two declarations), `src/platform/linux/fs.cpp` (new),
`src/platform/aros/fs.cpp` (new), `src/include/save.h`, `src/save/save.cpp`, `tests/t-save.cpp`,
the Makefile; scratch under `build/m3b/`.

What it fixes, from the M3a review: no directory is ever created; `slot_path` always inserts `/`
after the root, and on AROS `PROGDIR:/Saves` is the parent of the program's directory; t-save
uses `std::system` with a POSIX shell line.

Deltas:
- D111: `pl_make_dir(Plat&, path)` (one directory; true if created or already a directory) and
  `pl_delete_file(Plat&, path)` (true if deleted or absent), in new `fs.cpp` files: POSIX
  `mkdir`/`stat`/`unlink` on Linux; `CreateDir`+`UnLock`, `Lock`+`Examine`, `DeleteFile` with
  `ERROR_OBJECT_NOT_FOUND` as success on AROS.
- D112: `sv_path(out, cap, root, rel)` adds `/` only when `root` is non-empty and does not end in
  `:` or `/`; `("PROGDIR:", "Saves")` gives `PROGDIR:Saves`.
- D113: `sv_save` creates `Saves`, `Saves/Kitty`, `Saves/Kitty/v1` in order and never creates the
  root; `sv_load` creates nothing.
- D114: t-save without `std::system`; per-case scratch roots; new cases (fresh install, missing
  root, a file named `Saves`, second save, `pl_make_dir`/`pl_delete_file` results, every join);
  a plant per case.
- D115: `fs.o` objects added to the host and `aros-m3a` t-save links only.

Required reading: the skills `aros-development`, `aros-audit`, `karpathy-guidelines`,
`karpathy-llm-wiki`; the Kitty llm-wiki; the Vulkan4AROS llm-wiki; AROS sources, autodocs and the
web where those fall short, each fact cited in a new report section 7.

Gates (12): S0.pin, S-host, S-ubsan, S-lint, S-rooms (`pass=42`), S-hash, S-save (checks > 156, no
`system(`), S-save.canfail, S-path, S-aros-m3a, S-aros-m2, S-v4a.

S-v4a baseline, measured before dispatch: `bash scripts/aros_audit.sh` in Vulkan4AROS at
`d860867a` (with the owner's uncommitted changes) gives rc 1, `4 error(s), 0 warning(s)`: the
`AUXF_DEVICE fast-BPTR protocol FAILED` line, two `alert dump symaddr` lines (alertextra.c), and
`no resolved AROS toolchain`. The gate passes when no new ERROR appears.

Dispatched 2026-12-10. Launched with `h2dispatch.sh --copy Docs --harvest build/m3b -- model=opencode/big-pickle
secs=10800`; running at the time of this record.
