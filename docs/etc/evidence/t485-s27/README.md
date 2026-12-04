# T485 S27 final reconciliation

[P19 repair and ordered review](p19-review.md), [receipt](p19-result.json):
DIR113-132,sim32 restored and zero-level mixer arithmetic corrected.

[P18 ordered unchanged-source review](p18-review.md): DIR93-112,112/237files
reviewed; no new mirror changes. [Receipt](p18-result.json).

[P17 ordered review](p17-review.md) and [receipt](p17-result.json): DIR63-92,
net -63points/-138lines; cached build, dual publication and targeted tests pass.

[P16 XP media migration](p16-guest-migration.md) replaces the three identified
NT4 archive defaults/resources with approved original XP bytes. Its
[receipt](p16-result.json) records actual default environment/SFT and audio
checks. P15 was pushed as0f7f8f23c after Full33/33; no Full result is reused to
claim these changed guest inputs were already tested.

Parallel read-only package checks: [provenance](package-provenance-review.md)
and [deployment/tool consumers](package-consumers-review.md). Three archive
inputs were NT4 originals and were replaced by P16; six previously uncertain
files now independently match approved XP media. Local installation identity
differences are classified, not blindly overwritten. These are findings, not
completed archive migration or an expanded product verification claim.

P15 source review and delivery completed:
[ordered results](p15-review.md), [receipt](p15-result.json),
[operand contracts](p15-operands-review.md),
[memory/continuation](p15-memory-review.md), [video](p15-video-review.md).
These records distinguish reviewed, locally restored, published and Full-verified.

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

Owner-directed parallel execution after P14: four executors share disjoint
DIR ranges. Root reviews48(c_main.c); three agents review49-52,53-58,59-62.
Each can restore its owned files and records independent source/contract
evidence. Root reviews and integrates results in original DIR order, owns
the sole active packet/registers, and serializes builds/publication/tests/
commits. Allocated or independently reviewed files are not counted as delivered
before integration. Cross-range edits require coordination; no duplicate
build caches or competing lifecycle records are introduced.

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

## P9 files22-26: DPMI boundary review

No production changes. Each source hash is checked against the P8 raw-byte
census before reusing its measurement. Necessity is derived below from actual
producer/consumer semantics, not solely earlier test outcomes. Existing owner
retention dispositions and pending decisions are not silently changed.

### File22 dpmimscr.c:1point/2lines unchanged

X00221 selects the original software-emulator implementation of
DpmiGetFastBopEntry. Fixed XP v86/monitor/i386/fastpm.asm:323 writes native
CS and the native _FastLeavePm address into the VDM context. That function
uses native process/TEB selectors. These are not addresses/selectors in the
CCPU machine. Original guest wow16/kernel31/wow16cal.asm:1158 tests the
returned BX:DX and follows NoFastWow when zero. Returning BX/DX/ES zero
therefore uses the guest's existing contract, not a fabricated success or
new fallback. Current dpmi32.c initialization and BOP3 both reach this entry.
One predicate change reuses the complete original emulator body; globally
changing host architecture macros would incorrectly affect other ABI choices.

### File23 dpmiselr.c:8points/51lines unchanged

- X00222: the actual provider types are BOOL VdmFlushCache in sim32.c and
  the USHORT/ULONG accessors in original accessfn.c; retain explicit compatible
  declarations. The accompanying predicate exposes the original mapping list.
- X00223/X00227/X00228 select original descriptor mapping and cache behavior.
  wdib.c calls VdmAddDescriptorMapping for DIB and CreateDIBSection aliases;
  simulated memory does not have native address identity. SetDescriptorBase
  invokes FLUSH_SELECTOR_CACHE, and real CPU segment loads cache attributes.
  The original functions are reused rather than implementing a second map.
- X00225 excludes the native kernel LDT publication path. The original
  DpmiSetX86Descriptor calls NtVdmControl to publish into the kernel's LDT;
  this cannot update the CCPU's descriptor tables.
- X00224/X00229/X00230 publish descriptors to the CCPU and rebind after guest
  relocation. Original dxboot.asm MoveDscrTables copies the tables and frees
  the low-memory source; WOW_x86 omits native LLDT descriptor setup. Original
  DpmiInitLDT also maintains allocation metadata in the writable guest table.
  Native XP publishes from that working table to a separate kernel table;
  treating the working table itself as the already-published CPU table is
  not the same producer/consumer contract. CCPU's GDT BIOS selector0040 must
  remain base0400/limitFFFF while an LDT entry with the same index may change.
  Current code uses one allocation, separates GDT/LDT views, and updates
  existing views at the original publication point. P8 actual CCPU selector
  case186 checks this distinction and independent guest GDT preservation.

