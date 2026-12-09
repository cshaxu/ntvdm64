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
All 182 candidates have an initial caller and behavior disposition. The
[release coverage matrix](t492-s13-integration-coverage.md) tracks the
separate runtime evidence and remaining gaps.

For Full, retain representative contracts that require the published program,
an actual guest, a host facility, or a handoff between them. A single gate can
prove several such contracts if it records each outcome and completes guest
exit and cleanup. The enhanced Win31 and Win95 gates each start one guest.
They check desktop readiness, DOS fullscreen roundtrip, input after returning
to the window, and both audio formats. The Win95 gate also records the separate
driver and LFN outcomes.

Keep optical-media, alternate driver configurations, extended editor matrices
and repeated stress runs focused. Those runs answer additional questions that
the representative Full gate does not claim. Keep deterministic format and
option permutations in their owning unit suites. Keep the published export
ordinal check in Full because it reads the actual distributed DLL/EXE ABI,
and keep the controlled Console input batch because it exercises the host
translation and registration boundary.

`fatadd` covers both FATADD.SYS and FATADD.DLL. Its live DOS and Win95
cases verify guest device access against real host files. Missing-backend
and duplicate-driver cases use separate DOS boots, since CONFIG.SYS and
the resident driver establish that state at boot. The component unit test
owns the in-memory FAT and reset assertions. The native full contract also
checks actual host files and the rollback of failed scans.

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
| `mixed-batch/mixed_batch_search.bat` | Fixture input for real current-directory and PATH ordering, bare batch execution, PIF routing and missing-target continuation. Keep its journal assertions in the owning mixed-batch test. |
| `mixed-batch/mixed_batch_wow.bat` | Fixture input for Win16 startup followed by native continuation. The runner verifies the actual Mines window and final batch record. Retain as fixture input. |
| `multitask/scheduling-witness.cmd` | Host child publishes RUN, waits for an explicit GO and publishes END. Keep as stimulus for the native scheduling boundary and count the parent scenario once. |
| `multitask/verify-win31-profile-witness.mjs` | Focused live Win16 profile and DDE/Program Manager cases. The DDE branch verifies transaction counts and reads generated group files with GRP.EXE. Retain the cross-component witness, including the empty-profile control. |
| `multitask/verify-win31-setup-modes.mjs` | Real patched guest launch with mode and driver selections, installed-driver digest checks, keyboard dispatch and two distinct DOS VM IDs. Use the scheduling scenario as a coverage candidate, with runtime driver attribution evaluated separately from staging. |
| `multitask/verify-win95-guest-only.mjs` | Live DOSONLY rejection case observes the AMD64 image's DOS refusal path and checks that no native text worker appears. Keep focused as the negative counterpart to host launch. |
| `multitask/verify-win95-launch-matrix.mjs` | Patched guest launch with distinct scheduling, DOS reentry and restart modes. Preserve the distinct options and actual outcomes; compare each witness against the current Win95 desktop gate before counting overlap. |
| `multitask/windows-scheduling.mjs` | Shared live scheduling verifier for the profile and launch runners. Checks blocking or responsive frontend behavior during child execution, then checks actual child identity and return. Count the configured scenarios, not the helper. |
| `native-console/frontend-gui-boundary.cmd` | Native console-routing input for GUI wait, redirected output and returned status. Keep with its owning runner. |
| `native-console/frontend-segments.cmd` | Native console-routing input with structured BEFORE/INNER/AFTER identities and nested GUI waits. Retain the nested frontend-boundary case separately from the single GUI wait assertion. |
| `native-console/native_guest_output.bat` | Built guest fixture carrying the DOS interval and resume markers. Retain with the focused native guest output test. |
| `native-console/native-console-nested.cmd` | Native console-routing input for two nested Run16 launches with distinct exit codes, including redirected streams. Keep sequence and return-code checks as one scenario. |
| `ntsrv/service-fixture-cases.mjs` | Case registry for the focused service fixture runner. Keep one registry; it provides no runtime evidence on its own. |
| `ntsrv/verify-service-fixtures.mjs` | Focused service fixture runner with per-case output and actual exit checks. Preserve the unique contracts while comparing each with owner unit and Full RPC coverage. |
| `ntvdm64-386/assert-pointer-frames.mjs` | Standalone reader for observed frame dumps. Verifies an inverted cell persists across a later frame update. No tracked caller found; count a witness only if a live capture supplies the three distinct frames. |
| `ntvdm64-386/build-vm-identity.mjs` | Fixture-build wrapper used by Win31 and Win95 identity tests. Keep as shared preparation and attribute runtime results to those callers. |
| `ntvdm64-386/editor-fullscreen-probe.mjs` | Win95 editor helper checks real input, text and graphics transitions and a visible File menu. Preserve the focused editor witness and compare the mode-transition assertions with the desktop gate before sharing them. |
| `ntvdm64-386/verify-mouse-coordinates-guest.cjs` | Host-side fixture extracts mouse routines and links controlled CPU/IRQ providers. Treat as a unit diagnostic; compare its assertions with `relative_mouse_adapter_test.c` coverage before retiring the extractor. |
| `ntvdm64-386/verify-win31-editors.mjs` | Live editor menus, distinct guest VM IDs, optional saved bytes, DOSONLY refusal and normal Windows exit. Retain focused host/guest interaction and compare the shared desktop launch and shutdown with Full. |
| `ntvdm64-386/verify-win31-identity.mjs` | Live Win31 identity host, with separate reuse, retirement, failure, continuation, mapped-path and input controls. Use a representative paired identity scenario for driver coverage; retain distinct diagnostic controls without treating the whole option matrix as required at every run. |
| `ntvdm64-386/verify-win31-identity-receipts.mjs` | Reads actual guest records for continuation, keyboard delivery, video and mapped paths. Keep assertions with the caller; this is neither a separate launch nor a separate integration gate. |
| `ntvdm64-386/verify-win95-editors.mjs` | Live editor pair with optional frontend input, fullscreen changes and file read/write. Keep the real menu and saved-content evidence separate from the desktop-only result. |
| `ntvdm64-386/verify-win95-identity.mjs` | Live VxD signature, distinct VM generations and controlled reuse, rollback or native continuation. Use the paired identity witness to attribute actual driver behavior, with error controls focused. |
| `ntvdm64-386/vm-identity-receipts.mjs` | Shared VMID/VRUS decoder and verifiers for VM generations, callback counts, waits and stale-generation rejection. Keep under the two live identity runners. |
| `ntvdm64-386/win31-lifecycle-watch.mjs` | Drives observable service, worker and console loss in isolated Win31 sessions. Keep the guest/native pair as focused evidence when reviewing overlap with single-process retirement. |
| `private-drives/build-device-map-query.cmd` | Compiles the native device map control against compat. The guest-visible mapping tests own the integration verdict. Keep as focused provider support. |
| `private-drives/build-fat-addon.cmd` | Builds the actual DOS/Win95 multivolume workloads and missing-driver control used by Full FATADD. Retain as shared build input. |
| `private-drives/build-guest.cmd` | Generates DOS drive/path and worker-exit inputs for the DOS and Win31 runners. Retain as common fixture preparation. |
| `private-drives/build-guest-paths.cmd` | Builds the standalone compat guest-path fixture. Treat as component-level path evidence; actual guest search and I/O stay integration. |
| `private-drives/build-native-launch.cmd` | Creates native and DOS fixtures for launch, return and host path controls. Retain as inputs for the relevant private-drive scenarios. |
| `private-drives/build-native-pair.cmd` | Builds the host companion for Win31 two-VM private-drive testing. The VM pair runner owns state isolation and completion assertions. |
| `private-drives/build-nested-map.cmd` | Assembles the guest mapped-file stimulus. Preserve mapped read/write and missing-input assertions in the consuming identity case. |
| `private-drives/build-niddb-drives.cmd` | Builds a native drive-context fixture with the product BIOS object. Keep the deterministic state assertions in component coverage; live guest VM switching has its own test. |
| `private-drives/build-niddb-selector.cmd` | Builds the selector with controlled registration and clone functions. Treat as a component fixture, with actual VM/DOS transitions covered at runtime. |
| `private-drives/build-ordered-command.cmd` | Builds the native command witness consumed by the Win31 identity runner's ordered-command case. Keep as fixture input. |
| `private-drives/build-path-boundary.cmd` | Builds the optional native path probe for distinguishing host and guest path semantics. Keep as a focused comparison tool. |
| `private-drives/build-retire.cmd` | Builds the held native command and guest retirement driver. Keep as inputs to the real VM retirement case. |
| `private-drives/build-search-native.cmd` | Builds the native executable-search control. Keep as diagnostic support for the guest search tests, with no independent Full coverage credit. |
| `private-drives/build-setup-stage2.cmd` | Generates DOS version and Win95 graphical setup witnesses. Keep with the stage-two tests and attribute each addon only when actual behavior names it. |
| `private-drives/build-snapshot.cmd` | Optional read-only CPU and drive-table diagnostic for Win31 with the exact link map. Keep outside Full; it does not establish guest completion. |
| `private-drives/copy-win31-package.cmd` | Shared Win31/Win95 private-drive package preparation. Keep under the two runners; copying a DLL is not evidence of its use. |
| `private-drives/create-win31-profile.cmd` | Prepares PIF and startup files for the Win31 mapping cases. Keep as fixture setup; the live runner verifies the launch and mapping. |
| `private-drives/disable-setup-vxds.mjs` | Deterministic profile rewrite verified by `test/integration/setup/verify-disabled-vxd.mjs`. Keep as shared helper for stage-two removal controls, with driver behavior asserted by the live runner. |
| `private-drives/enable-instance.cmd` | Applies the INSIGNIA-on, MLTITASK-off profile for Win31 instance tests. Keep as fixture preparation and verify actual instance behavior in the consuming test. |
| `private-drives/observe-private-dos.mjs` | Launch and evidence helper for DOS, version, multivolume, worker-pair and setup scenarios. Keep one shared observer path and assign each verdict to its caller. |
| `private-drives/prepare-cancel.cmd` | Fixture setup for the private DOS cancellation control. Keep with the cancellation and cleanup outcome checks. |
| `private-drives/prepare-search-pif.cmd` | Configures the guest-relative program with a nonmatching working directory. Keep as input for the real DOS PIF search test. |
| `private-drives/prepare-vm-pair.cmd` | Installs role-specific VM witnesses and PIFs into the staged guest. Keep fixture ownership with the Win31 private-drive pair. |
| `private-drives/run-dos.mjs` | Live DOS mapping and file behavior, with separate search, cancellation and install-media controls. Select a mapped-workload representative and keep controls whose outcomes Full does not exercise. |
| `private-drives/run-dos-version.mjs` | Full COMPAT95 matrix with separately asserted positive, original and SETVER cases. Keep this actual DOS version provider witness. |
| `private-drives/run-multivol.mjs` | Full FATADD DOS workload with actual file I/O and missing/duplicate-provider outcomes. Keep the controls that distinguish driver behavior. |
| `private-drives/run-setup-stage2.mjs` | Live Windows setup and relaunch runner with selectable VxD controls. Candidate shared installation flow for addon verification; attribute each driver only when the result demonstrates its service or a positive/absent difference. |
| `private-drives/run-win31.mjs` | Focused actual mapped drive and VM-pair behavior in Win31 enhanced mode, plus a serial warning close control. Boot alone does not replace the file and per-VM receipts. |
| `private-drives/run-win95.mjs` | Full Win95 FATADD workload validating drive mapping and actual desktop behavior. Keep it distinct from the ordinary desktop launch until both outcomes are checked by one scenario. |
| `private-drives/run-worker-pair.mjs` | Focused two physical DOS workers with overlapping lifetimes, independent release, mapped results and cleanup. Keep as counterpart to two VMs inside one worker. |
| `private-drives/verify-mouse-click-order.mjs` | Actual Win95 Calculator click/held-release regression with host input and visible guest output. Reuse a desktop session as a coverage candidate; preserve input and result checks. |
| `win-path/verify-relocation.mjs` | Most subcases are deterministic file transformations. Real copied-install apply/undo and package workflows can witness consumed tooling, provided the relevant archive, link or hive outcome is observed independently. |
| `win101-mouse/win101_repeat.bat` | Guest stimulus for repeated early Windows startup and real-mode DOS return. Keep under the mouse runner; repetition is not a separate gate. |
| `win101-mouse/win101_return.bat` | Guest stimulus recording return to DOS after early Windows. Keep exit handling tied to the mouse/desktop witness. |
| `wow-performance/build.cmd` | Builds the retained WOW window performance diagnostic. Keep as focused diagnostic preparation; it is not a Full functional entry. |
| `wow-performance/verify.mjs` | Measures a real WOW window timeline for investigation. Keep outside Full duration sampling and preserve the functional desktop gates independently. |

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

