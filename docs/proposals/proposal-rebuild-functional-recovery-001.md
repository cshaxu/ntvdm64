# T510/T513 rebuild functional recovery and permanent regression coverage

Owner-directed T515 scope. Only [Current](../states/CURRENT.md)
admits work. The owner requests a functional audit independent of size targets.
Recover observable behavior lost during either rebuild, including behavior
already absent from the immediate predecessor. Retain modern Windows
implementations where equivalent. Restore necessary compatibility state only.

## Baselines and method

| Git revision | Role | compat | non-mvdm | test/compat | test/integration/wow-class |
| --- | --- | ---: | ---: | ---: | ---: |
| 70668b6c28 | T510 admission | 412 | 197 | 95 | 48 |
| 278619899d^ | Immediately before promotion of T510 S16 | 377 | 150 | 87 | 45 |
| d95b6e0e2c | T513 initial audit | 277 | 9 | 88 | 21 |
| 646a321626 | T513 S40 published repairs | 271 | 7 | 89 | 21 |

Counts are tracked files from git ls-tree -r --name-only. Compare the last
revision with the second and third using git diff --numstat scoped to test
(634 and 474 changed paths respectively). Inspect the original functions
with git show and trace both producers and consumers with git grep, including
SDK replacements, generated bindings and tests. Deleted switch labels and
file counts identify leads only. Recheck the latest production tree on
admission and record the first change for each confirmed loss.

The initial side audit used read-only source comparison, historical records
and arithmetic enumeration. It ran no product tests. Source differences below
are observations, proposed effects require a reachable witness. Historical
line numbers refer to the stated revision. Paths under private/ refer to
src/compat/private/ unless qualified. P0/P1/P2 prefixes below are finding
priorities, independent of execution packet numbers.

[S40](../etc/evidence/t513-s40.md) already repaired missing embedded cursor
queries and excess bytes following the transformed COMMAND environment's
double NUL. Preserve strict original input and final request validation.
Duplicate explicit Win31 VMD configuration was a fixture problem. Keep those
regressions as controls. [S41](../etc/evidence/t513-s41.md) at a2358eb92b
subsequently changed MLTITASK, moving the old monolithic driver into
command.inc, input.inc, video.inc and vm.inc. Verify the new driver before
attributing a symptom to an old ASM line. Reuse its editor and VM evidence
where the exact behavior and inputs match.

## Proposed sequence

These are local planning ordinals for twelve successive subtasks.

| Order | Scope | Required outcome |
| ---: | --- | --- |
| 1 | Historical contract and test inventory | Map each removed behavior to producer, consumer, replacement, evidence and missing assertion. Include code removed before S16. |
| 2 | COMMAND, image search, filesystem mappings | Resolve P0-01 through P0-05 across ordinary and embedded launch paths. |
| 3 | VM text, font, palette and transactions | Resolve P0-06 through P0-12 through guest acknowledgement and rollback. |
| 4 | VM input, notification and continuation retirement | Resolve P0-13 with independent VM progress, cancellation and input ownership. |
| 5 | NTSRV and common | Resolve P1-01 and P1-02 for Console attribution and worker lifetime. |
| 6 | NTVDM, NTVWM and run16 | Resolve P1-03 and P1-04 including nested failures and historic timeouts. |
| 7 | NTCON, worker-base, frontend-base | Resolve P1-05 through P1-07 across both frontends and embedded VM I/O. |
| 8 | WOW EDIT, dialog and control storage | Resolve P2-01 with native controls and actual Win16 state. |
| 9 | WOW windows, classes, messages and handles | Resolve P2-02 and P2-03 with multiple tasks, reentry and teardown. |
| 10 | Registry, filesystem, redirector, NetAPI | Resolve P2-04 and P2-05. Check per-VM directories, mapped Unicode roots, local conversion and error semantics. |
| 11 | Retired tests and unresolved failures | Reconcile historical failures and every retired production assertion against permanent coverage. |
| 12 | Product acceptance | Run required layered delivery, publish, verify and report evidence and outstanding limits. |

