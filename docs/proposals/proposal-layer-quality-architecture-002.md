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

The [queued driver package](proposal-addon-quality-001.md) owns KRNLEXEC
and the eight W9X images. T513 retains both shared enhanced-mode drivers.

| S | Component or tooling | Focus |
| --- | --- | --- |
| S34 | MOUSE.DRV | Shared Windows modes, mouse callbacks and disable |
| S35 | PEHOOK16.EXE | Windows 1.x/2.x launch adapter and return |
| S36 | Build and test cleanup | P1 delivery, P2 standalone tests, P3 scratch leases, P4 performance runs, P5 residual checks and permanent tests |
| S37 | SFTCON.SYS | DOS file table assumptions and installation |
| S38 | KRNLEXEC.SYS | [P1 audit](../etc/evidence/t513-s38.md) delivered. Remaining work transferred. |

### S39 — lib-win32 planning handoff

The [whole-system package](proposal-whole-system-architecture-performance-002.md)
owns the unstarted rebuild and acceptance gates. Keep S7 closed.

### S40 — INSIGNIA.386

Trace Win3.x enhanced and Win9x loading through VMM lifecycle callbacks
and BOP B1 into the original NIDDB provider. Check system and child VM
identity, failed creation, device state isolation and retirement.

### S41 — MLTITASK.386

Trace VM creation, switching, wakeup and teardown across BOP B2 and
the worker. Reconcile both drivers' callback order and ownership.
Distinguish release services from diagnostic builds.

For each driver review actual callers, shared includes, build inputs,
release images and installed consumers. Apply the seven quality rules,
386 ceiling and add-on boundary. Record keep, remove or repair decisions
and uncertainties. For approved changes report component and project
costs, C1/C2 deltas, performance, scoped tests and publication.

### S42 — Final reconciliation

S42 reconciles the final graph, unresolved edges, completed reviews,
size and mirror deltas, measured performance and regression evidence for
owner acceptance. Reuse matching evidence without claiming unmeasured gains.