## P7 live NTMON and NTVDMD

All 182 DIR candidates now have a documented caller and disposition.
The shipped NTMON Console and NTVDMD live debug cases enter Full through
their existing focused verifiers. The monitor's Window input check remains
available through the same verifier. The test runner keeps the host tool
environment for preparation and confines the guest runtime to a private
desktop and owned physical package stage.

The first selected run passed the units and stopped during monitor staging
because CMD could not find Node. The corrected selected run passed all 597
units and both new gates on the unchanged 13-image official package. NTMON
rendered the real WIN64 Console tree, consumed ESC and exited 0. NTVDMD
loaded in the worker, reported the debug event, preserved the register and
memory query round trips and matched the termination callback. Both stages
retired normally. The selected run took 221.020 s including preparation and
cleanup. Its monitor and debugger gates took 10.811 s and 22.156 s.
Local receipts are in `build/t492-s13-p7-coverage-r2`. Unfiltered Full is
still pending for the updated gate set.

## P8 DOS install drivers and local redirector

The standard Full entry now runs `dos-install-drivers` and
`dos-redirector-netapi`. The selected run passed all 597 units and both new
gates using the official release as the source. The four real DOS driver
profiles exercised SFT phase 6 and missing-provider phase 1, three KRNLEXEC
EXECs and failed-EXEC propagation, and the expected no-KRNLEXEC exit 1.
The redirector verifier reached `NETAPI-OK` from the local guest DOS request,
then verified no surviving package users and an unchanged staged inventory.
No network destination or account data was collected. The gates took
59.646 s and 34.622 s. Local receipts are in `build/t492-s13-p8-coverage`.
This was a selected run. An unfiltered run still needs to verify the new
gates together with the rest of Full.

