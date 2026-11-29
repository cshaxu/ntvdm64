# S23 recheck of every reviewed file

Owner criterion: restore original code whenever it does not break MVDM
integration with the modern host. Source-line drift is not a retention reason.
Rechecked all eight fully reviewed files, not just the latest header. Exact
point-level evidence remains in the linked records; this record does not
approve any pending residual on the owner's behalf.

| File | Recheck and concrete effect of raw recovery | Final points/lines |
| --- | --- | ---: |
| dbgdll/dbgdll.c | The three raw definitions use cdecl under the current compiler profile. Native DLL entry and notify callers require stdcall; no prior WINAPI declarations exist in dbgdll.h/precomp.h to supply it. The tested original /Gz build changes CCPU imports and fails25 symbols including argument-bearing cdecl setFS/setGS. Keep the three existing explicit conventions pending; do not add a new thunk layer merely to remove annotations. |3/6|
| dbgdll/excptn.c | Raw field access uses px86 assigned from the actual original non-MONITOR null stub. Real CCPU register/segment operations remain in the original providers. Raw recovery would dereference NULL; a copied context is not live CPU state. Final export also has an actual stdcall caller. Keep20 points pending. |20/66|
| dbgdll/module.c | Raw xxxDbgNotifyNewTask loses stdcall under /Gd; actual caller is WINAPI and DLL export is @8. Keep1 pending. |1/2|
| dbgdll/ntvdmd.rc | Already recovered byte-for-byte XP, including LF and control-Z. Recheck confirms no residual. |0/0|
| dbgdll/segment.c | Raw xxxDbgSegmentNotice loses stdcall under /Gd; actual seven-argument caller requires @28. Keep1 pending. |1/2|
| dos/command/cmd.h | Withdraw line-drift justification. Restore every retained byte at its original line, preserve excluded body extent/#error, delete all eight external directives. |0/0|
| dos/command/cmdconf.c | Real generated guest SHELL/COUNTRY paths must target the loaded package rather than the modern Windows installation. Keep only that B interface/typed include boundary pending; remove two redundant directives. |2/4|
| dos/command/cmddisp.c | Withdraw line-drift justification. Preserve excluded DBG body extent/#error and all retained original bytes/positions; delete all three directives. |0/0|

The explicit source-level convention is necessary under this product's mixed
native DLL/CCPU ABI, not because tests currently expect the annotation. Existing
original register providers are used rather than a project-defined duplicate.
These retained candidates have functional or integration-boundary evidence;
line directives have no independent pending entries.

The separately delivered IRQ fix was also rechecked: the original implementation
interprets a mask as an IRQ number and selects the wrong PIC for0x20. Production
F2 delayed IRQ count1, DMA count1 and actual output pass on the delivered package.
Keep that approved functional repair; this does not claim the rest of nt_eoi.c
was fully audited. Win3.1 original driver installation remains an explicit
manual-acceptance boundary, not a result inferred from the DOS probe.

No additional functional edit is made in this recheck. Diagnostic source/byte
equivalence proofs are static, not new runtime passes. Earlier full-file
counts are not incremented again. First eight files have27 pending residuals
and14 fully eliminated points;1 elimination was already delivered,13 belong
to this local format-only batch. Cumulative reduction14points/33lines.

Detailed evidence: [DLL ABI](s23-dbgdll-abi.md),
[exception registers](s23-excptn-review.md),
[module/resource/segment](s23-dbgdll-small-files.md),
[corrected command review](s23-command-lines-review.md),
[delayed IRQ](s23-p1-delayed-irq.md).
