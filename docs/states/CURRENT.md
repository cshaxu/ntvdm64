# Project Status

## Current Work

**Active: M0 T485 S23** (Ordinary Mode), mvdm-host XP mirror-diff minimization.
S21 audio completes with runtime2 final-package Full28/28.
[Closure](../etc/evidence/t485-s1/s21-closure.md),
[receipt](../etc/evidence/t485-s1/s21-final-result.json).
All159 migration directories remain complete. T485 continues through S22-S25;
Win95 restart-to-DOS remains outside this T at the end of [Queue](QUEUE.md).
[Working plan](../etc/operations/m0-t485-h-repair-plan.md).

## Active Packet

| Field | Record |
| --- | --- |
| Identifier Mode | M0 T485 S23, Ordinary Mode. |
| Candidate Proposal | [XP baseline migration](../proposals/proposal-windows-xp-ntvdm-baseline-upgrade-001.md). |
| Admission And Approval | Owner continuous-execution goal and appended S22-S25 audit tasks. S22 census is complete; its closure delivery precedes S23 implementation. |
| Objective | Audit every remaining mvdm-host XP difference in S22 order; restore original code wherever feasible and minimize evidence-backed adaptations. |
| Reference Baseline | Fixed XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw Git objects; S21 final package; all159 directories migrated. S22 census8202points/45664lines; mvdm-host7321points/12742lines across429 differing files. |
| Files And ABI Surface | mvdm-host remaining mirror differences and directly coupled consumers, ordered by s22-files.csv and s22-points.csv. Required original ABI and CCPU behavior remain. |
| Applicable Rules | [Execution](../rules/EXECUTION.md), [architecture](../rules/ARCHITECTURE.md), [coding](../rules/CODING.md), [documents](../rules/DOCUMENT.md), [source policy](../etc/operations/policy/source-policy.md). |
| Verification | Complete each file before its batch; ordinary P cached full build, dual publication, affected tests, commit/push. Every10 completed files and S closure require cached full build, dual publication/hash verification, Full, commit and push; unchanged failed/unexecuted gates only may be retried. |
| Expected Markers | Every mvdm-host point has restoration or evidence-backed minimal-residual disposition; files, points, totals and pending decisions synchronized; final-package evidence. |
| Asset Needs | Local fixed XP Git objects, existing source ledgers, current repository and published package. |
| Constraints | Preserve original guest and proved error exclusions. Raw-byte-sensitive census includes newline/EOF/#line. Review complete omitted units; separately prove responsibility, original limitation and minimal adaptation. Batch mechanical recovery per file; no circular evidence, diagnostic-line retention rationale or complexity transfer. Continue current DIR cursor and valid evidence, without restarting the audit. |
| Non-goals | Independent non-mvdm review belongs to S24; S25 reconciles guest originals and final closure. Win95 restart-to-DOS is outside T485. |
| Reporting Requirements | Per-file baseline, nonerror points/lines, before/after/delta, dispositions and evidence, cumulative and total counts; guest counts separate. |
| Stop Conditions | Missing/ambiguous original or exclusion mapping must be resolved before assigning verified counts; material new boundary or unapproved mirror growth needs owner disposition. |
| Exit Criteria | All assigned mvdm-host points resolved or explicitly owner-dispositioned, pending decisions synchronized, required final delivery and architecture/quality self-review completed. |
| Original Owner Request | Append multiple XP mirror-diff audit and simplification S tasks to this T; original-first, evidence-required retention and minimal points/lines. |
| Similar-Issue Sweep | Missing files, stale hashes, newline/EOF masking, fragmented diffs, invalid error masks, obsolete baseline mappings and circular adaptation justification. |

## Side audio follow-up

