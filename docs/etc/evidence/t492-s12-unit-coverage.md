# T492 S12 production component unit coverage

S12 implements the architecture requirement that each production owner
covers its own deterministic public contracts, input boundaries, failure
results and resource lifetime. The integration audit, runtime-only witnesses
and Full wall-clock target are scheduled in [S13](../operations/t492-follow-on-plan.md#s13-finish-integration-test-restructuring-and-full-timing).

## Source component inventory

Directory order is fixed from the tracked source tree. Counts are individual
executions in the latest default checkpoint, including architecture variants.
The assertions record the selected deterministic contracts by owner. The
runner, provider and integration boundaries in the sections below define
the scope of each result.

| Source owner | Runs | Representative assertion or applicability |
| --- | ---: | --- |
| addon | 27 | All fourteen driver/module images and all nine native utilities have default witnesses. See driver ledger. |
| common | 9 | Native hook packet, native launch codec on both architectures, VDM/RPC protocol, front end and worker controls. |
| compat | 151 | VM ingress and wake, DOS path and command preparation, host memory and input adapters. |
| frontend-base | 4 | Channel handling; service admission, release, park and final-close contracts on x86 and x64. |
| lib-nxvm | 60 | Frame exchange, input delivery, timing, hotkeys and window backend. |
| lib-softpc | 2 | PCM data and reset, event modes, wait ordering, task cancellation and resource ownership. Actual audio output remains a runtime witness. |
| lib-win32 | 49 | File and process identity, pipe transfer, launch attributes and command line. |
| mvdm-guest | external | Original guest files. Source ABI and externally exercised boundaries are mapped below. |
| mvdm-host | 149 | CCPU, WOW/DEM, BIOS, VDD provider and debugger segment-event contracts. |
| non-mvdm | 18 | DDE, capture, user, network and RTL components. |
| ntcon-exe | 12 | Window input, pointer contracts, session arguments and console video. |
| nthook-dll | 2 | Classification and deterministic attach, detach, startup failure and passive helper admission. Runtime launch behavior remains in integration. |
| ntmon-exe | 4 | Trace formatting, layout and selection. |
| ntsrv-exe | 10 | Reservation, idle policy, command connection cleanup and observation. |
| ntvdm-exe | 35 | Worker command, VM executor and Windows error/exit handoff. |
| ntvdmd-dll | provider | Original debugger segment notifications now have a default provider unit under `mvdm-host/dbgdll`. The existing live VDD check exercises DLL loading and debugger notification. |
| ntvwm-exe | 9 | Native join, carrier order, command ownership and close events. |
| run16-exe | 4 | Binary admission, launch options, and broker startup, timeout and cleanup under controlled replies. |
| vdmredir-dll | 1 | DLL entry; original redirector provider checks belong to `mvdm-host`. |
| vjoy-dll | provider | Build-only target composes the VJOY provider already exercised by `vjoy-gameport`. Retain live loader/device evidence for S13. |
| worker-base | 8 | Input monitor, task observation, shutdown and I/O channel acquisition and release on x86 and x64. |
| wow32-dll | 7 | Window control and task completion decisions, entry ABI and callback frame. |

The untracked `src/tools` directory is outside the tracked-source census.
There are 22 tracked owners. The default gate requires passing direct cases
for 19 and the specific x86 implementation witnesses for the two DLL package
owners. Original `mvdm-guest` is recorded as external. The separate test
support registry does not count toward production component coverage.

### Original guest boundary

`mvdm-guest` has no recompiled production unit target. The original input
and runtime contracts have different evidence. These mappings identify
existing checks and do not claim a new guest run for this S12 checkpoint.

| Boundary | Existing evidence and scope |
| --- | --- |
| Shipped guest media identity | `guest-media` checks the staged package against the pinned manifest and XP package receipts in product verification. |
| DOS kernel to DEM | The focused `verify-dem-source-contracts.mjs` checks the original slow-I/O fallback and shared SFT layout. `verify-dem-fcb-guest.mjs` and `verify-dos-guest-state.mjs` exercise real DOS-side operations, results and cleanup. |
| DOS memory services | Focused `verify-xms-block-guest.mjs` uses real guest API probes and distinguishes successful copy from failure without returning to guest. |
| Guest namespace | `guest-lfn` uses actual DOS programs and independent directories across concurrent guest sessions in Full. |
| DOS and Win16 launch, return and video | `verify-guest-desktop-startup.mjs` in Full checks a guest handshake, actual window and DOS fullscreen round trip in the supported modes. `verify-win16-guest-contracts.mjs` checks selected Win16 call/callback sequences in its focused runner. |

## Addon drivers and modules

The release lists 14 guest or VDD images and nine native utility images.
The default suite exercises all nine tools at their CLI boundaries using
fresh owned inputs. REG covers SHCC shared-string editing and synthetic
CREG navigation, pagination, value editing and transaction rejection.

| Image | Default status | Unit contract to verify |
| --- | --- | --- |
| FATADD.DLL | Registered | Provider enumeration, memory-backed I/O, reset and release. |
| FATADD.SYS | Registered | Unsupported request, duplicate refusal, register preservation and initialization when VDD registration fails. |
| INSIGNIA.386 | Registered | Qualified mouse query, valid VM registration, out-of-range VM refusal and one retirement. |
| KRNLEXEC.SYS | Registered | Kernel NE classification and six corrupt or incompatible input variants. Keep media-backed EXEC unwind and return-target comparisons as focused checks. |
| MLTITASK.386 | Registered | Request admission, generation matching, semaphore signal, duplicate wait refusal, wake and retirement cleanup, and notification status with controlled services. |
| MOUSE.DRV | Registered | Real/protected-mode callback conversion, reentry, previous callback owner and cleanup. |
| PEHOOK16.EXE | Registered | DOS, NE and native executable classification, native launch parameter construction, invalid image and long-path refusal, and launch failure propagation. |
| SFTCON.SYS | Registered | Unsupported request, duplicate refusal, register preservation and initialization of an existing CON SFT. |
| COMPAT95.SYS | Registered | Device initialization, chains, flags and return behavior using bounded DOS services. |
| IOSCMP95.386 | Registered | IOS call sequencing, fallback and register preservation using controlled services. |
| LFNCMP95.386 | Registered | Request ABI and field conversion, INT 21 routing by operation/flags/handle, unchanged chaining and recursive-owner refusal with extended error. |
| LFNCMP95.DLL | Registered | Open/create/truncate, Unicode path and data, sharing and handle inheritance, DOS handle transfer, error propagation and leak-free allocation failure. The default fixture also checks namespace, search and DOS timestamps. Actual DLL loading remains targeted. |
| PDBCMP95.386 | Registered | PSP hook chains and preserves flags and updates readiness/fault evidence. Keep the original VMM32 layout and per-VM service comparisons focused. |
| RMMCMP95.386 | Registered | Recognized caller, chaining, VM ownership, one-shot pairing and untouched caller code using synthetic relocation operands. |

All 14 images now have default unit assertions. The machine runner requires
a pinned Unicorn archive. The separately retained RMM, PDB and KRNLEXEC
media comparisons use pinned guest inputs. These focused comparisons cover
original layouts and services outside the synthetic fixture boundary.
Count behavioral assertions against the actual implementation. File
presence, manifest matching and desktop startup do not satisfy this ledger.

## P1 scope and verification

P1 adds one addon lane to the shared checkpoint used by both delivery
modes. It reuses the existing standalone test assertions, builds test inputs
from the current checkout, and records executable identity per group. It
adds a synthetic GRP file and WINPATH discover fixture and reuses the pure
LFNCMP95 invalid-request checks. The LFNCMP95 full DLL/filesystem contract
retains those same checks as part of its existing targeted run.

LNK's default assertion verifies rejection past its 1 MiB limit and exact
input preservation. Its previously existing 4 GiB sparse-file scenario is
still available in the focused entry, where one run timed out in this batch.
CAB's oversized negative input is allocated sparsely. No product sources,
release image or original guest files were changed.

Final P1 checkpoint: 571 passed, including 10 new groups. Elapsed 148.008 s
with 0.601 s preparation, 91.508 s cached builds and 55.086 s execution.
The addon lane used 25.449 s. The 97 cases outside this default selection
are recorded in `build/t492-s12/units-p1-final/checkpoint.json`. S12 stays
active until the ledger's remaining obligations are covered.

## P2 bounded instruction units

COMPAT95 and IOSCMP95 now run from the default checkpoint using their
existing instruction fixtures. The test consumes current-build inputs and
the project's already pinned Unicorn 2.1.4 SDK. Its test-only offline cache
and digest requirements are documented in the
[machine fixture guide](../../../test/integration/support/win95-machine/README.md).
The three media-dependent machine cases stay outside this admission.

Standalone addon lane: 12 groups passed in 29.050 s. Complete default
checkpoint: 573 passed in 131.012 s, with 0.454 s preparation, 80.006 s
cached builds and 49.944 s execution. The addon lane took 28.709 s.
The detailed receipt is `build/t492-s12/units-p2-final/checkpoint.json`.

## P3 mouse driver instruction units

The same default instruction fixture now runs the four existing mock mouse
payloads using current `mouse.asm` and controlled DOS vector services.
Their exact output witnesses distinguish the real-mode, reflector, reentry,
and previous-owner scenarios. The existing guest runs retain responsibility
for actual Windows loader and desktop behavior.

Complete default checkpoint: 577 passed in 128.449 s, with 0.450 s
preparation, 80.087 s cached builds and 47.271 s execution. The addon lane
took 32.236 s. The receipt is `build/t492-s12/units-p3-final/checkpoint.json`.

## P4 DOS device request units

The shared fixture executes the strategy and interrupt entries from the
built FATADD.SYS and SFTCON.SYS headers with controlled services. It proves
request status, returned resident extent, register and flag preservation,
no side effects on unsupported or duplicate requests, and each driver's
distinct successful startup. FATADD must still install its guest routing if
the host provider fails to load. SFTCON must mark the existing CON entry and
leave the adjacent entry intact.

Complete default checkpoint: 579 passed in 135.557 s, with 0.489 s
preparation, 85.126 s cached builds and 49.293 s execution. The addon lane
took 34.515 s. The receipt is `build/t492-s12/units-p4-final/checkpoint.json`.

## P5 remaining addon images

PEHOOK16, INSIGNIA, MLTITASK, LFNCMP95 VxD, RMMCMP95, PDBCMP95 and
KRNLEXEC enter the default registry. Test-side NASM wrappers reuse the
production code directly and provide entry offsets. Native fixture doubles
provide only the required DOS, VMM or host service responses. The default
cases require no installed guest copies or private desktop.

Complete default checkpoint: 586 passed in 123.750 s, with 0.473 s
preparation, 76.662 s cached builds and 45.986 s execution. The receipt is
`build/t492-s12/units-p5-final/checkpoint.json`.

## P6 debugger provider

The x86 segment-notice unit links the original object assembled into
NTVDMD.DLL. Its synchronous sink checks that debugging-disabled and unknown
events are ignored and that load, move and free notifications carry their
proper context, selectors, segment index, length and path.

Source review found that the original module-name copy limit in
`src/mvdm-host/dbgdll/segment.c` uses a constant larger than the destination
member in the SDK `SEGMENT_NOTE`. Record that bound mismatch separately
for a mirror-approved fix. P6 uses valid module-name inputs and tests the
independent bounded file-name field.

Complete default checkpoint: 587 passed in 123.633 s, with 0.433 s
preparation, 78.482 s cached builds and 44.090 s execution. The receipt is
`build/t492-s12/units-p6-final/checkpoint.json`.

## P7 NTHook entry unit

The x86 fixture compiles the production entry with controlled process and
context providers. It covers detach, context-read failure, unsupported
mode, attach failure and success, both supported system helper paths, and
refusal of mismatched helper module or entry spelling. No actual helper
process or real DLL load is needed to verify those local decisions.

Complete default checkpoint: 588 passed in 122.592 s, with 0.440 s
preparation, 76.181 s cached builds and 45.348 s execution. The receipt is
`build/t492-s12/units-p7-final/checkpoint.json`.

## P8 PEHOOK16 request assembly

The existing PEHOOK16 unit now verifies the resolved target in the DOS
command tail and the launcher parameter block. It also requires a failed
launch to return failure and an overlength translated path to make no
launch request. The fixture validates the request at the controlled DOS
boundary.

The existing original guest DEM source contract check also passed the
CPU40 dispatch and VDD/SFT lifecycle checks. It remains structural
evidence adjacent to the relevant behavioral provider tests.

Complete default checkpoint: 588 passed in 129.393 s, with 0.471 s
preparation, 83.476 s cached builds and 44.777 s execution. The receipt is
`build/t492-s12/units-p8-final/checkpoint.json`.

## P9 SoftPC synchronization and addon receipt verification

The SoftPC sync unit links the pinned production library. It exercises
invalid inputs, automatic and manual reset, competing wait indices, explicit
reset, cancellation priority, join and teardown. It requires no audio
device, private desktop or guest.

The default checkpoint joins actual passed unit receipts against the addon
release manifest. The FATADD provider receipt comes from the host-object
lane. Every other addon receipt carries its image names. A future image
without a matching passed unit causes the checkpoint to fail and records the
missing name.

Complete default checkpoint: 589 passed in 158.025 s, with 0.481 s
preparation, 109.112 s cached builds and 47.774 s execution. All 23 declared
addon images have passed witnesses. The detailed receipt, including image
names and test cases, is `build/t492-s12/units-p9-final/checkpoint.json`.

## P10 REG CREG and LFNCMP95 open contracts

The synthetic CREG hive covers both text and binary values with a checksummed
block, pagination, expansion into free space, unrelated-data preservation
and stale transaction refusal. The LFNCMP95 default and targeted fixtures
share the open contract. The default runs in an owned directory with the
real filesystem and controlled DOS handle providers.

The complete default checkpoint passed 590 runs in 122.184 s, with
0.454 s preparation, 77.786 s cached builds and 43.319 s execution. All
23 addon witnesses passed. See `build/t492-s12/units-p10-final/checkpoint.json`.

## P11 driver routing and lifecycle

The LFNCMP95 VxD fixture enters the real protected-mode interrupt handler.
Its 13 cases verify which calls reach the driver, which reach the previous
handler unchanged, and whether recursive refusal publishes both the carry
status and the owning thread's extended error.

The MLTITASK fixture verifies that a duplicate wait never calls the service,
that each accepted wait clears its waiting flag, and that retirement during
the wait returns refusal. It also verifies notification failure and successful
status-field transfer. Scheduler timing and actual interrupt delivery remain
runtime checks.

The complete default checkpoint passed 590 runs in 126.147 s, with
0.458 s preparation, 78.206 s cached builds and 46.846 s execution. All
23 addon witnesses passed. See `build/t492-s12/units-p11-final/checkpoint.json`.

## P12 common launch packet codec

The common-owned unit runs the production encoder and decoder directly on
x86 and x64. It checks command quoting and field order, environment bytes
and the double-NUL empty form, serialized handle values and console flags,
plus truncated packet and invalid launch refusals. Source review confirmed
that the existing NTVWM runtime case checks a different boundary, namely
the worker's ownership and disposition of a received request.

LFNCMP95's separate DLL-loading and filesystem contract also passed after
the P10 open-contract consolidation, including namespace and search.

The complete default checkpoint passed 592 runs in 175.227 s, with
0.494 s preparation, 121.683 s cached builds and 52.370 s execution. The
changed fixture graph reconfigured in this run. Both codec architectures
and all 23 addon witnesses passed. See `build/t492-s12/units-p12-final/checkpoint.json`.

## P13 worker I/O channel and LFNCMP95 namespace

The worker-base fixture compiles the production connection code for x86 and
x64 with controlled service replies and real owned event handles. It verifies
acquire refusal, frontend wait failure, successful transfer, duplicate open
refusal, release refusal with ownership intact and local close before the
final acknowledgment, including acknowledgment failure.

The default LFNCMP95 VDD fixture now also exercises DOS aliases, directory
and attribute requests, search lifecycle, timestamp conversion and cleanup.
The targeted test against the built DLL and the unit use the same namespace
assertions. The targeted DLL registration and dispatch test passed.

The complete default checkpoint passed 594 runs in 175.213 s, with
0.567 s preparation, 112.848 s cached builds and 60.974 s execution. All
23 addon images had passing default witnesses. See
`build/t492-s12/units-p13-final-b/checkpoint.json`.

## P14 frontend service admission and retirement

The existing frontend service fixture now checks rejected configuration and
cleared output, re-arming a retirement request after PARK, and faulting once
on an invalid retirement action while waiting for authoritative final close.
It exercises the production service pump with sequenced local events and
adds no executable or desktop session to the default gate.

The complete default checkpoint passed 594 runs in 182.075 s, with
0.389 s preparation, 129.270 s cached builds and 51.771 s execution. The
service cases passed on x86 (0.287 s) and x64 (0.225 s). All 23 released
addon images retained passing default witnesses. See
`build/t492-s12/units-p14-final/checkpoint.json`.

## P15 component coverage gate

The default checkpoint enumerates tracked `src` owners from the Git index
and reports each as direct, provider-owned, or original guest. It requires
passing native executions for direct owners and the debugger segment and
VJOY gameport witnesses for their respective DLL packages. It rejects cases
with unrecognized owners. Test-support runs and unrelated provider cases
cannot satisfy production coverage. The existing per-image addon checks
still apply. Both targeted and Full verification use this checkpoint.

This gate detects missing owners or provider witnesses. The individual
assertions and the contract ledger establish what behavior they cover.

The default suite passed 596 runs in 133.562 s, with 80.448 s cached
builds, 51.930 s test execution and 0.469 s preparation. The two new runs
exercise the gate and do not change the production case count. The report
has 19 direct owners, two provider owners, one external guest, 23 covered
addon images and no missing or unrecognized owners. See
`build/t492-s12/units-p15-final/checkpoint.json`.

## P16 Run16 broker startup

The previously unregistered launcher fixture now runs in the default
x86 host-object lane. The existing bootstrap function is exercised with
controlled service replies, clock, child state and handle boundaries.
Added checks cover create failure, wait failure, zero-status child exit,
duplicate endpoint preserving the initial connection error, and exact
handle ownership and retry bounds. Real RPC and product process startup
remain separate integration contracts.

The production fixture passed 273 assertions. The default checkpoint
passed 597 runs in 176.210 s, with 119.771 s cached builds, 55.073 s
execution and 0.623 s preparation. The launcher bootstrap entry took
0.193 s on x86. The 22-component inventory and all 23 addon witnesses
passed. See `build/t492-s12/units-p16-final/checkpoint.json`.

## S12 acceptance

One unfiltered Full run passed all 30 gates in 1,392.065 s. The default
unit gate exercised the same 597 cases as P16. It took 136.492 s end to
end, including 83.876 s cached builds, 50.938 s execution and 0.871 s
preparation. There were 19 direct production owners, two provider-owned
DLL packages, one preserved original guest, and 23 addon image witnesses.
The unit runner's exclusions remain classified separately as integration,
reference, diagnostic or compile-only work.

The x86/x64 cached product build completed. The 13 images and manifest in
both publication locations match the release package used in Full. Twelve
fresh input hashes match the release inputs exactly. The rebuilt worker,
stamped with the existing package identifier in a temporary copy, differs
from its published peer only at the PE COFF and debug timestamps. The
release was retained byte-for-byte. The qualified range changes no `src`
or `assets` files, including original guest files and binaries. The
[durable acceptance receipt](t492-s12-final-verification.json) supersedes
the disposable output paths above. Integration redesign and the 600-second
target remain in S13.