The29-line binding body and existing update/rebind sites retain these boundary
responsibilities; deleting them or moving equivalent code to a shim does not
restore the native kernel contract. No new state, algorithm or exclusion was
introduced by this review. #error/#line unchanged.

### File24 i386/dpmi386.c:4points/131lines unchanged

X00232 omits three complete native implementations: Sim32pGetVDMPointer,
ExpSim32GetVDMPointer and VdmMapFlat. Original sim32.c supplies these symbols
for the software CPU and handles video, simulated RAM and mapped memory.
The native variants return identity real-mode addresses or native flat-table
addresses; native low address0400 is not the simulator's BIOS-data pointer.
The wrapper uses the same selected provider. Restoring both sets would
duplicate public definitions; replacing the simulator set would break the
actual address contract. No partial declaration-fragment deletion is used.

X00231 supplies the existing compat ABI and actual CPU provider declaration.
X08219 binds a diagnostic in the preserved original DpmiSetX86Descriptor body
to DbgPrint: VDprint and its level global belong to the unselected native
i386 logging subsystem. Restoring that subsystem or adding a new logging
state solely for this unselected helper is not a smaller boundary. Original
allocation, failure, freeing and return sequencing remains intact; the
unselected function is retained rather than removed for lack of callers.

X00233 captures DR0-DR3/DR6/DR7 from the actual CCPU through the installed
provider (mvdm_dpmi_binding.c -> c_main.c:ccpu_capture_debug_context).
ThreadGetDebugContext belongs to the native V86 monitor. The existing
mvdm_debugger_read_debug_registers callback instead reads a guest memory
packet and is not interchangeable with CPU capture. No duplicate wrapper
is added to hide the three-line adaptation; the original setter body stays.

### File25 int21map.c:19points/48lines unchanged

- X00234/X00244-X00246: original DOS getset.asm:$GetExtendedError explicitly
  writes ES:DI to the caller frame, while BX contains error action/class.
  Reuse ReturnESBX's selector conversion but write DI for AH59; the selected
  width setter avoids preserving unrelated high EDI in a32-bit client.
- X00237/X00240/X00242: preserve the DOS direct-input ZF result for AH06 and
  AX0C06/DLFF; PASS_CARRY_FLAG_16 alone restores the caller's old ZF. AX6300
  returns DS:SI, so use existing ReturnDSSI rather than a no-pointer route.
- X00238/X00239/X00241 reload only unchanged DS/ES after the real-mode
  transition. Original CCPU real-mode loads change hidden segment attributes;
  restoring CS/SS does not restore those data-segment caches. Deliberately
  changed return-pointer selectors are not overwritten.
- X00248-X00250 preserve the successful EXEC AL1 output before buffer release.
  Original DOS returns SS:SP and CS:IP in eight bytes after the parameter
  input. The existing client probe supplies that output storage in both
  client-width variants and checks error-path sentinels independently.
- X00257 adds the actual DX/EDX offset for the two-byte IOCTL buffer.
  X00258/X00259/X00261 admit metadata46/66 and47/67 and use their25/2-byte
  packets; X00262 initializes format42 length from packet flags (5/7 bytes).
  These are explicit packet boundaries, not device-name exceptions.
- X00263 reads a32-bit track packet's selector at offset13 from the original
  parameter block, not from its13-byte temporary copy. The original read is
  outside the copied extent. Existing controlled IOCTL witnesses exercise
  the real translator without issuing disk writes.

S38 witnesses remain supporting historical evidence, not new execution in P9.
No assertion is accepted merely because it describes current adapter output.
Existing #error arms and #line corrections unchanged; no new exclusions.

### File26 int31.c:2points/5lines unchanged

X08303 returns the allocated watchpoint slot only after successful register
publication. The original subsequent operations take BX as a slot0..3;
leaving the input address high word in BX violates that same API chain.
S25 P45 WATCH/LIFE are prior real-consumer evidence, not fresh P9 passes.
X08305 makes IRET consume the width used by the installed INT31 handler's
producer, not the current application's width. Original native PushInt uses
the installed handler width as well. Current DpmiSwIntHandler and shared
BuildStackFrameWithWidth establish that frame; P8 real CCPU case188 covers
the eight client/handler/stack-width combinations. This preserves one shared
IRET implementation and no new state machine. Both residual pending entries
remain pending; earlier implementation approval is not final retention.

P9 review26/237files,167initial points,211files remain. Batch source delta0/0;
cumulative net reduction6points/30lines. Global1407nonguest files:870byte-
identical,1171nonerror-identical,236different,1803points/33066lines. No product
build/publication/test is repeated for this unchanged-code documentation batch.
Next DIR file: modesw.c. [P9 record](p9-result.json).

## P10: file27 modesw.c, first-principles mode-switch review

