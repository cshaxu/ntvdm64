# Win16 secondary-window performance investigation — 2026-12-02

## Scope and disposition

Owner requested investigation of SOL Options and WINMINE Custom / Best Scores
in the main worktree, specifically including the time until every control is
drawn. The owner subsequently permitted isolated experimental repairs, but
not committing repairs to the main worktree. This is research supporting the
[multi-window proposal](../../history/m0-td-retired-proposal-wow-multiwindow-performance-recovery-001.md),
not admission or closure of its implementation package. The active S25 audit
is not displaced. No production source, original guest, installed package or
release image was changed by this investigation. No candidate was published,
committed or pushed.

The measured principal bottleneck is repeated project-owned USER observation
and client-graph synchronization around native calls and callbacks. A dialog's
appearance is an inadequate completion predicate: its controls can continue
painting for seconds. There is also substantial work after pixels stop changing.
This is not evidence of a permanent deadlock in the successful observations.

## Inputs and reproducibility

Raw commands, runner PIDs, logs, staged-image manifests, generated diagnostic
sources, maps, candidates and frame sequences are retained under
`build/wow-dialog-research-20261202/`. In particular:

- `installed-identity.json` verifies all 13 installed images against the frozen
  starting release, package `F07741B1-3D30-470F-9BF6-DFEF0BB7C042`.
- Starting WOW32 SHA-256:
  `FD9521E10140C1C9BF30A74FBA2D319A0B94771C503F38E6C12326C937340F7F`.
  Starting NTVDM SHA-256:
  `42C5594E19BADF43F43237AA749AA8B97EA2EBFAC168A7BB9E9AAF0108B40CC1`.
- Original guest inputs are copied from `assets/winnt.zip`. Execution uses the
  existing x86 CCPU40 worker. Native observers run outside that worker.
- `run-case.ps1` owns isolated stages and exact worker PIDs, uses the native
  environment preflight, and cleans only its own stages/processes. Builds and
  tests run in recorded background processes. Failed attempts are retained.
- `make-probe.py` derives a test-only observer from
  `test/integration/observation/wow_sol_options_probe.c`. The observer discovers native menu
  command IDs, posts the actual command, captures actual client pixels and checks
  dialog closure / parent recovery. It does not use WM_PRINT, UpdateWindow or
  guest modifications to force the measured paint.
- `make-diagnostic.py` instruments copies of six compatibility sources and
  substitutes exactly those six objects in the existing 237-object WOW link.
  `profile/` measures ten boundaries. `deep/` subdivides relation indexing,
  full-view reads, resource construction and menu capture; `idle/` also counts
  dispatched message types. `source-hashes.json`, `link.rsp` and maps retain
  the source and object-selection evidence. Instrumented packages are not
  release candidates.
- Source files and probe versions evolved during diagnosis; the final scripts
  reproduce the final method. Earlier observer binaries were not all separately
  sealed. The A/B/B/A comparison itself used one unchanged observer throughout.
  This is a research limitation, not production acceptance evidence.

The main worktree advanced independently during the investigation. Results
remain bound to the frozen starting package and each experiment's manifest,
not to an unspecified later HEAD or newly published package.
The final source recheck found independent edits to task_lifecycle,
borrow_scope and words_binding after diagnostic generation. Their generated
experimental copies and recorded source hashes remain the measurement inputs;
the live worktree must be rebound before implementing this proposal.

## What the user actually waits for

The first successful ordinary-desktop baseline observations were:

| Original application / dialog | Visible HWND detected | Last initial change in captured region | Visible HWND controls |
| --- | ---: | ---: | ---: |
| SOL Options | 3,469 ms | 5,656 ms | 13 |
| WINMINE Custom | 1,172 ms | 3,609 ms | 8 |
| WINMINE Best Scores | 812 ms | 1,281 ms | 12 |

Inputs are `baseline-sol-visible1`, `baseline-custom-visible3` and
`baseline-scores-visible2`. Frame inspection confirms partially painted labels
and buttons. Final review discovered DPI virtualization cropped these captures:
the old observer used virtualized client dimensions against physical pixels.
These times do NOT establish that all controls were drawn. In particular the
Custom OK button was outside the captured region. These are individual observations,
not stable benchmark averages. The initial uninstrumented private-desktop SOL
probe measured 844 ms to visibility and 500 ms close/recovery; it did not measure
complete painting and is not interchangeable with ordinary-desktop results.

The visual observer samples at nominal 25 ms intervals for a fixed 15-second
tail after visibility. A tail avoids treating a pause between control paints
as completion. Caret masking is recorded; changed BMP frames remain original
captures. Later focus/default-button repaints can occur after initial completion,
so the last changed pixel in the whole tail is not automatically a load time.
The raw inherited `dialog-visible-ms` field includes that intentional observation
tail in the visual probe; use `RESEARCH visible-detection-ms` for initial
visibility. The corrected observer calls SetProcessDPIAware before observation,
captures screen pixels and rejects client-size changes. Corrected results are
recorded separately below; earlier captures remain partial-region evidence.

The DPI-aware ordinary-desktop rerun (`baseline-*-dpi-v3`) measured:

| Dialog | HWND detection | Final initial image change | Completeness observation |
| --- | ---: | ---: | --- |
| SOL Options | 2,579 ms | 4,094 ms | All 13 control texts/choices visible; buttons reach the lower client edge. |
| WINMINE Best Scores | 1,079 ms | 1,766 ms | All 12 controls visible, including Reset Scores and OK. |
| WINMINE Custom | 1,297 ms | 2,234 ms | Text/edits settle, but button ID 1 remains blank for the full 15-second tail. |

Custom therefore has **no established all-controls-complete time** in this
observation. Eight WS_VISIBLE child HWNDs and stable pixels are insufficient.
The blank button's physical rectangle is (245,95)-(335,227), inside the full
captured client area, so this remaining finding is not explained by the earlier
DPI crop. It needs a separate control-state/paint diagnosis; do not silently
count it as a passing complete-draw performance result. All three dialog-close
and parent-recovery checks passed; those checks do not certify visual completeness.

The independent `baseline-custom-dpi-v4` repeat confirmed the blank OK button:
visibility 1,391 ms, final image change 2,250 ms, observation ended at 16,391 ms.
After the timed capture, button ID 1 reported text `OK`, style `0x50010001`
(visible child default pushbutton), exstyle `0x00000004`, and GetUpdateRect=0.
Thus there is no established later completion to report. The cause of this
visual defect is not yet isolated by the performance counters; it must remain
a separate required paint/geometry/resource-state check in a repair packet.
Full captured examples: [SOL](wow-dialog-performance-20261202-sol.png),
[Best Scores](wow-dialog-performance-20261202-scores.png), and
[Custom with blank OK](wow-dialog-performance-20261202-custom.png).
The [measurement receipt](wow-dialog-performance-20261202.json) retains selected
run counters, input hashes, exits and observer versions in the document tree.

## Measured cost and code attribution

In `profile-sol-visible1`, visibility occurred at 3,328 ms and the captured
region stopped its initial changes at 5,500 ms. The next periodic snapshot was
at 5,953 ms; this is not a verified full-control completion boundary. From the
pre-command snapshot to that endpoint:

| Boundary | Completed calls | Inclusive time | Interpretation |
| --- | ---: | ---: | --- |
| `refresh_graph` | 466 | 2,665 ms | Copies/captures, validates and projects the window observation graph. |
| `wow_user_borrow_client_graph` | 689 | 1,999 ms | Traverses exact retained generations and reconstructs client relationships. |
| `wow_menu_client_refresh_all` | 232 | 651 ms | Repeated window/menu scans and menu publication. |
| `wow_window_words_project_observed` | 466 | 1,274 ms | Included inside refresh_graph, not additional independent time. |
| `wow_native_window_capture` | 9,924 | 69 ms | Also included in graph refresh; direct native field sampling is a small fraction. |
| `wow_native_window_normalize_chains` | 467 | 22 ms | Graph validation/normalization is not the principal measured leaf. |
| `wow_window_words_collect_retired` | 883 | 98 ms | Real repeated overhead, insufficient to explain the multi-second delay. |

The main paths are in
[native return publication](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/wow_user_task_lifecycle.c),
[window observation refresh](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/wow_user_object_bindings.c),
[borrowed client graph](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/wow_user_borrow_scope.c),
[menu refresh](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/wow_menu_client_bindings.c), and
[worker copied-window storage](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/mvdm_softpc_wow_page_domain.c).

Confirmed cost contributors and limits:

1. **Repeated whole-graph work per small UI operation.** Native return performs
   window refresh, client-graph publication and menu refresh. Callback and
   validation entrances add more refreshes. Before SOL visibility alone, the
   coarse diagnostic recorded 275 refreshes and 401 client-graph traversals;
   the projected rows totalled 213,084. This is not just work on the new dialog.
2. **Repeated full reads of the same exact window generation.** The deeper SOL
   opening recorded 512,328 full-view reads, approximately 511 ms inclusive in
   that instrumented run. Relationship reads, traversal reads and the existing
   resource-state preparation overlap. Existing transaction validation is not
   marked at one successful relation-read site, and the construction helper
   rereads a view even when host state already exists.
3. **Graph searches and retention work.** The deeper opening made 584,093
   `graph_row_index` calls (83 ms) and 582,460 indexed relationship calls
   (442 ms inclusive, including some full-view reads). Linear row lookup,
   scope searches and transfer-to-outer-scope remain additional costs. Counts
   are actual calls; the accumulated `items` field for row_index is the current
   row count, not a measured count of comparisons.
4. **Rebuilding copied state and temporary data.** Projection copies prior
   observations, allocates/clears a 65,536-slot index, recaptures local values,
   validates and commits all rows. The worker copies current views using
   fixed-range counting passes, sorts copied views, prepares window/class
   fields and performs guest-memory translations/writes. These mechanisms
   are inside the measured projection budget; this investigation does not
   claim an independent exclusive timing for every allocator, sort or CPU
   translation function.
5. **Broad menu refresh for ordinary returns.** It scans window and menu owners,
   copies the full menu-window view and republishes menu trees, including
   already represented trees. Deep timing separates tree capture from the
   broader refresh: native enumeration of menu items alone is not the whole
   menu cost. No menu callback or synchronization is safely removable merely
   because the visible operation paints a button.
6. **Repetition after painting.** In the coarse SOL run, a visually stable
   5,063-ms interval still contained 283 graph refreshes, 385 client-graph
   calls and 264 menu refreshes. The native-return caller histogram identifies
   queue peeks, default procedures, SendMessage, message filtering and dispatch;
   during paint it also identifies BeginPaint, EndPaint and control-color
   boundaries. The no-capture control independently confirms continued CPU use.
   In `idle-sol-no-capture2`, WM_TIMER 0x0113 / low timer ID 0x29a increased
   from 1 to 54 between visibility and the observation-tail endpoint; another
   timer ID 1 appeared once. The normal timer/message activity is being
   amplified by costly project synchronization. This does not establish that
   the original application's timer is defective or authorize disabling it.

These are measured interacting costs, not six independent times to add.
QPC instrumentation has overhead, some boundaries nest, and completed-call
counters can lag a suspended in-progress call. Fine-grained measurements
therefore locate work; uninstrumented runs judge user-visible improvement.

## Isolated candidate and negative evidence

`candidate/candidate.diff` changes only an experimental copy of
`wow_user_borrow_scope.c`: mark an exact successfully read relation generation
validated in the existing transaction index, and omit construction-only
preparation when the already-pinned, freshly-read binding has client state.
The ordinary graph traversal, publication, native callbacks and guest bytes
remain. There is one object substitution and no tracing in this candidate.

All twelve A/B/B/A observations (baseline, candidate, candidate, baseline for
each application) completed their dialog and parent-recovery checks. Their
manifests differ only in WOW32. Initial quiet times in the DPI-cropped region were:

| Dialog | Baseline A1 | Candidate B1 | Candidate B2 | Baseline A2 |
| --- | ---: | ---: | ---: | ---: |
| SOL | 5,125 ms | 4,203 ms | 5,422 ms | 4,187 ms |
| WINMINE Custom | 2,250 ms | 2,000 ms | 1,657 ms | 1,000 ms |
| WINMINE Best Scores | 1,422 ms | 1,360 ms | 1,250 ms | 1,406 ms |

`comparison-quiet-frames.json` names the initial one-second-quiet frame for
each observation; the corresponding captures do not cover all controls.
The one-second criterion alone is not a general readiness oracle. Later focus
repaints are retained rather than counted as incomplete initial loading.

The small candidate does **not** establish a repeatable general speedup or
an improvement in complete-control readiness.
Baseline drift and workload differences are larger than several apparent
improvements. No lifecycle/failure Full was run for this unaccepted experiment.
It is neither a delivered repair nor a justification to weaken the snapshot
contract. This also rules out presenting these two local changes as the whole
solution.

## Retained failures and remaining boundaries

- Initial setup rejected an installed-root input; the stage tool requires a
  build-owned package. A Windows PowerShell attempt lacked Get-FileHash. A
  subsequent prepared copy lacked its staged manifest. These failed before
  application measurement and were corrected in isolated test preparation.
- Early WINMINE observations incorrectly required a nonempty native dialog
  title, inherited from the SOL probe. The actual dialogs draw their title as
  a Static child. Removing that observer predicate produced successful real
  dialogs; the earlier timeouts are retained and are not product deadlocks.
- One observer rebuild collided with a still-running prior observer and failed
  to link. It was retried after the owned run ended. Builds and timed runs
  were subsequently serialized; the failed build is not test evidence.
- Creating 150 hidden test windows **after** initial graph capture did not
  increase the measured projected/client row counts. That 0/150/0 run is not
  evidence that external-window scale has no cost. A fresh-process experiment
  did increase client graph size, but ordinary-desktop retained projection
  counts also varied; private-desktop controls separately isolate this effect.
- This investigation explains the principal measured costs for these three
  dialogs. It does not prove that every possible Win16 performance defect has
  been enumerated, quantify every low-level memory operation independently,
  or equate a passing dialog probe with complete application compatibility.

## Follow-up for an implementation request

### Repetition mechanism and original-code boundary

