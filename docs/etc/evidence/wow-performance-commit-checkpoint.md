# Win16 performance commit checkpoint

## Scope and question

The owner requested committing verified repairs in the independent worktree rather than retaining a mixed uncommitted patch. The checkout base is fd6871d65. Product repair commit: c720c82c0. This checkpoint does not merge, publish or push to the main worktree, close S26, or claim completion of the performance investigation.

## Selected repairs

The product selection includes scoped graph observation reuse, local unchanged-observation handling, identity-only revalidation, binding-scoped name freshness, removal of redundant guest-return publication, sparse menu scratch storage, terminal-menu refresh removal, pending-retirement accounting, and compact graph-field reads. Native dialog-frame adjustment and the WOW64 PolyPatBlt record translation repair the clipped SOL controls and blank Custom OK. Original mirrors and guest bytes remain unchanged. There is no new source import or license change.

The coupled fixture repairs cover retained names, stale generations, graph versus full-view validation, and terminal menu lifetimes. Executable fixtures now register the real task-state provider because they bypass production DLL attach; this fixes the diagnosed null callback in the modal idle path, without adding a production null fallback.

## Verification and limitations

Evidence root: `build/base-advance-fd6871d65` in this independent worktree.

- `graph-field-demand/integration`: cached full build exit 0; rebuilt 13/13 fixtures; coherent isolated package and three original application flows passed. Export 311 is distinct from retained full-view export 139 and field-update export 147.
- `commit-checkpoint/runs.json`: fresh current-source fixture binary verification after provider registration passed 13/13; [binary hashes and exit results](wow-performance-commit-fixtures.json) are retained. The first launcher used an incompatible PowerShell environment and failed to resolve Get-FileHash; retry uses PowerShell 7 and preserves the initial failure logs.
- `entry-single-publication/visible-reviews.json`: all 12 baseline/candidate visible runs were reviewed through complete controls. The six baseline runs exercise the selected product package: SOL 13, Custom 8 and Scores 12 controls. Captured first-complete frames are timing upper bounds.
- Earlier Full 33/33 belongs to `formal-integration/full-retry2`; it is historical coverage, not a new Full of this checkpoint. Later changes have focused verification.

Compact fields retain O(N) time and space, reducing graph observations from 352 to 72 bytes and 512-row scratch from 188416 to 45056 bytes. Scoped reuse and redundant-pass removal reduce actual work but do not eliminate the desktop-size factor. Historical 2.53–3.00x complete-control improvements belong to their recorded binaries and cannot be credited again to each increment.

## Excluded candidate and counter investigation

`entry-single-publication` remains isolated and is not part of the committed product source. Its button/edit entry defers graph materialization to the original first ValidateHwnd. Correctness fixtures and visible flows pass, with a substantial row-check reduction, but timing and transaction behavior still need attribution.

Eight fixed-population ABBA runs passed. Opening-stage averages (two runs per variant):

| Added desktop windows | Full transaction rows, baseline → candidate | Fresh row checks, baseline → candidate | Opening ms, baseline → candidate | Closing ms, baseline → candidate |
| --- | --- | --- | --- | --- |
| 150 | 13606.5 → 13401 | 22448 → 1078 | 586.78 → 594.00 | 142.27 → 146.00 |
| 600 | 44206 → 44444.5 | 75986 → 4094.5 | 1063.93 → 1042.14 | 290.59 → 388.64 |

Raw counts are integers; fractional values above are two-run averages. `captured_records` counts rows submitted to full transactions, including retained foreign observations, not unique windows or native capture calls. Local-precheck capture counters exclude fallback captures. These NoCapture runs do not measure complete painting.

The earlier visible SOL near-doubling does not reproduce under controlled populations. This rejects an inevitable doubling tradeoff, but does not prove measurement noise or identify the root cause. Follow-up must decompose transaction count and rows per transaction, identify fallback causes and desktop population, and explain the remaining 600-window close slowdown. The row-check benefit remains evidence worth retaining; overall time and space are still O(N), with no new retained cache.

