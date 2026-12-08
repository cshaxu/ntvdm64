# Project Status

## Current Work

**Active: M0 T492 S13** — integration coverage and Full runtime.
Current priority is the [release integration coverage audit](../etc/evidence/t492-s13-integration-coverage.md).
Continue the timing work after coverage dispositions and missing witnesses are established.
The [S12 receipt](../etc/evidence/t492-s12-final-verification.json) records
597 passing unit executions and Full 30/30 on the unchanged release.
The [S9 re-audit](../etc/evidence/t492-s1/s9-addon-rename-delivery.md#read-only-closure-review)
confirmed both released addons and all five installation copies. S8's
[unit phase](../etc/evidence/t492-s8/audit.md#p124-unit-phase-final-ownership-and-coverage-checks)
and the initial integration consolidation are delivered. The owner transferred
the remaining integration work and 600-second Full target to planned S13.
S10 P1 removes two original x86 RTL assembler objects from the production
worker archive in favor of the reached NTDLL exports. The [provider audit
and P1 result](../etc/operations/t492-follow-on-plan.md#initial-provider-audit)
records the tested replacement, 1,536-byte worker reduction and zero
mirror delta. The 33 remaining same-name spellings have a recorded
disposition. The final package passed [Full 30/30](../etc/evidence/t492-s1/s10-full-verification.json),
including 561 unit executions, in 1,430.967 seconds.

## Active Packet

| Packet field | Admitted scope |
| --- | --- |
| Candidate Proposal | [Test coverage and reusable Full environments](../proposals/proposal-test-coverage-and-full-reuse-001.md) and [S13 plan](../etc/operations/t492-follow-on-plan.md#s13-finish-integration-test-restructuring-and-full-timing). |
| Identifier Mode | M0 T492 S13; Ordinary Mode. |
| Admission And Approval | The owner directed admission after S12 closure and authorized execution to the acceptance standard. |
| Objective | Audit real integration contracts in DIR order, combine compatible guest workloads, and qualify unfiltered Full in at most 600 seconds. |
| Non-goals | Changes to production or original guest, assertion weakening, or omitting the complete unit gate. |
| Reference Baseline | Main 307bcf642, [S12 Full 30/30](../etc/evidence/t492-s12-final-verification.json), 597 unit runs, 1,392.065 seconds. |
| Files And ABI Surface | Test runners, fixtures, cross-component product handoffs, guest/device boundaries and release verification. |
| Applicable Rules | Unit ownership, environment prerequisites, stage isolation and cleanup, full package identity and normal S closure. |
| Verification | Verify retained behavior and failure witnesses from actual outputs, then run targeted and unfiltered Full against the final release. |
| Expected Markers | DIR-ordered dispositions, coverage for 13 host images and all addon images, and comparable per-gate and total elapsed times. |
| Asset Needs | Existing release package, isolated copies of guest fixtures and native observers. |
| Reporting Requirements | Report test dispositions, retained assertions, launch counts and elapsed seconds with equivalent inputs. |
| Stop Conditions | Required fixture unavailable after scoped recovery, or a change outside the admitted test scope. |
| Exit Criteria | Every required integration boundary has measured evidence, small and Full delivery retain all units, and unfiltered Full takes no more than 600 seconds including setup and cleanup. |
| Original Owner Request | Audit integration scope, keep distinct driver and product witnesses, avoid needless guest restarts, and bring Full below ten minutes. |
| Similar-Issue Sweep | Follow test entrypoints through wrappers, include runnable gates outside `test/integration`, and check shared destinations, liveness and host device ownership. |

## Completed S10 Packet

| Packet field | Admitted scope |
| --- | --- |
| Candidate Proposal | [XP capability and footprint scope reference](../proposals/proposal-xp-mvdm-capability-and-footprint-001.md) and the bounded [S10 execution plan](../etc/operations/t492-follow-on-plan.md#s10-use-host-apis-for-eligible-c1-call-sites). The separate queued T remains pending. |
| Identifier Mode | M0 T492 S10; Ordinary Mode. |
| Admission And Approval | Owner directs admission of S10 after a clean audit of the already-delivered S9. |
| Objective | Establish the reached C1 providers and reuse equivalent host APIs where they preserve the guest contract. |
| Non-goals | Guest binary/source changes, S8 integration redesign, S11 tools audit, and wider queued XP capability work. |
| Reference Baseline | Main 911726109; existing S6 classifier binding; 561 passing S8 unit executions on both delivery entries. |
| Files And ABI Surface | LoadImageA and DrawTextExA WOW paths, selected RTL arithmetic and fill call sites and original build/link bindings, followed by remaining reached C1 same-name exports. |
| Applicable Rules | Original-source preservation, layer and ABI governance, mirror diff accounting and normal build/publication/verification rules. |
| Verification | Establish actual callers and providers with current objects, link maps and imports. Test equivalent inputs, failure cases and guest-visible state. Use cached full build, dual publication and targeted tests for production batches, with Full at the required checkpoint. |
| Expected Markers | Caller/provider/equivalence evidence, appropriate native bindings, preserved ABI, and per-batch non-excluded mirror delta. |
| Asset Needs | Current x86/x64 product and cache, selected original source and existing WOW/SoftPC fixtures. |
| Reporting Requirements | Report each candidate's real provider, disposition, tests and measured mirror point/line delta. |
| Stop Conditions | Unproven equivalence, guest-visible regression, missing authority for a required mirror increment, or scope expansion. |
| Exit Criteria | All S10 candidates dispositioned, necessary equivalent changes verified, and final S10 delivery gates passed. |
| Original Owner Request | Audit the S9 results and admit S10 if the review finds no issue. |
| Similar-Issue Sweep | Inspect remaining same-name C1 exports and all callers before removing any selected original object. |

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

## S8 Closure Record

**Disposition: delivered scope closed; remaining integration work transferred to S13.**
The [unit phase delivery](../etc/evidence/t492-s8/audit.md#p124-unit-phase-final-ownership-and-coverage-checks)
passed 561 executions through both delivery entries. The standalone cached
checkpoint took 114.500 seconds including 30.651 seconds for test execution
and reporting. The S8 Full integration and control gates took 1,546.137
seconds of passing gate time, or 1,665.849 seconds inside the runner across
both attempts including preparation and the failed preflight.

The later [S10 Full receipt](../etc/evidence/t492-s1/s10-full-verification.json)
records 30 passing gates in 1,430.967 seconds. Of that run, the unit gate
took 95.757 seconds, the remaining gates totaled 1,286.539 seconds, and
48.671 seconds were outside gate timings. The [S13 plan](../etc/operations/t492-follow-on-plan.md#s13-finish-integration-test-restructuring-and-full-timing)
owns the unfiltered 600-second acceptance criterion.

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

## S10 Closure Record

[C1 binding audit and RTL footprint delivery](../etc/evidence/t492-s1/s10-c1-host-api-delivery.md).

## S11 Closure Record

[Tool migration and acceptance](../etc/evidence/t492-s1/s11-tool-migration.md)
records the C/C++ tool replacements, protected source scope, publication
transaction and Full 30/30 gate acceptance.

## S12 Closure Record

The [coverage ledger](../etc/evidence/t492-s12-unit-coverage.md) maps all 22
source owners and the default witnesses for 23 addon images. The cached
build and both release locations were verified against the existing
13-image package. Its [unfiltered Full run](../etc/evidence/t492-s12-final-verification.json)
passed 30/30 in 1,392.065 seconds, with 597 passing unit executions.

## Current Technical Baseline

APP_VERSION0.0.483, protocol67; CCPU and 13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Current S10 P1 publication package is
072A06B4-91F0-4023-954E-D83A35BBD23D. All 13 host images match assets/release
and O:/WINNT/SYSTEM32 (26 hashes). The previous S7 package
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
window continuity delivery. S8 is closed with remaining integration
work transferred to S13. [S9 is closed](../etc/evidence/t492-s1/s9-addon-rename-delivery.md).
S10, S11 and S12 are closed. S13 is active.
