# S26 independent non-mvdm audit

## Main-worktree handoff

The owner has admitted [P22 integration](p22-main-integration.md) into main.
The independent-worktree statements and progress snapshots below describe
their historical batches. P22 integration Full33/33 and safe worktree removal
are complete. [File55 review](dlgbegin-review.md) and [P23 receipt](p23-result.json)
continue on main. [P27 receipt](p27-result.json) delivers files63-67:67/99 files,234points/4364lines actual reduction. [P28 receipt](p28-result.json) delivers files68-74:74/99 files,250points/4397lines actual reduction. [P29 receipt](p29-result.json) delivers file75:75/99 files,254points/4430lines actual reduction. [P30 receipt](p30-result.json) delivers file76:76/99 files,267points/4445lines actual reduction. [P31 receipt](p31-result.json) delivers file77, including41 exact resource materials.77/99 files;268points/4521lines actual reduction. [P32 receipt](p32-result.json) delivers file78:78/99 files,272points/4526lines actual reduction. [File79 review](usercli-review.md) restores the original single-inclusion declarations:29/247 ->2/23, coupled clglobal+1/2; [P33 receipt](p33-result.json): delivered79/99, cumulative reduction298points/4748lines. These are historical delivery snapshots. S26 is now owner-closed; CURRENT records the intermission and planned S27.

Owner admission: parallel worktree, 2026-12-02. Branch
codex/t485-s26-non-mvdm forks21a1d4b889a8b68a3560f3047168598162b2e01d.
Main S25 source, build and publication remain untouched. Merge only on owner
instruction. Worktree publication/testing is independent, not integrated delivery.

## Final audit scope

All99 frozen differing files have source dispositions. The [final per-file table](closure-files.csv) preserves the DIR order, original/current scale, hashes and residual evidence links. All334 current non-mvdm original object identities match the fixed XP SP1 revision. Final P47 Full passed; the owner approved the residual snapshot and closed S26 on 2026-12-03. See [closure](closure.md).

## Baseline and ordering

The unchanged scanner tools/audit/inventory-host-mirror-diffs.py completed
with exit0. [Baseline](baseline.json) records the pinned XP object, scanner
identity and full population; [files](files.csv) records each non-mvdm input.
267files:157byte-identical,11additional nonerror-identical,99differing;
881points/32920lines remain. Unresolved exclusion pairings0.
Original guest1746 files exact. No original guest or production source changed.

Use existing s22-points.csv IDs, not the fresh scanner's regenerated IDs.
Per-file order and original-line order follow the current register. A matching
hash permits identity reuse; it does not prove a semantic disposition.

## First-file admission snapshot: base/ntdll/csrutil.c

Current SHA256500341ae7191e537587f47fc4936b03cd2c7893767174a39aadcdbc3d2deb56a.
Five points,225removed/15added=240lines, no excluded bodies. Ten original
capture/probe functions remain. X07322-X07326 are under source review.

| Point | Original location and scale | Current evidence and next determination |
| --- | --- | --- |
| X07322 |22-243,-222/+9|Original CsrClientCallServer requires CsrPortHandle, CsrPortMemoryRemoteDelta, server dispatch and NtRequestWaitReplyPort. Original CsrGetProcessId needs the CSR connection's CsrProcessId. None of these globals is provided by current selected sources. B base_dispatch.c owns the admitted standalone BASE request entry. Restoring a host CSR call is not an equivalent transport. Check whether the replacement declaration set has any removable redundancy before final disposition.|
| X07323 |299,-1/+1|Native x64 launcher selects this allocation source; CsrAllocateMessagePointer returns typed STARTUPINFOA storage consumed by vdm.c and common/base_srv/base_command.c. Pointer-width rounding needs pointer-width worst-case total padding; preserve the matching allocation bound when assessing X07324.|
| X07324 |435,-1/+1|vdm.c allocates byte strings followed by STARTUPINFOA and directly dereferences the latter. base_command.c also assigns the whole structure. Original4byte increments do not guarantee x64 STARTUPINFOA alignment8. This is a native type ABI requirement, not proof from a test expecting current constants.|
| X07325 |790,+3|GetSystemInfo supplies the address ceiling without importing CSR initialization; #line790 restores the following original location. Review jointly with X07326.|
| X07326 |814,-1/+1|The public MaximumApplicationAddress corresponds to original BasicInfo.MaximumUserModeAddress; original XP process.c assignment is recorded in S14 P7. Restoring only the global spelling leaves no provider. Do not create equivalent autonomous state merely to hide this difference.|

Historical S14 P7 review is a source pointer, not blanket retention approval.
The existing native capture test checks alignment but is not by itself evidence
of production necessity. No point is yet entered as an owner decision; no file
is claimed complete while header/minimality review remains open.

## Initial progress snapshot

Completed diff files0/99; audited-final points0/881; restored/delivered0;
local restorations0; approved retains0; pending decisions0; current investigation5;
unstarted points876. Actual mirror delta0points/0lines. Build/publication/runtime
checks not yet required by a production edit; branch admission is uncommitted.
## File source-review conclusion

X07322 removes the duplicate LPC include (nt.h already includes it), discarded
CAPTURE_TAG macro argument definition, and added comment. Remaining point is
222removed/6added. X07323-X07326 unchanged. No #error bodies; #line244 and
#line790 remain at their original logical continuations. Nonerror diff
5/240 ->5/237: point delta0, line delta-3. No algorithm or ABI change.

Five evidenced residuals enter the existing pending-decision ledger, not a
second exception register. File source review complete1/99; remaining98.
Audited5/881; fully restored0; minimized1; residual pending5; approved0.
Build/publication/runtime verification remains pending; no delivery claim.

## Subsequent probe and RTL format review

The preceding progress snapshots are chronological. Current progress supersedes
them:4/99 differing files source-reviewed;9/881 initial points reviewed;
3points fully restored locally (not delivered),1partially minimized,
6residual points pending owner decision,0approved,0delivered.
Current non-mvdm878points/32914lines,97differing files; cumulative reduction
3points/6lines. First-four metrics are recorded below and in the main CSV.

| File | Before points/lines | After points/lines | Evidence |
| --- | --- | --- | --- |
| csrutil.c |5/240|5/237|Duplicate include is already provided by nt.h; unused CAPTURE_TAG argument is discarded by MAKE_CSRPORT_TAG; only added comment removed.|
| probe.c |2/5|1/4|Two original pragma lines replaced by #error plus blank; following original logical positions restored without #line34. B binding supplies only native exception and process-limit operations; original algorithm unchanged. WOW32 alone selects this unit as x86, so retained upstream WOW64 branch is not removed.|
| environ.c |1/1|0/0|Five-line original excluded pragma extent retained; bytes outside original exclusion now exact.|
| error.c |1/1|0/0|Six-line original excluded pragma extent retained; bytes outside original exclusion now exact.|

No new exclusion, state, callback or outward dependency. Existing original
conditional guards and #error remain. probe.c #line26 remains necessary for
the header replacement; all later original line positions are preserved.
These are declaration/reference/comment and diagnostic-only changes; batch
build is not yet triggered. Runtime/publication/commit delivery is pending.

