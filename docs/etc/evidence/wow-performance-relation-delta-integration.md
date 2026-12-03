# Compact relation delta: measured local gain and formal integration

## Decision

The owner requests retaining verified incremental improvements while continuing
end-to-end investigation. The [candidate](wow-performance-relation-delta-candidate.md)
reduced submitted rows but had a SOL timing counterexample. Matched diagnostic
builds now isolate a smaller worker cost and negligible selection cost; they
do not reproduce an 87-ms transfer into relation processing. Retain this local
work reduction in the independent worktree. Do not label it an overall speedup,
claim the earlier counterexample is explained, or merge/publish to main.

## Matched cost experiment

Both diagnostic DLLs use the same six native counter/timer wrappers, compile
flags, current link graph and unchanged worker. Four private unswitched desktop
runs, ABBA, three SOL cycles each, all 12 pass. The probe pauses the game thread
for counter reads. Times include nested operations and diagnostic overhead;
they are attribution evidence, not replacement product-acceptance timings.

| Opening metric, median of six | Accepted baseline | Compact candidate |
| --- | --- | --- |
| Response until visible, ms | 219.43 | 226.48 |
| Game-thread CPU, ms | 195.5 | 203.5 |
| Refresh inclusive, ms / calls | 108.24 / 289 | 108.14 / 283.5 |
| Host publication inclusive, ms / calls | 56.79 / 289 | 56.20 / 283.5 |
| Worker relation update, ms / calls | 5.656 / 29 | 3.639 / 29 |
| Worker submitted observations | 659 | 32 |
| New selection/allocation/copy, ms | 0 | 0.0454 |
| Client graph inclusive, ms | 13.941 | 14.212 |
| Native capture inclusive, ms / calls | 29.165 / 7074 | 29.315 / 6954.5 |
| Client graph traversals | 146 | 145 |
| Freshness row checks | 3522 | 3506 |

The worker reduction is about 2.02 ms; the added selection costs about 0.045 ms.
This is a small measured component gain. It cannot deliver overall multiples:
the baseline completed worker calls occupy only a few milliseconds of the
opening interval. Refresh includes host publication and native capture; host
publication includes worker and selection. Do not sum table rows or subtract
independent medians as an exact exclusive-time decomposition.

Some boundary snapshots have odd sequence values: an outer instrumented call
is still active and is absent from completed-call totals. Retain those flags
in the receipt. Worker counts match 27 for each first open and 29 for each
repeat; comparison is of those completed worker calls. There were no concurrent
writer errors. The 237/324-ms uninstrumented private result remains a retained
counterexample, not silently reclassified as noise. This experiment narrows the
hypothesis: no large increase appears inside the completed worker relation
updates. Different callback volumes, sampled visibility frontier, native costs
and scheduling still need attribution for total latency.

## Final source boundary

Reuse the precheck's ordered changed identities. Host preparation and name
refresh keep all local observations; an order-preserving linear merge copies
only selected full observations into one temporary worker input. Worker links
and fields still commit atomically. Omitted identities and backing remain
published. Allocation, malformed selection and worker failure occur before
host state swaps, preserving rollback. No new worker export, identity owner,
semantic cache, guest change or original-mirror change is introduced. The
internal host declaration now carries the changed set; a duplicate declaration
was removed. The optional graph-cost boundary matches the updated call.

For L local observations and K changed observations, selection is O(L+K).
Worker preparation/commit row work is O(K) instead of O(L); existing lookup and
class-resolution costs are not reclassified as constant. Relation validation
still depends on H=65536 slots and the union R_K of reachable chains. Native
capture, name work and client-side graph publication remain. Overall temporary
space stays O(H+L), since K<=L: add K*sizeof(observation) copy bytes, reduce
worker row arrays from L to K. No persistent memory is added; peak bytes are
not guaranteed to fall for every K/L ratio. This is not a whole-operation O(K)
claim and does not remove the desktop-size factor from remaining full paths.

## Verification and follow-up

Prototype validation: 13 lifecycle fixtures; 12 visible ABBA flows with every
changed frame reviewed; 12 uninstrumented private SOL cycles; 12 matched-cost
SOL cycles. Original opening relation rows were SOL 410/480 to 28/28, Custom
122/122 to 15/15, and Scores 173/173 to 24/24. The earlier candidate record
retains all visible timings, complete-control bounds and private counterexample.

Formal cached full build and all 13 actual-source lifecycle fixtures passed.
The final coherent package passed SOL Options, Custom and Best Scores smoke
flows; all eight changed frames were reviewed. First complete control frames
were SOL 625 ms (prior incomplete 547), Custom 360 ms (250), Scores 281 ms
(203). These are single-run upper bounds, not new comparative medians. All
controls, Custom OK text/values and score records/buttons are complete, and
all flows closed and restored parent response. Source, executable, package and
frame hashes are in the receipt. Documentation governance and relative links
passed. The diagnostic DLLs are not published as the accepted product package.

The larger target is repeated refresh/host publication and client reachability,
not another isolated worker micro-optimization. Private desktop measurements
do not establish the relative costs on a populated visible desktop. Repeat
cost attribution with controlled unrelated-window populations before ranking
those larger components globally. Trace initiating messages/callers and distinguish
identity, native field freshness, host-only private writes, relationship
reachability and name refresh before reducing publication scope. Keep exact
raw-pointer/reentry/retirement behavior; do not replace this work with blanket
skips or a global freshness cache.

[Structured cost, source and package evidence](wow-performance-relation-delta-integration.json).
