# Proposal — WOW multi-window performance recovery

> Archived planning record (2026-12-03): Accepted and closed; duplicate admission withdrawn.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## Status and owner request

On 2026-10-29 the owner directed that further SOL Options and related WOW
multi-window performance optimization stop in T473 and be queued as a new T.
The owner subsequently moved it directly after Win3.1 interactive performance.
Owner correction2026-12-03: this work is accepted and closed under T486/T487. The later T488 performance admission was a duplicate and is withdrawn. Historical experiments below are retained evidence, not pending tasks.

On 2026-12-02 the owner authorized isolated research, candidate repairs and
measurements in this side investigation, while prohibiting product-code
integration into the main worktree. That authorization does not replace the
active packet or admit a product release. The owner later authorized integrating
verified repairs into the independent performance worktree. That integration is
now built and visibly measured; the owner subsequently authorized main-worktree
integration of squash787d4c175 and fresh merged-package full delivery.

## Owner-directed investigation strategy correction

### Unified design gate after the rootshare experiment

Owner clarification after this design: old validation and publication timing
are not requirements in themselves. Establish the actual reader, field and
required freshness boundary before preserving a synchronization obligation.
An incremental invalidation system must not merely maintain an unnecessarily
strong whole-graph consistency rule more efficiently. Remove work without a
semantic consumer; do not require a new mechanism to replace it. Identity,
observable values and pointer lifetime remain requirements, while whole-graph
validation at every native return is an implementation choice under review.

The consumer audit identifies a concrete semantic split: the four
RevalidateHwnd uses in the captured dlgmgr source consume only null/non-null
identity results. The modal-loop checks guard waiting, continued processing and
final result access; the default-dialog check guards resumption after the
application callback. They do not consume a newly returned relation graph.
The isolated demand-identity interface retains callback-first handle validation,
accepted 16-bit handle forms and the exact generation borrow, but omits graph
preparation. Ordinary ValidateHwnd and explicit graph-demand paths remain
separate. This does not prove that subsequent code never relied on incidental
refresh; those actual field reads remain part of acceptance.

Two directed fixture repetitions distinguish the contracts: a malformed,
unrelated class name does not invalidate identity, while the original data-demand
query still rejects it. Full/narrow handle acceptance, stale/null rejection and
LastError preservation remain asserted, with zero graph walks or checked rows
for the identity queries. This is evidence for deleting an unnecessary
obligation, not replacing it with dirty tracking. Retained-scope lookup cost
must still be counted; the interface split alone does not prove O(1) lookup.

The isolated demand-return deletion experiment removes only the unconditional
host borrow-client-graph publication in publish_guest_return. Guest payload
projection, menu refresh, explicit window-state queries and original control
graph preparation remain. Its initial thirteen existing fixtures pass. This
does not establish complete consumer coverage: suspended original callers may
read retained pointers after native calls without a fresh entry. Each such
requirement must be tied to actual reads, not asserted from the old generic
publication rule. End-to-end repeated measurements are separate evidence.

The owner explicitly rejected further piecemeal optimization: reducing topology
reconstruction while increasing row validation merely relocates the work.
The isolated rootshare SOL comparison confirms this failure mode. During the
matched observation interval, median graph walks fell from 933 to 56, but fresh
row checks rose from 88,206 to 251,350.5. The sum of traversal and checked rows
rose from 258,945 to 261,598.5. Opening improved only from 761.1193 to
702.07965 ms and closing regressed from 267.9428 to 274.18115 ms. These are
different measurement intervals, not additive timing components. Rootshare is
not selected. Neither it nor the built dirtyowned candidate is the architectural
successor. The metadata-noop diagnostic build completed with exit zero; its
runtime experiment is deferred while this design gate is resolved.

The shared cause to remove is the repeated obligation to prove an entire
reachable compatibility graph current at each adapter boundary. Reachability
must preserve original raw-pointer access; it must not itself request repeated
refresh of every reachable record. Initial construction and explicit enumeration
can still require the whole requested graph. Native invalid-region painting is
a separate responsibility and must not trigger compatibility-wide maintenance
solely because a local control paints.

The proposed data flow is:

1. Resolve identity and retain the required generation through the existing
   generation owner. Do not introduce a second window registry. Keep old aliases
   valid for suspended original callers, including nested modal callbacks.
2. Record mutations at their authoritative source. Map changed storage,
   metadata and mapping identities to dependent records using derived indexes
   attached to existing owners. A boundary consumes pending changes; it does
   not rediscover changes by scanning every record.
3. Refresh affected fields. Only a relationship or identity change expands
   structural work to affected edges and newly reachable objects. A text,
   rectangle or flag change does not automatically rebuild topology.
4. Prepare and validate the affected publication set, then publish using the
   existing directional WND/WW merge rules. Reentry must see a coherent version;
   nested mutations remain pending and cannot be cleared by an older refresh.
   Source equality alone does not authorize skipping destination synchronization.
5. Process retirement candidates when their existing references and generations
   permit it. Do not replace lifetime rules with an unconditional scope-exit
   free, or hide a full object-table sweep in the retirement phase.

Field authority and invalidation coverage are the implementation gate:

| Dependency | Required witness and affected set | Current unresolved obligation |
| --- | --- | --- |
| Guest WND bytes and raw relation addresses | Guest and adapter writes identify affected source records; relation changes dirty structural dependencies. | Cover original direct stores and unsupported SAS addresses, not only wrapper calls. |
| Handle and generation identities | Existing creation, replacement and retirement transitions invalidate dependent aliases and edges. | Verify all reuse paths and suspended callers before removing repeated identity checks. |
| Shared CLS and name storage | Storage changes invalidate all dependent observations, including external references. | Bound and measure fan-out; a shared change can legitimately affect many records. |
| Host metadata | Explicit mutation witness at process/thread/module/context-help writers, including atomic commits. | Existing same-value WND writes are incidental witnesses; eliminating those writes must not erase metadata invalidation. |
| Allocation and address translation | Allocation and mapping changes invalidate storage dependencies independently of byte dirtiness. | Same-CR3 PTE remapping and decommit/recommit already defeat byte-only assumptions. |
| Host WND/WW destination | Observe original direct destination writes and preserve field-specific merge direction. | Heap-backed projected buffers have no demonstrated complete write witness; an alternative allocation scheme requires ownership and ABI proof. |
| Native side effects and callbacks | Mark affected records across native calls and reentrant callbacks before dependent original reads resume. | Empty PeekMessage results do not imply absence of sent callbacks or changes. |

This is deliberately not a claim that all writers have been covered. In
particular, host destination writes and externally changed native relationships
must have a demonstrated observation mechanism. Unknown writers require a
declared conservative fallback. Fallbacks must report their cause, scope and
cost; frequent whole-graph fallback on the three target dialogs fails the
architecture goal even if correctness tests pass. Page write-watch is one
possible input, not a proof of complete invalidation or constant-time polling.