Fixed XP blob ffcdfdb86acae2f1daee0686a70b5b190e099fea. Nonerror18/59 becomes
16/54, net-2points/-5lines. Both original
kernel-monitor arms remain excluded, with zero unresolved exclusions. Guest
source/binaries unchanged. This is restoration of original ordering, not a
new mode-switch implementation.

X00271/X00276 previously moved RF/NT clearing ahead of PE/CPL updates. That
necessity claim is withdrawn. The old pm_entry_contract_fixture setMSW mock
reported bad_order solely because NT was set: it asserted the local design
instead of establishing a CPU requirement. Actual selected binding in generated
cvidc_cpu_binding.inc maps SetMSW/SetEFLAGS/SetCPL to their CCPU providers;
accessfn.c only delegates to those slots. c_reg.c::c_setMSW and mov.c::MOV_CR
update CR0 without inspecting NT/RF or executing guest instructions. c_setCPL
only updates CPL. c_bsic.c::c_setEFLAGS/setFLAGS always write NT/RF; their
privilege checks may suppress IF/IOPL/VM writes, but this operation rereads
the same flags and changes only NT/RF, so suppressed writes preserve the
same values. Restoring the XP position after the selected software branch
therefore retains the original final register state and mode contract.

The entire original setEFLAGS statement and following blank line are restored.
X00271/X00276 are removed from the live register and archived in the receipt.
The earlier excluded native arm was one blank line shorter than its original
span. Restoring that blank line preserves subsequent diagnostic positions
without a separate #line163 anchor. No functional omission is justified by
diagnostic-line preservation. The incorrect mock
ordering assertion is removed; final-state, descriptor and failed-entry
assertions remain. The131074 cases are explicitly mock-boundary coverage,
not CPU execution proof.

Remaining code units were reviewed against actual providers and callers:

- X00264/265/278: declarations and WOW page-domain leave/reentry. B's existing
  page-domain owner restores DOSX GDT and clears PG before real-mode accesses,
  then restores selected CR3/PG/GDT for WOW. A native identity-address context
  cannot replace those distinct CCPU address spaces. No new state or forwarding
  callback is added; no original algorithm is omitted by these calls.
- X00266/267/268/269/272/285: select original software branches for CCPU and
  restore real-mode segment-cache semantics. c_setMSW does not reset CPL or
  cached attributes. Original load_pseudo_descr resets access, width and limit;
  the original SS-limit-only workaround leaves protected-mode attributes in
  the data/stack caches. This helper establishes DOS real-mode execution, not
  arbitrary guest MOV-CR0/unreal-mode execution. The native monitor arms remain
  rejected. Associated line anchors do not independently justify functional
  changes. Original emulator callback IOPL handling remains selected.
- X00277: DOSX GDT/IDT selection and protected-mode entry before selector loads.
  c_seg.c::load_stack_seg branches on PE/VM and validates descriptors only in
  protected mode; native VDM context assignment is not equivalent to CCPU
  active segment loading. Existing separate DOSX/WOW descriptor ownership is
  required by the actual consumer, not by the presence of a local callback.
- X00279/280/281/282/283/284: preserve that same ordering in both entry paths,
  selecting mode before segment loads and SS before ESP. Restoring native
  ordering would interpret protected selectors as real paragraphs, or use the
  old stack width for ESP. The original callback/interrupt bodies below these
  boundaries remain present, including currently unused original locals/code.

Final cached build0; final package dual26 hashes; PM-entry131074/0 and actual
CCPU62/0 pass. Published-package DOS4GW renders NESticle and passes Escape
hide/restore. First DOS4GW attempt failed before product execution in physical
staging; retry uses the same final package and an authorized isolated runtime.
The initial metadata candidate and census remain in build evidence; final
source hash/manifest/results supersede them. No Full:8distinct production
files changed since S26 P47, below10 and not S closure.

Review27/237files,185/1809initial points,210files remain. Cumulative net
reduction8points/35lines; gross restoration9points/38lines. Nonguest1407files:
870byte-identical,1171nonerror-identical,236different,1801points/33061lines
(26720removed/6341added). Next DIR file precomp.h. [P10 receipt](p10-result.json).

## P11: files28-32, DPMI declarations/stack and shared export ABI

Five unchanged files,11points/62lines, reviewed in DIR order. No repeated
product build, publication or runtime tests for unchanged source. P10's package
and actual CCPU62/0 evidence remain valid for these unchanged inputs.

### precomp.h:1point/7lines, unchanged

X00286: original public nt_vdd.h:258 tests PE alone. For actual VM86 CPU state,
PE=1 and VM=1, but a segment denotes a real paragraph rather than a protected
selector. DPMI dispatch/map and stack consumers pass this mode to VdmMapFlat;
using PE alone changes addressing, not just a diagnostic label. The local
override reads both CPU bits. The empty DECLARE_LocalVdmContext is the bridge
for original function bodies whose native i386 softpc.h branch otherwise
declares a kernel VDM TIB from NtCurrentTeb()->Vdm. The selected CCPU/non-i386
register path has no such object and delegates registers to the CPU provider.
Defining i386 globally would select the wrong register/context implementation.

