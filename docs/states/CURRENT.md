# Project Status

## Current Work

**No active M/T/S packet.** T492 S1–S5 are closed; no next main-worktree task
is admitted. The [closure](../history/m0-t492-closure.md) and [Full receipt](../etc/evidence/t492-s1/s5-full-closure.json)
record the script retirement, 36 passing gates and preserved build caches.
No tracked PowerShell or Python scripts remain.

## Current Technical Baseline

APP_VERSION0.0.483, protocol67; CCPU and 13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Current publication package is
7C322028-C5A3-4D51-9481-FA202742FCE5. All 13 host images match assets/release
and O:/WINNT/SYSTEM32 (26 hashes). T492 Full passed all 36 gates using a
single isolated identity restamped from this publication. Previous S21 package Full36/36 passed through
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
S20 was owner-closed; the approved S21 reopening is complete. T491 is owner-closed; T492 is closed; three candidates remain queued.
