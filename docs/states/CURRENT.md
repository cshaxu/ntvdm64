# Project Status

## Current Work

**Active: M0 T485 S21** (Ordinary Mode), audio support.
S20 completes LFN support with runtime2 final-package Full27/27.
[Closure](../etc/evidence/t485-s1/s20-closure.md),
[receipt](../etc/evidence/t485-s1/s20-final-result.json).
All159 migration directories remain complete. T485 continues through S21 audio
and S22-S25 XP mirror-diff audit/simplification. Win95 restart-to-DOS remains
outside this T at the end of [Queue](QUEUE.md).
[Working plan](../etc/operations/m0-t485-h-repair-plan.md).

## Active Packet

| Field | Record |
| --- | --- |
| Identifier Mode | M0 T485 S21, Ordinary Mode. |
| Candidate Proposal | [XP baseline migration](../proposals/proposal-windows-xp-ntvdm-baseline-upgrade-001.md). |
| Admission And Approval | Owner continuous-execution goal and explicit S21 audio allocation after S20 LFN. |
| Objective | Prove actual guest audio output and lifecycle through existing XP guest, worker and host providers; repair demonstrated defects with minimal adaptation. |
| Reference Baseline | S20 runtime2 Full27/27, including permanent LFN gate; all159 migration directories complete; fixed XP a2f6d7c93aa4f11efc51147566d5961c59a8ef89. |
| Files And ABI Surface | Existing WOW multimedia and DOS sound providers, their current host bindings, shared media probe and affected integration runners. Inspect actual callers before changing ownership. |
| Applicable Rules | [Execution](../rules/EXECUTION.md), [architecture](../rules/ARCHITECTURE.md), [coding](../rules/CODING.md), [documents](../rules/DOCUMENT.md), [source policy](../etc/operations/policy/source-policy.md). |
| Verification | Each P cached full build, dual publication/hash verification, affected targeted tests, commit and push. Every10 completed files and S closure require final-package Full; unchanged runs retry only failed/unexecuted gates. |
| Expected Markers | Distinguishable real audio output, actual guest/provider success and completion, close/reset/callback resource lifetime, truthful unavailable-device errors and relevant regression. Silence-buffer completion alone is insufficient. |
| Asset Needs | Approved original XP media from winnt.zip; existing independent media/timer probes and host output endpoint. Record actual endpoint availability. |
| Constraints | No original guest patch/rebuild, Computer Use, parallel audio implementation, filename special case or false success when output is unavailable. |
| Non-goals | LFN is S20; XP residual mirror audit is S22-S25; Win95 restart-to-DOS remains the last Queue candidate. |
| Reporting Requirements | Brief each bounded change; actual caller/provider and published test identity, supported audio paths and explicit boundaries, mirror census and nonerror delta. |
| Stop Conditions | Missing required immutable input, unproved ABI or material new boundary, mirror growth outside standing approval; present concrete evidence and bounded options. |
| Exit Criteria | Actual audio output and lifecycle requirements proven or explicitly owner-dispositioned; coherent final package Full, clean committed/pushed delivery. |
| Original Owner Request | Support audio through original XP guest binaries without modifying them; preserve minimal mirror diff and component boundaries. |
| Similar-Issue Sweep | Silent-buffer or no-device false pass, guest/host format conversion, asynchronous callback and buffer lifetime, reset/close cleanup and DOS versus WOW provider ownership. |

## S21 Progress

[P1](../etc/evidence/t485-s1/s21-p1-audio-output.md) extends the existing media
probe with500Hz/1000Hz output and a test-only render-loopback witness. Final
runtime1 actual output and guest buffer retirement pass, as do cached build,
no-playback negative control and dual26 publication hashes. No product,
mirror or original guest modification. DOS sound and active-playback lifecycle
remain S21 work; silent-buffer/timer results alone do not close this S.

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

Non-guest mirror census:1340files,801byte-identical,812nonerror-identical,
528different,8192points/45674lines; all1340 use registered XP objects.
S16 delta:0/0/0/0/+1/0; only nt_event.c's delivered TSR completion ordering
changes mirror source relative to S15. P16 delta is zero.
Latest Full checkpoint is S20 P2/runtime2,27/27; the earlier S16 Full25/25 includes real DOS4GW
menu rendering, Win3.1 standard/enhanced and Win95 desktops, SOL Options,
WOW windows, input/lifecycle and KB16 TSR normal exit. Existing Win95 normal-exit
boundary remains explicit; this is not a claim of every guest API's coverage.
