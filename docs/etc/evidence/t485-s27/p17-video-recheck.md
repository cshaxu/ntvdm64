# P17 final candidate preflight

Read-only recheck: all five current source SHA256 values still match result.json;
all four proposed restore files and ega_read combined candidate match their
recorded hashes. No candidate has been silently rebased or production-edited.

Actual generated worker build.ninja selects MSVC C /TC /W4 /O2, ANSI,
CPU_40_STYLE/C_VID/CCPU, x86 generated headers. No /WX, /GL or /std:c11 is
present in these objects' actual command parameters. This is the real selected
legacy C ABI, not an inferred x64 or strict ISO C build. No compile executed.

Critical type distinction: IU32 is unsigned LONG, not unsigned INT; IUH is
unsigned INT (insignia.h). Both have32-bit width on this Windows x86 target.
The restoration does not depend on considering int and unsigned long the same
C type: they are not. The byte/word readers' addresses are initialized into
READ_POINTERS whose actual callable type remains IU32-returning; provider
definitions also remain IU32-returning. No direct call through the restored
implicit-int declaration is present, and no returned pointer is narrowed.
The string table call has void return matching its actual provider. Expect
possible legacy pointer-initializer diagnostics; they are not demonstrated
behavioral failure. With separate non-/GL translation units, the changed
local declarations do not rewrite a provider or introduce a call thunk.

Similarly the restored fill_word_ev_glue IU8 declaration only contributes
the symbol address to MEM_HANDLERS, not a direct argument-converting call.
Actual word-fill implementation retains IU16 and the same original table
calling path. This is NOT a claim that IU8 and IU16 function types are
interchangeable or that a direct call through IU8 would be safe; that would
truncate and would justify a repair. No such direct call exists in this TU.

setRead/Write/MarkPointers implicit declarations do result in direct calls,
but return values are ignored and arguments are only zero/three/no argument.
Promoted int has the same x86 argument slot as declared IUH. cdecl is the
unchanged compiler default; no stdcall/fastcall annotation is being removed.

All original exclusion arms remain exact (19/22/25/42/16). Whole insertion
restoration naturally returns original diagnostic positions in cga, ega_prts
and ega_writ. ega_read combined keeps only its mode1 setter insertion followed
by #line898. That resumes the exact original SetReadPointers line after the
new functional producer update. It does not rely on deleting line mappings
from retained blocks. ega_vide remains unchanged.

Conclusion: no newly identified source/ABI obstacle to applying these build
candidates and compiling with the real product parameters. Apply ega_read
combined, not restore-only, jointly with the generated mode1 consumer fix.
Runtime behavior is not yet validated: parent must run the actual register /
updater / SAS fixture and relevant final-package checks. If MSVC rejects an
original declaration, preserve the exact compiler error and repair only that
boundary; do not waive errors or infer success from this static report.