The remaining declarations name data.c's two descriptor domains and DOSX IDT
reader, plus dpmiselr.c's existing table binding. Actual callers are dpmi32.c,
dpmiint.c, modesw.c and dpmiselr.c. These preserve the distinct hardware GDT/LDT
and guest working table roles established in P9, not a new parallel VM state.
Moving the declarations elsewhere does not remove that requirement or reduce
total mirror adaptation. No declaration or original code unit is omitted.

### stack.c:5points/30lines, unchanged

X00288/289 and X08306/307 share the original stack algorithm with an explicit
frame width. Fixed XP Source/XPSP1/NT/base/ntos/ke/i386/instemul.asm::PushInt
first determines stack-address width from RiSsFlags/SEL_TYPE_BIG, then tests
the installed handler's ViFlags/VDM_INT_32 to reserve6 or12bytes and store the
frame. These are independent of current application width. Current
DpmiSwIntHandler selects that same handler flag; INT31 return consumes that
width, while old wrapper callers retain CurrentAppFlags/Frame32 behavior.
P10 real CCPU cases187/188 exercise producer/consumer combinations, stack upper
bits and rejection. No duplicate algorithm or state machine is added.

X00290: VdmMapFlat's actual software-memory provider can return NULL for an
unmapped or out-of-range address. Returning TRUE with that pointer would permit
the checking DPMI dispatcher to store its frame through NULL. Preserve FALSE
on mapping failure and the original output assignment/limit computation order.
The original native kernel's direct-address assumptions do not make an absent
emulated physical page usable. Case187's out-of-range descriptor supplies an
actual-provider counterexample; this is not justified merely by a mock.

Correction to S23's broad statement: not every caller checks BuildStackFrame's
return. Original modesw.c callback/reflection paths also call it without a
check. The retained check is justified at the checked dispatcher boundary;
it does not establish that all original callback failure paths are covered.
No new runtime failure of those unchanged callback paths is claimed here.
Original disabled #if0 helper bodies and remaining functions remain present.

### dbgexp.h:1point/6lines, unchanged

X00298 explicitly marks DBGNotifyNewTask, DBGNotifyRemoteThreadAddress and
DBGNotifyDebugged cdecl. Actual providers are dbg/dbg.c; WOW wkman.c/wow32.c
consume the worker DLL exports. Current WOW compile graph uses /Gz, whereas
the worker debugger provider uses cdecl. The declaration must describe the
callee's stack cleanup and decorated symbol, independently of caller defaults.
Aliasing a stdcall name does not repair cleanup. Changing all debugger or WOW
defaults changes other original interfaces; moving three annotations into
provider definitions creates another mirror difference rather than removing
the ABI boundary. Retain the narrow shared declarations, without wrappers.

### demexp.h:3points/13lines, unchanged

X00299: fixed XP demLoadDos references sizeof(NTIO_409)/sizeof(NTIO_411)
outside FE_SB, while the original header defines them only inside that arm.
The selected non-FE_SB provider still compiles that expression. Enabling FE_SB
would change actual language-specific NTIO/NTDOS media selection; it is not
an equivalent declaration fix. Two original literal definitions plus the
original-line anchor avoid suppressing original code. Moving the original
guard around those definitions would introduce two movement points/4lines
instead of the current one point/3lines. No second filename-selection logic
is added. Existing FE_SB definitions and all other originals remain present.

X00300/301: actual ntvdm.exe.map resolves all five cdecl exports to original
DEM provider objects (demsrch/demerror/demfile/demlfn). WOW consumers compile
with /Gz. As with dbgexp.h, explicit shared cdecl declarations describe the
real function ABI; whole-unit default changes or wrappers are not a smaller
equivalent restoration.

### doswow.h:1point/6lines, unchanged

X00302 is the reverse direction. wkman registers original /Gz WOW functions
through demWOWLFNInit. DEM copies their pointer values into the existing
PDOSWOW typed storage; it does not retain the temporary registration object.
Directory conversion calls the stored GET/UPDATE functions. WINAPI on the
three pointer types describes their original stdcall provider despite DEM's
cdecl default, preserving the original provider declarations/implementations.
No new callback, ownership state or lifetime is introduced. The retained
popup callback and other unused original declaration are not removed merely
for lacking a current invocation.

Review32/237files,196/1809initial points,205files remain. Batch source delta0/0;
cumulative net reduction8points/35lines. Global1407nonguest:870byte-identical,
1171nonerror-identical,236different,1801points/33061lines. Existing residual
dispositions are unchanged; review is not new owner retention approval.
Next DIR file inc/memapi.h. [P11 record](p11-result.json).

