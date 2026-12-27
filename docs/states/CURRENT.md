# Project Status

## Current Work

**Active: M0 T519 S7** VDMBOOT DOS and Windows 3.x

## Active Packet

| Field | Value |
| --- | --- |
| Identifier Mode | Numeric T519 S7 P25, Ordinary |
| Candidate Proposal | [Suites](../proposals/proposal-integration-suites-001.md) |
| Admission And Approval | Owner closed S6 and approved S7 P1-P16 and continued L4 analysis and optimization. |
| Objective | Decouple L1 PIF fields from evidence paths and verify Win3 command consumption before focus changes. |
| Non-goals | No L5, new product edits or public imports. Owner approved full addon publication after isolated verification. |
| Reference Baseline | S6 package 97FC3D3C and configured VDMBOOT fixtures |
| Files And ABI Surface | L1 and L4 tests, fixtures and evidence. No product ABI change. |
| Applicable Rules | SoftPC Corpus and eight quality checks. |
| Verification | Owner requested L1 and L4 repairs. Four slots. No coverage reductions. |
| Expected Markers | L1 and L4 receipts including both command arguments. |
| Asset Needs | temp.ini, fixtures and caches. |
| Reporting Requirements | Per-group coverage, builds, boots, timings and cost estimates. |
| Stop Conditions | Report unresolved regressions. |
| Exit Criteria | Six passing L4 gates including three fresh installations. |
| Original Owner Request | [Plan](../etc/operations/t519-integration-suites.md) |
| Similar-Issue Sweep | DOS families, all Win3 profiles, patch relocation and shared observers. |

[S7 P1 audit](../etc/evidence/t519-s7.md) complete. s7p1a L4 only,
four slots, 804.123 s. DOS, modes and relocation passed. All three
enhanced editor runs timed out. P2-P9 complete. s7p9b passed six of six
in 166.525 seconds including three new installations, 55 outer starts.
P10-P16 s7p16f passed L4 6/6 in 144.306 s, four slots, 52 outer
starts. P17-P20 s7p20c passed six L4 gates in 124.522 s including
4.976 s preparation, peak four, 52 starts. The 140 s target was met.
120 s and attribution of the intermittent COMMAND flag write remain open.
L0 and L3 changes await S8 combined verification.

P21 published the existing VDMBOOT stack repair and the full addon set.
s7p21b L4 passed 6/6 in 119.990 s without automatic COMMAND answers.

## S6 Closure Record

Owner closed S6 after P14.

[P1-P14](../etc/evidence/t519-s6.md) passed L3 only in s6p14b.
Four slots. Both original kits installed from ZIP on NTDOS. Per version,
SETUP, SETVER and two desktop starts. 47.471 seconds for both groups
combined, 52.698 including preparation. The 30 second challenge remains
unmet. Combined acceptance remains with S8.

## S5 Closure Record

Owner closed S5. Combined acceptance remains with S8.

P8 deduplicates command cases. P9 shares L1 prerequisites. P10 groups
original DOS tools. P11 batches shell workloads. P12 consolidates routing.
P13 groups guest probes by configuration. P14 shares recovery setup.
P15 verifies counts, assertions, concurrency and timings against s5p7g.

P17 audits shared launches for DOS profiles, interactive shells and recovery.

P18 measures shared L1 startup and teardown costs and removes duplicate test setup.

### S5 Verification

