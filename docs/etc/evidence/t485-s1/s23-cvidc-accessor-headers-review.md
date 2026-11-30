# S23 P38: CVIDC accessor headers

Fixed XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw objects.
Ordered files137-138. No original guest changes or rebuild.

| File | IDs | Before points/lines | After | Decision |
| --- | --- | --- | --- | --- |
| evidgen.h | X01751-X01753 | 3/8 | 3/8 | Three residual fragments pending, no source edit |
| j_c_lang.h | X01754 | 1/1 | 0/0 | Complete nonexcluded layout restored |

## evidgen.h: three fragments of one provider selection

The unchanged original vector ABI has81 slots. Original egacpu.h declares38
direct getter/setter pairs, then includes evidgen.h. Unconditionally restoring
its macros overrides calls to those original vglob.c functions with Video
table calls into generated SINIT011/012/013 EDL procedures. Original vglob.c's
explicit purpose is external access without EDL context switching for a single
read/write. No new accessor implementation is needed or proposed.

The current real route remains nt_event.c WINDOW_BUFFER_SIZE_EVENT to
nt_mark_screen_refresh to screen_refresh_required to setVideodirty_total.
This branch does not take the keyboard branch's lock. EDL generated accessors
mutate shared r20/r21 while original direct vglob accessors do not. The prior
actual-library controls in r0496-r0499-evidgen-review.json match this same XP
original hash4cff6622d4ac0d20ae626c0233ecefc2d6d7ae2d1e5e35e95b4eaa0b91930b1f:
direct getter/setter preserved both registers and exited0; original unguarded
macros returned correct field values but clobbered both and exited21. This
is actual state mutation evidence, not a newly reproduced whole-guest crash.

X01751 moves the original latch setter before the one CPU_40_STYLE guard and
resets original diagnostic positions. X01752 replaces its old occurrence with
the corresponding position reset. X01753 closes that guard before the original
table-selection macros. Original latch handling and all declarations remain.
The guard prevents both getter and setter macro overrides as one coherent
original direct-provider choice. It does not exclude original declarations or
invent alternate field ownership. Diagnostic resets are not the substantive
retention reason: they accompany the necessary provider-boundary difference.

Restoring the latch setter's original position would split this one guard into
two guards, increasing difference points. Rebinding every vector slot to the
direct functions needs another mapping/prototype adaptation and changes callers
outside this header; it transfers rather than eliminates complexity. Do not
retain the current choice merely because it already exists: retain it pending
owner decision on the demonstrated context-clobber boundary. No new guard is
added in P38 and none of these points is approved retention.

## j_c_lang.h

Original blob ebb7c8ed0dcf955f2795b10589402cfa8700d7f8. The one inserted numeric
line directive has no functional or ABI purpose. Restore all original
nonexcluded bytes and positions; preserve the existing error directive in its
original conditional arm. The proof verifies unchanged meaningful content and
error set, so register declarations, calling conventions and helpers do not
change. No remaining nonerror adaptation or omission.

## Verification

Cached full product build, dual publication/26 hashes and existing real CCPU
CVIDC fixture. This fixture checks81 slots, direct-access values, original
generated-setter negative control and concurrent scratch preservation, plus
its existing video/SAS assertions. Current positive results do not relabel the
historical original-header controls as new runs. The generated production CPU
binding must stay byte-identical. P34 Full28/28 remains the prior checkpoint;
next mandatory Full140files. No full VGA conformance or physical-device claim.
