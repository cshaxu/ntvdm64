# T485 H-series repair insertion and migration continuation

## Authority and insertion point

Owner direction, 2026-11-26: turn the H001-H036 audit findings into ROI-ordered S packets inside the current T, before resuming N004 and later migration. This plan is supporting detail; [Current](../../states/CURRENT.md) alone selects the active S.

Keep T485 S1-S4 history and S5 N001-N003 deliveries unchanged. S5 completed its P4 DPMI/NTCON repair and Full23/23. S6 completed the selector ownership repair and targeted published-package verification; S7 is now active. Its old N004-N012 remainder moves to S14. Then execute S6-S13 below, followed by S14-S20. Do not start N004 while the repair exit gate is open. This is a split of the current S5 remainder, not an S nested inside another S, and not a new queued T. No S is declared complete by this planning change.

The [audit handoff](../evidence/t485-h-repair/README.md) persists the 11-file pairing findings, all 4,550 point dispositions and 1,039 file identities. Audit disposition is not repair or unconditional approval: insufficient necessity/minimality evidence remains unfinished investigation to resolve inside its assigned S, not a question handed back to the owner.

## ROI and execution order

ROI is qualitative: prevent actual corruption first, establish trustworthy exclusion/measurement boundaries second, take low-risk whole-file reductions next, then close coupled runtime domains and acceptance. Costs include investigation, regression and delivery; point count alone is not value. S7 is deliberately ahead of the cheaper S8 because incorrect masks can hide retained behavior and falsify reductions.

