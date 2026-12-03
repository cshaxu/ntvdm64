# T485 S27 final reconciliation

Owner admission on 2026-12-03 expands the final check to every remaining mirror
difference, guest source/binary correspondence, assets/tools content and
references, and ledger consistency. S26 closure is preserved; prior approval
is disposition evidence, not proof that an adaptation remains necessary.

## Procedure and scope

1. Freeze current Git identity, source hashes, raw-byte diff census, published
   manifests and unrelated working changes. Compare tracked scope with the
   existing S22 register; do not allocate replacement IDs from scanner output.
2. Review every residual file in existing component order: mvdm-host,
   non-mvdm, mvdm-guest; within each, DIR path order and original line order.
   Reuse concrete valid compiler/ABI/runtime evidence after checking current
   providers and consumers. Restore harmless omissions; no artificial guards,
   no complexity moved to shims, no exemption for unused code or #line.
3. Verify all guest source objects against pinned XP SP1. Binary correspondence
   means authenticated original media, matching role/ABI and archive/deployment
   identities, not equality of source text to executable bytes. Preserve the
   approved SP3 Professional binary selection and specifically approved inputs.
   Do not modify or rebuild original guest binaries.
4. Check assets and each tools directory in DIR order: declared materials,
   actual publication, source provenance, copies/configuration references,
   installation/uninstallation/rollback, and tests against actual inputs.
   Preserve concurrent work; classify moving side-session inputs separately.
5. Reconcile S22 files/points/pending records with actual code and all earlier
   T485 outcomes. Record approved residuals and functional boundaries, distinguish
   historical corrections from source reductions and baseline/scope changes.

## Delivery and completion

Whole-file/coupled changes precede build. Substantive product batches use cached
full build, dual publication, targeted tests, commit and push. Test/tool-only
changes exercise affected code. Full follows the production-file and S-closure
rules; unchanged final-package evidence is reusable, not rerun without reason.
Existing S26 P47 Full33/33 is prior verified evidence, not automatic acceptance
of subsequent side-session changes. Final closure requires no unresolved
investigation, complete identity/ledger reconciliation and owner disposition
where required. T485 closure follows a requirement-by-requirement review.

## Admission checkpoint

Prior accepted baseline: 98b969526 (S26 closure); product P47 bfd82cade.
Prior non-guest census: 1407 files,869 byte-identical,1170 identical after
evidenced original #error exclusions,237 differing,1809points/33096lines.
Guest scope:1746 files. Fresh whole-tree census under build/t485-s27/admission-census confirms these
totals and all3153 registered identities/scales, with no unmatched exclusions.
Guest1746/1746 byte-identical. Semantic residual review:6/237 files,30/1809points
complete;231files remain. No product change at admission.

Initial archive scan finds75 files and no missing static NE modules. The
manifest has74 ordinary entries and one archive_only GRAFTABL.COM entry;
the latter is already approved and must be included in coverage checks.
Source and publication provenance for preserved-baseline entries remains to
be checked; archive hash agreement alone does not establish XP provenance.

Existing S22 registers remain the sole difference ledger. This record tracks
execution and evidence only; generated scanner IDs must never replace them.


## First file: dbgdll.c

DIR position1/237: src/mvdm-host/dbgdll/dbgdll.c, X00001-X00003.
Before/after3points/6lines; delta0/0; cumulative recovery0/0.
The entire source hash still matches the S23 failed /Gz experiment input.
Current dbg.c calls both notification functions through WINAPI pointers;
current ntvdmd target binds DbgDllInitialize@12 and imports the CCPU worker ABI.
Restoring the annotations alone breaks the required stdcall boundary. Applying
/Gz throughout the DLL instead produced real _setFS@4/_setGS@4 link failures;
those providers use cdecl, so export-name aliases are not a stack-cleanup fix.
The original experiment and current consumers support the same three minimal
annotations without additional adapters. Existing owner-approved retention
stands after this recheck; no new approval or repeated product build is needed.
No #error/#line or product modification. The next file is dbgdll/excptn.c.

[Admission receipt](admission-result.json) freezes census/proof hashes. Archive
coverage includes both manifest arrays:75/75 match in length/hash. This is a
completed identity check, not yet all75 entries' source provenance/role review.


