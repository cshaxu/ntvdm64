# Project Status

## Current Work

**Active: M0 T494 S2** — repair the audited source-component boundaries.
The owner admits implementation in Ordinary Mode and authorizes S2 closure
after its final Full delivery.
T493 retains the number assigned to its separate launch effort.
The [T492 closure](../history/m0-t492-closure.md) records S1–S13 and
links the accepted Full run. The [S10 provider audit](../etc/operations/t492-follow-on-plan.md#initial-provider-audit)
is an input to the new capability and footprint inventory.
S1 P1 records the [XP capability matrix and production footprint](../etc/evidence/t494-s1-inventory.md)
for 13 release images and 799 outer-layer paths. The owner clarified that the
next audit starts from original `mvdm-host` entrypoints and follows the
complete production path through any external provider.
S1 P2 records the [original host closure and exposed interfaces](../etc/evidence/t494-s1-core-closure.md).
S1 P3 records the [completed research audit and candidate evidence](../etc/evidence/t494-s1-closure-audit.md)
for all 671 sampled same-image references and 170 additional exports.
Isolated links verified candidate removals of two NTVDM exports and
20 compiler-generated WOW32 exports with surviving ordinals preserved.
S1 P4 records the [source-component closure](../etc/evidence/t494-s1-source-closure.md).
It reconciles 823 C compiler traces against the selected production graph
and separates direct include, linked source provider and runtime assembly.
The two C2-to-F display binds and one A-to-C1 shadowed system API
are implementation candidates. The C1-to-C2 USER shared-data case
has its own ownership disposition.
P4 left the production sources and published package unchanged.
S1 research is accepted for S2 admission. Its runtime references qualify
the unchanged baseline package. See the [S2 plan and delivery sequence](../etc/operations/t494-xp-mvdm-capability-and-footprint.md#s2-delivery-sequence).
S2 P1 [removes the A-to-C1 image query dependency](../etc/evidence/t494-s2-delivery.md#p1-independent-native-image-error-conversion).
Both destinations and the targeted gates qualify package
3A6EFE42-C317-4447-90B7-728685872A39. Full is pending S2 closure.
S2 P2 [restores the C1 ANSI USER display owner](../etc/evidence/t494-s2-delivery.md#p2-original-ansi-user-display-owner).
The two original display symbols and all 49 WOW32 name ordinals
were checked on package 33C63679-B939-4C7C-9F2A-524335308A0C.
S2 P3 [gives the USER helper its C1 data symbol](../etc/evidence/t494-s2-delivery.md#p3-c1-user-shared-data-namespace).
All units and the real SOL Options gate passed on package
74E5F2CF-5990-4C3B-9DDC-0DB325DB350E.
S2 P4 [relocates the C-only declaration assemblies](../etc/evidence/t494-s2-delivery.md#p4-c-only-declaration-assembly).
Both destinations and targeted verification qualify package
47BE2143-5532-4FD2-A936-594C48204C64. S2 Full closure follows.

## Active Packet

| Packet field | Admitted scope |
| --- | --- |
| Candidate Proposal | [XP MVDM capability and footprint proposal](../proposals/proposal-xp-mvdm-capability-and-footprint-001.md) and [admitted research plan](../etc/operations/t494-xp-mvdm-capability-and-footprint.md). |
| Identifier Mode | M0 T494 S2; Ordinary Mode. |
| Parallel Task Reservation | M0 T493; [prior separate branch admission and actual state](../etc/operations/t494-xp-mvdm-capability-and-footprint.md#admission-and-baseline). |
| Admission And Approval | Owner admits S2 to repair the confirmed S1 findings and orders one targeted five-step delivery per issue plus Full at closure. |
| Objective | Remove the accidental A-to-C1 binding and both C2-to-F display links, repair USER shared-data ownership, and put C-specific assembly headers at their actual owning boundary. |
| Non-goals | Original guest modification, backend replacement, unrelated shell changes, and replacing the 11 original OLE connections with new interfaces. |
| Reference Baseline | Main 2cb5c4e07, XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89, and [S1 source closure](../etc/evidence/t494-s1-source-closure.md). |
| Files And ABI Surface | A native PE metadata query, the C1 USER ANSI display and shared-data providers, the WOW32 class/build bindings, and the original C-only include assemblies. Preserve named DLL contracts and guest ABI. |
| Applicable Rules | Original-first evidence, architecture and ABI ownership, mirror point and changed-line accounting, build cleanup at T closure. |
| Verification | Cached full build, dual publication, complete units and targeted integration per issue, commit and push. At closure run the full sequence with all integration gates against the final published package. |
| Expected Markers | Real A provider, both display providers, correct USER registration and help state, exact include owners, unchanged original OLE contract. Record source and mirror deltas separately. |
| Asset Needs | Registered local XP SP1 sources, selected CCPU40 build graphs, approved guest media and current standard regression fixtures. |
| Reporting Requirements | Before/after source component edges and mirror diff points/lines; package identities, all five steps, fixture outcomes, and open issues. |
| Stop Conditions | Material mirror delta outside standing approval, changed guest semantics, or a delivery gate without evidence. |
| Exit Criteria | Each repair has a targeted delivery, all confirmable boundaries reconcile, and the final package passes Full and is pushed with the S2 closure record. |
| Original Owner Request | 准入 S2 修复上述问题。每项小五件套，全部完成后跑大五件套收口。 |
| Similar-Issue Sweep | Check regular and force-included C-only headers, same-image interception of public APIs, original OLE and USER connections, and retained BYTE/ANSI and pointer-state contracts. |

## S1 Closure Record

The owner admitted S2 after delivery of the T494 S1 research. The
[S1 source audit](../etc/evidence/t494-s1-source-closure.md) and
[S1 symbol and export report](../etc/evidence/t494-s1-closure-audit.md)
record the completed inventory, isolated checks and remaining
implementation decisions. S1 was research-only. Its unchanged release
baseline remains qualified by the [37-gate receipt](../etc/evidence/t492-s13-final-verification.json).

## Current Technical Baseline

APP_VERSION0.0.483, protocol67; CCPU and 13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Current T494 S2 P4 publication package is
47BE2143-5532-4FD2-A936-594C48204C64. All 13 host images match assets/release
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
Non-guest mirrors:1418 files,878 byte-identical,1181 identical after evidenced
#error exclusions,237 different,1758 points/32640 changed lines (T494 P2 adds the ANSI client owner).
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
owner-closed. T492 is owner-closed after S1–S13. The first remaining
candidate is admitted as T494 S1.
