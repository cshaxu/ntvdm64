# S26 file87: kernel/queue.c

P40 whole-file source review complete; final cached build, dual publication and targeted tests passed; see [receipt](p40-result.json).
Residuals remain pending owner disposition, not automatically approved by review.

Pinned XP object: a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
Source/XPSP1/NT/windows/core/ntuser/kernel/queue.c,
blob acb3619e95949290c2ad8b9174f86a6ed58aa3b1,
SHA256 6c95b8fedb8888712da300f722818d17582c402a749d65dba62c7c01297af918.
Raw before/original copies, actual object flags, compile trials and census are
in build/t485-s26/p40. The unit inventory covers71 definitions/70 names,
including both conditional xxxProcessHungThreadEvent definitions.

## Restored units and remaining scale

Restore original _AllowForegroundActivation and ClearWakeMask, including their
original signatures/bodies. Restore the full original DBG validation block:
DebugValidateMLIST, DebugValidateMLISTandQMSG and the original else macros. This
block was previously omitted, not a pre-existing #error exclusion; it is now
original source again. The fixed retail product does not select DBG, and the
existing userk.h diagnostic-configuration stop is unchanged. No new exclusion
condition is created. Existing queue.c DBG #error remains under its original
condition and retains the original excluded-body extent.

Restore adjoining original comments and setup-name explanation. Restore the
original GetAppImeCompatFlags spelling: the symbol inventory finds no selected
client implementation or renamed-symbol consumer requiring this third alias.
Retain the two actual conflicting client/kernel GetAppCompatFlags names,
whose client implementations are in client/winmgrc.c in the same product link.

The SET_PUDF adaptation formerly captured a local variable named ppi. That was
not evidence against restoring _AllowForegroundActivation. It now obtains the
same existing current runtime process through PpiCurrent; no new state,
provider or fallback is added. In zzzShowStartGlass no callback or ownership
change separates its existing ppi lookup from this scalar assignment.
The original declaration/list/global scaffolding remains even where unused.

Nonexcluded23points/6344lines ->18/6168: -5points/-176lines.
Raw19points/6174lines, one original #error exclusion, zero unresolved masks.
The count is byte-sensitive, including endings and diagnostic resets.
No source retirement or changed census population is claimed.
The final matching-code line audit reports zero mismatched original lines;
line numbers themselves are not a reason to retain omitted code.

## Actual remaining binding and intra-function boundaries

- The precomp replacement selects the existing finite process/thread/task
  layouts, callback contracts, FALSE retail exception filter and original
  userk declarations. Actual original kernel THREADINFO/PROCESSINFO objects
  cannot alias a modern user-mode runtime projection.
- GetAppCompatFlags and GetAppCompatFlags2 require distinct internal names
  because both original client and kernel implementations coexist in WOW32.
  Their algorithms remain original; the unused third rename was removed.
- InitiateShutdown is undefined before its original declaration because the
  modern Windows SDK maps that name to its public shutdown API; this is a
  declaration namespace boundary, not a replacement shutdown algorithm.
- The original kernel INIT alloc_text pragma cannot place a user-mode WOW
  function into the kernel initialization/discard protocol. Its omission is
  unconditional and measured, not hidden behind a fabricated branch.
- SetAppStarting retains its original list mutation and state checks. The
  omitted InternalSetTimer uses gptmrMaster/CheckAppStarting on the RIT with
  real EPROCESS creation times and the system foreground-PID array. Host
  ShowStartGlass owns presentation; duplicating the RIT timer/list would not
  restore native ownership.
- ClearAppStarting keeps original REMOVE_FROM_LIST. The local PROCESSINFO
  spelling selects the existing finite process layout for its field offset;
  userk's complete kernel type has a different layout. Its scope is limited
  to that function, with the two bindings placed in original blank slots to
  remove redundant diagnostic resets. No original statement is displaced.

## WinEvent and task lifetime

