# Production queue and state-machine audit

## Scope and snapshot

Owner requested the whole-production audit on 2026-12-01. This is an audit,
not authorization to silently replace the concurrently active T485 S23 packet
or a claim that the queued cleanup has been delivered. No product code,
guest, build configuration or release payload is changed by this record.

[Production file inventory](queue-state-production-files.csv) freezes 328
non-mirror repository source translation units reached from the current 13 product
targets in eight x86/x64 Ninja graphs. Explicit and implicit build dependencies
are followed; order-only dependencies and test targets are not used to infer
production membership. WOW32 is traced from its actual DLL link inputs,
not from all compiler rules in its test-containing build tree. Source SHA256
values distinguish this snapshot from ongoing mirror-audit changes.

The original build trace contained 877 files. The owner clarified that this
audit excludes mirror code: 461 mvdm-host and 88 non-mvdm files are removed
from the review population, not counted as completed. Mirror code may be read
only to establish callers, providers and lifetime evidence; it is not a cleanup
target in this audit. The full build trace remains experiment evidence.

This is a source-input population, not 328 defects or 328 completed reviews.
Headers, callback implementations, generated glue and selected preprocessor
branches must be followed with each mechanism. Original guest and addon tools
are outside this host-runtime audit. Generated sources are not assigned a
second handwritten-code owner. Build-tool-only inputs are not product logic.

The reproducible inventory experiment is `build/queue-state-audit/inventory.ps1`.
It is an audit experiment, not an added production build/tool dependency.

Component order and source order use case-insensitive path sorting, starting
with common. Cross-component reads below are dependency tracing, not a claim
that the ordered file cursor has passed those components. 163 files match the
initial broad handoff/state search. The other 165 remain in scope: for example,
`mvdm_vm_wake.c` contains a linked wake list without matching those search words.
Search matches are discovery aids, never completion or defect counts.

## Initial mechanism findings

All 328/328 non-mirror production files have source conclusions in DIR order.
The CSV records per-file conclusions and hashes; Q001-Q058 record full mechanism
ownership and verification requirements. Initial entries retain the sequence
of investigation; Closure checks A-G supersede their open follow-up wording.
Mirror reads establish providers only. No production repair is delivered.

### Q001: process connection lifetime watcher — retain the thread boundary

`src/common/base_srv/base_rpc_client_core.c`: `broker_lifetime_watch` waits on
the local stop event and authenticated service process; it calls the registered
loss callback only after service death. `OpenNtBaseClientStopBrokerWatch` signals,
joins and closes the watcher before disconnect releases connection resources.
This is real concurrent service-death detection, not a same-thread forwarding
queue. Do not replace it with a callback that can only run when the client next
makes a request. Callback targets and self-join possibilities remain part of the
subsequent whole-lifecycle review; necessity of this boundary is established.

Follow-up traced both production loss callbacks: NTVWM performs shutdown;
NTVDM binds the host context and invokes TerminateVDM before process shutdown.
`compat/host_context.c` declares `escape_context` thread-local and checks it
before longjmp. Binding the same host context does not arm the watcher's escape
stack, so it cannot jump into the CPU thread's cleanup and join itself that way.
This closes that specific suspected self-join path, not every shutdown race.

### Q009: Console activation rendezvous — simplify five forwarding operations

Files: `compat/console_activation.c`, its header, and
`ntvdm-exe/win32/console_client.c`. `exchange_activation` writes an operation,
signals request, and waits indefinitely for completion while its caller holds
the endpoint lock. `service_activation` executes OPEN, CHECK_PAUSE, CLOSE,
BIND_INPUT or UNBIND_INPUT on a threadpool callback, rearms the wait and signals
completion. There is no buffered backlog and the original thread cannot make
progress during this forwarding operation.

Provider tracing: OPEN/CLOSE/CHECK_PAUSE use `worker-base/connection.c` and
common RPC calls with call-local completion objects, not thread-affine state.
Input bind uses `worker_base_input_watch_bind`: duplicate the source handle,
replace it under the readiness lock, signal rearm, release old handle. It does
not join the input thread or wait for the guest CPU. Initial io_open is already
called directly in `ntvdm_console_client_begin`. No provider here requires the
threadpool thread. The source-level conclusion is unnecessary forwarding,
not a claim that real input listening or remote RPC can be removed.

Plan: bind a narrow synchronous provider to activation; call these five
operations in the same existing order and retain error results, barrier,
release acknowledgement, mouse reset and input-bind ordering. Remove the two
rendezvous events, PTP_WAIT, start/rearm/join machinery and operation/status
mailbox fields made unnecessary by direct return. Keep input_watch's real
thread and readiness synchronization. Provider context lives inside
console_client and is usable only during its existing activation lifetime;
unbind before destroying that owner. No second state machine or queue.

Validation required before implementation is accepted: each provider error,
partial-open cleanup, release rejected before/after physical close, repeated
activation, input failure concurrent with release, worker shutdown, native
shell-out and guest text/graphics ownership roundtrip. Source inspection is
complete for this forwarding decision; no candidate/runtime result exists.
Count this as one removable rendezvous carrying five operations, not five
independent queues. Together with Q003 there are three source-proven
simplification items; Q002's seven event leaks remain a separate defect count.

### Q002: asynchronous RPC completion records — retain the transport mechanism

`src/lib-win32/rpc/async_call.h` creates a notification event, waits for the
issued RPC or cancellation, drains actual completion and releases the event.
The calling thread still waits for the result; this is cancellation-safe
cross-process transport, not a new local work queue. Common's RPC facades borrow
the same authenticated binding. Merely replacing them with synchronous callbacks
would not remove the RPC or its cancellation/lifetime requirement.

**Concrete lifecycle defect found in that chain:**
`src/common/base_srv/frontend_client.c` validates `key` only after successful
`common_rpc_begin_async` in seven functions:

- `OpenNtBaseClientFrontendCloseQuiesced`
- `OpenNtBaseClientRegisterFrontendLease`
- `OpenNtBaseClientFrontendJoinCandidate`
- `OpenNtBaseClientFrontendJoinDecision`
- `OpenNtBaseClientFrontendLeaseReady`
- `OpenNtBaseClientFrontendRequest`
- `OpenNtBaseClientAttachFrontendRequest`

An invalid key with a valid connection returns without `common_rpc_end_async`,
leaking the newly created event. This is a source-proven error-path defect,
not a reproduced normal-use failure and not evidence that RPC is unnecessary.
Repair: validate keys before allocating async state, retaining existing output
initialization and error ordering where required. No new cleanup state machine.
Verify invalid/null/zero-generation keys allocate no event or issue no RPC,
and valid/cancelled requests still release their events exactly once.
Product code has not been changed or tested for this finding.

### Q003: window-input FIFO — retain FIFO, remove redundant local machinery

Source chain:
`src/lib-nxvm/lib/kvm-window/win32/component.c::kvm_window_worker`
→ `src/ntcon-exe/window_controller.c::window_input`
→ `window_input_queue.c::frontend_window_input_queue_push`;
`frontend_session.c::present` → `frontend_window_poll` → `drain_input` → pop.
The UI thread and presentation owner are different threads. Copied input,
UI-time keyboard state and FIFO order are required. Joining the Window precedes
draining its final source-retirement input and destroying the controller.

Two concrete cleanup items, within this one mechanism:

1. `frontend_window_input_queue.ready` has no production waiter. Push signals
   it, then `window_input` separately signals `owner->wake`. Production waits on
   `frontend_window_wake`, not the FIFO's event. Only
   `test/ntcon-exe/frontend_window_controller_test.c` reads `queue.ready`.
   Remove the redundant handle, Create/Set/Reset/Close operations and associated
   failure paths; keep the existing controller wake and FIFO lock/order.
   Do not replace the FIFO with a synchronous callback into the presentation
   owner from the UI thread.
2. `frontend_window_input_queue_close` has no production caller. Its `closed`
   state is activated only by that fixture. Production shutdown already joins
   producers and drains before destroying the queue. Remove this unused close
   API/state and its test-only transitions, provided the full consumer recheck
   still finds no production caller at implementation time. Keep FIFO overflow,
   keyboard-state capture, borrowed-source stripping and final drain tests.

These are separate reductions (one event, one unused close-state/API), not two
removed queues. Both have source/caller evidence; no implementation or runtime
verification is claimed. Use the existing private-desktop controller test and
actual input/switch/close integration on the final package after implementation.

### Q004: DOS observation outbox — retain the cross-thread boundary

`ntvdm-exe/softpc/ntvdm_dos_observer.c` installs creation/termination hooks on
the guest execution owner and offers copied facts to `worker-base/task_observation.c`.
Its separate `observation_pump` calls the actual RPC publisher through
`OpenNtBaseClientObserveDosEvent`; it does not execute on the guest callback
thread. Stop unregisters the producer, drains accepted observations, cancels
the RPC wait and joins the publisher before freeing storage.
The bounded FIFO and explicit gap/loss reporting prevent a reporting RPC from
stalling CPU execution. Do not replace it with same-thread synchronous RPC.
This does not settle the independent program-identity correctness issue or
prove every drain/failure interleaving; those are not masked by this retention.

### Q005: VM executor continuation — retain asynchronous execution

`ntvdm-exe/softpc/mvdm_vm_executor.c::mvdm_vm_executor_submit` creates a
continuation, registers owned job resources and calls `TrySubmitThreadpoolCallback`.
The callback runs a command, retires its frontend, returns input, publishes its
result and releases resources. `compat/mvdm_vm_bridge.c` consumes the completion
on a later guest BOP. `compat/mvdm_vm_application.c` waits for guest acknowledgement
of copied application I/O through the existing continuation, wake list and IRQ.
This cannot become a blocking callback on the CPU thread: guest execution is
needed to acknowledge the operation. The token/result registry and rundown
counter have different responsibilities. Whether individual fields or wake
entries can be consolidated remains open; the asynchronous boundary is required.

### Q006: KVM control mailbox — retain the UI-thread boundary

`lib-nxvm/lib/kvm-base/component.c` enqueues accepted controls into `mailbox.c`;
`lib/kvm-window/win32/component.c` creates `kvm_window_worker`, which consumes
them and applies title/freeze/mouse-release controls on the Window thread.
Acceptance and notification failure are separated; accepted controls are not
reported as rejected and then retried by an unaware caller. The bounded FIFO
reserves shutdown capacity. Keep the thread-affine boundary. A field-by-field
shutdown/timeout review is still required before calling this mechanism fully
audited; its presence alone is not a defect.

### Q007: frontend channel/service state — lifecycle review still open

`frontend-base/channel.c` owns the I/O thread and pipe; `service.c` owns the
control thread that joins/replaces channels under NTSRV decisions. `input_pending`
suppresses repeated readiness notification; `return_prepared` suppresses admission
after quiescing while the service joins workers. These are not interchangeable
with task completion. Complete the `retirement`, `fault`, `disconnected` provider
chains and their NTSRV transitions before proposing consolidation. No blanket
approval or deletion recommendation is recorded.

Ordered review now covers both frontend-base files in full. Channel stop signals
cancellation, waits for the serving thread, then releases events and the consumed
worker reference. Pending pipe operations are cancelled and drained before the
thread closes its pipe. Dispatch providers receive stop/worker handles because
cancelling pipe I/O alone cannot stop provider waits. NTCON finish aborts staged
publication; its outer stop forgets presentation ownership only after base join.
The VM frontend similarly retains its entry as callback context. Their full
dispatch and retirement providers remain part of the later component review.

The service's return_prepared state suppresses admission and ignores pipe EOF
until broker-authorized final close; retire_requested suppresses repeated local
retire notifications and resets on PARK. These have distinct protocol meanings.
Channel disposal precedes disconnected acknowledgement. On a control failure,
the fault path does not replay requests or claim restored presentation; it waits
for broker death when further control cannot succeed. Test obligations include
stop during provider wait, attach/thread-creation failure, worker/broker death,
PARK followed by reuse, and prepared-return followed by final-close. Local source
review does not establish that every downstream provider satisfies these waits.

### Q008: publication/frame buffering — lifetime review still open

`compat/publication.c` has a real publisher thread and pending copied frame;
`lib-nxvm/lib/kvm-base/frame_exchange.c` separates writer/pending/processing/displayed
ownership at the UI boundary. Multiple buffers at different execution boundaries
are not automatically duplicate queues. Trace both native-console capture and
CCPU video publication through final drain before deciding whether any copy,
notification or state can be removed. No claim of necessary exact buffer count.

### Q010: shadow registry mutation snapshot — retain transaction, repair cleanup

`compat/mvdm_shadow_registry.c` has live key handles, immutable baseline text
and a mutable overlay with tombstones. These lists are lookup/storage, not
execution queues. Mutations hold a named mutex across reading the current file,
applying the change and atomic replacement; a synchronous callback alone cannot
replace that cross-process exclusion. `shadow_finish_mutation` restores the
prior overlay after failure. Do not remove rollback merely because it creates
a second temporary copy.

One concrete allocation-failure cleanup defect exists in
`shadow_clone_overlay_keys`: while constructing the current key, prior copied
values have already been linked to `copy->values`, but `copy` is not linked to
`head` until all its values finish. A later value allocation/name/data failure
frees `copy` without freeing those earlier values; the `fail` loop can only
reach `head`. Fix by making the current key reachable by the single cleanup
owner before building its values, or freeing its values on those exits. Do not
add a retry state or another rollback list. Verify injected failures at each
successive value allocation and unchanged original overlay after rejection.
This is source-proven resource leakage, not a reproduced user failure.
The remaining registry read/serialization correctness is outside the queue
simplification conclusion and must not be described as exhaustively tested.

### Q011: mouse bridge — retain actual producer/CPU boundary

`mvdm_softpc_mouse_bridge.c` and
`mvdm_softpc_mouse_input.c` bridge the real original ConsoleEventThread producer
(`nt_event.c`) to the CPU/IRQ cursor consumer (`nt_mouse.c`). The producer
cannot directly run cursor restore/paint or read the selected VM geometry.
Keep the bounded FIFO, button/route ordering and short-counter fragmentation.
`submitted` represents accepted ENTER/LEAVE at the producer; `active` represents
the edge consumed by the CPU cursor owner. They can legitimately differ while
an edge is queued. Collapsing them would retire the route before restoring its
cursor background, or reject subsequent accepted input. ICA serialization and
capacity-before-read prevent buffer overflow; reset after quiesced ownership
handoff differs from IRQ cancellation, which preserves accepted route identity.
These are distinct semantics, not evidence for a duplicated state machine.
Provider functions are the existing ICA lock/unlock and DoMouseInterrupt.
Regression requirements: pending LEAVE followed by ENTER, full queue/rearm,
large delta fragmentation with button edge, guest reset versus transport
retirement, and text/graphics switching. No runtime verification claimed.

