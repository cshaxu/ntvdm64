# Project Status

## Current Work

**Active: M0 T485 S26** (Ordinary Mode, main worktree).
S25 is closed. P22 integrates S26 through f57030b94 with main4a71661c7.
S26 source review99/99; delivery99/99; S27 follows its closure.

## Active Packet

| Field | Record |
| --- | --- |
| Candidate Proposal | [XP baseline upgrade](../proposals/proposal-windows-xp-ntvdm-baseline-upgrade-001.md). |
| Prior Stage | S25 closed in4a71661c7; independent S26 history retained in codex/t485-s26-non-mvdm. |
| Identifier Mode | M0 T485 S26, Ordinary Mode, integrated main worktree. |
| Admission And Approval | Owner authorized main-worktree integration, full five-step delivery, evidence preservation, removal of the independent worktree, and continuation from file55. |
| Objective | Minimize every non-excluded non-mvdm mirror difference against pinned XP SP1; retain only differences supported by concrete evidence. |
| Reference Baseline | Main baseline 80586402bc015ab3812fb0701f6aad8fa8a8eac9; original fork 21a1d4b889a8b68a3560f3047168598162b2e01d; XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89; existing S22 registers. |
| Files And ABI Surface | src/non-mvdm in DIR order; coupled compat/build/test changes only when necessary and architecture-compliant. |
| Applicable Rules | [Execution](../rules/EXECUTION.md), [architecture](../rules/ARCHITECTURE.md), [coding](../rules/CODING.md), [documents](../rules/DOCUMENT.md), [source policy](../etc/operations/policy/source-policy.md). |
| Verification | Cached full build and relevant tests per substantive batch; Owner now requires a complete Full integration checkpoint for P22. Subsequent batches use targeted tests until all99 files are complete. Publish to main assets/release and O:/WINNT/SYSTEM32. |
| Expected Markers | Original-first dispositions, complete call-chain evidence for residuals, nonerror point/line reduction without shifted complexity or outward dependencies. |
| Asset Needs | Pinned local XP objects, existing original guest archive, worktree-owned build cache and isolated runtime. |
| Constraints | Preserve S25 and original guest; no lib-nxvm changes; no unauthorized mirror growth; preserve unrelated side-session work. |
| Non-goals | S25 production-contract sweep, S27 guest reconciliation, unrelated product changes. |
| Reporting Requirements | Each file entry/exit: points/lines and deltas, evidence, verification, cumulative progress and current total; distinguish local verification from integrated delivery. |
| Stop Conditions | Material unapproved mirror growth or architectural change requires approval; missing evidence requires investigation, not automatic retention. |
| Exit Criteria | All non-mvdm residuals adjudicated; required independent build/publication/tests and branch delivery complete. Main integration and publication must be verified against the merged package. |
| Original Owner Request | Integrate all S26 commits into main without rewriting history, preserve evidence and unrelated work, run full delivery, remove the independent worktree safely, then continue ordered audit. |
| Similar-Issue Sweep | Unconditional omitted functions/declarations/tables, unnecessary guards, formatting and ABI adaptations across every retained branch. |

## S26 Progress

