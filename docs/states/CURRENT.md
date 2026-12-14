# Project Status

## Current Work

**Active: M0 T495 S17 P147 delivered.** T495 and T496 remain open.

## Active Packet

| Field | Scope |
|---|---|
| Identifier Mode | Ordinary T495 S17 P147 |
| Admission And Approval | Owner directed ongoing XP minimization following coordinated P139 handback |
| Objective | Verify DSP headers, high-speed command selection, reset ownership, EOI and physical positioning |
| Non-goals | No original guest changes, new scheduler, global USER state or changed accounting |
| Reference Baseline | Fixed XP a2f6d7c93, NT 05a898819 and read-only SoftPC |
| Files And ABI Surface | DSP host and sound fixture and S17 ledgers. No ABI growth |
| Applicable Rules | Execution, coding, document, source and mirror rules |
| Verification | XP controls, production linkage and targeted tests. Cached build, publication and full units on production change |
| Expected Markers | Behavioral controls and full census |
| Asset Needs | Dual publication when idle, otherwise assets only for production changes |
| Reporting Requirements | Point review, full scan and statistics after each P |
| Stop Conditions | Defer disputes and keep investigating other sites |
| Exit Criteria | Publish audited dispositions. Keep S17 open for remaining sites |
| Original Owner Request | Investigate paired restoration and minimal retained differences |
| Similar-Issue Sweep | Original owners, production consumers and shared declarations |

[P139](../etc/evidence/t495-s17-p139.md) unified SoftPC subset and NTCON ACK. Retained 1826 / 8630. Dual 117D30B4, units 1071, Full 36 + Win95 retry. [P140](../etc/evidence/t495-s17-p140.md) verified four CCPU points, one open. [P141](../etc/evidence/t495-s17-p141.md) SAS consolidation. Effective 1826 / 8617. Dual 4EA0F774, 1071 units. [P144](../etc/evidence/t495-s17-p144.md) effective 1826 / 8614. Dual 3F1FE242, 1075 units. [P145](../etc/evidence/t495-s17-p145.md) effective 1826 / 8613. Dual 534C5A88, 1075 units. [P146](../etc/evidence/t495-s17-p146.md) effective 1826 / 8611. Dual CF76CA27, 2274 units. [P147](../etc/evidence/t495-s17-p147.md) effective 1827 / 8573. Dual EF820AA4, 1075 units. Six distinct production files since Full including addon assembly. [P143](../etc/evidence/t495-s17-p143.md) resolved five device points. [P142](../etc/evidence/t495-s17-p142.md) confirmed both PM widths.

**M0 T496 [S11 closed; S12 P1 open](../proposals/proposal-win95-setup-installation-001.md).** Investigate Windows 3.0 windowed host EDIT.EXE latency and pointer shadow on isolated copies. [P8](../etc/evidence/t496-s11-p8.md) retains the P7 host fix and restores INSIGNIA. Fresh installation moves to S13. T495 keeps its packet.

**M0 T495 S17 P5 closed.** T495 and T496 remain open.
[Context reductions](../etc/evidence/t495-s17-p5.md) record one fewer
point, seven fewer retained lines and eight fewer ledger lines.
Dual publication 1679864F and 879 units passed. Small delivery only.

**M0 T495 S17 P4 audit closed.** T495 and T496 remain open.
[Deferred-point review](../etc/evidence/t495-s17-p4.md) covers all eight
sites. No mirror change or release. SAD production necessity and the
minimal diagnostic and validation contracts remain open for decisions.

**M0 T495 S17 P3 closed.** T495 and T496 remain open.
[Closure](../history/m0-t495-s17-closure.md) and
[P3 controls](../etc/evidence/t495-s17-p3.md) record 3461 ledger points
and 35569 lines, 879 unit runs and 36 Full gates. Dual publication
resumed with 69516950.