Runtime4 paused-DMA completion-IRQ repair is delivered and owner accepted repeated
play and audio quality. Cached build, dual26 hashes, core/DOS/WOW/real Win31
playback and normal exit passed. No remaining audio acceptance gap.
[Evidence and original attempts](../etc/evidence/t485-s1/s23-sound-dma-repair.md).
This independent repair does not increase ordered audit-file completion counts.

## Win95 sound repair

Dual-published; owner accepted WAV/MIDI. CPU2304/0 and40MCI/two-tone pass.
Known exit1 remains. [Receipt](../etc/evidence/win95-softpc-sound-result.json)
records backups, source census and limitations; P40 Full is not reused.

## S23 Progress

Completed380/429 reviewed and delivered.
6876/7321 initial points examined;445unreviewed.
P87 delivered380: -60/-53; build0,dual26,core3,Full32/32.
Cumulative5796points/7442lines; pending1166; next Full390.
P71/P72 delivery evidence remains indexed in the receipt collection.
P73 delivered audio repair, -38/-826; build/dual26/core and guest audio passed.
[Receipt](../etc/evidence/t485-s1/s23-p73-result.json).
P74 delivered307 and MIDI/mixer,-10/-16; build/dual26/targeted passed.
[Receipt](../etc/evidence/t485-s1/s23-p74-result.json).
[Review](../etc/evidence/t485-s1/s23-host-fm-midi-mixer-review.md).
P75 files308-309 delivered:11/21 to0/0; build0,dual26,Product and PEB checks pass.
[Receipt](../etc/evidence/t485-s1/s23-p75-result.json).
[Review](../etc/evidence/t485-s1/s23-host-security-sound-review.md).
P76 file310 delivered1/3 to0/0; build0,dual26,x86/x64 thread tests,Full32/32.
[Receipt](../etc/evidence/t485-s1/s23-p76-result.json).
[Review](../etc/evidence/t485-s1/s23-host-thread-exit-review.md).
P81 delivered340,-211/-209; build0,dual26,core3,Full32/32. Next Full350.
P82 delivered343,-9/-10; build0,dual26,Product8/8,remote4/4,ABI pass; pending914.
P83 delivered347,-9/-14; build0,dual26,Product8 and WOW3 pass; pending917.
P84 delivered350:-8/-7; build0,dual26,core6,Full32/32; pending959. Next Full360.
P85 delivered360: -18/-20; build0,dual26,core8,Full32/32; pending1002.
P86 delivered370: -77/-94; host build0,dual26,core8,Full32/32; pending1047.
Joint addon: unified mouse, IRQ-return DS fix; dual hash/probes7/Windows3 pass.
Cumulative reduction5736points/7389lines; next Full380.
P70 delivered301-302 and addon: -13/-26; build0,dual26,Product8/core5/addon pass.
[Receipt](../etc/evidence/t485-s1/s23-p70-result.json).
[Review](../etc/evidence/t485-s1/s23-host-ntfun-pif-review.md).
Approved retains0; pending1166audit rows; P74 has8 verified residuals awaiting owner decision. Partial restoration does
not eliminate X06688:8lines became2 and its residual remains pending.
P55 delivered0ee0fac07; its linked receipt preserves Full32/32 and census.
P56 delivered97c89b6e7; build0,dual26,Full32/32.
[Receipt](../etc/evidence/t485-s1/s23-p56-result.json),
[review](../etc/evidence/t485-s1/s23-video-gvi-review.md).
P57/P58 deliveries and validation remain in their [receipts](../etc/evidence/t485-s1/README.md).
[Receipt](../etc/evidence/t485-s1/s23-p55-result.json).
[Review](../etc/evidence/t485-s1/s23-video-entry-review.md),
[points](../etc/evidence/t485-s1/s23-video-entry-points.json).
Earlier P42-P54 evidence remains in the indexed [delivery receipts](../etc/evidence/t485-s1/README.md).

