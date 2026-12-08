# T492 S13 integration execution

The reference is the [S12 unfiltered run](t492-s12-final-verification.json)
on package `072A06B4-91F0-4023-954E-D83A35BBD23D`. It passed 30 gates
in 1,392.065 seconds, including 136.752 seconds for the unit gate. Meeting
600 seconds requires removing 792.065 seconds from the critical path.
Individual gates can change shape only when their independent behavior and
cleanup witnesses remain identifiable. All 597 unit executions stay in
both delivery modes.

## DIR audit

The [candidate index](t492-s12-integration-index.tsv) is the scan order.
One hundred and twenty-one of 182 candidates have an initial caller and behavior disposition.

| Entry | Verified caller and disposition |
| --- | --- |
| `check-nesticle-frames.mjs` | The DOS4GW gate uses the pixel oracle. Retain the frame evidence and distinguish it from process/window existence. |
| `frontend-chain-plan.mjs` | The continuous and twelve-target chain runners share the preparation logic. Retain as support. Compare the two callers' state and final-close assertions before deciding their own test scope. |
| `prepare-guest-probe-copy.mjs` | Desktop, audio, editor and driver runners use the isolated copy and ownership checks. Retain the ownership boundary. Share a prepared install only where no scenario requires pristine configuration. |
| `prepare-guest-probes.mjs` | Prepared Windows and WOW guest probes use its two fixture builders. Retain as shared preparation and account for its build time separately from guest execution. |
| `run-prepared-windows-desktop.mjs` | Desktop, audio and driver workloads already share this entrypoint. Retain separate ready, case-completion and exit witnesses when combining workloads. |
| `verify-application-search.mjs` | Focused real launcher and image-identity test. Keep the handoff witness for candidate selection, and compare the exhaustive search cases with the library and launcher units before any consolidation. |
| `verify-broker-io-handoff.mjs` | Full retains nested window handoff. Native and nested console are focused variants. Preserve distinct frontend and worker ownership and actual I/O; the marker set, not the suite name, determines overlap. |
| `verify-broker-retirement.mjs` | Full checks the package-scoped retirement path and absence of previous users. Keep the fresh runtime condition for true final-close assertions. |
| `verify-chain-input-driver.mjs` | Focused native fixture for the test input driver, including rejection of a missing readiness marker. Keep with fixture validation; its assertions do not certify guest input. |
| `verify-command-native-edit-return.mjs` | Full keeps the real Ctrl+Q/Console handoff to native EDIT and return to DOS COMMAND. Its logon-environment variant stays focused. |
| `verify-command-observation.mjs` | Focused cold-start repetition, input delivery and typeahead. Keep stress iterations outside the default gate and compare the first-run assertions with the standard console input runner. |
| `verify-component-fixtures.mjs` | Mixed driver for per-component fixtures and launcher/hook checks. Classify by sub-suite, including the native architecture and load assertions, before moving cases. |
| `verify-console-caf-return.mjs` | Focused Console/Window return matrix with unload and externally closed variants. Use a representative end-to-end source transition where covered; keep distinct final-close and no-PATH controls for targeted use. |
| `verify-console-source-handoff.mjs` | Focused DOS and native input after repeated source entry. Requires observable input markers from both program classes. Include in the comparison with the Full batch rather than substituting a startup-only check. |
| `verify-continuous-worker-chain.mjs` | Focused mixed DOS/WOW chain with one persistent parent. Retain the actual chain and final-close assertions while comparing to the larger twelve-target fixture. |
| `verify-cpu-guest-programs.mjs` | Exhaustive CPU/BIOS instruction workloads and diagnostic comparators. Keep focused, with the default CPU provider units and real DOS4GW startup covering different boundaries. |
| `verify-dem-fcb-guest.mjs` | Focused real DOS FCB enumeration, end/missing status and filename results. Candidate for a combined DOS ABI workload; source contracts alone cannot replace it. |
| `verify-direct-task-trace.mjs` | Focused live task creation, trace identity and nonmutating query. Review for combined NTMON coverage; preserve live monitor assertions independently of process launch. |
| `verify-dlc-provider-boundary.mjs` | Focused original unavailable-provider result from a real DOS caller. Candidate for a combined redirector workload, keeping the VDMREDIR invocation and expected status. |
| `verify-dos4gw-nesticle.mjs` | Full owns the real protected-mode app and graphics outcome. Retain exact PIF and payload identity, menu pixels, error checks and exit cleanup. |
| `verify-dos-command-continuation.mjs` | Focused DOS batch, native batch and GUI continuation. Preserve an actual return through COMMAND for each distinct launcher path; compare native text continuation with the Full editor-return gate. |
| `verify-dos-device-media.mjs` | Focused DOS device and media inputs. Keep separately observable registration and media behavior, and compare the cases with the VCDEX and FATADD witnesses before batching. |
| `verify-dos-frame-publication.mjs` | Focused real DOS cursor and frame publication with CAF visibility and owner checks. Compare full-frame handoff markers with the Full Console/Window tests. |
| `verify-dos-guest-state.mjs` | Focused original guest INT 21h, debug, mouse, serial and DEM case groups. Preserve representative return and lifecycle assertions in shared ABI scenarios, while keeping the larger matrix targeted. |
| `verify-dos-native-loss.mjs` | Focused worker or child-loss cases with outer COMMAND recovery. Keep separate failure runs where terminating one owner changes the test preconditions for the next case. |
| `verify-dos-observation.mjs` | Focused PSP, parent, exit, reuse and TSR receipts. Retain the actual guest facts for NTMON coverage review and distinguish process exit from a resident program. |
| `verify-dos-wow-isolation.mjs` | Focused isolated WOW loss followed by successful DOS MEM/COMMAND. Keep distinct from normal completion and shared-broker retirement. |
| `verify-dpmi-prebuilt-cleanup.mjs` | Focused DPMI allocation, exit and capacity restoration. Retain as independent cleanup evidence beyond the successful DOS4GW graphics path. |
| `verify-forcedos.mjs` | Focused real FORCE DOS behavior under the original guest. Review with the shared DOS ABI test group and preserve a witness distinguishing forced execution from ordinary classification. |
| `verify-frontend-lifetime.mjs` | Focused runtime frontend lifetimes. Compare each mode's process and ownership witnesses against Full retirement and session isolation. |
| `verify-frontend-relaunch.mjs` | Full includes rapid and interactive relaunch, with real outer CMD exit and input evidence. Preserve each initial-state boundary in any shared launcher. |
| `verify-frontend-restoration.mjs` | Focused restoration API failure matrix. Keep independent fault controls until equivalent deterministic owner assertions are located. |
| `verify-frontend-transport-contracts.mjs` | Mixed fixtures of launcher RPC, private Console handoff and bounded console state. Compare the RPC/handle cases to Full RPC and keep deterministic state assertions at their owner. |
| `verify-guest-audio-output.mjs` | Full verifies actual DOS and Win16 audio and endpoint witnesses; shell-hook controls also call it. Keep the two device paths and serialize access to shared audio resources. |
| `verify-guest-desktop-startup.mjs` | Full startup gate and exported round-trip checks reused by Windows audio and SFTCON. Keep standard and enhanced boot selection, ready markers, screen transition and exit evidence. |
| `verify-guest-lfn.mjs` | Full concurrent guest LFN requests. Preserve the barrier and separate evidence from each caller, and verify the intended provider if this is used for LFNCMP95 coverage. |
| `verify-guest-windows-audio.mjs` | Full runs combined WAV, MIDI and DOS fullscreen return in one guest per enhanced Windows version. Keep real endpoint output and the reopen/cleanup checks. |
| `verify-memory-transition-guest.mjs` | Focused real EMS/DPMI mode and descriptor-lifetime transitions, alongside prepared-profile controls. Distinguish CPU units from the guest transition witness. |
| `verify-missing-hook-dll.mjs` | Focused four width-pair missing-peer controls. Keep failure/rollback and compare against the positive hook-loading witnesses before Full admission. |
| `verify-mixed-batch.mjs` | Focused host and guest batch routing through actual x86/x64 and Win16 images. Compare its visible output, process identity and return witnesses with Full command and launch checks. |
| `verify-monitor-tree-integration.mjs` | Focused live process tree, unique nodes, exit status and refusal semantics. Use it to map NTMON behavior against Full session management, with refusal paths separate from display formatting units. |
| `verify-native-console-close.mjs` | Focused process ownership and completion across console layout changes and close. Distinguish a console owner close from the normal relaunch and worker-retirement cases. |
| `verify-native-console-routing.mjs` | Focused native console routing, redirection, pipelines and GUI handoff cases. Compare with Full command and native GUI outputs, preserving distinct pipe and redirect witnesses. |
| `verify-native-guest-output.mjs` | Focused native output within real guest COMMAND, distinct DOS/native exit values and return. Candidate for a shared DOS/native command workload. |
| `verify-native-gui-routing.mjs` | Full native GUI request success, unique target and survival/exit behavior. Keep service-owned rejection proof separate from real app lifetime. |
| `verify-native-hook-chain.mjs` | Focused actual x86/x64 caller architecture and hook-chain child startup, including real WinMine window evidence. Candidate for the two NTHook image witnesses. |
| `verify-native-machine-projection.mjs` | Focused cross-architecture launch and observed machine selection. Reuse actual caller/worker machine evidence with the NTHook gate where the matrix overlaps. |
| `verify-native-modal-control.mjs` | Focused native modal/peer behavior with normal return. Keep the modal completion witness separate from ordinary launch and visibility. |
| `verify-native-monitor.mjs` | Focused actual NTMON startup, image width, window and ESC return. Candidate for a representative Full NTMON UI witness. |
| `verify-native-observation.mjs` | Focused live native records and RPC in odd ordering, concurrent and reporting scenarios. Keep independent ID and completion facts while comparing to the Full session tree. |
| `verify-native-vt-fidelity.mjs` | Focused console frame/pixel comparison plus independent redirect and pipe byte checks on both widths. Compare frame assertions with the standard console-input batch. |
| `verify-nested-broker-lifecycle.mjs` | Focused nested broker/launcher/shell multiplicity and exit observations. Compare its initial states and real ownership evidence with Full nested handoff and retirement. |
| `verify-ntvdm-export-live.mjs` | Focused guest VDD loading and behavior. Candidate for the NTVDMD live debugger boundary; static ordinal checks cover a different contract. |
| `verify-ntvwm-carrier.mjs` | Focused real carrier/probe outcomes and negative/direct request behavior. Keep disposition and exit evidence beyond pure ownership units. |
| `verify-ntvwm-session-management.mjs` | Full observes two live sessions, traces the selected native target and confirms the session tree around the query. Keep isolation and target identity. |
| `verify-original-dos-programs.mjs` | Full uses real KB16 TSR/exit. Archive tools and QBASIC read/write are focused witnesses for the preserved payload and may share an appropriate OS session. |
| `verify-pic-reset-eoi.mjs` | Focused controller-local reset, cascade and guest acknowledgement checks. Keep native owner assertions and distinguish the real interrupt boundary. |
| `verify-redirector-guest.mjs` | Focused native/guest RAP and enum equivalence, with additional real redirector cases. Candidate for representative VDMREDIR behavior in Full. |
| `verify-root-carrier-exit.mjs` | Focused root carrier, visible output and exit-code propagation. Compare with standard COMMAND and native relaunch tests before combining. |
| `verify-run16-dos-control.mjs` | Focused actual Ctrl+C/Break control, subsequent VER/MEM and original exit status. Preserve real delivery instead of substituting a console startup check. |
| `verify-run16-service-loss.mjs` | Focused broker loss with a pinned test process, actual carrier ownership and documented loss status. Keep outside routine success-path integration. |
| `verify-s44-vdd-shadow.mjs` | Focused VDD startup registration, memory, termination and multiline profiles with actual broker/worker ownership. Map provider checks separately from the published VDD witnesses. |
| `verify-s7-rpc-fixtures.mjs` | Full drives startup rejection, bootstrap, worker loss/completion and monitor RPC. Bound each fixture to the staged package and keep the distinct failure outcomes. |
| `verify-sftcon.mjs` | Focused real DOS configuration with and without SFTCON, plus a prepared Windows witness. Candidate for Full addon coverage; keep absence as a separate boot profile. |
| `verify-shadow-readers.mjs` | Focused real guest keyboard shadow consumption and PIF setup readback. Compare guest markers with Full input coverage and move pure generated-format assertions to the owner when equivalent. |
| `verify-text-geometry-handoff.mjs` | Focused repeat geometry transitions with real DOS MEM/native child and preserved history. Keep alternate row sizes focused and compare one representative outcome with Full frame transitions. |
| `verify-twelve-target-chain.mjs` | Focused mixed-target sequence with ordered per-target receipts. Compare to the continuous chain before combining, especially exit and shared parent assertions. |
| `verify-video7-mode-flags.mjs` | Focused real guest mode calls, preservation, invalid requests and clear behavior. Default Video7 owner units and Full display outcome cover different boundaries. |
| `verify-video-frame-delivery.mjs` | Focused product graphics-to-text retirement and independent receiver capture. Preserve display removal and normal guest exit evidence when comparing to Full video tests. |
| `verify-win101-mouse-driver-guest.mjs` | Focused Win1.01 mouse driver through real CCPU execution. Candidate for the early-loader representative witness, separate from newer guest input checks. |
| `verify-win16-boundary-probes.mjs` | Focused original input identity and real generic Win16 call/service receipts. Keep compatibility cases that are independent of ordinary WOW startup. |
| `verify-win16-ddeml-probe.mjs` | Focused original DDEML initialization and registration/response from real guest callers. Candidate for shared WOW coverage with the DDE owner units retained. |
| `verify-win16-directory-probe.mjs` | Focused real Win16 directory resolution with an owned temporary drive mapping. Retain separately unless a shared workload can guarantee the same mapping lifecycle. |
| `verify-win16-guest-contracts.mjs` | Focused raw spool, DC, dialog and print guest results. Separate deterministic provider checks from callback/OS integration, and keep known nonzero exit cases explicit. |
| `verify-win16-message-probe.mjs` | Shared guest message runner also used by the external-native test. Preserve structured sequence, return values and actual guest/native boundaries. |
| `verify-win16-multimedia-timer-probe.mjs` | Full uses real multimedia timing/service receipts within `guest-audio`; its USER timer variant remains focused. Preserve native and modal callback cleanup evidence. |
| `verify-win16-native-launch.mjs` | Full checks original WINOLDAP input, native output, normal return and module retirement. Keep as actual WOW-to-host launch evidence. |
| `verify-win16-printdlg.mjs` | Focused real PrintDlg calls and typed receipts. Compare to the common-dialog/print suites without substituting one dialog family for another. |
| `verify-win16-service-probes.mjs` | Focused sync/async service probes and TOOLHELP with parsed guest results. Keep caller ABI and cleanup requirements distinct from unit provider checks. |
| `verify-win16-shell-hook-probe.mjs` | Mixed focused shell, hook, clipboard, caret, keyboard, VDD and optical cases. Existing audio cases delegate to the Full audio probe. Review its optical case as a possible VCDEX witness. |
| `verify-win31-groups.mjs` | The setup-mode runner calls this for Program Manager group readback and expected rejection. Keep actual consumed program groups in setup; leave exhaustive format validation to the GRP owner. |
| `verify-win31-mouse-mocks.mjs` | Narrow guest-instruction cases with controlled providers and ownership transitions. Compare to default MOUSE.DRV units before adding runtime executions. |
| `verify-win31-patinvert.mjs` | Focused original VGA driver and pixel readback. Keep the rendering case separate from desktop-window existence. |
| `verify-win95-bootlogo.mjs` | Focused pinned boot logo and matching COMPAT95 image in a real boot. Compare to the consolidated boot scenario while preserving the actual pixel witness. |
| `verify-win95-loader.mjs` | Focused loader variants with their own prepared install and desktop requirement. Compare case-specific driver and startup boundaries against Full desktop checks before reusing sessions. |
| `verify-win95-rmm.mjs` | Focused original RMM identity and a real Win95 activation probe. Candidate for RMMCMP95 publication coverage with the original negative control kept separate. |
| `verify-window-mouse.mjs` | Focused real DOS mouse input and window observers. Compare coordinates and button transition markers against guest and windowing coverage. |
| `verify-wow-app-interaction.mjs` | Focused real application actions, including Calculator arithmetic and dispositions. Compare with existing Full application startup while keeping the distinct interaction assertion. |
| `verify-wow-clipboard-transfer.mjs` | Focused real Win16 transfer. Shared mode requires the active input desktop and Clipboard, and must remain exclusive when selected. |
| `verify-wow-diagnostic-cost.mjs` | Performance comparison with pinned and instrumented inputs. Keep outside pass/fail Full and retain input integrity checks for reproducibility. |
| `verify-wow-edit-tabstop-guest.mjs` | Focused real Win16 edit-control tab-stop lifecycle and stable word-break result. Compare default control units for duplicated deterministic assertions. |
| `verify-wow-external-native.mjs` | Focused native fixture/guest message orchestration with full component manifest checks. Keep the real boundary and record which message sequences are shared. |
| `verify-wow-guest-api.mjs` | Focused guest API probes with typed control reports. Map each API family against provider units before selecting one real crossing for Full. |
| `verify-wow-host-attach-failure.mjs` | Diagnostic alternate WOW32 provider with explicit failure marker. Keep isolated from the production package qualification. |
| `verify-wow-idle-shared.mjs` | Focused real shared idle-worker behavior, with independent prepared inputs and typed receipt. Compare with runtime retirement and relaunch evidence. |
| `verify-wow-logon-gameplay.mjs` | Focused actual logon environment and app interaction, with prerequisite process identity and result validation. Keep distinct where an ordinary inherited environment does not exercise it. |
| `verify-wow-mine-gameplay.mjs` | Mixed real WinMine gameplay and optional diagnostic callback failures. Keep diagnostic modes separate; compare ordinary interaction with the Full app check. |
| `verify-wow-mine-latency.mjs` | Performance runner requiring paired runtime and build inputs. Keep outside Full, with actual package retirement and observation checks retained. |
| `verify-wow-observer-cost.mjs` | Performance controls comparing native observer costs on a matching published package. Keep outside Full and preserve identity provenance. |
| `verify-wow-output-contracts.mjs` | Focused real Win16 GDI operation receipts and owned runtime cleanup. Compare deterministic cases with GDI owner units, retaining a live guest crossing. |
| `verify-wow-paired-callback-cost.mjs` | Fixed-order performance diagnostic. Preserve the callback count and frozen inputs outside default Full. |
| `verify-wow-paired-latency.mjs` | ABBA performance diagnostic with fixed posted-input observations and pinned inputs. Keep outside acceptance. |
| `verify-wow-sol-options.mjs` | Full drives original SOL Options, proves modal close and parent recovery. Keep with real WOW interaction coverage rather than startup-only evidence. |
| `verify-wow-write-lifecycle.mjs` | Focused WRITE edit/save content verification and normal close across restart. Candidate for shared WOW application coverage with persistence preserved. |
| `verify-xms-block-guest.mjs` | Focused live XMS boundaries and isolated guest failure returns. Keep ordinary operation and injected failure cases distinguishable. |
| `addon-publication/verify-addon-publication.mjs` | Focused publication transaction covering all manifest entries, boundary failures and lock behavior. Use as package-tool evidence, separately from driver runtime. |
| `broker/verify-broker-packages.mjs` | Focused multiple actual package identities, broker/peer admission and reconnection. Compare the package-boundary assertions to Full RPC and session isolation. |
| `broker/verify-original-server-lifecycle.mjs` | Focused original server lifecycle fixture. Keep the original-provider conditions explicit when comparing to authored worker lifecycle coverage. |
| `dos/dos-native-dos-loss.bat` | Guest input for native loss with a nested DOS caller. Retain the native failure and outer DOS/MEM recovery markers with its runner. |
| `dos/dos-native-loss.bat` | Guest input for native loss without the nested DOS launch, using the same recovery outputs. Retain as the corresponding simpler control. |
| `dos/dos-nonzero-continue.bat` | Guest COMMAND fixture materialized by the build. Preserve the distinct DOS exit codes and actual continuation. |
| `dos/dos-nonzero-native.bat` | Host COMMAND fixture for the same exit cases via Run16. Keep owned by the command continuation tests and out of the standalone gate count. |
| `dos/dos-observation-resume.bat` | Guest input for DOS observation. Keep native return marker, subsequent guest execution and original exit sequence. |
| `dpmi/dpmi_debug_lifetime.bat` | Guest input for repeated debug-provider setup/exit. Keep repetition as fixture stimulus, with verdict owned by the guest-state runner. |
| `dpmi/dpmi_pm_lifetime.bat` | Guest input for repeated protected-mode allocation/exit. Retain with the focused memory-transition case. |
| `dpmi/dpmi_tsr_lifetime.bat` | Guest input for TSR return status and following protected-mode calls. Keep both return and residency behavior in the owning case. |
| `guest-ini/verify-driver-policy.mjs` | Deterministic application, selection, removal and staging policy with byte-level configuration readback. Candidate for owner coverage in the tooling suite; real driver load remains integration. |
| `lfncmp95/read-result.mjs` | Receipt decoder with exact record lengths and signatures. Use as support for the LFNCMP95 guest workload, never as independent runtime evidence. |
| `mixed-batch/mixed_batch.bat` | Main mixed guest batch template carrying DOS/native exit values and output. Retain under the mixed-batch runner. |
| `mixed-batch/mixed_batch_child.bat` | Nested mixed-batch stimulus with distinct native and DOS return statuses. Retain under the same runner. |
| `mixed-batch/mixed_batch_native.bat` | Native-side template for x86/x64 input and output redirection. Keep as shared fixture data, with stream assertions owned by the runner. |

