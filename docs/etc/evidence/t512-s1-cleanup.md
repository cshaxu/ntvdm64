# T512 S1 P4 — Exclusion and omission review

Owner direction at 81064b146 requests checking remaining literal-zero
bodies, compressing line padding and removing every file without production
use. This updates the [P3 review](t512-s1-retention.md). The existing
protected-source gate and C2 accounting remain in force.

## Why earlier cleanup did not persist

T483 commit 6e68962b8 removed the 44-line wmmedia2.c. T485 S4 H033
(3a46de9cd) brought back all 3,382 lines from XP. The subsequent
[media layout review](t485-s1/s23-media-layout-review.md) explicitly set
aside the byte-identical sources. That explains this example. It does not
establish the history of every other arm. An identical XP file can still
contain a literal false condition.

## Proposed protected scope

See [physical source ranges](t512-s1-candidates.csv). Scan the P1 tracked
C and header files, splitting at physical newlines, including final runs.
For lines matching a literal #if 0, inspect the next nonblank directive.
Of 73 matches, 43 already start with #error. The other 30 in 15 files
span 7,877 body lines to the next sibling or closing directive, counting
nested groups. These are lexical candidates. Confirm comments, continuation
lines, original blobs and actual conditional structure before editing.
Preserve boundaries and selected alternatives. Replace confirmed disabled
bodies with one explicit #error. Restore coordinates on the selected path,
outside skipped text, with #line only where needed.

There are 136 immediate padding runs after #error Excluded in 61 files
(14,623 lines). Separately flag 1,448 runs of at least three blank lines
in 300 files (27,516 lines). The threshold is a proposed review convention.
All three scans together touch 315 files and 49,853 distinct candidate lines
before replacement. Some ranges overlap. At least five runs reach EOF.
Check comment context, macro continuation and paths through enclosing arms.
Never put a compensating directive inside a comment or skipped arm expecting
it to affect the next active token. Retain ordinary paragraph separation.

The [P1 inventory](t512-s1.csv) marks 126 paths unseen (7,434 lines).
Of these 84 are named dirs, makefile or sources. A literal path scan of
project code, tools and test sources found no direct mvdm-host references
to those paths. Relative lookup, generated inputs, resource search order,
legacy manifest names, alternate profiles and test-only readers must be
resolved individually. In particular host/link/nt_uis.h has a namesake
under host/inc. Preserve production providers. Retire proven unused files
including fastwow.asm if confirmed, preserving original identity and
recovery paths in the ledger for future WHP research. Never remove guest
inputs. The dpmi32/debug.c path overlaps the blank scan.

## Cost and verification

The source range counts are gross exposure, not savings or charged XP diff.
The implementation target is zero new selected behavior differences.
Report raw and charged C2 differences separately including compensation,
and reconcile retired files against the reference population. Verify
selected tokens and diagnostic positions across supported configurations,
the exclusion error behavior, both CPU profiles, indirect dependencies,
the actual layered delivery and release hashes. Keep C1 rules unchanged.
No production edits, tests or package changes occurred during this survey.
