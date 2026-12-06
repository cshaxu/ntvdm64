# Project Status

## Current Work

**Active: M0 T492 S2 — remove unnecessary scripts. Ordinary Mode.**
The owner authorized continuing through S2–S4. S1 is closed. The requested
rapid static audit recorded 895 tracked script/build files in directory order:
19 S2 deletion candidates, 471 S3 entries (437 PowerShell and 34 supporting
entries), 79 S4 Python entries and 326 retained files, including 74 protected
originals. No scripts were removed or migrated during S1.

The [register](../etc/evidence/t492-s1/all-scripts.json), [plan](../etc/evidence/t492-s1/plan.md)
and [receipt](../etc/evidence/t492-s1/closure.json) state the evidence and
limits. Unknown manual/dynamic callers must be rechecked before S2-S4 changes;
retention/migration proposals are conservative and not proof of necessity.

Product and test inputs are unchanged since the T491 baseline. All 26 published
component hashes match the accepted package and prior Full36 evidence is
retained; S1 did not rerun build, publication or runtime tests. Other queued
candidates retain their order.

## Active Packet

| Packet field | Admitted scope |
| --- | --- |
| Identifier Mode | M0 T492 S2; Ordinary Mode. |
| Admission And Approval | Owner-directed execution of the T492 S2–S4 cleanup route. |
| Objective | Retire obsolete or redundant scripts and fix live references. |
| Non-goals | No interpreter migrations until S3/S4; no product, mirror, or guest changes. |
| Reference Baseline | S1 closure and per-file register linked above. |
| Files And ABI Surface | Test and audit scripts, direct callers and documentation. No ABI change. |
| Applicable Rules | Execution, coding, architecture and documentation rules. |
| Verification | Current caller review, relevant focused checks and documentation governance. |
| Expected Markers | Retirement list, caller replacements and residual review. |
| Asset Needs | Existing test tools and stable build cache. |
| Reporting Requirements | Removed paths, retained coverage, verification and delivery. |
| Stop Conditions | Unresolved required caller or unique coverage. |
| Exit Criteria | All evidenced retirements addressed and applicable delivery checked. |
| Original Owner Request | Execute all planned script cleanup stages. |
| Similar-Issue Sweep | Check current CI, build and test references for the removed paths. |

The first S2 batch removes 18 candidates. S0678 remains under coverage review.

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