### Q012: WOW page-domain retirement — retain ownership distinctions

`compat/mvdm_softpc_wow_page_domain.c` owns backing allocations; its hash
indexes point at the same list-owned records, not a second population.
`retire_handle` withdraws the published identity while existing callback
borrows and copied relationship edges can still retain its backing.
`release_window_record` and `collect_retired_windows` free only after those
owners disappear. Collapsing retired/references/retained_owner would free
storage still used by a callback or create a reciprocal ownership cycle.
`wow_window_words_binding.c::release_reciprocal_generation_owner` releases
the terminal pin outside publication_lock; `release_generation_storage`
clears backing fields before releasing host storage. Borrow-scope leave
releases pins before collecting sampled classes. Native USER remains the
identity authority; sampled CLS records are query views, not registrations.

Menu publication prepares allocations before changing relationships. Its
deferred-storage list retains failed frees after logical commit, rather than
undoing an already accepted menu mutation. Collection runs at existing
operation/teardown boundaries, without a new worker or polling timer.
Keep these ownership distinctions. Regression requirements: destruction
inside reentrant callbacks, handle reuse, final borrow release, menu allocation
failure before commit, failed physical free after commit and domain teardown.
This is a source lifecycle conclusion; no new runtime pass is claimed.

### Q005 follow-up: admission, input and guest frame acknowledgment

The ordered compat review now covers command capture/entry/ingress, BOP
dispatch, continuation, wake/notification, input, I/O and text staging.
Operation 11 captures and prepares on the CPU thread, then invokes the bound
submit callback synchronously. `mvdm_vm_executor_submit` only returns a token
after inserting the job and successfully submitting the real threadpool work.
Failure abandons the continuation and leaves launch/text destruction to ingress.
This is already direct callback admission, not a redundant queued admission.

The executor's subsequent work must stay off CPU: frame publication waits for
a guest BOP acknowledgment, which requires CPU progress. Completion identity
is token plus VM generation; registry and executor references have different
release points. Retirement invalidates and wakes I/O waiters before rundown
waits for active jobs. The executor marks finishing, retires/joins frontend I/O,
returns buffered input, removes input access, destroys providers, publishes
completion and finally decrements active. No lock is held across the whole
execution. The per-VM generation registry, wake FIFO, IRQ published/consumed
serials and returned-key buffer carry different information; do not merge
them merely because all participate in completion.

Text staging is committed only after guest acceptance. Disconnect discards
unfinished staging but keeps acknowledged cells and resets channel serials.
Keep the CPU/I/O FIFO and ready event; they have actual distinct consumers.
Required regressions: admission failure, retired/reused VM, pending I/O cancel,
late acknowledgment, completion during shutdown, wrapped input prepend/return,
and two independently executing VMs. Frontend retirement-provider closure
remains part of Q007, not a claimed runtime verification here.

### Q013: NT I/O facade — repair asynchronous completion storage lifetime

`compat/ntioapi_facade.c::opennt_NtDeviceIoControlFile` passes a stack-local
native IO_STATUS_BLOCK to ntdll, copies it immediately to the caller's original
ABI record, and returns even when the result is STATUS_PENDING. The production
`nt_ntfun.c` compile rule includes compat/include before other NT headers;
compat/ntioapi.h maps the original spelling to this wrapper. `nt_com.c` opens
the serial handle with FILE_FLAG_OVERLAPPED. `SendXOFFIoctl` deliberately uses
a caller-owned status-list record; other nt_ntfun helpers explicitly wait
after STATUS_PENDING and then inspect their caller-side record. Consequently
the wrapper does not preserve that asynchronous contract: native completion
can target expired stack storage and cannot update the copied caller record.

This is a source-proven contract defect, not a reproduced serial-device crash.
The attempted local dumpbin check could not execute LINK.EXE, so no object-symbol
verification is claimed. The checked current compiler include order and macro
binding supply the source/build evidence instead.

Do not add a forwarding queue to repair it. First verify native/original status
layout in each actual caller architecture; where compatible, keep caller-owned
completion storage through the original API boundary. If conversion is truly
required, its storage must survive completion and copy back before notifying
the caller, preserving APC/event and cancellation semantics. Do not silently
make originally asynchronous calls synchronous. Audit the other native-status
wrappers under the same rule; pending behavior there is not separately proven.
Validation must include a forced pending completion, event/APC delivery,
cancellation/drain, and synchronous completion. Production remains unchanged.

### Q014: Sound Blaster PCM boundary — retain the audio worker

Ordered review now covers the complete neutral/native PCM implementations.
The worker alone attaches, uses and detaches the native audio endpoint, including
COM lifetime. A bounded 4096-frame producer FIFO decouples CPU progress from
endpoint availability. The serialized caller contract permits one CLEAR/GAIN/
FLUSH slot and one completion event, not an extra request queue. Accepted,
submitted and consumed counts describe distinct ownership stages; CLEAR changes
epoch so an earlier batch cannot retire newly accepted samples. FLUSH means
backend acceptance, not audible completion. Native endpoint waits include an
interruption event; destroy cancels both wait layers and joins before freeing.

The real sb_pcm notify only signals CPU work, and unregistering it under the
stream lock quiesces that borrowed callback before close. Normal detach releases
endpoint interfaces on the worker and balances COM initialization; failed attach
does the same rollback. The two base sync translation units have byte-identical
hashes to the already reviewed lib-nxvm copies. Source duplication alone is not
evidence of duplicate runtime scheduling. No additional removable machinery is
established. Required validation includes partial native acceptance, clear during
an in-flight batch, device failure, startup failure, notify removal and blocked
wait cancellation; this audit did not execute new audio tests.

`compat/sb_pcm.c` converts CPU-produced samples and enqueues them in the
existing `lib-softpc/lib/audio/pcm/stream.c` stream. Its notify callback only
sets CPU_SIGIO_EVENT; DspServiceTransfer remains on the CPU service side.
The stream's worker owns device progress. Gain/clear requests cross to that
worker and wait for control completion; they are not same-thread forwarding.
Notify replacement is serialized with invocation by the stream lock. Close
unregisters notify, clears and destroys; destroy cancels the device wait and
joins the task before freeing platform/events/lock. Keep the boundary and
bounded sample buffering. Detailed worker/device failure handling is still
reviewed at the lib-softpc file cursor. Required tests include close during
playback, clear while blocked, device failure and pending CPU notification.

### Q015: compatibility TLS environment — scope and cleanup follow-up

`opennt_support_rtl.c` creates a private page-backed environment snapshot on
first TLS PEB access and frees the previous snapshot when refreshed. This is
ABI input storage, not a queued operation or a second task lifecycle authority.
`mvdm_base_vdm_environment.c` separately clones, projects and restores the
process environment; freeing those clones does not release the TLS snapshot.
No explicit snapshot destructor was found in the current thread-start/finish
wrappers. Determine which original transient threads access this TLS before
classifying the missing destructor as a repeatedly reachable leak; process-exit
reclamation of the main worker snapshot alone does not establish that claim.
Keep this as an unfinished lifetime question, not a proven simplification or
product failure. Follow original thread call sites at their ordered cursor.

### Q016: WOW reentrant scopes — retain actual borrow and cleanup lifetimes

The reviewed bitmap, button, class, cleanup, common-dialog and brush bindings
call providers synchronously. Their saved TLS contexts restore in finally;
they do not enqueue a second invocation. In `wow_button_lifetime.c`, freeing
button state records its release on the oldest still-active invocation of that
same object. Reentrant destruction may finish logically before that frame
returns, so immediate physical release would be unsafe. This is a stack-scoped
release obligation, not a queue requiring a worker or polling.

Class metadata borrower references protect host storage; original window
association counts separately govern unregister eligibility. These counters
must not be collapsed. Modeless Find/Replace resource destruction is also
separate from application callback delivery: task retirement can disable the
application while the original resource owner still needs WM_DESTROY.
The temporary cleanup tree is rebuilt for the synchronous original cleanup
call and cleared in finally, not retained as a second scheduling authority.
Keep these distinctions. Verify nested callbacks destroying their own control,
class unregister with outstanding aliases, resource-only dialog destroy after
task retirement and exceptions during native callout. The complete runtime
task-owner implementation is audited at its later file cursor.

### Q017: DrawState invocation-local lock — simplify private resource state

`compat/wow_control_draw_state.c::wow_control_draw_state` allocates its context
on the current call stack; `wow_control_draw_current` is TLS. Reentry allocates
a new context and restores the previous pointer in finally. Production search
finds no publication of this context to another thread. Nevertheless
`create_context` initializes a critical section and records `lock_ready`, and
`release_context` deletes it. `include/control-draw-state/precomp.h` maps the
original mngrayc.c gcsHdc enter/leave pair to this private lock. The old shared
scratch objects have already become invocation-local, so this particular lock
protects no shared storage.

Remove the private lock field, lock_ready field and initialization/destruction.
Preserve the original enter/leave source through an explicitly scoped binding
for this invocation-local adaptation; do not change generic critical-section
bindings or the genuine shared bitmap lock in wow_bitmap_bindings.c. Do not
add a callback, queue or replacement state. Before implementation, verify the
selected translation unit contains only this intended lock pair and report
any mirror-diff cost. Required tests: nested DrawState callbacks, concurrent
calls on separate threads, partial GDI resource failure and callback exception
cleanup. This is one source-proven simplification, not a delivered change.

### Q018: network font ownership — retain tracking, repair allocation failure

`compat/wow_fonts.c::AddFontResourceTracking` first calls AddFontResourceW.
For a remote font without an existing owner/path record it then allocates a
tracking node. If LocalAlloc fails, it returns the successful load result
without recording or undoing that load. `UnloadNetworkFonts` can remove only
recorded loads. Production caller `mvdm-host/wow32/wgfont.c` selects this path
under WOWCF_UNLOADNETFONTS; `wkman.c` uses the same CURRENTPTD owner at teardown.
Those mirror files are read-only caller evidence, not audit cleanup targets.

The list is a resource ownership ledger, not a deferred work queue. Keep its
owner/path identity and load count. Repair must reserve ownership storage
before committing an otherwise untrackable load, or undo that exact load on
failure and report failure. Do not introduce a background font sweeper. Verify
allocation failure, repeated loads, explicit remove and task teardown with a
remote-font fixture. Source-proven failure path; no runtime reproduction or
production repair claimed. Remote path re-resolution after a disconnect needs
separate evidence before changing identity policy.

### Q019: WOW callbacks and input groups — no artificial queue established

The DLL entry template binds text, hook and idle callbacks synchronously before
W32DllInitialize. `wow_hook_callback.c` retains a per-entry saved hook context,
task scope, borrowed object roots and creation enrollment until the veto result
is final; nested callback cleanup restores context before releasing references.
`wow_idle_hook_binding.c` leaves its guest scope before CallNextHookEx. These
are synchronous callback lifetimes, not queued requests.

`wow_input_group_lifetime.c` prepares allocation before task initialization,
uses `wow_input_membership.c` to compute connected membership, clears temporary
pqAttach pointers before applying native attachments, and retains explicit
native links for later detach. `wow_user_task_lifecycle.c` releases the plan in
finally and retires links before closing native thread handles. Q labels are
scratch identities, not a second authoritative input queue. Keep this ownership
distinction; no queue removal is justified by these sources. Complete runtime
task serialization and callback-module unload lifetime remain part of the
later owner-file review, not proven by the local files alone.

`wow_gdi_alias.c` is an identity map, not a work queue. Its retire export exists,
but a current production retirement caller was not established in this batch;
trace generated DLL bindings and actual GDI deletion before declaring its
lifecycle complete or removing state. The source follow-up and repair boundary are resolved in Closure check C below.

### Q020: menu projections — retain transaction and separate native authority

`wow_menu_client_bindings.c` captures native menu trees into temporary rows,
items and cycle indexes. It publishes the complete tree before installing new
cleanup ownership, and frees every temporary/new object on preparation failure.
Its retirement loop withdraws parent references before children; this is a
bounded dependency collection pass, not a worker queue or timer retry loop.
Native USER still owns mutation/destruction; local_state determines freshness
responsibility, while pOwner/hTaskWow determine cleanup ownership.

`wow_menu_native_bindings.c` uses the existing synchronous native-call scope
around calls that can reenter guest code. The shared return boundary restores
execution ownership and publishes state; menu wrappers also refresh explicit
menu roots, which may be unattached popups. Do not remove these refreshes merely
because refresh_all exists: it does not imply every explicit root was already
enrolled. No redundant state machine or removable handoff is established.
Tests for any future simplification must cover unattached popup mutation,
owner-draw callback destruction, submenu removal versus deletion, capture
allocation failure and handle reuse. No production change in this audit.

### Q021: registry tokens — retain identity lock, fix invalid-output lock leak

`wow_registry_binding.c::wow_registry_open` resolves an existing token through
wow_registry_parent_key, retaining wow_registry_lock, before checking result.
If result is NULL, it returns ERROR_INVALID_PARAMETER without releasing that
lock. This source path leaves a critical-section acquisition outstanding and
can block another thread. Move output validation before parent resolution;
keep the lock through the actual parent operation to prevent concurrent close.
Do not replace the token identity map with a queue or remove its serialization.

This is an API error-path defect, not a demonstrated production deadlock:
the inspected WS32RegOpenKey caller passes &hkResult even when its guest output
mapping is problematic. Verify a valid token plus NULL output, then an operation
on another thread; verify failed publish closes the raw key and stale tokens
remain invalid. Shutdown detaches the list under lock and closes keys afterward;
final no-new-call admission is still the DLL/runtime owner's responsibility.

### Q022: shared clock — real autonomous publication, retain for current ABI

`wow_shared_clock.c` updates a mapped tick-count page every 10 ms. This is actual
cross-thread data publication, not same-thread logical forwarding. The page
domain maps this storage read-only to the guest before starting the publisher.
Its failure path calls the same disposal sequence; teardown stops and joins
the thread before unmapping and releasing the page. A failed CreateThread leaves
the stop event for that disposal path, rather than an unowned successful start.

A synchronous callback alone cannot update direct guest memory reads. Replacing
the publisher would require evidence of another clock source with the same
mapping/format/lifetime, not merely a preference against timers. No such
replacement is established here. Full scheduling cadence/clock accuracy is not
claimed tested. `wow_shell_callback.c` independently uses a synchronous TLS
callback saved/restored in finally, with no queue and nested-call isolation.

### Q023: startup notification and callback borrows — retain distinct lifetimes

