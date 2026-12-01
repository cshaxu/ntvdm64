# S23 P64 host event and coupled startup review

This is file288 in the existing DIR order, with directly coupled nt_fulsc.c.
The source review below is complete; final-code verification and delivery are
pending. Earlier investigation paragraphs preserve the sequence of findings.
The [point record](s23-host-event-points.json) preserves all113 starting points,
their raw content and current provider hashes. Fixed XP blob:
5a6edc2531892467b556b26027128a4b45b7bb2f.

The whole-file mechanical pass removes75 independent numeric-line differences
and consolidates re-entry mapping beside existing functional changes. Nonerror
113points/245lines becomes38/148 (-75/-97). All nonblank/non-line-directive
content is identical to the starting source, including31 original error
exclusions;1487 retained original lines have exact logical mapping. No semantic
restoration, functional fix, compile, publication or runtime pass is claimed.

## Current-chain findings

The current alert/join chain still has the two exact issues identified by
the earlier controlled review r1058-r1063-nt-event-boundary-review.json:
nt_fulsc.c increments nt_init_called before fallible work and before
ResumeThread, while nt_remove_event_thread passes it as the started witness.
That caller also discards the helper's failure result. NtAlertThread by itself
does not establish termination, so original-only restoration is insufficient;
this does not certify the current implementation as correct or minimal.

Current compat host-thread count is not a replacement witness: the native
thunk increments it only after being scheduled and entering its binding. A
resumed but not yet scheduled thread and a never-resumed thread can both have
zero count. No new queue, lifecycle state or guessed substitute was added.
The historical suspended-thread control is a helper reproduction, not a
newly reproduced product startup failure. These items remain open investigation,
not approved retention or pending-owner entries.

The historical Sleep(10) comparison injected the delay per adapter read;
both controls passed correctness. It measures a delay cost, not an original
whole-loop functional failure. Its prior responsiveness requirement and
current input consumers still need reconciliation before disposition.

Historical input, origin, handoff and BIOS-return controls were located and
read. Their evidence is not silently promoted to current-package verification.
The remaining38 functional differences must each be reconciled with current
providers before this file is marked complete or triggers its build.

## Current-provider control and ownership conclusion

The current B implementation was compiled unchanged with the existing bounded
event_thread_startup_failure.c harness. A build-owned control changes only the
supplied started argument to TRUE. The running child exits0; the suspended child
hits the existing two-second deadline and returns6 after its owned process is
reclaimed. Thus the old failure remains reproducible against the current
provider, not merely inferred from a stale review. Evidence:
build/t485-s23/p64/thread-control/{compile.log,running.log,suspended.log,process.json}.
experiment.exit0 means the expected counterexample was obtained, not that the
product shutdown contract passed. No guest or published image was touched.

There is also an ownership gap: ConsoleEventThread closes and clears the
original handle before its enclosing native thread thunk performs finish_owner.
An empty ThreadInfo handle cannot certify completion of that unbinding. The
existing helper duplicates too late to cover that interval reliably.

The selected repair direction is to retain the native thread handle in the
existing B event-thread owner when performing its actual ResumeThread call,
and synchronize that operation with shutdown. A retained handle, rather than
nt_init_called or the active-thread count, supplies completion identity; the
same owner prevents resume after shutdown. Do not add a queue or a parallel
guest/session lifecycle. The original thread still closes its original handle;
B owns only its retained native reference until the join completes. Failed
join must not permit caller resource destruction to continue.

The local implementation now replaces the actual resume call in nt_fulsc.c.
B duplicates the native handle before resuming under its event-thread lock;
shutdown takes the same lock and prevents a later resume. The original input
thread still closes its own handle. B joins its retained handle through native
thread completion, including final unbinding, then releases that reference.
Failure is no longer discarded: the cleanup caller ends the process instead
of continuing to release resources that the thread might still access. A
self-join is rejected. No guest/task queue or callback dispatch is introduced.

