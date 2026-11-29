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
| Constraints | Preserve original guest without patch/rebuild, valid error exclusions and logical lines. Do not inherit necessary-retain conclusions without evidence; no equal-complexity shim transfer. |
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

Source review28/429 initial differing host files,158/7321 initial points;
initial unaudited7163. P5 validated restorations total19points/63lines, including cmdexec
reduction5points/30lines. The commit containing the joint receipt is P5.
Approved retains0; pending82 audit points (79 original plus X08204/X08217/X08218)
and12 urgent audio points,94 current pending rows. Partial consolidation is not
counted as complete restoration.

Owner-directed recheck completed8/8 earlier reviewed files without double
counting: [recheck](../etc/evidence/t485-s1/s23-reviewed-files-recheck.md).
Diagnostic line drift is not retention evidence; its nine retention opinions
were withdrawn. [DBG ABI](../etc/evidence/t485-s1/s23-dbgdll-abi.md),
[exception](../etc/evidence/t485-s1/s23-excptn-review.md),
[small files](../etc/evidence/t485-s1/s23-dbgdll-small-files.md),
[USERENV](../etc/evidence/t485-s1/s23-cmdenv-review.md) and
[command review](../etc/evidence/t485-s1/s23-command-lines-review.md) preserve
actual functional/ABI/integration evidence for remaining points.

The tenth-file checkpoint is P5: cmdexec.c20points/95lines becomes15/65.
Original declarations/control flow are restored and unreachable post-capture
guards removed, retaining actual capture failure handling and owned inputs.
All unchanged XP lines retain original mapping; no error exclusions change.
The first cached build is invalidated by concurrent diagnostic source edits
(build/t485-s23/p5/attempt1-invalidated.json), not delivery evidence.
The subsequent joint cached build passed and runtime2 is dual-published with
26 matching installed hashes. cmdexec SHA5339e87e2a9a4d0017b4b09ea5d042ada68856f668c537d83f110da8d66aed87;
audio SHA77679320bb6a51728d7db49907f350b32d49664e01365ddbfcb267aa013583ba.
Final runtime2 Full passed28/28, including COMMAND/native return, Windows
desktops, SOL Options, lifecycle and actual DOS4GW/NESticle.
[Joint receipt](../etc/evidence/t485-s1/s23-p5-result.json) records identities,
all gates, preflight failures and census/delta. No passed gate was repeated.
Documentation governance passes; this record accompanies the joint P5 delivery.

During Full, read-only review of cmdkeyb.c completed: X00063 remains1point/5lines
for package KB16/KDF lookup and the required NTVDM.REG override contract.
No source edit; ledger/pending are synchronized. P7 completes cmdmisc.c:
8/93 to6/27; coupled cmdenv.c1/2 to3/16, net0points/-52lines. XP's initial
environment preparation owns WOW projection; the duplicate rebuild is removed.
Cached full build, dual26 hash publication, two real Win16 directory runs
(ordinary/+4096byte environment) and native EDIT/COMMAND return pass.
[Receipt](../etc/evidence/t485-s1/s23-p7-result.json). Logical line checks pass;
#error and original guest preserved. The commit containing this receipt is P7.
Cumulative audit diff reduction19points/115lines. Current population remains
1340/801/814/526 files with8196points/45599lines; P7 delta0points/-52lines.
P8 completes seven DEM files: dem.c4/6 to2/4; dem.h6/6, demdasd.c12/12,
demdisp.c2/2, demerror.c4/4 and demfile.c6/6 each to0/0; demgset.c4/31 to4/27.
Original exclusion conditions, #error and logical line mappings remain.
Directory registration no longer clears before overwrite or substitutes a
zero far-pointer segment. Original guest is unchanged. Cached full build,
dual publication26/26hashes, rebuilt directory-state fixture, two real Win16
directory runs and native EDIT/COMMAND return all pass.
[Receipt](../etc/evidence/t485-s1/s23-p8-result.json). This receipt accompanies P8.
P8 reduction32points/36lines; cumulative delivered audit reduction51/151.
Current non-guest1340/801/819/521 files,8164points/45563lines.
P9 demhndl.c completes the twentieth-file checkpoint:16/62 to13/54.
Cached full build, dual26 publication hashes, rebuilt CCPU page test and
final-package Full28/28 pass in one run. [Receipt](../etc/evidence/t485-s1/s23-p9-result.json).
Cumulative delivered audit reduction54points/159lines; no local unverified
restoration remains. Current non-guest1340/801/819/521,8161points/45555lines.
Original guest1746 files remain byte-exact. Next ordered file demioctl.c.
This receipt accompanies P9; S23 and T485 remain active.
P10 completes demioctl.c1/1 to0/0, demlfn.h1/2 retained with actual
stdcall-import evidence, demmisc.c1/1 and demmsg.c1/1 to0/0, and demsrch.c
16/39 to5/19. Cached full build, dual26 hashes, directory reset115/115 and
final-package DOS/WOW LFN pass. [Receipt](../etc/evidence/t485-s1/s23-p10-result.json).
Cumulative delivered audit reduction68points/182lines; no local unverified
restoration remains. Current non-guest1340/801/822/518,8147points/45532lines.
Original guest1746 byte-exact. This receipt accompanies P10; next file
was dpmi32/data.c. S23 and T485 remain active.
P11 completes data.c3/38 to1/32, debug.c3/3 to0/0 and dpmi32.c7/18 to4/8.
Cached full build, dual26 hashes, descriptor domain, DPMI boundary61cases,
real Win16 directory probe and NESticle menu/Escape all pass.
[Receipt](../etc/evidence/t485-s1/s23-p11-result.json) accompanies P11.
Cumulative delivered audit reduction76points/201lines; no unverified local
restoration remains. Current non-guest1340/801/823/517,8139points/45513lines.
Guest1746 byte-exact. Next ordered file dpmi32.h; S23/T485 remain active.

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

Non-guest mirror census:1340files,802byte-identical,815nonerror-identical,
525different,8189points/45636lines; all1340 use registered XP objects.
S23 P1 delta against S22:0/0/0/0/+1/+5, delayed IRQ bit-mask repair.
S23 P2 delta against P1:0/+1/+1/-1/-1/-20, raw resource LF restoration.
S23 P3 delta against P2:0/0/+2/-2/-13/-13, command line bookkeeping recovery.
Latest Full checkpoint is S21 P2/runtime2,28/28; S23 P1 uses affected targeted
verification as directed. The earlier S16 Full25/25 includes real DOS4GW
menu rendering, Win3.1 standard/enhanced and Win95 desktops, SOL Options,
WOW windows, input/lifecycle and KB16 TSR normal exit. Existing Win95 normal-exit
boundary remains explicit; this is not a claim of every guest API's coverage.