`wow_task_start_notification.c` calls acquire, the supplied notification, then
complete in finally. `wow_user_task_lifecycle.c` stores the caller's live frame
as start_attempt, releases its data lock before the notification, and accepts
completion only for that same attempt. start_pending changes only on success.
These fields distinguish outstanding delivery from in-flight/reentrant delivery;
there is no deferred notification queue. The registration bridge supplies
NtvdmReportWowStartup. Its ultimate product provider remains to be reviewed at
the ordered outer-component cursor; this local contract is not an end-to-end
delivery claim.

`wow_user_borrow_scope.c` owns references and exact page-domain generations
until synchronous callback unwind. Repeated lookups share references; failed
allocation consumes the incoming reference. The graph index is per-call scratch
with exact-generation checks, not a second persistent identity authority.
Nested refresh transfers pins to the outermost active scope because suspended
original code resumes with updated pointers. Leave restores callback identity,
releases pins/references, then collects retired storage. Failed collection keeps
storage owned by the existing domain; it does not pop the same scope twice.
Retain these lifetimes; deleting them would require a replacement lifetime
proof, not just observing that callbacks are on one thread.

`wow_timer_callback.c` delegates synchronous conversion/dispatch to the original
timer owner under task/borrow scopes; it adds no timer slots. Discovery wraps
native synchronous enumeration in a stack context, preserving native callback
stop versus publication failure separately. Standard-class preparation imports
borrowed native registrations and rolls back partial preparation; later page
publication keeps successful members process-owned until disposal. No new
removable handoff is established by these files. Required regression coverage
for future changes: nested destruction and HWND reuse, startup report failure
and reentry, cancelled timer delivery, enumeration stop/error, and partial class
publication. This audit has not run those product cases.

### Q024: native sent-message service and runtime binding — retain real boundary

`wow_user_message_bridge.c` stores only initialization and native thread identity.
receive uses PM_NOREMOVE with PM_QS_SENDMESSAGE; receive_wait additionally uses
PM_NOYIELD and the existing scheduler-return boundary. No MSG list or autonomous
Translate/DispatchMessage loop exists. `wait_for_task_or_message` in the lifecycle
owner checks pending sends before MsgWait and services them before the original
task rescan; posted messages and WM_QUIT remain with guest Get/PeekMessage.
Retain this real native queue service, not a supposed duplicate message queue.

`wow_user_runtime.c` owns a data SRW lock and TLS binding; guest execution
ownership is separate and may span releasing that lock for a native callback.
`wow_user_session_binding.c` registers existing host-thread bind/unbind hooks,
rejects detach while other bound threads remain, and preserves registration on
fallible lifecycle cleanup. It does not add a shutdown worker. Final producer
join and full lifecycle cleanup are still to be checked at their owners.

`wow_user_object_bindings.c` keeps cleanup ownership separate from published
full-handle metadata. Graph capture prepares a complete candidate before
projection; failure frees transaction scratch. Its one retry occurs only when
normalize_chains reports an all-local relation cycle before publication. It
does not retry failed commit or a native mutation. The narrower retry trigger
and bounded execution are established; the capture algorithm's race evidence
will be checked in the ordered wow_window_capture.c review.

Registration uses one existing lifecycle object; post-InitTask retries resume
view publication and notification, not task creation. Native extensions and
procedure access use synchronous typed callbacks and existing scopes. In
`wow_user_private_access.c::wow_user_set_window_longA`, the GWL_WNDPROC branch
and following default return call the identical function with identical inputs:
that conditional can be removed while preserving its explanatory comment.
This is one local code simplification, not another removed queue/state machine.
Tests for future changes: cross-thread SendMessage while waiting, posted/quit
preservation, reentrant subclassing, partial initialization retry and refused
detach with a live task. No product behavior is changed by this record.

### Q025: complete WOW task lifecycle source pass — retain scheduling ownership

The full `wow_user_task_lifecycle.c` was read through disposal. The actual DLL
template binds sleep/yield/init/register/destroy to xxxSleepTask,
xxxDirectedYield, zzzInitTask, xxxRegisterUserHungAppHandlers, xxxUserYield and
DestroyTask. Read-only taskman caller evidence confirms pEventQueueServer and
nEvents are used by that original scheduler. The adapter does not own another
runnable task queue. Its owner list retains host resources and maps real native
thread IDs; PtiList separately supplies original membership traversal.

State conclusions:

- queue_event is waited/signalled by the real original scheduling chain.
- message_wakes distinguishes a native input wake from scheduler-only wakes
  after ReceiveMessages has already examined queue change bits.
- execution scopes track outstanding synchronous native frames and actual
  callbacks; ready determines whether original taskman may select that task.
  Same-task inline paths keep execution; another actual callback can park the
  suspended native owner. No guessed send/reply identity is introduced.
- initial_publication_pending covers committed InitTask before the first guest
  view. wait_publication_pending covers native waits returning without guest
  ownership. Both reuse publish_guest_return and clear only after success;
  they are different return obligations, not independent graph authorities.
- start_pending/start_attempt retain the notification contract in Q023.
- resource_cleanup_live permits only resource callbacks during the existing
  cleanup interval; terminal_exit permits abandoning a dead native frame,
  whereas ordinary retirement rejects an outstanding execution scope.

Initialization allocates and links one task carrier; normal failure removes
hooks/list entries, closes events/thread handles and frees names/carrier. Input
plan release is in finally around original initialization. Teardown first
retires async guest-buffer users, prepares all owned windows, releases the data
lock for native destruction, and holds exact window storage across callbacks.
After destruction it refreshes surviving relationships and collects storage.
Final task retirement rejects live windows, runs original cleanup, unregisters
hooks, retires native input links, destroys the original TDB, then closes handles
and frees the carrier. Process disposal refuses live tasks, input links/classes
or references before freeing borrowed menu/class storage and the event owner.

This closes the local task-owner source question for Q016/Q019/Q024; native
window-provider and outer worker teardown checks remain at their file cursors.
No additional removable queue/state is proven. Do not combine these flags into
one enum: initialization, notification and native-frame obligations overlap.
Verification needed for any later rewrite: two tasks, cross-thread synchronous
callbacks, TaskLock, sent versus posted input, failed initial publication and
notification retries, module-only unload, live-window retirement rejection,
terminal thread exit and failed unhook/disposal. This source conclusion does
not assert those runtime cases passed in this audit.

### Q026: thunk diagnostic shadow stack — simplify to invocation-local admission

`wow_user_thunk_scope.c` duplicates the native call nesting in TLS
trace_admitted[64]/trace_depth. At depth 64, trace_thunk returns without pushing,
but trace_return still decrements the depth and consumes an outer admission.
Also, trace_return is after the thunk's try/finally, so an exception unwinding
the thunk restores the functional mode/borrow scope but skips diagnostic pop.
These are concrete diagnostic pairing defects, not guest execution corruption.
A scalar model of 65 entries confirms the innermost return changes depth from
64 to 63 although 64 outer entries remain; this is not a product runtime test.

Replace the extra admission array with one invocation-local record returned by
trace entry and passed to trace completion. If displayed depth is retained,
save/restore it in the existing finally regardless of exception or trace limit.
Do not emit a successful-return record on exceptional unwind. Publish admission
only after entry output succeeds, and keep diagnostics from changing LastError
or original exception policy. This removes redundant diagnostic stack state;
it does not remove task/borrow scopes or add a queue. Verify nested depths around
64, exceptions, disabled tracing, output failure and the log count limit.

### Q027: window sampling and client state — retain one publication owner

`wow_window_capture.c` captures typed HWND operands and native fields; it does
not dispatch messages or retain a second window registry. Observation rows and
the low-word index belong to one graph transaction. Chain coloring is temporary
cycle-detection storage. All-local cycles reject the precommit sample; an
external cycle loses only an external observation edge. The caller allows one
fresh acquisition, not retries after mutation. This establishes the retry's
scope, not proof that every cycle arose from a race or that native sampling is
atomic. Required cases include local malformed cycles, concurrent external
changes, stale full handles and index collisions.

`wow_window_client_access_bindings.c` sends through the existing native boundary
after retaining the exact original state. An owned-state lookup failure does
not fall back to unrelated native extra bytes. `wow_window_client_state_bindings.c`
attaches one state/extra-byte allocation to the existing binding, releases name
and state on failed attachment, and uses the same page-domain/borrrow owner for
validation. Name-buffer growth is bounded by the representation and frees each
old attempt; it is not a queued retry mechanism. No additional removable state
is established in these three files.

### Q028: creation enrollment and immutable procedure identity

`wow_window_creation_binding.c` uses a stack-owned TLS scope for synchronous
native creation, not a deferred queue. Its claimed flag prevents a second CBT
notification from adopting the same request. Explicit creation and implicit
child enrollment converge on enroll_created_window. Failure rollback compares
the retained binding and installed procedure before restoring the predecessor;
it does not overwrite a replacement HWND binding. Finally blocks pop TLS,
unhook, release window/class borrows and finish the native graph transaction.
Creation facts and menu checked/attached state represent inputs and ownership,
not another task scheduler. No removable machinery is established here.

`wow_window_graph.c` uses per-transaction coloring to reject cycles and validates
full handles after low-word indexing. These arrays are validation scratch, not
a second persistent graph owner. `wow_worker_state.c` only reads host-context
ACTIVE state.

`wow_window_procedure_entry.c` publishes immutable native entries keyed by guest
procedure and callback. Subclassing returns the actual predecessor WNDPROC, so
an earlier saved entry must retain its target even after a window changes its
current procedure. Unpublished failures and concurrent duplicate allocations
are freed; published entries remain process-lived. Do not replace this identity
cache with a mutable current-target slot or free entries on window destruction.
The outer provider unload lifetime still needs confirmation when reviewing its
owner. Required verification: nested creation, CBT veto, exception unwind,
HWND reuse, duplicate entry creation and calls through saved predecessors.
These are source conclusions, not newly executed runtime tests.

### Q029: KVM key lifetime and native worker termination

The ordered lib-nxvm review now includes native input/sync and all five kvm-base
translation units. Hotkey pending/delivered/consumed states distinguish deferred
modifier makes, ordinary delivered keys and consumed chords. Breaking a key
flushes pending makes unless the chord consumed them; layout changes retain the
accepted key identity. Synthetic character input snapshots this shared ledger
and releases only keys introduced by that invocation. This is input parsing,
not a queue of same-thread tasks to replace with callbacks. Verify partial
chords, ordinary-key replay, repeats, focus reset and sink failure.

Component control enqueue is the acceptance point: a failed wake reports a
component fault rather than rejecting an already owned request. STOP has reserved
storage and closes admission. The frame mailbox retains one exchange pointer;
it does not allocate another frame FIFO. Four exchange slots can simultaneously
serve writer, pending, processing and displayed roles without blocking the
producer. Payload retirement excludes held roles, and failed processing requeues
only if no newer publication superseded it. Q008 still requires the complete
consumer and outer destruction chain; this does not prove every buffer in that
larger chain necessary.

The unconditional dispose after component join was checked against its real
window provider, not assumed safe from the function name. window.c binds
kvm_window_worker_join; that provider fail-stops if the worker cannot be confirmed
terminated. Returned errors can describe exit-code or handle-close failures
after termination. Thus this inspected path does not establish a live-worker
use-after-free. Further provider additions must preserve that contract. Native
base task primitives separately retain their cancellation storage until join.
No new removable mechanism is established in these seven files.

### Q030: window mouse self-post — simplify, retain the real input handoff

The complete native Window component reads WM_INPUT on its UI thread, accumulates
pending_mouse_dx/dy/buttons, and posts WIN32_WINDOW_MOUSE_READY to the same HWND.
That message flushes into the existing input callback on the same thread. Posting
failure already flushes synchronously; button changes and capture release also
flush synchronously. Therefore asynchronous execution is not a required calling
contract here. This is movement batching, not cross-thread ownership transfer.

Recommended simplification: deliver each validated scaled delta through the
existing win32_window_emit_mouse callback with current button state; remove the
self-post message, posted flag, pending accumulators, clamp and flush call sites.
Retain capture/release ordering and the real NTCON input FIFO. Its production
callback window_input copies into frontend_window_input_queue and signals the
controller wake; it does not execute guest code directly. That queue is bounded,
so increased event rate must be measured before landing the simplification.
Verify high-rate relative and RDP absolute input, motion/button order, capture
loss, freeze, callback failure and FIFO capacity. No runtime throughput result
or production patch is claimed; if capacity fails, revisit this proposal without
silently adding another queue or changing input loss policy.

Other Window state has concrete ownership: mailbox notifications cross into the
native UI thread, consuming/notified prevent recursive native message drains,
and notification_pending coalesces external wakes. Frame take retains incoming
and previous displayed metadata through finish; native surface owns rendered
pixels, not a second publication history. Worker startup waits for ready or exit;
failure joins before releasing state. Capture clears ownership before recursive
ReleaseCapture notification, while process-wide raw-input registration is locked
without holding that lock over focus/capture callouts. Geometry is synchronous;
motion remainders and device baselines preserve scaling and coordinate identity.
Final outer producer shutdown remains in Q008's follow-up scope.

### Q031: pipe ownership and startup resource records

pipe_pair.c drains a pending connection before its stack OVERLAPPED disappears.
pipe_transfer.c retains pending on ERROR_IO_INCOMPLETE, and cancels/drains before
returning from a pending transfer's unsuccessful wait. This state records OS
ownership of the caller's buffer/event; a synchronous application callback
cannot replace it. Completion-first versus peer-death-first is explicit caller
policy, not a second completion state machine. Validate simultaneous completion
and peer exit, cancellation, short transfers and incomplete completion.

The existing startup helper is a real separate process. Its transfer storage
is released after helper termination is confirmed; when termination cannot be
confirmed, storage is left with the uncommitted target and failure is returned.
The common installer propagates failure and closes its duplicated handles.
Final proof that each outer creator aborts that uncommitted child remains for
the provider audit; the helper header's requirement alone is not proof.
No helper was launched or target process modified by this source audit.

MinHook buffer.c maintains allocation blocks/free slots rather than scheduled
work. The inspected startup transaction releases unpublished allocations after
restoring original slots, and retains committed callable entries. The 32/64-bit
decoders have invocation-local parse flags and output records, not persistent
execution state. No removable queue is established in these six files. Later
startup-owner review must confirm serialized admission and committed lifetime.

The remaining lib-win32 sources have now been read. Startup payload publication
occurs after its data is written; successful consumption releases its carrier.
Staging retains original metadata for restoration and distinguishes loader-held
tables from payload-only storage. These are startup transaction lifetimes, not
another runtime task queue. Relocation bookkeeping is invocation-local. The
startup transaction restores slots in reverse order on abort and retains its
committed callable entries; final initial-loader admission is still checked at
the nthook owner rather than inferred solely from comments.