| S | Scope and result | ROI / cost | Required acceptance |
| --- | --- | --- | --- |
| S5 retained | N001-N003 already delivered; finish existing P4 DPMI ownership, rejection-state preservation, NTCON Window retention and Full Alt+Enter round trips. | Existing in-flight correctness work; finish before changing baseline. | Existing P4 production/Full gates and coherent delivery; record that N004-N012 transfers to S14. |
| S6 inserted | Restrict selector 0040 compatibility to the proved DOSX initialization owner/profile; review the whole c_seg.c file. Preserve genuine early FSTI support without overriding ordinary guest GDT descriptors. | Highest: demonstrated CPU-state corruption / medium. | Actual valid GDT0040 negative control, positive early DOSX FSTI, DOS4GW/NESticle startup, Win3.1/Win95 guest transitions; no blanket removal of compatibility. |
| S7 inserted | Repair the 11 exclusion-pairing files plus nine adjacent structural files. Finish every retained difference in each owned file, including dpmiint stack-frame duplication, mouse/video selected bodies and WOW dispatch framing. | High: prevents unsafe deletion and establishes reliable accounting / high. | Original guards/order and diagnostic lines, all supported selections, unsupported-arm negative checks, non-overlapping masks; owner-specific runtime gates for substantive changes. Preserve the latest S5 P4 fixes. |
| S8 inserted | Restore complete files whose remaining differences are format/reference metadata or already evidenced declaration restoration; reconcile zero-point/exact/newline-only entries. | High: broad reduction with low behavioral risk / low-medium. | Exact upstream bytes where normalized exact; equivalent selected preprocessing for subset restorations; real compile/link where declarations/build selections change. Preserve exclusions. Do not claim 852 files required edits. |
| S9 inserted | Remaining CPU/DPMI/BIOS/PIC/LIM/XMS, debug and related headers: retain proved x87/permission/width/BOP fixes, minimize state projections and ABI seams. | High: core execution correctness and duplication reduction / medium-high. | Whole compatibility profile and scalar/RMW-string/stack/fetch groups as applicable, positive/failure paths, DOS4GW and affected guest transitions. Protect original owner and original failure semantics. |
| S10 inserted | Remaining C-VID, keyboard, mouse host bridge and video publication: minimize adaptations while preserving CHAIN2 layout, read/EOI handshake, origin-tagged typeahead and coherent fonts/cursor/palette. | High: existing input/display regression risk / high. | Actual plane oracle and odd/even moves, both read/EOI orderings, key handoff/reset, downloaded fonts, Win3.1 exit and repeated CAF/Alt+Enter in both start routes. No hardware-fullscreen or kernel-monitor reintroduction. |
| S11 inserted | Remaining WOW32/header ABI, callback/resource ownership, public USER/GDI bridges, task lifecycle and profile/environment behavior. Resolve broad _X86_ switching and unconsumed local additions with real consumer evidence. | High: large semantic surface, costly regressions / high. | Build/export/caller ABI; reentrant and failed callbacks, DDE/clipboard allocation rollback, native/guest procedure identity, task cleanup and real Win16 applications. No duplicate state authority. |
| S12 inserted | Remaining COMMAND/DEM/OEM, redirector/VDD, host configuration, packaging and lifecycle boundaries. Resolve unused declaration deletions, cpu_createthread signature consistency, blanket registry error suppression and path/optional-provider fallback. | Medium-high: ABI and failure semantics / medium. | Real caller/provider traces; positive and missing/access-denied cases, OEM/DBCS capacities, captured launch inputs, async cancellation/cleanup, package-root isolation. No writes to native host boot files. |
| S13 inserted | Reconcile every assigned file/point and retained decision against final code; complete final regression and delivery audit. | Mandatory prevention of missed/false closure / low-medium after preceding repairs. | No unreviewed or unfinished points, correct qualified retains, both diff metrics, published final package Full and required guest witnesses, hashes/commits/pushes; then release N004 gate. |
| S14 continuation | N004-N012, the uncompleted remainder of old S5. | Resume original migration order. | Original batch-level source/ABI/guest obligations and delivery cadence. |
| S15 continuation | N013-N026, formerly planned S6. | Original scope retained. | Private/public declarations and USER actual consumers. |
| S16 continuation | G001-G033, formerly planned S7. | Original scope retained. | DOS tools, COMMAND/devices/kernel/headers/redirector and immutable guest qualification. |
| S17 continuation | G034-G048, formerly planned S8. | Original scope retained. | DOSX/SIM16/firmware/guest VDD/utilities and matching host handoffs. |
| S18 continuation | G049-G075, formerly planned S9. | Original scope retained. | First WOW16 group through multimedia, including actual audio call paths. |
| S19 continuation | G076-G097, formerly planned S10. | Original scope retained. | Remaining WOW16 packages; reconcile all 159 original migration batches. |
| S20 continuation | LFN support. | Owner split 2026-11-29. | Actual create/enumerate/rename/errors, long/non-ASCII paths, concurrency and cleanup; coherent publication and Full. |
| S21 continuation | Audio support. | Owner split 2026-11-29. | Actual output and lifecycle, coherent package, applicable regression and rollback. |
| S22 appended | Establish the current XP mirror-diff census and ordered repair register. | Owner addition 2026-11-29. | Pinned XP raw Git objects, current hashes, proven exclusion masks, file/point order, synchronized pending decisions; no reuse of stale necessary-retain conclusions. |
| S23 appended | Audit and simplify mvdm-host residual XP differences. | Follow S22 DIR file order and original line order. | Continue current progress; restore complete original units, batch mechanical line fragments within each file, and minimize individually evidenced functional adaptations. |
| S24 inserted | Implement the non-mirror queue/state/resource-lifecycle dispositions and reconcile the Win1.x/2.x/3.x/95 driver and patch-toolkit upgrades. | Owner admission 2026-12-01 and expanded active goal; retain delivered progress. | Each item: cached full build, dual publication, targeted tests, commit/push. S closure: Full and final evidence reconciliation, including the unfinished Win31 enhanced exit. See [execution register](../evidence/t485-s24/plan.md). |
| S25 inserted | Upgrade XP production contracts and eliminate remaining production OpenNT/NT4 legacy code and interfaces. | After S24 closure; the four known work items below are a starting list, not a scope limit. | Verify each selected build and runtime boundary against pinned XP SP1; account for additional legacy consumers and their providers. |
| S26 appended | Audit and simplify non-mvdm residual XP differences. | Follow S22 DIR file order and original line order. | Audit USER/OLE unconditional omissions by complete function/declaration/table; retain original C1/C2 and DLL ABI boundaries only with concrete evidence. |
| S27 appended | Reconcile mvdm-guest originals and close the final XP diff/package audit. | Last component, then consolidated closure. | Verify original guest and final mirror/package identities, register completeness and historical same-metric reconciliation; final published-package Full. No guest rebuild. |

