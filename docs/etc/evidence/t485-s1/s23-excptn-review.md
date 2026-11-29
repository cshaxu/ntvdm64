# S23 excptn.c complete-file review

Input: HEAD46a2e20c1, fixed XP SP1
a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
Source/XPSP1/NT/base/mvdm/dbgdll/excptn.c. Source object and file hashes are
recorded in s22-files.csv. Read raw Git bytes, compare every nonerror point
X00004-X00023, then trace the original register provider and DLL consumer.

## Original provider, not adaptation self-dependency

The fixed XP original host/src/stubs.c, under non-MONITOR, implements
getIntelRegistersPointer by returning0. Current stubs.c retains that body.
The actual worker link map selects original-softpc-host-roots:stubs.obj for
_getIntelRegistersPointer. DLL_PROCESS_ATTACH assigns this result to px86.
Consequently original px86 field accesses dereference NULL in the selected
CCPU product. This is an original monitor/CCPU boundary, not a hypothetical
fault or evidence inferred merely from existing project adapters.

Original base/cvidc/accessfn.c implements the existing register getters and
setters through Cpu operations; base/ccpu386/c_reg.c owns the CCPU state.
FS/GS setters call load_data_seg, including CPU segment semantics. A copied
X86CONTEXT would not become a live CPU view; synchronizing one adds state and
work, and plain field writes cannot substitute for those segment operations.
Suppressing i386 instead selects the original limited non-x86 branches and
loses the preserved high words/FS/GS behavior, so is not equivalent recovery.

The last point preserves WINAPI on xxxDbgFault. dbg/dbg.c declares
pfnDbgFault as BOOL (WINAPI *)(ULONG), resolves it from NTVDMD, and calls it
from DbgFault; dpmi32/dpmiint.c invokes that debugger boundary. DLL map shows
_xxxDbgFault@4. Under the actual /Gd build removing WINAPI changes stack cleanup.
The previously tested global /Gz alternative fails CCPU import ABIs; see
[the preceding file review](s23-dbgdll-abi.md).

## Ordered point conclusions

Every row below is evidence-backed pending owner disposition, not approved
retention. No source change, no reduction and no new implementation proposed.

| ID | XP line | Added/removed | Behavior requiring the residual |
| --- | ---: | ---: | --- |
| X00004 |34|6/6|GPF EDI/ESI/EBX/EDX/ECX/EAX high-word reads from actual CPU.|
| X00005 |41|4/4|GPF EBP/EIP/ESP/EFLAGS high-word reads from actual CPU.|
| X00006 |124|2/2|GPF GS/FS writes through actual CPU segment operations.|
| X00007 |142|1/1|GPF EDI high-word write, retain current CPU low word.|
| X00008 |145|1/1|GPF ESI high-word write, retain current CPU low word.|
| X00009 |148|1/1|GPF EBX high-word write, retain current CPU low word.|
| X00010 |151|1/1|GPF EDX high-word write, retain current CPU low word.|
| X00011 |154|1/1|GPF ECX high-word write, retain current CPU low word.|
| X00012 |157|1/1|GPF EAX high-word write, retain current CPU low word.|
| X00013 |160|1/1|GPF EBP high-word write, retain current CPU low word.|
| X00014 |163|1/1|GPF EIP high-word write, retain current CPU low word.|
| X00015 |166|1/1|GPF EFLAGS high-word write through CPU flags provider.|
| X00016 |169|1/1|GPF ESP high-word write, retain current CPU low word.|
| X00017 |213|4/4|Divide EAX/EIP/ESP/EFLAGS high-word reads from actual CPU.|
| X00018 |234|2/2|Divide GS/FS writes through actual CPU segment operations.|
| X00019 |258|1/1|Divide EAX high-word write, retain current CPU low word.|
| X00020 |263|1/1|Divide EIP high-word write, retain current CPU low word.|
| X00021 |266|1/1|Divide EFLAGS high-word write through CPU flags provider.|
| X00022 |269|1/1|Divide ESP high-word write, retain current CPU low word.|
| X00023 |293|1/1|Actual DLL consumer requires stdcall argument cleanup.|

Replacing any of the first19 points by its original text leaves a NULL
dereference on that reached path. Replacing the final point violates the
actual DLL ABI. Existing original accessors are the smallest available live
provider; do not transfer these operations to a second register state machine.

## Result and verification boundary

Before/after20points/66lines; delta0/0. File bytes, original line mapping,
conditional branches and absence of error exclusions are unchanged. No new
compile or runtime test is claimed: this is a source/ABI/link-map audit.
Existing live debugger breakpoint coverage is not represented as dedicated
second-chance GPF/divide exception coverage. These conclusions establish why
raw pointer recovery is invalid, not exhaustive exception-runtime correctness.

Completed host files2/429, initial points23/7321; restored/delivered0,
local restorations0, approved retains0, pending23, unaudited7298. Separate
delivered IRQ point X08203 does not count as whole-file audit. Global current
non-guest census remains1340files,801byte-identical,812nonerror-identical,
528different,8203points/45669lines; cumulative audit reduction0points/0lines.
