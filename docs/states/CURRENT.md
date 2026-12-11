# Project Status

## Current Work

**Active: M0 T495 S8** — Win98 installed startup crash.

## Active Packet

| Packet field | Admitted scope |
| --- | --- |
| Identifier Mode | M0 T495 S8, Ordinary Mode. |
| Candidate Proposal | [Inherited T495 scope](../proposals/proposal-ntvdm-486-profile-001.md). |
| Admission And Approval | Owner reports third-stage crash and subsequent O:/drivec98/WINDOWS/PATCH/WIN.CMD immediate failure. |
| Objective | Reproduce in an isolated copy, identify and repair the actual startup failure, preserve Win95 compatibility. |
| Reference Baseline | b954ea93c; released host FC337648; owner's installed Win98 copy read-only. |
| Files And ABI Surface | Addons and setup launch configuration as supported by evidence; no planned host ABI change. |
| Non-goals | Original guest/NTDOS mutation, reinstalling the owner's system, raw host disk writes. |
| Applicable Rules | Addon-first repair; CMD/native tools entrypoints; independent O:/tmp runtime and installation; no Computer Use. |
| Verification | Exact input identities, native private-desktop observation, targeted controls and relevant Win95 regressions. |
| Similar-Issue Sweep | Check both publication destinations, all thirteen host component hashes/UUIDs, and installed addon identities; preserve the earlier crash as unproven. |
| Expected Markers | Actual failure and corrected original Windows startup/desktop, not process survival. |
| Asset Needs | Existing formal runtime and owner installation copied into isolation; original source remains unchanged. |
| Reporting Requirements | Root cause, candidate versus proven results, source/binary hashes, screenshots where useful, mirror delta. |
| Stop Conditions | Unapproved original guest/host changes or risk to owner installation. |
| Exit Criteria | Repair validated, applicable publication/tests/commit/push; explicitly record any remaining installation gap. |
| Original Owner Request | 第三阶段安装没有进入桌面而是崩溃，后续 WIN.CMD 闪退无法启动。 |

## S8 Current Evidence

The installed PATCH payloads all match assets/release. Host Defender events1116/
1117 record O:/WINNT/system32/ntvdm.exe detection and quarantine at2026-12-11
04:26 UTC, including a running process. The file was absent before restoration. The isolated
runtime copy was quarantined at04:30 UTC during hash verification (error225),
before guest execution. This establishes the subsequent launch blocker, not
the cause of the earlier third-stage failure. No security settings, original
installation or production code were changed. Evidence and isolated runner:
build/t495-s8/defender-events.json and reproduce.mjs. Owner then requested recompilation and dual-location restoration. The rebuilt
EXE differs from the prior publication only in PE timestamps; all26 component
hashes and package UUIDs pass after transactional restoration to assets/release
and O:/WINNT/system32, with updated matching manifests. Evidence:
build/t495-s8/restore-result.json. No Defender settings changed, and Win98 was
not started; owner manual testing is next. S8 is not closed.

## S7 Closure Record

[Closure](../history/m0-t495-s7-closure.md) and
[evidence](../etc/evidence/t495-s7-extended-dpb.md): FATCMP95 unsupported extended
DPB fallback works with nonzero caller buffers. Published SYS and the owner's
O:/pwin98/PATCH copy match.32 addon groups and targeted DOS/Win95 tests pass;
the original Win95 exit timeout is retained without an asserted root cause.
Win98 disk-check return0 is proven; complete installation remains manual.
Host unchanged; mirror delta zero points/zero lines.

## S6 Closure Record

[Closure](../history/m0-t495-s6-closure.md) and
[delivery evidence](../etc/evidence/t495-s6-cmd-dependencies.md): patch packages
use CMD/native tools without Node or CMake. Build and generated staging CMDs use
CMD/CMake. Cached builds and targeted regressions pass, including Win95/Win98
media preparation and rollback without either interpreter. Existing host
publication is unchanged. Mirror delta zero points/zero lines.

## S5 Closure Record

[Owner-scoped closure](../history/m0-t495-s5-closure.md) and
[NLS delivery](../etc/evidence/t495-s5-nls.md): final package
FC337648-88EB-4E6E-BB0E-A2F6F42BEE00,26 publication hashes,607 units and36
integration gates with explicit equivalent-input/retry accounting. Win95 desktop,
WAV/MIDI, LFN and fullscreen checks pass. Win98 reaches second-stage hardware
initialization; complete installation is not claimed. Mirror delta0 points/0 lines.

## S4 Closure Record

