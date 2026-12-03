# taskman.c whole-file disposition

File89/99, XP blob45a98a808bbbd24bb14810bb9a023fc7caedadc2.
Source review, cached full build, dual publication and four scheduler tests plus real SOL Options passed. See [P42 receipt](p42-result.json).

- InsertTask: original algorithm retained; no omitted code unit.
- DestroyTask: original task removal retained. Native shell HWND/PostMessageW
  replaces the inaccessible kernel desktop PWND/_PostMessage boundary. WOW
  waiter list and event count belong to the passed process's shared domain,
  not native win32k globals. Single-use field projections remain; adding local
  aliases there would not reduce points/lines.
- xxxSleepTask: explicit currentThread is needed for park_native_owner while
  the receiving task is TLS-current. Existing execution eligibility prevents
  suspended native continuations from being selected as runnable guest code.
  The task-order fixture's three-task sequence verifies ineligible A retains
  its three events while B/C alternate; A is selected after ready becomes true.
  The fixture also covers task-lock ownership and removal without self wake.
  Original counter statements now share one local gpsi view of the identical
  currentThread->ppi->shared object. No TLS/global substitution, copied state,
  allocation or new lifetime. Lifecycle initializes that shared pointer once
  and retains the process for its active task waits.
- xxxUserYield: original receive/order/sleep algorithm; count projection and
  explicit sleep operand retain the passed task rather than ambient state.
- DirectedScheduleTask: original send/reply algorithm, priorities and locks;
  one local gpsi view of ptiOld->ppi->shared replaces repeated projections.
  It retains the previous old-domain operand for both increments; this batch
  does not change cross-domain scheduling semantics.
- xxxDirectedYield: original algorithm and missing-target behavior retained.
  Two old-domain count projections and explicit sleep operand remain. A local
  alias would require both a declaration and assignment after PtiCurrent(),
  with no point/line reduction; no equivalent-complexity shim was introduced.
- xxxClientWOWTask16SchedNotify: USER kernel-to-client callback is bridged to
  the already registered C client function pointer; original WOW32 registers
  NULL at wow32.c:646. The bridge retains optional provider semantics and the
  existing MEOW-only callsites. No kernel callback dispatcher exists in this
  independent user-mode runtime. No new callback mechanism is added here.
- Header boundary: finite task/order views and original userk declarations
  replace kernel precomp dependencies; this remains the existing modern USER
  integration boundary. TDBF_SETUP is the original setup flag value.
- CurrentTaskLock: original #if0 exclusion remains #error. Original body is
  not enabled or audited as production; blank extent preserves original line
  numbers and removes its unnecessary standalone #line delta.

No original active function/declaration/table is omitted by this file.
Removed13 redundant numeric line directives; original retained source mapping
has zero mismatches. Existing exclusion count1, unresolved masks0.
Final local raw inventory:18points/71lines including excluded content;
nonexcluded14points/43lines versus17/63, delta-3points/-20lines.
Validation is complete; Git delivery is recorded by the P42 commit history.
