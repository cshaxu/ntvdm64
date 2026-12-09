# S23 P84 WALIAS header review

File348: src/mvdm-host/wow32/walias.h. Fixed XP object
f434718cc4ed76144f9b088ca1d5cf9721bde7ba at
Source/XPSP1/NT/base/mvdm/wow32/walias.h, revision
a2f6d7c93aa4f11efc51147566d5961c59a8ef89.

Nonerror5points/14lines (12added/2deleted) becomes4/13
(11added/2deleted). Raw6/30 becomes7/39: restoring the original excluded
DEBUG branch extent adds blank padding inside the excluded body. Main metrics
exclude that body, but include all retained formatting and diagnostic lines.
The #error remains, selected nonblank/non-line tokens are unchanged, and253
matched nonblank original lines retain their original diagnostic positions.
This is local source verification, not a build or runtime acceptance claim.

## Point dispositions

- X06465: restore original branch extent and remove standalone #line79.
  Fully restored locally; delivery pending.
- X06464 and X06466: retain the explicit B GDI alias declaration and two
  macro bindings, pending owner decision. walias.c::hConvert16to32 reads
  ENTRYWOW.FullUnique through gpGdiHandleInfo, initialized to (PVOID)-1.
  Repository source search finds no assignment of a valid table; wow32.c
  merely declares it. The original table layout explicitly matches private
  ntgdi hmgshare.h. hConvert32to16 assumes a14-bit native index and terminates
  for larger indices. Modern GDI handles require the existing alias owner,
  src/compat/wow_gdi_alias.c; its locked slots preserve native identity and
  reserved pseudo-brush slots. Restoring the original macros would reach the
  unavailable table, not just change diagnostics. Moving the same binding into
  the original conversion functions would add larger mirror replacements and
  not recover the private table. No new provider/table/shim is introduced.
- X06467: retain named call-owned scratch fields in MSGTHUNKBUFFER, pending
  owner decision. Original wmsg16.c:1002-1044 ignores several allocation and
  mapping failures; original1610-1625 dereferences the converted header before
  checking NULL and releases the data pointer read back from mutable message
  content. Current wmsg16.c records actual allocated header/data and successful
  node insertion before the next failure boundary, and releases only those
  acquired resources. ownershipFlags separately distinguishes borrowed text,
  installed text mappings and successful DDE initiator registration. These
  message-specific views overlap in the original union; neither exceeds its
  existing members. Reusing unrelated RECT/POINT fields would only obscure
  ownership and require equivalent caller changes, not simplify the mechanism.
- X06468: retain independent success, DDE conversion pointer and packet-owned
  bit, pending owner decision. ThunkMsg16 returns HWND on success, so a valid
  thread message with HWND0 is indistinguishable from failure without the
  explicit success result. Its lReturn, message fields and union have live
  message meanings and cannot be overwritten with this result. In
  WU32PostMessage, the stack-owned DDECONVERSION is passed through ThunkMsg16
  and remains alive until PostMessage reports acceptance; success transfers
  ownership, failure rolls back only newly tracked pairs. PackDDElParam
  ownership is independent of whether handle conversion produced any pair.
  A local conversion record inside the thunk expires before the post result;
  an unconditional rollback would free accepted receiver-owned handles.
  The three appended fields preserve all original preceding member offsets;
  no guest structure or cross-process ABI is modified.

## Verification scope and next delivery

Source witnesses: walias.c, wmsg16.c, wumsg.c and the B GDI owner above.
Existing focused verification entrypoints are
test/integration/observation/verify-wow-gdi-alias.ps1,
test/integration/observation/verify-wow-copydata-lifetime.ps1 and
test/integration/observation/verify-wow-dde-alias.ps1. Their fixtures cover alias retirement,
partial allocation/unwind, nested borrowed COPYDATA, modified payload release,
HWND0 success and exact DDE pair rollback. Native fixtures do not independently
prove a complete guest application run. No new test run is claimed here.

Only format changed in this file, so it may accumulate with the next complete
file before the required delivery. Four minimal residuals remain unapproved;
original declarations and functions were not omitted by this change.

## P84 delivery

Cached full build0,dual26 hashes,six core groups and Full32/32 passed.
[Receipt](s23-p84-result.json) supersedes local delivery status above.
350/429 delivered; batch-8points/-7lines;42 residual rows pending.