S26 branch f57030b94 is integrated with main S25 closure4a71661c7 in pushed fd6871d65.
Source review99/99files,881/881historical rows plus39replacement points;
0initial rows unreviewed.478whole restorations verified,0local restorations;
437S26 residual decision rows;3excluded-arm measurement corrections.
P25 files58-60 source review complete: dlgmgr2 10/25 ->4/19, dlgmgrc6/6 ->0/0,
dmmnem7/22 ->3/18. Cached build0,dual26,controls42/42 and real SOL Options passed.
P26 files61/62 delivered: edecrare.c10/10 ->0/0; editec.c13/81 ->4/58. SDK pointer declarations restored; only proved native integration residuals remain.
P27 files63-67 source review complete: EDIT16/16 ->0/0; getsetc9/170 ->4/12. Complete GetWindowData and original mapping providers restored; cached build0,dual26,controls42/42 and real SOL Options passed.
P28 files68-74 source reviewed: hdata/lb1 boundaries documented; sixteen whole points restored and verified, lboxctl2 residual1/18 ->1/6. mngrayc9/20 ->3/9; cached build0, dual26 and relevant tests passed; initial fixture assertion corrected, no product rework.
P29 file75 source review complete: ntcftxt.h14/1338 ->10/1305; cached build0, dual26, three class gates and real SOL passed.
P30 file76 source review complete: ntstubs.c30/2236 ->17/2221; cached build0, dual26, native controls and real SOL passed.
P31 file77 source reviewed: res.rc4/89 ->3/13;41 exact XP resource dependencies restored; cached build0, dual26 and targeted verification passed.
P32 file78 source reviewed: rtlinit.c6/11 ->2/6; cached build0,dual26,controls42/42 and real SOL passed.
Delivered non-mvdm435points/26637lines across62differing files of334.
Verified source reduction443/6271; local0/0; separate measurement correction3/12.
Latest verified package: P47,817FF76D-8A4E-471B-9432-57CF078A6EC0. Cached build0,dual26,original BaseSrv lifecycle and final Full33/33 passed; [receipt](../etc/evidence/t485-s26/p47-result.json). All99 files source-reviewed/delivered. File99 exports.c2/24 ->2/11; original harmless text restored; unsupported private wrapper omission proven by failed real link. [Closure readiness](../etc/evidence/t485-s26/closure-readiness.md) awaits owner disposition of435live residual points/26637lines, represented by437records including2zero-point historical associations. S26 remains active pending disposition.
P22 delivered and pushed; independent worktree removed after9167 evidence hashes matched. Later ordinary batches retain targeted cadence; S26 is not closed.
[Ordered evidence](../etc/evidence/t485-s26/README.md).

## S25 Closure Record

[Closure](../etc/evidence/t485-s25/closure.md),
[P63 final receipt](../etc/evidence/t485-s25/p63-result.json).
Production1873/1873 and non-production1902/1902 source-reviewed in frozen DIR
order. Non-production:179 verified repairs,151 retirements,63 archive rows,
2 owner-accepted historical-boundary rows; all other dispositions recorded.
No pending migration disposition. The nine stale tags missed by the earlier
pending-only filter were reconciled in P63, including XP pipe syntax and
Win95 path rollback fixes. Existing independent product diagnostic debts remain
in TODO, not silently marked fixed.

P63 cached full build0,dual26,Full33/33 and targeted checks passed. Published
package29DDA0F6-E4ED-438B-B087-C9C5A8317FAC; isolated Full changes only the one
package GUID in each of13 images. Production-file Full counter resets to0.
P63 mirror source delta0. Original guest remains unchanged.
Unrelated concurrent performance-proposal/evidence edits are preserved separately.

## Owner-directed PCM dependency repair

Owner-authorized main-worktree source repair on2026-12-03 moves existing CPU/DSP
operations from B compat/sb_pcm into C2 nt_sbdsp, using the existing typed PCM
notification callback. Cached build, worker117 A/B objects,12 DMA cases and
actual Win31/Win95 WAV/MIDI all pass on isolated package8DC24D85-0BE8-449F-A296-35B2500F761B.
Win95 retains known exit1. Six native library graphs also pass; the unrelated
WOW32 include-root failure remains explicit. Mirror delta0points/+13lines.
Side source commit67ff9c46f is included in P28 shared publication. Main architecture review and117-object/12-case rechecks pass; scoped acceptance recorded in the linked repair evidence. No all-B-clean or S26 closure claim.
[Repair evidence](../etc/evidence/sb-pcm-boundary-repair.md).

## Side audio follow-up

Runtime4 paused-DMA IRQ repair delivered; owner accepted repeat play and quality.
[Build/publication/tests and attempts](../etc/evidence/t485-s1/s23-sound-dma-repair.md).
Independent repair, not an ordered audit-file completion.