## P0 findings

### P0-01 Guest PATH decoding

Before S16, src/compat/mvdm_command_launch.c:149–154 decoded PATH as OEM.
The original dos/command/cmdenv.c:161 uses RtlOemStringToUnicodeString.
At 278619899d private/guest_fs.c:616 switched to CP_ACP. At S40
guest_fs.c:545–563 still uses ACP for PATH. command_capture.c:125,135 and
command_vm_capture.c:61 supply raw guest environment bytes even when the
command itself has already become ANSI. Preserve independent encodings for
command and environment and Unicode mapped lookup. Exercise a PATH-only
application using a byte such as 0x82 (U+00E9 in 437, U+201A in 1252),
with different OEM and ANSI pages and an equal-page control. Verify the
resolved physical image and arguments. Estimated change 0–8 lines.

### P0-02 Candidate search

Before S16, src/compat/guest_application.c delegated to
src/lib-win32/process-image/application_search.c. Per directory it tried
COM, EXE, BAT, PIF in order, then handled literal paths where applicable.
S40 guest_fs.c:557–562 requests only .exe for implicit extensions.
Check what COMMAND has already resolved before the BOP. Test current
directory versus PATH, each suffix alone, same-name COM and EXE, explicit
suffix and literal paths. Share candidate policy where valid while retaining
guest-only path resolution. Never fall through to host search. Estimate 10–30 lines.

### P0-03 Dots in parent directories

guest_fs.c:514 checks the whole path for a dot. The old has_extension
checked the last component. Exercise .\APP, ..\BIN\APP and C:\TOOLS.1\APP
with only APP.EXE present. Reuse the last-component rule. Estimate 0–3 lines.

### P0-04 Directories mistaken for programs

Old guest_application.c image_probe explicitly skipped directories.
guest_fs.c:525 accepts any valid attributes. Test a directory named ABC.EXE
in the first PATH entry and a real file in the second. Require the second
image and preserve genuine mapping errors. Apply the filter to application
probes without changing unrelated filesystem APIs. Estimate 1–4 lines.

### P0-05 Quoted executable names

Old guest_application.c:33 onward tracked quote state throughout the first
token. guest_fs.c:545–555 recognizes only an opening quote at token start.
Test C:\"Program Files"\APP.EXE and "C:\Program Files"\APP.EXE,
unterminated quotes, spaces, tabs and an unchanged argument tail. Check
which forms reach the product. Share parsing where feasible. Estimate 5–20
lines before reuse. Extend test/compat/application.c for all five searches.

### P0-06 Small cursor sizes

S40 private/vm_text.c:195–200,242–245 rounds scanlines with MulDiv.
Zero lines encode a cursor which reads back as 100 percent. Enumerating
requests 1–100 gives affected ranges 1–6 at height 8, 1–3 at heights 14
and 16, and 1 at height 32. Old mvdm_vm_text.c:404 and current
src/ntvwm-exe/native_text.c:78 round upwards. Restore ceiling division,
check visible and hidden cases and require the quantized scanline count.
Estimate 0–2 lines.

### P0-07 Destructive cursor round trip

Old mvdm_vm_text.c:399–406 preserved shape for unchanged size and visibility.
S40 rewrites a bottom-aligned shape. Extend test/compat/vm_text_test.c:581
from reading hidden 0x2e01 (14–15 plus 0–1 at height 16) to writing back
the same 25 percent and reading the raw shape after commit. Also exercise
visible, genuinely changed and aborted writes. Preserve original shape when
the lossy projection has not changed. Estimate 4–9 lines.

### P0-08 VIDEO and BIOS state

Old mvdm_vm_text.c:481–484 projected acknowledged frame position and
shape. S40 vm_text.c:153–171 updates coordinates, font height and cells
without shape. NTVWM native_publication.c:81–99 normally writes cursor
metadata before video, which can mask the difference. Compare the applied
BIOS result, the next snapshot and the prior state after rejection. Include
hidden, split and offscreen cursors. Derive the committed state from the
actual guest contract, including S41 video.inc. Estimate 5–12 lines.