Let N be retained reachable records, E their relationships, B synchronization
boundaries, U affected records, A affected edges, R eligible retirements and
W the actual cost of detecting changes. Repeated full validation currently has
an O(B*N) component even when topology is reused. The covered-path target per
boundary is O(W + U + A + R), with topology work absent when relationships are
unchanged. Initial graph acquisition remains at least proportional to the
requested graph; existing fixed-index overflow can make construction quadratic.
Do not claim the target bound until lookup, queue and notification costs are
verified. Retained storage remains O(N + E), with additional storage proportional
to indexed dependencies and pending mutations; this design trades measured
metadata space for avoiding repeated scans, not for a promised memory reduction.

The implementation sequence follows proof dependencies, not another cache
competition: finish the writer/reader and reentry contract; establish complete
change witnesses and reverse dependencies; implement one integrated affected-set
synchronizer with coherent publication and retirement; then compare it against
the frozen correctness-matched baseline and selected rowview. Every stage must
state remaining unknowns before enabling a validation bypass.

The current-source host synchronization review adds concrete interface and
allocation constraints. WW and projected CLS currently share the binding
allocation with reference counts. Watching that whole allocation would also
observe ordinary pin/release traffic; a watched-data layout must distinguish
control metadata from original mutable fields without moving published aliases.
Promotion copies into an already published resource WND and preserves its
address and links, so dependencies must follow the surviving allocation, not
the temporary creation buffer. Allocator changes are not admitted until every
corresponding release path and private extra-byte extent is accounted for.

The current publisher encodes each relationship as an index into the supplied
row array. Merely filtering that array to dirty rows is invalid: unchanged
targets still need stable, retained identities. The integrated design therefore
needs an affected-row publication contract whose targets can refer to existing
retained generations outside that row set. Prepare and validate all affected
rows and targets before committing any; publication must remain non-failing
and callback-free. Preserve the existing outer-scope transfer of exact pins
when nested refresh installs new links. Do not restore obsolete links on unwind.

Finally, retirement scans through the object table's last_handle, not just its
live population. Let H denote that high-water mark: this adds an O(H) scan at
applicable scope exits. An incremental successor must measure and account for
that scan independently; replacing it with pending candidates requires proof
of reference ownership, retry behavior and first-error preservation. Its elapsed
cost fraction has not yet been established. These findings are source contracts,
not runtime evidence or proof of complete direct-writer coverage.

Acceptance covers SOL Options and WINMINE Custom/Best Scores, with repeated
opening, closing and first-complete-control observations. Compare identical
packages and environments, vary unrelated window population separately from
local controls, and include main-window startup under the same completion
definition. Report absolute native queries, graph visits, row checks, mapping
checks, publications, retirement visits, fallback work, and peak/retained bytes
alongside elapsed and CPU time. Include raw-edge alias, handle reuse, shared
class/name, PTE remap, destination mutation, nested callback and retirement
counterexamples. Legitimate external operands and explicit enumeration must
continue to work. Reject an apparent gain that merely moves work into polling,
publication, retirement or fallback. Multiple-fold end-to-end improvement and
removal of unrelated-desktop scaling remain objectives, not established results
of this proposed design.

The owner's subsequent direction is to investigate strategically from the
architecture down, rather than continue stacking local candidates whose timing
benefits fail to hold. Isolated experiments and the main-worktree prohibition
remain in force. New optimization implementation should follow a measured
causal hypothesis and a predicted end-to-end benefit; internal counter reductions
alone are not acceptance. The built dirtyowned experiment has not been run or
accepted and does not change the selected rowview baseline.

The next work is ordered by evidence dependency:

1. Freeze the correctness-matched baseline and selected rowview identities, then
   compare main-window startup and each dialog under the same environment,
   sampling and completion definitions. Separate launch-to-main-visible,
   launch-to-main-complete, command-to-dialog-visible, command-to-all-controls,
   close-to-parent-recovery and post-open observation. The existing observer
   starts its dialog timer after discovering the main window, so it does not
   supply the missing main-startup comparison. Do not relabel its fixed
   observation interval as complete-control rendering time.
2. Trace one causal chain from operation to native/guest message, callback and
   reentry, adapter entry, graph roots, discovery edges, processed objects,
   validation/publication and elapsed cost. Retain parent span IDs, message/HWND
   identity and reentry depth. Record local/external object counts and first
   discovery via parent/child/next/owner, distinguishing explicit enumeration
   from a local lookup that implicitly adds desktop roots. Record aggregate
   work per span rather than logging every pixel or field read.
3. Reconcile exclusive span time against the operation's wall time and worker
   CPU time. Inclusive nested times must not be summed. Keep uninstrumented
   residuals, wait/preemption and tracing overhead explicit. The older deep
   profile already has inclusive/exclusive counters and immediate caller
   addresses, but it is not a current message-to-graph trace. Its timings cannot
   be mixed with later rowview measurements. Use trace-disabled/enabled controls,
   bounded in-memory events and explicit dropped-event counters before trusting
   a new trace.
4. Rank remedies by measured removable cost, not operation count. For each
   proposed removal, state the responsible consumer, why the work is unnecessary,
   the remaining mandatory work and the expected timing ceiling. Apply the
   serial-work bound only to measured, non-overlapping eligible cost; currently
   there is no supported current-candidate percentage from which to promise a
   particular speedup. Test the highest justified architectural change first.

The target architecture separates six responsibilities. Native Windows owns
drawing, invalid regions, messages and real window lifetime. Existing generation
records own compatibility aliases and retirement. Required copied ABI fields
have explicit freshness boundaries. Relationship reachability describes what a
consumer can read, not an automatic request to refresh the transitive desktop.
Explicit enumeration may traverse the requested set. Ordinary identity lookup
must not silently perform enumeration or a whole-desktop synchronization.

Original direct-pointer readers constrain how this separation can be implemented:
retained external views may still require initial O(D) representation. Reentry,
same-HWND generation replacement, pinned retired objects, raw relation validity,
class/name mutation, page translation and host destination changes remain
correctness obligations. The design must identify the actual read set and the
event or boundary that refreshes it; neither severing foreign edges nor assuming
all accesses are interceptable is acceptable. The desired repeated local-dialog
cost excludes unrelated desktop D, even if initial storage or explicit desktop
enumeration remains O(D).

Before each candidate, record a causal hypothesis, predicted reductions in
queries/calculations/bytes, time and space bounds, correctness boundaries,
counterexamples and a falsification condition. Acceptance still covers SOL
Options and WINMINE Custom/Best Scores opening, closing and complete controls,
with repeated timings and desktop-population scaling. Existing failed experiments
remain constraints and do not constitute an architectural solution.

## Problem and retained evidence

Win16 programs are responsive with only their main window, but opening or
closing additional windows can take seconds. The owner observed this in SOL
Options, Notepad Find, Program Manager New Group and Winmine. Current isolated
SOL probes showed approximately two seconds or more per dialog transition.
The existing investigation is
[S11 dialog performance](../etc/evidence/historical-audits/mvdm-audit/s11-dialog-performance/investigation.md.txt);
the exact package identities, timings, negative controls and rejected
experiments are linked there and in the S11 foundation evidence.

