# File56: dlgend.c

Original XP blob76805728f6d9bc3e1fcba8f30e155bea12efcde9,
Source/XPSP1/NT/windows/core/ntuser/client/dlgend.c. This file follows
[file55](dlgbegin-review.md) in the frozen DIR order.

X07698/X07699, X07701/X07702 and X07703/X07704 are line directives around
the three original SYSMODALWINDOWS branches. Preserve all original guards
and their #error exclusions; keep the original body heights1/19/17 so the
retained source naturally resumes at its original positions. Remove the six
redundant markers. No function, declaration or selected original code is
removed.119 unchanged nonblank original lines retain their exact logical
positions; LF and EOF match the original convention.

X07700 (original line76, added3 lines) remains a minimized pending decision.
EndDialog calls NtUserEnableWindow on its owner before writing PDLG.fEnd
and result. The binding in wow_edit_call_bindings.h reaches the native
EnableWindow call boundary; synchronous WM_ENABLE can destroy the dialog.
The retained WND borrow does not guarantee its dialog allocation survives
finalization. The existing terminal flags must be checked before that first
post-callback PDLG write. Moving this into EnableWindow would impose dialog
policy on every generic window call and still not provide the creator's
return decision. No new state or wrapper is needed.

The production-source-linked wow_dialog_end_original_fixture exercises22
cases, including real hidden HWND destruction at ENABLE and each terminal
flag separately/together. It requires FALSE and no result mutation at this
edge, and preserves the original later FOCUS/HIDE/ACTIVATE return behavior.
P23's42-case control suite passed this fixture before the line-only edit;
that is baseline evidence, not final acceptance of this batch. The fixture
uses explicit retained-state doubles and does not prove actual HWND reuse.

Source review complete:7points/9lines ->1point/3lines, reduction6/6.
Six whole restorations verified by P24 cached build0, dual26 hashes,
42 native control cases and real SOL Options modal/launcher completion.
The functional row remains pending owner decision, not automatically approved.
See [final batch receipt](p24-result.json).