## Second file: excptn.c

DIR position2/237, X00004-X00023;20points/66lines unchanged, delta0/0.
All20 raw XP differences inspected. The first19 replace px86 register fields
with existing live CCPU accessors, preserving low/high word composition;
FS/GS use actual segment loads. Current non-MONITOR stubs.c still returns0
from getIntelRegistersPointer, assigned to px86 at DLL attachment. Restoring
these field accesses would dereference that null pointer. Copying a register
snapshot would introduce synchronization and omit segment-load semantics.
The final WINAPI annotation matches dbg.c's BOOL(WINAPI*)(ULONG) caller.
This confirms the existing [complete review](../t485-s1/s23-excptn-review.md)
against current source rather than merely inheriting approval. No original
#error/#line changes, no new state or product modification. No new runtime
coverage is claimed for second-chance fault paths; static provider/ABI evidence
establishes necessity. Next file: dbgdll/module.c. Total2/237files and23/1809
points checked; cumulative recovery0points/0lines, global1809/33096 unchanged.

[P2 review](p2-review.md) and [receipt](p2-result.json) continue files3-6 and record preliminary deployment mismatches for classification.


## Owner clarification: first-principles necessity

Compilation/tests are corroborating evidence, not the definition of necessity.
Reconstruct original semantics and synchronization before judging the modern
host boundary. Check branch/ABI/caller/test assumptions, and repair an incorrect
local premise rather than preserve a diff solely to keep current tests green.
The first6 files have source/ABI rechecks recorded, but those checks must not
be read as a blanket proof that every surrounding design is irreducible.
The active cmdexec review specifically reopens the assumption that crossing a
native thread alone requires guest snapshots: trace actual data lifetime,
original reentry ordering and CPU mapping before concluding. Capture state
requiring finish/abort is not independent proof that capture is necessary.
No source or test expectation has been changed on that assumption.


### cmdexec first-principles correction, in progress

GetVDMAddr's non-MONITOR implementation calls Sim32pGetVDMPointer, which
calls c_GetLinAdd. c_GetLinAdd resolves the starting guest byte to physical
backing memory (with xtrn2phy when paging is enabled); it does not create an
expiring lease. Accordingly X00045/X00053's old expired-mapping explanation
is withdrawn as independent proof. Raw host pointer validity and contiguous
logical range accessibility are distinct questions.

Original cmdExec32 starts a host thread then waits in GetNextVDMCommand;
cmdCreateProcess increments the reentry count through a dedicated request,
converts inputs and creates a suspended child before resuming it. Cross-thread
execution alone therefore does not prove early mutation or expiry. Trace the
actual command-delivery ownership and paging guarantees before deciding how
much capture is necessary. Snapshot cleanup requirements are consequences of
that design, not independent reasons to preserve it. The file remains under
review; completion stays6/237, not7. No product/source change or runtime claim.

[P4 cmdexec review](cmdexec-first-principles.md) and [receipt](p4-result.json): delivered7/237files,45initial points; cumulative reduction3points/8lines. Current global1806points/33088lines. Next cmdkeyb.c.

[P5 files8-10](p5-review.md) and [receipt](p5-result.json):10/237reviewed,54initial points; unchanged product, global1806/33088. Next demgset.c.

## File11: demgset.c

X00106-X00109:4points/27lines unchanged, delta0/0. Current hash matches the
P4 census; fixed XP blob reread. No source, #error or #line modifications.

The root-specific registry view preserves BootDir selection. The filesystem
padding correction is a direct original defect: the loop tests FileSystemType[i]
but XP writes VolumeID[i]. With an NTFS name and a nonblank label this damages
the label while leaving NULs in the fixed-width filesystem field. Writing the
tested field is the single-token correction; tests are not its premise.

The directory registration is a modern VMM integration boundary: INSIGNIA's
operation6 feeds _AddInstanceItem with a guest linear CDS address and sizeof(CDS).
The original DOSWOWDATA layout stays in C; B retains its numeric location and
validates host/memory epochs before calling the C reader. That reader uses
logical SAS copies, not arithmetic on a host pointer. The existing original
demlfn DosWowData.lpCDSBuffer is not an equivalent guest address: FETCHVDMADDR
converts the far pointer through GetVDMAddr. Reversing an arbitrary physical
backing pointer would not preserve guest logical page identity.

