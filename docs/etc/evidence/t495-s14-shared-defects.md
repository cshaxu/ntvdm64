# T495 S14 P2: shared fixes and defensive-diff withdrawal

Status: P2 verification complete. The final evidence below supersedes the
intermediate checkpoints and pending notes in the chronological log.

## Final acceptance

Package B8DA6AA1-199A-4DCF-954C-4FA391E26CCD was built from the cached
x64 and x86 targets and published to assets/release and O:/WINNT/system32.
Both manifest pairs and all 26 hashes match. [874 unit cases](t495-s14-shared-defects/units8-summary.json)
passed including both CPU profiles. The 198 cases outside that selection
do not count as passes. [Full integration](t495-s14-shared-defects/final-integration.json)
passed all 36 required gates across two invocations. The first 33 passes
include Win95 and Win31 desktop audio, FATCMP95 and guest LFN. The first
wow-frontiers invocation used window-inspector.exe, which rejected worker
PID and desktop arguments with exit 64. Replaced that test input with
worker-window-snapshot.exe. Only wow-frontiers, Console-17 and Window-17
were run in the continuation. Neither product nor acceptance checks changed.
The isolated lanes restamp their own package IDs. Both source manifests
and each lane's 13 input hashes were checked. No new O:/tmp entries or
active runtime processes remained. Some development commands used directly
observed shell sessions. Standalone PID records are incomplete for those
commands. The Full runner records both process identities and exit statuses.

[Final comparison](t495-s14-shared-defects/final-mirror-review.json) and
[register reconciliation](t495-s14-shared-defects/checkpoint7-register.json)
cover the owner-directed review. The last change drops one cleanup
condition within X06693. All 5391 remaining points and 37383 lines agree
with the pinned inventory including current coordinates. Prior unresolved
notes are scoped to their respective rounds. Retained checks include failed
translations and backing, asynchronous teardown, narrow OEM length fields,
input event ownership and live callback reentry. Maximum-length native
files on all code pages, every callback graph and the entire BIOS shutdown
sequence were not reproduced. No generic defense removal is inferred from
absence in a runtime trace. Remaining functional issues outside this audit
include the separately recorded command-environment WORD arithmetic.
This audit does not change original guest media.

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

## Ordered register pass: debugger

Start the post-checkpoint5 ordered pass at the first four differing debugger
files. All25 points are callback ABI annotations or actual CCPU register access,
not added defensive conditions. The original loader casts callbacks WINAPI;
the selected non-MONITOR register-pointer provider returns0. Review complete
XP blob diffs, not merely lexical guard hits. Both registers append this scoped
conclusion without changing existing dispositions or authorizing future growth.
See [25-point ordered audit](t495-s14-shared-defects/ordered-debugger-audit.json).

This round removes0 points/0 lines; totals stay5392/37402 exclusion-aware and
11627/160732 raw. No production change or new runtime claim. Modified-file
cadence remains0/10 after8c169c1ff; next ordered file is command/cmdconf.c.
Preliminary cmdenv inspection does not yet approve or remove its unset-variable
handling or environment capacity condition.

## Ordered pass: command configuration and environment

This round removes0 points/0 lines; totals remain5392/37402 exclusion-aware,
11627/160732 raw; modified-file cadence0/10. Both registers update10 points.
Cmdconf's6 non-exclusion points are package/guest-path declarations and routing,
not additional defensive rejection. Cmdenv's unset repair follows a real empty
SET record emitted by the original parser: an absent variable's empty-value
setter result is FALSE without allocation. Named userenv lookup retains the
original fallback and is an import boundary, not a new guard.

Cmdenv original402 remains pending. The projection helper permits below65535,
while the mirror rejects at32768 including COMSPEC. Original ENVBIG32768 is
currently proven only in parser tables; it does not by itself prove the initial
BOP consumer's exact bound. Do not approve that threshold from the constant
or tests alone. Next action traces the original initial-environment consumer.
See [per-point source conclusions](t495-s14-shared-defects/ordered-command-environment-audit.json).

## Initial environment consumer trace

No source change:0 points/0 lines removed;5392/37402 remain, cadence0/10.
Original rdata adds the BOP requirement to the existing reservation, while
cmdenv truncates the allocated byte capacity to WORD. Paragraph rounding
matters: a32767-byte payload plus32768-byte reservation allocates65536 bytes,
but the host observes capacity0. The present32768 guard allows that case;
it also rejects40000 bytes with a small160-byte reservation that fits.
These are source-derived arithmetic examples, not runtime acceptance.
Both registers keep X08218 pending; do not replace the threshold by another
constant or remove it before validating the actual two-call handshake.
See [consumer path and examples](t495-s14-shared-defects/initial-environment-capacity-path.json).

## Initial environment isolated function control

Current extracted BOP body and real projection helper reproduce the source
examples:40000 is rejected despite fitting;32767 plus32768 reservation returns
a size accepted by the modeled guest comparison without copying.32752 copies.
Removing only the guard permits40000 but does not fix the no-copy case.
All six cases preserve boundary canaries. This is a host function fixture,
not a guest instruction/startup result. X08218 remains a separate capacity
protocol issue; no production change or new arbitrary limit.
[Results and source hashes](t495-s14-shared-defects/initial-environment-capacity-control.json).
This round removes0 points/0 lines;5392/37402 remain; cadence0/10.

## Ordered COMMAND launch and directory review

Four next files (cmdexec/keyb/misc/redir),20 non-exclusion points/95 lines,
checked against pinned XP and current service bindings. Capture cleanup,
SAS copy failures, mapped-image launch and thread ABI adaptations have actual
provider contracts. MAX_PATH NUL accounting and68-versus261 directory storage
are capacity repairs. Keyboard and redirection include bindings add no
defensive branch. Both ledgers record all20 conclusions; no source change.
[Per-file evidence and hashes](t495-s14-shared-defects/ordered-command-launch-audit.json).
This round removes0 points/0 lines;5392/37402 remain, cadence0/10.
Cmdenv capacity protocol stays unresolved independently of this later review.

