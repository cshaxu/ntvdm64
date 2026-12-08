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
Thirty-three of 182 candidates have an initial caller and behavior disposition.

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
