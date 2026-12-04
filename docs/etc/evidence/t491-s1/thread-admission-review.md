# Thread admission and native retirement review

## Question and inputs

Does T491 S-02 need a new generic pending-reference/closing state machine, or can the actual composition retain native lifetime responsibility? Source baseline75b33d350. Production remains unchanged. This bounded review covers the event-thread adapter and related ownership edges; it is not completion of all device, WOW or redirector thread retirement.

## Findings by ownership boundary

| Source | Contract and evidence | Disposition |
| --- | --- | --- |
| src/compat/thread_start.c:create_bound; src/lib-win32/thread/thread.c:win32_thread_thunk | Capture the current owner into an allocated start record. Binding/count begins only inside the child; normal return/explicit exit finishes the binding. Generic count excludes a suspended child. | Do not treat count as a native join. Owner storage must survive creation through native completion. No new reservation machinery justified solely by this observation. |
| src/ntvdm-exe/softpc/mvdm_standalone_worker.c:worker_session and cleanup | Product owner storage is static. Cleanup rejects failed provider detach and session disposal; worker-memory cleanup is a distinct earlier edge. | No demonstrated heap-owner UAF from a suspended child; static storage does not prove resource lifetime safety. Keep resource/producer evidence separate. |
| src/compat/mvdm_softpc_event_thread.c:resume and alert_and_join | Lock serializes resume against closing; a duplicated native handle survives the original public-handle close and final unbinding. A never-resumed suspended event thread is left suspended until process exit. | Existing closing bit is not redundant with a null retained handle: it rejects late admission after successful join. Existing retained handle is not redundant with binding count. Preserve both. |
| src/mvdm-host/softpc.new/host/src/nt_event.c:nt_remove_event_thread | Delegates actual stop/join to the adapter and terminates on rejected join. | This source consumer already has the needed native lifetime boundary; no new mirror hook is needed for the verified path. |
| src/ntvdm-exe/win32/worker_lifecycle.c:end | Drains its threadpool wait and input watcher. | This does not join every original guest/device worker. Do not use it as a universal producer-stop proof. |
| src/mvdm-host/softpc.new/host/src/nt_thred.c:host_CreateThread | Original wrapper adds CCPU creation semantics and an original startup/exception boundary. | Its start record and the adapter's owner-binding record have different responsibilities. Do not remove one as an apparent duplicate allocation without preserving both contracts. |
| src/mvdm-host/softpc.new/host/src/nt_com.c:host_com_close | Contains a bounded native RX wait followed by handle/resource closure. | Source inspection alone is insufficient to prove the wait result is always successful. Device-specific failure reachability remains to be established. |
| src/mvdm-host/softpc.new/host/src/nt_sbdsp.c | Closes the native worker handle after resume; uses ThreadStarted/ThreadFinished device events. | Device completion is not automatically native thread/unbinding completion. No new heartbeat-style patch inferred or applied. |
| src/compat/publication.c:destroy; src/compat/wow_shared_clock.c:stop | Each owns a distinct publication worker and retains its own native thread handle. | These are separate data owners, not extra bindings of the original CPU thread. No shared global thread manager is warranted by superficial similarity. |

The heartbeat H1-H4 production candidate remains explicitly rejected. None of these observations revives it or establishes it as a performance prerequisite.

## Deterministic verification

Expanded test/compat/softpc_event_thread_shutdown_fixture.c against the actual adapter, not a copied state machine. A failed resume(NULL) must return ERROR_INVALID_HANDLE and allow a subsequent valid capture. Duplicate resume must return ERROR_ALREADY_EXISTS. A barrier holds the worker alive after it closes its original public handle; the joiner must remain blocked until the barrier is released. Repeated join must succeed. Late resume after terminal join must return ERROR_OPERATION_ABORTED, even though the retained handle is now null.

The existing test/observation/verify-thread-start-boundary.ps1 now requires the new assertion marker and fingerprints both the provider and fixture. Command: pwsh -NoProfile -File test/observation/verify-thread-start-boundary.ps1 -BuildRoot build/t491-event-admission-check -Architecture x86 (absolute owned path supplied in the actual invocation). The integrated runner rebuilt only the changed fixture object/link and all four selected programs passed. The session fixture also covers the suspended child retained until join, rejected bind rollback, normal/explicit exit and cross-module binding.

Five additional runs passed; [raw outputs, times and identities](event-admission.json). Process wall median 16.1253 ms, range 15.6279-133.2459 ms. These times include process startup and diagnostic synchronization, not guest latency or repair A/B.

## Work and cost accounting