## Ordered DEM memory and disk review

Five files (dem/demdasd/demgset/demhndl/demioctl),25 non-exclusion points/100
lines, checked against pinned XP and current providers. Preserve guest-page
lease acquisition/commit/cleanup, mapped raw-volume isolation and CDS memory
validation before VMM instance registration. The latter is not a duplicate
host copy: INSIGNIA consumes the returned address in _AddInstanceItem.
FileSystemType padding is a wrong-field repair; package directory failure
checks already exist in XP. No production edit or new runtime acceptance.
[Per-file findings and hashes](t495-s14-shared-defects/ordered-dem-memory-disk-audit.json).
Both ledgers updated. Removed0 points/0 lines;5392/37402 remain; cadence0/10.
Next ordered files:demlfn.c,demlfn.h,demsrch.c. Cmdenv X08218 stays pending.

## Ordered DEM LFN and search review

Three files,8 non-exclusion points/30 lines. Native conversion callbacks use
NTAPI; WOW callbacks use WINAPI against actual /Gz providers. Search reset is
a behavior repair: real FileFindLast reaches end with unread buffered entries
in6 cases. Current host fixture125/125 passes; removing only close status
reset fails5 reclamation assertions. The fixture establishes natural query
status separately before its existing injected-status scenarios; it is not
a guest INT21 or end-to-end SearchFile claim. Sources remain unchanged.
[Audit](t495-s14-shared-defects/ordered-dem-lfn-search-audit.json),
[control](t495-s14-shared-defects/search-status-control.json).
Both ledgers updated;0 points/0 lines removed;5392/37402 remain; cadence0/10.
Owned files and test executables removed; logs/source remain in ignored build.
Next ordered differing files are DPMI data.c and dpmi32.c.

## Ordered DPMI declarations and descriptor boundary

Four files,17 points/67 lines inspected.16 points are required CCPU selection,
SDK/ABI declarations and EBX index correction. data.c X00147 remains partially
pending: original DOSX publishes a present2047-byte-limit IDT; exhaustive
synthetic descriptors establish decoding, not necessity of all guards.
Null shadow can follow allocation failure; Pres/limit require writer and
initial/final-publication analysis. No production edit or new runtime claim.
[Per-file evidence](t495-s14-shared-defects/ordered-dpmi-declarations-audit.json).
Both ledgers updated;0 points/0 lines removed;5392/37402 remain; cadence0/10.
Next:finish X00147 producer contracts and review dpmiint.c34 points; existing
cmdenv X08218 remains independently pending.

## DPMI interrupt source contracts

All34 dpmiint points inspected;32 have configuration/provider/frame/decode
semantics. Two subpoints stay open: X00202 VGA fetch exclusion and X00213
completion-call lifetime. Registered hooks do not check DOSX GDT/LDT, so the
owner predicate is not duplicate admission. Preserve failed-frame rollback.
Original IDT producer fully writes0x88/2047/STD_DATA before descriptor BOP;
X00147 present/limit guard necessity still needs lifecycle proof.
[Point dispositions and hashes](t495-s14-shared-defects/ordered-dpmi-interrupt-audit.json).
No new runtime claim or source edit. Both ledgers updated;0 points/0 lines
removed;5392/37402 remain, cadence0/10. These open subpoints are not closure.

## VGA-range defensive rejection removed

Selected CCPU instruction fetch uses backing memory, including A/B apertures;
SAS data reads are a different path. Remove only the3-line physical-range
rejection from dpmiint.c. Real CCPU permission-fault execution: before,A/B
fail on both CPUs; after,A/B/F each48/48 pass on SPC386 and SPC486. Corrected
link maps select the candidate object; initial mislinked control is discarded.
Permanent fixture adds A/B cases189/190 to existing runner. Formal rebuild
and targeted runs pending; no publication.
[Evidence](t495-s14-shared-defects/vga-fetch-cleanup.json).
Census12:0 points/3 lines removed;5392/37399 remain; cadence1/10.

## Ordered DPMI descriptor and DOS translation review

Four files,32 points/232 lines inspected. CCPU selection, real shadow allocation
failures, shared mapping provider and emulated debug state require boundaries.
INT21 conditions select API output semantics (ZF, ES:DI, DS:SI, successful
load-only results, IOCTL block widths), not arbitrary defensive rejection.
[Per-file findings](t495-s14-shared-defects/ordered-dpmi-descriptor-translation-audit.json).
Both ledgers updated; this round0 points/0 lines removed. Current batch still
removes3 lines in dpmiint.c;5392/37399 remain, cadence1/10. No new runtime claim.
Data.c IDT, completion lifetime and cmdenv capacity remain pending separately.

## Ordered DPMI mode and stack review

Four files,24 points/96 lines inspected. State-transition ordering and
handler/stack-width separation match actual CPU descriptor consumers. Null
frame mapping can be a real backing/page failure. Cached actual CCPU targets
pass cases187/188 on both profiles (including all8 INT31 width combinations);
this is direct provider execution, not original guest acceptance. Mode-entry
IDT failure remains linked to pending X00147 and is not silently cleared.
[Audit](t495-s14-shared-defects/ordered-dpmi-mode-stack-audit.json),
[results](t495-s14-shared-defects/dpmi-stack-audit-control.json).
Both ledgers updated; this round0 points/0 lines removed; batch0 points/3 lines
removed;5392/37399 remain, cadence1/10. No publication or new source edit.

## Ordered export-header review