### P0-09 Row changes and scanline timing

Old mvdm_vm_text.c:40–46 derived candidate font height for same-width row
changes. S40 vm_text.c:95–111 keeps the old height during reshape.
S40 mltitask.asm:1165–1198 verifies scanlines and BIOS heights 8, 14 or 16.
Test 80x25 at 16 to 80x50 at 8 and back, both cells-only and full frames.
Check actual INT 10h readback, active page, colors and cursor. Reject
impossible requests without changing the old page. The simulated acknowledgement
in vm_text_test.c:329 is insufficient. Restore the candidate calculation
only where needed and leave mode authority with BIOS. Estimate 6–12 lines.

### P0-10 Unpaired transactions

Old mvdm_vm_text.c:305–312 and S40 NTCON console_channel.c:94,162 reject
unpaired snapshot end and publication abort. vm_text.c:183,187 reports
success. Test missing begin, repeated end and abort, valid disconnect and
immediate reuse. Check whether any producer intentionally needs idempotence.
Prefer existing state and aligned errors. Estimate 2–5 lines.

### P0-11 Geometry limits

Old mvdm_vm_capture.c:93 and mvdm_vm_text.c:97 accepted 255x256.
S40 command_capture.c:162, vm_text.c:13 and NTVWM native_text.c limit
to 160x96. S40 driver validation still allowed 255x256. Determine actual
reachable modes and payload limits. Test the supported edge and first
unsupported value. Document an intentional bound or restore proven modes.

### P0-12 Descriptor validation

Compare old mvdm_vm_text.c:97–103 and write_row with S40 vm_text.c:14–23,
114–151 and 242–245. Check modes 0–3/7, page 0–7, 16-bit shape, byte
character and attribute values, Unicode flags, paired DBCS cells and
Boolean visibility. BIOS already constrains some fields. Require atomic
rejection of unrepresentable input and avoid duplicate upstream checks.

### P0-13 Whole-worker exit boundaries

src/ntvdm-exe/softpc/mvdm_vm_executor.c:26,49–75 exits on certain drain,
frontend retirement and notification failures. This is a historical risk.
Test destroyed VM, recycled VM identity with late completion, service loss,
in-flight callbacks and an independent active VM. Prove cancellation wakes
waiters and returns input once. Distinguish an already retired object from
unsafe resource release. Never free memory still owned by callbacks.

## P1 findings

1. **P1-01 Console ambiguity.** At d95b6e0e2c NTSRV frontend_registry.c:1610
   rejected two different matching logical Consoles with ERROR_RETRY.
   S40 lifecycle.c:36–52 selects the first match. Prove uniqueness or test
   two distinct overlaps in both enumeration orders and restore deterministic
   rejection. Retain process-object identity and resident DOS reuse. Estimate 0–10 lines.
2. **P1-02 Worker watch retirement.** Old worker_registry.c:105–106
   distinguished ERROR_IO_PENDING. S40 line 57 ignores UnregisterWaitEx
   results inside a one-shot callback. Verify simultaneous service and
   process exit, one deregistration and no callback after release before
   deciding whether any handling is missing.
3. **P1-03 Nested ownership.** Trace NTVWM execution.c:38–86, common
   launcher.c:72–109, NTVDM and NTSRV. Exercise DOS/native/DOS,
   native/DOS/native and native/native/DOS. Include startup refusal after
   acquisition, abnormal child exit, outer input recovery, final frame,
   service death and simultaneous frontend loss/completion. Require correct
   exit attribution and no premature worker or root Console release.
4. **P1-04 Historic stalls.** Recover the original inputs from
   [S27](../etc/evidence/t513-s27.md) lines 208–222 and
   [S28](../etc/evidence/t513-s28.md) lines 227–228. The 90-second
   observation saw run16, NTSRV, NTCON and NTVDM without NTVWM. Trace
   admission, startup, I/O and completion separately. Attribution to S40
   remains unproved. Keep the original failure even if a later run passes.