Notification order clarified: msinit.asm line349 passes DS:SI at
SVC_DEMSETDTALOCATION, dispatched to demSetDTALocation, where the numeric
registration is added. Later msinit patches the DOSWOWDATA segment fields and
calls SVC_SETDOSVARLOCATION (line1225), dispatched to demSetDosVarLocation.
The integration reader obtains lpCDSBuffer on demand after these guest writes.
The two SVCs are distinct; the old short rationale must not imply the second
one performs the added registration. Original guest bytes remain untouched.

Review11/237files,58initial points;226files not yet reviewed. This file's
documentation awaits the next batch commit. Delivered review remains10files.
Cumulative delivered mirror reduction3points/8lines; global1806/33088 unchanged.
Next DIR file: demhndl.c. No new product test is claimed for this unchanged file.

## File12: demhndl.c

X00110-X00122 remain13points/54lines, delta0/0. The required invariant is
that a guest logical byte range and a contiguous host I/O buffer denote the
same bytes. GetVDMAddr/Sim32pGetVDMPointer resolves the first byte only; adjacent
guest pages need not have adjacent physical backing. The prior real CCPU
low-page counterexample in s23-command-lines-review.md demonstrates that
distinction independently of the current lease implementation.

Read acquisition preserves bytes outside a short read; success commits through
logical SAS, while failed reads discard without writeback before the original
BROKEN_PIPE/EOF and extended-error handling. Failed acquisition initializes the
lease for safe cleanup. Write acquisition supplies the contiguous input and all
seek/truncate, disk-full, normal and failure exits release it. Cleanup is a
consequence of that ownership, not a separate proof that capture is necessary.
The context lookup uses thread-local storage directly; no speculative last-error
repair was added. Original extended-error writes remain intact. No source,
#error or #line changes; existing mapping correction is not a retention reason.

Local review12/237files,71initial points;225files remain. Delivered review is
still10files until this documentation batch is committed. Cumulative delivered
reduction3points/8lines; global1806points/33088lines unchanged. No new runtime
verification is claimed. Next DIR file is demlfn.c.

## Files13-14: demlfn.c / demlfn.h

X08220 is1point/6lines; X00127 is1point/2lines. The actual chain is WOW wdos
providers -> wkman WOWLFNINIT -> demWOWLFNInit storage -> directory calls.
The source conversion pointer separately targets RtlAnsiStringToUnicodeString
or RtlOemStringToUnicodeString, while the reverse-conversion wrappers are local
DEM functions. Existing object evidence distinguishes stdcall @12 imports from
cdecl wrappers. Current generated build.ninja confirms DEM uses default cdecl
and the wdos provider uses /Gz. The two-argument WOW calls must therefore agree
on callee cleanup, independently of whether a particular compiler diagnoses the
assignment. Reuse the existing doswow.h types; no added wrapper or state.

A whole-unit /Gz change is not an equivalent restoration: it changes the
unannotated DEM function declarations/definitions and CCPU accessor declarations
as well as these callbacks. The file uses getDX/getAL/getBX and setAX/setCF;
CPU declarations in cpu4gen.h remain unannotated, while the source conversion
targets have their independent NTDLL ABI. Changing the producer/consumer ABI
graph to remove four local type annotations is not a smaller boundary repair.
The three zero/nonzero-argument callback slots retain their published types;
the zero-argument slot has no argument-stack imbalance but must still agree with
WOWLFNINIT's declared function type. Do not claim a runtime crash for that slot.

Both files match the recorded current hashes and fixed XP raw objects, reread
in build/t485-s27/demlfn-identities.json. Raw and nonexcluded differences agree;
neither file has an exclusion. No source, #error or #line change. Delta0/0 for
each file. Local review14/237files,73initial points;223files remain. Delivered
review10files, cumulative delivered reduction3points/8lines, global1806/33088.
No new runtime verification is claimed for this unchanged-source review.

## File15: demsrch.c