Five files,36 points/157 lines inspected. Explicit calling conventions match
worker providers and WOW /Gz consumers; NTIO literals repair original non-FE_SB
macro scope. No removable runtime defensive branch found.
[Per-file evidence](t495-s14-shared-defects/ordered-export-header-audit.json).
Both ledgers updated. This round removes0 points/0 lines; batch removes0 whole
points/3 lines. Remaining5392/37399; modified-file cadence1/10. No publication.

## Ordered redirector headers and OEM file review

Four files,24 points/57 lines inspected; ABI, allocator page granularity, async
request ownership and OEM byte capacities retained. No production edit.
[Findings](t495-s14-shared-defects/ordered-redirector-oem-audit.json);
[bounded OEM results](t495-s14-shared-defects/oem-audit-control.json).
Current cached target rebuilt/no work and existing CP932 fixture passed; native
API failure injection is not guest acceptance or universal guard necessity.
process.c query ceilings remain under investigation, not cleared. Both ledgers
updated; round0 points/0 lines removed; batch0 points/3 lines;5392/37399 remain.
Cadence1/10; no publication and O:/WINNT untouched.

## Ordered OEM process and BIOS review

Five files,59 points/153 lines inspected.
[Findings](t495-s14-shared-defects/ordered-oem-bios-audit.json).
OEM two-query ceilings still need native/mapped producer-bound proof; fixture
oversize injection does not settle necessity. reset.c CPU40 BOP adjustment
needs precise resume-contract confirmation. Other BIOS changes contain no new
runtime defensive predicate. Both ledgers updated, no production edit.
Round0 points/0 lines removed; batch0 points/3 lines,5392/37399 remain, cadence1/10.

## CPU40 BOP resume-contract follow-up

[Actual CCPU control](t495-s14-shared-defects/bop-resume-control.json) passes
C4C4 and D6 on SPC386/SPC486: callback sees advanced IP and its redirected
IP executes unchanged. This resolves the CPU-side prerequisite for retaining
reset.c exact saved-offset restoration without the historical -2 fudge.
Complete BIOS shutdown restoration was not executed. OEM query ceilings remain
pending. No production edit; round0 points/0 lines, batch0 points/3 lines removed;
5392/37399 remain, cadence1/10. No publication.

## Ordered remaining BIOS and early CPU contracts

Ten files,38 points/53 lines reviewed; no production edit.
[Per-file contracts](t495-s14-shared-defects/ordered-bios-cpu-contract-audit.json)
cover PIC command port, failed NIDDB allocation ownership, descriptor width,
debug-event state and full TSS ESP load. Existing behavior repairs retained;
no new runtime result claimed. Both ledgers updated. Round0 points/0 lines
removed; batch0 points/3 lines,5392/37399 remain; modified cadence1/10.
Owner now ended O:/WINNT hand tests and restored dual publication for all
five-step deliveries. No publication performed in this read-only audit round.

## CPU operand contracts and interpreter follow-up

Three headers,21 points/39 lines reviewed; c_main.c93-point review remains
in progress. [Evidence](t495-s14-shared-defects/ordered-cpu-operands-audit.json).
PIC reject is a real original return; NPX cross-page access cannot retain a
contiguous physical pointer. Header ledger rows updated; no production edit,
no new runtime claim. Round0 points/0 lines removed; batch0 points/3 lines;
5392/37399 remain, cadence1/10. Dual publication authorized at checkpoint.

## Interpreter point-by-point review

c_main.c93 points/253 lines now classified in
[the point record](t495-s14-shared-defects/ordered-interpreter-audit.json).
Actual CCPU cases109/112/114/117/177/180 pass both profiles,12 runs total.
Timer-thread event production, PIC rejection and per-task debug restoration
provide concrete contracts; no source removal identified. Related ntthread
no-frame completion predicate remains pending X00213. Both ledgers updated.
Round0 points/0 lines removed; batch0 points/3 lines,5392/37399 remain, cadence1/10.
No publication; these are bounded units, not Full integration acceptance.

## Ordered CPU paging, stack and fault review

Ten files,36 points/48 lines reviewed.
[Per-file record and tests](t495-s14-shared-defects/ordered-cpu-page-fault-audit.json).
The five exception-hook brace changes fix unconditional CPU continuation;
actual cases148/149 pass both CPUs, four runs, not all five-path acceptance.
TSS debug event and diagnostic controls retained. Both ledgers updated; no
production edit. Round0 points/0 lines removed; batch0 points/3 lines;
5392/37399 remain, modified cadence1/10. No publication.

## CALL/FPU and SAS boundary investigation

Three files,14 points/21 lines reviewed; correctness and diagnostic changes
retained. [Evidence](t495-s14-shared-defects/ordered-call-fpu-sas-audit.json).
ccpusas4.c is not complete: output-pointer entry contracts, zero-byte range
semantics and low-address external mapping registration still need closure.
Both ledgers updated for the three completed files. No source edit or new
test. Round0 points/0 lines removed; batch0 points/3 lines;5392/37399 remain,
modified cadence1/10. No publication.

## Lease mandatory-output cleanup

Removed null-output defense at owned SAS acquire boundary after named/provider
consumer review. Failure output clearing retained and asserted.
[Evidence](t495-s14-shared-defects/lease-output-cleanup.json): final x86 four
bounded tests pass, coordination59 assertions. Initial runner also selected
x64 bounded fixtures by default; not product support or CPU acceptance.
Mirror source+3/-4; round0 complete points/1 line removed. Census13 now
5392 points/37398 lines; checkpoint batch0 points/4 lines removed, cadence2/10.
X01101 remains249 inserted lines, not a fully removed point. Remaining SAS
checks still under review; no publication or full-suite claim.

## Lease duplicate owner-check cleanup

