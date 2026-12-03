# File78: rtlinit.c

Fixed XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89, blob
6ebeb702a753755f12092737569b02ec29f5c908, SHA256
7e4b5ad76819d500d700f0f4325503547351b0ad4ddaeea47f256292e2f1a09b.
Nonerror6points/11lines ->2/6, delta-4points/-5lines. Raw10/23 ->7/20.
Four original DBG exclusions remain; zero unresolved exclusion masks.
Original LF and final LF retained;308 matched nonblank original lines retain
correct diagnostic mapping. No function, declaration group or data table is
omitted beyond the four previously excluded DBG arms.

Restore the original excluded-arm heights at318-321,327-332,349-351,361-363;
retain original #if DBG and #error, remove four now redundant #line directives.
The current product and control-fixture producers both force-include nt.h;
remove the redundant source include without changing bindings. This is not a
new conditional branch or deletion of original code to join diff blocks.

## Complete function and provider review

Both original ANSI capture functions and InitLookaside, AllocLookasideEntry,
FreeLookasideEntry remain whole. Original zone slicing, locking, heap fallback,
zeroing, conversion and free-list algorithms are unchanged. Actual production
WOW32 obj_opennt-user_rtlinit_obj and control_capture_owner use this file.
Existing control-suite cases include wow_user_capture_fixture and
wow_edit_lookaside_fixture; actual SOL exercises original controls.

X07857 retains two existing narrow binding headers in place of private USER
precomp.h; shrinks5->4 lines by removing duplicate nt.h. Original precomp
composes ntosp/ntcsrsrv/usercli and USER product setup. The actual integration
boundary is the native host heap, scratch TEB and process lifetime lock:
RtlAllocateHeap/RtlFreeHeap bind HeapAlloc/HeapFree, pUserHeap binds the host
process heap, and NtCurrentTeb uses the existing scratch descriptor rather
than reading historical fields from a modern Windows TEB. The lookaside
provider binds one process lock and initializes it before original controls;
it owns no pool algorithm. Restoring private USER initialization would replace
this ownership, not merely re-enable an unused declaration. Existing bindings
reuse original LARGE_STRING/LOOKASIDE declarations through multipass headers.
No additional callback, shim or state was created in this batch.

X07858 omits ntimage.h, retaining existing diagnostic mapping. Restoring the
include first fails C1083 because that separate header is not imported. That
alone is not the retention evidence: the full pinned XP ntimage.h was then
supplied at a build-owned include root in both actual compiler profiles.
Both fail C2011 on _IMAGE_DOS_HEADER, _IMAGE_OS2_HEADER, _IMAGE_VXD_HEADER,
_IMAGE_FILE_HEADER and other image structures already defined by SDK winnt.h.
This source uses no IMAGE definitions; modern native headers already own the
host image ABI. No copied header or artificial guard was added to hide those
collisions. Original file is preserved in build/t485-s26/p32/ntimage.h.

## Verification status

Final product and fixture compile-only profiles both exit0. The first fixture
command accidentally attempted a link and failed LNK1561; corrected /c makes
the intended object check pass, with no product change. Failed ntimage trials
are retained separately in product-ntimage/fixture-ntimage logs. Original
header import is a countercheck, not a production build input. Source census
is final-census2; earlier final-census measures the rejected include trial.
Whole-file review complete; cached build/publication/targeted tests pending.
Two residuals remain pending owner retention decision, not automatically
approved by compilation. No original guest changed.

Final P32 cached build0,dual26,controls42/42 and real SOL Options pass;
see [receipt](p32-result.json). Two residual decisions remain pending.