5. **P1-05 DBCS.** NTVWM native_publication.c:68–73 falls back to '?' for
   encodings longer than one byte. This predates T513. The CP936 fixture
   test/integration/native-console/ntvwm_presentation_test.c:448–455
   expects fallback for a single glyph. Retain that boundary and separately
   test representable paired Chinese cells, orphan trailing cells, clipped
   reads, row ends and unencodable text. Reuse the VM wide conversion when
   occupancy is proved. Do not overwrite a neighboring glyph.
6. **P1-06 Special keys.** NTCON window_keyboard.c:39–108 still maps
   left/right modifiers, Shift, Pause, Break, Print Screen and extended
   scans. Verify held keys across focus loss, Console/Window switches,
   typeahead, ownership change and VM retirement. Preserve event order.
7. **P1-07 Pointer and display.** Compare the six GET/SET pointer, pointer
   clip and display-mode operations retired by c71bfbbd0b with current
   console_window.c, NTCON and guest mouse handling. Verify capture,
   coordinates, clipping, focus recovery and mode restoration. Restore
   only behavior with a real consumer.

## P2 findings

1. **P2-01 EDIT.** Compare src/compat/wow32/handlers.c:282–314,425–490
   with test/integration/wow-controls/wow_edit_call_fixture.c:48–78.
   Same-length mutations have coverage. Establish historical legality of
   length changes, empty-to-nonempty shared blocks and WM_GETTEXTLENGTH
   before changing cached lengths. Exercise Undo, EN_UPDATE, replacement
   handles and reentrant destruction. Retain native EDIT and parent callback order.
2. **P2-02 WOW lifetime.** Recover assertions from retired fixtures below.
   Exercise creation ordering, subclass restoration, destruction inside
   dispatch, class cleanup and re-registration, full HWND reuse and two WOW
   tasks with one exiting. Check native behavior before restoring any state.
3. **P2-03 DDE and structured messages.** Reconcile [S15](../etc/evidence/t510-s15.md)
   lines 228–282 and [S16](../etc/evidence/t510-s16.md) lines 245 onward
   with current permanent coverage of CBT, COPYDATA, WINDOWPOS, MINMAXINFO,
   classic DDE ACK, payload ownership, version differences, DDEML and task
   exit. Retain the unexplained historical WINMINE F2 miss separately.
4. **P2-04 Shadow registry.** Check private/wow_registry.c:627 onward for
   shadow precedence, deletion masks, merged enumeration, concurrent commits
   and failed replacement preserving prior data. Use isolated shadows.
   Reads may include host values. Writes must remain shadow-only.
5. **P2-05 RAP.** Both pre-S16 remote_rap.c and S40 redirector_remote.c
   return ERROR_CALL_NOT_IMPLEMENTED for RxpTransactSmb, RxNetUserPasswordSet
   and GetLanmanSessionKey. [T501 S9](../etc/evidence/t501-s9.md) documents
   unsupported remote RAP. Keep that result and unchanged outputs. Check
   local NetAPI, packed numeric fields, buffer lengths, partial results and
   guest copy errors independently.

## Retired assertion inventory and acceptance

Selected net line decreases from 278619899d^ to 646a321626 under
test/integration. These are starting points for tracing behavior, not
counts of missing assertions.

| Fixture | Net lines removed |
| --- | ---: |
| wow-class/wow_page_domain_fixture.c | 4070 |
| wow-class/wow_user_task_lifecycle_fixture.c | 1782 |
| wow-class/wow_native_creation_binding_fixture.c | 921 |
| wow-class/wow_task_order_fixture.c | 803 |
| wow-class/wow_window_procedure_fixture.c | 545 |
| wow-class/wow_class_client_fixture.c | 453 |
| wow-class/wow_window_class_lifetime_fixture.c | 396 |
| wow-class/wow_standard_class_fixture.c | 322 |
| observation/verify-wow-task-lifecycle.mjs | 288 |
| broker/original_server_lifecycle.c | 802 |