[Investigation proposal](../../history/m0-td-retired-proposal-wow-multiwindow-performance-recovery-001.md) retains earlier failures, mechanisms and full timing context. The [companion JSON](wow-performance-population-checkpoint.json) preserves the fixed-population run summaries.

## Message-window tree attribution follow-up

The earlier visible SOL counter difference is primarily rows per transaction:
baseline run 4 and both candidate runs each performed 73 opening transactions,
but baseline averaged 348 rows and candidates 732 rows. These are integer work
counts, not floating-point timing error. The fixed-population results above
already disprove an inevitable doubling from removing duplicate row checks.

Four new isolated diagnostic ABBA runs passed. Complete transaction membership
was recorded, without using logging-heavy runs as performance measurements.
One baseline expanded 344 to 731 rows, while the two candidates expanded
346 to 732 and 340 to 724; the other baseline did not expand. Each expansion
introduced a local native window whose parent was 0x0001000e. A native read
identified that root's class as Message; the desktop root was 0x0001000c.
Graph traversal of the recorded rows found 383–386 objects reachable from the
message root, none shared with the desktop-root reachable set. Rows were unique,
so this is real extra identity coverage, not duplicate accounting.

The existing capture adapter samples parent/child/next/owner. Full projection
starts from all previously committed observations, expands all four relations,
and retains live foreign observations. Thus observing a local message window
can introduce its separate message root and foreign siblings/descendants;
subsequent full transactions keep processing them even when desktop-root
client graph consumers never reach them. Original userk.h also distinguishes
PWNDDESKTOP from PWNDMESSAGE; these are distinct relation domains.

This reproduces a concrete architectural source of scope growth in both
baseline and candidate. It does not prove the exact historical anomalous rows,
whose identities were not logged. Two further diagnostic runs passed without
expansion. Their attempted CaptureStackBackTrace yielded only the diagnostic
frame; the triggering call site is still unproven and must be measured directly.

The next design step is to separate identity admission from consumer-requested
relationship materialization, with explicit enumeration retaining its required
scope. Do not introduce a Message-class blacklist or erase parent links merely
to lower counts. Preserve creation intermediates, original direct pointer
consumers, exact generations, reentry and retirement. First obtain the ingress
caller and construct a controlled message-window reproducer. The 600-window
close regression still requires separate timing attribution: most of its extra
time was in the parent-response ping, with increased game-thread CPU, so it
cannot yet be dismissed as observer sleep noise.

[Membership evidence and hashes](wow-performance-message-tree-attribution.json)
preserve all six diagnostic run results and the precise limitations. Product
source is unchanged by this follow-up; the verified fixes remain in c720c82c0.

## Creation interleaving and ingress follow-up

Four further isolated caller-instrumented SOL runs passed. Both baseline runs
expanded and both candidates did not. Direct caller addresses resolve to
publish_guest_return+0x9f in wow_user_task_lifecycle.c, via its inlined
publish_call_windows. The typed input was WOWExecClass, while refresh_graph
also added all managed process windows as roots. Correlation by HWND identifies
Solitaire on another thread as the window with the transient Message parent.
WOWFaxClass was also present, but had the ordinary desktop parent; the earlier
live commentary inference naming it as the message-window ingress was wrong.

A separately authored bounded native reproducer creates an ordinary top-level
window on an owned thread and holds its CBT HCBT_CREATEWND hook while the
observer reads GA_PARENT. All three repetitions returned class Message during
the hook and the desktop after CreateWindow completed. This independently
confirms that the sampled parent is a genuine native creation intermediate,
not fabricated graph corruption or floating-point precision error.

In both expanding SOL runs, transaction 9 saw the temporary Message parent;
transaction 10 saw the desktop parent, 30.91 and 27.36 ms later respectively.
Nevertheless the separate message root remained through transactions 117 and
114, including after Solitaire disappeared. These are diagnostic observation
intervals, not end-to-end speed measurements. Prior membership evidence shows
hundreds of additional foreign objects in that separate tree.

The source-level amplification chain is now concrete:

