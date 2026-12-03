# Win16 multiwindow performance: stage handoff

## Owner request and delivery boundary

The owner requested a stage closeout: squash verified repairs into one commit,
include evidence-backed future investigation opportunities in that same commit,
and let the main worktree take over later. This is the handoff entry point.
It is not closure of the full performance objective or of main's S26 packet.

The handoff branch is `codex/wow-multiwindow-handoff`, with sole parent/base
`fd6871d65`. The original15-commit investigation history is retained unchanged
on `codex/wow-multiwindow-performance` at4ce972866. The squash retains the complete
tracked evidence, including negative experiments, but product code includes only
the accepted repairs below. Ignored diagnostic builds and the unrelated symbols
artifact stay in the independent worktree; none is a runtime dependency.

No main-tree merge, publication or push is performed. Main can cherry-pick this
single handoff commit after reviewing conflicts against its current state.
Do not also cherry-pick the four historical product commits: their changes are
already contained here. Their hashes in older records are provenance, not
additional integration steps.

## Accepted product content

| Historical commit | Included repair | Evidence |
| --- | --- | --- |
| c720c82c0 | Scoped observation reuse, local unchanged handling, identity-only revalidation, retained name lifetime, redundant return-publication removal, sparse menu scratch, terminal-menu refresh removal, pending retirement accounting, compact graph fields; SOL native frame clipping and Custom blank OK PolyPatBlt ABI repair | [Commit checkpoint](wow-performance-commit-checkpoint.md), [original recovery evidence](wow-dialog-performance-20261202.md) |
| e97f02e73 | Publish known field-only differences without rebuilding topology; retain atomic name/field preparation and fallback for unknown identity/class/links | [Partial fields](wow-performance-partial-fields.md) |
| fb9384bfe | Update known relation rows without whole-graph replacement; linear directed chain validation; preserve omitted identities, exact generations and rollback | [Partial relations](wow-performance-partial-relations.md) |
| 11847867c | Linear selection of changed observations; worker prepares/commits K changed rows instead of all L local observations | [Compact delta integration](wow-performance-relation-delta-integration.md) |

Existing low-cost opportunities have been substantially harvested; this is a
reasonable checkpoint. It is not proof that every small optimization is exhausted.
Compact graph fields reduce352-byte observations to72-byte consumed views.
The128-node overlapping-chain test reduced examined edges17024 to1155.
Matched compact-delta work reduced worker rows659 to32 and worker time5.656 to
3.639ms, with0.0454ms selection overhead. These are component measurements, not
multiplicative whole-program speedups. Historical2.53–3.00x complete-control gains
belong to their recorded binaries. A fresh end-to-end2x claim against fd6871d65
has not been established for this complete handoff tree.

## Verification reused and rechecked

This is a history/documentation consolidation. The full staged `src`, `test`
and `tools` trees equal the accepted11847867c versions. The handoff rechecked:

- Last accepted cached full build, fixture build, package stage and smoke exit0.
- All13 fixture binary hashes and their recorded passing lifecycle results.
- All13 accepted runtime image hashes, coherent package
  `E5E26775-FD8E-43BE-8F2C-07954CADCA55`.
- All8 reviewed final smoke-frame hashes for SOL Options, Custom and Best Scores.
  First-complete frame upper bounds were625,360,281ms respectively. These are
  single-run completeness observations, not repeated comparative medians.
- Explicit product-file hash inventory and excluded draft identity in the
  [handoff receipt](wow-performance-stage-handoff.json).

The historical Full33/33 predates later focused repairs. It is not a fresh Full
for this squash. Repeated visible/private comparisons and counterexamples remain
in the linked records; no old timings are relabeled as new tests. Main must build
and validate its actual merged package under its current delivery rules.

## Remaining opportunities, ranked by evidence

### 1. Remove unrelated-desktop work from client materialization

Highest demonstrated scaling opportunity. Fixed diagnostic package,18 SOL
cycles, populations0/100/300: client processing medians13.11/54.21/135.10ms;
fresh checks3554/15960/36817; traversal counts147/147/130.5. Worker relation rows
remain32/31/31. [Scale and invalidation evidence](wow-performance-invalidation-audit.md).

Current work is O(C*R), with R reachable objects approaching desktop population N.
Target after initial required materialization is O(K + affected/new edges) for
K actual changes, rather than rescanning R on every request. Retained identity
space may remain O(R); this is not a claim that all desktop storage can disappear.
Explicit enumeration may legitimately remain O(N).

Separate exact identity/lifetime, topology/root coverage, observed scalar
publication and original private-state synchronization. Use existing generation
records and a bounded pending-change work queue, not a parallel identity owner.
Do not substitute a global dirty epoch followed by another full scan.

Immediate experiment: producer-predicted per-field values versus actual full
reads, with checks still enabled. Cover creation/adoption WW writes, field and
relation transactions, class attachment, retained retirement and guest/direct
host writes. Detect omitted writes before bypassing any checks. One dirty bit
can conceal an untracked write, so it is not a sufficient coverage oracle.

