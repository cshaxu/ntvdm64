# Project Status

## Current Work

**Active: M0 T485 S25** (Ordinary Mode), XP production-contract reconciliation.
S24 closes with P42 ca69a5c13 and Full33/33.
[Closure](../etc/evidence/t485-s24/closure.md),
[final receipt](../etc/evidence/t485-s24/p42-result.json).
All159 migration directories remain complete. Continue S25, S26 and S27
under the [working plan](../etc/operations/m0-t485-h-repair-plan.md).

## Active Packet

| Field | Record |
| --- | --- |
| Identifier Mode | M0 T485 S25, Ordinary Mode. |
| Candidate Proposal | [XP baseline upgrade](../proposals/proposal-windows-xp-ntvdm-baseline-upgrade-001.md). |
| Admission And Approval | Owner authorizes automatic S25 admission after successful S24 closure and full XP upgrade, beyond the four known defects. |
| Objective | Reconcile production interfaces and providers with XP SP1; remove or upgrade remaining NT4 contracts while preserving modern-host integration. |
| Reference Baseline | S24 P42 ca69a5c13, Full33/33; pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89; existing159-directory migration and audit records. |
| Files And ABI Surface | WOW color/brush providers, console pseudo-handle classification, DEM completion ABI, USER registration profile; expand to all evidenced remaining production legacy consumers and providers. |
| Applicable Rules | [Execution](../rules/EXECUTION.md), [architecture](../rules/ARCHITECTURE.md), [coding](../rules/CODING.md), [documents](../rules/DOCUMENT.md), [source policy](../etc/operations/policy/source-policy.md). |
| Verification | Ordinary P: cached full build, dual publication, relevant final-package tests, commit/push. Every ten completed files and S closure: Full, retaining valid unchanged gates. |
| Expected Markers | Caller/provider agreement with XP ABI and semantics, meaningful positive/negative regressions, no unsupported legacy production contract silently retained. |
| Asset Needs | Existing pinned source objects, original XP runtime media, cached build and owned native/guest fixtures. |
| Constraints | Preserve unrelated edits and original guest. S24 mirror read-only constraint no longer applies; normal mirror approvals and minimality rules remain. No duplicate state authority or outward dependency. |
| Non-goals | S26 whole non-mvdm diff minimization, S27 final reconciliation, Win95 restart-to-DOS queued outside T485. Historical provenance names are not production defects. |
| Reporting Requirements | Per-file issue/caller/provider evidence, mirror points/lines before-after, full census and delta for mirror commits, verification/publication/delivery status and cumulative inventory. |
| Stop Conditions | Material unapproved mirror growth or architecture change requires approval; resolve contradicted evidence before changing production. |
| Exit Criteria | All production contract findings resolved with current evidence, complete inventory beyond four initial defects, final Full and coherent publication committed/pushed. |
| Original Owner Request | Finish S24, automatically enter S25 and correctly upgrade all components to XP baseline; S26 then minimizes non-mvdm mirror diff. |
| Similar-Issue Sweep | Legacy structure widths, counts, masks, registration constants and matching actual providers across production components. |

## S25 Progress

