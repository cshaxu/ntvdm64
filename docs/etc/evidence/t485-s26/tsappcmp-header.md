# File 31: tsappcmp.h / X07475

Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
public/internal/termsrv/inc/tsappcmp.h:129. Original macro reads
USER_SHARED_DATA->SuiteMask and bit TerminalServer. The current seven-line
inline instead queries VER_SUITE_TERMINAL through VerifyVersionInfoW.

## Actual caller and restoration controls

The live caller is mvdm-host/wow32/wow32.c during DLL process initialization:
if terminal services is present, load the host tsappcmp.dll and obtain
TermsrvCORIniFile. The wkman.c occurrence is inside an original block comment;
it is not an additional production caller. No guest mode/version dispatch,
session ownership or callback lifetime is introduced by this header.

Reconstructed the original_wow32 compile command from the actual independent
build.ninja, including FLAGS **and INCLUDES**. Controls are in
build/t485-s26/tsappcmp:

- original.log / original.exit: exact original header fails (2), C2065 for
  USER_SHARED_DATA and TerminalServer at the actual caller, plus C2223.
- original-architecture.log: additionally including the original nti386.h
  fails (2), including SDK collisions for exception registration, CONTEXT,
  floating-point context and Fiber accessors; TerminalServer is still absent.
- current.log / current.exit: existing public-API adaptation compiles (0).
- final.log / final.exit: same implementation with restored downstream
  logical line numbering compiles (0).

An earlier incomplete command omitted Ninja INCLUDES. Its C1083 failure is
kept separately in incomplete-command and is **not** necessity evidence.

## Boundary and decision

The original owner is the private NT architecture header: nti386.h:89 defines
USER_SHARED_DATA. The public SDK already owns modern host context types;
wholesale original architecture-header admission is not a composable solution.
The retained ntdef.h SUITE_TYPE declaration is skipped by its SDK-owned guard.
The enum's TerminalServer value is 4, matching VER_SUITE_TERMINAL (0x10).
The current query tests only VER_SUITENAME with VER_AND, not host version
numbers. It preserves this caller's Boolean suite test through the host API.

Do not restore a private shared-page pointer/enum shim merely to make the
macro text identical. That would add a second binding and private layout
assumption for this sole live query, transferring the difference elsewhere.
Do not restore the complete NT architecture umbrella to satisfy one field.
Keep this explicit host-API boundary pending owner decision; no blanket
claim is made that all original shared-data consumers need replacement.

Final non-error diff 1 point / 9 lines (was 1 / 8): the only new line is
`#line 130` following the adaptation, restoring original logical numbers for
all subsequent declarations. This one-line diagnostic correction is within
the owner's standing small-increment approval. There are no #error branches
in this file. No function behavior or provider changes; full batch build and
targeted final-package evidence remain pending. This is not a restoration.

## P8 verification

[Final package receipt](p8-result.json): cached build,dual26,Enum84,real DOS
redirector and DOS/WOW LFN pass. Residual X07475 remains pending decision.
