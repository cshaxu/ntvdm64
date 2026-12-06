# Project Status

## Current Work

**Active: M0 T492 S1 — audit all current project scripts. Ordinary Mode.**
Owner admits the last queue candidate on2026-12-05. Owner revised the route: S1 audits all current scripts; S2 deletes unnecessary
scripts; S3 converts remaining necessary PowerShell; S4 converts remaining
necessary Python. Prefer CMD/CMake; use JavaScript when they are unsuitable.
T491 is owner-closed. The other three candidates retain their order.

## Active Packet

| Packet field | Admitted scope |
| --- | --- |
| Identifier Mode | M0 T492 S1; Ordinary Mode. |
| Admission And Approval | Owner2026-12-05 admits script cleanup, four stages: audit all scripts, delete unnecessary scripts, convert necessary PS, convert necessary PY. |
| Objective | Audit all current script types, callers, necessity, shared responsibilities, replacement choice and validation; produce the S2-S4 execution ledger. |
| Non-goals | No product algorithm changes, mirror/lib-nxvm edits, guest rebuilds, blanket evidence deletion or script migration during S1. |
| Reference Baseline | HEAD10371f9f9, T491 closed; current product and Full36 baseline retained below. |
| Files And ABI Surface | tools, test, build graphs and current documentation; script caller/exit/cleanup contracts. No product ABI change planned. |
| Applicable Rules | Execution, architecture, coding, document rules; protected sources remain unchanged. |
| Verification | Tracked-file inventory, literal caller graph and dynamic-call review, source/caller review and complete disposition coverage; migration validation belongs to S3/S4. |
| Expected Markers | Every current script accounted for with retain/delete/consolidate/convert disposition, evidence, owner and stage; no inventory-only row claimed as finished audit. |
| Asset Needs | Existing CMD/CMake/native tools and immutable test inputs; temporary evidence below build and runtime copies below O:/tmp. |
| Reporting Requirements | Total/audited/deleted/migrated/unresolved counts per language, callers, replacement owners, delivery status and limitations. |
| Stop Conditions | Protected-source mutation, changed guest semantics, loss of required coverage or an unproved destructive cleanup. |
| Exit Criteria | All current script families audited, S2-S4 decisions and validation mapped; applicable governance and delivery checks complete. No script removal required to close audit-only S1. |
| Original Owner Request | S1 audit all current scripts; S2 delete unnecessary scripts; S3 convert necessary PS; S4 convert necessary PY; use CMD/CMake first, otherwise JavaScript. |
| Similar-Issue Sweep | Embedded/generated interpreter commands, CI, docs, cold bootstrap, test helpers and ignored historical build artifacts. |

S1 current ledger:895 scripts in repository path order; 895 provisionally dispositioned; caller and necessity evidence remains incomplete for part of the register. Of the audited rows,74 are protected original build files retained without mutation. The initial PS/PY subset is532 files (446 PS,86 PY); AST coverage is structural evidence, not completed semantic review. Deletions/migrations remain0. The authoritative per-file record is [all-scripts.json](../etc/evidence/t492-s1/all-scripts.json).
The [inventory and execution plan](../etc/evidence/t492-s1/plan.md) owns detailed
batches; only audit S1 is active. S2-S4 are planned successors, not simultaneously admitted. The [admitted scope](../proposals/proposal-project-powershell-python-cleanup-001.md) remains its scope reference.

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

Owner2026-12-05 required closed-task build cleanup. T487 raw test-output
copies were removed; the fixed source range remains in the hash-verified
[Git bundle](../etc/evidence/t487-s1/a15-source.bundle).
The [original preservation receipt](../etc/evidence/t487-s1/preservation.json)
is historical evidence, not a claim that those build paths still exist.

## Recent M0 Closures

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
S20 was owner-closed; the approved S21 reopening is complete. T491 is owner-closed; T492 admits the script-cleanup candidate; three candidates remain queued.