**M0 T495 S16 closed.** T496 S1 is closed. T496 and T495 remain open.
[Closure](../history/m0-t496-s1-closure.md) records the verified media
copies, 878 unit runs and 36 distinct Full gates. The
[Setup plan](../proposals/proposal-win95-setup-installation-001.md)
records the remaining S2–S4 acceptance work.

## T495 S16 Closure Record

[C-VID convergence](../history/m0-t495-s16-closure.md) records 3485
points and 35631 lines. The owner temporarily limits publication to
assets/release until explicitly lifted. Preserve the live user runtime.

## T495 S15 Closure Record

[XP residual review](../etc/evidence/t495-s15-xp.md) accounts for 3252
points and 34166 lines, down one point and 38 lines from P6.

## S14 Closure Record

[P6 template migration](../etc/evidence/t495-s14-p6-templates.md) closed at ee92789c2 with 3253 points and 34204 lines.

## S14 P2 Closure Record

[S14 closure](../history/m0-t495-s14-closure.md) covers both the original
[compression](../etc/evidence/t495-s14-mirror-compression.md) and the
[shared fixes and defensive cleanup](../etc/evidence/t495-s14-shared-defects.md).
Final package B8DA6AA1-199A-4DCF-954C-4FA391E26CCD is dual published with
26 matching hashes. Both CPU profiles passed the full 874-case unit checkpoint.
Full passed 36/36 through a documented three-gate continuation. Owned short
copies were cleaned. The reconciled non-error XP inventory is 5391 points
and 37383 lines.

## S13 Closure Record

[S13 closure](../history/m0-t495-s13-closure.md) and
[evidence](../etc/evidence/t495-s13-guest-codepage.md): owner-selected Medium,
package5FBE4894,26 hashes,866 units,656 presentation assertions and Win95/Win31
DIR/VER/EDIT return. Mirror delta0; original installations unchanged; owned copies
cleaned. Delivered separately in b54be4ae7; not part of S14.

## S12 Closure Record

[Closure](../history/m0-t495-s12-closure.md) and
[evidence](../etc/evidence/t495-s12-tss-interrupt.md): one-line full TSS ESP load
in c_intr.c; real INT matrix passes72 stack assertions on each CPU profile.
Complete units866/866; package0E250990 dual published with26 matching hashes.
Mirror increment+1 point/+2 lines. Owner explicitly selected Small: no integration
acceptance is claimed for this package. Original guest and installations unchanged.

## S11 Closure Record

[Closure](../history/m0-t495-s11-closure.md) and
[evidence](../etc/evidence/t495-s11-cvid-local-storage.md):34 C-VID rule files,
1062 heap lifetimes replaced by invocation-owned arrays; source+1096/-2124.
Both CPU profiles pass866 units; final-package Full36/36 passes through recorded
continuations. Package3A4EC1AC is dual published with26 matching hashes.
Actual Win95 GDI median11.42s to4.04s (256 colours),6.05s to2.58s (16 colours),
24 samples/eight natural exits. Cursor-masked rendered pixels agree. Device-only
and application results remain distinct; no host scanout claim. All owned copies
are removed; persistent caches remain. The owner-requested248-file follow-up
found only LF-to-CRLF drift and restored exact HEAD/upstream bytes; source and
package identity remain unchanged, with documentation-only supplementary delivery.

## S10 Closure Record

Closed; original scope, validation limits and delivery are retained in [Closure](../history/m0-t495-s10-closure.md); [evidence](../etc/evidence/t495-s10-default-cpu.md).

## S9 Closure Record

Closed; original scope, validation limits and delivery are retained in [Closure](../history/m0-t495-s9-closure.md); [evidence](../etc/evidence/t495-s9-winlogo.md).

## S8 Closure Record

Closed; original scope, validation limits and delivery are retained in [Closure](../history/m0-t495-s8-closure.md); [evidence](../etc/evidence/t495-s8-conagent.md).

## S7 Closure Record

