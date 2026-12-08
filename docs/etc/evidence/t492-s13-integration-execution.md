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
Sixty of 182 candidates have an initial caller and behavior disposition.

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
