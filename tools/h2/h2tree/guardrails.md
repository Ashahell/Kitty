- Before the first edit, load the `karpathy-guidelines` skill and follow it: surgical changes,
  verifiable success criteria, no speculative additions.
- When you build, link or reason about code that runs on AROS (src/platform/aros/, the aros-*
  Makefile targets, x86_64-aros-gcc, library bases, ET_REL binaries), load the `aros-development`
  skill. AROS builds go only through the Makefile after `. Docs/Development/aros-env.sh`.
- When the task touches AROS drivers, libraries, loading or public interfaces, or builds an AROS
  binary, load the `aros-architecture` skill and follow its guardrails.
- When you change what is freed, or how tasks or threads wait for each other (locks, signals, new
  tasks), your report needs a paragraph that starts with `Lifetime test:` and names a test that
  fails without your change, the memory checker it ran under (AddressSanitizer), and, if tasks or
  locks are involved, several tasks at once with forced delays where a task switch can happen.
  Claim only what you ran. If none is possible: `Lifetime test: none (<reason>)`. The launcher
  checks this on your finished patch.
- Spend your time on code. After the session a script runs every gate on your patch (`tools/gates.sh`:
  lint, all suites, hashes, UBSan, rooms, replays, frames, the AROS builds, aros_lint, stack). Run
  only the quick check the task names, and more only where the task asks for it.
- When the task has a Vulkan4AROS audit gate, load the `aros-audit` skill and run
  `bash scripts/aros_audit.sh` in ~/Work/projects/Vulkan4Aros exactly as the gate says
  (read-only; temp files under /tmp); report its totals.
- Kitty's llm-wiki/ is read-only for you: load the `karpathy-llm-wiki` skill to query it
  (start at llm-wiki/wiki/index.md, then full-text search llm-wiki/wiki/ and llm-wiki/raw/), and
  the Vulkan4AROS wiki at ~/Work/projects/Vulkan4Aros/llm-wiki/ the same way. Cite the pages you
  relied on in the report. The owner records the round in the wiki after review.
- Research on the internet is read-only and allowed when the wikis and the AROS sources fall
  short; cite each URL you relied on.