Closed; original scope, validation limits and delivery are retained in [Closure](../history/m0-t495-s7-closure.md); [evidence](../etc/evidence/t495-s7-extended-dpb.md).

## S6 Closure Record

Closed; original scope, validation limits and delivery are retained in [Closure](../history/m0-t495-s6-closure.md); [delivery evidence](../etc/evidence/t495-s6-cmd-dependencies.md).

## S5 Closure Record

Closed; original scope, validation limits and delivery are retained in [Owner-scoped closure](../history/m0-t495-s5-closure.md); [NLS delivery](../etc/evidence/t495-s5-nls.md).

## S4 Closure Record

Closed; original scope, validation limits and delivery are retained in [S4](../etc/evidence/t495-s4-spc486-units.md).

## S3 Closure Record

Closed; original scope, validation limits and delivery are retained in [SPC486 delivery record](../etc/evidence/t495-s3-spc486-delivery.md); [Full integration receipt](../etc/evidence/t495-s3-spc486-full-verification.json).

## S2 Closure Record

Closed; original scope, validation limits and delivery are retained in [S2 units](../etc/evidence/t495-s2-spc486-unit-verification.md).

## S1 Closure Record

Closed; original scope, validation limits and delivery are retained in [S1](../etc/evidence/t495-s1-spc486-build.md); [S3 evidence](../etc/evidence/t494-s3-architecture-display-rtl.md); [T492 closure](../history/m0-t492-closure.md); [S10 provider audit](../etc/operations/t492-follow-on-plan.md#initial-provider-audit); [XP capability matrix and production footprint](../etc/evidence/t494-s1-inventory.md); [original host closure and exposed interfaces](../etc/evidence/t494-s1-core-closure.md); [completed research audit and candidate evidence](../etc/evidence/t494-s1-closure-audit.md); [source-component closure](../etc/evidence/t494-s1-source-closure.md); [S2 plan and delivery sequence](../etc/operations/t494-xp-mvdm-capability-and-footprint.md#s2-delivery-sequence); [removes the A-to-C1 image query dependency](../etc/evidence/t494-s2-delivery.md#p1-independent-native-image-error-conversion); [restores the C1 ANSI USER display owner](../etc/evidence/t494-s2-delivery.md#p2-original-ansi-user-display-owner); [gives the USER helper its C1 data symbol](../etc/evidence/t494-s2-delivery.md#p3-c1-user-shared-data-namespace); [relocates the C-only declaration assemblies](../etc/evidence/t494-s2-delivery.md#p4-c-only-declaration-assembly).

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
VCDEX.DLL and VJOY.DLL. Current host package is
DC2EB394-1435-4E0E-A231-40982E745D13 (S14,866 units and Full36/36 through
recorded continuations). S13 delivered5FBE4894 under the owner's Medium override;
S12 delivered0E250990 under Small. Previous T495 S4 P2
SPC486 package was D9C69C54-7F7D-47AA-A2C9-C25812E0435A. The [S4 receipt](../etc/evidence/t495-s4-spc486-units.md)
records WP, XADD and NPX before/after regressions, 600 passing units and four passing integration gates.
All 13 host images match assets/release
and O:/WINNT/SYSTEM32 (26 hashes). Normal builds select SPC486; every delivery
runs the maintained CPU units under both SPC386 and SPC486. The previous S7 package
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
The73-member guest archive is unchanged. By publication policy, addons and setup tools
are excluded from O:/WINNT and winnt.zip; their release artifacts remain in
assets/release and entrypoints under tools.
Source baseline: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Current S14 non-guest census:1418 files,857 byte-identical,1054 identical after
evidenced #error exclusions,364 different,5371 points/37355 changed lines.
S14 adds1435 non-error points/1428 lines from verified diagnostic controls;
mirror physical net change is-32923 lines. No effective-code growth is claimed.
Raw newline, EOF and #line differences count. S13 changed no mirror bytes.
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