Production file/mirror point/added/deleted-line delta:0/0/0/0. Production time/space complexity, query count, allocation count and performance benefit are unchanged. New tests issue four adapter resume requests (one invalid, one successful, one duplicate, one after closure) and two join requests, versus one successful resume and one join previously. Native helper thread creation remains two; added persistent product state is zero. Test work/space is bounded O(1). This evidence prevents redundant state from being introduced; it is not a speedup.

## Remaining decision

S-02 remains open for original device/WOW/redirector shutdown reachability and negative release paths. A general reservation gate is not admitted merely because a synthetic caller could violate ownership preconditions. A production repair needs a reachable composition defect and the smallest fix at its owner. Continue state/lifecycle review before broader decoupling or conditional algorithm changes. Full and T491 delivery remain pending.

Follow-up: [selected device and quick-mode evidence](quick-arm-interleaving.md) confirms the old DSP thread functions are absent from the current final link. The earlier DSP row is source-only and must not be treated as an active product thread defect.

## Adaptation-first follow-up at 7efc150e5

The owner prioritizes zero-new-mirror correctness and simplification. Inspection of thread_start.c:create_bound and lib-win32/thread/thread.c:win32_thread_create finds identical entry-cardinality and void-entry/parameter checks on initialized calls. However create_bound performs them before its initialization check. Blindly deleting that block changes the error for an invalid entry before initialization from ERROR_INVALID_PARAMETER to ERROR_INVALID_STATE. Existing session fixture covers a valid entry before initialization, not this combined-invalid case. Therefore simple deletion is not admitted as behavior-preserving. A follow-up must establish the intended public error precedence and test it; this observation does not justify a new generic validator abstraction or claiming a measured speedup. Both current checks are O(1), no allocation, four entry-null classifications each; compiler elimination and cycle cost have not been measured.

The WOW clock path was also traced through mvdm_softpc_wow_page_domain.c:page_domain_dispose and wow_shared_clock.c. Stop/join precedes remove_virtual_memory(clock_intel_address), then dispose releases the host page. The second stop in dispose sees thread=NULL and does not wait again; it may signal the still-owned stop event. The steps are separate native-producer, guest-mapping, and host-storage responsibilities, not duplicate native joins. Existing wow_shared_clock_test.c asserts native termination, no post-stop updates, storage retained until dispose, repeated stop, failed-start-shaped cleanup and reallocation. These source/test assertions were inspected, not rerun in this follow-up while guest timing is active.

Neither source review proves universal original-worker retirement or resolves outstanding COM/FDC/WOW/redirector reachability. No production changes, additional state, mirror changes or runtime benefits are claimed for this review.

## Redirector and memory-retirement follow-up

Source checkpoint f6b0f4d5b; [source hashes and actual-adapter contract run](redirector-lifetime-review.json). The cross-DLL fixture uses the real mvdm_redirector_dll_entry adapter but supplies its own VrDllInitialize body in thread_start_module_fixture.c. Its marker actual_redirector_entry=1 is evidence of loader ABI forwarding and shared binding, not the original VrInitialize/VrUninitialize implementation or complete redirector shutdown.

The current VDMREDIR.dll.map contains VrpAsyncNmPipeThread, VrDlcWorkerThread and an import of opennt_create_cdecl_thread_named. In vrnmpipe.c, a valid async request lazily creates VrpNmpSomethingToDo and the native worker. VrpAsyncNmPipeThread waits in an infinite snapshot/event loop. VrTerminateNamedPipes has no selected cleanup body. VrUninitialize deletes four critical sections and sets IsVrInitialized false; it is reachable both from DLL process detach and VrDispatchTable slot0x01. Therefore process detach alone is not a sufficient lifetime analysis. LoadVdmRedir in nt_bop.c only frees the module on load/export-resolution failure before publishing VdmRedirLoaded; the inspected successful-load path does not unload it. Actual guest invocation of uninitialize with a live async request remains unproven.

The composing worker installs wow_user_session_attach before running the guest, including character-I/O mode. Cleanup calls wow_user_session_detach before mvdm_softpc_guest_memory_end. Detach rejects binding counts other than1 before unregistering hooks or retiring the provider. Thus an already-bound original redirector worker causes ERROR_BUSY before guest-memory retirement; the later session_dispose count check is not the sole guard. Do not add a second global reservation manager to repair a hypothesized late-count bug in this path. This argument excludes suspended/unbound children and does not establish safe original VrUninitialize ordering. Guest-memory copy retirement separately uses its existing SRW boundary; it is not a native thread join.

