# M0 T513 closure

The owner closed T513 after cd23ef60a8 and directed T514 admission.
The [reconciliation](../etc/evidence/t513-host-closures.md#s42-reconciliation)
compares b999a4e036 with 5043ea5a1d. Selected production sources fell by
15,612 lines and the three-root net was -13,763. C1 remained 0/0 and
C2 moved from 1311/5463 to 1310/5455 charged sites/lines.

[S40](../etc/evidence/t513-s40.md) from-B Large t513s40b covered the final
13 host images (707 units and 47 integration gates). [S41](../etc/evidence/t513-s41.md)
subsequently changed only the addon and corresponding fixtures and build
inputs. Its 34 groups and scoped guest checks passed. S42 checked both
host destinations and the driver manifest. No product changes since then.

The owner accepted S42 at P1. P2–P6 were proposals only. Preserve missed
size goals, unexplained timing variation and historical failures without
claiming full parity. S38 and S39 remain transfers. The following records
retain their original point-in-time status, followed by the archived plan.

## S42 Closure Record

The owner closed S42 at the [P1 reconciliation](../etc/evidence/t513-host-closures.md#s42-reconciliation)
recorded in fac6b42dce. The census compares b999a4e036 with 5043ea5a1d.
The proposed P2–P6 reviews were not executed. This closure does not
establish full functional parity or close T513. Product and test inputs
are unchanged. S40 Full and S41 addon receipts remain the latest evidence.

## S41 Closure Record

Owner accepted a2358eb92b and 5043ea5a1d, verified on origin/main.

P9–P16 completed against a2358eb92b. Retail now has 1527 lines and
4017 code bytes. VM state is 60 bytes and scratch 8311 bytes. The
1000-line challenge remains unmet. Scoped publication verified. All
34 addon groups, Win31 directory, diagnostic fonts, retirement/reuse
and Win95 mixed saves passed. Two final Win95 observer intervals average
67.66 s vs 67.32 s before S41. No single slowdown cause was isolated.

P2–P8 rebuilt the retail and diagnostic images. Retail then had 1550 lines
and one 4067-byte code object, above the 1000-line challenge. The
[S41 measurements](../etc/evidence/t513-s41.md) separate machine tests,
guest witnesses and diagnostic-only results. Add-on publication verified.

## S40 Closure Record

Owner accepted 7a4397cfec and 646a321626, verified on origin/main.

P8 published 135 lines and 418 locked bytes, with 34 addon groups
passing. Win31 and Win95 dual DOS editors passed. Mixed Win95 editors
and extra Win31 explicit VMD failed on both images at P8.
[P9–P13](../etc/evidence/t513-s40.md) resolved both failures. Mixed
editors and three Win31 profiles passed. The from-B Large run t513s40b
passed all 47 gates including 707 unit cases with both releases verified.

## S39 Closure Record

Planning only at d8c7258163. The [whole-system proposal](../proposals/proposal-whole-system-architecture-performance-002.md)
inherits the unstarted rebuild and all gates. [S7](../etc/evidence/t513-s7.md)
remains the prior partial reconstruction.

## S38 Closure Record

[S38](../etc/evidence/t513-s38.md) closed for transfer after P1 at 0dd5dae469.
The [queued driver package](../proposals/proposal-addon-quality-001.md) owns
P2–P8 and the next ten reviews. No implementation or runtime acceptance.

## S37 Closure Record

[S37](../etc/evidence/t513-s37.md) closed at 3c48f28bf1.
204 to 157 lines, 302 to 222 resident bytes. Missed 120 lines.
Private multiplex handler and counters retired. Published addon, 34 unit
groups, DOS pair, Setup profiles and three Win3.x desktops passed.
Scratch budget for build/s37, build/W37 and short leased runtime slots
was 1 GiB, 20 minutes total and 5 minutes without progress per check.

## S36 Closure Record

[S36](../etc/evidence/t513-s36.md) closed at e4ca020863 with its tooling verification complete and origin
matching.

P1–P5 implemented against 4d57f655b2. The support suite passed 95 cases,
including isolated CMake success/failure, nested delivery retention, receipt
tampering, retry archive, hard-link and lease cleanup tests. Build hygiene
passed 31 cleanup assertions. The W9XFAT native contract passed with 15,953
path comparisons and its temporary directory was removed. No product
publication was needed for this tooling change. Interrupted delivery, retained
Setup observations and explicit evidence still require owner review.

## S35 Closure Record

S35 closed with the 300-line challenge missed: 630 → 437 production
lines, 4157 → 3179 bytes. The published addon hash, 34 unit groups,
both setup profiles, cross-directory x86 and x64 GUI launches on both
guest versions, and commit/push are recorded in [S35 evidence](../etc/evidence/t513-s35.md).
The follow-up proved a genuine DOS program runs and returns under
Win1.01 DOSONLY=1. With a CloseOnExit PIF, a refused native PE returns
to Executive; the stock missing/default PIF route remains an original
Windows 1.x/2.x behavior boundary and did not launch a host PE.


## S34 Closure Record

Owner closed [S34](../etc/evidence/t513-s34.md) at 5efbac7087. MOUSE.DRV
591 → 485 lines. Ten Windows profiles exercised. A separate Win3.1
scheduling timeout preceded mouse input and remains unexplained.

## S33 Closure Record

[P1 findings](../etc/evidence/t513-s33.md) retain the separate launcher
decisions. P2 removed the unused observation reply field and two exports. Replay and GUI checks passed on x86 and x64. t513s33d from-D Large passed 46/46 with both destinations verified. Owner accepted 10a1f3c0b1. S34 followed by owner approval.

## S32 Closure Record

[S32](../etc/evidence/t513-s32.md) closed by owner at a41d380ec9.
130 exact files, CAI and CAF verified. t513s32e Large 47/47 after
targeted recovery. Repository release only, installed NTVWM in use.

## S31 Closure Record

[S31](../etc/evidence/t513-s31.md) closed by owner at 286cff4621.
B 12074 to 11425, project -657, 5000 challenge missed. t513s31d Large
47/47, dual release and remote verified. Window EDIT timing remains mixed.

## S30 Closure Record

[S30](../etc/evidence/t513-s30.md) closed by owner at b4923c05f7.
NTMON 452 to 340, project -40, 140 above challenge. t513s30c from-F
Large 46/46, dual publication and origin verified. Twelve reference
pages matched. No stable speedup claimed. S31 admission changed only documents.

## S29 Closure Record

[S29](../etc/evidence/t513-s29.md) closed by owner at 472f81f93f.
run16 740 to 200. Combined production -275. S29 -370 and separate
Win95 fixtures +46, net -324 versus the approximate -500 challenge.
C1/C2 unchanged. t513s29b from-D Large 46/46, dual release and remote
verified. Mixed timing, no stable improvement claimed. T513 remains open.

## S28 Closure Record

[S28](../etc/evidence/t513-s28.md) closed by owner at 1151f1bf0f.
NTVWM 2177 to 1560, challenge missed by 560. Project code down 585.
C1 and C2 unchanged. t513s28d from-F Large passed 46/46 cumulatively.
Windows 95 private-drive exit timed out once. Supplement passed, cause
unresolved. Both releases and origin/main verified. Mixed and short CMD
series disagreed. No stable speedup claimed. T513 remains open.

[Earlier host closures](../etc/evidence/t513-host-closures.md) preserve S1-S27.

Prior S links required by governance temporarily exceed the 16 KiB target.

## S27 Closure Record

[S27](../etc/evidence/t513-s27.md)

## S26 Closure Record

[S26](../etc/evidence/t513-s26.md)

## S25 Closure Record

[S25](../etc/evidence/t513-s25.md)

## S24 Closure Record

[S24](../etc/evidence/t513-s24.md)

## S23 Closure Record

[S23](../etc/evidence/t513-s23.md)

## S22 Closure Record

[S22](../etc/evidence/t513-s22.md)

## S21 Closure Record

[S21](../etc/evidence/t513-s21.md)

## S20 Closure Record

[S20](../etc/evidence/t513-s20.md)

## S19 Closure Record

[S19](../etc/evidence/t513-s19.md)

## S18 Closure Record

[S18](../etc/evidence/t513-s18.md)

## S17 Closure Record

[S17](../etc/evidence/t513-s17.md)

## S16 Closure Record

[S16](../etc/evidence/t513-s16.md)

## S15 Closure Record

[S15](../etc/evidence/t513-s15.md)

## S14 Closure Record

[S14](../etc/evidence/t513-s14.md)

## S13 Closure Record

[S13](../etc/evidence/t513-s13.md)

## S12 Closure Record

[S12](../etc/evidence/t513-s12.md)

## S11 Closure Record

[S11](../etc/evidence/t513-s11.md)

## S10 Closure Record

[S10](../etc/evidence/t513-s10.md)

## S9 Closure Record

[S9](../etc/evidence/t513-s9.md)

## S8 Closure Record

[S8](../etc/evidence/t513-s8.md)

## S7 Closure Record

[S7](../etc/evidence/t513-s7.md)

## S6 Closure Record

[S6](../etc/evidence/t513-s6.md)

## S5 Closure Record

[S5](../etc/evidence/t513-s5.md)

## S4 Closure Record

[S4](../etc/evidence/t513-s4.md)

## S3 Closure Record

[S3](../etc/evidence/t513-s3.md)

## S2 Closure Record

[S2](../etc/evidence/t513-s2.md)

## S1 Closure Record

[S1](../etc/evidence/t513-s1.md)

## Archived proposal

## A–F layer quality and architecture optimization

The owner requested a new review because the previous result was
unsatisfactory. [Current](../states/CURRENT.md) governs this separate review.

### Direction at admission

After [Current](../states/CURRENT.md) admits this candidate, pause and wait
for the owner's specific review and repair instructions for this task.
Do not begin the audit, experiments or implementation until those instructions
arrive. Record the directed scope and acceptance criteria in the active packet.

### Prior evidence

The earlier pass reviewed shared ownership and production dependency boundaries across layers.
Keep the [T506 closure](../history/m0-t506-closure.md) and
[measurements](../etc/evidence/t506-layers.md) as historical context.
Previous plans, decisions and thresholds do not define this review.

### Remaining T513 sequence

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

The [queued driver package](../proposals/proposal-addon-quality-001.md) owns KRNLEXEC
and the eight W9X images. T513 retains both shared enhanced-mode drivers.

| S | Component or tooling | Focus |
| --- | --- | --- |
| S34 | MOUSE.DRV | Shared Windows modes, mouse callbacks and disable |
| S35 | PEHOOK16.EXE | Windows 1.x/2.x launch adapter and return |
| S36 | Build and test cleanup | P1 delivery, P2 standalone tests, P3 scratch leases, P4 performance runs, P5 residual checks and permanent tests |
| S37 | SFTCON.SYS | DOS file table assumptions and installation |
| S38 | KRNLEXEC.SYS | [P1 audit](../etc/evidence/t513-s38.md) delivered. Remaining work transferred. |

#### S39 — lib-win32 planning handoff

The [whole-system package](../proposals/proposal-whole-system-architecture-performance-002.md)
owns the unstarted rebuild and acceptance gates. Keep S7 closed.

#### S40 — INSIGNIA.386

Trace Win3.x enhanced and Win9x loading through VMM lifecycle callbacks
and BOP B1 into the original NIDDB provider. Check system and child VM
identity, failed creation, device state isolation and retirement.

#### S41 — MLTITASK.386

Trace VM creation, switching, wakeup and teardown across BOP B2 and
the worker. Reconcile both drivers' callback order and ownership.
Distinguish release services from diagnostic builds.

For each driver review actual callers, shared includes, build inputs,
release images and installed consumers. Apply the seven quality rules,
386 ceiling and add-on boundary. Record keep, remove or repair decisions
and uncertainties. For approved changes report component and project
costs, C1/C2 deltas, performance, scoped tests and publication.

#### S42 — Final reconciliation

S42 reconciles the final graph, unresolved edges, completed reviews,
size and mirror deltas, measured performance and regression evidence for
owner acceptance. Reuse matching evidence without claiming unmeasured gains.