The draft at `build/base-advance-fd6871d65/shadow-writes/page.c` is **unbuilt,
unlinked and unrun**, not an accepted candidate. Its exact patch is retained in
the handoff JSON as evidence to resume without losing work. It intercepts known
primitive writes, records expected bytes on exact-generation records, and adds
coverage counters plus a shadow-only fault injection. Review it before use:
check bulk/scalar stores, module metadata, class atoms, first-read seeding,
retirement and counter sampling. It intentionally scans record lists as a
correctness diagnostic; that overhead is not a proposed production algorithm.

Build from the current worker link graph, add a reader for
`ResearchWriteCoverage[13]`, prove that `RESEARCH_SHADOW_FAULT=1` detects an
intentional expected-value mismatch without modifying guest memory, then run
normal lifecycle and all three application flows. Zero observed mismatches is
necessary evidence, not universal proof of complete writer coverage.
[Field/write ownership](wow-performance-field-dependencies.md),
[primitive census](wow-performance-write-routes.json).

### 2. Attribute refresh scope, entry frequency and main/child differences

Whole observations can expand through a transient Message parent during native
creation. A controlled CBT reproducer and caller evidence establish the ingress;
retaining all observed foreign identities propagates the scope after creation.
[Creation evidence](wow-performance-creation-ingress.json),
[message-tree attribution](wow-performance-message-tree-attribution.json).

Partial relation updates reduce full replacement, but the source of excessive
refresh entries and host/name work is not fully closed. Obtain a same-endpoint
main-window startup versus child-dialog trace:
user action -> message/control -> call stack/reentry -> adapter entry -> roots
and traversed edges -> processed objects -> publication -> visible/complete paint.
Existing main-responsive snapshots and dialog-visible timings are different
endpoints and do not satisfy this comparison. Do not blacklist Message windows
or drop legitimate parent relations merely to reduce counts.

### 3. Batch retirement-reference queries if real closing cost warrants it

For T retiring candidates and N current objects, per-candidate incoming-reference
scans can cost O(T*N). A transaction-local sorted backing-address set could reduce
this to O(N log N + T log T) with O(N+T) temporary space; related replacement
checks may benefit too. Exact backing identity, future edges, failed decommit,
retained readers and rollback remain mandatory. First measure scan counts and
time in actual closes; source complexity alone does not establish priority.
[Algorithm inventory](wow-performance-algorithm-audit.md).

### 4. Complete performance attribution and release-level acceptance

Retain separate timings for opening, all controls painted, disappearance and
parent recovery. Count native captures, full/partial transaction rows, graph
walks, fresh checks, copied/published rows, allocations and work-list sizes.
Report time/space complexity and absolute work alongside medians/ranges.
Use balanced repeated ordering, fixed desktop populations and distinct first
versus repeated opens. Do not add nested inclusive timers as exclusive costs.

Cover SOL Options13 controls, Custom8, Best Scores12; visually verify Custom OK
text and values plus SOL clipping. Test reentry, nested modal scopes, creation
unwind, exact-generation reuse, class changes, retained names and retirement.
Compare the final integrated package against a clearly identified baseline;
do not combine ratios from different packages into a new overall speedup.

## Experiments retained but excluded from product

| Candidate | Observation / reason not accepted |
| --- | --- |
| Combined/deferred button-edit entry | Strong fresh-check reduction, but Custom opening and larger-population close counterexamples remain. [Evidence](wow-performance-combined-entry.md). |
| Preserve cached graph on covered/class borrow | Traversals142->90, checks16333->23595; counted copy-plus-check work34564->35186. Keeps O(C*R). [Evidence](wow-performance-invalidation-audit.md). |
| Scalar refresh in retained topology | Traversals77->49, checks21999->26323; per-round combined work31994->32636. No consistent whole-operation gain or full acceptance. [Evidence](wow-performance-field-dependencies.md). |
| Producer-write shadow diagnostic | Draft only; not compiled or run, does not bypass product checks. Exact patch in handoff JSON. |

Do not promote these into product merely because their source or a functional
smoke exists. Conversely, retain independently verified small gains when they
reduce actual work without shifting the cost elsewhere; overall2x is not a
prerequisite for every useful repair.

## Main takeover checklist

1. Apply only this squash; preserve the historical branch/evidence. Resolve any
   differences against main deliberately, especially coupled provider callbacks,
   worker exports311/312, fixture imports and build selections.
2. Build main's merged source and create its own coherent runtime package.
   Diagnostic DLLs/executables under this worktree's build directory are not
   release inputs. Keep original guest media unchanged.
3. Run applicable lifecycle and app/painting acceptance plus main's required
   integration gates. Reuse the evidence for hypotheses, not as proof of a
   different merged binary.
4. Resume opportunities in order of demonstrated cost, with a falsifiable cause,
   predicted work reduction, correctness boundary and explicit failure evidence.

This closes the requested handoff stage, not the remaining architecture research.
