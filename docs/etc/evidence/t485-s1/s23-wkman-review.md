# S23 P86: WOW task manager

File367: `src/mvdm-host/wow32/wkman.c`. Reference is XP SP1
`25fed1d6614ac12094077bbae2d9d092fec389bf`, at
`Source/XPSP1/NT/base/mvdm/wow32/wkman.c` in the pinned source revision.
Before SHA256 `52c37daf3f1a40578dd086c7c11fa6be111c21ed12ac828f8d336fc88912bff4`;
after `3a1e2e998906daf123ccd0a26b8059b9e86861505e71a48e745c8697199c3f05`.

Nonexcluded difference77points/180lines becomes20/109: **-57/-71**.
Raw difference78/449 becomes84/514. Restored blank original lines inside
the23 existing excluded arms increase the raw count; they do not introduce
new exclusions. All4871 matched nonblank original lines have their original
logical line number. Selected nonblank/non-#line tokens and#error directives
are unchanged. This is layout recovery, not a task-lifecycle change.

The first layout attempt was rejected before writing: an originally empty
FASTBOPPING arm inserted an#error and displaced subsequent edit coordinates.
The corrected operation applies all original-coordinate edits in reverse order.
The intermediate candidate's missing line reset was also rejected; final proof
checks the selected tokens, exclusions, counts and every matched original line.
Evidence: `build/t485-s23/p86/wkman.c-proof.json`. No failed candidate was
built or published. Runtime verification and delivery remain pending P86.

## Remaining units, in original line order

- X06617/6618, lines28-29, two blocks/four lines: select the original x86
  VDMCONTEXT declaration only around vdmdbg.h. That retained header's alternate
  arm is#error; WOW precomp deliberately removes _X86_ so it cannot select the
  kernel V86 execution profile. Keeping _X86_ globally would change the selected
  execution implementation. Original ntseapi.h is outside the standalone SDK
  closure (no such header in current include roots); this file makes no private
  security call requiring that original subsystem. Modern public/NT declarations
  already supply its reached types. Keep the narrow declaration selector and
  omitted private security include, not a second security facade.
- X06619/6620, original36-37, one block/nine lines: W32ExitWowProcess is the
  single whole-worker exit authorization boundary, followed by the existing
  ExitVDM/ExitProcess pair. `compat/mvdm_softpc_event_thread.c` waits for the
  authorized cleanup owner and broker/worker terminal events; unmanaged operation
  returns immediately. Original unconditional process destruction cannot honor
  the independent standalone worker lifetime. The idle and registry headers bind
  actual consumers: WK32WowSetIdleHook and WK32InitWowIsKnownDLL respectively.
  The latter queries the already-open projected registry handle; passing it to
  native RegQueryValueEx would not query the worker's registry projection.
- X06624/6670/6688: original277,1944,4450, three blocks/eight lines. Actual DEM
  providers cmdCheckTempInit/cmdCheckTemp/demLFNCleanup/demWOWLFNInit are cdecl;
  this WOW unit uses /Gz. Removing the qualifiers changes symbol decoration and
  stack ownership. Reuse the DEM ABI proof in s23-export-headers-review.md and
  s23-fileio-generic-review.md; no new provider or algorithm.
- X06625, original363, one block/two lines: skipped duplicate WOWEXEC startup
  still must complete the delivered startup transaction. `non-mvdm/base/win32/
  client/vdm.c::ExitVDM` carries this marker in ConsoleHandle and the BASE
  decoder derives notify_started. Plain WOWVDM would describe task retirement,
  not the original branch's no-created-task result. Preserve the existing
  transaction protocol, not inference from the currently running task.
- X06626/6685/6689/6690, original924/4188/5409/5443: four blocks/16lines.
  Route the four genuine whole-WOW exits through the authorization boundary
  above, preserving their original exit codes and final original cleanup pair.
