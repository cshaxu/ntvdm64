# S23 export-header and callback ABI review

P17 continues DIR order after stack.c: xmem.c, dbgexp.h, demexp.h, doswow.h.
Reference: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw Git objects.
Evidence root: build/t485-s23/p17. Original guest is unchanged.

| Ordered file | Nonerror before | Nonerror after | Disposition |
| --- | --- | --- | --- |
| dpmi32/xmem.c | 5points/5lines | 0/0 | X00293-X00297 restored |
| inc/dbgexp.h | 1/6 | 1/6 | X00298 minimal ABI residual pending |
| inc/demexp.h | 3/13 | 3/13 | X00299-X00301 minimal residuals pending |
| inc/doswow.h | 1/6 | 1/6 | X00302 uses original WOW stdcall, pending |

## Xmem line restoration

XP blob536a0c023ed658d72087cbc2c47f80684998228b. Five DBG branch bodies each
already occupy the original one-line extent with their existing error marker.
Removing five following #line directives restores all other original bytes and
physical line positions. xmem-proof.json verifies original identity, every
nonexcluded byte/line and unchanged error markers. Raw10points/15lines becomes
5/10; excluding those five supported bodies leaves0/0. Allocation/reallocation,
selector release and failure behavior are untouched. Diagnostic drift was not
accepted as a reason to retain the redundant directives.

## DBG exports

XP blob02c47d2df20ecdfa6286aba1b0b042c976f9939f, dbgexp.h:17-19.
Worker debugger-bindings:dbg.obj provides _DBGNotifyNewTask,
_DBGNotifyRemoteThreadAddress and _DBGNotifyDebugged as cdecl. Production WOW
wow32.c/wkman.c compile with /Gz and import these worker exports. Original
unqualified declarations would request decorated stdcall functions and disagree
on stack cleanup. Worker ntvdm.exe.map and WOW32 map provide actual symbols;
CMake-selected compile flags establish the differing defaults. This is an
existing cross-DLL ABI boundary, not merely an adapter's self-dependency.

The three explicit cdecl declarations are the smallest shared contract. Switching
the entire debugger unit to /Gz changes DBGInit/DbgFault/DbgDosAppStart and other
CCPU consumers. Aliasing symbols does not repair caller/callee stack cleanup;
adding wrappers would move and increase complexity. No declaration is suppressed,
no function body changed, no new shim or export introduced. X00298 remains pending.

## DEM exports and original NTIO macro scope

XP blob1cc3e1c370227c4d516dce2b154eaf3052d5f966, demexp.h.
X00300/X00301 declare demFileDelete, demFileFindFirst, demFileFindNext,
demClientErrorEx and demWOWLFNEntry. Actual original-mvdm-dem provider symbols
are cdecl; WOW wdos.c/wkfileio.c/wkman.c call them under /Gz. Explicit cdecl
preserves one ABI rather than adding aliases/wrappers or changing DEM-wide defaults.

X00299 supplies NTIO_409 and NTIO_411 with their original literals before the
header, then maps original line1. Original demmisc.c demLoadDos unconditionally
uses both names in sizeof while the original header declares them only under
FE_SB. This is proved in the pinned original, not introduced by an adapter.
Selected non-FE_SB compilation cannot resolve those names without a binding.
Enabling FE_SB changes locale-dependent guest-media selection and is not an
equivalent macro-only fix. Moving the two original definitions outside the guard
creates two guard-movement blocks/4lines instead of this one block/3lines;
copying filename literals into allocation expressions duplicates the source of
truth. Retain the bounded declarations, not a second filename algorithm.

## DOS/WOW callbacks: restore the original provider ABI

XP doswow.h blob7bb94d59b250246be2a61e407c8f501471ddb841:99-101 defines three
callback types. Actual registration is WOW wkman.c -> demWOWLFNInit -> DEM's
DosWowGetTDBDir/DosWowUpdateTDBDir/DosWowDoDirectHDPopup storage. DEM calls the
first two from directory translation; the third retained callback is not removed
merely because no current invocation was found.

XP WOW providers use their original /Gz default. Existing local code instead
added cdecl to three shared types, four wdos.c declarations/definitions and three
wkman.c extern declarations. P17 makes the shared types WINAPI, restoring all
seven provider-side declarations/definitions verbatim. This does not change the
callback values, structure layout, registration lifetime or function algorithms.

The initial build caught three remaining independent DEM pointer signatures:
demlfn.c:5810-5812 C2440, assigning stdcall types to default cdecl storage.
The minimal repair changes only the three storage declarations at original
2877-2879 to the already existing PDOSWOW types. It adds no casts, callback,
state or duplicated signature. This is new X08219,1point/6lines, under the owner's
standing approval for one point under100lines. It remains a registered residual.
The final build's WOW map proves _DosWowGetTDBDir@8,
_DosWowUpdateTDBDir@8 and _DosWowDoDirectHDPopup@0. Failure and final build logs
are separate; the failed candidate was not published.

| Directly coupled file | Before | After | Meaning |
| --- | --- | --- | --- |
| dos/dem/demlfn.c | 0/0 | 1/6 | Shared ABI storage binding; original remaining file untouched |
| wow32/wdos.c | 8/14 | 4/6 | Restore X06563/X06564/X06565/X06569 |
| wow32/wkman.c | 77/186 | 77/180 | X06688 shrinks8 to2lines; still pending |

Remaining X06688 is demWOWLFNInit's explicit cdecl: the actual DEM provider uses
cdecl and the WOW registration caller uses /Gz. It is not approved merely because
its neighbors were restored. These associated changes do not complete either
WOW file's other DIR-ordered audit points.

No error arm, guest binary, independent function or algorithm changes in this
chain. All affected declarations remain on the same original logical lines.
Net batch -8points/-13lines, not the gross restoration amount. Non-guest1340files,
800byte-identical,824identical-after-exclusions,516different,8100points/45340lines
(deleted32338/added13002). Byte-identical decreases1 because demlfn.c gains the
proved ABI seam; xmem becomes identical only after exclusions. Ordered review
44/429files and302/7321initialpoints; five directly coupled initial points are
also resolved/classified, giving307initialpoints examined and7014remaining.
New X08219 is separate from that initial population. Pending204rows includes
192audit and12audio; approved retention0. Delivery validation remains separate.

## Final delivery verification

Cached full build and 26 dual-publication hashes pass. Final-package DOS/WOW LFN, Win16 shell and native-launch checks pass. The existing independent LFN probe now asserts current-directory capture, change into the created long directory, and exact return to the original directory; both DOS and WOW reruns pass. Initial C2440 and the earlier test coverage gap remain recorded. Final WOW map confirms the three original stdcall exports. No Full rerun is required at file44 after the file40 checkpoint. [Final receipt](s23-p17-result.json).
