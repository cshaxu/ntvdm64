# T495 S14 P2: shared fixes and defensive-diff withdrawal

Status: active. Checkpoint5 delivers the accumulated bounded batch; the full
defensive audit and S14 closure remain open. Owner extends S14 to withdraw
defensive mirror differences, and
explicitly authorizes assets/release-only publication while O:/WINNT is in use.

## Previous package4 and evidence

Full cached build4 succeeded. Package **EDD0FEF3-079A-4040-B0FE-D1A1816EE5DD**
is published only to assets/release; thirteen hashes match its staged package.
All thirteen O:/WINNT component hashes are unchanged before/after publication.
See [single-location receipt](t495-s14-shared-defects/publication4.json).
The first transaction attempt rejected a directory-case mismatch (system32
versus actual SYSTEM32) before publication; retry used the actual path without
changing or bypassing PublishTransaction validation.

Nine development owner tests pass: SAS/disk, DMA, ROM, C-VID/legacy plane write,
NIDDB valid-object lifecycle, NIDDB allocation failure, packed painter, text
video provider and sound DMA. Post-publication full units passed **874/874**, including SPC386 and SPC486;
[receipt](t495-s14-shared-defects/units4-summary.json) identifies this package.
The framework records194 outside-selection cases separately; they are not
counted as passes. Full integration is not yet accepted. User's O:/WINNT guest instances remain running and untouched.

## Restored or removed defensive differences

- NT simulation TLS: withdraw this packet's proposed clear-before-free guards
  and exclusive repeated-close/reentry test. The real exit caller immediately
  calls ExitThread; those synthetic lifetime contracts do not justify a patch.
  ntthread.c now equals the admitted HEAD, including its original failure paths.
- NIDDB: remove the invalid-instance fail-fast branch and its otherwise-unused
  Compat implementation/header. Successful original VM creation supplies the
  valid instance byte. Remove only stale/out-of-range injected-state tests;
  retain successful VM reuse/callbacks and real allocation-failure rollback.
- DSP: remove private fixed-mode validation, repeated Arm/Submit/Prepare state
  checks, impossible block/delay overflow and duplicate PCM acceptance checks.
  The two-byte block producer, original sampling-rate bounds and actual PCM
  enqueue implementation establish the bounds. Preserve actual I/O failures,
  backpressure, cancellation and asynchronous event/epoch lifecycle handling.
- Exception tracing: restore XP's first_exception condition; remove the extra
  null-trace-file suppression. Invalid diagnostic environment setup is not a
  new production contract or a reason to retain defensive mirror code.
- ROM resource adapter: remove the nonpositive-capacity fallback; its actual
  ROM caller supplies the fixed positive buffer capacity.
- Packed painter: remove negative/invalid-origin/pitch checks and four extra
  clipping operations; original dirty-record producers clip their rectangles.
  Keep dynamic supported dimensions and a zero-height no-op because original
  vga_split_graph_update actually emits an empty top region at split zero.
  Tests retain valid frame/edge/source-end sentinels and the real empty case.
- Memory adapters: remove private read/write null checks after allocation or
  validated lease; remove copy-only null/overflow rechecks for the actual fixed
  native buffers while retaining the lower page/range validator under its epoch
  lock; remove the private helper output check and duplicated location check.
  No guest page ownership or retirement lock is removed.
- VdmMapFlat: remove the invented invalid-mode99 rejection and its sole bad-enum
  assertion. Original selection remains pm=(mode==VDM_PM); actual callers use
  the declared mode constants or getMODE. Other mapping boundary checks remain
  subject to contract review.
- Text video: remove null-output and font-index checks in the internal provider.
  Both production consumers pass a local output address; EGA/VGA bitfield
  producers constrain font banks to 0..3/0..7. Keep display readiness and font
  height capacity: original CGA port 09 accepts a byte plus one, so a universal
  1..32 producer assumption would be false. No new fallback is introduced.

The owner instruction does not turn all lexical if/return matches into removable
checks. Original conditions, CPU instruction behavior, guest mapping isolation,
and actual asynchronous lifecycle operations require separate dispositions.

## Shared XP defects retained in this packet

