# Project Status

## Current Work

**Active: M0 T498 S12** — Codex execution efficiency on the independent worktree.
T497 remains with main. [S11 closure](../history/m0-t498-closure.md) stands.
No deferred driver delivery is claimed. No shared deployment or integration.

## Active Packet

| Field | Record |
| --- | --- |
| Identifier Mode | M0 T498 S12, Ordinary Mode, [P1 baseline](../etc/evidence/t498-s12-costs.md) in progress. |
| Admission And Approval | Owner reopens T498 on 2026-12-15 for workflow investigation and corrective work. |
| Candidate Proposal | [Execution efficiency](../proposals/proposal-execution-efficiency-001.md) |
| Objective | Reduce repeated actions, CPU work and elapsed time without reducing detection. |
| Non-goals | No product, mirror, driver, guest, user installation or main-tree edits. |
| Reference Baseline | d51b5abb1 on 5049728f1. [Prior acceptance](../etc/evidence/t498-s11-acceptance.md). |
| Files And ABI Surface | Execution rules, verification drivers, build and test orchestration, evidence. No product ABI. |
| Applicable Rules | [Execution](../rules/EXECUTION.md), [coding](../rules/CODING.md), [documentation](../rules/DOCUMENT.md). |
| Verification | Documentation governance, action inventory, paired runs, error controls, resource and coverage comparison. |
| Expected Markers | Per-action counts, critical path, unchanged required case identities, failure propagation, elapsed and CPU cost. |
| Asset Needs | Tracked receipts, isolated build caches and approved private fixtures only. |
| Reporting Requirements | Separate measured savings, estimates, mandatory work, unrun cases and owner decisions. |
| Stop Conditions | Stop a candidate on weaker coverage, stale identity, shared-writer conflict or unexplained outcome. |
| Exit Criteria | Reproduce waste before implementation. Accept measured improvements against equivalent controls and complete applicable delivery gates before closure. |
| Original Owner Request | Audit repeated T/S/P work, prune unnecessary gates and tests, then improve parallel and serial scheduling. |
| Similar-Issue Sweep | Local and CI entrypoints, retry, packaging, unit profiles, guest copies, reporting and cleanup. |

[T495 closed](../history/m0-t495-closure.md) by owner direction after S17 P192.
The [effective XP count](../history/m0-t495-s17-closure.md#effective-scope-after-p192) is 1582 groups / 7274 lines in 238 files.

[T496 closed](../history/m0-t496-closure.md). The owner confirmed all
manual acceptance, including the S13 fresh-install and cold-boot scope.
[S12](../history/m0-t496-s12-closure.md) records the refresh tests.

## S11 Closure Record

[Six quality reviews and guest results](../etc/evidence/t498-s11-acceptance.md) include intermittent Windows 98 DOS pair timeouts. Eight drivers published in this worktree only.

## S10 Closure Record

[Eight-file cutover](../etc/evidence/t498-s10-cutover.md) records P3 publication and deployment tests.

[Me directory tables](../etc/evidence/t498-s10-me-cds.md) records the P2 investigation.

[Core exit gate](../etc/evidence/t498-s10-core-exit.md) records results and limits.

## S9 Closure Record

Tests delivered at 115f136233, rebased as 27c80f6358. The timer change was withdrawn.

[Timer lifetime](../etc/evidence/t498-s9-timer.md) records results and limits.

## S8 Closure Record

Delivered at bc5fdf7fab.

[LFN namespace](../etc/evidence/t498-s8-namespace.md) records results and limits.

## S7 Closure Record

Delivered at d29a27e8bc.

[LFN execution](../etc/evidence/t498-s7-execution.md) records results and limits.

## S6 Closure Record

Mechanical split delivered at a06caffca3.

[LFN layout](../etc/evidence/t498-s6-lfn.md) records the identical binaries and wire checks.

## S5 Closure Record

FAT delivery 027e9038ce.

[FAT evidence](../etc/evidence/t498-s5-fat.md) records the private disk and Win95 checks.

## S4 Closure Record

Prototype delivery 5c9d886aa1. Release selection remains deferred pending DOS box and package acceptance.

[Candidate evidence](../etc/evidence/t498-s4-core.md) records the prototype and outstanding acceptance work.

## S3 Closure Record

S3 work delivered at 506260f026 and a6c851486a. Me lifecycle and intermittent sharing remain open for S11 comparison.

[JFT review](../etc/evidence/t498-s3-jft.md) records the smaller resident image and the Win98 sharing failure. [Startup review](../etc/evidence/t498-s3-p2.md) records IOS preflight, discardable parsing and the guest follow-up.

## S2 Closure Record

[Baseline and controls](../etc/evidence/t498-s2-baseline.md) delivered and
remote-verified at 4988ef53f7. The owner confirmed the three-system scope of Windows 95, 98 and Me.

## S1 Closure Record

[Admission and survey](../etc/evidence/t498-s1-admission.md) and the eleven-stage proposal
were reviewed and pushed at 819ec713f4. Both documentation checks and diff
checks passed. Planning only, no affected binary or runtime acceptance.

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
VCDEX.DLL and VJOY.DLL. Current host package is
43055BE0-A90F-4042-AFBE-1B0967EC81D2 ([P192](../etc/evidence/t495-s17-p192.md), 1079 unit runs, cumulative Full 37/37). Earlier packages include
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