Recorded observations implicate repeated project-owned window graph
acquisition and publication but do not identify a complete end-to-end cost
or justify bypassing callbacks, identity checks or synchronization. The
current reference-scan A/B comparison found no clear end-to-end improvement;
its reduced scan complexity is separately documented
[here](../etc/evidence/historical-audits/mvdm-audit/s11-foundation-evidence/atomic-task-retire/execution-check/current-record-reference/review.md.txt).
Do not conflate this investigation with the queued full Win3.1 desktop input
and graphics performance task: workloads and ownership chains differ, though
they may share evidence if measurement establishes a common cause.

## Earlier isolated measurements

The corrected cumulative rowview candidate now has twelve visible ABBA runs
and individually reviewed first-complete and previous-incomplete frames.
Against the same drawing-correctness baseline, full-control medians improve
from 4,117 to 2,055 ms for SOL Options, 2,124.5 to 813 ms for Custom, and
1,468.5 to 656 ms for Best Scores: approximately 2.00x, 2.61x and 2.24x.
Window visibility and closing recovery also improve in all three workloads.
Custom's values and tall OK text/border are complete. Per-variant manifests
are identical across all six runs. Rowview retains the exact-address repair
and has passed the original 13 fixtures and additional fake-edge regression.

This remains two samples per variant/workload on an ordinary shared desktop,
not a guaranteed minimum or tail estimate. SOL's frame-sampling ratio bracket
is approximately 1.95x–2.06x; its point estimate cannot prove a minimum 2x.
Later unrelated screen overlap and focus-decoration changes are explicitly
excluded from first-complete timing. Full-graph dependence on unrelated
desktop windows remained unresolved at that stage; main-worktree integration
was not authorized. The later owner-approved independent-tree integration and
its fresh measurements are recorded below.

A subsequent negative test exposed a correctness defect in sourcepin's cached
graph validation: replacing a relation address with an unregistered allocation
containing the same HWND was accepted by the cached path, while the uncached
traversal rejected it with ERROR_INVALID_STATE. The recorded speedups remain
measurements, but this candidate is not integration-ready. An isolated edgekeys
repair checks exact relation addresses and is included in the newer rowview
results above. The defective sourcepin results below remain historical only.

The cumulative sourcepin candidate completed twelve visible ABBA runs on
2026-12-02. Reviewed complete-control median improvements were 2.99x for
Options, 2.36x for Custom, and 2.01x for Best Scores against a baseline with
the same drawing-correctness fixes; close medians improved 2.87x, 2.22x and
2.26x. These are two samples per variant/workload, with explicit screen-overlap
annotations and equal current Custom values. Earlier series and rejected
experiments remain in the investigation evidence. This is not product
integration or proof of independence from unrelated desktop population.

## Scope and acceptance

The owner-requested [2026-12-02 investigation](../etc/evidence/wow-dialog-performance-20261202.md)
adds frozen-package counters, native-return caller attribution, controlled
external-window population, DPI-correct full-client observations and an
unaccepted isolated candidate comparison. It identifies repeated project-owned
graph acquisition/publication and specifies a staged repair approach. Custom's
blank OK button was traced to the x86/WOW64 PolyPatBlt record stride mismatch;
an isolated adapter candidate restores it and the EDIT borders. HWND visibility
and stable pixels alone are not acceptance. This evidence does not admit an
implementation packet or establish stock-XP performance.

1. Rebind the reproduced workload, installed/isolated package identities and
   current source to admission-time evidence. Measure application dialog
   open and close latency, CPU time and the actual hot paths with bounded
   observer overhead and comparable baseline/candidate conditions.
   The owner's strengthened target is a multiple-fold improvement, with at
   least 2x complete-control drawing as the working target. Every optimization
   round must report time and space complexity (including fallback paths),
   absolute query/computation counts before and after, and repeated elapsed
   times for opening, complete drawing and closing. Distinguish instrumented
   work-count runs from uninstrumented timing runs; neither a cache hit rate
   nor a roughly 20% elapsed-time gain closes this investigation.
2. Trace the dominant cost through original WOW behavior, project adapters,
   native Windows calls and execution ownership. Keep original scheduling,
   callbacks, message and object identities, nested reentry, retirement,
   rollback and the approved external-window snapshot boundary intact.
3. Implement only justified, maintainable improvements. Respect the owner's
   rule: an optimization should reduce code, elapsed time, memory, or improve
   algorithmic complexity without a large net code increase; do not claim a
   user-visible speedup from a microbenchmark or unpaired measurements.
4. Validate normal, failure, nested, concurrent and destruction paths, and
   compare the same multi-window workloads across SOL and other affected WOW
   applications. Preserve immutable guest inputs, source policy and mirror
   exception registration. Run the applicable full product gates before
   publication.

T473 retains its original execution, identity and lifecycle correctness
obligations and its full verification requirements. In particular, the
separately observed `publish-native-return` error 1400 is not declared fixed,
waived, or reclassified as a performance issue by this handoff. Existing
independently justified and verified worktree changes remain subject to normal
T473 review; neither this proposal nor the handoff authorizes a rollback.

## Owner-requested architectural reassessment

The owner explicitly asks whether processing the whole desktop is necessary,
and requests first-principles design rather than progressively faster global
scans. Treat the current full-desktop closure as a hypothesis to remove, not
an original XP requirement. The earlier sourcepin candidate reached roughly
2x–3x complete-control medians in the recorded visible series, but its later
raw-relation regression prevents correctness acceptance. Scaling
experiments still show substantial dependence on unrelated desktop windows.

The frozen implementation adds GetDesktopWindow to every refresh root set,
starts from every previously observed row, then recursively follows next,
parent, child and owner edges. A control therefore reaches the desktop through
its parent and unrelated applications through desktop child/sibling edges.
ValidateHwnd's adapter also constructs a client graph. Graph connectivity has
therefore become the synchronization scope, even when the consumer performs
a local object query. XP's indexed handle validation does not require this
reconstruction. Original pointer-reading behavior and lifetime rules still
need preservation; simply replacing external edges with NULL is not a repair.

The desired ownership boundaries are:

* Native Windows remains the authority for real windows, message delivery,
  invalid regions, drawing/clipping and native window lifetime.
* The existing worker page-domain remains the sole owner of required copied
  ABI observations. Original control-private data retains its existing owner.
* Required local objects and explicitly reached external objects are projected
  for their actual consumers. Existence of a desktop parent does not itself
  request enumeration or refresh of all desktop descendants.
* Identity validation, acquisition of a retained alias, publication of changed
  observations and explicit enumeration are distinct operations. A lookup
  must not silently imply a whole-desktop transaction.

Design work must inventory actual reads/writes of original WND/CLS fields,
including raw relation-pointer dereferences, guest-side copied-field writes,
callbacks and reentry. A dirty flag based only on intercepted APIs is not
sufficient evidence of freshness. Stable aliases, pinned retired generations,
creation rollback and direct malformed-field rejection remain obligations.
Retained observations of external objects may use the existing route-E
contract; unrelated external changes must not gate local painting.