## P1 COMPAT95 DOS version matrix

The old Full gate created twelve fresh runtimes for four file names and
three boot configurations. Only the original DOS version provider,
COMPAT95 activation and the existing SETVER conflict require separate
starts. The test now starts one private session per configuration. Its
authored DOS executor supplies the same four exact file paths to INT 21h
EXEC and moves the unchanged version probe's output to a distinct file
after each successful return. A shared absolute directory keeps the
FORCEDOS command tail within its limit. The runner requires all four
records, the expected ordering and a zero exit in each session.

The focused run used the published package, unchanged `DOSVER.COM` and
published `COMPAT95.SYS`. All twelve AH=30h, AX=3306h and provider-presence
records match the retained original twelve-start run field for field.
The three-session runner took 30.000 seconds in isolation. In the standard
targeted entrypoint, the complete COMPAT95 gate took 35.885 seconds versus
121.440 seconds in S12, a reduction of 85.555 seconds (70.5%). The second
run also matched all twelve original observations. The targeted run passed
all 597 units (153.462 s), COMPAT95 (35.885 s) and FATADD (174.116 s) in
424.338 s end to end. Runtime image hashes match the S12 release. This is
a scoped receipt, with the unfiltered Full timing still pending.

## P2 FATADD independent DOS configurations