Original DeferWinEventNotify/zzzEndDeferWinEventNotify in userk.h:6478 use
CheckCritIn, gdwDeferWinEvent, gpPendingNotifies and
xxxFlushDeferredWindowEvents. They defer the kernel USER notification list,
not an arbitrary application callback. The project has no duplicate of that
list or dispatcher; copying their counters into B would not defer notifications
owned by modern USER32. Therefore the two original calls cannot be directly
restored against the finite native input provider. Their blank replacements
remain explicit measured differences; no no-op macros or new queues are added.

The actual selected chain is zzzInitTask -> init.reattach ->
wow_input_group_commit. It commits the original membership calculation through
AttachThreadInput; labels are temporary and cleared before later operations.
Plan allocation precedes initialization; release is in the lifecycle owner's
finally block. Initial guest publication/start notification occurs only after
successful initialization, through the existing pending/acknowledgement path.
The existing init-notification fixture exercises recursive initialization,
notification failure and retirement; task-order covers original list and
execution sequencing. These are selected for final validation, without claiming
they prove arbitrary native WinEvent delivery is globally suppressed.
Journal record/playback remains the explicit owner-accepted unsupported boundary;
it is not used as an explanation for the distinct WinEvent notification calls.

## Complete unit dispositions

The following records distinguish the original kernel object/allocator/identity
requirements from the actual finite runtime provider. No omission is justified
merely by absence of a product caller or by a current adaptation needing itself.
Pure declarations and directly composable functions have been restored.

