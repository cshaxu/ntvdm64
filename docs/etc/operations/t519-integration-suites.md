# Integration suite work plan

[Current](../../states/CURRENT.md) controls admission. Each stage reviews
ownership, dependencies, duplication, performance, failure handling and
the complete code quality rules. Use the local temp.ini root for temporary output.
Only .ccache and .ninja persist in build. Never write test output to source installations or host profiles.

| Stage | Exit condition |
| --- | --- |
| S1 | Closed. Inventory and verified relocation. |
| S2 | Single small, medium and large plan with shared CLI, receipt and retry semantics. Remove legacy route selection. |
| S3 | Merge standalone unit logic. Map every retained test to one scheduled owner. Delete superseded tests and unreachable helpers. P6 imports the four shared SoftPC trees verbatim and verifies the small suite. |
| S4 | L0 and L1. Reconcile the unit suite and NTDOS program gates. Keep P15 one change. |
| S5 | Former P16. L2 WOW and Win16 applications. Reconcile all 19 groups, including mixed launch paths. |
| S6 | Former P17. L3 NTDOS with Windows 1.01 and 2.03. Preserve PEHOOK16, input, native handoff and exit. |
| S7 | Former P18. L4 VDMBOOT and VDMFAT with DOS 3.30, 5.0, 6.22, 7.0, 7.1 and 8.0 and DOS 6.22 with Windows 3.0, 3.1 and Chinese 3.2. |
| S8 | Former P19. Reconcile host-only and mixed checks from S4 P10. Run the complete Medium selection on one candidate, including L0 and Host once. Verify delivery, timing and cleanup. |
| S9 | Former S5. L5 adds all Windows 95, 98 and Me cases including retained installation checks. Reconcile input, screen, audio, filesystem and restart assertions under VDMBOOT. |
| S10 | Former S6. Consolidate compatible boots, reconcile all retained cases and verify nested suites, timing, cleanup and final delivery. |

The owner superseded the S1 proposal to restore NTDOS add-on runs and
retain separate diagnostics. Only Windows 1.01 and 2.03 retain NTDOS and PEHOOK16.
Windows 3.x and 9x use VDMBOOT and VDMFAT. OS-independent unit, host and native WOW contracts retain their
real consumers. A failed migration remains open. No separate test tier,
silent omission, weaker assertions or successful receipt for missing media.

## S4 execution history

| Packet | Required evidence |
| --- | --- |
| P1 | Close S3 on its 1592 unit executions. Reconcile integration registration and exclusions. |
| P2 | Check DOS faults, real return codes and six kernel profiles. Share prepared inputs and compatible boots. |
| P3 | Check WOW callback lifetime, message peers, DDE, dialogs and task retirement. |
| P4 | Verify NTDOS 1.01 and 2.03, VDMBOOT 3.0, 3.1 and Chinese 3.2. Preserve distinct driver profiles. |
| P5 | Review graph owners, desktop and audio isolation, dependency reuse, timings and the eight quality rules. |
| P6 | Exercise the medium selection with a single candidate. Record each group and account for failures. |
| P7 | Overlap independent DOS, batch and host groups. Keep graph, slot and audio isolation. Compare elapsed times and identical selections on the S4 package. |
| P8 | Classify by highest dependency, enable standalone tiers L0–L5 and measure active intervals. |
| P9 | Preserve unsuccessful parallel scheduling experiments as evidence. Do not increase concurrency. |
| P10 | Apply the [capability boundaries](../../rules/ARCHITECTURE.md). Separate host-only checks from NTDOS program coverage and timings. Audit mixed RPC and frontend cases individually. Retain all original assertions. |
| P11 | Apply [L0 correspondence](../../rules/CODING.md) using SoftPC ad302e60 as a read-only reference. Reconcile actual targets, owners, variant identities and resource use. Include the authorized file size changes. [Results](../evidence/t519-s4-medium.md). Keep P10 open. |
| P12 | Audit L0 receipt integrity, VM fixture boundaries and shutdown handle ownership. Keep all selected variants and the same concurrency ceiling. |
| P13 | Verify temp.ini migration and cache-only build. Audit cross-volume output paths and retain the sealed historical delivery. |
| P14 | Audit L1 against actual NTDOS behavior. Separate host and guest assertions, observed runs and possible savings. No extra launches or concurrency. |
| P15 | [Single change](../evidence/t519-s4-l1.md) for L1 ownership, path policy, fixture preparation, runtime reuse, waits, redirector coverage, timing comparison and quality review. No extra concurrency. |

## Independent tier acceptance

S5 through S7 each own a separate audit, implementation and tier receipt.
Run only the selected tier during its review. Keep four concurrent gates at most,
including cleanup. Count cooperating processes separately and review inner
scheduling before execution. Do not increase concurrency to improve timing.
For each stage report actual builds, package staging, launches, waits,
overlapping time and total elapsed time. Preserve independent negative,
lifetime and exit assertions. Carry forward incomplete work explicitly.
A tier receipt does not certify the combined Medium or Large suite.

## S5 WOW

| Packet | Required evidence |
| --- | --- |
| P1 | Inventory L2 by real Win16 consumer. Check the fixture graph, shared receipts and nested scheduling against the four-gate budget. |
| P2 | Review the 41 additional controls cases, idle, timers and service fixtures. Reuse compatible builds and preparation. Preserve DLL variants, default and wait launches. |
| P3 | Review frontiers and window lifetime. Retain all four observation times and the survival deadline. |
| P4 | Check messages, DDE, mixed program transitions, cold launch, loss and retirement. Verify every L2 group and report wall time and actual launches. |

### S5 P1 starting evidence

The L2 selector in test/environment-requirements.json has 19 groups.
Six mixed groups cover audio, long filenames, batch launch, native worker,
monitor and nested recovery. The other 13 are WOW groups including routing
and FORCEDOS. Classify each by its Win16 assertion before changing ownership.
[Earlier mixed run](../evidence/t519-s4-medium.md) s4p7b measured 100.537 s
for guest controls, 67.804 s for frontiers, 36.612 s for messages and
24.496 s for DDE, excluding cleanup. These are not standalone L2 timings.

Invoke-ProductVerification runs the controls suite before verify-wow-additional.
The latter selects two queues via runCaseLanes. Service, multimedia timer
and idle cases can overlap the UI queue within one outer gate. Account for
this before launching L2. Check gate-plan target receipts before counting a
second fixture request as another compilation. No L2 execution at handoff.