X00130/X00131/X00138-X00140 remain5points/19lines, delta0/0. Original
DemHeartBeat and CloseOldestFileFindBuffer reclaim active enumeration buffers.
FileFindLast can exhaust the underlying query before the buffer is consumed;
FileFindClose must not leave that terminal status suppressing reopening when
FindBufferNext still exists. Other errors are not converted to success.

Original FileFindReset's slow path searches the last returned name and index;
its own warning identifies failure when that anchor was deleted. This is a
semantic consequence of discarding the buffer, not a test-only expectation.
The retained bounded hint records the first unconsumed name/index before free.
DemFindRestartHint restarts the same directory handle and returns that entry
unconsumed only on an exact index/name match. Missing/deleted hints and real
query errors still fail. The original enumeration, reclamation and cleanup
remain the owners; no extra retained handle or parallel search state machine.

The production-including directory reset test exercises deleted anchors,
deleted successors, double close and resource counts with real directory APIs.
Its existing115 assertions and published DOS/WOW LFN results are supporting
evidence, not the premise. No new runtime result is claimed. Source hash and
pinned XP object rechecked; no #error or #line change.

[P6 receipt](p6-result.json):15/237files,78/1809initial points reviewed;
222files remain. This batch changes documentation only. Actual mirror delta0/0;
cumulative restored3points/8lines; global1806points/33088lines. Next DIR file:
dpmi32/data.c. Product build/publication/tests are unchanged P4 evidence.

## File16: dpmi32/data.c

X00147 remains1point/32lines, delta0/0. Original dxboot.asm builds the
low-memory IDT, calls InitIDT, then MoveDscrTables copies the tables and frees
segIDT. The SEL_IDT descriptor contains lmaIDT, the final address. dxutil.asm
uses lgdt/lidt only outside WOW_x86; its WOW_x86 arm supplies a switch frame
and calls DPMISwitchToProtectedMode. The host must perform that delegated
CPU operation. Restoring the initial Idt pointer as the CCPU IDTR would select
the freed source, not the final guest table.

The two addresses are written by DpmiCpu40BindDescriptorTables and maintained
by descriptor publication; modesw consumes GDT and the queried IDT and the
ownership predicate compares the active GDT/LDT. Separate images preserve the
fixed BIOS selector40h while the process LDT retains free-list semantics.
The query decodes the existing descriptor; present/size checks prevent loading
an unpublished or too-small table. It caps IDTR to the original256 gates.
The selector88h is a DOSX descriptor location, not a generic ownership test.
The ownership predicate separately requires DOSX state and active table identity.
No second identity flag or table algorithm is proposed. Retain the current
boundary; moving its same code into a shim would not reduce complexity.

Existing descriptor-domain testing checks all20-bit limits and both granularity
values against architectural limit decoding, plus republished addresses. This
supports the implementation; the guest producer/consumer chain establishes the
need. Fixed XP blob324beba1456cb37f9d9ca461a23158cf50e5d34d and current source
hash rechecked. No source, #error or #line change, no fresh runtime claim.

## File17: dpmi32/dpmi32.c

X00154/X00155/X00156/X00158 remain4points/8lines, delta0/0.
The descriptor bind runs after the original InitialLDTSeg/InitialLDTSize are
published, before the delegated protected-mode switch can consume CPU tables.
The original kernel fast-BOP address requires NtCurrentTeb()->Vdm; the existing
DpmiGetFastBopEntry wrapper instead returns zero BX/DX/ES for CCPU, selecting
the original non-fast path without inventing a transition address.

CurrentAppFlags and DpmiInitRegisterSize still select16/32-bit register access.
The excluded kernel TEB/DpmiInfo/VDM_32BIT_APP publication cannot substitute for
those software CPU operations. Keep its explicit exclusion, not a fabricated
kernel context. The only change to the guard selects that existing boundary.

scs_init calls DpmiEnableIntHooks. nt_inthk's original CCPU install functions
store the callbacks and dispatch through them; FALSE preserves normal guest
dispatch. The x86 build therefore must execute the original non-monitor
IntelBase initialization/registration even though the host compiler is x86.
Registration is not interrupt ownership: dpmiint's three entry checks remain
the separate responsibility to review in its own complete file.

