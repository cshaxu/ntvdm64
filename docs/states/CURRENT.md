# Project Status

## Current Work

**Active: M0 T485 S20** (Ordinary Mode), LFN support.
S19 P9 completes159/159 migration directories with runtime9 Full26/26.
[Closure](../etc/evidence/t485-s1/s19-closure.md),
[receipt](../etc/evidence/t485-s1/s19-final-result.json).
T485 is not complete: S20 owns LFN, S21 owns audio, and the owner has appended
S22-S25 for XP mirror-diff audit/simplification and final closure. Win95 restart-to-DOS
has moved out of this T to the end of [Queue](QUEUE.md).
The [working plan](../etc/operations/m0-t485-h-repair-plan.md) retains their scope.

## Active Packet

| Field | Record |
| --- | --- |
| Identifier Mode | M0 T485 S20, Ordinary Mode. |
| Candidate Proposal | [XP baseline migration](../proposals/proposal-windows-xp-ntvdm-baseline-upgrade-001.md). |
| Admission And Approval | Owner continuous-execution goal and approved S20 continuation after S19 P9 Full closure. |
| Objective | Complete LFN create/enumerate/rename/error behavior, long/non-ASCII paths, concurrency and cleanup against original XP guest. |
| Reference Baseline | S19 P9 runtime9 Full26/26; all159 directories migrated; fixed XP a2f6d7c93aa4f11efc51147566d5961c59a8ef89. |
| Files And ABI Surface | Existing guest/host filesystem owners, bounded compat bindings, existing private-desktop integration probes and package manifests. Inspect actual owner/caller before changing a boundary. |
| Applicable Rules | [Execution](../rules/EXECUTION.md), [architecture](../rules/ARCHITECTURE.md), [coding](../rules/CODING.md), [documents](../rules/DOCUMENT.md), [source policy](../etc/operations/policy/source-policy.md). |
| Verification | Each P cached full build, dual publication/hash checks, affected targeted tests, commit,push. Every10 completed files and S closure require final-package Full. Unchanged inputs retry only failed/unexecuted gates. |
| Expected Markers | Real guest LFN create/enumerate/rename/error and long/non-ASCII cases, independent concurrent requests and actual handle/process cleanup. |
| Asset Needs | Approved original XP archive media and owned Win3.1/Win95 test installations; existing independent probes only. |
| Constraints | No original guest patch/rebuild; no Computer Use, filename special cases, false LFN flags, synthetic shutdown success, duplicate filesystem/lifecycle state or unrelated architecture expansion. |
| Non-goals | Audio belongs to S21. Win95 localized Exit-to-DOS PIF and restart/re-entry belong to the final Queue candidate; no original guest modification or unrelated architecture expansion. |
| Reporting Requirements | Brief each bounded change; actual published test identity, capability gaps, source/provenance and non-guest mirror census with P delta. |
| Stop Conditions | Missing required immutable input, unproved provider ABI, material new boundary or mirror growth outside standing approval; present concrete evidence and bounded options. |
| Exit Criteria | LFN requirements proven or explicitly owner-dispositioned; coherent final published package Full, clean committed/pushed tree. No claim of audio or Win95 restart completion. |
| Original Owner Request | Host supports original XP guest binaries without modification; complete existing-component XP migration and required audio/LFN/modern-host capabilities, avoiding unnecessary repeated validation. |
| Similar-Issue Sweep | Archive/runtime/test-input divergence, false LFN advertising, encoding and directory enumeration mismatch, handle lifetime and error ownership. |

## S20 Progress

[S20 P1](../etc/evidence/t485-s1/s20-p1-lfn-oem.md) repairs the counted OEM
host binding without mirror or guest changes. Cached build,dual26 hashes,
x86/x64 unit contracts and runtime1 DOS/WOW long-name operations with exact
OEM bytes pass. Concurrent LFN/error/lifecycle coverage and final S20 Full
remain open; P1 is not S20 closure. Audio remains S21; S22-S25 retain diff audit.
Win95 DOS return remains outside this T in the final Queue candidate.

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
Full checkpoint resets at S16 P16/runtime16. Full25/25 includes real DOS4GW
menu rendering, Win3.1 standard/enhanced and Win95 desktops, SOL Options,
WOW windows, input/lifecycle and KB16 TSR normal exit. Existing Win95 normal-exit
boundary remains explicit; this is not a claim of every guest API's coverage.
