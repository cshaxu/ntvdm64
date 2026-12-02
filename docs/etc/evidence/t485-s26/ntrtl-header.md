# S26 file42: ntrtl.h

Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89; public/sdk/inc/ntrtl.h.
Nonerror21/159 ->13/132; reduction8points/27lines. Four original excluded arms preserved;1993 unique original logical line checks,0 mismatches.

| Point | Original line | Old removed/added | Actual controls | Final disposition |
| --- | ---: | ---: | --- | --- |
| X07560 | 164 | 0/2 | RTL x86/service x64 pass; actual CCPU build C2373 | existing explicit NTAPI retained; pending owner decision |
| X07561 | 254 | 0/1 | x86: pass; x64: pass | restored, batch pending |
| X07562 | 268 | 0/1 | x86: pass; x64: pass | restored, batch pending |
| X07563 | 2437 | 0/1 | x86: pass; x64: pass | restored, batch pending |
| X07564 | 2443 | 0/1 | x86: pass; x64: pass | restored, batch pending |
| X07565 | 3717 | 35/1 | x86: build\t485-s26\ntrtl\include\ntrtl.h(3717): error C2011: '_RTL_USER_PROCESS_PARAMETERS': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winternl.h(165): note: see declaration of '_RTL_USER_PROCESS_PARAMETERS'; x64: build\t485-s26\ntrtl\include\ntrtl.h(3717): error C2011: '_RTL_USER_PROCESS_PARAMETERS': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winternl.h(165): note: see declaration of '_RTL_USER_PROCESS_PARAMETERS' | SDK conflict, residual pending owner decision |
| X07566 | 4015 | 8/1 | x86: pass; x64: build\t485-s26\ntrtl\include\ntrtl.h(4018): error C2143: syntax error: missing ')' before '('; build\t485-s26\ntrtl\include\ntrtl.h(4018): error C2059: syntax error: ')' | complete original signature with macro-safe declarator; pending owner decision |
| X07567 | 4037 | 8/1 | x86: pass; x64: build\t485-s26\ntrtl\include\ntrtl.h(4040): error C2143: syntax error: missing ')' before '('; build\t485-s26\ntrtl\include\ntrtl.h(4040): error C2059: syntax error: ')' | complete original signature with macro-safe declarator; pending owner decision |
| X07568 | 4046 | 8/1 | x86: pass; x64: build\t485-s26\ntrtl\include\ntrtl.h(4049): error C2143: syntax error: missing ')' before '('; build\t485-s26\ntrtl\include\ntrtl.h(4049): error C2059: syntax error: ')' | complete original signature with macro-safe declarator; pending owner decision |
| X07569 | 4055 | 7/1 | x86: pass; x64: build\t485-s26\ntrtl\include\ntrtl.h(4058): error C2143: syntax error: missing ')' before '('; build\t485-s26\ntrtl\include\ntrtl.h(4058): error C2059: syntax error: ')' | complete original signature with macro-safe declarator; pending owner decision |
| X07570 | 4074 | 15/1 | x86: build\t485-s26\ntrtl\include\ntrtl.h(4049): error C2084: function 'PVOID RtlSecureZeroMemory(PVOID,SIZE_T)' already has a body; x64: build\t485-s26\ntrtl\include\ntrtl.h(4076): error C2084: function 'PVOID RtlSecureZeroMemory(PVOID,SIZE_T)' already has a body | SDK conflict, residual pending owner decision |
| X07571 | 4296 | 0/1 | x86: pass; x64: pass | restored, batch pending |
| X07572 | 4313 | 0/1 | x86: pass; x64: pass | restored, batch pending |
| X07573 | 6553 | 5/1 | x86: build\t485-s26\ntrtl\include\ntrtl.h(6553): error C2011: '_MESSAGE_RESOURCE_ENTRY': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(21823): note: see declaration of '_MESSAGE_RESOURCE_ENTRY'; x64: build\t485-s26\ntrtl\include\ntrtl.h(6553): error C2011: '_MESSAGE_RESOURCE_ENTRY': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(21823): note: see declaration of '_MESSAGE_RESOURCE_ENTRY' | SDK conflict, residual pending owner decision |
| X07574 | 6561 | 5/1 | x86: build\t485-s26\ntrtl\include\ntrtl.h(6561): error C2011: '_MESSAGE_RESOURCE_BLOCK': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(21832): note: see declaration of '_MESSAGE_RESOURCE_BLOCK'; x64: build\t485-s26\ntrtl\include\ntrtl.h(6561): error C2011: '_MESSAGE_RESOURCE_BLOCK': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(21832): note: see declaration of '_MESSAGE_RESOURCE_BLOCK' | SDK conflict, residual pending owner decision |
| X07575 | 6567 | 4/1 | x86: build\t485-s26\ntrtl\include\ntrtl.h(6567): error C2011: '_MESSAGE_RESOURCE_DATA': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(21838): note: see declaration of '_MESSAGE_RESOURCE_DATA'; x64: build\t485-s26\ntrtl\include\ntrtl.h(6567): error C2011: '_MESSAGE_RESOURCE_DATA': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(21838): note: see declaration of '_MESSAGE_RESOURCE_DATA' | SDK conflict, residual pending owner decision |
| X07576 | 7135 | 8/1 | x86: build\t485-s26\ntrtl\include\ntrtl.h(7135): error C2011: '_OSVERSIONINFOA': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(21844): note: see declaration of '_OSVERSIONINFOA'; x64: build\t485-s26\ntrtl\include\ntrtl.h(7135): error C2011: '_OSVERSIONINFOA': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(21844): note: see declaration of '_OSVERSIONINFOA' | SDK conflict, residual pending owner decision |
| X07577 | 7144 | 8/1 | x86: build\t485-s26\ntrtl\include\ntrtl.h(7144): error C2011: '_OSVERSIONINFOW': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(21853): note: see declaration of '_OSVERSIONINFOW'; x64: build\t485-s26\ntrtl\include\ntrtl.h(7144): error C2011: '_OSVERSIONINFOW': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(21853): note: see declaration of '_OSVERSIONINFOW' | SDK conflict, residual pending owner decision |
| X07578 | 7162 | 26/1 | x86: build\t485-s26\ntrtl\include\ntrtl.h(7162): error C2011: '_OSVERSIONINFOEXA': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(21871): note: see declaration of '_OSVERSIONINFOEXA'; x64: build\t485-s26\ntrtl\include\ntrtl.h(7162): error C2011: '_OSVERSIONINFOEXA': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(21871): note: see declaration of '_OSVERSIONINFOEXA' | SDK conflict, residual pending owner decision |
| X07579 | 7539 | 0/1 | x86: pass; x64: pass | restored, batch pending |
| X07580 | 7540 | 0/1 | x86: pass; x64: pass | restored, batch pending |

