# Project Status

## Current Work

**Active: M0 T492 S8** — unit-test ownership, assertion coverage and test simplification.
The owner rejected the initial S8 delivery and directed unit cleanup first.
The original [31-gate verification](../etc/evidence/t492-s8/final-verification.json)
is performance and coverage evidence. The compatibility and integration
gate review waits until the unit work is complete. Product and Full now
share the unit gate, verified in [P119](../etc/evidence/t492-s8/audit.md#p119-unit-catalogs-and-delivery-entry-points).
The [P124 audit](../etc/evidence/t492-s8/audit.md#p124-unit-phase-final-ownership-and-coverage-checks)
completes the unit phase. All 1,389 DIR entries are dispositioned, all 239
audited C unit entry sources are reachable from the default build graph,
and Product and Full executed the same 561 passing unit identities. The
integration phase and complete Full runtime target remain open in S8.

## Active Packet

| Packet field | Admitted scope |
| --- | --- |
| Candidate Proposal | [Test coverage and Full reuse](../proposals/proposal-test-coverage-and-full-reuse-001.md). |
| Identifier Mode | M0 T492 S8; Ordinary Mode; owner-directed rework. |
| Admission And Approval | Owner rejects P22 acceptance, requires unit test cleanup first and matching production/test component layout. |
| Objective | Match unit-test ownership to src, preserve meaningful component assertions and simplify duplicate checks and setup. |
| Non-goals | No production, protected mirrors or guest changes. Full integration redesign and complete regression wait until unit work is complete. |
| Reference Baseline | P22 bd5301b94; S7 host publication; P22 Full has 31 passing gates and exceeds ten minutes. |
| Files And ABI Surface | Unit fixture sources, their build and runner callers, coverage evidence and documentation. |
| Applicable Rules | Test scope and dependencies, architecture, coding, execution and documentation. |
| Verification | Reconcile executables and named cases by source component, verify layer-specific behavior, and run the common complete unit suite with preparation, cached build and execution timings. |
| Expected Markers | Exact component paths, distinct assertions, explicit removal and replacement mapping and passing focused receipts. |
| Asset Needs | Existing test inputs and cached build graphs. |
| Reporting Requirements | Separate counts for sources, actual executable cases, architecture variants, gaps, moves and reductions. Report wall time, component totals and slow cases. |
| Stop Conditions | Lost unique coverage, unresolved ownership or changes outside test scope. |
| Exit Criteria | Unit tree matches src ownership and coverage is explained. Next verify default Full in at most 600 seconds including preparation and cleanup before closing S8. |
| Original Owner Request | Clean, simplify and consolidate unit tests first; match the production component structure and verify assertions at the correct layer. |
| Similar-Issue Sweep | Check legacy alias directories, observation and mixed integration runners for unit cases. |

## Completed S7 Packet

| Packet field | Admitted scope |
| --- | --- |
| Candidate Proposal | [Windowed DOS display continuity](../history/m0-t492-s7-window-continuity-proposal.md). |
| Identifier Mode | M0 T492 S7; Ordinary Mode. |
| Admission And Approval | Owner admits the repair and isolated acceptance matrix, then explicitly authorizes publishing all thirteen host images and the manifest to assets/release and O:/WINNT/SYSTEM32. |
| Objective | Preserve the last committed frame across temporary graphics-buffer release and frontend handoff. |
| Non-goals | No original guest rebuild, fixed delays, or changes to the user's installed Windows directories. Guest verification uses isolated copies. |
| Reference Baseline | S6 commit 04f20a10b and package DA8E38A8-A4D8-4349-A226-785DA5875E32. |
| Files And ABI Surface | SoftPC graphics buffer release, compat publication, NTCON presentation and input. NTSRV only if existing lifecycle notifications prove insufficient. |
| Applicable Rules | Execution, coding, architecture and documentation rules. |
| Verification | Private-desktop [window/frame witnesses and delivery status](../etc/evidence/t492-s1/s7-window-continuity.md), native PE and DOSONLY controls, and current host delivery gates. |
| Expected Markers | Continuous existing window for DOS launch and exit, and observed cleanup for true Console return or failure. |
| Asset Needs | Isolated copy of O:/W31, existing EDIT.COM, QBASIC.EXE and EDIT.EXE, and independently staged host package. |
| Reporting Requirements | Mirror point/line delta, actual handoff evidence, retained lifecycle behavior and delivery state. |
| Stop Conditions | Unapproved mirror expansion, original guest edits, or unresolved ownership or cleanup. |
| Exit Criteria | Verified window continuity and true retirement, with existing keyboard and mouse lifecycle preserved and required delivery gates complete. |
| Original Owner Request | Repair intermittent black flashes starting and exiting DOS editors inside the Win3.1 DOS window. |
| Similar-Issue Sweep | Same and different connection handoff, resize, text transitions, cancellations, publisher failure and worker exit. |

## S1 Closure Record

[Script inventory and plan](../etc/evidence/t492-s1/plan.md).

## S2 Closure Record

[Script retirement dispositions and delivery plan](../etc/evidence/t492-s1/plan.md).

## S3 Closure Record

[PowerShell migration](../etc/evidence/t492-s1/s3-closure.md).

## S4 Closure Record

[Runtime optimization](../etc/evidence/t492-s1/s4-closure.md).

## S5 Closure Record

[Migration closure and Full evidence](../etc/evidence/t492-s1/s5-closure.md).

## S6 Closure Record

[Final delivery](../etc/evidence/t492-s1/s6-shared-classifier.md) records
commit 04f20a10b, both publication locations, and Full 36/36. The proposed
VxD option remained deferred after the owner selected host-side routing.

## S7 Closure Record

[Window continuity delivery](../etc/evidence/t492-s1/s7-window-continuity.md)
records commit ccb4047b4, dual publication, Full 36/36 and the dedicated
window/input/lifetime results. The owner accepts S7 closure and admits S8.

## S8 Initial Verification Record

The [ordered audit](../etc/evidence/t492-s8/audit.md) covers 1,398 baseline
test files and the roles of 119 external candidates. On the same S7 host
and addon binaries, [Full](../etc/evidence/t492-s8/final-verification.json)
passed 31/31 across the initial run and a scoped continuation. Passing gate
time fell from 2,107.406 to 1,546.137 seconds. The combined Win3.1 enhanced
and Win95 gates used two guest starts in place of six. Production sources,
original guest and host publication hashes are unchanged.

## S9 Closure Record

[Addon rename delivery](../etc/evidence/t492-s1/s9-addon-rename-delivery.md)
records the owner-directed early delivery in commit 52f809f29.

## Current Technical Baseline

APP_VERSION0.0.483, protocol67; CCPU and 13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Current S7 publication package is
EB51321D-A58B-4675-B206-18B687A93519. All 13 host images match assets/release
and O:/WINNT/SYSTEM32 (26 hashes); its [Full verification](../etc/evidence/t492-s1/s7-final-verification.json)
passed 36/36 in one run. The [S7 closure](../etc/evidence/t492-s1/s7-window-continuity.md)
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
The73-member guest archive is unchanged. Under S11, addons and setup tools
are excluded from O:/WINNT and winnt.zip; their release artifacts remain in
assets/release and entrypoints under tools.
Source baseline: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Non-guest mirrors:1417 files,878 byte-identical,1181 identical after evidenced
#error exclusions,236 different,1757 points/32632 changed lines (T491 integration +5 points/-40 lines).
Raw newline, EOF and #line differences count. S13 measured delta +4 points/+8
lines; separately corrected stale ntstubs.c accounting by +1 point/+4 lines.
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

- [T492](../history/m0-t492-closure.md): script migration and Full 36/36.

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
owner-closed. T492 S6 closed after DOS re-entry delivery. S7 closes after
window continuity delivery. S8 is in owner-directed rework. [S9 is closed](../etc/evidence/t492-s1/s9-addon-rename-delivery.md). S10 and S11 remain planned.