Location acquire now uses the existing common acquire owner check. Intermediate
address arithmetic has no guest access; output clearing and overflow validation
remain. [Evidence](t495-s14-shared-defects/lease-owner-cleanup.json): four x86
units pass, including unbound normal/zero-byte rejection with cleared outputs.
Round0 points/1 line removed; census14:5392/37397; batch0 points/5 lines removed,
modified cadence2/10. X01101 now248 inserted lines; not a whole-point deletion.
No publication or CPU/guest acceptance claimed.

## SAS mapping boundary and stale fixture contract

[Actual allocator control](t495-s14-shared-defects/external-memory-boundary-control.json)
confirms low/A20 reserved span and first external mapping at0x110000 on both
SPC386 and SPC486. Keep X01083 direct low-address path. Initial test failed
an obsolete ordinary-RAM zero-on-recommit assertion; delivered P8 explicitly
preserves ordinary RAM after logical release. Corrected two test lines only;
EMS zero-allocation assertions unchanged. Both complete fixtures now exit0,
including external SAS, EMS reuse and real DIB sharing. Existing fixture
/FORCE duplicate host-seam warning remains; not full product/guest acceptance.
No owned process or copied binary remains. Round0 points/0 mirror lines removed;
batch0 points/5 lines, census14 remains5392/37397, modified cadence2/10.

## Ordered CPU tail and NPX type restoration

[15-file audit](t495-s14-shared-defects/ordered-cpu-tail-audit.json) pairs
215 cpu4gen non-CCPU exclusions; all1308 retained nonblank lines match XP
content. Nonclosing retained diagnostic lines match;216 closing #endif
markers differ in logical number. Raw430 points/1979 lines remains explicit.
Other declarations/exclusions and shared CR0.WP repair are retained; X00213
completion lifetime remains unresolved.

[NPX control](t495-s14-shared-defects/npx-original-type-control.json) restores
XP IU16 variable and aligns SoftPC rejection comparison. PIC masked requests
can yield -1; keep rejection and NT hardware callback. Before/after exact-body
controls each pass2056 combinations under each CPU. Existing source-projected
units pass both profiles, extended with vector0/255; not guest acceptance.
Mirror patch+3/-3; unit+3/-0. Round1 complete point/2 lines removed;
census15 now5391/37395; batch1 point/7 lines, cadence3/10. X8388 is restored
in main ledger and removed from pending. No publication or commit this round.

## Communications and C-VID defensive audit

[Four communications files](t495-s14-shared-defects/ordered-comms-audit.json):
172 excluded arms paired;2980 retained nonblank lines match fixed XP exactly.
Only branch-boundary directive diagnostic numbers differ; raw differences
remain. No added runtime defensive check. Structural pairing resolves false
COM lock additions suggested by repeated-text diff alignment.

[C-VID audit](t495-s14-shared-defects/cvidc-defensive-audit.json): retained
zero-count guard converts genuine count/inclusive-endpoint contracts; markset4
is selected by original CHAIN2 producer. Current cached SPC486 device fixture
passes dirty spans, read/write oracles, provider binding and scratch checks.
Survey31 sevid+3 sinit01x files confirms1062 allocation predicates unchanged
and exact maximum-size x86 local arrays. This is not full semantic approval
of every generated rule/control-flow change; those remain to review. Historical
S27 always-zero calibration description is superseded by current counter getter.
Round0 points/0 lines removed; batch1 point/7 lines; census15:5391/37395,
cadence3/10. No production edits, publication or commit this round.

## Generated rules and disk-path defensive review

[All34 generated rule/accessor files](t495-s14-shared-defects/cvidc-generated-defensive-audit.json)
retain8670 conditional lines after explicitly accounting for approved storage
binding/free removal.28 files have no other non-diagnostic changes; six contain
data-layout/value and continuation repairs. Same-frame continuation jumps
preserve invocation-local CopyLocalIUH; not new defensive branches. This is
defensive-diff classification, not blanket reapproval of every functional
repair or a normalized-zero claim about raw mirror bytes.

[Seven disk files](t495-s14-shared-defects/ordered-disks-audit.json) retain XP
content except the existing two read_dasd WORD-half corrections. No new runtime
defense found. EMM writeback condition has a changed structural arm; generic
matcher cannot prove it and it remains for caller/owner review. File-level
anchors update both ledgers without repeating notes for each generated point.
No new runtime test or production edit this round. Round0 points/0 lines;
batch1 point/7 lines, census15:5391/37395, modified cadence3/10.

## Base headers and EMM ownership follow-up

[40 base headers](t495-s14-shared-defects/ordered-base-headers-audit.json):
34 have exact retained content/nonboundary diagnostic agreement with fixed XP.
Six remaining headers declare event ABI, saved mouse state, opcode/address
constants or original host_time type; no new runtime defensive predicates.
Specific mouse/render/sound behavior stays with its owner-file review.

[EMM X02055](t495-s14-shared-defects/emm-writeback-path-audit.json) remains
open: original NT EMM connects SAS_RAM; named SAS_MM_LIM producers not found,
while two original SAS branches reference enabled writeback functions. Link
references alone are not proof of runtime necessity. Close indirect type
producers and supported tests before choosing original-boundary restoration;
do not add no-op link stubs. No source/test change this round.
Round0 points/0 lines; batch1 point/7 lines, census15:5391/37395, cadence3/10.

## Input protocol and EMM type-producer audit

[Five keymouse files](t495-s14-shared-defects/ordered-keymouse-audit.json)
checked against current selected profiles and consumers. Keyboard read/EOI
state tracks independent events; mouse active-route painting and saved-background
erasure have different lifetimes. Guest callback stack preserves reentry.
Mouse/PPI retained content matches XP exactly outside excluded arms/diagnostics.
No current guard justified for removal; no new runtime acceptance claimed.

