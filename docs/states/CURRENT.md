# Project Status

## Current Work

**Active: M0 T501 S6** — Unused inputs retired, Small delivered pending owner review.

## Active Packet

| Field | Record |
| --- | --- |
| Identifier Mode | M0 T501 S6, Ordinary. |
| Admission And Approval | Owner approved P2–P5, including removal of 42 fonts, matching rules and Small delivery. |
| Candidate Proposal | [Modern Windows host services](../proposals/proposal-mvdm-native-host-services-001.md). |
| Original Owner Request | Remove the approved templates, headers and font selection. Report each phase and run Small. |
| Objective | Trace remaining C1 inputs including indirect consumers and distinguish unused files from replacement work. |
| Non-goals | No change to guest binaries, ABI, tests or unrelated inputs. No S7 admission. |
| Reference Baseline | bdc46567e, product 74d893246, Large t501s5p6c. |
| Files And ABI Surface | C1, SDK and private headers, resources, tools, build graph, tests and manifests. No ABI change. |
| Applicable Rules | Execution, source policy, architecture, coding, documentation and per-service size limits. |
| Verification | Inspect file identities, build dependencies, consumers and packaging. Validate documentation. |
| Expected Markers | [S6 audit](../etc/evidence/t501-s6.md) records candidates, evidence and verification needed. |
| Asset Needs | Existing source, local build metadata and S5 release evidence. |
| Reporting Requirements | Separate physical costs, mirror scores, proven uses, uncertain uses and estimates. |
| Stop Conditions | Stop on unexpected consumers, fallback changes or mirror drift. |
| Exit Criteria | P5 requires Small for this owner-selected delivery. Keep S6 open for review. |
| Similar-Issue Sweep | x86 and x64, both CPU profiles, tests, tools, generators, resource loading and same-name includes. |

## S6 Delivery

[Retirement and Small receipt](../etc/evidence/t501-s6.md#p5-small-receipt).
e1be2a9e2, t501s6p5b passed 1102 unit runs with both publications verified.
C1 now has 188 points / 1110 lines (-1 / -1), 279 files (-49),
159400 lines (-11128) and 4961816 bytes (-531003). C2 unchanged.
The original Small run rolled back on missing output parent, corrected
in the Small entry point. No Large run or S7 admission.

## S5 Closure Record

Owner accepted 74d893246. [RTL and path evidence](../etc/evidence/t501-s5.md). Large t501s5p6c
passed all 40 gates and 1102 unit runs. Dual publication verified.
C1 remains at 189 points / 1111 lines, now 328 files (-2), 170528
text lines (-2182), 5492819 bytes (-49930). C2 unchanged. Compat
sources decreased by 25 lines. OEM output and private scratch handling
remain. The initial Win95 private FAT desktop timeout was not explained.
Both subsequent runs passed including real exit. This documentation-only
closure reuses the final Large receipt without changing the package.

## S4 Closure Record

Owner accepted f0e5f6dd2. [RTL evidence](../etc/evidence/t501-s4.md). Large t501s4p6b passed
40 gates and 1102 unit cases. Dual publication verified. C1 decreased
to 189 points / 1111 lines (-1 / -1), 330 files (-4), 172710 text
lines (-2872) and 5542749 bytes (-93821). C2 unchanged. No subsequent product changes.

## S3 Closure Record

Owner accepted [the connected XP subset](../etc/evidence/t501-s3.md).
Delivery 5e6741ec9 is synchronized. Large t501s3p5c passed 40 gates
and 1101 unit cases, including both CPU profiles. Both publications
verified. C1 now has 190 points / 1112 lines (−171 / −291), 334 files
(−11), 175582 text lines (−17975) and 5636570 bytes (−415060).
C2 unchanged. This documentation-only closure reuses the same receipt.

## S2 Closure Record

[WinMM and 386 drivers](../etc/evidence/t501-s2.md) delivered at 76d2eca69.
Large t501s2p4 passed 38 gates including 1087 unit cases. Both publications
verified. Playback acceptance does not establish sample-exact timing or the
faulting PC of the older SPC386 timeout. No pending S2 delivery.

## S1 Closure Record

Owner accepted the [audit and selection rules](../etc/evidence/t501-s1.md)
including the two inclusive size limits. Documentation only. Reuse
f7b31ed77 [Large](../etc/evidence/t500-s23.md#p19-verification) with
unchanged product, build, tests and release inputs. Mirror delta zero.

## T500 historical records

[Final closure](../history/m0-t500-s23-closure.md).

### S1 Closure Record

[Evidence](../etc/evidence/t500-audit.md) and [closure](../history/m0-t500-closure.md).

### S2 Closure Record

[Evidence](../etc/evidence/t500-audit.md) and [closure](../history/m0-t500-closure.md).

### S3 Closure Record

[Evidence](../etc/evidence/t500-audit.md) and [closure](../history/m0-t500-closure.md).

### S4 Closure Record

[Evidence](../etc/evidence/t500-audit.md) and [closure](../history/m0-t500-closure.md).

### S5 Closure Record

[Evidence](../etc/evidence/t500-audit.md) and [closure](../history/m0-t500-closure.md).

### S6 Closure Record

[Evidence](../etc/evidence/t500-audit.md) and [closure](../history/m0-t500-closure.md).

### S7 Closure Record

[Evidence](../etc/evidence/t500-reopened.md) and [closure](../history/m0-t500-s12-closure.md).

### S8 Closure Record

[Evidence](../etc/evidence/t500-reopened.md) and [closure](../history/m0-t500-s12-closure.md).

### S9 Closure Record

[Evidence](../etc/evidence/t500-reopened.md) and [closure](../history/m0-t500-s12-closure.md).

### S10 Closure Record

[Evidence](../etc/evidence/t500-reopened.md) and [closure](../history/m0-t500-s12-closure.md).

### S11 Closure Record

[Evidence](../etc/evidence/t500-reopened.md) and [closure](../history/m0-t500-s12-closure.md).

### S12 Closure Record

[Evidence](../etc/evidence/t500-reopened.md) and [closure](../history/m0-t500-s12-closure.md).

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

APP_VERSION0.0.483, protocol68, CCPU and 13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Current host package is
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
