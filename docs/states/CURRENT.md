# Project Status

## Current Work

**Active: M0 T485 S25** (Ordinary Mode), reopened by the owner for non-production contracts.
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
| Admission And Approval | Owner reopens S25 on 2026-12-02 to reconcile non-production code. P25 is the delivered production checkpoint. |
| Objective | Make active tests, tools, addons and workflows runnable with the XP package and current providers; repair or retire confirmed stale artifacts. |
| Reference Baseline | P25 e88c90e96, production1873/1873 and Full33/33; pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89. |
| Files And ABI Surface | DIR-ordered tracked test, tools, src/addon and .github inputs. Record entry point, actual dependencies, expected contract and verification. |
| Applicable Rules | [Execution](../rules/EXECUTION.md), [architecture](../rules/ARCHITECTURE.md), [coding](../rules/CODING.md), [documents](../rules/DOCUMENT.md), [source policy](../etc/operations/policy/source-policy.md). |
| Verification | Ordinary P: cached full build, dual publication, relevant final-package tests, commit/push. Every ten completed files and S closure: Full, retaining valid unchanged gates. |
| Expected Markers | Exact observed process outcomes, package-derived expectations, current fixture providers, clean-tree inputs, isolated install/uninstall and rollback evidence. |
| Asset Needs | P25 isolated evidence, released assets, original XP media and clean owned guest installation copies. |
| Constraints | Preserve unrelated edits and original guest. S24 mirror read-only constraint no longer applies; normal mirror approvals and minimality rules remain. No duplicate state authority or outward dependency. |
| Non-goals | S26 whole non-mvdm diff minimization, S27 final reconciliation, Win95 restart-to-DOS queued outside T485. Historical provenance names are not production defects. |
| Reporting Requirements | Per-file issue/caller/provider evidence, mirror points/lines before-after, full census and delta for mirror commits, verification/publication/delivery status and cumulative inventory. |
| Stop Conditions | Material unapproved mirror growth or architecture change requires approval; resolve contradicted evidence before changing production. |
| Exit Criteria | Non-production inventory complete and confirmed defects resolved; final Full and coherent publication committed and pushed. |
| Original Owner Request | Reopen S25 to include non-production code and act on the side session findings. |
| Similar-Issue Sweep | Retired tools, stale header and fixture references, hidden build inputs, legacy media defaults and incorrect failure diagnostics. |

## S25 Production Checkpoint

The reopened [non-production inventory](../etc/evidence/t485-s25/nonproduction-inputs.csv)
freezes1902 tracked inputs at P25 in DIR order. Production evidence remains valid.
[P26](../etc/evidence/t485-s25/p26-result.json) records307 scoped file reviews,
including27 retirements and12 verified repairs.1595 rows await review; several
reviewed rows still need runtime evidence or disposition. COMMAND Console and
Window gates passed, and unchanged P25 Full results retain their package hashes.
See the [non-production audit](../etc/evidence/t485-s25/nonproduction-audit.md).
[P27](../etc/evidence/t485-s25/p27-result.json) brings recorded reviews to
631/1902, with44 retirements and27 verified repairs across P26/P27. Current
broker isolation, x86/x64 system fixtures, default G7 and all four SFTCON
cases passed.1271 rows still await review. The S25 audit remains active.
[P28](../etc/evidence/t485-s25/p28-result.json) extends the record to1315/1902
baseline entries,80 retired and39 with verified repairs, plus one newly built
test input.587 entries still await review. Remaining repair disposition starts
with DIR46 and progresses in order.
[P29](../etc/evidence/t485-s25/p29-result.json) records source review for all1902
baseline entries. DIR46,59,60,61 have verified dispositions. Across P26-P29,
83 baseline entries are retired and46 carry verified repairs. Behavioral
verification and pending dispositions remain open. The next repair is DIR77.
[P30](../etc/evidence/t485-s25/p30-result.json) resolves DIR77,80,97,100,104
against the current WOW control and dialog providers. The source census remains
1902/1902, with85 retired and54 verified-repaired baseline entries. The next
pending repair is DIR112.
[P31](../etc/evidence/t485-s25/p31-result.json) resolves DIR112,113,117 and
verifies DIR114 title ownership and native MDI child IDs. DIR114 remains open
for the detached fixture's terminal dispatch and explicit source-projection
precedence. The current census is1902/1902 reviewed,87 retired and58
verified-repaired. DIR124 and DIR134 are the next independent repair group.
[P32](../etc/evidence/t485-s25/p32-result.json) resolves DIR124,134,140,146,147.
The current CCPU thread and private-desktop menu-resource cases pass. The
1902-file ledger records92 retirements and61 verified repairs. The DIR114
follow-up and DIR148/149 are the next active validation group.
[P33](../etc/evidence/t485-s25/p33-result.json) completes DIR114 and DIR149.
The current native-control teardown, graph observation and bitmap bindings
pass. DIR148 has a passing native rejection test; guest thunk round-trip
verification remains open. The1902-file ledger records94 retirements and63
verified repairs.