[S4](../etc/evidence/t495-s4-spc486-units.md) closed with CR0.WP, XADD
and NPX repairs, 601/601 units (155.104s), all 15 source witnesses and SPC386
stack/NPX/TLB controls. Both product batches completed small five-step delivery.
Mirror increment: +11 points/+22 lines. S5 remains active; T495 is open.

## S3 Closure Record

The [SPC486 delivery record](../etc/evidence/t495-s3-spc486-delivery.md)
and [Full integration receipt](../etc/evidence/t495-s3-spc486-full-verification.json)
record 36/36 passing integration gates on one dual-published package.
S3 reused S2 units; S4 added 486 cases.

## S2 Closure Record

[S2 units](../etc/evidence/t495-s2-spc486-unit-verification.md): 597/597
executions, five lanes, 110.653s; alternate-graph CCPU TLB verified. S1 worker
unchanged; S3 supplied integration acceptance.

## S1 Closure Record

[S1](../etc/evidence/t495-s1-spc486-build.md): 35 XP branches restored in
15 files; alternate x86 build passed. Default remains SPC386; S2 tested it.

The [S3 evidence](../etc/evidence/t494-s3-architecture-display-rtl.md)
records component ownership, the counted RTL retention decision and the
host display-mode limit.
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
3A6EFE42-C317-4447-90B7-728685872A39.
S2 P2 [restores the C1 ANSI USER display owner](../etc/evidence/t494-s2-delivery.md#p2-original-ansi-user-display-owner).
The two original display symbols and all 49 WOW32 name ordinals
were checked on package 33C63679-B939-4C7C-9F2A-524335308A0C.
S2 P3 [gives the USER helper its C1 data symbol](../etc/evidence/t494-s2-delivery.md#p3-c1-user-shared-data-namespace).
All units and the real SOL Options gate passed on package
74E5F2CF-5990-4C3B-9DDC-0DB325DB350E.
S2 P4 [relocates the C-only declaration assemblies](../etc/evidence/t494-s2-delivery.md#p4-c-only-declaration-assembly).
Both destinations and targeted verification qualify package
47BE2143-5532-4FD2-A936-594C48204C64.

## T494 S3 Closure Record

The [S3 delivery](../etc/evidence/t494-s3-delivery.md) records all five
approved changes. NTVDM retains 314 exports and WOW32 retains 29, with
surviving ordinals preserved. Compat C and header code is 215 lines
smaller. The non-excluded XP SP1 mirror delta is zero points and lines.
The [Full receipt](../etc/evidence/t494-s3-full-verification.json)
records 37/37 gates, 597 unit executions and 568.926 seconds on the
final package. The physical 8-bpp transition remains untested on this host.

## T494 S2 Closure Record

The [four source-boundary deliveries](../etc/evidence/t494-s2-delivery.md)
completed their targeted verification. The [P5 Full receipt](../etc/evidence/t494-s2-full-verification.json)
records 37/37 gates in 559.737 seconds and 597 maintained unit executions
on the final package. Its 13 runtime source hashes match both publication
destinations. The 11 original OLE connections remain. The non-excluded
XP SP1 mirror delta is +1 point and +8 lines in `csenda.c`.

## T494 S1 Closure Record

The owner admitted S2 after delivery of the T494 S1 research. The
[S1 source audit](../etc/evidence/t494-s1-source-closure.md) and
[S1 symbol and export report](../etc/evidence/t494-s1-closure-audit.md)
record the completed inventory, isolated checks and remaining
implementation decisions. S1 was research-only. Its unchanged release
baseline remains qualified by the [37-gate receipt](../etc/evidence/t492-s13-final-verification.json).

## Current Technical Baseline

APP_VERSION0.0.483, protocol67; CCPU and 13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Current T495 S4 P2 SPC486 publication package is
D9C69C54-7F7D-47AA-A2C9-C25812E0435A. The [S4 receipt](../etc/evidence/t495-s4-spc486-units.md)
records WP, XADD and NPX before/after regressions, 600 passing units and four passing integration gates.
All 13 host images match assets/release
and O:/WINNT/SYSTEM32 (26 hashes). Normal builds select SPC386. The previous S7 package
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
Non-guest mirrors:1418 files,885 byte-identical,1178 identical after evidenced
#error exclusions,240 different,1774 points/32694 changed lines (T495 S4 P2 full census).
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

- [T494](../history/m0-t494-closure.md): XP MVDM source closure audit,
  source-boundary repairs and ABI cleanup. Final unfiltered Full 37/37.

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
owner-closed. T492 is owner-closed after S1–S13.