## Fifth file and P1 build

X07331 generr.c:1/9 ->1/5. Restored original windef/winbase/wtypes/status
includes; removed duplicate wtypes/status includes from the build carrier.
Original ntos/ntrtl/nturtl imports are not in this native generator's include
closure. The carrier supplies SDK Windows/NT status definitions, not kernel
services. Complete CodePairs data and generator are unchanged. #line26 keeps
all following original line numbers. Generated error-table identity remains
an explicit build verification requirement, not an assumed pass.

Current source review5/99files,10/881points; locally restored3points,
minimized2points,7residual points pending decision. Remaining non-mvdm
878points/32910lines; cumulative reduction3points/10lines. No delivered fixes.

P1 build first failed during configure because the managed C:/Users/neko/.codex
path traverses the O:/.codex junction. Same registered worktree is now used by
its physical O:/.codex/worktrees/t485-s26-non-mvdm/ntvdm64 path. No build policy
change or main-worktree cache reuse. Background build PID16272; logs under
build/t485-s26/p1/build-physical.*. Inspect completion before recording success.

## Verification updates

The first physical-path build failed in CMake's compiler self-test with C1902
(PDB manager), before product compilation. Retrying the unchanged source in the
normal host execution context passed compiler detection; full build continues.
The pre-change generr source/header control compiled successfully and generated
an error.h byte-identical to the final candidate: SHA256
F1E9B2DD97CB9DAB6FB7EF3BFADBF1A5AB3543F9686B0E630B9F468CF7CE6EAC.
Control exit0 and fc reports no differences. This proves table identity only,
not full product acceptance. Initial governance rejected the missing S25 closure;
explicit owner-authorized parallel reservation is now checked without claiming
S25 closed. A subsequent encoding check caught documentation-only mojibake,
which was corrected before retry. Neither failure is omitted from evidence.

## P1 final verification

[Receipt](p1-result.json) supersedes earlier pending build/publication snapshots.
Cached full build exit0. Thirteen images published to this worktree assets and
owned O:/tmp/nD1C;26 hashes checked. Eight native ABI fixtures pass, including
3475 capture checks per architecture. Original WOW probe errors0. Published
COMMAND produces S26_CAPTURE_ENV_OK and exits0; owned runtime processes cleaned.
No Windows desktop Full claim. Full remains due after ten files and at S closure.

Final source review5/99 files,10/881 baseline points:3fully restored and verified
independently,2partially minimized (included in7residual pending decisions),
0approved retained,0local unverified restorations,0unfinished investigations,
871unreviewed points. Main-worktree integration and shared publication remain0.

Full nonguest census:1340files;799byte-identical;1069nonerror-identical;
271nonerror-differing;2247points/39335lines. Prebatch1067/273 and2250/39345;
net2more nonerror-identical files,3fewer points,10fewer lines. Original guest
1746files remain byte-identical. Unresolved exclusion pairs0. No baseline change.

Setup failures retained:missing isolated WLINK prevented the first staging;
existing toolchain files were copied into this worktree's build/.tools, never
linked to main build products. A temporary fixture path was corrected before
WOW probe execution. Publication scripting first encountered PS array wrapping
and then unavailable Get-FileHash; corrected using the existing package hash
helper and reused the same owned runtime. Final26hash checks passed. No product
source was changed to bypass any of these setup failures.

P1 was committed and pushed as20a0cefd2 on codex/t485-s26-non-mvdm.

## Current ordered progress

[Sixth file](movemem.md) completed source review: original MASM control fails
A2085/A1008 while the current one-line keyword adaptation assembles. No source
edit; one more pending owner decision. Current6/99 files and11/881 points;
3restored independently delivered,8residual pending,870not yet reviewed.
Cumulative reduction remains3points/10lines, non-mvdm878points/32910lines.

[Seventh file vdm.c](vdm.md) is complete:16points/234lines to14/126.
[P2 receipt](p2-result.json) records final-code verification and independent
publication. Current7/99 files and27/881 original points reviewed, plus2 new
explicit call-site boundaries. Seven original points restored and verified;
22 residual points pending decisions;854 original points unreviewed.
Cumulative reduction5points/118lines; current non-mvdm876/32802,170nonerror
identical and97differing files of267. Nonguest total2245/39227 over1340files;
1069nonerror-identical and271differing. Original guest1746 byte-identical.
P2 was committed and pushed as d0740c8e4; no main integration.

## P3 audit-stage record

[basesrv.h](basesrv.md):2/4 to2/3; [srvvdm.c and srvvdm.h](srvvdm.md):
13/87 to6/78 and unchanged2/4. Source review10/99 files,44/881 original
points plus2 replacement points. Seven restored delivered, seven restored
locally pending P3 verification;32residual decisions;837unreviewed original
points. Current869/32792; cumulative local-12points/-128lines; delivered
-5/-118. At the tenth-file gate P3 requires Full. P2 branch commit d0740c8e4
was pushed; no main integration. Fixed baseline files.csv is not current census.

## P3 final verification

[P3 receipt](p3-result.json): tenth-file checkpoint Full33/33 passed with
retained same-package evidence and documented retries. Build0, dual26 and
targeted completion/lifecycle tests passed. Fourteen restored original points
verified;32pending;837unreviewed. Cumulative reduction12points/128lines;
non-mvdm869/32792, nonguest2238/39217. No main integration.

## P4 audit stage

[Eleventh file thoputil.cxx](thoputil.md):22/3936 to8/1441, net -14/-2495.
Six original headers restored byte-exact.11/99 files,66/881 original points
reviewed plus4 replacement points;14restored delivered,16local pending
verification,40residual decisions,815unreviewed. Current855/30297; cumulative
local -26/-2623. Cached full link initially failed on missing OLE32 import
library; the existing product link now explicitly includes ole32. Final
verification pending; no main integration.

## P4 verification

[P4 receipt](p4-result.json): cached full build0, dual26 publication and
real Win16 OLE targeted roundtrip pass.11/99 files,66/881 original points
plus4replacement points reviewed;30restored verified,40pending,815unreviewed.
Current non-mvdm855/30297; cumulative reduction26points/2623lines.

## Files12–14 local review

[Netlib headers and allocator](net-debug.md) remove18points/22lines,
formatting only.14/99files,84/881original points plus4replacement points
reviewed;30delivered restorations,18local,40pending,797unreviewed.
Current837/30275; cumulative local-44/-2645, delivered-26/-2623.
P4 was committed/pushed as8b075d358; main remains untouched.

## P5 audit stage

[Files15–16](xactsrv-server.md) restore original server Enum3, original Browser
header and line extents. Together with files12–14, P5 reduces22points/212lines.
16/99files,88/881original points plus4replacement points reviewed;30delivered
restorations,22local,40pending,793unreviewed. Current833/30085; cumulative
local-48/-2835, delivered-26/-2623. Final verification pending.

## P5 verification