Attribute-list allocated/initialized state determines whether the native destroy
routine may run. The four production caller locations include failure cleanup;
no extra asynchronous owner is introduced. Image/argument/peer adapters are
synchronous. Console membership grows a bounded snapshot buffer, not a polling
thread. Process observation delegates to a native one-shot wait with synchronous
drain; callback-context lifetime belongs to its caller. Thread creation copies
its entry context, frees it at entry and calls bound-owner finish in finally.
Whether any suspended thread is abandoned before entry remains an outer-owner
question, not a confirmed leak. These thirteen files add no removable mechanism.

## NTCON ordered follow-up: channel and operation dispatch

`console_channel.c` and `console_frontend.c` have complete source reads and
matching inventory hashes. No additional removable queue is established.
The former directly binds callbacks, retains a staged surface until commit or
abort, distinguishes post-commit projection failure from rollback, and joins
the base channel before releasing its borrowed presentation state and handles.
The latter validates operation payloads, invokes the selected provider inline,
and pairs screen/owner cleanup. Logical viewport and native storage differ in
responsibility; they are not duplicated execution state.

Cross-reading `frontend_session.c` confirms that present-barrier releases the
I/O lock before waiting, matches the exact video pointer and serial, and waits
for root stop or presentation-thread exit as well as completion. Presentation
advances that serial only after handing the decoded frame to the window
provider; this is not proof that pixels have physically appeared on screen.
A replaced serial is rejected rather than acknowledged as the requested frame.
Channel cancellation is explicitly ignored by dispatch. Its safety still
requires checking the complete stop/retirement ordering: root-stop support
alone does not prove that stopping an individual channel can interrupt every
provider wait. This remains part of Q007, not a confirmed deadlock or a closed
lifecycle finding. Q008 also remains open pending the complete producer chain.

The remaining NTCON files subsequently received complete source reads; see Q032.
No runtime test or product modification was performed for this follow-up.

### Q032 - NTCON input ownership and presentation lifecycle

All eleven NTCON source files now have complete reads and checked snapshot
hashes. The window UI callback captures thread-local key/layout metadata into
`window_input_queue`; the presentation thread drains it, converts records, and
publishes the session queue read by the channel thread. These are two real
thread boundaries, not two same-thread forwarding queues. Q003's unused ready
event and test-only closed state remain valid removal candidates; FIFO storage
and the controller wake still serve production consumers.

`frontend_session.c` keys delivered state by channel owner and physical-source
identity. Receipt history permits exact returned transitions to be removed;
baseline compaction preserves remaining key/lock state. Source retirement is
ordered with unread input and releases only the appropriate owner's held keys.
Peek clones ledgers and runs the same algorithm without consuming live state.
These projections are not independent scheduling authorities. `window_keyboard.c`
keeps native text translation on its recorded thread and uses the same transition
helpers for delivery/return. `window_mouse.c` commits state after the direct sink
accepts the ENTER/sample batch. `window_frame.c` only decodes into the existing
writer. No extra removable mechanism is established by these files.

Binding uses one serialized request slot plus completion event between channel
and presentation threads. Park and terminal console-return are different:
park permits reacquisition; successful terminal return freezes further display
requests. The service acknowledges console restoration only after the provider
returns; main performs final restoration before its broker acknowledgement.
Window destruction joins the UI producer, drains final source retirement, then
releases queue/frame storage. This supports retaining the actual cross-thread
handoffs, not adding another queue.

Q007 remains open: channel dispatch ignores its supplied stop/worker handles;
`frontend_session_present_barrier` observes only root stop, presentation exit
and exact serial completion. Base channel stop joins that dispatcher, while
service close cancels the root only after base-service cleanup. Normal frame
publication wakes the waiter, but source inspection has not yet proved every
owner-change/retirement path does so. Do not call this a reproduced hang or
close it as safe. Continue through NTSRV request retirement and final-frame
callers. Verification must cover individual channel stop during an outstanding
barrier, owner replacement, presentation failure and root teardown.

Input validation requirements: repeated peek has no side effects; partial read
preserves unread suffix; returning duplicate/unknown receipts fails without
mutation; retiring a source with two channel owners releases each owner's keys
once; stale window epoch cannot select a newer window. These are audit-derived
requirements, not newly executed tests. Product code remains unchanged.

### Q033 - Nthook synchronous startup ownership

All three nthook-dll files were read and snapshot hashes checked. Creation runs
synchronously through selection, original creation, configuration, observation
and optional resume. The TLS entering counter prevents recursive interception;
it is not a task stack or work queue. ANSI conversion buffers and the bounded
observation's binding/process handle are released on their ordinary return paths.
The classifier delegates to the existing classifier; no second persistent
classification state is introduced. DllMain performs one startup transaction,
whose provider publishes original-call targets before commit and rolls back
failed staging. Successful entries intentionally remain for process lifetime.
No removable handoff is established here.

Q031 provider follow-up: installer failure closes duplicated child handles and
returns; this creation caller requests termination of its newly created child,
closes local process/thread handles and clears the output. It does not inspect
the termination result or wait for exit. Thus this is evidence of intended
rollback, not proof that a helper-failure retained allocation is always reclaimed.
Other installer callers remain to be audited. No failed termination was observed
and no new production experiment was run. Required validation: same/cross-width
startup failure, explicit suspended creation, helper completion failure and
correct ownership of the still-unreturned child. Do not add a background queue.

### Q034 - NTMON presentation state and input-mode cleanup

Both NTMON source files were fully read and hashes checked. A single UI loop
samples service snapshots on its existing one-second cadence; input navigation
and semantic redraw comparison do not create another lifecycle authority.
Selected, confirmation and detail keys retain distinct UI purposes. Snapshot
failure invalidates confirmation; management calls use the service identity.
Fresh/previous snapshots are freed at replacement/exit. Trace ordering is a
pure view of entered_order and never completes requests or mutates identities.
Retain these display states and existing sampling; this audit adds no polling.

A separate source-level cleanup defect exists in main: GetConsoleMode saves
`mode`, then SetConsoleMode adds ENABLE_WINDOW_INPUT, but every normal loop-exit
cleanup omits restoring `mode`. Cursor and screen restoration do not restore
input mode. Proposed later correction: restore the saved input mode once in the
existing cleanup path; no extra lifecycle state is needed. Validate starting
with WINDOW_INPUT clear, exit via Escape and input failure, and verify exact
mode restoration. This is not a removable queue and is not runtime reproduced.

### Q035 - Service dispatch, reservations and exported stream cleanup

Ordered complete reads: ntsrv main.c, base_dispatch.c and base_reservation.c.
Hashes matched the inventory. RPC entrypoints call the existing service owners
synchronously and complete their replies; asynchronous RPC syntax does not mean
there is another application work queue. The idle timer protects empty-service
retirement: idle_lock serializes pending Connect admission against the final
empty decision, finally releases transient admission, and shutdown drains RPC
listening before service destruction. Preserve that lifecycle policy.

Base dispatch performs finite opcode/ABI routing to original handlers with a
saved/restored current-request binding. Reservations retain launch identity,
worker reference and stream receipts across launch/claim; native startup
uniqueness is checked before process creation. The list is an ownership registry,
not a duplicate command scheduler. Outer disconnect/worker-observation cleanup
still needs the subsequent service files; do not declare that chain complete.

A source-proven failure-path defect is in Server_Get. Cross-read evidence:
base_service.c OpenNtBaseServiceGet takes standard handles from reservation or
connection receipts and returns ownership on success; compat/vdm_receipt.c
broker_vdm_receipt_take unlinks/frees the receipt without closing its handle.
ReleaseCommandReply frees only the reply buffer. Once Get succeeds, failure in
wait-event export, reply allocation, or typed stream export returns without the
success-only loop that closes distinct source standard handles. Export cleanup
closes independent duplicates, not those sources. No remaining receipt owns
them, so normal registry drain cannot reclaim them. Potential effect: leaked
broker handles, including pipe writers delaying EOF. No runtime leak experiment
was executed in this audit.

Recommended later fix: one existing-function cleanup exit for the owned source
handles after successful Get, on both success and failure, deduplicating aliases
without losing their original values. Keep RPC-export ownership distinct; do
not add queue/state machinery. Verify allocation/duplicate failures at each
export stage, aliased stdin/stdout/stderr, successful delivery and pipe EOF.
This is a cleanup defect, not another machinery-removal candidate.

Base_service.c subsequently received a complete read and matching hash. Its
original-handler bindings remain synchronous under the service lock. Retained
completed_receipt/exit_code bridge original-record disposal to the parent's
later reply; wow_started/start-event bridge startup reporting, not task exit.
Check/Update preflight reply capacity before publishing original records. Launch
abandonment distinguishes claimed workers from still-owned startup resources.
No redundant scheduler or removable queue is established by this file.

Additional source-proven defect in the same Get cleanup group: on a service-side
error, the standard-handle loop compares each slot with earlier slots but sets
each earlier slot to NULL immediately. With standard[0]==standard[1]==H, the
first iteration closes H and clears slot0; iteration1 compares H with NULL and
closes H again. A later failure (for example wait-receipt resolution after both
stream slots were populated) reaches that path. No concurrent handle-reuse
failure was observed; the incorrect deduplication itself follows directly from
the code. Preserve original comparison values until all distinct handles have
been closed, then clear outputs. Test shared stdin/stdout/stderr plus a later
injected service error, alongside the already documented RPC export failures.
These are two cleanup sites in one ownership chain, not additional queues.

Frontend_registry.c subsequently received a complete read; see Q036.

### Q036 - Frontend registry ownership versus redundant local state

All 2112 lines of frontend_registry.c were read; hash matched the inventory.
The registry retains logical association separately from physical channel
ownership. Original command admission grants io_requested; acquisition waits
for the previous route, and service_finish_io_release clears the active route
only after both worker and frontend closure acknowledgements. The zero-request
response instructs frontend-base to join/dispose its channel before reporting
disconnection. These are real cross-process facts, not same-thread forwarding.

Native root startup has one reserved creator, exact prepared-process binding,
one result event, and a wait for result/child/creator. Failure cleanup releases
its local resources; retained successful roots are reused only after the lease
returns idle. Join decision uses one serialized caller/nonce slot and clears
it at RPC return. Per-caller frontend_return_complete preserves an old lease's
acknowledgement when a later lease resets the shared restored event. These
states cannot simply be replaced by a single event bit.

Native process/member wait callbacks only signal the service lifetime event;
they do not mutate or free roots. Instance associations have reference-counted
parent links: worker watches can retain them after the original frontend object
is removed. Child binding validates cycles before modifying edges. Cancellation
markers retain the selected process until it exits so a missing root cannot
silently become a new-root wait. No additional removable queue is established.
Outer lifecycle.c must still prove wait unregistration/service destruction order.

One small confirmed dead-code item: service_instance_attach declares worker=NULL,
never assigns it, and tests it only in its final CloseHandle branch. Remove that
local and unreachable branch in a later cleanup; no callback/queue replacement
is needed. This is separate from the six machinery candidates and Q024's
redundant conditional.

Q007 narrows but remains open. The normal release path explicitly stops the
channel before acknowledging frontend closure; root close has separate
quiescence/restoration/worker-drain phases. This file does not prove that an
outstanding NTCON exact-frame barrier always completes before that stop. Continue
through native lifecycle arbitration and worker final-frame submission before
calling it safe or defective. Required tests include worker death during frame
publication, individual route release, management return and root replacement.

Lifecycle.c subsequently received a complete read; see Q037.

### Q037 - Service close phases and cross-process WOW task requests

Read all of ntsrv-exe/opennt/source/lifecycle.c and traced its ingress through
main.c, task delivery through worker-base/input_watch.c and
ntvdm-exe/win32/worker_lifecycle.c, and the receiver in
wow32-dll/source/wow_task_termination.c. These provider reads do not advance
their components' ordered file cursor. No runtime test was performed.

The WOW task-close list crosses processes: the service copies identity/task,
signals the worker-owned notification, and the worker fetches one request via
RPC on its input-wait thread. The service validates the retained original row
and bound identity again on dequeue, discards stale requests, and resets the
event only when empty under the same service lock. Duplicate management intent
is suppressed by the per-label requested flag. Signal failure removes the
new request and clears that flag. Worker exit drains remaining requests before
closing the event. This is not removable same-thread forwarding.

The WOW receiver resolves identity to its current task and serializes entry to
the original handler's shared completion state. Its helper thread is required
because that original handler exits its calling thread. Local rejection or a
handler cancellation reopens the same service label for a later explicit
request; it does not immediately enqueue another request or report successful
task completion. The separate helper waiter/ready event requires a fuller
receiver-file review before deciding whether its construction can be reduced.

Frontend management closure is likewise ordered, not duplicate scheduling:
close_requested prevents repeated admission; close_draining waits for NTCON's
Console-return acknowledgement (or actual frontend death) before delivering
Console-close to workers. Reconciliation retains the root until those workers
exit. A plain worker-close instruction uses a different event and commits its
accepted state only after SetEvent succeeds. Acceptance is not completion.

Terminal completion starts retirement only for the root creator, never an
inner request that merely retains the root. Pending creation, parent waits,
frontend admission and native in-flight work defer retirement. After carriers
exit, terminal_retire clears so the existing lease/return path can park and
acknowledge restoration; setting FINAL_CLOSE here would bypass that required
acknowledgement. Keep these distinct phases and the original task authority.

Reconciliation uses the service lifetime event, not a new polling timer; main.c
waits on that event and the independent idle-expiry timer. Main stops/drains RPC
before service destruction. Normal Disconnect unregisters process waits outside
the service lock before freeing connection storage; console-member waits are
also unregistered before their retained handles/storage are released. The
ignored unregister return values and worker-watch retirement path still require
the ordered service_core/worker_registry review; this is not a blanket proof
of every shutdown path. Q007's exact-frame cancellation question remains open:
the acknowledgement ordering does not establish that an in-flight frame wait
is cancellable. No additional removable machinery is established in this file.

Validation requirements for later changes: duplicate and stale task requests,
local handler rejection, worker exit with queued requests, frontend death before
quiescence, nested request completion, and simultaneous DOS/native carrier exit.
Management.c subsequently received a complete read; see Q038.

### Q038 - Management snapshots, retained labels and observation limits

Read all 876 lines of ntsrv-exe/opennt/source/management.c. Cross-read the
Get/Exit call sites in base_service.c, SnapshotCopy RPC caller in main.c,
and observation deletion/pruning in task_observation.c. The latter is still
awaiting its complete ordered review. No runtime validation or product edits.

Keep the label sidecars: they retain names after original Get frees command
metadata, and admission identities used by management selectors. DOS admission
assigns a new identity even when both record address and numeric wait are
reused. Reconciliation consults original DOS/WOW lists under their locks and
the service lock; it does not schedule or complete requests. Pending WOW labels
bridge actual worker binding before the original record becomes visible;
successful original Exit removes corresponding pending labels. Their purpose
is not another task-execution state machine.

