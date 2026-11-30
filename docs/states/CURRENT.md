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

Ordered source review280/429 differing host files,5181/7321initialpoints.
Seven directly coupled points (five WOW, two startup) examined:5188initialpoints total,
2133initialpoints unreviewed. New X08220 ABI storage binding is separate (old P17 alias X08219).
Approved retains0; pending714audit+12audio=726rows. Partial restoration does
not eliminate X06688:8lines became2 and its residual remains pending.
P55 delivered0ee0fac07; its linked receipt preserves Full32/32 and census.
P56 build0,dual26,Full32/32 passed; retained attempts and census in the [receipt](../etc/evidence/t485-s1/s23-p56-result.json).
[Review](../etc/evidence/t485-s1/s23-video-gvi-review.md).
Per-file hashes, residual evidence and deltas are in the review.
P56 delivered97c89b6e7.
P57 files261-270 layout recovery38/41; cached build0,dual26,Full32/32 pass.
Combined4387/5044; current3908/42035. [Review](../etc/evidence/t485-s1/s23-host-headers-review.md).
Checkpoint270 census3086/0unresolved pass; next280. This delivery commit
contains the [P57 receipt](../etc/evidence/t485-s1/s23-p57-result.json);
five residuals remain pending owner decision, not approved.
P57 delivered057e92ce4 and pushed. P58 files271-279 restored60/67; build0,dual26,Product8/8 and
Win31-enhanced/Win95 fullscreen roundtrips passed;
current3848/41968, combined4447/5111. [P58 receipt](../etc/evidence/t485-s1/s23-p58-result.json). [Review](../etc/evidence/t485-s1/s23-host-graphics-headers-review.md).
[Receipt](../etc/evidence/t485-s1/s23-p55-result.json).
[Review](../etc/evidence/t485-s1/s23-video-entry-review.md),
[points](../etc/evidence/t485-s1/s23-video-entry-points.json).
P54 files231-240 delivered08a04e91d: -288points/-287lines, build0,dual26,
Full32/32. W31 rename preserves444 hashes; P53/P54 enhanced desktop,
fullscreen roundtrip and normal exit passed after WAV endpoint recovery.
Environment labels/native preflight cover Full32 and interactive test families;
P55 validates them. No sound-driver removal or product workaround.
[Environment evidence](../etc/evidence/t485-s1/s23-test-environment-review.md).
Joint launch-tool audit/tests pass; unfinished other-session win30-setup is preserved.
[Review](../etc/evidence/t485-s1/s23-system-cga-review.md),
[receipt](../etc/evidence/t485-s1/s23-p54-result.json).
P53 files227-230 delivery remains in [its receipt](../etc/evidence/t485-s1/s23-p53-result.json).
P52 delivered files223-226 plus two coupled startup points:original value argc
chain restored. Batch-74/-79; cumulative reduction2551points/3112lines.
Final cached build0,runtime-final dual26,Product8/8 startup/DOS/WOW passed.
Census1340/797/957/383,5744points/43967lines; pending581. Guest1746 exact.
[Review](../etc/evidence/t485-s1/s23-support-entry-review.md),
[receipt](../etc/evidence/t485-s1/s23-p52-result.json).
Earlier P51 mouse delivery remains in [its receipt](../etc/evidence/t485-s1/s23-p51-result.json).
Previous checkpoint220 remains in [P50](../etc/evidence/t485-s1/s23-p50-result.json).
Win31/95 WAV/MIDI and DOS/WOW audio remain included; Win95 exit1 bounded.
[P42 RMM/MIDI](../etc/evidence/t485-s1/s23-p42-result.json) retains earlier evidence.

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
Earlier invalidated diagnostic builds are not acceptance evidence. P11 is
pushed as0e9d97719; its61 DPMI cases, descriptor domain, real WOW and NESticle
checks pass. Source/ledger3086 hashes agree; guest1746 remain byte-exact.

P58 delivered487532a48. P59 file280 -28points/-37lines;
current3820/41931, cumulative4475/5148; P59 pushed c5d345ccb.
[Review](../etc/evidence/t485-s1/s23-host-cga-review.md). Build0,dual26,Full32/32; MIDI uses P57 installation now W31-O. W31 failure retained.

## Recent S23 deliveries

- P12: files29-30, dpmiint.c47/256 to34/224; cached build,dual26 hashes,
  core61 and Full28/28 passed. Third ten-file checkpoint.
  [Receipt](../etc/evidence/t485-s1/s23-p12-result.json).
- P13: files31-34; dpmiselr.c9/62 to8/51; rule/plan synchronization,
  cached build,dual26,descriptor/core61,real WOW/NESticle passed.
  [Receipt](../etc/evidence/t485-s1/s23-p13-result.json).
- P14: file35 dpmi386.c3/219 to4/131; original descriptor function restored
  with one existing diagnostic binding. Cached build,dual26,debug/descriptor/
  core61,real WOW/NESticle passed. Commit b7a4124a7 pushed.
  [Receipt](../etc/evidence/t485-s1/s23-p14-result.json).

## Earlier S23 deliveries

P15-P24 delivered files36-80 with targeted checks and Full checkpoints.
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

Non-guest source census at S23 P59:1340files,797byte-identical,
989nonerror-identical,351different,3820points/41931lines;
deleted33230/added8701. All use pinned XP raw objects.
P59 versus P58:files0/byte-identical0/excluded-identical0/different0,
points-28/lines-37(deleted-10/added-27). Build0,dual26,Full32/32.
[Receipt](../etc/evidence/t485-s1/s23-p59-result.json); last Full280,next290.
Original guest1746 exact; approved RMM runtime17bytes remains separate.

## Recent Governance

No separate governance task is active. P19 preserves the required status sections
and records mirror census and final-package verification in its delivery receipt.
