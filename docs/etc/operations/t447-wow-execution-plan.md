# T447 WOW32 execution working plan

## Owner-directed transfer closure

T447 is closed by explicit owner direction, not by completion of all rows below.
This plan is now the retained transfer inventory. All active/staged wording
below is historical and superseded by [Current](../../states/CURRENT.md).
The [closure](../../history/m0-t447-transfer-closure.md) assigns the lifecycle
reconstruction to the first candidate and every unfinished WOW32 row to the
second. No earlier S reassignment or closure label drops an unresolved row.

## S4 P4 service-owned Console completion

The owner-approved handoff repair keeps NTSRV as lease/transaction authority,
NTCON as the only presentation restorer, and Run16 as a uniform request client.
Every acquired request scope, including failed setup/task exits, completes via
the existing authenticated service completion call. NTSRV decides whether a
request has no lease, inherits a nested lease, or owns an outer lease; Run16
does not select a root-only restoration path or touch Console resources.

For management close, preparation freezes presentation and restores Console
before Console-close reaches workers. It does not complete the launcher lease.
Worker rundown advances the durable transaction to final NTCON teardown; only
that restoration acknowledgement completes the lease. Repeated preparation
acknowledgements remain preparation. The lifecycle scanner respects the same
transaction and is woken by late preparation/worker-exit events after timeout.
Ordinary request completion parks the frontend through the existing service
route. Final acknowledgement survives frontend rundown on the authenticated
creator record. Internal/external NTMON use identical policy.

Regression covers nested/no-lease completion, failed native results without
false target-completed flags, setup failure, preparation/final separation,
late acknowledgement, worker-close timeout and frozen presentation. All bounded
production lifecycle waits are ten seconds; failure is not reported as a
successful restoration. No guest/mirror change or conhost-private dependency.
The preserved conhost dump is diagnostic evidence only. Coherent13 build,
runtime regression, both publication destinations and review remain delivery
gates; the source change alone is not acceptance.