Use L for relevant local windows, X for explicitly observed external windows,
D for all desktop windows, K for serviced boundaries, and delta for objects
whose change set is known. The initial architectural target is to remove D
from ordinary dialog paths, with conservative O(L+X) refresh at boundaries
whose side effects are not fully known. Where a complete change set is proven,
update that set and affected edges in O(delta plus affected edges), preserving
transaction validation and retirement. Do not claim all calls can use delta
or O(1). Explicit desktop enumeration may still cost O(D); painting a local
button must not implicitly request it. Retained projected storage should
scale with L+X rather than an eagerly mirrored desktop.

The initial reader audit qualifies that memory target: original USER16 has
local optimized GetWindow/GetTopWindow paths, and the retained RTL readers
can traverse a desktop sibling chain without an ordinary native service
call. Do not assume every external query can be intercepted for on-demand
population. A preserved initial external view may therefore remain O(D)
storage while ordinary repeated refresh becomes independent of D. Separately
account for initial population, retained storage, actual enumeration and
per-boundary work; reducing repeated work does not prove reduced storage.

Acceptance must vary unrelated desktop population while keeping the app and
dialog identical, and separately vary the dialog's own control count. Report
absolute graph visits, field reads, relation queries, native queries, mutation
publications, temporary/retained memory and repeated elapsed times. Ordinary
open/draw/close work should not grow approximately linearly with unrelated D.
Test actual cross-process operands and explicit desktop enumeration as well,
so independence is not obtained by silently dropping supported behavior.
All implementation and experiments remain isolated; this proposal does not
admit product integration or replace the active packet.


## Measured change locality and remaining design work

The isolated page-level diagnostic found approximately 98.95% of freshly
checked window records touched only pages not written since its observation
baseline, across three SOL openings with 150 unrelated windows. Whole-RAM
clean tests were ineffective: only 2 of 123 repeated-validation attempts were
clean. Therefore a coarse global dirty flag is unsuitable for this workload.
A clean page is not by itself an authorization to reuse a record: allocation,
address mapping, host metadata and native client state need separate coverage.

The publication diagnostic compared WND, WW and resource-class storage before
and after the unchanged publisher. Across three SOL openings it processed
71,180–72,332 publication rows, of which only 51–54 changed any inspected byte.
Approximately 99.93% of row publications wrote back identical values. Counts
are row executions, not distinct windows. This is measured redundancy, not a
claim that an unchecked skip is correct or that time falls by the same ratio.

The next architectural candidate must address all three repeated stages:

* Acquire stable object aliases using the existing generation owner. Avoid
  acquiring and releasing the same whole-graph pin set for each getter, while
  retaining old generations needed by suspended original callers.
* Track dependencies and changes to individual observations. Cover guest
  writes, allocation/remapping and host metadata; unsupported cases retain a
  conservative fallback. An API-only change counter misses direct guest writes.
* Publish changed observations and affected relationships transactionally.
  Include host WND/WW synchronization: the existing refresh copies host flags
  and function identity into WW and module16 back into WND. Unchanged guest
  source pages do not prove these destination fields are already synchronized.

Use indexes attached to existing objects and their allocation lifetimes;
introducing another authoritative window registry would not solve the problem.
Keep initial graph construction, explicit enumeration, ordinary lookups and
retirement costs separately measurable. The target remains work proportional
to actual changed objects and affected relationships at proven boundaries,
with no unrelated-desktop factor in repeated local control painting. Neither
pageprobe nor pubprofile implements that target; both are record-only evidence.
The small publishcheck candidate removes duplicate per-row locks but retained
O(N) work and did not establish a stable elapsed-time improvement.

## Corrected candidate follow-up

The isolated edgekeys repair was carried forward through keyscopeall,
scopeview and rowview. Rowview passes the same 13 fixtures, original marker
checks and the fake-relation-address regression. These checks do not replace
visible complete-control acceptance. The desktop preflight subsequently
recovered, and the twelve-run series reported above fills that measurement gap.

Scopeview returns exact relation keys with the existing WND snapshot, avoiding
separate four-word rereads. Rowview then transfers observations captured by
the traversal directly into its checked cache. With 600 unrelated windows,
the prior 512-slot scratch collisions caused 97,750 opening rereads; rowview
reduces this save-stage reread count to zero. Opening save-stage pin/release
pairs fall from 168,506 to zero. The same comparison still validates 86,108
rows on opening in both variants: the remaining full-graph obligation is
measurable and unresolved.

Private-desktop ABBA comparisons show modest additional gains, not a new
factor-of-two result. Against scopeview at 600 unrelated windows, rowview's
median visibility/close times are 1,703.5/578 ms versus 1,765.5/680 ms.
Against the correctness-matched original baseline at 150 unrelated windows,
Custom improves from 687.5/375 to 406/219 ms and Best Scores from 468.5/422
to 281.5/242 ms. Each case has two samples per variant. These are visibility
and recovery measurements, not time until every control finishes drawing.

Fresh validation/publication remain O(N), and retained space remains O(N).
Traversal uses bounded indexes; overflow retains linear lookup fallback and
can make graph construction quadratic. The transferred observation array grows
geometrically and may retain spare capacity; allocation and copy costs must
be counted alongside removed queries. Neither candidate makes repeated local
painting independent of unrelated desktop population. Detailed receipts and
limitations are in the [investigation evidence](../etc/evidence/wow-dialog-performance-20261202.md).

An incremental successor needs invalidation for six distinct dependencies:
source WND bytes and raw addresses; destination handles and generations;
shared CLS/name bytes; host record metadata; allocation/mapping identity;
and host WND/WW destination state. Source-only dirty tracking misses changed
targets and classes. Host metadata needs an explicit coverage proof: the
tested context-help refresh also writes the WND page, and write-watch detects
that write even when the page's bytes stay equal. Such existing write-through
may supply the witness without a second metadata version table. Attach
dependency information to existing owners,
retain conservative fallback for uncovered addresses, and preserve the
malformed-pointer and nested-lifetime contracts. This is a design requirement,
not a claim that incremental validation has been implemented.


Identity-only demand is now a distinct, tested responsibility. The RevalidateHwnd
experiment retains generation/lifetime semantics while performing zero graph
work, including an actual HWND slot-reuse witness. An unrelated invalid class
field does not invalidate an identity query; malformed graph-data checks belong
to the consumers that require that data. Thus the dependency list above is not
an obligation to validate every dependency on every lookup. The framed candidate
passed26 ordinary fixtures and12 visible runs, but its incremental elapsed gains
are nonuniform (Custom complete paint did not improve). Retain this as a contract
separation result, not a claim that the desktop-scale architecture is solved.
Next changes must remove unnecessary graph demand at control/message entrances
with explicit read/continuation obligations, rather than adding another global
cache or moving verification to another equally frequent entrance.