## P12: memory and worker interface headers

Five complete files, unchanged source. The current hashes are checked against
the P10 census before reusing its measurements and product evidence.
This review distinguishes the actual ABI/storage contract from a test that
merely expects current source spelling. Original unused declarations remain.

### memapi.h:5points/10lines, unchanged

X00303-X00307 describe cdecl VdmAllocateVirtualMemory, VdmFreeVirtualMemory,
VdmAddVirtualMemory, VdmRemoveVirtualMemory and VdmAddDescriptorMapping.
The current worker map resolves the first four to nt_mem.obj and the last to
dpmiselr.obj. Actual WOW consumers wkmem.c and wdib.c compile with /Gz.
Allocation, mapping and removal must call the provider's real stack ABI;
changing symbol aliases cannot substitute for caller/callee cleanup agreement.
Changing all of nt_mem/dpmiselr or WOW to another default affects unrelated
original interfaces. The shared annotations avoid extra wrappers and duplicate
provider declarations. No body or unused declaration is omitted.

### softpc.h:26points/122lines, unchanged

X00309-X00334 were examined as declaration groups, including the selected
original branches. Explicit cdecl declarations cover WOWSysErrorBox,
SetWOWforceIncrAlloc, host_simulate, cpu_createthread, serial/timer operations,
pointer translation/flush and register getters. Actual callers include wkman.c
context capture/restore, wcall16.c and walias.c; actual provider names and the
worker export definition agree with these conventions.

The dialog scope wrapper is not the sole reason for WOWSysErrorBox's ABI:
tools/build/wow32/CMakeLists.txt remaps only wow32.c,wudlg.c,wuser.c to the
cdecl wow_user_sys_error_box wrapper. walias.c's GDI handle conversion still
directly calls the cdecl worker export. Changing that wrapper to WINAPI would
not restore the shared declaration for this direct production consumer.

The opaque PVDM_TIB declaration names the original object without importing
the native i386 kernel TIB layout into the software CPU profile. cpu_createthread
still has its original pointer-shaped signature, including its NULL caller.
The i386/non-LINKED_INTO_MONITOR setter declarations serve NTVDMD even though
WOW rejects the native i386 profile. They must not be deleted as unused by WOW.

NTVDM_EXPORTED_SETTER distinguishes the internal cdecl accessor from the public
WINAPI entry adapter. The wkman build explicitly selects __stdcall; generated
ntvdm-wow32-provider.def binds setEAX/setEFLAGS/setES and peers to the existing
decorated ntvdm_debug_* adapters in debugger/register_exports.c. Other original
CCPU callers use the cdecl implementation. This is an actual DLL calling
boundary, not a second register algorithm. A global convention switch does not
describe both consumers. No additional adapter is introduced by this review.
The remaining #line anchor accompanies the necessary opaque declaration;
diagnostic position alone is not evidence that a source adaptation is needed.

### suballoc.h:2points/4lines, unchanged

X00335-X00336 select original 4096-byte commit granularity for _M_IX86 while
preserving the excluded native i386 arm and original 65536-byte alternative.
The semantic requirement is a valid commit range, not a preferred allocation
count. xms.486/xms.c computes XmsSize=xmsMemorySize*1024-65536, reserves that
range, and passes it to SAInitialize. suballoc.c rounds each commit to
COMMIT_GRANULARITY without clipping the final block. A legal 1028KB setting
therefore produces a 964KB pool: divisible by4KB but not64KB. A final64KB block
extends60KB beyond that reservation. Enabling historical i386 globally also
selects native memory/CPU paths and is not an equivalent restoration.
The existing #line anchors cover both conditional paths. No excluded body or
unselected original declaration is newly removed; no new allocator is added.

### vdmredir.h:1point/2lines, unchanged

X00338 pairs the unchanged SP3 REDIR.EXE with its installed INT73h rather than
the SP1 header's INT72h. Directly reading assets/winnt.zip again gives SHA256
8ecf05026ec3b12b93a0809040e45a43902b16f4a392305be21b2a8417850126 for
WINNT/SYSTEM32/REDIR.EXE, matching [H032](../t485-s1/h032.md). That evidence
identifies original vector registration instructions and a real read/write
completion control: PONG reached the buffer with the old IRQ but the callback
did not; selecting slave line3 restored both callbacks. vrinit.c uses this
constant for its existing interrupt delivery. The NEC alternative is unchanged.
This is source/binary interface pairing, not a version-name special case or a
new interrupt mechanism. No guest modification is proposed.

### vrnmpipe.h:1point/2lines, unchanged

X00341 adds PrivateAsyncState to the host-only DOS_ASYNC_NAMED_PIPE_INFO,
allocated by sizeof on the host. Original guest far-pointer fields retain
their meanings; this field does not alter a guest structure. The asynchronous
OS request requires storage valid until completion. A temporary software-CPU
guest mapping cannot be assumed to meet that lifetime or contiguity contract.

