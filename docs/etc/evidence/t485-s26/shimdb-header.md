# File32: shimdb.h native APPHELP ABI

Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
public/internal/windows/inc/shimdb.h, original lines1803 and1824.
Initial X07476 adds BOOL bMSI; X07477 extends ApphelpGetNTVDMInfo from six
to eight parameters. Initial non-error2points/6lines, no excluded branches.

The live provider is the native x86 APPHELP.DLL import, not a project shim:
tools/build/wow32/templates/legacy-wow-apphelp.def and the @32 alias in
wow32-system-import-abi-aliases.c. The actual caller is
mvdm-host/wow32/wshimdb.c CheckAppHelpInfo. Its two NULL optional outputs
were separately proved and retained by S23 P91; do not infer header ABI
necessity solely from that modified caller.

## Independent provider evidence

Read-only disassembly of C:/Windows/SysWOW64/apphelp.dll, SHA256
642FA1EABBC7ECC9C6B65DF16AE635D7E9CBC6F453F1EF41C6CDD9EBD214EEEF,
export RVA44660, preferred image base10000000:

- 10044683 reads argument6 from [ebp+1Ch]. 1004468A pushes48h, then zero
  and the argument pointer, calling the zero-fill helper. The required output
  allocation is72bytes, not the XP header's68.
- 10044697 reads argument7 at [ebp+20h], and100446A1 tests argument8 at
  [ebp+24h]. NULL outputs are accepted.
- 10044703 returns with ret20h, consuming eight x86 stack arguments.

Complete export/range outputs and invocation status are in
build/t485-s26/shimdb/native-exports.txt and native-disasm.txt. The initial
old dumpbin could not find LINK.EXE; exports.txt records that tooling failure.
The successful checks use MSVC14.43's own dumpbin. No runtime or system file
was modified by inspection.

The actual original_wshimdb product flags and includes compile layout.c with
assertions sizeof(APPHELP_INFO)==72 and offsetof(bMSI)==68 (exit0). Therefore
removing the last DWORD produces68bytes while the provider writes72: a real
output-buffer mismatch, irrespective of the field's unused source name.
The final production wshimdb.c also compiles0. These are bounded ABI checks,
not claims about exercising every appcompat database or dialog response.

## Disposition and minimality

Both points remain pending owner decision. Keep the native declaration and
allocation shape; restoring the six-argument ABI would corrupt the call frame,
and restoring the short structure permits overwrite. Moving the same shape
into a second wrapper/header would merely transfer complexity. No new shim,
queue, state, provider or guest change.

Only add #line1803 and #line1826 after the adaptations to restore downstream
original logical positions. Final2points/8lines, delta0points/+2lines under
the standing small-increment approval. The added lines have no behavior or
binding effect; accumulated batch verification/publication remains pending.

## P8 verification

[Final package receipt](p8-result.json): cached build,dual26,Enum84,real DOS
redirector and DOS/WOW LFN pass. X07476-X07477 remain pending decisions.
