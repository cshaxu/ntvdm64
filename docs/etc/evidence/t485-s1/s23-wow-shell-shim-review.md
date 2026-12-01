# S23 P91 WOW shell and shim review

Ordered continuation after P90. Original XP Git objects remain fixed; no guest
source or runtime input changes. Audit completion is not residual approval.

## wshell.c (401/429, X07164)

XP blob b4b322ec0b29f65fc9a1610aaa93bc470723cd39. Nonerror1point/4lines
(-2/+2) remains1/4; raw also1/4. No exclusions or #line changes. No product
source edits. The complete file has only these two declaration differences.

Actual /Gz WOW compile of XP original wshell declares _demSetCurrentDirectoryGetDrive@8 and _demLFNGetCurrentDirectory@8; production DEM objects define the cdecl undecorated forms. Current explicit __cdecl declarations match. Evidence: build/t485-s23/p91/wshell-{original,current,provider}-symbols.txt; original compile exit0. Whole-file /Gd changes other WOW ABI; moving equal declarations is not simplification.

Responsibility: preserve the directory APIs used by W32ShellExecuteCallBack.
Original limitation in the selected host: /Gz caller versus cdecl worker ABI.
Minimal residual: two declaration modifiers, preserving actual implementations
and callers. The original compile succeeds but produces incompatible external
symbols; compilation success alone would not establish a valid call contract.

## wshimdb.c (402/429, X07165-X07169)

XP blob504b8627248efc55352253c71ad8f99d35ef5a48. Raw and nonerror5/33
become4/16 (-1point/-17lines). No #error branches. All retained identical
nonblank source lines keep original diagnostic positions (see per-file proof).

X07165: actual original compilation fails three C2099 initializers because
the selected modern NT type boundary suppresses original ntdef.h's macro.
Consolidate the existing duplicate definitions in wshimdb.c and B ntrtlp.h
into B's existing opennt_support_types.h, using original generic ANSI/Unicode
initializer semantics. Both already consume that interface through nt.h;
do not include ntrtlp's private PEB aliases into WOW. No outer dependency,
new header or copied algorithm. The fixture uses the existing SDK ANSI_STRING
shape for the restored OEM_STRING declaration.

- X07166: Modern SysWOW64/apphelp.dll export reads stack arguments7/8 and ends ret20h; original6argument source fails C2198 against the current declaration. Native file SHA and disassembly are recorded in apphelp-native.json/apphelp-native-retry-disasm.txt; two NULL optional outputs are the minimal ABI boundary.
- X07167: Production wow32.dll.map imports native ntdll RtlDestroyEnvironment. Isolated actual native destructor accepts HeapAlloc (status0); original virtual allocation exits0xC0000005. Keep three-line heap allocation/status pairing; no global allocator interception.
- X07168: Native RtlOemToUnicodeN to NULL after allocation failure exits0xC0000005 in environment-convert-null.log/.exit. Keep NT_SUCCESS guard and existing rollback; do not overwrite allocation failure or write through NULL.
- X07169: Original USHORT conversion on40002 OEM bytes returnsC00000F0; counted conversion succeeds with80004 bytes (environment-convert-original/counted logs). Restore original declarations/assignments, retain only the32-bit conversion call; original full block deletion was unnecessary.

Native diagnostic processes are test-owned; virtual-allocation destruction and
NULL conversion intentionally demonstrate faults, not production regressions.
The first original-compile exit file was accidentally constant0 due to CMD
expansion during script generation; compiler errors were preserved and a
corrected retry records exit1. The first dumpbin range syntax failed; the
0x-prefixed retry provides the actual disassembly. No guest change.

## Delivery and progress

Cached full build0, dual26 hashes, final environment fixture16/0 and
isolated published-package Product8/8 pass. All3086 source hashes verified,
1746 guest originals unchanged. [Receipt](s23-p91-result.json).
402/429 audited and delivered,27unreviewed;7169/7321 initial points examined,
152unreviewed. Batch reduction1point/17lines; cumulative5986/7671.
Global1340files,798byte-identical,1051nonerror-identical,289different,
2310points/39410lines (deleted32360/added7050). Pending1270 includes all five
proved remaining shell/shim points; none is implicitly approved.