Fixed XP blobd6b31d643eed21c87f84996d85104fbe0a24a7ee/current hash rechecked.
No source, #error or #line changes. Local review17/237files,83initial points,
220files remaining; delivered15files. Cumulative reduction3points/8lines;
global1806points/33088lines unchanged. No new build/runtime claim. Next DIR
file: dpmi32.h,9points/21lines. These records await the next documentation batch.

## File18: dpmi32.h

9points/21lines unchanged, delta0/0. Fixed XP blob48f7629d2d40005a89ff21f20476bfc09c876923
and current hash reread. Per-point producer/consumer conclusions:

- X00159: CCPU uses original emulator globals owned in data.c, not host TEB kernel VDM fields.
- X00160: Modern x86 SDK winnt.h already defines LDT_ENTRY; preserve original non-x86 definition without redefining it in the newly selected emulator arm.
- X00161: Matching end of the narrow LDT_ENTRY definition guard, not an omitted source unit.
- X00162: Host LSL queries the host descriptor domain; buffer.c/dpmiselr.c require the guest descriptor limit from original GET_SELECTOR_LIMIT.
- X00163: Original FlushSelectorCache reloads guest CS/DS/ES/FS/GS/SS caches after descriptor updates; the native TRUE macro cannot perform this operation.
- X00164: SetShadowDescriptorEntries calls the original descriptor mapping for DIB/WinG host buffers whose addresses are not IntelBase plus guest offset.
- X00165: DpmiSwIntHandler computes frame width from the installed handler while the original general wrapper uses application width; shared explicit-width calculator preserves that distinction.
- X00166: Select the actual FlushSelectorCache declaration together with its macro and definition; restoring only this guard loses that original emulator declaration.
- X08304: INT31 return consumes the width used by DpmiSwIntHandler to construct that same frame; shared IRET algorithm remains, independent of Frame32 application history.

These distinctions derive from the actual CPU state domain, registered handler
frame layout and SDK type ownership. Compiler/test results alone are not the
retention premise. The SDK definition is at winnt.h:8334 in the actual22621
SDK. Existing original non-x86 declarations/algorithms remain; no new type copy,
wrapper algorithm or compile branch is introduced in this review. The explicit
INT31 declaration retains its existing pending-decision status, not a new owner
approval. No #error/#line changes; mappings are not a retention reason.

Local review18/237files,92initial points;219files remain. Delivered15files;
cumulative reduction3points/8lines; global1806points/33088lines. No new runtime
claim. Next complete-file review is dpmiint.c,34points/224lines.

## File19: dpmiint.c, reopened stack-pointer invariant

Not counted complete. Current source matches the P4 census; raw pinned XP diff
saved in build/t485-s27/dpmiint.diff. The first-principles review found a gap in
X00180's previous rationale: committing the full NewSP is necessary on a32-bit
stack even for a16-bit handler, but that does not imply unconditional setESP is
correct on a16-bit stack.

BuildStackFrameWithWidth reads getSP for a16-bit SS and computes NewSP from that
low16-bit value. DpmiSwIntHandler then writes the whole ESP. Original CCPU
c_stack.c:set_current_SP instead selects SET_ESP or SET_SP by SS.B. Thus an
incoming ESP=12340800h on a16-bit stack should preserve1234h in its high half;
the current software dispatcher discards it. This is a source-proven state
discrepancy, not a newly reproduced guest application failure.

Existing real-CPU INT31 matrix initializes ESP=800h in every stack-width case,
so its pass cannot refute this discrepancy. Next: extend the existing real-CPU
dispatch coverage with nonzero high ESP and evaluate reuse of original
set_current_SP rather than invent another width branch. Check coupled return
semantics independently; do not silently change the expected result to fit the
adapter. Complete the full file review before the product delivery build.
No product or test source edited yet; no new runtime claim or metric change.

### File19 correction and complete-file review, local candidate

The initial added case omitted LdtMaxSel and was declined before dispatch;
stack-high-before.txt is not product failure evidence. After publishing the
same descriptor extent as the existing INT31 case, real CCPU case187 fails:
ESP=000007FAh instead of123407FAh, exit1 (stack-high-before2.txt).
The product now calls original set_current_SP, which selects SP/ESP by SS.B,
rather than unconditionally writing ESP. One declaration added; no new helper
algorithm. The CPU-backed test covers both stack and handler widths. The
selected-owner fixture supplies its corresponding CPU boundary stand-in; it
does not replace the independent real CCPU evidence.

