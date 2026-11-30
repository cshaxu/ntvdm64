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

## P18 ordered file45: memapi.h

XP blob62b01cac902766108c7f42058c6fcc964f2c36f6. X00303-X00307 are five
explicit cdecl declarations at original lines27,34,64,71,77:5points/10lines,
unchanged. No function or declaration is omitted; no error branch or line
mapping is altered. Current file SHA256 remains
26515fc97789f77e6e1632d3d3c19e810ade63539650de1b7dcbf6056688d546.

Actual final P17 worker map resolves the first four exports to
original-softpc-host-roots:nt_mem.obj and VdmAddDescriptorMapping to
original-mvdm-dpmi32:dpmiselr.obj, all with cdecl symbols. WOW's final map imports
those same five cdecl symbols from ntvdm.exe. Production WOW profiles.cmake
selects /Gz. wkmem.c calls allocate/free; wdib.c calls add/remove/descriptor-map.
Captured evidence: build/t485-s23/p18/memapi-symbols.txt.

Responsibility is original memory allocation and DIB mapping. The unavailable
original assumption is using unqualified declarations across this project's
x86 CCPU cdecl provider and stdcall WOW consumer. Restoring those declarations
alone requests stdcall symbols and stack cleanup against actual cdecl providers.
This is a concrete ABI incompatibility, not evidence inferred from a test shim.

Changing all of nt_mem.c or dpmiselr.c to /Gz also changes their other original
CCPU callers, including nt_mem.h's independent declarations and XMS/EMM use.
Changing WOW defaults changes its callbacks and Windows-facing ABI. Annotating
five provider definitions and all their independent declarations instead moves
and expands the adaptation. Aliasing names alone cannot fix stack cleanup.
The five shared explicit declarations are the bounded minimal seam; no wrapper,
new callback or build-profile exception is introduced. All five remain pending
owner decision, not approved retention. This conclusion does not claim a new
candidate build was run: current source and P17 product are unchanged.

After file45: ordered45/429 and307/7321 initial points; plus five associated
points gives312 examined and7009 unreviewed. Pending197audit+12audio=209;
approved0. Delivered reduction remains115points/374lines. Global non-guest
1340files/800byte-identical/824nonerror-identical/516different,
8100points/45340lines, delta0. Last Full is P16 at file40.

## P18 ordered file46: mvdm.h

X00308:1point/1line restored locally to0/0. XP blob
15d54484c425fb2ae9e23d85f07d087544c05fd1. Both existing error markers remain;
the H2INC excluded body retains its original line extent using blank slots.
All nonexcluded bytes and physical line positions equal XP. This removes the
redundant #line36 without altering selected declarations or behavior.
Proof: build/t485-s23/p18/mvdm-proof.json and census. Pure formatting is accumulated
for the next completed substantive file; product build/publication remains P17.
Global becomes1340/800/825/515 files and8099points/45339lines; delta-1/-1.
Ordered46/429,308initialpoints plus5associated=313examined,7008unreviewed.
Delivered reduction115/374; additional local restoration1/1 is not yet delivered.
Pending209, approved0. Softpc.h is next:26points/122lines, not yet concluded.

## P18 ordered file47: softpc.h

XP blobdaa838641bdfcc26b65d249ce1b602cf11732348. Initial rejected trial restored all12 added WINAPI
annotations in the original i386/non-LINKED_INTO_MONITOR declaration branch,
X00316-X00326 (eleven points,24lines). Current WOW explicitly rejects i386 in
wow32.h and wow.h; selected CCPU consumers use the other original branch.
This initial assumption was disproved by the actual NTVDMD link below.
The final candidate restores all12 WINAPI annotations; no reduction is claimed.

Residual dispositions, each requiring owner decision:
- X00309-X00311: WOWSysErrorBox, SetWOWforceIncrAlloc and host_simulate have
  actual cdecl providers nt_error.obj, nt_mem.obj and nt_cpu.obj; WOW /Gz imports
  them. Preserve the explicit shared cdecl contract.