## Win95 sound repair

Dual-published; owner accepted WAV/MIDI. CPU2304/0 and40MCI/two-tone pass.
Known exit1 remains. [Receipt](../etc/evidence/win95-softpc-sound-result.json)
records backups, source census and limitations; P40 Full is not reused.

## S24 Closure Record

[Closure](../etc/evidence/t485-s24/closure.md),
[register](../etc/evidence/t485-s24/items.csv),
[final receipt](../etc/evidence/t485-s24/p42-result.json).
36/36 active dispositions resolved:35 implemented, one disproved removal;
Q030 separately withdrawn by owner. Seven machinery reductions delivered.
P42 ca69a5c13 preserves original EXEC return ownership and passes Full33/33,
including Win30 enhanced roundtrip and Win31 normal exit. Win95 exit1 remains
approved. Cached build/dual publication and39 identity checks pass; mirror
and original guest delta0. Prior failed attempts remain indexed in the closure.

## S23 Closure Record

Owner approved the current ledger and closure.429/429 files delivered;
7321 initial points reviewed;1372 residual rows approved (1368points/6420lines,
four consolidated zero-size references), plus prior IRQ1point/5lines.
Cached build,dual26,XMS146/0,Full32/32 are the unchanged P102 delivery;
closure reverified all3086 source and26 published hashes. No repeat Full.
[Closure](../etc/evidence/t485-s1/s23-closure.md),
[receipt](../etc/evidence/t485-s1/s23-closure-result.json),
[review and file index](../etc/evidence/t485-s1/s23-closure-readiness.md).
Cumulative source reduction6046points/7734lines; current host1369/6425.
Earlier P evidence and limitations remain in the
[delivery index](../etc/evidence/t485-s1/README.md). Approval is scoped to the
current ledger, not new differences or blanket future retention.

## S22 Closure Record

[Closure](../etc/evidence/t485-s1/s22-closure.md),
[receipt](../etc/evidence/t485-s1/s22-final-result.json),
[registers and method](../etc/evidence/t485-s1/s22-census-method.md).
All3086 originals mapped;1746 guest files exact. Corrected historical census
8202points/45664lines is a measurement change, not source delta; Full28 reused.

## S21 Closure Record

[Closure](../etc/evidence/t485-s1/s21-closure.md),
[receipt](../etc/evidence/t485-s1/s21-final-result.json).
Runtime2 build,dual26 and Full28 passed; source delta0. Detailed audio/timer
coverage and excluded physical-speaker/input-capture claims remain in the receipt.

## S20 Closure Record

[Closure](../etc/evidence/t485-s1/s20-closure.md),
[receipt](../etc/evidence/t485-s1/s20-final-result.json).
Counted OEM output and concurrent DOS/WOW LFN delivered; runtime2 dual26 and
Full27 passed. Interrupted-attempt evidence and limits remain in the receipt.

## S19 Closure Record

[Closure](../etc/evidence/t485-s1/s19-closure.md),
[inventory](../etc/evidence/t485-s1/s19-closure-inventory.json),
[receipt](../etc/evidence/t485-s1/s19-final-result.json).
22/22 directories and Full26 delivered;1746 raw XP guest files exact.
Approved WINOLDAP/RASAPI16 replacement and media identities are in the receipt.

## S18 Closure Record

[Closure](../etc/evidence/t485-s1/s18-closure.md),
[inventory](../etc/evidence/t485-s1/s18-closure-inventory.json),
[receipt](../etc/evidence/t485-s1/g069-g075-result.json).
27/27 directories delivered. Runtime5 build,dual30,71 media identities,
multimedia/timer/MCIOLE and Full25/25 passed; guest XP diff0.

## S17 Closure Record

[Closure](../etc/evidence/t485-s1/s17-closure.md),
[186-entry inventory](../etc/evidence/t485-s1/s17-closure-inventory.json),
[final receipt](../etc/evidence/t485-s1/g044-g048-result.json).
15/15 directories delivered. Runtime3 build,dual32,71 media identities,
utilities and Full25/25 passed. Original guest preserved; Win95 exit bounded.

