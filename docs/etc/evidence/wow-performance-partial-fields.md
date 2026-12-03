# Partial field publication in Win16 window observation

## Question and implemented boundary

Can an ordinary native return publish changed window fields without rebuilding
all observed relationships? This isolated experiment uses the current committed
performance repairs as its baseline. The separate button/edit entry candidate
is excluded, so its row-check savings are not credited here.

After sampling known local windows, unchanged identities, links and class
metadata allow the existing worker field-update API to commit only changed
field rows. Name buffers and retirement tickets are prepared before that commit;
the subsequent host field/name swaps cannot fail or call application code.
An omitted window is not retired. Unknown roots, changed relations/classes or
identities retain the existing full acquisition path. Original source mirrors,
guest bytes, worker ABI and full-view validation are unchanged.

This is the field portion of partial observation. It does not yet solve the
transient creation/message-tree amplification or implement partial relation
updates. [Creation ingress evidence](wow-performance-creation-ingress.json)
records why that broader work is still required.

## Repeated visible comparison

ABBA order, two samples per variant and case; all 12 flows passed. Every earlier
changed frame through first complete controls and the final changed frame were
visually reviewed. SOL has 13 controls, Custom 8 and Best Scores 12. Custom OK
and values 16/30/99 are visible; all end-of-observation controls were clean.

| Case | Open ms, baseline to candidate | First complete frame ms | Close response ms |
| --- | --- | --- | --- |
| SOL Options | 532.10 to 380.58 | 789.0 to 562.5 | 209.88 to 186.11 |
| Custom | 340.66 to 266.67 | 500.0 to 437.5 | 96.34 to 135.70 |
| Best Scores | 243.42 to 176.06 | 359.5 to 281.5 | 110.13 to 124.19 |

These medians describe this incremental comparison, not the original recovery
baseline. A first-complete screenshot is an upper bound; two score runs were
already complete at their first capture. Do not claim universal close-time
improvement or a new 2x end-to-end improvement from this round.

## Absolute opening work

Values are two-run medians; fractional counts reflect averaging integer samples.

| Case | Full transactions | Full transaction rows | Partial writes | Keyed reads | Fresh row checks | Local precheck captures |
| --- | --- | --- | --- | --- | --- | --- |
| SOL | 73 to 29 | 25367.5 to 10055 | 0 to 44 | 93532.5 to 94113 | 44099.5 to 44163 | 3809 to 4346 |
| Custom | 33 to 15 | 11304 to 5088 | 0 to 18.5 | 36791 to 30340 | 14808 to 12036 | 1831 to 2019.5 |
| Scores | 27.5 to 17 | 9282 to 5745.5 | 0 to 20 | 23280 to 24146.5 | 8869 to 9221.5 | 1563 to 1736 |

No partial commit failed in these runs. Captured transaction rows include
retained foreign observations; they are not distinct windows or native queries.
Local-precheck captures increased because sampling continues after a field-only
change instead of falling immediately into complete acquisition. This counter
excludes fallback captures and IsWindow queries; an overall native-query
reduction has not been measured. Client graph traversal/checking is a separate
cost and is not eliminated by this repair.

## Closing follow-up

Eight private-desktop NoCapture ABBA runs added exactly 300 owned hidden windows
and removed them after each run. These are closure/response checks, not paint
acceptance. Custom close medians were 130.41 to 113.83 ms (game-thread CPU
101 to 101.5 ms); Best Scores 147.46 to 152.10 ms (CPU 117 to 125 ms).
The direction of the visible close difference was not consistently reproduced.
Custom's visible 157.02 ms candidate sample consumed 94 ms of game-thread CPU;
a baseline 98.42 ms sample also consumed 94 ms. This establishes a substantial
wall-time component outside measured game-thread CPU, not its exact cause.
No claim is made that every close regression has been disproved.

## Complexity and storage

Let N be all observed identities, L known local windows and F changed field
rows. In row-work terms, this branch retains the existing O(L) precheck/name
preparation and replaces O(N) complete projection with O(F) worker field
writes. Existing lookup costs are unchanged. Relation changes still take the
full path; the whole operation is not O(F).

The new temporary field array costs 56*L bytes; no retained cache, identity map
or second lifetime owner is added. It avoids complete-view transaction scratch
on field-only changes, but retained graph space stays O(N). Thus this is not an
across-the-board reduction of every allocation or query counter.

## Validation and retained failures

The candidate compiled and passed 10 ordinary fixtures plus three forced
interleaving fixtures. The first direct link replaced an instrumented words
object and suppressed the terminal test's witness hooks. That invalid setup
failed and is retained; reapplying the repository's exact terminal/callback
witness injections made all three tests pass. No production null fallback or
relaxed lifecycle assertion was introduced.

Integration into this independent worktree changes two adapter sources,
one owner header and the coupled graph-cost instrumentation. The helper uses
an owner-specific semantic name. Cached full build, actual-source 13 fixtures,
and the graph-cost target passed. The coherent isolated package has identifier
`A586C684-F552-4BB3-A482-81F87219378B`; all three actual-source visible flows
passed. All changed frames were reviewed: SOL complete by 703 ms (previous
incomplete 609), Custom 422 ms (328), Scores 343 ms (265). These are functional
integration checks, not a new paired performance comparison.

The initial C: junction launcher failed the build-tree preflight. A physical
O: retry exposed a stale graph-cost source marker; the coupled instrumentation
now times both publication branches and retains its reverse-transform integrity
check. Both failed attempts remain recorded, followed by successful builds.

[Structured evidence](wow-performance-partial-fields.json) retains timings,
frame hashes, fixture hashes, source selection, the 13-image package manifest
and limitations. This is a local independent-worktree delivery, with no main
publication or change to original source mirrors and guest bytes.
