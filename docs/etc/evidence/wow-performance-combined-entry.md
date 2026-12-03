# Combined field publication and single entry materialization

## Question and boundary

Does deferring Button/Edit host graph materialization until the original first
ValidateHwnd compose with committed partial field publication? The baseline is
e97f02e73. Only the isolated state/entry objects differ; native observation,
callback publication and original validation remain. No production source is
changed by this experiment. Original ButtonWndProcA/W in btnctl.c and
EditWndProcA/W in editec.c validate before the first WND read. Other entries keep
their existing preparation. No original source or guest bytes were modified.

## Repeated visible results

All 13 lifecycle fixtures and 12 visible ABBA flows passed. All changed frames
were reviewed, including final frames; SOL 13, Custom 8 and Scores 12 controls
were complete. Custom OK and 16/30/99 and all three score records were present.
Two samples per variant/case; complete-frame times are sampled upper bounds.

| Case | Open ms baseline/candidate | Complete frame ms | Close ms |
| --- | --- | --- | --- |
| SOL | 543.57 / 486.63 | 859.5 / 718.5 | 269.26 / 204.94 |
| Custom | 208.82 / 244.48 | 313 / 343.5 | 122.82 / 107.55 |
| Scores | 227.39 / 189.78 | 382.5 / 297 | 114.62 / 111.63 |

| Opening work | SOL baseline/candidate | Custom | Scores |
| --- | --- | --- | --- |
| Fresh row checks | 48196.5 / 2468 | 18460 / 1128 | 10033.5 / 1151 |
| Keyed reads including checks | 103187.5 / 60642.5 | 47378 / 28696.5 | 26551.5 / 19157 |
| Full transactions | 29 / 29 | 15 / 15 | 17 / 17 |
| Full transaction rows | 22641 / 16855.5 | 5673 / 5673 | 6485 / 6536 |
| Local precheck captures | 4663.5 / 5240.5 | 2454.5 / 2273.5 | 1692.5 / 1878.5 |

No partial commit failed. Variable desktop rows remain a confounder; the SOL
row difference is not evidence that this entry change removes topology growth.
Capture counts exclude fallback acquisition and cannot prove total native
queries fell. The entry change removes a redundant O(N) pass; overall graph
work and retained storage remain O(N), with no new persistent cache.

## Controlled counterexamples

Fixed 600 owned-window SOL ABBA (four runs, private desktop, NoCapture): opening
846.65 to 813.70 ms; closing 333.90 to 299.31 ms; closing game-thread CPU 320.5
to 273.5 ms. Opening checks 79727 to 3778, full rows 18438 to 18126.5. Closing
full rows remain 9417. The earlier 600-window close degradation did not recur
in this series; it is not proof of universal improvement.

Custom visible opening was slower. A reverse-order BAAB with 300 owned windows
(four private NoCapture runs) still gave opening 231.30 to 257.51 ms and game-
thread CPU 187.5 to 218.5 ms, while closing improved 119.67 to 109.90 ms. Opening
checks fell 14437.5 to 963 and full rows 4921.5 to 4758. Candidate individual
opens were 286.72 and 228.31 ms, baseline 226.02 and 236.57 ms. Both series are
small, but dismissing the opening result as screenshot noise is unsupported.
Process CPU medians in this controlled series are equal (382.5 ms), unlike the
game-thread split; this does not establish the causal explanation.

## Decision and next evidence

Retain the already committed field repair. Preserve this entry candidate and
its substantial work reduction, but do not label the combined candidate a pure
end-to-end gain or submit it as a completed repair yet. Use matched diagnostic
boundaries to attribute Custom's observation, normalization, publication and
client materialization costs. Distinguish inclusive timers from exclusive
costs and scheduling from work; do not add more blind repetitions as a
substitute for attribution. Consumer-scoped topology and lifetime separation
remain the architectural next step, not solved by this entry change.

[Structured evidence](wow-performance-combined-entry.json) includes per-run
counters, frame hashes, fixture results, package identity and source hashes.
The prior [field repair](wow-performance-partial-fields.md) remains committed.

## Matched cost diagnostic follow-up

Four Custom runs at fixed 300 owned windows used identical native-capture,
normalization, full-project, refresh, commit and client-materialization timers.
The first five reuse the current graph-cost instrumentation; the sixth wraps
the existing client graph function. Both variants use the same diagnostic
objects and unchanged current worker. All four flows passed. A preparation
path-separator assertion and probe include-order compile failure were corrected
and retained; neither is a product runtime failure.

Opening wall times were baseline 236.52/301.31 ms versus candidate
237.27/226.67 ms. Thus the slower candidate direction was not consistent across
this separate instrumented series. It cannot replace uninstrumented timings.
Some visible snapshots have an odd timer sequence: the window became visible
while a timed call was still active. Completed-call totals omit that unfinished
interval. The original controller suspends the selected game thread for the
read; all samples retained reserved=0 (no detected concurrent timer writer).

At observation end, candidate refresh counts were 521/521 versus baseline
521/509; client materialization calls were 133/133 versus 186/177. Client
materialization inclusive time was 97.92/102.63 ms versus 111.48/107.32 ms.
Refresh inclusive times were 216.37/224.86 ms versus 208.48/321.18 ms. These
include the fixed observation tail, so they are not opening latency. No stable
refresh-count compensation for reduced validation was established.

Opening completed-call full-project times were approximately 36-56 ms,
refresh 97-156 ms, commit 47-73 ms, client materialization 53-60 ms; normalization
was only 0.22-0.25 ms. These timers include nested work and must not be added as
exclusive costs or used to claim a precise speedup ceiling. They establish
that normalization itself is not the dominant measured work, and support
consumer-scoped refresh/publication as the next architectural target. The
Custom non-instrumented counterexample remains unexplained; do not relabel it
as proven scheduling noise or an inevitable tradeoff.