| Family | Current disposition and actual evidence |
| --- | --- |
| Video glue | Three return types and one IU16 argument match ev_glue; selected IPT expansion inspected. Declaration correction only, no invented runtime truncation claim. |
| phyR | Subtraction bounds preserve last legal byte/word and composed DWORD, reject true overrun/wrap; actual SAS test. NT physical remaps and A20 behavior retained. |
| read_dasd | CX/DX split at bit16; real disk_io AH15 with synthetic IVT41 geometry in private RAM, no physical disk. |
| Option ROM | Remove UCHAR narrowing from setCS; real ROM PUSH CS/store/RETF execution sees C000 and restores caller state. |
| Plane2 write | Correct even unprotected mask8→4; actual legacy helper, both parities/four plane masks and dirty callbacks. |
| NT TLS | Proposed new repair withdrawn as above; existing NT unwind/scheduling differences not copied from standalone SoftPC. |
| DMA | Decode controller0 sound channel from port; inclusive decrement first span and unit-preserving direction. Real two-controller, 1/2-byte, both-direction/boundary tests (1216 checks). |
| C-VID DWORD | CHAIN2 second WORD +2 and merge; odd WORD continuation stays in live activation; unchained mode0 +2 and mode1 upper-byte return. Independent VRAM expected values, direct tables and SAS paths. |

Frozen old-code negative controls from the initial candidate remain evidence for
the unchanged eight shared repair files. Their TLS negative control is withdrawn.
Do not describe the old executables or initial full suite as final package tests.
Broader byte-lane/fill/rendering equivalence is not established by DWORD tests.

## Audit scope and remaining work

The refreshed fixed-XP scan covers 282 raw-differing files in the shared SoftPC
mirror and 1206 lexical leads. For 1062 C-VID LocalStorage replacements the old
and current if-condition expressions compare identically; these are S11 storage
changes preserving original conditions, not new defensive branches. This limited
condition comparison does not erase raw whole-file differences.

Remaining contract review includes the VdmMapFlat null/released-memory
checks, the checked-memory provider's internal-versus-boundary validations,
keyboard receipt failure handling and remaining renderer/callback lifetime
assumptions. No blanket necessity claim is made for these remaining checks.
The task is not ready for a commit or closure until that review and required
final acceptance are complete.

## Patch size and separate reference comparisons

Current production mirror patch: **15 files, +64/-81, net -17**. This includes
both common defect fixes and defensive reductions. Compat deletes two now-unused
files (21 lines). Test and build registration changes are separate; final complete
numstat will be recorded after source freeze.

Pinned XP: a2f6d7c93aa4f11efc51147566d5961c59a8ef89, read as Git blobs.
NT admission: 3249c52e6aaa471d08dacd4e596989cb49f2f058.
SoftPC comparison snapshot: HEAD 6249f72c1de73452265a8981e0feb79f64022e24 plus explicitly
recorded uncommitted working files. It is read-only material, not a build/runtime
dependency or proof that SoftPC's current edits are delivered. Whole-byte hashes
and raw line statistics are in [comparison](t495-s14-shared-defects/comparison-cleanup4.json).

| Mirror file | Patch + / - | Raw XP changed lines, before → after | Raw SoftPC changed lines, before → after |
| --- | ---: | ---: | ---: |
| `base/bios/virtual.c` | +0 / -7 | 13 → 6 | not present |
| `base/ccpu386/c_xcptn.c` | +1 / -1 | 45 → 43 | 1278 → 1278 |
| `base/ccpu386/ccpusas4.c` | +6 / -8 | 349 → 349 | 4171 → 4169 |
| `base/cvidc/sevid000.c` | +11 / -11 | 156 → 178 | 6232 → 6232 |
| `base/disks/diskbios.c` | +2 / -2 | 1147 → 1151 | 2387 → 2387 |
| `base/system/at_dma.c` | +29 / -17 | 123 → 169 | 2093 → 2105 |
| `base/system/rom.c` | +1 / -1 | 305 → 307 | 1381 → 1381 |
| `base/video/ega_read.c` | +3 / -3 | 387 → 393 | 1496 → 1496 |
| `base/video/ega_writ.c` | +1 / -1 | 364 → 366 | 1151 → 1151 |
| `base/video/egwrtm12.c` | +1 / -1 | 109 → 111 | 2404 → 2404 |
| `host/src/nt_graph.c` | +2 / -3 | 932 → 931 | 4997 → 4996 |
| `host/src/nt_rez.c` | +1 / -1 | 6 → 6 | not present |
| `host/src/nt_sbdsp.c` | +4 / -13 | 605 → 596 | 1145 → 1140 |
| `host/src/nt_vga.c` | +1 / -10 | 568 → 559 | 3312 → 3303 |
| `host/src/sim32.c` | +1 / -2 | 218 → 217 | not present |

