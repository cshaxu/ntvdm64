# S23: generic VGA write rotation

## Question and identity

Ordered file141 is `src/mvdm-host/softpc.new/base/cvidc/sevid004.c`.
Can X01844-X01846 be restored without breaking the selected x86 VGA writes?
The fixed XP SP1 blob is 45eac7ededaac3e7fddbdac055935f76e89e9bad;
its SHA256 is 2475f9a09749173b9d4dde8b947d20af221ffaed4b0fb1db68ed336270e28959.
Current SHA256 is bcbbdec8d1154a3696d174c7fcd9f0b955522ad8b56f6ac3f4bf263e79ea106d.
Both files have5179physical lines. No#error or#line directives occur.
Raw-byte and nonexcluded differences are both3points/6lines (3deleted/3added).

## Complete-file disposition

| Point | Original/current line | Consumer | Restoration result |
| --- | --- | --- | --- |
| X01844 |3746 |S_2238 generic byte write |Original1407 reads zero instead of rotate1; output0x81818181 fails expected0xc0c0c0c0. |
| X01845 |4305 |S_2241 generic word low byte |Individual1407 restoration fails the low-byte plane assertion. |
| X01846 |4315 |S_2241 generic word high byte |Individual1407 restoration fails the high-byte plane assertion. |

All three currently read1404. The original producer is graphics-controller
register3 in `base/video/vga_prts.c`, which passes its3bit count directly to
`setVideorotate` in `base/cpu/src/evid/vglob.c`. That original setter stores
the IU32 scalar declared in `base/cvidc/evid_c.h`. The selected x86 layout
places its low byte at1404 and its high byte at1407. For counts0..7 the latter
is always zero. The current local one-constant corrections preserve this
original field representation and the existing generated calling convention.
Changing the setter to duplicate values or adding a helper would change more
consumers and would not be a smaller restoration.

The responsibility is programmed VGA rotation; the original limitation is
the selected x86 byte offset; necessity of each exact change is separately
demonstrated by restoring that read. This is not evidence against all original
historical host layouts. No function, declaration or data unit is omitted.
No new branch, state, callback, shim or provider is introduced.

## Evidence reuse and validation boundary

Historical per-point controls are recorded in
`docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r0605-r0607-generic-rotation-review.json`.
Their original SHA256 matches the pinned XP blob. Commit
9ee8efcf765c1529039fa325c04ef33ab8e666a4 contains the historical current file
SHA256 b239bbed52f17d86e5a21a86f1cdac71c98363f4495a8c699efa46d421d17da2.
Fresh comparison proves that only CRLF-to-LF restoration separates it from
the current file. `build/t485-s23/p41/history-proof.json` records that proof.
These negative controls are reused evidence, not newly executed tests.

The existing `cvidc_vector_binding_fixture.c` exercises the real byte and word
providers for rotations1..7 through the original setter. P40's unchanged
version passed before this review; that does not certify unrelated concurrent
audio changes. This review makes no product or test source modification.

## Accounting and follow-up

File before/after3points/6lines; delta0points/0lines. All3 remain qualified
pending owner decisions, not approved retention or original restoration.
No#error exclusion or#line mapping changes. Audit141/429files,1846ordered
initialpoints plus5coupled=1851/7321,5470remaining. Pending468audit+12audio=480;
approved0. Delivered progress remains P40 until the next receipt.
P40 cumulative reduction remains1383points/1776lines. Its tested population
is1340files/800byte-identical/888nonerror-identical/452different,
6832points/43938lines; this file contributes no delta. Concurrent audio
source/package statistics are separate and must be reconciled at delivery.

## Final P41 delivery

The review-time pending-delivery counts above are superseded by the [P41 receipt](s23-p41-result.json). Cached build, dual26 hashes, actual CCPU/SAS regression and Win31 window/fullscreen roundtrip with normal exit passed. Final batch census is6904points/45267lines;145files delivered. This does not approve retention or claim unused bulk routines correct.
