# File55: dlgbegin.c

Pinned XP object d30c3f8be4bbffbd3f8d3e34a57f4476dbac3cac, original path
Source/XPSP1/NT/windows/core/ntuser/client/dlgbegin.c. P23 continues the
frozen DIR order after integrated P22; no original guest changes.

## Point dispositions

| IDs / original lines | Before lines | Disposition and concrete evidence |
| --- | ---: | --- |
| X07682-X07683 /157-158 |3|Restore outside-arm original bytes. The original disabled GetCharsetFromResourceLang arm remains #if0/#error. Original-height replacement removes both internal line markers and the redundant post-endif reset. No functionality justifies these markers.|
| X07684-X07685 /667-668 |3|Same treatment for the original DBG style warning; original guard and error remain.|
| X07686 /853 |2|Retain pending decision: DS_CENTERMOUSE consumes gpsi->ptCursor, but the standalone dialog context is a local captured view, not XP's continuously updated USER shared information. wow_native_dialog.c reads real GetCursorPos at this placement edge, after prior callbacks; an earlier snapshot is not equivalent. No second placement algorithm.|
| X07687-X07688 /1002-1004 |9 ->8|Restore the original condition line; put the additional scope brace on its own line. Retain the remaining cleanup pending decision: the modern creator has already allocated a real HWND when ValidateDialogPwnd promotion fails. Original goto only releases font/menu and leaves that window alive. The creator fixture injects this failure and requires exactly one DestroyWindow. Clear hMenu because attached-menu destruction belongs to the window; keep the existing shared failure label.|
| X07689 /1041 |10|Retain pending decision: assigning the retained private PDLG.lpfnDlg does not install a procedure into the modern USER dialog. wow_dialog_slots.c uses actual SetWindowLongA/W(DWL_DLGPROC). LastError distinguishes a valid zero previous value from failure. The fail-slot fixture requires window destruction once, without a second menu free. No duplicate procedure owner.|
| X07690 /1081 |2|Retain pending decision: root WM_SETFONT can synchronously destroy the dialog. Retaining a borrowed WND allocation does not retain its freed PDLG/font. Check exact terminal state before continuing; do not substitute numeric IsWindow or a new lifetime registry.|
| X07691 /1186 |8|Retain pending decision: GetEditDS enters the registered guest allocation callback. The documented GlobalAlloc/compaction/GlobalNotify chain can enter application code. If the root retired during allocation, the returned segment has not yet transferred to PDLG; release it once before using the existing return label. The allocation-retirement fixture checks no stale PDLG write and one release.|
| X07692-X07693 /1203-1204 |3|Restore line-marker differences at the original DBG child-style warning, preserving original condition and error.|
| X07694 /1265 |3|Retain pending decision: native child creation invokes application creation procedures before returning. The CREATE_CHILD fixture retires the root there. Continuing into parent PDLG accesses after this callback is invalid; reuse the existing terminal flags and return label.|
| X07695 /1287 |2|Retain pending decision: child WM_SETFONT can destroy its parent. The CHILD_FONT fixture proves the parent continuation must stop, while child-only retirement retains existing policy.|
| X07696 /1292 |5|Retain pending decision: WM_GETDLGCODE is a synchronous application callback. Hold its result until exact parent liveness is checked, then store the default-button ID. CHILD_CODE fixture covers retirement before that store.|
| X07697 /1372 |2|Retain pending decision: XP WM_CHANGEUISTATE dispatch also enters the dialog procedure. UISTATE fixture destroys the root before following PDLG.fEnd access. Use the same terminal-state guard, not a separate state machine.|

The retained boundaries reuse actual native API, existing resource ownership
and original return paths. Original dlgmgr.c's finalization and
compat/wow_dialog_finalization_binding.c can release dialog data while the
outer creation call still borrows its WND; delaying all destruction would
change callback-visible lifetime. The checks address this modern-host
integration contract, not a claim that original XP USER has a proved bug.
Promotion/procedure failures, message retirement and allocation handoff are
distinct obligations. Their current guards are the smallest existing local
operations; no new helper, shim, queue, callback or state was introduced.

Source evidence: [XP migration review](../t485-s1/n022-dlgbegin-review.md)
and [original callback-chain audit](../m0-t447-s3-control-source-audit.md).
Current production consumers are WOW32's original dialog creator object and
its compat creation/finalization scope. The existing creator-lifetime fixture
links that actual source object and exercises real hidden HWND retirement;
it does not prove actual guest memory-pressure scheduling or handle reuse.
Native A/W procedure ownership and SOL Options are separate runtime coverage.

## Metrics and verification

Before16points/52lines; final10points/42lines, minus6/10. Three
original exclusion arms unchanged. No function or declaration removed.
LF/EOF retained; all unchanged nonblank original lines must map correctly.
Remaining10rows are minimized pending decisions, not approval to retain.
Whole-file review55/99,376/881initial rows plus13replacement points;
182whole restorations verified,0local restorations,204S26pending
rows,3measurement corrections,505initial rows unreviewed. Actual cumulative
source reduction171points/4128lines. [P23 receipt](p23-result.json) records final cached build0, dual26 hashes,
native controls42/42 and real SOL Options/launcher completion. All1201
unchanged nonblank original lines retain their logical locations. Raw byte
diff16/70 ->14/70; nonerror16/52 ->10/42. Full was not rerun: this is a
line-only targeted batch after the completed P22 Full checkpoint.
