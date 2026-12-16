# Project Status

## Current Work

**Active: M0 T497 S22** — Code architecture and performance optimization

S22 covers src/lib-win32 and its unit and integration test code. Follow the
[three-group schedule](../proposals/proposal-code-architecture-performance-001.md#execution-order)
in order. All groups cover project src and test code outside mirrors, NXVM
and addons. Windows 9x driver consolidation belongs to the separate worktree.

## Active Packet

| Field | Scope |
|---|---|
| Identifier Mode | M0 T497 S22, Ordinary Mode. Group one complete. Next scope is layer A, pending start. |
| Candidate Proposal | [Code architecture and performance](../proposals/proposal-code-architecture-performance-001.md) |
| Admission And Approval | Owner directed T497 for architecture and performance on 2026-12-15. |
| Objective | Review layer A primitives and consumer tests, remove repeated validation, state and conversions where the owning boundary already enforces them. Measure the affected paths. |
| Non-goals | Exclude mirrors, addons and NXVM. Keep endpoint policy at the owner. |
| Reference Baseline | S21 P1 published AF6D44A0, no mirror modifications in T497. |
| Files And ABI Surface | src/lib-win32, test/lib-win32 and associated integration fixtures. Preserve external ABI, error codes and ownership. |
| Applicable Rules | Execution and coding rules, design and architecture boundaries, source policy and documentation governance. |
| Verification | Reconcile build consumers, paired measurements and negative cases. Cached build, publication and unit checkpoint. Targeted primitive lifetime cases, Full at 30 distinct production files and every S closure. |
| Expected Markers | Complete coverage map, complexity and lifetime review, equivalent outcomes and separate product and test cost measurements. |
| Asset Needs | Cached host build and verified publication. Use isolated identified packages for runtime work. |
| Reporting Requirements | Self-audit each batch and component. Count decoupling, layers, per-function complexity, redundant checks, line changes, file splits and consolidation. Report measured effects and unresolved issues. No speed claim from complexity or a microbenchmark alone. |
| Stop Conditions | Recheck scope before product edits, conflicting ownership or ABI changes. Preserve current behavior and avoid speculative state or additional dispatch layers. |
| Exit Criteria | Review all lib-win32 files and selected tests. Record adopted and rejected optimizations, passing applicable gates and reviewed delivery. |
| Original Owner Request | Review non-addon src components in directory order with corresponding unit and integration test code, then optimize whole layers bottom-up and finally the integrated system. |
| Similar-Issue Sweep | Check binding setup, duplicate size passes, conversion, lifetime and cleanup across consumer and fixture variants. |

## S9 Closure Record

[Withdrawn before admission](../etc/evidence/t497-s6-s9-withdrawal.md). No execution.

## S8 Closure Record

[Withdrawn before admission](../etc/evidence/t497-s6-s9-withdrawal.md). No execution.

## S7 Closure Record

[Withdrawn before admission](../etc/evidence/t497-s6-s9-withdrawal.md). No execution.

## S6 Closure Record

[Withdrawn before admission](../etc/evidence/t497-s6-s9-withdrawal.md). No execution.

## S21 Closure Record

[wow32-dll](../history/m0-t497-s21-closure.md) closed after [P1 Full](../etc/evidence/t497-s21-p1.md).

## S20 Closure Record

[worker-base](../history/m0-t497-s20-closure.md) closed after [P1 Full](../etc/evidence/t497-s20-p1.md).

## S19 Closure Record

[vjoy-dll](../history/m0-t497-s19-closure.md) closed after [P1 Full](../etc/evidence/t497-s19-p1.md).

## S18 Closure Record

[vdmredir-dll](../history/m0-t497-s18-closure.md) closed after [P1 Full](../etc/evidence/t497-s18-p1.md).

## S17 Closure Record

[run16-exe](../history/m0-t497-s17-closure.md) closed after [P1 Full](../etc/evidence/t497-s17-p1.md).

## S16 Closure Record

[ntvwm-exe](../history/m0-t497-s16-closure.md) closed after [P1 Full](../etc/evidence/t497-s16-p1.md).

## S15 Closure Record

[ntvdmd-dll](../history/m0-t497-s15-closure.md) closed after [P1 Full](../etc/evidence/t497-s15-p1.md).

## S14 Closure Record

[ntvdm-exe](../history/m0-t497-s14-closure.md) closed after [P1 Full](../etc/evidence/t497-s14-p1.md).

## S13 Closure Record

[ntsrv-exe](../history/m0-t497-s13-closure.md) closed after [P1 Full](../etc/evidence/t497-s13-p1.md).

## S12 Closure Record

[ntmon-exe](../history/m0-t497-s12-closure.md) closed after [P1 Full](../etc/evidence/t497-s12-p1.md).

## S11 Closure Record

[nthook-dll](../history/m0-t497-s11-closure.md) closed after [P1 Full](../etc/evidence/t497-s11-p1.md).

## S10 Closure Record

[NTCON](../history/m0-t497-s10-closure.md) closed after [P1 Full](../etc/evidence/t497-s10-p1.md).

## S5 Closure Record

[Win32](../history/m0-t497-s5-closure.md) closed after [P1 Full](../etc/evidence/t497-s5-p1.md).

## S3 Closure Record

[Frontend](../history/m0-t497-s3-closure.md) closed after [P1 Full](../etc/evidence/t497-s3-p1.md).

## S2 Closure Record

[Compat](../history/m0-t497-s2-closure.md) closed after [P13 Full](../etc/evidence/t497-s2-p13.md).

## S1 Closure Record

[Common](../history/m0-t497-s1-closure.md) closed after [P6 Full](../etc/evidence/t497-s1-p6.md).

## S4 Closure Record

[Withdrawn before admission](../etc/evidence/t497-s4-withdrawal.md) by owner
direction. No S4 execution or acceptance. S5 remains lib-win32.

## Previous closures

[T495 closed](../history/m0-t495-closure.md) by owner direction after S17 P192.
The T495 closure [effective XP count](../history/m0-t495-s17-closure.md#effective-scope-after-p192) is 1582 groups / 7274 lines in 238 files.

[T496 closed](../history/m0-t496-closure.md). The owner confirmed all
manual acceptance, including the S13 fresh-install and cold-boot scope.
[S12](../history/m0-t496-s12-closure.md) records the refresh tests. The Windows 9x
driver consolidation proposal remains in the [queue](QUEUE.md).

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

APP_VERSION0.0.483, protocol67; CCPU and 13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Current assets/release package is
AF6D44A0-98FA-43F9-AE8F-951BE2F2052F ([T497 S21 P1](../etc/evidence/t497-s21-p1.md),
1075 units, Full 37/37, 0/30 since Full).
[S20 P1](../etc/evidence/t497-s20-p1.md) assets DCAE4CEE. [S19 P1](../etc/evidence/t497-s19-p1.md) assets 29AF86CE. [S18 P1](../etc/evidence/t497-s18-p1.md) assets BE88A5E9. [S17 P1](../etc/evidence/t497-s17-p1.md) dual 73709731. [S16 P1](../etc/evidence/t497-s16-p1.md) dual D8F0FDAF. [S15 P1](../etc/evidence/t497-s15-p1.md) dual CEC29563. [S14 P1](../etc/evidence/t497-s14-p1.md) dual AD472916. [S13 P1](../etc/evidence/t497-s13-p1.md) dual E53E89BC. [S12 P1](../etc/evidence/t497-s12-p1.md) dual E2B97C84. [S11 P1](../etc/evidence/t497-s11-p1.md) assets CE142417. [S10 P1](../etc/evidence/t497-s10-p1.md) dual 3CDEC8D8. [S5 P1](../etc/evidence/t497-s5-p1.md) dual 83182A27. [S3 P1](../etc/evidence/t497-s3-p1.md) assets 74CBEB88. [S2 P13](../etc/evidence/t497-s2-p13.md) assets DA7BB86F. [P12](../etc/evidence/t497-s2-p12.md) Full. [P11](../etc/evidence/t497-s2-p11.md) dual 5CED035E. [P10](../etc/evidence/t497-s2-p10.md) Full F54300E1. [P9](../etc/evidence/t497-s2-p9.md) assets 4E20C5F6. [P8](../etc/evidence/t497-s2-p8.md) assets 495BC1D9. [P7](../etc/evidence/t497-s2-p7.md) dual 86753076. Earlier Full
[P6](../etc/evidence/t497-s2-p6.md) 7F226662, cumulative 37/37.
Previous package was 43055BE0-A90F-4042-AFBE-1B0967EC81D2 ([P192](../etc/evidence/t495-s17-p192.md), 1079 unit runs, cumulative Full 37/37). Earlier packages include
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
Raw newline, EOF and #line differences count. S13 changed no mirror bytes.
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