The normal, missing-DLL, duplicate-driver and missing-DLL-with-duplicate
cases each configure the device before DOS starts. Each case has its own
stamped package, private desktop, drive map, output directory and process
cleanup. Their input probes and published driver files are shared read-only.
The verification runner starts the four DOS cases together, waits for all
results and checks package ID uniqueness and completed cleanup before
starting the existing Win95 case. A case failure keeps its own evidence
and does not interrupt another case's teardown.

On the same published package, all four guest witness files matched the
serial P1 run byte for byte. The four observers started within 20 ms and
ran concurrently for 4.129 s. The four physical stage paths were gone
after the gate. The full FATADD gate, including real Win95, passed in
133.381 s versus 174.116 s in the paired P1 run, saving 40.735 s (23.4%).
All 597 units passed (139.410 s); the selected run took 317.857 s. These
are scoped results, and the 600-second Full requirement remains open.

## P3 FATADD Win95 overlap

The Win95 FATADD workload consumes the prepared release inputs independently
of the four DOS cases. Its private installation, audio, drive map and VDD
files belong to its own package. The DOS cases do not use audio or that
installation. Start all five after the common fixture build and native
contract. Join all before publishing gate evidence, with distinct package
IDs required for DOS and Win95.

The targeted run passed all 597 units and FATADD on the same 13-image
release. All five result records and guest witness files match P2, and the
Win95 path retained the approved guest exit-code-1 boundary. FATADD took
123.941 s versus 133.381 s in P2, saving 9.440 s in this run. Total targeted
wall time was 315.602 s, including 148.472 s for the unit gate. The 600 s
unfiltered Full requirement has yet to be measured against the reorganized
suite.

