# Project Status

## Current Work

**Active: M0 T491 S1**. P1 integration51fabe030 delivered. P2 microbenchmarks and P3 current guest comparison complete; current A-03 combination is not admitted. P4 reconciles all16 dispositions and retained acceptance. Main-worktree takeover of the complete T491 branch.

[EMS restoration](../etc/evidence/t491-s1/canonical-ems-production.json) committed. [Adapter LTO](../etc/evidence/t491-s1/adapter-lto-guest.json): 20 samples / 100 endpoints; Full35 passes. [Round handoff](../etc/evidence/t491-s1/round-handoff.md) requested; no new experiments. Side stage committed at19f5c13cb; flags admitted. Main integration on19bddc801 is built and dual-published; combined Full36 acceptance is complete with version-scoped reuse.

Owner objective: re-audit all16 items and committed repairs under the [original-first plan](../etc/operations/win31-execution-performance-repair-plan-20261204.md#owner-directed-objective-reset-original-first-restoration). Minimize host adaptation; tests do not justify changing working original code. Spool request withdrawn after direct-native-thread attribution; no production patch. Heartbeat H1-H4 remains rejected.

EMS review: approved E1/E2 restores selected CCPU per-page commitment and release. Formal x64/x86 build and four mapping contracts pass; [formal Full35/35](../etc/evidence/t491-s1/ems-production-full.json) combines retained6 and remaining29 gates with13 matching components across both independent packages. [Formal guest reuse](../etc/evidence/t491-s1/ems-production-reuse.json) returns three zeroed16KiB pages. No new recovery state; composition owns fatal policy. Mirror census decreases1 point/5 lines; lifecycle mapping costs remain disclosed. [Approval](../etc/evidence/t491-s1/ems-lifecycle-production-approval.json) and [source/cost review](../etc/evidence/t491-s1/scalar-display-review.md) retain earlier version-scoped evidence. Overall T491 acceptance remains open.

Independent-stage base was main d8eac5606 (T490 S19); [latest rebase receipt](../etc/evidence/t491-s1/rebase-main-d8eac5606.json) records 110 replayed commits with T491 source/test/tool and evidence blobs preserved. No new-base runtime acceptance is claimed. Previous base was main2c12d1c49; [rebase receipt](../etc/evidence/t491-s1/rebase-main-2c12d1c49.json) records100 replayed commits and34 unchanged T491 source/test/tool files. Production code had no conflicts. The previous display run was stopped before rebase. [Eight distinct display gates](../etc/evidence/t491-s1/display-validation-gates.json) now pass across two invocations on the new base with unchanged frozen hosts. Initial Win95 preparation failed on missing S18 LFN inputs;0415feafe repairs the test selector, and all six retry gates pass. This is targeted acceptance, not a new35-gate Full.

[Direct resolver repair](../etc/evidence/t491-s1/resolve-restoration-production.json) removes the identity-output wrapper (+2/-12 production, mirror changed lines -2). Its [frozen-package Full](../etc/evidence/t491-s1/resolve-restoration-full.json) completed35/35 in1878.661s on the preceding base; this remains historical package evidence.

[Display validation repair](../etc/evidence/t491-s1/display-validation-production.json) is committed: replace the adapter's decoded-pixel scan with256 palette checks while retaining library commit validation. At640x480 this removes306944 checks/frame; no persistent storage or mirror increment. Time and existing frame-space complexity remain O(WH). Five alternating local decode/commit pairs improve medians from957.8233 to616.2036ms (1bpp) and719.2612 to545.1075ms (8bpp),1000 frames each. Independent pixel/negative contracts and14 existing frontend markers pass. [Win95 five-pair full-paint measurement](../etc/evidence/t491-s1/display-win95-five-pairs-v2.json) now completes10/10 endpoints with lower marginal medians but mixed paired changes; no stable whole-guest speedup is claimed. Earlier Win31 adverse-direction evidence remains.

Historical [EMS reuse observation](../etc/evidence/t491-s1/ems-reuse-observation.json) records the earlier retained-content behavior. The accepted lifecycle restoration and formal reuse evidence above supersede that version's unresolved decommit/recommit claim.

## Active Packet

| Field | Record |
| --- | --- |
| Parallel Task Reservation | Owner directs complete main-tree integration and breakpoint takeover; retain all main S20/S21 work. |
| Candidate Proposal | [Win3.1 performance](../proposals/proposal-win31-interactive-performance-root-cause-001.md) |
| Identifier Mode | M0 T491 S1; Ordinary Mode. P1 integrated and verified; P2 fixture/microbenchmark checkpoint; P3 current guest decision; P4 remaining disposition/acceptance reconciliation, no production change. |
| Admission And Approval | Owner admits the queued Win3.1 interactive performance package as T491 on 2026-12-04, based on latest main, and directs independent execution. |
| Objective | Re-audit all 16 checklist items and committed repairs against original semantics, algorithms, structures and interfaces; simplify state/lifetimes, minimize host boundaries, then remove algorithmic waste and complete cumulative acceptance. |
| Non-goals | No speculative lifecycle framework, guest patching or unapproved mirror increments. Publish coherent hosts to assets/release and O:/WINNT/SYSTEM32 after build; no addon/tool deployment there. |
| Reference Baseline | Rebased onto main d8eac5606cba7df1b93c8aea029134060452b046 (T490 S19); earlier bases remain historical. Main takeover merges19f5c13cb into19bddc801 and includes the owner-transferred host-path repair; independent checkout retained as evidence. |
| Files And ABI Surface | compat host_context/thread_start/physical_mapping/publication, product session, bounded fixtures and their build selection; existing public mapping ABI preserved; additive synchronous query and reduced existing c_GetPhyAdd bridge admitted under owner direction to reduce mirror diff. |
| Applicable Rules | ARCHITECTURE, CODING, EXECUTION, DOCUMENT and owner overrides in the implementation admission plan. |
| Verification | Deterministic suspended-create/retirement and mapping lifetime contracts; focused x86 CCPU40-compatible fixtures; independent outputs; library boundary and documentation checks. |
| Expected Markers | Contract assertions, input hashes, actual measured duration, operation/space accounting, zero new production mirror points; any existing-point reduction is recorded against the registered original. |
| Asset Needs | Existing local MSVC tools and repository sources; independent package only if real guest validation is needed. |
| Reporting Requirements | Per-change correctness, complexity, space, absolute operations, measured time and limitations; no minimum speedup requirement. |
| Stop Conditions | New/expanded production mirror point requires specific patch approval; diagnostic hooks approved with cleanup. |
| Exit Criteria | Verified independent commits; Main integration requires cached build, dual publication, current Full and commit/push; historical side Full is not new-package acceptance. S closure additionally requires completing retained task dispositions. No S closure claimed by fixture-only P. |
| Original Owner Request | Create independent worktree from latest main and execute queued task as T491, with self-directed bounded goals. Owner now transfers the entire branch to main, prioritizing original interfaces/algorithms/semantics, lower mirror diff and less adapter complexity. |
| Similar-Issue Sweep | Pending thread creation, rejected bind, explicit exit, cleanup failure, alias-only mapping, owner reuse and resource release. |

## Integration progress and resume point

Main19bddc801 plus side19f5c13cb (168 commits), retaining main S20/S21.
Owner transfers the completed guest_drives repair for joint delivery.
Final package D5D36B27-D90B-45A2-9ED4-59657AE6EC8B is built and dual-published;
26 hashes match. Post-publication native cwd/return42 and mapped LFN pass.
36 distinct Full gates pass:26 final-package gates and10 retained unchanged-contract gates. Earlier failed attempts remain recorded.
WINPATH registered-root discovery and shared test-copy preparation replace
incorrect host-directory assumptions; no original guest is changed.
[Integration evidence](../etc/evidence/t491-s1/main-integration.md).

[Current scalar checkpoint](../etc/evidence/t491-s1/main-scalar-resume.md): four adapter contracts and2640 reads/88 writes pass after aligning the fixture with canonical EMS allocate/free. Five pairs across three address scopes confirm mixed costs; no production candidate or mirror change. Superseded for guest disposition by P3 below.

[Current guest decision](../etc/evidence/t491-s1/main-scalar-guest-decision.md): retain original production scalar code; no admission of the combined A-03 candidate. Win31:8 complete samples/4 pairs,2 exit timeouts retained. Win95:10 runtime exits accepted (known1),6 complete-paint samples/1 pair;4 incomplete samples retained. Benefits are mixed/insufficient, no general speedup claim. Formal26 hashes unchanged;0 mirror delta.

[Remaining review](../etc/evidence/t491-s1/main-remaining-review.md):16/16 entries have explicit dispositions (6 delivered implementation entries,8 unchanged/nonimplementation entries,2 contract/acceptance entries; not16 independent patches). A-04 remains unadmitted under the owner stop direction. Seven conditional-source hashes,36 raw gate records and26 published hashes rechecked. No production changes since integration; no repeated Full. S/T closure is not declared by this checkpoint.

Continue the existing16-item plan and handoff. A-03 W1/W2 and A-04 remain
diagnostic-only; heartbeat H1-H4 rejected, spool withdrawn. Recover original
semantics first, then measure performance. Do not add queues or recovery states.

## Current Technical Baseline

APP_VERSION0.0.483, protocol67; CCPU and13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Current T491 integration package:
D5D36B27-D90B-45A2-9ED4-59657AE6EC8B. All13 host images match assets/release
and O:/WINNT/SYSTEM32 (26 hashes). Joint acceptance is complete;10 retained gate results remain tied to the initial merged package. Previous S21 package Full36/36 passed through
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

Main build/t487/source-evidence preserves1523 raw files/80122867 bytes with
matching hashes; build/t487/admission/a15-source.bundle preserves the fixed
Git range. The source worktree/branch and unrelated symbol research remain.
[Preservation receipt](../etc/evidence/t487-s1/preservation.json).

## Recent M0 Closures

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
S20 was owner-closed; the approved S21 reopening is complete. Four candidates remain queued after T491 admission.