# S26 file46: btnctl.c

Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89, windows/core/ntuser/client/btnctl.c.
Nonerror15points/73lines ->13/69. No excluded arms. Two local restorations await final-code build/publication/targeted delivery.

## Original-first evidence

The original WM_NCDESTROY/WM_FINALDESTROY calls Unlock on pbutn->spwnd and frees the state. Native USER callbacks can synchronously destroy the control during color, capture, focus and parent notification. The enclosing wow_button_scope retains BUTN allocation until the outer invocation returns; this does not keep its cleared spwnd valid. Test wow_button_dc_fixture invokes real HWND callbacks and original ButtonWndProcWorker cleanup. It is a boundary fixture, not full guest acceptance.

X07607 (+44, original15): DLL attach in tools/build/wow32/templates/wow32-dll-entry-bridge.c registers the original-layout BUTNWND accessor and button atlas provider. B owns GDI allocation/free; C supplies private OEMBITMAPINFO layout and original style interpretation. Modern USER does not expose original gpsi bitmap storage. Restoring only btnctl removes both link providers; moving private layout back into B violates its inward boundary. Original kernel-wide atlas initialization is not an equivalent local client provider. Preserve this existing narrow boundary pending owner decision; no duplicated atlas or algorithm introduced.

## Single-point restoration controls

All fourteen restored-point source candidates compile and link using actual native fixture flags. Current control returns0. These runs precede final combined-code verification.

- X07608, original264, -0/+2: restoration exit1; retain pending owner decision.
- X07609, original272, -0/+2: restoration exit99; retain pending owner decision.
- X07610, original294, -1/+1: restoration exit1; retain pending owner decision.
- X07611, original301, -1/+2: restoration exit1; retain pending owner decision.
- X07612, original610, -0/+2: restoration exit1; retain pending owner decision.
- X07613, original643, -0/+2: restoration exit1; retain pending owner decision.
- X07614, original676, -0/+2: restoration exit1; retain pending owner decision.
- X07615, original680, -0/+2: restoration exit1; retain pending owner decision.
- X07616, original690, -0/+2: restoration exit1; retain pending owner decision.
- X07617, original701, -0/+2: restoration exit99; retain pending owner decision.
- X07618, original753, -0/+2: restoration exit1; retain pending owner decision.
- X07619, original1234, -0/+2: restoration exit1; retain pending owner decision.
- X07620, original1796, -0/+2: restoration exit0; restore; final combined delivery pending.
- X07621, original1894, -0/+2: restoration exit0; restore; final combined delivery pending.

X07608/612/618/619 expose c0000005 at dead DC/capture/text/paint entry. X07610/611 fail DC release assertions. X07613 sends a notification after destruction. X07614/615/616 disturb foreign capture after destruction. X07609 and X07617 reach explicitly unimplemented PaintRect and _GetNextDlgGroupItem boundaries (exit99); this proves continuation beyond the intended stopped path, not a claimed measured access violation. Source continuation uses the cleared/dead control and should stop while preserving required unlock.

X07620: WM_SETTEXT cleanup can continue to the native text failure path and RepaintButton; its DC acquisition already rejects cleared spwnd. X07621: ISBSTEXTOROD reads the retained original style bytes; temporary paint flag is reset, and the same RepaintButton guard prevents painting. The retained invocation owns the data until return. Their individual controls pass, including the existing color-cleanup and UI-state-cleanup cases. Restore both rather than treating speculative safety as necessity. Final published guest/control tests still required.

Evidence: build/t485-s26/btnctl/{comparisons.json,current-run.log,X07608-run.log,...,X07621-run.log}; exact candidate source/object/executable identities retained there. Initial sandbox CMake compiler ABI probe failed C1902; normal host build passed. Failed environment logs preserved separately. No guest, lib-nxvm or main-tree changes.

## Final P13 verification

[Receipt](p13-result.json): final combined product build, dual publication and native/guest control tests pass.
749 original logical-line checks pass. Thirteen residuals remain pending owner decision.