1. WOWExec native return publishes a typed window result.
2. refresh_graph adds all managed process windows, including another task's
   still-creating Solitaire window.
3. Native capture records its temporary Message parent; project_graph_attempt
   expands parent, child, next and owner without a consumer-specific boundary.
4. Later transactions start with every previously committed observation and
   retain live foreign rows. Returning Solitaire to the desktop does not remove
   the unrelated message-tree work.

This distinguishes three costs: process-wide acquisition, unnecessary relation
closure, and permanent recirculation of historical observations. Removing row
checks is compatible with fixing those costs; the former does not cause them.
For T full transactions, desktop coverage D and transient message coverage M,
the retained snapshot can impose O(T*(D+M)) row work and O(D+M) storage even after
no relevant root reaches M. Those are bounds for this layer, not whole-program
speed estimates or an achieved complexity reduction.

### Remediation requirements and ordering

First separate identity lifetime from observation scope. The current full-view
commit withdraws absent rows, and low-word guest-handle conversion depends on
retained full identities. Merely dropping disconnected rows would change that
contract; never discard a valid returned handle or a pinned original WND to
make a counter smaller. Likewise, do not rewrite the temporary native parent or
blacklist Message, Solitaire or WOWFaxClass.

Next distinguish a native-return obligation (changed local fields, returned
identities, terminal objects) from a consumer's relation demand. Explicit graph
readers and enumerators establish their required closure; ordinary identity
admission must not imply enumeration of every child of every ancestor. The
existing native-return ablation failures constrain this change: preserve raw
WND reads, callback/reentry publication and pending scheduler return duties.

An isolated implementation must demonstrate all of: stable low-word/full-handle
roundtrips after a graph leaves the active view; retained aliases across reentry
and retirement; correct CBT intermediate observation; explicit enumeration of
message-only windows when actually requested; and ordinary dialog transactions
whose work no longer scales with an unrequested disconnected message tree.
Only after those counterexamples pass should it be combined with the existing
entry pass reduction and rerun for SOL, Custom and Scores, including full paint
and the unresolved 600-window close path.

[Caller, identity and controlled-reproducer evidence](wow-performance-creation-ingress.json)
contains source, run results, exact object correlations and artifact hashes.
No additional product optimization is claimed by this diagnostic checkpoint.

### Next isolated candidate: partial observation commit

The first implementation experiment should reuse the existing identity/backing
owner, not add another cache or window registry. Keep complete-view replacement
for initial acquisition, explicit full enumeration and unsupported mutations.
Add a separate partial-observation commit whose absent rows retain identity and
backing. The existing page_domain_replace_window_links already resolves an edge
target either from a staged update or an existing exact-generation backing;
this is the appropriate atomic commit boundary to extend.

At ordinary native return, capture known local windows and explicit returned
or payload identities. Follow missing relationship identities only until an
already represented exact generation is reached. Do not copy and recirculate
all previous foreign observations as the default input. Existing external
freshness policy already retains foreign fields unless explicitly queried.
The experiment must initially fall back to complete acquisition for generation
replacement, retirement requiring incoming-edge repair, explicit desktop
access, or any unresolved structural condition. It must not label a failed
partial commit successful or fall back after an irreversible partial write.

Causal hypothesis: after the transient parent returns to the desktop, ordinary
transactions need O(L+K) capture/commit work for L known local windows and K
new/explicit dependency objects, rather than O(D+M). Initial unknown closure
can still cost O(D+M); retained identity storage stays O(D+M), while transaction
scratch can fall to O(L+K). No time/space reduction is achieved yet. Full client
graph materialization remains a separate O(reachable graph) cost, so this alone
cannot be advertised as an overall multiplicative speedup.

Falsification cases include: previously returned external HWND16 no longer
round-trips, an omitted row is retired, stale generations attach to new slots,
a parent/sibling consumer observes an inconsistent update, or full-view work
merely moves to another entry. Measure partial rows, missing-target captures,
full fallback causes and total boundary time, then complete the existing three
dialog flows and full-control paint checks. This candidate is not implemented
or included in the verified-repair commit.
