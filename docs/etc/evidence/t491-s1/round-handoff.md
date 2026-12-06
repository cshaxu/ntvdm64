# T491 current-round handoff

## Owner boundary and status

Owner requests a closure commit after this round, then main-worktree takeover.
Do not start another scalar or event experiment in this worktree. This is a
stage handoff, not proof that every T491 optimization opportunity is exhausted.
[Final Full](adapter-lto-full.json) passes 35/35 in one uninterrupted invocation,
with exit0 and all13 final component hashes verified. This round is ready for
closure submission; the broader T491 opportunities remain transferred work.

## Integration scope

Branch: `codex/t491-win31-performance`. Common base with main at this inspection:
`d8eac5606cba7df1b93c8aea029134060452b046`. Main HEAD observed read-only:
`19bddc801df92cc8d09bce45f26ca7ce4f599071`; recheck at takeover.
The final closure commit depends on earlier branch repairs. Do not cherry-pick
only its build flags and assume the cumulative branch has been integrated.
Preserve main's unrelated work; reconcile source and evidence on its then-current
HEAD and run its normal build/publication/Full workflow. No merge or shared
publication was performed by this worktree.

Earlier production checkpoints include canonical EMS original allocation/free
binding `80a216cbf` and single-output resolver `25afd37e6`. The complete
[task disposition table](../../operations/win31-execution-performance-repair-plan-20261204.md#per-task-admission)
and [original-first decisions](original-conditional-dispositions.json) retain
all S-01–S-06, D-01–D-03, A-01–A-06 and V-01 scope.

## This round's change and cost

One production build file, `tools/build/worker/units.cmake`, +3/-3 lines:
`/GL` for host_context and physical_mapping, `/LTCG` for worker linking.
Original CCPU remains `/O2` without `/GL`; runtime source/mirror changes 0,
new persistent state 0. Inspected high-address adapter calls 2→1, saving one
call per high query (10 million calls per 10 million queries), not eliminating
owner TLS access. Query O(1), existing mapping space O(P), unchanged.
Worker file +512 bytes; formal build 89.889 seconds. Mapping model 131000
queries, original EMS/DIB integration and eight library-boundary graphs pass.
See [build and contracts](adapter-lto.json).

## Actual guest measurements

[Full data and frozen identities](adapter-lto-guest.json) record five alternating
pairs per system, 20 samples and 100 matched phase endpoints. Negative percentages are
faster. Pair medians are not ratios of separate variant medians.

| Operation | Win3.1 paired median | Win95 paired median |
| --- | ---: | ---: |
| Startup | -0.67% | -5.16% |
| Open Notepad | +0.41% | +11.45% |
| Open menu | +0.38% | -15.63% |
| Cancel menu | -2.78% | -8.72% |
| Close / restore desktop | -20.59% | +0.65% |

Win95 open varies: paired deltas -233.543, +61.506, +95.888, +107.274,
-220.963 ms. Its separate medians are 662.073→591.236 ms, while paired
median is +11.45%; both are disclosed. This does not establish a uniform
speedup or a repeatable whole-system regression. Existing trace decomposition
cannot attribute guest CPU versus publication/transport/frontend scheduling.
Do not infer those causes or choose only the favorable statistic.

Endpoints are host-observed operation markers to matched EndPaint content,
not physical scanout. Observer cost is recorded, not subtracted. Prior
three-unit LTO results are separate and that configuration is not admitted.

Original Win95 attempt stopped when source installation hashes changed;
functional assertions alone did not qualify that sample. Failed attempt is
retained. Reported Win95 retry uses an owned frozen source, validated before
copy and after each run. Do not pool the two series.

## Remaining work for the receiving owner

- Current two-adapter build flags are admitted for this handoff: formal build,
  contracts, paired measurements and Full35 pass; local call reduction is
  definite, UI gains are mixed. Keep the Win95 open variance visible.
- A-03 W1/W2: diagnostic source prepared, not built or applied in this round.
  [Workload review](scalar-workload-admission.json) shows cross-page words below
  0.0001% in four earlier diagnostic scenarios. Current uninstrumented guest
  candidate comparison is still absent. New production mirror points require
  owner approval. Same-page contiguity is not a concurrent-lifetime proof.
- A-04 event candidate remains diagnostic-only; no mirror approval or consistent
  guest gain. Do not silently apply it. Heartbeat H1–H4 remains rejected and
  spool candidate withdrawn. No new recovery FSM/cache/per-access validation.
- Optional future investigation of Win95 open variance must have a bounded
  causal hypothesis and original-preserving design, not repeated identical
  test series or rollback based on a single metric.
- All newly needed experiments, integration, publication and eventual T closure
  transfer to main after this stage; none are claimed completed here.

## Artifacts and cleanup boundary

Independent formal package: `build/t491-adapter-lto-production/package`,
ID `1236ED89-A01B-4F35-996E-CA754FE3B43E`. Frozen source `O:/tmp/q91` was hash-verified and removed after Full completed
(92,127,653 bytes). See the Full receipt for ownership and cleanup evidence.
O:/WINNT was not changed. The formal package remains for takeover.

Completed A/B staged packages were hash-verified and removed after evidence
archiving (35,607,352 bytes). The unbuilt scalar source copy was also removed;
its patch and identities are in [scalar preparation](scalar-handoff-preparation.zip).
Do not rerun the archival finalizer against removed staged packages; use the
tracked evidence archive or deliberately restage verified inputs.
