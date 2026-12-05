# Project Status

## Current Work

**No active M/T/S packet.** T490 S18 completed automatic LFN trio deployment,
removal and original XP COMMAND replacement in the Win95 Setup package.
[Review](../etc/evidence/t490-s18/review.md) and [T490 history](../history/m0-t490-closure.md)
record targeted acceptance. No next S is admitted.

S18 reopened correction: tools patch delivery now uses tools/win95-setup directly: PACKAGE.CMD and the
ZIP are retired, as is the owner-declined installed-Windows REMOVE.CMD entry.
UNAPPLY remains installation-media recovery. The deployment/profile targeted
check passed after cleanup; historical S18 removal/ZIP results remain history.

Addon publication is assets/release only. Media restore, installation handoff,
four launch profiles and real installed-Win95 LFN passed. This is not a new
full two-stage installation or Windows shutdown acceptance. Host/guest archive
and mirror totals below remain unchanged; no new Full was required.

## Current Technical Baseline

APP_VERSION0.0.483, protocol67; CCPU and13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Final T490 S16 package:
0AB60695-0C22-431D-8282-ED8140AB203D. All13 host images match assets/release
and O:/WINNT/SYSTEM32 (26 hashes). Full35/35 is supported by the final-package
initial12 and retry23. Earlier failed attempts are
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

## Preservation

Main build/t487/source-evidence preserves1523 raw files/80122867 bytes with
matching hashes; build/t487/admission/a15-source.bundle preserves the fixed
Git range. The source worktree/branch and unrelated symbol research remain.
[Preservation receipt](../etc/evidence/t487-s1/preservation.json).

## Recent M0 Closures

- [T490](../history/m0-t490-closure.md): mapping, FATADD, CAB, Setup, cursor/video repair and final Full35/35.

- [T489](../history/m0-t489-closure.md): five issues dispositioned; no production repair; Shell test runner corrected.
- [T488](../history/m0-t488-closure.md):10/10 preserved guest I/O reconciliation; no missing changes.

- [T487](../history/m0-t487-closure.md): complete A15 takeover and acceptance.
- [T486](../history/m0-t486-closure.md): A01–A14 integration and acceptance.
- [T485](../history/m0-t485-closure.md): XP migration and final reconciliation.
- [T484](../history/m0-t484-closure.md): CMD/BAT build migration.
- [T483](../history/m0-t483-closure.md): preceding baseline/audit work.

## Recent Governance

T490 S18 publishes the updated win95-setup package in assets/release only,
with the unchanged S17 trio and original XP COMMAND. Deployment/removal, CAB
member/stream preservation, package identity and actual Win95 LFN evidence
are recorded. Host/guest archive and mirror inventories remain unchanged.
Queue order is unchanged.