Admitted after S24 delivery. Four known starting defects are recorded in the
working plan; full production-consumer inventory is not yet complete.
First: WOW color-table capacity/initialization and XP drawing color range.
[P1](../etc/evidence/t485-s25/p1.md) unifies the colour-table extent with the
existing XP colour limit, removes stale overrides and adds drawing capacity
and highest-colour checks. Cached full build0,dual26 hashes,40/40 native controls
and real published SOL Options pass. The containing P1 commit delivers the
first of four known starting fixes; wider inventory remains open. Mirror delta0.
[P2](../etc/evidence/t485-s25/p2.md) restores the XP console signature mask
and extends the existing resource fixture to actual console/pipe/file handles.
Cached build0,dual26 hashes, real-handle/resource fixture and seven published
native/DOS cases pass. The containing P2 commit delivers the second known fix;
two initial defects and the wider production inventory remain outstanding.
[P3](../etc/evidence/t485-s25/p3.md) replaces the duplicate NT4 completion
record with native XP-compatible IO_STATUS_BLOCK and removes pointer casts.
Caller-owned asynchronous lifetime remains unchanged. Cached build0,dual26
hashes,native ABI comparison,68 completion checks and concurrent published
DOS/WOW LFN pass. Three initial fixes delivered by P1-P3; USER registration
profile and broader production inventory remain open. Mirror delta0.
[P4](../etc/evidence/t485-s25/p4.md) corrects the host registration identity
independently of guest WOWDBG and modern SDK WINVER. Cached build0,dual26,
actual registration/lifecycle and published SOL Options passed. Four initial
contract findings are implemented; the broader production inventory remains
open. clglobal.c nonexcluded8/172 becomes8/170: delta0points/-2lines.
Current census1340/799/1067/273 files,2250points/39345lines
(32346deleted/6999added); all3086 registered source hashes verified.
[P5](../etc/evidence/t485-s25/p5.md) addresses newly found NT4 hook-count,
incomplete Console declarations and scheduler input-mask bindings.
Cached build0, dual26 hashes, real task-order, hook cleanup and published SOL
Options passed. [Full receipt](../etc/evidence/t485-s25/p5-result.json):33/33
passed, retaining first-attempt10 passes and resuming only the failed Win95
MIDI gate plus22 unexecuted gates. Product/test code unchanged between attempts;
the first MIDI endpoint-recognition failure remains recorded. The containing
P5 commit delivers the ten-file checkpoint. No mirror change. The initial overly broad SDK
mask failed the task-order assertion and was corrected before this Full.
[Contract findings](../etc/evidence/t485-s25/contracts.csv):7 delivered,
2 unchanged declarations checked; not a whole-file
completion count. P5 reaches10 distinct changed production files since S24
closure; its required Full passed before delivery.
The [production input inventory](../etc/evidence/t485-s25/production-inputs.csv)
now joins13 published targets to compile edges, object aliases and recorded
headers:1873 unique inputs,875 translation units,970 headers (overlapping
roles), zero unresolved object edges. This fixes the earlier explicit-only
238-input scope; it is not a completed interface-review count. Full has passed
the Win30 enhanced DOS window/fullscreen roundtrip and Win31/Win95 startup
gates. All33 gates are complete without repeating prior passes.
[P6](../etc/evidence/t485-s25/p6.md) completes the same-file binding review
and replaces unused NT4 W32PF_HAVECOMPATFLAGS at0x80 with XP W32PF_WOW64.
No runtime defect or new WOW64 capability claimed. Cached build0, dual26,
init-notification, task-lifecycle and published SOL Options passed; the
containing P6 commit delivers this batch. Mirror delta0; first production
file after P5 Full checkpoint. Contract register now8 delivered repairs and
2 unchanged declarations checked. Broader S25 review continues from the
production inventory; no whole-file closure count is implied by that register.
[P7](../etc/evidence/t485-s25/p7.md) checked eight BASE/CSR binding files and
actual mirror decoder/RPC providers. Four more contract groups match XP or
retain an explicit modern-host boundary; existing BASE dispatch fixture140
assertions passed with mocked transport. No production change or republish.
Register:8 delivered repairs,6 unchanged checked groups; wider S25 review
still open. Changed production files since P5 Full remain1.

## Side audio follow-up

Runtime4 paused-DMA completion-IRQ repair is delivered and owner accepted repeated
play and audio quality. Cached build, dual26 hashes, core/DOS/WOW/real Win31
playback and normal exit passed. [Evidence and original attempts](../etc/evidence/t485-s1/s23-sound-dma-repair.md).
This independent repair does not increase ordered audit-file completion counts.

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

Current non-guest source census at S23 P102:1340files,799byte-identical,
1067nonerror-identical,273different,2250points/39347lines;
deleted32346/added7001. All use pinned XP raw objects.
P102 versus P101: nonerror-identical+3,different-3;points-11/lines-10.
[Receipt](../etc/evidence/t485-s1/s23-p102-result.json); S23 closure reuses its final Full; S24 preserves this census with zero mirror changes.
Original guest1746 exact; approved RMM runtime17bytes remains separate.

## Recent Governance

No separate governance task is active. P19 preserves the required status sections
and records mirror census and final-package verification in its delivery receipt.