The actual mvdm_redirector_async.c provider captures the request locations and
owner epoch, releases input leases, supplies stable staging, and on completion
checks owner validity before publishing read payload, then error and count.
This preserves original payload-before-status order without claiming atomic
multi-destination writes. vrnmpipe.c releases state on submission failure,
completion failure/no notification, or the normal notification path. The
original event/list cleanup remains its lifecycle owner. Repurposing the
original guest pointer/status fields would discard their contracts; a global
lookup would duplicate ownership. This pointer uses the existing request,
without another queue or completion state machine.

Review37/237files,231/1809initial points,200files remain. Batch35points/140lines
before and after; source delta0/0. Cumulative net reduction8points/35lines,
gross restoration9points/38lines. Global1407nonguest:870byte-identical,
1171nonerror-identical,236different,1801points/33061lines
(26720removed/6341added). Exclusion and #line contents are unchanged.
P10 final product evidence is reused; no new runtime result is claimed.
Existing residual approval states remain unchanged. Next DIR oemuni/file.c.
[P12 record](p12-result.json).

## P13: OEM conversions and three BIOS boundaries

Five complete files; final hashes still match P10. No product change or
new runtime acceptance is claimed. Compare the pinned XP bodies with the
actual current callers/providers, not only prior fixture expectations.

### oemuni/file.c:15points/40lines, unchanged

X00484-X00499 (retired X00488 absent) concern four original OEM APIs.
GetFullPathNameOem is called by DEM, COMMAND PIF handling and WOW wdos;
GetCurrentDirectoryOem by wdos; GetVolumeInformationOem by DEM search/LFN
and WOW file handling; demGetComputerName uses GetComputerNameOem's success
and returned length to populate its DOS result. The final worker map binds
these functions to the actual file.obj, not a test-only replacement.

The fundamental invariant is that an OEM output capacity, result and file-part
offset are byte quantities. A WCHAR count is not that quantity on a DBCS host.
The actual conversion provider in compat/opennt_support_rtl.c uses CP_OEMCP;
the size macro uses the current NTDLL NlsMbOemCodePageTag and
RtlxUnicodeStringToOemSize (also confirmed in the worker map). A global SBCS
assumption or ANSI conversion would change the admitted OEM interface.

X00484/485 preserve initialized bounded Unicode input and encoded result/prefix
length. X00487/489/490 use encoded required capacity and avoid n+1 overstatement
or USHORT wrap. X00491/492 remove the extra byte falsely offered to the volume
and filesystem converters. X00493/495/496/497/498 separate the bounded Unicode
computer name from caller OEM capacity, preserve the count-width limit and
report conversion failure instead of returning TRUE. The original ignored
conversion status can make DEM consume a failed output. Reusing caller byte
capacity for Unicode storage cannot answer encoded required-size queries.
Existing RTL APIs and original cleanup remain; there is no parallel converter.

The CP932 fixture independently derives bytes with WideCharToMultiByte and
exercises the actual source with controlled providers. It supplements, rather
than defines, these unit and ownership contracts; it is not a real CP932 system
acceptance run. [Prior evidence](../t485-s1/s23-oem-file-review.md) records the
original wrong length/prefix, missing terminator and capacity canaries.
Five original FE_SB exclusion arms remain; no original code is removed now.
X00486/494/499 are line metadata attached to the functional insertions, not
independent reasons to keep those insertions.

### oemuni/process.c:29points/121lines, unchanged

X00500-X00508: SearchPathOem has real COMMAND/config callers. Querying the
Unicode intermediate separately permits a correct OEM-size query and avoids
reading uninitialized output after a too-small or grown Unicode result.
Successful results and file-part offsets must be converted byte counts.
The USHORT bound belongs to the counted-string provider, not a fixture limit.

X00510-X00517: cmdenv,cmdmisc,demlfn and wdos consume environment values.
The original ANSI intermediate and OEM output have distinct capacities.
Allocation failure must return failure, and failed ANSI-to-Unicode conversion
must not continue into a second conversion. Query/fill growth cannot safely
be treated as initialized data. Empty successful output is distinguished from
failure by clearing/checking LastError around the actual provider call.
The current implementation retains the original API sequence and finally
cleanup; no environment cache or new state is introduced.

X00518-X00520: nt_pif consumes ExpandEnvironmentStringsOem. Original code
converts ANSI output to allocated OEM bytes, then frees those bytes without
copying them to the caller. It also temporarily describes caller storage in
Value; if conversion fails, original finally would free that borrowed pointer.
Resetting Value.Buffer after consuming it prevents that ownership violation;
zero failure return and copying the converted bytes preserve the OEM contract.
This conclusion does not depend on the fixture's cleanup interception.