Owner-directed recheck completed8/8 earlier files without double counting:
[recheck](../etc/evidence/t485-s1/s23-reviewed-files-recheck.md).
Diagnostic line drift is not retention evidence; its nine retention opinions
were withdrawn. Actual functional/ABI evidence and per-point changes are in
[command review](../etc/evidence/t485-s1/s23-command-lines-review.md),
[DBG ABI](../etc/evidence/t485-s1/s23-dbgdll-abi.md),
[exception](../etc/evidence/t485-s1/s23-excptn-review.md),
[small files](../etc/evidence/t485-s1/s23-dbgdll-small-files.md) and
[USERENV](../etc/evidence/t485-s1/s23-cmdenv-review.md).

Completed ten-file Full checkpoints: [P5](../etc/evidence/t485-s1/s23-p5-result.json)
and [P9](../etc/evidence/t485-s1/s23-p9-result.json), each final-package28/28.
Ordinary targeted deliveries: [P7](../etc/evidence/t485-s1/s23-p7-result.json),
[P8](../etc/evidence/t485-s1/s23-p8-result.json),
[P10](../etc/evidence/t485-s1/s23-p10-result.json),
[P11](../etc/evidence/t485-s1/s23-p11-result.json). Each receipt preserves its
source/package identity, dual-publication verification and actual tests.

P61/P62 delivery: [CPU layout evidence](../etc/evidence/t485-s1/s23-host-cpu-layout-review.md).

P63 file287 delivered; [cdecl restoration and verification](../etc/evidence/t485-s1/s23-host-error-review.md).

P64 delivered files288/coupled290, -316points/-386lines; thread lifecycle repair.
[Receipt](../etc/evidence/t485-s1/s23-p64-result.json),
[review and verification](../etc/evidence/t485-s1/s23-host-event-review.md).

P65 file289 nt_fdisk.c4/4 to0/0; original tokens and4 exclusions unchanged.
Checkpoint290: build0,dual26,Full32/32 on recorded fixtures; failures preserved.
Win31 MIDI uses established P59 W31-o; current W31 mismatch is not repaired.
[Receipt](../etc/evidence/t485-s1/s23-p65-result.json).
[Review](../etc/evidence/t485-s1/s23-host-fdisk-review.md).

P66 file291 nt_graph.c:182/339 to17/159 (-165/-180).
Build0,dual26,seven targeted checks pass; native Console observation unavailable.
17 residuals pending; cumulative reduction5022/5781.
[Receipt](../etc/evidence/t485-s1/s23-p66-result.json).
[Review](../etc/evidence/t485-s1/s23-host-graph-review.md).

P67 files292-296:76/81 to3/6 (-73/-75); cumulative5095/5856.
Build0,dual26,Product8 and keyboard/interrupt targeted passed; pending807.
[Receipt](../etc/evidence/t485-s1/s23-p67-result.json).
[Review](../etc/evidence/t485-s1/s23-host-input-layout-review.md).

P68 files297-300:79/213 to15/153 (-64/-60); cumulative5159/5916.
Build0,dual26,Full32/32; pending822.
[Receipt](../etc/evidence/t485-s1/s23-p68-result.json).
[Review](../etc/evidence/t485-s1/s23-host-memory-mouse-review.md).

P69: owner-requested MOUSE30/tools integration; binary unchanged, mirror delta0.
[Review](../etc/evidence/t485-s1/s23-p69-result.json).

## Earlier S23 deliveries

P12-P24 delivered files29-80 with targeted checks and Full checkpoints.
Their original attempts, identities and limitations remain in the indexed
[delivery receipts](../etc/evidence/t485-s1/README.md).

## S22 Closure Record

[Closure](../etc/evidence/t485-s1/s22-closure.md),
[receipt](../etc/evidence/t485-s1/s22-final-result.json),
[registers and method](../etc/evidence/t485-s1/s22-census-method.md).
All3086 originals mapped;1746 guest files exact. Corrected measurement is
8202points/45664lines, not a source delta. Source delta0; stale nt_event.c row
reconciled. All new points unreviewed; pending decision register empty.
Unchanged runtime2 build/dual26 hashes/Full28 reused under no-repeat rule.

