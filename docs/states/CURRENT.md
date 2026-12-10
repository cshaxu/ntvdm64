# Project Status

## Current Work

**Active: M0 T495 S5** — install Windows 98 with the SPC486 worker on an isolated copy.

## Active Packet

| Packet field | Admitted scope |
| --- | --- |
| Candidate Proposal | [NTVDM 486 profile](../proposals/proposal-ntvdm-486-profile-001.md). |
| Identifier Mode | M0 T495 S5, Ordinary Mode. |
| Admission And Approval | Owner confirmed S4 closure and admitted S5 for Windows 98 Setup. |
| Objective | Complete Windows 98 Setup on an isolated installation using the SPC486 worker, then boot that installation to its desktop. |
| Non-goals | Guest binary changes, rewriting existing installations, changing the default SPC386 profile, or general Windows 98 application certification. |
| Reference Baseline | S4 final commit 58eaa46ba (601 passing units), SPC486 package D9C69C54-7F7D-47AA-A2C9-C25812E0435A, and S3 Full receipt. |
| Files And ABI Surface | Setup environment, CAB utility and source-owned unit fixtures; owner-approved Win95/Win98 IOS, PDB and LFN addon compatibility repairs. Original guest binaries and host ABI remain unchanged in this addon delivery. |
| Applicable Rules | Execution, architecture, coding and source policy. Preserve original media and guest binaries. |
| Verification | Record media and worker identity. Use a fresh target under O:/tmp, native probes and the existing isolated runner where applicable. Exercise Setup from launch through required restarts and confirm the installed guest reaches its desktop. Apply the S closure delivery gates. |
| Expected Markers | Setup phases and restart transitions, installed desktop evidence, and the identity of the tested SPC486 worker and media. |
| Asset Needs | Owner-selected Chinese Windows 98 First Edition flat media at O:/assets/mswindos/pwin98, with O:/pwin98 as the working media copy. Guest C: maps to the dedicated O:/drivec98 installation target through ntvdm64.ini of the runtime selected by PATH. |
| Reporting Requirements | Report the media, package, Setup phase reached, first failure with evidence if any, and final installed-system result. Record non-error XP SP1 mirror delta for any production repair. |
| Stop Conditions | A required original guest change or production change outside the admitted scope. Report the concrete dependency and evidence before expanding scope. |
| Exit Criteria | Setup completes through required restarts and the newly installed system reaches the desktop using the SPC486 worker. Preserve reproducible evidence and fulfill applicable closure gates. |
| Original Owner Request | S5 要求跑通 Win98 安装程序。收口 S4，准入 S5，给出任务简报。 |
| Similar-Issue Sweep | Compare affected Setup paths with SPC386 and existing Windows gates when necessary to distinguish profile regressions from media or environment issues. |

### S5 P1 — long Cabinet chains

The Win98 media requires a 69-volume chain. CAB.EXE now accepts existing
chains up to 128 volumes and retains the 64-volume pack limit. The synthetic
69-volume regression fails at list on the old binary and passes list, local
replacement and extraction on the published binary. All 24 CAB checks pass.
The original Win95 Cabinet preparation passes with the new tool. On the Win98
media copy, both replaced mouse members were read back, the catalog size was
checked and rollback on a separate copy restored the original Cabinet hashes.
The Windows 98 Setup package and complete installation acceptance are separate
from this CAB delivery. No original XP SP1 mirror source changed.

### S5 partial-drive first-stage result

The [first-stage receipt](../etc/evidence/t495-s5-partial-first-stage.md)
records the default disk check passing on an isolated incomplete C drive and
Setup reaching its restart prompt. The isolated drive was cleaned at exit;
this does not establish a subsequent Win98 desktop.

### S5 P4 — test layout and Full delivery

The [P4 receipt](../etc/evidence/t495-s5-test-layout-delivery.md) records
the coordinated test and addon layout changes, 601/601 units, 36/36 Full
integration gates, and the verified dual publication. Windows 98 Setup
remains the active objective.

### S5 P5 — unified Setup media preparation

The [P5 receipt](../etc/evidence/t495-s5-unified-setup.md) records one Setup
package for both releases, cabinet recovery checks and verified PATCH
deployment. Win98 ran WININIT in isolation and encountered a host
environment-setup error before desktop acceptance.

### S5 P6 — Win95/Win98 addon compatibility

The [addon receipt](../etc/evidence/t495-s5-addon-compatibility.md) records
IOS cache discovery, LFN file flags, protected-mode volume-buffer conversion
and PDB cache-layout repairs. Final addons are published to assets/release;
26 addon unit groups and the isolated Win95 desktop/driver/LFN/volume/audio/
fullscreen/exit gate pass. No mirror delta or host publication is involved.
Win98 reached control-panel and Start Menu installation after the buffer fix,
but is not complete; S5 continues at the subsequent DOS IOCTL wait.

### S5 P7 — short-name file replacement

The [rename receipt](../etc/evidence/t495-s5-lfn-rename.md) records the addon
error retaining Default.sfc as an alias on its backup. Released LFNCMP95.DLL
now leaves legal 8.3 targets with their own name. Old-DLL failure/new-DLL
success, 26 addon groups and Win95 desktop/driver/file/audio/fullscreen/exit
checks pass. Win98 continues in isolation; its final desktop is not accepted.

## S4 Closure Record

The [S4 receipt](../etc/evidence/t495-s4-spc486-units.md) records three
confirmed production repairs with failing-before/passing-after regressions:
CR0.WP translation invalidation, XADD aliased writeback and NPX dispatch.
Both production batches completed cached builds, dual publication, all units,
targeted integration, commit and push. The owner explicitly selected targeted
delivery for these repairs and full units for subsequent test-only coverage.
The final test-only batch passed 601/601 unit executions in 155.104 seconds.
All fifteen restored source files have behavioral witnesses; default SPC386
stack, NPX and TLB controls pass. Non-error mirror delta for S4 totals
+11 points/+22 lines. S5 is admitted, and T495 stays open.

## S3 Closure Record

The [SPC486 delivery record](../etc/evidence/t495-s3-spc486-delivery.md)
and [Full integration receipt](../etc/evidence/t495-s3-spc486-full-verification.json)
record 36/36 passing integration gates on one dual-published package.
The owner directed S3 to use the S2 unit result. S4 owns the new 486 cases.

## S2 Closure Record

The [SPC486 unit receipt](../etc/evidence/t495-s2-spc486-unit-verification.md)
records all 597 maintained unit executions passing across the five lanes
in 110.653 seconds. The CCPU TLB fixture linked and ran from the alternate
graph. The S1 worker hash was unchanged. S3 owns integration qualification.

## S1 Closure Record

The [SPC486 build receipt](../etc/evidence/t495-s1-spc486-build.md)
records 35 restored XP SP1 branches across 15 source files and the successful
alternate x86 build. The ordinary presets still select SPC386. S2 owns the
first runtime gate, the existing unit suite on the alternate profile.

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
