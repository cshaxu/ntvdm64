# Project Status

## Current Work

**Active: M0 T513 S42** — Final reconciliation and acceptance plan.

## Active Packet

| Field | Record |
| --- | --- |
| Identifier Mode | M0 T513 S42 Ordinary Mode, P1 |
| Candidate Proposal | [Remaining sequence](../proposals/proposal-layer-quality-architecture-002.md) |
| Admission And Approval | Owner closed S41 and requested S42 final audit and closure plan. |
| Objective | Reconcile A–F and scoped addons against the admission tree. |
| Non-goals | No product changes, queue admission or claim of complete functional parity. |
| Reference Baseline | b999a4e036 to 5043ea5a1d. |
| Files And ABI Surface | Actual dependency graph, shared contracts and published components. |
| Applicable Rules | Eight quality principles, mirror rules and scoped receipt reuse. |
| Verification | Git census, ownership review, S40 Full and S41 addon coverage, manifest hashes. |
| Expected Markers | Each component and each gap has a disposition with evidence. |
| Asset Needs | Existing releases, receipts and source records. |
| Reporting Requirements | [S42 reconciliation](../etc/evidence/t513-host-closures.md#s42-reconciliation). |
| Stop Conditions | Report contradictions and missing coverage before acceptance. |
| Exit Criteria | Final review, documented handoffs, owner acceptance, governance and Git synchronization. |
| Original Owner Request | Close S41, admit S42 and present the T513 closure plan. |
| Similar-Issue Sweep | Transferred reviews, intermittent failures and inherited implementations. |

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

APP_VERSION0.0.483, protocol68, CCPU and 13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Current host package is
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