Repair S packets do not increment the 159-directory migration counter. The
migration counter records directory progress. The current Full schedule follows
[execution rules](../../rules/EXECUTION.md): ten distinct modified production
code files or S closure. Other P batches use targeted verification. S13
retains its independent reconciliation responsibility, and G-series work
follows the original-first policy.

## Exclusive whole-file ownership

[files.csv](../evidence/t485-h-repair/files.csv) assigns every audited file once; [points.csv](../evidence/t485-h-repair/points.csv) assigns every snapshot point to the same owner. S13 independently verifies closure, without double-counting file completion. Within an S use relative-path alphabetical order and original point order, after necessary coupled dependencies.

| Primary owner | Audited file population | Snapshot points |
| --- | ---: | ---: |
| S6 | 1 | 1 |
| S7 | 20 | 1,055 |
| S8 | 851 | 900 |
| S9 | 41 | 437 |
| S10 | 30 | 1,060 |
| S11 | 48 | 452 |
| S12 | 48 | 645 |
| Total | 1,039 | 4,550 |

These are coverage assignments, not counts of edits, approved retains, completed files or repaired points. S8 includes byte-exact and zero-point files needing reconciliation only. The 2,889 format-restoration evidence points are spread across mixed semantic files too: they stay with each file's primary S, not automatically in S8.

S7's 11 primary pairing files are dpmi32/{dpmi32.c,dpmiint.c,modesw.c}, inc/wowusr.h, softpc.new/base/{keymouse/mouse_io.c,video/video.c}, softpc.new/host/{inc/host_def.h,src/copy_fnc.c,src/nt_fulsc.c}, softpc.new/obj.vdm/ntvdm.c and wow32/wkgthunk.c. The nine adjacent files are dpmi32/{dpmi32.h,dpmiselr.c,i386/dpmi386.c,stack.c}, softpc.new/base/bios/reset.c, softpc.new/host/src/{nt_sb.c,nt_sbfm.c,sim32.c}, and wow32/wow32.c. They are not scheduled again as fresh whole-file work in S9-S12.

A required coupled header/provider moves to the earliest dependent S with its entire unfinished file scope and explicit ledger reassignment; do not split formatting from semantic closure, count it twice, or delay a required ABI counterpart to its nominal later S. Record lead delivery and recheck dependent callers at their own turn. New differences or files discovered after the fixed snapshot are appended with source identity and an owner, never hidden by renumbering or dropping original IDs.

## Implementation and evidence requirements

1. Use the existing audit, pinned XP SP1 tree and runtime counterexamples; do not restart a general H-series census. Revalidate evidence only for changed source/configuration or an unresolved claim. Existing control results are supporting evidence, not final candidate acceptance.
2. For every file finish original restoration and residual adaptation minimization together. Unused/unbuilt retained code stays original. Proved excluded bodies keep original effective condition, #error-only body and correct #line. New guards and unconditional omissions are independently accounted differences.
3. Minimize both original-relative point/block count and added-plus-deleted lines. Keep original algorithms and required CCPU behavior. No moving equal complexity into compat, renamed private overlays, duplicate stores or synthetic callbacks merely to improve mirror statistics.
4. c_seg.c profile work must establish owner predicate before implementation and cover all affected mechanics. Existing selector evidence does not authorize an opcode-only workaround. dpmiint.c must retain S5's latest ownership/flag fixes; parameterize the original stack-frame owner rather than retaining a second algorithm where equivalence is proved.
5. Register retained/new differences in the main mirror register and pending decision tracker. A `retain-*` audit label establishes neither approval nor minimum implementation. Resolve unknowns in the assigned S; preserve legitimate fixes while investigating smaller forms. Apply existing net-increase approval thresholds; this plan does not approve arbitrary new diff.
6. Whole-file readiness applies before diagnostic/negative-control builds too. Use the existing supported CCPU40 production/test profiles, stable caches and owned bounded background runners. No production Computer Use is authorized by this plan; use existing probes/fixtures for investigation.
7. Each substantive delivery follows build, publish to both destinations and verify hashes, test the published package, commit, push. Source review, local experiments, publication and runtime acceptance are separate states. Keep one active S; publish a bounded S brief in Current before each transition.
8. Each S retains a separate review/closure checkpoint. S13 rechecks the complete result independently of per-S closure claims: actual final source diffs, registers, fixture selection, package identity and real guest outcomes. It may reopen a failed owner S; it cannot silently waive it to resume migration.

