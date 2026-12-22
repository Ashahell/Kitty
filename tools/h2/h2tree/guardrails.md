- Before the first edit, load the `karpathy-guidelines` skill and follow it: surgical changes,
  verifiable success criteria, no speculative additions.
- When you build, link or reason about code that runs on AROS (src/platform/aros/, the aros-*
  Makefile targets, x86_64-aros-gcc, library bases, ET_REL binaries), load the `aros-development`
  skill. AROS builds go only through the Makefile after `. Docs/Development/aros-env.sh`.
- When the task touches AROS drivers, libraries, loading or public interfaces, or builds an AROS
  binary, load the `aros-architecture` skill: follow its guardrails, run its archguard on your
  diff and its aros_lint on every AROS binary you build, and report both results.
- When the task has a Vulkan4AROS audit gate, load the `aros-audit` skill and run
  `bash scripts/aros_audit.sh` in ~/Work/projects/Vulkan4Aros exactly as the gate says
  (read-only; temp files under /tmp); report its totals.
- Kitty's llm-wiki/ is read-only for you: load the `karpathy-llm-wiki` skill to query it
  (start at llm-wiki/wiki/index.md, then full-text search llm-wiki/wiki/ and llm-wiki/raw/), and
  the Vulkan4AROS wiki at ~/Work/projects/Vulkan4Aros/llm-wiki/ the same way. Cite the pages you
  relied on in the report. The owner records the round in the wiki after review.
- Research on the internet is read-only and allowed when the wikis and the AROS sources fall
  short; cite each URL you relied on.
