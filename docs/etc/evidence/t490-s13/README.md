# T490 S13 — CPU40 video dispatch synchronization

## Contract and root cause

The Win95 Mini-Windows edit control requests a narrow caret. Its VGA driver
implements inversion with VGA mask changes. In the selected CPU40 implementation,
`Glue_set_vid_wrt_ptrs` does not update the effective write table. The EGA and
VGA mask shortcuts changed the saved state but called that obsolete binding.
The CPU could therefore continue using an unmasked writer for a masked inversion.

The fixed XP SP1 object
`a2f6d7c93aa4f11efc51147566d5961c59a8ef89` contains these same shortcuts.
This establishes a source-branch omission, not a claim that retail x86 XP
executed this CPU40 path. The existing `SetWritePointers` is the correct common
selector; no Windows-version, driver-name or caret-specific production rule is
needed.

## Implementation and analogous audit

- `base/video/vga_prts.c`: replace the obsolete mask shortcut call with the
  existing selector, one line in place.
- `base/video/ega_prts.c`: the same one-line correction.
- `base/video/ega_writ.c`: invoke the existing rotation selector for both
  nonzero rotation and restoration to zero. Keep the old warning conditional.
  The prior code retained the generic rotation writer on restoration. A selector
  assertion reproduced that omission; it is not the proven wide-caret cause.

Chain, write-mode, enabled-plane, enable-set-reset, logical-function, initialization,
CGA and Video7 transitions were inspected. They already use the selector or
terminate/reinitialize the write path. In particular, changing the old Glue
function globally would incorrectly refresh CGA before its new CPU40 chain state
is established. The repair therefore corrects the two stale callers in place.
No new selector, state, callback, renderer or guest modification is introduced.
Existing exclusion branches remain intact; no diagnostic line directives are
added. The rotation move preserves subsequent source line positions.

## Verification and delivery status

- Final cached full build: `build/t490-s13/build-delivery.exit`, exit 0.
- Final native fixture: `build/t490-s13/native-final.exit`, exit 0. It includes
  1,024 EGA/VGA mask-transition writes and rotation restoration, plus existing
  C-VID read/write, CHAIN2, SAS, guard and negative-control assertions.
- Negative rotation witness before its repair:
  `build/t490-s13/native-before-rotation.log`, exit 1 at the restoration assertion.
- Final package identity: `EEE7E5B0-D870-4DDD-8227-04EA185A2964`.
  The 13 host images were published to assets/release and O:/WINNT/SYSTEM32;
  all 26 hashes match (`build/t490-s13/publication.json`). No addon/tool files
  or guest bytes were published or changed.
- The independently authored `win31_patinvert_probe.asm` tests widths 1, 2, 3
  and 8 at eight byte alignments. `verify-win31-patinvert.ps1` uses an owned
  installation copy and the existing matrix runner, requires normal guest
  lifecycle and independently compares all 1,024 sampled pixels per variant.
  Three final-package variants passed: installed standard driver, original
  Mini-Windows VGA driver, and installed enhanced driver. Total 96 rectangles /
  3,072 pixels, each variant with normal guest exit. See [receipt](result.json).
  Earlier diagnostic runs are not substituted for this acceptance. This does
  not claim a fresh manual run of the Win95 Setup input dialog itself.
- Mirror census and residual ledgers are synchronized (X08363–X08366).
  S13 is closed by the containing P1 delivery. The owner explicitly requested targeted small-five-step
  delivery for this S; no Full rerun is claimed.

## Earlier controlled evidence

`build/caret-mask-investigation` retains the source investigation and original
driver comparison. The same Win31 standard environment with its installed
Video7 driver passed 32/32 rectangles; Mini-Windows VGA failed 31/32. Refreshing
the existing VGA selector corrected all 32 in that diagnostic comparison.
The final reusable test must independently confirm this on the published package.
The first new probe used a relative pixel output path; its missing output was
correctly rejected despite normal guest exit. The multi-variant runner also
needed one shared preparation under its real owner, rather than repeated INI
output or a different owner directory. The final test binds an explicit output
path and prepares once. Failed attempts remain in build/t490-s13, and the
successful first variant was retained rather than rerun.

Native evidence: [final](native-final.log.txt),
[negative rotation control](native-negative.log.txt).
Original Mini VGA SHA256:
`53312ED013BDA513C74E33659F4EE7D1B4F2B1CF1A06AED672432A8FBC4A820A`.

## Mirror accounting

Raw-byte-sensitive comparison against the fixed XP objects, excluding only
proved original error branches, retains newline, EOF and line-directive changes.

| File | Before points / lines | After points / lines | Delta |
| --- | --- | --- | --- |
| ega_prts.c | 0 / 0 | 1 / 2 | +1 / +2 |
| ega_writ.c | 0 / 0 | 2 / 4 | +2 / +4 |
| vga_prts.c | 2 / 6 | 3 / 8 | +1 / +2 |

Non-guest total: 1,417 files, 878 byte-identical; 1,181 identical after exclusions,
236 different, 1,752 points / 32,666 lines. Against the freshly measured batch
baseline: files and byte-identical unchanged; exclusion-identical -2, different
+2, points +4, lines +8. All 1,746 guest sources remain byte-identical.
No unresolved exclusion masks. Full per-file identities are in
[mirror-delta.json](mirror-delta.json), global before/after in
[census.json](census.json).

The preceding summary was stale by 1 point / 4 lines in existing ntstubs.c.
Its actual pre-batch measurement is 18 / 2,224, not 17 / 2,220; this source was
not changed in S13. That accounting correction is separate from this batch's
+4 / +8 and its file row is updated without inventing a new production change.