[P5 receipt](p5-result.json) records final cached build, dual26 publication,
original Enum2/3 fixture, native DLL binding and actual DOS redirector pass.
16/99files,88/881original points plus4replacement points reviewed;52restored
verified,40pending,793unreviewed. Current833/30085; net reduction48/2835.

## P6 audit stage

[Files17-20](xactsrv-headers.md) restore original declaration closure and line
extents:8points/13lines removed; seven new exact headers.20/99files,96/881
original points plus4replacements reviewed;52delivered restorations,8local,
40pending,785unreviewed. Current825/30072, cumulative local-56/-2848.
P5 delivered2e3677bd5; P6 Full checkpoint pending.

## P6 final verification

[P6 receipt](p6-result.json): final cached build, independent dual26 publication
and targeted tests pass at file20.60restored verified,40pending,785unreviewed.
Cumulative reduction56points/2848lines; main integration not performed.

## File21: ntddvdeo.h

X07418 at original1686 is a one-line added line anchor compensating for an
excluded branch's shortened extent. Restore original line extent with blank
lines while preserving all3 error arms, then remove that redundant anchor.
Every nonexcluded byte matches XP; points1->0, lines1->0. No declarations,
layout, API or effective selected tokens change. Measurement and exact-byte
proof: build/t485-s26/xactsrv-header/ntddvdeo-before and ntddvdeo-after.
Format-only restoration accumulates pending next batch verification.
21/99files,97/881original points plus4replacements reviewed;60delivered,
1local restoration,40pending,784unreviewed. Current824points/30071lines;
cumulative local reduction57points/2849lines. P6 delivered622d8cf75.

## File22: smbgtpt.h

Initial20points/29lines included3 false deletions: X07419 original90,
X07422 original185 and X07425 original286 (4lines each), all original
excluded SMBDBG1 arms. The scanner's logical-anchor fallback overwrote
correct conditional-ancestry matches and paired two errors to one arm.
Exact ancestry now takes precedence. Corrected unchanged-code count17/17;
measurement correction3points/12lines is not a code-restoration result.
The other17 rows X07420/421/423/424/426-438 are added line anchors.
Preserve all40 error arms at original physical extents, remove anchors:
17points/17lines restored; every nonexcluded byte equals the original.
Evidence: build/t485-s26/xactsrv-header/smbgtpt-before,
smbgtpt-corrected-before and smbgtpt-after. Full read-only census rerun is
in progress to identify any other effect of the scanner correction.
22/99files and117/881 historical rows reviewed:60delivered restorations,
18local format restorations,40pending,3measurement corrections,764unreviewed.
Source reduction74points/2866lines is separate from measurement correction.
No new product behavior, original guest or lib-nxvm changes.

## Files23-24 and scanner trial disposition

smbmacro.h X07439(original100,+1line) and smbtypes.h X07440/441/442
(original51/113/118,each+1line) are line anchors. Original physical branch
extents restored with existing error bodies retained; selected macros and
every nonexcluded byte unchanged. Respectively1/1->0/0 and3/3->0/0;
1 and4 excluded arms remain. Local format-only changes await batch delivery.

The global scanner precedence trial was withdrawn: it also changed counts
in mouse_io.c, ntcftxt.h, ntstubs.c, profile.c and queue.c without source
changes; those alternate mappings are not adopted without per-file proof.
The production scanner is unchanged. smbgtpt.h's original scanner now also
reports0/0 after original physical extents restore unambiguous anchors.
Its3 false historical deletions remain individually proven corrections.
Experimental global output under build/t485-s26/scanner-corrected is not
the current census. Final census uses prior unchanged measurements plus the
four final files, verifies all3100source hashes, and is saved under
build/t485-s26/xactsrv-header/current-census-files.json.

24/99files,121/881historical rows plus4replacement points reviewed:
60delivered restorations,22local format restorations,40pending decisions,
3measurement corrections,760unreviewed. Non-mvdm281files,171byte-identical,
197nonerror-identical,84different,800points/30038lines.
Source reduction78points/2870lines; separate measurement correction3/12.
No mvdm-host, guest or lib-nxvm code changed.

## File25 and P7

[VDM declarations](vdm-header.md):5/8->2/4; two evidence-backed residuals.
P7 includes files21-25:25points/26lines actual restoration, plus3/12
measurement correction. Cached full build running; targeted delivery only.

## P7 final verification

[P7 receipt](p7-result.json): cached full build, dual26 publication, Enum84,
real DOS redirector and DOS/WOW LFN passed.25restorations now verified;
85total verified,42pending decisions,3measurement corrections,755unreviewed.
Actual source reduction81/2874 is separate from measurement correction3/12.

## File26: netdebug.h

X07448-X07463 add one line anchor each at original121/129/135/192/199/206/
227/234/241/286/296/323/332/340/354/358. Restore original excluded-arm
physical extents, retaining all13 error arms; remove16 redundant anchors.
Every nonexcluded byte and original line matches XP;16points/16lines->0/0.
Effective assertions/macros/declarations unchanged. Format-only batch work.
Evidence: build/t485-s26/xactsrv-header/netdebug-before and netdebug-after.
26/99files,142/881historical rows plus4replacement points:85restorations
delivered,16local awaiting verification,42pending decisions,3measurement
corrections,739unreviewed. Current781points/30018lines across83different
non-mvdm files; source reduction97points/2890lines, separate correction3/12.
P7 delivered7144d9473; no main integration or Full this batch.

## Files27-30: original line extents

| File | Point IDs | Original anchor lines | Before -> after points/lines | Error arms |
| --- | --- | --- | --- | --- |
| netlib.h | X07464-X07466 | 111,185,190 | 3/3 -> 0/0 | 5 |
| dlcio.h | X07467-X07468 | 473,735 | 2/2 -> 0/0 | 2 |
| rap.h | X07469 | 147 | 1/1 -> 0/0 | 1 |
| pif.h | X07470-X07474 | 494,500,812,884,968 | 5/5 -> 0/0 | 7 |

Every row adds only line anchors after excluded branches. Restore original
physical extents with blanks while retaining the existing error directives;
remove anchors. Selected declarations, macros and PIF layouts remain byte
exact to XP. No unsupported branch is enabled. Before/after files, exclusion
maps and byte proof are under build/t485-s26/xactsrv-header/<stem>-before/-after.
Together with file26,27points/27lines local restoration awaits batch checks.
No Full at file30 under the owner's revised cadence.
30/99files,153/881historical rows plus4replacements reviewed:85delivered,
27local pending verification,42pending decisions,3measurement corrections,
728unreviewed. Current non-mvdm281files,171byte-identical,202nonerror-identical,
79different,770points/30007lines. Actual source reduction108points/2901lines;
separate measurement correction3points/12lines. All3100 source hashes checked.

## File31: terminal-services host query

[X07475 evidence and actual compilation](tsappcmp-header.md). Keep one
host API query pending decision; restore downstream logical line130.
1point/8lines ->1point/9lines, diagnostic-only +1line under standing approval.
31/99files;154/881historical rows plus4replacements reviewed.85restored
and delivered,27local format restorations,43pending decisions,3measurement
corrections,727unreviewed. Current770points/30008lines; actual source
reduction108points/2900lines, separate measurement correction3/12.
No behavior change and no premature Full; accumulated batch remains pending.