Command: pwsh -NoProfile -File test/observation/verify-redirector-async-publication.ps1 -OutputRoot build/t491-redir-lifetime-check. Result27 assertions,0 failures, process wall232ms. This rebuild exercises production async adapter/location/session/lease and thread bridge against controlled memory, not real pipe I/O. Invalid owner, stale epoch, cancelled owner and ended memory reject publication; successful read preserves payload/error/count order; failed commits stop subsequent writes. No source repair was applied: production operations, time/space complexity, allocations and mirror delta remain unchanged; measured speedup is not claimed.

Disposition: preserve the existing owner/epoch checks and pre-memory detach gate. Do not admit a generic lifecycle rewrite. Follow-up trigger is a real or exact-source request/uninitialize interleaving proving access after original critical-section destruction, or a suspended child reaching resource access after retirement. COM separately requires a real opened port and evidence that its30s native wait fails before resource closure; the unchecked original wait is source risk, not a demonstrated cause of ordinary Win31/Win95 execution latency. S-02 remains open for these concrete boundaries rather than all worker retirement being inferred from this fixture.

## Suspended creation inventory

[Current source hashes and final-link symbols](suspended-thread-inventory.json), checkpoint7d2995072. This inventory distinguishes concrete creator protocols from an assumed missing global reservation count.

| Creator | Publication/resume owner | Disposition |
| --- | --- | --- |
| nt_event.c:nt_start_event_thread | Event handle retained before resume by mvdm_softpc_event_thread_resume; closing rejects late admission. nt_fulsc.c owns activation. | Existing tested adapter contract retained. Never-resumed thread remains suspended until process exit; no new state. |
| nt_thred.c:host_CreateThread | Always creates suspended, calls ccpu386newthread, then resumes unless caller requested suspension. | The CCPU preparation is a distinct responsibility, not a duplicate of compat binding. An immediate caller can retain a suspension deliberately. |
| wkman.c:WK32WOWInitTask | Stores native identity in TDB and duplicated ghTaskCreation; WK32WowSyncNewTask takes/clears it, resumes and waits for creator event or child exit. | Follow original task handshake; a generic automatic resume would violate initialization order. This inspection is not a complete failure-path runtime test. |
| wspool.c:WG32SpoolFile | Creates suspended before OpenPrinter/StartDoc/StartPage, resumes on common exit path, closes public thread handle. | Concrete ownership risk described below; selected in actual WOW32 DLL, separate from generic owner storage. |
| vjoy.c:JoystickInit | Only after driver open; sets bEnabled, performs initial driver read, resumes and closes public handle. | Driver-dependent path, selected in VJOY DLL. Do not infer it ran in ordinary desktop samples. |
| nt_sbdsp.c old DMA worker | Suspended create/resume exists in source. | Previous final-link evidence excludes this old path; no live-product defect attributed. |
| nt_timer.c / nt_reset.c | Heartbeat initialization and original resume. | H1-H4 remain rejected; no revived candidate or prerequisite. |

cmdexec.c's CREATE_SUSPENDED belongs to process creation, not this bound-thread API. The earlier host/vdmredir-only search was insufficient to cover WOW and VDD creators; the wider inventory above corrects that scope.

For the selected spool path, when thread creation succeeds but OpenPrinter, StartDoc or StartPage fails, ul remains -1. The common exit path resumes the thread and subsequently frees lpwowSpool. WOWSpoolerThread first dereferences lpwowSpool->fOK. A delayed child can therefore read the freed record. This is a source-order counterexample, not a reproduced production crash or evidence about ordinary Win31/Win95 desktop speed. Existing spool_failure fixture projects OpenJob/CloseJob/carrier helpers, not WG32SpoolFile/WOWSpoolerThread, so its pass cannot validate this lifetime.

Minimal candidate direction: postpone native thread creation until printer/job/page setup succeeds, and explicitly unwind printer/page/job/file/record ownership if creation then fails. This avoids creating any thread for setup failures and removes the need for suspended startup in this helper; it requires changed mirror points and exact failure-injection verification, hence is not applied under the zero-new-mirror priority. A generic pending-owner manager would not fix the shared-record lifetime. Do not close this finding merely because the generic session detach gate rejects live bindings.

Production changes and runtime benefit this round:0. Existing valid task handshake complexity remains O(1) state and native waits; no elapsed-time reduction measured. For the unimplemented spool direction only, setup-failure work would remove one CreateThread, one ResumeThread and one CloseHandle, plus corresponding native start-record allocation; actual latency/space savings remain unmeasured. Preserve this concrete conditional finding while advancing independent S/D/A tasks.
