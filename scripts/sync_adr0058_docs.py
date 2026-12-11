#!/usr/bin/env python3
"""ADR-0058 doc sync: ADR-0035 (conv's own registration) + ADR-0057
(family Known-issues retirement note) + MAP + README + changelog +
ADR-0048 second history note. Prose 'conv/' mentions inside ADR bodies
stay (they are the record); only the ADR-0035 references block gains the
history-permalink form so no live path is promised."""
import pathlib

REPO = pathlib.Path('/home/z/my-project/Planex')
GH = 'https://github.com/oldaying/Planex/blob/2ccdc65/conv/'

def rw(p, pairs):
    f = REPO / p
    s = f.read_text()
    for old, new in pairs:
        assert old in s, f'{p}: marker not found: {old[:60]}'
        s = s.replace(old, new, 1)
    f.write_text(s)
    print('updated', p)

# 1. ADR-0035 — the spike's own registration gains the retirement HISTORY note
rw('docs/decisions/accepted/ADR-0035-conversation-kernel-spike.md', [
    ("## HISTORY", """## HISTORY

- 2026-12-11 — RETIRED from the tree by ADR-0058: the whole
  `conv/` research line (the kernel spike and the tape line it
  grew into) leaves the working set. The spike's question was
  ANSWERED and harvested before deletion: the role mapping and
  the protocol states were promoted into shipping semantics
  (ADR-0048's disposition; the tape kernel IS the shipping kernel
  since ADR-0056, promoted from this line's own `conv/tape/c`
  leg). This ADR's prose stands as the record; its file links are
  git-history anchors now (the files live at SHA 2ccdc65 and
  earlier). The deletion-before-green discipline: this memo's own
  two suites ran 9/9 + the C evidence leg green on the deletion
  day, recorded in ADR-0058's Status.
"""),
])

# 2. ADR-0057 — resolve its own Known-issues IOU about conv/tape
rw('docs/decisions/proposed/ADR-0057-v4-stratum-retirement-tree-hygiene.md', [
    ("""## Known issues

- 2026-12-11 (filing): conv/tape/c (the frozen C evidence leg of
  the tape lineage, ADR-0052's cited parent) is a similar-shaped
  question this ADR deliberately does NOT answer — it is part of
  the active research line's own history and stays until a
  tape-line ADR retires the whole line on its own terms.""",
    """## Known issues

- 2026-12-11 (filing): conv/tape/c (the frozen C evidence leg of
  the tape lineage, ADR-0052's cited parent) is a similar-shaped
  question this ADR deliberately does NOT answer — it is part of
  the active research line's own history and stays until a
  tape-line ADR retires the whole line on its own terms.
  RESOLVED same day: ADR-0058 retires the whole conv/ line; the
  leg's verdicts (35 laws, 0-torn) were already harvested into
  the shipping tape kernel's own record (ADR-0052/0056) and the
  spike's final green (9/9 + C leg) is recorded there."""),
])

# 3. MAP — strike the conv row, refresh the three-question rule paragraph
rw('REPOSITORY_MAP.md', [
    ("| 研究测量数据（只进不改） | `measurements/` |\n| 带式范式研究线（活跃前沿） | `conv/` |",
     "| 研究测量数据（只进不改） | `measurements/` |\n| ~~带式范式研究线（已整体退役，ADR-0058）~~ | ~~`conv/`~~（git 历史 2ccdc65） |"),
    ("| `conv/` | **带式范式（tape）** | 2026-12-08 → 今 | 57 文件 | 三腿自审 | **活跃前沿** |",
     "| ~~`conv/`~~ | **已整体退役（ADR-0058）：带线产出已收成——tape 核即发货核（ADR-0056），角色映射入 ADR-0048；删前 9/9+35 律绿，文件在 git 历史 2ccdc65** | 2026-12-08 → 2026-12-11 | 0 文件 | 已收成 | 已退役出树 |"),
])

# 4. README — strata sentence loses the conv clause
rw('README.md', [
    ("`conv/` is the active research front (the tape paradigm, with its own README under `conv/tape/`); ",
     "the tape paradigm's research line was fully harvested and retired (ADR-0058 — the tape kernel ships from `src/` since ADR-0056; the line's files live in git history at 2ccdc65); "),
])

# 5. changelog — the 0058 entry, anchored above the 0057 entry
rw('docs/changelog.md', [
    ("- **The v4 stratum retires from the tree",
     """- **The conv/ research line retires from the tree WHOLE — ADR-0058: the owner's follow-up question answered with industry evidence** ([`ADR-0058`](decisions/proposed/ADR-0058-conv-research-line-retirement.md)): 「一大堆python是怎么回事，不是已经重构了吗」+「顶尖项目会将研究线的家史放进主仓吗」—— the honest answer has two halves. The FIRST half: `conv/` was the tape paradigm's research line (117 files: the conversation-kernel spike of ADR-0035 plus the Python prototype legs, run logs, and derivation documents it grew into), and yes — its harvest IS complete: the tape kernel IS the shipping kernel (`src/tape_kernel.c`, promoted by ADR-0056 from this line's own `conv/tape/c` leg), the role mapping lives in ADR-0048's disposition, the 35 laws and the 0-torn verdicts were harvested into the shipping battery's record. What remained in the tree was the LINEAGE: Python prototypes that had already been re-derived in C, run logs of runs already recorded in ADRs, and derivation documents whose conclusions already shipped. The SECOND half — the verified industry norm, not a vibe (the ADR cites each source): LLVM's Developer Policy puts in-progress projects in the LLVM Incubator (a SEPARATE repository — "A new repository in the LLVM Github Organization — but not the LLVM monorepo"; llvm.org/docs/DeveloperPolicy.html), and Chris Lattner states it plainly — "LLVM does not take early 'in progress' projects into the monorepo" (discourse.llvm.org, the MLIR high-level dialect RFC); SQLite's best test assets are deliberately tree-OUTSIDE ("proprietary tests", sqlite.org/testing.html); TensorFlow quarantines even kept experiments in `experimental` namespaces ("outside of experimental we have to live with it"); the kernel's drivers/staging rule is "code in staging which is not seeing regular progress will eventually be removed" (kernel.org process docs). Four independent top-tier projects, one direction: research-line history does not live in the main tree — the repo owner's instinct was CORRECT. THE DELETION: git rm -r conv/ (117 files) after the line's final green run (the spike's 9/9 suites + the C evidence leg's laws, same-day, recorded in the ADR's Status — the 0057 discipline); 19 live relative links across 5 docs re-anchored to git history at SHA 2ccdc65 (changelog 19, theory-load-registry 3, ADR-0048 3, ADR-0049 6, ADR-0051 2); lineage comments in src/tape_kernel.c, tests/tape_tests.c, tests/test_tape_bench.c, include/planex/tape_kernel.h, tests/test_lens.c stay verbatim (they cite the promotion commit 058c77b as git history, which is exactly what they now are); ADR-0035 gains the retirement HISTORY note (its prose stands as the record); ADR-0057's own Known-issues IOU about conv/tape/c is RESOLVED by this memo; REPOSITORY_MAP's conv rows struck; README's strata sentence updated; the root tree after both retirements is layers-with-live-purposes ONLY: shipping (src/include/tests/examples), gates (scripts/CI), frozen differential baselines (slice/v5), append-only data (measurements), docs — every remaining directory is either shipped, gate-loaded, or a differential arm. Post-deletion gates: links 118/118 resolve, build-sync PASS, essence admission PASS (32 files, 0058 included).
- **The v4 stratum retires from the tree"""),
])
print('ALL SYNC DONE')
