# Window-graph algorithm audit and repeated close evidence

## Question and inputs

At fb9384bfe the owner asks for algorithm/data-structure improvements beyond
hash tables, including topology and disjoint sets. Audit current source before
choosing another candidate. No product change in this record. The prior
[partial-update repair](wow-performance-partial-relations.md) remains accepted.

## Repeated Best Scores close

Four isolated packages ran ABBA, three consecutive dialog rounds each, all
12 passed. Packages and probe are unchanged from the integrated comparison.
No screenshot capture; the same 15-second observation period precedes close.
These measurements do not replace complete-control frame evidence. Per-variant
n=6 medians mix first and repeated opens; rounds in a process are correlated.

| Metric | Field-only baseline | Partial relations |
| --- | --- | --- |
| Open until visible, ms | 239.93 | 170.54 |
| Close through parent response, ms | 117.97 | 108.41 |
| Close until dialog disappearance, ms | 62.96 | 61.84 |
| Parent WM_NULL response interval, ms | 54.90 | 46.26 |
| Closing game-thread CPU, ms | 101.5 | 93.5 |
| Closing process CPU, ms | 109 | 93.5 |
| Closing full transactions | 4 | 0 |
| Closing full submitted records | 3163 | 0 |
| Closing client graph traversals | 24 | 24 |
| Closing freshness row checks | 4256 | 4062.5 |
| Closing local native captures | 1831.5 | 1723 |

Close ranges overlap: baseline 95.59--140.44 ms, candidate 48.58--118.22 ms.
The earlier 103.89/120.22 result is retained. A consistent closing regression
is not reproduced; this does not prove its cause was only sampling noise.
25-ms disappearance polling and a subsequent WM_NULL response are distinct
measurement components. Parent-response latency can include queued work and
WM_NULL handling; it is not a timer for repaint alone. CPU resolution is coarse.
The 24 traversals and thousands of checks remain a reproducible optimization
target even when all closing full transactions have disappeared.

## Algorithm inventory

Let N be published windows, L local observations, K changed observations,
T retired candidates, R union-reachable relation nodes, H=65536 handle slots,
and C materialization/refresh calls. Lookup costs are separate unless noted.

| Current source owner | Existing row-work structure | Candidate and expected bound | Priority / necessary evidence |
| --- | --- | --- | --- |
| wow_user_borrow_scope.c: research_checked_try / wow_user_borrow_client_graph | Cached reuse checks every reachable row and republishes it; repeated requests remain O(C*R), and parent-to-desktop-to-child expansion can make R approach N. | Separate topology reachability from field publication; propagate a proven change set through a work queue. Target O(K + affected edges) per delta after initial closure. | Highest scope benefit. Inventory all copied-field writers, direct original WND writes, reentrant changes and generation replacement before treating a clean row as authoritative. Instrument dirty set size versus rows actually republished. No blanket skip/cached-freshness assumption. |
| wow_user_object_bindings.c: research_local_unchanged; wow_window_words_binding.c: research_project_observed | Known relation change submits all L local rows although the precheck already identifies changed rows. Worker preparation is O(L), plus reachable validation; host names are separately refreshed. | Pass a compact changed-observation set to the worker while retaining necessary host-name preparation. Target O(K) worker preparation and validation from the union of K roots. | Concrete next bounded candidate. Measure K/L and class/name side effects before implementing; unchanged rows must remain published. Do not conflate reducing worker rows with eliminating O(L) native captures. |
| mvdm_softpc_wow_page_domain.c: collect_retired_windows / page_domain_window_referenced | For each eligible retired candidate, scan current records and their four outgoing edges: worst O(T*N), plus retained-record filtering. | Build one transaction-local sorted list of incoming backing addresses, then batch membership via binary search or sorted merge. O(N log N + T log N), or O(N log N + T log T + N + T); temporary O(N+T). | Measure scan counts and duration in real close paths first. Preserve exact backing identity rather than reused HWND, desktop references, failed decommit, pins and retained-owner rules. No persistent reverse-edge index initially. |
| mvdm_softpc_wow_page_domain.c: page_domain_replace_window_links | Retirement validation scans H slots, then up to T retired identities for each of four edges: O(H+N*T). | Reuse a transaction-local sorted retirement-address set, O(H + N log T + T log T); replacing slot scan requires proven current-record equivalence. | Applies only with nonempty retirement sets; cannot explain a phase merely from source presence. Validate future edges, excluded updated/withdrawn rows, rollback and same-slot generations. |
| wow_window_graph.c and partial_window_links_valid | Three separate functional directed graphs; nonrecursive gray/black traversal already O(N), or O(H+K+R) for partial validation. | Kahn topological sorting is also linear and adds indegree/queue work. No asymptotic gain by replacing the present traversal. Changed-edge-only search may reduce R but requires the preexisting acyclic invariant and complete write coverage. | Keep current linear algorithm until measured constants or a validated incremental invariant justify change. The measured 128-node 17024-to-1155 reduction is already delivered. |

Disjoint-set union answers undirected connectivity. Combining parent and child
edges creates legitimate reciprocal paths, and owner/next have different
semantics. DSU alone cannot decide directed cycles, ordered sibling traversal,
or arbitrary removal and generation replacement. SCC analysis would be useful
for diagnosing a cyclic directed graph, but computing every SCC on each local
update is still O(N+E) and restores the unwanted global factor. A persistent
reverse-adjacency index could make retirement cheaper, but only after every
writer can maintain it atomically; its invalidation cost is part of the design.

## Existing counters support the compact-delta hypothesis

In the two integrated opening samples, relation commits submitted SOL 410/410,
Custom 122/122 and Scores 173/173 rows. The precheck recorded only 73/73,
39/38 and 44/44 changed observations respectively across all local paths,
including field-only work (44/44, 23/23 and 20/20 field writes). This supports
measuring a compact worker delta before inventing a new graph index. It is
not an exact successful-relation K: differences include failed/fallback work,
and live snapshots are not a transaction-atomic receipt. Do not promote the
ratio into a proven complexity or elapsed-time improvement. The next diagnostic
must count the selected set at each successful transaction boundary.

## Next experiment and falsification

First instrument the already-selected changed-observation set and retirement
scan work, using the same final package boundaries and separate timing builds.
Rank by inclusive/exclusive cost without summing nested timers. The compact
worker-delta candidate must reduce actual prepared/committed rows, retain names,
class fields and identity aliases, and pass rollback/reentry/retirement tests.
Reject any claim of overall speedup based only on K/L or theoretical complexity.
The reverse-edge batch candidate proceeds only if retirement scan cost is
material or its independent scaling test demonstrates an admitted worst case.
No user request for algorithm improvement authorizes discarding correctness
semantics merely because an older implementation was expensive.

[Structured runs and manifests](wow-performance-algorithm-audit.json).
