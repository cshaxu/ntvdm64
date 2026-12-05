# Project Status

## Current Work

**Active: M0 T490 S20 — Win95 shutdown to DOS and Windows re-entry.**
Ordinary mode. Owner reopens T490 and admits the former queue-head scope as
S20, without allocating another T. S19 remains closed. The retained
[scope proposal](../proposals/proposal-win95-restart-msdos-investigation-001.md)
is now this packet's scope reference, not a queued candidate.

## Active Packet

| Field | Current admission |
| --- | --- |
| Identifier Mode | Ordinary M0 T490 S20; P1 records the actual-install matrix; next delivery P2. |
| Admission And Approval | Owner explicitly removes the queue head and admits it as S20 within reopened T490. |
| Objective | Verify and, only where a real gap is proved, repair real localized Exit-to-DOS creation, interactive DOS return and intended Windows re-entry across all four launch profiles. |
| Non-goals | No new T, original guest rebuilding/patching, synthetic successful shutdown, new command-line options or unrelated imports. |
| Reference Baseline | main ea158ba8a; final S19 package72AE6E7F-EE5C-409A-A2CD-5CF842ADDDC5; Full35/35. |
| Files And ABI Surface | Existing win95-setup WIN.CMD, COMPAT95/LFNCMP95, original shutdown/COMMAND and host/frontend lifecycle chain; existing integration runners. No production edit presumed. |
| Applicable Rules | Original guest immutability, current architecture, minimal evidence-backed mirror changes, isolated package identity, direct tools/addon publication boundaries. |
| Verification | DOSONLY0/1 crossed with NTVDM64.386 off/on; keep INSIGNIA and required LFN providers installed. Use actual Explorer shutdown third option, real commands, Windows re-entry and normal-shutdown control. |
| Expected Markers | Actual localized PIF creation and identity; interactive DOS prompt/version/file operation; fresh Windows desktop after re-entry; exact process ownership and cleanup; frontend destination recorded. |
| Asset Needs | Current published package and retained fresh S19 installation copied into owned runtimes; original guest media unchanged. |
| Reporting Requirements | Four-row matrix, exact package/driver settings, screenshots and command evidence, distinction between DOS return/restart/process exit, real gap attribution and mirror delta for any repair. |
| Stop Conditions | Missing environment prerequisite, shared-state mutation, guest changes or scope expansion requiring owner decision; preserve passed cases and failure evidence. |
| Exit Criteria | All four rows and re-entry/control obligations have explicit results; any admitted repair verified and delivered, governance and applicable closure checks pass, commit/push and clean tree. Failures cannot be relabeled as passes. |
| Original Owner Request | Remove the queue-head T candidate and admit it as S20 in this T. |
| Similar-Issue Sweep | Localized/ASCII long-name PIF paths, mapped volumes, DOS input/output, CAF Console/window handoff, task/process retirement and existing exit1 boundary. |

Prior evidence: S19 verified DOSONLY=1 with NTVDM64.386 on returned interactive
DOS and created the localized PIF. That check used the prior package identity;
it does not establish all four profiles or Windows re-entry. Reuse its valid
findings and preserved installation; do not restart the earlier LFN investigation
from assumptions now disproved. Begin with read-only profile/lifecycle tests.

Actual owner installation matrix is now tested: four profiles return to the
command prompt and execute commands; DOSONLY1 with either driver setting also
re-enters Windows. Both DOSONLY0 rows exit255 on WIN re-entry. S20 is not closed.
An Internat startup error occurred in the DOSONLY1/driver-off row. Startup
configuration was restored by hash and all owned runtimes cleaned. No product
or guest binary edits. [Actual-install evidence](../etc/evidence/t490-s20/actual-install-review.md).

## Current Technical Baseline

APP_VERSION0.0.483, protocol67; CCPU and13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Final T490 S19 package:
72AE6E7F-EE5C-409A-A2CD-5CF842ADDDC5. All13 host images match assets/release
and O:/WINNT/SYSTEM32 (26 hashes). Full35/35 is supported by the final-package
initial21 and retry14. Earlier failed attempts are
retained; no source or acceptance change was used to obtain the retry pass.
Window-17 initially timed out after partial scripted input; attribution remains
unproved.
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

T490 S19 reuses the original DOS time provider and guest conversion service;
the host export and coherent LFN pair are verified together. S18's direct
tools delivery remains: no tools ZIP, PACKAGE.CMD or installed-Windows REMOVE
entrypoint. Host/guest archive and mirror inventories remain unchanged.
The former queue head is admitted here as S20; the other five candidates retain their order.