- X00312: original vdm.h defines PVDM_TIB only within _X86_/_NTDEF_. CCPU WOW
  deliberately undefines _X86_ and rejects i386 monitor execution. The opaque
  forward declaration permits cpu_createthread's original pointer signature
  without importing kernel monitor layout or changing the type to void*.
- X00313: cpu_createthread provider is original stubs.obj cdecl, consumed by
  WOW. Explicit cdecl is required; the adjacent line mapping compensates the
  necessary forward declaration, not an independent retention justification.
- X00314: host_com_close and SuspendTimerThread/ResumeTimerThread are cdecl
  nt_com.obj/nt_timer.obj exports consumed by WOW /Gz.
- X00315/X00327: Sim32pGetVDMPointer and Sim32FlushVDMPointer are cdecl
  sim32.obj exports used through WOW guest-memory macros. No new mapping route.
- X00328/X00331/X00333: all nine16bit general getters, four segment getters
  and getMSW have actual WOW consumers; wkman context capture and wcall16
  return handling use the retained cdecl CCPU exports.
- X00329/X00330/X00332/X00334: preserve cdecl internal setters and the existing
  NTVDM_EXPORTED_SETTER contract for twelve public setters. Final worker symbols
  include cdecl accessfn.obj providers; public exports select existing WINAPI
  ntvdm_debug_* adapters. WOW CMakeLists.txt and VDMREDIR profile10 explicitly
  select __stdcall, while internal CCPU consumers default to cdecl. VDMREDIR
  itself is /Gd and mixes both import conventions, so removing this distinction
  is not equivalent to using a uniform compilation default. Other setters
  setCX/DX/BX/SP/BP/SI/DI/IP and setCS/SS/DS have real WOW context-restoration
  calls. The adjacent #line follows necessary declaration scaffolding; line
  drift alone is not its reason for retaining the ABI difference.

Provider evidence uses final P17 worker/WOW/VDMREDIR maps, original function
bodies, wow32/precomp.h -> wow32.h -> inc/wow.h -> softpc.h, and generated
production build.ninja flags. The actual WOW flags include
/DNTVDM_EXPORTED_SETTER=__stdcall; looking only at base profiles.cmake would
miss this target-level setting. No new failure or runtime fix is claimed.
Moving these ABI annotations into extra wrappers or whole-file compile defaults
would expand the boundary and affect unrelated original callbacks. No function,
queue, state machine, original branch or guest is removed or rebuilt.

File remains26/122. All26 initial points are classified pending.

### Rejected restoration and corrected final conclusion

The cached full build fails NTVDMD.DLL with LNK1120 (12 unresolved symbols).
Dbgdll RestoreVDMContext, brkpt and excptn use the i386 declarations in a separate
production context. WOW rejecting i386 does not prove the debugger rejects it.
The missing symbols include _setECX/_setEDX/_setESP/_setEBP/_setEIP/_setEFLAGS,
_setESI/_setEDI/_setES; their actual public providers use WINAPI. Preserve
build-attempt1.log and exit1120. All12 trial edits have been reverted exactly to
P17 bytes. The existing P1 debugger ABI evidence also rejects whole-unit /Gz:
it changes other cdecl CCPU imports rather than reducing this seam correctly.
All26 softpc points remain pending,26/122 unchanged. No trial artifact published.

Final P18 source delta is only mvdm.h formatting: -1point/-1line. Current global
1340/800/825/515,8099points/45339lines,deleted32338/added13001. Ordered47/429,
339initialpoints examined,6982remaining; pending223audit+12audio=235, approved0.
Delivered reduction remains115/374 until P18 delivery; local restoration1/1.
P18 final cached build0, dual26 hashes and all three published-package specialties pass. Delivered reduction116points/375lines; actual batch-1/-1. Failed NTVDMD trial is preserved and reverted. [Receipt](s23-p18-result.json).

## P41 identifier correction

The P17 demlfn.c callback binding is now X08220 in both active registers.
Its historical alias was X08219, already assigned to the P14 dpmi386.c
diagnostic binding. Historical receipts retain their original identifiers;
resolve that alias by path. This corrects identity only, with no source,
point count, line count or acceptance change.