## File32: native APPHELP header contract

[X07476-X07477 provider evidence](shimdb-header.md):72byte output and eight
parameters proved independently; layout assertions and final product caller
compile0. Retain both pending decision; only two diagnostic line anchors added.
2points/6lines ->2points/8lines. No semantic change.32/99files;
156/881historical rows plus4replacements;85delivered restorations,27local,
45pending decisions,3measurement corrections,725unreviewed. Current non-mvdm
770points/30010lines. Actual source reduction108points/2898lines;
separate measurement correction3/12. Accumulated batch pending.

## File33: wowuserp.h original restoration / P8 admission

X07478(original55): PFNINITDLGCB and PFNWOWSETFAKEDIALOGCLASS have no
production or test users. X07479(original281): WNDPROC_WOW/WNDPROC_MASK/
WND_CNT_WOWDWORDS have no production expression uses; comment mentions and
an isolated fixture's own definition do not justify these added declarations.
Restore the complete raw XP header, including the original two-bit procedure
encoding macros. No new shim or provider; no #error branches. Original byte
identity also restores all logical lines.2points/7lines ->0/0.

33/99files;158/881historical rows plus4replacements reviewed.85delivered,
29local restorations,45pending decisions,3measurement corrections,723unreviewed.
Current non-mvdm281files,172byte-identical,203nonerror-identical,78different,
768points/30003lines. Actual cumulative reduction110points/2905lines, separate
measurement correction3/12. Non-guest1354files,814byte-identical,1102nonerror
identical,252different,2137points/36428lines. All3100source hashes checked.

P8 completes files26-33 together: original line extents in five headers,
diagnostic-line corrections in two necessary ABI adaptations, and removal of
unused added WOW declarations. Actual batch reduction29points/31lines.
No original guest,lib-nxvm or host mirror changes. Cached full build ->
independent dual publication -> targeted Enum84, real DOS redirector and
DOS/WOW LFN -> branch commit/push. Full only after all99files.

## P8 final verification

[P8 receipt](p8-result.json): cached full build,dual26 publication,Enum84,
real DOS redirector and DOS/WOW LFN pass.29restorations now delivered in
the independent branch;114total verified,45pending decisions,3measurement
corrections,723unreviewed.33/99initial files audited. Actual cumulative source
reduction110points/2905lines; measurement correction3/12 remains separate.

## Files34-35: winddi.h and align.h

X07480/481 (winddi.h original3857/3896) are two redundant line anchors after
shortened excluded FLOATOBJ implementation. Restore original physical extents,
retain the one error arm and exact conditional framework.2points/2lines->0/0.
X07482 (align.h original147) similarly restores the excluded AMD64 arm extent,
retaining both the exclusion and original unknown-architecture error.1/1->0/0.
Each file has one mapped exclusion; all nonerror bytes are original. Source
proof and before/after measurements:build/t485-s26/xactsrv-header/<stem>-after.
Format-only changes accumulate for the next complete substantive file.

35/99files,161/881historical rows plus4replacements reviewed;114delivered,
3local restorations,45pending decisions,3measurement corrections,720unreviewed.
Current non-mvdm281files,172byte-identical,205nonerror-identical,76different,
765points/30000lines. Actual cumulative reduction113points/2908lines;
separate measurement correction3/12. All3100source hashes verified.
Non-guest1354files,814byte-identical,1104nonerror-identical,250different,
2134points/36425lines. P8 delivered84be6ea7c; no main integration.

## File36: nt.h

[Point evidence](nt-header.md).14points/40lines ->10points/34lines.
Restore original ntkeapi header and inclusion; remove two B duplicate types.
Original end comment and two redundant line anchors restored. Two error arms
preserved;44 original logical-line checks pass. Three actual production
compile controls pass; final cached build/publication/targeted tests pending.
36/99files;175/881historical rows plus4replacement points reviewed;
114delivered restorations,7local,55pending decisions,3measurement corrections,
706unreviewed. Non-mvdm282files,173byte-identical,206nonerror-identical,
76different,761points/29994lines. Actual cumulative reduction117points/2914lines;
measurement correction3/12 separate. Non-guest1355files,815byte-identical,
1105nonerror-identical,250different,2130points/36419lines.3101hashes checked.

## P9 final verification

[P9 receipt](p9-result.json): cached full build, independent dual26 publication,
x86/x64 capture and native layout, Enum84, real DOS redirector and DOS/WOW
LFN pass.36/99 files,175/881 original rows plus4 replacements reviewed;
121restorations verified,0local,55pending,3measurement corrections,706unreviewed.
Batch reduced7points/9lines; cumulative117/2914 plus measurement3/12.
No Full or main integration. Branch commit/push follows.

## File37: nt_vdd.h

[Original ABI and compile evidence](nt-vdd-header.md).2points/4lines unchanged;
X07497/498 pending decisions. No code/publication change.37/99files,177/881
original rows plus4 replacements reviewed:121delivered restorations,0local,
57pending,3measurement corrections,704unreviewed. Current non-mvdm761/29994;
cumulative source reduction117/2914, separate measurement3/12.
P9 delivered ef9f0d7bb, cached build/dual26/targeted pass; no Full.

## File38: ntexapi.h

[Ordered evidence](ntexapi-header.md).20/302 ->13/260, reduction7points/42lines.
Three declarations and four redundant line anchors fully restored; three
function deletions reduced to import markers. B duplicate event declarations
removed. Three exclusions preserved;906line mappings pass. Final batch pending.
38/99files,197/881historical rows plus4replacements reviewed;121delivered,
7local restorations,70pending decisions,3measurement corrections,684unreviewed.
Non-mvdm282files,173byte-identical,206nonerror-identical,76different,754/29952.
Cumulative source reduction124/2956; measurement3/12 separate. Non-guest
1355files,815byte-identical,1105nonerror-identical,250different,2123/36377.
All3101source hashes checked. P10 small five-step pending; no Full.

### File38 final-build correction

P10 first build fails DEM SDK SYSTEM_INTERRUPT_INFORMATION duplication.
X07512 trial restored state withdrawn; retained8/1 with concrete build evidence.
File14/269; batch reduction6/33.38/99files,197/881original rows plus4replacements:
121delivered,6local,71pending,3measurement corrections,684unreviewed.
Non-mvdm755/29961; cumulative actual123/2947 plus measurement3/12.
Non-guest2124/36386; file populations unchanged.900logical-line checks pass.
No failed build publication. Corrected cached build pending.

## P10 final verification

[P10 receipt](p10-result.json): cached full build, independent dual26 publication,
x86/x64 capture and native layout, Enum84, real DOS redirector and DOS/WOW
LFN pass.38/99 files,197/881 original rows plus4 replacements reviewed;
127restorations verified,0local,71pending,3measurement corrections,684unreviewed.
Batch reduced6points/33lines; cumulative123/2947 plus measurement3/12.
No Full or main integration. Branch commit/push follows.

## File39: ntlpcapi.h