SnapshotCopy performs one locked traversal into a caller-owned allocation,
returns no partial tree on allocation failure, and sorts only copied rows.
Native observation suppresses duplicate presentation rows without gaining
completion authority. Missing frontend groups derive from surviving association
metadata rather than a second registry. The RPC wrapper releases the local
snapshot after serialization. Keep local growth/copy bookkeeping.

Do not claim this proves arbitrary DOS program identity: service_dos_delivery_trace
still chooses the last BUSY original record and publishes one direct association
at successful Get delivery. DOS/native trace parents also follow record order;
WOW tasks are explicitly peers. These are concrete limits, not proof of guest
non-LIFO pairing. The already identified program-identity issue cannot be fixed
by sorting, renumbering or deleting the metadata. Follow the observer provider
before drawing a broader conclusion; this audit does not modify that mechanism.

One separate footprint candidate is confirmed by repository references:
OpenNtBaseServiceSnapshot (the flat worker-only API) has calls only in
test/adapter-basesrv/base_service_reservation_test.c; the product RPC uses
SnapshotCopy. Its private service_sort_management_records helper has no other
caller. Later cleanup can migrate those test assertions to the production
snapshot API and remove the old declaration/function/helper together. This is
test-only API redundancy, not a seventh queue/state-machine simplification.

Validation requirements: snapshot allocation failure, original metadata release,
admission reuse, pending WOW binding/exit, missing frontend with surviving workers,
and unchanged management identities after UI sorting. Next ordered file:
ntsrv-exe/opennt/source/native_commands.c.

### Q039 - Native request handoff and single-record result ownership

Read all of ntsrv-exe/opennt/source/native_commands.c; traced the actual
NTVWM execution callback and next-command wrapper, Run16 request wrapper,
and RPC entry points. Those cross-reads do not advance their ordered cursors.
No production edits or runtime tests were made.

Keep the per-launcher pending payload and startup event. Run16 submits across
RPC; NTVWM receives through a different connection/thread. The broker retains
copied payload, exact selected worker generation and stream/context handles.
Delivery transfers the pending record to that worker only after validation and
I/O admission. A short output buffer or ordered I/O release leaves the command
pending; the condition variable releases the service lock while waiting. This
is a real cross-process handoff, not same-thread callback forwarding.

Startup and completion have different authorities. Startup validates the bound
target/receipt, publishes once under the service lock, and hands retained handles
to the waiting caller. CUI completion comes from NTVWM after process exit and
final I/O; GUI startup transfers the same record to gui_records, where its actual
process wait drives completion. Wait callbacks only signal the service event.
Worker rundown moves the existing result record to its still-connected launcher,
marking unfinished work aborted; it does not create a duplicate result registry.
Result consumption matches launcher generation plus request, removes once, and
only a successfully consumed completion permits Console-return decisions.

Keep native_inflight as the aggregate used by admission/retirement, separate
from completed records retained until their launcher consumes them. A zero
request is parent-I/O resume and is not counted as another program. Outstanding
startup waits include worker and caller death. Rollback removes undelivered
payload/resources; it does not invent successful completion for running targets.

One concrete code-reuse simplification: OpenNtBaseServiceNativeExitCode repeats
the GUI/worker/launcher record search already implemented by
service_native_result_record. After preserving its existing peer/type checks,
it can use that helper, check completed, copy result, then delete exactly once.
Both searches use the same list order and launcher-generation/request key.
Also service_queue_native_command has a single-iteration do/while(0) containing
no conditional break (only goto done and a final break); flatten it without
changing ownership-transfer order. These are structural cleanup items, not
additional removable queues or state machines.

Required validation for later cleanup: GUI/CUI success, preflight failure,
launcher disconnect, worker exit before/after startup, short receive buffer,
ordered I/O release, duplicate result consumption and parent-resume request zero.
Ignored wait-unregistration results and final-frame cancellation remain linked
to the existing shutdown/provider audit, not certified by this file alone.
Service_core.c subsequently received a complete read; see Q040.

### Q040 - Service connection ownership and failed-listener cleanup

Read all 404 lines of ntsrv-exe/opennt/source/service_core.c. Cross-read
worker_registry.c's process-exit callback, process-registry/reservation destroy
providers, interactive-scope initialization, and all service wait-unregistration
sites. Other files retain their own ordered cursors. No runtime tests performed.

Keep connection and worker-watch lifetimes separate. RPC disconnection can
precede resident worker exit; the watch retains the process/association and owns
original task cleanup at actual exit. Conversely, a process can exit before RPC
rundown; its context moves to retired_connections so an outstanding transport
context does not point to freed storage. This is deferred resource reclamation,
not another command queue. Normal Disconnect removes authority/list membership
under the service lock, then drains connection waits outside it before freeing
handles/storage. ServiceStop requires live connections, workers and GUI records
to be gone and follows RPC shutdown/drain in main.c.

Confirmed source-level rollback defect: Connect initializes management_labels,
captures initial labels, and creates shutdown, console_close and wow_task_close.
If later frontend association or RegisterWaitForSingleObject fails, the rollback
closes shutdown/console_close/process and releases the association, but frees the
watch without closing wow_task_close or draining management_labels. Neither the
connection-error cleanup nor the process registry owns those allocations.
The normal worker-exit callback does release both, proving the missing failure
branch cleanup. Later repair should reuse service_clear_management_labels and
close the task-close event before freeing the watch; preserve the initial error.
Validate event-allocation partial success, association failure and listener
registration failure with label allocations present. This is not a new queue.

The registered worker watch's wait handle is not unregistered in the read
callback or other service source matches; carry that concrete ownership question
into the complete worker_registry audit rather than treating WT_EXECUTEONLYONCE
as proof that registration resources are reclaimed. Connection/member waits do
have explicit drain calls. Their ignored failure results remain a separate
shutdown-contract question; no successful runtime cleanup is claimed here.

Service startup reverses its own allocated resources on initialization failure;
interactive scope retains scalar data only. Stop's destructive helper calls are
not a retryable transaction: reservation destruction precedes process-registry
destruction. The production caller exits on Stop failure, so this observation
alone is not evidence requiring a new state machine or rollback scheme.
Task_observation.c subsequently received a complete read; see Q041.

### Q041 - Observation facts versus execution authority

Read all 396 lines of ntsrv-exe/opennt/source/task_observation.c and its complete
lib-win32 process-observation provider. Rechecked worker-exit cleanup and the
DOS observer's occurrence selection. No runtime test or product change.

Keep the observation list as diagnostic facts, not a task scheduler. Native
process handles identify actual objects; creation reporting checks the known
parent and deduplicates the same retained process. A process wait only signals
the service event. Pruning changes a presentation flag on an existing direct
record, never its completion receipt or actual exit result. Deletion drains the
wait before closing the handle/freeing storage; callback takes no service lock.
Allocation/registration failures roll back only the diagnostic record, not the
program launch. Native children can outlive their reporting worker/parent.

DOS EXIT matches the supplied occurrence, then checks direct identity and PSP.
It removes an observation and possibly sets observation_exited, without
completing a host request. Replay uses the existing monotonic source occurrence;
missing parents set a coverage gap instead of fabricating an execution parent.
This does not repair bad upstream identity: ntvdm_dos_observer.c still selects
an active occurrence by PSP alone. Keep Q004/Q038's identity boundary explicit.
No queue removal or alternate identity state machine is justified here.

Confirmed lifecycle omission: process-less DOS observation nodes are skipped by
service_observation_prune. service_observation_dos_forget deletes only a matching
DIRECT node, not internal OBSERVED nodes. Worker-exit cleanup removes management
labels/routes but has no DOS observation purge. Consequently an abnormal worker
exit without all guest EXIT events leaves DOS records and observation_count
allocated until service_observation_stop. They are no longer reachable through
a live worker's task-trace request and can consume the service-wide quota across
worker generations. Later cleanup should delete only process-less DOS nodes for
the exiting generation at the existing worker-exit owner; do not delete live
native child observations or infer a successful program exit. Verify abrupt
worker exit, missing EXIT, ordinary exits and a native child surviving its parent.
This conclusion is from the complete insertion/deletion paths, not a runtime
memory-growth measurement.

Simple reuse candidate: service_observation_stop duplicates observation_delete's
wait drain, process close and node free. With calls already drained and the
service still alive, iterate the existing delete helper instead; its count
updates reach zero naturally. Correct the stale stop comment claiming the
callback may take service->lock: the actual callback only signals an event.
This is shared cleanup, not another queue/state-machine removal. Preserve
fail-fast behavior if a registered callback cannot be drained.
Worker_registry.c subsequently received a complete read; see Q042.

### Q042 - Worker registry, admission and wait-registration ownership

Completed the full worker_registry.c read (including the exit callback previously
cross-read for Q040). Traced broker_worker_start_admitted and all watch->wait
references. No production change or runtime test.

Keep the authenticated worker watch, reservation and connection completion wait
as distinct lifetimes. Selection retains exact generation/process grant, does
not silently replace a dead worker, and admits only the matching native kind.
Connect readiness does not supersede an already accepted close instruction.
The connection-owned vdm_exit wait covers pre-Connect failure and original
worker-exit completion; the worker watch owns original DOS/WOW cleanup. Those
callbacks share the existing lock and have different responsibilities, not a
redundant scheduler. Condition-variable waits serialize competing startup
admissions without creating another queue.

The startup callback is synchronous before ResumeThread: original Update,
receipt preparation and frontend admission occur while the worker is suspended.
Failure cancels/drains its connection wait, undoes original admission and releases
the reservation. The transport helper prepares exported handles before resuming.
Result latches preserve the original completion before record cleanup; frontend
retirement still uses the root creator and pending-work gates described in Q037.

Q040's worker-wait question is now a confirmed registration-resource omission.
RegisterWaitForSingleObject writes watch->wait in service_core.c; no production
read or unregister of this field exists. service_worker_terminated frees watch
and its other handles after its one-shot callback. Microsoft's API contract
explicitly requires UnregisterWait/UnregisterWaitEx even for WT_EXECUTEONLYONCE,
and forbids blocking unregister from the callback itself:
https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-registerwaitforsingleobject
Thus freeing the C object is not registration cleanup. A later minimal repair
must give that existing registration one explicit nonblocking cancellation or
external drain owner, preserve callback lifetime, and handle completion-pending
semantics. Do not add a new polling/reaper queue, call CloseHandle on a wait
registration, or synchronously wait for the callback from itself. Verify repeated
worker lifetimes, exit racing RPC disconnect and service shutdown. No runtime
resource-growth measurement has been performed.

The full callback confirms Q041: no process-less DOS observation cleanup occurs
at worker exit. It also confirms Q040's event/label cleanup exists on ordinary
exit but is absent from Connect failure. These remain two distinct cleanup
paths, not new counts for the same defects. No additional removable state
machine was established in this file. Next ordered file:
ntsrv-exe/transport/rpc_security.c (subsequently reviewed with the remaining transport files in Q043).

### Q043 - Transport files and unused delivery journal

Completed the three remaining NTSRV files in inventory order:

- rpc_security.c: synchronous per-call checks and temporary token ownership.
  Its actual lib-win32 peer provider is also synchronous. No handoff queue or
  persistent state is created; token release and thread-context restoration
  occur before return. Retain this boundary.
- vdm_delivery.c: a linked acquisition journal with prepare/ack/forget/commit/
  rollback operations. Repository references prove only test callers in
  test/broker/delivery_journal.c and original_server_lifecycle.c. Product
  sources contain definitions/declarations but no call. Current build inputs
  still include its object in tools/build/native-family/service.cmake,
  monitor.cmake and tools/build/worker/units.cmake. This is a seventh removable
  machinery candidate, specifically UNUSED machinery rather than another
  active queue to replace with callbacks. Remove its product source/header and
  object entries when reconciling the test-only callers and protocol-contract
  expectations. Do not migrate its unused journal into another product layer.
- worker_spawn.c: actual synchronous admission callback before ResumeThread,
  local process attributes and temporary Job ownership. No deferred dispatch or
  second task registry. Retain the pre-resume preparation order. Its failure
  branch calls TerminateProcess then waits indefinitely without checking either
  result, while Job close occurs afterward; failure to request termination
  therefore has no explicit error handling here. This is a cleanup-contract
  followup, not evidence that the normal created-process case hangs. Later
  verification should exercise creation/admission/export/resume failures and
  distinguish termination failure from an already exited process; no speculative
  reaper or additional queue is justified.

Validation for journal removal: rebuild current production link graphs, move or
remove test-only journal coverage according to real production receipt coverage,
then run the existing delivery/rollback tests. Native process startup still needs
its own affected tests. No product modification or runtime validation occurred.
NTSRV ordered source review is now 14/14; open cross-component lifecycle findings
are not closed by that count. Next file:
ntvdm-exe/command/source/mvdm_command_binding.c (subsequently reviewed in Q044).

### Q044 - NTVDM static bindings and per-VM frontend lifetime

Reviewed in inventory order:

- command/source/mvdm_command_binding.c installs a static const provider table.
  compat_command_install validates all callbacks and publishes once; repeated
  installation accepts only the same table. Static storage outlives use, and
  standalone startup installs before execution. No queue or delayed dispatch.
- debugger/register_exports.c directly forwards register setters while adapting
  public WINAPI to internal cdecl. It owns no mutable state or resources.
- frontend/vm_frontend.c was read completely with its interface contract.
  Entries distinguish payload/VM/incarnation identity from channel generation
  and request sequence. The former prevents stale lifetime reuse, the latter
  validates messages on each connection; they are not redundant counters.

The VM frontend uses existing frontend-base service/channel workers, not another
work queue. Dispatch calls the installed provider synchronously on the channel
thread and passes channel stop, worker death, instance invalidation and broker
loss as cancellation sources. Wire metadata is applied after provider dispatch.
Provider buffer pointers and input/context handles remain borrowed until retire.

Registration publishes a busy entry before external calls; condition-variable
waiters release the registry lock and re-find identity after waking. Failure
before broker registration removes it; failure afterward preserves the identity
and rollback owner. Retirement signals invalidation first, requests broker close,
joins the existing service/channel path, unregisters the broker instance, and
only then frees the entry. Errors retain ownership for cleanup rather than
freeing still-borrowed storage. busy serializes control operations; closing is
terminal admission state. Neither can simply replace the other.

No new removable mechanism is established. The full owner contract remains to
be checked in vm_host.c: destroy requires drained control callers and provider
waits must honor the passed cancellation set. Merely passing those handles does
not prove every provider waits on them. Repeated close_error is currently latched;
keep its exact failure semantics visible instead of adding an automatic retry
queue. Required tests for later changes: registration failure after broker
publication, concurrent origin/retire, dispatch cancellation, broker death and
cleanup failure retaining callback storage. No runtime validation occurred.
Vm_host.c subsequently received a complete read; see Q045.