[P2-P4 L2](../etc/evidence/t519-s5.md) s5p4c passed 19/19, 41 additional
cases, peak four slots, 200.602 s including 7.632 s preparation.
[P5](../etc/evidence/t519-s5.md#p5-results) s5p5a 19/19, 41/41, 178.198 s.
[P6](../etc/evidence/t519-s5.md#p6-acceptance) s5p6b 19/19, 41/41, 141.710 s, peak four. Failed s5p6a retained.
[P7 L1 revisit](../etc/evidence/t519-s5.md#p7-l1-revisit) s5p7c 19/19 in 135.899 s, four slots.
[Payload consolidation](../etc/evidence/t519-s5.md#p7-guest-workload-consolidation) s5p7e 19/19 in 138.539 s.
[Reservation order](../etc/evidence/t519-s5.md#p7-reservation-order) s5p7f 19/19 in 125.765 s.
[Verdict quality](../etc/evidence/t519-s5.md#p7-l1-verdict-quality) s5p7g 19/19 in 146.548 s including 25.352 s preparation, peak four.
[P8-P15 L1](../etc/evidence/t519-s5.md#p8-p15-l1-execution-and-coverage)
s5p15e and s5p15f both passed 19/19, four slots. 159 to 133 observed
roots. Warm 111.084 s including 5.546 s preparation. 90 s target remains
open. S8 owns combined acceptance.

[P16 L1 wait audit](../etc/evidence/t519-s5.md#p16-l1-wait-audit)
s5p16a and s5p16b both passed 19/19, peak four. Warm 108.483 s,
133 observed roots. The 90 s target remains open.

[P17 L1 lifecycle audit](../etc/evidence/t519-s5.md#p17-l1-lifecycle-audit)
s5p17a-c passed 19/19. Warm 112.937 s, peak four, 129 roots.
The 90 s target remains open.

[P18 L1 shared startup](../etc/evidence/t519-s5.md#p18-l1-shared-startup)
s5p18a-c passed 19/19 at peak four, 129 roots. Warm 106.676 s.
The 90 s target remains open.

## S4 Closure Record

[L0](../etc/evidence/t519-s4-medium.md) 1516+74/1590. P32 median 53.428 s, range 50.987–53.732 s.
P39 d-f median 52.135 s, range 51.942-54.948 s. Process tree 2256 to 1635-1636.
P43 verified s4p42a-c median 43.098 s, range 42.512-44.960 s. Process tree 1596-1597.
P47 verified s4p47a-c median 37.131 s, range 36.135-38.250 s. Process tree 1575-1576.
P51 verified s4p51a-c median 39.342 s, range 36.962-40.561 s. Process tree 1537-1538.
P55 verified s4p55a-c median 41.096 s, range 40.763-41.344 s. Process tree 1528.
P59 verified s4p59a-c median 35.165 s, range 35.087-36.136 s. Process tree 1503-1504.
Four slots including compiler setup. Owner accepted P59 with the 30 s target unmet.
[P17 L1](../etc/evidence/t519-s4-l1.md) 19/19.
P10 → S8. Delivery pending.

## S3 Closure Record

[Small](../etc/evidence/t519-s3-units.md).

## S2 Closure Record

[Plan](../etc/evidence/t519-s2.md).

## S1 Closure Record

[Inventory](../etc/evidence/t519-s1.md) and [storage](../etc/evidence/t519-s1-storage.md)
closed at fe9c5acb87.

## T518 Closure Record

[S12 and T518](../history/m0-t518-closure.md) closed at f157be230b.
Large 59/59. Installation work continues in the queue.

## T517 Closure Record

[Owner closed S2 and T517](../history/m0-t517-closure.md) at 0de6c44952.
Win95 pre-reset timeout remains in [TODO](TODO.md).

## T516 Closure Record

[Host governance](../history/m0-t516-closure.md) at 4b345dfb20.
t516s8a Large 52/52, 1044 units, both destinations verified.
Addon naming moved to the [queue](QUEUE.md) as an independent candidate.

## T515 Closure Record

[Owner closed S13 and T515](../history/m0-t515-closure.md) at 7910d6e556.
Host Large t515s13a and subsequent addon-only coverage.

## T514 Closure Record

[Owner closed S8 and T514](../history/m0-t514-closure.md) at 1d6c7b30c8.
Large t514p75a passed 47/47. Both destinations verified. NTCON 1321 lines.
Retain the size, coverage and cleanup qualifications.

## T513 Closure Record

[Owner closed T513](../history/m0-t513-closure.md) after cd23ef60a8.
S42 stopped at P1. Retain the [comparative census](../etc/evidence/t513-host-closures.md#s42-reconciliation)
and unresolved qualifications. No new Full for documentation alone.

## T512 Closure Record

[Owner accepted S1–S4](../history/m0-t512-closure.md) at d6d8ccc9f.
C2 1,311 points / 5,463 lines. C1 0/0. Large t512s3e 47/47.
[Performance baseline](../etc/evidence/t512-s4.md) includes eight guest configurations.

## T511 Closure Record

[WOW window review](../history/m0-t511-closure.md) covers S1–S8.
Final production package t511s6a, 47/47 Large and both releases verified.
S8 retained native GDI after targeted measurements. No new admission.

## T510 Closure Record

[Owner accepted S1–S19](../history/m0-t510-closure.md). Final package
t510s19b at a753e5f70. Production census 607090 lines, mirror diff 7454.

## T509 Closure Record

[Closure](../history/m0-t509-closure.md).

## T508 Closure Record

[Closure](../history/m0-t508-closure.md).

## T507 Closure Record

[Closure](../history/m0-t507-closure.md).

## T506 Closure Record

[Closure](../history/m0-t506-closure.md).

## T505 Closure Record

[Closure](../history/m0-t505-closure.md).

## T504 Closure Record

[Closure](../history/m0-t504-closure.md).

## T503 Closure Record

[Closure](../history/m0-t503-closure.md).

## T502 Closure Record

[Closure](../history/m0-t502-closure.md).

## T501 Closure Record

[Closure](../history/m0-t501-closure.md). Reduction documented below goal.

## T500 historical records

[Final closure](../history/m0-t500-s23-closure.md).

S1-S6 [audit](../etc/evidence/t500-audit.md) and [closure](../history/m0-t500-closure.md).
S7-S12 [reopening](../etc/evidence/t500-reopened.md) and [closure](../history/m0-t500-s12-closure.md).

### S13 Closure Record

[Evidence](../etc/evidence/t500-s13.md).

### S14 Closure Record

[Evidence](../etc/evidence/t500-s14.md).

### S15 Closure Record

[Prior baseline](../etc/evidence/t500-s14.md) and [closure](../history/m0-t500-s15-closure.md).

### S16 Closure Record

[Evidence](../etc/evidence/t500-s16.md).

### S17 Closure Record

[Evidence](../etc/evidence/t500-s17.md).

### S18 Closure Record

[Prior baseline](../etc/evidence/t500-s17.md) and [closure](../history/m0-t500-s18-closure.md).

### S19 Closure Record

[Evidence](../etc/evidence/t500-s19.md).

### S20 Closure Record

[Evidence](../etc/evidence/t500-s20.md).

### S21 Closure Record

[Evidence](../etc/evidence/t500-s21.md).

### S22 Closure Record

[Evidence](../etc/evidence/t500-s22.md).

### S23 Closure Record

[Final mapping and export review](../etc/evidence/t500-s23.md#p14-through-p19).
[Owner closure](../history/m0-t500-s23-closure.md).

## Prior work

T500 S22 is closed.
[Unified host delivery](../etc/evidence/t500-s22.md) and [Full results](../etc/evidence/t500-s22-results.json).

T500 S21 is closed.
[Multitask review and completion wake repair](../etc/evidence/t500-s21.md)
and [verification results](../etc/evidence/t500-s21-results.json).

T500 S20 is closed.
[Cached delivery and CMake 4.4.1](../etc/evidence/t500-s20.md) and
[Full results](../etc/evidence/t500-s20-results.json) record the S20 checkpoint.

T500 S19 is closed.
[DOS drive isolation and COMMAND re-entry](../etc/evidence/t500-s19.md)
and [verification](../etc/evidence/t500-s19-results.json) cover the two-VM
directory failure and Win95 editor saves. Historical timeouts remain
unattributed. S23 retired all seven temporary exports.
Retain the SP3 redirector on IRQ 3.

[T500 S18 closed](../history/m0-t500-s18-closure.md)
as research only.

The multitask review reached [B2](../history/m0-t500-s14-closure.md)
and [worker ownership](../history/m0-t500-s15-closure.md).
[DOS service regressions](../etc/evidence/t500-s17.md) cover environment
transfer, replay and handle allocation, lookup and release.
[Windows 95 environment repair](../history/m0-t500-s16-closure.md) and
[verification](../etc/evidence/t500-s16-results.json) cover the VMM overwrite.
Other intermittent editor symptoms have no proven common cause. S23 supersedes the S12 storage inventory.

## Previous closures

[T495 closed](../history/m0-t495-closure.md) by owner direction after S17 P192.
The T495 closure [effective XP count](../history/m0-t495-s17-closure.md#effective-scope-after-p192) is 1582 groups / 7274 lines in 238 files.

[T496 closed](../history/m0-t496-closure.md). The owner confirmed all
manual acceptance, including the S13 fresh-install and cold-boot scope.
[S12](../history/m0-t496-s12-closure.md) records the refresh tests.

## T494 S3 Closure Record

The [S3 delivery](../etc/evidence/t494-s3-delivery.md) records all five
approved changes. NTVDM retains 314 exports and WOW32 retains 29, with
surviving ordinals preserved. Compat C and header code is 215 lines
smaller. The non-excluded XP SP1 mirror delta is zero points and lines.
The [Full receipt](../etc/evidence/t494-s3-full-verification.json)
records 37/37 gates, 597 unit executions and 568.926 seconds on the
final package. The physical 8-bpp transition remains untested on this host.

## T494 S2 Closure Record

The [four source-boundary deliveries](../etc/evidence/t494-s2-delivery.md)
completed their targeted verification. The [P5 Full receipt](../etc/evidence/t494-s2-full-verification.json)
records 37/37 gates in 559.737 seconds and 597 maintained unit executions
on the final package. Its 13 runtime source hashes match both publication
destinations. The 11 original OLE connections remain. The non-excluded
XP SP1 mirror delta is +1 point and +8 lines in `csenda.c`.

## T494 S1 Closure Record

The owner admitted S2 after delivery of the T494 S1 research. The
[S1 source audit](../etc/evidence/t494-s1-source-closure.md) and
[S1 symbol and export report](../etc/evidence/t494-s1-closure-audit.md)
record the completed inventory, isolated checks and remaining
implementation decisions. S1 was research-only. Its unchanged release
baseline remains qualified by the [37-gate receipt](../etc/evidence/t492-s13-final-verification.json).

## Current Technical Baseline

APP_VERSION 0.0.518, protocol 83, CCPU and 13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Current host inputs match T518 S2 t518s2d. T508 used
8CB26AFE-8D53-428E-B499-81FA387E1B0E ([T508 closure](../history/m0-t508-closure.md)).
Previous T507 package was
E2EEFB09-95F8-4982-8A37-F03968ABC19A ([T507 closure](../history/m0-t507-closure.md)).
Previous T506 package was
BF6F9A15-EA62-47D2-8A70-E688DB0A1948 ([T506 closure](../history/m0-t506-closure.md)).
Previous T505 package was
18D0D720-963B-4280-A2C0-DB648DEA86E0 ([T505 closure](../history/m0-t505-closure.md)).
Previous T504 package was
0D1B2A9C-B205-41FA-B650-7D063C9DB5A3 ([T504 closure](../history/m0-t504-closure.md)).
Previous T503 package was
9F2BDCF3-471D-4F34-9D1E-365F5ABAECE0 ([T503 closure](../history/m0-t503-closure.md)).
Previous T502 package was
81475331-FA10-4FCB-862B-81B536C3C140 ([T502 closure](../history/m0-t502-closure.md)).
Previous T501 package was
F250E963-AB50-4AB7-A9D6-DABDB877EEF2 ([T501 closure](../history/m0-t501-closure.md)).
Previous T500 package was
920317B1-ADE1-4D3A-99C9-9FC5522CED4D ([S23 Large](../etc/evidence/t500-s23.md#p19-verification),
1089 unit runs, Full 38/38, zero production files since Full).
Historical T497 package was
78789180-FADC-4EC7-BDA4-6429E94A313F ([T497 S26 P1](../etc/evidence/t497-s26-p1.md),
1075 units, Full 37/37, 0/30 since Full).
Earlier T497 receipts are indexed in [Supporting Material](../etc/README.md).
Earlier package was 43055BE0-A90F-4042-AFBE-1B0967EC81D2 ([P192](../etc/evidence/t495-s17-p192.md), 1079 unit runs, cumulative Full 37/37). Earlier packages include
DC2EB394-1435-4E0E-A231-40982E745D13 (S14,866 units and Full36/36 through
recorded continuations). S13 delivered5FBE4894 under the owner's Medium override;
S12 delivered0E250990 under Small. Previous T495 S4 P2
SPC486 package was D9C69C54-7F7D-47AA-A2C9-C25812E0435A. The [S4 receipt](../etc/evidence/t495-s4-spc486-units.md)
records WP, XADD and NPX before/after regressions, 600 passing units and four passing integration gates.
All 13 host images match assets/release
and O:/WINNT/SYSTEM32 (26 hashes). Normal builds select SPC486; every delivery
runs the maintained CPU units under both SPC386 and SPC486. The previous S7 package
EB51321D-A58B-4675-B206-18B687A93519 passed [Full 36/36](../etc/evidence/t492-s1/s7-final-verification.json)
in one run. The [S7 closure](../etc/evidence/t492-s1/s7-window-continuity.md)
also records 14 input cases, four retirement cases and eight editor intervals.
S6 [Full verification](../etc/evidence/t492-s1/s6-shared-classifier.md)
passed 36/36 across three continuations on preceding package
DA8E38A8-A4D8-4349-A226-785DA5875E32. The
[previous S6 receipt](../etc/evidence/t492-s1/s6-full-verification.json) records
package 258192CF-7BA4-49C3-B862-237DDA905369. The previous S5 package
7C322028-C5A3-4D51-9481-FA202742FCE5 passed all 36 gates under a single
isolated identity. Previous S21 package Full36/36 passed through
recorded continuations; earlier failures remain in the S21 receipt. Real
Win95 CALC fast/held clicks pass with DOSONLY0 and1. This is normalized
frontend input coverage, not raw RDP capture. In that S21 batch only ntvdm.exe's source-input
hash changed; isolated identities are restamped for independent tests.
The73-member guest archive is unchanged. By publication policy, addons and setup tools
are excluded from O:/WINNT and winnt.zip; their release artifacts remain in
assets/release and entrypoints under tools.
Source baseline: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Historical S14 non-guest census:1418 files,857 byte-identical,1054 identical after
evidenced #error exclusions,364 different,5371 points/37355 changed lines.
S14 adds1435 non-error points/1428 lines from verified diagnostic controls;
mirror physical net change is-32923 lines. No effective-code growth is claimed.
Raw newline, EOF and #line differences count. T500 S14 removes one group and three lines in nt_bop.c.
The non-guest census after error exclusions is 3097 points and 33162 lines at T500 closure.
T492 S7 adds one non-error mirror point and two diff lines in nt_graph.c;
the current file hash and residual are synchronized in both registers.
T490 S1 mirror delta0 total files/+25 points/+61 lines (13 changed mirrors). The
[main register](../etc/evidence/t485-s1/s22-points.csv) and
[remaining inventory](../etc/evidence/t485-s1/s22-pending-decisions.csv) retain
all actual remaining differences, including approved ones.

Original guest1746/1746 files retain the prior byte-exact result; none were
changed or rebuilt in T490 S1-S3. Approved SP3 binaries are not claimed to be
reproducible builds of SP1 source. Known Win95 exit1 and owner-approved
unsupported journal recording/playback remain explicit. No whole-application
performance improvement is claimed from local microbenchmarks.

## Preservation

Owner2026-12-05 required closed-task build cleanup. T487 raw test-output
copies were removed; the fixed source range remains in the hash-verified
[Git bundle](../etc/evidence/t487-s1/a15-source.bundle).
The [original preservation receipt](../etc/evidence/t487-s1/preservation.json)
is historical evidence, not a claim that those build paths still exist.

## Recent M0 Closures

- [T500](../history/m0-t500-s23-closure.md) Host, addon and guest dependency review through S23.

- [T499](../history/m0-t499-closure.md) File access performance, DOS boot sectors and XP-first mirror review.

- [T498](../history/m0-t498-closure.md) closed by owner on 2026-12-16 after Windows 9x driver consolidation, [S12 execution efficiency](../etc/evidence/t498-s12-costs.md) and [S13 Full stability](../history/m0-t498-s13-full-stability.md).

- [T497](../history/m0-t497-closure.md) Component and horizontal architecture and performance reviews.

- [T496](../history/m0-t496-closure.md) Windows Setup, installed startup and windowed EDIT refresh.

- [T495](../history/m0-t495-closure.md) CPU profiles, Windows compatibility and XP mirror convergence.

- [T494](../history/m0-t494-closure.md): XP MVDM source closure audit,
  source-boundary repairs and ABI cleanup. Final unfiltered Full 37/37.

- [T492](../history/m0-t492-closure.md): script migration, host delivery and
  test restructuring. Final unfiltered Full 37/37 in 548.842 seconds.

- [T491](../history/m0-t491-closure.md): original-first performance review,16 dispositions and verified cumulative Full36 acceptance.

- [T490](../history/m0-t490-closure.md): mapping, FATADD, CAB, Setup, mouse ordering and final Full36/36.

- [T489](../history/m0-t489-closure.md): five issues dispositioned; no production repair; Shell test runner corrected.
- [T488](../history/m0-t488-closure.md):10/10 preserved guest I/O reconciliation; no missing changes.

- [T487](../history/m0-t487-closure.md): complete A15 takeover and acceptance.
- [T486](../history/m0-t486-closure.md): A01–A14 integration and acceptance.
- [T485](../history/m0-t485-closure.md): XP migration and final reconciliation.
- [T484](../history/m0-t484-closure.md): CMD/BAT build migration.
- [T483](../history/m0-t483-closure.md): preceding baseline/audit work.

## Recent Governance

T490 S19 reuses the original DOS time provider and guest conversion service;
the host export and coherent LFN pair are verified together. S18's direct
tools delivery remains: no tools ZIP, PACKAGE.CMD or installed-Windows REMOVE
entrypoint. Host/guest archive and mirror inventories remain unchanged.
S20 was owner-closed and the approved S21 reopening is complete. T491 is
owner-closed. T492 is owner-closed after S1–S13.