The existing startup fixture now tests the actual resume entry, failed resume,
never-started shutdown, repeated join and rejection of resume after shutdown.
The shutdown fixture closes the original handle and deliberately holds the
thread's final tail, asserting that join cannot finish until that tail ends.
These source changes have not yet been compiled or executed.

The original five-line Sleep(10) packing block is restored. The old timing
control proved delay cost, not a failure of original behavior; the later
original-first rule does not permit retaining its deletion on that evidence.
No original-failure or current-package performance claim is made.

The directly coupled nt_fulsc.c starts at251 nonerror points/329lines. Its
layout recovery preserves the original conditional frames and all60 existing
error exclusions, including the relocated getNtScreenState getter. Current
11points/45lines include the two new resume-boundary points. The function
relocation and screen/font adaptations still require final current-provider
disposition before the whole file is complete. The first reconstruction
attempt rejected a changed error-guard sequence before writing; a second
line-padding attempt increased lines and was withdrawn. Neither was built or
published. The retained candidate preserves the selected tokens apart from
the explicitly described resume change, and the final mapping check finds
zero mismatches in1301 matched original lines. nt_event.c similarly has zero
mismatches in1490 matched original lines. Evidence is
build/t485-s23/p64/current-line-proof.json.

The present file remains incomplete. No residual is approved or moved to
pending solely because shutdown is a necessary duty.

## Counts

Delivered remains P63:287/429 files,5263/7321 initial points reviewed,
2058 unreviewed; pending739. No completion increment for this file.
Current local census:1340 non-guest files,797 byte-identical,992 identical
after exclusions,348 differing;3442points/41482lines. nt_event.c is37/143
(-76/-102); coupled nt_fulsc.c is11/45 (-240/-284). Delivered cumulative
reduction4537/5211 plus local316/386 gives4853/5597. These local reductions
are not delivered. Guest1746 unchanged. The source and both current diff
ledgers are synchronized; no unresolved item was added to the pending list.

## Whole-file source disposition

The following disposition supersedes the earlier open source-review wording.
The existing historical counterexamples are not represented as new package
tests. The final-code checks below must pass before delivery or verified-pending
status. The point JSON retains each initial ID, old content, residual location,
scale and current hashes rather than replacing the point list with this table.

| XP original location | Disposition and actual boundary evidence | Minimum |
| --- | --- | --- |
| nt_event89,127 | Headers/prototypes and first-returned-key storage serve the call chains below. The obsolete nt_init_called import is removed. | Typed existing interfaces; no extra adapter. |
| 321-322 | Original alert does not join native unbinding; the old started proxy can hang a suspended thread. Current-provider running/suspended control supplies the counterexample. | Resume-retained native identity in B; C calls resume/join and cannot continue failed teardown. |
| 376-437 | Scanless Unicode requires original PC scan conversion; five raw records expand to40. Native WaitAny input-first control starves a ready suspension. Read/wait terminal checks distinguish authoritative retirement from ordinary errors. | One bounded existing normalization call and paired wait indexes; retain original error paths otherwise. |
| 449,1435,1520 | Relative signed displacement has no original switch case. Existing mouse bridge fragments40000 into32767+7233 and EOI must see the remaining fragment; cancellation must discard it. | Existing submit/pending/cancel operations under original ICA ownership. |
| 478-589,2293-2295 | Controller bytes are not a count of original input records: ignored releases, synthetic prefixes and expansion defeat suffix counting. Existing original-function controls demonstrate wrong replay; current history stores receipts and selects live source identities before controller reset. | Keep begin/end, record, age, reset and original controller reset; no fallback suffix or second input queue. |
| 506-510 | Historical control shows a packing-delay cost but no correctness failure. | Restore the complete original comment and Sleep(10) block. |
| 1711,2264-2279 | Local HWND/ExitVDM cannot express authenticated Console-group ownership in NTSRV. Cleanup follows granted control-handler authority. | Existing synchronous request and original authorized cleanup; no new queue. |
| 1785-1826,1929,1950 | A copied asynchronous publisher is not NT physical fullscreen. Final snapshot requires publisher drain, original cursor undisplay and mode settlement before frontend release; reacquire precedes Console queries. | Reuse existing publisher pause, original graphics ticks and original paint, single final text submission and existing acquire/release. Physical takeover remains excluded. |
| 2102-2246 | Existing actual-function controls show duplicate BIOS release, odd-batch index-1 overflow, wrong initialized suffix and fabricated overlap after failed prepend. | Retain adjacent identity check, i<1 flush, same-slot EventType and exact successful suffix; redundant clamp was already restored before this batch. |
| nt_fulsc350,721,805,3206,3253,3855 | Current FULLSCREEN uses software VGA. Restoring hardware-only guards leaves ConsoleNoUpdates set, consoleHeight unassigned, or cursor registers stale while BIOS state changes. Current enableUpdates/disableUpdates and geometry/register consumers still have these contracts. | Keep original bodies selected for both software routes, without duplicating geometry or renderer state. |
| 823 | Historical actual-function/Win31 exit counterexample leaves mixed glyph heights. Current software VGA still needs matching BIOS font rows when host geometry changes. | Existing load_font only on changed height. |
| 2176 | Current keybd_io.c writes useHostInt10 from getNtScreenState. Original X86GFX body is excluded; hiding this original getter would remove its actual provider. | Retain original getter outside the excluded hardware functions. |
| 2891 | The shared planar backing maps successive text cells to0,8,16; original +=3 advances4. Prior generated-reader and guest controls show alternating-cell loss. | One constant change, +=7 after the character increment. |
| 66,363 | Resume is the sole actual native startup site; early nt_init_called cannot witness it. | Existing B header and one checked resume call; coupled to the event shutdown repair. |