The owner subsequently authorized integrating sound incremental gains even when
individual timing deltas are small or nonuniform. Identity-only revalidation,
binding-scoped name lifetime and the removed redundant return publication are
now integrated into the independent worktree. Its fresh cached build and13
focused fixtures passed. Twelve fair/formal visible ABBA runs measured full
control-paint medians of4578/1523.5ms (SOL),1789/633ms (Custom), and1406/555ms
(Best Scores), with complete and predecessor frames reviewed. These are measured
2.53-3.00x improvements for this package and sample, not proof of elimination of
desktop-scale work. Full integration regression subsequently passed33/33 gates; no main-tree
publication is authorized by this result.

The next menu investigation separates freshness demand from storage enrollment.
Current return publication scans handle slots and observed window attachments,
including external windows; each uncached menu-tree capture also clears a
65536-entry scratch index (262144bytes). Source inspection establishes these
cost mechanisms but not their elapsed-time share. Isolated instrumentation will
count each category before selecting a change. Localized publication must retain
callback/continuation freshness, full identities, parent-before-child retirement
and failure atomicity; a smaller scratch representation must not replace linear
work with unbounded quadratic lookup. Small independent benefits remain eligible
for integration once correctness and actual work reduction are established.

Subsequent isolated measurements distinguish two different costs. Eight actual
application runs (two SOL pairs and one pair each for Custom and Best Scores)
recorded zero menu-retirement reference scans during opening, observation and
closing. The occupied-slot retirement candidate therefore remains a separate
lifecycle improvement; its large synthetic-fixture reduction is not evidence
of faster target dialogs. Repeated menu publication, however, occurs in all
three applications. This changes optimization priority, not the required
retirement semantics.

Both capture and page-domain publication allocate a separate 256 KiB scratch
index. Isolated two-level sparse candidates preserve constant-time lookup and
transaction validation, using 1+K KiB per index on x86, where K is the number of
occupied high-byte pages in that transaction. Initialization and disposal cost
O(256+256K), compared with O(65536) initialization. They add K small allocations;
worst-case scratch grows by 1 KiB. Publication count, native item queries and
item comparisons are not reduced by this representation change. The publisher
candidate passed two lifecycle runs and three individually injected index
allocation failures, preserving the old view and recovering afterward. The
combined capture/publisher candidate passed a lifecycle run and all three
private-desktop application smoke flows. These are isolated candidates, not
additional integrated performance claims. Receipts are retained under the
worktree's build/base-advance-fd6871d65/menu-domain-sparse and menu-both-sparse.

Removing unconditional publication remains a distinct architectural experiment.
Its counterexamples separate copied-content freshness from object lifetime:
explicit DestroyMenu and implicit window-close destruction require retirement,
even when a query consumes native USER state. WM_NCDESTROY precedes actual native
menu death in the measured fixture, so retirement cannot simply run immediately
inside that callback. A replacement must retain exact pending identities and
resolve destruction after native completion without scanning unrelated desktop
objects on ordinary returns. Current guest-binary and selected thunk evidence
also contradicts treating USER16CLIENTTHUNK source declarations alone as proof
of direct copied-menu reads; actual consumers must justify each freshness duty.
Neither an old fixture's copied-state expectation nor absence of a currently
known consumer is sufficient by itself to remove that duty globally.

The two sparse scratch indices are now integrated into the independent worktree
after twelve counterbalanced private-desktop application runs. Their opening
publisher scratch reduction repeats, while publication and item counts remain
approximately unchanged. Open-to-dialog-detection times improved in both pairs
for each application; closing times were nonuniform. These instrumented,
NoCapture observations do not establish complete-control-paint improvement.
The rebuilt source passed the cached full build and all13 focused fixtures.
The new isolated package's WOW32 and eleven support images match the tested
candidate except identified PE/package metadata; its normally linked worker
does not, so candidate runtime acceptance is not transferred to that worker.
Direct rebuilt-package smoke validation subsequently passed for SOL Options,
WINMINE Custom and Best Scores, with command, dialog closure and parent recovery
observed on a private desktop without screenshots. Receipts are tracked under
build/base-advance-fd6871d65/sparse-integration. The earlier33/33 Full result
belongs to the preceding formal package, not this incremental source change.
Visible timing remains unverified after the latest LockScreenBackstopFrame
occlusion rejection. No main-tree commit or publication has occurred.

The menu return-boundary experiment now separates content publication from
native identity retirement. A nested same-slot reuse fixture exposed an existing
DestroyWindow path that ends without publication and leaves the destroyed menu
identity enrolled. Both current and experimental variants failed before an
explicit successful-destruction retirement boundary and passed afterward.
Implicit close exposed a distinct candidate defect: waiting for every enclosing
call to finish delays retirement beyond a new menu's admission. A completed
inner call whose target is already dead can discharge retirement while retaining
outer pending debt; that diagnostic counterexample then passed. These fixture
runs substitute a native-state assertion for one detached copied-menu freshness
assertion and are not acceptance of the unchanged original fixture suite.

The resulting isolated DLL passed original SOL Options, WINMINE Custom and Best
Scores NoCapture command/dialog/close/parent-recovery checks. Its first SOL
count comparison reduced opening menu publications133 to13, item queries1862
to182 and generic menu refreshes120 to0. Retirement slot visits fell500025 to
92961 rather than increasing. These are one-pair work counts, not repeated
end-to-end speedup or full-control-paint evidence; counter overhead prevents
using these binaries for timing acceptance. Ordinary menu return work is
constant absent pending terminal work; pending readiness checks cost execution
scope depth, and actual retirement still scans the existing handle table.
The candidate adds one private task BOOL and does not add a persistent graph
cache. It remains unintegrated pending repeated application comparisons,
remaining consumer/lifetime checks and clean visible timings. Isolated source,
package identities, counterexample receipts and measurements are retained in
build/base-advance-fd6871d65/menu-terminal-boundary.

The menu boundary candidate has now completed twelve counterbalanced work-count
runs and twelve runs without the added menu counters. Opening item queries repeat
as SOL1862/1960 to182/168, Custom1860/1960 to180/180 and Scores1540/1600 to180/180.
Closing queries and retirement slot visits also decrease in both pairs for all
three cases. Clean opening detection times improve modestly for SOL and Custom;
Scores improves once and is essentially unchanged once. Closing wall times do
not consistently improve. This is an increment over the already optimized sparse
version, not a new multiplicative speedup over the original baseline.

The candidate's thirteen diagnostic lifecycle cases passed after preserving the
original unwind-injection and forced-interleaving hooks in the replacement
objects. The initial missing-hook failures remain recorded. The four production
source changes and private lifecycle notification declaration are now integrated
only in this independent worktree; diagnostic counters were removed. The one
detached-menu assertion now checks the native query contract identified by the
consumer audit. A new regression checks identity withdrawal before an enclosing
native call returns, through explicit destroy, default close and dispatched close,
without depending on the OS allocator to reuse a slot. The destroy wrapper's result
is initialized for exception unwind. The final cached full build and rebuilt13case focused suite passed, including
the new nested terminal-return regression. Direct smoke checks of the rebuilt
isolated package passed all three original application flows. Final source
hashes still match the build inputs. These updates do not claim complete-control-
paint timing or main-tree delivery.