### Q045 - Payload pinning and simple path/memory adapters

Completed vm_host.c, package_layout.c and redir/mvdm_redirector_worker_copy.c in
inventory order. Cross-read standalone cleanup and the VM I/O adapter.

vm_host's users count pins payload storage across registry calls. Payload end
sets closing to reject new pins, waits existing users, and uses releasing to
serialize concurrent closers while releasing the host lock for registry destroy.
Failed destroy retains the payload and permits a later owner cleanup attempt.
Host close rejects new callers but retains the host object; destroy requires
all control callers stopped. Standalone cleanup destroys the executor before
host destruction. Executor destruction/drain and provider cancellation still
require their complete ordered-file review; header promises alone do not close
those obligations. The I/O adapter passes all four cancellation handles through.
No additional queue is present, and closing/releasing/users describe distinct
admission, destructor ownership and borrowed references. Retain them.

package_layout.c contains path construction, bounded COMMAND configuration
validation and session setters, without asynchronous work. Repository source
references use the process-media-roots and validation entry points; other public
variants have no product calls found and should be reconciled with their tests
before footprint cleanup. This is not a new queue/state finding. Preserve the
production path-size checks and installed-package lookup semantics.

mvdm_redirector_worker_copy.c synchronously resolves effective addresses and
calls existing guest-memory copy providers; it creates no state or allocation.
Retain the forwarding boundary and follow provider ownership in its own file.
No product changes or runtime tests. Next ordered file:
ntvdm-exe/session/session.c (subsequently reviewed in Q046).

### Q046 - Session facade and A20 forwarding

Read session/session.c, its full interface, relevant compat host-context cleanup
and standalone disposal call sites; then read softpc/mvdm_a20.c in inventory order.

Session state is the embedded host_context state, not a copied second state
machine: enum values alias the compat states, thread hooks/counts delegate to
compat, and the TLS accessor recovers the containing session. Keep disposal
preconditions (no bound threads or armed escape). Registered resources clean up
while Console is alive, then the supplied synchronous close callback runs,
then text/context and guest-memory lease storage are cleared. The second call
to release_resources inside context_dispose sees cleanup_count zero; callbacks
are not executed twice on this normal path. No queue is created here.

Source references establish that session_request_cancellation and session_complete
have only test callers. They are legacy convenience entry points, not the live
product cancellation mechanism. A later footprint cleanup can remove these
wrappers and the session-only cancellation_reason field after updating tests to
exercise actual compat lifecycle providers. Do not remove COMPLETED/epoch or
completion_code indiscriminately: compat escape handling and real bindings use
the underlying state/result. This is API/field cleanup, not a new live state
machine removal. Full shutdown correctness still depends on producer/thread
joins in standalone and provider files, not merely session_valid.

mvdm_a20.c forwards three historical SAS spellings synchronously to the original
CCPU/SAS provider, which alone owns the wrap mask. No duplicate A20 state or
handoff exists. Retain the thin forwarding functions.
No product edits or runtime tests. Next file follows the inventory after
softpc/mvdm_a20.c; startup/guest-memory providers remain to be audited.

### Q047 - DPMI composition and test-only SoftPC adapters

Read the next four files completely in inventory order:

- mvdm_dpmi_binding.c installs static CPU and DPMI callback tables. Providers
  remain original machine operations or existing compat memory/lifecycle
  functions; installation precedes standalone execution. No work queue,
  dynamic registration lifetime or copied CPU state is created here.
- mvdm_softpc_execution.c is the bounded host_start_cpu fixture bridge.
  Source references show only ccpu_bounded_execution_fixture.c calls it.
  Its local bind/memory flags unwind resources after original return/escape;
  this is not the product worker's execution path. Reconcile build membership
  and move the fixture-only bridge out of production rather than maintaining
  a second product entry. Preserve the actual bounded CPU test coverage.
- mvdm_softpc_guest_memory.c selects existing lease lifetime and forwards
  acquire/release to the CCPU provider. It owns no second borrow registry;
  active/epoch/slots remain in the already reviewed lease context. Retain the
  distinction between session lifetime and active memory borrowing.
- mvdm_softpc_presentation_font.c performs a bounded synchronous SAS copy.
  Its only found caller is presentation_font_snapshot_fixture.c; reconcile
  this test-only snapshot helper with production build inputs. Do not confuse
  it with the actual text/font publication path or remove product font support.

The two fixture-only files are footprint findings, not additional active queue
removals. No production source, build input or test was changed; no runtime test
was run. Mvdm_standalone_worker.c subsequently received a complete read; see Q048.

### Q048 - Standalone initialization and teardown ownership

Read all mvdm_standalone_worker.c and cross-read lifecycle_end, executor destroy,
thread-unbind and capture-heap disposal providers. Source review only.

Retain the per-resource initialization flags: each records a successfully
acquired thread binding, escape scope, memory lease, WOW attachment, wait or
registry. They select partial-startup cleanup; they do not replay product state
or dispatch work through another scheduler. Provider tables are installed before
session activation. The VM submit wrapper calls the existing executor directly.

Cleanup stops observer delivery and lifecycle producers, withdraws command
admission, drains/destroys the executor, then destroys VM frontend storage.
The lifecycle end clears the shared rundown pointer before executor free.
WOW detachment precedes memory release; registered resources retain Console
access until session disposal. Failures to detach WOW or destroy the frontend
return before freeing their required backing state. Exact executor drain and
original-host producer shutdown still need their complete provider reviews.

One concrete contract weakness: session_thread_unbind can return failure when
an unbind hook rejects release, leaving the binding intact. This caller ignores
that result and clears worker_thread anyway. Later session_dispose detects the
remaining thread count and returns failure, but cleanup unconditionally clears
worker_session_initialized and proceeds to capture-heap disposal. Thus its
bookkeeping does not preserve a failed release for a claimed same-owner retry.
The actual main path exits the process on return; this is not evidence of a
currently observed use-after-free or hang. Later cleanup should propagate
unbind/dispose failure without falsely clearing ownership flags; do not add a
retry loop/state machine. Validate a rejecting unbind hook and partial startup.

Startup's fail path preserves its original error while discarding cleanup's
return; keep that distinction explicit in future changes. No additional
removable queue established. Next ordered file:
ntvdm-exe/softpc/mvdm_vm_execute.c.

### Q049 - VM command execution and executor rundown

Read mvdm_vm_execute.c and mvdm_vm_executor.c completely, their interface
contracts, and mvdm_vm_rundown_close in the existing continuation provider.
This is source review, not a runtime acceptance result.

Retain the threadpool handoff: execution waits for a native child and frontend
retirement off the CPU thread, while that CPU must continue guest execution
and acknowledge guest I/O. Submit returns an admission token only after actual
threadpool submission. On failure launch/text remain caller-owned; on success
the job owns them. Cancellation is checked before and after acquiring launch
handles; cancellation racing child creation retires the authenticated frontend
through its existing owner instead of inventing a successful child result.

The per-VM older-token wait serializes reused numeric VM handles until the old
frontend incarnation has retired. Other VM identities are not globally serialized.
The linked jobs list grants input access; active additionally covers resources
and completion publication after list removal. These are different lifetimes,
not duplicate task state. Finishing rejects new producer input before callback
retirement. The job joins frontend callbacks before destroying I/O, removes its
input access under the rundown lock, releases launch/text and continuation, and
only then decrements active and wakes shutdown waiters. Close marks closing,
resets continuations outside the rundown lock, then waits for active zero before
executor free. Together with Q048 host destruction after executor destruction,
this establishes the intended owner ordering. A failed frontend retirement
terminates instead of freeing callback backing storage early.

No removable queue or second state machine established in these two files.
Do not replace this cross-thread execution with a synchronous CPU callback.
This ordering does not prove every lower-level wait responds to cancellation;
Q007's frame wait and the input/I/O providers retain their specific follow-ups.
Future validation should cover submit failure, cancellation racing child creation,
same-VM reuse, concurrent distinct VMs and close during callback retirement.
No production changes or runtime tests were performed.

### Q050 - VM I/O adapter, DOS observer and V7 pointer binding

Read the next three production files completely in inventory order and checked
mvdm_vm_io, mvdm_vm_application_publish and graphics pointer providers.

mvdm_vm_io.c in ntvdm-exe only adapts the frontend callback shape. All four
cancellation handles reach the existing application wait set, which deduplicates
handles, checks cancellation before posting, waits on cancellation plus the guest
acknowledgment event, and resolves the same ticket. This is distinct from Q007's
NTCON exact-frame path: passing cancellation here does not close that separate
finding. The adapter owns no new queue or state. Retain its synchronous forwarding.

ntvdm_dos_observer.c retains the Q004 CPU-hook to RPC-publisher handoff. Callback
ownership is restricted to the registered session and thread; stop withdraws
registration before draining/stopping the publisher. Source still selects active
occurrences and parents by PSP only and overwrites a matching active slot on a
new creation. Therefore repeated PSPs in independent guest contexts can select
the wrong occurrence; this known identity issue is not fixed by the FIFO or by
server-side ordering. Keep it explicit and separate from queue simplification.
The ambient direct tag also remains, not a demonstrated complete request identity.
No additional observer state deletion is justified by this audit.

v7_pointer_binding.c installs static function addresses before guest execution.
Paint borrows the current original EGA plane bytes only for the synchronous
bitmap mutation; the graphics provider holds its lock, applies the pointer and
marks the existing publisher dirty. Clear uses the same provider. No second
register copy, asynchronous borrowed-pattern payload or separate pointer queue
is introduced by this adapter. Retain this thin binding.

All three conclusions are source-level only. No production implementation,
release or runtime test changed. Q004 identity debt and Q007 cancellation follow-up
remain distinct; no new removable machinery is counted here.

### Q051 - Native child launch, Console composition and environment wrapper

Read command_process_compat.c, console_client.c and
mvdm_base_vdm_environment.c fully; cross-read the activation exchange and search
all src/test/tools callers of the environment wrapper.

Native child launch is synchronous. Suspended creation permits required startup
configuration before resuming; the request's atomic started flag enforces a
single attempt, not another scheduler. Temporary inherited handles and the copied
child environment are released after creation. Failure after creation requests
termination and waits before releasing process handles. Like Q031/Q043, the
unchecked TerminateProcess followed by an infinite wait needs explicit failure
contract coverage; it is not evidence of a normal observed hang or justification
for adding a queue. Preserve captured streams and original COMMAND service choice.

console_client.c confirms Q009's five-operation activation rendezvous: one shared
operation/result, two events and a threadpool wait forward calls while the caller
waits. Replace this with the existing synchronous provider operations in a future
approved implementation, preserving endpoint serialization and errors. Count it
once, not as a new finding. The input watcher and bitmap publisher have actual
cross-thread consumers and remain distinct. Destruction drains activation
callbacks, stops publication/input workers, then releases transport, locks and
graphics. Q008 publisher shutdown still needs its provider's full final review;
this composition ordering alone is not runtime proof.

The environment projection wrapper has no production call sites in src. Its only
external function call found in test is prepare(NULL) in
opennt-host/environment_projection_fixture.c. Remove the unused production
wrapper/build membership after reconciling that fixture with the actual environment
provider; do not remove BaseCreateVDMEnvironment or the active environment snapshot
implementation. The wrapper's installed/original/projected fields describe local
rollback ownership, not a live product state machine. Failed restoration currently
only logs and clears retained state, but no product use was found; do not report
this as an observed worker failure. No production edits or runtime tests.

### Q052 - Worker exit ownership and synchronous WOW error presentation

Read worker_lifecycle.c and all three wow_hard_error_decoder/dialog and
wow_private_unavailable files completely. Cross-read worker-base/shutdown_close.c,
mvdm_softpc_event_thread.c ownership selection and worker_exit authorization.

Retain the Console cleanup handoff, unlike Q009 activation forwarding. The
original requesting thread receives the cleanup acknowledgment then parks until
process exit; the cleanup thread assumes the already claimed exit ownership,
binds the session and executes the original Console close path. The finite-grace
helper waits on that cleanup thread, then ends the process. Infinite-grace worker
close already invokes its provider synchronously. Thus the extra thread has a
specific shutdown/liveness role, not a generic decoupling queue. The owner atomic
prevents concurrent original cleanups; broker permission, local owner and original
initialization readiness are different facts. No second task scheduler is present.

Normal lifecycle_end withdraws providers, disarms/joins the threadpool wait,
unwatches the service, signals/stops/joins the input watcher, closes owned events
and clears borrowed connection events. Begin's partial failures are unwound by
the standalone fail cleanup already read in Q048; begin alone is not transactional.
The process-ending grace path must not be mistaken for a join-before-reuse API:
a timed-out cleanup thread is not reusable, and this helper ends its process.
WOW task close invokes the DLL ticket interface and releases a failed management
request rather than spinning or terminating every task. Its DLL implementation
remains an explicit provider review at the later wow32 inventory cursor.

The WOW dialog decoder preserves source button identities after compacting valid
controls. The presenter copies title/message, builds bounded local template data,
uses synchronous DialogBoxIndirectParam and frees copies after return. DWLP_USER
borrows that stack-owned invocation only while the modal call is active. A native
modal message loop is not a redundant custom queue. Unsupported presentation
returns through the existing session termination boundary; it does not invent a
user response. No new removable machinery or production change established.
Future runtime coverage: partial lifecycle start, competing close requests,
Console grace expiration, WOW single-task close and dialog create/cancel/failure.
This entry supplies source conclusions only, not runtime acceptance.

### Q053 - Native Console observation and per-request execution

Read console_state.c and execution.c completely. Main's I/O admission/release
providers were cross-read; the remainder of main and presentation remain next.

Retain the Console guard thread: OUTOFCONTEXT WinEvent notifications are serviced
on its installing message-loop thread, with TLS selecting that guard. It hides
only its selected carrier window and unhooks before returning. Closing a Console
uses a separate invocation-local destruction observation, installed before detach;
its modal loop is actual native event delivery, not another product queue. Screen
capture owns one duplicated buffer handle and rejects inconsistent geometry rather
than publishing a mixed snapshot. Input conversion derives modifiers from each
record and introduces no shadow keyboard state.

Guard stop currently ignores SetEvent/WaitForSingleObject results before freeing
the guard; startup similarly ignores its ready wait result. Preserve the required
join, but make failure handling explicit before releasing thread context. This is
a source-level failure-contract finding, not an observed normal-path crash. No
new timer or queue is needed. Existing geometry fallback handles Console API
constraints; it is outside redundant queue/state deletion.

