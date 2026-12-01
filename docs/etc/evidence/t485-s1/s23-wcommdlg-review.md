# S23 P85 common-dialog review

File351: src/mvdm-host/wow32/wcommdlg.c. Fixed XP blob
0ea8a8caca58cf5d38058eb1523e100d49f1f640. Before SHA256
85bca4ee893ee6114b3c84178fb394950898bfe7c8da45e2dfae0ed9aad21363;
after2f3df689382d6dd964422cb1e9509f75548b2d4d27ddac79873a100286409c61.
Local nonerror difference14points/28lines to10points/24lines (-4/-4).
Raw difference15/73 to23/86: restoring original excluded-body extent exposes
alignment around the retained exclusions; it is not functional code growth.
Both original DEBUG/DBG exclusions remain.2856 matched nonblank original
diagnostic mappings agree; selected meaningful source lines are identical.
Proof: build/t485-s23/p85/wcommdlg.c-proof.json, with original/before bytes.

## Complete-file decisions

- X06515, X06516, X06524, X06525: restore original branch extents and remove
  redundant line directives. These are local format restorations pending
  delivery, not four functional fixes. Excluded algorithms are not reintroduced.
- X06514 (+2): message-lifetime interface and original diagnostic mapping.
  The header supplies the real captured-allocation and callback-stack owner;
  its inline finish also guarantees stack restoration if resource release fails.
- X06517/X06518 (each +1/-1): WM32msgSHAREVIOLATION keeps original malloc16,
  putstr16 and normal result, capturing allocation before copying and clearing
  the captured key before free. A copy/callback exception skips original reverse
  conversion; restoring the whole pair loses release, restoring free alone
  leaves a captured token for double release in the finalizer. The original
  allocator is still authoritative; no second map or allocator is introduced.
- X06519-X06521 (each +1/-1): three original bodies have distinct provider
  symbols. The public native callbacks in compat/wow_common_dialog_callback.c
  enter the task/borrow scope, publish the required current window and unwind
  both scopes on return or exception. Modern COMDLG owns invocation and does
  not perform historical WOW task admission or copied-view publication.
  Find/Replace additionally binds and consumes resource-only WM_DESTROY, so
  dying application delivery cannot skip release before GlobalFreeAll.
  WOW32's existing entry bridge binds these exact original functions once.
  Restoring their names would collide with the native entries; deleting those
  entries would bypass the proven host integration contract. Adding wrapper
  bodies here or moving originals to B only increases/relocates complexity.
- X06522 (+1/-1): initialize call scratch, including synchronous DDE fFree.
  Early ignored-input or unconverted-message exits otherwise leave cleanup
  inspecting uninitialized uMsg, lpfnM32 and captured resource keys. A DDE
  conversion must know that this is synchronous cleanup, not a deferred post.
- X06523 (+4), X06526 (+2), X06527 (+4): one stack scope and finally around
  original conversion/callback/output conversion. Mark completion only after
  successful callback and reverse conversion. Original errors and exceptions
  do not necessarily pass through the normal output/free path. The existing
  wmdisp32 owner captures the current task and stack cursor; it restores only
  on incomplete/abnormal exit while the same live task still owns the worker.
  Moving cleanup into the original Done label would not cover exceptions or
  the direct ChooseFont filtering return. Replaying output unthunkers on error
  would write uncommitted data. The retained finalizer frees captured resources
  without replaying output. No new task state machine is added.

These10 residuals are necessary host/lifetime boundaries pending owner
decision, not approved retention. Diagnostic position alone is not evidence
for any of them. No other unconditional original units are omitted; the
two excluded debug bodies are governed separately by existing selection.

## Evidence and verification limits

Actual providers inspected: compat/wow_common_dialog_callback.c,
compat/include/wow_message_lifetime.h, wmdisp32.c::wow_message_heap32,
wow_message_release32, wow_message_unwind32 and wow_message_stack_leave;
tools/build/wow32/templates/wow32-dll-entry-bridge.c binds the three originals.
Original COMDLG hook assignments in this file remain public entry consumers.

Existing wow_message_construction_fixture.c includes SHAREVIOLATION allocation,
copy-failure and cleanup cases, common-dialog filtering and nested stack scopes.
test/adapter-mvdm-host-out/wow/wow_common_dialog_callback_fixture.c and the
creation-common-dialog target exercise callback boundary ownership separately.
The native common-dialog-calls test covers seven outbound API leaves and is
not by itself proof of these inbound callbacks. Prior P84 message tests retain
their own source identity; no final-code runtime result is claimed here.

Only formatting changed in this file. It may accumulate with the next fully
reviewed file under the owner's batching rule. Main and pending ledgers are
synchronized; this file is reviewed locally but not delivered. Cached build,
dual publication and affected tests remain due for the eventual P85 batch.

## P85 delivery

Cached full build0, dual26 hashes, eight core cases and Full32/32 passed.
[Receipt](s23-p85-result.json) supersedes local delivery status above.
360/429 delivered; batch -18points/-20lines;43 residual rows pending.