Owner accepts/closes [standalone Td build hygiene](td-build-hygiene.md) at
aadde21e8 and resumes S4 from delivered P13; test-only P14 adds evidence,
not another runtime release or numeric task.
Old M/T/S build paths below are historical evidence, not retained dependencies:
their necessary conclusions/hashes are recorded before disposal. Resume from
tracked producers using stable worker/wow32 subtrees under
build/.ninja/msvc-x86-release and native profiles under build/.ninja/msvc-x64-release,
following the [single output policy](../../rules/EXECUTION.md#build-cache-and-disposable-lifetime).
This tooling transition neither completes M1--M6 nor supplies runtime acceptance.

The continuing DDE cohort has native prerequisite proof, not product delivery.
The [source audit](../evidence/m0-t447-s4-message-source-audit.md#native-dde-prerequisite-results-and-ansi-execution-boundary)
records real BASE/filter observations and103's actual ANSI bypass. Keep the
three independent wrapper/payload/selector lifetimes.350/351/103 remain staged;
construction, failed transfer, ACK and abort ownership still require the fixed
nine-message and fifteen-caller closure, not speculative universal cleanup.
The first alias proof has61 controls; its complete ACK extension has79,
exposing exactly empty-list and retired-ACK-node baseline failures. Extend
the existing COPYDATA full-filter fixture with14
selector controls and the pre-350 complete original filter as counterfactual;
retain all27 previous controls. Queue18 additionally proves exact Get/Peek
conversion scopes:59 service scenarios pass, not full queue or guest DDE.
Use build/wow-dde-selector-proof, S4 owner20min/100MiB/15min no-progress;
the same budgets cover build/wow-dde-audit for grouped source/document checks.
summarize then sole-tool clean completed evidence. Keep product P22 installed
until one composed product build, full retained gates and coherent13 delivery.

### Resumed S4 external-native message group

After accepted Td/clean3b82e2a51, complete one existing M1--M6 evidence gap:
the native peer in verify-win16-message-probe is a thread inside the worker.
Retain the actual USER16 sender/receiver and existing shared native message
handler, but also build that endpoint as independent I386 and AMD64 processes.
Native USER remains the only cross-process delivery/marshalling authority;
original wumsg/wmsg16/wmdisp32 retain conversion, callback and finalization.
Discovery publishes full external HWND identity; native-call scopes release/
restore execution without enrolling the foreign thread as a WOW task.

| Fixed chain | Original/adapter owner | Group assertion |
| --- | --- | --- |
| Discovery and identity | Original FindWindow/HWND16 conversion; wow_user_discovery and shared view | Separate real PID, full HWND and thread; actual32/64 PE, no worker-local peer substitute. |
| Scalar/nested/reply/text | WU32SendMessage/InSendMessage/ReplyMessage, original callback; native USER | Existing exact four results, nested guest callback, first reply, both string directions and distinct actual native thread. |
| Standard pointer messages | Original MINMAXINFO/WINDOWPOS/COPYDATA converters and native USER capture | Three existing structure families both directions, exact returned fields/results, no raw cross-process custom pointer transport. |
| Normal lifecycle | Original two-task retirement and actual native process/window | Both guest tasks retire once, external window dies and held process returns0; failure remains a failed row. |

Test-only scope: shared endpoint source/runner, explicit CMake fixture targets
and an owned whole-group runner. No production, original mirror, guest or
release changes anticipated. No semantic concession or runtime repair is
inferred from code review. Use the released P13 coherent13, canonical ZIP,
all3 style policies and both native widths, plus unchanged same-worker controls.
Objects/libraries stay in existing .ninja architecture trees; run media/logs
under build/t447-s4-external-native (this group only;60-minute phase,2GiB,
15-minute no-progress budgets). Retain failed evidence, summarize before
disposing through the existing cleanup owner. The established short physical
test-stage helper retains its explicit O:/tmp exception and cleanup identity.
Cross-worker Win16, pending receiver death, SMTO_BLOCK, other M4 families and
the complete M1--M6 reconciliation remain required, not absorbed or waived by
this finite external-native group. Performance remains frozen.
Actual group-r1 now passes all9 cases on released P13, including distinct
Win32/Win64 peer PIDs and normal retirement. The local-substitution negative
is correctly refused. The [source audit](../evidence/m0-t447-s4-message-source-audit.md#resumed-s4-actual-external-native-process-and-bitness-group)
retains exact inputs, counters and unproved boundaries; this is test-only
evidence, not a new runtime repair or S4 closure.

### Cross-worker message and local-task identity group

After clean P14/7185ae4eb, trace the original cross-worker contract as a whole.
wuwind WU32GetWindowTask queries native PID/TID, calls the process-local
ThreadProcID32toPTD list and falls back to gptdShell for a foreign thread.
wkman W32Thread installs that first-thread shell; separate workers may have
identical16-bit task values. PostAppMessage maps a local HTASK to a local
thread, while HWND-based PostMessage/SendMessage can cross native processes.
Do not create a global task-ID registry, return a remote pointer/HTASK or
rewrite this original behavior to satisfy a same-worker test assertion.

Reuse the actual Hook->Run16->BaseCheckVDM separate-WOW request, already
exercised by the idle-workers producer. A test-only native coordinator launched
through run16 submits both authored NE images with CREATE_SEPARATE_WOW_VDM.
It pins actual HWND-derived worker PID/TID/image/creation and process handles,
then releases an explicit sender-ready message. No private broker creation,
new public option, helper in production or original guest change.

Extend only the authored message probe: skip its internal WinExec in this mode,
retain exact basic/nested/reply/post/text/structure/filter/local-thread-post
checks, compare GetWindowTask(foreign) with the original desktop/shell fallback,
and report the acknowledged remote task separately. The verifier correlates
both PID/task pairs, not globally distinct HTASKs. The existing generic-thunk
native peer remains in the sender worker; its real receiver PID is additional
test evidence, not another routing input.

Separate last-app ExitKernel may bypass shared-worker SG_EXIT, as the original
idle-workers ledger already establishes. Require held real worker handles to
signal exit0, dead windows and completed guest reports, not a fabricated task
retirement marker or explicit cleanup. Shared-worker controls keep their
existing exactly-once task-retirement assertions unchanged.

Fixed implementation/verification group: tracked test coordinator, opt-in probe/
native-host/runner and stable CMake fixture targets; all3 style policies with
real two-worker scalar/nested/reply/posted/text/three-structure paths, original
fallback identity, dead HWND failure and normal lifecycle. Retain shared3
controls and exact default NE byte identities. A deliberately shared launch
must fail the two-worker requirement. No runtime/mirror diff is anticipated;
source-proven production gaps, if any, require a registered whole correction
before runtime rebuild/publication. Pending receiver death/SMTO_BLOCK/other
M4 families and full M1--M6 remain separate obligations within S4.
Scratch owner is build/t447-s4-cross-worker, this group only:60-minute phase,
2GiB,15-minute no-progress budgets; retain hashes/conclusions before exact
cleanup, keep stable caches and the existing short-stage exception.

Actual group-r1 passes cross3/shared3 on unchanged P13; the deliberately
shared launch is rejected with worker-not-distinct. This test-only P15
adds no runtime, mirror or guest change. The [cross-worker evidence](../evidence/m0-t447-s4-message-source-audit.md#resumed-s4-cross-worker-message-and-local-task-identity)
records exact process/task/fallback identities and remaining S4 boundaries.

### Pending-send wait and target-destruction group

After P15/30fe976b8, source trace selects one complete M2/M3/M5 boundary:
native USER owns SendMessageTimeout/SMTO_BLOCK and ERRORONEXIT; original
WU32SendMessage/W32Win16WndProcEx own guest send/conversion/callback;
wow_user_native_call_begin/end suspends and restores execution in finally,
with native failure not interpreted as an output payload. Existing native
lifecycle fixtures already cover blocked nested timeout and destruction,
but do not establish actual USER16 callback/guest-handle behavior.

Extend the independently authored full structured message group, not a
production helper. Native peer sends with SMTO_BLOCK into the real guest;
guest synchronously sends back to that peer. The reverse callback must run
only after the blocked native send times out, then the guest continuation
and ordinary message group must complete. A second real receiver-owned
test window destroys itself inside the pending callback; compare ERRORONEXIT
status/result/error with paired native USER controls, not with HWND liveness.
Both native
and guest stale-window queries must reject the destroyed target, and the
surviving tasks must finish their unchanged normal retirement.

Fixed scope: opt-in authored NE/native fixture/runner and CMake targets,
all3 style policies plus the unchanged3 shared controls. A no-SMTO_BLOCK
fixture must fail the ordering assertion. Preserve native result/error
without fabricating an extended error where USER gives none. No runtime,
mirror, guest or semantic change is assumed. If this reveals a production
gap, attribute it to the fixed execution/identity owners before correcting
the whole group. Unrelated M4 allocation/conversion and full reconciliation
remain S4 obligations, not absorbed into this phase. Scratch owner is
build/t447-s4-pending-send,60-minute/2GiB/15-minute no-progress budget;
summarize before sole-owner cleanup and retain stable caches.

Group-r1 passes shared3 and blocked reentry but fails the initial, incorrect
ERRORONEXIT assertion. A source-isolated native control then proves identical
status1/error0/result447A007C with a dead HWND in all32/64 same/cross-process
cases. Native USER can complete this callback successfully despite destruction;
no new runtime semantics or product fix is justified. The final group must
recheck those controls, exact guest result, dead identities and normal tasks.

Final group-r2 passes native4, shared3, pending3 and the no-block negative
on unchanged P13. This test-only P16 adds no runtime/mirror/guest diff; see
the [pending-send evidence](../evidence/m0-t447-s4-message-source-audit.md#pending-send-blocking-and-receiver-window-destruction).
This is window destruction, not pending thread/process death or all M4.

### M4 conversion ownership source group

After P16/370134abb, audit the complete selected conversion closure, including
wmdisp32's19 explicit guest-allocation owners, wmsg16 and delegated control
thunks, wparam/walloc16/wcall16 and existing callback/native-call boundaries.
Do not replace original allocators, parameter maps or conversion algorithms.
Normal callback FALSE still runs the original unthunker; stackfree16 is
intentionally empty because the original callback frame owns stack rollback.
These facts are not proof of escaped-exception/partial-construction cleanup.

One prerequisite needs a concrete native answer before selecting a correction:
WM32GetText and the output-structure converters copy to native lParam after
CallBack16. Modern ReplyMessage can return to the sender earlier. Determine
whether actual USER preserves a receiver capture or exposes the sender's own
buffer for GETTEXT/MINMAXINFO/WINDOWPOS/COPYDATA, with exact pointer identity,
reply/result and sender-owned page protection. This is an independently
authored native32/64 control, not a product helper or an assumed WOW fault.
Do not infer capture lifetime from the existing COPYDATA input-only pass.
No runtime edit or semantic concession is selected until the original caller,
ownership and native evidence compose. Resolve the full group rather than
adding per-message patches or a second resource manager.

Diagnostic scratch owner: build/t447-s4-capture-ownership,60-minute phase,
2GiB and15-minute no-progress budgets; stable compiler caches unchanged.

Native prerequisite now answers the selected question: all8 raw USER32 cases
have distinct receiver captures, with6 actual guarded output writes after
sender-page protection. Original normal output conversion is retained; no
new finalizer, payload manager or semantic relaxation follows. See the
[capture audit](../evidence/m0-t447-s4-message-source-audit.md#m4-native-capture-prerequisite).
This test/research-only P17 does not complete actual Win16 M4, construction
rollback, movement, mapping or exception paths.

Post-P21 source review narrows neither the nineteen-owner inventory nor M4.
Read the full native-output closure, not only the allocator sites: MDIGETACTIVE
and NEXTMENU also write native payloads. Before the whole call-owned resource
repair, extend the existing raw USER capture control with six forms:
MEASUREITEM, NCCALCSIZE rectangle, NCCALCSIZE parameters including lppos,
ASKCBFORMATNAME, MDIGETACTIVE BOOL and NEXTMENU. Preserve the original four
cases/default invocation and run the complete extended ten in both widths.
Observe actual reply/capture identity and post-reply outer/nested writability;
never probe through a protected alias, synthesize a host capture or presume
all standard messages marshal identically. Native observation success is not
production ownership closure. Any new semantic concession still needs approval.
Scratch build/t447-s4-output-contract belongs to S4,60min phase/180min retained,
2GiB/15min no-progress; reuse stable message-probes trees and preserve P21.

The complete prerequisite passes: retained default8 plus extended20, with
24 actual post-reply output writes and two additional nested WINDOWPOS writes.
The independent sender pages are NOACCESS before those writes. All six added
forms have separate writable receiver captures in this observed USER build;
none exposes a protected alias. Output is not already copied to the sender
at early reply. This preserves the adopted modern USER contract, not NT4's
early-copy/ordering guarantee. No runtime or guest source changes follow from
this test/source-only checkpoint; P21 remains the published baseline.
Reproduce with node test/integration/observation/verify-wow-message-capture.mjs --evidence-root
<fresh-build-evidence-root>, as an owned hidden background job. The producer
reuses the existing two strict native Release/MT targets, preserves default
invocation and records host/source/graph/artifact identities. See the
[complete results and finite repair boundary](../evidence/m0-t447-s4-message-source-audit.md#complete-native-output-prerequisite-and-finite-transaction-boundary).

Next production cohort is the existing call-owned conversion transaction,
not additional message features: publish original release keys immediately,
consume them exactly once on normal/failed paths, pair nested MDI and the
independent CBT caller, and restore only a failed caller's callback-stack
cursor/INIT bit. Preserve normal original conversion, output writes, return
translation, allocator/global-lock policy and terminal cleanup admission.
Protocol-owned DDE and M3 idle reconciliation remain distinct S4 owners;
neither is silently freed or declared complete by this cohort. Register the
minimal mirror/adapter exception before production edits, implement the whole
cohort, then run original-body failure/lifecycle and real guest acceptance
plus every-P floors. The native probe is not a substitute for these gates.

The first bounded M3 idle reconciliation item is task registration identity:
`taskman.c::xxxSleepTask` asks whether its selected `pti` is hooked, not
whether any TD in the worker is hooked. The lifecycle adapter therefore maps
the selected task's stable native-thread ID to the exact original `TD` under
`gcsWOW`, and reads only that TD's initialized `hThread/hIdleHook` intent.
It adds no hook registry, guest field or global scheduling policy. The owned
observer remains installed per task because modern public USER cannot express
NT4's registering-process global filter. Native-chain proof and the remaining
BlockWOWIdle/reentry closure remain separate gates; this identity correction
does not close M3 or S4.

The349/101 implementation includes the source-reached delegated heap closure:
fourteen EDIT/ComboBox/ListBox owners and SHAREVIOLATION, not only wmdisp32's
direct producers. CB_GETLBTEXT retains its slot0 copy-count;
completed heap tokens use existing slot1. CREATE/MDICREATE/COPYDATA and temporary
globals retain separately classified scratch contracts. Zero and pair the
previously independent WCD32CommonDialogProc record as well as CBT; putmsg16's
COMMAND/DDE/DROPFILES-only record does not acquire this heap/stack transaction
and remains unchanged. All stack-allocating forward Hook owners are included;
keyboard/shell hooks without such allocations are unchanged. This is one
existing M4 ownership correction, not new control behavior or protocol policy.
P22 scratch build/t447-s4-message-transaction had the S4 owner,180min phase/
240min retained,2GiB and15min no-progress budgets. Its completed outputs are
now removed through the sole cleanup owner after retaining results/hashes;
both valid caches and the original guest remain unchanged.
The legacy DOS verifier additionally requires its28-byte authored G7.COM at
build/M0-T447/S4/transaction-dos: same S4 owner,15min phase/1KiB; that sole
generated-input tree is also removed after actual process quiescence.
The final review also marks native-only and intentionally filtered normal
returns completed; they must not roll back nested callback effects. Preserve
the167-case body/omission-control proof and rerun the sealed affected runtime
floors. WRITE uses the complete supported Userenv logon block, not an allowlist;
the differing inherited-development-environment failures stay unlocated.

ADAPTER-WOW-102 is the finite same-cohort acquisition dependency, not a new
message feature. A pure native control proves local next/parent/owner cycles
can arise from valid interleaved public queries; PID does not provide a USER
snapshot lock. Only that precommit normalization outcome may discard and
reacquire once. Every other failure, identity/lifetime check and the second
acquisition keep the existing strict boundary. No old local snapshot, sleep,
native mutation, generic error retry or persistent state is permitted. Verify
the unchanged P21 algorithm's failure and the whole corrected caller against
the same native interleavings, entry error preservation, terminal second race
and non-race/commit failure before rebuilding. Actual earlier Shell/error13
attribution remains separate; normal real six-policy Shell floors must pass.

P22 now delivers349/101/102 after the complete sealed final-r2 acceptance and
both-target13/installed validation. The new source-only native capture
counterfactual is reproducible through verify-wow-native-chain-capture.ps1
(-Reacquire for21 transactions); the actual conversion fault entrypoint is
verify-win16-message-probe.ps1 with Construction/StructuredPayloads/
ThreadClientView and its diagnostic manifest/phase. Normal product images
never contain diagnostic substitution. The [bounded delivery evidence](../evidence/m0-t447-s4-message-source-audit.md#p22-bounded-conversion-ownership-delivery)
retains all failed controls and proof levels. Protocol-owned DDE Advise/
Execute and the remaining packet transfers, M3 BlockWOWIdle pairing and the
full M1--M6 reconciliation stay in S4, together with the unlocated historical
Shell/error13 boundary. WRITE editing/save/normal exit is not claimed. S5/S6
and Queue remain unchanged; this is not S4 or T447 closure.

The [post-P22 DDE source ledger](../evidence/m0-t447-s4-message-source-audit.md#post-p22-dde-ownership-source-ledger)
freezes this existing protocol cohort: all nine message entries, packed
lParam, aliased payload/indirect objects and call-local conversion selectors.
Reconcile construction, native transfer, ACK, both global-free directions and
abnormal unwind together. Preserve original protocol/format algorithms; no
generic call-finally free of transferred packets, second ownership registry,
guest edit or broad DDEML feature admission. The ledger distinguishes source
defects, observed BASE callback control flow and unproved guest retirement.

Registered350 now drafts caller-selector restoration in both filter
directions, GetMessage/PeekMessage conversion and PostMessage/SendMessage.
Keep original conversion/callback phase choices; an outer finally restores
the actual entry value even when conversion or its cleanup fails. Do not
publish or use a small selector-only build as DDE closure. The remaining
packet/alias/indirect-object acquisition and transfer work must compose
before the grouped construction/failure/reentry/runtime gates. Guest source
trace additionally proves SetDdeHandleFlag's normal return is zero: observe
CallBack16's completion separately, never treat the return payload as success.

Registered353 keeps the original `DDEInitiateList` as the sole persistent
authority, but records whether each existing conversion invocation actually
published its own INITIATE node. Synchronous normal/recovery completion removes
only that published node; queued transfer retains the original node lifetime.
Thus an allocation-failed nested same-key conversion cannot remove its outer
node. This is not a replacement list, packet finalizer, queue/post failure
policy, guest edit or DDE protocol change; the remaining construction and
transfer cohort still composes before any DDE delivery.

The classic-DDE construction group is fixed by ownership direction,
not by individual allocation calls: native-to-guest packet conversion,
guest-to-native POSTMESSAGE conversion, existing-alias reuse, and the
EXECUTE duplicate-handle workaround.  DIB/metafile inner aliases are nested
subtransactions, not ordinary packets.  Preserve original HDDE publication
before the guest arena mark so reentrant free lookup continues to work; use
the public `CallBack16` BOOL only for a pre-entry admission refusal, never the
guest callback's zero VP result.  Every new-pair failure releases only its own
new target object, preserves the borrowed source half and leaves the existing
packed-wrapper/delivery owner intact.  DDEML's independent `-1` endpoint
callers remain an explicitly separate package.  This complete family, with
350--353 and existing ACK/free consumers, is one single build/test unit.
DIV-354 now implements it with a bounded call-local acquisition record rather
than another global registry: outer packet and DIB/metafile aliases roll back
only their newly created target side on construction/packing failure, and the
guest metafile scalar is captured before the mark callback can reenter.  The
nested WOW32 build and exact alias control are complete.  The grouped actual
classic `WM_DDE_EXECUTE` -> original alias -> Win16 ACK -> original reverse
packing -> deferred guest/native free lifecycle also passes; it does not cover
the other DDE packet families, their allocation failures, or full S4 delivery.

351 adds the same missing-head guard already used by neighbouring original
CopyDataDeleteNode, without replacing HDDE or changing successful list/free
policy.352 captures ACK's metadata before callbacks can retire the original
node, not a second alias registry. verify-wow-dde-alias.ps1 now selects12
complete original alias/arena/free/ACK bodies with original HDDE/DDEINFO/flags.
Its82 service controls pass; immutable7835ba25e fails exactly empty-delete,
rejected-mark-publication and retired-ACK-node cases. This cannot stand in for packet/transport, guest or
full abnormal-unwind proof. Disposable evidence children include
build/wow-dde-alias-proof and build/wow-dde-ack-proof, S4 owner,
20min/100MiB/15min no-progress, no per-task Ninja/CMake tree or cache clear.

The independently authored x86 wow_dde_native_contract prerequisite passes
in the stable native-probe graph, without a product or guest build.
Actual USER32 FreeDDElParam imports GlobalFree through api-ms-win-core-heap-
l2-1-0, not directly from the previously inspected KERNEL32 export. Resolve
that API set in an owned native32 process: KERNEL32 observes/vetoes, API-set
KERNELBASE and all four packed forms bypass it. Original packed-wrapper bypass
is intentional, not proof of a payload defect. Thread-local filter controls
show TRUE can accompany free or no free while the caller's MSG is unchanged.
Do not guess ownership from the BOOL or a stale numeric pointer.
This source-led native prerequisite is not a partial product build or proof
of guest/transport restoration. No hidden carrier window, injection, host
patch, user interaction or guest edit is needed. The process registers its
own observer and clears it before exit. Scratch build/wow-dde-native-contract
belongs to S4,20min/20MiB/10min no-progress; only the existing stable x86
Ninja/CMake cache compiles the native-only target. Product13 is not rebuilt
or republished for this prerequisite.

### M4 original construction and owned-release correction group

After P19,347/098 is the finite parameter-map group, not just a CB_DIR guard:
the original wparam table/cache/alias algorithm stays; make NULL and failed
existing-node refresh transactional, and pair three producers with their
three normal/abnormal release paths. Original WM32SetText/WM32CBDir keep
conversion/heap/DS-stack policy. Existing call scratch records acquisition,
not a parallel table; only these input-only unthunkers join existing finally
owners. WU32SetWindowText captures its guest key before the native call and
uses local finally. No generic output copyback-on-abort, guest edit, new ABI,
lock, generation manager, Hook or helper window. The source audit's complete
matrix owns exact states/caller closure, tests and limits. Mirror347 budget180
executable added/removed lines across seven named originals; adapter098 only
extends the existing finalizer. Finish the whole group and exact-body/actual
witnesses before one build cohort. Scratch build/t447-s4-parameter-map owns
60min build/180min retained,2GiB/15min no-progress; stable caches are reused.
P20 completes the whole group,54 exact-source scenarios, actual6, all retained
and installed13 gates; the indexed audit retains failures and exact hashes.
S4 does not close on this group: original-frame and protocol/output cohorts
remain. Dispose only this owned scratch and G7 fixture after archived evidence
and joined jobs; preserve both valid caches and the coherent release.

The post-P20 frame audit is one existing M3/M4 dependency cohort, not a new
performance or CPU-instruction task. Its source closure is W32Dispatch/filter,
CallBack16 preparation/live/returned states, stackalloc16/SignalProc, original
CCPU simulate/unsimulate TLS, existing execution/borrow scopes and terminal
session escape. The indexed audit establishes three coupled obligations:
preserve original exception disposition on the actual returning API frame,
remove only a discarded simulator jump-frame level, and restore only the
appropriate original continuation without rolling back shared machine state.
Do not implement a pointer-only finally, copy private TLS layouts into an
adapter, restore full c_getCpuState, or use AbnormalTermination alone as proof
of a recoverable guest exception. Close the continuation-phase design and
whole-group witnesses before changing/building the runtime. P20's installed
13, guest and caches stay unchanged during this source investigation.

348/099 now admits the complete repair after that audit. Use one call-local
control tuple (CS/IP, PE/VM/CPL), refresh selectors through existing original
CCPU interfaces on abort and preserve all current global/guest state. The
original dispatcher entry identifies the handled API return; temporarily bind
it only for the unchanged W32Exception filter, never for CONTINUE_EXECUTION.
The original callback owns cursor/INIT rollback without erasing SignalProc's
teardown transition. Original ntthread removes only the exact abandoned top
simulation frame; original c_xtrn closes its own interface-active guard. No
snapshot rollback, copied private jump-buffer layout or new state manager.
The existing active-worker query prevents restoration after terminal escape.
Source/tests for every phase, all dispositions, original FE/CPU restart,
selector failure, preserved shared changes and actual guest recovery/retirement
must be implemented before the whole affected build. Scratch owner is
build/t447-s4-callback-abort,60min build/180min retained,2GiB/15min no-progress;
stable caches stay reused and P20 remains installed until full acceptance.

The real Preparation/Close counterexample closes the same-cohort native-error
dependency before another build.100 binds exactly the three WOWSysErrorBox WOW
consumers to a wrapper in the existing thunk scope owner. Reuse blocking native
begin/end and original response/error policy; no new scheduler, hidden object,
timer or task-lock override. Worker presentation/DOS callers stay unchanged.
Capture original CallBack16 control/cursor state before its first resolver:
error UI can run other tasks before even a preparation-fault unwind. Extend
first-resolver/reserved cases and actual wrapper normal/throw/rejected-entry
pairing before fresh guest Close/Ignore/style and retained normal floors.
Raw CCPU evidence is reusable only with exact unchanged inputs; frame/filter/
wrapper proofs must be refreshed. Retain all failed observations. No release
or S4 closure follows from diagnosis or supplementary proof alone.

The final DOS gate retains its legacy fixture-path contract. Its independent
G7 input uses disposable build/M0-T447/S4/callback-abort-command solely for
the existing verifier's authored COM bytes, not a Ninja/CMake tree or cache.
S4 owns this extra temporary root under the same180min/2GiB/15min no-progress
budget; remove it with the main callback-abort scratch after archived hashes
and joined jobs. Do not weaken the path/provenance gate or allocate another
compiler tree to satisfy it. The first missing-fixture preflight failed before
any DOS launch and stays failed; rerun only the prerequisite-correct DOS group.

P21 completes348/099/100's fixed cohort, r9 old/current/source/CCPU proof,
actual resolver12 and old Shell6, all retained floors, and installed13/style/
logon3 verification. Record failed preflights and actual coverage limits in
the audit; preserve guest ZIP and performance. Output-copyback/protocol
ownership and exact M1--M6 reconciliation remain S4; S5/S6 stay unadmitted.

The post-P18 source sweep fixes the next finite cohort346 before another
build: all five reverse/native-buffer acquisition branches in wmsgem's
EM_REPLACESEL/EM_SETTABSTOPS, wmsglb's LB_GETSELITEMS/LB_SETTABSTOPS and
wmsg16's WM_WINHELP. Reject a missing buffer through existing FALSE and
fThunkSucceeded; preserve zero/negative-count behavior, inline/heap selection,
normal data/result conversion and original free operations. Both tab-array
release predicates must match their
signed constructor predicate, avoiding free of an unacquired guest token.
No universal unthunker-on-exception or new resource manager. Register20-line mirror budget
and two newly differing original files; retain guest and installed P18.
Exact selected-source slices must fail independently on all five old
acquisition failures, then pass normal/zero/inline/heap, unchanged inputs,
no native call on failed conversion and one original release. Extend actual
control witness for tabs/selection as well as existing replacement text;
the WinHelp real boundary already has a distinct admitted private-message
witness. Group implementation/tests before compile, followed by complete
retained floors and coherent13 publication. Scratch
build/t447-s4-reverse-construction is owned by this group with60-minute build
and180-minute full-retained ceilings,2GiB and15-minute no-progress budgets,
then sole-owner disposal. This is
part of M4, not a closure of19 forward owners or protocol/exception paths.

Its new real tab/reset witness exposes ListBox retirement, before broad
regressions/publication. Source identifies LBSetTabStops' inverted BOOL free
test under the actual original HeapFree macro, not a reason to weaken the
witness. Add OPENNT-HOST-125 as the required paired control-storage dependency:
one predicate in lboxrare.c,6-line budget. Sweep every selected UserLocalFree
result consumer: edmlrare.c already handles BOOL correctly and stays unchanged.
Prove old success/reset and failed-free counterexamples, current preserved
allocation/failed-free/repeated-reset/destruction behavior, then rebuild this
whole group. Earlier candidate and failed runs remain sealed/unpublished;
new native storage dependency cannot inherit their acceptance. No guest change.

P19 delivers this bounded346/125 group after21 exact-source scenarios,
old13 failed assertions, actual control/construction6, full retained floors,
coherent13 and installed checks. Runtime original diff is16 added/3 removed
lines including comments in four files; no new authored runtime or guest diff.
Three formerly exact selected files become registered differences (180/98).
WRITE's inherited-environment failure and one unexplained Win16 initialization
dialog remain failed records; declared P18/candidate controls and final ordinary
three-policy startup pass do not claim those failures repaired. The indexed
S4 source audit owns exact run identities and limits. Remaining zero-token
CB_DIR map ownership and callback/abort/frame rows stay in the existing M4
inventory, not absorbed into this frozen delivery or transferred out of S4.

The delivery's sole cleanup tool falsely rejects an unchanged directory:
enumerated timestamp639280238769757164 versus direct639280238769834470,
with identical membership digest and no writer. Its bounded dependency fix
refreshes enumeration metadata before the existing link/Git/membership/hash
checks. No tolerance, bypass, policy/ABI/runtime change or second cleaner.
Use existing Test-BuildHygiene -CleanupOnly, owned build/td-build-audit with
300s/64MiB ceilings, then remove all disposable outputs via the same tool.

After58fa75e55, the19-owner/reverse-thunk sweep identifies five finite source
defects, to correct together as MVDM-HOST-DIV-345 (not a new scheduler or
generic finalization engine):

| Source entry | Defect and smallest original-shaped correction |
| --- | --- |
| WM32GetText | malloc16 may return0; GETVDMPTR/RtlFillMemory still precede the failure return. Reject before touching the absent buffer, retaining all original copyback quirks. |
| WM32Create -> WM32MDICreate | Ignore nested FALSE and continue with failed/freed partial operands. Branch to the existing outer Error cleanup instead. |
| WM32MDICreate/Create release | Class identity is captured, but title and nested structure identity are reread from mutable guest fields. Capture both in existing call scratch; two appended DWORDs carry them through outer CREATE. Release must not depend on a still-live/currently styled WND. No guest/public ABI changes. |
| ThunkWMMsg16 text/map | AddParamMap allocation failure replaces a valid flat string with0; NULL input also creates an unusable map entry. Skip NULL registration and retain the flat lease on optional-map failure; original GetParam16 miss and DeleteParamMap miss/free paths supply the fallback. Do not build another map or silently clear text. |
| WM32WinHelp | GlobalAllocLock16 only assigns its handle output on success; local handle is uninitialized on failure. Initialize0, preserving the original zero-handle behavior rather than inventing a new protocol failure. |

Retain original allocators/map/cache/unthunkers. The extra host-private scratch
is at the end of WM32MSGPARAMEX; audit all consumers and retain prior offsets.
Budget60 executable added/removed mirror lines, only wmdisp32.c/.h/wmsg16.c;
register exact baseline hashes and source provenance before editing. Existing
normal source-defined clipboard/DDE ownership and failure behavior is not
replaced by blanket cleanup or a guessed protocol policy. Their transfer/
asynchronous and escaped-exception obligations remain in the complete M4
inventory, not falsely passed by this five-defect cohort.

Before building, finish the whole correction and exact-original-body fixture:
allocation stages, nested construction rollback, mutated-title non-owned
survival, optional-map fallback, no map entry/release leak and WinHelp failure
handle. Prove the old bodies fail the relevant negatives. Then once grouped,
build the affected production closure and run the retained source/native/
actual-guest/application/DOS/publication gates, including real MDI/text paths,
coherent13 hashes to both destinations and reviewed commit/push. No original
guest rebuild or new semantic concession. Scratch owner is
build/t447-s4-message-construction (60-minute phase/2GiB/15-minute no-progress);
use stable .ninja caches, summarize before sole-owner disposal.

The first complete345 regression fails common-dialog-Win16 in its first
round: error0102, DestroyWindow AX1, following local USER16 IsWindow AX1.
Native21/original30 and the other11 S3 rows pass; no publication follows.
This is not attributed to345 or equated with historical0102 by signature.
Within the existing M5 identity/lifetime obligation, distinguish: wrong
native destruction target; copied slot/cache not withdrawn; legitimate
same-low16 identity reuse; or guest register/projection inconsistency.
Use a separately linked unpublished diagnostic with only two copied project
sources. It records completed DestroyWindow's raw/full target/result in TLS,
then observes only the already-failed CDL2 file-write boundary (metadata,
current identity/native liveness, callback pair and owner/class). No USER
queries or I/O before the guest decision, guest edits, original mirror
changes, new identity owner or runtime workaround. Validate placement with
an independently authored D001 negative copy, then one bounded unchanged
source-defined control cohort; no pass-by-repetition or inferred cause.
Retain strict assertions and all failed/interrupted outcomes. Publication
stays blocked pending attribution/disposition and the full retained gates.

The one contextual diagnostic captures0102: old0FBC0E90 is dead; the committed
slot is live0FBD0E90, class CicLoaderWndClass in the same worker, with empty
callback cache. This is proved low16 reuse, not failed native destruction or
stale publication. Original USER16 passes a signed16 HWND; original
rtl/wow.c HMValidateHandleNoRip accepts zero/FFFF high words and validates the
current slot. Therefore IsWindow(0E90) may correctly recognize the replacement.
Do not change product identity/lifetime, suppress native IME windows or guest
code to satisfy the overstrong test. Historical0102 without these observations
remains unattributed; this finding does not retrospectively erase its risk.

Correct the authored acceptance as one group: capture the exact native full
dialog identity before each original DestroyWindow; retain actual guest
IsWindow and its raw AX; require the captured native identity dead afterward.
A guest TRUE is accepted only with a proved different live full generation
sharing the low16 value. Use an independently authored GenericThunk test DLL,
public native enumeration, paired native records and same-thread/process
checks, not product diagnostic state or a runtime registry. Keep16 complete
rounds, all original hooks/resource/normal task-retirement assertions and the
last live-dialog exit case. Omitted destruction and wrong identity must fail
the native reference control. Build test-only DLL/control once in stable
.ninja; then fresh whole S3 acceptance and all remaining frozen-package gates.

P18 completes this bounded group:36 exact-body cases, actual construction3,
native21/original30, fresh S3 twelve groups, message18, application/DOS/logon
floors and external9/cross6/pending6 pass. Coherent13 and installed style/logon
pass at both release destinations; exact source/artifact/failure evidence is
in the S4 source audit's P18 section. This does not close the19-owner inventory,
reverse conversion, exceptional unwind, DDE/clipboard transfer or the complete
M1--M6 reconciliation. Those remain S4, not transferred to S5/S6. No new
semantic waiver, guest change or performance experiment follows from delivery.
This strengthens identity proof, not an approved runtime semantic concession.

## Admission and boundaries

The owner's clarified WINMINE report concerns active cell latency, not failed
startup. Within S4's existing shared-view/native-return boundary, the finite
080 copied-read group has diagnostic priority. The source-complete079/343
extension group joins its acceptance composition because formal fixtures
refresh all provider dependencies; do not mix its definition seam with an
old graph lacking the facade.080 reuses original CCPU linear RAM access under existing
domain/borrow lifetime, retaining all freshness/commit timing and failure
contracts. Build the complete worker read closure once, verify real CCPU
borrow/graph/retirement and the ordinary/private input comparison, then run
the retained every-P/runtime/publication gates before delivery. A source or
performance improvement alone neither closes S4 nor drops its six fixed
message groups, S5, S6, or M1--M6.081 extends this same closure to existing
field writes/reference reads, retaining original CCPU write access/diagnostic
fallback and untouched private fields.082 applies the existing approved
route-E external observation boundary rather than resampling every foreign
window after each operation: required local state, cold/new identities,
explicit roots and typed payloads still capture synchronously; full-identity
death withdrawal and structural commit remain. No timer, second cache or new
semantic concession. Their complete CCPU lifetime and paired input groups
precede the retained every-P gates. See the
[quantified source audit](../evidence/m0-t447-s4-message-source-audit.md#clarified-owner-symptom-active-input-latency).

P3 completes this079/080/081/082 batch and the full retained delivery gates:
fresh native20/original30,12 S3 guest cases,6 actual default/extension message
cases, all3-policy application frontiers, DOS17/17, modal3 and logon3, coherent
publication and installed verification. Paired ordinary input median improves
299.871ms to131.725ms; do not call residual stutter solved or infer physical
mouse latency. Exact identities and retained failed probes are in that audit.
The read-only empty-EMS-alias translation lead is not implemented or a reason
to expand the frozen delivery. Continuing performance work must begin from
this coherent baseline without losing the six S4 groups or subsequent S.

After that P3 freeze,083 is admitted as the next bounded performance group:
return the inevitable negative when the authoritative physical-alias list is
empty, without its redundant per-access session fence. Nonempty owner/range/
mapping validation and existing concurrency rules remain unchanged. Exact
P3 input-period observation sees the list empty; service matrices, original
SAS/external-memory and real EMS map/remap/unmap/move/free controls are required
alongside copied-window lifetime, paired gameplay timing and every-P gates.
The independent EMS probe uses the existing test PIF producer, not installed
config changes or SUBST. A local microbenchmark is not a whole-UI speed claim;
P3 remains installed until the complete next delivery passes. No S4 group,
individual-task termination or whole-T reconciliation is removed.

083's every-P gate now exposes the pre-existing task-init/input-membership
defect named in the integrated repair table below: native-nested heap
corruption reproduces on sealed P3 and candidate fixtures. The failure frame
is destroy_queue; shared pqAttach can outlive its task-embedded backing, while
the current facade executes RecalcThreadAttachment without original queue
commit/reference retirement. Treat that complete initialization/grouping/
rollback/retirement group as a blocking S4 foundation, not an S5 transfer or
a performance waiver. Source/design its full finite closure before another
runtime batch; owned-view traversal optimization waits. P3 remains installed
until the subsequent complete P4 delivery below.

084 implements that complete source-defined closure: original AddAttachment/
Recalc2 compute membership using call-local labels, native USER owns input,
and task capabilities plus owned pair increments retire before carriers free.
No retained fake Q or second native queue authority remains. The composed
build-r2, native services, whole input-lifetime-acceptance-r1 and delivery-r1
all pass; P4's coherent13 is installed/hash-verified in both destinations.
The repeat diagnostic retains old-baseline3/8 failures and candidate8/8 passes;
it does not turn its overall exit1 into a pass. Paired performance is flat,
not the owner's requested final stutter solution. The next performance lead
is source review of copied-window traversal/repeated metadata searches, after
this safe baseline is reviewed and committed. No six-group/S5/S6 scope drops.
That handoff is now clean main/origin7dd8fa32b.085 selects only the existing
owned-view copy traversal: borrow metadata is reused, current published
generations are enumerated through the existing lifetime list and sorted to
the same slot order; table-derived required capacity and cold desktop remain.
No persistent index, new state authority, lower freshness or guest/mirror edit.
Whole CCPU lifecycle plus paired timing and retained release gates are required;
an asymptotic improvement alone is not the owner's requested UI improvement.
085's full composed build, paired six-case performance/EMS controls, P4/P5
eight-repeat native lifetimes, complete runtime acceptance and coherent13
publication/installed verification now pass (window-copy-acceptance-r2 and
delivery-r1 exit0). Paired medians are flat, ordinary small-sample p95 worse;
this does not solve stutter. Source-defined class reachability/temporary-table
closure is the next lead after reviewed P5 handoff, not an edit to its frozen
candidate. No original guest/mirror change or S4/S5/S6 scope reduction.
P5 is clean reviewed main/origin7c78d3019.086 now admits that complete physical
class-reachability closure: all WND records including prepared/retired pins,
separate desktop and published-only unregister refusal; shrink the temporary
array and remove duplicate scans, never add a parallel counter or cache.
Original logical association counts and native registration remain untouched.
Compile/test the whole group before further source selection, retaining every
normal/negative/lifetime and complete release gate. Existing paired flag timing
is not physical-input or left-button reveal latency evidence.
086 delivery is currently refused: corrected native20 passes, but actual
common-dialog-Win16 reports DestroyWindow TRUE followed by local IsWindow TRUE.
Resolve its full native identity/copied-slot/guest validation chain as an M5
foundation obligation, not an S3 transfer or a risk waiver. Diagnostic-only
copied project bindings may add passive identity traces in an isolated WOW32
build; original and production source/guest remain untouched. Both full replay
assertions and failed evidence remain. No performance successor mutation yet.
Broad and narrow logging did not reproduce the failed row; that is not a
repair. The now-validated failure-only report observer leaves ordinary native
edges unlogged and records the failed guest result before its normal write
thunk borrow. One source-owner S3-floor-prelude diagnostic replay retains all
assertions and process/input identities. It cannot authorize publication or
reduce M1--M6; see the source audit's failure-only boundary evidence.
The source-led follow-up now admits087/124 as the complete per-thread guest
client-view restoration at original execution acquire/release, covering
InitTask, yields, callback/native returns and retirement. This is M3/M5 work
within S4, not a new feature, S5 deferral or attribution of0102. The pending
P6 class source remains unchanged; rebuild/verify the complete composed group
before any delivery. Preserve every previously failed row and guest assertion.

The complete087 group is now source/CCPU/actual-two-task proved; its current
normal release contracts reconcile-r5 pass with exact unchanged runtime,
source and fixture provenance. Observer corrections retain original deadlines
and negative controls: native exit wait ownership, logon token lifetime and
deterministic SOL nonempty-waste reset instead of unpromised random-board
inequality. Old failed aggregates stay failed; the historical1100ms SOL row
and0102 common-dialog cause are not inferred repaired. This supersedes the
earlier diagnostic-only delivery hold for the current source-complete partial
correctness baseline, not the original guest assertions, M5 source obligation
or existing recorded risk. No new semantic concession or S4/S5/S6 scope drop.
Quality and coherent13 publication/installed checks now pass in
client-context-delivery-r2; reviewed commit/push remain required before handoff.
Timing remains flat, not the requested final stutter solution. After clean
reviewed P6 handoff, continue the finite private-known-record transaction group
already source-designed in the audit, without a new cache, lower freshness,
guest change or loss of full normal/negative/lifetime gates. Historical0102
and incomplete M1--M6/S5/S6 remain explicit, not moved or declared repaired.

After verified clean main/origin d347d0594,088 is admitted as that complete
known-record transaction group. Seal P6 source/image/MAP/import/coherent13,
retain safe public input lookup and exact slot generations, use one existing
row-index scratch and call-local record associations, acquire actual pins
before cleanup ownership, return the constructor's known record and consume
that pin in commit/release. No list reorder, persistent index/counter, guest,
mirror or wire change. Preserve absent-record cold acquisition, overflow,
invalid/cycle/full-identity errors, normal/failed physical retirement, class
reachability and LastError. Whole grouped acceptance precedes delivery; a
source asymptotic improvement is not proof of visible stutter improvement.

088 now delivers bounded S4 P7: known-record-verify-r2, complete fresh
foundations/product/message/modal/logon and thread-extension policies pass;
known-record-delivery-r1 publishes coherent13 to both required destinations,
then passes both-width style and installed-logon checks. Only NTVDM changes;
WOW32 and the other eleven images retain P6 bytes. Ordinary paired median
61.7765/61.574ms remains flat, not a resolved stutter claim. Class-vector
sorting is not admitted: fresh sampled CLS allocation is per observation,
so fewer class records cannot be assumed. Source-audit actual ownership and
cost before the next finite optimization; full M1--M6/S5/S6 remains required.

P8 diagnostic-only attribution over exact P7 now passes page-cost-profile-r1,
stable native counter summary and independent positive/five-negative observer
controls. Original bodies are reversible copies, production outputs/libraries
and deployed13 remain unchanged. In the normal320-window bracket, copy costs
314ms versus class collection44ms; both are inclusive, graph236ms may overlap.
Source accounts for99 menu refreshes using full copied descriptors only to
consume HWND/PID/style. The next bounded candidate is a distinct typed menu
projection at that existing refresh boundary, not lowered freshness, new menu
behavior or permanent state. Design/verify its full-generation/current-record,
cold-desktop/order/capacity/error/retirement contract before implementation.
Full M1--M6 and S5/S6 are unchanged; this is not a runtime release or closure.

After clean P8 3aa4ff054,089 admits that single transfer group in S4: one
typed window-menu row (full HWND/style/PID), common existing live-generation
enumeration with unchanged full-view behavior and ordered sizing/copy errors,
private worker export and the existing WOW menu consumer. No menu algorithm,
refresh point, local/external policy, native call, cache or guest/mirror edit.
Seal P7 source/images/MAP/imports before the stable dependency-selected build;
verify cold desktop, complete subset equivalence, capacity/invalid arguments,
retired pin exclusion/full generation reuse, real menu/native/guest lifecycle,
paired timing and complete coherent13 publication/installed gates. No P9 or
UI speedup is claimed by admission.

089 composed checks pass but full hook-Win16 fails (native error126); exact
P7 controls and independent native DLLs also fail. Publication is held, fixed
performance controls refuse the failed prerequisite.090 is the finite S4
native-resource binding repair: documented NULL module only for verified
same-process target and callback/supplied module equal to our owned provider;
all global/foreign/unknown or mismatched inputs forward unchanged. Original
Hook algorithms/stubs/order/retirement and native LastError remain. No guest,
mirror, hidden window, filename special case or retry-on-error. Seal089 before
the entire new group, real Hook3-policy and complete release gates; no claim
of the modern private32-slot table being proved or historical failures fixed.

090 source/native24 controls, actual original Hook3 and composed lifecycle
checks pass. Local-hook-verify-r1 completes fixed ABBA, full fresh runtime
floors, thread extensions and quality; local-hook-delivery-r1 publishes
coherent13 to both destinations and passes deployed style/installed logon3.
ABBA shows no consistent candidate regression, but not causal speedup or
physical-stutter closure; its pixel witness includes20ms polling. Retain the
earlier failed089 runs. Bounded P9 source/assets and reviewed main/origin
delivery preserve the complete remaining M1--M6, S5 and S6 obligations.

After clean P9 2a01c0e5b, the next finite diagnostic resolves the source-proved
observer blind spot before another runtime optimization: opt-in QPC brackets
around existing BitBlt/GdiFlush/Sleep and posting calls, plus native API/error
unit controls and an independent native-window reference. Default12-toggle
acceptance,20ms polling and all product/guest images remain unchanged. Seal
P9 image/MAP/source identities; retain raw per-operation counts/durations and
all failures. Do not subtract overlapping native capture time as guest CPU
cost, equate posted messages to physical input, or close M1--M6 from this
diagnostic. No production/mirror/guest edit or new semantic boundary is admitted.

Observer-cost-r2 completes its60-operation actual/native matrix and leaf unit
controls; r1's native-readiness failure remains failed, with corrected owned
visibility/startup evidence in the source audit. Both native and P9 ordinary
medians are roughly30ms with roughly28ms observer sleep. This rules out using
that floor as guest execution time, not the reported physical stutter. Complete
the default noninstrumented protocol and final diagnostic-only delivery first;
observer-cost-final-r1 now passes that default three-environment protocol and
quality without instrumentation leakage. Retain exact P9 release bytes.
The next source-designed attribution uses
test-only callback entry/return timestamps, not runtime waits or busy polling.

Clean P10 196cd5260 now admits that finite diagnostic only: mechanically
rename wow_window_dispatch_immutable in a copy of its owned translation unit,
prove exact reversal, add a bounded append-only native timestamp record and
transparent finally wrapper, and relink only an isolated WOW32 copy. Native
receive/task/borrow/publication/converter bodies remain unchanged. Test nested,
rejected/exceptional/nontracked calls, result/LastError, overflow and invalid/
incomplete/read-only record identities before actual gameplay. Seal P9 and
all compile/link inputs. Use unchanged posted twelve-toggle/20ms observers,
read complete records after the input interval, validate exact HWND/thread/
down-up identity, and correlate QPC with a one-tick cross-thread uncertainty.
Retain negative observation-after-return intervals if painting precedes return;
inclusive callback time is not exclusive CPU time. No private USER decoder,
new production registry, guest/mirror change, runtime wait change or S4 waiver.

The fixed diagnostic workload adds three timed left-button reveals, resetting
with the existing F2 protocol outside each interval, alongside the original
twelve right-button flag cycles. Both P9 and diagnostic copies run this same
opt-in test workload; ordinary acceptance defaults remain unchanged. This
avoids treating cheap flag changes as proof of the owner's left-click symptom.
Require all30 actual callback identities,15 corresponding timed pairs, exact
normal retirement and initial-board restoration; no guest memory modification.

First callback-cost-r1 proves the whole callback interval includes substantial
ordinary/private differences and may finish after observed pixels. Seal its
test sources before extending the same diagnostic group. Version2 adds TLS-
scoped phase marks around only the existing guest DispatchClientMessage call,
with exact reversible marker removal; original statements remain. Mask and
restore the diagnostic slot across all nested entries, including untracked
messages. Require one completed dispatch per accepted actual input before
partitioning pre/dispatch/post; reject ambiguous phase counts or ordering.

Callback-cost-r2 now passes its complete90-callback/45-pair actual matrix,
recorder/reader controls and parser15-positive/ten-negative cases. Ordinary
mouse-up dispatch medians roughly15--17ms include original work AND native
adaptation; final cleanup is sub-ms, so it is not the dominant callback tail.
Source finds published lookups whose results are discarded for already pinned
prepared graph identities. The source audit fixes the successor design and
scope; do not implement it until the P11 diagnostic is sealed/clean-delivered.
Complete the unchanged default observer protocol and final quality first.
No production image, original statement, mirror or guest change is delivered.

Callback-cost-final-r1 passes the unchanged default three-environment observer
and quality, with no diagnostic leakage and exact current/r1-sealed inputs.
The source/tests and final delivery review form diagnostic P11; installed
runtime stays P9 and all full-goal obligations remain. The prepared-graph
resolution repair above is the next finite source group, not yet implemented.

After clean main/origin ad7da140e,091 admits that complete prepared-identity
resolution group inside S4. Only the existing page-domain selection expression
changes: staged full-identity matches use their already acquired backing;
unstaged/legacy operands keep the original lookup. No private export, wire,
guest/mirror, scheduler, freshness or new state. Add exact full-view link
readback after the existing prepared commit; retain legacy link/generation
checks,32 partial rollbacks, retirement/reuse and seven terminal negatives.
Seal P9 source/images/MAP/imports and the baseline provider link inputs before
editing. Reuse stable dependency-selected Ninja roots. Private diagnostic
image-root selection may consume only a coherent hash-manifested build/release
set, with the corresponding parent import library; deployed images must stay
unchanged throughout measurement. Fixed P9/candidate/candidate/P9 callback
comparisons include original uninstrumented workloads plus the reversible
phase observer; preserve signed timing and all failures, no speedup-by-exit0.
Then require the full every-P/runtime/installed13 publication gates and
reviewed main/origin delivery. No S4/M1--M6/S5/S6 scope reduction follows.

091's complete gate now fails common-dialog-All0102 and refuses publication;
the source audit preserves all results and the bounded non-reproducing control.
No identical retry loop or speculative cache/destroy-bit repair is admitted.
Within the existing S4 M4 inventory, implement one complete independently
authored structure-witness group: MINMAXINFO, WINDOWPOS and COPYDATA through
original converters in Win16-to-Win16 and both native directions, nested
stack-backed conversion/copyback and normal retirement under all3 policies.
Use the existing two-task/native peer protocol behind an opt-in test switch;
default reports and assertions stay unchanged. No product ABI, production,
mirror or original guest edit. Source proves stackfree16 is an empty macro:
CallBack16's original frame restoration owns that temporary stack lifetime,
not a new allocator registry. COPYDATA uses its original independent provenance
nodes/GlobalAllocLock16/free_w paths. This group does not close movement,
early-reply/timeout/exception, cross-worker or full M4 obligations, and cannot
override the failed091 publication gate. Implement the whole witness before
one grouped background validation; preserve any exposed gap as a real failure.

message-structures-r1 now passes all six oldP9/candidate three-policy combined
groups and both default controls. Review-r1 proves identical default NE bytes
and expected real-guest rejection of one deliberately wrong native copyback.
This establishes the named synchronous/nested structure paths without changing
original converters. It neither repairs0102 nor completes movement/reply/
timeout/exception/allocation-failure/receiver-death or all M4;091 publication
remains refused and the complete M1--M6/S5/S6 goal remains active.
The source audit now fixes the next M4 input-only COPYDATA early-reply lifetime
group: native-first control, consumed-before-reply guest input, deterministic
sender-owned page/barrier protocol, normal/nested provenance and unchanged
default controls. This is test/source work, not a selected runtime change;
source policy still governs any inherited original defect. Avoid inferring
native captured-buffer lifetime or adapter failure from the ReplyMessage
documentation alone, and preserve the refused091 gate independently.

The early-reply leg passes message-reply-payload-r1's pure native positive/
wrong-result controls and nine actual guest/default cases. Source review
extends the same group to exact guest far-buffer identity through original
CallWindowProc's real16-bit-procedure branch; a native procedure-thunk branch
is not inferred covered. r2 fails because the new probe carries a reply flag
in BX across CallWindowProc; source/trace review removes that assumption and
preserves the failed source/run. r3's complete native controls and nine cases
now pass, including nested buffer identity, sender-page protection before
receiver continuation, exact replies, normal retirement and default NE byte
equivalence. No converter/runtime repair is delivered. Original sendmsg.c's
capture/RECEIVERFREE lifecycle explains the intended original ownership;
modern private USER capture lifetime is not decoded or universally proved.
Timeout/failure/physical movement, remaining structure and procedure-thunk
paths, cross-worker/native-process boundaries and0102 remain existing S4 work.

Continue M4 with the complete input-only timeout-return lifetime group.
Original sendmsg.c's timed-out/busy receiver retains SMS/capture until receiver
completion. Do not port SMS/private modern USER state; the existing native
message owner remains authoritative. Extend the authored shared protocol:
receiver consumes/nests before waiting without ReplyMessage; separate native
sender uses the real1000ms SMTO_BLOCK|SMTO_ERRORONEXIT deadline, requires an
already entered/live receiver, records native return0 and ERROR_TIMEOUT, then
protects only its owned input and signals. Receiver continuation/full unthunk
and normal retirement remain mandatory. A generic error0 is not classified
as timeout. Native-first timeout/normal/wrong-reply controls precede actual
P9/candidate three-policy combined cases, retained early-only/normal structure
and unchanged default controls. Keep normal RPLY84-byte reports unchanged;
timeout TMOP adds explicit mode/status/error/after-flags rather than changing
failure into success. Seal all seven prior authored sources before editing.
This admits no product, mirror or original guest change, new wait policy or
waiver of0102; broader receiver death/exception/movement remains S4 work.
M5 source audit additionally finds capture_window/sample_links relying on
GetWindowInfo/class/thread queries without explicit logical-liveness checks.
Before selecting a fix, run one native-only owned-window diagnostic across
WM_DESTROY, both sides of default WM_NCDESTROY, self-destruction while an outer
message is active and final return. Record IsWindow and the complete existing
capture predicate separately. Queryability alone is not authority to declare
logical life, but this source lead is not yet0102 causality. No mirror/guest/
runtime change; a positive condition still needs actual CCPU/caller/terminal-
callback closure before implementation. Do not clear caches speculatively.

S3 is closed at the P22 runtime/P23 interaction baseline after the
[fixed-chain exit review](../../history/m0-t447-s3-control-dependency-closure.md).
S4 is now the sole sequential admission under the continuing owner goal.
Earlier staged/pending chronology below is retained evidence, not current
admission authority; CURRENT.md owns the active packet. S5/S6 and residual
queued capabilities are neither discarded nor concurrently active.

Owner approves native real-window style mutation with host style notifications,
including pre-4.0 windows. Keep original client/private-word validation and
the existing native callout/return publication boundary. Do not add notification
filters, helper windows or guest modifications. This resolves only the style
service decision. Owner now additionally approves native ownership of the
actual dialog procedure/result slots and WM_NOTIFYFORMAT, retaining original
creation/modal/focus/control/resource algorithms. No helper HWND or private
decoder. Implement creation through normal/task teardown together; A/W restore,
exactly-once callbacks, result propagation, rollback and handle reuse remain
acceptance requirements. Other fixed S3 groups remain open. See the source ledger.

### S4 message closure admission and fixed source inventory

The [S4 source audit](../evidence/m0-t447-s4-message-source-audit.md) now records
the implicit-send, transient-exclusion and mixed-message findings against
current source, with the complete eight-entry eligibility/transition review
and the obsolete private-SMS/early-handoff assertion disposition. It is source
evidence, not a runtime repair or new semantic approval.

This is the complete source-led audit/implementation boundary, not six
independent leaf-patch deliveries. Preserve S3's fixed functional floors and
its recorded original-guest/host limitations. The binding approved transport
contract is in design/ARCHITECTURE.md: modern USER owns message delivery and
reply for all participating directions; original MVDM owns conversions and
composable original taskman/queue code owns WOW scheduling. Exact NT4 private
SMS pointers and unobservable NT4 early-reply execution order are not a
promised host interface. Do not infer any further semantic concession.

| Group and full entry set | Source owners / current boundary | Required complete proof |
| --- | --- | --- |
| M1 explicit send/post/retrieval | MVDM wumsg.c WU32SendMessage/SendDlgItemMessage/PostMessage/PostAppMessage/GetMessage/PeekMessage, wmsg16 and message-specific converters; existing native wrappers/queue bridge | Same-task, cross-task same-worker, cross-worker and native peers; preserve original 16/32 conversion, posted versus nonqueued distinction, filters, WM_QUIT and source failure/return values. No second queue. |
| M2 receive identity and reply | wmdisp32 callback/CallBack16; wumsg.c WU32InSendMessage/WU32ReplyMessage; modern USER receive/reply state; existing execution scopes | Explicit and implicit sends, mixed nesting, early/duplicate/no-pending replies, sender result and receiver continuation. Public receive facts belong to the actual callback thread, not the outer API's nominated HWND or a fabricated SMS. |
| M3 scheduling/wait/reentry | Original ntuser/kernel/taskman.c DirectedScheduleTask/xxxSleepTask and selected queue/input; lifecycle native-call/callback owners | Suspend/reacquire original execution correctly around native blocking calls, nested callbacks and post-reply work. Retain original runnable/priority/lock invariants where their required inputs exist; no new scheduler or private native decoder. |
| M4 converted-message data and results | Original ThunkMsg16/UnThunkMsg16, wmsg16/message-specific converters, CallBack16 and existing guest leases | Input/output structures, strings, native/guest result conversion, movement across callback/yield, exactly-once cleanup and exceptions. Native/guest pointers may not survive outside their admitted lease; source-defined unsupported posted-pointer messages remain explicit. |
| M5 failure and lifecycle | Existing window/task/runtime/borrow owners plus original cleanup; native USER owns actual target death | Destroy/reuse receiver or nested window, failed send/post/wait and terminal worker adaptation failures; no stale target/task, replay, fabricated success or leaked conversion buffers. New requested task termination remains S5, not a reason to omit normal failure cleanup. |
| M6 integrated acceptance | Independent two-task Win16 witnesses and architecture-correct native test peers, production WOW/CCPU providers and canonical immutable original media | Actual Win16/Win16 and both native directions, implicit native send inside another API, nested/reply/wait/failure and normal retirement together. Original-body/native doubles are supplemental, not substitutes. Retain native20/original30, actual S3 groups, app/DOS, normal-desktop floors and coherent13 publication. |

M3's remaining exceptional-return check is deliberately a source-shaped
validation group, not permission to make every idle pair exception-safe by
construction.  `BlockWOWIdle` is one original bit with opposite callback and
native-service interval meanings.  The exact original exception disposition
must be exercised through `W32Dispatch/W32Exception` before a mirror change is
selected; see the [source disposition](../evidence/m0-t447-s4-message-source-audit.md#m3-exceptional-blockwowidle-path-source-disposition).

Before selecting a repair, produce one finite remediation table from these
six groups: exact selected original entry/provider, available/missing input,
single authority for each state, retained/replaced/removed implementation,
source-recovery ladder, failures/lifetime and complete assertion entrypoints.
Do not expand by test failures or runtime hot spots. Where original behavior
already composes, retain it and remove displaced duplicate code immediately;
do not reimplement the original converter or original task ordering in a
new message manager. A full original USER/server/SMS subsystem import is not
required or admitted merely because taskman names an SMS field.

Initial source findings, not runtime conclusions:

- Original WU32InSendMessage simply calls InSendMessage; WU32ReplyMessage calls
  ReplyMessage and explicitly warns not to reuse flat guest pointers afterward.
  Their presence does not establish reply-time WOW scheduling or nested lifetime.
- Existing wow_user_native_call_begin/end links a call-local sender/receiver
  carrier through psmsSent for original scheduling. The carrier is not native
  USER's actual received SMS and cannot identify an implicit callback/message.
  Audit all psmsSent/psmsCurrent/flags consumers before altering the carrier.
- Original taskman DirectedScheduleTask compares psms with the waiting sender;
  xxxSleepTask uses actual received flags and cross-process send/receive counts.
  Public native completion and WOW execution resumption must be kept separate.
  Do not populate those flags by approximate HWND/thread observations.
- Existing native send/nested/foreign tests prove local execution-return safety,
  not complete real guest early/duplicate replies or mixed message identity.

This admission adds zero runtime/mirror diff and starts no new runtime test.
The original/host/adapter/NTW16S responsibility rules and immutable guest policy
remain binding. Once the entire selected repair group is connected, run its
owned background acceptance, then formal floors/publication/commit/push.
Any newly needed semantic relaxation still requires an explicit decision;
ordinary registered implementation corrections need no repeated approval.

#### S4 first source/import inventory result

The owned read-only source-audit-r1 under build/M0-T447/S4 exits0. It hashes
the actual original thunk, existing adapter/taskman/queue sources, selected
provider generator and published binaries. dumpbin of the published WOW32
establishes real USER32 imports InSendMessage, ReplyMessage, SendMessageA and
PostMessageA; the import evidence is not a runtime reply/scheduling pass.

The complete state-consumer inventory in the existing adapter and selected
kernel slice finds psmsSent writes only at lifecycle native-call begin/end;
psmsCurrent is declared and consumed by original taskman's cross-process
sleep guard but has no producer in those selected bindings. nSendLock/
nRecvLock mutations reside in original DirectedScheduleTask. Thus retaining
original declarations/branches does not establish that their historical
received-message inputs exist. M2/M3 must account for those paths under the
already approved native transport contract rather than inventing an SMS or
blindly deleting original scheduling. Current local send tests remain useful
execution-ownership proof, not closure of this inventory.

Original WU32SendMessage copies its input operands before ThunkMsg16 and
releases guest argument pointers before native dispatch. WU32ReplyMessage
warns that another task may invalidate flat pointers. WU32PostMessage also
retains its source-specific same-WOW private-message retry after a native
ERROR_INVALID_PARAMETER; do not replace that original compatibility branch
with a blanket posted-pointer refusal. M4 must audit its exact same-address-
space predicate, conversion/cleanup and native versus cross-worker boundary.
No new pointer queue, transport, runtime edit or guest patch is selected by
this observation. All six admitted groups remain required before S4 closure.

### Responsibility audit and finite remediation

P17-followup within the existing control collaboration group: actual USER16
controls pass Off but styled CBS_SIMPLE creation fails. Native GetComboBoxInfo
cannot read original CBOX. ADAPTER-WOW-074 projects only original rectangles,
child handles and flags through an optional immutable NTW16S native-service
binding; no original algorithm, mirror or guest change. Complete all query,
paint/attachment and cleanup consumers plus negative/lifecycle and true guest
three-mode/template acceptance as one group. Exact failed and passing runs
remain in the source ledger; this is not a new S or overall closure.

ADAPTER-WOW-075 retains the original deferred Find/Replace resource-only
destructor through terminal application-procedure neutralization. The native
COMMDLG dialog has no original client FNID; explicit resource registration,
not a fabricated type marker, selects that terminal edge. Ordinary destruction
consumes the same owner before original release. Strict actual template cleanup
and native/original-dialog lifetime tests are required before delivery.

P18 satisfies that bounded repair group: build-r5, acceptance-r7 and product-r5
pass; all13 are published/hash-verified with deployed both-width boundary checks.
The native20 record is19 unchanged passes plus one full row rebuilt after a
test-only owner-enrollment repair. Template witnesses verify17 resource pairs
and exact task retirement in all3 modes; app/DOS floors remain. This is a
safe S3 baseline, not whole-S3/T447 closure or S4/S5 acceptance.

P19 follow-up is the finite076 original-entry carrier group: Win16 HWND32
short forms reach dialog/control and saved guest-procedure entries, while
the copied graph/callback owner requires full identities. Canonicalize from
the acquired binding's original WND or already published native-window owner;
do not relax the strict graph owner, rewrite HWND32 or alter native arbitrary
procedure pass-through. The direct shared/private DS dialog witness now
passes all3 modes, including deferred modal EndDialog, init-destroy return,
rollback and exact resource/task retirement. Original30 passes. Native20
coverage is18 passes plus2 strict complete unchanged-input replays after OS
slot acquisition failures; it is not uninterrupted20/20. Product-r5 passes
app/DOS floors; delivery-r2 publishes all13 with matching hashes and passes
the deployed both-width DLL boundary. Only WOW32 changes from P18. See the
source ledger; this
neither closes S3 nor transfers its remaining evidence reconciliation to S4.

Post-P19 reconciliation stays within that fixed inventory: add actual EDIT
word-break/nested callback/removal and original dialog keyboard/default-button
producer assertions to the existing probes, reconcile MENU-01's dedicated
resource/owner-draw fixture, and pair selected translation units plus their
Ninja header dependencies with pinned originals. Restore newline-only mirror
differences to exact bytes; content changes still require individual register
and source review. The source ledger's fixed-chain map names the remaining
selected-pair/local-marker review, rather than an open-ended new foundation.
Current grouped runtime acceptance does not by itself close that source audit.

P20's complete acceptance/product/deployed-boundary gates pass with unchanged
P19 images at both release destinations.19 files are restored to pinned exact
newline bytes; the full selected278-file audit has191 exact and87 content-review
rows. New real callbacks/navigation and the dedicated parser/owner-draw fixture
are verified without replacing production algorithms. S3 remains active for
the specifically named register/local-marker/minimal-placement review; this
is not S3 closure, a new S admission or transfer of a foundation defect to S4.

The post-P20 finite source-boundary cohort relocates existing callback
diagnostics out of wmdisp32, restores wow32.h exactly, recovers its excluded
SDK declaration in the existing declaration carrier, and registers the
historical ABI/GDI/subset seams. The selected278 inventory now has192 exact,
86 content-different and zero format-only or missing-registration rows.
P21 build, focused diagnostic/ABI checks, current native20/20, original30,
MENU-01, all12 actual guest groups and app/DOS floors pass. Coherent13 is
published/hash-matched at both destinations; only WOW32/NTVDM change.
This finite remediation cohort is complete. Do not substitute registration
coverage for fixed-chain semantic/lifetime closure or declare S3/T447 closed
from it. WRITE remains initialization-only; S4/S5 obligations remain unchanged.

Owner subsequently reports ordinary WINMINE startup regression. Normal-desktop
Console reproduction and P16/current comparisons expose inherited-environment
illegal instructions plus copied-view CPU cost absent from private controls.
The source ledger fixes the two blocking chains and measured sample limits.
Keep these S3 public-startup/native-return prerequisites here; no environment
filter, hidden helper, guest change or new compatibility waiver is approved.
The next repair group must preserve lifetime semantics and add normal-desktop
acceptance, not repeat private-only gates and claim the report resolved.

The bounded class-collection repair retains the existing class/window backing
owners and strict retire_class guard. At one collector call, after retired
windows are collected, build a call-local sorted set of class addresses read
from all published WNDs and retained borrowers. Probe that derived set for
each class instead of repeating the whole reference walk. Native/guest
callbacks remain excluded, so the set cannot become a second state authority;
discard it before returning. Keep the strict final retirement recheck, free
failure outcome and no-new-WND-on-released-CLS rules. The existing lifetime
tests plus a many-class/mixed-borrow cohort and ordinary desktop performance
are required. This changes no original mirror or guest algorithm and does not
waive the independent inherited-environment startup defect.

P22 completes that bounded collector group with32-class CCPU lifetime proof,
current native20/original30/actual guest12 and app/DOS floors. Controlled
ordinary-desktop gameplay passes all3 modes while exact P21 Off fails.
Complete user-logon environments from CreateEnvironmentBlock (no filtering)
also pass all3 modes in both the candidate and actual O:/winnt installation.
This is a public supported logon block, not a snapshot of an already-running
developer shell. The large-environment writer is attributed to the immutable
COMMAND EndInit INIT-variable reuse, with independent inert-padding proof;
standing guest-policy disposition is recorded in TODO without workaround.
Only NTVDM changes; S3/T447 closure and S4/S5 obligations remain separate.

Post-P22 fixed-chain source/acceptance review additionally checks the previously
unexercised combo dropdown capture/release/persistence and ListBox line/thumb/
top scrolling paths. The independent Win16 control witness now passes the
whole added group in Off/Win16/All against unchanged P22, retaining existing
callback, ordinary destruction and task-retirement assertions. This closes
that named proof gap without product, mirror or original guest changes.
The final S3 exit decision must reconcile the existing C1--C5 map and explicit
limitations; it must not reopen an unspecified foundation or absorb S4/S5.

Owner clarification: exhaust source reuse and bounded semantic-preserving
adaptation before proposing a compatibility exception. Difficulty, missing
proof or a simpler reduced implementation is not evidence of impossibility.
The proposed blanket refusal of native CPD restoration is not selected.
Group3 retains its full original restoration contract; any proposed reduction
needs concrete source/evidence, affected behavior and explicit owner approval.
This does not authorize guest changes or an unbounded USER replacement.

Current grouped verification keeps original WND/CLS behavior distinct from
native WND-slot/CPD storage and adds restoration-free NTW16S terminal disposal.
Core-r4 environment failures are not product passes; core-r6 plus focused
repairs pass17/19 with the same production inputs, not one fully passing
cohort. Full formal-task CCPU modal verification is being added rather than
adapting production to the older partial models. Those two public test cases
now pass using actual CCPU/registered-owner producers; final frozen core20/20
and Console17/Window17/original30 pass. A coherent13 recovery publication is
verified at assets/release and O:/winnt/system32; source delivery is P17.
Both-width terminal passes;
the old default-button GDI assertion fails with both old/new DLLs and remains
explicitly unresolved. App/DOS/coherent13 recovery-baseline gates now pass;
do not transfer a genuine foundation defect to S4 or claim S3 delivery from
these supplemental cases. See the source ledger for exact runs and hashes.

Owner requires retrospective audit and implementation, under the
[architecture rule](../../rules/ARCHITECTURE.md#original-behavior-and-modern-host-responsibility-t447).
This section is the fixed functional inventory, not a claim that all rows
have completed source/runtime review. Preserve all existing work. The current
S3 delivery must resolve its integration dependencies and any public-contract
defects it exposes; unrelated functional expansion remains outside this T.

| Chain / actual entry | Authority and original owner | Disposition / remaining proof | S ownership |
| --- | --- | --- | --- |
| Guest thunk and registered window/dialog/Hook callbacks → task/borrow scopes → native call → return | Original MVDM conversion and task scheduling; adapter owns execution boundary, native USER owns message delivery | Retain original algorithms and common native-call owner. Audit every entry/exception/return; do not equate a native call's success with restored ownership. | S2 foundation contract; defects found now block affected S3; full message semantics S4 |
| HWND discovery/mutation/returned objects → project_graph → page-domain publication | Windows owns existence/geometry; page-domain owns retained copied views; original guest readers remain immutable | Retain route E. Finish atomic host-WND relationship publication and exact-generation lifetime; no guessed private presence flags or external freshness callback veto. | S3 prerequisite, not deferrable as S4 functionality |
| Native procedure/CPD → CallWindowProc and dialog get/thunk/set/dispatch | Native HWND owns dialog procedure/result and notification encoding; original WOW thunks and dialog behavior remain | Approved public native-slot implementation staged. Complete integrated getter/setter selection, callback/lifecycle/rollback and class-token closure without NT4 casts or another authority. Native probe alone is insufficient. | S3 blocker |
| Explicit/template/internal control creation → original creator → first callback | Creation inputs are facts from the creator; Windows owns HWND; original WND owns behavior-private storage | Remove native creator approximation where original InternalCreateDialog is selected. Complete provenance for internal children and failure rollback before group selection. Do not infer creator encoding from mutable subclass encoding. | S3 |
| EDIT → original memory/word-break/drawing owners → native resource leaves | Original EDIT owns its algorithm; original WOW/guest leases own guest DS conversion; Windows owns DC/timer resources | Select all seven staged bodies together with dependencies; verify single/multiline, conversion, DS lifetime, failure and exit. Staged bodies are not production proof. | S3 |
| ComboBox ↔ ListBox ↔ EDIT, cached PWND and child retirement | Original PCBOX/LBIV state and algorithms; shared allocation owner protects host WND; native USER owns actual children | No original-PCBOX/native-LBIV mixture. Finish retained pointer validity, child-first destruction and rollback as one group; no independently maintained inferred initialization flags. | S3 blocker |
| Dialog creation/modal loop/default handler/getset/finalization | Original owns behavior/resource PDLG; native owns actual HWND procedure/result slots; adapter transfers execution and identities | No mirrored procedure/result authority. Shared getset preserves ordinary control extra-word policy. Validate normal/nested/failed creation, default result, A/W and both original/native final destruction together. | S3 |
| Menu parse/mutation/attach/rollback/retirement | Original parsers/conversion; native USER owns actual HMENU; page-domain owns observation | Retain selected original parsers. Staged mixed CHILD/POPUP role fixes align all consumers with TestwndChild. Verify native failure leaves valid publication and menu reference retirement agrees. | S3 MENU-01 |
| Default nonclient dispatch and combo captured-list FindNCHit | Native Windows for ordinary regions; NTW16S for styled geometry; original control flow retained | Approved delegation staged for both original callers; compare real query/subclass paths and capture/scroll/dropdown behavior. No broader default-handler replacement approved. | S3 |
| Native/guest send, post, reply and cross-task reentry | Original WOW scheduling/conversion; approved modern transport boundary; adapter carries identity | Reconcile against existing approvals without adding a waiver. Full mixed-message identity/reply/reentry remains S4; current callback return safety cannot be deferred. | S4, with foundation obligations retained |
| Task normal exit/worker shutdown and requested per-task terminate | Original WOW task lifecycle; broker owns request identity; monitor only selects/reports | Audit normal cleanup as an S3 prerequisite; new individual-task termination and its identity/authorization remain S5. No PID/launch-request substitution for task identity. | S3 cleanup / S5 feature |
| Whole package source selection, mirrors and publication | Audited manifests select runtime; source provenance registers imports/diffs | Resolve private-precomp/full link as a group; count normalized mirror additions/removals against pinned originals and register each exception. Verify 13-image package and unchanged guest before release. | Each delivery; S6 whole-T acceptance |

Finite current S3 remediation remains six groups: (1) creation provenance;
(2) host relationship/lifetime transaction; (3) dialog CPD normalization,
invocation and A/W ownership, plus the class-registration address-only
normalization consumer; (4) default/nonclient service closure within the
approved boundary; (5) original private-precomp/full source selection;
(6) grouped real-guest/lifecycle and coherent delivery. Review of earlier
foundations is mandatory for these chains, not permission to add unrelated
features. New findings must attach to a concrete contract/row; any material
scope or semantic change follows the existing admission rule.

CPD group3 must not close on opaque-token invocation alone. The published
f47d951b0 baseline rejects tagged class procedures when its optional resolver
is NULL. Staged ADAPTER-WOW-071 now supplies public native class-address
resolution for that NULL case; composite r20 exercises the selected edge.
This resolves the class address/guest-tag distinction, not WND procedure
encoding or source-class-independent lifetime. Resolve dialog get/set/restore,
class registration and WND token lifetime together; never treat modern USER
tokens as original CALLPROCDATA. The identity-contract gap predates S3;
the staged resolver is not yet published.
The same group must resolve the WOW selector/tag collision: WU32RegisterClass
maps selector7fff to a ffff-tagged word. Original _RegisterClassEx validates
CPD identity before replacing it and otherwise retains the input. Audit the
register, class projection, WND attachment and get/set/dispatch consumers as
one identity chain; neither blanket ffff rejection nor blanket guest treatment
closes it. Composite r20 covers the guest7fff registration/window roundtrip
and native CPD/class distinction. The separate class-client procedure_encoding
cases and real-guest selector-allocation proof must not be inferred from that
composite result.

WND lifetime review remains within group3, not a new feature: original
GetThunkWindowProc accepts same-process nonstandard native windows, and
IsThunkWindowProc permits restoring their native procedures through
WU32SetWindowLong. Standard-class-only support therefore cannot close this
contract. A retained project CLS reference does not retain a native class or
its CPDs. Do not defer successful native UnregisterClass or temporarily swap
the actual WNDPROC under a project lock and claim native atomicity. Required
proof includes destination use after source-class retirement, correct A/W
conversion, independent destination retirement, failure rollback, concurrent
native subclass safety and preservation of callback/terminal ownership.

The transient destination transaction's concurrency cost also includes native
message delivery. Its actual WNDPROC and Unicode flag change before restore;
an uncoordinated native owner can dispatch directly to that temporary target.
The barrier-controlled transient-observability-r1 probe demonstrates this
alongside visible reads and overwritten native updates. A hypothetical waiver
for reads/writes/destruction alone would therefore be insufficient. No such
waiver or runtime transaction is admitted. Preserve the existing WOW execution,
original-control finalization and outer-style boundaries when choosing the
complete WND restoration implementation.

#### WND ownership replacement cohort — source-led implementation

The transient counterexample rules out install/query/restore as the normal
binding. Implement the native ownership route as one dependency group, retaining
the original MVDM algorithms and task/borrow/publication owners. The actual
WND native slot selects the current window procedure; do not keep another
current WND value in its property. Decoded native entry metadata is immutable.
Source review of cleanup.c corrects the earlier attempt to treat CLS the same:
original class behavior remains owned by its original CLS record. Module
cleanup writes that record even with no HWND, whereas public SetClassLong
requires an HWND. The native registration is its resource/creation carrier,
not a competing behavior owner. CBT snapshots the original class target into
each real WND before first dispatch. No helper window, registration recreation,
native class-private write or skipped original unload restoration is admitted.

Original wuwind.c::WU32SetWindowLong and wuclass.c::WU32SetClassLong already
separate IsThunkWindowProc's native result from their real guest branch. Carry
that distinction through the service boundary instead of merging both into
an ambiguous DWORD. Native targets, including both CPD directions, go through
one native SetWindowLongA. Guest WND targets map to an immutable native entry
and use the same setter. Original owned CLS mutation instead retains original
_SetClassData's address-only CPD normalization and ANSI behavior; its typed
guest entrance does not normalize an encoded selector as native CPD.
Decode a returned WND entry to its original
encoded guest value; pass a foreign native procedure/CPD unchanged to the
original GetThunkWindowProc path. The original encoding, WW/WC updates and old
procedure return algorithms remain at their original callers.

The selected original RegisterClassWOW output callback is likewise a guest
registration boundary. Keep the generic class-registration CPD resolver for
native input and provide a typed guest entrance for that callback. Explicit
origin prevents selector7fff from accidentally becoming a foreign native CPD.
This is the source-proven original host carrier-collision correction covered
by the owner's standing original-host repair authority: the original comments
identify that branch as a real16:16 procedure. Do not reject native CPDs or
infer their direction from their numerical bits. The same word must be tested
under each distinct guest/native input contract.

Recover native subclass semantics too: original WU32GetWindowLong turns a
non-WOW native procedure into a guest thunk. An NTW16S/comctl procedure is a real
native subclass, whereas our machine entry is an adapter for a guest procedure.
Decode only our own immutable entry. Do not bypass an outer native subclass
to read or mutate its hidden leaf; that can make a saved previous procedure
reenter the newly installed guest procedure. Original CallWindowProc must receive
the actual previous native chain when one exists.

Finite files/changes:

- New wow_window_procedure_entry owner supplies only immutable native ABI
  entries and reverse identity lookup. Reuse original dispatch/scopes for the
  saved target, including a saved previous guest procedure after replacement.
- wow_window_words_binding and wow_user_private_access replace logical
  current-value selection with native get/set plus typed entry translation;
  first adoption retains its existing allocation/publication rollback.
- wow_class_client_bindings, wow_class_words_binding and the registration
  bridge retain original CLS behavior, explicit guest/native origin and native
  registration lifetime. Its resource carrier cannot dispatch a stale guest
  target: CBT always installs the resolved immutable/native WND procedure.
  Existing WNDs retain their old procedure after a class-only mutation.
- Original cleanup's three WND and two CLS procedure assignments use registered
  storage leaves. WND leaves mutate actual native selection; CLS leaves update
  original behavior with explicit native origin. Keep the original selection,
  selector iteration, class destruction/deferred destruction and ordering.
- At the original WND/CLS callers, register MVDM-HOST-DIV-339's six typed
  service selections in the two host files (four setters, two getters).
  Carry returned origin into the four CPD-versus-guest return tests too:
  decoding our entry to selector7fff must not reinterpret it as native CPD.
  Keep local guards, original tail algorithms and no guest changes.
- Task/window lifetime binds a per-owner-thread post-message terminal observer
  before native entries can bypass the former fixed gateway. Canonical original
  control/dialog cleanup and identity withdrawal remain one owner. Preserve
  the existing native-call and callback failure/cleanup boundaries; record
  synthetic terminal-message behavior separately from actual destruction.
- Update production and fixture composition together, then run the entire
  affected identity/creation/terminal/style/guest dependency cohort.

Acceptance keeps all earlier assertions: unknown native input, both CPD
directions, complete text encoding, source and independent destination
retirement, old-target immutability, real native subclass forwarding/restoration,
cross-task invocation, class-only versus existing-WND selection, native failure,
allocation failure, creation veto/failure, swallowed terminal notification,
normal/task cleanup, handle reuse and native concurrent mutation. Do not use
the immutable-entry module alone as evidence for these properties. It is
staged outside the selected build until the dependency group is connected.

Current native-identity core selection now includes the immutable entry and
the original cleanup leaves. Freeze source inputs and build worker/provider,
then verify the native identity/creation/cleanup dependency cohort together.
This is not whole S3 acceptance: styled cleanup additionally needs an owned
NTW16S retirement audit. Forced original procedure neutralization can bypass
its comctl subclass WM_NCDESTROY callbacks. attachment/control/theme/frame
state releases are currently in those callbacks, while creation observers only
retire pending records/scopes. Resolve that owned-resource edge before styled
product delivery; it remains S3 lifecycle work, not a transferred S4 feature.

The native-subclass-retirement-r1 public-API probe confirms the missing edge:
after replacing GWLP_WNDPROC with DefWindowProcA, GetWindowSubclass still
finds the old owned node and RemoveWindowSubclass removes it without changing
the replacement native procedure; actual destruction calls the bypassed
subclass zero times. Thus use an explicit same-thread terminal resource leaf,
not a fabricated WM_NCDESTROY or ordinary appearance-removal operation.
The leaf must share existing attachment/frame/control/theme disposal owners,
retain in-flight calls, cancel owned timers and remove only its own subclass
nodes. It must not restore fonts/geometry/theme or notify a dead application.
Invoke it from the established native terminal observer even when original
cleanup neutralized the current procedure. Native USER remains the HWND
lifetime authority; this leaf adds no helper window or alternate dispatcher.
This is the bounded design to implement after the frozen core cohort ends,
not a claim of completed styled-retirement acceptance.

Core r3 has now terminated:6 of16 fixture cases pass;10 fail. Full worker/
provider link succeeds and the frozen source check completes unchanged. Its
ledger separates stale-driver compilation, explicit duplicate test owners,
missing captured printf markers and the native callback exception-policy
finding. Do not count those failed rows as runtime acceptance. No new P exists.

Native policy review corrects the initial inference that the post-message
observer must be removed: Microsoft documents host-dependent handling of
uncaught WNDPROC exceptions on WOW64, not guaranteed outer-handler execution.
The generic observer uses that public host contract; do not modify exception
policy to force an optimized same-thread accident. Keep original WOW guest
exception handling and test the adapter's actually propagated exceptions with
the exact production native-call macro plus a throwing native leaf. Separately
test a real WNDPROC which catches its exception locally and returns normally.
Both held/unheld execution states, LastError, owner and previous-message state
remain required. This is not permission to swallow errors or omit unwind tests.

The source-traced alternative WinEvent DESTROY notification was probed through
an actual same-width DLL, with both console and GUI EXEs: it arrives before
WM_NCDESTROY on this host. Therefore it cannot replace the original post-
NCDESTROY canonical cleanup. No WinEvent path is selected in production.
Ntw16sWindowTerminal and the existing canonical terminal integration are now
applied in source after that owner registration; actual DLL/CCPU acceptance,
remaining fixture migration and coherent delivery are still pending.

Concrete terminal integration and acceptance, within this same S3 group:

- Add one public same-width Ntw16sWindowTerminal(HWND) entry. Its caller owns
  the native terminal edge and module reference; wrong GUI thread rejects,
  already absent attachments succeed. It is not ordinary WindowRemove.
- Frame/control/theme/automatic-attachment owners factor their existing
  NCDESTROY disposal into shared private terminal leaves. These remove their
  exact subclass node, mark detached and defer allocation release until the
  existing in-flight call count reaches zero. Frame menu scopes and temporary
  item projections retain their existing restoration/free owner. Cancel owned
  scroll timers/caret resources, but do not finish a gesture through application
  notifications, send WM_SETFONT or change geometry/theme on a dying HWND.
- Combo internal-list retirement checks the existing owner association before
  removing anything; an independently removed/reinstalled attachment is not
  ours. Normal explicit appearance removal keeps its existing restoration
  and notification contract; do not replace it with the terminal operation.
- WOW loads the endpoint with the matching style DLL and invokes it from
  canonical terminal cleanup after original control/dialog finalization and
  outside the publication lock. Off/unloaded style has no DLL dependency.
  Preserve existing LastError, native-return and exact-generation ownership.
  Failure uses the existing terminal-adapter failure boundary, not silent
  resource loss or a fabricated native success.
- Extend the existing real-DLL fixture in both widths: normal destruction,
  real native procedure neutralization then destruction, repeated terminal
  cleanup, foreign-thread rejection and in-flight removal. Cover automatic
  frame attachment plus Button/Static/Edit/ListBox/ComboBox/Scrollbar resources.
  Require no stale subclass attachments, no overwrite of the neutralized native
  procedure, font/GDI retirement and safe unload after actual destruction.
- Run the real CCPU task/window/style cleanup row with the matching DLL as
  a distinct integration proof. Native fixture success alone cannot close
  original task-exit or Win16 app gates. Preserve independent app/DOS and
  coherent publication gates; neither this design nor the native primitive
  probe is evidence that those gates already passed.

Initial source-review result: the apparent false-return fallback in
wow_user_registration_bridge.c is not by itself a restoration defect.
wow_user_native_call_end in wow_user_task_lifecycle.c fail-fasts on lost
ownership or required publication failure before returning. Retain that
single terminal owner rather than adding duplicate caller-side policy.
Its established S2 evidence must be revalidated against changed inputs in
the group run; this inspection is not fresh runtime evidence.

The source ledger supplies detailed provenance and staged fixture names.
Before closure, each row needs exact executable cases/results and explicit
uncovered edges; neither this inventory nor earlier P16 passes certify the
new S3 implementation. This policy/plan update adds no mirror or guest diff.

### S3 approved USER collaboration boundary

Owner additionally approves a bounded nonclient semantic exception: native
Windows determines ordinary host-frame hit positions, while NTW16S retains
its existing custom-layout hit owner. Original control execution remains;
NT4-specific legacy border return values need not be identical. Cover both
clmsg.c and the direct lboxctl2.c FindNCHit consumer without recursive message
dispatch or bypassing styled geometry. Record implementation and ordinary/
styled frame, scrollbar, capture and dropdown acceptance before delivery.
This does not authorize replacing other default-handler algorithms or guest.

Owner approves recovery of the necessary non-MVDM OpenNT USER control group
under src/non-mvdm/host after the option-two/three comparison. This supersedes
the pending private-native-reader choice, not the six open S3 integration
groups in Current. Version-bound native-layout readers are rejected. Original
guest USER.EXE and all other guest inputs remain immutable and unrebuilt.

Audit the ComboBox/EDIT/ListBox producer-consumer group together: internal
creation facts, direct list-state accesses, internal messages, rollback and
EDIT-to-combo retirement. Do not combine an original PCBOX with native LBIV
storage or infer creator encoding from the current subclass. Record required
original files and outgoing dependencies before source selection; this is not
directory-wide USER, server or Win32k admission.

Modern saved-procedure values remain opaque at the host boundary. Importing
the control group does not normalize those values. Dialog procedure get/set,
dispatch, encoding queries and lifetime require one authoritative owner;
neither dual native/original state nor a guessed raw callback is accepted.
The selected design must account for these consumers before enabling the
staged original dialog group. No new semantic restriction is approved here.

Retain single-person implementer/reviewer execution. Complete the bounded
dependency group, then perform the grouped build, guest/lifecycle regression
and coherent thirteen-image delivery gates; partial source preparation is
not a released capability. Existing uncommitted S3 work is preserved.

S2 P16 closes the frozen foundation scope with owner-approved retention of
the isolated unlocated common-dialog witness. See the
[closure](../../history/m0-t447-s2-foundation-closure.md). Earlier pending S2
statements below are historical. S3--S6 remain unchanged and no successor is
admitted by closure alone. The whole WOW32 objective remains unfinished.

Owner now explicitly requests completing assets/winnt.zip with required guest
files. This supersedes the pending test-only WINSOCK input admission: include
the byte-identical carried original module and audited original support/app
dependencies in the archive, without rebuilding or patching guest code.
The archive audit/manifest records27 additions, retained baseline members and
static NE closure. This is input availability, not completed Winsock/multimedia
functionality or S2 closure; the frozen callback acceptance remains required.

### S2 P15: typed callback payload publication

The post-P14 source audit selects the existing window graph as the sole
publication owner. Extend its single transaction to accept multiple explicitly
typed secondary HWND roots, retaining the required receiver separately. Dead
secondary identities are not revived or rebound to another generation; live
required publication failures retain the existing boundary contract. No alias
macro interception, new registry, guest conversion or guest change is allowed.
This generalizes P14's previous-HWND root without changing that API's behavior.

The complete group must connect window/dialog callbacks, tagged CallWindowProc,
original hook entry and message-specific result publication. Original aw32Msg,
ThunkCbtHook/ThunkCallWndProcHook/ThunkMsgFilterHook and structure converters
remain selected. Typed operand extraction must follow those original owners,
excluding menu-valued owner-draw unions and insertion-order constants. Resolve
all remaining operand/lifetime cases before calling this design complete.
The previous tagged CallWindowProc branch published only message menus;
its receiver/payload publication now matches the other guest callback entries.

Current candidate extends the project-owned graph helper, adds typed primary
Hook operands and SDK message operands to window/dialog/tagged-CallWindowProc
and message-Hook entries. It retains original short-handle normalization and
adds negative operand fixtures. Private WINHELP/DROPSTRUCT operands, queued
message return and message-result/copyback integration are now connected.
Native output structures are read before task restoration; only copied HWND/
HMENU values survive that boundary. Timeout failure does not inspect output.
DispatchMessage retains its original numeric GETLONG16 return, not an invented
HWND conversion. payload-r2 passes all12 foundation groups plus hook-order;
payload-apps-r2 passes real guest discovery/CBT, three-mode SOL/WINMINE,
WRITE initialization and both DOS17 matrices. payload-publish-r1 verifies the
13-image package at both release locations. Additional mirror/guest diff is
zero. This delivers P15, not S2/T447 closure or WRITE editing acceptance.

### S2 P14 after E: returned-object publication

The post-P13 source audit in the window-graph evidence identifies the bounded
next group: parent/owner-valued window-word queries, SetCapture/ReleaseCapture,
previous-HWND mutation results and EnumProps callback publication. Preserve
original thunks, native result/last-error and existing callback conversion.
Use the same graph transaction and native-call owner; do not add a second
capture manager, blanket integer-to-HWND conversion or query algorithm.
All affected positive/negative/reentrant/lifetime cases must be connected
before one grouped build and the full per-P release gate. P14 now passes
those gates and is published at both release locations. This bounded
delivery does not close S2 or admit S3.

Implementation review for this group: extend the existing native-call stack
record with its actual returned HWND. After restoring the same execution
owner, add that value to the existing graph transaction, not another refresh.
Capture a live full identity; a result destroyed during native callbacks or
ownership restoration is not resurrected. Failure to represent a still-live
required result uses the already admitted post-native fatal boundary. Numeric
window words and procedure tokens never enter this path. Query-only parent/
owner results use the existing discovery failure contract.

SetCapture/ReleaseCapture select the prior GetCapture receiver for the existing
native call boundary, without changing native queue/capture policy. EnumProps
uses native EnumPropsExA only to carry a stack-local callback context: original
clenum.c routes A and ExA to the same InternalEnumProps, differing only in the
extra callback argument. Original W32EnumPropsFunc and WU32EnumProps remain
unchanged, including atom/string conversion, callback result and guest buffer
ownership. No new TLS callback registry or property-list implementation is
needed. Their documented no-yield callback restriction is retained; this
does not claim to repair original static guest callback state for unsupported
recursive/yielding EnumProps. Required publication occurs before each callback;
restore the entry USER-lock state on normal return and exceptions.

The original HWND32 input is sign-extended, not a full native identity.
EnumProps echoes it into its callback, so discovery must recover short inputs
through the retained GetFullUserHandle/shared-table owner under the existing
lock before graph publication. Preserve the callback's own input value and
the original converter; never publish a short carrier as a new generation.

Verification extends the existing CCPU discovery/mutation fixtures, covering
parent versus owner queries, numeric words, previous capture/parent results,
dead full identities, property atom/string/data forwarding, negative callback
results, cancellation, exception restoration and callback-side removal. Run the
entire affected foundation group and existing real-guest/application/DOS gates
after this group is complete. No guest, mirror or worker export change is
introduced. returned-object-r3 passes all12 foundation groups;
returned-object-apps-r4 passes real guest discovery/CBT, three-mode SOL and
WINMINE, WRITE initialization and both DOS17 matrices. Publication evidence
is returned-object-publish-r3. WRITE editing and later S2 groups remain open.

### Approved E observation-view repair group

Owner explicitly approves route E and the external-window observation
semantics, and requests complete design, grouped implementation, build/test,
coherent publication, commit and push. This supersedes the pending-choice
record in the graph audit, not its evidence or the full S2/T447 obligations.
No new S is admitted. Guest images/code/data hot patches are prohibited;
the intended additional original-mirror diff is zero.

#### Retained owners and representation

Original USER16 local query algorithms and layouts, original WOW conversion,
callback execution and task scheduling remain unchanged. Modern USER owns
native windows and menus. The existing worker page-domain owns the copied
NT4-layout view, identities, references and delayed physical reclamation.
WOW32 owns observation and admission at existing execution boundaries. No
new scheduler, periodic publisher, global WinEvent hook, CPU interception,
native window manager or second persistent object registry is introduced.

The unavailable original dependency is desktop.c's server-owned desktop-heap
section and its lifetime contract. usercli.asm proves the relevant compiled
local readers have no runtime fallback. The preceding graph audit records
why original mapping, query-only refresh and memory-interception alternatives
are not the selected bounded route. This owner-approved view is an explicit
compatibility exception, not a claim to have recreated original live memory.

#### Observable contract

External existence, relationships, geometry/style and published menu data
are observations, not a synchronous live mirror. They can remain unchanged
between serviced host boundaries, with no millisecond freshness promise.
Native operations still use full native handles and native failure results;
copied-memory retention never grants ownership or pins a native HWND.
Actual PID/thread identity classifies observations; observed-versus-managed
storage ownership is not a process-identity test. Desktop and mixed-process
relations are observation boundaries, not a promise of native global atomicity.

Worker-owned creation, destruction, callback targets, menu attachments and
native mutations must publish their required state before guest resumption.
Preserve pre-link creation and post-unlink terminal windows, owner visibility,
class/WOW words and original task ownership. An observed native control in
the worker is not exempt from this synchronous requirement.

#### Capture, merge, validation and commit

1. At an existing serialized host/guest boundary, obtain a call-local copy
   of the already committed view through the page-domain owner. This is
   transaction scratch, not another retained cache. A cold view has the
   existing desktop root and required enrolled objects, not a fabricated
   successful full desktop enumeration.
2. An external refresh is optional observation work. A failed/disappearing
   external sample cannot reject an otherwise valid local callback. Retain
   the committed external view when a replacement cannot be formed; do not
   retry until the desktop becomes stable. Required local state is refreshed
   separately and must not fall back to stale local data.
3. Merge all live worker objects plus current creation/terminal/discovery
   roots into transaction scratch. Refresh affected local parent/child/next/
   owner links and properties, not only the callback WND. Newly referenced
   external identities require a readable observation before their address
   is exposed; vanished external identities are unavailable observations,
   not a successful native window. Do not alias a different full generation.
4. Validate the composed view structurally, independently of later native
   desktop changes: valid represented targets, unique low-word generations,
   terminating next/parent/owner chains and desktop termination. Do not
   impose symmetric child membership on unlinked creation/terminal nodes.
   A conflict involving stale external edges must discard/repair those
   observation edges in scratch, never change a required local edge or
   fabricate a native mutation. Replacing an observation list is one
   structural transaction; no half-old/half-new published chain is allowed.
5. Prepare all new WND/CLS backing and retention before commit. Commit full
   identities, links and copied fields together with guest execution excluded.
   The worker consumes captured external descriptors without re-querying
   every external object as a final global freshness gate. Required local
   object identity/state checks remain. Dispose of uncommitted scratch on
   failure; preserve prior publication and the original failure code.
6. Withdraw replaced/expired observations only after surviving incoming
   edges have been redirected or removed in that transaction. Managed
   objects retain their terminal owner. Retain borrowed backing until the
   last reader releases it; successful logical withdrawal is not undone by
   a deferred physical free. Preserve original dead-window terminal fields.

Structural consistency is not proof of one simultaneous native snapshot.
In a mixed relation, external edges may lag or be unavailable under this
approved model. Persistent local inconsistency is an actual adapter error,
not an external-observation excuse. Local-only cycles are rejected rather
than repaired by inventing hierarchy.

#### All consuming boundaries, menus and completed operations

Apply the same required-local/optional-external boundary to window and dialog
callbacks, W32InitDlg admission, WU32StdHookProc, tagged CallWindowProc,
discovery/enum callbacks and native-call returns. Do not leave a second
whole-desktop gate in an adjacent entrance. Original callback code executes
once; a real denied admission is distinct from a successful zero result.

Keep call-end responsible for restoring task/execution ownership. Keep native
result/error and a removed MSG as separate captured values until restoration
and required publication finish. Optional observation failure does not replace
them. No replay of PeekMessage, native mutation or application callback.

Menu trees require a complete prepare/commit transaction too: recursively
prepare referenced items/submenus, preserve attachment versus ownership,
publish before original direct readers and retire only after unlinking.
Current sequential publish_tree success on children is not whole-tree
atomicity. Refactor that path within this same group rather than silently
claiming the window transaction already covers menus. External menu refresh
may lag; own mutation and callback menu payloads remain required.

Menu responsibility is not inferred from cleanup ownership: public USER has
no HMENU-to-PID query. Creator enrollment, known local window attachment and
local GetSystemMenu establish required freshness; descendants inherit it.
The existing menu entry and page-domain index retain this responsibility,
without acquiring native destruction ownership. Observed native windows are
included, not only managed WW windows. Unavailable external incoming menu
references are cleared in the same logical retirement commit; required local
references instead block retirement until their unlink is published. Original
readers guard a null submenu. Failed physical MENU/ITEM frees retain a retry
obligation after logical withdrawal, never a half-cleared published object.

Pre-operation resource failure returns the existing failed admission/result.
After an irreversible native side effect, a required-local publication or
execution-restoration failure must not be reported as an ordinary native
failure and must not resume guest against unsafe state: use the existing
worker fatal-error/termination boundary with the captured operation/error
diagnostic. No automatic retry, native rollback guess, silent callback drop
or continuation with stale required-local state. Deferred physical freeing
alone is not this fatal condition. Tests must distinguish all these cases.

#### Files, ABI and replacement inventory

WOW32: wow_user_object_bindings, wow_window_words_binding,
wow_user_discovery, wow_user_task_lifecycle, wow_dialog_creation_binding,
wow_hook_callback, wow_user_registration_bridge, wow_menu_client_bindings
and wow_menu_native_bindings with their headers as required.
Worker: mvdm_softpc_wow_page_domain and its private header/export selection.
Extend only the synchronous copied view contract, never pass host pointers
into guest state. Rebuild worker/WOW32 together. Remove superseded global
stability rechecks and post-result failure coupling in the same delivery;
do not retain parallel legacy/new routing switches. Keep original algorithms
and existing ownership tables. No guest, broker wire or public CLI change.

#### Group acceptance and delivery

Checked-in fixture cases must cover fresh/cold view, external churn and
disappearance, mixed relations, local native controls, local mutation while
external refresh fails, generation replacement, structural cycle rejection,
creation veto/unlinked windows, nested destruction, deferred frees and
allocation failures before/after native side effects. Cover menu subtree
rollback/attachment/destroy, callback exactly-once/zero-result distinction,
and a removed message retained exactly once. Tests use the selected real
provider and CCPU backing; independent synthetic NE probes do not modify
original media. A separate native churn process proves the external boundary.

Only after the complete group is connected, run owned background incremental
build and grouped regressions. Then real Win16 discovery/CBT, independent
WINMINE/SOL/WRITE frontiers, three style modes where applicable and Console17/
Window17. Retain prior failed SOL/F2 evidence; do not treat later passes as
causal explanations. Build/runtime artifacts stay under build, isolated
execution stages under the approved O:/tmp owner. Preserve assets/winnt.zip.

Perform the second-role diff/source review, documentation/link gates and
guest/mirror-diff audit. Seal one tested thirteen-image package; preserve
recoverable previous binaries, publish to assets/release and configured
O:/winnt/system32, verify hashes/PE identities and unchanged guest/config
companions, then commit/push reviewed main changes. Do not publish a partial
or regressed package. This delivers the repair group, not the remaining
WRITE/control/message/task-termination obligations of the complete T447.

#### E implementation and verified delivery

The candidate now copies the committed WND view through its existing owner,
refreshes local rows and explicit roots, and resolves new references in
call-local scratch. PID/TID observation metadata is attached to the existing
backing-lifetime record, not a second identity registry. Dead observations
are withdrawn with incoming edges; a disappeared external endpoint is
unavailable rather than rebound to another generation. Boundary edges to
such endpoints can become null without mutating native USER. Only external
edges can be cut to resolve a mixed sampled cycle; local-only cycles fail.
The worker independently validates full identities and terminating chains,
then commits captured fields without a second native-desktop stability scan.

Menu capture prepares complete child-before-parent trees and their cleanup
records before publishing any child. A copied batch contract resolves all
submenus and prepares storage before a non-fallible commit. Deferred physical
free records retain failed release obligations. Required local attachments,
owned menus and explicit mutation/callback roots remain synchronous; failure
of an unattached borrowed observation can retain its preceding complete tree.

The post-native failure boundary is explicitly worker fail-fast, using the
existing product convention for broken ownership, not opennt_exit_thread:
that latter path only exits a task and cannot protect the shared worker view.
The diagnostic records the publication/restoration stage and error, with
STATUS_ASSERTION_FAILURE and the error parameter in the fail-fast record.
It does not replay or turn an already consumed MSG/native result into a
normal API failure. This is a project adaptation failure policy, not a claim
that original NT4 failed this way or an original-source algorithm change.

The completed E group is S2 P13. observation-e-r5 passes the worker/WOW32
build and all12 boundary cases; observation-e-apps-r4 passes independent
guest discovery/CBT, SOL/WINMINE three modes, WRITE's existing frontier and
both17-route DOS matrices. observation-e-publish-r1 synchronizes and verifies
the13-image package at both prescribed locations. Only ntvdm/WOW32 change;
the46 guest/config files remain identical. Earlier r1--r4 failures and the
second-role review remain in the window graph audit. This delivers E, not
full S2/T447 closure or a claim that WRITE editing is complete.

Current implementation disposition: the continuation recorded at the end of
this plan supersedes the older blanket-freeze chronology below. Dependency-
complete repairs may proceed after their source review. The InitTask group
has passed its lifecycle transaction fixture; its new production registration
entry fixture is not yet linked (unrelated callback-table dependencies pull
the full WOW startup closure). This is a test-harness gap, not a runtime pass
or proven runtime failure. Do not add production stubs to make it pass.
The callback resolver group now removes the autonomous current-mode lease
route and compiles successfully; see the boundary-design implementation
update for its exact budget and remaining acceptance. S2 P1 32876c415 now
publishes the bounded menu/lifetime baseline; this does not close S2. The
window-graph audit records WRITE's improved startup and remaining contracts.

The owner accepts/closes T446 and admits the former queue head. Current
owns the sole active S2 brief after S1 delivery f950ffd38. This plan inherits W01 from the
[candidate](../../history/m0-td-retired-proposal-wow32-message-task-execution-001.md)
and the [WOW program](../../history/m0-td-retired-proposal-wow32-production-completion-002.md),
without resetting stable capability IDs or declaring inherited work complete.

The released runtime still uses modern USER message/reply transport. Owner
now approves evaluating original same-worker WOW-to-WOW SMS delivery as a
bounded design alternative. Native destinations, external callers and implicit
native sends retain an explicit interoperability obligation. Original MVDM
thunks and composable OpenNT task algorithms remain their owners. No second
scheduler, guessed private USER identity, guest patch or broad USER-server
import is authorized; production implementation awaits the integrated review.

## Sequence

Latest owner clarification permits clean project implementation when original
integration would impose excessive architectural complexity or error risk,
while requiring equivalent semantics. Original reuse remains preferred.
This supersedes the pending implementation-policy decision, not the reply,
reentry, lifetime or single-executor acceptance contract. Record the exact
original behavior, integration cost, replacement boundary and equivalence
argument before implementation. Do not equate different internal structures
with different semantics, or claim equivalence merely from successful apps.
No semantic-waiver approval is inferred. The integrated design brief and
mirror budget still precede production edits.

The preceding owner approval admits the bounded original SMS design evaluation
requested after the minimal-subset review. This supersedes the earlier
native-only research limit below, not the implementation freeze. Audit the
complete send/receive/reply/timeout/death and parameter-lifetime dependencies,
including how original pending sends are serviced during native waits/modal
loops. Do not treat a new queue plus a wake notification as a complete design.

Owner approval following the message-identity decision request admits only
design evaluation of actual native callback/wait/reply handoff with retained
original task selection and native transport. See the
[native execution design](t447-native-execution-boundary-design.md).
It does not approve implementation, hidden ordering changes, a second
scheduler or the previously rejected local SMS transport.

Owner subsequently approves researching explicit association-bearing envelopes
over native USER delivery and grants standing authority for similar necessary
design-research decisions. Do not ask repeatedly for that research boundary.
Retain original-source priority, immutable guest and the single original
scheduler. Deliver the requested integrated design brief and mirror-diff
budget before production implementation; research approval does not certify
envelope transparency or permit replacing native transport wholesale.

Owner's subsequent correction requires a system-wide T447 execution audit
before further implementation, not a sequence of individually discovered
patches. S2 remains the only active packet; its first phase now reconciles
the complete C01--C03/C09/execution-C10 graph, including S3 dependencies.
Existing unverified callback edits remain candidates, not delivery inputs.
No further production edits or runtime discovery runs precede that review.

The audit must enumerate selected build roots and registered entrypoints,
trace forward calls and reverse release/unwind paths, and record original
owner, current provider, state ownership, unavailable dependencies and
superseded autonomous logic. Classify each edge as fully traced, confirmed
gap, unresolved dependency or explicit external-owner boundary. Do not treat
symbol presence, a successful fixture or one repaired path as coverage.
Before implementation resumes, reconcile the inventory with all inherited
checklist rows and produce dependency-ordered repair groups with deletion
sets and acceptance cases. Unresolved inputs must be explicitly isolated;
they cannot silently become presumed-correct prerequisites. Single-person
second-role review checks the whole graph, not only individual patches.

Owner clarification: find recovery gaps primarily by tracing source, not by
repeatedly running tests to discover the next patch. Trace the original
caller/owner contract through selected production bindings, implementations,
and return/cleanup paths; enumerate missing and divergent edges and their
dependencies before choosing repairs. Tests are acceptance after connecting
new code, not the gap-discovery method. Already-started baseline observations
are retained as auxiliary evidence only and do not dictate implementation.

The owner further requires zero original-source diff where composable, or
the minimum necessary original-source diff. Do not author substitutes for
original logic that can be connected. Each proposed repair must first name
the existing original function, its selected/unselected body, and exact
dependency preventing direct composition; prefer connecting that body through
the smallest same-shaped seam. This applies to teardown as well as execution.
When original logic is proved composable, connect it and delete the equivalent
project-authored replacement in that same repair; do not retain duplicate
behavior or defer the replacement as future debt. Finding an original symbol
alone is not proof of composition: account for its actual state and lifetime
dependencies before declaring that condition satisfied.

| S | Scope | Required result |
| --- | --- | --- |
| S1 | Source-first recovery-gap inventory and dependency design. | Finite C01--C03/C09/execution-C10 original-owner/production-binding/implementation/cleanup matrix; classified missing or divergent edges, dependency order and acceptance cases. Existing E91/E92/E93 and application observations are auxiliary evidence. No production repair. |
| S2 | Callback and object/shared-view foundations; fixed F01--F12. | Resolve A1--A4 in the scope-freeze audit: callback restoration, non-WND execution-context proof, terminal refusal and native-return safety; retain object lifecycle and real guest evidence. |
| S3 | Basic standard controls/dialogs/menu dependencies. | Internal children, original EDIT storage/word-break/dialog DS and MENU-01 parser/graph/mutations; normal SOL/WRITE initialization, retained WINMINE. Promote prerequisite message work before this exit. |
| S4 | Full message identity/reply/reentry. | Real Win16/Win16 and both native directions, explicit/implicit mixed messages, early/duplicate reply, waits and nested execution; no semantic waiver. |
| S5 | Task lifetime and NT Monitor per-task termination. | Original hung/exit ownership, request-to-HTASK identity and reuse protection, sibling remains usable; explicit worker termination stays separate. Earlier cleanup is not deferred here. |
| S6 | Final acceptance and handoff. | Reconciled owned matrix, source/minimal-diff audit, same-package regressions, coherent publication and delivery; no unfinished implementation backlog. |

At this historical planning point only S2 was active. Current sequential
admission is recorded at the top of this plan and in CURRENT.md. Each stage
retains exact files, source recovery decisions and acceptance cases; no
unfinished implementation is moved to S6.

### Owner-requested S2 scope freeze at P15

The [closure audit](../evidence/m0-t447-s2-scope-freeze.md) is the controlling
remaining-work inventory, superseding vague historical "callback/WRITE gaps"
as an S2 exit condition. P15 is delivered; the audit changes no runtime bytes.
S2 cannot close: A1/A3 expose unchecked recovery/terminal edges, A2/A4 require
specific execution-context and completion-class proof. Implement their common
failure/lifetime boundary as one dependency-complete group, then test together.
The audit records exact source owners, evidence limitations and acceptance for
each blocker; no added feature or whole-subsystem rewrite is admitted.

The r10 review discharges A1's local proof gap, not its delivery gates.
r12 and early-exit-r2 now repair and prove the modeless-resource counterexample:
task-specific pfnWOWCleanup releases both dialog resources before original
guest resource release and exactly-once retirement. The late fallback is not
the normal cleanup owner. r13 and early-exit-r3 completed naturally with all
four ordering/twelve foundation/four guest cases passing. A4 receiver-thread
loss now passes held/unheld with error1400 and restored ownership. A1/A4 local
proof is complete, not delivered. Remaining blockers are A2 F07 context/frame
proof and A3 startup/exception/terminal ordering. frozen-sibling-r1 proves
normal modeless exit and same-worker WINMINE gameplay survival. The original TD
initialization guard is corrected after that safe pause; its focused rebuild
and guest rerun are tracked separately, not silently attributed to r13.
Finish only these assertions and existing delivery gates before S3; no new
subsystem feature is admitted.

At the naturally completed frozen-shell-r1 safe pause, the scope audit's
finite acceptance units supersede generic pending-context wording:
A2-I two-worker idle isolation; A2-S actual original guest Shell callback and
adapter exception unwind; A2-P selected print/network callback-provider
dispositions; A3-S real startup failure cleanup; A3-X original exception exit
and pre-CCPU retirement. Their owners, dependencies and exact exit assertions
are in the audit. Original-frame-r3 now proves controlled stale-alias/remap
and resolver-failure behavior; terminal-entry-r2 proves host-entry rejection
and the actual pre-CCPU adapter with a controlled CPU witness. Neither is
misrepresented as real guest failure acceptance. Shell native ABI/nesting,
incremental build and three guest regressions pass; publication remains P15.
Complete these bounded units as one remaining foundation acceptance group,
then the existing package delivery gates. No further feature admission or
semantic waiver is implied. S3/S4/S5 retain B/C/D respectively; S6 reconciles
completion rather than inheriting these remaining foundation defects.

shell-guest-r2 discharges A2-S's real guest success/failure/child/continuation
case through original RET_WINEXEC, not its exception-unwind obligation.
The scoped evidence records exact task/thread return identity. A3-S follows
original W32Thread InitTask retry exhaustion; A3-X follows W32Exception's
frame RET_FORCETASKEXIT policy, not the separate S5 hung-task entry.
frozen-exception-r2 now proves A3-X through the real original exception Close
response, exactly-once retirement/no later callback and surviving WINMINE
gameplay. Its original host EXIT_SUCCESS is distinct from guest DOS4CFF.
frozen-startup-guest-r2 now proves A3-S's seven original initialization
allocation failures, registered cleanup, actual native-thread exit1 and
surviving same-worker WINMINE gameplay. Native rollback/identity witnesses
cover the associated allocation and rejection assertions. A2-P now also has
actual print and Winsock callback/cleanup proof; the scope audit records the
observer last-error repair and its worker-only guest contrast. Two local units
remain: A2-I/A2-S, then existing delivery gates. This is bounded candidate
acceptance, not publication or a universal startup-failure claim.

S3 retains concrete EDIT/dialog/control/menu behavior and application functional
progression. S4 retains full message identity/reply/mixed-task reentry. S5
retains targeted termination, not ordinary teardown safety. S6 reconciles
completed work and does not receive implementation debt. A common execution
defect stays S2 regardless of which successor uses it or which file contains it.

## S1 inherited inputs and proof levels

- [T422 S3 checklist](../evidence/m0-t422-s3-message-task-checklist.md):
  preserve every unchecked capability, original taskman handoff and cleanup.
- [T422 lifecycle ledger](../evidence/m0-t422-s2-user-client-lifecycle-ledger.md):
  E91 native tests, E92 early-reply failure, E93 mock ordering are distinct.
  Current auxiliary reproduction records exit95 after early native reply
  returns114 but WOW execution remains with the receiver; see S1 evidence.
- [Coverage ledger](wow32-recovery-coverage-ledger.md) and
  [run protocol](m0-t422-s2-run-evidence-protocol.md): reuse existing audited
  source slots and test infrastructure; new outputs use build/M0-T447/S1.
- [T430 handoff](t430-non-wow-contract-plan.md#known-wow-handoff): G03 task,
  dispatch and callback-return proof belongs here. G03/G13 shared view stays
  W02; WRITE's initial provider investigation stays W03 until evidence proves
  a different owner. An OOM message does not establish heap failure.
- [T446 release evidence](../evidence/m0-t446-s1-carrier-visibility.md):
  accepted ca0abb7c4 package, independent prior frontiers and playable WINMINE.

The matrix records caller/provider, actual production wiring, exact test
entrypoint/input identities, normal and negative assertions, reentry,
cleanup, evidence level and remaining gap. Mock/native evidence cannot be
promoted into guest proof. Unavailable or unexplained outcomes remain open.
No runtime checks are claimed by this admission record.

## Phase and delivery constraints

### Approved individual WOW task termination

The owner explicitly approves both NT Monitor operations: select a WOW
worker to terminate the worker, or select a Win16 task and Delete that task.
S2 remains the only active packet. S5's implementation brief must include
the bounded NT Monitor/NTSRV/worker/WOW32 control and identity edges.
Suspension and individual DOS task termination are not included.

Reuse canonical VDMTerminateTaskWOW's task-targeted contract and
W32HungAppNotifyThread/WK32KillTask execution and cleanup, subject to the
selected CCPU40 dependency audit. Do not copy remote function pointers into
broker records, invent a guest exit algorithm, or use TerminateThread.
Original escalation can affect another current task or the whole worker;
targeted deletion must not do either without distinct confirmation.

The current MANAGEMENT_WOW_TASK projection contains WOWRECORD.iTask, a
BaseSrv request ID; the original terminator consumes TD.htask16. W32Thread
retains both as VDMInfoiTaskID and htask16. Bind at their actual owner with
worker/task incarnation checks; never cast the displayed number to HTASK16.
Audit guest-launched children, separate WOW and internal WOWEXEC explicitly;
the BaseSrv request list is not proof of an exhaustive guest task list.

Acceptance runs two real tasks in one worker, deletes either application,
observes task/thread/window/message cleanup and launcher completion, and
proves the sibling remains usable with the worker alive. Cover natural-exit
races, reused handles, duplicate deletion, nested sends, unresponsive tasks,
worker death and explicit worker termination. Request acceptance or the
global hung-event signal is not completion: W32DestroyTask signals that
event before resource/list cleanup. These are required cases, not passes.

### Integrated repair groups (design review, not implementation admission)

| Group | Original owner and change boundary | Required joint replacement / unresolved prerequisite |
| --- | --- | --- |
| Guest callback storage | Original protected-mode resolver and CallBack16; shared session lease mechanism | Remove mode-dependent callback address selection; resolve actual mapped storage, demand-load reentry, reserved lease slots and failure semantics together. No scattered unchecked-caller patches. |
| Callback execution and messages | Original taskman and native USER transport; callback registration/entry bindings | Replace fabricated outer-call association only with a proven receive/reply boundary. Acquire before the first guest access in native callback thunks, not just inside CallBack16. Exact receive association remains unresolved. |
| Task initialization and input membership | Original xxxInitTask/Recalc2; existing lifecycle and native input binding | Replace recalc-only attachment and embedded shared-queue assumptions together. Preserve original bounded retry; after init commit retry only notification. Partial native-link failure and full native-state equivalence remain design gates. |
| Task retirement and targeted deletion | Original W32DestroyTask/WK32KillTask/DestroyTask and hung-task path; existing native window retirement, worker and management boundaries | Complete guest-capable pre-exit cleanup before CCPU context release; release messages/input/task state once; add approved identity-bound task deletion without implicit worker kill. Depends on preceding groups. |

Each group must name superseded code in the implementation diff and pass its
real caller/guest acceptance; none is permission to implement an isolated
leaf while its group prerequisites remain unresolved. The detailed audit is
the source evidence, not a claim these groups are already fully designed.

### Runtime and publication

The investigation traces initialization and execution providers in source;
it does not repeatedly launch applications to choose the next repair.
SOL and WRITE must become normally initialized during basic functionality,
and display their usable normal interfaces during basic display; preserved
historical failures are only non-regression, never those phase exits.
An actual dependency on another queued owner is explicitly promoted in a
bounded packet, not implemented as a temporary local substitute.

S1 admission/closure documentation does not require a new runtime release.
Any subsequent production-code P requires original x86 /MT CCPU40 and affected
tests, all DOS17 routes, independent three-app frontiers and accepted package
regressions, thirteen-image publication to both prescribed locations, hashes,
commit/push and clean workspace before presenting it for owner acceptance.
# S2 implementation continuation: initialized-task notification

The owner's continuation removes the blanket all-groups freeze, not the
requirement for source-driven, dependency-complete repairs. The reviewed
registration/lifecycle group has no dependency on the unresolved SMS identity
design. Original `W32Thread` retries `pfnInitTask` seven times and destroys a
task on exhaustion. The project registration bridge previously committed
`xxxInitTask`, returned FALSE after a launcher-notification failure, then
rejected every retry because the thread was already bound.

Keep that original loop and destruction untouched. The existing lifecycle
carrier records the launch request and pending notification only after
successful original initialization. The registration retry resumes only that
pending notification, before style lookup or parent traversal. The callback
runs outside the USER lock. A call-frame token prevents recursive notification
and distinguishes task retirement/reallocation across the callout; completion
re-reads current binding rather than dereferencing a retained task pointer.
Completed or mismatched requests are rejected. No new registry or scheduler.

Source review of `OpenNtBaseServiceWowStarted` confirms generation, dispatched
task and parent-receipt checks; repeated notification sets the same event and
boolean, so replay after a lost RPC reply does not create another task.
The added mirror diff budget for this group is zero. Existing unverified
`wcall16.c` changes remain separate, not validated by this group's fixtures.
The new `start-notification` fixture links the production lifecycle and tests
identity rejection, recursive rejection, unlocked callback, seven failures,
subsequent success and rejection after commit. It does not establish guest
acceptance or registration-entry coverage; those remain required alongside
retirement and exception-path coverage before this group is considered done.

Local implementation result (2026-10-14): hidden build/fixture process 7828
finished with exit 0. Registration bridge compiled; the production-lifecycle
fixture emitted both `WOW_START_NOTIFICATION ... errors=0` and
`WOW_USER_TASK_LIFECYCLE errors=0 native_direct=4`, then
`WOW_FIXTURE_OK case=start-notification`. Evidence resides under
`build/M0-T447/S2/start-notification/` (`launcher-r3.log`, `stderr.txt`,
`build.log`, `result.exit`). The first attempt failed on conditional directives
inside the CHECK macro and was corrected. The second returned zero but lacked
the new marker on stdout; the third uses stderr and requires that marker.
The fixture retains existing /FORCE:multiple and fixture page-domain/RPC seams;
this proves the tested lifecycle transaction, not an actual guest startup or
an RPC failure injected through registered_init_task. No publication or S2
closure is claimed.

## Cross-workstream dependency disposition draft

Historical draft retained for traceability. The approved audit below replaces
its proposed numbering and transfer boundaries, including reached owner-draw
menu callbacks; it is not a second current plan.

This is a design response to the owner's question about moving prerequisites
from later T packages. It does not renumber S tasks, close S2, remove Queue
entries or admit additional production work. Current remains the authority
for already promoted repair groups. The existing W/C identifiers remain
stable; moving delivery responsibility must not create a second provider.

| Existing owner | Source-established dependency and proposed bounded transfer | Retained later work / acceptance boundary |
| --- | --- | --- |
| W02, C04--C07 and object C10 | WND/CLS identity, names and shared data consumed by original USER16; first-callback visibility, native standard-class association, creation rollback and destruction required by W01. Current already admits specific class/name/storage/projection prerequisites. | Do not claim all W02 complete: external/system/other-task objects, host-originated mutation, geometry, stale reuse and all direct readers still require reconciliation. Any row actually needed for the transferred paths moves with its failure/update/cleanup obligations, not merely its happy path. |
| W06, C08 | Original W32InitDlg/dialog callback ownership, template child WW/CLS, native standard controls and the original EDIT consumer dependencies needed for basic execution. Current admits callback-scope repairs; full dialog/control integration is still open. | Broader keyboard/caret/input operations, hook registration/removal and timers retain their owner unless an exact dependency is proved. The admitted common hook callback-entry repair does not complete all hook functionality. |
| W03 | Original EDIT LocalAlloc/ReAlloc/Lock/Unlock/Size/Free callbacks and dialog shared Edit DS lifecycle, only as reached by the original control/dialog implementation. Reuse original W32Local* and Global* callbacks; no second heap. | General module loading, alias families and module retirement remain W03. Its initial SOL/WRITE diagnostic assignment is not evidence of a heap defect; transfer a proven failed provider, not the OOM symptom. |
| W09 with W02 data publication | MENU/ITEM graph and window-menu association read locally by original USER16, including mutation and retirement. Current already promotes MENU-01 and the named direct-data dependencies; original resource-loading/conversion owners remain reused. | Complete icon/cursor/bitmap conversion, owner-draw/accelerator families and unrelated menu refinements remain W09. Any mutation reached in the transferred graph must be handled now, not deferred as a visual refinement. |
| W05 | Existing class-menu/template resource services are dependencies to reuse. No additional resource-loading defect is established by the latest class projection results. | No blanket transfer of find/load/lock/unlock/free. Promote a missing original boundary only with its caller, exact failure and lifetime evidence. |

W07/W08 display/font work and optional services remain outside this draft.
This does not waive already accepted display/gameplay or any earlier-stage
error handling. W19 cannot receive a failure cleanup path necessary to make
one of the transferred capabilities safe. Three-app startup results are
mandatory evidence, not a replacement for the API/message/lifetime matrix.

The proposed six-stage delivery shape is: retain delivered S1; execution and
object foundations; standard controls/dialog dependencies; full message and
reply handoff; task exit and individual termination; final integrated audit.
These are proposed stages, not newly admitted S identifiers. Existing S3's
approved single-task Delete requirement is retained if numbering changes.
Neither this draft nor a future split certifies local fixture results as a
deliverable. Every production P retains its runtime/publication gates; final
acceptance cannot become a bucket for unfinished implementation.

Before adopting the draft, reconcile each transferred capability with the
source inventory and mark its implementation owner, remaining producer/update/
release gaps, exact guest acceptance and deletion set. Update Current, this
sequence, the program ownership table and affected candidate proposals/Queue
descriptions together. Do not delete an entire candidate because one subset
has moved, or leave two documents assigning the same implementation twice.

## Owner-requested cross-T planning audit

### Audit status and evidence level

Owner approves this audit and its bounded transfers on 2026-10-14. This
section supersedes the preliminary transfer sketch and old S2--S4 sequence.
The active packet is still S2; S1 remains delivered. The owner additionally
requests an audited development checkpoint of all dirty code/evidence before
further implementation. That checkpoint is not a production P or release.
No residual queued package is removed or declared complete by this adoption.

Inputs reviewed: Current, Queue, the W01--W20 program ownership/priority
table, candidate scope/dependency sections, the existing T447 sequence,
the stable coverage ledger, and the S2 source-boundary evidence. The latter
traces original wuwind/walias/createw, dialog/Edit and menu readers through
their current bindings. This is a planning/dependency audit, not a new audit
of every API implementation or proof that all runtime gaps have been found.

### Findings

1. The ordered T split is not a valid strict runtime dependency chain. W01
   assumes W02 foundations, while W02 consumes W01 callback execution. That
   cycle is a planning dependency, not proof of a runtime deadlock. Missing
   W02 foundations must be delivered with the earliest execution consumer.
2. Current S2 includes object/menu/control prerequisites and initialization
   work absent from its short sequence row; S3 also names initialization and
   callback retirement. Admission detail and high-level scope have diverged.
3. Original direct USER16 readers prevent treating shared data as a later
   visual improvement. GetClassName/GetMenu/GetDlgItem require valid producers,
   updates and retirement before ordinary guest code can use those objects.
4. W06 and W09 mix foundational consumers with broader interaction/resource
   completion. Deferring their entire packages delays basic execution; moving
   their entire packages into T447 would unnecessarily expand it.
5. Generic SOL/WRITE OOM diagnostics do not select W03. Transfer the diagnosis
   coordination to the basic-execution milestone, then assign each demonstrated
   failing provider explicitly. No speculative memory-manager rewrite.
6. Every-P regression, phase acceptance and whole-provider acceptance are
   different gates. Requiring all later capabilities before every early P
   makes staged delivery impossible; conversely an inherited error frontier
   does not satisfy the basic-functionality phase. Preserve per-P accepted
   behaviour and require normal SOL/WRITE initialization before closing that
   phase. A replan must state these gates, not silently weaken Current.
7. Whole-closure/minimization work is not a destination for duplicates found
   here. Composable originals displace their autonomous substitutes in the
   same repair. Those later global audits retain only their broader coverage.

### Complete workstream disposition recommendation

Transfer means delivery responsibility, not moving source into another
component or copying an implementation. W keys remain provenance/ownership
identifiers. No row below asserts runtime completion.

| Owner | Recommendation | Exact boundary retained outside T447 |
| --- | --- | --- |
| W01 | Retain full execution/message/reply/reentry and task obligations in T447. | None of the existing W01 obligations is dropped. |
| W02 | Move the dependency-complete object foundation used by basic execution: WND/CLS/desktop/handle identity, direct reads, first-callback publication, updates reached by those readers, stale reuse, rollback and destruction. | Keep residual system/native/external-object and geometry cases only if source review proves them independent of the transferred paths. Do not claim a whole C04--C07 row closed by a narrow test. Retain the candidate until all residual rows are explicitly classified; do not delete it merely to simplify Queue. |
| W03 | Move the reached EDIT local-memory/dialog-data-segment integration with W06 controls, using original callbacks and existing allocation owners. Coordinate SOL/WRITE failure attribution in T447. | General module/loader and unrelated alias families remain; an unknown startup failure is unresolved, not automatically moved here or accepted. |
| W04 | Reuse existing file/environment/OEM behaviour. No new transfer proved. | Complete file/directory, non-ASCII/OEM and rollback coverage remains. Promote a concrete startup dependency only if traced. |
| W05 | Reuse original resource loading for classes/dialogs/menus; repair only an exact missing prerequisite if demonstrated. | General lookup/load/lock/unlock/free and format-independent resource coverage remains. |
| W06 | Move basic dialog lifecycle, standard-control/internal-child integration, EDIT callbacks and their cancellation/release. Keep admitted hook callback-entry repair in T447. | Broader input/caret/keyboard, full hook registration/removal and timers remain; callback entry alone does not complete these families. |
| W07 | Reuse verified GDI services and preserve existing accepted drawing. | DC/drawing/bitmap/palette completeness stays in basic/comprehensive display; no entire-family transfer from an empty/error window symptom. |
| W08 | Retain later font/text/metafile completion. | All selected typography/metafile obligations remain; do not confuse Win16-style font styling with WOW font semantics. |
| W09 | Move MENU-01 graph/direct-reader creation, mutation, callback visibility, failure coherence and retirement required by execution. | Unrelated icon/cursor/bitmap conversion, accelerator and display refinements remain. Owner-draw callback/data reached by transferred menu operations is not deferred merely as visual work. |
| W10 | Retain clipboard package. | Conversion, delayed rendering, ownership and task-loss obligations remain. |
| W11 | Retain DDE package. | Conversation/reply/data and peer-death obligations remain; W01 generic messaging is a dependency, not DDE completion. |
| W12 | Retain Shell/layered Registry package. | No global Registry mutation or duplicate Shell provider is admitted. |
| W13 | Retain Winsock package. | Async/network/cancellation coverage remains. |
| W14 | Retain COMM package. | Serial/device and unavailable-hardware dispositions remain. |
| W15 | Retain printing/spool package. | Loader dependence on a companion module, if proved, does not imply full printing must be implemented before basic execution. |
| W16 | Retain multimedia package. | Original SOUND limitation and remaining device/callback coverage remain. |
| W17 | Retain ToolHelp/debugger package. | NT Monitor task deletion is an explicitly approved W01 product operation, not wholesale ToolHelp/debugger completion. Reuse verified identity mechanisms without duplicating them. |
| W18 | Retain ordinary common dialogs and OLE, still separable from one another. | Basic dialog-template/control support moves via W06, not the complete file-picker/OLE services. |
| W19 | Bring only failure/terminal handling required by the current executing paths with those paths. | Remaining WOW hard-error responses stay here; share the original hung-task mechanism with T447, not a second terminator. |
| W20 | Retain whole-provider acceptance. | It receives completed owner evidence, never missing implementations. Three-app success alone does not satisfy its nineteen-family prerequisite. |

The window-residue investigation remains separately queued unless its exact
cause is traced to a transferred object/execution defect. The everyday
usability checkpoint remains distinct from T447's startup/execution gates:
editing, save/reopen, clipboard and full display are not all moved into T447.
The general error-response proposal must reuse any WOW exit mechanism proved
here and keep its DOS/other response work. Global closure recovery and
minimization reuse this audit's evidence rather than repeating completed
research. Windows3.1 Setup, external launch-loader and DOS-hosted Win3.1
performance proposals have no newly proved dependency and remain unchanged.

### Recommended S boundaries and prerequisite gates

These are approved replacement boundaries, not concurrent active packets.
The six-stage shape remains useful only with the following explicit exits.

| S | Complete delivery boundary | Required exit and limits |
| --- | --- | --- |
| S1 | Preserve delivered source audit. | Keep f950ffd38 and all later corrections; do not rewrite its historical evidence into a full-runtime pass. |
| S2 | Callback execution foundations plus required object/shared-view ownership. | Original resolver/entry scope, class/window creation, first callbacks, mutations, failure unwind and normal retirement connected in production; real guest boundary evidence, not merely nine class projections. Startup and teardown must be paired. |
| S3 | Basic standard controls/dialogs and menu dependencies. | Native/internal children, original EDIT storage/word-break/dialog DS, MENU-01 graph and original parser/mutations connected; normal SOL/WRITE initialization and retained WINMINE behaviour on the ordinary package. Any message dependency needed to achieve that milestone is scheduled before this exit, not deferred because of the table order. |
| S4 | Full message identity/reply/reentry closure. | Real Win16/Win16 and both native directions; explicit/implicit mixed messages, early/duplicate reply, waits and nested execution with the agreed semantic contract. No inferred ordering waiver. |
| S5 | Task lifetime and approved individual termination. | Reuse original task/hung/exit logic, identity/handle-reuse protection and sender/window/resource release; deleting either of two real tasks leaves the sibling usable, with separate explicit worker termination. Basic cleanup from earlier S stages is a prerequisite, not postponed here. |
| S6 | Final T acceptance and handoff. | Reconcile owned capability rows, remaining candidate scopes, source/minimal-diff deletion audit, same-package regressions, publication/hashes and delivery. No new runtime repair backlog is assigned here. |

Internal repair groups are not new S tasks: their tests do not independently
authorize publication or reset the baseline. Split a stage further only when
its independent production contract, exact acceptance and delivery boundary
are demonstrable. Merge adjacent work when neither can be correctly accepted
without the other. This avoids both the current unbounded S2 and a sequence
of one-helper S tasks. Current now carries the adopted S2 exit; no
retroactive closure or runtime acceptance is implied.

### S4 P2 dependency checkpoint and remaining closure

ADAPTER-WOW-092 is the finite performance implementation after the provider
profile: derive sorted owned-CLS addresses once per complete full-view copy,
then binary-search that call-local input instead of walking class_allocations
per WND. Existing list/backing remains authoritative. Single/retained reads,
cold/empty class lists, non-owned CLS and noncanonical names keep the original
scalar route. Allocation failure falls back to that same route, not a new
failure or weaker validation. Menu-only copy must not acquire this dependency.
Seal the current091 source/objects/images first. Implement all full-copy and
scalar callers together; compare actual CCPU full rows against independent
single reads, including canonical/noncanonical/non-owned inputs, invalid names,
retirement/reuse and LastError, before one grouped build/regression/performance
decision. No original algorithm, mirror, guest, private export or wire change.
The prior0102 failed whole gate remains a delivery blocker, not a waived risk.

092's fresh whole gate now stops earlier at actual controls-Off: phase4/errors0
then a native SetFocus wait from original combo WM_LBUTTONDOWN times out.
Preserve the exact candidate/trace/listing/MAP and failed whole result. Audit
the original taskman queue-wait/receive order against modern native system/
sent-message delivery and existing callback owner parking before selecting
the finite M1 repair. Do not raise the timeout, patch original combo, remove
focus/capture assertions, infer sender identity from a target or retry until
green. Required proof distinguishes a scheduling wait cycle from a sampled
stack alone, covers pending native notifications while another task is inside
native code, and retains posted/filter/WaitMessage semantics, task locks,
nested returns, original scheduling, local publication and failure cleanup.
This is an existing M1/M3 foundation defect investigation, not a new S or
permission to alter the frozen candidate before preserving it.

ADAPTER-WOW-093 implements that finite native wait/notification group. On a
native queue wake, dispatch sent notifications outside the USER data lock
before the original scheduler rescan. Reuse the existing borrowed native
execution frame and callback admission/parking; a frame entered without WOW
execution returns to the scheduler without publishing as if guest execution
had resumed. Publish through existing graph/client/menu owners when original
DirectedYield, WaitForMsgAndEvent or WaitMessage actually returns to an owned
guest continuation. GetMessage already does a full native peek before return;
UserYield already performs original ReceiveMessages. Do not duplicate them.
Keep startup's original no-receive boundary explicit during xxxInitTask.
Remove receive->sync's redundant unfiltered peek: production has no other
sync consumer, queue creation is initialization-owned, and received-bit sync
is metadata only. Keep PM_QS_SENDMESSAGE/PM_NOREMOVE/PM_NOYIELD, original wait
flags, posted/filter/change-bit semantics, task locks and all native results.
Add a registered two-task indirect native-send witness while the sender
retains inline ownership, plus posted/quit/hook and wait-return tests. Link
the same new witness against sealed old owner objects for a fixed negative
control, without rebuilding or modifying those objects. Include092 SEH cleanup
and actual controls/dialogs/common-dialog/application/DOS floors in one fresh
grouped build and verification. No mirror, guest, wire or private export change.

The first complete093 cohort passes correctness but its fixed ABBA timing does
not improve. Hold publication and let its current owned product run finish.
Seal it before revising the finite return boundary: record an outstanding
native-wait publication only when end_wait actually omitted it, discharge on
successful full publication, and refresh at an owned scheduler return only if
that obligation remains. This is control-flow bookkeeping, not a second
window authority or guessed dirty cache. Preserve exception/LastError, LIFO,
startup, original task locks, current guest-return visibility and the proven
indirect-send/posted-Hook fix. Rebuild and verify the whole changed closure;
retain the unsuccessful timing cohort as evidence, not a publishable win.

The original input_plan is nonnull exactly across xxxInitTask/finally; reuse
that lifetime instead of a duplicate initializing flag. The terminal r4
product group fails at the new scheduler publication site during native modal
teardown. Failure-only copies narrow it to the late own_window/GWL_WNDPROC
check inside local projection; do not bypass that security/lifetime check.
The selected refinement only avoids publication when no omitted wait work is
outstanding; failure still refuses guest return. Preserve the complete r4
failure seal. Test exact old/new publication-helper bodies for no-obligation,
native continuation, successful ordinary discharge, failure and SEH retention.
After the whole changed closure and focused execution checks, run controls3
and the formerly failed modal3 FIRST. Only if they pass, run fixed P9/new/new/P9
timing, then remaining full release gates. Do not spend the full DOS/application
matrix again before checking the known failure or treat measurement exit0 as
a performance verdict. This changes verification order, not required gates.

The owner performance follow-up profiles the existing P9 provider graph path
as one named diagnostic: capture, chain normalization, full projection, root
refresh and commit. Reversible source copies and inclusive counters must not
change original algorithms, refresh boundaries or production outputs. Require
ordinary/sampled/private actual input and normal-retirement controls; retain
observer brackets and nested-cost limits. M4 timeout ten-case completion and
M5 eleven-row native death-query negative evidence are recorded in the S4
audit, not substituted for remaining M1--M6 proof or091's failed whole gate.

The bounded execution/identity group reuses original task selection, full-HWND
conversion and class-unregister clients; it removes target-based pseudo-SMS
identity. Its source/positive/negative/normal-retirement evidence and coherent
publication are in the [S4 audit](../evidence/m0-t447-s4-message-source-audit.md#p2-native-modal-proof-final-delivery-and-second-role-review).
This group does not satisfy the complete six-family S4 exit by itself.

The remaining dependency order is unchanged in scope:

1. Pair native extension/generic thunk calls, original CallBack16 frame entry,
   explicit native Yield and fault/resource/terminal reentry as the next complete
   M3/M4 group. Retain original argument conversion, callpr32 assembly, FPU and
   callback algorithms; do not add descheduling before raw arguments are safe.
2. Complete implicit sends plus cross-worker and external-native process/both-
   bitness interaction. The passing native peer is another thread inside the
   same worker, not evidence for those external boundaries.
3. Complete converted-data, reply/wait/timeout, failure/death and nested lifetime
   obligations against the original converters and native USER contract. Two
   string copybacks and native scalar reply cases cannot close every structure
   or interrupted call.
4. Reconcile M1--M6 row by row against exact production callers and actual guest
   evidence, preserving ordinary application/DOS/logon floors. Only then close
   S4 and admit S5's separate individual-termination/NT Monitor work. Basic
   startup/callback/normal-retirement defects remain S4 prerequisites, not S5
   deferrals.

These are dependency groups inside the admitted S, not new task allocations,
semantic waivers or replacements for the full WOW32 objective. Original guest
immutability, approved modern delivery/reply and every recorded limitation
remain in force. No new private layout, helper window or transport is selected.

### Residual stutter source-led priority

Owner now accepts performance as stable and explicitly resumes S4 functional
completion. Freeze the performance lane: no more timing/sort/cache experiments.
P13 delivers the composed095/096/097 correctness cohort and coherent13 package;
preserve the unexplained WRITE-All first snapshot and0102 risk. The bounded
COPYDATA constructor/provenance/caller/finalizer group passes, not all M4.
Continue cross-worker/native boundaries, remaining converted-data/failure
coverage and the fixed M1--M6 reconciliation. S5/S6 remain unchanged.

Earlier performance-lane admission below is historical, superseded by that
owner freeze; it does not authorize another timing/sort/cache experiment.

The renewed owner symptom takes priority over the admitted but unimplemented
COPYDATA095 group.096 completes already-owned view reads via080's existing
bounded synchronous RAM service; no boundary/freshness reduction or extra
cache. Cover owned slot/borrow/graph preparation and retirement as one batch;
arbitrary guest/link/class pointers retain scalar semantics. Exact-body
operation/identity controls, actual CCPU graph/lifetime cases and fixed ABBA
input timing precede full required gates/publication. Record actual results,
including an inconclusive/no-speedup outcome; do not call a correct mechanism
the residual-stutter cause merely because its tests pass.

### Adoption checklist and independent review

097 is the bounded execution gap exposed by096's strict common-dialog gate:
pair ChooseColor/ChooseFont/GetOpenFileName/GetSaveFileName/FindText/
ReplaceText/PrintDlg native GUI leaves using the existing execution scope.
Keep original conversions, hooks and cleanup; no mirror or guest modification.
Both last-delivered P12 and096 hang at first FindText in a fixed four-run
comparison. This excludes096 as the introducer in that experiment, not other
causes. Native cross-task callback ownership, typed failure/SEH/LastError,
original-object binding and unchanged real guest lifecycle form one group.
Do not publish while this gate fails or claim a WINMINE speedup from its repair.

After delivered P12/3ce9b7d0b, ADAPTER-WOW-095 is one bounded S4 M4 group:
retain both original COPYDATA algorithms and their single CPDATA provenance
list; pair header/data/node acquisition, nested borrowing, constructor failure,
native-procedure forwarding, native-call/callback unwind and release. Complete
the actual window/dialog/CWP/filter and guest API caller closure, including
NULL-HWND-success versus converter-failure distinction. Original per-operation
flags and Hook recursion state become thread-local/scoped private working
state, not a new USER authority. Use existing call scratch for COPYDATA
ownership and captured release identities. New adapter code owns only finalizer
mechanics, not conversion or routing. Initialize synchronous fFree producers
from the selected dispatcher contract, with comparative evidence already in
the audit. No helper window, manager, guest edit or new semantic concession.
New negative-code Hook policy, broad DDE behavior and unrelated converters are
not absorbed; complete M1--M6 still remains required before S4 closure.
Finish this whole source group and its unit/real-guest/fault witnesses before
one background build/acceptance cohort; preserve P12 for rollback/comparison.

The continuing S4 performance lane admits ADAPTER-WOW-094 only after sealing
the terminal093 candidate: remove the overwritten initial native sample of
exact required roots inside project_graph. Reuse its existing transaction
index as full-identity marks, then clear/rebuild it before normal graph use.
Final ordered required captures, non-root local refresh, explicit payloads,
closure validation, failure rollback and guest-return publication remain.
No new cache, mirror/guest diff, concurrency promise or release waiver. The
source audit records exact-body negatives and the composed acceptance scope;
prior WRITE-Off failure stays unlocated and strict release gates remain.

The single-person second-role review checks this recommendation against the
original request: original code first, minimum mirror diff, source-led gap
identification, no guest change, no hidden second scheduler, and no discarded
unresolved message or task obligation. The audit changes no mirror or runtime
code; implementation diff budgets remain group-specific and are not zeroed
by moving a workstream. Preserve the current uncommitted implementation and
its proof levels, including staged helpers not yet production-wired.

Adoption updates Current's one active packet and per-stage exit, the sequence
above, program ownership and phase tables, and affected proposals plus Queue
descriptions in one planning change. For each transferred stable row, record
one implementation owner and test entrypoint; residual broad rows remain open
with their remaining cases. Reconcile the general error-response overlap and
NT Monitor versus ToolHelp boundary. Only delete a candidate when no remaining
capability is assigned to it; no deletion is justified by this audit alone.
Do not announce S2/T447 delivered or publish the staged runtime as a planning
side effect. Approval to audit is not acceptance of the new runtime or of a
relaxed message-ordering contract.

### S4 bounded borrowed-Console close ordering

Owner reported a reproducible host-side lifetime fault outside the WOW message
algorithm: `cmd.exe -> run16 command`, followed by NTMON deleting its NTCON,
can return to the parent CMD with raw input until Enter.  The initial trace
already showed cooked input mode restored (`0x1f7`), disproving a mode-bit or
flush explanation.  The actual fault is that management close stopped the
worker first, so the live NTCON Window channel became EOF before NTCON had
selected the borrowed Console.

The bounded host repair retains the scalar workerless-frontend wire shape and
adds named host-only values: final close and pre-close `RETURN_CONSOLE`.  A
management-close root first drains admission, requests that NTCON synchronously
leave Window mode while its channel is live, and waits for the normal frontend
restored acknowledgement.  It then sends the existing authenticated worker
close, and only afterwards publishes final close.  A failed acknowledgement
still attempts the requested worker close but reports failure.  This is not a
delay/retry policy, scheduler, guest change or changed original DOS
`ResetConsoleState` behavior.  No-worker and ordinary retirement paths remain
on their existing final-close route.

Source review also removed a competing worker-registry immediate-root-close
writer: the existing lifecycle deadline is the sole authority for ordinary
workerless frontend retirement.  This correction adds no guest, guest-media,
mirror, public ABI or protocol-layout diff.  The final r3 full build passes
all 13 product images plus the changed observer and verifies 1,344 unchanged
intermediates in the second pass; the BaseSrv lifecycle matrix passes.  A
noninteractive automation desktop cannot expose `LibKvmWindow`, so its visible
CAF witness ends at `find-kvm` after both prompts are ready and is expressly
not counted as a product pass.  The exact final identities, publication proof,
and manual owner-acceptance route are in
`docs/etc/evidence/m0-t447-s4-p4-ntcon-caf-close.md`.

#### P4 close-transaction audit correction (`a9bc337fd` plus staged repair)

The preceding initial repair is insufficient for the active candidate.
`frontend_close_draining` accidentally made the ordinary workerless sweep
treat an attached worker as detached, permitting worker `shutdown` before
NTCON's `RETURN_CONSOLE` acknowledgement.  It also had no durable advance
after timeout, while NTCON could continue to present graphics after its
acknowledgement.  These are project-owned ordering defects, not guest behavior.

The staged implementation gives NTSRV one durable transaction.  While draining,
the ordinary sweep retains the root as attached.  Before acknowledgement it
sends no worker instruction.  After acknowledgement it retries only the
authenticated `console_close` instruction until matching CUI workers exit;
only then is final close published.  If NTCON dies first, the failure remains
recorded and the same Console-close route is used—admission is not reopened and
generic shutdown is not substituted.  NTCON freezes local presentation before
`return_done`; late video/display requests cannot recreate CAF.  Teardown keeps
the first error but still attempts independent buffer, palette, cursor and
input-mode restoration, retaining storage when a live channel cannot join.

Required verification includes the drain/sweep race, delayed worker exit,
failed return plus frontend death, late video after `return_done`, partial
duplicate-handle cleanup and failed native completion returning the launcher
Console.  No publication or P4 closure is permitted until that matrix and the
actual CAF route run.  The current noninteractive canvas failure is retained
as an environmental non-pass.

All production waits within that authenticated frontend lifecycle now use the
single shared `OPENNT_FRONTEND_LIFECYCLE_TIMEOUT_MS` contract, fixed at ten
seconds: admission, workerless grace, startup acknowledgement, management
return acknowledgement, ordered Console-close completion and NTCON channel
join/return.  Test-only polling deadlines remain observations, not alternate
product close policies.  The outstanding manual symptom is further narrowed:
an externally hosted NTMON can delete the same CAF frontend and return cooked
Console correctly; the failure requires NTMON itself to be hosted by the CAF
frontend it asks to close.  The remaining investigation must preserve that
self-hosted versus external-hosted distinction.

### S4 lifecycle reopening: reservation delivery and close semantics

This is the current task-allocation authority for the host lifecycle portion
of S4.  It supersedes the preceding closure/reallocation claim, which remains
historical chronology only.

The committed initial split correctly records `WIN32_CUI`, `WIN32_GUI`,
`WIN64_CUI` and `WIN64_GUI` in an authenticated NTSRV reservation and starts a
resident CUI carrier or a one-shot GUI launcher accordingly.  It does not,
however, complete GUI delivery: `SubmitNativeRequest` and its queue helper
still select through the old CUI-only command-worker routine.  A GUI request
therefore has a valid reservation and launched `ntvwm --gui-launcher`, but can
fail before `GetNextNativeCommand` with `ERROR_NOT_READY`.

P1 repairs that finite chain without making native workers interchangeable.
The reservation remains the sole authority for worker kind and native class.
The submit path derives those facts from the caller's authenticated reservation
and retains only its exact registered worker generation: CUI maps only to a
matching resident CUI worker; GUI maps only to the matching one-shot GUI
launcher.  Queue delivery uses that retained generation, and `BindNativeTarget`
continues to validate the suspended target's actual machine/subsystem before
resume.  After a successful GUI bind/startup acknowledgement, NTSRV retains
only a pinned observation handle, exit fact and read-only Direct/Observed
record; it never owns, closes or terminates the GUI target.  Launcher rundown
clears only launcher/reservation state, not the target observation.  Failed
admission, timeout, launcher death or binding failure releases the reservation
or pending receipt/handles exactly once and never reports startup success.

P2 gives NTVWM-CUI two explicit semantic entries:
`ntvwm_close_for_console_shutdown` and
`ntvwm_close_for_worker_shutdown`.  Both may ultimately use one guarded
carrier-teardown helper, but neither service instruction is inferred from the
other.  Console-close applies only to NTVDM-DOS and NTVWM-CUI; worker-close
applies to NTVDM-DOS, NTVDM-WOW and NTVWM-CUI.  GUI launchers receive the same
worker-base management notifications but NTVWM deliberately no-ops them: they
have no carrier or target ownership.  The worker-base watch still orders close notifications;
the first terminal transition owns physical Console cleanup and the other sees
the completed transition, preventing double close, deadlock and parent-input
handoff corruption.

The lifecycle contract is deliberately carrier-based, not a second scheduler.
Only two classification facts cross the Run16--NTSRV--worker-base boundary:
the executable family (Win16 selects NTVDM; native selects NTVWM, with the
actual PE machine still revalidated at bind) and `IS_CONSOLE_APP`.  The
resulting ownership matrix is fixed for this S4 repair:

| Carrier / target | Console-close | Worker-close | Task-close | NTSRV loss |
| --- | --- | --- | --- | --- |
| NTVDM-DOS | original console-close then worker exit | original DOS-worker exit | unsupported | original worker-base exit path |
| NTVDM-WOW | unsupported / irrelevant | original WOW-worker exit | original WOW task termination; worker remains | original worker-base exit path |
| NTVWM-CUI | `ntvwm_close_for_console_shutdown` | `ntvwm_close_for_worker_shutdown` | unsupported | NTVWM worker-base exit path |
| NTVWM GUI launcher and its native GUI target | notification delivered to launcher and deliberately no-op | notification delivered to launcher and deliberately no-op | unsupported | launcher has no persistent carrier; GUI target remains an ordinary host process |

NTSRV manages the first three carrier classes.  A native GUI target is not a
managed worker: it is only a verified, read-only Direct/Observed record with
an observation handle and exit fact.  Neither NTSRV nor NTMON owns a close or
terminate action for it; Task Manager remains the host owner of that action.
`worker-base` dispatches its generic management notifications and does not
infer CUI/GUI policy.  NTVWM interprets the notification according to its
already-authenticated `IS_CONSOLE_APP` role.

No guest source, guest media, guest binary or OpenNT mirror diff is part of
P1/P2.  Complete product build, focused positive/negative lifecycle matrices,
coherent thirteen-image publication to both destinations, deployed hash check,
review, commit and push are mandatory before this bounded lifecycle work can
be called delivered.  The original S4 M1--M6 WOW32 message/identity/reply/
reentry inventory stays in S4; it is not moved to S5 by this repair.  The
former S5 termination/NT Monitor scope and later allocations retain their
existing numbering until a separately approved reassignment.

Implementation evidence (2026-10-20): `basesrv-reservation-test` passes the
reservation kind/type and stale-generation negatives.  The service matrix
passes native copied command, authenticated independent CUI carrier,
read-only GUI observation, frontend-close, management worker-close and
unfinished-worker-exit cases.  The management fixture verifies that a GUI
target cannot receive a close action and that its real host exit—not launcher
rundown—owns completion.  `Test-FullComponentBuild` build-r7 passed all
thirteen x86/x64 images and its second build preserved all 1,326 intermediate
records.  The coherent13 manifest built from `assets/winnt.zip` staging was
published and SHA-256 matched at both `assets/release` and
`O:\winnt\system32`.  This proves the bounded host lifecycle repair and its
package identity; it does not claim the remaining S4 M1--M6 WOW32 work is
closed.

P3 is a bounded code-quality correction to that same lifecycle path, not a
new feature or a reopening of guest behavior.  Its fixed scope is three
coupled facts exposed by the source audit: (1) the native-control request
operation is an explicit two-value wire field (`launch` or `parent-resume`),
so payload length is validation data and never selects a route; (2) the
pending native record's GUI/CUI state is read only after the exact registered
worker is selected from the caller's authenticated reservation, then checked
against the frontend-capability contract (GUI has none; CUI has one); and (3)
`CompareObjectHandles` is resolved once while NTSRV is created and stored as a
service capability.  All users consume that one checked capability rather than
independently probing KernelBase and deciding a fallback.  A host lacking it
fails service startup with `ERROR_CALL_NOT_IMPLEMENTED`; there is no approximate
handle-identity fallback.

P3 updates every client/server declaration and focused protocol test, including
malformed operation/payload combinations and authenticated CUI/GUI-capability
polarity.  It preserves reservation-exact selection, the `BindNativeTarget`
machine/subsystem recheck, direct GUI observation-only ownership, and existing
close semantics.  It adds no guest or OpenNT mirror diff.  After the whole
group is built, focused tests and the required full-component/package gates run
under the execution rules before publication, commit and push.  The internal
IDL remains at the product's existing v47 identity: this is an atomic package
contract update, while the established product-version gate rejects mixed
client/server releases; a gratuitous RPC interface-version divergence is not
introduced.

P3 completion evidence (2026-10-20): the final thirteen-image x86/x64 build
completed with 1,343 retained intermediates and a no-work second pass.  The
isolated Control run passed the actual client/bootstrap/rejection/timeout,
worker-loss, monitor-RPC, reservation, GUI-launcher, GUI-survival and protocol
negative gates.  The strict `run16 command` ConPTY DIR gate failed identically
against the pre-P3 deployed `O:\winnt` package and the candidate: both launch
NTVDM but never present the first DOS prompt.  It is therefore an existing
terminal gap, transferred to S5 with its comparison evidence; it is not a P3
regression or a passing claim.  P3 adds no guest or mirror diff.
