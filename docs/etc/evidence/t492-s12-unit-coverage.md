# T492 S12 production component unit coverage

S12 implements the architecture requirement that each production owner
covers its own deterministic public contracts, input boundaries, failure
results and resource lifetime. The integration audit, runtime-only witnesses
and Full wall-clock target are scheduled in [S13](../operations/t492-follow-on-plan.md#s13-finish-integration-test-restructuring-and-full-timing).

## Source component inventory

Directory order is fixed from the tracked source tree. Counts are individual
executions in the P1 default checkpoint, including architecture variants.
The representative assertions locate real existing coverage. Contract
completeness still requires review within every row.

| Source owner | Runs | Representative assertion or applicability |
| --- | ---: | --- |
| addon | 19 | Seven driver images and the nine native utilities. See driver ledger. |
| common | 7 | Native hook packet, VDM/RPC protocol, front end and worker controls. |
| compat | 151 | VM ingress and wake, DOS path and command preparation, host memory and input adapters. |
| frontend-base | 4 | Channel handling and front end service. |
| lib-nxvm | 60 | Frame exchange, input delivery, timing, hotkeys and window backend. |
| lib-softpc | 1 | PCM stream. Audit the remaining wrapper contracts for untested behavior. |
| lib-win32 | 49 | File and process identity, pipe transfer, launch attributes and command line. |
| mvdm-guest | external | Original guest files. Map owned deterministic ABI assertions to host fixtures; preserve integration execution of original images. |
| mvdm-host | 148 | CCPU, WOW/DEM, BIOS and VDD provider behavior, including the VJOY gameport. Audit debugger providers separately. |
| non-mvdm | 18 | DDE, capture, user, network and RTL components. |
| ntcon-exe | 12 | Window input, pointer contracts, session arguments and console video. |
| nthook-dll | 1 | Classification. Audit deterministic hook entry decisions and result handling. |
| ntmon-exe | 4 | Trace formatting, layout and selection. |
| ntsrv-exe | 10 | Reservation, idle policy, command connection cleanup and observation. |
| ntvdm-exe | 35 | Worker command, VM executor and Windows error/exit handoff. |
| ntvdmd-dll | provider | This directory composes six original debugger units under `mvdm-host/dbgdll`. Check bounded debugger provider coverage there and export/wiring checks at the DLL boundary. |
| ntvwm-exe | 9 | Native join, carrier order, command ownership and close events. |
| run16-exe | 3 | Binary admission and launch options. |
| vdmredir-dll | 1 | DLL entry; original redirector provider checks belong to `mvdm-host`. |
| vjoy-dll | provider | Build-only target composes the VJOY provider already exercised by `vjoy-gameport`. Retain live loader/device evidence for S13. |
| worker-base | 6 | Input monitor, task observation and shutdown. |
| wow32-dll | 7 | Window control and task completion decisions, entry ABI and callback frame. |

The untracked `src/tools` directory is outside the tracked-source census.
There are 22 tracked owners, 19 with direct registered execution rows and
three with runtime/provider applicability to verify. The separate test support
registry runs 34 executions.

## Addon drivers and modules

The release lists 14 guest or VDD images and nine native utility images.
The default suite exercises all nine tools at their CLI boundaries using
fresh owned inputs. REG's initial default scope is shared-string structure
and update behavior; the other layouts still require a default unit audit.

| Image | Default status | Unit contract to verify |
| --- | --- | --- |
| FATADD.DLL | Registered | Provider enumeration, memory-backed I/O, reset and release. |
| FATADD.SYS | Registered | Unsupported request, duplicate refusal, register preservation and initialization when VDD registration fails. |
| INSIGNIA.386 | Gap | VM-bound mouse callback registration, replacement and release. |
| KRNLEXEC.SYS | Focused only | EXEC classification, vector ownership and error unwind with bounded DOS service inputs. |
| MLTITASK.386 | Gap | Request admission, token state and cancel semantics with controlled services. |
| MOUSE.DRV | Registered | Real/protected-mode callback conversion, reentry, previous callback owner and cleanup. |
| PEHOOK16.EXE | Gap | Argument processing and host launch request construction. |
| SFTCON.SYS | Registered | Unsupported request, duplicate refusal, register preservation and initialization of an existing CON SFT. |
| COMPAT95.SYS | Registered | Device initialization, chains, flags and return behavior using bounded DOS services. |
| IOSCMP95.386 | Registered | IOS call sequencing, fallback and register preservation using controlled services. |
| LFNCMP95.386 | Gap | INT 21 decisions and rejected/forwarded LFN requests. |
| LFNCMP95.DLL | Registered | Malformed request boundaries and refusal before any file operation. Add normal translation and modeled Win32/JFT error mapping. |
| PDBCMP95.386 | Focused only | PDB/PSP selection, per-VM ownership and error behavior. |
| RMMCMP95.386 | Focused only | Recognized adapter selection, chained startup and refusal. |

Seven of 14 images have default unit assertions, three have existing focused
instruction fixtures, and four lack a default or focused unit witness
identified in this pass. The focused machine runner currently requires a
pinned Unicorn archive. RMM, PDB and KRNLEXEC use additional pinned guest
inputs. Reuse the existing instruction fixtures where they can consume
controlled inputs. Keep media-dependent comparisons separately measurable.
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
[machine fixture guide](../../../test/support/win95-machine/README.md).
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
