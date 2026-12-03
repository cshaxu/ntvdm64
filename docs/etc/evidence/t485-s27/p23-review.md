# T485 S27 P23: restore independent original OLE alias and IID units

Question: can the remaining omitted original code be restored without changing modern-host behavior? DIR183 through187 are reviewed as whole files; ten required original dependencies are added separately, not counted as ten additional admission files.

## File results and actual changes

- DIR183 srvvdm.h: 2points/4lines unchanged. ReenterCompletionPending preserves child completion before wait-event creation; existing DOS lock and original record own this fact. BaseSrvFindSharedWowBySequence returns the existing shared record under WOW lock for current NTSRV sequence/generation consumers. Removing the former loses early completion; removing the latter loses generation-aware lookup. Neither adds another registry.
- DIR184 thoputil.cxx: 8points/1441lines to7/1412. Restore complete CAliases gAliases32 and IidToIidIdx original units, including their comments and original algorithm. Old umbrella OLE exclusion was too broad. Original independent alias.cxx and iidtothi.cxx supply class implementation and immutable table. Eight complete original headers supply their actual declaration closure; no declarations are copied into a new shim.
- alias.cxx:1point/4lines; iidtothi.cxx:1point/7lines. Replace only the historical headers.cxx precompiled umbrella with finite existing native declarations plus complete original headers. Restore diagnostic mapping at15/16. Original algorithms, conditional branches and notices remain. Existing SDK uuid.lib supplies original IID definitions, not newly authored GUID providers.
- Existing B declaration header changes two disabled debug macros to original empty replacement lists to match interop.hxx. No argument evaluation or new behavior. The existing WOW32 composition adds two original objects using its thoputil compiler profile and uuid library.

Combined mirror delta is **+1point/-18lines**, not a reduction in both metrics. It falls within the owner's one-point/fewer-than100-lines standing approval. New bindings X08336/X08337 remain qualified residual-review entries; implementation approval does not approve permanent retention. X07368 is restored and removed from active/pending records. Other seven IDs retain their status and are realigned. No invented #error branch, line padding or relocated algorithm.

## Remaining omitted units and necessary bindings

TaskMalloc16/TaskFree16 and ArTask16/FrTask16 need the actual guest OLE DATA16 registration/function table. Host CoGetMalloc and WOW GlobalAlloc do not satisfy that allocator contract. ArStack16/FrStack16 need the distinct OLE StackAlloc16/StackFree16 protocol, not the same-named WOW cleanup function. Their omission is tied to these concrete unavailable protocols, not non-use.

CSm32ReleaseHandler and CSm16ReleaseHandler construction/Init/Release retain CThkMgr, guest release vtables and TaskFree16 ownership. ConvertStgMed1632/3216 and CleanStgMed16/32 construct or release those original owners. ConvertFetc1632 calls TaskFree16 for its release option; ConvertFetc3216 requires ArTask16/FrTask16. Restoring only scalar fragments or replacing those providers with empty stubs would change original cleanup semantics. Independent32-bit allocators and descriptor/conversion algorithms remain restored.

TouchPointer's original DATA16 callback is replaced by the existing synchronous WOW segment-load provider. Raw base-plus-LDT arithmetic cannot represent externally backed/remapped selectors; current WOWGetVDMPointer resolves that real descriptor address domain. These are modern integration boundaries. Original retained branches and seven existing #error exclusions remain; diagnostic line numbers are checked, never used as a retention reason.

## Verification and delivery

Pinned raw XP objects, blobs and hashes are in [provenance](p23-provenance.json). Final main-tree cached full build passed. Both published locations match all26 component hashes. Actual original Win16 OLE descriptor formats49153 and49154 pass forward/reverse conversion, invalid input/direction and input/output ownership checks on this package. The earlier build-only candidate is not substituted for these results.

The initial publication encountered two O:/WINNT instances locking DLLs. They were stopped under standing owner authorization; same staged package publication retry succeeded, without rebuilding or touching other isolated packages.

This batch touches12 production files, meeting the ten-file checkpoint. Full33/33 passed in the single run, exit0, on the exact13-image input package. Final3163source and26publication hashes match. Commit/push is the final delivery step. [Result](p23-result.json). Build evidence: build/t485-s27/p23. Detailed original dependency proof: build/t485-s27/parallel-dir183-187/independent-closure.md.

## Progress and census

Source-reviewed187/237 initial files,1419/1809initial points;50files remain. All187 reviewed admission files are ready for this verified delivery. Ten new dependency files are separately counted. Current non-guest1417files:879byte-identical,1186equal after exclusions,231different;1732points/32896lines. Batch delta+10files,+8byte-identical,+8excluded-equal,+2different,+1point/-18lines. Cumulative net reduction77points/200lines. Guest1746files remain raw-byte identical. Historical three-way files.csv and frozen237admission denominator are preserved.

## DIR185-187 unchanged interface headers

vdm.h (2/4 unchanged): actual NtVdmControl local provider returns STATUS_NOT_IMPLEMENTED, preserving original DEM demsrch directory fallback rather than importing the absent supported kernel V86 service. Original NTSYSCALLAPI changes actual COFF binding from local symbol to import. The _X86_ selector exposes original PIC/VDM structures required by current CCPU composition without globally selecting kernel i386 branches. Existing original declarations/fields remain. Evidence: S26 vdm-header review and current src/compat/vdm_control.c, demsrch.c:1344.

tsappcmp.h (1/9 unchanged): actual wow32.c initialization calls IsTerminalServer. VerifyVersionInfoW with VER_SUITENAME/VER_SUITE_TERMINAL/VER_AND preserves the original SuiteMask capability-bit question without relying on XP private shared-data structure layout. No version threshold, duplicate state or initialization path.

shimdb.h (2/8 unchanged): actual SysWOW64/apphelp.dll SHA256642FA1EABBC7ECC9C6B65DF16AE635D7E9CBC6F453F1EF41C6CDD9EBD214EEEF matches prior S26 native provider disassembly: ret20h, arguments7/8 and48h output initialization. Current wshimdb passes eight arguments; original six-argument/68-byte contract is insufficient. bMSI and two output arguments are native ABI adaptations, not current-code circular dependencies.

All three source hashes match candidate-result's current entries. No new runtime invocation or source change; P21/P23 actual WOW coverage is supporting integration evidence, not proof of every failure path. Existing decisions/approval status remain unchanged.
