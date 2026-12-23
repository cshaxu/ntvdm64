# A–F layer quality and architecture optimization

The owner requested a new review because the previous result was
unsatisfactory. [Current](../states/CURRENT.md) governs this separate review.

## Direction at admission

After [Current](../states/CURRENT.md) admits this candidate, pause and wait
for the owner's specific review and repair instructions for this task.
Do not begin the audit, experiments or implementation until those instructions
arrive. Record the directed scope and acceptance criteria in the active packet.

## Prior evidence

The earlier pass reviewed shared ownership and production dependency boundaries across layers.
Keep the [T506 closure](../history/m0-t506-closure.md) and
[measurements](../etc/evidence/t506-layers.md) as historical context.
Previous plans, decisions and thresholds do not define this review.

## Remaining T513 sequence

After [S6](../etc/evidence/t513-s6.md) the owner requested one S per
top-level host component in [dependency order](../rules/ARCHITECTURE.md#production-component-dependency-layers),
except the explicit S32 library synchronization, then one per add-on driver. These are planned slots.
[Current](../states/CURRENT.md) alone admits work.
Within a layer the order below implies no dependency between peers.

| S | Layer | Owner | Focus |
| --- | --- | --- | --- |
| [S7 closed](../etc/evidence/t513-s7.md) | A | lib-win32 | Generic Windows services, handles, cancellation and actual callers |
| [S8 closed](../etc/evidence/t513-s8.md) | B | compat | Necessity of each conversion, lifetime and callback against modern APIs |
| [S9 closed](../etc/evidence/t513-s9.md) | C1 | non-mvdm | Original XP providers, ordered subset and remaining B overlap |
| [S10 closed](../etc/evidence/t513-s10.md) | C2 | mvdm-host | Original call chains, adaptation ledger, CPU variants and VDD implementations including VCDEX |
| [S11 closed](../etc/evidence/t513-s11.md) | D | common | Protocol ownership, transport, repeated validation and resource release. P9 separates service instances from release integrity. P10 preserves the 2,203-line transaction checkpoint first. P11 rebuilds from an empty directory, targeting 1,000 lines and a net project reduction without moving complexity |
| [S12 closed](../etc/evidence/t513-s12.md) | E | frontend-base | Frontend instance state, handoff, cancellation and last reader |
| [S13 closed](../etc/evidence/t513-s13.md) | E | worker-base | Shared worker connection, input, publication boundary and shutdown |
| [S14 closed](../etc/evidence/t513-s14.md) | F | ntcon-exe | Console and Window adapters, capture, presentation and restoration |
| [S15 closed](../etc/evidence/t513-s15.md) | F | nthook-dll | Both native widths, launch interception and shared classification |
| [S16 closed](../etc/evidence/t513-s16.md) | F | ntmon-exe | Snapshot-only state, display and management requests |
| [S17 closed](../etc/evidence/t513-s17.md) | F | ntsrv-exe | Binding authority, re-entry, completion, snapshots and retirement |
| [S18 closed](../etc/evidence/t513-s18.md) | F | ntvdm-exe | Host composition, VM ownership and DOS/WOW teardown |
| [S19 closed](../etc/evidence/t513-s19.md) | F | ntvdmd-dll | Debugger image assembly, exports and C2 provider |
| [S20 closed](../etc/evidence/t513-s20.md) | F | ntvwm-exe | Native targets, hidden Console, publication and final I/O |
| [S21 closed](../etc/evidence/t513-s21.md) | F | run16-exe | Launch selection, service handoff and result lifetime |
| [S22 closed](../etc/evidence/t513-s22.md) | F | vdmredir-dll | Redirector image, network conversion and cleanup |
| [S23 closed](../etc/evidence/t513-s23.md) | F | vjoy-dll | Joystick image assembly, exports and C2 provider |
| [S24 closed](../etc/evidence/t513-s24.md) | F | wow32-dll | Thunks, native USER/GDI resource ownership and ABI |
| [S25 closed](../etc/evidence/t513-s25.md) | F | nthook-dll | Dedicated minimum reconstruction, 100-line challenge |
| [S26 closed](../etc/evidence/t513-s26.md) | F | ntsrv-exe | Rebuild service ownership and transactions from empty, challenge 3000 lines |
| [S27 closed](../etc/evidence/t513-s27.md) | F | ntvdm-exe | Rebuild host composition and lifecycle from empty, challenge 1000 lines |
| [S28 closed](../etc/evidence/t513-s28.md) | F | ntvwm-exe | Rebuild native worker and presentation from empty, challenge 1000 lines |
| [S29 closed](../etc/evidence/t513-s29.md) | F | run16-exe | Rebuild launcher from empty, 100–200 lines and about 500 fewer project lines |
| [S30 closed](../etc/evidence/t513-s30.md) | F | ntmon-exe | Rebuild from empty, 200 lines, identical display and actions |
| [S31 closed](../etc/evidence/t513-s31.md) | B | compat | Empty-directory design after T513, challenge 5000 lines with project reduction and no mirror growth |
| [S32 closed](../etc/evidence/t513-s32.md) | A | lib-nxvm | Owner-added SoftPC import and NTCON CAI/CAF integration |
| [S33](../etc/evidence/t513-s33.md) | F | nthook-dll | Final review of remaining product policy and actual duplication |

For S26–S33 derive contracts before implementation. Record retained code,
whole-project cost, mirror deltas, performance and all seven quality checks.
Only CURRENT admits a phase. Keep previous closures as historical evidence.

Use the [add-on inventory](../../src/addon/README.md) and release manifest.
Include the PE launch adapter in the driver tree. Review each paired image
separately and close the shared contract with the second review. Shared
includes follow their consumers. Installation utilities, guest source,
templates and build tools are outside this component list.

| S | Component or tooling | Focus |
| --- | --- | --- |
| S34 | MOUSE.DRV | Shared Windows modes, mouse callbacks and disable |
| S35 | PEHOOK16.EXE | Windows 1.x/2.x launch adapter and return |
| S36 | Build and test cleanup | P1 delivery, P2 standalone tests, P3 scratch leases, P4 performance runs, P5 residual checks and permanent tests |
| S37 | SFTCON.SYS | DOS file table assumptions and installation |
| S38 | KRNLEXEC.SYS | Kernel launch contract and restoration |
| S39 | INSIGNIA.386 | Guest services and host boundary |
| S40 | MLTITASK.386 | VM creation, switching and destruction |
| S41 | W9XCORE.SYS | Real-mode services and resident state |
| S42 | W9XCORE.386 | Protected-mode services and SYS handoff |
| S43 | W9XFAT.SYS | Guest disk requests and error handling |
| S44 | W9XFAT.DLL | Host disk mapping and SYS contract |
| S45 | W9XLFN.386 | Guest long names, code pages and DOS callbacks |
| S46 | W9XLFN.DLL | Unicode paths, mapped roots and guest contract |
| S47 | W9XTIMER.386 | Guest timer delivery and VM lifetime |
| S48 | W9XTIMER.DLL | Host timing, cancellation and guest contract |

For each S, trace actual callers to providers and final release. Check
production inputs, header and link edges, runtime contracts, redundant
state and repeated work against [S1](../etc/evidence/t513-s1.md) and the
latest accepted tree. Record concrete keep, remove or repair decisions,
evidence, remaining uncertainty and the applicable verification scope.
Count whole-project costs and C1/C2 differences separately for changes.
Preserve the guest 386 ceiling and add-on boundary. A review does not
authorize protected edits or require a production change.

### S49 — A layer lib-win32 rebuild

After S48, rebuild the project-owned part of lib-win32 from an empty
directory against the production callers remaining after the E, F and
add-on reviews. Keep [S7](../etc/evidence/t513-s7.md) closed. Use its
partial reconstruction as historical evidence. Prefer reusing MinHook
and report its cost separately. Derive the smallest shared API and
internal dependencies from actual caller needs. Avoid duplicate builds
and keep observer-only code in tests.

Measure against the tree at S49 admission. Require reductions in both
lib-win32 and the remaining production components combined. Account for
tests, build code and generated inputs separately to expose any displaced
complexity. Apply all seven quality rules, verify performance parity or
better on comparable workloads and run from-A Large before acceptance.

### S50 — Final reconciliation

S50 reconciles the final graph, unresolved edges, paired driver contracts,
size and mirror deltas, measured performance and regression evidence for
owner acceptance. Reuse matching evidence without claiming unmeasured gains.
