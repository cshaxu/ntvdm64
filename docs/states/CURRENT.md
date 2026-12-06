# Project Status

## Current Work

**Active: M0 T493 S1 — launch host Win32 programs from guest Windows 1.01. Ordinary Mode.**

The owner authorized independent worktree execution and admitted T493 S1.
This checkout is `codex/t493-win101-launch`, based on main at `709b7389d`.
The observed main worktree at `O:/repos.hobby/ntvdm64` retains T492 S3 and its
local changes. **Parallel Task Reservation: T492 remains active on main.**
S1 uses independent development and package identities. See the [S1 launch evidence](../etc/evidence/t493-s1-win101-launch.md).

## Active Packet

| Field | Admitted scope |
| --- | --- |
| Candidate Proposal | [Guest/host launch routing](../proposals/proposal-win31-bidirectional-launch-routing-001.md), limited here to the owner-directed Win1.01 host-launch implementation. |
| Identifier Mode | M0 T493 S1, Ordinary Mode, independent worktree. |
| Admission And Approval | Owner requests a separate worktree, admission of T493 and a Win1.01 launch adapter in S1. |
| Objective | Double-click the original Win32 EXE in guest MS-DOS Executive or type its name at the guest DOS prompt and execute the exact image through existing host launch services. |
| Non-goals | Other Windows releases, reverse routing, original guest binary changes, proxy icons and shared system32 deployment. |
| Reference Baseline | Main 709b7389d and the Queue 1 isolated matrix. Win1.01 double-click reaches the DOS stub. Original DOS SWITCHES=/K restores COMMAND input and both PE witness starts. |
| Files And ABI Surface | Win1.01 installed profile, independent launch adapter if needed, and focused evidence. Reuse existing DOS and host launch ownership. Direct guest EXEC variant and the adapter boundary require runtime evidence. |
| Applicable Rules | EXECUTION, CODING, ARCHITECTURE, DOCUMENT and source policy. Existing host execution-location policy remains authoritative. |
| Verification | Freeze original guest and fixture identities. Observe actual shell EXEC, then test the same unwrapped Win32 EXE through both guest paths, NE in guest, ordinary DOS, failed launches and DOSONLY. |
| Expected Markers | Separate host-created witnesses for the exact target from the two paths, original NE GUI visible, no host launch under DOSONLY. |
| Asset Needs | Isolated Win1.01 installation, released host runtime, original COMMAND and independently authored launch witnesses. |
| Reporting Requirements | Report actual entry points, scope of loader compatibility, runtime evidence, mirror delta and isolated package identity. |
| Stop Conditions | Reassess with owner if a guest patch, host policy bypass, shared publication or material expansion is required. |
| Exit Criteria | Reproduce, implement, verify all stated cases and document the coherent isolated delivery. |
| Original Owner Request | 开设独立工作树，准入 T493 执行，S1 做好 Win101 双击和 DOS 启动外界 Win32 程序的适配驱动。 |
| Similar-Issue Sweep | Distinguish EXEC from load-only, and PE acceptance from DOS/NE classification and COMMAND input. |

The extension-association pilot remains historical evidence. The owner requires a DOSONLY=0 adapter at the actual program-launch boundary, with a host lifecycle reusable by Win2.03 and Win3.x. An unassociated Win1.01 loader proof and the unchanged DOS command path both completed ordinary host PE32 round trips on the isolated graphics-resume repair. The proof still fails the nested DOS re-entry that original COMMAND completes. Do not deliver the proof as an adapter or close S1.

## Current Technical Baseline

APP_VERSION0.0.483, protocol67; CCPU and13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Prior T491 integration package:
D5D36B27-D90B-45A2-9ED4-59657AE6EC8B. Its acceptance verified13 host images at the then-current publication destinations. Joint acceptance is complete;10 retained gate results remain tied to the initial merged package. Previous S21 package Full36/36 passed through
recorded continuations; earlier failures remain in the S21 receipt. Real
Win95 CALC fast/held clicks pass with DOSONLY0 and1. This is normalized
frontend input coverage, not raw RDP capture. In that S21 batch only ntvdm.exe's source-input
hash changed; isolated identities are restamped for independent tests.
The73-member guest archive is unchanged. Under S11, addons and setup tools
are excluded from O:/WINNT and winnt.zip; their release artifacts remain in
assets/release and entrypoints under tools.
Source baseline: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Non-guest mirrors:1417 files,878 byte-identical,1181 identical after evidenced
#error exclusions,236 different,1758 points/32638 changed lines (T493 graphics resume +1 point/+6 lines).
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