## P9 shared Win95 desktop driver witnesses

The authored Windows fixture queries the released RMM, IOS and PDB adapter
diagnostics after the existing Win95 desktop workload and before exit. On
one guest startup, the selected run observed each RMM query once, one IOS
TSR-table publication with intact canaries and PDB readiness 63, zero
faults and 11133 PSP calls. The same session passed fullscreen roundtrip,
both MCI/endpoint audio witnesses and the accepted Win95 exit-one cleanup
boundary. All 597 units passed. The combined desktop gate took 127.641 s.
Local evidence is in `build/t492-s13-p9-coverage`. The final PSP activity
assertion is included in the joint P9/P10 retest.

## P10 shared native hook validation

The existing mixed DOS batch fixture directly checks the loaded hook via
`GetModuleHandleW` in native child processes. One focused COMMAND/Console
run verified two 32-bit and three 64-bit invocations, including nested
return, DOS continuation and exact expected stdout/stderr and journal
records. The case body took 6.379 s. Local evidence is in
`build/t492-s13-p10-hook-witness`. The same representative scenario is
selected through the standard Full entry as `mixed-batch-hooks`. The
larger mixed-batch matrix remains available for focused verification.

The joint standard-entry run passed all 597 units, `mixed-batch-hooks`
(44.166 s) and `win95-desktop-audio` (135.453 s) on the same released image
set. The final Win95 fixture recorded 10545 PSP calls and passed the
positive-use assertion. The selected run preserved the release and retired
its test copies. Receipts are in `build/t492-s13-p9-p10-coverage`.

