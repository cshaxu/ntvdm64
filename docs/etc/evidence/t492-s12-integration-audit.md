# T492 integration baseline carried forward to S13

This audit starts from main `0d946ef27`. The [S8 DIR audit](t492-s8/dir-audit.md)
and [S8 execution receipt](t492-s8/final-verification.json) establish the prior
unit baseline. The [S10 Full receipt](t492-s1/s10-full-verification.json)
provides an end-to-end timing comparison. No new runtime result is claimed
by this baseline. Current unit progress is recorded in the
[S12 unit coverage ledger](t492-s12-unit-coverage.md).

## Unit coverage by source owner

Both delivery modes run the default unit registry through
`verify-audited-unit-checkpoint.mjs`. P124 recorded 561 executions: 527
production component executions representing 374 distinct production cases,
and 34 test support executions. This establishes that the registry ran,
while coverage of each component's public contracts requires a separate
review. A failed default unit gate must fail either delivery mode.

| Source owner | Current evidence and remaining obligation |
| --- | --- |
| `addon` | The default registry contains `fatadd-provider-unit`. Focused fixtures and the remaining unit obligations are listed below. |
| `common`, `compat`, `frontend-base`, `worker-base` | S8 has default owner rows. Map their public contracts to local assertions and remove duplicates in callers only after the owner assertions are confirmed. |
| `lib-nxvm`, `lib-softpc`, `lib-win32` | S8 has default owner rows. Verify public command classification, platform primitives and emulator interfaces in the owning component. |
| `mvdm-host`, `non-mvdm` | S8 has default owner rows. Retain host-side ABI and service assertions with the actual provider, including original VJOY gameport behavior. |
| `ntcon-exe`, `nthook-dll`, `ntmon-exe`, `ntsrv-exe`, `ntvdm-exe`, `ntvwm-exe`, `run16-exe`, `vdmredir-dll`, `wow32-dll` | S8 has default owner rows. Check dispatch, input/output and error contracts at the corresponding component boundary. Live process or DLL handoffs remain integration. |
| `ntvdmd-dll`, `vjoy-dll` | Build ownership is explicit. Check component-specific glue, if any, at its owner. Use provider-owned units for code compiled from `mvdm-host`, plus loaded-image and behavior evidence at runtime. |
| `mvdm-guest` | Preserved original guest. Test deterministic contracts in external fixtures at the provider boundary and observe the original binaries in guest integration. |

Top-level `src/tools` has no Git-tracked files on this baseline. Tools with
production code under `src/addon` have unit obligations at that location.
The directory and ownership rules in
[Architecture](../../rules/ARCHITECTURE.md) apply to the addon subtrees too.

| Addon owner or output | Unit evidence | Full integration witness or gap |
| --- | --- | --- |
| FATADD.SYS and FATADD.DLL | Default DLL unit covers enumeration, in-memory boot I/O, session reset and release. Audit SYS request and return status separately. | Real DOS install and drive use, plus Win95 visibility and file I/O. Retain registration failure coverage where it crosses the guest/host boundary. |
| COMPAT95, RMMCMP95, IOSCMP95, PDBCMP95 | Focused CCPU fixtures in `test/integration/addon/verify-machine.mjs`. Reuse bounded driver contracts in default units where controlled inputs are available. | COMPAT95 has a real DOS version gate. Existing focused RMM activation can supply one Win95 witness. Prove IOS and PDB are loaded and exercise their distinct service paths. |
| LFNCMP95 VxD and VDD | Focused VDD contract loads the DLL and uses a real directory and codepage. Put deterministic request validation and error mapping under the actual owners. | The guest LFN gate needs an explicit provider witness. Copying the driver or writing SYSTEM.INI alone establishes deployment. |
| INSIGNIA and MLTITASK | Audit deterministic VM callback and request lifecycle behavior with controlled inputs. | Exercise windowed DOS input, DOS/PE launch routing and completion with the intended loaded providers. Keep alternate profiles focused where they add a distinct branch. |
| KRNLEXEC and SFTCON | KRNLEXEC has a focused machine fixture. Verify SFTCON's deterministic request and status rules in the default suite. | The existing SFTCON runner has real guest driver-present and driver-absent probes. Combine compatible positive scenarios while preserving negative configuration coverage. |
| MOUSE.DRV | Audit mode selection, event translation and callback release in the addon. Host mouse tests cover a separate provider. | Real guest move, press, release and menu operation. Retain a representative witness for each distinct loader or mode boundary. |
| PEHOOK16 | Audit command construction and classification at the owning boundary. | Require actual early Windows to host PE launch and return evidence. The setup packaging check establishes staging only. |
| INI, REG, GRP, LNK, PIF, CAB, SZDD, HASH and WINPATH | Existing focused tools-format and CAB checks are evidence for their own assertions. Audit parser, serializer, codec and error coverage, and register deterministic checks under the owners. | Cover actual application to an isolated installation and independently read back the consumed outputs. Reuse setup and relocation processes where inputs match. |

