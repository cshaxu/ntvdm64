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
playback and normal exit passed. [Evidence and original attempts](../etc/evidence/t485-s1/s23-sound-dma-repair.md).
This independent repair does not increase ordered audit-file completion counts.

## Win95 sound repair

Dual-published; owner accepted WAV/MIDI. CPU2304/0 and40MCI/two-tone pass.
Known exit1 remains. [Receipt](../etc/evidence/win95-softpc-sound-result.json)
records backups, source census and limitations; P40 Full is not reused.

## S23 Progress

P90 Win30 repair: ROM/UMB boundary C5000->C8000; +1point/+2lines.
Cached build0,dual26,UMB4244/0,actual W30 CAF/Alt+Enter roundtrip and
Full32/32 pass. Published ROM checksum0 and256correct glyphs confirm the
repair. Parallel launcher rollback is covered by final Product8/8 and
parameters22/22; Full32 retained for unchanged worker/guest code.
Original guest unchanged. Ordered audit count remains400/429.
[Evidence](../etc/evidence/t485-s1/s23-win30-rom-umb-repair.md),
[receipt](../etc/evidence/t485-s1/s23-p90-result.json).

Reviewed424/429;424delivered,0local,5unreviewed.
P100 wusercli.c/wutbl.h each1/1->0/0; wutmr.c1/2->XP bytes.
Duplicate timer entry removed; cached build0,dual26,actual USER
ordinary/modal timer+nested fonts,CCPU,Product8/8 passed.
[Receipt](../etc/evidence/t485-s1/s23-p100-result.json).
[Review](../etc/evidence/t485-s1/s23-wow-user-tail-review.md).
P99 wuser31.c3/4->0/0; original GetDCEx and selected layout restored.
Cached build0,dual26,production DC/CCPU and Product8/8 passed.
[Receipt](../etc/evidence/t485-s1/s23-p99-result.json).
[Review](../etc/evidence/t485-s1/s23-wow-user31-review.md).
P98 files419-420: wumsg.h unchanged1/2; wuser.c5/14->2/11 (-3/-3).
Original GetDC restored; cached build0,dual26,Full32/32 passed.
[Receipt](../etc/evidence/t485-s1/s23-p98-result.json).
[Review](../etc/evidence/t485-s1/s23-wow-user-entry-review.md).
P97 wumsg.c45/141->32/138 (-13/-3); final cached build0,dual26,Product8/8.
COPYDATA/DDE/transaction evidence reused for diagnostic-only correction. [Receipt](../etc/evidence/t485-s1/s23-p97-result.json). [Review](../etc/evidence/t485-s1/s23-wow-message-entry-review.md).
P96 wuman.c: -2points/-2lines; original query/unused-declaration controls
prove SDK/compiler boundaries. Cached build0,dual26,Product8/8 passed.
[Receipt](../etc/evidence/t485-s1/s23-p96-result.json).
[Review](../etc/evidence/t485-s1/s23-wow-notify-review.md).
P95 files414-416: -4points/-5lines; cached build0,dual26,Product8/8,
message transaction/original control and actual SOL Options passed.
[Receipt](../etc/evidence/t485-s1/s23-p95-result.json).
[Dialog review](../etc/evidence/t485-s1/s23-wow-dialog-review.md).
[Review](../etc/evidence/t485-s1/s23-wow-comm-layout-review.md).
P94 Clipboard: -6points/-15lines; original descriptor wrapper restored.
Cached build0,dual26,core controls,Product8/8 and both real OLE cases pass.
[Review](../etc/evidence/t485-s1/s23-wow-clipboard-review.md),
[receipt](../etc/evidence/t485-s1/s23-p94-result.json).
P98 delivered Full32/32 at420; next Full is S23 closure.
7289/7321 initial points examined;32unreviewed.
Cumulative6032points/7723lines; pending1344.
Joint Win30 tools verified; details in P89 receipt.

P70-P86 delivery details and Full checkpoints340/350/360/370 remain in the
[delivery index](../etc/evidence/t485-s1/README.md), with their limitations.
Approved retains0; pending1344audit rows; P74 has8 verified residuals awaiting owner decision. Partial restoration does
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

P63-P68 delivered files287-300, including Full checkpoints290/300.
Their [indexed receipts](../etc/evidence/t485-s1/README.md) retain all tests,
mirror statistics, unavailable Console observation and the P65 Win31 MIDI
fixture limitation. No new result supersedes those recorded limitations.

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

Current non-guest source census at S23 P100:1340files,799byte-identical,
1064nonerror-identical,276different,2264points/39358lines;
deleted32347/added7011. All use pinned XP raw objects.
P100 versus P99: byte-identical+1,nonerror-identical+3,different-3;points-3/lines-4.
[Receipt](../etc/evidence/t485-s1/s23-p100-result.json); ordered last Full420,next S closure.
Original guest1746 exact; approved RMM runtime17bytes remains separate.

## Recent Governance

No separate governance task is active. P19 preserves the required status sections
and records mirror census and final-package verification in its delivery receipt.
