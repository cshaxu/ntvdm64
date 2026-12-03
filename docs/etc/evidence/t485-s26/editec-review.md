# File62: editec.c

XP blob315c6d8b28544566cca0dd7599b51ef1b1fa80db,
Source/XPSP1/NT/windows/core/ntuser/client/editec.c. Complete file review:
13points/81lines ->4points/58lines, minus9points/23lines. Raw20/136 ->22/132.
All seven original excluded guards remain;3565 nonblank unchanged original
lines retain original logical positions. LF/EOF unchanged.

## Restorations

X07748-X07751 and X07757-X07759: preserve original excluded-body heights
and remove seven redundant diagnostic markers. No new exclusion or branch.
X07752 and X07754: restore PINPUTCONTEXT pInputContext and LPINPUTCONTEXT
lpImc, including original blank line, using the Windows SDK immdev.h from
the existing B compilation environment. This imports the actual SDK pointer
declarations, not a copied XP private structure. The real WOW32 Release
compile parameters accept the restored file (editec-compile.exit0).
Unused declarations are not a reason to omit original code.

## Four residual decisions

X07753 and X07755 remove only the direct fdw31Compat updates. Pinned XP
public/internal/windows/inc/immp.h places that field after the public
dwReserve[3], uSavedVKey, fChgMsg and fdwFlags fields. SDK10.0.22621.0
um/immdev.h INPUTCONTEXT ends at dwReserve[3]; it does not expose fdw31Compat.
The same product compile parameters reject a public-structure access with C2039
(imm-private-field.exit2), while the restored pointer declarations compile.
The production precomp binds fpImmGetContext/ReleaseContext/NotifyIME and
composition operations to native IMM. Therefore this is a native-owned HIMC,
not an allocation of the original XP private structure. Reintroducing XP's
struct declaration would merely compile a write outside the public contract;
it cannot establish native object ownership/layout. Original public IMM
operations remain. No fake compatibility field, copied IME state or dummy
lock provider is added. These two private-field omissions remain pending.

X07756: original ECGetControlBrush passes PWND in LPARAM at its foreign-thread
default-color edge. The public host default operation requires HWND. The B
wow_edit_default_control_color implementation preserves original recipient
and thread selection, retains exact recipient/source allocations, and uses
native WM_CTLCOLORSTATIC only when creation facts are absent (ERROR_NOT_FOUND).
Other messages or known facts retain the original default worker; lookup or
borrow errors do not silently select the fallback. The source-linked default
binding fixture verifies conversion, both retained borrows, original path,
rejected lookup, LastError and exception cleanup. A direct native call with
the original PWND is not ABI-equivalent. Keep this one call replacement.

X07760: the appended control finalizer is the C-layout implementation called
by B wow_control_finalize_window through the existing provider. B edit_entry
owns task/borrow admission; C checks canonical control FNIDs and private
allocation state, invokes existing original control bodies with WM_FINALDESTROY,
and verifies FNID_CLEANEDUP_BIT. Uninitialized controls are not instantiated
just to destroy them; already-cleaned and deleted states retain distinct
outcomes. Native DestroyWindow alone does not free these recovered private
control allocations. Moving this provider to F would introduce B->F runtime
ownership, while copying its private layout to B would conceal C coupling.
Original algorithms remain in C; no new finalization state is introduced.
Remove its redundant lifetime include (precomp already supplies the interface)
and autonomous explanatory comments; preserve their rationale here. This
reduces the appended block51->40lines without changing executable statements.

## Verification scope

Source review is complete. Nine whole restorations and partial tail cleanup
passed P26 cached build0, dual26 hashes,42 native control checks and real
SOL Options/launcher completion together with file61. Native control checks and real SOL Options/exit exercise the
affected callers; they do not claim complete East Asian IME compatibility.
Evidence: build/t485-s26/p26/editec.original.c, editec-compile.log,
editec-line-map.json and final-census. The four residuals enter the existing
pending-decision ledger, not a new exception register.

[Batch receipt](p26-result.json) separates source review from final package verification.
