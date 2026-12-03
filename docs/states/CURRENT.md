# Project Status

## Current Work

**No active M/T/S packet.** T485 S26 is owner-closed on 2026-12-03;
T485 remains open between stages. S27 guest/final XP reconciliation is planned,
not yet admitted. See the [existing plan](../etc/operations/m0-t485-h-repair-plan.md).

## S26 closed

[Closure](../etc/evidence/t485-s26/closure.md),
[receipt](../etc/evidence/t485-s26/closure-result.json),
[file table](../etc/evidence/t485-s26/closure-files.csv).
All99 files reviewed/delivered. Owner approved435live residual points/26637lines
in437rows including2historical aliases; active S26 pending rows are now0.
Actual source reduction443points/6271lines; separate measurement correction3/12.
Non-mvdm334files:228byte-identical,272nonerror-identical,62different.
P47 bfd82cade: cached build0,dual26,BaseSrv lifecycle and Full33/33 passed.
Package817FF76D-8A4E-471B-9432-57CF078A6EC0; closure rechecked3153source/26published hashes.
No product or guest changes at closure; no repeat Full. Independent branch is
integrated,9167evidence files preserved and its worktree removed under P22.
Unrelated shared-worktree addon/tools and performance work remains separate.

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
