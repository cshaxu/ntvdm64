# File67: getsetc.c

Pinned XP SP1 blob80f807d508f07cd92db35c3995e4cb5055dcd080,
Source/XPSP1/NT/windows/core/ntuser/client/getsetc.c.
Non-excluded difference9points/170lines ->4points/12lines: minus5/158.
Raw difference10/292 ->15/224. The raw point increase separates the two
original excluded bodies from their unchanged surrounding lines; it is not
additional functional adaptation. Both original guards remain.336 matched
nonblank original lines retain their diagnostic positions; LF/EOF unchanged.

## Restored units and integration

X07784: restore the complete original GetWindowData function, lines343-490.
It includes style, extended style, user data, menu/child ID, instance,
window-procedure, parent and WOW-word handling. No copied replacement.
X07781/X07782: restore its original call for negative indices. The B public
selector wow_window_client_try_get_long already rejects those indices before
acquiring a private view. Its caller retains native USER handling; a second
C rejection was unnecessary. The old fixture expecting that rejection was
not evidence that it was required.
X07783/X07785: preserve original excluded-body heights and remove redundant
line markers. No new exclusion condition.

GetWindowData first compiled after restoring the existing XP constants
GWLP_WOWWORDS and WS_EX_VALID50/51/ALLVALID in the B include boundary.
Original rtl/getset.c supplies the two procedure-mapping helpers unchanged.
Its compilation uses the original SERVERINFO declaration, not the EDIT
drawing-context gpsi macro. This is a build binding; no mapping algorithm
or second table is introduced. Original GetCPD remains its existing C owner.
The B public selector and modern window/CPD ownership are unchanged.

The original-function fixture no longer supplies a GetWindowData substitute.
It checks real style/user-data/style-mask/WOW-word results and the B selector's
negative-index refusal. Procedure-map doubles fail if unexpectedly invoked;
they are not evidence of native procedure-table support. The native dialog
probe checks the real dialog slots and the restored private style reader.

## Four residual decisions

X07777/X07778 select wow_dialog_host_get for DWLP_DLGPROC. Original code
requires XP PDLG procedure and CPD ownership; the product uses a real modern
HWND whose procedure token and A/W conversion belong to modern USER.
The retained native probe exercises A/W replacement and destruction, with
an independent recovered DIALOG view. Reading the XP view instead cannot
return the native procedure token. Original code stays in the alternate
branch for its original-layout fixture; no original function is removed.

X07779/X07780 select the same native owner for DWLP_MSGRESULT. The real
dialog procedure and modern dialog manager write the HWND result slot,
not the retained DIALOG.resultWP field. The native probe deliberately keeps
those stores distinct and checks the native result. The selected B binding
uses the public USER API, not an outward callback or a second result store.

These two narrow selections account for all4 residual points/12lines.
The companion #line directives preserve mapping after those necessary
selections; diagnostic offsets are not an independent justification for
keeping the selections. Residual approval remains pending.

## Verification

Source and line-map evidence: build/t485-s26/p27/getsetc-line-map.json and
verified-census. Final cached build, dual publication and targeted controls
and real SOL Options verification are tracked by the P27 receipt. The [P27 receipt](p27-result.json) records cached build0, dual26, controls42/42 and real SOL Options success.