Raw statistics above include whitespace, #line and exclusion differences.
The exclusion-aware census4 is a separate analysis and must not be labeled raw
zero diff. Required NT threading, physical mappings, x86 GDP and callback ABI
remain; no full SoftPC file or standalone scheduler is imported.

## Superseded acceptance

Initial package05A08780 was dual-published and passed876 units before the owner
expanded the cleanup. It is not current acceptance. Its Full run passed22 gates
and failed setup preparation (copied SETVER identity, wrong observer executable,
concurrent owned broker); the corrected isolated guest baseline comes from the
verified original archive. No user installation or INI was repaired as a fixture.
Initial JSON receipts in this directory are historical and identified by their
own package hashes; the current receipt is publication4.json.

Package3CEF1C7F passed874/874 units before the final private-memory/mode cleanup;
that separate receipt is units3-summary.json, not final package acceptance.
Twenty-eight ledger anchors already absent from the pre-cleanup census are
preserved as preexisting history; they are not counted as newly removed code.

## Current acceptance and cleanup

Current packageEDD0FEF3 complete units: preparation1352ms, cached unit build171630ms, execution68458ms, wall elapsed198941ms. All owned build/unit commands have ended. Three retired runtime copies
(runtime/runtime2/runtime3, approximately2.4GB) were deleted after exact-path,
reparse-point and live-image checks; manifests and logs remain. runtime4 is
retained only for pending final integration. No other-session process was stopped.

Exclusion-aware non-guest census:5394 points/37410 changed lines versus admission
5371/37355 (+23/+55, includes new common correctness repairs). This is separate
from raw byte/line comparison and from the +64/-81 current patch. Original guest
mirrors remain1746/1746 byte-identical. The broad defensive audit and Full remain
open; there is no task commit or push yet.

## Continued all-mirror audit after package EDD0FEF3

The owner's full objective extends beyond the shared SoftPC subtree. The pinned
census now feeds an all-non-guest-mirror lexical screening:561 raw-differing files,
1522 leads, including315 outside softpc.new across74 files. This is a candidate
list, not completed semantic review. See [scope and evidence](t495-s14-shared-defects/all-mirror-screening.json).

A new private DPMI cleanup removes Base/Limit NULL checks from
DpmiCpu40GetDosxIdtDescriptor. Its only production caller passes addresses of two
locals. The existing real descriptor fixture passes on SPC486 and SPC386.
Guest GDT readiness/presence/limit behavior remains under separate review. This
source change is not in packageEDD0FEF3 and requires refreshed final delivery.

Button candidates require separation of real reentrant HWND destruction from
artificial calls into already-dead private objects. Both kinds appear in the
existing test. The latter does not establish a production contract. The subsequent button round below separates two removable checks; no blanket
retention is claimed. SAS reinitialization is
real (config.c); whether a map consumer can run during its gap is still being
traced rather than inferred from a released-map fixture.

## Button entry-check cleanup and per-round census

The owner requires each round to report reduced XP-relative diff points and
changed lines. This round removes **2 points / 4 lines**: btnctl.c drops from
13/71 to11/67. The whole non-guest exclusion-aware census drops from5394/37410
to5392/37406; raw totals drop11629/160740 to11627/160736. DPMI output-check
simplification changes expressions but not its point/line counts (1/32).
Do not count that simplification as another removed point.

xxxBNSetCapture is now byte-identical to the pinned XP function. Its artificial
dead-entry test is removed. The release fixture now starts with a live WM_CHAR
plus message and destroys the HWND in BM_SETCHECK. Both the build-only control
without the release entry check and the final restored source pass. The earlier
claim that this entry guard protects the callback path is therefore withdrawn.
Native capture cleanup and the existing post-send check cover this tested path;
remaining callback checks still require individual analysis. XP diagnostic
CheckLock lines610/676 remain intact after removing redundant line resets.

The targeted fixture exits0. See [round receipt](t495-s14-shared-defects/button-defensive-cleanup.json).
No final-package acceptance, publication, commit or push is claimed for these
post-EDD0FEF3 edits. O:/WINNT remains untouched.

## Callback-control follow-up round