X07519/520/521 original50/55/139 each insert one redundant line anchor.
Restore excluded physical extents, preserve both USE_LPC6432 error arms
and original conditional framework.3points/3lines ->0/0; nonerror bytes exact.
Proof:build/t485-s26/xactsrv-header/ntlpcapi-before and ntlpcapi-after.
Format-only work accumulates.39/99files,200/881original rows plus4replacements:
127delivered,3local,71pending,3measurement corrections,681unreviewed.
Non-mvdm282files,173byte-identical,207nonerror-identical,75different,752/29958.
Cumulative actual126/2950; separate measurement3/12. Non-guest1355files,
815byte-identical,1106nonerror-identical,249different,2121/36383.
All3101source hashes checked. P10 delivered68358813f; no Full or main merge.

## File40: ntpsapi.h

[Evidence](ntpsapi-header.md).32/280 ->30/248:2points/32lines reduced.
Two whole points restored;four declarations narrowed;30residuals pending.
40/99files;232/881original rows plus4replacements;127delivered,5local,
101pending,3measurement corrections,649unreviewed. Non-mvdm750/29926;
cumulative actual reduction128/2982. Non-guest2119/36351.
Final P11 small five pending; no Full.

## P11 final verification

[P11 receipt](p11-result.json): cached full build, independent dual26 publication,
x86/x64 capture/layout, Enum84, real DOS redirector and DOS/WOW LFN pass.
40/99files;232/881original rows plus4replacements;132restored verified,0local,
101pending,3measurement corrections,649unreviewed. Batch reduction5/35;
cumulative actual128/2982. No Full or main integration.

## File41: ntregapi.h

[Evidence](ntregapi-header.md).6/20 unchanged; six SDK conflicts proven by
real production compile controls. No source change or restoration.
41/99files;238/881original rows plus4replacement points;132delivered,0local,
107pending,3measurement corrections,643unreviewed. Non-mvdm750/29926,
cumulative reduction128/2982 unchanged. P11 delivered efad855195; no Full.

## File42: ntrtl.h

[Evidence](ntrtl-header.md).21/159 ->13/132, reduction8points/27lines.
42/99files;259/881original points plus4replacements;132delivered,8local,
120pending,3measurement corrections,622unreviewed. Non-mvdm742/29899;
cumulative actual136/3009. Non-guest2111/36324. P12 small five pending.

## P12 final verification

[P12 receipt](p12-result.json): cached full build, independent dual26,
x86/x64 capture/layout, Enum84, real DOS redirector and DOS/WOW LFN pass.
42/99files;259/881original points plus4replacements;140restored verified,0local,
120pending,3measurement corrections,622unreviewed. Batch reduction8/27;
cumulative actual136/3009. No Full or main integration.

## File43: nturtl.h

[Evidence](nturtl-header.md).8/99 unchanged; eight SDK conflicts proven by
real production compile controls. No source change or restoration.
43/99files;267/881original rows plus4replacement points;140delivered,0local,
128pending,3measurement corrections,614unreviewed. Non-mvdm742/29899,
cumulative reduction136/3009 unchanged. P12 delivered ba698041ac; no Full.

## File44: vddsvc.h

[Evidence](vddsvc-header.md).16/28 ->10/22, reduction6points/6lines, format-only.
44/99files;283/881original rows plus4replacements;140delivered,6local,
138pending,3measurement corrections,598unreviewed. Non-mvdm736/29893;
cumulative actual142/3015. Non-guest2105/36318. Next batch pending.

## File45: vdmdbg.h

X07605/606 original230/231: redundant line anchors restored through original
excluded physical extent. One error arm retained; nonerror bytes exact.
2/2 ->0/0. Evidence:build/t485-s26/xactsrv-header/vdmdbg-after.
45/99files;285/881original rows plus4replacements;140delivered,8local,138pending,
3measurement corrections,596unreviewed. Non-mvdm282files,173byte-identical,
208nonerror-identical,74different,734/29891. Cumulative actual144/3017.
Non-guest1355files,815byte-identical,1107nonerror-identical,248different,2103/36316.
Format-only batch pending; no Full or main integration.

## File46: btnctl.c

[Evidence](btnctl.md).15/73 ->13/69; X07620/621 restored locally, thirteen residual decisions.
46/99files;300/881original rows plus4replacements;140delivered,10local,151pending,
3measurement corrections,581unreviewed. Non-mvdm732/29887; cumulative actual146/3021.
Non-guest2101/36312. Final combined-code small five pending; no Full.

## P13 final verification

[P13 receipt](p13-result.json): cached full build, independent dual26,
x86/x64 capture/layout, native control boundaries and real Win16 controls pass.
46/99files;300/881original points plus4replacements;150restored verified,0local,
151pending,3measurement corrections,581unreviewed. Batch reduction10/12;
cumulative actual146/3021. No Full or main integration.

## File47: classc.c

X07622 initial original12 -332/+1, remaining original86 -258/+1:
restore complete original declarations/tables; nonerror1/333 ->1/259.
Whole-file recovery was tried but fails final linking on three private USER
providers, including explicit REF/LTCG controls. The earlier0/0 local candidate
is withdrawn, not counted as a restored/delivered point.
Independent C compilation replaces inclusion into the F registration unit.
Two original client/kernel table symbols are distinguished in compile definitions;
existing USER precomp and atom lookup are reused. No algorithm is copied.
47/99files;301/881original rows plus4replacements;150delivered restorations,
0whole local restorations,152pending,3measurement corrections,580unreviewed.
At P14: non-mvdm732/29813; cumulative actual146/3095; verification below.
[File evidence](classc.md). No Full or main integration.

## P14 final verification

[P14 receipt](p14-result.json): cached full build, independent dual26,
x86/x64 capture/layout, four native class contracts and real Win16 controls pass.
47/99files;301/881original points plus4replacements;150restored verified,0local,
152pending,3measurement corrections,580unreviewed. Batch reduction0/74;
cumulative actual146/3095. No Full or main integration.

## File48: cldib.c

X07623 original10 -1/+1: restore original precomp.h spelling through the
same wow_bitmap_native.h provider, selected by a one-line per-unit assembly
header. Whole source matches pinned XP bytes:1point2lines ->0/0.
No algorithm, calling convention, memory operation or error branch changes.
48/99files;302/881original rows plus4replacements;150restored delivered,
1local restoration,152pending,3measurement corrections,579unreviewed.
At P15: non-mvdm731/29811; cumulative actual147/3097; verification below.

## P15 final verification

[P15 receipt](p15-result.json): cached full build, independent dual26,
bitmap success/failure and registration surface tests pass.
48/99files;302/881original points plus4replacements;151restored verified,0local,
152pending,3measurement corrections,579unreviewed. Batch reduction1/2;
cumulative actual147/3097. No Full or main integration.

## File49: clglobal.c

[Per-point evidence](clglobal.md). Nonerror8/170 ->5/161, reduction3/9.
49/99 files;310/881original rows plus4replacement points.151restored delivered,
3local,157pending,3measurement corrections,571unreviewed.
Cumulative actual150/3106; non-mvdm728/29802. P16 delivery pending.