A subsequent cost audit identified window-retirement retry scans as an independent
source of unnecessary work. The existing collector took/released the publication
lock for every handle slot even when no binding had terminal_pending set. Baseline
opening observations scanned about0.7-2.2million slots per dialog, finding zero
pending objects. A process-local4byte count now follows the existing flag's only
assignment and final storage release. Under the same publication lock, zero skips
the scan; nonzero retains the original retry algorithm and first-error semantics.
The empty case changes fromO(H) slot checks/lock pairs toO(1) with one lock pair;
the pending case remainsO(H). No per-window fields, references or graph cache are
added, and no content-freshness policy changes in this increment.

The exact isolated candidate passed all13existing lifecycle cases, including
protected-domain failure/retry and multiple pending owners with first-error
preservation. An additional forced-retirement failure and249zero-count shadow
checks found0mismatches, observed a positive pending count and retry, and ended
with count0. Twelve application work-count runs reproduced zero candidate slot
visits in opening, observation and closing phases. Twelve separate clean timing
runs showed opening SOL479/482 to388/377ms, Custom165/193 to126/124ms and Scores
137/123 to106/101ms. Closing gains were small/nonuniform. These are NoCapture
opening-detection timings relative to the menu-integrated version, not complete
paint evidence or a new2xoverall claim. The candidate is now integrated byte-for-
byte into the independent source. The cached build and fixture build passed,
and all13rebuilt lifecycle cases plus all three original application NoCapture
flows passed. Complete visible paint remains unverified. Receipts are
under build/base-advance-fd6871d65/window-retirement-cost. Neither this count nor
the diagnostic shadow checks introduce recurring per-row validation in production.

Further isolated closing diagnostics (build/base-advance-fd6871d65/close-boundaries)
locate the remaining Custom delay in parent WM_NCACTIVATE. In one paired trace,
adapter entry costs0.15ms, native DefWindowProcA412.40ms and return0.60ms.
SetActiveWindow encloses this native call. The same unswitched-desktop native-only
control activates in0.66-1.60ms over6rounds; a closer style/icon control remains
0.60-3.00ms. These controls do not reproduce all host task/callback topology.

Negative controls are retained, not integrated: full HWND resolution restores
owner-thread lookup but does not remove long activation;12native-only carrier
variants show that narrow HWND/lParam alone do not cause the delay. Native entry
already supplies the observed inactive flag, so no flag corruption was shown.
The parent class icon passes GetIconInfo. Per-window theme suppression and a
NCACTIVATE-only execution-release experiment retain roughly428/444ms activation;
the latter records actual execution release and preserves nTaskLock semantics.
None is accepted as a performance repair or an appearance/scheduler change.

Closing measurements distinguish disappearance and parent responsiveness from
completion of all activation work. The release experiment proves that a parent
WM_NULL can respond reentrantly before SetActiveWindow returns. Earlier close
numbers retain their stated response metric; they are not proof of a fully settled
transaction. Brief thread suspension perturbs timing and raw stack words are not
a validated stack walk. Wait-chain querying outlasts the slow interval and cannot
exclude transient waits. WPR CPU recording failed with0xc5585011 (performance
profiling policy unavailable); no session remained and no system policy changed.
The native default-processing root cause remains open. Latest complete visible
paint acceptance also remains open; diagnostic NoCapture runs do not replace it.


Subsequent causal controls refine the closing investigation without adding a
product repair. Evidence directories below are under
build/base-advance-fd6871d65/close-boundaries; each retains executable diagnostic
source, commands and results. Controls that bypass guest NC notification are
not semantics-preserving candidates.

- menu-order-control reverses rendering order and includes setup, first show,
  update, NC processing and destruction. Two first shows cost411.70/407.97ms,
  followed by original NC processing7.20/6.45ms; whole controls427.50/426.58ms.
  Fast later drawing does not prove that menu copying removes the initial cost.
- menu-cpu-control records404.95/410.26ms elapsed with zero recorded drawing-
  thread CPU delta. Accounting granularity prevents claiming zero computation;
  the evidence prioritizes blocked/descheduled time over continuous CPU work.
- clone-message-control locates398.28ms after WM_WINDOWPOSCHANGING returned
  and before WM_NCPAINT entered; the latter callback costs11.53ms. In two
  hook-chain-control runs, eight terminal-observer forwarding calls total
  1.58/2.10ms, while the post-forwarding/pre-NCPAINT gap is166.80/385.40ms.
  This excludes those measured forwarding intervals as the dominant cost,
  not all hooks or all native synchronization.
- syncpaint-control uses one binary and ABBA order, changing only
  SWP_DEFERERASE on the same SetWindowPos operation. First show costs
  403.83/400.82ms with ordinary flags and390.47/398.32ms with DEFERERASE.
  Whole controls show no consistent gain. Suppressing WM_SYNCPAINT is not
  an established remedy and is not integrated.
- stackwalk-control samples the actual integrated product, not a clone.
  Seven of eight top contexts are NtUserMessageCall. Matching Microsoft
  public USER32 PDB resolves the next addresses to RealDefWindowProcA+71
  and DefWindowProcA+126. Earlier export-only CreateWindowExA+206 was a
  nearest-export label, not the executed function. One unwind reaches
  non-module addresses; lower frames remain qualified. Suspension costs
  8.72-17.57ms per sample, excluding these times from acceptance. Symbol
  source/identity/hash and no-release disposition are recorded in
  artifacts/wow-performance-system-symbols/manifest.json.
- native-menu-control adds two root menu items with13/5 ordinary children
  to a native x86 control on an owned unswitched desktop. Two initial shows
  take7.28/5.77ms and twelve activations1.20-3.37ms. Menu presence alone
  does not reproduce the wait; exact guest labels/icon/topology differ.
- native-input-control adds a second native thread: unattached/pumping,
  attached/pumping, attached/parked for500ms. Six fresh processes and36
  activations pass. Show is3.78-6.33ms, activation1.20-7.21ms. Mere input
  attachment plus this parked peer is insufficient to reproduce the wait.
  Test-only pause acknowledgement contaminates create/focus-hide fields;
  those fields are excluded from product conclusions. This is not proof
  that actual WOW execution/input interactions are harmless.

No complexity, space or absolute-query reduction is claimed for these
measurement-only controls. They do not supersede the integrated positive
repairs above. The remaining work has two separate evidence obligations:
identify the native wait dependency with the real task/window/lock topology,
and bound remaining graph-publication/freshness work independently of that
wait. Do not add another cache or remove an input/drawing obligation based on
one fast subinterval. Any candidate must account for setup, deferred work,
correctness and complete user-visible latency.

A fresh visible check of the latest integrated package still rejects SOL
because explorer.exe LockScreenBackstopFrame (PID30652, HWND008B0CB0) covers
the target center. Observer, input and target desktops are Default; target is
visible and not cloaked. Receipt:
build/wow-dialog-candidates-20261202/fd6871d65-empty-retire-integrated-sol-visible-recheck-2.
This is unavailable visible acceptance, not a product paint failure or a pass.

### Queue-query discovery experiment and corrected failure attribution