This round changes no production source: **0 points / 0 lines removed**; the
exclusion-aware total remains5392/37406 and raw total11627/160736. Independent
build-owned copies remove one retained check at a time. Removing the680 check
produces a caught null access in the live WM_CHAR destruction path; removing690
releases the other native window's capture; removing643 emits notifications with
a destroyed HWND. These are evidence for real callback/lifetime responsibilities,
not unsupported-invalid-argument requirements. The fixture retains BUTN storage
through its existing boundary double; final guest-runtime acceptance is pending.

Removing701 reaches a deliberately unimplemented _GetNextDlgGroupItem fixture
dependency (exit99). This result does **not** establish a product fault or justify
blanket retention. Its original child/group traversal and native view publication
remain to be checked. The controls do not modify production sources or release
assets. See [control results](t495-s14-shared-defects/button-callback-controls.json).

## Group traversal and selected host-contract review

This round removes **0 points / 0 lines**. All non-guest mirror hashes still
match census5:5392/37406 exclusion-aware,11627/160736 raw. The existing original
dialog navigation fixture gains8 lines and passes: after removal of the retained
start control from the parent child chain, _GetNextDlgGroupItem repeats the
remaining member. This explains why the button loop cannot use the destroyed
control as its eventual sentinel. It does not claim end-to-end native graph
publication coverage; that lifecycle boundary remains explicit.

Seven lexical candidates across nt_keycd,nt_mem,nt_msscs,nt_sbmxr,nt_eoi are
classified by their actual computation/owner contract rather than the mere
presence of an if/return. No modifications or new acceptance claims are made
for those files. See [source facts and traversal result](t495-s14-shared-defects/group-traversal-and-host-review.json).

## Private guest-location pointer cleanup

This round removes **0 points / 1 line** from the XP-relative mirror: three
redundant pointer checks occupy one existing adaptation block. Current totals
are5392/37405 exclusion-aware and11627/160735 raw. The source buffer is always a
COMMAND array or redirector's words array. The private lease output/release
arguments are always addresses of caller-owned wrappers, including provider
calls. Failure clearing, empty-wrapper cleanup, worker ownership, guest address
and VM-base checks remain. Public acquire output handling is not inferred from
this narrower private contract. No replacement check or helper is added.

All8 guest-memory tests pass across x86/x64; the real CCPU/SAS fixture passes
132 cases on each SPC486 andSPC386 build. See [source/caller/test receipt](t495-s14-shared-defects/private-lease-cleanup.json).
Two previously restored button entries are removed from both ledgers; remaining
changed line positions/counts are synchronized without removing unrelated
historical anchors. No final-package build/publication/Full or task commit/push
is claimed yet. O:/WINNT remains untouched.

## Duplicate private DPMI segment-limit check

This round removes **0 points / 1 line**. Totals are5392/37404 exclusion-aware
and11627/160734 raw. DpmiMappedCodeByte has one caller, which already rejects
a failing CheckEIP before calling it. Both offsets use the same CS width and
IP/EIP; prefix decoding makes no intervening guest execution/register change.
CheckEIP's subtraction form also prevents offset addition overflow. Remove only
the repeated helper condition, keeping paging/device behavior and original XP
checks in DpmiOp0f. Source patch is+2/-3 lines, distinct from XP-relative totals.

The isolated CCPU monitor/DPMI suite passes59 cases on each SPC486 andSPC386
configuration. See [call-chain proof and results](t495-s14-shared-defects/dpmi-limit-cleanup.json).
Ledger counts and current line locations are synchronized; no unrelated point
is removed. These sources remain newer than packageEDD0FEF3.

## Duplicate private server thread check

This round removes **0 points / 0 lines** relative to XP. The source patch
is+1/-1: shortening a condition inside an existing changed line does not remove
a diff line or point. Census8 remains5392/37404 exclusion-aware and
11627/160734 raw. All1746 original guest files remain byte-identical.

BaseThreadView receives non-null threads at all three provider calls, as
proved by the caller short-circuit/if boundaries. Remove only this repeated
condition; retain Process-null rejection, token validation and nesting rules.
The standalone original-server-lifecycle fixture passes, including invalid
process rejection, nested impersonation and revert. No shared broker or guest
Windows instance is started. See [source and validation receipt](t495-s14-shared-defects/base-thread-cleanup.json).
This edit remains newer than the published EDD0FEF3 package.

## Simulation-frame ownership control

