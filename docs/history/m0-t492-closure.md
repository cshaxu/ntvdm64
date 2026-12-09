# M0 T492 closure

The owner approved final closure after S13. All thirteen admitted subtasks
are closed. No subsequent task is admitted by this closure.

| Subtask | Delivered scope | Evidence |
| --- | --- | --- |
| S1–S5 | Script inventory, obsolete entrypoint retirement, PowerShell and Python migration, runner performance | [S5 closure below](#s5-closure-record) |
| S6 | Shared executable classification and DOS re-entry | [Shared classifier delivery](../etc/evidence/t492-s1/s6-shared-classifier.md) |
| S7 | Win3.1 window continuity during temporary graphics-buffer release | [Window continuity](../etc/evidence/t492-s1/s7-window-continuity.md) |
| S8 | Unit ownership, directory structure and initial integration consolidation | [Audit and dispositions](../etc/evidence/t492-s8/audit.md) |
| S9 | Addon rename, release and installation checks | [Addon delivery](../etc/evidence/t492-s1/s9-addon-rename-delivery.md) |
| S10 | C1 footprint reduction using eligible host APIs | [C1 delivery](../etc/evidence/t492-s1/s10-c1-host-api-delivery.md) |
| S11 | Tool simplification outside protected source and test code | [Tool migration](../etc/evidence/t492-s1/s11-tool-migration.md) |
| S12 | Default unit witnesses for all 22 source owners and 23 addon images | [Unit coverage](../etc/evidence/t492-s12-unit-coverage.md) |
| S13 | Integration dispositions, shared guest runs and Full runtime reduction | [Coverage matrix](../etc/evidence/t492-s13-integration-coverage.md) and [archived test scope](m0-t492-test-coverage-and-full-reuse-001.md) |

The final [unfiltered Full](../etc/evidence/t492-s13-final-verification.json)
at delivery commit `42480e4e6` passed 37 gates, including all 597 registered
unit executions, in 548.842 seconds including setup and cleanup. It retained
all 30 S12 gate names, added seven witnesses, and reduced elapsed time by
843.223 seconds. The cached full build and both publish destinations matched
the accepted package `072A06B4-91F0-4023-954E-D83A35BBD23D`.
The S13 coverage matrix retains focused hardware and alternate-profile
boundaries explicitly.

## Final cleanup

After checking that the owned runners had exited, the repository cleanup
tool removed 122 reviewed T492 scratch targets
(191,265 files, 4,655,604,732 bytes) and its
three temporary cleanup files. The build caches `.ninja`, `.ccache` and
`.tools` remain. The owner subsequently authorized removing the S9
installation backups and all remaining non-cache build output. The
follow-up removed 32,874 files (2,429,079,752 bytes), including its own
cleanup files. The residual check found only the three stable cache
directories. The tracked acceptance receipts remain. Paths to the deleted
scratch output are historical locations. The original installations
were outside both cleanup batches.

## Original script-migration closure

T492 S1–S5 are closed. S1 inventoried 895 tracked script and build files. S2
removed 19 obsolete scripts. S3 dispositioned all 437 PowerShell entrypoints.
S4 sped up migrated runners while preserving their assertions. S5 completed
the 79-entry Python migration. No tracked PowerShell or Python scripts remain.
The active build, test and CI entrypoints use CMD, CMake, native fixtures and
JavaScript.

## S5 Closure Record

The [Full receipt](../etc/evidence/t492-s1/s5-full-closure.json) records 36 of 36
distinct passing gates across sequential runs of one isolated 13-image
package. Its inputs match published package 7C322028-C5A3-4D51-9481-FA202742FCE5;
all 26 installed and repository publication hashes match. Win3.0 enhanced,
Win3.1 standard and enhanced, Win95, and the actual
[NESticle graphic menu](../etc/evidence/t492-s1/s5-full-nesticle.png) passed.
The three earlier non-passes remain in the receipt. Win3.0 passed after its
Ninja log rewrite error. FATADD passed after its verified build input receipt
was refreshed along with nine byte-identical utilities. Win3.1 MIDI passed
an unchanged retry after the host MIDI control passed.

The WOW comparison uses the previously checked-in observation receipt.
WinMine, Solitaire and Write were observed again, with the exact saved
window signatures and observation result. The final five native instruction
fixture modes passed on the same executable. Their scope and fingerprints
are in the [native machine receipt](../etc/evidence/t492-s1/s5-win95-native-machine.json).

The guest archive and original guest files remain unchanged. This script
migration made no host binaries or mirror-source changes. The separately
accepted video and setup commits remain in main. The test runtime was assembled
and given an isolated identity from the exact released images. Publication
identity checks are recorded separately from Full runtime checks.

The [cleanup receipt](../etc/evidence/t492-s1/s5-build-cleanup.json) shows the
reviewed T492 scratch removal and retained build caches. No next main-worktree
task is admitted by this closure. The three queued candidates retain their order.

## Stage evidence

S2 retired the 19 scripts in the [deletion receipt](../etc/evidence/t492-s1/s2-result.json). S3 has handled 437 of 437 PowerShell entrypoints. No tracked .ps1 files remain. The superseded desktop matrix and its private cleanup helper have been removed after their maintained callers moved to the shared Node runners. The [Win31 lifecycle receipt](../etc/evidence/t492-s1/s3-win31-lifecycle.json) covers service interruption, managed worker close and Console close with exact process exits observed before cleanup. The [Win31 enhanced observation receipt](../etc/evidence/t492-s1/s3-win31-enhanced-observation.json) records private desktop, surface, process pin, and timeout results. The [Win31 private-drive receipt](../etc/evidence/t492-s1/s3-win31-private-drives.json) records the shared desktop runner and mapped-drive, unmapped, and VM-pair results. The [Win95 identity receipt](../etc/evidence/t492-s1/s3-win95-identity.json) records VM identity, reuse, native continuation and input control outcomes. The [Win95 editor receipt](../etc/evidence/t492-s1/s3-win95-editors.json) records the exact-title control, the shared mouse staging validation and outcomes for four editor profiles. The [DOS identity pair receipt](../etc/evidence/t492-s1/s3-dos-identity-pair.json) records both timed marker sequences, original analyzer results, and the desktop exit boundary. The [Win16 message verification receipt](../etc/evidence/t492-s1/s3-win16-messages.json) records the ordinary, native peer, negative, and diagnostic group outcomes. The [Win16 Shell and window receipt](../etc/evidence/t492-s1/s3-win16-shell-hook.json) records the targeted guest outcomes and optical boundary. The [WOW logon gameplay receipt](../etc/evidence/t492-s1/s3-wow-logon-gameplay.json) covers the complete logon block, real gameplay, process identity and observer-owned cleanup. The [WOW Mine receipt](../etc/evidence/t492-s1/s3-wow-mine-gameplay.json) records the real game, sibling and diagnostic outcomes; non-passes remain visible. The [twelve-target receipt](../etc/evidence/t492-s1/s3-twelve-target-chain.json) covers both live layouts and the shared eight-target control. The [Win31 setup matrix receipt](../etc/evidence/t492-s1/s3-win31-setup-modes.json) records fourteen default controls and two DOS-reentry runs. The [continuous worker chain receipt](../etc/evidence/t492-s1/s3-continuous-worker-chain.json) records sixteen actual checkpoints, restored DOS tasks, a pinned broker and natural frontend retirement. The [Win95 launch matrix receipt](../etc/evidence/t492-s1/s3-win95-launch-matrix.json) records the four startup controls, both native controls and the DOS reentry driver-off non-pass. The [disabled VxD receipt](../etc/evidence/t492-s1/s3-disabled-vxd.json) records seven control cases using the same native INI operations and real launch-profile regeneration. The [guest-copy cleanup receipt](../etc/evidence/t492-s1/s3-guest-copy-cleanup.json) records ownership, process use, witness retention, and Win31 preparation checks through the shared cleanup. The [DOS observation and NTMON receipt](../etc/evidence/t492-s1/s3-dos-observation-ntmon.json) records seven DOS controls and pixel-identical Console captures. The [WOW diagnostic cost receipt](../etc/evidence/t492-s1/s3-wow-diagnostic-cost.json) records the page, graph and callback migration and test limits. The [WOW latency and observer-cost receipt](../etc/evidence/t492-s1/s3-wow-latency-cost.json) records the fixed ABBA workload and native and guest timing boundaries. The [Win95 boot-logo receipt](../etc/evidence/t492-s1/s3-win95-bootlogo.json) records the four real frame, animation and desktop cases. The [Win95 loader receipt](../etc/evidence/t492-s1/s3-win95-loader.json) records the real paging comparison and menu fixture results. The [VM identity build receipt](../etc/evidence/t492-s1/s3-vm-identity-build.json) records five passing builds and one rejected define through the shared producer. The [WOW performance replay receipt](../etc/evidence/t492-s1/s3-wow-performance-replay.json) records four real dialog runs through one shared entrypoint. The [WOW clipboard receipt](../etc/evidence/t492-s1/s3-wow-clipboard.json) records the migrated witness and the current desktop access limit. The [tab-stop and text geometry receipt](../etc/evidence/t492-s1/s3-tabstop-and-text-geometry.json) records passing guest tab-stop operations and the existing scrollback-height failure in five geometry profiles. The [DIRECT trace and native CMD receipt](../etc/evidence/t492-s1/s3-direct-and-native-command.json) records four real task trace cases and eleven native hook/guest startup checks on each CMD architecture. The [XMS and window mouse receipt](../etc/evidence/t492-s1/s3-xms-and-window-mouse.json) records eight mouse cases and two normal XMS cases passing. In both fault cases the worker exited with 487 and the guest did not resume. The retained launcher assertion reports a baseline mismatch (0 instead of 1067). The [native USER capture and WOW frontier receipt](../etc/evidence/t492-s1/s3-wow-native-capture-and-frontiers.json) records the 28 native observations and the three current publication window signatures. The [WOW idle and retirement receipt](../etc/evidence/t492-s1/s3-wow-idle.json) covers CBT/dialog peers, separate-worker process exits, the shared task lifecycle and cross-task idle callback, and build-only preparation. The [WOW application interaction receipt](../etc/evidence/t492-s1/s3-wow-app-interaction.json) covers SOL gameplay and the six original dialog profiles, including Calculator arithmetic and repeated recovery, in private desktops. The [guest redirector receipt](../etc/evidence/t492-s1/s3-redirector-guest.json) covers four terminal-observer modes and native/DOS agreement on the local provider status. The [native root Console receipt](../etc/evidence/t492-s1/s3-native-root-console.json) covers eight root cases with natural frontend retirement, including before/inner/after GUI session identity, and reruns both shared routing profiles. The [native VT fidelity receipt](../etc/evidence/t492-s1/s3-native-vt-fidelity.json) covers x64 and x86 Console writers, frame and pixel projection, and raw file and pipe bytes. The [native Console routing receipt](../etc/evidence/t492-s1/s3-native-console-routing.json) covers the three host-directory paths and real CMD redirection, append, pipeline, and Windows version output. The [KRNLEXEC and Console input-driver receipt](../etc/evidence/t492-s1/s3-krnlexec-and-input-driver.json) covers the driver and no-driver cases, the existing two SFTCON cases, and both native input-driver cases. The [RPC wait and Win95 reapply receipt](../etc/evidence/t492-s1/s3-rpc-waits-and-win95-reapply.json) covers five RPC wait cases and eight Win95 profile/control cases, including repeated install and backup preservation. The [guest ABI contracts](../etc/evidence/t492-s1/s3-guest-abi-contracts.json) cover native WOW attachment, VDD export calls, Win16 directory paths, Win1.01 mouse providers, and actual VGA cursor-frame order. The [Win31 editor integration runner](../etc/evidence/t492-s1/s3-win31-editors.json) passed DOSONLY isolation and dual-window mouse/keyboard and save checks in an isolated diagnostic package. The [historical Win95 frequency scripts](../etc/evidence/t492-s1/s3-win95-audio-history.json) were retired after verifying the current installed WAV gate. The [Win31 setup package](../etc/evidence/t492-s1/s3-win31-setup-package.json) assertions now run in the shared Win3.x media and profile test. The [Win95 original RMM adapter](../etc/evidence/t492-s1/s3-win95-rmm.json) passed the four DOSONLY and multitask profiles with the existing desktop runner. The [Win31 PATINVERT](../etc/evidence/t492-s1/s3-win31-patinvert.json) runner passed three display-driver profiles with 1024 checked pixels per profile. The [Win95 DOSONLY guest-only probes](../etc/evidence/t492-s1/s3-win95-guest-only.json) passed internal DOS execution and native DOS-stub refusal without a live native CUI worker. The [Win31 empty-profile and Progman DDE witnesses](../etc/evidence/t492-s1/s3-win31-profile-witness.json) passed under four targeted profiles in the shared desktop runner. The [Win95 launch profiles](../etc/evidence/t492-s1/s3-win95-launch-profiles.json) passed the four configuration cases and four no-write controls. The [Win16 guest contracts](../etc/evidence/t492-s1/s3-win16-guest-contracts.json) passed DC, dialog, printing, raw spool, and DDEML checks in owned stages. The [WOW lifecycle, control, and diagnostic runners](../etc/evidence/t492-s1/s3-wow-lifecycle-runners.json) migrated with 42 control passes and the affected native lifecycle checks. The [Product and Full orchestrator](../etc/evidence/t492-s1/s3-full-orchestration.json) now runs through Node. Four selected gates passed, including the two-session lifecycle control. Full closure is pending. The [Full FATADD Win95 gate](../etc/evidence/t492-s1/s3-full-fatadd-win95.json) passed through the shared Node desktop runner. The four [installed Windows MCI and endpoint audio gates](../etc/evidence/t492-s1/s3-full-windows-mci.json) passed through Node. The twelve-target chain record parser passed both recorded layout shapes and rejected the three intentionally corrupted snapshot cases. The [four Full desktop gates and the two SFTCON Windows aliases](../etc/evidence/t492-s1/s3-full-windows-desktop.json) passed through the shared Node runner. The native print-provider check also passed normal PDF output and cancellation. The [session-management fault matrix and modern EDIT witness](../etc/evidence/t492-s1/s3-session-faults-and-edit.json) passed. The Full [session-isolation gate](../etc/evidence/t492-s1/s3-full-session-isolation.json) now runs through Node, using the existing isolated package from the outer runner. The [DOS memory transitions, shadow readers and media-owner controls](../etc/evidence/t492-s1/s3-memory-and-original-readers.json) passed their targeted checks. The Full guest-audio gate now calls the [JavaScript audio observer driver](../../test/integration/verify-guest-audio-output.mjs), and all [ForceDOS routes](../etc/evidence/t492-s1/s3-audio-and-forcedos.json) passed. All 15 [DOS guest state and serial checks](../etc/evidence/t492-s1/s3-dos-guest-state.json) passed. Four [Win16 boundary cases and two WRITE rounds](../etc/evidence/t492-s1/s3-win16-boundaries-and-write.json) passed. Both [Win16 PrintDlg paths](../etc/evidence/t492-s1/s3-win16-printdlg.json) passed the guest ownership checks. The [shared Win32 matrix and input checks](../etc/evidence/t492-s1/s3-win32-matrix-and-input.json) passed all 24 selected cases. The [DEM source contracts](../../test/mvdm-host/dos/verify-dem-source-contracts.mjs) passed against the configured x86 graph. The latest [COMMAND and BASE service checks](../etc/evidence/t492-s1/s3-command-and-base-service.json) cover 11 COMMAND observations and 42 BASE service cases, with the surviving-client and historical trace verification limits recorded separately.

The [S44 VDD and package identity receipt](../etc/evidence/t492-s1/s3-s44-vdd-and-package-identity.json) records five live isolated cases and the identity-reader control. The worker-loss case also checks stale creation time and wrong executable before stopping the owned worker.

The [Run16 service-loss receipt](../etc/evidence/t492-s1/s3-run16-service-loss.json) records the native and WOW readiness, disconnected request result and natural retirement checks, with an S44 shared-process-query regression.
The [broker lifecycle receipt](../etc/evidence/t492-s1/s3-broker-lifecycle.json) records the default Node case. One explicit DOS interruption produced exit 1067, the peer returned 0, and the same broker accepted another command, retired on idle and was replaced on restart.
The [native Console-close receipt](../etc/evidence/t492-s1/s3-native-console-close.json) records the actual control event and handle-based exit receipts for the direct and nested layouts, before containment.
The [DOS and native CMD recovery receipt](../etc/evidence/t492-s1/s3-dos-native-loss.json) records five isolated cases, including propagation to DOS, nested child survival, the normal control, and rejection of stale or unrelated process identities.
The [nested broker lifecycle receipt](../etc/evidence/t492-s1/s3-nested-broker-lifecycle.json) records a passing no-fault control and the differences still blocking retirement of the old nested scenario. The historical T412 barrier driver has been retired.
The [direct DOS fault receipt](../etc/evidence/t492-s1/s3-direct-dos-faults.json) records four passing isolated cases and the current Run16 result on confirmed broker loss. The old direct fault branch is retired.

The [private DOS and worker overlap receipt](../etc/evidence/t492-s1/s3-private-dos-workers.json) records the mapped DOS cases, both cancellation modes, true two-worker overlap and the stopped Setup observation. The current package fails the same two historical runtime-drive assertions under both runners.

The [Win95 stage2 and Calculator receipt](../etc/evidence/t492-s1/s3-win95-stage2-and-mouse.json) records the package and SETVER controls, both DOSONLY Calculator runs and stage cleanup.

The [DOS/WOW isolation and mixed BAT receipt](../etc/evidence/t492-s1/s3-dos-wow-and-mixed-batch.json) records two live WinMine frontiers, DOS recovery, 22 shell/display matrix cases and four typeahead cases.

The [native machine and mixed management tree receipt](../etc/evidence/t492-s1/s3-native-projection-and-management-tree.json) records six real CMD/GUI projections, same-carrier opposite-width reentry and the independent outcomes of DOS, native CMD, WOW and detached GUI.

The [native observation receipt](../etc/evidence/t492-s1/s3-native-observation-lifecycle.json) records 14 native lifecycle cases, natural and forced child completions, a companion WOW task and actual NTMON capture. Both report-fault selectors ran on fresh diagnostic packages for x86 and x64. Slow publication now checks the T448 P16 wait semantics while denial still requires a missing child fact.

The [S4 redirector staging receipt](../etc/evidence/t492-s1/s4-redirector-shared-stage.json) records four passing modes with identical inputs. One stage replaces four, with terminal-job exit, empty process inventory, and unchanged files verified before reuse.
The [Console prompt readiness receipt](../etc/evidence/t492-s1/s4-redirector-prompt-readiness.json) records the same four guest cases with bounded prompts and actual completion output. The terminal observer retains the pipe-transfer and exit-code checks.
The [runtime cleanup receipt](../etc/evidence/t492-s1/s4-runtime-cleanup-cost.json) records fewer process queries and package identity checks. Package ownership, active-stage refusal, and final process and path checks passed.

The [NTVDM ordinal gate receipt](../etc/evidence/t492-s1/s5-ntvdm-export-ordinals.json) records the Node replacement and the targeted check against a verified 13-image runtime. The remaining Python-backed gates are still in S5 scope.

The [NESticle frame gate receipt](../etc/evidence/t492-s1/s5-nesticle-frames.json) records the removal of Python from the DOS4GW integration runner and the real menu, hidden, and restored captures. The verifier shares the existing NTMON RGB PNG encoder.

The [guest media receipt](../etc/evidence/t492-s1/s5-guest-media.json) records the Node gate against the 13-image runtime with both XP receipts, and the missing-package control. Product verification no longer resolves a Python interpreter at startup. Indirect test dependencies remain in scope.

The [Win95 stage2 metadata receipt](../etc/evidence/t492-s1/s5-guest-tree-copy.json) covers the test-only native copy fixture and the real SETVER control. Stage2 no longer invokes Python to preserve NTFS aliases and timestamps.

The [guest archive audit receipt](../etc/evidence/t492-s1/s5-guest-archive-audit.json) records exact agreement with the previous Python audit across the archive and candidate rows. The current entry is `node tools/audit/audit-guest-archive.mjs --output build/<new-report>.json`.

The [LFNCMP95 reader receipt](../etc/evidence/t492-s1/s5-lfn-report-reader.json) records the consolidated Node entry, parity on retained guest outputs, and FILETIME boundary controls.

The [registry layout receipt](../etc/evidence/t492-s1/s5-reg-layout.json) covers `node test/addon/reg/verify-layout.mjs` with the `hash`, `large`, `space`, and `shared` subcommands. The four migrated checks produced the same 17 DAT files as the prior scripts.

The [WINPATH migration receipt](../etc/evidence/t492-s1/s5-winpath-relocation.json) records the six script replacements, the four CMD selectors and the isolated Win95 fixture correction.

The [addon format migration receipt](../etc/evidence/t492-s1/s5-addon-formats.json) records the GRP, LNK, PIF and INI replacements and the shared WINPATH format checks. The INI comparison matched all 51 legacy fixture and candidate files.

The [build and selector migration receipt](../etc/evidence/t492-s1/s5-build-and-selector.json) records the Ninja profile and MAP checks, both architectures' endian fixtures, and the Win95 owned-copy selector cases.

The [PE binding receipt](../etc/evidence/t492-s1/s5-pe-bindings.json) records the replacement of the NTVDM MAP owner and Win95 import checks, and the Product ordinal gate using their shared PE reader.

The [CCPU linked-image receipt](../etc/evidence/t492-s1/s5-ccpu-linked-images.json) records the five script replacements, exact legacy correspondence evidence, and the separate Product ordinal gate after the shared PE reader change.

The [native CPU fixture receipt](../etc/evidence/t492-s1/s5-ccpu-execution-fixtures.json) records nine script replacements, 322 matching CCPU case reports, the PIC/BIOS, NIDDB and DPMI checks, and refusal of an unrelated link MAP.

The [Win95 offline tools receipt](../etc/evidence/t492-s1/s5-win95-offline-tools.json) records the boot artwork extraction, candidate-only sound hive editing and paging report checks. The current Paging Off guest run reported error 8 starting its self-child, so it fails the unchanged evidence gate.

The [Win95 boot logo and build checks receipt](../etc/evidence/t492-s1/s5-win95-logo-and-build-checks.json) records the native sampler and Node audit replacements, the current compiler-graph checks, and the retirement of frozen OpenNT diagnostics. Final Full verification is recorded above.

The [clipboard epoch runner](../../test/support/unit/verify-host-object-fixtures.mjs) passed 56 native assertions with six clears. The [shared mouse audit](../../test/integration/observation/audit-mouse-driver.mjs) replaces the separate Win31 NE parser and now records export bytes; the current released driver hashes to 4D073378DF0CA58E9B494081018DFD94F3B300CAC8B26BD149019DA031A1A6B0.

The [DLL closure audit](../../test/integration/tools/audit/verify-nonworker-compiler-closure.mjs) checked 105 compiler objects and rejected the private-header control. The [DOS identity analyzer](../../test/integration/observation/analyze-dos-identity-probe.mjs) produced matching DOSONLY 0/1 reports against the same recorded inputs, including evidence hashes. The [pointer frame reader](../../test/integration/ntvdm64-386/assert-pointer-frames.mjs) passed an inversion and surrounding-update control and rejected unchanged or lost pointers.

The [unified Win31 mouse report reader](../../test/integration/observation/verify-win31-mouse-reports.mjs) passed seven paired owner, allocation and callback decoder controls. The [SETVER identity check](../../test/integration/tools/build/verify-setver-xp-identity.mjs) verified the archive identity and the installed Windows 1.01 and 2.03 copies. The optional Win95 comparison applies to historical SETVER profiles.

The [offline shortcut test](../../test/addon/tools-exe/lnk/verify-lnk-tool.mjs) passed six generated controls and relocation of 26 original Win95 Start Menu shortcuts. A separate test of the entire Windows tree encountered a Recent media shortcut the tool refuses to rewrite.

The [WIN386 module inspector](../../test/integration/observation/inspect-win386-dosmgr.mjs) matched the prior reports, object bytes and NDISASM listings for DOSMGR, VKD, VMD and WIN386 in the same Windows 3.1 installation.

The [registry verification runner](../../test/addon/tools-exe/reg/verify-layout.mjs) now includes pagination and atomic batches over 4599 original values, 160 malformed-input checks with a deterministic Node sequence, and sparse oversized-file refusal in REG and WINPATH. The four existing layout modes also passed.

The [mirror inventory receipt](../etc/evidence/t492-s1/s5-mirror-inventories.json) records ordered Python/Node parity for 3163 mirror files and full condition reports for 1147 host C/H files. The Git-pinned reference-census mode and ten proof and matcher controls passed.

The [CCPU paging snapshot receipt](../etc/evidence/t492-s1/s5-ccpu-paged-snapshot.json) records exact stage and process identity, active Win3.1 page walks, optional paused capture with explicit unreadable pages, actual Win3.1 desktop and exit, and the Win95 boot-logo check after sharing the worker identity code. At that checkpoint all five remaining Python files were authored machine-instruction tests backed by Unicorn. The upstream 2.1.4 native x64 SDK has passed an independent 16/32-bit instruction smoke using MSVC and the matching runtime; no Python execution is needed for that backend.

The [native Win95 instruction runner](../../test/integration/support/win95-machine/README.md) now executes RMM and IOS through the pinned Unicorn 2.1.4 C SDK. Both outcomes matched the old Python tests using identical engine and payload bytes.

The native [COMPAT95 instruction fixture](../../test/integration/support/win95-machine/README.md) preserves all twelve original scenarios and adds occupied SETVER table refusal. The old synthetic BIOS pattern made the SETVER pointer nonzero, which the current driver correctly refused. With the fixture initialized to the DOS convention, both runners report the same status for the original scenarios.

The same runner now covers KRNLEXEC, with 26 matching results across six Windows kernels, three ordinary NE programs, and synthetic DOS controls. PDBCMP95 passes with the same registered VMM32 input and driver bytes as the original Python fixture. Its cancelled debug-input check invalidates the emulator translation of the rewritten test stub and requires an actual return. The [native machine receipt](../etc/evidence/t492-s1/s5-win95-native-machine.json) records all five modes on the same final test executable. No tracked PowerShell or Python scripts remain.

The Full WOW comparison passed against the retained checked-in record for WinMine, Solitaire, and Write. The test observes real windows and compares the worker's active state and terminal observation result. External historical raw logs remain optional comparisons. Final Full results are recorded above.

## S1 Closure Record

The [static audit](../etc/evidence/t492-s1/plan.md) records the inventory, dispositions and evidence limits.

## S3 Closure Record

The [PowerShell closure record](../etc/evidence/t492-s1/s3-closure.md) links the caller audit and final nested diagnostic migration. The Node diagnostic still reports historical exit-order mismatches, outside the maintained Full gate. This closes the script conversion. Final Full verification is recorded above.

## S2 Closure Record

The [retirement plan](../etc/evidence/t492-s1/plan.md) and [delivery receipt](../etc/evidence/t492-s1/s2-result.json) record the 19 removals and retained checks.

## S4 Closure Record

The [runtime optimization closure](../etc/evidence/t492-s1/s4-closure.md) links the four verified changes. VT verifier preparation was about 46.7 seconds before and 5.8 seconds after, with identical executable hashes and assertion counts for both producers.