[EMM follow-up](t495-s14-shared-defects/emm-writeback-path-audit.json) now traces
the local type table, named producers, vector wrapper, assembly/export searches
and named tests. None selects SAS_MM_LIM; remaining original SAS references
are a compile/link dependency, not proof of normal runtime use. Caller/callee
branch minimization remains open; no synthetic stub or additional path added.
Round0 points/0 lines; batch1 point/7 lines, census15:5391/37395, cadence3/10.

## Support/system defensive cleanup

[13 files](t495-s14-shared-defects/ordered-support-system-audit.json) reviewed.
Removed the unobserved pargc reset in main.c; original assignment and
worker prepare/run lifecycle remain. Existing DMA, PIC and ROM correctness
repairs remain. Eight exclusion/diagnostic-only files preserve retained XP
content and nonboundary diagnostic positions. Both ledgers updated.
Round0 points/1 line; batch1 point/8 lines, census16:5391/37394, cadence4/10.
No guest runtime acceptance claimed for this dead-store cleanup.

## Video defensive audit: first eight dispositions

[Video evidence](t495-s14-shared-defects/ordered-video-audit.json) records five
exclusion/diagnostic-only files and three declaration/state-update files.
Rotation reset must switch away from the generic rule table; cursor disable
must survive the shape update. Neither is redundant defensive validation.
Return/argument types and read-mode masks retain their actual C-VID contracts.
Both ledgers updated at file anchors. Ten remaining video files are inventoried
but not yet fully dispositioned; the video.c branch-key mismatch in the
structural comparator requires direct inspection, not an equivalence claim.
No production edit or new runtime acceptance this round. Round0 points/0 lines;
batch1 point/8 lines, census16:5391/37394, modified cadence4/10.

## Video follow-up: BIOS and CHAIN2

[Four further dispositions](t495-s14-shared-defects/ordered-video-audit.json)
cover video.c, gfx_updt.c, egawrtm0.c and egwrtm12.c. Down-scroll initializes
a value consumed when the hardware scroll callback is bypassed; this is
an original definite-assignment defect, shared with SoftPC. CHAIN2 stride
and plane-mask changes implement actual plane backing, not validation.
The structural comparison now handles the three explicit standalone SAS
condition differences without treating them as zero raw diff. Six video
files remain pending. Both ledgers updated; no production change or fresh
runtime acceptance. Round0 points/0 lines; batch1 point/8 lines; cadence4/10.

## Video defensive audit completed; functional boundaries retained

[All18 files](t495-s14-shared-defects/ordered-video-audit.json) now have
defensive-delta dispositions. Six final files implement dispatch, scanout,
mode preservation, mouse completion, V86 row derivation and DAC width state.
No removable defensive addition identified. V86/DAC guest acceptance and
complete refresh coverage remain explicitly unverified, not blanket-approved.
Current VGA exact-body unit passes38 checks on each x86/x64 architecture,
with downstream stubs; this is not CPU-profile or guest acceptance.
Both ledgers updated. No source change; round0 points/0 lines, batch1 point/8
lines, census16:5391/37394, modified cadence4/10. Next: host mirror cohort.

## Host headers and first source entries

[Nine files](t495-s14-shared-defects/ordered-host-entry-audit.json) classified.
Retain little-endian register/FPU layouts, sticky exception semantics,
interpreter selection, registry projection and byte-sized fill length.
Four headers retain exact XP content outside exclusion/diagnostic changes.
No new runtime guards identified; no runtime acceptance claimed. Both
ledgers updated. Round0 points/0 lines; batch1 point/8 lines; cadence4/10.

## Redirector failure-reset cleanup

[Loader evidence](t495-s14-shared-defects/redirector-reset-cleanup.json):
removed unobserved failure-path handle clearing. Retained native DLL unload;
next attempt overwrites handle before use. Corrected a test-only null-state
assertion while retaining detach/module absence and nine export-failure retry
cases. Actual-source x86 unit passes77 checks with native test DLL.
Both ledgers updated. Round0 points/1 line; batch1 point/9 lines,
census17:5391/37393, modified cadence5/10. No publication/guest claim.

## Host display, CPU, EMS and EOI

[Five files](t495-s14-shared-defects/ordered-host-ems.json) reviewed.
Removed the unused host alias reset in X08372. Pool and pagemap releases
retain their ownership checks. Both CPU profiles rebuilt the host library.
The x86 and x64 mapping suites passed 32 EMS cycles each. These exercise
the provider. Source review establishes the alias lifetime. Both ledgers
updated. Round 0 points and 1 line removed. Batch 1 point and 10 lines
removed, 5391 points and 37392 lines remain. Cadence 6/10.

## Host keyboard and disk controls

[Targeted controls](t495-s14-shared-defects/host-event-controls.json) show
that X05360 consumes a matching release once per BIOS sequence. X05362
clears the preceding batch even if the BIOS loop never ran. Removing either
loses releases. Expanded the actual-body keyboard fixture for the empty BIOS
transition. All three keyboard fixtures and trapped disk boundary passed on
x86. Event overflow and thread failure review remain open. Both ledgers
updated. Round 0 points and 0 lines removed. Batch 1 point and 10 lines
removed, 5391 points and 37392 lines remain. Cadence 6/10.

[Event dispatch and text geometry](t495-s14-shared-defects/event-dispatch-geometry.json)
covers X05280 and X05806. Removed 0 points and 1 line in nt_event.c,
0 points and 0 lines in nt_graph.c. Batch reduction 1 point and 11 lines.
Census20 leaves 5391 points and 37391 lines. Cadence 8/10.

[Host gates and DDE rollback](t495-s14-shared-defects/host-tail-dde.json)
records the retained host contracts and the two redundant outer handle
checks removed from wdde.c. Projected WOW DDE cases passed. Reduction
0 points and 0 lines. Census21 leaves 5391 points and 37391 lines,
down 1 point and 11 lines in this batch. Cadence 9/10.