## P11 shared DOS device witnesses

One authored DOS fixture probes gameport 201h and invokes the original
MSCDEX drive enumeration. The first focused gameport run returned from I/O
but Windows `tasklist` did not report the x86 module. The read-only module
snapshot matches the isolated worker image and each module's full staged
path. The focused dual-device run returned FF and zero optical drives,
verified both loaded DLLs in that same live worker and returned zero after
the observer released the fixture. The host had no CD-ROM-class drive.
Physical joystick input and optical-media transactions are outside this
case. Local evidence is in `build/t492-s13-p11-devices`. The standard
`dos-vdd-devices` selected run passed all 597 unit tests and the two-device
scenario in 34.556 s after unit verification, using the same 13-image
released source package. Its receipts are in `build/t492-s13-p11-coverage`.

## Focused installation media and tool consumers

The released CAB tool and Win95 setup scripts passed on a copied qualified
media set. All 1968 extracted member checks passed, with only MINI1.CAB,
PRECOPY1.CAB, PRECOPY2.CAB and WIN95_10.CAB changed. Rejected damaged backup
and current media controls left the other cabinets unchanged. Unapply
restored the 45 original files byte-for-byte and preserved the unrelated
PATCH entry. The compact receipt is `build/t492-s13-cab-media/result.json`.

