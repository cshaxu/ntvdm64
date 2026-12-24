# Project Status

## Current Work

**Active: M0 T514 S8** — Shared Lib/KVM migration and NTCON reconstruction.

## Active Packet

| Field | Record |
| --- | --- |
| Identifier Mode | M0 T514 S8 Ordinary Mode, P69–P75 |
| Candidate Proposal | [Shared Lib/KVM and NTCON](../proposals/proposal-shared-lib-kvm-001.md) |
| Admission And Approval | Owner directed this task ahead of queued work and authorized S1–S8. |
| Objective | Consolidate generic Win32 mechanisms and shared product rules without reverse dependencies. |
| Non-goals | No emulator import, local upstream patches, mirror changes or product ownership in B/C1. |
| Reference Baseline | S2 package t514s2e, SoftPC b1e72c7ba0983c043c4b86f0879a1c40751d3522. |
| Files And ABI Surface | Shared Lib/KVM, NTCON, worker and frontend I/O, build, tests and governance. |
| Applicable Rules | Eight quality principles, zero upstream drift, independent builds, scoped delivery. |
| Verification | Physical viewport, cursor and repaint witness, service and channel lifetimes, host contracts. |
| Expected Markers | Reproducible inputs and explicit owners for each service, witness and transition. |
| Asset Needs | Frozen Git objects for import only, released images and isolated guest copies. |
| Reporting Requirements | [S1 audit](../proposals/proposal-shared-lib-kvm-001.md#s1-baseline), separate shared and local costs and measured performance. |
| Stop Conditions | Unresolved shared defects, coverage loss, disk floor or ownership conflicts. |
| Exit Criteria | One physical KVM implementation with equivalent display, hotkeys and root restore. |
| Original Owner Request | Replace lib-nxvm, rebuild NTCON from empty, unify text production and deliver through standard scripts. |
| Similar-Issue Sweep | Native and embedded consumers, hotkeys, acknowledgements, guest fonts and worker changes. |

## S8 Delivery Record

[P69–P75](../etc/evidence/t514-s1.md#s8-p69-p75-shared-services-and-binding-ownership)
Large t514p75a passed 47/47. Both destinations verified. Production -7,
integration -49 and build +17. No mirror or frozen import change.

[P66–P68](../etc/evidence/t514-s1.md#s8-p66-p68-shared-lib-adoption)
Large t514p68a passed 47/47 after scoped retry. Both destinations verified.
Local production -69, frozen Lib +131, combined production +62.

[P59–P65](../etc/evidence/t514-s1.md#s8-p59-p65-input-and-native-handoff) passed Large t514p65d, 47/47, with both destinations verified.
Protocol 83 and I/O v41. Against P58, production shrank by 56 lines,
including NTCON 1368 to 1325. The 1000-line target remains unmet.
No C1/C2 changes.

[P56](../etc/evidence/t514-s1.md#s8-p56-ntcon-and-kvm-overlap) informs
[P57](../etc/evidence/t514-s1.md#s8-p57-shared-refresh). The O volume recovered above
275 GiB. [P58](../etc/evidence/t514-s1.md#s8-p58-interface-cutover) follows
Session surface ownership under the approved interface input semantics.

[P50-P55](../etc/evidence/t514-s1.md#s8-p50-p55-kvm-authority-and-handoff)
delivered protocol 82 and v40. KVM owns leaf delivery and freeze state.
DOS acquires one page per handoff. t514p55b from-B Large passed 47/47
and 707 selected unit runs. Both sites verified. NTCON 1369, production
-61, tests +18. The 1000-line challenge remains open.

[P46-P49](../etc/evidence/t514-s1.md#s8-p46-p49-input-ownership) delivered
protocol 81 and v39 with consuming reads and ordered key returns. t514p49c
from-B Large passed 47/47 and 707 selected unit runs. Both sites verified.
NTCON 1412 lines, production -143, tests -201. S8 remains open.

[P37–P45](../etc/evidence/t514-s1.md#s8-p37-p45-frame-and-snapshot-split) delivered protocol 80 and v38 without NTCON private Console buffers. t514p45a from-B Large passed 47/47 with both sites verified. NTCON measures 1522 lines, above the 1000-line challenge.

[P32–P36](../etc/evidence/t514-s1.md#s8-p36-delivery) unified KVM frame ownership and Console handoff. t514p36a from-B Large passed 47/47. Both sites verified. NTCON remains above the 1000-line target.

[P28–P31](../etc/evidence/t514-s1.md#s8-p31-delivery) delivered v37 and RPC 79. t514p31f from-B Large passed 47/47 plus eight frontend cases. Both sites verified.

[P27](../etc/evidence/t514-s1.md#s8-p27-kvm-reuse-audit) audited route selection, lease lifetime, delivery and screen ownership against P26. P27 retained t514p26a.

[P26](../etc/evidence/t514-s1.md#s8-p26-frozen-refresh) imported SoftPC f83883e2 unchanged. t514p26a from-A Large passed 47/47 with both sites verified.

[P20–P25](../etc/evidence/t514-s1.md#s8-p20p25-vga-output-and-console-handoff)
selected BIOS text at startup and deferred VGA copies. t514p25b Large
passed 47/47 at both destinations. NTCON retains private pages for XP
Console access and native transactions. No hidden DOS Console.

[P19](../etc/evidence/t514-s1.md#s8-p19-shared-component-refresh-and-frame-only-audit) imported SoftPC 347f13be unchanged. t514s8p19c from-A Large passed 47/47, both sites verified.

[P11–P18 reconstruction](../etc/evidence/t514-s1.md#s8-p11p18-ntcon-reconstruction) reached 1550 NTCON lines, production -136. Supplementary checks rejected t514s8p18a before commit. After verified rollback and correction, all eight selected transport cases passed and t514s8p18b passed 47/47 from-B Large with both destinations verified.

Owner approved an empty-directory NTCON reconstruction at bf291f3bda.
P11–P12 freeze v35 behavior and the 1684-line baseline. P13–P16 rebuild
the entry, KVM owner, input, grid and pipe transactions and examine
handoff costs. P17 reconciles size, performance and eight quality checks.
P18 verifies the final layered Large package and publishes both targets.
Keep source trees frozen, preserve C1/C2 and count all affected components.

P3 refreshed all four trees at SoftPC f24801f84d6bd267dc2217c992a90682b9de4a90. [Import evidence](../etc/evidence/t514-s1.md#s8-p3-frozen-import) records 47/47 from-A Large and dual publication for t514s8p3a. Owner approved P4–P10 against 6817bdeb63. [P4–P10 evidence](../etc/evidence/t514-s1.md#s8-p4p10-compact-publication) records v35 compact publication, private page reuse and VGA copy removal. t514s8p10a from-B Large passed 47/47 after a scoped retry for stage cleanup and four pending gates. Both destinations matched. Net production -62 lines, NTCON 1684 against the 1000-line challenge.

[Previous combined verification](../etc/evidence/t514-s1.md) passed 47/47 in
t514s8e, from-B Large with both destinations verified. The 1688-line
frontend exceeds the challenge. Retain the recorded performance and
interactive Terminal qualifications for owner review.

## S7 Closure Record

[Scoped ACK and lease](../etc/evidence/t514-s1.md) integrated for combined S8 verification.

## S6 Closure Record

[Native W transactions](../etc/evidence/t514-s1.md) integrated for combined S8 verification.

## S5 Closure Record

[Logical grid capture](../etc/evidence/t514-s1.md) integrated for combined S8 verification.

## S4 Closure Record

[Broker input](../etc/evidence/t514-s1.md) integrated for combined S8 verification.

## S3 Closure Record

[KVM frontend](../etc/evidence/t514-s1.md) integrated for combined S8 verification.

## S2 Closure Record

[Exact import and build](../etc/evidence/t514-s1.md) verified at the
approved pin. Large from-A t514s2e passed 47/47 with both destinations
verified. S3 P1 isolated a viewport mismatch before production cutover.

## S1 Closure Record

Owner accepted the [keyboard fidelity resolution](../etc/evidence/t514-s1.md)
and authorized the new frozen revision. Host ownership changes isolate
input. Worker handoff within Raw Console keeps the same reader.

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

APP_VERSION 0.0.484, protocol 78, CCPU and 13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Current host inputs match [T513 S40](../etc/evidence/t513-s40.md). T508 used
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