## Checkpoint6 source review

[Ten-file comparison](t495-s14-shared-defects/checkpoint6-comparison.json)
records per-file XP census and current SoftPC comparisons. X08255 removes
one duplicate success write. Start cancels the previous block before prepare.
Preparation failures return before DMA. Auto EOI requires successful prepare.
QueryDMA only snapshots controller state. PCM wake signals the CPU. Neither
CPU profile links the legacy StartDspDmaThread caller in the inspected maps.
Retain cancellation, reset, pending event, mask and failure handling.
Round reduction 0 points and 1 line. Batch +12/-22 mirror lines, down
1 point and 12 lines to 5391 points and 37390 lines excluding proven exclusions.

## Checkpoint6 acceptance

Cached build passed. Both assets/release and O:/WINNT/system32 received
03B039AE-B1D4-4DCD-A903-18773636C538. All 26 hashes and both manifest
pairs matched after [874 unit runs](t495-s14-shared-defects/units6-summary.json)
across SPC486 and SPC386. 198 outside-selection cases are excluded,
including monitor cases 189 and 190 in each CPU profile.
Small does not include the integration suite. S14 remains open.

Raw XP inventory fell from 11627 points and 160732 lines to 11626 and
160720. Four current SoftPC counterparts at 52ccb096 have a net reduction
of 2 points and 5 changed lines. ccpusas4 drops 2 lines and zfrsrvd drops
2 points and 4 lines. nt_graph stays level. nt_sbdsp gains one difference
because SoftPC still writes success at DMA entry. Its separate state
restore is outside this change. Six files lack same-path counterparts.

The previous register reused X08367 through X08369 across EMS and graphics.
Checkpoint5 rewrote the EMS slots with graphics rows. Restore the pre-batch
EMS decisions from 8c169c1ff^ as X12020 through X12022. Graphics keeps its
IDs and current notes. X12023 records the measured four-line DBG deletion
in ntstubs.c without assuming exclusion proof. All 364 differing files
match the pending register in both counts. No source savings from bookkeeping.

## Checkpoint7 bitmap selection

[Bitmap control](t495-s14-shared-defects/draw-bitmap-control.json) records
X07804 and the scoped WOW review. The [SelectObject contract](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-selectobject)
distinguishes bitmap and region failures. Keep NULL failure cleanup. Replace
fabricated region failure with a real bitmap selection on a null DC. Both
x86 DrawState runs passed. Mirror +1/-1. Reduction 0 points and 0 lines,
census23 remains 5391 points and 37390 lines. Cadence 1/10.

[Task profile and class removal](t495-s14-shared-defects/task-profile-control.json)
separates the original queue IME query from direct adapter tests. Keep
optional menu output and profile bounds. Both profile fixtures passed.
Round reduction 0 points and 0 lines, cadence 1/10. Census23 unchanged.

[Window extent control](t495-s14-shared-defects/window-extent-control.json)
covers X07968. Private creator rejects negative sizes before allocation.
The same native creation fixture passed before and after removing the
duplicate predicate. Round and batch reduction 0 points and 1 line.
Census24 leaves 5391 points and 37389 lines. Cadence 2/10.

[Descriptor publication and instruction completion](t495-s14-shared-defects/shadow-retirement-control.json)
records SPC386 and SPC486 cases 186, 177 through 180 and 182. Rebinding
retains the prior GDT until the descriptor writer runs. Cases with short
and absent descriptors use controlled inputs. Direct decoding has no
simulation frame to retire. Keep the distinct callback contract. X02055
is a compile-time dependency with runtime LIM use still unproved.
No production change. Reduction 0 points and 0 lines. Cadence 2/10.

X08218 retained. [Consumer controls](t495-s14-shared-defects/initial-environment-consumers.json) ran unchanged guest instructions on SPC386 and SPC486 (36/36). At 32768 bytes msproc.asm Exec_Scan_Env accepts the block while tcode.asm retry and tenv.asm growth reject that capacity. At 32769 all reject. These are downstream limits, not a claim of initial launch failure. The independent 4096-paragraph WORD wrap remains open. Removed 0 points and 0 lines.

Reviewed nine remaining host and redirector files against XP. The selected copy, conversion and completion branches handle distinct failures. No new live network or audio result claimed. [Review](t495-s14-shared-defects/ordered-host-redirector-tail.json). Removed 0 points and 0 lines.

WOW32 through wkgthunk.c, previously unmarked files. A refused callback leaves the size in vp. In wstruc.c the zero-count kerning copy still calls GETVDMPTR and FLUSHVDMPTR outside the loop. GetPModeVDMPointerAssert can request selector loading and Sim32FlushVDMPointer calls sas_overwrite_memory. The font fixture substitutes copy_pairs and does not exercise those effects. [Review](t495-s14-shared-defects/ordered-wow-provider-head.json). Removed 0 points and 0 lines.

Six WOW message and conversion files. Allocation, cleanup and signed counts were checked together. No additional execution claimed. [Review](t495-s14-shared-defects/ordered-wow-message-controls.json). Removed 0 points and 0 lines.

X07318 drops the second zero-length test. ccpusas4.c c_sas_move_bytes_forward loops while offset < len. Keep the preflight exemption because unpaged range validation checks address even for zero bytes. The [XMS controls](t495-s14-shared-defects/xms-zero-control.json) count bytes instead of calls. Source and destination 0xffffffff with length zero leave the 104-byte total unchanged and return AX=1. Real caller with test memory and termination seams, 8 move and 48 allocation assertions passed before and after in each configuration. No live guest claim. Batch 7 at 3/10. Removed one condition, 0 XP points and 0 XP lines.