The release tools also passed the existing `win-path/verify-relocation.mjs`
link, ini and multisz cases. WINPATH consumed LNK creation output, a copied
Win31 MAIN.GRP edited by GRP, and a REG-produced hive using a real Win95
SYSTEM.DAT source. Per-format output, preserved fields, path boundaries and
the applicable undo checks passed. Evidence is under `build/t492-s13-link`,
`build/t492-s13-grp` and `build/t492-s13-reg`. The release SZDD executable
passed the six MS `expand.exe` readbacks and overwrite/missing input
controls of the existing addon suite in `build/t492-s13-szdd-consumer`.

## Focused scheduling and early Windows addon evidence

The release Win95 native scheduling comparison passed with MLTITASK off
and on. The held native child matched host CMD before and after release in
both runs. The guest heartbeat stayed at 128 bytes during the disabled
case and resumed afterward. It grew from 400 to 1098 bytes while the
enabled case was held. Both profiles observed actual guest mouse movement,
press and release with the released MOUSE.DRV and used the documented
Win95 exit-one boundary. Receipts are in `build/t492-s13-scheduling-mouse`.

The supported PEHOOK16 publish artifact still has SHA-256
`D2FD2F7E1EE892B14F9D7FD3C910EBA180D7F13CDECD8AE943066550F9CA403A`.
[T493 S1](t493-s1-win101-launch.md#reuse-of-the-runtime-commandcom) verified
that addon on both early Windows versions, with a real native process and
responsive guest Executive File menus. This retained evidence has a
different host-package scope from the S13 Full run.

## P12 Win95 LFN and mouse instance coverage

The first LFN witness ran on Win95 (version DWORD C0000004), and device
open failed with error 2. The prepared desktop runner called the PIF
directly and omitted the host PATCH PATH entry supplied by the production
Win95 launcher. With the matching environment, `win95-desktop-audio`
passed WAV, MIDI, fullscreen roundtrip and return, RMM/IOS/PDB diagnostics,
the DOS mouse instance and callback, and the native Win95 long-file
write/read using LFNCMP95. One LFN request and one success were reported;
the test independently verified the exact host filename and eight bytes.
All 597 units passed. The Win95 gate took 151.123 s in `build/p12-final`.

The relocation group in that selected run failed on the legacy PIF field
size because the instrumented installation shared its evidence path.
It now stages in a short owned directory and writes receipts only under
the requested evidence root. The same INI/GRP/PIF case passed in a
deliberately long evidence directory. The combined group also passed in
the unfiltered run.

## Full scheduling measurement

The P5 Full run took 935.253 s. The sequential setup work was on the
critical path: the three host endpoint audio gates alone took 348.8 s, and
Win30, Win31 standard, COMPAT95, FATADD, LFN and the two WOW workloads
ran in series with them. The test runner now keeps the endpoint gates
serialized with each other and overlaps them with the independent desktop,
storage and WOW workloads. The control cases which already create physical
runtime copies run outside the shared-control-package sequence. All test
assertions and the initial unit requirement are preserved. The first
unfiltered measurement of this arrangement is `build/s13-full-p12`.
It passed all 37 gates, including 597 unit executions, in 595.810 seconds
from preparation through cleanup. Unit execution took 127.436 seconds
and runner preparation took 36.666 seconds. The elapsed time was 796.255
seconds below the S12 reference and 4.190 seconds below the target.

The S12 and P5 unfiltered receipts have the same 30 named gates.
Desktop-ready, the two DOS fullscreen transitions, return input and ordinary
shutdown remain asserted in the corresponding enhanced Windows audio
sessions. Driver-focused variants retain their own receipts for different
profiles. The issued unfiltered measurement uses the same 13 production
SHA-256 values confirmed independently at `assets/release`,
`O:/WINNT/SYSTEM32` and the immutable test source.

The 37 gates include all 30 S12 gate names plus the native monitor, live
NTVDMD, DOS install drivers, DOS redirector, DOS VDD devices, patch relocation
and mixed-batch hook witnesses. Shared Win95 and Win3.1 sessions retain
separate assertions so an addon or frontend failure remains identifiable
even when the guest startup is shared.

## Full timing repeat

After the cached full build, both publication locations and the isolated
source matched the existing 13-image package. The build reproduced the
same raw worker digest and the same twelve direct inputs as S12. The
unfiltered repeat passed every gate in 612.433 seconds. Its desktop and
storage lane reached the two WOW gates at 553.900 seconds. The last
WOW gate finished at 612.002 seconds, while the serialized endpoint lane
finished at 592.887 seconds.

P13 schedules both independently staged WOW tests with the control
workloads, alongside the desktop, storage and audio work. The x86 guest
fixture and x64 service-version fixture build in separate caches and can
overlap before input staging. The runner awaits both builds before
validating their outputs. The change retains all 37 gates, the unit gate
before integration, unchanged test inputs and serialized audio sampling.

P13 passed the same 37 gates in 611.245 seconds. WOW native launch and SOL
finished at 464.070 and 492.774 seconds. The initial fixture preparation
took 28.068 seconds. The endpoint sequence became the critical path,
with Win95 desktop and audio finishing at 610.622 seconds.

P14 overlaps the existing Win16 multimedia timer probe and DOS audio
inside their current gate. The timer fixture verifies callbacks and
cancellation in an isolated WOW session and produces no audio. Real
endpoint observers still run serially. Both branches retain independent
assertions and evidence, and the gate awaits both branches.

P14 passed again in 634.746 seconds. The DOS audio and WOW timer gate
took 122.884 seconds, but the unit checkpoint grew from 141.104 to
168.443 seconds. The addon lane accounted for 42.365 seconds and uses
the independent addon and LFNCMP95 fixture caches.

P15 runs that addon lane alongside the two host fixture lanes. The host
fixture lanes remain serial because they share several build graphs.
The checkpoint waits for both branches, preserves stable result order,
and requires every existing unit execution before integration starts.

The [final unfiltered run](t492-s13-final-verification.json) passed all
37 gates in 548.842 seconds, including preparation and cleanup. It ran the
same 597 units, with the unit gate taking 112.340 seconds. Compared to
S12, the total improved by 843.223 seconds and retained all 30 original
gate names. The source package and both publication locations matched all
13 manifest image digests. The full build reproduced the accepted inputs
without needing to overwrite the identical published package.
