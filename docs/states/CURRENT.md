# Project Status

## Current Work

**Active: M0 T490 S3** — COMPAT95 DOS7 version service and Win95 launcher integration.
Owner explicitly requests S3 after FATADD S2, using the neighboring worktree's
version-service implementation and removing Win95 Patch's SETVER dependency.

## Active Packet

| Field | Value |
| --- | --- |
| Candidate Proposal | [Windows95 Setup](../proposals/proposal-win95-setup-installation-001.md) |
| Identifier Mode | Numeric M0 T490 S3; Ordinary Mode; implementation admission. |
| Admission And Approval | Owner-directed goal extension: finish S2, then import COMPAT95 DOS7 version support and remove Win95 Patch SETVER. Include the neighboring FATADD functionality and fixes. |
| Objective | Register the bounded Win95 version table through the original DOS mechanism; preserve native behavior for unlisted processes; remove the launcher's SETVER dependency and integrate its optional FATADD loading. |
| Non-goals | No original guest mutation/rebuild, global DOS7 API claim, mirror change, or unrelated neighboring Setup/CAB import. Preserve the original SETVER utility in assets and guest archive. |
| Reference Baseline | Delivered T490 S2 P1; neighboring private-drive worktree inputs recorded before each selected import. |
| Files And ABI Surface | COMPAT95 init/startup and provenance; Win95 launcher and related tests. Original DOS version-table registration and INT21 version queries, with preserved flags/registers and duplicate-provider rejection. |
| Applicable Rules | EXECUTION, source policy, architecture, coding and document rules; one current packet. |
| Verification | Original source-contract review, listed/unlisted process version and flags tests, duplicate-table rollback, launcher profile/optional FATADD tests, real Win95 lifecycle; cached full build, dual publication, Full at closure, governance, commit and push. |
| Expected Markers | Correct AH30/AX3306 versions only for selected programs, unchanged native queries and state on rejection, no SETVER CONFIG entry, successful current Win95 and FATADD paths. |
| Asset Needs | Existing approved original guest/media; no winnt.zip member or byte changes. |
| Reporting Requirements | Imported versus excluded hunks, real consumers/lifetimes, source identities, verification and publication results; mirror delta remains zero unless separately justified and authorized. |
| Stop Conditions | Original guest mutation, unapproved mirror change, unexplained flags/register changes or lost existing startup behavior. |
| Exit Criteria | Final package passes targeted contracts and Full; documentation and release agree; commit/push and clean worktree. |
| Original Owner Request | After S2, follow the neighboring COMPAT95 DOS7 version upgrade and withdraw Win95 Patch SETVER. |
| Similar-Issue Sweep | Every active Win95 launch/test SETVER reference; listed/unlisted version queries; optional FATADD configuration and DLL lifetime. |

## S2 Closure Record

S2 P1 productizes FATADD.SYS and its x86 VDD with the neighboring functional
and short-name corrections, explicit Storage/Volumes configuration, validated
boot-state reload and exclusive lifetime. Cached full build, dual30 publication,
native/DOS/missing-DLL/Win95 contracts, addon publication checks and Full34/34
passed; final Full combines33 unchanged gates with the revalidated FATADD gate after correcting stale-timestamp producer dependencies. [Review](../etc/evidence/t490-s2/review.md) and
[receipt](../etc/evidence/t490-s2/result.json). The containing commit records
this closure. No host mirror/original guest/archive change; mirror delta0.
Optional Win95 launcher wiring is explicitly carried into S3, not silently
claimed as part of S2's explicit CONFIG.NT/environment-interface acceptance.
## S1 Closure Record

Owner-directed feature a4d536fe2 is integrated with main98918d263; both histories
are preserved. Cached full build, dual26 publication, native11 contracts,
DOS7 cases, Win31 mapping/two VM return orders and Win95 mapping passed.
Full33/33 passed on package3B670739-DC57-4011-B061-615EE65517EF: retain five initial
passes and continue only28 failed/unexecuted gates under PowerShell7. Product
source stayed unchanged after publication. [Receipt](../etc/evidence/t490-s1/result.json)
and [review](../etc/evidence/t490-s1/integration.md). The containing merge commit records this delivery; subsequent Setup installation
work is not claimed by this S1.
Current non-guest census1417 files/878 byte equal/1183 post-error equal/234
unequal;1747points32654lines (26376 removed+6278 added). Delta+25points/+61lines
across13 mirrors; all current points remain in the remaining-diff register.

## Latest Delivery

T490 S2 P1: FATADD canonical addon producer and release, configuration/state
lifecycle, native and real DOS/Windows acceptance; Full34/34. Both FATADD
images and the13 host images match assets/release and O:/WINNT/SYSTEM32.
[Receipt](../etc/evidence/t490-s2/result.json). The containing commit delivers
S2. Win95's existing exit1 boundary remains explicit; no Setup success claim.
## Current Technical Baseline

APP_VERSION0.0.483, protocol67; CCPU and13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Last closed S1 package: 3B670739-DC57-4011-B061-615EE65517EF.
Published S2 package: D5CD25A5-9F70-4BEC-805C-E81C6ED62301. Its host images
match at assets/release and O:/WINNT/SYSTEM32 (26 hashes); FATADD.SYS/DLL also
match both locations (4 hashes). The addon release now has19 images, including
these2 additions. The73-member guest archive is unchanged. S2 Full34/34 passed.

Source baseline: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Non-guest mirrors:1417 files,878 byte-identical,1183 identical after evidenced
#error exclusions,234 different,1747 points/32654 changed lines
(26376 removed/6278 added). Raw newline, EOF and #line differences count.
T490 S1 mirror delta0 total files/+25 points/+61 lines (13 changed mirrors). The
[main register](../etc/evidence/t485-s1/s22-points.csv) and
[remaining inventory](../etc/evidence/t485-s1/s22-pending-decisions.csv) retain
all actual remaining differences, including approved ones.

Original guest1746/1746 files retain the prior byte-exact result; none were
changed or rebuilt in T490 S1. Approved SP3 binaries are not claimed to be
reproducible builds of SP1 source. Known Win95 exit1 and owner-approved
unsupported journal recording/playback remain explicit. No whole-application
performance improvement is claimed from local microbenchmarks.

## Preservation

Main build/t487/source-evidence preserves1523 raw files/80122867 bytes with
matching hashes; build/t487/admission/a15-source.bundle preserves the fixed
Git range. The source worktree/branch and unrelated symbol research remain.
[Preservation receipt](../etc/evidence/t487-s1/preservation.json).

## Recent M0 Closures

- [T489](../history/m0-t489-closure.md): five issues dispositioned; no production repair; Shell test runner corrected.
- [T488](../history/m0-t488-closure.md):10/10 preserved guest I/O reconciliation; no missing changes.

- [T487](../history/m0-t487-closure.md): complete A15 takeover and acceptance.
- [T486](../history/m0-t486-closure.md): A01–A14 integration and acceptance.
- [T485](../history/m0-t485-closure.md): XP migration and final reconciliation.
- [T484](../history/m0-t484-closure.md): CMD/BAT build migration.
- [T483](../history/m0-t483-closure.md): preceding baseline/audit work.

## Recent Governance

The product is committed/pushed. This test/documentation-only closure records its
verified package and evidence; no additional product change or repeated Full.
WOW performance is owner-closed under T487. T488 and T489 are owner-closed; T490 now owns Windows95 Setup installation.