## N004 restart gate

Before admitting S14, every ledger row must have a truthful final state: restored-and-delivered, minimized-and-delivered with residual registration, or evidenced necessary retain. No unreviewed, unfinished-investigation, unverified local candidate or unresolved exclusion mapping may be relabelled complete. Record exact before/after measurements against both pinned XP and the frozen audit baseline, with excluded-body normalization and diagnostic-line changes separate.

Required final regression covers DOS4GW/NESticle startup, DOS/WOW startup/exit, keyboard/typeahead and repeated presentation switching, Win3.1/Win95 DOS-window transitions, CHAIN2/palette/font restoration, OEM paths and affected callback/resource failure cases. Final Full result must identify the published source/artifact/guest identities. Preserve source/media provenance, immutable guest requirements and every later migration/capability obligation. If an external limitation prevents required proof, keep the gate open and record the limitation; only explicit owner scope change can waive it.

S7 lead-provider reassignment: stack.c moves from S8 to S7 for the shared original frame calculator; no snapshot point is added or counted twice. Its former zero-point status is historical, not the new candidate measurement.

## Owner scope update 2026-11-29

Win95 localized Exit-to-DOS PIF and independent DOS-return/re-entry work move
out of T485 to the last [Queue](../../states/QUEUE.md) candidate. Prior findings
remain evidence; they no longer block S20, S21 or T485 closure. S20 is LFN only;
S21 owns audio. Neither split declares those capabilities complete.

## S25 XP production interface repairs

Closed with the expanded production/non-production audit and P63 Full33/33; see [closure](../evidence/t485-s25/closure.md). S26 is owner-closed after main integration and final P47 Full; S27 remains planned.

Owner clarification: complete S24 successfully, then automatically admit S25.
S24's special prohibition on mirror changes does not apply to S25 or S26.
S25 must correctly upgrade the affected components to XP contracts; S26 must
minimize non-mvdm mirror differences under the original-first rules. Existing
guest immutability, architecture, evidence and delivery requirements remain.

Use the pinned XP SP1 source identified below. S24 P39 already delivered RegisterConsoleVDM. Carry its existing regression forward.

The owner's active goal requires a complete production-contract upgrade, not
closure after only these four known issues. Reuse the existing migration and
audit records to identify remaining OpenNT/NT4 production interfaces and their
actual consumers. Remove or upgrade legacy contracts without changing the
architectural dependency rules or introducing duplicate adapters. S27 must
reconcile all earlier T485 outcomes and acceptance obligations as well as guest
and final-package identities; it is not only a guest hash check.

Latest owner direction after S25 P17: finish the current full five-step
checkpoint, then continue S25 as a complete file audit in frozen DIR order.
Do not close S25 at this checkpoint. The four listed repairs are delivered in
P1-P4. Reuse their evidence and the additional completed contract reviews;
never repeat a covered unit merely to follow the new cursor. Record uncovered
portions and complete each file once. The1873 production inputs are scope and
identity data, not evidence that all files have been semantically audited. Preserve
additional delivered fixes and explicit limitations without silently claiming
that an unsupported boundary has been repaired. Owner decision2026-12-02
excludes journal hook recording/playback: retain fixed FALSE and add no desktop
state tracking or input-queue adaptation. It is not pending work or a closure
blocker. S26 retains the
separate ordered non-mvdm mirror audit.

