# Project Status

## Current Work

**Active: M0 T492 S8** — test coverage audit and Full environment reuse.
Ordinary Mode. The owner closes S7 and admits auditing all unit/integration
tests, removing needless duplication, correcting their placement and reusing
compatible guest sessions. S7's published package passed Full 36/36.

S8 [ordered audit](../etc/evidence/t492-s8/audit.md): 1,398/1,398 baseline files
reviewed for purpose/coverage. WOW instrumentation and app dispositions remain open.
RPC and native host fixtures reclassified; 22 duplicate service selections,
one Console process launch and six unused default build artifacts removed.
Service50, close3, Console, controls42 and affected font/GDI/input cases pass.
Optional native-button research fails its old host hypothesis and is not
claimed as product acceptance. WAV and MIDI now pass in one isolated session
per Windows version. Both audio gates passed, with the initial Win95 MIDI
endpoint failure and targeted retry preserved. Four audio boots are now two.
The combined desktop/fullscreen and audio gates passed for both systems,
reducing six boots to two and 794.183 to 294.805 seconds of passing gate time.
Three test placements are corrected and five historical test sources or
scripts retired. P7 preserves six keyboard return scenarios in the shared
fixture and verifies component-test moves. P8 retires two stale direct-build
recipes and passes all 11 command path cases in the cached target. P9 relocates
six offline Win95 setup checks to tool coverage and verifies seven invocations
without launching a guest. P10 moves the Win1.01/Win2.03 setup check to
tool coverage and records the current UNAPPLY residue. P11 completes
lib-nxvm test classification and consolidates 25 registrations while
preserving the two desktop integrations. P12 completes the lib-win32
inventory. P13 reconciles 147 unchanged fixtures against exact prior source
and current build or runner references. P14 combines the startup and font
component gates under one build and verifies all four selected cases.
P15 relocates four offline tool checks and their shared helper, and
records the next group of integration purposes. P16 relocates the Win95
instruction fixtures and verifies the IOS, RMM and COMPAT95 cases.
P17 separates WOW edit component tests from guest coverage and updates
the word-break fixture to the XP ABI. P18 removes four obsolete observation
sources and two unused fixture targets, with both retained targets building.
P19 separates the WOW output component cases from Win16 GDI execution
and verifies both paths. P20 completes the baseline census, removes
unused test instrumentation and verifies both creation fixtures.
P21 completes all fifty follow-up dispositions, validates four fixture
placements and removes six duplicate native selections. The final
cached build, dual-location package check and unfiltered Full remain
outstanding.

The [T492 follow-on plan](../etc/operations/t492-follow-on-plan.md) schedules
Full runtime optimization as S8, addon renames as S9, C1 host API cleanup as
S10, and the C tool audit as S11.

## Active Packet

| Packet field | Admitted scope |
| --- | --- |
| Candidate Proposal | [Test coverage and Full reuse](../proposals/proposal-test-coverage-and-full-reuse-001.md). |
| Identifier Mode | M0 T492 S8; Ordinary Mode. |
| Admission And Approval | Owner admits all-test audit, appropriate unit/integration placement, redundant-test removal and shared integration environments. |
| Objective | Preserve necessary coverage with fewer redundant checks, staged copies and guest boots. |
| Non-goals | No original guest or protected production-source changes; no weakened assertions or passing unexecuted cases. |
| Reference Baseline | S7 ccb4047b4, package EB51321D-A58B-4675-B206-18B687A93519, Full 36/36. |
| Files And ABI Surface | test, test build selectors and verification runners; no product ABI change planned. |
| Applicable Rules | Architecture, coding, execution, documentation and test scope rules, with the owner's S8 classification and reuse requirements. |
| Verification | Per-change targeted checks and final Full coverage/timing comparison on unchanged product identity. |
| Expected Markers | Ordered inventory, explicit retained coverage mappings, per-scenario results, reduced redundant guest startup and measured runtime. |
| Asset Needs | Existing immutable guest media, isolated Windows copies and existing native observers. |
| Reporting Requirements | Files reviewed/total, test-family dispositions, coverage retained/merged, guest starts and timing before/after. |
| Stop Conditions | Missing unique coverage, unsafe shared-state coupling, or required changes outside this admitted scope. |
| Exit Criteria | Inventory dispositioned, necessary coverage preserved, final verification passed and applicable delivery complete. |
| Original Owner Request | Audit all unit/integration tests; avoid needless repetition and reuse compatible Windows sessions instead of repeatedly booting them. |
| Similar-Issue Sweep | Duplicate fixtures, stale callers, misplaced environmental tests, repeated media staging, boot and cleanup, and contaminated shared sessions. |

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
window continuity delivery; S8 is admitted and S9-S11 remain planned.