The isolated discovery candidate separates GetFocus/GetActiveWindow/GetCapture
identity queries from full graph publication. It skips discovery refresh only
when the native full HWND matches the published generation and the runtime has
an initialized task. Other discovery routes retain their existing behavior.
This candidate is not integrated into the accepted package.

For a known identity, the proposed query path is O(1) time and O(1) auxiliary
space, replacing a refresh path with O(H+P) preparation (handle-table range H
and published rows P), before any fallback relation expansion. This is a
per-query bound, not an end-to-end bound. Earlier four Custom runs show close
capture counts2358/2349 versus2303/2279 and local row counts2448/2434 versus
2379/2379; timing is not consistently better. Target-only shadow observations
and focus traversal checks passed but do not establish subtree freshness or
all lifecycle behavior. Build evidence is under
build/base-advance-fd6871d65/discovery-known-candidate,
discovery-known-shadow, discovery-focus-check and discovery-task-candidate.

A resource-preparation, actual InitTask, nested capture replacement and original
modal fixture initially crashed twice with the candidate. A single original
query control and a single GetFocus-restored variant passed. That initial
contrast was insufficient to establish a GetFocus publication dependency.
Nine subsequent interleaved runs of the unchanged binaries corrected the
attribution: original-query control crashed3/3 with access violation; the
candidate and GetFocus-restored variant each passed3/3. Earlier candidate
failures remain evidence of instability, not evidence erased by later passes.
Exact binary hashes, run order, exit codes and stderr are recorded in
build/base-advance-fd6871d65/discovery-task-candidate/reproduction-matrix.
The control retains an observation counter around GetCapture for the fixture;
it is not the uninstrumented shipping package.

Four direct-worker debugger runs (two per original-query control/candidate)
all exited0. An original parent/child debug launch also exited0, as did a
process-local _NO_DEBUG_HEAP=1 control. These do not repair or disprove the
ordinary-run failures. A first debugger attempt covered only the parent and
is explicitly excluded from child exception coverage. Sources, launch records
and outputs are under discovery-task-candidate/external-debugger in the same
build evidence root. Debugger results are diagnostic, not latency acceptance.

Current decision: do not infer that blanket validation is necessary, or that
GetFocus must refresh the whole graph. Determine the faulting object/lifetime
and the minimal publication owner before integrating the query shortcut.
No new product speedup, query reduction or space reduction is accepted by this
diagnostic round; previously integrated positive fixes remain unchanged.

### Consumer-specific graph fields retained for integration verification

Owner direction retains demonstrated small gains instead of requiring every
change to produce a new multiplicative latency improvement. The next isolated
candidate removes a concrete unused demand: keyed client-graph readers use
relations, rectangles, style/exstyle, control ID, module and class atom. They do
not consume class names, class style, class extra extent, process/thread IDs or
context-help IDs from that observation. The full observation and initial
resource-construction routes retain their data validation.

The copied-domain reader first separates graph observation from full class
observation. A real-CCPU counterexample corrupts only the copied class-name
pointer: graph access returns its existing pinned WND, while an explicit full
observation rejects the name with ERROR_INVALID_DATA. The revised assertion
replaces the earlier test's assumption that a graph reader must validate class
text. It does not weaken the class-data consumer. The graph/lifetime fixture
passes, including existing nested and retirement checks.

Twelve private-desktop ABBA runs of the first field-demand candidate all pass.
Median open-to-visible and close-to-parent-response times are:

| Dialog | Open baseline/candidate ms | Close baseline/candidate ms |
| --- | --- | --- |
| SOL Options | 400.45 / 398.77 | 506.71 / 487.60 |
| WINMINE Custom | 110.25 / 103.91 | 463.60 / 479.98 |
| WINMINE Best Scores | 103.00 / 85.26 | 474.25 / 478.84 |

These are two samples per variant/case and do not establish consistent
end-to-end gain. NoCapture does not measure completion of control painting.
All twelve main-responsive snapshots have zero client graph traversals;
dialog opening introduces the graph work. This is a comparable counter
boundary, not proof of identical main/dialog painting completion or a full
call-stack attribution.

A coupled compact representation now uses72bytes per graph observation instead
of352. Its cached checked row is92bytes instead of372; the512-entry observation
and relation-key scratch is45,056bytes instead of188,416 (140KiB saved). These
are component payload sizes, not total process memory or measured hardware
traffic. At the malformed-name checkpoint,1971graph reads use atom-only class
reads and omit173,448bytes of owned CLS copying; names are not read on that
route. The first compact real-CCPU graph/lifetime fixture passes. Broader
fixture rebuilds and real-application compact-package verification are in
progress; compact timings are not inferred from the first candidate.

Time remains O(R) for R graph rows and retained space O(N); the change removes
unneeded field work and shrinks constants. It neither removes whole-graph
validation nor proves independence from unrelated desktop size. Existing
publication, exact pins and nested lifetime rules remain. The unrelated
GetFocus/GetCapture discovery shortcut is excluded from these packages.
Evidence: build/base-advance-fd6871d65/graph-field-demand, including result.json,
timings.json, packages-final.json and compact. Production integration awaits
verification; no main-tree publication is authorized.

### Compact graph integration checkpoint

The selected compact implementation now resides in the independent worktree.
It exposes a distinct read_graph_fields API at fixed ordinal311 and preserves
the old full-observation reader ABI. The built worker retains the existing
keyed reader at139 and update_window_fields at147. This is not a main-tree
commit or publication.

The earlier compact fixture attempt reused a stale special page-domain object
and failed its stack cookie: a352-byte callee wrote into a72-byte caller.
The distinct API converts this integration mistake into a missing-symbol link
failure. Rebuilding both special page-domain fixtures resolves it. Preserve
compact/fixtures failure evidence and typed/fixtures/link-audit.json; do not
interpret that mixed-object failure as a semantic graph regression.

The typed candidate passed13/13 focused fixtures and12/12 private-desktop ABBA
application runs. Its median open-visible / close-response milliseconds are:

| Dialog | Baseline open / typed open | Baseline close / typed close |
| --- | --- | --- |
| SOL Options | 387.93 / 400.41 | 539.20 / 522.52 |
| WINMINE Custom | 110.90 / 126.78 | 465.37 / 458.81 |
| WINMINE Best Scores | 99.51 / 101.59 | 481.89 / 315.92 |

Two observations per variant/case do not establish a consistent timing gain.
Opening keyed graph reads were5663,5277 versus6219,5261 for SOL;
1401,1384 versus1636,1636 for Custom;1248,838 versus1045,1045 for Scores.
The change reduces each record's payload, not the number of rows visited.
All runs are NoCapture; none establishes complete-control paint latency.
Evidence: graph-field-demand/typed/runs.json and timings.json.