The rest of the complete file was checked before starting the delivery build:
X00167 binds one original-layout VdmTib before worker startup; the printer view
exposes that same storage to B without copying its layout or creating a second
lifecycle. The original-layout owner remains C. X00168/171/186/190/194 select
original emulator paths instead of kernel registration/fast-return paths.
X00170 corrects a concrete12-byte IRET layout: CS is at+4 and FLAGS at+8, not
two writes to+4. X00173/174/183/195 use the single GDT/LDT ownership predicate;
DOSX initialization alone cannot grant ownership over a later guest VMM.

X00175-180 preserve handler frame width independently from SS address width;
X00180's old unconditional ESP rationale is superseded by the above correction.
X00184/185/196/198/199 defer FLAGS changes until frame acceptance and undo the
explicit32-byte reserved stack area on rejected nested faults. The calculator
itself does not mutate ESP; hardware failure requires only the existing locked
stack unwind, unlike the fault path's additional subtraction.

X00202-213 complete bounded instruction decoding before device side effects:
logical paged code fetch,15-byte limit, prefix width, LOCK rejection, scalar
CLI/STI and IN/OUT through original CPU/device providers. Original CCPU faults
on CPL>IOPL; merely restoring the original DPMI MOV-only emulator would retry
the documented DOS4GW STI indefinitely. IN/OUT must preserve input flags.
Successful emulation advances by decoded length and resumes the CPU completion
boundary; STI deliberately follows the original NEXT_INST suppression rule.
ntthread's existing per-simulation completion marker is consumed once on the
exception return. No global IOPL bypass or device-specific dispatch was added.

All34 existing points now have complete-file conclusions; final candidate
verification/publication remains outstanding. Expected source delta0points/+1
line will be recomputed with the authoritative scanner, not inferred from Git
line counts. Cached whole-product build started: p7-cached-build.log. No pass
or delivery claim yet; no guest edits. Existing #error and #line retained.

### P7 verification progress

Cached full build finished0. Package4E94F49A-A914-4D0D-98A4-18F278A25761
dual-published with26 byte comparisons; backups are under p7/prepublication.
Real CCPU boundary62 cases passed, including corrected high-ESP case187 and
existing INT31 case188. Final-package DOS4GW/NESticle menu rendering and Escape
hide/restore passed. No ROM gameplay claim and no Full rerun.

The selected-owner test then exposed an incorrect existing assertion: its
16-bit-stack cases initialize ESP to ABCDxxxxh but expected only the low half
after dispatch (lines256/261 before correction). This encodes the faulty
unconditional setESP behavior. Corrected those two expectations to retain the
high half according to original c_stack.c and the independent real CPU result.
The first failure is retained in p7/dpmi-selected; only that failed gate is
being retried in p7/dpmi-selected-retry. No product source change after build.

Fresh raw-byte census confirms dpmiint.c34/224 ->34/225, delta0points/+1line;
raw diff55points/353lines includes8 excluded arms. Global nonguest1407files,
869byte-identical,1170nonerror-identical,237different,1806points/33089lines.
No completed delivery/commit claim until the remaining gate and ledgers finish.

### P7 final verification

Selected DPMI retry passed all modes, rejection/rollback and frame cases.
[P7 receipt](p7-result.json) records cached build0, dual26, real CPU62 and actual
DOS4GW menu/keyboard evidence. Wrong fixture assumptions and failed attempts
remain in the evidence. Product code did not change after publication.
Review/delivery19/237files,126initial points,218files remain. This batch0points/
+1line; cumulative gross restoration3points/8lines, net reduction3points/7lines.
Global1407/869/1170/237 files,1806points/33089lines. Five distinct production
files changed since S26 P47 Full; no Full repeated. Next DIR file: dpmiint.h.

## File20: dpmiint.h

X00214-X00216 remain3points/6lines, delta0/0. The guard exposes the original
register tables to x86-hosted CCPU's DpmiOp0f, without enabling kernel VDM.
Both table corrections are instruction semantics: the ModR/M low three bits
select the general register, and index3 is EBX, not ECX. The original CPU
c_reg.h independently defines A_ECX=1 and A_EBX=3. DpmiOp0f uses these tables
for MOV from/to control registers; restoring the duplicated ECX entry would
read or overwrite the wrong register. No runtime failure is invented from
this source proof. No new decoder, code move, #error or #line change.