For each finding record first divergence, production reachability, expected
and observed behavior, exact build and test, outcome and remaining limits.
Classify as regression, inherited limitation, intentional replacement,
obsolete internal mechanism or unresolved. Do not restore obsolete USER
projections or weaken working assertions. Track any lost behavior outside
the initial list discovered by comparing old test inputs and current gates.

For each confirmed defect add the smallest permanent regression first,
demonstrate failure on the affected code and success after repair. Use
real guest witnesses when acknowledgement, ownership or BIOS state matters.
Follow [execution rules](../rules/EXECUTION.md) and [coding rules](../rules/CODING.md).
Prefer zero mirror changes, retain component ownership and record actual
size and mirror deltas. Line estimates are independent planning aids with
overlap. No size quota applies. Preserve customer installations and other
sessions. Use the governed layered delivery entry, verify publication hashes,
commit and verify the remote. Large success alone cannot close a finding.
Document any residual risk and obtain owner disposition before closure.

## S1 findings at admission

This review supersedes the S40 line references where the current path changed.
Source baseline 1d6c7b30c8, released as t514p75a. No new product execution
or defect fixes in this audit. The prior Large pass is a control only.
Current tracked counts in the inventory order above are 273, 7, 90, 21.
The ten fixture deltas still total 10,382 lines. Seven selected WOW files
are absent. The page fixture, lifecycle script and server fixture retain
501, 130 and 736 lines. Count observable assertions separately.

### First verification order

Bring the P0-13 interleaving witness forward to S2 before search changes.
Keep S4 for the broader rundown contract. Within each S, add a distinguishing
test before editing production, record the affected build and exact result,
then verify the repair on the same input. If already covered, cite the
executed gate. If an old test assumes a retired representation, compare
observable results. Keep unresolved cases explicit. Preserve the original
failure receipts and never count a later pass as a diagnosis.

1. At 278619899d the enclosing ICA critical section disappeared from
   VM bridge operation 5. Compare its parent mvdm_vm_bridge.c:42-47 with
   current [bridge line 97](../../src/compat/private/vm_bridge.c),
   [wake line 47](../../src/compat/private/vm_wake.c),
   [completion line 89](../../src/compat/private/vm_continuation.c) and
   [executor line 74](../../src/ntvdm-exe/softpc/mvdm_vm_executor.c).
   Separate retirement calls leave a possible interval where a running
   request finds no wake target. ERROR_NOT_FOUND can reach ExitProcess.
   Prove the real BOP caller does not already serialize this. Arrange both
   orders using the executor fixture with controlled events, including
   stale generations and a second live VM. If exposed, restore a single
   existing ICA lock across matched retirement. Never blanket-ignore
   missing targets. Review operation 3 separately, since vm_notify.c
   clears the IRQ line even on removal failure. Distinguish a live callback
   from failed unregister after successful drain.
2. S2 P0-01 through 05. [Mapped selection line 510](../../src/compat/private/guest_fs.c)
   takes guest environment bytes independently of the command encoding.
   The first promoted version already had ACP PATH, whole-path dot
   detection and EXE-only search. Separate command decoding from OEM
   environment decoding. Keep original argument bytes. Reuse the leaf
   extension predicate. Try suffixes per directory only when an unresolved
   application actually reaches selection. Try literal fallback last.
   Skip directories and distinguish missing entries from mapping errors.
   Never substitute the host PATH. Trace command_capture.c:125,135 and
   command_vm_capture.c:61. COMMAND init.asm:2198 uses AH=0 for /Z.
   An already classified INT 21h EXEC and AH=1 COMSPEC are controls,
   not proof of unresolved search. Check the actual image, argument tail,
   mapping and exit status in both paths.