Owner correction: the four initial production defects were delivered in P1-P4.
Owner direction: audit all1873 frozen production inputs in DIR order. Reuse
completed reviews and repair confirmed defects before updating the ledger.
Preserve additional delivered repairs. Owner explicitly excludes journal hook
recording/playback; fixed FALSE remains, without desktop-state adaptation.

Original four repairs were delivered in P1-P4; additional delivered findings
and unchanged reviews remain in the [contract register](../etc/evidence/t485-s25/contracts.csv).
It contains19 repair groups,15 verified unchanged groups and one owner-approved
unsupported journal recording/playback boundary. These are not whole-file counts.
Detailed delivery evidence: [P1](../etc/evidence/t485-s25/p1.md), [P2](../etc/evidence/t485-s25/p2.md), [P3](../etc/evidence/t485-s25/p3.md), [P4](../etc/evidence/t485-s25/p4.md), [P5](../etc/evidence/t485-s25/p5.md), [P6](../etc/evidence/t485-s25/p6.md), [P7](../etc/evidence/t485-s25/p7.md), [P8](../etc/evidence/t485-s25/p8.md), [P9](../etc/evidence/t485-s25/p9.md), [P10](../etc/evidence/t485-s25/p10.md), [P11](../etc/evidence/t485-s25/p11.md), [P12](../etc/evidence/t485-s25/p12.md), [P13](../etc/evidence/t485-s25/p13.md), [P14](../etc/evidence/t485-s25/p14.md), [P15](../etc/evidence/t485-s25/p15.md), [P16](../etc/evidence/t485-s25/p16.md), [P17](../etc/evidence/t485-s25/p17.md).
[P18](../etc/evidence/t485-s25/p18.md) completed cached build0,dual26 and
Full33/33. All3086 mirror and1873 production-input hashes match; product source
is unchanged since P17. Native lifecycle24-group evidence and P18 passes may be
reused only while their relevant inputs remain unchanged.

[Ordered audit](../etc/evidence/t485-s25/ordered-audit.md) freezes the existing
1873 production inputs in actual DIR order;33 files have prior unit evidence.
Completed1873/1873 production inputs in frozen DIR order, including1859
unchanged and14 repaired during the ordered pass. [P25 final delivery](../etc/evidence/t485-s25/p25-result.json)
records the two WOW class trace repairs and XP dialog pointer correction,
cached build, dual26, targeted checks and Full33/33. No production findings
remain pending in the ordered inventory. The pre-existing cross-VM OBSERVED PSP
identity issue is outside this XP contract correction. S26 follows S25 closure.
[P24](../etc/evidence/t485-s25/p24-result.json) records the earlier eight repairs
and the rebuilt CCPU fixture checks supplementing P23.
P22 repairs two associated stale package tests; both targeted gates pass,
including the corrected missing-component negative. No production/mirror delta.
Checkpoints20-60 reuse P18 Full33 after1873 source/26 published-image and Full
input identity checks. Detailed attempts and conclusions remain in the ledger.
P23 covers reviews through file111, with three compat repairs: native Console
close error propagation, CCPU debug-page privilege, and XP LPT initialization.
The final cached product build, dual publication, three targeted suites and
[Full33/33](../etc/evidence/t485-s25/p23-result.json) passed. No mirror source changed.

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

Current non-guest census:1340files,799byte-identical,1067nonerror-identical,
273different,2250points/39345lines; deleted32346/added6999. All use pinned XP
raw objects. S25 P4 reduced2lines from the
[S23 P102 census](../etc/evidence/t485-s1/s23-p102-result.json); S24 delta0.
Original guest1746 exact; approved RMM runtime17bytes remains separate.

## Recent Governance

No separate governance task is active. P19 preserves the required status sections
and records mirror census and final-package verification in its delivery receipt.