The current-source cached full build passes, and all13 freshly rebuilt
lifecycle fixtures pass. The first direct fixture-build attempt omitted the
worker tree's special fixture targets; its missing-symbol failures are kept.
The successful retry builds those dependencies before the WOW fixture links.
An isolated coherent package is staged. SOL Options, Custom and Best Scores
all pass the current-source NoCapture opening/closing flow. Its first
preparation failure (missing diagnostic WOW32 map) is retained separately
from application execution results. This is functional verification, not a
new timing comparison or complete-control paint acceptance.
Evidence: graph-field-demand/integration, including source-change.json,
build.exit.txt, fixtures-retry.exit.txt, runs.json and worker-exports.txt.

Next architectural question: graph reuse currently rereads every retained row
and republishes the entire client graph. A graph read, a topology rebuild and
a destination publication are separate demands. Attribute each to actual
source or destination mutation and the consuming entry point before proposing
another shortcut. The compact integration does not claim that these O(N)
passes are necessary, eliminated, or the dominant remaining wall-clock cost.
### Entry demand attribution and a fixture initialization defect

Two isolated current-source diagnostic series cover SOL, Custom and Best Scores.
The second forwards the original validation caller into the trace; the first
identified only its wrapper and is not upstream-caller evidence. Counters cover
all observed phases and are inclusive, not latency measurements. In the second
series, SOL's175 button entries perform4976 row reads in entry preparation and
then4976 row checks at ButtonWndProcA's first ValidateHwnd. Custom repeats this
pattern for39 EditWndProcA calls/675checks and20 button calls/344checks. Scores
has32 control entry preparations/582reads. These are executed rows, not distinct
objects. Raw events, image maps and symbol attribution remain under
build/base-advance-fd6871d65/entry-demand-current and entry-demand-callers.

Source review identifies a useful responsibility split. edit_entry currently
observes native windows and materializes the host graph before dispatch; the
original button and edit A/W entries immediately validate the HWND and request
that graph again. Callback identity publication between these steps also
refreshes native fields. Therefore an unchecked cached-state token is not the
selected repair. The isolated entry-single-publication candidate retains native
observation and callback refresh, and defers host materialization to the first
original ValidateHwnd for those four known control entry bodies. Other entries
retain their preparation. It adds no cache or object registry. Expected work
removes one repeated O(N) validation/publication pass; overall time and retained
space remain O(N). It does not remove desktop scaling or establish an elapsed
speedup. Three original-application NoCapture flows pass; repeated comparison
and complete visible painting remain pending.

The candidate's first lifecycle run passed seven cases and failed original-modal
with C0000005. A six-run interleave then failed twice in the unchanged control
and once in the candidate, with successful runs of both exact binaries. This
alone neither attributes the fault nor accepts the candidate. The family
observer subsequently captured first- and second-chance null reads at
wow_user_idle_hook_registered+5, called by xxxSleepTask+0x130 during modal wait.
The failing binary and map are preserved under
entry-single-publication/fixtures-before-provider-registration; debug-candidate
outputs and fault-symbols.json identify the location.

The executable fixture bypasses WOW32 DLL attach and omitted task-state callback
registration. Production wow32-dll-entry-bridge registers that real provider;
the separate task environment fixture does too. The page-domain fixture now
registers the same real idle_registered, separate_launch and foreground-idle
functions before its direct lifecycle setup. Initial-publication fixtures keep
their existing startup owner. No product null-pointer fallback was added.
The timing-sensitive idle branch explains a plausible observer effect: a timer
already queued can avoid the missing-provider call. That timing mechanism is
an inference, not a measured scheduling guarantee. Corrected control/candidate
repeats pass6/6 (three each), and focused regression passes13/13. The performance candidate
remains outside production source until that evidence and timing checks close.
### Single-publication candidate: timing and complete-control evidence

The corrected candidate passes13 focused fixtures, six interleaved modal
control/candidate repeats, three application smoke flows, twelve private-desktop
ABBA runs and twelve occlusion-guarded visible ABBA runs. Link maps select the
actual candidate state and entry objects. This establishes the listed behavior;
it does not make the candidate an accepted performance improvement.

Private-desktop medians (two samples per variant/case) compare the integrated
compact-field baseline against the isolated single-publication candidate:

| Dialog | Open-visible baseline/candidate ms | Close-response baseline/candidate ms |
| --- | --- | --- |
| SOL | 424.68 / 402.96 | 108.47 / 105.56 |
| Custom | 197.86 / 136.31 | 73.21 / 72.00 |
| Best Scores | 115.34 / 102.92 | 65.90 / 75.44 |

Whole-dialog counters include the fixed15-second observation tail and close.
Median keyed-read attempts are16652.5/12390.5 for SOL,4437/3584.5 for Custom,
and3758.5/3076 for Scores. Checked rows are5350/711.5,1374.5/268 and905/230.
Traversal counts remain402/399.5,152/155.5 and117/117. Local-precheck native
captures are38333/38754,12258/12639 and12546.5/12575.5; this counter excludes
native captures performed by the full fallback path and is not a total native
query count. Baseline closing latency also fell relative to earlier batches;
that environmental/batch difference is not credited to this candidate.

The visible series measures a different environment and yields mixed results:

| Dialog | Open-visible baseline/candidate ms | First complete frame baseline/candidate ms | Close-response baseline/candidate ms |
| --- | --- | --- | --- |
| SOL | 507.82 / 689.02 | 765.5 / 914 | 168.80 / 200.08 |
| Custom | 292.80 / 237.11 | 453 / 336 | 125.17 / 134.62 |
| Best Scores | 197.10 / 235.26 | 312 / 297 | 99.68 / 111.57 |

Every run's earlier changed frames and first complete frame were inspected.
SOL has13 visible controls, Custom8, Scores12; all are clean at the final
inspection. Custom's three numeric edit contents and OK text are visible.
First complete capture is an upper bound on completion, not an exact paint
instant; several runs were already complete at the first capture. Later focus
and animation changes are not counted as loading more controls. Raw captures,
chosen-frame hashes and bounds are in entry-single-publication/visible-reviews.json.

SOL's visible native-observation transactions submitted20403/25404 records in
the baseline openings but53436 in both candidate openings, despite fewer client
row checks. These are transaction row executions, including retained external
observations, not distinct native windows or native query counts. The cause is
not established: changed execution order and external desktop population are
both unresolved. This materially limits a pure-benefit claim. The candidate
remains isolated; source integration is deferred while controlled150/600-window
private-desktop ABBA comparisons identify scaling and possible transferred cost.
Time and space remain O(N); no new cache or retained registry is introduced.
Evidence: build/base-advance-fd6871d65/entry-single-publication, especially
matrix-timings.json, visible-timings.json, visible-reviews.json and verification.json.
## Owner admission of A01–A14 integration

On 2026-12-03 the owner admits T486 S1 to integrate and accept the fixed A01–A14 range ending112586ecc. Earlier restrictions on main integration are superseded for that bounded range. A15 and broader performance research remain separate; CURRENT and the admission evidence own execution. This does not claim their completion.

The bounded integration is now delivered and accepted; see [T486 closure](m0-t486-closure.md). At that delivery, A15 and broader research remained separate.

The owner-admitted A15 takeover is now delivered and accepted; see [T487 closure](m0-t487-closure.md). The owner subsequently confirmed this candidate complete; it is not queued for another performance task.