## P16 final verification

[P16 receipt](p16-result.json): cached full build, independent dual26, native
lifecycle/class and real Win16 controls pass.49/99files;310/881original rows
plus4replacements;154restored verified,0local,157pending,3measurement
corrections,571unreviewed. Batch reduction3/9; cumulative actual150/3106.
Non-mvdm728/29802. No Full or main integration.

## File50: clmenu.c

[Per-point evidence](clmenu.md): nonerror3/49 ->1/36; reduction2/13.
50/99files;313/881original rows plus4replacements;154restored delivered,
2local,158pending,3measurement corrections,568unreviewed.
Cumulative actual152/3119; non-mvdm726/29789. P17 pending.

## P17 final verification

[P17 receipt](p17-result.json): cached full build, independent dual26, native
menu resource/cleanup and real Win16 controls pass.50/99files;313/881original
rows plus4replacements;156restored verified,0local,158pending,3measurement
corrections,568unreviewed. Batch reduction2/13; cumulative actual152/3119.
Non-mvdm726/29789. No Full or main integration.

## File51 in progress

[clmsg checkpoint](clmsg-progress.md): first3/15 points locally restored;
12points1989lines remain in file.50complete files, file51in progress;
316/881original points reviewed plus4replacements;156restored delivered,
3local,158pending,3measurement corrections,565unreviewed.
Delivered reduction152/3119; including local155/3127. Non-mvdm723/29781.
No full batch build until file51 is complete.

## File51 second checkpoint

Original CopyMsgMask and DefaultOWP restored as complete units, plus the three
IME local declarations. X07639 partially restored; its residuals now map to
X07639/X08294/X08295. File15/1997 ->13/1946: net reduction2/51, not3/8.
50files complete; file51 reviewed6/15;319original rows plus6replacements;
156restored delivered,4local,162pending,3measurement corrections,562unreviewed.
Delivered reduction152/3119; including local154/3170. Non-mvdm724/29738.
Only single-unit/control links performed; no partial-file batch build.

File51 checkpoint refinement: also restore original inactive LAME_BUTTON
code780-811 adjacent to CopyMsgMask, no new diff point. Current13/1914;
file net reduction2/83. All6existing error arms retained. Counts unchanged;
including local cumulative154/3202; non-mvdm724/29706. Unit compile passes.

## X07641 and X07642: original line anchors

Both points retain one added line and are pending owner disposition. Removing
the first anchor maps original statement1310 to1307; removing the second maps
original1350 to1330. The retained directives restore exact original logical
positions after the unchanged DBG and LAME_BUTTON error-excluded arms. Padding
with blank lines would enlarge the mirror difference. No production change.
Evidence: build/t485-s26/clmsg/audit-anchors.py and anchor-evidence.json.
Current file13points1914lines, reduction2/83; reviewed8/15, seven remain.
50/99files complete;321/881original points plus6replacement points reviewed;
156whole restored delivered,4local,0approved,164pending,3measurement corrections,
560unreviewed. Non-mvdm724/29706; total non-guest2093/36131. Cumulative source
reduction including local154/3202. Whole-file delivery remains pending.

## X07643: synchronous destruction during WM_MOVE

Keep1point/2lines pending owner decision. The native SendMessage boundary can
reenter terminal cleanup; wow_window_words_terminal marks the retained state
destroyed. wow_user_borrow_client_state deliberately accepts a previously
borrowed exact allocation after retirement. Thus a later borrow is not a
live-window guard. The original following GetClientRect/WM_SIZE path otherwise
continues after WM_MOVE has retired this window.

Existing wow_default_original_fixture has explicit boundary doubles and marks
the WND destroyed during WM_MOVE. Compile/link/run controls use the same six
fixture objects, substituting only current clmsg versus removal of this guard.
Current exits0/failures0; restoration exits1/failures2 (lines31,94). This proves
the finite reentrant contract, not real USER/guest acceptance. Command/process
and logs: build/t485-s26/clmsg/guard-control*, guard-current*, guard-original*.
Product source is unchanged at this point. The test's original_default compile
profile now also receives PROTOS_ONLY, matching the product-unit setting restored
earlier in this file; no duplicate source conditional is added.

File reviewed9/15; remaining6. Current13points1914lines, reduction2/83.
50/99files complete;322/881original rows plus6replacement points;156whole
restored delivered,4local,0approved,165pending,3measurement corrections,
559unreviewed. Non-mvdm724/29706; non-guest2093/36131; cumulative source
reduction including local154/3202. Batch delivery still awaits the whole file.

## X07644 disposition: restore original

Restore the exact original LoadIconW(KHANDLE_TO_HANDLE(pwnd->hModule),
MAKEINTRESOURCE(1)) call. The prior substitution was defended using a packed
module limitation, but no concrete evidence established that delegating to
native DefWindowProc supplied that missing resource-1 capability. Do not retain
a difference merely because the original private loader is unavailable.

Native control with representative packed module12341234 returns NULL/error1812,
no exception. A separate invisible native window also returns NULL for both
native default and direct resource1 lookup; this limited result is not proof of
all icon behavior. Original loader analysis identifies the missing private
LoadIcoCur/cache/resource route, while existing registered resource helpers and
WU32LoadCursor are not a complete LoadIconW substitute. No new loader, parser,
cache or shim was introduced. Packed guest resource1 fallback is NOT claimed
verified by this restoration; the earlier N022 capability limitation remains.

The old fixture asserted a synthetic71 from the substituted provider. It now
expects the actual no-resource result0 after the unchanged XP compatibility
gates, with no additional native default call. Final fixture/guest tests await
completion of the entire file. Current production-profile single-unit compile
passes. Evidence: icon-boundary.c, icon-run-attempt1.log, icon-run.log,
icon-process*.json, icon-restored.log/exit, measure-icon in build/t485-s26/clmsg.

File15/1997 ->12/1912: reduction3/85, reviewed10/15. Completed files50/99;
323/881original rows plus6replacement points;156whole restored delivered,
5local whole restored,0approved,165pending,3measurement corrections,
558unreviewed. Non-mvdm723/29704; non-guest2092/36129. Delivered source reduction
152/3119, including local155/3204; separate measurement correction3/12.
All6excluded error arms remain; original call restores its own logical line.
No partial-file full build or publication.

## X07645 partial restoration checkpoint

Full original1763-2132 candidate fails the actual product compile. Errors include
support TEB lacking Win32ClientInfo and finite context lacking bKeyboardPref,
PUSIFlags and bLastRITWasKeyboard; some other errors are missing declarations,
which alone do not justify omission. Continue whole-unit/call-chain review.
Do not treat the first compile failure as a disposition for the entire region.

Restore the independent original WM_QUERYUISTATE branch2128-2132 (5lines).
It uses existing WND flag definitions and compiles unchanged. Existing outer
invoke_default routing still sends UI-state messages to native USER; retaining
this original branch does not introduce another state owner. No new provider,
guard or flag was added. Remaining omitted region stays one point; X07645 is
not fully reviewed, not wholly restored, and not newly pending a decision.