## P4 independent product and installation gates

The WOW frontier and Console/Window COMMAND matrices use prebuilt fixture
inputs. They make no installation or audio changes and share no mutable
fixture build with the installation lane. They run serially within their
own package concurrently with the installation lane. The product copy is
stamped from the verified original package; every manifest input hash and
architecture is checked, and teardown is scoped to its own package path.
The runner joins both lanes before the control gates, even if one lane
fails. Each gate records its start offset, run time and cleanup.

In the selected run, COMPAT95 and Win16 native launch passed while the
product checks used a different stamped package. The setup lane overlapped
the WOW frontier check for about 61 s, based
on gate start and elapsed times. WOW frontier, Console-17 and Window-17
all passed (66.147 s, 44.248 s and 45.106 s respectively). All 597 units
passed, and the selected invocation took 335.150 s end to end. No
whole-Full time savings are claimed from this selected run.

## P5 independent control gates

The control lane now runs alongside setup and product. Control binds its
fixture executables to a separate stamped package. The original release
is independently checked against the cached images before and after the
run. Setup owns its staged guest copies and teardown; product and control
clean only their own runtime. All three lanes are joined even on failure.
Audio scenarios remain serial in the setup lane.

The existing CMD fixture entry now uses a CMake lock for each fixture
graph's configure-and-build operation. It serializes concurrent changes to
one cache without serializing different caches or guest execution. The
default unit gate still runs in full before any of these lanes.

