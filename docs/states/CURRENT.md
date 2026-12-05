# Project Status

## Current Work

**No active M/T/S packet.** M0 T490 S1–S15 is closed after owner-requested final audit
and big five-step delivery. Cached build and dual publication passed; all35
Full gates have passing final-package evidence, with the failed MIDI attempts
retained. [T490 closure](../history/m0-t490-closure.md) and
[final receipt](../etc/evidence/t490-s14/result.json) record the exact limits.
The owner-directed S15 follow-up fixes explicit host-directory PATCH deployment; targeted script/profile tests pass, O:/pwin95 and O:/drived/WINDOWS/PATCH are updated. [S15 receipt](../etc/evidence/t490-s15/result.json). Host binaries are unchanged; no Full repeat. No next T is admitted. Unrelated performance documents are preserved.
## Current Technical Baseline

APP_VERSION0.0.483, protocol67; CCPU and13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Final T490 S14 package:
4A8AAB73-D078-4262-93C5-5C04AB6B5544. All13 host images match assets/release
and O:/WINNT/SYSTEM32 (26 hashes). Full35/35 is supported by the final-package
first26, remaining8 and final Win95 MIDI control. Earlier failed attempts are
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

T490 final audit corrects stale addon manifest build-input identities through
the canonical publisher; all20 addon binaries remain unchanged. Publication
boundary, guest/Setup identities, documentation governance and diff checks
apply. Reviewed final delivery is committed and pushed; unrelated performance
work remains preserved separately. Queue order is unchanged.
