# Project Status

## Current Work

**Active: M0 T485 S26** (Ordinary Mode, owner-authorized independent worktree).
Main-worktree S25 continues separately. Main baseline80586402 is admitted here. Do not merge this branch back or overwrite
its runtime publication until the owner requests integration.

## Active Packet

| Field | Record |
| --- | --- |
| Candidate Proposal | [XP baseline upgrade](../proposals/proposal-windows-xp-ntvdm-baseline-upgrade-001.md). |
| Parallel S Reservation | M0 T485 S25; owner-authorized independent worktree; [admission evidence](../etc/evidence/t485-s26/README.md) |
| Identifier Mode | M0 T485 S26, Ordinary Mode, independent worktree. |
| Admission And Approval | Owner explicitly admits S26 in parallel with S25 on 2026-12-02, with a separate worktree and later owner-directed integration. |
| Objective | Minimize every non-excluded non-mvdm mirror difference against pinned XP SP1; retain only differences supported by concrete evidence. |
| Reference Baseline | Main baseline 80586402bc015ab3812fb0701f6aad8fa8a8eac9; original fork 21a1d4b889a8b68a3560f3047168598162b2e01d; XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89; existing S22 registers. |
| Files And ABI Surface | src/non-mvdm in DIR order; coupled compat/build/test changes only when necessary and architecture-compliant. |
| Applicable Rules | [Execution](../rules/EXECUTION.md), [architecture](../rules/ARCHITECTURE.md), [coding](../rules/CODING.md), [documents](../rules/DOCUMENT.md), [source policy](../etc/operations/policy/source-policy.md). |
| Verification | Cached full build and relevant tests per substantive batch; Full only after all99 initial audit files are complete, per owner override. Publish only worktree-owned assets and isolated runtime, never shared O:/WINNT during parallel work. |
| Expected Markers | Original-first dispositions, complete call-chain evidence for residuals, nonerror point/line reduction without shifted complexity or outward dependencies. |
| Asset Needs | Pinned local XP objects, existing original guest archive, worktree-owned build cache and isolated runtime. |
| Constraints | Preserve S25 and original guest; no lib-nxvm changes; no unauthorized mirror growth; no shared build trees or publication. |
| Non-goals | S25 production-contract sweep, S27 guest reconciliation, merge into main before owner instruction. |
| Reporting Requirements | Each file entry/exit: points/lines and deltas, evidence, verification, cumulative progress and current total; distinguish local verification from integrated delivery. |
| Stop Conditions | Material unapproved mirror growth or architectural change requires approval; missing evidence requires investigation, not automatic retention. |
| Exit Criteria | All non-mvdm residuals adjudicated; required independent build/publication/tests and branch delivery complete. Integration and shared publication remain explicitly pending owner instruction. |
| Original Owner Request | Execute S26 in a separate worktree concurrently with S25; overlay changes only after owner instruction. |
| Similar-Issue Sweep | Unconditional omitted functions/declarations/tables, unnecessary guards, formatting and ABI adaptations across every retained branch. |

## S26 Progress

Independent branch codex/t485-s26-non-mvdm; main S25 untouched.
Source review54/99files,360/881historical rows plus13replacement points;
521initial rows unreviewed.176whole restorations verified,0local whole
restorations;194residual decision rows;3excluded-arm measurement corrections.
Files53/54 combo/comboini delivered by P20. Owner pauses here; file55 not started.
Current non-mvdm713points/28790lines across72differing files of282.
Delivered source reduction165points/4118lines; separate measurement correction3/12.
Latest verified package: P21,15B15018-CAFB-489A-B542-E07AEC642777. Cached build,dual26 and targeted checks passed; [receipt](../etc/evidence/t485-s26/p21-result.json).
Full only after all99files per owner revision. Main-to-S26 baseline merge admitted; no S26-to-main integration.
[Ordered evidence](../etc/evidence/t485-s26/README.md).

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

Independent S26 non-guest census:1355files,816byte-identical,1108nonerror-identical,
247different,2093points/36131lines. All use pinned XP raw objects.
[P17 receipt](../etc/evidence/t485-s26/p17-result.json) records delivered scope;
current totals additionally include local clmsg2points/83lines.
main-worktree S25 is separate. Historical S25 P4 reduced2lines from the
[S23 P102 census](../etc/evidence/t485-s1/s23-p102-result.json); S24 delta0.
Original guest1746 exact; approved RMM runtime17bytes remains separate.

## Recent Governance

No separate governance task is active. P19 preserves the required status sections
and records mirror census and final-package verification in its delivery receipt.