All 597 units and ten selected integration gates passed in 302.962 s.
`Console-17` ran for 45.996 s while both setup and control were active.
Control passed its version rejection tests and real DOS4GW graphics while
the setup lane passed guest audio. The observed product and control
package IDs differed, and both derived from the same published inputs.
An unfiltered run is needed to measure the new critical path.

## Unfiltered P5 measurement

The [first reorganized Full](t492-s13-p5-full-verification.json) passed the same 30 gates as S12 in 935.253 s
end to end, with 597 passing unit executions and the same 13 published
image hashes. It saved 456.812 s (32.8%), leaving 335.253 s to reach the
600-second target. Preparation took 35.925 s, and the complete unit gate
took 126.034 s before the integration lanes began.

The setup lane ran from 170.802 s to 934.796 s. The product lane finished
at 338.680 s and the control lane at 395.551 s. The three audio gates
took 348.719 s serially in setup. Win31 standard and FATADD also require
the wave endpoint with the tested inputs, taking 179.046 s combined.
Win30 enhanced had no enabled Wave/MIDI driver in its test input. Its
108.136 s boot and the COMPAT95, LFN and WOW launch checks are candidates
for a separate lane once each package and fixture boundary is checked.

The Win31 desktop-audio profile spent 14.8 s configuring its freshly
allocated NASM fixture tree, before the guest launched. The registry
currently configures the full native fixture graph for this path-specific
build. Keep the same authored probes and prove byte equality when moving
their compile into a smaller producer. To overlap the full unit lane
with integration, the addon graph and the unit fixture branch must join
the same configure/build locking used by the integration fixture entry.

## P6 installation-bound test fixtures

The existing `win31-profile` CMD target now configures a NASM-only graph.
The profile and ordinary native fixture graph share one assembler output
rule. The profile target skips MSVC initialization and preserves its
existing reported output path contract. For the same installation path,
all 19 files were byte-identical to the previous native-graph outputs.
Cold configuration and generation took 0.7 s instead of 15.8 s for the
reference profile. In the targeted desktop run, profile configuration and
generation each completed in under a second.

The selected verification passed all 597 units and Win30 enhanced,
Win31 desktop-audio and Win95 desktop-audio. Their gate times were
97.714 s, 98.514 s and 144.298 s. The selected invocation took 627.325 s
overall. These results close the already-running preparation change.
The [coverage audit](t492-s13-integration-coverage.md) is the current
priority for subsequent work.
