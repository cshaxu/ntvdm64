# File57: dlgmgr.c

Fixed XP blob9dde726a0a75d848e89389629aaf760a7b472b89,
Source/XPSP1/NT/windows/core/ntuser/client/dlgmgr.c. Initial10points/180lines.
Production keeps the original dialog algorithms and the admitted native USER
ownership boundary. No guest, algorithm, ABI, provider or dependency change.

| ID / XP line | Disposition and evidence |
| --- | --- |
| X07705 /221 | Pending: first retained dialog promotion must initialize actual native dialog storage. compat/wow_dialog_procedure_bindings.c preserves the native procedure slot while invoking native DefDlgProc(WM_NULL). XP's private lookaside allocation alone cannot initialize a modern HWND's dialog data. Native-owner probe tests real A/W slots and terminal cleanup. |
| X07706 /497 | Pending: native WM_NOTIFYFORMAT and DWL_MSGRESULT are the actual procedure-owner state. Private resultWP remains zero in the real native-owner probe while messages return nonzero native results. Clearing/reading only the private copy is not equivalent; WM_FINALDESTROY must not re-enter an already retired native HWND. |
| X07707 /505; X08308 /511 | Restore the five original comment lines. Retain native procedure lookup/call pending decision: the real native-owner probe leaves recovered_data.lpfnDlg NULL, while A/W SetWindowLong and CallWindowProc roundtrips invoke the registered procedure and preserve conversion tokens. Original private lpfnDlg/UserCallDlgProcCheckWow does not own that native procedure. The comment restoration splits the former mixed block into two actual blocks; X08308 is its linked continuation, not another discovered issue. |
| X07708 /773 | Pending: xxxCheckDefPushButton sends synchronous button messages before storing PDLG(parent)->result. The keyboard lifetime fixture can retire the exact retained parent during that call. The existing terminal flags prevent writing released dialog data; a borrowed WND allocation is not a live PDLG guarantee. |
| X07709 /937 | Pending: the omitted MB_DlgProc comparison belongs to original USER's private MessageBox dialog. WOW MessageBox/MessageBoxIndirect uses native USER; the retained dialog view does not carry the native MessageBox procedure in PDLG.lpfnDlg. Current code has only the original declaration, no link provider for this private symbol. Restoring a dummy provider or the full old MessageBox implementation would change the existing native integration boundary. Do not claim absence of a consumer alone justifies omission. |
| X07710 /991 | Pending: return actual native DWL_MSGRESULT, as established by the same real native-owner probe; the private resultWP intentionally remains zero. |
| X07711 /1091 | Pending: WM_CANCELMODE can synchronously destroy the modal target. Stop before PDLG accesses using exact existing terminal state. The modal lifetime fixture covers capture cancellation, destroyed targets and original return policy; no extra registry is needed. |
| X07712-X07713 /1123-1124 | Restore: retain the original SYSMODALWINDOWS guard/#error and original body height. Remove the two diagnostic-only markers. |
| X07714 /1451 | Pending: retain the extracted original C providers and the three C-layout admission/finalization operations described below. No equivalent algorithm or provider exists inward; moving them outward merely hides a runtime dependency. |

## Appended providers and rejected relocation

The144 appended lines contain original TellWOWThehDlg, GetEditDS and
ReleaseEditDS from client/client.c, SetDialogPointer from kernel/miscutil.c,
and _GetDlgItem from client/wow.c, with their source attribution in the code.
Their original whole-file paths are not currently selected mirrors. They
are actual C callers' notification, guest allocation/release, pointer mutation
and child lookup providers, not unused copies. The selected algorithms reuse
these source bodies rather than implementing another allocator or lookup.

The three project-authored wow_original_dialog_set_pointer/owned/finalize
operations admit the retained C layout and perform original finalization.
The setter checks the retained extra-byte extent and server-procedure flag
before the original mutation. Finalization preserves idempotent cleanup,
allocation-failure cleanup and WM_FINALDESTROY's application-callback bypass.
The finalization fixture links these bodies and verifies those states.

An unbuilt candidate moved these three operations to F because WOW32
registers their addresses. Full provider tracing disproved that ownership:
compat/wow_dialog_state_bindings.c and wow_dialog_finalization_binding.c
actually invoke them through the existing B-owned table. Their bodies have
C-layout responsibilities, not product orchestration. F ownership would add
B->F implementation dependencies, contrary to ARCHITECTURE. The candidate
and all associated build/test wiring were withdrawn before construction.
Source and symbols remain in C; no new callback, state or alternate path.
This is distinct from the earlier exported combo-information composition.

## Final scale and verification

10points/180lines ->9points/173lines: minus1point/7lines. Two whole marker
restorations, one partial original-comment restoration and one linked split
record. Nine actual remaining blocks have specific evidence and remain
pending owner disposition. Raw diff10/189 ->10/189; excluded body height
changes are not hidden as a claim of raw-byte line reduction.
1180 unchanged nonblank original lines retain logical positions. LF/EOF
unchanged; one original exclusion arm remains. Build and targeted verification
belong to the complete P24 batch with file56; no Full repetition.

P24 final cached build0, dual26 hashes, native controls42/42 and real SOL Options
modal/launcher completion passed. See [receipt](p24-result.json).
