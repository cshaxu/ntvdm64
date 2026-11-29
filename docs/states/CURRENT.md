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

Owner-reported Win31 Media Player second-play stall was reproduced and repaired:
paused DMA no longer emits a trailing completion IRQ that leaves VPICD IRQ5
masked. Final runtime4 cached build, dual publication26/26hashes, core regression,
real Media Player repeated play/normal Windows exit, DOS audio and WOW media
specialties pass. [Evidence](../etc/evidence/t485-s1/s23-sound-dma-repair.md).
This follow-up changes no audit-file completion count; non#error mirror delta
is0points/+3lines (one guard and two original line mappings), current non-guest
population1340files/801byte-identical/814identical-after-exclusions/526different,
8196points/45651lines. Owner accepted runtime4 after repeated-play/roughness
verification. Three submitted TADA sequences are byte-correct. Repair f05121a1c
is pushed; temporary side installation is cleaned.

## S23 Progress

Source review35/429 initial differing host files,233/7321 initial points;
initial unaudited7088. Approved retains0; pending144 audit points and12 audio
points,156 pending rows. Partial restoration is not full point elimination.
Delivered audit reduction89points/332lines; current population
1340/801/823/517 files,8126points/45382lines. P14 targeted tests pass;
P12 remains the30-file Full checkpoint, next checkpoint40.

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

## P12 current delivery

Files29-30 reviewed: dpmi32.h8/18 unchanged with concrete ABI/CPU evidence;
dpmiint.c47/256 becomes34/224, delta-13points/-32lines. Original control-flow
and excluded-body extent restored; redundant metadata/helper guard removed.
[Review](../etc/evidence/t485-s1/s23-dpmi-dispatch-review.md).
Sealed cached build0, dual26 hashes,61 core cases and Full28/28 pass.
[Receipt](../etc/evidence/t485-s1/s23-p12-result.json) identifies final inputs.
Cumulative delivered audit reduction89points/233lines; no local unverified
restoration remains. This is the third ten-file Full checkpoint.
Current non-guest1340/801/823/517,8126points/45481lines. Original guest1746
remain byte-exact. Initial candidate builds are not final-package evidence.

## P13 current delivery

Files31-34 source review complete. dpmiselr.c9/62 to8/51; three adjacent
files retain8points/33lines with explicit CPU/allocator evidence. Rule and
S23-S25 plan synchronization preserves DIR progress, guest identity and prior
passes; no arbitrary diff target or new parallel ledger. Cached build0, dual26 hashes, descriptor-domain fixture,61 DPMI cases,
real Win16 startup/exit and NESticle menu/Escape pass. Delta-1point/-11lines;
cumulative delivered reduction90/244. Current1340/801/823/517,8125/45470.
[Receipt](../etc/evidence/t485-s1/s23-p13-result.json) accompanies this delivery.
No local restoration remains unverified; P12 Full checkpoint is not repeated.

## P14 current delivery

File35 dpmi386.c3/219 to4/131: restore complete original descriptor function,
with one existing diagnostic binding, and remove the extra getter NULL guard.
Three native pointer units remain omitted with exact CCPU provider evidence.
Actual first compile failure and minimal recovery are preserved in
[review](../etc/evidence/t485-s1/s23-dpmi-dispatch-review.md).
Cached build0,dual26hashes,debug-register/descriptor fixtures,61 DPMI cases,
real Win16 and NESticle menu/Escape pass. Delta+1point/-88lines; cumulative
net reduction89/332. [Receipt](../etc/evidence/t485-s1/s23-p14-result.json).
No local unverified source recovery remains. No original guest changes.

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

## Recent Governance

S16 source closure checks all896 original entries against the fixed XP Git
catalogue and raw bytes, including retired-path absence and duplicate mappings.
Current is compacted after closure; per-P history remains indexed, not dropped.

## Current Technical Baseline

Version0.0.485 retains CCPU and13 host images including NTVDMD.DLL,VCDEX.DLL
and VJOY.DLL. Source reference is XP SP1; approved retail media is English
Professional SP3. No original guest is patched or rebuilt. Runtime archive
identity is separate from source-mirror identity; affected tests use winnt.zip.

Non-guest mirror census at S23 P14:1340files,801byte-identical,
823nonerror-identical,517different,8126points/45382lines;
deleted32343/added13039. All use registered pinned XP objects. P14 delta:
files0/identical0/excluded-identical0/different0,points+1,lines-88
(deleted-90/added+2). Latest Full checkpoint is S23 P12,28/28 at30files;
P14 passes affected targeted tests. Original guest1746 remain byte-exact.
Existing Win95 normal-exit boundary remains explicit; these results do not
claim every guest API is covered.