Execution transfers copied command attachments only after creating the serving
thread; a failed start leaves them with the caller. Each live serving thread owns
its request and native target handle. Active/idle track these local owners, while
broker startup/completion and receipts identify actual request results. The main
loop must continue taking commands while earlier targets run, so synchronous
whole-target execution would break nested requests. Keep the cross-thread boundary.
GUI startup releases local ownership while NTSRV watches actual exit; Console
requests wait for the real target, complete final I/O then report its exit code.
Cancellation does not fabricate successful completion. Zero-length resume is not
another target. Local I/O begin's admission lock is released after launch setup,
not held throughout the target lifetime.

Close sets stop and waits for active zero, then takes the owner lock before freeing
it, covering the final producer's post-signal unlock. However wait success is not
checked. Startup rollback also ignores target termination result before closing
its handle, matching the Q031/Q051 cleanup-contract family. Verify failure handling
without adding retry machinery or conflating descendant observation with completion.
No redundant queue established here; no production edits or runtime tests.

### Q054 - Native worker admission, presentation and command transport

Read main.c, next_command.c and presentation.c completely in inventory order.
Cross-read publication_active/destroy and the native publication callback.

Main separates pending admissions from live I/O users. Admission waits for actual
presentation readiness, retaining the I/O lock only through launch setup. The
main receive loop remains available during earlier execution, allowing nested
commands. Root membership, physical transport and broker-authorized ownership
are distinct; presenting/io_released are not a second task scheduler. Terminal
requests use a single claimed carrier-close owner; local faults request service
disposition instead of granting themselves unrelated cleanup authority.

The 20ms timeout is restricted to sampling visible changes in a hidden native
Console. Input, admission and release use events. Do not remove this sampling
without an equivalent output-change provider. The source snapshot cache suppresses
unchanged samples; the published-cell cache represents acknowledged transport
content, so asynchronous submission means they cannot simply be merged. Latest
sample coalescing remains in the existing shared publisher, not a new local queue.

Before final handoff, presentation disables/drains publication outside the channel
lock, takes a fresh bounded-retry capture, returns only still-unconsumed keys in
FIFO order and obtains the appropriate final barrier acknowledgment. Partial input
failure is latched instead of replaying an ambiguously delivered batch. Snapshot
ownership is released on seed failure. Publication close joins before freeing
callback backing. Main first signals quit and drains request owners before disposing
membership; caller/provider ordering is explicit. The publisher's internal stop
alone does not cancel arbitrary transport work: callers must drain ownership or
signal the borrowed channel stop, as these paths do. Q007's remote exact-frame
cancellation remains a separate unresolved chain, not proved by local shutdown.

The common publication destroy and main membership close ignore wait return values;
record with Q053's join-success contract family rather than inventing another
cleanup state machine. Two no-op control-flow remnants can be flattened without
changing semantics: presentation_begin initializes error to success solely to enter
an always-true block; main's command-loop tail continue has no following loop-body
work. Next_command is already a thin synchronous transport/attachment owner and
needs no added dispatch abstraction. Those two findings are structural simplification,
not queue-removal counts. Preserve all actual error checks and resource boundaries.

No product edits or runtime tests. All five ntvwm-exe files now have source
conclusions; full cross-component chain closure and scope/hash reconciliation
remain required before declaring the entire audit complete.

### Q055 - Run16 frontend scope and launch metadata adapters

Read bootstrap_client.c, frontend_scope.c, image_classification.c and
launch_options.c completely in inventory order. Cross-read seed provider and
main's final finish/end/disconnect/seed-release ordering; main as a whole remains
next. Native request transport was previewed but is not yet counted in this batch.

Bootstrap release only closes local references. Frontend scope retains the broker
root, borrows or duplicates execution context, and owns its local completion receipt.
A returned native target handle is diagnostic ownership only; completion waits on
broker death or the broker receipt, then reads the broker's actual request result.
There is no second launcher completion watcher or queue. Console restoration is
requested through the existing service barrier before local scope release.
The product reads one seed and passes it explicitly to scope_begin_seeded, then
releases it after scope end; preserve that single ownership path.

Three non-seeded begin wrappers have no production callers; found uses belong to
the frontend-scope fixture. They preserve a second context-read/cleanup route that
production does not use. Migrate fixture coverage to the explicit seeded product
entry, then remove the unused wrappers and nullable-provided branch instead of
maintaining parallel ownership paths. In that unused branch early invalid-mode or
orphan-context returns precede its local handle cleanup; do not describe this as
an observed production leak. Preserve environment fallback within the actual seed
not-found case, which is still required for normal launches.

wait_native checks receipt, returns on absence and then redundantly checks receipt
again before consuming the result. Flatten that second branch while preserving
receipt closure and error propagation. It is structural cleanup, not a queue count.
The subsystem-only run16_classify_native_image also has only a test caller; product
uses classify_native_launch_type. Consolidate that test through the production
classification boundary, retaining the common image provider. Launch option parsing
is synchronous, with no persistent scheduler or duplicated lifecycle state.

No implementation or runtime validation performed. Future validation must retain
root/inner launch ownership, seeded and seed-not-found entry, broker loss, startup
failure, receipt failure and Console restoration. No new removable machinery count.

### Q056 - Run16 main request routing and obsolete startup bookkeeping

Read all main.c and native_request_client.c in order. The launcher classifies and
prepares requests, while NTSRV owns worker admission/rollback and completion.
Existing-worker DOS waits on the original parent receipt; WOW startup readiness
is separately latched from final task completion. Native submission packs one
request and frees its local packet after RPC; no asynchronous local queue exists.
The finite connect loop is broker bootstrap only: one process creation attempt,
one absolute deadline and child-death observation. It does not replay task requests.
Do not conflate this startup readiness polling with redundant same-thread work.

Concrete obsolete state: launch_vdm sets published=TRUE immediately followed by
service_start_attempted=TRUE, with no branch/call between them. The only use of
published requires !service_start_attempted. Thus the old local UNDO_CREATION
block is unreachable. resumed is likewise only read in that unreachable condition.
Remove that block and all three flags in a future implementation, preserving
NTSRV's actual startup/rollback provider (Q042). This is obsolete bookkeeping,
not a newly discovered live competing state machine; keep machinery totals separate.

Main's DOS/WOW branch duplicates scope finish/result precedence/end/disconnect,
then enters the common exit performing it again with a NULL scope. Consolidate
one exit sequence with explicit capture-heap ownership, retaining restoration
before disconnect and heap release, and preserving task exit values separately
from connection failure. Also remove launch_native's unused options parameter.
Its invalid native-type return occurs after acquiring environment storage and
bypasses release; current callers validate the type first, so this is an unreachable
product-input cleanup weakness rather than an observed leak. Move validation before
acquisition or route it through cleanup when simplifying.

Native request packing initializes capabilities to zero immediately before copying
start over the entire structure and clearing them again. Remove only that redundant
first assignment; do not remove the post-copy clearing. Keep the selected file path
and caller stream ownership. No queue/removable-handoff count added by these items.
No production changes or runtime tests. Validate DOS/WOW new/resident worker,
GUI wait/no-wait, native Console, broker startup failure, request failure and final
Console restoration when implementing the structural cleanup.

### Q057 - Redirector entry and shared worker providers

Read the redirector DLL entry and all four worker-base production C files.
The redirector wrapper only adapts the loader calling convention and synchronously
returns the original initializer result; no extra lifecycle state or queue exists.

connection.c delegates connection/control ownership to the common client. I/O
release is deliberately BEGIN, physical handle closure, then RELEASED; a failed
acknowledgment is not retried as a fresh acquisition. No local mirror registry is
maintained. These providers and input_watch_bind provide the concrete synchronous
operations behind Q009; they do not require the activation threadpool identity.

input_watch owns a real wait thread for source readiness and terminal instructions.
It duplicates the current source under its readiness lock before waiting, so route
replacement cannot close a handle actively being waited on. Rearm resets the local
pending acknowledgment state; wake is consumer readiness, not a second input FIFO.
Close/cancellation priority is checked before dispatch. Bind is lock-protected and
has no thread-affinity requirement. Retain this watcher, but its destroy ignores
SetEvent and wait results before freeing context; fold into the existing verified-
join cleanup contract finding. Do not replace the watcher with busy polling.

shutdown_close invokes infinite-grace cleanup directly. Only finite-grace cleanup
uses a helper thread so the caller can enforce the declared process-close deadline;
it ends the process afterward and is not a reusable asynchronous cleanup service.
This substantiates Q052's necessary boundary, not Q009's unnecessary rendezvous.

task_observation copies bounded records from the CPU callback into a separate RPC
publisher. Overflow/lock contention records a gap; it does not block guest execution
or replay facts until success. Drain waits for accepted publication or actual thread
exit; stop cancels the publisher and explicitly verifies its join before freeing
storage. A publication failure remains an observation gap, not task completion.
The lost/gap flag and FIFO count describe different conditions. Retain this queue;
Q004/Q050's PSP selection limitation is upstream of it and remains separate.

No production modifications or runtime tests. Five additional source files reviewed;
no new removable machinery. Validate route replacement during wait, close priority,
publication loss/overflow and join failure when implementing documented cleanup.

### Q058 - WOW32 adapters and task-close thread ownership

Read all eight wow32-dll production files in inventory order; cross-read binding
headers and the original W32HungAppNotifyThread entry and terminal paths as caller/
provider evidence only. No mirror source is a cleanup target in this audit.

Class registration uses the original class implementation with existing host
providers. The standalone wow_original_class_capture helper has only fixture
references; reconcile these tests and remove that helper from the production
interface, preserving actual original class registration. Brush ThreadLock maps
to the caller's exception-safe borrow scope, with release in its finally; the
adapter does not own a second lock lifetime. Control extent is immutable layout
metadata; FNID/state use the existing window view. Default-message bits merge
existing tables into caller storage. Task-parent lookup acquires/releases the
existing guest view and validates the TDB signature. None introduces a queue or
independent task state machine.

Task termination resolves a service ticket, claims one serialized active handler,
and starts the original handler on a fresh thread. That provider explicitly calls
ExitThread, including ERROR_CANCELLED and success paths, so it cannot run directly
on the management input watcher. Its original event/target slot are shared, making
serialization necessary. The added waiter owns the handler handle, waits for actual
thread exit, releases the serial gate and reopens a cancelled service ticket. The
ready event publishes the newly created handler handle to that waiter. This is not
same-thread work disguised as a queue, and its gate is not task-completion authority.

There is a concrete failure-contract weakness: failed ready wait skips closing a
non-null handler handle; failed handler wait still clears the active gate without
proving handler exit. SetEvent(ready) is also unchecked. Keep these distinct from
normal-path correctness. A possible simplification is replacing the dedicated
waiter/ready rendezvous with a native thread-completion callback, allocated before
starting the handler; do not implement or count a proven removal until callback
release/lifetime rules and cancellation reporting are checked. No guest algorithm
change is needed. This completes Q037/Q052's provider identification but leaves
that narrow simplification/lifetime follow-up explicitly open.

All 328 inventory files now have source conclusions. This is NOT whole-audit
completion: open cross-component mechanisms, snapshot/hash and production-scope
reconciliation, and consolidated dispositions remain. No product change, build,
release or runtime acceptance is claimed.

### Closure check A - unchanged production scope and Q007 cancellation contract

Recomputed SHA256 for all 328 reviewed inventory sources: zero changes or missing
files. Re-ran build/queue-state-audit/inventory.ps1 against all recorded production
Ninja targets: 877 source units, including 461 mvdm-host and 88 non-mvdm comparison
units; the remaining 328 paths exactly match the audit CSV. No additions/deletions
in this build-graph snapshot. This confirms current generated production graphs;
it does not substitute for a future build after implementation changes.

Q007 now has a definite source disposition: preserve frontend channel/service
ownership states, repair cancellation propagation into the exact-frame barrier.
console_channel.c dispatch discards frontend_base_cancel. Its PRESENT_BARRIER
calls frontend_session_present_barrier, whose wait set is only video_committed,
frontend stop and presentation thread exit. frontend_base_channel_stop signals
channel stop and joins the dispatch thread; CancelSynchronousIo cannot release
this event wait. NTCON forgets channel-owned frame storage only after that join.
Thus a channel cancellation or worker death alone cannot wake the active barrier;
progress depends on an independent presentation/root-stop event. Predicate checks
before waiting do not supply the missing wakeup. This is a proved cancellation
contract gap, not a reproduced production deadlock or a claim that every normal
handoff hangs.

Recommended minimal repair: pass the existing channel cancellation handles into
the existing barrier wait and return an aborted result on cancellation; keep exact
serial validation, original owner identity and join-before-free. Do not signal a
false presentation acknowledgment, add a polling timer or a second lifecycle.
Validation: pause presentation after the barrier resets its event; close the channel
or end its worker, prove dispatch exits and storage is released only after join.
Also retain normal exact-serial success and replacement-frame rejection tests.
This closes Q007's source investigation; runtime verification belongs to the future
implementation packet. Q008 and the remaining listed provider questions continue.

### Closure check B - Q008 frame ownership and Q006 window shutdown

Cross-read the complete publisher worker, graphics capture, graphics publisher
attachment, Console publication controls, KVM frame exchange and Windows worker
join. Q008 disposition is retain the actual cross-thread buffering, with the
already recorded publication join-result failure-contract correction.

Publisher keeps one latest pending copy or dirty source indication. Offers replace
pending data; its one-shot rate timer cannot accumulate a frame backlog. Disabling
admission waits for the claimed sender, then drains latest state synchronously.
Graphics capture makes an owned immutable copy under the bitmap owner's lock;
Console client destruction joins publisher before graphics free. Native capture
uses the same publisher; final drain was verified in Q054. These are real producer,
transport and rendering boundaries, not duplicated execution queues.

KVM's four slots support writer, pending, processing and displayed owners
simultaneously. Processing may still need the prior displayed frame, while a new
pending frame and the producer's next writer coexist. Reducing the slot count
would require changing blocking/retirement semantics; no redundant slot is proved
under the current contract. latest is a reference for redraw/retirement, not a fifth
allocated frame. Failed processing retries only the still-latest frame; replaced
frames retire after no owner retains them.

The Windows worker join signals its dedicated terminal event and verifies actual
thread termination; failure ends the process instead of freeing live backing.
Controller destruction closes the window before destroying the frame exchange.
This closes Q006's platform shutdown follow-up for the selected production build.
Publisher destroy's unchecked wait remains a separate cleanup-contract finding,
not evidence that the Windows KVM join has the same weakness. Q007 remote barrier
cancellation remains its recorded repair, not solved by frame-buffer retention.