Local review20/237files,129initial points;217files remain. Delivered19files;
this documentation awaits the next batch. P7 pushed2b04ef0c8, branch divergence
0/0. Cumulative net reduction3points/7lines; global1806points/33089lines.
Next DIR file: dpmimemr.c. No additional product build or test run.

## File21: dpmimemr.c — P8 original restoration

The former retention argument for X00217-X00220 is withdrawn. It established
that XMS reserves a span but did not establish exhaustion of the whole machine.
Actual config.c lines793/821-825 reserve an additional8MiB for DOS DPMI
(16MiB for WOW), beyond XMS/EMS and low memory. Current xms.c and config.c
product compile flags select the original non-i386 memory profile. XMSInit
reserves only its configured span through VdmAllocateVirtualMemory; the same
provider can allocate the remaining memory to DPMI. Its allocation/free/resize
addresses are Intel offsets in the same SAS reservation, not native pointers.
The original xmem.c callers and descriptor-shadow allocation accept that
contract. No separate allocator, new fallback, or global provider redirection
is required. Merely observing STATUS_NO_MEMORY in a smaller setup would not
prove these four omissions necessary.

Restored the complete file byte-for-byte from pinned XP blob
91f681de005a657430673d065823ebac4cd62c46:4points/25lines ->0/0.
No #error branches existed here; restoration also removes the four local
#line directives without retaining them as independent adaptations.

Direct-provider examination found a distinct accounting error in nt_mem.c:
an in-place resize applied totalFree += NewSize - oldSize. Growing allocated
space must decrease free space; shrinking must increase it. Fixed XP has
the same expression. The existing real original_external_memory_test checked
payload preservation but not this invariant. Added growth/shrink assertions;
the preimage fails specifically at free_bytes == before_resize -8192,
build/t485-s27/p8-preimage-run.log (exit1). The build had succeeded. Corrected
only the expression to oldSize - NewSize, retaining surrounding original
algorithm and diagnostics. This small increment uses the owner's existing
one-point/<100-line approval; final raw-byte census remains authoritative.

The same existing fixture now exercises original DPMI allocation beyond a
reserved XMS span, reallocation/content preservation and complete release.
This does not substitute for real published-package DOS execution. No guest
source/binary changed. Whole-file and associated edits complete; cached full
build running in p8-cached-build.log. Publication/targeted tests/ledger updates
and commit/push remain pending. Local review21/237files,133initial points;
216 remain. Delivered19files. Do not count this restoration as delivered yet.

### P8 final package verification

[P8 receipt](p8-result.json): cached full build0, dual26 byte comparisons,
packageB2039431-E647-4A09-82CB-3FB5336742BF. Real memory fixture passes DPMI
allocation beyond the reserved XMS span, grow/shrink accounting, data retention,
release and original external-memory/GDI sharing. CCPU62 cases pass. Published
package DOS4GW/NESticle renders its menu and responds to Escape hide/restore.
No ROM gameplay or Full claim. Guest unchanged; seven distinct production
files changed since the last Full. Preimage failure remains archived.

Final census: dpmimemr4/25 ->0/0 (raw byte equality); nt_mem3/9 ->4/11,
delta+1point/+2lines. Existing #error exclusions and #line in nt_mem unchanged;
its raw diff is41points/189lines. New X08334 records the minimal arithmetic
repair and remains pending residual disposition. X00217-X00220 are removed
from the live register, their old records archived in the receipt. File20
X00214-X00216 conclusions also synchronized. No broad nt_mem audit completion
is claimed from this direct-dependency correction.

Batch net reduction3points/23lines; cumulative net6points/30lines, gross
restoration7points/33lines. Global1407nonguest files:870byte-identical,
1171nonerror-identical,236different,1803points/33066lines (26722removed,
6344added). Review21/237initial residual files,133initial points;216remain.
Build/publication/targeted verification and documentation governance passed;
these source, register, receipt and published-image changes form P8 delivery.
