# Project Status

## Current Work

**Active: M0 T491 S1**. P1 in progress. Win3.1/Win95 performance state and lifetime contracts in an isolated worktree.

## Active Packet

| Field | Record |
| --- | --- |
| Parallel Task Reservation | M0 T490; remains active in main, not closed by this worktree. |
| Candidate Proposal | [Win3.1 performance](../proposals/proposal-win31-interactive-performance-root-cause-001.md) |
| Identifier Mode | M0 T491 S1; Ordinary Mode. P1 in progress, not accepted. |
| Admission And Approval | Owner admits the queued Win3.1 interactive performance package as T491 on 2026-12-04, based on latest main, and directs independent execution. |
| Objective | Establish owner/mapping lifecycle contracts and implement evidenced zero-mirror minimum repairs before decoupling and algorithm changes. |
| Non-goals | No O:/WINNT changes, shared build/publication, speculative lifecycle framework, guest patching or unapproved production mirror increments. |
| Reference Baseline | main fd2a5fb84c89b0e57193278d37f987cc0ef70e56; independent t491-win31-performance checkout. Main T490 continues separately. |
| Files And ABI Surface | compat host_context/thread_start/physical_mapping/publication, product session, bounded fixtures and their build selection; public mapping ABI preserved. |
| Applicable Rules | ARCHITECTURE, CODING, EXECUTION, DOCUMENT and owner overrides in the implementation admission plan. |
| Verification | Deterministic suspended-create/retirement and mapping lifetime contracts; focused x86 CCPU40-compatible fixtures; independent outputs; library boundary and documentation checks. |
| Expected Markers | Contract assertions, input hashes, actual measured duration, operation/space accounting, zero production mirror delta. |
| Asset Needs | Existing local MSVC tools and repository sources; independent package only if real guest validation is needed. |
| Reporting Requirements | Per-change correctness, complexity, space, absolute operations, measured time and limitations; no minimum speedup requirement. |
| Stop Conditions | New/expanded production mirror point requires specific patch approval; diagnostic hooks approved with cleanup. |
| Exit Criteria | Verified independent commits; S closure additionally requires applicable full delivery and Full, using independent publication locations. No S closure claimed by fixture-only P. |
| Original Owner Request | Create independent worktree from latest main and execute queued task as T491, with self-directed bounded goals. |
| Similar-Issue Sweep | Pending thread creation, rejected bind, explicit exit, cleanup failure, alias-only mapping, owner reuse and resource release. |

Scope reference: [admitted candidate](../proposals/proposal-win31-interactive-performance-root-cause-001.md).
Execution and task-level gates: [admission plan](../etc/operations/win31-execution-performance-repair-plan-20261204.md).
Budgets: [all task cards](../etc/operations/win31-performance-task-cards-20261204.md).

Evidence: [first contract batch](../etc/evidence/t491-s1/contracts.md).

Disposition: [heartbeat H1–H4 rejected by owner](../etc/evidence/t491-s1/heartbeat-approval.md). Diagnostic evidence retained; no production patch applied. Continue zero-mirror performance work.

Implementation: [owner mapping direct ownership](../etc/evidence/t491-s1/owner-mapping.md), two B files; single-owner query microbenchmark median81.1565→77.0877ms per10000000pairs. No guest speedup yet.

Implementation: [single-pass alias retirement](../etc/evidence/t491-s1/alias-release.md), zero mirror delta; mixed-owner cleanup O(A²) to O(A), no extra persistent storage. Synthetic 4096-alias median8.9287 to0.0541ms; not guest performance.

Implementation: [alias maintenance](../etc/evidence/t491-s1/alias-maintenance.md) removes repeated Map/Unmap scans with zero mirror delta; insertion/deletion gains and small-case update regressions are both recorded.

Implementation: [ordinary-address resolve](../etc/evidence/t491-s1/normal-resolve.md) skips page reads when remap count is zero; +4B per mapping and measured Set overhead disclosed. Zero mirror delta; guest/Full acceptance remains pending.

Verification: [cumulative product checks](../etc/evidence/t491-s1/cumulative-product-check.md): complete independent build and Win31 normal-exit smoke pass; Win95 readiness passes under its known exit1 boundary. Controlled A/B packages prepared; guest latency and Full remain pending.

Verification: [operation measurements](../etc/evidence/t491-s1/operation-measurements.md): five Win31 pairs pass without consistent latency improvement; Win95 shutdown is intermittent in both variants. Local mapping benefits remain separately evidenced; V-01 remains open.

Verification: [thread admission review](../etc/evidence/t491-s1/thread-admission-review.md): event-thread failure/retry, duplicate and late admission, retained native tail and repeated join pass. No new production state; other S-02 retirement paths remain open.

Verification: [quick-mode interval](../etc/evidence/t491-s1/quick-arm-interleaving.md): source replay confirms a pending event can coexist with a re-armed quick hint; the source-order gap also exists in the registered XP original. Actual guest delay and candidate cost remain unproven; no mirror change applied.

Diagnostic: [empty-event read candidate](../etc/evidence/t491-s1/event-empty-read.md) reduces uncontended empty atomic takes to reads; five paired benchmarks and twelve component fixture runs pass. Independent package link and five Win31 pairs pass; four valid Win95 pairs show mixed operation times, with one additional baseline exit timeout retained. Production mirror approval and event-state admission remain pending.

