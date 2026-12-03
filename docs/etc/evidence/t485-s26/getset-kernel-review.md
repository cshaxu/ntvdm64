# File85: kernel/getset.c

Reference: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
Source/XPSP1/NT/windows/core/ntuser/kernel/getset.c. Exact original bytes and
production-profile compiler evidence are retained in build/t485-s26/p38.

Starting non#error20points/927lines; local candidate10points/767lines:
**-10points/-160lines**. Source review complete; final product
link, dual publication and targeted tests passed; see [P38 receipt](p38-result.json). No guest changes.

## Restored original unit and diagnostic cleanup

XP lines122-247, the complete _SetWindowWord function and its comment, are
restored. No production SetWindowWord caller is rerouted. The first isolated
trial was invalid because its slice started inside a comment; a corrected
trial compiled but left an implicit ProbeAndReadUlong call. Neither result
was accepted as final verification.

The original XP user-mode definition at
windows/core/ntgdi/gre/gdiplus/usermode.h:31 is a direct ULONG read. It is now
provided by the existing B wow_user_probe_bindings.h. The function retains
its original try/except using the existing native exception filter. Unlike
the kernel ntosp.h macro, this process cannot read kernel addresses; there
is no need to import MM_USER_PROBE_ADDRESS or emulate kernel probing.
The existing probe fixture checks a valid read and PAGE_NOACCESS failure
caught by SEH. The existing42-case suite, including these assertions, passed on final inputs.

Redundant line resets are removed. The first excluded DBG body preserves
its original line extent with blank lines, and the one-line FE_IME excluded
body needs no reset. All seven existing original condition/error exclusions
remain. Remaining resets bridge actual omissions or the native dialog branch;
they are diagnostic consequences, not independent reasons to retain code.

## Unconditional omissions, reviewed as complete units

| Original unit | Concrete original contract and selected host boundary |
| --- | --- |
| DefSetText, lines17-96 | Allocates/reallocates the original WND name in its kernel desktop heap through DesktopAlloc/Free and DTAG_TEXT. Modern USER owns real window text; the retained local view receives separately owned heap text through wow_original_refresh_window_state and the B window binding. A projection's rpdesk is not a kernel desktop allocator. Unchanged original compilation fails on DTAG_TEXT and has no desktop allocation provider. |
| FCallerOk, lines97-121 | Checks system/CSRSS THREADINFO flags, ETHREAD process identities and gpidLogon. These are not process-local ownership checks. The selected private setter receives only enrolled, borrowed local WND state through wow_window_client_owns_state; original system/logon windows cannot enter that owner. Full-original compilation fails on the original private fields and identities. Fabricating those fields would weaken the boundary. |
| xxxHandleOwnerSwitch, lines504-563 | Reattaches kernel thread input through zzzAttachThreadInput, tests tray ownership and sends shell hook notifications while original window locks are held. Modern USER owns the real parent/owner and input queues. The original function cannot operate on retained metadata as native kernel windows; missing callees are reported by the actual-profile original compilation. |
| xxxSetWindowData, lines564-850 | Mutates kernel styles, menu locks, process-owned procedure slots, CPD identities and owner/parent relationships with original thread locks and rollback. The selected negative-index continuation only accepts GWL_STYLE and calls the existing native SetWindowLong boundary while retaining its window borrow; native callback results are not overwritten afterward. Restoring the server body would substitute metadata writes for native notifications and state, in addition to unavailable private providers. |
| GetCPD, lines878-980 | Finds or allocates a TYPE_CALLPROC object using the current kernel desktop and handle manager, then locks it into the original class list. Modern USER owns native CPD tokens; the project keeps guest procedure identity separately, not a recreated kernel handle table. FindPCPD itself remains original and retained. |
| MapClientToServerPfn, lines981-1010 | Converts entries in original SERVERINFO apfnClientW/apfnClientA into kernel server-procedure addresses through aStoCidPfn. The selected local control context is not SERVERINFO; its missing tables produce actual compile errors. Creating empty tables would pretend to restore a mapping without valid providers. Existing native procedure handling preserves native/guest identity instead. |

These are distinct integration boundaries, not a conclusion that an unused
function should be deleted. In particular SetWindowWord was restored despite
having no product caller. No new conditional exclusion was invented for the
unconditional omissions.

## Remaining inserted layout providers

The production registration is generated from
tools/build/wow32/templates/wow32-dll-entry-bridge.c: window_access_provider
and control_state_provider have image lifetime. B validates the full provider
once in wow_window_access_bind; the functions are not dormant test stubs.

- window_handle/layout/state_extent provide the actual C WND/WW/CLS sizes,
  fields and constants to B without duplicating private layouts there.
- capture_words/restore_words serve window creation, borrowed-state return,
  object capture and private access. They copy existing fields, not a second
  window registry.
- initialize_state and initialize_resource distinguish owned control state
  from resource-only observations. B supplies the existing storage and native
  WINDOWINFO; the C functions apply original private fields and compatibility
  bits. Creation_class_name preserves the original atom/string distinction
  and validates the representable Unicode view.
- promote_state preserves already-published links, fixes pSelf after copying
  and returns the old name. wow_window_words_binding holds publication_lock
  and name_lock, then frees consumed storage after releasing them.
- refresh_state returns the displaced name to the caller; publish_links only
  publishes the already-prepared borrowed graph. Neither calls native USER or
  invokes guest callbacks.
- state_name/state_fnid/mark_destroyed and change_compat_state serve existing
  destruction, terminal-procedure and control compatibility consumers. The
  caller owns locking, references and deferred storage reclamation.

Removing these implementations breaks actual registered consumers. Moving
their field access back into B would reintroduce the forbidden private-layout
dependency; copying WND/WW/CLS there is not a reduction. Original server
creation/teardown cannot replace them because it owns native kernel windows,
whereas these operations expose finite layout access for local retained state.
They introduce no queue, task state machine, callback registry or C-to-outer
call. Their remaining source stays pending owner disposition.

The DWLP_MSGRESULT adapter is also necessary: the actual dialog result slot
belongs to modern USER. Updating only PDIALOG.resultWP would not publish the
native dialog result. The original alternate body remains present, rather
than being deleted to reduce the number of diff blocks.

## Verification status

getset-restored.exit records product-profile compile0 after restoration and
before the final two diagnostic-only reductions. Full-original/map failures
and the invalid first slice are retained. Compilation is not final link or
runtime acceptance. Final targeted coverage will include the existing native
control/probe suite and the actual SOL Options dialog on the published package.

The initializer now reads its immutable input directly rather than copying11
fields into10 local declaration lines. Its only production caller builds the
input on the stack, allocates destination state separately, and invokes it
before publication; there are no callouts or aliases between those objects.
This reduces adaptation without changing ownership or behavior.

Final cached build0 and dual publication26 hashes passed. Native controls
passed42/42 in aggregate:41 unchanged passing cases retained and only the
probe fixture rerun after making its read destination observable. The initial
fixture-only missing include and optimized-away-read failure remain in the
receipt. Real SOL Options modal route and launcher completion passed.