The retained original-style button path in
[btnctl.c](https://github.com/cshaxu/ntvdm64/blob/3782d89d293ea48a330cd2e3cbf0057e135b0ac0/src/non-mvdm/windows/core/ntuser/client/btnctl.c)
handles WM_PAINT by BeginPaint, xxxBNPaint and EndPaint. The WOW thunk in
[wuser.c](../../../src/mvdm-host/wow32/wuser.c) converts the Win16 arguments,
calls BeginPaint and copies the paint structure back. Neither function body
asks to reconstruct a desktop-wide graph after every such call.

Our [call bindings](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/include/wow_edit_call_bindings.h)
redirect NtUserBeginPaint / NtUserEndPaint to wow_native wrappers. The mapped
wrapper in wow_user_task_lifecycle.c calls native_call_begin, the real USER32
operation, then native_call_end. Its publish_guest_return performs window
refresh, borrowed-client graph refresh and menu refresh. Original control
painting therefore passes through this project-owned publication path repeatedly.
Reentrant callbacks add their own acquisition boundaries. Queue peeks must also
account for sent-message callbacks even when no queued message is returned.

This separates an ordinary original paint/message sequence from the additional
compatibility machinery. It is not a benchmark of stock XP, nor a claim that
every selected mirrored source is pristine XP. No stock-XP runtime comparison
was made and no external Microsoft source was imported for this investigation.

The deep SOL run measured opening return publication attributed to
DefWindowProcA (54 calls / 485 ms), SendMessageW (17 / 156 ms), queue peek
(17 / 128 ms), bound-window creation (14 / 124 ms), and previous-procedure
calls (10 / 89 ms). The subsequent visible/paint/idle interval included
BeginPaint (13 / 114 ms), EndPaint (13 / 129 ms) and control-color acquisition
(13 / 118 ms). These are publication costs at the named caller, not the
duration of the original native API or independent totals to add to the tables.

### Controlled unrelated-window population

`private-pop-run.ps1` uses fresh private desktops, precreates 0 / 150 / 0
hidden STATIC windows before launching SOL, and removes every owned window.
All three probes exited successfully. Visibility was 765 / 1468 / 891 ms;
the old observer's captured region settled at 1047 / 2296 / 1172 ms. These
last figures retain the DPI cropping limitation above. In the populated run,
projected row items increased to 64,029 versus 7,923 and 8,557, while native
capture counts remained comparable (7,886 versus 7,364 and 8,000). These are
cumulative counters at visibility, not per-open deltas. This controlled result
supports graph-size amplification rather than a requirement that the dialog
itself has many controls. Ordinary-desktop 0/150/0 observations were noisier
and are not substituted for this controlled comparison.

### Proposed repair sequence and gates

1. **One acquired view per required observation boundary.** Identify and reuse
   graph work already completed for the same committed generation inside one
   transaction. Pass that acquired result into client publication instead of
   independently reacquiring it. Invalidate reuse on actual native reentry or
   mutation. Start with transaction-local reuse; do not introduce a second
   long-lived HWND freshness authority or skip all PeekMessage publications.
   Instrument boundary reason, nesting depth, view generation, row count,
   changed-row count and reused work to prove exactly what was eliminated.
2. **Bound traversal cost.** Use the existing exact-generation index for
   relation validation and row lookup, and the already-pinned view for resource
   preparation. Preserve exact backing/generation comparisons and outer-scope
   pin transfer. The small experimental candidate covers only two local cases
   and was insufficient; it is not the proposed complete repair.
3. **Reduce publication volume.** After safe transaction reuse is established,
   avoid reserializing unchanged window/class fields and republishing unchanged
   menu trees, using the existing authoritative committed view. Retain full
   recovery and native-call failure paths. Investigate sparse-table scans and
   temporary buffers within the measured budget, without replacing ownership
   or retirement with unvalidated caches.
4. **Acceptance before delivery.** Repeat paired baseline/candidate trials on
   the same frozen inputs, control desktop window population and capture all
   control pixels with DPI-correct coordinates. Report visibility, full-paint,
   close/parent-recovery, CPU, idle publication rate and graph-work counters
   separately. Require repeatable benefit across all three dialogs, plus
   nested callbacks, no-message peeks that dispatch sent calls, destroy/recreate
   identity reuse, retained outer readers, rollback and failure tests. Set a
   numerical user-visible target from the corrected baseline, not the old
   cropped-frame or HWND-only timing.

The highest-value repair is to reduce redundant whole-graph acquisition and
publication while preserving exact generation lifetimes, local native mutation
visibility, nested callbacks, suspended readers, rollback and destruction.
Use the existing committed view as the sole authority. Separately address
repeated full reads / constructor checks, sparse-table scans and duplicate
menu publication only where their measured savings justify the change.
Acceptance must measure the last complete control image, not merely HWND
visibility, and include the original callback/lifecycle/failure tests before
any publication. Existing historical unsafe skip-publication experiments are
not candidate fixes.

## Isolated repair follow-up — frozen candidate experiment

This follow-up supersedes the earlier unresolved Custom-button diagnosis and
the earlier small candidate comparison; it does not replace their recorded
measurements. Owner authorized candidate repairs and measurements in isolation,
with no product-code changes or commits to the main worktree. New artifacts are
under `build/wow-dialog-candidates-20261202/`. The main worktree continued to
change independently, so these comparisons use a separately frozen input set.

### Inputs and candidate boundary

`freeze.json` records 2,000 source/header/object/package inputs and an immediate
second hash check with no changes during copying. The package baseline is
`F82E49B7-A1FE-4797-ADDB-62F1FEA38AEA`, not the earlier report's F077 package.
Baseline and candidate staged system manifests differ only in `WOW32.DLL`.
Original SOL/WINMINE images remain unchanged. `make-variants.py`, per-variant
diffs, build commands, linker responses and maps retain the exact experiment.

The measured `combined2` candidate substitutes four compatibility objects:

- `wow_user_object_bindings.c`: compare fresh, normalized observations with
  the committed view acquired in that same transaction. Skip the worker graph
  commit only when full identities, links and all fields that the existing
  commit writes are unchanged. Existing class name/atom construction fields
  are compared according to the worker's existing preserve-on-update behavior;
  cold descriptors still require a commit. Native recapture remains intact.
- `wow_window_words_binding.c`: keep local property validation, window-name
  capture and client-state updates even when the worker commit is redundant.
- `wow_user_borrow_scope.c`: reuse an already validated exact pinned view only
  within one synchronous graph traversal; retain collision checks and linear
  fallback for the row index. Avoid a second construction-only full read when
  client state already exists. Each new traversal starts with fresh scratch.
- `wow_native_controls.c`: translate original x86 PolyPatBlt records into the
  installed WOW64 native ABI at the existing native drawing boundary.

`reuse3`, an earlier cross-getter cache, was rejected: direct CCPU changes
inside the same scope must be visible to the next getter. It is retained only
as rejected experimental evidence. `combined2` does not contain that cache.
No observer import replacement, forced paint or diagnostic logging wrapper is
part of the measured repair.

### Custom blank OK: established cause

Frame sequences showed the OK button painted first, then erased in horizontal
bands while EDIT borders painted. Original `ntuser/rtl/draw.c::DrawFrame`
submits four PolyPatBlt rectangles. The selected x86 producer passes a 20-byte
record (four LONGs plus a 32-bit brush/color union). Installed GDI under WOW64
consumes a 24-byte record with a kernel-width union. Our compatibility leaf
previously forwarded the producer array without translation.

The independent native offscreen probe `poly-native.c` compared four border
rectangles with public PatBlt reference drawing. Both calls returned success:

| Native input stride | Mismatched pixels | Pixels painted outside expected border |
| --- | ---: | ---: |
| 20 bytes | 515 | 489 |
| 24 bytes | 0 | 0 |

The candidate converts each record, uses stack storage for up to eight records
and bounded heap storage for larger arrays, and preserves the native result
and error. `poly-check.c` linked the actual candidate leaf and compared counts
1, 4, 9 and 32 in both brush/color modes with the true native 24-byte call:
all eight cases had zero pixel mismatches, matching results/errors and
preserved selected brush. The installed native endpoint rejected color mode
in this probe; matching rejection is not evidence of successful color drawing.

The immutable NE resource parse `winmine-dialog-resources.json` also confirms
that Custom's unusually tall OK rectangle (80,30,30,44 dialog units) is original.
Its shape was not the cause. `poly-custom-diagnosis` and
`combined-custom-diagnosis` retain complete images with OK and all EDIT borders
present after the fix. No original source mirror was edited.

### Correctness checks and discarded setup attempts

Isolated rebuilt fixtures passed baseline window-borrow and candidate
window-borrow, graph-snapshot, window-procedure, window-reclaim, original-modal,
native-nested, dialog-lifecycle, creation-unwind, native-identity and
native-foreign. The candidate's same-scope mutation witness reports
`errors=0`, including direct existing-state validation and nested publication.
Real dialog tests cover init rejection, exception rollback, resource ownership
and dying-callback denial. Retirement and creation tests retain their original
identity, nested, veto and cleanup assertions.

The callback-graph fixture additionally passed after restoring its required
test-only observation points around the candidate graph/terminal functions:
`WOW_CALLBACK_GRAPH_OVERLAP errors=0 graph_succeeded=1 serialized=1 restored=1`
and `WOW_TERMINAL_SCHEDULE errors=0`. These points are absent from the timed DLL.

Retained failed setup attempts include stale pre-migration fixture objects,
an old specialized dialog archive, and a candidate link that accidentally
overrode callback test observation points. They are not passed gates or
evidence of a product regression. `checks/` contains corrected sources,
link inputs, owned process records, timeouts and output witnesses. This is a
targeted isolated validation set, not full product release acceptance.

### Owner's strengthened target and XP mechanism comparison

The owner explicitly rejected treating a roughly 20% gain as completion and
requested a multiple-fold improvement. Further experiments target at least
2x speedup, with complete-control drawing as the primary visible measure and
opening/closing retained as separate measures. The first `combined2` results
are intermediate evidence, not satisfaction of that strengthened target.

Read-only reference inspection used the locally registered XP SP1 source at
`O:/repos.external/winxpscodes/Source/XPSP1/NT/windows/core/ntuser/`.
`xp-paint-reference-hashes.json` records the inspected originals. No kernel
source was imported, compiled, linked or copied into a candidate.

| Original mechanism | Verified location | Implication for this adapter |
| --- | --- | --- |
| Callback window fast path, otherwise indexed handle/type/uniqueness validation | `client/wow.c:27`, `rtl/wow.c:150`, `inc/wow.h:18` | A getter should not multiply into repeated desktop-wide reconstruction merely to obtain an existing object. Preserve identity/lifetime validation while reducing lookup work. |
| Per-window update region; invalidations union into existing region | `kernel/update.c:905` | Keep native invalid-region ownership and coalescing; do not introduce a second repaint scheduler. |
| Paint-ready count sets/clears `QS_PAINT` only on transitions | `kernel/paint.c:1433` | Painting is driven by pending invalid work, not repeated full-tree publication from every query. |
| BeginPaint consumes the window update region and intersects the DC with it | `kernel/paint.c:310` | Keep native clipping/background behavior and correct native ABI conversion. |
| Button and EDIT handle WM_PAINT through BeginPaint / control paint / EndPaint | `client/btnctl.c`, `client/editsl.c` | Separate control painting is normal; expensive adapter work between those paints causes the visible progressive delay. |
| Dialog show may explicitly UpdateWindow, including relevant children | `client/dlgbegin.c`, `kernel/update.c:1515` | Do not replace synchronous completion semantics with deferred paint merely to improve a timer. |

The public contracts agree with this distinction: [update-region coalescing](https://learn.microsoft.com/en-us/windows/win32/gdi/the-update-region),
[synchronous UpdateWindow](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-updatewindow),
and [per-thread GDI batching](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-gdigetbatchlimit).
Batching is not proof that all controls paint atomically, and changing batching
limits has not been established as the measured bottleneck here.

The next isolated `linear` experiment removes two quadratic operations still
present in the first candidate: scanning all existing graph rows on insertion,
and rescanning the borrow lists separately for every row's outer-scope transfer.
Its per-traversal exact-key index has collision checks and a full-table fallback.
Transfer checks that every exact pin exists before mutation, then unlinks in
one pass and reinserts in the original row order, preserving final ownership
and release order. It adds no cross-call state cache and drops no native
observation or existing-state validation. Performance qualification is pending.

### Subsequent isolated rounds and work-count accounting

The owner additionally requires time complexity, space complexity and absolute
query/computation counts for every optimization round, alongside elapsed time.
Define N as observed graph rows, E as directed relations (at most four per row),
B as retained scope borrows, K as graph-processing calls, and M as menu items.
Report expected and fallback behavior separately. A changed constant factor or
fewer calls is not an asymptotic improvement. Peak allocated bytes must be
measured separately from an O(N) space bound.

`linear` removes quadratic row searches and repeated borrow-list scans using
transaction-local indices. With available index capacity its traversal/transfer
work is O(N+E+B); full-index fallback still permits quadratic work. It uses
O(N) row/transfer scratch plus fixed 512-entry view and 4096-entry row indices.
`dedup` suppresses successful repeated menu capture within one transaction;
its fixed exact-key table has collision fallback, so it does not establish a
better worst-case bound. `validated` retains O(N) scoped topology scratch and
freshly validates every WND/CLS view before reuse; this reduces reconstruction
work but retains O(N) validation per attempt. `validatedall` extends the input
set check to all-root calls, adding O(B) input-list validation and O(B) scratch.

The `ram-worker` candidate uses the existing owned-RAM read path for known
allocated WND relations and MENU fields. Menu-item bulk reads are limited to
the first allocation page; arbitrary addresses and later items retain the
original scalar path. This is a constant-factor change, not a complexity
improvement. Its 75 frozen link inputs were stable; a baseline relink matches
the original executable byte-for-byte after excluding identified COFF/debug
timestamps (the normalizer also excludes PE checksum/export timestamp fields).
No original source mirror was edited. `ramall` combines this worker with
`validatedall`; all 13 lifecycle/fault fixtures and their original marker
assertions passed. This remains isolated research, not release qualification.

Two diagnostic SOL runs with 150 background windows give the following
before-visible counts. The comparison is `linear` to the combined `ramall`,
not attribution to a single change. These are individual diagnostic runs;
instrumentation time is not the timing acceptance baseline.

| Operation | linear | ramall | Removed |
| --- | ---: | ---: | ---: |
| Whole-graph attempts | 299 | 300 | -1 |
| Relation queries | 285068 | 197048 | 88020 |
| Row-index queries | 287036 | 198884 | 88152 |
| Menu subtree captures | 1074 | 429 | 645 |
| Full window-view reads | 71276 | 120715 | -49439 |

The increased reads include validation and cache construction. Consequently,
the all-root cache extension is not established as a useful optimization.
Overall repeated graph cost remains proportional to K times graph size.
Exact data are retained in `ramprofile/work-count-comparison.json` and both
profile summaries under the isolated candidate evidence root.

Single `ramall` smoke observations, in milliseconds, were: private SOL first
visible 1109, last pixel change 1578, close 360; ordinary-desktop Custom 890,
1406, 500; ordinary SOL 1454, 2750, 718; ordinary Best Scores 719, 1188, 532.
These are not repeated paired speedup claims. The Custom frame at 1406 ms was
visually checked: all three edit borders, labels and the tall OK button are
present. SOL last-change timestamps can include focus-cue changes; they must
not be relabeled complete-control times without frame review. The 2x target
has not been demonstrated.

The next `reachable` candidate returns to non-null-root scratch. A different
receiver may reuse it only after a directed reachability traversal proves
exactly the same row set, followed by fresh validation of every full view.
This adds O(N+E) reachability work with a bounded 512-row fallback and fixed
2560-byte queue/visited arrays; it drops neither identity checks nor live-state
validation. Its combination with `ram-worker` passed 13 regression fixtures;
real-program measurement is in progress. Exact allocated peak memory remains
unmeasured and must not be inferred from the asymptotic space bound.

### Desktop-scope amplification experiment

The owner's architectural question prompted a scale experiment rather than
another cache variant. The same `ramprofile` executable/package opened the
same SOL Options on private desktops containing 0, 150 and 300 unrelated
STATIC windows. Each run completed and retained 13 visible controls. Counts
below subtract the before-command snapshot from first-visible, aggregating
profile thread rows. Whole-graph attempts stay nearly constant while graph
row work and relation queries grow with unrelated desktop population.

| Background windows | Graph attempts | Published/validated row visits | Relation queries | Full-view reads | First visible ms | Last pixel ms | Close ms |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 310 | 8046 | 30711 | 18628 | 719 | 969 | 219 |
| 150 | 302 | 53387 | 198064 | 121337 | 1078 | 1656 | 485 |
| 300 | 307 | 100424 | 371795 | 227616 | 1703 | 2593 | 562 |

These are single diagnostic runs with profiling overhead, not repeated timing
acceptance or visually established complete-control deadlines. The 600-window
attempt exited 93 in the observer's explicit 300-window preflight limit before
starting the workload; it is not a product failure. Supported 300-window data
completed separately. `desktop-scaling-results.json` and
`summarize-desktop-scaling.py` retain raw-to-table derivation.

Source tracing identifies the scope expansion: `refresh_graph` always adds
the desktop root, `project_graph_attempt` starts with all prior observations
and recursively follows all four relation kinds, and object validation enters
`wow_user_borrow_client_graph`. Parent-to-desktop then child/sibling traversal
connects an ordinary control access to unrelated processes. This is adapter
policy, not an XP requirement that each object lookup rebuild desktop state.
The proposal now distinguishes identity validation, retained aliases, changed
observation publication and explicit desktop enumeration. Removing unrelated
desktop population from ordinary dialog work is an architectural acceptance
criterion; immutable raw-pointer consumers still require a field/read/write
audit before changing representation or dropping traversal.

### Reader audit and first local-scope candidate

`original-window-reader-audit.json` records hashes and raw relation-access
matches for all 53 original USER C sources selected by the frozen WOW32 build
graph; no selected source was missing. Matches include inactive branches and
are audit leads, not execution coverage. Manual inspection distinguishes
button WM_PAINT, parent notification, dialog child-ID lookup and bounded
control navigation from `_GetWindow`/GetPrevPwnd's desktop sibling traversal.
The original USER16 `usercli.asm` optimized-thunk definitions include local
GetWindow/GetTopWindow calls. This prevents claiming that all external access
can be intercepted for lazy population without further reader/binary evidence.

The isolated `localcheck` candidate takes a narrower, conservative first step.
At ordinary refresh boundaries it reads existing current-process observations
from the same page-domain owner, checks coverage of all required local roots
and operands, freshly captures every local window, and compares every mutable
observed field. Only an unchanged local set takes the existing local-state
publication path without copying or republishing the entire desktop. Changed
state, new/missing roots, explicit desktop/external operands, or an unavailable
check retain the existing complete path. It adds no guest changes, native
window ownership, persistent state cache, or external-window filtering.

Complexity is not yet independent of D: the process-filtered reader still
scans the owner's existing lifetime list, then copies/sorts L local rows.
The check costs O(D + L log L + R log L), where R is required operands, plus
local native captures. Its explicit row scratch is O(L), released before any
full-path fallback; the complete fallback and subsequent borrowed-graph/menu
stages retain their prior costs. Exact peak process memory is not measured.
The new candidate-only worker export provides filtered observations, not a
second registry or a new projection owner.

The combination passed 13 original lifecycle/fault fixtures and original
marker assertions. Callback/terminal instrumentation was rebuilt on the
changed candidate source rather than reusing an older adapter. Four real-app
smokes passed. In the private SOL run, before-visible local-check deltas were
311 attempts, 231 accepted, 80 fallbacks, 6959 local row reads and 6122 native
captures; 81 full graph attempts remained. First-visible was 859 ms, last
pixel change 1187 ms and close recovery 329 ms. These are single observations,
not 2x qualification. Ordinary-desktop results remain variable and require
paired review. The separate counted diagnostic and repeated A/B trials are
pending; the first diagnostic link failure was an omitted new worker import,
not a runtime failure, and its failed logs are retained.

## Local-check repeated trials and actual-reader diagnostic

The completed `local-visible-paired-results.json` records an ABBA sequence on
an ordinary visible desktop with 150 additional owned hidden windows. Each
variant has two observations per workload, not a tail-latency estimate.
Baseline -> localcheck median first-visible/close times, in milliseconds:
SOL 3922/1648.5 -> 2031.5/836; Custom 1883/1156 -> 946/507;
Best Scores 1249.5/1125.5 -> 617.5/414. All twelve harness runs exited zero.
These are stress-condition results, not universal twofold acceptance.

Pixel review changes their interpretation. Candidate Custom's complete visible
content appears at 1532 and 1219 ms, with the preceding frames missing Mines
content. Candidate Scores completes at 907 and 1000 ms. However, baseline
Scores run 4's final frame at 3250 ms still lacks the heading and score rows.
It has no observed complete-image time; the raw last-pixel median must not be
reported as a complete-drawing speedup. Baseline Custom's missing OK/borders
also preclude a correct complete-image baseline. SOL's later focus changes
must be separated from initial content appearance. Private-desktop GetDC
frames contain unrelated desktop pixels and are not visual acceptance.

The separate baseline geometry run completed zero and reproduces the candidate
SOL geometry exactly: client origin (213,255), endpoint (600,543), dimensions
387x288; OK and Cancel bottom 549, six physical pixels outside the client.
This establishes a pre-existing layout defect, not candidate-induced cropping.
Whole-control visual acceptance remains incomplete even when labels appear.

`localprofile/profile-summary.json` compares the prior ramprofile diagnostic:
full graph attempts 300 -> 79, observed projection row visits 53339 -> 18709,
full-view reads 120715 -> 99718, relationship calls 197048 -> 196769,
native captures 7268 -> 7558. The increase of 290 captures is retained as a
negative result. The configurations also differ in all-root versus non-null
root scratch reuse, so the read reduction is not attributable solely to the
local check. Its complexity and O(L) scratch remain as described above;
the global metadata scan and borrowed graph traversal still depend on D.

`readertrace/results.json` records a completed isolated SOL diagnostic with
150 additional windows. Five selected host original control sources were
copied with hashes and rebuilt with a counting REBASEPWND macro; its return
value is unchanged. Before -> painted recorded 20 parent and 2 child accesses;
after close the totals are 20 parent, 3 child and 12 sibling accesses. No
recorded edge had the desktop as its source. This is evidence for auditing
narrow host-reader demand, not proof that desktop backing can be removed:
direct members, REBASE/REBASEALWAYS, previously defined inline functions,
other sources and immutable guest readers are outside this instrumentation.
The diagnostic adds eight 64-bit counters (64 bytes) and O(1) counting per
instrumented access; it is not a timing candidate or performance repair.
No main-worktree product code or published package was changed.

## Same-owner local-record index candidate

`localindex-worker` adds a non-owning intrusive index to the existing window
lifetime records. Insert and process-identity update maintain membership;
central disposal unlinks before freeing. Retired local generations remain
indexed until disposal and are filtered by the existing currentness check.
Other-process requests preserve the original full-list path. No object state,
relationship snapshot, ownership reference or additional allocation is added.
The WOW binary is byte-for-byte the previous localcheck binary.

For a current-process query, the metadata scan changes from O(N) to O(L+Q),
where N is all retained records, L current local windows and Q retained old
local generations. Copy/sort remains O(L log L), required-root lookup remains
O(R log L), and subsequent full borrowed-graph work is unchanged. Insert and
unlink are O(1). Two pointers add 8 bytes per record in the selected x86 ABI,
plus one 4-byte list head; the diagnostic counter adds 8 bytes. Total retained
view space remains O(N), with an additional 8N+4 bytes for the index, not O(L)
process memory. Existing per-check O(L) row scratch remains unchanged.

The candidate passed the 13 targeted fixtures and original marker assertions.
The first callback fixture link mistakenly used its uninstrumented RSP;
12 passed and that case reported three terminal-schedule assertion failures.
Relinking with the existing corrected callback RSP and unchanged instrumented
objects passed. Both results are retained; this is not whole-product acceptance.

`localindex-comparison.json` contains one SOL private-desktop diagnostic per
variant, 150 extra windows. `localscan-worker` is localcheck with only the same
metadata counter added. Before -> first-visible counts, old scan -> index:
metadata visits 164847 -> 20886 (-143961, 87.3%); borrowed-view lookups
51284 -> 51682 (+398); graph walks 301 -> 303; local native captures
6256 -> 6317 (+61). These samples do not have exactly equal call counts, so
the reduction is not presented as a matched instruction-level replay.

First-visible 1125 -> 859 ms; close 313 -> 313 ms; worker observation CPU
3453 -> 3313 ms. Raw last pixel 1532 -> 1187 ms is retained only as diagnostic
metadata because private-desktop captures are not full-image acceptance.
The legacy `dialog-visible-ms=15875` includes the fixed observation interval;
`visible-detection-ms=859` is the actual first-visible metric. A preliminary
commentary misread was corrected immediately after checking the log sequence.
No twofold total improvement is established by this round. The next structural
problem remains full borrowed-graph preparation, including direct relation
readers that the earlier macro-only instrumentation does not cover.

## Native dialog frame sizing and complete-image evidence

The immutable SOL resource audit (`sol-original-dialog-dimensions.json`) parses
its NE dialog table without modifying bytes. Options is 134x101 dialog units;
OK and Cancel are at y84 with height14, leaving three dialog units below them.
The measured control mapping is three physical pixels per unit on this run.
Its intended client size is therefore 402x303, with nine pixels below buttons.
Baseline and localcheck instead produced 387x288, clipping six pixels.

The selected original `client/dlgbegin.c` calls `RealAdjustWindowRectEx` before
native creation. The selected `client/winmgrc.c` implementation calculates
nonclient borders with the original `GetWindowBorders` algorithm. Combining
that old border calculation with modern native window creation underallocates
the client area in this case. This is distinct from the PolyPatBlt stride defect.

The isolated `nativeframe` candidate routes only that original dialog creation
call through a small adapter to public native `AdjustWindowRectEx`. Its source
copy hash matches the earlier selected-reader audit. Original resources and
main-worktree product sources are unchanged; no kernel code was imported.
The candidate composes localcheck WOW changes and the localindex worker.
Actual client dimensions become exactly 402x303. Both buttons end at screen
y705 and the client ends at y714; the full-window screenshot shows complete
button borders. This exact predicted geometry change confirms the mismatch.

Four relevant original modal/creation-unwind/dialog-lifecycle/callback fixtures
and their original marker assertions pass. Three ordinary visible application
runs also exit zero. Reviewed changed-frame sequences establish:

| Workload | First visible ms | First reviewed complete frame ms | Preceding incomplete frame ms | Close ms |
| --- | ---: | ---: | ---: | ---: |
| SOL Options | 1750 | 2610 | 2516 | 547 |
| WINMINE Custom | 672 | 969 | 906 | 328 |
| WINMINE Best Scores | 640 | 937 | 875 | 313 |

`nativeframe/results.json` records image hashes, exact geometry and frame paths.
SOL's preceding frame lacks both buttons; Custom lacks Mines content; Scores
lacks the Expert row. Full-window screenshots confirm final content and bounds.
These are single-run correctness observations, not paired performance evidence.
This change replaces one constant-size sizing calculation with one public API
call per reached dialog sizing site; explicit adapter time/space are O(1).
It makes no claim to reduce graph queries or measured process memory. Full
borrowed-graph preparation remains the next performance architecture problem.

## Correctness-matched visible ABBA result

`fairbase` starts from the frozen original implementation and adds only the
same PolyPatBlt width correction and native dialog frame-sizing adapter used
by `nativeframe`. The original frozen worker remains its worker. The optimized
side is localcheck WOW plus localindex worker and the same frame adapter.
`fairbase/inputs.json` records exact object substitutions. Staging changes only
the existing package identity field; stamping a separate verification copy
proved byte identity with the staged diagnostic DLL. Repeated run manifests
are identical within each variant (`fair-visible-visual-review.json`).

Initial visible preflight returned input-desktop error5 twice. The user
requested retry; the next preflight passed. An attempted package re-prepare
correctly rejected the existing destination; a subsequent raw/stamped DLL
comparison used the wrong identity representation and was corrected by
stamping an independent verification copy. These were setup failures before
application launch and are retained separately. No failed timing sample was
removed from the comparison series.

`run-fair-visible-paired.ps1` then completed twelve ordinary visible-desktop
cases, ABBA per workload, with zero additional population windows. Both samples
per variant passed for all workloads. Changed-frame sequences were reviewed;
all twelve final frames have complete text and borders, while each preceding
recorded frame lacks final control content. Unlike the earlier defective
baseline comparison, Custom also has its OK label and all edit borders.

| Workload | First-visible median ms, base -> candidate | Complete-frame median ms, base -> candidate | Complete-frame ratio | Close median ms, base -> candidate |
| --- | ---: | ---: | ---: | ---: |
| SOL Options | 2288.5 -> 1078 | 4132.5 -> 1750 | 2.36x | 1172 -> 492.5 |
| WINMINE Custom | 1304.5 -> 656 | 2258 -> 953 | 2.37x | 788.5 -> 390.5 |
| WINMINE Best Scores | 992.5 -> 531 | 1625 -> 789 | 2.06x | 859.5 -> 406 |

This is the first correctness-matched repeated visible series meeting the
2x complete-frame median target for all three dialogs. It is not universal
performance acceptance: there are two samples per variant, frame sampling
bounds the completion time, and full borrowed-graph desktop dependence remains.
The preceding sections retain per-stage complexity, memory and absolute work
counts; this series validates their composed user-visible effect, not new
per-call instrumentation. Its real-app DLLs do not instrument every baseline
operation, so do not invent an exact whole-program query delta for this table.

## DC publication candidate: no demonstrated hot-path benefit

`dcquery` preserves native-call execution restoration and attempts to omit
return publication only for same-thread non-NULL GetDC/GetWindowDC/GetDCEx,
with supported flags, no admitted callback entry, restored execution ownership,
and no pending scheduler publication. It leaves paint/message operations on
the complete path. A TLS callback serial and fixed counters add constant space;
a qualifying return would replace graph/menu publication with O(1) checks.
[GetDC](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getdc)
and [GetDCEx](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getdcex)
describe DC acquisition and clipping; in contrast,
[BeginPaint](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-beginpaint)
can send WM_ERASEBKGND. The local XP `kernel/dc.c` was read and hashed only,
not imported. Public documentation alone is not proof of every callback path.

The candidate builds and passes 13 targeted fixtures plus original assertions.
The initial procedure-fixture link failed because that fixture renames its
callback entry/leave functions. Recompiling with the frozen fixture's actual
renaming flags resolved the setup mismatch. Exit counters show these fixtures
exercise fallback, not the qualifying fast branch. Real SOL private-desktop
execution also reported considered/skipped/callback/other counters all zero.
First-visible was828 ms and close281 ms, but no improvement can be attributed
to an unused path. This candidate is not selected as a performance repair.
A standalone native DC contract probe was written but not built/run.

Existing measured caller attribution (`deep/caller-summary.json`) instead
places DefWindowProcA at61 return publications before visible, compared with
only two each for BeginPaint and EndPaint. During the shown observation phase,
PeekMessage return paths dominate repeated publication. `quietpeek` is a new
unaccepted candidate for an empty, normally completed peek with no intervening
admitted callback and no outstanding execution/publication obligation. FALSE
alone is insufficient. Available-message, callback, exception, scheduler-wait
and uncertain-owner paths retain the full publisher. It is built; regression,
fast-branch coverage and a specific FALSE-with-sent-callback mutation case must
be verified before selection or performance claims.

### Quiet empty-peek diagnostic (not accepted)

The isolated `quietpeek` variant and its observer built successfully. All 13
selected fixtures and their original assertions passed. A same-observer private
desktop SOL comparison with 150 owned background windows completed for both
`nativeframe` and `quietpeek`; raw phase counts are in
`build/wow-dialog-candidates-20261202/quietpeek/comparison.json`.

During visible-to-observation-end, control to candidate counts were:

| Operation | Control | Candidate | Difference |
| --- | ---: | ---: | ---: |
| Borrow graph walks | 1349 | 813 | -536 |
| Relation lookups | 246807 | 148898 | -97909 |
| Local native captures | 29116 | 15370 | -13746 |
| Menu captures | 2622 | 1182 | -1440 |
| Fresh cached-view validation rows | 7137 | 18117 | +10980 |

The candidate skipped 479 empty-peek publications; one callback and one
owner/pending case retained publication. It skipped none before visibility.
Worker CPU over the opening/observation interval was 3219 to 2735 ms. Visible
latency was 829 to 1000 ms and close recovery 297 to 375 ms, worse in this
single unpaired comparison. This is evidence of reduced idle work, not an
opening/closing speedup or complete-image acceptance.

An eligible boundary replaces publication with an O(1) guard, with 8 bytes TLS
per thread, 40 bytes diagnostic counters, and constant stack overhead. Fallback
publication and its desktop-dependent work remain unchanged. Existing fixtures
exercise callback fallback, but explicit sent-callback mutation observation,
callback-entry coverage, and other-thread mutation semantics remain unproven.
The candidate is therefore not selected for acceptance. The earlier visible
ABBA result belongs to `nativeframe`, not this experiment.

### Second visible ABBA series and empty-peek guard limitation

`run-fair-visible-repeat.ps1` completed all 12 cases with exit 0. All final
control frames and preceding incomplete frames were reviewed; hashes and
per-run reviews are in
`build/wow-dialog-candidates-20261202/fair-visible-repeat-reviewed-results.json`.
Median milliseconds (correctness-matched baseline to nativeframe candidate):

| Dialog | Visible | First complete controls | Close recovery |
| --- | --- | --- | --- |
| SOL Options | 4101.5 to 2172 | 6601.5 to 3242 (2.04x) | 1695.5 to 680 (2.49x) |
| Custom | 1476.5 to 703 | 2476.5 to 1070.5 (2.31x) | 922 to 383 (2.41x) |
| Best Scores | 1273.5 to 813 | 2148 to 1172 (1.83x) | 945 to 445 (2.12x) |

This repeats existing binaries, not a new optimization round; algorithmic
complexity and memory costs are unchanged. Do not claim uniformly stable 2x
full-control latency: the second Best Scores series is below that threshold.
Desktop/workload conditions varied. SOL candidate runs 2 and 3 captured
unrelated application pixels after first completion, then recovered. Their
first complete frames are 2953 and 3531 ms, whereas raw last-change values are
4469 and 8938 ms. The observer reads the visible screen DC at client coordinates,
so these later changes are not control-load evidence. Keep these samples and
limitations explicit; no samples were silently discarded.

A separate native contract probe,
`quietpeek/native-no-callback-mutation.c`, showed a thread changing a test-owned
child ID from 771 to 772 with zero WndProc calls and a subsequent empty
PeekMessage. Output: `available=0 callbacks=0 id=772 error=0`, exit 0. Its first
version used a message-only top-level window, received error 1401, and is
preserved with v1 logs; the corrected probe uses a real child and disposes both
owned windows. This is a native-mechanism counterexample, not a product-level
stale-view regression test. It disproves the general inference that empty Peek
plus unchanged callback serial establishes unchanged native object state.
Consequently quietpeek remains excluded from acceptance; a retained-observation
or mutation contract must be demonstrated before removing that publication.

### Further isolated traversal reductions

`storewalk` reuses an exact binding/generation's already-validated observation
from the current traversal when saving reuse scratch. Slot collisions retain
the original reread. Subsequent getter validation remains fresh. Its 13 focused
fixtures and original marker assertions passed. In the private SOL/150-window
diagnostic it avoided 26,314 full-view rereads before visibility; 127,409 by
close. The save pass remains O(N), existing scratch remains O(N), and two new
diagnostic counters occupy 16 bytes. Same-observer, single-run control to
candidate timings were visibility 1093 to 781 ms, close 344 to 484 ms, and
opening/observation worker CPU 3578 to 2922 ms. The worse close result and
single private run prohibit a general visual-performance claim.

`sourcepin` builds on storewalk. The graph loop already retains the exact
source generation in its scope before following four edges; reuse that pin
instead of acquiring/releasing it separately for each edge. Each worker
relation read and target validation remains, and the public standalone relation
getter keeps its original pin path. Thirteen focused fixtures and original
marker assertions passed. The private SOL/150-window diagnostic avoided
198,212 source pin acquisitions, the same number of releases and shared-lock
pairs from pre-open to visibility; close avoided another 86,692 pairs.
The algorithm's asymptotic time and existing O(N) scratch are unchanged; added
diagnostic storage is 16 bytes. Same-observer direct storewalk control to
sourcepin timings were visibility 1282 to 1032 ms, close 453 to 328 ms, and
opening/observation worker CPU 3687 to 3250 ms. These are single diagnostic
runs, not complete-drawing acceptance. Exact phase counters and commands are
in the ignored research directories `storewalk/comparison.json`,
`sourcepin/comparison.json`, and their `run-*-smoke.ps1`/control entrypoints.

The cumulative sourcepin visible ABBA series is being recorded separately as
`sourcevisible0`; completion and first-complete frame review are required
before drawing conclusions. Main-worktree product code remains untouched.

The ownership audit also rules out a redundant proposed cache: generation
host storage already persists under the page-domain owner (`wow_window_words_
acquire_generation` transfers its initial allocation reference to that owner).
Ordinary scope exit does not destroy a live generation's storage. Remaining
work is validation, lifetime protection and publication scope, not absence of
persistent host state. Retired-window collection still scans the full record
list; each eligible retired target can additionally scan published incoming
edges. This is an inspected residual O(D + R*D) path (R eligible retired records),
not a measured claim that it dominates the current dialog latency.

### Cumulative sourcepin visible ABBA result

All twelve `sourcevisible0` runs completed with exit 0. Each variant used an
identical package manifest throughout its six runs. Every first-complete frame
and preceding incomplete frame was inspected and hashed; consolidated evidence
is `build/wow-dialog-candidates-20261202/source-visible-reviewed-results.json`.
The correctness-matched baseline and cumulative candidate median milliseconds:

| Dialog | Visible baseline/candidate | Complete controls baseline/candidate | Close baseline/candidate |
| --- | --- | --- | --- |
| SOL Options | 4382 / 1493 | 6749.5 / 2258 (2.99x) | 1523.5 / 531 (2.87x) |
| Custom | 1336 / 656 | 2320.5 / 984.5 (2.36x) | 781 / 351.5 (2.22x) |
| Best Scores | 984 / 523.5 | 1586 / 789 (2.01x) | 758 / 336 (2.26x) |

The SOL first baseline completed at 6421 ms, then captured unrelated pixels
at 13640 ms and recovered at 13718 ms. Use its first-complete review, not raw
last-change, which would inflate the ratio. All four Custom observations show
16/30/99, unlike earlier 8/8/10 series; compare within this series rather than
pooling unlike input states. Both variants have identical PolyPatBlt and native
frame-sizing correctness repairs; all complete Custom images include OK text,
border and three populated edit controls. Both variants preserve original guest
bytes. Two samples per variant/workload are not a tail-latency or universal 2x
guarantee; Best Scores first visibility improves only 1.88x in this series.

This verifies cumulative complete-drawing improvement for these workloads and
inputs. It does not prove desktop-population independence: scope graph traversal
still follows desktop edges. The next architecture gate remains separating
local observation/validation from unrelated desktop graph processing without
losing direct original readers, retired aliases, or required mutation visibility.

### Residual desktop-size dependence of the cumulative candidate

`run-source-scaling.ps1` completed six private-desktop runs of the identical
sourcepin candidate: zero, 150 and 300 test-owned background windows, twice
each. Every run exited 0 and disposed its owned population. Consolidated phase
counts are in `build/wow-dialog-candidates-20261202/source-scaling-results.json`.
Opening phase is the counter difference from before command to first visibility.

| Added windows | Visible ms | Close ms | Relation edge reads | Graph walks | Local native captures | Reuse-validation rows |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 687.5 | 234 | 26544 | 280.5 | 5274 | 2814 |
| 150 | 1070 | 305 | 201334 | 298 | 5672 | 21657 |
| 300 | 1461 | 492 | 330610.5 | 265.5 | 5216 | 36006.5 |

Values are medians of two runs. Despite similar local capture and traversal
invocation counts, relation work rises 12.46x from zero to 300 added windows,
while visible and close latency rise 2.13x and 2.10x. Absolute work counts
support remaining dependence on unrelated desktop population; sequential
population order can introduce elapsed-time drift, so timings alone are not
causal proof. Private captured pixels are not complete-drawing acceptance.
No code changed in this measurement round, so time/space complexity is unchanged.
The cumulative candidate is therefore **not** accepted as desktop-independent.
The next required architectural change must reduce the objects visited and
validated by local operations, while preserving required copied-state reads
and retained-pointer lifetime. Further constant-factor reductions alone cannot
satisfy that gate.


### Whole-RAM write-watch diagnostic: rejected as an optimization

The isolated watchprobe retains every sourcepin validation and publication.
It queries a MEM_WRITE_WATCH worker allocation before checked-graph reuse,
and resets after successful validation or scratch storage. No result skips
work. All 13 existing fixtures and original markers passed; fixtures without
the optional research export exercise fallback only. Three actual SOL runs
exercise the export, each with 150 owned unrelated windows and successful cleanup.

| Opening observation | Run 1 | Run 2 | Run 3 |
| --- | ---: | ---: | ---: |
| Queries before repeated validation | 123 | 123 | 123 |
| Clean / dirty / errors | 2 / 121 / 0 | 2 / 121 / 0 | 2 / 121 / 0 |
| Records covered by clean results | 366 | 366 | 366 |
| Records actually freshly validated | 21,924 | 21,912 | 21,912 |
| Additional reset queries | 288 | 292 | 291 |
| Query and reset time, milliseconds | 29.457 | 31.5272 | 26.5619 |
| Dialog visibility, milliseconds | 907 | 1,016 | 906 |

This diagnostic eliminates zero validations and leaves the time complexity
unchanged. Clean results cover only approximately 1.67% of record reads,
before addressing correctness. Scratch storage adds one pointer per reserved
RAM page, plus fixed diagnostic state. The native API's internal complexity
is not assumed constant. These private-desktop timings are neither
full-control visual acceptance nor a paired speedup comparison.

The coarse whole-RAM gate is rejected. Physical alias and page-address tables
live on the host heap, remapped backing can reside outside the reservation,
and window observations include host metadata. The earlier decommit/recommit
experiment also showed that content can change without a dirty report.
Any selective approach must cover these changes and preserve the original
same-scope corruption check.

Receipts under build/wow-dialog-candidates-20261202: watchprobe/results.json,
watchprobe/candidate.diff, writewatch-profile/control-equivalence.json,
writewatch-profile/mapping-audit.json, and watchprobe-checks. The baseline
comparison established matching executable/data bytes and relocation targets;
whole-object identity is not claimed. Product edits remain isolated. The
cumulative candidate remains sourcepin, with desktop-size dependence unresolved.


### Page and publication locality diagnostics

Pageprobe retained all original reads and validations. In three private SOL
runs with 150 owned unrelated windows, 21,672/21,691/21,603 completed classified
opening rows touched no pages written since the diagnostic baseline, while
229 rows in each run touched dirty pages and zero took an unknown address
route. This is approximately 98.95% clean. Host metadata, mapping and
allocation changes remain separate obligations. Its 64 KiB tracking storage
and additional span classification do not reduce work; no skip was implemented.
The native classifier contract covered clean, dirty, cross-page and unknown
addresses and disabling classification on reset. Results are in
`build/wow-dialog-candidates-20261202/pageprobe/results.json`.

Pubprofile retained every publication write and compared base WND, WW and
applicable projected CLS bytes before/after each row. Its 13 original fixtures
and original marker checks passed. Actual private SOL/Custom/Scores runs
completed with successful owned-process/window cleanup. The original guests,
sourcepin borrow code and localindex worker were retained.

| Opening run | Publication rows | Rows changing bytes | Unchanged rows | Visible / close ms |
| --- | ---: | ---: | ---: | ---: |
| SOL 1 | 72,332 | 53 | 99.9267% | 1,031 / 359 |
| SOL 2 | 71,891 | 51 | 99.9291% | 859 / 281 |
| SOL 3 | 71,180 | 54 | 99.9241% | 765 / 281 |
| Custom | 36,818 | 39 | 99.8941% | 437 / 187 |
| Best Scores | 24,355 | 49 | 99.7988% | 328 / 234 |

Closing similarly changed only 44 of 26,902–27,268 SOL row executions,
21 of 19,424 Custom rows and 23 of 18,436 Best Scores rows. These counts are
row executions, not distinct windows. Projected storage includes both local
and foreign observations. Equal bytes for an observed execution do not prove
that future unchecked publication skipping is correct. Private visibility
and close timings are not complete-control visual acceptance or A/B speedups.

Pubprofile reduces zero operations; it adds copies/comparisons proportional
to rows times fixed layout sizes, with 276 bytes of scratch per publication
call and 96 bytes of global counters. Its source and per-phase receipts are
`build/wow-dialog-candidates-20261202/pubprofile/candidate.diff` and
`pubprofile/results.json`. The main architectural opportunity is avoiding
unchanged graph work, not speeding up these diagnostic comparisons.

Separately, publishcheck removes one redundant shared-lock identity check per
unchanged cached row, because the final publisher already validates every
binding/state pair under one exclusive lock before any writes. All 13 fixtures
and original markers passed. Interleaved sourcepin/candidate/candidate/sourcepin
SOL measurements removed 21,886/21,327 opening lock pairs and 5,229 closing
pairs. Median visibility was 1,156 to 1,008 ms, close 312.5 to 328 ms, and CPU
observation 3,687.5 to 3,672 ms. Two samples and large drift do not establish a
stable performance gain; this remains an unselected candidate. Complexity
stays O(N), with an additional 8-byte diagnostic counter. Receipts are in
`build/wow-dialog-candidates-20261202/publishcheck/comparison.json`.


### Correctness qualification: raw relationship identity

A new negative test invalidates correctness acceptance of sourcepin and its
unrepaired cached descendants. The fixture allocates unrelated guest RAM,
copies the legitimate relationship target HWND into its first word, warms the
cache, and redirects the source parent pointer to that allocation. Comparing
only copied destination HWND values cannot detect this substitution.

| Exact same fixture object | Run 1 | Repeat | Observed behavior |
| --- | ---: | ---: | --- |
| sourcepin cached traversal | exit 1 | exit 1 | Incorrectly accepted; error 0 |
| sourcepin with cache fast path disabled | exit 0 | exit 0 | Rejected; error 5023 |
| edgekeys repair | exit 0 | exit 0 | Rejected; error 5023 |

The fixture restores the copied relation before freeing its allocation. Its
existing same-scope invalid-class, mutation and alias-lifetime assertions remain.
Results and input/executable hashes are recorded in
`build/wow-dialog-candidates-20261202/edge-alias-check/verified-results.json`.

The isolated edgekeys repair retains four exact relation addresses in each
cached row and rereads them before any reuse. A mismatch invokes the existing
full traversal, including target-generation validation. It adds 16 bytes per
cached row, one four-word key query per stored or attempted cached row, and
24 bytes of diagnostic counters. Time and space remain O(N); this is a
correctness repair, not a measured performance improvement. All 13 original
fixtures and their original assertions pass after rebuilding their native,
callback and reclamation fault-injection variants against the repaired worker.
No original failure injection was removed.

Previous speedup measurements remain measurements of those binaries; they do
not authorize integration of the defective cache. Real-guest timings and
complete-control drawing of edgekeys are still unmeasured. The scopegraph and
scopeall experiments likewise need this repair before acceptance. Main product
sources have not been changed or committed by this investigation.

### Corrected candidates: keyscopeall, scopeview and rowview

This follow-up supersedes the preceding statement that repaired real-guest
timings are unmeasured; repaired complete-control visible timings remain
unmeasured. Inputs and runtime copies remain isolated under
`build/wow-dialog-candidates-20261202`. Main product sources are unchanged by
this work. The question is whether exact relationship validation can retain
the earlier reductions without reintroducing duplicate whole-graph work.

Keyscopeall combines the raw-address repair with outer-scope scratch ownership
and reuse of all-owned-root traversal structure. Every view remains freshly
validated, and the original owned-root predicate is retained. At 150 unrelated
windows, the ABBA comparison against edgekeys reduces observation-period graph
walks from 1,353.5 to 923.5, but increases separately read key words from
378,078 to 1,021,506. CPU medians of 3,156 and 3,148.5 ms do not establish a
meaningful gain. Receipt: `keyscopeall/comparison.json` under the research root.

Scopeview returns a view and its four raw relation addresses from one WND
snapshot, preserving the original view ABI and exact-target regression.
It stores keys alongside the existing 512 traversal slots, adding 8,192 bytes
to that allocation. At 150 unrelated windows, an ABBA comparison against
keyscopeall gives visibility 875 to 820.5 ms, close 289 to 281.5 ms, and
observation CPU 2,969 to 2,789 ms. Opening standalone key-word reads fall from
294,372 to zero. Receipt: `scopeview/comparison.json`.

A 600-window boundary test first stopped with observer exit 93 because the
research harness capped population at 300; no guest comparison ran in that
attempt. The isolated observer limit was raised to 600, and both variants
used the same rebuilt observer. Four subsequent runs all completed and
removed their 600 owned windows. They exposed collision fallback reads in
the 512-slot direct-mapped scratch. Receipt: `scopeview/comparison600.json`.

Rowview captures each traversal observation by stable result-row index and
transfers the array to checked storage after successful atomic publication.
It removes the save-stage per-row pin/read/release loop. An optional scratch
allocation failure disables this reuse, while normal traversal/publication
continues; untransferred scratch is freed on exit. That cleanup was reviewed
in source, not covered by a new allocation-failure injection test. The original
13 fixtures, their original markers and the same fake-address fixture pass.
The negative fixture rejects the fake edge with error 5023. Scopeview and
keyscopeall also passed those checks; fault-injection wrappers were preserved.

| Private SOL, 600 unrelated windows | Scopeview median | Rowview median |
| --- | ---: | ---: |
| Window visibility ms | 1,765.5 | 1,703.5 |
| Close recovery ms | 680 | 578 |
| Observation CPU ms | 6,695.5 | 5,757.5 |
| Opening save-stage rereads | 97,750 | 0 |
| Opening save-stage pin/release pairs | 168,506 | 0 |
| Closing save-stage rereads | 39,580 | 0 |
| Closing save-stage pin/release pairs | 68,260 | 0 |
| Opening fresh validation rows | 86,108 | 86,108 |

These are two samples per variant in ABBA order, recorded in
`rowview/comparison600.json`. Time and space remain O(N). Rowview's array
grows geometrically from 16 rows and can retain spare capacity; relative to
the previous exactly sized retained array, this increases storage by the
unused capacity times the checked-row size. Growth can add reallocations
and amortized O(N) copying. No additional generation pins are retained.
The unchanged validation-row count demonstrates the remaining desktop-scale
cost rather than establishing architectural independence.

Eight further ABBA runs compared rowview with fairbase for the two WINMINE
dialogs at 150 unrelated windows. Fairbase includes the same PolyPatBlt and
dialog-frame correctness repairs. All runs completed their dialog and parent
recovery checks and removed all owned windows. The historical probe log's
generic SOL label is not the application selector: Custom used command 524,
Best Scores used 528, and RESEARCH_CASE selected WINMINE and the corresponding
dialog title. Receipt: `rowview/mine150-comparison.json`.

| Case | Baseline visible / close ms | Rowview visible / close ms | Baseline / rowview observation CPU ms |
| --- | ---: | ---: | ---: |
| Custom | 687.5 / 375 | 406 / 219 | 2,305 / 1,367 |
| Best Scores | 468.5 / 422 | 281.5 / 242 | 2,094 / 1,164 |

These medians are approximately 1.7x improvements in visibility/recovery,
not the requested 2x complete-control result. CPU includes the fixed observation
interval. Private screen captures cannot establish complete-control drawing.
The visible preflight still reports session 3, input-desktop error 5; no
corrected visible-series run is claimed. Absent baseline instrumentation is
not treated as zero operations. Candidate opening fresh-validation counts are
11,102/11,273 for Custom and 8,176/7,851 for Best Scores, with zero save rereads.

The hashed dependency audit, `rowview/dependency-audit.json`, records why an
unchecked dirty-page skip is insufficient. Observations depend on source WND,
target handle/backing, shared CLS/name, host metadata and mapping/allocation
identity; publication additionally synchronizes host WND/WW destination state.
Host context-help assignments in refresh/commit occur outside guest RAM.
Changes to target handles or shared class names must invalidate their referring
observations even if the source WND page stays clean. Follow-up remains a
complete change/dependency mechanism attached to existing owners, together
with visible acceptance; no incremental bypass has yet been implemented.

### Address-translation dependency counterexample

The next dependency check uses the existing CCPU window-borrow fixture and
the corrected rowview/scopeview-worker objects. It allocates scratch before
the observation baseline, copies the source window page, changes only the
scratch copy's extended style, and redirects the source PTE to that copy.
It reloads the same CR3 value, reads the observation, then restores the PTE
in a finally block before freeing scratch. The exact same pinned window
backing is used throughout.

Repeated successful runs report
`RESEARCH_PTE_REMAP same_cr3=1 source_bytes_unchanged=1 observed_changed=1`.
The original source physical page is compared byte-for-byte; its bytes remain
unchanged while the observed extended style changes. Restoration returns the
original value. The fake-edge rejection and existing window-borrow lifecycle
markers also pass. Sources, executables and logs are retained under
`build/wow-dialog-candidates-20261202/pte-remap-check`.

This demonstrates that checking CR3 identity, native mapping calls and source
data-page dirtiness is insufficient. A future witness must cover the relevant
page-directory/page-table dependencies or conservatively re-resolve addresses.
It does not justify changing CPU translation behavior or ignoring malformed
copied fields. No validation was skipped and no performance gain is claimed.

A separate attempted stale-TLB counterexample is retained under
`tlb-flush-check`. Its extra assertion failed: the read before the explicit
flush already observed the new mapping (`old_before_flush=0`). It therefore
does not prove a deferred translation change caused solely by the later flush.
The original external translation routine can use an existing TLB entry, but
its miss path does not populate that entry; host-side observation alone is
not evidence that the proposed stale entry exists. This failed experimental
assumption is not classified as a product regression. The successful PTE
counterexample remains valid independently of that hypothesis.

### Host metadata coverage: unchanged bytes can still be a dirty page

The metawatch diagnostic adds an 8-byte counter at the existing module/help
refresh, four-field metadata commit, and new-record snapshot sites. It changes
no cache decision. New-record snapshots count even if later rolled back, so
the counter is neither a distinct-window count nor a production revision.
Four private runs recorded opening events of 44/44 for SOL, 34 for Custom and
42 for Best Scores; observation and closing event counts were zero in all
four. Receipts, timings and hashes are in
`build/wow-dialog-candidates-20261202/metawatch/results.json`. No queries were
removed and no speedup is claimed. Extra work per metadata update is constant.

The independent `metadata-check` fixture changes the native context-help ID,
refreshes the existing record and compares the full source WND page. The
page remains byte-identical while the observation's help ID changes and the
diagnostic counter advances. The value is restored in a finally block; the
existing window-borrow and fake-edge negative checks pass.

That result does **not** prove a write-watch coverage gap. Byte equality and
absence of writes are different facts. The actual refresh calls
page_domain_window_fields and stores the module field even when those values
remain equal. A second fixture, `metadata-watch-check`, maps the same test
WND's physical page to an owned MEM_WRITE_WATCH allocation, resets tracking,
then performs the help-ID update through that unchanged refresh path. It
reports `result=0 dirty_pages=1 bytes_equal=1`. Mapping and help ID are restored
before the temporary allocation is released. This is a real OS write-watch
observation, not a predicted dirty flag.

Consequently, the earlier requirement for host-metadata coverage must not be
read as proof that a separate metadata revision mechanism is necessary.
Mandatory paired guest-page writes can supply the witness for this tested
path. A separate `metadata-bulk-check` fixture then performs the help-ID
update through wow_user_window_project_graph instead of the single-window
refresh. It also passes with `result=0 dirty_pages=1 bytes_equal=1` and an
updated host observation. Both existing update paths therefore have this
focused write-through evidence. Complete field, initialization and rollback
coverage has not been established by these help-ID tests. Initial records,
host destination WND/WW synchronization, mapping and allocation identity still
have their own obligations. No incremental validation bypass is admitted by
these results.

### Corrected rowview: complete visible-control comparison

A later read-only preflight returned `input-desktop=1 error=0`, superseding
the access-denied limitation above. The existing observer requests only
DESKTOP_READOBJECTS. The isolated rowview and correctness-matched fairbase
packages then completed twelve visible ABBA runs: baseline/candidate/candidate/
baseline for each of SOL Options, Custom and Best Scores. No additional
population windows were created; ambient ordinary-desktop population was not
fixed. The benchmark process and all twelve case processes completed with
exit 0. All six package manifests within each variant are identical.

Every row below was visually reviewed at both the first complete frame and
the preceding incomplete frame. Complete means required control bodies,
labels and values are present; later focus/activation decoration is not
classified as a new control. All Custom values were 16/30/99, with the tall
OK button's text and border present. Both variants include the same original
PolyPatBlt and dialog-frame correctness repairs; guest binaries are unchanged.

| Case | Variant / order | First complete ms | Previous incomplete ms |
| --- | --- | ---: | ---: |
| SOL | fairbase / 1 | 3,484 | 3,390 |
| SOL | rowview / 2 | 2,016 | 1,969 |
| SOL | rowview / 3 | 2,094 | 2,032 |
| SOL | fairbase / 4 | 4,750 | 4,625 |
| Custom | fairbase / 1 | 2,203 | 2,141 |
| Custom | rowview / 2 | 844 | 781 |
| Custom | rowview / 3 | 782 | 719 |
| Custom | fairbase / 4 | 2,046 | 1,953 |
| Best Scores | fairbase / 1 | 1,375 | 1,312 |
| Best Scores | rowview / 2 | 687 | 594 |
| Best Scores | rowview / 3 | 625 | 563 |
| Best Scores | fairbase / 4 | 1,562 | 1,500 |

| Case | Visibility baseline / candidate ms | Complete controls baseline / candidate ms | Close baseline / candidate ms |
| --- | ---: | ---: | ---: |
| SOL | 2,257.5 / 1,320.5 | 4,117 / 2,055 | 1,000 / 476.5 |
| Custom | 1,320 / 539.5 | 2,124.5 / 813 | 687.5 / 265 |
| Best Scores | 945 / 437.5 | 1,468.5 / 656 | 656 / 336 |

Complete-control median ratios are 2.003x, 2.613x and 2.239x. They do not
establish a universal minimum: SOL's bracket from the adjacent sampled frames
crosses 2x (approximately 1.95x–2.06x), and ambient runtime variation remains.
Its first baseline was 3.484 s and last baseline 4.750 s. Best Scores closing
improves 1.95x rather than 2x. There are only two samples per variant/case;
the sampling bracket is not a statistical confidence interval.

SOL baseline run 4 has unrelated input-overlay pixels after its already
complete frame; its raw last-change time of 10,406 ms is not completion.
Candidate SOL run 2 also has later focus/default-button changes through
7,000 ms; required control bodies/text were complete at 2,016 ms. Keeping these
annotations avoids falsely inflating improvement from ordinary screen capture.

The authoritative reviewed receipt is
`build/wow-dialog-candidates-20261202/row-visible-reviewed-results.json`, with
per-frame hashes and notes in `row-visible-review.json`. Raw unreviewed
last-pixel metrics remain in `row-visible-paired-results.json` for audit only.
The exact images, counters, process identity and package manifests remain
under the twelve `*-rowvisible0-*` case directories.

This round changes no candidate code and removes no additional operations.
Opening fresh-validation rows are 51,025/45,125 for SOL, 23,106/22,980 for
Custom and 16,556/16,511 for Best Scores; save-stage rereads remain zero.
Baseline lacks these counters, so its absent values are not treated as zero.
The earlier 600-window paired results quantify the removed rereads and pin
pairs. Fresh validation/publication still cost O(N), retained storage O(N),
and full traversal's bounded indexes retain possible quadratic fallback when
their capacity is exceeded. No desktop-size independence has been proved.
The first complete-control evidence for the corrected candidate is now
available, but the larger architectural goal remains open.

### Corrected rowview desktop-population scaling

The corrected rowview candidate was measured six times on a private desktop,
in added-window order 0/150/300/300/150/0. All six cases passed modal open,
close and parent recovery, removed their owned population, and used identical
runtime manifests. The receipt is
`build/wow-dialog-candidates-20261202/row-scaling-verified-results.json`;
`finalize-row-scaling.py` checks exits, population cleanup, package identities
and phase counters, and records probe hashes. This replaces reliance on the
older sourcepin scaling experiment for the current candidate.

| Added windows | Open detection median ms | Close median ms | CPU observation median ms | Opening fresh-validation rows | Opening traversal snapshot rows |
| --- | --- | --- | --- | --- | --- |
| 0 | 594 | 148.5 | 1836 | 3540.5 | 7365.5 |
| 150 | 859.5 | 258 | 2906.5 | 24390 | 48520.5 |
| 300 | 1133 | 406.5 | 3930 | 44986.5 | 88531 |

Opening validation attempts remain exactly 140 in all three medians, with
137 successful reuses. Graph walks slightly decrease (292.5/285.5/283), while
local capture rows remain near 6000 (5988.5/6120/5926.5). Nevertheless, fresh
validation grows by 41446 rows and captured traversal snapshots by 81165.5
rows between 0 and 300 unrelated windows. Closing fresh validation similarly
grows from 1231 to 13273 rows with the same 41 validation attempts. Save-stage
fresh rereads remain zero in every phase of every run.

This is direct evidence that the remaining cost comes from the size of each
graph operation, rather than more dialog controls or more validation attempts.
The current `research_checked_try` still loops over all cached rows, then
publishes the complete graph after a successful comparison. The experiment
does not establish that every individual native query scales identically.

No candidate code changed this round: additional operations removed = 0.
Repeated fresh validation and publication remain O(N), storage O(N), with N
including unrelated desktop rows. Full graph construction retains the bounded
index's possible quadratic overflow fallback. Memory was not profiled here;
no absolute allocation reduction is claimed. Two samples per size and reversed
order provide repeated evidence, not tail-latency guarantees. CPU includes the
fixed observation interval. Private-desktop pixels do not establish complete
control drawing times; the reviewed visible series above remains that evidence.

The subsequent user-requested visible preflight retry again returned
input-desktop=0/error=5 both normally and with the runtime test permissions;
the new private series required only private-desktop access and passed that
preflight. Earlier successful visible results remain valid historical evidence.

### Host destination mutation despite an unchanged source observation

Question: can a successful fresh-observation comparison omit publication
entirely? A new isolated window-borrow fixture warms the same-scope rowview
cache, saves the complete 4096-byte guest WND page and host rectangle, changes
only the retained host `rcWindow.left`, then requests the same window again.
It checks the guest page for byte equality and the successful-cache-reuse
counter for an actual hit. A finally block restores the original rectangle.
All original fixture assertions, including the malformed raw-edge test, remain.

The identical fixture object is linked to two executables: unchanged rowview,
and a deliberately invalid control that omits only the cache-hit call to
`wow_window_words_publish_client_graph`. Both were run twice with separate
logs. Build exits zero. Rowview exits zero twice, with source_equal=1,
cache_hit=1 and destination_restored=1. The no-publication control exits one
twice, with source_equal=1, cache_hit=1 and destination_restored=0. Both still
reject the malformed raw edge with error5023. Rowview retains the original
window-borrow and page-domain lifecycle success markers. This is one extended
fixture, not a rerun of the full thirteen-fixture suite.

`build/wow-dialog-candidates-20261202/host-publication-check/verified-results.json`
contains checked results, source/executable/fixture-object identities and log
hashes. `make-host-publication-check.py` records the exact experimental edit;
the rejected executable was never staged as the performance candidate.

The conclusion is limited but consequential: equal source observations alone
cannot justify omitting destination synchronization. This controlled host-field
mutation does not establish its frequency in real dialogs, nor does it prove
that every desktop row needs publication. Source freshness and destination
freshness need separate ownership and invalidation evidence. Source review also
shows that refresh copies host WND state/state2/FNID into WW and WW hMod16 into
WND; the rectangle experiment does not separately test those fields.

Accepted performance change this round: none. Additional queries or writes
removed from the selected candidate: zero. Time/space bounds remain as above;
no timing gain is claimed for an executable that failed correctness. A valid
successor must restrict synchronization to affected destinations while retaining
this negative gate, rather than treating an unchanged guest graph as permission
to skip all publication.

### Preliminary dirtyview candidate: valid smoke, no observed work reduction

An isolated `dirtyview` candidate now implements guarded observation replay.
It retains full host publication and all graph comparison/identity checks.
A completed checked-graph transaction records each row's canonical read spans,
including linear addresses and actual host pointers. At the next transaction,
write-watch supplies changed physical pages; mapping/allocation counter changes
invalidate reuse, current address translations must match, and the current
borrow's process/thread/module/help fields must equal the recorded observation.
Unknown or noncanonical spans use the original full read. The cache currently
belongs to the checked transaction and is invalidated by checked-graph clear.

Worker, WOW32 and expanded window-borrow fixture builds exit zero. The extended
fixture executes 11 actual observation replays and passes its original lifecycle
markers, malformed raw-edge rejection and the host-destination restoration gate.
This is preliminary evidence only: the thirteen-fixture suite and the explicit
PTE-remap/decommit counterexamples have not yet been rerun against dirtyview.

One private SOL run with 150 added windows passes open/modal/close/recovery and
removes all 150 owned windows. Visibility is 922ms, close297ms, CPU observation
2828ms. It performs **zero observation replays**: opening24394 full reads,
observation85461, closing7273. Additional translation checks are1227/64236/1696;
opening has18 mapping/allocation invalidations. There are no watch errors or
unknown spans in the application run. Diagnostic scratch at visibility is
152644 bytes. Therefore this experiment has not reduced real application work,
and no speedup is claimed from the unpaired timing.

The receipt `build/wow-dialog-candidates-20261202/dirtyview/preliminary-results.json`
records hashes and phase counts. Its summarizer explicitly maps the reused
observer's historical WATCH_PROBE labels by position: `clean` means replayed
observations, `dirty` means full reads, `ticks` means translation checks, and
`clean_rows` means scratch bytes for this candidate only. Other variants retain
their original meanings.

The selected candidate remains rowview. Dirtyview is an unaccepted experiment.
Its repeated per-row guards and publication remain O(N), with O(N+P) scratch
for N rows and P monitored RAM pages, plus the native write-watch query cost.
The application workload's accepted query/read reduction is zero. Additional
reason counters are needed to distinguish checked-graph lifetime invalidation
from dirty-span rejection before changing cache ownership. A potential next
design attaches observation dependencies to existing window records and keeps
cumulative page-change epochs, avoiding a second window registry; it is not
implemented or proven by this smoke.

### Repeated causal test: unchanged menu publication dirties window observations

`dirtyreason` adds mutually exclusive replay-rejection counters without changing
the dirtyview decisions. Its SOL150 opening has24405 full reads:23325 because
the transaction cache is invalid and1080 because a dependency page is dirty.
The observation interval has30195 invalid-cache reads and55998 dirty-span
reads. There are no backing mismatches, metadata mismatches, changed address
translations or unknown-span rejections in this run. Dirty dependency0, the
source WND span, accounts for50796 of the55998 observation dirty rejections.

`dirtyquiet` then suppresses equal ordinary-RAM copies in the existing owned-word
publisher and routes native WND/class scalar field refreshes through that helper.
It preserves the original PG_W/CPL/VM translation before comparing bytes;
changed values and storage outside the watched RAM retain the write path.
Despite143981 equal copies skipped while opening, its observation interval still
has55998 dirty rejections and zero replays. Thus those write sites alone do not
explain the replay failure. The failed hypothesis and its run are retained.

Inspection identified the separate `mvdm_softpc_wow_page_domain_window_menu`
write, which also writes a zero menu pointer when it is already zero.
`dirtymenu` differs from dirtyquiet by exactly one source-line substitution:
that store uses the same owned-word helper. The WOW borrow-source bytes are
identical. The extended window-borrow fixture still passes raw-edge rejection,
host-destination restoration and the original lifecycle markers.

Four SOL150 private runs were completed in dirtyquiet/dirtymenu/dirtymenu/
dirtyquiet order, each with owned population cleanup and identical runtime
manifests within its variant. The two candidate runs have zero dirty-span
rejections in the observation interval, versus55998/56913 in the controls.
They replay55998/57279 observations, leaving30195/30744 full reads. This isolates
the menu write as the cause of this class of dirty-page rejection under the
tested workload; it is not a claim about all painting cost.

| Median metric | Dirtyquiet control | Dirtymenu candidate |
| --- | --- | --- |
| Open detection, ms | 1000.5 | 875 |
| Close recovery, ms | 265.5 | 297 |
| CPU observation, ms | 3133 | 2906 |
| Observation full reads | 86833.5 | 30469.5 |
| Observation address-translation checks | 65402 | 284121 |
| Observation same-value copies suppressed | 439.5 | 147974.5 |
| Scratch at visibility, bytes | 152644 | 152644 |

Full observation reads fall by56364 (about64.9%, or2.85x fewer), but address
translation checks rise by218719. The observation interval also adds147535
same-value comparisons/skipped copies. API dispatches, per-row checks and full
publication remain; this is not an overall2.85x speedup. Opening improves in
these medians, CPU changes only modestly, and closing is slower. Two samples per
variant and observed timing drift do not establish a production timing benefit.

Authoritative receipt:
`build/wow-dialog-candidates-20261202/dirtycausal-verified-results.json`.
It checks phase-count reconciliation, owned cleanup, package identities, the
one-line worker difference and equal WOW source, and records source/log hashes.
`dirty-reason-results.json` preserves the earlier diagnostic and failed write-site
hypothesis. Observer field names are historical; the summarizers interpret them
by position only for these experiments.

Neither candidate replaces rowview. Their time still includes O(N) guards and
publication, and their scratch remains O(N+P). No complete-control visual timing,
full thirteen-fixture acceptance, or new PTE/decommit acceptance is claimed.
The remaining cache-invalid reads and expensive per-dependency translation
checks must be addressed without dropping freshness or host-publication guards.

### Transaction-scoped address memo: fewer translations, no overall timing win

`dirtymemo` derives from dirtymenu and memoizes address resolution by linear
page only within a checked-graph transaction. Each new transaction changes the
epoch. Noncanonical reads disable the memo for the rest of that transaction;
allocation failure falls back to direct resolution. Successful PG_R translation
and aligned pointers inside the watched ordinary RAM are required before a page
is cached. Failed translations retain c_GetLinAdd's original fallback. Existing
physical aliases and page-slot mappings are page-aligned; no guest execution or
application callout occurs within this read-only validation loop. It does not
reuse address translations across transactions or omit host publication.

Worker/WOW/extended-fixture builds and the expanded window-borrow run pass.
A new fixture also routes the PTE-remap test through the actual replay API:
it first asserts an observation replay, then changes a PTE while preserving CR3
and the original source-page bytes. The next transaction observes the changed
value; the marker is `replayed=1`, followed by same_cr3=1,
source_bytes_unchanged=1 and observed_changed=1. Original lifecycle markers pass.
This specifically checks cross-transaction translation freshness, not arbitrary
mutation inside a transaction whose contract excludes such execution.

Four private SOL150 runs completed in candidate/control/control/candidate order.
Each variant has identical manifests across its two runs and all owned windows
are removed. Medians are:

| Metric | Dirtymenu control | Dirtymemo candidate |
| --- | --- | --- |
| Open detection, ms | 945 | 836 |
| Close recovery, ms | 281 | 289 |
| CPU observation, ms | 2890.5 | 3023.5 |
| Observation logical dependency checks | 279990 | 282285 |
| Observation guard address resolutions | 279990 | 108855 |
| Observation guard memo hits | 0 | 173430 |
| Observation full reads | 30103.5 | 30286.5 |
| Scratch at visibility, bytes | 152644 | 218180 |

The candidate itself avoids173430 guard resolutions, while the cross-variant
median difference is171135 (about61.1%). These counters exclude translations
inside full observation reads. Logical checks and full reads remain, and the
memo adds65536 bytes for the tested RAM size. Although opening is faster in
these samples, closing and CPU are worse. No overall speedup is established;
rowview remains the selected candidate.

The guard's actual translations become proportional to distinct cacheable pages
per transaction, while logical validation and full publication remain O(N).
Scratch remains O(N+P) with an additional O(P) array pair. The authoritative
receipt is `build/wow-dialog-candidates-20261202/dirtymemo/paired-results.json`.
`finalize-memo.py` checks exits, cleanup, manifests and the identity
guard_resolutions + memo_hits = logical_checks. The PTE fixture and logs are
under `dirtymemo-pte-check`; the ordinary expanded fixture is `dirtymemo-check`.
Full thirteen-fixture acceptance, decommit coverage and complete-control visible
timings are still outstanding for this exploratory candidate.

### Unified timeline protocol and current-source cost trial

Following the strategy correction, a separate `timeline-probe.exe` records
launch request, main-window discovery, WM_NULL responsiveness, dialog command,
dialog visibility, observation end, close command and parent recovery on the
same QPC clock. Process and GUI-thread CPU totals accompany each marker.
The existing dialog observer and runtime packages are unchanged. Six private
zero-added-window runs (fairbase and rowview for SOL, Custom and Scores) pass
their original open/modal/close/recovery checks. `finalize-timeline.py` checks
all eight ordered events, clock identity, process identity, CPU availability
and exits in `timeline-protocol-results.json`.

| Case/variant | Launch to responsive main ms | Command to visible dialog ms | Close recovery ms |
| --- | --- | --- | --- |
| SOL fairbase | 2046.1 | 862.4 | 229.1 |
| SOL rowview | 2266.7 | 687.6 | 185.0 |
| Custom fairbase | 2586.8 | 332.6 | 172.3 |
| Custom rowview | 2373.4 | 270.8 | 120.7 |
| Scores fairbase | 2288.8 | 328.9 | 182.5 |
| Scores rowview | 1984.0 | 195.4 | 154.0 |

These are single protocol-validation runs, not new repeated performance
acceptance. Responsiveness is not complete main-window rendering. Dialog
visibility is not complete-control rendering. The approximately15.2-second
post-visible interval is an observation interval, not a drawing duration.
Process CPU covers multiple threads and can exceed wall time; GUI-thread CPU
is recorded separately. The marker helper itself takes11.8–14.0ms in total per
run, excluding snapshot suspension and indirect effects. Instrumentation-on/off
controls remain required. Equal-duration main-window observation is also missing,
so modal-loop CPU cannot yet be compared to an equivalent main-loop interval.

A new `rowcost` profiling copy selects sources from rowview's actual link input
paths and preserves that link's other objects and scopeview worker. It measures
the existing nested functions with completed-span inclusive/exclusive counters;
both keyed and ordinary window-observation APIs are covered. The earlier profile
generator's obsolete four-argument relation wrapper initially failed compilation;
the current fifth retained-source argument was preserved, the failed log retained,
and the corrected build passed. No product behavior change was intended.

One private SOL zero-added-window smoke passes. Thread/caller overflow counters
are zero. `rowcost/phase-summary.json` records these provisional exclusive times:

| Function | Main-responsive completed totals ms | Opening ms | Post-visible observation ms | Closing ms |
| --- | --- | --- | --- | --- |
| Retired-window collection | 25.0 | 87.9 | See receipt | 30.5 |
| Observed-window projection | 5.4 | 64.3 | 248.5 | 38.8 |
| Native window capture | See receipt | 36.2 | 187.8 | 29.8 |
| Menu-tree publication | 29.0 | 32.4 | 259.5 | 21.2 |
| Window-observation read APIs | 0.05 | 5.21 | 28.40 | 2.72 |
| Host client-graph publication | 0.01 | 0.84 | 4.34 | 0.61 |

Opening includes705 retired-collection calls,304 observation-projection calls
processing7612 rows, and8502 native window captures. At main responsiveness,
projection has75 calls processing424 rows. These counts motivate tracing
control-creation and callback amplification; they do not by themselves prove
which message or graph edge caused it or why all those rows were needed.

The trial changes the investigation priority: measure synchronization and
collection frequency, root expansion and required consumer read sets before
further optimizing low-cost per-row reads/publication in this environment.
Do not generalize this zero-added-window profile to a populated visible desktop.
Only the selected GUI thread is aggregated. Spans are charged when completed,
so boundary-straddling calls are not apportioned. Uninstrumented time remains,
and inclusive nested counters cannot be summed. There is still no complete
message/reentry/root-provenance trace, accepted tracing-overhead bound, or justified
end-to-end speedup ceiling. This round changes no optimization candidate and
claims no time/space complexity or accepted query-count reduction.


## Matched main-window and dialog observation (architecture attribution)

The separate matched observer adds a main-window observation before opening
any dialog. Six runs use identical instrumented rowcost package manifests,
zero added private-desktop windows and no capture: two runs each for SOL,
Custom and Best Scores. Both observation periods use the same15-second
500ms sampling loop and150ms tail. All six ordinary modal, close and recovery
checks pass. This is measurement instrumentation, not a new optimization.
The initial sandbox attempt failed at physical package staging before launching
the guest; the authorized elevated retry completed all six cases.

Receipts: `build/wow-dialog-candidates-20261202/matched-phase-results.json`
and `matched-late-results.json`; observer and raw probe hashes are recorded.
Package equality, profile overflow counters and terminal exit codes are checked.

The final approximately5.2 seconds of each observation still contain repeated
work. Counts below are executions, not unique windows or paint calls.

| Case/run | Main captures | Dialog captures | Main projections | Dialog projections | Rows per dialog projection |
| --- | ---: | ---: | ---: | ---: | ---: |
| custom / 3 | 210 | 1725 | 35 | 75 | 23 |
| custom / 4 | 210 | 1725 | 36 | 75 | 23 |
| scores / 5 | 252 | 2025 | 42 | 75 | 27 |
| scores / 6 | 210 | 2430 | 35 | 90 | 27 |
| sol / 1 | 882 | 8120 | 126 | 280 | 29 |
| sol / 2 | 840 | 8526 | 120 | 294 | 29 |

For SOL, the repeated projection batch grows from7 rows to29 while the
projection frequency also grows from120–126 to280–294 in the late interval.
Custom grows from6 to23 rows and Scores from6 to27. This establishes two
measured amplification factors in this workload: synchronization frequency
and records processed per synchronization. It does not yet identify the exact
message, reentry edge or consumer requiring those records. The late interval
shows persistence beyond the initial opening burst; without visible frames it
must not be called proof that rendering had completed.

The cost model to investigate is B times per-boundary work, where B is the
number of synchronization boundaries. Existing all-row validation remains
O(N), collection scans O(H) slots per call, and retained graph space remains
O(N). This round removes no queries/computation and changes no product space
bound; it supplies a causal-design input, not a speedup claim. The population
matrix already shows unrelated desktop dependence; these zero-added-window
runs isolate a second factor that population alone does not explain.

QPC exclusive spans include preemption and are not CPU times. Completed-span
charging can cross snapshot boundaries. In Scores run6 the GUI CPU counter
stays unchanged during the main observation despite recorded work; retain the
raw anomaly and do not use that CPU delta for cost percentages or bounds.
Other worker threads, tracing overhead, startup remainder and periodic snapshot
perturbation are not yet reconciled. The current run order is grouped repeats,
not a randomized comparison. Main complete-paint and dialog complete-controls
acceptance still require the separately defined visible-frame protocol.

Next causal instrumentation must associate boundary frequency with the native
operation/message and reentry parent, then distinguish implicit desktop roots,
owned roots and explicit external operands. Fix ranking must use attributable
removable cost and required freshness, rather than assume all observed work can
be skipped. No dirtyowned experiment or new local-cache optimization was run.


## Current native-return caller attribution and timer observation

The six matched rowcost runs were decoded against their own WOW32 map, not the
older deep-profile map. `matched-caller-results.json` retains caller RVA,
nearest symbol, exact offset, calls and inclusive elapsed time. The two leading
observation callers were additionally checked in the actual DLL disassembly:
`native_peek+197` returns at0x10070c35 from a call to0x10077a80;
`peek_message_published+230` returns at0x10072246 from the same target,
which the link map identifies as `wow_user_native_call_end`.
The two disassembly receipts are below the isolated rowcost directory.

In the two SOL dialog observations, the lifecycle peek publishes301/306 times
and bridge native peek240/244 times. In Custom they publish86/86 and70/70;
in Scores86/87 and70/70. Opening instead has many DefWindowProc, SendMessage,
previous-procedure and create_bound completions. These are immediate caller
attributions, not a recovered full stack or proof of nesting. Inclusive times
cannot be added as independent costs or used as removable CPU fractions.

A separate rowtrace diagnostic adds a bounded message-ID histogram at the
DispatchMessageA/W entry while preserving the selected rowview source/link
inputs and scopeview worker. It records16-bit message IDs, increments overflow
or out-of-range diagnostics, and deliberately does not record wParam (the old
observer field is printed as zero placeholder). It does not intercept or omit
any original message. All overflow diagnostics are zero in two SOL trials;
identical package manifests and successful ordinary modal/recovery outcomes
are checked. Both use the matched no-capture main/dialog protocol.

| Trial | Main WM_TIMER | Dialog WM_TIMER | Main WM_PAINT | Dialog WM_PAINT |
| --- | ---: | ---: | ---: | ---: |
| First | 62 | 61 | 1 | 0 |
| Repeat | 61 | 61 | 1 | 0 |

These counts cover DispatchMessage entry only. Sent callbacks and internal
native dispatch are not enumerated. The result makes timer/message-loop return
publication a concrete causal-trace target; it does not prove every repeated
projection was caused by that timer or that there was no drawing elsewhere.
The original bridge intentionally admits synchronous sends during PeekMessage,
including a FALSE result. Therefore an empty queue is not permission to skip
freshness or lifecycle reconciliation, and no such optimization is introduced.

The rowtrace-smoke trial measured command-to-visible 448.6ms and close-to-parent recovery 173.8ms.
The rowtrace-repeat trial measured command-to-visible 552.5ms and close-to-parent recovery 177.8ms.

These are diagnostic timings, not an optimization comparison; message tracing
overhead remains uncalibrated. Current graph work remains O(N) per repeated
validation and retirement O(H) per scan, with O(N) graph storage. Added histogram
storage is bounded by the existing32-thread/128-slot caller array; no query or
computation reduction is claimed. The next required evidence is parent spans
connecting queue/dispatch/callback boundaries to projection roots and per-span
work, with enabled/disabled overhead controls. No product integration occurred.


## Bounded parent-span tracing and recording controls

The isolated rowcausal diagnostic retains current rowcost source behavior and
adds parent IDs, nesting depth, exact dispatch message/window context, selected
root operands and completed-span item counts. Dispatch wrappers remain around
the original native-call wrapper; queue peeking records availability without
changing messages. Leaf field reads retain aggregate profiling and are omitted
from the event stream. Selected parent links skip omitted leaf frames. The
observer reads the selected GUI thread's buffer only after parent recovery;
there is no per-event file I/O in the runtime.

Two enabled SOL runs produce26,952 and27,119 records, with zero dropped events.
The analyzer validates unique IDs and parent time/depth containment. The first
final dump contains two completed children of one still-active parent, all
strictly after the final recovery timestamp; those tail records are excluded
from measured-phase attribution. The repeat has no missing parents. There is
no relaxation for missing parents within a measured chain. All four runs in
the on/off/off/on recording series pass ordinary modal and recovery checks,
and their package manifests are identical.

The repeated parent-linked observation results are:

| Projection context | First calls / rows | Repeat calls / rows |
| --- | ---: | ---: |
| Lifecycle queue peek return | 308 / 8932 | 310 / 8990 |
| Bridge native peek return inside modal command | 246 / 7134 | 248 / 7192 |
| Direct WM_TIMER dispatch return | 62 / 1798 | 62 / 1798 |
| Modal command without recorded ordinary native-end span | 195 / 5655 | 191 / 5539 |

Thus a timer-count correlation was insufficient: substantial repeated projection
belongs to message-polling and modal-loop return boundaries, not directly to a
timer dispatch's return. The outer WM_COMMAND remains on the stack throughout
the modal dialog. It describes execution ancestry, not proof the command itself
mutated all objects. Unclassified native-wait/scheduler-return and callback
boundaries remain explicit gaps; there are no callback-enter/leave span records
yet. The61 first-run projection chains16>0>1>5 differ from134 chains16>1>5,
so these categories must not be silently merged into ordinary native returns.

The local observation-projection rows and desktop-root relation borrowing are
separate stages. In the first observation there are1413 graph-borrow spans,
while projection batches repeatedly contain29 local observations. Correction:
the recorded desktop argument is used for resource preparation, not as the
traversal seed. Seeds are the explicit binding or owned roots from active borrow
scopes; the prior desktop-root wording was not supported by that field.
No general graph-construction attempt occurs inside that observation interval.
This is consistent with the local-check path plus separately required relation
borrowing; it must not be described as1413 complete native desktop captures.
Raw discovery-edge provenance and local/external relation counts remain missing.

Recording storage is fixed at32 thread slots times32768 events,56 bytes per
event plus8 bytes per slot:58,720,512 bytes of static diagnostic buffer, of
which about1.51MB is serialized for this GUI thread. This is diagnostic storage,
not an acceptable proposed product cache. Work is O(1) per recorded event plus
a scan over currently nested frames to find a selected parent; serialization
is O(record count). Recording-off retains the same reserved buffer, context
wrappers and existing profile, so it controls event writes, not all tracing
instrumentation. Product graph complexity/query counts are unchanged.

For off/on medians, command-to-visible is613.2/454.5ms and close recovery is
230.8/221.6ms. These noisy values do not demonstrate negative recording overhead
or any optimization. The two-sample control does not establish a usable overhead
bound, and no removable-time percentage is inferred from inclusive spans.
Only fully contained projection spans are assigned to phases. Full-control
pixel acceptance is not supplied by this private no-capture diagnostic.

Receipts are `rowcausal/causal-summary-rowcausal-smoke.json`,
`rowcausal/causal-summary-causal-on-repeat.json` and
`rowcausal/overhead-results.json` below the isolated experiment root. Next fill
the unclassified callback/wait boundaries and graph edge provenance, then rank
boundary changes by separately measured required and avoidable work. The selected
rowview optimization candidate is unchanged; no further cache was added.


## Source-boundary and relation-discovery attribution

Correction to prior interpretation: the second argument of
wow_user_borrow_client_graph is a desktop handle for resource preparation,
not the traversal seed. A non-null first argument seeds one binding; otherwise
the traversal seeds owned client-state bindings in active borrow scopes.
Prior kind3 records retain their raw desktop argument, but calling them
"desktop-root traversals" was incorrect. Actual topology expansion is measured
below. The earlier native project_graph_attempt profile is also distinct from
the compatibility borrow traversal: zero native acquisition attempts does not
mean zero compatibility traversals.

The isolated roworigins diagnostic adds source boundaries for scheduled return,
message refresh and wait completion, plus accepted graph-check and traversal
aggregates. The first run filled32768 slots and reported515 dropped events;
it is retained as a failed tracing-capacity trial and excluded from attribution.
Roworigins2 omits per-event menu publish/capture spans while retaining their
aggregate profile counters. It retains the same32768-slot capacity and observer
schema. Four SOL runs at0/150/150/0 added private-desktop windows have identical
package manifests, no dropped events, validated parent nesting, and normal
modal/close/recovery outcomes. All150 test windows are created and removed in
each populated run. No product behavior or optimization is changed.

Each completed compatibility traversal records its initial seed count, local
and foreign visited nodes, and nodes first discovered via next/parent/child/owner.
The relation order is verified against the worker window_relation_offsets ABI,
not inferred from a different native-capture array order. For every recorded
completed traversal, seeds plus newly discovered nodes equals local plus foreign
nodes. This is aggregate first-discovery provenance, not a complete edge list.

During dialog observation, two frequent traversal shapes repeat in both runs:

| Added windows | Seeds | Local / foreign nodes | First-discovery next / parent / child / owner |
| --- | ---: | ---: | ---: |
| 0 | 1 | 29 / 3 | 24 / 1 / 5 / 1 |
| 150 | 1 | 29 / 154 | 175 / 1 / 5 / 1 |
| 0 | 18 | 29 / 3 | 9 / 1 / 3 / 1 |
| 150 | 18 | 29 / 154 | 160 / 1 / 3 / 1 |

The added reachability burden enters predominantly through the next chain.
Foreign nodes grow by151 while the test creates150 windows; one additional
foreign object has not been individually identified. Do not silently label all
151 as test windows. Local nodes stay29. The same shapes repeat in reverse
order; this is not a claim that all possible desktops have identical topology.

Median measurements under this diagnostic protocol are:

| Measure | 0 added | 150 added |
| --- | ---: | ---: |
| Command-to-dialog-visible ms | 432.1 | 869.2 |
| Close-to-parent-recovery ms | 198.7 | 327.9 |
| Main observation graph-borrow calls | 385 | 390.5 |
| Main completed traversals / accepted checks | 0 / 0 | 0 / 0 |
| Dialog completed compatibility traversals | 918.5 | 918.5 |
| Dialog traversed node executions | 29392 | 168085.5 |
| Dialog accepted full checks | 476 | 464.5 |
| Dialog freshly checked row executions | 15232 | 85003.5 |

Thus unrelated-window growth increases per-operation graph work while the
median number of full traversals is unchanged. These row counts cover different
stages, not distinct objects or an additive elapsed-time partition. Fully
contained spans are counted independently, so boundary-straddling parents and
children can differ. No complete-pixel or accepted tracing-overhead claim is
made. The task's earlier visible acceptance remains a separate protocol.

At zero added windows the newly classified dialog projections include61 from
scheduled-return publication and61 from message-refresh WM_ENTERIDLE (0x0121),
as well as13 from message-refresh0x0135. These are actual source-boundary
ancestries; kind20 does not span the entire callback lifetime. Some projection
entries remain under only the outer modal dispatch, so attribution is still
incomplete. No empty-queue or timer-only skip has been implemented.

A stronger architectural lead is now the modal borrow lifetime. The main
observation invokes the graph-borrow entry but does no completed traversal or
successful cached validation; the dialog performs roughly1390 such calls with
actual graph work. Source permits an immediate success when there is neither
an active borrow scope nor an explicit root. Direct flags at this branch must
be recorded next to prove which condition explains the measured main/dialog
difference. It is not yet proven solely by zero downstream counts.

The priority is to separate alias/pin lifetime, relationship reachability and
field freshness. Keeping an original pointer alive across a modal call must
not automatically require repeated validation of every reachable unrelated
window. Structural representation may retain O(N) storage and an initial
traversal, while routine synchronization should process proven changed objects
and affected edges. Existing full fresh checking remains O(N), indexed traversal
has bounded-index overflow fallback, and retained graph space remains O(N).
This round reduces no product query/computation count and claims no optimization.

Receipts: `roworigins2/population-results.json` and four `origins-*.json`
summaries below the isolated root. Original overflow logs and binaries remain.
The next design must preserve raw-pointer readers, reentry, retired generations,
class/name identity, mapping changes and host destination coherence. Merely
shortening a per-row read or dropping next/parent links does not meet this goal.


## Direct scope gates, cache rejection causes and topology-sharing trial

Direct scope notes correct the preceding no-scope hypothesis. In the rowscope
trial, all382 main-observation graph entries have an active scope and no explicit
root. The rowgate diagnostic then records the actual empty-root branch: all396
main-observation entries return because the eligible owned client-state root
set is empty. An active scope is not itself proof of a non-empty window graph.
The dialog instead retains four nested leases spanning the whole observation,
with callers mapped to the thunk invoker, dispatch_bound and dialog-call scope.
The long leases preserve original aliases and must not simply be released early.

Rowroot adds entry flags to the existing checked-graph attempt: bit1 means rows
exist, bit2 means the same outer owner, and bit4 means identical requested root.
These are independent of graph-entry flags (bit1 explicit root, bit2 active
scope). In the SOL dialog observation there are859 failures with cache flags3,
471 successes with flags7 and54 attempts with no cache. Flags3 fail at the
original root-pointer-equality guard before row freshness is examined.

The same instrumented package also runs Custom and Best Scores. Main empty-root
returns are393/104/104 for SOL/Custom/Scores. Dialog root-mismatch failures are
859/271/244, with accepted checks471/159/134. All three normal modal/recovery
checks pass with zero buffer drops. Scope notes independently validate the active
stack at every graph-entry record. Custom has1876 child records whose parent
span has not been emitted in the completion-only stream; those ancestry gaps
are retained in its receipt, not presented as complete causal-stack proof.
The gate and scope-note matching does not depend on inventing those parents.

This supports a bounded topology candidate, rootshare. Within the same existing
outer owner, accept a requested root only if the already pinned graph contains
its exact binding. For all-root requests, retain the existing check that the
cached set covers all currently owned eligible roots. Build the existing16KiB
membership index for explicit-root graphs as well. All exact source/backing/raw
relation checks, class/name observations, host state identity and complete host
publication remain. No source-freshness bypass, edge truncation, extra lifetime
owner or registry is introduced. The isolated hypothesis, diff and input hashes
were recorded before building in `rootshare/hypothesis.json`.

The candidate builds and passes13 existing fixtures plus the fake raw-relation
address negative. This is not comprehensive cross-root acceptance. Four SOL
runs use150 added private-desktop windows, the same matched no-capture observer,
and candidate/baseline/baseline/candidate order. Per-variant manifests are identical;
only WOW32.DLL differs across variants. Every run creates/removes150 windows and
passes ordinary open/modal/close/recovery checks.

| Median metric | Rowview | Rootshare |
| --- | ---: | ---: |
| Command-to-visible ms | 761.1 | 702.1 |
| Close-to-parent recovery ms | 267.9 | 274.2 |
| Observation process CPU ms | 2039 | 1726.5 |
| Opening graph-walk attempts | 263.5 | 167 |
| Opening recorded traversal rows | 46977.5 | 29653 |
| Opening freshly checked cache rows | 24092 | 40707.5 |
| Observation graph-walk attempts | 933 | 56 |
| Observation recorded traversal rows | 170739 | 10248 |
| Observation freshly checked cache rows | 88206 | 251350.5 |
| Observation retained-source relation calls | 682956 | 40992 |

Observation traversal attempts fall by877 (94.0%) and retained-source relation
calls by641964 (94.0%), but the two recorded row-processing paths sum to258945
versus261598.5. This sum is a work-volume comparison, not every query in the
process and not an additive elapsed-time claim. Opening row totals change only
71069.5 to70360.5. Fresh checking is displaced rather than removed. Closing
regresses in this small series; there is no overall factor-of-two result.

Repeated full validation/publication remains O(N), with the same bounded-index
fallback behavior and O(N) retained space. An explicit-root cache now also has
a16KiB index; peak memory was not measured, so no aggregate memory improvement
is claimed. Rootshare is not selected as a performance fix and has not received
Custom/Scores candidate timing or complete-control pixel acceptance. Existing
rowview remains the selected correctness-matched candidate.

The architectural implication is to move freshness work toward actually changed
objects and their dependents, while keeping alias lifetime separate. Root-based
cache lookup was demonstrably redundant, but eliminating it alone leaves the
full row-validation floor intact. Further work should establish complete writer
and dependency coverage, including native destination state, before attempting
an incremental candidate. Do not continue treating topology cache-hit counts as
end-to-end success. Receipts: `rootshare/paired-results.json`, fixture results,
raw-edge result, and `rowroot/scope-*.json` under the isolated experiment root.
## Host synchronization contract audit after unified design correction

Question: can the successor reduce both topology reconstruction and fresh-row
validation without transferring work into destination tracking or retirement?
The reproducible `build/wow-dialog-candidates-20261202/audit-host-sync-contract.py`
records six current-source excerpts, line positions and file hashes in
`host-sync-contract.json`. This is a current source review, not proof that those
sources match every object in the frozen rowview runtime package. No candidate
runtime or timing test was performed in this audit.

The refresh provider has mixed authority: observed public fields update WND
and WW; host WND state/state2/fnid update WW; WW hMod16 updates WND. Optional
name publication has separate buffer ownership. Therefore unchanged guest
source bytes cannot by themselves suppress host synchronization. Existing
destination-mutation counterexample evidence remains applicable.

Three specific architectural hazards were found. First, WW and projected CLS
share their allocation with binding reference counts. Whole-allocation write
tracking would also record pin/release traffic; dirty notifications could again
degenerate into scanning all touched records. Second, resource-to-owned WND
promotion keeps the published destination address and its links while consuming
the temporary source. Tracking only creation buffers would miss the surviving
storage. Third, the publication API uses indices into the complete supplied
row array for relationship targets. A dirty-row subset cannot simply reuse
those indices. Incremental publication must resolve and retain unchanged targets
outside its affected-row set, validate before committing, and preserve nested
refresh's outer-scope pin transfer and callback-free publication.

The retirement collector explicitly loops from 1 through last_handle at scope
exit. Its source-level cost is O(H) in the handle-table high-water mark, which
must be distinguished from the retained/live record count N. No measured CPU
share or elapsed-time improvement is claimed for changing that collector.

Outcome: refine the unified proposal's allocation, publication and retirement
contracts before enabling incremental validation. Complete direct-writer/free
coverage, external native relationship notification, and notification overhead
remain unproven. This round changes no product or candidate implementation:
absolute queries/computations removed = 0, runtime/space improvement = not
measured. The metadata-noop diagnostic build exit was independently read as 0;
its runtime remains deferred and supplies no counterexample result.

## Consumer-first deletion experiment: generic return publication

Owner clarified that preserving old validation logic is not correctness.
The demand-return experiment removes exactly the unconditional
`wow_user_borrow_client_graph(NULL, GetDesktopWindow())` from the frozen
`publish_guest_return` implementation. It retains payload projection, menu
refresh, explicit window-state demand and original control-entry preparation.
`demand-return/candidate.diff` and `hypothesis.json` record the deletion and
the unresolved suspended-reader risk before testing. No dirty tracking or
new cache was added to compensate for the removed call.

The DLL build passed. The first fixture link failed because the window-procedure
fixture renames the real callback entry/leave symbols; its failure log is
retained as `demand-return-checks/initial-link-failure.txt`. Compiling the same
candidate with those existing fixture aliases resolved the harness issue.
All thirteen existing fixtures then passed, including original-modal and
nested/lifetime cases. This is not proof of every suspended original reader.

A separate packaging failure exposed a generator path bug: the candidate DLL
was correctly isolated, but its map output still named the rowview directory.
The candidate map was preserved and the rowview map restored from its retained
package after verifying identical executable .text sections. Full DLL hashes
were not equal, and no full-byte identity was asserted. The incident and
restoration are recorded in `demand-return/map-repair.json`; the generator now
replaces both path spellings. No main-worktree product code was involved.

The matched SOL experiment used 150 private-desktop windows, candidate / rowview /
rowview / candidate order, identical 15-second main/dialog observation protocol,
and no pixel capture. All runs opened and closed the dialog and recovered the
parent; all 150 test windows were removed. `demand-return/paired-results.json`
verifies identical per-variant manifests and only WOW32.DLL differing across
variants. Two samples per variant give these medians:

| Measurement | Rowview | Demand-return |
| --- | ---: | ---: |
| Open to visible, ms | 692.5833 | 641.93475 |
| Close to parent recovery, ms | 301.54885 | 256.52625 |
| Fixed dialog observation process CPU, ms | 2125.5 | 1734.5 |
| Observation graph walks | 943.5 | 210 |
| Observation traversal rows | 172660.5 | 38430 |
| Observation checked rows | 88480.5 | 58156.5 |
| Observation retained-source relation calls | 690642 | 153720 |
| Opening checked rows | 24092 | 25099.5 |
| Closing checked rows | 7273 | 9791 |

The observation traversal-plus-check row sum falls from 261141 to 96586.5,
unlike rootshare's shifted-work result. This sum is not a count of all process
queries and is not an additive elapsed-time model. Opening and closing checked
rows still increase while total work decreases; retain those contrary details.
Open/close improve only about 7.3%/14.9%, not the required multiple-fold result.
The removed call has zero host graph work, but remaining explicit calls still
have O(N) validation/traversal and O(N) retained storage; no memory measurement
or overall complexity improvement is claimed. The scope contains no Custom,
Best Scores or first-complete-control acceptance yet.

An intermediate commentary mistakenly identified a zero-count main-window
observation as the dialog interval; this was corrected as soon as phase markers
were read. Use the verified phase deltas above, not that early interpretation.

The next semantic audit targets actual consumers of the remaining explicit
graph preparation. Current control-client/precomp.h redirects ValidateHwnd to
the full graph path. Concrete editml.c examples read only WFWIN40COMPAT or a
scroll flag from the returned pointer, whereas ButtonWndProc passes its pointer
to a worker with broader requirements. These are distinct demand classes;
the flag-only examples do not establish that every ValidateHwnd call can omit
relations. Do not restore generic publication merely to satisfy the old rule,
or remove all demand preparation without identifying real consumers.

The earlier host-watch mechanism fixture is separate and is not part of this
candidate. Its two elevated runs passed with reference-only dirty pages=0,
direct WND dirty pages=1 and direct WW dirty pages=1. Each inspected allocation
had a 4096-byte committed region. It retains all validation and claims no
performance improvement. `host-watch-contract/verified-results.json` records
that ordinary-token attempts failed desktop initialization and their log names
were overwritten by retries; only their tool output survives. Expansion of
that mechanism is deferred pending the owner-directed semantic necessity audit.

## Identity predicates separated from graph demand

The consumer audit found four RevalidateHwnd uses in the captured dlgmgr.c:
after the application dialog callback, before modal waiting, after a loop
iteration, and before final result access. All consume a boolean identity
result. `make-demand-identity.py` factors the existing callback-first handle
resolution and generation retention into a shared helper with a prepare flag.
The new identity interface disables graph preparation; ordinary window-state
queries retain it. It preserves the no-rip LastError convention. Only the
captured dialog source redirects RevalidateHwnd; other ValidateHwnd consumers
are unchanged. No cache or dirty tracking replaces the omitted operation.

Both control and candidate rebuild the same captured current dlgmgr source
using frozen headers and the same helper objects. Both already include the
demand-return deletion. The control retains the original RevalidateHwnd macro;
the candidate redirects its four uses. This avoids attributing a source-baseline
change to the interface split. The first compile lacked an existing frozen
w32inc include path; its failure is retained in build-missing-include.txt.
After correcting the include path, both DLLs built and all thirteen candidate
fixtures passed.

`identity-contract/verified-results.json` verifies two additional independent
fixture processes. With an unrelated copied class-name pointer deliberately
invalid, the identity interface accepts the retained full, zero16 and signed16
handles, rejects a changed full-handle generation and null, and preserves
LastError. These five queries add zero graph walks and zero checked rows.
The ordinary data-demand query still rejects the invalid class name. Existing
destination-publication and lifecycle assertions continue to pass. These tests
do not prove every field read following every callback needs no refresh.

Four SOL150 runs in control/candidate/candidate/control order completed modal
open, close and parent recovery with all owned population windows removed.
The matched probe includes the same 15-second main and dialog observations,
without pixel capture. `demand-identity/paired-results.json` checks phase deltas,
per-variant package equality and only WOW32.DLL differing between variants.
Median results, two runs per variant:

| Measurement | Matched control | Identity split |
| --- | ---: | ---: |
| Open to visible, ms | 626.8777 | 675.42845 |
| Close to parent recovery, ms | 293.41075 | 255.6942 |
| Observation process CPU, ms | 1492 | 1819.5 |
| Observation GUI-thread CPU, ms | 1367 | 1734.5 |
| Observation graph walks | 211 | 211.5 |
| Observation traversal rows | 38684 | 38704.5 |
| Observation checked rows | 58102.5 | 9516 |
| Opening checked rows | 24970.5 | 22866 |
| Closing checked rows | 9882.5 | 5778 |

The removed checked rows did not migrate into a comparable increase in graph
traversal. Nevertheless open time and observation CPU worsened in this small
series, while closing improved. This is not an accepted performance repair.
Do not infer from lower counters that end-to-end speed improved, or infer from
the timing result that the old whole-graph identity check is semantically
required. Timing variability, unmeasured work and incidental publication effects
need attribution before another implementation change.

The isolated identity predicates perform no graph traversal or full-row checks,
but retained-scope search is not proven constant-time. Remaining explicit graph
operations still have O(N) validation and retained space O(N); bounded indexes
retain their existing overflow behavior. No memory-peak reduction was measured.
This series has no Custom/Best Scores or first-complete-control pixel acceptance.
The candidate remains unaccepted and the broader goal remains open.

## Same-binary attribution follow-up for identity separation

The preceding apparent observation-CPU regression was not accepted as a causal
explanation. `summarize-identity-intervals.py` separates the original four runs'
main and dialog intervals and their last eleven half-second samples. Before
the dialog command, GUI CPU deltas were already 375/485 ms in control versus
813/719 ms in candidate runs. One control's late main interval reported zero
GUI CPU increase despite 847 local captures. These are observed measurement
limitations, not proof of a particular timer-accounting defect. Main CPU is
not subtracted from dialog CPU because the workloads are different.

`identity-switch` uses one exact DLL for both modes. On the first identity call
it reads RESEARCH_IDENTITY_ONLY once; mode 0 invokes the same shared helper with
graph preparation and mode 1 omits preparation. Both retain the new no-rip
wrapper, identical code layout and dependencies. No other optimization was
added. Build exit was zero. Four SOL150 runs in 0/1/1/0 order completed normal
modal close/recovery and population cleanup, with identical package manifests.
`identity-switch/switch-verified-results.json` records these medians:

| Metric | Mode 0 | Mode 1 |
| --- | ---: | ---: |
| Open to visible, ms | 705.0281 | 749.56875 |
| Close to recovery, ms | 259.95815 | 267.1074 |
| Observation process CPU, ms | 2226.5 | 1914 |
| Observation checked rows | 58377 | 9516 |
| Observation graph walks | 212.5 | 210 |

The observation CPU direction reversed relative to the earlier two-DLL series,
while opening still did not improve. Neither result establishes the precise
cause of the original discrepancy.

An independent copy of the observer adds QueryThreadCycleTime at existing
timeline boundaries and half-second observation samples. The original observer
and candidate images remain unchanged. Cycles are reported as cycles, never
converted to milliseconds; the API includes user and kernel cycles and its
clock behavior is CPU-dependent, as documented by
[Microsoft](https://learn.microsoft.com/en-us/windows/win32/api/realtimeapiset/nf-realtimeapiset-querythreadcycletime).
Build completed before the next timed series. A second same-DLL 0/1/1/0
SOL150 series passed; `identity-switch/cycles-verified-results.json` validates
all cycle-read success flags, nonnegative deltas and identical package inputs.

| Metric | Mode 0 | Mode 1 |
| --- | ---: | ---: |
| Open to visible, ms | 650.9013 | 706.4904 |
| Opening thread cycles | 1199651204 | 1312900839 |
| Close to recovery, ms | 251.2782 | 248.1462 |
| Observation process CPU, ms | 1781.5 | 2117 |
| Observation thread cycles | 3375806297 | 3289024641.5 |
| Observation checked rows | 58834.5 | 9424.5 |
| Observation traversal rows | 39070.5 | 38155.5 |
| Observation local native captures | 30348.5 | 29967.5 |

Thus approximately 84% fewer checked rows corresponds to only approximately
2.6% fewer observation cycles in this series. CPU-time direction is unstable
across series, and opening remains worse. Do not call the interface split an
end-to-end speedup or attribute the difference solely to code layout, frequency,
cache effects, scheduler noise or incidental publication without further proof.
The bulk of removed checks lies after first visibility; it is not a measurement
of work removed before every control has drawn. Preserve the distinction
between opening, first-complete-control rendering and steady observation.

Source review identifies a separate remaining obligation in the selected
localcheck object: refresh_graph always adds the desktop and every registered
process window to its root array; research_local_unchanged then recaptures every
process observation before comparing. A narrow payload does not restrict that
scope. This native-to-guest projection is distinct from host borrow-client-graph
validation. The approximately 30000 local native captures remain after identity
checks are removed. Their exact time share is not established by the counts.
The next semantic audit must justify the all-process acquisition against actual
consumers, with priority on opening and complete painting, before another patch.

Read-only visible-desktop preflight after the series still reports session 3,
input-desktop error 5, required capability 2 environment-blocked. Receipt:
`visible-environment-after-identity.txt`. No new visible/full-control acceptance
was run. All eight same-binary guest runs are terminal. No main product code
was changed or committed, and no new memory/complexity improvement is claimed.


## Independent-worktree field publication prototype

The owner-requested independent checkout now contains two preparatory APIs:
`mvdm_softpc_wow_page_domain_update_window_fields` and
`wow_window_words_publish_fields`. They update an explicit, sorted set of
existing generations without topology rebuild, class inspection, admission
or implicit withdrawal. The host wrapper pins exact generations, validates
existing storage, and composes the guest commit with the retained callback-free
host field-copy provider under existing ownership. It creates no host WND or
persistent cache. These APIs are not yet routed from production refresh calls.

Two field-only fixture runs and two composed guest/host runs passed. The latter
updates both copies, preserves private flags and links, rejects stale handles
without either copy changing, and succeeds while an unrelated class-name
pointer is deliberately invalid. This is evidence against validating that
unread class field on a field-only update, not permission to skip validation
when a consumer actually reads it. Receipts and exact hashes are retained in
`build/wow-dialog-candidates-20261202/field-update-contract/verified-results.json`
and `build/wow-dialog-candidates-20261202/coherent-field-contract/verified-results.json`.

For K supplied rows the composed x86 transaction requests 16*K bytes of
temporary array storage, performs two allocations, 2*K current-generation
lookups, 4*K existing record-hash lookups and K pin/release pairs on its normal
existing-record path. It scans no unrelated windows and performs no native
window queries or relationship reads/writes. Time depends on the existing
hash-chain lengths; this is not a worst-case constant-time lookup claim. No
application timing or overall speedup is attributed to these unconnected APIs.
The original complete-control measurements remain evidence for their original
packages only. Next work must establish affected sets and connect actual
mutation/consumer boundaries, including class changes, structural changes and
callback reentry.


## fd6871d65 independent-worktree build and first runtime check

At owner direction, the independent branch was fast-forwarded to
`fd6871d658236c46fce136fe4b05bfe2892a81d9`; existing candidate changes were
restored, with only the documentation index requiring manual combination.
Backups and the retained stash are recorded in `build/base-advance-fd6871d65`.
The official `tools/build.cmd` completed with exit0 after updating the optional
graph diagnostic for five capture sites and both publication paths. Its exact
source reversal guard remains enabled. The optional diagnostic was then compiled
and linked separately; an initial missing-parent-ABI-alias failure was repaired
by inheriting the product target's aliases, and the retry passed. This changes
only the diagnostic target, not the measured product binary.

The current-source package verification checked all13 raw/stamped component
hashes, a common package identity, exact link maps and the recorded build inputs.
The packaging wrapper's unrelated OpenWatcom dependency was avoided only in the
isolated generated helper by selecting the existing released HASH.EXE; no product
staging checks were removed. Original guest media came from the current archive.
The C-path alias caused a file to be detected as a directory by CMD; execution
and staging use this worktree's physical O-path. Both point to the same checkout.

First private-desktop smoke results (one run each):

| Case | Command to visible ms | Close to parent ms | Opening local captures | Closing local captures |
| --- | ---: | ---: | ---: | ---: |
| sol | 706.0 | 149.8 | 5692 | 3314 |
| custom | 217.1 | 128.1 | 2614 | 2285 |
| scores | 196.2 | 151.1 | 2130 | 2596 |

All three runs exited0 and recovered the parent window. These are functional
smoke checks, not a repeated speedup comparison. No complete-control pixel
acceptance is claimed. The observation interval includes deliberate idle and
cannot be interpreted as time to finish painting. Source-level complexity and
space remain those of the migrated candidate; this build-integration round
introduces no runtime algorithmic reduction. Phase counter deltas are retained
in `private-smoke-results.json`; unlike units are not summed.

Visible-desktop preflight passed once after the owner restored the session,
but returned error5 again before the visible trial and on direct recheck. That
trial did not launch the application. Current-baseline repeated comparisons,
all-controls-visible review and the13 focused correctness fixtures remain open.
The new field-only publication primitives remain unwired to ordinary refresh
entrypoints; these smoke results must not be attributed to them.


### Current-baseline correctness and visible ABBA follow-up

All13 current-source lifecycle/graph fixtures built and passed (no timeouts).
The initial dialog-fixture link failed because the combined executable contained
both recovered clres.c and native USER32 CreateDialogIndirectParamA. The existing
fixture-only native import-cell pattern was extended to this API, preserving the
real host resource-dialog operation without weakening duplicate-symbol checks.
Product runtime sources and previously staged runtime images were unchanged.
`current-fixture-runs/results.json` records each binary hash and exit code.

The visible desktop subsequently passed preflight. All12 ABBA trials completed:
for each of SOL, Custom and Best Scores, baseline/candidate/candidate/baseline.
The baseline13 components match fd6871d65 checked-out release bytes exactly;
all manifests are identical within each variant across the six runs.
No compiler ran during these measurements. Medians (milliseconds):

| Case | Raw baseline visible | Candidate visible | Raw baseline close | Candidate close | Candidate reviewed complete controls |
| --- | ---: | ---: | ---: | ---: | ---: |
| sol | 2507.5 | 984.5 | 922.0 | 469.0 | 1586.0 |
| custom | 1336.5 | 812.5 | 546.5 | 375.5 | 1156.0 |
| scores | 898.5 | 507.5 | 593.0 | 226.5 | 718.5 |

Six candidate first-complete frames and their preceding incomplete frames were
visually checked and hashed in `visible-candidate-reviews.json`. Custom values
16/30/99, input outlines and tall OK label/border are present. SOL buttons are
fully within the client area. Scores shows all three rows and both buttons.

This raw baseline is NOT a correctness-matched control: its SOL action buttons
are clipped at the client boundary; Custom input outlines are missing and the
OK bevel is defective. These observations are retained in
`raw-baseline-visual-limit.json`. Therefore no new full-control speedup ratio is
claimed against this baseline, and raw last-pixel changes (which also include
later input/focus changes) are not accepted completion times. A control with
only the same GDI/frame correctness fixes is still required to isolate the
performance improvement. The old historical fair-baseline ratios remain old
baseline evidence, not automatic acceptance of fd6871d65.

This round changes test/import and diagnostic build integration, not the runtime
optimization. Time and space complexity are unchanged: repeated graph work and
row validation still depend on projected graph size; local recapture still
scales with local rows at each boundary. Absolute candidate phase counters are
saved in `visible-raw-baseline-results.json`; baseline counters are absent, not
zero, so absolute query/computation reductions cannot be inferred from these
12 trials. Two observations per variant do not establish tail latency or remove
ambient desktop population effects. The deeper architecture work and matched
absolute-cost comparison remain open.

## New-base correctness-matched visible ABBA

The same fd6871d65 base now has a correctness-matched control: original versions
of the four DLL performance owners plus the original release worker, retaining
the candidate's PolyPatBlt ABI and native-dialog-frame fixes. Current compile
flags and remaining DLL objects are shared. All 167 imported worker ordinals
were checked against both export tables with zero name mismatches. Provenance,
build and package receipts are in `build/base-advance-fd6871d65/fair-control/`.
No production source was reverted to construct this isolated control.

All 12 visible ABBA runs passed (two observations per variant/case). No compiler
ran during measurements. All 12 first-complete screenshots and their immediately
preceding incomplete changed frames were reviewed and hashed. Both sides show
complete, unclipped SOL buttons, Custom input outlines and OK text/border, and
all Scores rows/buttons. The new receipts are `fair-visible-results.json` and
`fair-visible-reviews.json` under `build/base-advance-fd6871d65/`.

Medians in milliseconds, control -> candidate (control/candidate ratio):

| Case | First visible | Close/parent recovery | All controls drawn |
| --- | ---: | ---: | ---: |
| SOL Options | 2531.5 -> 1179.5 (2.15x) | 1109.5 -> 327.5 (3.39x) | 4211.5 -> 1742 (2.42x) |
| Custom | 1156 -> 578.5 (2.00x rounded) | 586.5 -> 257.5 (2.28x) | 1773 -> 851.5 (2.08x) |
| Best Scores | 765.5 -> 429.5 (1.78x) | 672 -> 250 (2.69x) | 1297 -> 632.5 (2.05x) |

Full-control samples: SOL control3688/4735, candidate1734/1750;
Custom control1859/1687, candidate828/875; Scores control1438/1156,
candidate609/656. Frame sampling brackets are retained; these are first observed
complete frames, not exact paint-completion instants. Later focus/input changes
are excluded. Two samples do not establish tail latency. Desktop population
was not controlled, so these results do not prove removal of desktop-size cost.

This validation round adds no runtime optimization; asymptotic time/space are
unchanged from the selected candidate. Full graph paths still depend on graph
size, validation on checked rows, and local refresh on local rows per boundary.
Storage still includes graph-sized snapshots and retained bindings. Newly added
field-only APIs remain unconnected and cannot explain this measured speedup.

Candidate absolute opening work (command to first visible), medians:

| Case | Graph acquisitions | Acquired rows | Graph walks | Rows checked | Local native captures | Store rows copied |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SOL | 73 | 50617 | 259.5 | 44581 | 4662.5 | 82977 |
| Custom | 37 | 11919 | 147.5 | 20145 | 1878 | 46850.5 |
| Scores | 28 | 9056 | 97 | 11359 | 1456.5 | 24087 |

These counters describe different operations and must not be added as one cost.
A capture is not one native query or syscall. Matched control counters are absent,
not zero; absolute work reductions remain unmeasured. Observation-phase counters
include time after all controls are drawn and are not full-paint work totals.
Next evidence gap: matched counting and causal attribution of remaining graph,
row-check and native-recapture work, then an affected-object design eliminating
unnecessary synchronization while preserving generation, direct reads and reentry.
Main worktree untouched; no commit or publication. Goal remains active.

## Matched diagnostic work attribution on fd6871d65

Both correctness-matched variants were instrumented at the same ten semantic
boundaries, across six DLL translation units. Removing the generated wrappers
reproduces the input sources exactly. Other package components retain each
variant's verified bytes; all six runtime manifests per variant match. Build
receipts and source hashes are in `build/base-advance-fd6871d65/matched-cost-fair/`
and `matched-cost-candidate/`. The first compile failed on a quoted trailing
backslash in /Fd; corrected recipes compiled both variants successfully. The
first sandboxed run failed creating the physical stage before guest execution;
its logs are retained. The authorized elevated retry ran all12 cases successfully.

`matched-cost-summary.json` records repeated ABBA phase counts and instrumented
completed-span times. These diagnostic times do not replace the previous
uninstrumented visible measurements. Only the selected GUI thread is emitted.
Candidate overflow markers are zero; the control observer did not emit its
global marker because that hook is gated by a candidate-only reuse address.
The selected control GUI profile slot was present and verified in each phase.
Phase-crossing spans are charged when completed; observation includes post-paint
time. Counts below are observed medians, not syscall counts or total operations.

Opening (command to first visible), control -> candidate:

| Case | Full graph attempts | Observed rows submitted | Client graph rows published | Native capture calls |
| --- | ---: | ---: | ---: | ---: |
| sol | 277.5 -> 73 | 151363 -> 29669.5 | 142536 -> 141390 | 5049 -> 5321 |
| custom | 158 -> 37 | 56399 -> 14847 | 69500.5 -> 72935 | 2131 -> 2318 |
| scores | 114 -> 28 | 40966 -> 11315 | 47665 -> 49833 | 1693 -> 1826 |

Closing (close command to parent recovery):

| Case | Full graph attempts | Observed rows submitted | Client graph rows published | Native capture calls |
| --- | ---: | ---: | ---: | ---: |
| sol | 126 -> 17 | 69520 -> 8409.5 | 52894 -> 53130 | 2682 -> 2691.5 |
| custom | 97.5 -> 7 | 34991 -> 3850.5 | 37564.5 -> 38965 | 1563 -> 1483.5 |
| scores | 67 -> 6 | 24293 -> 3286 | 26772.5 -> 27178.5 | 1439.5 -> 1465.5 |

This is substantial verified progress: SOL opening graph attempts fell73.7%
and submitted observations80.4%, accompanying the independently measured2.42x
full-control improvement. Remaining work does not negate that accepted gain.
The selected candidate stays the working baseline. No new runtime optimization
was introduced during this attribution round.

The unchanged client-graph row volume has a concrete source explanation:
`research_checked_try` reads and compares each retained row and then republishes
all client rows even on a hit. The publication function validates all rows and
then commits scalar fields and four links for every row. `matched-cost-boundaries.json`
retains hashed excerpts and proof obligations. Simply deleting the final cheap
publish loop is not the architectural solution; determine actual writer authority
and consumer requirements before replacing repeated graph validation. A host
direct write must be classified as authoritative or temporary before restoring
an older projection over it.

Complexity remains O(N) per retained-graph validation/publication and O(N)
retained graph storage; local recapture remains O(L) per boundary, plus handle
high-water scans. These statements are component bounds, not an achieved global
end-to-end bound. No peak-memory decrease was measured. Ambient desktop size
remains uncontrolled. Next requirements are precise scalar/topology mutation
ownership, relevant-consumer affected sets, matched observation-read counts and
unrelated-desktop scaling. Preserve exact generations, raw-pointer lifetimes,
reentry and retirement. Main worktree untouched; no commit/publication.

## Saved-pointer continuation contracts for return publication

A current-source deletion experiment again removes only
`wow_user_borrow_client_graph(NULL, GetDesktopWindow())` from
`publish_guest_return`. Payload/native-to-guest projection, menu refresh,
explicit state demand, callbacks, generation retention and scheduling remain.
This is an isolated diagnostic, not a replacement of the accepted candidate.

The first new fixture saved pointers to observation-only native STATIC windows,
reparented one through the adapter, and immediately read its saved host parent
pointer without another getter. Both the unchanged control and deletion failed
that new assertion twice. Therefore this experiment is NOT evidence that the
deletion regresses a previously supported behavior, and cannot justify retaining
blanket publication. It exposed an overly broad presumed alias contract. Logs
and binaries are retained in
`build/base-advance-fd6871d65/suspended-reader-contract/`. Its first compile also
resolved a moved include against the wrong same-named provider header; explicit
original fixture-header paths repaired that harness issue without product edits.

A refined experiment creates actual recovered managed BUTTON controls through
`wow_window_create_boundA`, verifies ownership for both saved host states,
reparents the child and reads the retained `spwndParent` directly, with no
second graph-demand getter. Both variants passed twice, including the rest of
the CCPU40 window-borrow lifecycle fixture. The four records explicitly report
`matches=1 owned_child=1 owned_parent=1`. Sources, hashes, compiler/link receipts
and run results are in `suspended-managed-reader-contract/` under the same root.
This narrows the suspended-reader concern for this real managed-control path;
it does not prove every original continuation or mutation path is covered.

The deletion costs zero graph work and allocates nothing at the removed callsite,
replacing its O(N) graph traversal/validation/publication. Other explicit graph
calls and their O(N) retained storage remain. No new elapsed-time improvement or
peak-space reduction is claimed from these correctness checks. A current-base
DLL and thirteen focused fixture relinks have been produced in
`demand-return-current/`; the owned runtime differs from the accepted candidate
only in WOW32.DLL. Repeated visible SOL/Custom/Scores measurement is still needed
before selecting this experiment as an additional repair. The existing verified
2x-class repair is preserved; main worktree unchanged, no commit/publication.

### Return-deletion visible crash: acceptance withheld

All thirteen current-base correctness fixtures passed with the deletion object;
link maps confirm `wow_user_native_call_end` comes from that object in both DLL
and fixture. However the visible ABBA sequence stopped on its third run:
accepted candidate1 passed, deletion2 passed, deletion3 failed with probe90.
Its controls stopped drawing partway through; at about9s the dialog disappeared
before the harness issued close. `return-series-results.json` retains the failure.
The remaining nine visible runs were not executed.

The Windows Application log identifies the exact owned PID15720 (0x3D68) and
`O:/tmp/n063/system32/ntvdm.exe`, with WOW32.DLL access violation0xc0000005 followed
by callback exception0xc000041d at RVA0x5e294. The exact candidate map/disassembly
locates `GetPrefixCount+0x34`, `movzx ebp, word ptr [edi]`, an input-string read.
This is a real process crash, not evidence of user-closing or just a hung dialog.
`return-crash-receipt.json`, `return-disappearance-application-events.json` and
`return-crash-disassembly.txt` preserve the verified identity and location.
The WER archive remained ACL-denied with the available elevated tool; temporary
dumps were unavailable. No ACL changes were made. Registers and call stack are
not yet available, so the exact pointer lifetime/root cause remains unproven.

Four private-desktop/no-capture ABBA trials then passed. This narrows reproduction
but does not negate the visible failure or establish complete controls. No elapsed
speedup claim is taken from this incomplete series. The deletion remains isolated
and unaccepted; the previously verified repair and its evidence are unchanged.

Next investigation is the actual text consumer/lifetime boundary. Source shows
original btnctl.c retaining strName.Buffer before text extent/DrawState, while
observation publication in wow_window_words_binding.c captures replacement names
and immediately frees old buffers. These facts suggest a lifetime hypothesis,
not proof that this sequence caused the crash or that blanket graph publication
is required. Obtain a deterministic watched-buffer contract or exception context
before choosing a remedy. All runtime jobs are terminal; no production edits,
main-tree commit or publication occurred in this round.

### Managed text lifetime contract and provisional retirement experiment

The watched-buffer experiment now reproduces a narrower defect independently
of the visible crash. In a borrowed managed BUTTON scope, an unchanged
`wow_native_GetParent` query frees the saved `strName.Buffer` and replaces its
pointer, despite identical 30-byte text. Both lifecycle variants reproduce this
twice (four failures of the new no-release assertion). The watcher observes
successful frees of the exact address; it does not dereference freed memory.
This is not a recovered call stack for the earlier GetPrefixCount crash.

An isolated prototype preserves equal counted Unicode text and retires changed
buffers until the publisher thread's outer borrowed scope exits. Four extended
contract runs pass: unchanged identity, nested changed-text retention, one
outer release, preparation-failure atomicity, and immediate no-scope release.
The separate regression set passes 26 cases: 20 ordinary cases and six cases
relinked with their required terminal observation hooks. Initial six failures
from missing test hooks remain recorded, rather than being erased or counted
as successful runs. Receipts are under the existing build evidence root:
`name-lifetime-fix/verified-contract.json` and
`name-lifetime-runtime/verified-regression.json`.

This prototype is not accepted. Thread-local retirement protects tested nested
readers on that thread, but does not establish lifetime for a reader suspended
on another thread. The next ownership audit must establish whether such readers
are admitted and, if so, make reclamation depend on the actual binding readers,
not solely the publisher's scope. Existing property and generation references
are not interchangeable with active readers; duplicate/failed borrow cleanup
must not decrement a reader registration that never succeeded.

No new timing improvement is claimed. Native text query reduction is zero.
For one unchanged refresh, replacement of the existing buffer falls from one
to zero, but capture allocation/free remains and the prototype additionally
allocates/frees a retirement ticket. Comparison costs O(text bytes). Actual
changed names retain O(R + retained text bytes) space, with a 12-byte x86 ticket
per pending replacement; nested exit currently rescans the retirement list,
potentially O(depth * R). Eliminate unnecessary tickets and nested scans before
performance acceptance. Do not restore whole-desktop processing as a substitute
for establishing correct reader ownership. Product sources and the previously
measured performance candidate remain unchanged by this experiment.

### Cross-thread counterexample rejects publisher-only retirement

The next test attaches a host thread with the existing thread-bind API, enters
a borrow scope, and retains the managed window through
`wow_user_borrow_enrolled_window`. All three operations succeed. Event handoff
then suspends that reader while the owner thread calls SetWindowText. Both
TLS-retirement lifecycle variants release the saved text address before the
reader exits, twice each: four repeatable failures of the no-early-release
assertion, with no timeout. Source, binaries, run receipts and hashed markers
are retained in `name-lifetime-cross-thread/verified-contract.json` under the
existing build evidence root.

This proves the low-level admitted borrow contract is not protected by
publisher-thread-only retirement. It does not establish that the earlier
original-program GetPrefixCount crash followed this cross-thread path. No freed
bytes are read by the test. A positive watcher count proves early release;
counts above one can include address reuse and are not evidence of double-free.

The next candidate must assign retired text to the binding's actual readers,
with registration on successful borrow and release on scope consumption.
Existing property/generation ownership cannot substitute for reader ownership.
No performance improvement is attributed to these diagnostic runs, and no
production source was changed in this round.

### Binding-reader retirement candidate

The replacement prototype registers a reader only after a successful retained
window borrow, releases that registration when the record's scope is consumed,
and leaves registrations unchanged when sampled records move to an outer
scope. Replaced names belong to the binding's retired list under its existing
name lock. The last reader detaches that list for release outside the lock;
publisher-thread TLS no longer owns the list.

Both lifecycle variants now pass the cross-thread and previous nested/failure
contracts twice each. A strengthened second set of four passing runs also
asserts exactly one release after the foreign reader exits, rather than merely
checking that release was delayed. During the suspended-reader interval the
watched release count is zero. `name-lifetime-readers/verified-contract.json`
records exact source, executable and log identities. Initial binaries are
preserved separately. This is bounded contract evidence, not proof that the
earlier visible original-program crash is resolved.

The retirement mechanism adds 8 bytes per x86 binding (reader count and list
head), plus the existing 12-byte ticket and text buffer per pending replacement.
Reader registration/release and enqueue are O(1); detaching and freeing R
retired names is amortized O(R), with no per-nested-scope list scan. Unchanged
captures still allocate a preparation ticket, so no allocation or elapsed-time
improvement is claimed yet. Native capture query reduction remains zero. The
next optimization must avoid unchanged-name tickets while retaining failure
atomicity across batch publication; real-program painting acceptance remains
outstanding. The separately rebuilt runtime regression results are recorded
under `name-lifetime-readers-runtime`.

### Changed-only text retirement preparation

The next isolated candidate moves counted-text comparison before publication,
under existing publication/name ownership. Equal captures are discarded without
a retirement ticket; changed captures prepare their ticket before any batch row
is committed. The commit no longer repeats the equality comparison. Attach and
promotion retain their separate preparation path.

Both lifecycle variants pass two repeated extended contracts each. A direct
unchanged refresh allocates zero retirement tickets and still succeeds when
ticket allocation is forced to fail. A changed-text preparation failure keeps
the old pointer, length and fields unchanged. Cross-thread suspended-reader
release remains zero, followed by exactly one release after the reader exits.
`name-lifetime-changed-only/verified-contract.json` retains identities and limits.
The rebuilt clean runtime also passes all26 targeted regression cases, using
the required observed variants for terminal/callback/hook tests.

This removes the retirement-ticket allocation/free for tested unchanged refreshes;
native text capture/query work remains unchanged. Equality remains O(text bytes)
and is performed once, with no extra desktop traversal. No new end-to-end timing
claim is made. Late failure of a changed ticket in a multi-row batch still needs
a dedicated failure-injection check beyond the tested single-refresh failure.
An isolated original-guest package is staged with only WOW32 changed, and the
next visible ABBA comparison is prepared but has not yet produced evidence.

### Changed-only reader candidate: twelve visible ABBA runs

The prepared series subsequently completed all12 runs with exit0. Both variants
use the accepted performance package as their common base; the new variant
changes WOW32 to binding-reader text retirement, changed-only preparation and
the isolated generic-return client-graph deletion. These results compare the
combined candidate against the already optimized version, not the raw baseline.
No compiler or governance task ran during timed trials. All12 complete frames
and their preceding frames were visually reviewed and hashed. SOL predecessors
lacked action buttons; Custom predecessors lacked lower input content; Scores
predecessors lacked names/rows (one showed background and one only OK).
Custom OK text and border were present in all complete frames.

| Scenario | First visible median ms, previous to new | Close median ms | All controls median ms | Full-paint speedup |
| --- | --- | --- | --- | --- |
| SOL Options | 1687.5 to1211 | 492 to429.5 | 2578 to1773.5 | 1.45x |
| WINMINE Custom | 546.5 to469 | 296.5 to250 | 843.5 to688 | 1.23x |
| WINMINE Best Scores | 476.5 to390.5 | 312.5 to257.5 | 750 to547 | 1.37x |

Each cell has two observations per variant. The SOL previous-version complete
samples were2203/2953ms versus1672/1875ms; desktop population was uncontrolled.
Do not multiply these ratios by earlier sessions' baseline ratios. The earlier
visible crash did not reproduce in this series; finite non-reproduction does
not establish its exact cause or prove its permanent resolution.

Existing opening-phase counters (ending at first-visible detection) give these
absolute medians; the units are distinct and must not be summed:

| Scenario | Client graph walks | Copied keyed views | Validated rows | Local captures |
| --- | --- | --- | --- | --- |
| SOL | 298 to143 | 114769 to55662 | 59823 to54368 | 4919 to3891 |
| Custom | 140 to65 | 53832.5 to25084 | 24397.5 to23777.5 | 1770.5 to1906 |
| Scores | 98.5 to38 | 37398.5 to14599.5 | 17388.5 to13578.5 | 1482 to1404.5 |

Closing walks also fall (109 to40.5,88 to28,87.5 to24), but validated rows rise
(14737 to18872.5,7047.5 to13521,5992 to11699). Consequently this is evidence of
less graph construction/copying and improved observed elapsed time, not removal
of repeated validation. No measured complete native-query census or peak text
memory result is claimed. Runtime graph/validation worst-case size dependence
is not eliminated. The reader mechanism's O(1) registration, amortized O(R)
retirement and 8-byte binding state remain separate from these graph counters.

Evidence under the existing build root: `name-readers-visible-results.json`,
`name-readers-visible-reviews.json`, `name-readers-phase-work.json`, and the
12 original run directories. All jobs are terminal. Next acceptance work must
cover late multi-row preparation failure, same-session comparison with the
correctness-matched original baseline, and the remaining validation obligation;
this series alone does not close the architecture/performance investigation.

### Late batch text-preparation failure

A separate instrumented fixture now forces the second changed-name ticket to
fail after the first allocation succeeds. Both local-current and graph-publication
entries return out-of-memory while both client pointers, lengths, left coordinates
and styles remain unchanged. Restoring the deliberately changed fixture fields
then permits an unchanged local publication with zero ticket allocations. Both
lifecycle variants pass twice each (four runs, eight late-failure checks).
`name-lifetime-batch-failure/verified-contract.json` retains source/executable/log
identities. This verifies failure before graph commit, not arbitrary failures
inside that commit or a heap-leak census. The timed candidate remains unchanged;
no new timing or query-reduction claim follows from this correctness test.

### Direct fair-original versus latest candidate comparison

A new same-session ABBA series completed all12 visible runs, comparing the
correctness-matched original-performance package with the latest reader/changed-
text/return-deletion candidate. All12 complete frames and preceding frames were
visually checked and hashed; Custom OK labels and borders remained correct.
No compiler or governance job overlapped timed trials.

| Scenario | First visible ms, original to candidate | Close ms | All controls ms | Full-paint ratio |
| --- | --- | --- | --- | --- |
| SOL Options | 2680 to1242.5 | 976.5 to375 | 4562.5 to1820.5 | 2.51x |
| Custom | 1265.5 to476 | 554.5 to195.5 | 2000.5 to695 | 2.88x |
| Best Scores | 875 to429.5 | 617.5 to226 | 1406.5 to593.5 | 2.37x |

These are medians of two samples per variant/case, directly measured rather
than multiplied historical ratios. Complete-frame samples: SOL4094/5031 versus
1750/1891ms, Custom2063/1938 versus687/703ms, Scores1485/1328 versus578/609ms.
The frame interval brackets completion rather than measuring its exact instant.
Desktop population remains uncontrolled; this is not a tail-latency or scaling
guarantee. The fair package lacks matched counter instrumentation, so absolute
work reductions come only from the separately identified diagnostic comparisons.
Repeated validation, whole-graph size dependence and original-crash attribution
remain outstanding despite this verified overall improvement.

`name-fair-visible-results.json` and `name-fair-visible-reviews.json` preserve
sample arrays, package identities and hashed evidence under the existing build
root. All runtime jobs are terminal. `post-lifetime-responsibility-audit.json`
records the source-backed separation of object identity, relations, scalar/class
freshness, destination writes, field publication and reader lifetime for the
next architectural change. No main-tree code or publication was changed.

### Full-package component identity reconciliation

Raw hashes differ across all13 images because the two packages carry different
identities/build metadata. Initial UUID-only normalization left4 differing bytes
in most support images and6 in ntmon; removing only COFF timestamp/checksum was
also insufficient. A PE32/PE32+ directory parser subsequently identified export
and debug-directory timestamps. Normalizing only the exact package GUID and
COFF/export/debug timestamps plus the PE checksum makes all11 support images
byte-identical. Exact ranges and normalized hashes are retained in
`name-fair-proven-metadata-comparison.json`; executable code and arbitrary ranges
were not masked. The two remaining implementation differences are worker and
WOW32, as intended for the complete baseline-versus-optimized package comparison.
Thus the direct full-package timing result is supported without an unexplained
auxiliary-component difference, while attribution to the newest WOW32 changes
alone still uses the separate previous-candidate incremental comparison.

### Actual generic-validator caller attribution

Source inspection distinguishes two different entrances: private
`wow_window_client_validate_hwnd` already retains only an owned binding, whereas
the original `ValidateHwnd` macro reaches `wow_window_client_validate_window`,
which obtains a borrowed graph. Do not attribute full-graph work to every private
state getter. Button procedures, PaintRect and dialog navigation share the
generic entrance but do not have identical relationship requirements.

One instrumented original SOL run completed opening/observation/closing with
exit0. Return addresses were resolved using the actual loaded module base and
the exact diagnostic link map. ButtonWndProcA accounted for188 generic-validator
calls, zero graph walks and72652 checked rows. The NoRip wrapper accounted for
361 calls,63 walks and115333 checked rows; its upstream callers remain unresolved.
PaintRect accounted for20 calls,9 walks and4257 rows, while IsDialogMessage
accounted for65 calls,62 walks and1161 rows. Thus high-frequency cache-hit checks
in control/common validation merit priority over the smaller PaintRect path.

These are inclusive counter differences over all phases, not disjoint CPU
costs or an end-to-end timing comparison. File logging changes timing. The first
diagnostic run lacked an ASLR base and is not used for symbol attribution.
`validation-demand-trace/sol-caller-attribution.json` retains exact DLL/map/source/
log hashes and limits. Next attribution must expose the NoRip upstream caller
and message/phase before choosing the scope of a cheaper validation contract.


## Revalidate identity separation: direct contract and rejected wrapper experiment

The next upstream diagnostic resolves NoRip demand: two DialogBox2 call sites
contribute190/61 calls and49403/23729 checked rows respectively; DefDlgProcWorker
adds46 calls and17498 rows. These are inclusive diagnostic counters over the
whole run, not disjoint time attribution. Exact receipts are retained in
`build/base-advance-fd6871d65/validation-demand-upstream/sol-caller-attribution.json`.

The isolated candidate overrides only RevalidateHwnd in original dialog-manager
and dialog-creation compilation; generic ValidateHwnd/ValidateHwndNoRip retain
existing behavior. Identity resolution keeps callback precedence, full/short
handle rules and exact generation retention, but omits borrowed-graph preparation.
For this operation graph work becomes zero rather than a graph-size scan; existing
scope/domain identity lookup remains, so total operation complexity is not claimed
O(1). No additional graph cache is introduced, and existing borrow registration
and reader lifetime storage remain. Whole-program peak space has not been measured.

The first candidate passed26/26 ordinary fixtures and a direct contract validating
live identity, stale-full-handle rejection, LastError preservation and zero graph
walks/checked rows. However, visible SOL screenshots exposed clipped bottom
buttons: its experimental precomp wrapper bypassed the already accepted native
frame adjustment wrapper. The visible series was stopped; its timings are rejected.
This is a concrete test-packaging defect, not evidence that identity checks need
whole-graph synchronization. Original binaries, logs, screenshots and
`revalidate-identity/visible-rejection.json` are retained.

A separate `revalidate-framedidentity` candidate preserves native-frame/precomp.h
before overriding RevalidateHwnd. It builds successfully and both direct contract
variants again report exact=1, stale_rejected=1, preserved_error=1, walks=0, rows=0.
The26-fixture run subsequently passed26/26. No new visible speedup or
complete correctness acceptance is claimed. Reentrant destruction, same-slot
reuse and direct pointer continuation freshness still require specific coverage;
a fabricated stale full handle is not a same-slot reuse experiment.


## Framed identity candidate: repeated visible result and contract extension

The corrected wrapper completed all12 visible ABBA runs (session21570 exit0).
Complete and immediately preceding frames for all12 runs were visually reviewed;
Custom required an additional known complete hash because the OK focus rendering
varied. Receipts are `revalidate-framed-visible-results.json`,
`revalidate-framed-visible-reviews.json` and `revalidate-framed-phase-work.json`
under `build/base-advance-fd6871d65`. Only WOW32 differs from the preceding
name-readers package. No build or regression job ran concurrently with timing.

Medians in milliseconds, preceding optimized candidate to identity candidate:

| Case | First visible | Complete controls | Close/recover |
| --- | --- | --- | --- |
| SOL Options |968.5 to836|1461 to1242.5|320 to312.5|
| WINMINE Custom |445.5 to468.5|664.5 to687.5|297 to203.5|
| WINMINE Best Scores |359.5 to367|555 to515.5|242 to211|

These two-sample medians do not establish a uniform speedup. In particular,
Custom complete paint is23ms slower; it is not accepted as a proven improvement.
Do not multiply these ratios with earlier fair-original comparisons.

Opening checked rows decline SOL56288 to50767.5, Custom23063 to17063.5,
Scores13847 to9909. Closing checked rows decline18399 to12589,13801 to5224,
12375 to4421 respectively. But opening graph walks are142 to141.5,62.5 to62,
38 to42; closing walks40 to46.5,28 to23,24 to24. SOL closing local captures
rise1678.5 to2358.5 and graph copies15302.5 to18052. These are measured work
counts, not proof that one reduced operation necessarily causes another to rise.
Phase demand and desktop population are not held fixed. Opening stops at first
visible, not complete controls; do not label these full-paint query counts.

The direct v2 fixture now exercises actual native same-slot HWND reuse: current
full/zero16/sign16 forms resolve to the live object and the former full handle
is rejected, with zero graph walks/rows. It also deliberately corrupts an
unrelated copied class-name field: identity succeeds without graph work while
the existing generic graph validator separately rejects the corrupted graph.
Both lifecycle variants exit0; `revalidate-identity-contract-v2/verified-contract.json`
retains hashes and scope. This proves a meaningful separation of responsibilities,
not universal continuation freshness. The candidate remains experimental pending
that wider coverage and integration; full-desktop work in other entrances remains.


## Button-message attribution and formal independent-worktree integration

A diagnostic wrapper around only the original ButtonWndProcA/W validation
preserves behavior and attributes work by message. One original SOL run exits0:
188 calls, zero graph walks,71024 checked rows and951493 QPC ticks (95.1493ms
at the same host's measured10000000Hz). WM_PAINT contributes13 calls/4940rows;
WM_GETDLGCODE15/5650. Creation, resize/move, nonclient paint, erase and destruction
each contribute another repeated full validation. This is whole-run validator
cost, not opening-only cost, and logging perturbs the workload. It does not
support a claim that skipping paint validation alone yields a multiple speedup.
Receipts: `button-message-demand/sol-message-attribution.json` and exact sources,
map and diagnostic log under `build/base-advance-fd6871d65`.

A current-source ten-boundary nested profile then completed SOL with zero
profile overflow. Opening-to-first-visible exclusive diagnostic spans include
borrowed graph206.70ms, observed projection192.69ms, graph attempt161.57ms,
menu refresh145.80ms, retired collection56.03ms and native capture39.68ms.
Borrowed graph has267 calls; observed projection267 calls/60146 submitted rows;
graph attempt72 calls; menu refresh113 calls; retired collection475 calls;
native capture6187 calls. The final host graph publisher itself is5.53ms for
100718 rows. These completed-span QPC figures exclude only instrumented children,
not all descendants, and are not additive end-to-end CPU percentages. Initial
link failed because an absolute object prefix surrounded a replaced path; the
failed response/log remain, corrected relink and runtime passed. Receipts:
`current-chain-cost/inputs.json`, `sol-chain-1-phase-summary.json`.

Owner clarification accepts small sound gains into the formal independent-tree
fix while continuing broader investigation. Integration now changes the actual
compat source/header boundary for RevalidateHwnd, shares its identity resolver
with generic validation, retains existing graph preparation for data consumers,
and includes the previously tested binding-scoped name readers/changed-only
retirement preparation and deletion of generic-return client-graph publication.
Counted name equality is supplied through the existing window-access provider;
its composition helper reads the original declared WND, without importing kernel
algorithms or adding compat-to-mirror linked dependencies. Experimental watch/
fault-injection globals are excluded. The full cached build is currently running;
these source edits are not yet a fully verified integrated delivery. Main remains
untouched and no commit/publication has been made.


## Formal source integration: build and focused regression

The independent worktree full cached build (`tools/build.cmd`, session88900)
exited0. All13 freshly built host components were staged into the new private
`fd6871d65-formal-media/WINNT` package; `formal-integration/verified-package.json`
checks input/output hashes, common package identity, exact worker/WOW32 maps and
unchanged integrated product sources. The initial staging wrapper completed
component staging but failed at CMD map copying with mixed separators; native
PowerShell literal-path copies completed, and both hashes were verified.

Formal tests now exercise live/short/stale identities, actual HWND slot reuse,
identity independence from unrelated malformed class data, unchanged-text pointer
stability and another thread retaining old text across replacement. The first
window-borrow run passed the new lifetime/reuse checks but failed an existing
later title assertion because the new test left its replacement text installed.
The fixture now restores its copied original title after joining the reader;
the initial failure is retained. Rebuilt13 targeted fixtures subsequently all
exited0 (runtime43058), including dialog lifecycle, terminal scheduling, callback
and hook graph cases. This is integrated source evidence, not reused experimental
binary acceptance. Visible repeated original-guest comparison remains pending.

The broad library-boundary auditor currently stops at the worker's sb_pcm.c
include root src/lib-softpc, outside this change; both display-path and physical-
path executions produce the same diagnostic. Its log is retained and the audit
is not marked passed. Do not silently waive or repair unrelated code to obtain
a green check. Full product verification remains outstanding.

## Formal source integration: repeated visible acceptance

The new formal package completed all12 fair/formal ABBA runs (session90314,
exit0). Both complete and immediately preceding incomplete screenshots were
reviewed for every run. Results are retained in
build/base-advance-fd6871d65/formal-fair-visible-results.json, with frame reviews,
phase-work counts and proven component metadata comparisons alongside it.
Only the worker and WOW32 intentionally differ; the11 supporting images match
when exact package identity and PE metadata fields are normalized.

| Case | First visible ms, fair/formal | Full controls ms, fair/formal | Close ms, fair/formal | Full-controls speedup |
| --- | --- | --- | --- | --- |
| SOL Options | 2656.5 / 1054.5 | 4578 / 1523.5 | 1187.5 / 351.5 | 3.005x |
| WINMINE Custom | 1148 / 446 | 1789 / 633 | 460.5 / 195 | 2.826x |
| WINMINE Best Scores | 867 / 390.5 | 1406 / 555 | 593.5 / 180 | 2.533x |

These are medians of two observations per variant and case, with screenshot
sampling brackets and uncontrolled ambient desktop size. No compiler or
governance audit ran during timing. They establish repeated observed improvement,
not a latency-tail guarantee. Custom complete frames include the OK label/border.

Formal opening-phase median graph walks / checked rows / local captures are
141.5 / 48293 / 4345.5 for SOL, 67.5 / 16502 / 1935 for Custom, and
38 / 9218 / 1384 for Scores. Opening ends at first visibility, not full paint.
The fair package lacks matching counters: these are absolute remaining work,
not a new measured count-reduction ratio. Identity-only validation removes its
unnecessary graph preparation; it does not make the entire dialog O(1).
Binding name-reader retain/release bookkeeping is O(1), with O(R) last-reader
retirement drain and eight bytes of added x86 binding state plus retirement
records/text. Other whole-graph validation and menu refresh remain investigation
priorities. Full product verification and the recorded library-boundary audit
failure remain outstanding. No main-worktree product changes or publication.

## Integrated Full verification and remaining menu work

The first Full attempt stopped before Windows guest execution because the
independent tool installation lacked OpenWatcom wlink. Its exact existing
compiler, companion files and license were copied into this worktree's tool
root with hashes retained. The next attempt passed all four Windows desktop
modes but stopped at guest-LFN setup because logon-environment.exe had not been
built. That fixture is now built. Both attempts and their failures are retained.
The current Full retry uses the same private package, proven to differ from the
visibly timed formal package only by one package GUID in each of13 images.
It subsequently completed all33 Full gates with exit0 (session92431), including
guest media, all four Windows desktop modes, LFN, audio/WAV/MIDI, native WOW
launch, SOL Options, console/window modes, RPC/GUI/version rejection, relaunch,
session isolation, retirement, nested window handoff and DOS4GW. The verified
receipt is build/base-advance-fd6871d65/formal-integration/full-verified-result.json;
the completed-gates SHA256 is
A655151BD841CB167ED3E69B69E94F2F8F24151834AF616260DD7571A0F96B2F.
This completes the integrated compatibility checkpoint, not the remaining
menu/desktop-scale performance investigation or main-worktree publication.

A separate reversible menu-count diagnostic uses all238 current formal product
objects, replacing only the menu owner to add counters. One private-desktop SOL
run completed. From before the dialog command to first visibility it recorded
137 refresh-all calls,150 successful scratch-index allocations (39,321,600bytes
zeroed),450 captured-node visits,2100 menu-item queries,468484 window-slot visits,
466444 menu-slot visits and563608 retirement-slot visits. These units must not be
summed with elapsed milliseconds or treated as proportional CPU cost.
The observation tail is approximately15seconds, not full-paint latency; it also
shows ongoing refresh work. NoCapture itself sleeps, reads CPU time and reads
counters while briefly suspending the selected thread; it does not request
redraw. Other worker threads remain active. Repeated three-case measurements
and caller-stack attribution remain pending. Visible preflight for this new
count run failed with input-desktop error5; no visible timing claim is made.
Receipts and instrumented source are in build/base-advance-fd6871d65/menu-work-counts.

The broad library-boundary failure remains recorded. Its first rejected include
root is explained by four source files that match fd6871d65 Git blobs exactly:
the auditor, sb_pcm.c, worker targets.cmake and softpc-pcm.cmake. The baseline
build injects lib-softpc while the auditor admits only lib-nxvm/lib-win32 as
compat include roots. This establishes the provenance of that diagnostic,
not a pass for the complete audit or absence of additional findings.
