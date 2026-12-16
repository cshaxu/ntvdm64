# T499 S9 P1 — Shared mirror alignment and Video Seven bounds

The owner approved clipping at group 26, then requested all compatible
alignments, fewer XP differences and Large delivery. NTVDM64 56c9e1b16
and XP SP1 a2f6d7c93. Read-only peer comparison at SoftPC 3402fa57,
refreshed at cdfd43b8. No build or runtime dependency on the peer.
The preceding S8 evidence remains [here](t499-s8-ram.md).

## Shared XP insertion sites

| File | XP line | Alignment |
| --- | ---: | --- |
| c_bsic.h | 100 | Keep the original empty line before the EFLAGS declaration. X00815 absorbs X10596. |
| c_main.c | 40 | Include c_seg.h before c_intr.h. Restore the XP line of the interrupt header. |
| keyba.c | 2791 | Keep the C0 input-port assignment without a redundant inline marker. DIV-359 remains in the host register. |
| nt_sbmxr.c | 245, 287 | Apply PCM gain after each XP WaveOut block. X08275 absorbs X11986. |

The retired IDs were isolated diagnostic lines. Both directives survive
next to their insertions. No CPU declaration, keyboard operation or mixer
call was deleted. The WaveOut order is observable with a non-null handle.
The DMA fixture supplies a volume callback and checks the previous PCM
gain during each write and the new gain on return. Existing null-handle
checks still exercise the ordinary PCM path. This does not test hardware
volume or enable a second playback path.

## Cause and coverage

The standard packed Video Seven painter checked width and height against
the entire window. At (636,476), a 4 by 4 request fits a 640 by 480 bitmap
but only 2 by 2 pixels fit a 638 by 478 window. The old 386 and 486
isolated runs reported (639,479). The new fixture checks (637,477) and
every byte inside and outside the intersection. The original XP fixed
640 by 400 cap rejects valid larger modes and cannot clip partial damage.
No game-specific failure is claimed.

X06105 clips to the visible remainder and the bytes left in the plane.
Reject empty intersections and nonpositive pitch before division and
the decrementing loop. X12473 bounds the final row by the remaining
bytes after one clipped row. The end-of-plane case asks for 4 by 2
with two bytes available. Keep X12456 for programmed stride, X11988
and X11989 for exclusion boundaries. Three unsupported arms unchanged.
XP lines 1351 and 1355 resume at the assertion and height assignment.
The scaled painters use different coordinates. No changes to their
interfaces, resolution selection or native presentation.

## Mirror census

Recomputed with inventory-host-mirror-diffs.mjs and the pinned XP blobs.
The first pass changed only nt_vga.c. Rechecked its preimage from 56c9e1b16 against the
same three excluded arms. Nothing added or retired from the population.
Zero unresolved exclusions. The second block leaves the XP assertion and
return intact. Joining the blocks would replace retained XP lines.

| Measure | Before | After | Delta |
| --- | ---: | ---: | ---: |
| Non-guest files | 1384 | 1384 | 0 |
| Byte identical | 860 | 860 | 0 |
| Identical after exclusions | 1058 | 1058 | 0 |
| Different after exclusions | 326 | 326 | 0 |
| Lexical blocks | 3070 | 3069 | -1 |
| Changed lines | 32996 | 33003 | +7 |
| nt_vga.c lexical blocks | 4 | 5 | +1 |
| nt_vga.c lexical lines | +4/-2 | +11/-2 | +7 |
| nt_vga.c effective blocks | 2 | 3 | +1 |
| nt_vga.c effective lines | +2/-2 | +7/-2 | +5 |

Clipping alone moved the census to 3071 blocks and 33003 lines.
The other four files then removed two blocks with no line-count change.
The five files together went from 193 to 192 blocks and 369 to 376
changed lines. This includes diagnostic mapping. Do not count either
merged directive as a functional deletion.

Production Git +16/-9 across five files. Two fixtures +34/-3.
No new public interface, allocation, state, helper or fallback in
production. Clipping reuses the existing branch and adds a pitch
condition before division. No helper extraction or file moves.
No measured throughput claim.

## Convergence decisions

In the earlier 26-group review, the peer has since aligned groups
5, 6, 8, 13, 14, 17 and 25 in cdfd43b8. These cover CPU text and
spacing, both DAC expressions, UART 0x34 with legacy state translation
and explicit zero gain. Do not repeat those edits here. NTVDM64 uses
PCM for voice and WinMM for MIDI. SoftPC shares the normalized gain
between consumers. No peer snapshot or playback test was run here.

- 21, 22. Keep distinct service boundaries. The retained XP function
  indexes WaveBlockSizes and services WaveOut. A source-only alternative
  adds the forward declaration beside the existing EOI declaration,
  calls DspProcessBlock(Mode) after the copy, replaces the body with
  the peer service variant and restores XP line 2488. Whole-file LF
  SequenceMatcher with autojunk off, including excluded text, gives
  42 to 44 blocks and +280/-206 to +269/-269. This is an alternative
  comparison only. No additional compatibility layer is necessary.
- Keep the existing XP text-buffer size. Dynamic sizing was deferred by
  the owner. Keep the independently reviewed S8 transfer boundaries.

## Delivery

[Final package and test receipts](t499-s9-results.json). Cached host
build passed. Only ntvdm.exe changed its input digest from the initial
clipping package. Verified all 13 images at assets/release and
O:/WINNT/system32 against the final staged package before and after
Full. Both manifests matched. The targeted sound fixture passed, then
both fixtures passed on spc386 and spc486 in the audited checkpoint.
1076 selected runs passed. The other 200 cases were outside selection.
Full passed all 38 gates in 1081435 ms without a retry, including
Win3.0 enhanced mode, Win3.1 standard mode and desktop audio, Win95
desktop audio, W9XFAT and guest LFN. No installed guest changes.