3. S3 P0-06 through 09. At 278619899d MulDiv already replaced ceiling
   division. Enumerating heights 8/14/16/32 and requests 1..100 yields
   192 different scanline counts, including 6/3/3/1 zero results.
   [Readback line 208](../../src/compat/private/vm_text.c) interprets zero
   as a full cursor. Preserve identical projections and split shapes,
   including 0x2e01. Toggle only visibility when size is unchanged.
   Use ceiling for changed sizes. Compare guest INT 10h, the committed
   host header and the next snapshot. MLTITASK video.inc:439-453 updates
   a packet copy. Do not assume BIOS and host metadata agree. On 25/50
   rows verify both directions, with and without a handoff font. Reject
   impossible timing without committing cells. Use the BIOS result.
4. S3 P0-10 through 12. Publication end is already guarded in vm_io.c.
   T514 channel.inc:57 also accepts repeated abort. Distinguish explicit
   snapshot pairing from idempotent cleanup before changing any errors.
   The 255 by 256 header bound cannot fit a 32 KiB text aperture.
   Test page offset plus two bytes per cell, including 160 by 96 at
   offset 2048 and one cell beyond. Audit real modes and the 160-cell
   row buffer together. Validate representability at the first consumer
   without dropping valid DBCS flags. Link these cases to P1-05.

### Service, presentation and compatibility

- S5 P1-01/02. Compare d95b6e0e2c frontend_registry.c:1610 and
  139e6d894a [first match line 46](../../src/ntsrv-exe/opennt/source/lifecycle.c).
  Verify overlap in both enumeration orders. Commit one unique Console,
  allow repeated matches to that same object and reject conflicting
  matches with ERROR_RETRY if reachable. Worker registration is one-shot
  (worker_registry.c:108) and service_core.c:31 includes watches in the
  empty condition. Exercise concurrent exit before adding any state.
  Do not synchronously join a callback from inside itself.
- S6 P1-03/04. Instrument the existing harness around admission, launch,
  acquisition, final acknowledgement, completion and parent input.
  execution.c:39 serializes completion after waiting. Distinguish rejected
  launches and death during release. Preserve the S27 and S28 private-drive
  90-second failures as separate observations. No native worker is required
  for the direct Win16 exit. The Win98 audio gap is a separate problem.
- S7 P1-05/06/07. native_publication.c:110 selects the embedded path
  only for cells_only. Test a genuine CP936 leading/trailing pair beside
  an unrelated glyph, plus the existing mode 24 single-cell fallback.
  Keep ordinary wide frames intact. The old window_keyboard.c is gone.
  Trace KVM through [input line 184](../../src/ntcon-exe/input.inc) and worker
  consumption. Require balanced releases and no stuck buttons, not lossless
  delivery during a CAI interface cutover. Separate focus, worker handoff,
  CAF fullscreen and capture. Do not restore six retired operations based
  solely on their names.
- S8 P2-01. handlers.c:282-309 and 393-405 rely on stored EDIT length.
  Prove which changes to a borrowed HLOCAL the Win16 contract supports.
  Keep the native owner. Measure callback order and text after replacement,
  empty growth, shrink, undo and destruction.
- S9 P2-02/03. Retain the live page fixture checks. Recover observable
  creation/subclass/quit order, sent-only dispatch, reentrant destruction,
  actual same-low-word reuse and independent task exit. Reconcile wow041,
  reuse01 and wow044 with current DDEML, boundary and message probes.
  A selected wow-window-borrow run cannot certify the other paths.
- S10 P2-04/05. wow_registry.c:566-592,627-662 already serializes reload
  and replacement. Use two isolated processes on a single disposable
  shadow and check failed replacement and merged enumeration. No host
  registry writes. Preserve the three remote RAP negative cases. Exercise
  local fixed size minus one, exact fixed size, total minus one and exact
  total, checking partial results and guest copy failure.
- S11 reconcile the retired fixtures against selected permanent tests.
  S12 verify the accumulated changes, publications and remaining limits.
  No restored USER layout, new mirror exception or line quota is proposed.
