# S23 P63 error-dialog original callback restoration

Question: can the complete nt_error.c regain original code without breaking
the standalone host's thread or dialog boundary? The fixed XP blob is
03401b1a7138401fc55f790dba59510b1fe3369f. The
[point record](s23-host-error-points.json) records hashes and dispositions.

File287 starts at10 nonerror points/16 lines and ends at4/8: -6/-8.
Raw unmasked17/45 becomes11/52; seven original exclusions are unchanged.
No guest changes or new architectural dependencies.

## Restored units

X05249/X05252 restore both the original ErrorDialogBoxThread declaration and
definition. The selected Win32 compile row used default cdecl but changed
these two signatures to WINAPI and selected OPENNT_HOST_CREATE_THREAD_ABI.
That is not proof that the original cannot work. Existing thread_start_compat.h
already selects a cdecl bridge without that define. Both entry kinds use the
same create_bound, owner binding, failure handling and finish_owner chain in
compat/thread_start.c and lib-win32/thread/thread.c. Remove the one define
from profile_15, whose only source consumer is nt_error.c. The sole CreateThread
in this file targets ErrorDialogBoxThread; the synchronous call remains valid.
No new thunk, callback storage or second lifecycle is added.

X05248/X05250/X05251/X05256 restore four original line positions, retaining
the extent of excluded bodies. No selected function or data is omitted.

## Minimal residuals and evidence

- X05247 and X05255: explicit WOW hard-error declaration and call. The original
  invocation sends STATUS_VDM_HARD_ERROR, four private parameters, two Unicode
  descriptors and encoded button slots to the NT hard-error service. The
  standalone executable has no original WOW CSRSS peer. The actual supplied
  endpoint is ntvdm_present_hard_error, bound at execution startup through the
  existing compat dispatch. wow_hard_error_dialog.c validates this exact
  private ABI, decodes source button slots and owns the modal dialog. A raw
  NtRaiseHardError call does not enter that standalone provider or its session
  lifetime. Preserve the explicit modern-host service boundary; do not rename
  an OS API globally or move the same adapter into a forced build macro merely
  to hide a diff. No new OS-call experiment is claimed by this review.
- X05253: ordinary DOS uses the DOS dialog provider even when RMB_EDIT is absent.
  H033 recorded a real COM1 warning terminating the worker with error120 via
  the WOW provider; original routing is therefore not harmless. The existing
  h033-startup-repair.md records final-package ignore/continue and terminate
  controls. This generic DOS/WOW distinction is not a COM1 special case.
- X05254: MvdmDosFaultDialog transfers modal input ownership to the existing
  frontend before invoking DialogBoxParamA, and restores it only for a
  non-abort result. The original OS call alone cannot release capture held by
  the separate frontend process. console_services.c preserves the real return
  value, abort semantics and failure; console_frontend_test.c exercises the
  modal operation. This is the explicit cross-process input boundary, not a
  substitute dialog or fabricated reply.

Four residuals remain pending owner disposition; restoration/verification is
not approval to retain them. Thread signatures are not among those residuals.

## Progress and verification

287/429 files reviewed;5256 ordered+7 coupled=5263/7321 initial points examined,
2058 unreviewed. Global non-guest1340, byte-identical797, nonerror-identical992,
different348,3758points/41868lines. Prior delivered reduction4531/5203;
this local batch6/8, combined4537/5211. Pending727audit+12audio=739.
Original guest1746 unchanged. Final cached build0, dual26 hashes, thread lifecycle, Product8/8 and real
Win31 enhanced desktop/fullscreen/normal exit passed. Last Full280, next290.

[Delivery receipt](s23-p63-result.json) preserves final-package identities. All3086
source hashes reconciled; guest1746 exact. The existing shared thread suite
covers actual cdecl/WINAPI entry, binding, rollback and terminal unbinding;
this batch does not claim a newly exercised interactive RMB_EDIT error dialog.