## S16 Closure Record

[Closure](../etc/evidence/t485-s1/s16-closure.md),
[896-entry inventory](../etc/evidence/t485-s1/s16-closure-inventory.json),
[final receipt](../etc/evidence/t485-s1/g031-g033-result.json).
33/33 directories:511 retained-path entries,72 relocated,313 retired;
578 unique raw XP originals plus one direct original dependency.
Original guest media is reconciled in winnt.zip and used by tests.
Final runtime16 cached build,dual32 hashes,71 media identities and Full25/25
passed. Win95 normal exit remains the approved boundary.
S16 includes P10's host TSR completion fix; failed candidates remain recorded.

## S15 Closure Record

[Closure](../etc/evidence/t485-s1/s15-closure.md),
[inventory](../etc/evidence/t485-s1/s15-closure-inventory.json),
[receipt](../etc/evidence/t485-s1/n026-result.json).
N013-N026 delivered14/14;runtime108 Full24/24. Overall62/159 at S15 end.

## S14 Closure Record

[Closure](../etc/evidence/t485-s1/s14-closure.md).

## S13 Closure Record

[Closure](../etc/evidence/t485-h-repair/s13-closure.md).

## S12 Closure Record

[Closure](../etc/evidence/t485-h-repair/s12-progress.md).

## S11 Closure Record

[Closure](../etc/evidence/t485-h-repair/s11-progress.md).

## S10 Closure Record

[Closure](../etc/evidence/t485-h-repair/s10-progress.md).

## S9 Closure Record

[Closure](../etc/evidence/t485-h-repair/s9-progress.md).

## S8 Closure Record

[Closure](../etc/evidence/t485-h-repair/s8-progress.md).

## S7 Closure Record

[Closure](../etc/evidence/t485-h-repair/s7-progress.md).

## S6 Closure Record

[Closure](../etc/evidence/t485-h-repair/s6-selector-investigation.md).

## S5 Closure Record

[Closure](../etc/evidence/t485-s1/s5-p4-dpmi-ownership.md).

## S4 Closure Record

[Closure](../etc/evidence/t485-s1/s4-closure.md).

## S3 Closure Record

[Closure](../etc/evidence/t485-s1/h022.md).

## S2 Closure Record

[Closure](../etc/evidence/t485-s1/h005-h008.md).

## S1 Closure Record

[Closure](../etc/evidence/t485-s1/README.md).

## Recent M0 Closures

- [T484](../history/m0-t484-closure.md).
- [T483](../history/m0-t483-closure.md).
- [T482](../history/m0-t482-closure.md).
- [T481](../history/m0-t481-closure.md).

## Current Technical Baseline

T485 currently publishes APP_VERSION0.0.483 (protocol67), retaining CCPU and13 host images including NTVDMD.DLL,VCDEX.DLL
and VJOY.DLL. Source reference is XP SP1; approved retail media is English
Professional SP3. XP guest media stays original; approved Win95 addon bindings
are separately registered. Runtime archive
identity is separate from source-mirror identity; affected tests use winnt.zip.

Current non-guest census:1407files,869byte-identical,1170nonerror-identical,
237different,1809points/33096lines (26740removed/6356added), including delivered P47 and separate PCM repair67ff9c46f (+0points/+13lines).
Registered source hashes synchronized through file99; original guest1746 files unchanged.
Relative to main S25 P63: +67files,+71byte-identical,+104nonerror-identical,
-37different,-446points/-6270lines. S26 verified source reduction443/6271, PCM +0/13 and
separate excluded-arm measurement correction3/12 explain the scale change.
Approved RMM runtime17bytes remains separate. See [P22 integration](../etc/evidence/t485-s26/p22-main-integration.md).

## Recent Governance

No separate governance task is active. P19 preserves the required status sections
and records mirror census and final-package verification in its delivery receipt.
