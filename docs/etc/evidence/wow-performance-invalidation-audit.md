# Client graph scale and invalidation audit

## Question and inputs

Continue the owner-authorized independent performance investigation at
11847867c. Determine whether graph algorithms should target relation validation,
cache invalidation, or unrelated-desktop reachability. Product source is unchanged.
The [accepted compact delta](wow-performance-relation-delta-integration.md)
remains in the branch. This evidence extends the
[algorithm inventory](wow-performance-algorithm-audit.md).

## Desktop-scale experiment

Fixed delta-cost diagnostic package and probe; SOL on an unswitched private
desktop. Owned unrelated-window populations were 0,100,300,300,100,0, with three
consecutive dialog rounds per package. All18 rounds passed open/close/parent
recovery. Creation/removal witnesses and package manifests are retained in the
[structured receipt](wow-performance-invalidation-audit.json).

| Opening median, six rounds per population | 0 | 100 | 300 |
| --- | ---: | ---: | ---: |
| Visible dialog, ms | 194.92 | 297.14 | 368.29 |
| Client graph inclusive time, ms | 13.11 | 54.21 | 135.10 |
| Traversals | 147 | 147 | 130.5 |
| Fresh row checks | 3554 | 15960 | 36817 |
| Stored traversal-row copies | 4057 | 18017 | 41773.5 |
| Worker relation rows | 32 | 31 | 31 |

Client row work grows with unrelated windows while traversal counts do not.
This supports prioritizing the desktop-size factor in client materialization,
not further optimizing only the compact worker transaction. Timers are nested
inclusive measurements and cannot be added. First/repeated rounds are retained
separately in JSON; medians mix correlated rounds. Median full acquisitions0
is not a claim that every round performed zero acquisitions. No complete-control
painting endpoint was measured here.

## Invalidation experiment

Added14 diagnostic counters to the existing cost build. They separate empty
cache, root/owner mismatch, fresh-read/key/field failures, publication failure,
scope teardown, new-borrow classes and cache replacement. Both compared builds
scan cached bindings to classify new borrows; this adds diagnostic cost and is
not an accepted production data structure. Counters describe events at different
boundaries and must not be summed as mutually exclusive rebuild reasons.

Baseline SOL opening with100 unrelated windows cleared populated scratch for
already-covered window borrows122,121,128 times across three rounds. New uncovered
window borrows cleared it14 times each. Actual fresh field/state mismatches were
one each; no relation-key mismatches were observed. Class-borrow clearing was0,
so source plausibility alone does not make class-only handling a measured win.

A build-only candidate retains traversal scratch on covered-window or class
borrows. It retains fresh reads, key/field comparison, full publication, exact
pins, scope teardown and uncovered-root invalidation. Three candidate rounds
also passed open/close/parent recovery; both packages created and removed100
owned private-desktop windows. First baseline launch stopped before guest
execution because the staged symbol map was missing; the matching map was then
copied and a new named attempt completed. All attempts remain recorded.

| Opening median, three rounds each | Diagnostic baseline | Preserve candidate |
| --- | ---: | ---: |
| Graph traversals | 142 | 90 |
| Traversal-row copies | 18231 | 11591 |
| Fresh row checks | 16333 | 23595 |
| Per-round sum of copies and checks | 34564 | 35186 |
| Client graph inclusive time, ms | 49.55 | 51.71 |
| Root mismatch events | 4 | 30 |
| Relation-key mismatch events | 0 | 15 |
| Field/state mismatch events | 1 | 30 |
| Open until visible, ms | 399.70 | 289.53 |
| Close through parent response, ms | 97.23 | 121.19 |

Traversal count falls36.6%, but fresh checks rise44.5%; the combined counted
row metric rises1.8%. That sum is not all computation: it excludes publication,
allocation, classification scans and native captures. Absolute opening times
were399.70/480.12/185.82 versus550.02/267.77/289.53ms. One process per variant,
fixed baseline-then-candidate order and correlated rounds cannot establish an
end-to-end improvement. Neither full painting nor Custom/Best Scores is covered.
No product acceptance is inferred from these functional passes.

## Interpretation and next boundary

The earlier lack of key mismatches did not prove topology stable: clearing
scratch first prevented those comparisons. Retaining scratch exposes genuine
key/field mismatch paths and root changes. Counts from a bypassed path are not
proof that the underlying condition never occurs. Root changes and populated
borrow invalidation also represent different semantic questions.

This candidate changes constants but leaves O(C*R) client processing for C
requests and R reachable windows, with R approaching desktop population N.
It retains O(R) scratch and the same pins; a longer cache lifetime is not a
space-complexity reduction. Diagnostic membership classification itself is
O(R) per populated new borrow. It is not ready for formal product inclusion:
we have not demonstrated lower total client work or passed its lifecycle and
visible-control acceptance. The candidate and its exact patch remain evidence.

Next separate the responsibilities before another optimization: exact identity
and lifetime; topology/root reachability; scalar field freshness; and publication
of host-private fields. Inventory actual writers and consumers, then measure
which relation/field changes invalidate which dependencies. A scalar change
should not automatically demand a topology reconstruction, but a topology-only
reuse path must still update affected fields. New-borrow ownership should not
be equated with mutation. Conversely, a cached root being different requires a
coverage argument before reusing its closure. The intended bound is work on
changed objects and affected dependencies, not another full graph scan with a
new label. Preserve original direct-pointer aliases and reentrant retirement.

Current tricolor directed cycle validation is already linear; substituting
Kahn sorting is not an asymptotic improvement. Ordinary disjoint sets do not
supply directed cycle/deletion/ordered-sibling semantics. Transaction-local
sorted reference batches remain a separate O(T*N) retirement opportunity,
but need measured cost attribution before competing with the demonstrated
client desktop-size factor.

No main-tree source, original guest media, shared runtime or production package
was changed. Diagnostic source/binary hashes, patches, manifests, counters and
per-round observations are in the structured receipt.