| Order | Production change | Acceptance |
| --- | --- | --- |
| 1 | Unify the WOW control brush table, default color array, initialization and DrawFrame color range using the existing XP system-color limit. The selected drawing unit accepts 31 colors while the table holds 25. | Assert table capacity in the drawing compilation unit. Verify whole-table initialization, COLOR_MENUBAR, DF_GRAY and an ordinary window frame. |
| 2 | In base_console_handle.c apply the XP console pseudo-handle mask 0x10000003. Preserve modern console detection and LastError. | Accept 0x7, reject 0x10000007 and check real console, pipe and file handles. |
| 3 | Align the DEM IO_STATUS_BLOCK facade with the XP Status/Pointer union and ULONG_PTR Information. Keep the native completion record owned by the caller. | Verify native offsets, size and member widths, asynchronous completion, and DOS/WOW LFN enumeration. |
| 4 | Replace the literal WOW registration dwBldInfo in clglobal.c. Derive the target WINVER and DBG from the pinned XP USER32 product configuration before changing the provider. The host build currently selects WINVER 0x0A00. | Exercise the registration provider and compare its returned field with the evidenced target profile. Replace the test that requires the old literal. |

Record any new mirror difference in the pending diff decision tracker. Apply the existing build, publication and final-package test cadence.

Owner reopened S25 after P25 to cover non-production contracts too. Keep
the production checkpoint and review the [1902 tracked inputs](../evidence/t485-s25/nonproduction-inputs.csv)
in DIR order. For active tests, tools, addons and workflows, record the
entry point, actual inputs, expected contract and current evidence. Resolve
obsolete fixtures, package-default mismatches and checkout-only failures.
Verify install, uninstall and rollback using isolated copies before closing.

## Appended XP mirror-diff audit scope

Owner addition 2026-11-29 originally planned S22-S25. Owner insertion on 2026-12-01 adds cleanup S24 and shifts the two later scopes to S25/S26 at that time. The subsequent owner insertion reserves S25 for the four production contracts and shifts non-mvdm and final reconciliation to S26/S27.
These are sequential S packets inside T485, not new Queue T candidates. Only
Current admits one active S. T485 closure moves after S27; S21 cannot close it.

Use XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw Git objects.
Freeze the actual census at S22 admission, including S20/S21 changes; earlier
8192-point/45674-line totals are a historical starting reference, not a fresh
measurement. Component order is mvdm-host, non-mvdm, mvdm-guest; within each,
use deterministic DIR relative-path order and original line order per file.
Include all remaining differences, including previously approved retains.
Already byte-identical files need identity confirmation, not repeated manual
code review. Do not re-audit bodies already correctly excluded by #error.

Presume original code valid. Restore complete code units, including unused
retained-branch code, unless concrete bug, compile/ABI or integration evidence
requires a difference. Current adapters depending on themselves are not proof.
Minimize both non-excluded points and lines without fragmenting deletions or
moving equivalent complexity into compat/shims. Preserve original conditional
structure and #line. Qualified residuals stay in the synchronized pending
backlog; missing evidence must be investigated, not relabelled necessary.
Apply current approval rules to increases; this plan grants no blanket waiver.

Report each file at entry and exit: baseline identity, original-relative
non-excluded points/lines and delta, disposition and proof, excluded-branch
and #line status, delivery state, cumulative files/points/lines restored and
remaining. Each mirror-changing commit also reports the full non-guest census:
total, byte-identical, identical/different after exclusions, residual points
and lines, with before/after/delta. Guest counts are separate.

Complete all reducible points in a file before building its cumulative batch.
Use cached full build, dual publication, targeted tests, commit and push for
ordinary substantive P delivery. Accumulate ten distinct modified production
code files for Full on the published package and run Full at S closure.
Test/tool-only P batches verify their affected tests. Without code/input changes retry
only failed/unexecuted gates. Preserve all original guest binaries unmodified.
S27 consolidates actual final identities and evidence; audit completion alone
never substitutes for restored-and-delivered code or accepted residuals.

### Owner clarification: continue existing progress and reconcile metrics