| XP function and original lines | Disposition and concrete boundary |
| --- | --- |
| DebugValidateMLIST:48-92 | Retained original unit; selected bindings and any intra-function differences reviewed separately. |
| DebugValidateMLISTandQMSG:94-108 | Retained original unit; selected bindings and any intra-function differences reviewed separately. |
| _AllowForegroundActivation:115-121 | Retained original unit; selected bindings and any intra-function differences reviewed separately. |
| xxxSetProcessInitState:131-221 | Original process-attached W32PROCESS and its InputIdleEvent pseudo-event require PsGetProcessWin32Process/AllocateW32Process and the USER notification critical section; a native HANDLE is not the original referenced event object. |
| CheckAllowForeground:233-338 | Locks a process by client ID, references its primary token/authentication LUID and arbitrates foreground rights across original W32 processes; the finite per-worker projection cannot implement host-wide token/foreground arbitration. |
| xxxUserNotifyConsoleApplication:351-399 | Requires LockProcessByClientId, PpiFromProcess, kernel initialization and foreground arbitration from the preceding two units; native Console ownership is external to the WOW task view. |
| UserSetConsoleProcessWindowStation:412-435 | Sets the actual EPROCESS window station through PsSetProcessWindowStation while holding the kernel process/USER locks; a worker-local window-station scalar would not own this state. |
| xxxUserNotifyProcessCreate:452-589 | Locks newly created EPROCESS/ETHREAD objects and installs native process startup/pseudo-event state before client initialization; registration of a WOW task is not creation of those kernel objects. |
| zzzCalcStartCursorHide:599-682 | Maintains global W32PROCESS.NextStart/StartCursorHideTime, gtimeStartCursorHide and updates the RIT cursor image. Existing start_cursor uses the host ShowStartGlass provider; copying the old global cursor list would create a competing presentation owner. |
| SetAppImeCompatFlags:709-806 | Retained original unit; selected bindings and any intra-function differences reviewed separately. |
| SetAppCompatFlags:819-963 | Reads ETHREAD->EPROCESS->PEB (including AppCompatFlagsUser) for native 32-bit processes. The WOW projection's module and supplied compatibility flags are not those native objects; original SetAppImeCompatFlags remains intact rather than replacing this native-process path with a filename guess. |
| GetAppCompatFlags:974-983 | Retained original unit; selected bindings and any intra-function differences reviewed separately. |
| GetAppCompatFlags2:992-996 | Retained original unit; selected bindings and any intra-function differences reviewed separately. |
| GetAppImeCompatFlags:998-1006 | Retained original unit; selected bindings and any intra-function differences reviewed separately. |
| CheckAppStarting:1017-1045 | RIT timer reads PsGetProcessCreateTimeQuadPart from each real EPROCESS and clears the system foreground-PID array. The local task view has neither real Process pointers nor ownership of that host-wide array. |
| SetAppStarting:1057-1087 | Retained original unit; selected bindings and any intra-function differences reviewed separately. |
| ClearAppStarting:1098-1103 | Retained original unit; selected bindings and any intra-function differences reviewed separately. |
| zzzInitTask:1114-1367 | Retained original unit; selected bindings and any intra-function differences reviewed separately. |
| zzzShowStartGlass:1377-1405 | Retained original unit; selected bindings and any intra-function differences reviewed separately. |
| GetJournallingQueue:1411-1439 | Finds original desktop PHOOK chains and returns the owning thread's real PQ. Journal record/playback is an owner-accepted unsupported boundary; native hooks are not represented by these private hook objects. |
| ClearQueueServerEvent:1453-1460 | Retained original unit; selected bindings and any intra-function differences reviewed separately. |
| ParseReserved:1462-1491 | Retained original unit; selected bindings and any intra-function differences reviewed separately. |
| xxxCreateThreadInfo:1519-2189 | Creates and attaches real THREADINFO to ETHREAD, captures native PEB/TEB, locks desktop/windowstation objects, allocates Q and kernel events and performs client callouts. Existing finite runtime binding does not own native thread creation or these kernel objects. |
| AllocQueue:2201-2261 | Allocates real Q from the kernel paged lookaside, copies active key state and locks the cursor. The input adapter's scratch component labels are explicitly not Q storage. |
| FreeQueue:2268-2286 | Frees the same kernel Q through ExFreeToPagedLookasideList; passing a scratch membership label would violate the allocator and object lifetime. |
| FreeCachedQueues:2293-2301 | Destroys the kernel Q lookaside allocator. There is no corresponding native queue allocator owned by this worker. |
| zzzDestroyQueue:2310-2481 | Transfers keyboard/mouse/capture ownership among real shared input queues, unlocks windows/cursor and deletes native input messages. AttachThreadInput does not expose those private queues for manual destruction. |
| UserDeleteW32Thread:2496-2572 | Final kernel W32-thread deletion releases referenced objects, removes PsSetThreadWin32Thread attachment and frees Win32 pool storage. The native thread remains owned by Windows, not the WOW projection. |
| UserDeleteW32Process:2587-2626 | Final process-object deletion resets PsSetProcessWin32Process and private handle bitmaps under kernel locks. A task carrier cannot detach the operating system's W32 process. |
| FLastGuiThread:2634-2639 | Reads original PROCESSINFO.ptiList and THREADINFO.ptiSibling. Current runtime membership is an independently owned desktop LIST_ENTRY, not that native singly linked process list; adding stale alias fields would introduce an unmaintained second membership view. |
| xxxDestroyThreadInfo:2665-3185 | Operates on dying ETHREAD state, thread desktop locks, real native windows/hooks/clipboard/DDE/timers and kernel stack-swap policy. The retained task/cleanup providers are finite WOW-resource lifetimes, not this operating-system teardown authority. |
| CleanEventMessage:3196-3224 | Frees QEVENT payloads (including private NOTIFY, asynchronous-send atom and window-position records). These are original kernel-message allocations, not public MSG values or local broker records. |
| FreeMessageList:3233-3246 | Traverses private MLIST/PQMSG then delegates payload destruction and paged-lookaside deletion; native USER messages cannot be acquired through this private list. |
| DestroyThreadsMessages:3254-3282 | Traverses Q.mlInput and invalidates idSysPeek pointers before freeing message entries; current scratch queue labels contain neither list nor peek-pointer ownership. |
| InitQEntryLookaside:3292-3324 | Builds nonpaged allocator metadata for the kernel paged PQMSG lookaside using Win32AllocPoolNonPagedNS and ExInitializePagedLookasideList. No public native-message allocator has this contract. |
| AllocQEntry:3335-3371 | Enforces the original session message quota then allocates/link-counts PQMSG entries from QEntryLookaside; neither the host message queue nor its quota is represented by the finite adapter. |
| DelQEntry:3380-3415 | Unlinks and frees original PQMSG through the matching paged lookaside; replacing that free with HeapFree would be a different allocator contract. |
| CheckRemoveHotkeyBit:3427-3451 | Inspects original MLIST for remaining WM_HOTKEY records before changing wake/change bits. No public native-queue list is available; clearing a sampled bit without the list would change its predicate. |
| FindQMsg:3462-3582 | Searches and deletes private PQMSG records with original PWND validation, DDE transaction release and hotkey accounting. Public PeekMessage owns this operation in the native route, not adapter scratch labels. |
| CheckQuitMessage:3591-3613 | Uses THREADINFO.mlPost count and TIF_QUITPOSTED/exitCode to synthesize the kernel WM_QUIT record through StoreMessage. Native queue posting/quit state is owned by USER and is not the sampled task wake state. |
| xxxReadPostMessage:3624-3750 | Reads the private post list, maintains quit/hotkey state and calls original DDE tracking hooks. There is no private native post list in the task projection. |
| xxxProcessHungThreadEvent:3760-3876 | Manipulates kernel ghost-window ownership, PWND checkpoint/visibility fields, thread locks and shell-hook delivery. Both original conditional implementations require real PWND lifecycle, not HWND snapshots. |
| xxxProcessHungThreadEvent:3880-3896 | Manipulates kernel ghost-window ownership, PWND checkpoint/visibility fields, thread locks and shell-hook delivery. Both original conditional implementations require real PWND lifecycle, not HWND snapshots. |
| xxxProcessEventMessage:3917-4388 | Dispatches original internal QEVENT records through private window, capture, activation, async-send and WinEvent owners. These are not public thread messages and cannot be replayed through a generic adapter queue. |
| _GetInputState:4402-4410 | Restored complete original wrapper and scoped QS macros; existing public GetQueueStatus owns the real native queue. One B macro maps the dependency, without private journal/sampled-state mutation. |
| _GetQueueStatus:4424-4448 | Consumes and clears original change bits including fsWakeBitsJournal/QS_TRANSFER. The finite view is a sampled scheduler projection with no journal-owned wake state; restoring its mutation as the public query authority would split native queue ownership. |
| xxxMsgWaitForMultipleObjects:4467-4561 | Waits on kernel object pointers with queue-server event, USER critical-section release/reacquire and idle-hook dispatch. Current host wait callback uses a different finite HANDLE/event contract and cannot receive the original object-pointer array. |
| xxxSleepThread:4572-4772 | Combines kernel queue wake arbitration, foreground/expunge hooks, kernel event waits and original taskman scheduling. The native lifecycle wait/message bridge retains its finite ordering without owning ETHREAD/kernel queue wake fields. |
| SetWakeBit:4787-4852 | Changes real Q keyboard/mouse owners, checks the host screensaver, boosts foreground priority and signals original kernel/task events. A sampled wake-bit cache is not the native input producer. |
| TransferWakeBit:4863-4906 | Transfers keyboard/mouse queue ownership between real THREADINFO objects referenced by Q.ptiKeyboard/ptiMouse. These fields do not exist in scratch labels and cannot be recreated as parallel native ownership. |
| ClearWakeBit:4917-4940 | Conditions clearing on Q.mlInput count, journal state and QF_MOUSEMOVED; using only projected bits would omit the native queue predicates. |
| PtiFromThreadId:4954-5008 | References ETHREAD by client ID, tests termination and returns its kernel THREADINFO under original locks. The existing bounded find_thread callback instead resolves owned tasks; it cannot expose arbitrary native kernel threads. |
| StoreMessage:5019-5036 | Reads original PWND handle and global server cursor coordinates under USER lock. A native HWND/GetCursorPos reimplementation would be a different message snapshot boundary, not restoration of the original owner. |
| StoreQMessage:5050-5080 | Creates original PQMSG metadata and cursor/extra-info/QEVENT state under USER lock, including original REDIRECTION branch. No equivalent kernel message storage is owned by the task adapter. |
| xxxInitProcessInfo:5092-5173 | Initializes real W32 process startup/foreground/LUID/WOW64 state using PsGetProcessWow64Process and native process objects. Registration of finite WOW process data cannot initialize the host process object. |
| DestroyProcessInfo:5198-5451 | Destroys original process-owned desktop/windowstation/cache/idle events, queues shell notifications and changes system foreground ownership. Existing scoped task retirement must not perform that native OS teardown. |
| ClearWakeMask:5457-5461 | Retained original unit; selected bindings and any intra-function differences reviewed separately. |
| xxxGetInputEvent:5472-5531 | Exposes the original kernel queue event, dispatches hook/idle effects and examines native input bits. The retained ClearQueueServerEvent operates only on the existing owned task event, not this native USER event service. |
| xxxWaitForInputIdle:5542-5677 | Locks arbitrary W32 processes/threads and waits on their native startup or pseudo-event objects, including process-exit conditions. The scoped task idle waiter cannot replace that cross-process kernel service. |
| xxxPollAndWaitForSingleObject:5698-5872 | Combines referenced kernel objects, a USER queue event, critical-section release and WOW scheduling. Current host HANDLE waits cannot accept the original PVOID execution object/ThreadLockObject lifetime. |
| WaitOnPseudoEvent:5888-5915 | Creates a native event then converts its HANDLE into a referenced kernel event pointer through ObReferenceObjectByHandle; closing the HANDLE is safe only because of that object reference. Returning a HANDLE in its place violates the original contract. |
| xxxSetCsrssThreadDesktop:5931-6030 | Temporarily binds and locks the actual CSRSS thread desktop and pumps its queue while restoring protected object handles. This worker is not CSRSS and does not own those objects. |
| xxxRestoreCsrssThreadDesktop:6032-6078 | Complements the preceding locked desktop/protected-handle protocol and pumps the native CSRSS queue; no equivalent ownership exists in a WOW task record. |
| GetTaskName:6085-6118 | The complete function falls back from captured name to ETHREAD/EPROCESS image filename. Restoring only the convenient captured-name branch would alter the original function rather than restore its full contract. |
| xxxQueryInformationThread:6129-6317 | References arbitrary ETHREAD objects and exposes original desktop, shutdown, task-name and hung-state information through kernel thread-info classes. Finite runtime task IDs are not the original thread-object namespace. |
| xxxSetInformationThread:6328-6492 | Changes original ETHREAD-associated desktop, shutdown and last-read states through privileged information classes; modern task metadata cannot perform those system operations. |
| _GetProcessDefaultLayout:6502-6527 | Checks real CSRSS identity and accesses original PROCESSINFO.dwLayout under the probe/exception contract. Native layout is owned by USER32; adding a local scalar would not synchronize that owner. |
| _SetProcessDefaultLayout:6537-6563 | Writes the same native PROCESSINFO layout after original process identity validation. No duplicate layout field or client API forwarding is introduced solely to retain this facade. |
| SetInformationProcess:6574-6623 | References real process objects by HANDLE and changes original USER process state under information-class/CSRSS rules; the task process projection is not an EPROCESS. |
| xxxSetConsoleCaretInfo:6635-6648 | Locks the actual native caret PWND and delivers an original WinEvent. It cannot consume the public HWND projection as a kernel window object. |
| xxxConsoleControl:6658-6850 | Dispatches CSRSS-only Console operations spanning EPROCESS ownership, palettes, native desktops/fullscreen and caret notifications. The separate Console frontend is not the original kernel server and this dispatcher is not reproduced in B. |

## Evidence and validation status

The first full-original trial failed because the build-owned copy lost the
original source-directory header search. That attempt is retained but is NOT
necessity evidence. The corrected trial includes the original directory and
shows actual kernel/private-object dependencies plus the SET_PUDF capture bug;
the capture bug was fixed rather than retained as a supposed boundary.
Restored-function candidate compilation passed with the actual product flags.
Final cached full compilation and selected runtime verification passed.

The existing task-order fixture now checks foreground flag assignment and
ClearWakeMask's preservation of the other wake/change bits. Final targeted
selection also covers initial notification/retirement and a real guest window.
No original guest is modified or rebuilt; Full follows all99 S26 files.

Final review additionally restores _GetInputState. Its dependency can use the existing public USER queue-query ABI; no missing kernel field is needed by the wrapper itself. The old blanket omission decision was corrected. Actual product compilation passed; the task-order fixture now verifies posted-message change-bit consumption without removing the message. The first cached build0 predates this addition and is retained separately, not final acceptance.