## S21 Closure Record

[Closure](../etc/evidence/t485-s1/s21-closure.md),
[receipt](../etc/evidence/t485-s1/s21-final-result.json).
Runtime2 cached build,dual26 host hashes and one uninterrupted Full28/28 pass.
Actual WOW/DOS PCM output, queued buffer reset/close/reopen, completion IRQ and
Win16 timer callback/cancel pass. No product/mirror/original guest change.
MIDI synthesis, physical speaker and input capture are not claimed; Win95
normal-exit retains its approved boundary. The commit containing this record is the S21 closure delivery.

## S20 Closure Record

[Closure](../etc/evidence/t485-s1/s20-closure.md),
[receipt](../etc/evidence/t485-s1/s20-final-result.json).
P1 repairs counted OEM output. P2 proves concurrent DOS/WOW LFN searches and
adds guest-lfn to Full. Runtime2 build,dual26 hashes and Full27/27 pass across
an interrupted run and remaining-gate resume; no completed gate was rerun.
No guest/archive/mirror changes. Cold simultaneous broker startup is not
claimed repaired; Win95 normal-exit remains the approved boundary.

## S19 Closure Record

[Closure](../etc/evidence/t485-s1/s19-closure.md),
[inventory](../etc/evidence/t485-s1/s19-closure-inventory.json),
[receipt](../etc/evidence/t485-s1/s19-final-result.json).
22/22 directories;532 unique raw XP files,294 retired paths,6 duplicate mappings.
Final runtime9 build,dual28 hashes,71 media identities and Full26/26 passed.
Owner-approved original WINOLDAP added and old RASAPI16 runtime removed.
All1746 tracked guest files are raw XP originals; no guest rebuild or patch.
Non-guest census1340/801/812/528 files,8192points/45674lines; final P delta0.

## S18 Closure Record

[Closure](../etc/evidence/t485-s1/s18-closure.md),
[inventory](../etc/evidence/t485-s1/s18-closure-inventory.json),
[receipt](../etc/evidence/t485-s1/g069-g075-result.json).
27/27 directories,496 raw originals plus2 dependencies,313 retired paths,
17 duplicate mappings. Final runtime5 build,dual30 hashes,71 media identities,
real multimedia/timer/MCIOLE checks and Full25/25 passed. Zero guest XP diffs.

## S17 Closure Record

[Closure](../etc/evidence/t485-s1/s17-closure.md),
[186-entry inventory](../etc/evidence/t485-s1/s17-closure-inventory.json),
[final receipt](../etc/evidence/t485-s1/g044-g048-result.json).
15/15 directories;137 raw XP originals,40 retired products,9 duplicate mappings.
Final runtime3 build,dual32 hashes,71 identities,four utility checks and
Full25/25 passed. No guest patches/rebuilds. Win95 normal exit remains bounded.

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

Version0.0.485 retains CCPU and13 host images including NTVDMD.DLL,VCDEX.DLL
and VJOY.DLL. Source reference is XP SP1; approved retail media is English
Professional SP3. XP guest media stays original; approved Win95 addon bindings
are separately registered. Runtime archive
identity is separate from source-mirror identity; affected tests use winnt.zip.

Last delivered non-guest source census at S23 P87:1340files,798byte-identical,
1042nonerror-identical,298different,2499points/39637lines;
deleted32369/added7268. All use pinned XP raw objects.
P87 versus P86: nonerror-identical+7/different-7;points-60/lines-53.
[Receipt](../etc/evidence/t485-s1/s23-p87-result.json); last Full380,next390.
Original guest1746 exact; approved RMM runtime17bytes remains separate.

## Recent Governance

No separate governance task is active. P19 preserves the required status sections
and records mirror census and final-package verification in its delivery receipt.
