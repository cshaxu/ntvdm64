# S26 file83: kernel/cleanup.c

Product delivery passed; see [P37 receipt](p37-result.json).
Pinned XP a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
Source/XPSP1/NT/windows/core/ntuser/kernel/cleanup.c,
blob838700d18570bea632435b911711ba91fb7633fb.

Raw and non-error differences both14points/107lines ->13points/98lines,
net-1point/-9lines. No #error branch or original function is omitted here.
All three original function bodies retain their selection/traversal algorithm.
270 matching nonblank original lines have correct diagnostic mapping.

## Restored units and consolidation

Restore VOID _WOWCleanup and remove its unnecessary #line219. Restore the
VOID spelling on _WOWModuleUnload while retaining its necessary context.
Existing WINAPI declarations and the actual /Gz product compilation preserve
callback ABI. Remove local PSMS rebinding; reuse the existing original opaque
SMS declaration in the compatibility header. PTDB removal was tested but
fails: the first original-layout inclusion scopes its PTDB alias. Retain that
one existing binding instead of introducing a second include/declaration path.
Remove duplicate ICLS_BUTTON, ICLS_MAX, HANDLEF_DESTROY, UserAssert and RIPMSG0:
original user.h supplies the exact0/23/1 constants; the existing facade supplies
the original retail empty diagnostics. No algorithm moved out of the mirror.

## Residual point conclusions

| Original line | Concrete reason retained |
| --- | --- |
| 13 | Native USER owns HWND/class storage, not XP kernel PWND/PCLS/handle allocation. Existing typed borrowed views and explicit original-provider binding preserve cleanup selection; table process flags match pinned handtabl.c:104-229. Removed duplicate PSMS and five definitions now supplied by original/shared headers. PTDB removal fails actual compilation due to scoped layout aliases. |
| 42 | Borrow the calling task cleanup context; original implicit gptiCurrent/kernel desktop does not identify this user-mode owner. Same synchronous context propagates through recursion, no global selector. |
| 71 | Original raw window-procedure assignment changes only a projection. Existing wow_cleanup_set_window_procedure writes native GWL_WNDPROC without application callout and updates the view. |
| 80 | Recursive original tree traversal must retain the same borrowed task context; no additional ownership or traversal algorithm. |
| 99 | Module cleanup needs explicit borrowed context; removed redundant WINAPI definition spelling while retaining the established WINAPI declaration and actual /Gz compile ABI. |
| 122 | Native procedure addresses are not guest encodings; build_tree sets procedure_is_guest from the actual entry target. hMod16 belongs to existing window-word owner. Native procedure setter updates actual dispatch, not only the view. |
| 144 | Native UnregisterClassA can fail; wow_class_words_destroy_native leaves the list entry intact on failure. Original unconditional continue would retry the same entry forever. Propagate existing failure and return without discarding metadata. |
| 154 | PseudoDestroyClassWindows uses the same borrowed context when visiting windows of an unloading class; no TLS or alternate tree owner. |
| 180 | wow_class_words_restore_procedure updates the actual class dispatch target/guest tag; raw assignment to lookup projection cannot retire the guest target. |
| 185 | Default class fallback uses the same canonical class procedure owner as the system-class branch. |
| 220 | Task cleanup takes the existing explicit context; original parameters alone do not supply the borrowed modern-host object domain. |
| 250 | Task cleanup must update native window procedure through the existing setter, not only the copied field. |
| 273 | Same UnregisterClassA failure contract as module cleanup; failed native release cannot advance the list or report success. |

## Providers and lifetime

wow_user_cleanup_bound in compat/wow_cleanup_bindings.c validates the supplied
task/object domain, derives invocation-only tree links from enrolled native
windows, installs the stack root, calls the C provider synchronously and restores
the prior root/clears links in finally. No retained second native window tree is
introduced. Provider has image lifetime, bound before USER/task entry.
The native class release is wow_user_task_lifecycle.c::cleanup_destroy_class ->
wow_class_words_binding.c::wow_class_words_destroy_native -> UnregisterClassA;
metadata detaches only after native success. Window procedure changes use
SetWindowLongA and the canonical words binding. Class procedure changes use
wow_class_words_restore_procedure; the ordinary class lookup field alone is
not dispatch authority. Original raw assignments cannot update native USER.
Original gahti fields needed by cleanup are exactly the process-ownership bit;
pinned handtabl.c has that bit at menu/cursor/callproc/accel, matching this view.
Restoring full kernel HANDLETYPEINFO allocation/destructor entries would require
kernel USER objects, not the real public native USER owner.

## Verification scope

Actual product-profile candidate5 compilation exits0. It retains pre-existing
userk declaration/adapter warnings; no warning-free claim. Candidate1-3 failed
while testing removal of scoped pointer declarations; candidate4 passed before
removing five redundant macros. Final candidate5 and line-mapping evidence are
under build/t485-s26/p37. Existing class/task/process/menu cleanup tests and real
SOL execution are selected for final publication. No Full until99complete.
Residuals remain pending owner decisions; this review is not their approval.

COFF candidate5 symbols confirm __WOWCleanup@12, __WOWModuleUnload@8 and
_PseudoDestroyClassWindows@12. Existing wow_user_task_lifecycle_fixture.c
checks native-vs-guest procedure selection and UnregisterClass failure retaining
the live list, followed by successful release after native windows are gone.

The first final-package run passed task-lifecycle, process-retirement and
menu-cleanup. Class-procedure then failed while compiling its /Gd page-domain
fixture: the existing /Gz declaration binding macros followed the first usercli
inclusion through wow_edit_lookaside_bindings.h. Move that existing binding block
to the actual first include and bind FreeDDEData to its real stdcall provider.
Remove the redundant second usercli include. This is fixture-only; the published
product and first three passing gates remain unchanged. The initial failure log
is retained as build/t485-s26/p37/class-procedure-first-build.log.