This audit round removes **0 points / 0 lines** and changes no production
source. Every mirror hash still matches census8:5392/37404 exclusion-aware,
11627/160734 raw. Both SPC386 andSPC486 standalone x86 fixtures include the
current ntthread.c and pass8 lifecycle observations. They are not a full guest
execution or complete host termination test.

Ordinary/nested unsimulate, exception cleanup and host longjmp escape also
pass after removing only the frame-identity condition in a build-only copy.
A meaningful counterexample is failed nested acquisition: the original
MAXDEPTH branch returns NULL, setjmp faults inside the caller try/finally,
and cleanup must leave the existing caller frames intact. The control
incorrectly pops one caller. Keep the identity check for this ownership
contract. A manual extra-cleanup example alone is insufficient evidence.
CompleteInstruction outside-simulation semantics remain under separate review;
this result does not approve every condition in ntthread.c.
See [source, control and both-profile receipt](t495-s14-shared-defects/thread-lifetime-audit.json).

## Restore original flat-address conversion

This round removes **0 points / 1 line**. Census9 is5392/37403 excluding
proved #error bodies and11627/160733 raw. Remove only VdmMapFlat's iaddr<off
condition: pinned XP first forms the 32-bit segment-base-plus-offset result,
then maps it. The added condition imposed a new rejection on that conversion.
Page-translation failure and physical-capacity checks remain independently.

The same real VdmMapFlat/SAS fixture fails both new wrapping-address cases
before the change (133 cases,2 failures). After cleanup,133/133 pass under
each SPC486 andSPC386, including existing absent-page/outside-memory tests.
The fixture uses synthetic descriptors/RAM, not a complete guest instruction
stream. Add sim32.c to the suite's frozen input hashes. Both ledgers retain
historical rows and update only current positions/counts for this file.
See [before/after source and package-independent test receipt](t495-s14-shared-defects/map-wrap-cleanup.json).
No final publication or task closure is claimed; O:/WINNT remains untouched.

## Private standard-class projection checks

This round removes **0 points / 1 line**. Census10 is5392/37402 excluding
proved #error bodies and11627/160732 raw. WALIAS source patch is+1/-2.
The two original-table projection helpers receive indices2..14 from bounded
provider loops or describe's explicit range check. Remove duplicate range
checks; retain caller validation and original atom caching. Existing native
standard-class regression rebuilds actual walias.c and passes9-class lookup,
publication, storage, retirement and cleanup. This is not a full guest boot.
See [call-chain and test receipt](t495-s14-shared-defects/class-check-cleanup.json).
Both mirror ledgers update X06463. OEM conversion leads remain under review.

Owner now requires Small delivery after every10 modified mirror files.
The accumulated uncommitted batch has20 modified mirrors and therefore starts
an immediate Small checkpoint; S14 and the full defensive audit remain open.
Publication retains the earlier explicit assets/release-only override.

## Ten-file cadence checkpoint5 in progress

The accumulated20 modified mirror files enter the owner-requested Small
checkpoint. Full cached build5 and coherent stage5 pass. Assets-only package
8C32DB44-A088-49CE-AD87-067BB78985B6 has13 verified component hashes; all13
O:/WINNT hashes remain unchanged. See [publication receipt](t495-s14-shared-defects/publication5.json).
Complete units5, including both CPU profiles, is running. Commit/push and the
ongoing mirror audit remain pending; no final acceptance is claimed yet.

## Checkpoint5 acceptance

Full cached build and assets-only publication precede complete units5:
**874/874 pass**, including both CPU profiles.194 outside-selection cases
are recorded separately, not passes. Source/build/test hashes remain equal
to the frozen36-file set;13 assets hashes match publication5 and13 O:/WINNT
hashes remain unchanged. See [final unit receipt](t495-s14-shared-defects/units5-summary.json).

The batch changes20 mirrors:+72/-97 raw patch lines. Necessary common fixes
and removals are distinct; against S14 admission, the exclusion-aware total
moves5371/37355 to5392/37402 (+21 points/+47 lines), not a claimed net reduction.
The latest cleanup round alone removed0 points/1 line. Raw final census is
11627/160732. [Per-file XP/SoftPC comparison](t495-s14-shared-defects/checkpoint5-comparison.json)
retains byte/line-ending/#line differences and identifies absent counterparts.
No Full integration or whole-audit completion is claimed by this Small batch.
Next10-file cadence starts from this delivery commit; continue the remaining
mirror-register review rather than resetting its unresolved entries.
