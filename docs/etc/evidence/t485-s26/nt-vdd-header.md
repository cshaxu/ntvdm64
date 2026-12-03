# S26 file37: nt_vdd.h

Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
public/sdk/inc/nt_vdd.h blob00821b561abf0edfba44701440eef70848ed8a89.
Two nonerror points/four lines unchanged; no production mutation.
Existing debug tracing error arm and all logical line positions unchanged.

| Point | Original line / scale | Evidence and smallest disposition |
| --- | --- | --- |
| X07497 |261; -1/+1|WINAPI on VdmMapFlat preserves original published x86 stdcall ABI. The pinned original public/sdk/lib/i386/ntvdm.lib contains _VdmMapFlat@12 and __imp__VdmMapFlat@12. This is independent original evidence, not merely agreement with the modified definition. Actual SIM32 compilation with original declaration fails C2373. Keep this single declaration adjustment pending owner decision.|
| X07498 |267; -1/+1|Original _X86_ selects two TRUE macros for hardware execution; selected CCPU on x86 needs original software implementations. Restoring the condition makes SIM32 function definitions expand into constants, C2059 at original241/254. Production dpmi32/dpmiselr.c FlushSelectorCache calls VdmFlushCache for eight-byte LDT descriptors. Keep the one shared CCPU condition pending owner decision rather than undefining macros in multiple consumers.|

The original import library SHA256 is
b351b0b7bd5d3a6121c22dde3b58422dd0bf4fed10129b14fcc5e1e36b7025d1.
It is read-only evidence under build/t485-s26/nt-vdd/original-ntvdm.lib,
not a new product dependency. Current NTVDMD imports the same decorated
mapping ABI; worker export composition maps VdmMapFlat to _VdmMapFlat@12.
Changing the whole SIM32 default convention would also alter unrelated
CCPU interfaces. A separate wrapper or per-consumer macro rewrite would
increase complexity instead of restoring the original API boundary.

## Actual controls

build/t485-s26/nt-vdd/prepare.py extracts real SIM32 DEFINES/FLAGS/INCLUDES
from the existing product build.ninja. A build-owned shadow include changes
one point per case. current.exit=0; original-call.exit=2; original-x86.exit=2.
Production sources and final P9 package remain unchanged throughout.
Prior actual CCPU BIOS tests cover eight-byte descriptor flush preservation
and nonidentity paging; they are supporting historical evidence, not a newly
run test in this file review. P9 already built/published the unchanged current
header. No additional Full or publication is required for this no-code review.

The two points are evidence-backed pending decisions, not owner-approved
retention and not restorations. Main register and pending register agree.