- X06627/6628/6672, original1169/1218/2025: three blocks/ten lines. Original
  global WH_FOREGROUNDIDLE hook has no modern private registering-process filter.
  `compat/wow_idle_hook_binding.c` enters the task callback and guest borrow
  scopes before invoking the unchanged original body, then forwards native
  hooks. `wow_user_task_lifecycle.c` owns one observer per carrier and its
  retirement/rollback release. Original TD records only registration intent;
  unhooking its borrowed handle in W32FreeTask would double-release that owner.
  Retain original callback body and scalar TD registration, not a new registry.
- X06629: one line supporting the mandatory#error in the originally empty
  FASTBOPPING arm. This reset follows the inserted assertion; it is not evidence
  for retaining any functional adaptation. All other standalone line fragments
  around the23 excluded arms are restored to original layout.
- X06671, original1960, one block/two lines: retain the complete original
  W32FreeTask under its provider name. `compat/wow_task_cleanup_entry.c` executes
  guest-resource cleanup before calling it. Original SG_EXIT normally precedes
  GlobalFreeAll, but remote/failed-startup exits also need that fallback; late
  session disposal cannot safely destroy windows using freed guest resources.
  Both original call sites still use W32FreeTask. No original cleanup is copied.
- X06683/6684/6686/6687, original4116/4183/4197-4198: three blocks/six lines.
  A user cancel or missing target is not successful retirement. Actual consumer
  `wow32-dll/source/wow_task_termination.c` waits for the original handler's
  native thread and reopens the authenticated close ticket on ERROR_CANCELLED.
  Original zero conflates these outcomes and prevents a later close retry.
  Preserve the original dialogs and handler serialization.
- X06693, appended after6544: one block/51lines, four scalar/provider operations.
  idle_registered reads the original TD list under gcsWOW; separate_launch reads
  original fSeparateWow/current TD; cleanup_uninitialized validates the linked
  current unadmitted TD; retire_async cancels the current Winsock serial before
  guest buffer retirement. B invokes the registered contracts without copying
  TD layout or ownership. Moving these bodies into B would restore the forbidden
  direct B-to-C layout dependency; the original private owner has no exported
  equivalent. The borrowed TD never escapes. The async necessity is independently
  traced in s23-winsock-header-review.md.

## Verification coverage and disposition

Existing production-derived fixtures cover idle callback entry/forwarding,
registration and native release (`wow_idle_hook_fixture.c`), task/window cleanup
and fallback (`wow_user_task_lifecycle_fixture.c`,
`wow_common_dialog_callback_fixture.c`, `wow_startup_td_fixture.c`), and async
buffer retirement (`wow_winsock_rundown_test.c`). Existing worker/BASE lifecycle
tests cover exit authorization and request outcomes. Their existence is coverage
selection, not a claim of a new P86 run. The final package needs the P86 gates.

All residuals remain in the pending register; no owner approval is inferred from
this review. X06620 and X06687 are merged into their adjacent functional blocks
and carry zero extra size to avoid double counting. X06688 was already pending.
Unused original functions and data remain; no original unit is removed here.

## Final-source declaration checks

After the whole file was completed, isolated copies were compiled with the
actual `original_wkman` product command and unchanged precomp.h. Baseline exits0;
restoring ntseapi.h exits2 with C1083 (header not found); removing the local
_X86_ definition exits2 with vdmdbg.h C1189 (excluded architecture). Commands,
inputs and complete diagnostics are in `build/t485-s23/p86/header-check/`.
No production input changed for these negative checks. They establish the
current direct-restoration failures, not that importing an entire additional
private SDK closure could never be made to compile.

P86 cached product build and dual26 publication have passed. Eight affected
core checks passed; current final-package Full is running. This does not yet
close delivery or approve any pending residual.

## P86 delivery

Cached full build0, dual26 hashes, eight core checks and Full32/32 passed.
[Receipt](s23-p86-result.json) supersedes local delivery status above.
370/429 delivered; batch -77points/-94lines;42 residual blocks pending.