## Call-chain and ABI evidence

X07560: SDK winnt.h already declares RtlFirstEntrySList with NTAPI. Restoring the original redeclaration inherits that convention in the actual x86 environment compilation. A real-flags object taking the NTAPI function pointer compiles and dumpbin shows _RtlFirstEntrySList@4 (build/t485-s26/ntrtl/abi-symbols.txt). This control did not cover the CCPU compilation context: actual full product build fails C2373 in add/aam/and/aad/aaa/aas. Therefore X07560 restoration is withdrawn; existing explicit NTAPI retained. The RTL control is evidence of a narrower successful context, not general ABI equivalence.
X07566-69: SDK winnt.h defines function-like macros mapping these operations to memcpy/memmove/memset. Restored original declarations expand macros and fail actual x64 service compilation; x86 passing controls do not select this branch. Parenthesizing the declaration with the calling convention inside the parentheses preserves original types/NTAPI and avoids macro expansion, leaving existing call-site macros unchanged. Four original signature bodies recovered; each residual4lines instead of9/9/9/8. Initial candidate put NTAPI outside parentheses and failed C2059; corrected candidate passes x64. No global undef, conditional or new shim.
X07565 and X07573-78 conflict directly with external SDK structures, not private project duplicate owners. X07570 duplicates the SDK inline secure-zero body (C2084). Retain the minimal existing omission; do not alter shared host SDK declaration ownership to hide conflicts.
X07561-64/571-72/579-80: restore original excluded physical extents and retain original error arms, eliminating redundant line directives.

## Verification state

Controls: real x86 RTL environ.c and x64 service build parameters. Combined candidate x86 passes; corrected macro-safe candidate x64 passes. Final product build/publication/targeted tests pending. Original guest, mvdm-host and lib-nxvm unchanged. No Full until99 files.

First product build failed X07560 in CCPU units; build/t485-s26/p12/build-attempt1.log retained. Corrected13/132 supersedes trial12/130; no failed package published.

## Final P12 verification

[Receipt](p12-result.json): final product build, dual publication and targeted
tests pass. Thirteen residuals remain pending owner decision.