X00521-X00529: COMMAND cmdenv/cmdpif use GetShortPathNameOem. Querying its
Unicode storage and converting the completed result is needed to report OEM
required bytes. Original cchDst*sizeof(WCHAR) advertised as OEM capacity can
overrun the caller buffer. Retain exact capacity, completion/growth checks,
encoded success length and original finally cleanup. Restoring these original
expressions would break units even if ASCII-only tests passed.

The old CreateProcessOem #if0 and two FE_SB exclusions remain at their original
conditions. Other original functions remain; no new function omission.
[Prior source/fixture evidence](../t485-s1/s23-oem-bios-review.md) is reused.
Attached #line directives are accounting, not independent functional grounds.

### bios/reset.c:2points/4lines, unchanged

X00688/X00692 extend the original CPU30 no-fudge condition to CPU40. Current
c_main.c's BOP case executes UPDATE_INTEL_IP before bop(), then CANCEL_HOST_IP;
it does not add two to a new IP installed by the BIOS callback. The original
guest segdefs.inc describes shutdown09 as SS:SP plus IRET and0Ah as transfer
to the stored far address. reset.c loads precisely those values. Applying
HOST_BOP_IP_FUDGE=-2 changes the required target. Retain the two condition
corrections; changing global BOP semantics would alter unrelated continuations.
This is a source-contract proof, not a claim that Full exercised both shutdowns.

### bios/slave_bs.c:1point/2lines, unchanged

X00782 writes EOI to ICA1_PORT_0 rather than ICA1_PORT_1. Current original
ica.c decodes odd ports as OCW1 and writes the interrupt mask; even-port
value20h reaches the non-specific EOI case. Restoring A1h would change the
mask and leave the in-service interrupt active. The one-expression fix matches
the PIC command contract and sibling BIOS handlers. Prior actual-object
baseline/fixed evidence remains indexed in the BIOS-tail review.

### bios/tape_io.c:1point/2lines, unchanged

X00787 declares the descriptor limit output as sys_addr*. The actual
retrieve_descr_fields bridge writes ULONG base/limit, using the existing CPU
descriptor provider; the two caller output objects are sys_addr. A half_word*
declaration misstates that full-width output interface. It need not cause an
immediate pointer-size failure on x86 to be an incorrect C function contract.
Changing the provider to a16-bit limit would discard descriptor information;
removing the declaration or copying decoding into this BIOS would not be a
smaller correct restoration. No new bridge is added.

For all three BIOS files, evidenced original exclusion arms and line positions
are unchanged. [Prior BIOS evidence](../t485-s1/s23-bios-tail-review.md) and
P10 final package results remain valid; no runtime test was repeated here.
Batch48points/169lines before and after, delta0/0. Review42/237files,
279/1809initial points,195files remain. Cumulative net reduction8points/35lines,
gross restoration9points/38lines. Global1407nonguest,870byte-identical,
1171nonerror-identical,236different,1801points/33061lines
(26720removed/6341added). Existing residual dispositions unchanged.
Next DIR bios/virtual.c. [P13 record](p13-result.json).

## P14: instance ownership and CPU support contracts

All five files retain P10 hashes. Compare original bodies, actual providers,
current addon lifecycle and controlled fixtures separately. No source changed.

### bios/virtual.c:3points/9lines, unchanged

X00807 closes a concrete allocation leak: allocate_NIDDB owns instance_ptr
after calloc; failed allocation of a child frees preceding children but the
original omitted the pointer table. It has not yet been published in vrecs.
The added free is at that original rollback, with no new owner or cleanup path.

X00806/X00808 form one guest-byte to host-pointer-table boundary. The byte at
BIOS_VIRTUALISING_BYTE can represent256 values; vrecs has80 entries and deletion
clears vr_pinst_tbl. Original swap directly indexes and dereferences that host
table; its equal-last-byte early return also cannot establish that the table
still exists. The check prevents invalid guest state selecting host data and
uses the existing noncontinuable invalid-owner termination. It does not create
a fallback instance, retry allocation or infer a different VM identity.

The actual addon INSIGNIA lifecycle allocates at Create_VM, writes only a
successful ID below80 to the instance byte, and retires only registered VMs.
Normal lifecycle inputs therefore should remain valid. The stale/out-of-range/
active-stale fixtures deliberately violate that contract. They prove the
specified input boundary response, NOT that a normal Win3.x run produces those
IDs. Retention rests on the guest-memory/host-pointer boundary and concrete
out-of-range/null/dangling access, not a claimed normal-launch regression.
No wider hardening or new state is inferred from this review. The original
valid creation/switch/deletion/snapshot algorithm remains intact.

### ccpu386/c_bsic.c:1point/10lines, unchanged