Remaining sixteen previously unmarked WOW32 files. The class and window paths share procedure identity requirements. Clipboard conversion failure differs from requested delayed rendering. Parameter failure and asynchronous retirement have separate ownership consequences. Existing fixture binaries rerun locally with test providers, no live printing or network and no full guest claim. [Review](t495-s14-shared-defects/ordered-wow-provider-tail.json). Removed 0 points and 0 lines.

Native base, OLE and public headers. The CSR invalid-thread control at test/integration/broker/original_server_lifecycle.c uses a non-null thread with no Process. Caller pointer checks cannot replace this provider condition. The reservation fixture distinguishes a missing record from a signaled wait. These fixture sources were inspected only. [Review](t495-s14-shared-defects/ordered-native-base-headers.json). Removed 0 points and 0 lines.

Census25 reconciliation matched all 5391 live IDs uniquely by path, kind, XP line, additions and deletions. Both ledgers agree on the 37389 lines. [C-VID storage index](t495-s14-shared-defects/cvid-storage-point-reconciliation.json) lists all 2158 S11 points across 34 files, including 28 storage rows already marked in this pass. Each of the 1062 assignment predicates is byte-identical to the fixed XP predicate and retains the original allocation size as its operand. Each removed statement is the matching conditional free. Every per-file array holds the original maximum byte request in four-byte IUH slots. These are storage changes. The index leaves unrelated reads, writes and continuation edits outside this count. Removed 0 points and 0 lines.

USER interfaces and scheduler. In cleanup.c the class callback delegates to wow_class_words_destroy_native and cannot guarantee link advancement after failure. In taskman.c posting to a null HWND would queue a thread message. The separate dialog and button callback review remains open. [Review](t495-s14-shared-defects/ordered-native-user-interfaces.json). Removed 0 points and 0 lines.

X07760 removes the zero-FNID success branch from editec.c. In wow_window_words_binding.c mark_destroyed sets WFDESTROYED and returns GETFNID. Only edit, combo, list and button IDs call wow_control_finalize_bound. The production provider maps those four nonzero IDs. edit_entry acquires the binding and borrow scope, then calls wow_control_finalize_window without creating a control. Missing state, wrong kind, deleted, already cleaned and missing cleanup after dispatch remain distinct. A direct unsupported provider call with zero FNID and no edit data would now report invalid state. [Controls](t495-s14-shared-defects/control-finalizer-entry.json) check zero FNID before and after actual DestroyWindow on retained states in four creation cases. The before/after native suite and subsequent dialog lifecycle passed. No claim of all control callbacks exercised. Removed 0 points and 4 lines.

Dialog creation [single-condition controls](t495-s14-shared-defects/creator-terminal-conditions.json) use the same x86 fixture objects, changing only dlgbegin.c in build. Each variant retains only WFDESTROYED (wf) or only FNID_STATUS_BITS (fn) at one line. Actual hidden HWNDs are destroyed. The private state is controlled separately (destroyed, cleaned, both). Baseline passed. Eight variants exited 0xc0000005. Four continued to a child call after parent retirement and failed four assertions each at line 117. This does not establish independent occurrence of each flag combination in guest runs. Removed 0 points and 0 lines.

X07714 removes the duplicate state test from wow_original_dialog_owned. Both calls through owns in wow_dialog_finalization_binding.c short circuit on NULL. The private provider now requires a valid state. [Checks](t495-s14-shared-defects/dialog-owner-control.json) exercise both callers with an enrolled binding lacking client state. The default message passes through without changing its result or error. EndDialog uses the native test double once. Before and after passed. Real dialog lifecycle also passed after the change. Removed 0 points and 1 line. Batch 7 at 5/10, down 0 points and 6 lines.

X07113 removes one initializer. W32GetHookStateData reads only the assigned iIndex before replacing *lpData on success. A failed lookup short circuits InUse. The creation fixture projects the original query with a lookup double. Both builds passed failed lookup, unused slot, active slot and existing callback tests. This does not exercise every message converter. Batch 7 at 6/10. [Point index](t495-s14-shared-defects/hook-query-control.json). Removed 0 points and 0 lines.

Reviewed residual ledger entries against pinned blobs, separately from the S11 local storage index. Existing x86 input and thread fixture binaries rerun. The device tests do not establish guest execution or full display coverage. Other entries are source comparisons only. [Point index](t495-s14-shared-defects/remaining-device-points.json). Removed 0 points and 0 lines.

X07978. The only unchanged-output return from FastGetProfileIntW requires POLICY_ONLY. The provider passes zero. Before and after, existing-key controls compared a numeric build string with independent integer parsing and checked missing-value fallback. The other fixture covers native absence and unchanged output on policy-only failure. Other files were inspected statically. Batch 7 at 7/10. [Point index](t495-s14-shared-defects/profile-int-control.json). Removed 0 points and 0 lines.

Real HWND parent callbacks with controlled private state and a FillRect paint substitute exercised WM_KILLFOCUS and focused BS_USERBUTTON WM_PRINTCLIENT. Without direct dead-entry calls the baseline passed and each single omission produced C0000005. The permanent fixture also passed. This does not establish full guest traversal. [Point index](t495-s14-shared-defects/button-live-entry-control.json). Removed 0 points and 0 lines.

Seven native dialog fixtures passed. The end and lifetime controls distinguish retirement markers. Host slots and callback scopes are separate contracts. Fixture results are group coverage, not individual mutation or guest proof. [Point index](t495-s14-shared-defects/dialog-native-ownership.json). Removed 0 points and 0 lines.

Removed five caller-side null predicates inside existing XP differences. DDETrackhandle calls the original DDEAddhandle before appending. Its null path can now issue the original debug log. Exact registration tested with each missing side and an existing peer. Both conversion bodies use service doubles. Four pre/post outputs match. Batch 7 now has eight mirrors. [Point index](t495-s14-shared-defects/dde-handle-control.json). Removed 0 points and 0 lines.