Evidence under build/t485-s26/clmsg: ime-full.log/exit (failure),
query-ui.log/exit (success), query-ui-range.json and measure-query-ui.
File12points1907lines, net reduction3/90. Non-mvdm723/29699,
non-guest2092/36124; cumulative source reduction including local155/3209.
Counts unchanged:50/99files complete;323/881original rows plus6replacements,
156whole delivered,5local whole restored,0approved,165pending,3measurement
corrections,558unreviewed. Current file10/15reviewed; X07645 ongoing.
All6error arms unchanged; query branch logical line2128 explicitly restored.
Whole-file build/publication/tests remain pending.

## X07645 completed review: independent branches restored

Restored original IME_CHAR1763-1787(25lines), IME_SELECT2044-2047(4),
IME_COMPOSITIONFULL2048-2062(15), QUERYUISTATE2128-2132(5). Total49original lines.
Existing wow_char_conversion_abi/OpenNtUserThreadCodePage supplies current-layout
code page; existing wow_edit_client_info supplies bound-task version. Headers
expose those existing contracts and SDK ime.h supplies legacy public constants.
No algorithm, private thread overlay or state owner added. The first char control
failed because original user.h overwrote the macro; explicit post-header binding
now matches the existing other control compile profile and succeeds.

Residual1788-2043(256removed+1anchor) couples composition/result forwarding to
default-IME selection, CLIENTINFO::dwTIFlags/TIF_DISABLEIME, private IMEWND.pimeui,
IMEUI.hIMC and parent/thread identity. Public ImmGetContext/CompositionString
already exist and are NOT the justification for this deletion. Native USER/IMM
owns these private windows and activation state; retained original WND views
cannot be interpreted as their IMEWND allocation. Recreating that state or using
a raw native HWND cast is not an ABI adapter. Original ImeWndProcWorker and
private validation dependencies have no selected runtime implementation.

Residual2063-2127(65removed+1anchor) reads original SERVERINFO keyboard preference,
PUSI flags and last-RIT-input state, then changes child/parent UI policy. Existing
invoke_default delegates UI state to native USER; the finite context does not
own the host RIT state. Missing constants alone are not the boundary evidence.
The four restored independent branches remain retained source even where the
outer native owner currently handles their messages.

X07645 remains partial; residuals X07645/X08296 total2points323lines versus
initial1point371lines (+1point,-48lines). Entire file15/1997 ->13/1864 (-2/-133).
All6error arms unchanged; anchors2044/2128 preserve restored original positions.
Current-file compile succeeds and replacing only its object in238product objects
links successfully (ime-fullnotice-link.exit0); no full batch/guest test claimed.
The finite default fixture now aborts unexpected task-version requests rather
than fabricating a task. Final tests will use completed-file source identity.

50/99files complete; file51 reviewed11/15;324/881original rows plus7replacement
points;156whole restored delivered,5local,0approved,167pending,3measurement
corrections,557unreviewed. Non-mvdm724/29656; nonguest2093/36081.
Delivered source reduction152/3119, including local154/3252.
Evidence build/t485-s26/clmsg/ime-full*, ime-select*, ime-char*,
ime-fullnotice*, measure-ime-final; prior failed control preserved.

## Final four points: source review complete, delivery pending

X07646 restores original MenuWindowProcA/W and comment,33lines. Remaining
CallWindowProc body2143-2226 is84removed+1anchor. The declaration-complete
control compiles, but real product link reports duplicate CallWindowProcW
against USER32 and absent HMValidateHandleNoRip, ValidateHwnd and
UserCallWinProcCheckWow. Native CPD/activation contexts remain owned by USER;
the current previous-procedure path preserves native handle and guest callback
identity. A missing prototype alone is not the retention evidence.

X07647 restores the original GetCPD comment and removes the test-only selection
frame. Remaining291removed+1anchor comprises native dispatch/queue operations,
using CLIENTINFO, PTI, activation contexts and thread-state selectors. Existing
finite foreground-thread binding is not a provider for the other selectors.
GetCPD itself now compiles unconditionally with its existing B native provider.
X07648 is fully restored locally. Existing control_slice generates the exact
GetCPD test projection from current mirror text; no maintained duplicate or
new product state. The attempted whole-object test link failed and its extra
/Gy setting was withdrawn. Final native fixture verification remains pending.

X07649 preserves the original GENERIC_INPUT logical line after the unchanged
BUILD_WOW6432 error exclusion; final-anchor.json proves the mapping changes
if removed. All six error arms remain. X07638 also loses its test-only opening
frame. No new runtime algorithm or outward provider has been introduced.

Final local file15points/1997lines ->12points/1817lines: reduction3points/180lines.
51/99files source-reviewed,328/881original rows plus7replacement points;
156whole restored delivered,6local awaiting final verification,0approved,
170pending,3measurement corrections,553unreviewed. File51 not delivered yet.
Non-mvdm723points/29609lines; nonguest2092/36034. Cumulative actual reduction
155points/3299lines including local; delivered remains152/3119.

## P18 final delivery evidence

[Receipt](p18-result.json): cached full build, independent dual publication
(13images,26hash checks), native control cohort and real Win16 guest controls
passed against this final code/package. File clmsg15/1997 ->12/1817, reduction
3points/180lines. Six whole restorations verified; partial restorations remain
in their residual decisions. 51/99files;328/881original rows plus7replacements;
162restored verified,0local,0approved,170pending,3measurement corrections,
553unreviewed. Non-mvdm723/29609; cumulative actual reduction155/3299.
All3101source identities checked. No Full or main integration.

## File52 clres first three points

[Evidence](clres-progress.md):25/3061 ->21/3048; three whole local restorations,
one additional coalesced current block.331/881original rows plus7replacements;
162verified,3local,170pending,3corrections,550unreviewed.51/99files complete.
Non-mvdm719/29596; cumulative actual159/3312 including local. Unit controls
pass in all three current contexts; whole-file completion/delivery pending.

## DC, resource helpers and one-object composition

X07653 restores the exact GETINITDC/RELEASEINITDC definitions. Original
clglobal provides gfSystemInitialized (zero initialized; no selected setter).
The original false arm creates/deletes its display DC; the true arm borrows
and releases the screen DC. Existing NtUserGetDC public API binding supplies
GetDC, not a new DC owner. Removed B replacement macros. The native bitmap
fixture explicitly exercises both states; bitmap dimensions, nested/parallel
loads, GDI counts0->0 and failure cleanup all pass. Product state is unchanged;
fixture state is local test input. Three unit configurations compile.

X07654-X07656 restore SplFindResource/SplFreeResource and their original
comments. No selected host call site was found; retained original callback
table/globals satisfy real product linking. No new runtime route is enabled;
this is not proof that the legacy resource table now has newly wired callbacks.
The first restore experiment omitted a closing brace; helpers2 corrects that
range and compiles. Both split and merged actual product object links pass;
an earlier link setup selected a Ninja dependency label, corrected to .obj.