Validation for future changes: stalled consumer with writer/pending/processing/
displayed all occupied, replacement while processing, failed presentation retry,
redraw after detach, dirty capture during retirement, and shutdown during send.
Source disposition complete; no new runtime result or production modification.

### Closure check C - Q019/Q028 module lifetime and GDI alias ownership

Question: are the retained callback entries unowned asynchronous work, and
is GDI alias retirement actually connected? This check reads the existing
mirror callers only as evidence; it does not add mirror files to this audit.

The generated DLL entry template binds providers at process attach before
W32DllInitialize. nt_bop.c keeps the successful SafeLoadLibrary("WOW32")
reference in hWOWDll; its five FreeLibrary(hWOWDll) sites are missing-export
startup failures followed by TerminateVDM. The later W32Init failure also
terminates the worker. Current worker lifecycle code borrows this same module
for task-close entry lookup, and does not unload it between tasks. A source
search of hWOWDll/hmodWOW32 consumers confirms no normal task-level unload.
Consequently Q028's published immutable procedure entries and Q019's callback
providers have process-lifetime code under the current production lifecycle.
Retain them; removing old entries on window destruction would invalidate
saved predecessor procedures. This conclusion does not grant support for
unloading and reloading WOW32 in a surviving worker, nor claim that partial
DLL initialization has been runtime-tested. Existing Q025 covers task-owned
window/hook cleanup separately.

The GDI map has a different result. walias.h routes GDI16/GDI32 through the B
alias table. WG32DeleteObject in wgdi.c resolves that alias and calls native
DeleteObject, but neither it nor the generated product bindings call
mvdm_wow_gdi_handle_retire. The only production references to that symbol
outside its definition/declaration are export/import ABI declarations.
The complete deletion function and native-call bindings contain no hidden
retirement. Thus successful deletion leaves a nonzero native value in the
slot; lookup continues to return it, and allocation can reuse that slot only
if the same native numeric handle appears again. This is a source-proven
missing lifetime connection, not a removable queue and not a measured
exhaustion failure. Do not delete the identity map or merely remove its
currently unused retire API.

Follow-up repair must attach retirement to actual resource destruction, not
the guest BOOL result alone: WG32DeleteObject can deliberately report TRUE
for an undeleted selected pen/brush/palette. Include the DIB-special deletion
path and other mapped GDI object classes when defining ownership. Required
verification is repeated create/delete with distinct native handles, stale
alias lookup, handle reuse, deletion failure, and the compatibility TRUE
case that leaves an object alive. That repair is outside this audit-only goal.
Q019 and Q028 provider/lifetime questions are now source-resolved; no new
machinery-removal item or production change is counted.

### Closure check D - Q035 receipt transfer and service rundown

Re-read Server_Get/export_handles, OpenNtBaseServiceGet, receipt take/drain,
reservation release, service disconnect and process-exit cleanup. A successful
receipt_take unlinks its entry and transfers the source HANDLE. export_handles
creates separate duplicates. Disconnect and worker exit drain only entries
still registered, so neither can recover the transferred handles lost by the
Server_Get failure paths. The source leak and the inner Get error-loop alias
double-close recorded in Q035 are confirmed with their full cleanup chain.
The successful Server_Get loop itself preserves comparison values and deduplicates
correctly; do not conflate that loop with the faulty inner error loop.

Keep reservation/receipt storage: it bridges real ownership across launch and
claim. Keep process-exit observation distinct from connection disconnect: the
latter may occur while resident COMMAND remains alive. No new queue removal
follows. Fix the two local cleanup sites together using one owned-handle exit
and close-distinct-before-clearing order. Preserve borrowed wait-event ownership
and separately release exported duplicates. Required tests remain allocation /
duplicate failures, aliased standard streams, normal delivery and EOF. The
process-watch registration issue is separately recorded in Q042, not waived.
This closes Q035's provider/rundown question; no runtime result is claimed.

### Closure check E - Q058 replace only the auxiliary waiter

The original handler calls ExitThread and owns a shared target/event; retain its
fresh thread and the existing serial gate. The additional project waiter and
ready event are removable as one machinery item, without executing the original
handler on a pool callback or changing task completion authority.

Allocate context and CreateThreadpoolWait before creating the original handler.
On allocation/wait/thread creation failure, dispose only acquired resources and
release the existing gate. On success store the handler HANDLE and ticket before
arming the wait, with no timeout and no rearming. Arming transfers context to the
sole completion callback; the caller must not access it afterward. An already
exited handler is still signaled, so fast completion needs no ready rendezvous.
The callback reads the actual thread result, closes its handle, releases the
gate and reports ERROR_CANCELLED through the existing ticket API; a result-query
failure must be reported, not silently classified as success. Close the wait
object and free context once, with no blocking self-join. Module code lifetime
is established by Closure check C; task retirement remains NTSRV-owned.

Microsoft documents that a wait queues its callback on a signaled handle and
that CloseThreadpoolWait defers object release until outstanding callbacks
finish. This supports the one-shot self-contained ownership above; it does not
permit freeing a reused context while another callback is pending. See
[SetThreadpoolWait](https://learn.microsoft.com/en-us/windows/desktop/api/threadpoolapiset/nf-threadpoolapiset-setthreadpoolwait)
and [CloseThreadpoolWait](https://learn.microsoft.com/en-us/windows/desktop/api/threadpoolapiset/nf-threadpoolapiset-closethreadpoolwait).
There is no independent normal-path cancellation owner for this local waiter;
whole-worker termination ends it with the process, as today. Do not introduce
another cancellation registry or application queue for this conversion.

Required implementation tests: handler exits before wait arming; normal and
cancelled exit; repeated tickets/ERROR_BUSY; allocation/wait/thread creation
failures; result-query failure; balanced handle/context cleanup. This is a
source/API-supported simplification, not implemented or runtime-validated.
It adds one candidate to the previous seven (eight total) and closes Q058's
audit follow-up without counting the necessary original handler as removable.

### Q031 provider follow-up - all native child creators checked

Current nthook_install has exactly three production callers: nthook-dll's
create_process.c finish, NTVWM execution.c launch, and NTVDM
command_process_compat.c. All retain responsibility for the newly created,
unreturned child on install/resume failure. The first two invoke TerminateProcess
without checking its result and close their handles without confirming exit.
The third also ignores termination failure and then waits indefinitely. Thus
caller inspection does not establish guaranteed child cleanup: it confirms the
same failure-contract gap in three sites. The installer itself only releases
its duplicated resources and returns the error; it does not assume ownership
of ending the child. This is not proof of an observed stranded child or hang.

Keep one startup transaction and its existing creator ownership. A future fix
must preserve the original startup error while explicitly handling failure to
end the still-unreturned child; do not claim cleanup success by closing its
handles, and do not add a background cleanup queue. Validate failure propagation
and caller output clearing at these three sites together. No production code
was changed. Q031's remaining source question is limited to the separate
bound-thread adapter's suspended-before-entry allocation lifetime, not these
native startup callers. Q033/Q051/Q053 reference this shared conclusion.

### Closure check F - Q015 TLS snapshot ownership

The missing cleanup is a concrete allocation-lifetime gap, not redundant
scheduling. opennt_support_current_teb initializes thread-local Parameters;
OpenNtRtlRefreshEnvironmentSnapshot allocates its Environment with VirtualAlloc
and frees only the previous snapshot on replacement. The pointer is private to
opennt_support_rtl.c; there is no final destructor in that file. Generic owner
unbind/finish and the DLL thread lifecycle do not release this allocation.
TLS storage release alone does not release a separately allocated page region.

A production transient-thread path exists: a Win16 task running the original
WK32WOWInitTask creates another task through host_CreateThread; that function
accesses NtCurrentTeb in the calling task thread. Its binding resolves to
opennt_support_current_teb. Consequently a task that creates another task can
allocate its own snapshot and later end while the WOW worker remains alive.
This is conditional on that operation and successful allocation, not a claim
that every task allocates or that an observed memory-growth measurement exists.
The WX86-only conversion in wkgthunk.c is not evidence for the selected build.
The unused mvdm_base_vdm_environment wrapper is also not a production proof.

Retain the ABI snapshot and per-thread scratch. A later correction should give
the allocated snapshot one thread-exit cleanup owner, covering normal return
and explicit ExitThread, while refresh continues to replace/free the previous
block. Do not make it process-shared without preserving callers' environment
mutation semantics, or add a task queue/registry to track it. Validate repeated
Win16 parent/child launches in one surviving worker, refresh, allocation failure,
thread exit and main-thread process teardown. Q015 source disposition is now
complete; the runtime validation belongs to the later repair.

### Closure check G - Q031 suspended thread parameter ownership

win32_thread_create allocates its argument copy before CreateThread, frees it
on creation failure, and transfers it to the thunk on success. The thunk copies
and frees it before invoking the bound entry. Suspend/resume is therefore an
actual ownership interval; replacing the allocation with caller stack storage
or freeing it when the creator returns would be incorrect.

Current outer sources were checked: original host_CreateThread preserves a
requested suspended start; WOW task creation publishes the handle for the
scheduler's ghTaskCreation resume. The spooler resumes its created thread at
its common exit; event-thread start is explicit. The B event-thread shutdown
provider deliberately leaves a never-resumed thread suspended until process
exit, and joins a resumed one before disposal. This explains the outstanding
parameter in the never-started startup/teardown case: it remains owned by a
still-existing suspended thread and is reclaimed with the process. It is not
an abandoned pointer on the ordinary successful path, nor an artificial queue.
No source evidence justifies deleting this parameter carrier or inventing a
second registry to recover it. Preserve the existing process-terminal scope;
this is not a claim of support for recycling an abandoned suspended worker
inside a surviving session. Mirror caller failure handling remains outside this
non-mirror cleanup scope. Validate create failure, delayed start, normal return,
explicit exit and process termination before resume if changing this adapter.

Together with the three creator checks above, Q031 has an explicit retain /
cleanup-defect disposition. No production edit or runtime pass is claimed.

## Consolidated dispositions and completion

Source audit complete for the frozen production population, 2026-12-01.
All 328 files have individual conclusions; all 58 numbered mechanism records
have source-level dispositions. Follow-ups and Closure checks A-G supersede
the provisional open statements retained in the chronological entries above.
There are zero remaining source-investigation items in this audit. Future
implementation tests are requirements, not claimed runtime results.

### Eight machinery simplification candidates

| Record | Current mechanism | Recommended change | Required preservation / validation |
| --- | --- | --- | --- |
| Q003 (1) | Unconsumed input-ready event | Remove event lifecycle and dead signal | Existing input FIFO, delivery and shutdown |
| Q003 (2) | Production-unused close-state API | Remove state/API after reconciling fixture-only callers | Actual input close/drain owner |
| Q009 | Five synchronous activation operations forwarded through a pool job and two events | Call existing providers directly on requester thread | Provider thread safety, reentry, error propagation, disposal |
| Q017 | DrawState invocation-private critical section | Remove private lock lifecycle | Stack-local drawing/resource cleanup |
| Q026 | Diagnostic TLS admission stack | Use invocation-local context with existing unwind | Nested calls, exception unwind, no identity corruption |
| Q030 | UI-thread mouse handler posts to itself | Direct same-thread delivery | Ordering with keyboard/buttons, burst capacity, focus and mode switches |
| Q043 | Production-linked delivery journal with only test callers | Remove production selection/API and consolidate tests | Real service delivery/rollback path and tracing authority |
| Q058 | Auxiliary handler-wait thread plus ready event | One native completion wait callback | Original handler thread, serial gate, actual exit result, ticket ownership |

These are eight distinct mechanisms, not eight removed FIFO queues. None has
been implemented in this audit. The original handler in Q058 and real CPU/IO,
UI, service-lifetime, PCM, observer and per-VM execution handoffs remain needed.
Q005/Q049 distinguish result identity, job ownership, wake sequence and actual
active work; Q006/Q008 distinguish thread-affine control and frame-slot owners.
They cannot be merged simply because several values change on completion.

### Other actionable findings (not added to the eight)

- Resource/failure correctness: Q002 early-return events; Q010 partial clone;
  Q013 asynchronous completion storage; Q015 TLS snapshot; Q018 font tracking;
  Q019 GDI aliases; Q021 invalid-output lock release; Q034 Console input mode;
  Q035 two stream cleanup sites; Q040 partial connection setup; Q041 dead-worker
  observations; Q042 wait registration; Q048 teardown failure flags. Each entry
  retains its exact path, preconditions, consequence and required validation.
- Shutdown contracts: Q007 missing cancellation in the exact-frame wait;
  Q031/Q033/Q051/Q053 unconfirmed startup rollback; Q053/Q054/Q057 unchecked
  joins; Q058 waiter error paths. Do not free borrowed state before confirmed
  completion or report a failed wait as successful cleanup. Share fixes by the
  existing owner rather than introducing a second shutdown state machine.
- Smaller structural / obsolete production surfaces: Q024 redundant branch;
  Q036 unreachable cleanup; Q038 test-only snapshot API; Q039 duplicate result
  lookup and single-pass loop; Q046 test-only session wrappers; Q047 test-only
  execution/font units; Q051 unused environment wrapper; Q053 redundant flow;
  Q055 unused wrappers and classifier; Q056 unreachable flags/duplicated cleanup;
  Q058 test-only class-capture helper. Production callers and test migration must
  be rechecked when implementing; this audit does not authorize deleting an
  original mirror unit or weakening an integration test.
- Existing DOS program identity mismatch (Q004/Q038/Q050) remains a separate
  correctness boundary. A necessary observation FIFO does not fix identity,
  and this audit does not disguise that problem as a queue simplification.

### Final evidence and limits

The inventory generator was rerun against all eight current Ninja graphs and
13 selected product outputs: 877 source inputs, of which 461 mvdm-host and 88
non-mvdm are excluded mirrors; 328 non-mirror files remain. Comparison with the
review CSV has zero added/removed paths and zero changed/missing source hashes.
All 328 rows are source-reviewed, with no duplicate or unreviewed file. Sources
without keyword matches were reviewed too. Generated bindings and mirror
provider reads are evidence for those rows, not additional completion counts.

Totals: 328/328 files, 58 mechanism records, eight machinery candidates,
zero unresolved source follow-ups, zero production fixes/releases/runtime tests.
Previously delivered T483 removals are not counted again. No original guest,
production source, build selection or active CURRENT/QUEUE packet was changed.
The queued repair package remains unimplemented; this closes only its requested
source audit. Revalidate hashes/callers before implementation because the main
mirror review continues concurrently.

Audit-record checks: documentation governance passed; documentation relative-link
verification passed; scoped git diff --check passed. CSV contains 328 unique
source-reviewed rows with nonempty conclusions, and the record has exactly
58 distinct Q identifiers. No build or runtime gate was required or run for
this audit-only documentation delivery.