The focused machine runner also covers KRNLEXEC, for five addon targets in
total. Its SDK and sample inputs must be audited before any default migration.
Freeze the input identity or use a stable bounded fixture when the contract
does not require a full installed system. Addon common code is covered by
the consumers that own its public behavior, with direct units for independent
algorithms where applicable.

## Integration catalog and release obligations

The [DIR-ordered candidate index](t492-s12-integration-index.tsv) has 182
tracked scripts from 506 tracked paths in `test/integration`. The remaining
324 paths are support files, guest inputs, or documentation. Twenty script
paths appear as literal references in the Full runner and six more have a
literal reachable reference. Static references can be imports or conditional
calls. The other 156 rows therefore require caller and behavior review, and
their count does not measure missing Full cases. The complete audit also
includes runnable integration entries outside that directory, especially
setup tests under `test/tools/build`, runtime gates under `test/integration/observation`, and
verification orchestrators under `tools/audit`. Entrypoint dispositions
remain open until those callers and assertions have been checked.

| Shipped host image | Runtime coverage to retain or establish |
| --- | --- |
| Run16, NTSRV and NTVDM | Real DOS launch, independent task/session identity, completion, and cleanup. Retain DOS4GW/NESticle's actual graphics witness. |
| NTCON | Real input, display transitions, windowed DOS full-screen round trip and return of the borrowed console. |
| NTVWM | Real native PE launch and editor return through the front end. |
| WOW32 | Real Win16 application startup and exit, plus host clipboard and other distinct crossings covered by existing specialized checks. |
| NTMON | Use a real monitor snapshot across task start and completion. Broker enumeration alone does not establish the monitor UI behavior. |
| NTHOOK x86 and x64 | Require evidence that the appropriate image loads and crosses its native hook boundary. Review the focused hook-chain probes for reuse. |
| VDMREDIR | Retain actual guest redirector request, response and error evidence. Assess the existing redirector guest runner for a stable representative fixture. |
| VCDEX | Packaged media is checked. Review the existing MSCDEX register, enumerate and TOC workload for a shared DOS media session. |
| VJOY | Host provider unit exists. Confirm actual VDD registration and device behavior using controlled input that needs no physical joystick. |
| NTVDMD | The existing `test/integration/vdd/ntvdm_export_live_vdd.c` checks worker DLL loading and a real debug event. Verify its maintained caller and teardown assertions for Full admission. |

One maintained Full gate may cover multiple images. Preserve separately
observable behaviors, including negative cases when only an end-to-end
failure verifies cleanup. Keep exhaustive deterministic permutations in
units. Record focused variants, prerequisites, and owners explicitly. Review
each diagnostic or obsolete entry before removing it from the maintained set.

## Full timing and implementation order

S10 Full passed 30/30 in 1,430.967 seconds. The unit gate used 95.757 seconds,
the non-unit gates used 1,286.539 seconds, and 48.671 seconds were outside
gate timings. Meeting 600 seconds requires saving 830.967 seconds (58.1%).
With the historical unit and overhead costs, the effective remaining budget
for serial integration work is 455.572 seconds.

| S10 gate | Seconds |
| --- | ---: |
| FATADD | 181.193 |
| Win95 desktop and audio | 152.874 |
| COMPAT95 version cases | 121.195 |
| Win3.1 enhanced desktop and audio | 117.852 |
| Win3.0 desktop | 108.874 |
| Guest audio | 89.504 |
| WOW frontiers | 67.047 |
| Win3.1 standard desktop | 59.818 |

1. Measure package preparation, fixture compilation, readiness, assertions,
   exit and cleanup separately. Cache immutable fixtures by input identity.
2. Consolidate compatible Win95 and Win3.x workloads into shared sessions.
   FATADD's actual guest device and filesystem witness stays in Full.
   Audit whether its separate Win95 boot can be folded into the general
   compatible Win95 profile, and whether repeated variants can be asserted
   under the appropriate provider. A different boot configuration or required
   initial state still merits isolation.
3. Replace observation delays with readiness plus explicit completion checks.
   Preserve actual audio and clipboard prerequisites, original guest behavior
   and isolated process ownership. Parallelize only with verified independence
   of test processes, runtime paths, desktop and host devices.
4. Verify the unchanged full unit gate plus the reorganized integrations on
   one final package. Compare old and new behavior witnesses and measure
   unfiltered wall clock end to end. Closure requires at most 600 seconds,
   including setup and teardown. The baseline is still over budget.