The single-unit composition compiles and links both retained resource and
dialog algorithms together. Existing finite bitmap provider is composed after
the dialog type environment; gpsi references in this file are confined to bitmap
functions. Remove the duplicate object and all resource/dialog selection frames,
including coupled EOF X07674. There is no second state or new runtime provider.
The bitmap unit test cannot link unused dialog dependencies just with /Gy;
that experiment was withdrawn. Existing ntvdm_source_projection now selects
the exact current bitmap prefix/body, tracks source changes and hashes, and
the unchanged production algorithms pass the fixture. This does not copy an
independently maintained algorithm or reintroduce product selection guards.

Final first192original lines are byte-exact. The extra join blank and redundant
line80 anchor are gone. All four original error arms remain. The temporary
scanner's ordinal-only DBG pairing became wrong after profile removal; exact
logical anchors now take precedence and match original1904-1919,3160,
4362-4364,4659-4672. The erroneous candidate measurement was never entered
in the ledger; no new measurement correction or restoration credit is claimed.

File25points/3061lines ->16points/3000lines: reduction9points/61lines.
Eight original points restored locally (first7 and coupled X07674); the
additional current-block reduction coalesces unreviewed X07660/X07661.
51/99files complete; file52 reviewed8/25;336/881original rows plus7replacement
points reviewed.162whole delivered,8local,0approved,170pending,3measurement
corrections,545unreviewed. Non-mvdm714/29548; nonguest2083/35973.
Delivered reduction155/3299; including local164/3360. No full batch build,
publication or guest acceptance yet: seventeen historical points remain here.
Evidence build/t485-s26/clres/dc-*, *helpers2*, *final2-link*,
unified2-final-link*, unified-fixture2*, prefix-measure.

## P19 final delivery evidence

[Receipt](p19-result.json): cached full build, independent dual publication
(13images,26hash checks), bitmap/resource callers,40native controls and real
Win16 controls passed. Initial old-icon test expected height16; original
conversion correctly doubles it to32 for mask/image. Corrected test only;
input bits pointer assertion had already passed. Separately, restored public lookup
wrappers caused WOWEXEC access violation; same-environment P18 passed. Withdrew
those wrappers and rebuilt/republished the final package before all final tests.
clres25/3061 ->19/2274: minus6points/787lines. Ten whole restorations verified;
partial restorations remain in21decision rows for19current blocks. Four error
arms retained; anchors checked. Source52/99files,353/881initial rows plus13
replacement points;172whole restored verified,0local,0approved,191pending,
3measurement corrections,528unreviewed. Non-mvdm717/28822; cumulative actual
reduction161points/4086lines. All3101source identities checked. No Full or main
integration. Commit/push recorded by branch history.

[Combo logical-line audit](combo-review.md).

[Combo initialization owner audit](comboini-review.md).

## P20 delivery and pause

[Receipt](p20-result.json): cached full build, independent dual13images/26hash
publication,40native controls, actual window-borrow combo-info lifecycle and
real Win16 control phases0-8/exit0 passed. Source hashes checked for all3101
mirror inputs. combo6/6 ->3/3; comboini1/29 ->0/0 byte-exact XP. Batch minus
4points/32lines, cumulative actual minus165points/4118lines. No original
algorithm changed; autonomous provider moved intact to its existing F owner.
54/99files;360/881original rows plus13replacement points;176whole restorations
verified,0local,0approved,194pending,3measurement corrections,521unreviewed.
Current non-mvdm713/28790:175byte-exact,35only-error,72differing of282.
Non-guest1355:817byte-exact,1109nonerror-identical,246differing,2082/35215.
Owner requests pause immediately after this small five-step delivery. No next
file started, no Full, no main/S25 integration or shared publication.

## P21 baseline overlay

[Main baseline integration](p21-main-baseline.md) preserves both histories,
S26 audit progress, and main's committed S25 repairs. Main uncommitted changes
remain excluded. The audit stays paused at54/99 pending further instruction.

P21 [delivery receipt](p21-result.json) records cached build, independent dual
publication and targeted acceptance on the merged baseline.

- P34/file80: [winmgrc complete-unit review](winmgrc-review.md); source8/1798; [P34 receipt](p34-result.json), delivered80/99; cumulative297points/4844lines reduction.

- P35/file81: [user.h original single inclusion](user-header-review.md);18/65 ->0/0; [P35 receipt](p35-result.json), delivered81/99; cumulative315points/4909lines reduction.

- P36/file82: [kernel class review](class-kernel-review.md);13/1488 ->12/1487; [P36 receipt](p36-result.json), delivered82/99; cumulative316points/4910lines reduction.

P37 file83 [kernel cleanup review](cleanup-kernel-review.md):14/107 ->13/98; [P37 receipt](p37-result.json), delivered83/99; cumulative317points/4919lines reduction.

P38 file84 [exitwin review](exitwin-review.md):5/546 unchanged; six omitted shutdown units individually reviewed; documentation delivered in P38.

[File85 kernel getset review](getset-kernel-review.md):20/927 ->10/767; source reviewed85/99, delivered in P38.

[P38 receipt](p38-result.json): files84/85 delivered,85/99 total; cumulative327points/5079lines actual reduction.

[P39 profile review](profile-review.md): file86 delivered;11/781 to9/775; [P39 receipt](p39-result.json), cumulative329points/5085lines actual reduction.

[P40 queue review](queue-review.md): file87 delivered;23/6344 to18/6168; [P40 receipt](p40-result.json), cumulative334points/5261lines actual reduction.

[P41 server review](server-review.md): file88 delivered;17/2556 to14/2298; [P41 receipt](p41-result.json), cumulative337points/5519lines actual reduction.

[P42 taskman review](taskman-review.md): file89 delivered,17/63 to14/43; [P42 receipt](p42-result.json). Cumulative340points/5539lines actual reduction.

[P43 userk review](userk-review.md): file90 delivered,105/299 to40/234; [P43 receipt](p43-result.json), cumulative405points/5604lines reduced.

[P44 receipt](p44-result.json): files91/92 [chartran](chartran-review.md) and [draw](draw-review.md) delivered;92/99 total. Cumulative418points/6054lines reduced.

[P45 receipt](p45-result.json): files93-97 delivered;97/99. [drawtext-rtl-review.md](drawtext-rtl-review.md), [help-rtl-review.md](help-rtl-review.md), [text-rtl-review.md](text-rtl-review.md), [userrtl-review.md](userrtl-review.md), [winmgr-review.md](winmgr-review.md). Cumulative440points/6083lines reduced.

[P46 receipt](p46-result.json): file98 delivered;98/99. [wow-rtl-review.md](wow-rtl-review.md). Cumulative443points/6258lines reduced.

File99 [exports review](exports-review.md): source review complete; P47 final delivery complete.

[Closure readiness](closure-readiness.md) separates completed source review from final verification and owner disposition.

[P47 final receipt](p47-result.json): all99 files delivered; final Full passed; the435live residual points are now owner-approved under [closure](closure.md).

## Owner-approved closure

S26 closed on 2026-12-03 after P47 Full33/33 and approval of435points/26637lines.
[Closure](closure.md), [receipt](closure-result.json), and [approved snapshot](approved-residuals.csv) supersede earlier pending-disposition statements.
