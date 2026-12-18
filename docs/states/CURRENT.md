# Project Status

## Current Work

**Active: M0 T500 S23** — seven temporary storage exports.

## Active Packet

| Field | Record |
| --- | --- |
| Identifier Mode | M0 T500 S23, Ordinary. |
| Admission And Approval | Owner approved parallel investigation and implementation and, after isolated validation, paired driver updates in W95C, W98C and WMEC before host publication. Owner waived installation backups. No new exception approved. |
| Candidate Proposal | [System review](../proposals/proposal-whole-system-architecture-performance-001.md), [original T500 proposal](../history/m0-t500-proposal-host-addon-guest-coupling-001.md) and [inventory](../etc/evidence/t500-reopened.md#s9). |
| Original Owner Request | 正确复用已有能力或直接接入现代宿主能力，彻底消除这些自主创造的接口。 |
| Objective | Remove 313, 314, 317–320 and 322 by reusing existing guest or host services. Audit callers and providers in parallel. |
| Non-goals | No substitute private ABI, duplicate state, or implicit authorization to retain exceptions. |
| Reference Baseline | 90fd42edc, S22 delivery. |
| Files And ABI Surface | NTVDM export list, mapped filesystem and DEM LFN providers, W9XFAT and W9XLFN. |
| Applicable Rules | Execution, architecture, coding, documentation and source policy. |
| Verification | Cross-check nine lookups, state owners and alternatives. Documentation governance for admission. Require affected storage, LFN, mapping and lifetime checks and Large for any subsequent host repair. |
| Expected Markers | Seven decisions with caller, semantics and equivalence risks. |
| Asset Needs | S23 owns build/t500-s23*, build/delivery-t500-s23-* with managed test copies. 90 min, 10 GiB, 10 min without progress. |
| Reporting Requirements | Report mirror delta every round, including zero. |
| Stop Conditions | Continue isolated diagnosis on regressions. Stop before new exceptions, unsafe mapping or budget exhaustion. |
| Exit Criteria | Owner disposition and applicable implementation and validation evidence. Complete the filesystem mapping mirror audit and cleanup below before closing S23. |
| Similar-Issue Sweep | Shared mappings, Unicode, volume labels, PSP and VM isolation. |

Audit each XP mirror change introduced for guest filesystem mapping, including
T486. Remove redundant changes and minimize the rest using existing host
boundaries or permitted link-time bindings. Record affected files and sites,
before/after site counts, and the functional reason for each remaining
difference. Removing private exports alone does not satisfy this requirement.
Verify mapped and unmapped paths, Chinese mapping roots and per-VM current
directory isolation after cleanup.

S23 first delivery. [319 removed and six remaining decisions](../etc/evidence/t500-s23.md).
[Isolated and Large results](../etc/evidence/t500-s23-results.json).

[P2 and P3](../etc/evidence/t500-s23.md#p2-and-p3-after-194f448e0)
removed the W9XFAT lookups and restored call-local XP wildcard deletion.
Published both addons and passed targeted tests in build/t500-s23-p2.
Installed guests unchanged. P4 review found code-page and CDS constraints.
Six temporary exports remained at the end of P3.

Owner approved [P4–P7](../etc/evidence/t500-s23.md#p4-through-p7)
against a93315f3c. Removed 313 and 314. Chinese mapped roots passed on
95/98/Me before updating the three approved PATCH DLLs and publishing
the host.

[P8 onward](../etc/evidence/t500-s23.md#p8-through-p11-production-implementation)
remove 322, 317, 318 and 320. Owner withdrew mirror adaptations.
[r13](../etc/evidence/t500-s23.md#r13-replacement-and-verification) passed six isolated probes with zero mirror delta. Three installations updated. Large passed 38 gates.
See [driver boundary](../rules/ARCHITECTURE.md#addon-driver-boundary).
S23 stays open for the mapping audit above.

## S1 Closure Record

[Evidence](../etc/evidence/t500-audit.md) and [closure](../history/m0-t500-closure.md).

## S2 Closure Record

[Evidence](../etc/evidence/t500-audit.md) and [closure](../history/m0-t500-closure.md).

## S3 Closure Record

[Evidence](../etc/evidence/t500-audit.md) and [closure](../history/m0-t500-closure.md).

## S4 Closure Record

[Evidence](../etc/evidence/t500-audit.md) and [closure](../history/m0-t500-closure.md).

## S5 Closure Record

[Evidence](../etc/evidence/t500-audit.md) and [closure](../history/m0-t500-closure.md).

## S6 Closure Record

[Evidence](../etc/evidence/t500-audit.md) and [closure](../history/m0-t500-closure.md).

## S7 Closure Record

[Evidence](../etc/evidence/t500-reopened.md) and [closure](../history/m0-t500-s12-closure.md).

## S8 Closure Record

[Evidence](../etc/evidence/t500-reopened.md) and [closure](../history/m0-t500-s12-closure.md).

## S9 Closure Record

[Evidence](../etc/evidence/t500-reopened.md) and [closure](../history/m0-t500-s12-closure.md).

## S10 Closure Record

[Evidence](../etc/evidence/t500-reopened.md) and [closure](../history/m0-t500-s12-closure.md).

## S11 Closure Record

[Evidence](../etc/evidence/t500-reopened.md) and [closure](../history/m0-t500-s12-closure.md).

## S12 Closure Record

[Evidence](../etc/evidence/t500-reopened.md) and [closure](../history/m0-t500-s12-closure.md).

## S13 Closure Record

[Evidence](../etc/evidence/t500-s13.md).

## S14 Closure Record

[Evidence](../etc/evidence/t500-s14.md).

## S15 Closure Record

[Prior baseline](../etc/evidence/t500-s14.md) and [closure](../history/m0-t500-s15-closure.md).

## S16 Closure Record

[Evidence](../etc/evidence/t500-s16.md).

## S17 Closure Record

[Evidence](../etc/evidence/t500-s17.md).

## S18 Closure Record

[Prior baseline](../etc/evidence/t500-s17.md) and [closure](../history/m0-t500-s18-closure.md).

## S19 Closure Record

[Evidence](../etc/evidence/t500-s19.md).

## S20 Closure Record

[Evidence](../etc/evidence/t500-s20.md).

## S21 Closure Record

[Evidence](../etc/evidence/t500-s21.md).

## S22 Closure Record

[Evidence](../etc/evidence/t500-s22.md).

## Prior work

T500 S22 is closed. T500 remains open.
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
unattributed. S23 is reviewing the seven temporary exports.
Retain the SP3 redirector on IRQ 3.

[T500 S18 closed](../history/m0-t500-s18-closure.md)
as research only. The
[modern Windows services proposal](../proposals/proposal-mvdm-native-host-services-001.md)
is first in the [Queue](QUEUE.md) and has not been admitted.

The multitask review reached [B2](../history/m0-t500-s14-closure.md)
and [worker ownership](../history/m0-t500-s15-closure.md).
[DOS service regressions](../etc/evidence/t500-s17.md) cover environment
transfer, replay and handle allocation, lookup and release.
[Windows 95 environment repair](../history/m0-t500-s16-closure.md) and
[verification](../etc/evidence/t500-s16-results.json) cover the VMM overwrite.
Other intermittent editor symptoms have no proven common cause. The
[seven temporary dependencies](../etc/evidence/t500-reopened.md) from
S12 remain unapproved. See the [Queue](QUEUE.md).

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
235BCB10-8582-47D6-996D-124CAC58D83B ([S15 cumulative Full](../etc/evidence/t500-s15-results.json),
1077 unit runs, Full 38/38, zero production files since Full).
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
The non-guest census after error exclusions is 3096 points and 33145 lines.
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

- [T500](../history/m0-t500-closure.md) Host, addon and guest dependency review.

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