Apply EXECUTION's current raw-byte-sensitive primary metric, excluding only
proved original #error bodies; include newline/EOF/#line differences. Auxiliary
format/line/source classifications are separate and independently aligned
figures are not additive. No forced26k target. Closure requires evidence for
every residual and no omitted harmless restoration, not a chosen total.

S23 continues the existing mvdm-host DIR cursor; S26 follows non-mvdm DIR order
and individually checks omitted USER/OLE functions, declaration groups and
tables. S27 reconciles guest originals, final source/runtime manifests, complete
registers and historical scale using matching populations/baselines/metrics.
Do not restart completed files or reset delivered progress. Reuse valid evidence;
recheck only invalid conclusions/direct dependencies. No new parallel ledger.

Retained differences must separately justify responsibility, why original code
cannot meet it, and why the specific adaptation is minimal. Unused/uncompiled
code and diagnostic line drift cannot justify deletion or retention. Complete
mechanical recovery once per file; investigate semantic differences individually.
No new exclusion guards to conceal omissions, text deletion to merge blocks,
or complexity shifted into shims. Mirror retirement is a separate architecture
decision, not restoration. Pending decisions exclude unfinished investigations.

Retain ordinary substantive-batch small five-step delivery, production-file and
S-closure Full checkpoints, complete-file-before-build, and failed/unexecuted-only
retry for unchanged inputs. This rule synchronization alone requires no new
whole-repository validation. Preserve all existing verified progress and packages.

Historical evidence is not a replacement for current census: T483 S8's1903points/
26243lines was not the last OpenNT baseline; later S19/S20 recorded574/815lines.
P8's8164/45567 snapshot and independent#line classification use their own scope.
The USER/OLE omission scope, baseline changes, formatting and later edits all
need reconciliation; no precise share of the19324line gap has been established.
N008 thoputil.cxx5096-to3936 is a1160line reduction, not3936 newly added XP lines.

Owner update 2026-11-30: Full must retain the existing DOS and WOW audio gates
and additionally verify actual WAV and MIDI playback under both Win3.1 and
Win95. Record all four guest-system playback results separately; API success
or DOS/WOW playback does not substitute for actual guest-system audio output.
Keep SB and MIDI drivers installed. Preserve unaffected successful gates and
retry failed or newly added gates under the existing package-identity rules.

## S26 integrated continuation

Owner handoff admits P22 integration of f57030b94 onto main4a71661c7 with a
full five-step delivery, evidence preservation and safe independent-worktree
removal. Keep54/99 completed files and165points/4118lines actual reduction.
After P22 delivery continue file55 dlgbegin.c in the frozen DIR order.
Ordinary S26 batches use the scoped targeted-test cadence in EXECUTION; Full
is required for this handoff and after all99 files, not every ten files.
S25 remains closed and S27 is not admitted. See [integration](../evidence/t485-s26/p22-main-integration.md).

## S26 closure disposition

Owner approved the P47 residual ledger on 2026-12-03. All99 files are delivered,
Full33/33 passed and435points/26637lines are accepted at the fixed snapshot.
See [closure](../evidence/t485-s26/closure.md). S27 remains planned; this
closure does not admit a new active packet or close T485.


## S27 owner admission, 2026-12-03

Owner now admits final checks of every remaining mirror difference, guest
source/binary correspondence, assets/tools content and references, and ledger
consistency. Earlier planned/not-admitted statements are historical. CURRENT
holds the sole S27 packet; [execution record](../evidence/t485-s27/README.md)
uses the existing S22 difference registers and DIR order. Prior residual
approval is retained but is not an exemption from necessity verification.

## S27 and T485 closure

The owner-admitted self-directed goal is completed by P27 be411d9bc and the documentation-only closure. [S27 closure](../evidence/t485-s27/closure.md) resolves the final mirror, original guest/media, assets/tools and register requirements; [T485 closure](../../history/m0-t485-closure.md) connects the migration stages. Earlier planned/not-admitted and pending-delivery statements above are historical snapshots. Queue scope and order are unchanged; no next task is admitted.