No unsupported original branch is enabled, no guest changed, and no extra
callback, queue, transport or lifecycle service is added. B owns a native
thread reference and its startup/close serialization only. Existing product
authorization remains outside it. New mirror boundary cost within nt_fulsc
is two points/six lines before formatting reductions; it is within the owner's
standing small-change approval and the complete batch reduces both measures.

Verification to run on final code: cached complete build; dual26 publication;
actual thread binding/shutdown fixtures including closed-original-handle tail;
bounded never-started/running input cases; normalized-input fixture; Product
runtime gates and real Win31/Win95 fullscreen roundtrips. No Full is claimed
for this ordinary P; the next ordered ten-file checkpoint remains290.

## First final-package verification attempt

Cached build exited0; dual publication verified26 hashes. Actual cdecl/WINAPI
thread suite and the closed-original-handle tail test passed. The bounded
never-started and running startup cases both returned0; input normalization
and Product8/8 passed. Process receipts and logs are under build/t485-s23/p64.

The subsequent Win31 desktop gate did not start: its native preflight reports
session3 remote1, private-desktop1, wave-devices0/compatible0, MIDI1. Its required
wave-output capability is absent. This is environment-blocked, not a product
failure or a pass. Preserve environment.txt and targeted.failure; resume only
the unexecuted Win31/Win95 desktop gates after the endpoint returns. No source
change or complete rerun is warranted by that prerequisite failure.

## Final delivery

[Receipt](s23-p64-result.json): cached build0, dual26 hashes, thread lifecycle,
never-started/running startup, input normalization, Product8/8 and both real
Win31-enhanced/Win95 fullscreen roundtrips passed. Original-handle close before
thread tail completion is covered by the changed shutdown fixture. All3086
source hashes reconcile; guest1746 unchanged. No Full rerun claimed.

Completed289/429 unique files:288 in order plus coupled nt_fulsc (file290).
Next cursor is nt_floppy (file289), after which checkpoint290 is due.
Initial points reviewed5627/7321, remaining1694; pending787 (775audit+12audio).
318 initial points restored and2 new resume boundary points yield net-316.
Cumulative reduction4853points/5597lines; global3442/41482.

Final governance initially rejected README encoding after receipt generation
used a locale-default text read. Existing text was restored to UTF-8 and the
build-owned writer now specifies UTF-8. No source or published image changed;
the failed governance log is retained and only governance is rerun.