X00814 projects the original read_descriptor_linear result to base/limit/access.
F mvdm_dpmi_binding registers it in the existing B CPU interface; actual
consumers include dbg_registers, mvdm_softpc_effective_address and the BIOS
descriptor bridge. Original decoder and memory/fault behavior remain in C.
The required boundary does not expose private CPU_DESCR layout to B. Direct
registration would have the wrong ABI; copying that layout/decoder to B or
moving the same wrapper merely to hide mirror difference is not a reduction.
No new provider or conversion algorithm is introduced.

### ccpu386/c_bsic.h:1point/2lines, unchanged

X00815 declares the actual IU32 c_getEFLAGS return type for original PUSHF,
interrupt and task-switch consumers. Their private-header graph includes
c_bsic.h, not external cpu4gen.h. Prior actual-context compilation established
that restoring the original produces C4013 implicit int; it does not establish
a link failure or observed wrong execution. The type contract is nevertheless
not the function's actual declaration. One shared prototype is smaller than
per-caller declarations or importing the external macro-heavy CPU interface.
The adjacent line anchor is bookkeeping, not the justification.

### ccpu386/c_debug.c:3points/6lines, unchanged

X00816-X00818 add one pending-event value and set it at actual instruction/data
matches. The original c_main predicate schedules from retained DR6 bits;
recorded status does not imply a new event, and a second hit of the same bit
must still produce an event. Clearing DR6 to suppress repeated delivery would
destroy architectural status. The current single pending value carries only
that new-event distinction; existing continue/reset consumes or clears it.
Original breakpoint matching and DR6 updates remain unchanged.

[Prior investigation](../m0-t420-s38-dpmi32-capability-review.md) records the
watched write's real exception and subsequent repeat with unchanged DR6=1.
That historical runtime complements the original predicate and current
producer/consumer source proof. It is not a claim that old DOSX status-query
defects characterize the current XP guest. Current actual-object match tests
separate stale DR6, repeated same-bit hits and disabled/overlapping matches;
real CPU tests cover RF and fault cancellation. No such test was rerun here.

### ccpu386/c_debug.h:1point/2lines, unchanged

X00819 is the shared declaration of that same event value, consumed by current
CPU dispatch and task-switch code. It neither creates another state machine
nor admits an additional event producer. Removing only the declaration cannot
restore the original event semantics; restoring the whole status-only scheme
has the concrete repeated-delivery defect above.

Existing #error arms and #line contents are unchanged across the five files.
Batch9points/29lines before/after, delta0/0. Review47/237files,
288/1809initial points,190files remain. Cumulative net reduction8points/35lines,
gross restoration9points/38lines. Global1407nonguest:870byte-identical,
1171nonerror-identical,236different,1801points/33061lines
(26720removed/6341added). Retention approval states are unchanged, not newly
granted by this review. P10 final-package evidence is reused without a repeated
build/publication/runtime run. Next DIR c_main.c. [P14 record](p14-result.json).

[P20 review](p20-review.md), [receipt](p20-result.json): DIR133-162, original DDE/text ownership simplification; final-package validation status is in receipt.

[P21 review](p21-review.md), [receipt](p21-result.json): owner-directed WOW performance squash integration; merged-package validation recorded separately from the prior handoff.

[P22 review](p22-review.md), [receipt](p22-result.json): DIR163-182 complete-file/provider review, unchanged source and reused P21 verification; detailed reports linked from the review.

[P23 review](p23-review.md), [receipt](p23-result.json), [original dependency provenance](p23-provenance.json): original alias/IID recovery and final-package validation status.

[P24 review](p24-review.md), [receipt](p24-result.json), [addon move identities](p24-addon-moves.json): DIR188-197 original class/header recovery and owner-requested addon relocation.

[P25 review](p25-review.md), [receipt](p25-result.json): DIR198 original native Local defaults restored; earlier missing-provider conclusion corrected.

[P26 review](p26-review.md), [receipt](p26-result.json): DIR199-223 complete-unit review; cached build, dual26, targeted checks and consolidated Full33/33 passed.

[P27 review](p27-review.md): final DIR224-237 complete-file review and original
compilation-context/helper recovery. Source census is final; delivery and
closure verification remain in progress as recorded in CURRENT.
[P27 package/tools audit](p27-package-tools.md),
[identity receipt](p27-package-tools.json): guest/ZIP identity, UNAPPLY protection
and explicit pending REG/WINPATH verification; not a final Full claim.

[Closure readiness](closure-readiness.md): requirements, exact evidence, admitted boundaries and remaining final delivery checks.

[P27 final receipt](p27-result.json): cached build, dual26, final17-addon publication, targeted checks and consolidated Full33/33 passed; joint Git delivery recorded by the closing revision.

[S27 closure](closure.md), [closure receipt](closure-result.json): final requirements resolved and P27 pushed; current residual inventory remains intact.