Reviewed active WOW worker, dispatch and fax differences by fixed XP interval. Retain ownership transfer, protocol failure propagation, native handles and thread exits. Six local fixtures cover selected paths including 59 COPYDATA scenarios. They do not establish guest transport or all worker exit paths. [Point index](t495-s14-shared-defects/wow-dispatch-review.json). Removed 0 points and 0 lines.

X01101. A failed acquire and a consumed location have both fields clear. The shared guest_memory_lease_validate rejects an empty slot before dereference. A bound release now also clears any stray bytes field on an artificially inconsistent empty wrapper. An unbound release must preserve both fields for the actual owner. Added that control before the existing wrong-owner and rebind cases. Keep zero-byte exceptions at lease acquire/commit because the unpaged range check still rejects addresses above memory size. Raw SAS loops form end pointers, so they cannot assume null plus zero is valid. [Both fixture architectures](t495-s14-shared-defects/lease-slot-control.json) passed before and after. Census31 5391/37384. Removed 0 points and 0 lines.

## Checkpoint7 source review

[Comparison and controls](t495-s14-shared-defects/checkpoint7-comparison.json).
X00230. Both production bind callers use one allocation. The only product
assignments publish GDT base and LDT base one table apart after success.
VdmAllocateVirtualMemory and fallback SAAllocate write the address on success.
A failed allocation returns before use. Keep the independent tests in other
consumers that have distinct descriptor domains. No supported bind caller
supplies a nonzero GDT with a missing LDT. An externally constructed partial
pair would no longer trigger recovery. Case 186 verifies first publication,
contiguous tables and stable bases on rebind, before and after on both CPUs.
No new allocation failure injection is claimed.

Ten mirrors +14/-20. Removed 0 points and 6 lines relative to XP this batch,
including 0 points and 0 lines in this last round. Raw 11626/160720 to
11626/160714, excluding proven exclusions 5391/37390 to 5391/37384.
The only same-path SoftPC comparison is ccpusas4.c, unchanged at 19
intervals with 60 deletions and 269 additions relative to that project.
The host location lease does not exist in the standalone CPU.

[Register reconciliation](t495-s14-shared-defects/checkpoint7-register.json).
Re-read 364 current mirrors and pinned XP blobs. The 3261 IDs with S14 notes
match in both registers. The remaining 2130 are covered by the earlier
[storage index](t495-s14-shared-defects/cvid-storage-point-reconciliation.json)
which also includes 28 annotated storage points. Refreshed 46 current-line
coordinates in nt_bop, nt_event and nt_sbdsp from the previous batch. The
original coordinates and patch sizes are unchanged.

An x86 native process used only its own ASCII values. ACP1252 returned
32767 for 32766 characters and error 8 for the longer samples. No ANSI
capacity above 65535 was reproduced. This does not bound every supported
host. Mapped path_result adds a terminator to the required length. A buffer
of 32768 WCHARs need not fit an NT string's USHORT byte capacity. A real
maximum-length search hit was not demonstrated. Retain conversion guards
at these narrowing boundaries. No mirror reduction (0 points, 0 lines).

## Checkpoint7 acceptance

Cached x64 and x86 build passed. Published package
3EF57FB5-7807-49F5-AB6A-337C101DCEE8 to assets/release and O:/WINNT/system32.
Rechecked 26 hashes and both manifest pairs after [874 passing unit runs](t495-s14-shared-defects/units7-summary.json)
including SPC386 and SPC486. The 198 outside-selection cases are not counted.
This Small checkpoint does not establish Full integration or S14 closure.
All 5391 current coordinates now match the fresh XP inventory.

## Checkpoint8 task list queries

[Task-list controls](t495-s14-shared-defects/task-lock-order.json).
X06693 contains two similar checks. A private wkman copy recorded two idle
queries on an empty list in lifecycle-task before any gcsWOW initialization.
Retain this return. The task-order control did not reach the query. An
additional native-send relink lacked its fixture object and is not counted.

Cleanup is reached by W32DestroyTask and ModuleUnload for an exiting task.
nt_bop requires W32Init, which calls WK32InitializeHungAppSupport. W32Thread
links the TD under gcsWOW. WK32DeleteTask uses that same lock after cleanup.
No product deletion of gcsWOW was found. Empty-list lookup returns FALSE
inside the lock and restores LastError. The direct common-dialog fixture
initializes this lock before even its empty-table test. The private comparison
and four rebuilt fixtures passed. Direct cleanup before lock initialization
is outside this contract. No guest startup claim.

Removed 0 points and 1 line. Census33: 5391/37383, raw 11626/160713.
Batch8 at 1/10. No package change.

## P2 cumulative mirror comparison

[Source hashes, per-file counts and current peer comparison](t495-s14-shared-defects/final-mirror-review.json).
Replayed the inventory in build with the 35 changed mirror inputs supplied by
3249c52e6 Git blobs. All remaining inputs are unchanged. XP raw intervals/lines
11606/160685 to 11626/160713. Excluding proven arms 5371/37355 to
5391/37383. Net +20 points/+28 lines includes shared correctness changes.
From the earlier working snapshot at 5401/37451 the net reduction is
10 points/68 lines. That working snapshot already had functional repairs.
The two comparisons must not be added together.

Compared to the same 13 corresponding SoftPC files at f949bb4761 with
local content recorded by SHA256, the change is from 743 intervals
and 3393 changed lines to 722 intervals and
3328 changed lines. Byte lines include comments, whitespace
and directives, ignoring only terminators for the peer line comparison.
The NT worker, guest memory ownership, callbacks, native ABI and x86 GDP
remain separate. The other 22 paths lack counterparts. Mirror patch
+96/-138. Two Compat deletions account for another 21 removed lines.
The guest mirror remains byte-identical across 1746 files.