## Progress

Independent checkout created at the exact baseline. Queue candidate removed from this checkout's pending rows; remaining order preserved. Existing research copied without diagnostic binaries. Four project-owned B production files changed; no mirror changes. First native owner/mapping contract batch and runner repair passed; allocation/registration failure injection and retry also passed three repeated runs; see the linked P1 evidence. Heartbeat source-projection reproduction:5/5 returned before native tail completion under controlled public-handle retirement; exact proposed fix rejected by owner; necessity of production repair remains unproven. Production-file checkpoint count: 4. The previous five-repair frozen package completed35 distinct Full gates; the subsequent thread-validation repair still requires its new-package acceptance.

## Current Technical Baseline

APP_VERSION0.0.483, protocol67; CCPU and13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Final T490 S19 package:
A6CAAD70-85E2-45A8-9E1A-5844975A7122. All13 host images match assets/release
and O:/WINNT/SYSTEM32 (26 hashes). Full35/35 is supported by the final-package
initial6 and retry29. Earlier failed attempts are
retained; no source or acceptance change was used to obtain the retry pass.
The73-member guest archive is unchanged. Under S11, addons and setup tools
are excluded from O:/WINNT and winnt.zip; their release artifacts remain in
assets/release and entrypoints under tools.
Source baseline: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Non-guest mirrors:1417 files,878 byte-identical,1181 identical after evidenced
#error exclusions,236 different,1752 points/32666 changed lines.
Raw newline, EOF and #line differences count. S13 measured delta +4 points/+8
lines; separately corrected stale ntstubs.c accounting by +1 point/+4 lines.
T490 S1 mirror delta0 total files/+25 points/+61 lines (13 changed mirrors). The
[main register](../etc/evidence/t485-s1/s22-points.csv) and
[remaining inventory](../etc/evidence/t485-s1/s22-pending-decisions.csv) retain
all actual remaining differences, including approved ones.

Original guest1746/1746 files retain the prior byte-exact result; none were
changed or rebuilt in T490 S1-S3. Approved SP3 binaries are not claimed to be
reproducible builds of SP1 source. Known Win95 exit1 and owner-approved
unsupported journal recording/playback remain explicit. No whole-application
performance improvement is claimed from local microbenchmarks.


## Recent M0 Closures

- [T490](../history/m0-t490-closure.md): mapping, FATADD, CAB, Setup, cursor/video repair and final Full35/35.

- [T489](../history/m0-t489-closure.md): five issues dispositioned; no production repair; Shell test runner corrected.
- [T488](../history/m0-t488-closure.md):10/10 preserved guest I/O reconciliation; no missing changes.

- [T487](../history/m0-t487-closure.md): complete A15 takeover and acceptance.
- [T486](../history/m0-t486-closure.md): A01-A14 integration and acceptance.
- [T485](../history/m0-t485-closure.md): XP migration and final reconciliation.
- [T484](../history/m0-t484-closure.md): CMD/BAT build migration.
- [T483](../history/m0-t483-closure.md): preceding baseline/audit work.


## Recent Governance

T490 S19 reuses the original DOS time provider and guest conversion service;
the host export and coherent LFN pair are verified together. S18's direct
tools delivery remains: no tools ZIP, PACKAGE.CMD or installed-Windows REMOVE
entrypoint. Host/guest archive and mirror inventories remain unchanged.
Queue order is unchanged.

Implementation verified by focused fixtures: [publication dirty-notification coalescing](../etc/evidence/t491-s1/publication-coalescing.md), zero mirror delta; repeated wake reduction and preservation of pending capture after a copied frame. Full/guest acceptance remains pending.

Verification: [timer service contracts](../etc/evidence/t491-s1/timer-service-contract.md), six original-body order cases pass; blanket A-06 deadline rewrite not admitted. Full cached independent product build after9c82862ab passed; publication/Full/guest acceptance remains pending.

Cumulative delivery: [independent package and Full receipts](../etc/evidence/t491-s1/cumulative-delivery.md). Two13-image locations verified; first six Full gates passed, then FATADD stopped on an inherited stale script hash. Identical SYS rebuild supports a one-hash metadata correction; remaining29 gates are running. Full/V-01 not accepted.

Follow-up: FATADD runtime gate passed; LFN stopped for a missing test helper, now built. Remaining28 gates run with the same package; seven distinct gates passed, Full still open. Display entry-body contract passed38 checks with downstream stubs; actual debounce/reentry/full paint remain outside its coverage.

Display follow-up: actual nt_graphics_tick projection now passes9 pending/debounce/apply/flush checks alongside38 mode/invalidation checks. Controlled callback invalidation is cleared after apply; real reentry is not proven, so no generation state or mirror change is admitted. LFN gate passed after helper preparation; Full remains active.

Implementation: [initialized thread validation](../etc/evidence/t491-s1/thread-validation-implementation.md), one B file+4/-7, zero mirror delta. Error-precedence and real owner/session/cross-DLL boundary checks pass; complete independent x64/x86 build passes. New package and V-01 acceptance pending.
