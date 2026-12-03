# S27 DIR88–92 video source audit

Read-only while P15 Full runs. Fixed XP a2f6d7c93aa4f11efc51147566d5961c59a8ef89, exact Git bytes saved in this directory. No source/test/shared ledger edits, no build or execution. result.json records original blob, source hashes, raw totals, official nonerror controls and individual disposition. No new approval is implied.

|DIR|File|Nonerror points/lines|Recommendation|Delta|
|---|---|---:|---|---:|
|88|egawrtm0.c|4/8|Retain four address expressions|0/0|
|89|egwrtm12.c|10/20|Retain ten address expressions|0/0|
|90|gfx_updt.c|58/138|Retain backing/mark adaptations|0/0|
|91|v7_ports.c|1/2|Retain display-geometry predicate|0/0|
|92|v7_video.c|2/4|Retain mode normalization/completion|0/0|
|Total||75/172||0/0|

## BIOS writers are actual consumers, unlike dormant bulk entries

ega_writ.c:749–780 assigns bios_ch2_byte_wrt_fn/word_wrt_fn to ega_copy_*, ega_mode0_chn_*, ega_mode1_chn_* or ega_mode2_chn_* according to actual CHAIN2 write mode. CPU_40_STYLE still executes these assignments. Its subsequent SetWritePointers selects the ordinary memory dispatch; it does not override these BIOS pointers. Actual video.c:2272/2386/2943 invokes the BIOS pointers for character/attribute and pixel work. SetBiosWrites in ev_glue.c is a definition without a selected call and does not erase that chain.

Thus the four egawrtm0 and ten egwrtm12 changes remain needed despite the CPU40 generated memory providers. Shared storage uses four bytes for each plane address and preserves the address A0 hole. A CHAIN2 address a maps to 4*(a & ~1)+(a & 1). An odd word's second byte is at the next plane0 cell, +8 rather than +4. Restore any of these expressions alone and a real BIOS write addresses another cell/font plane. Keep original algorithms and tables; do not introduce an alternative packed backing to remove local changes. All bulk-only changes were previously restored and are not reintroduced.

## gfx_updt: units and display storage

57 points maintain the same backing contract in real text/compatible-CGA dirty scanning, compact video_copy copying, cursor attributes, repaint and scrolling. The source has several pointer element types, so a uniform textual replacement would be wrong: IU32 advances2 per character, USHORT advances4, byte row strides are4*bpl, while compact video_copy stays two bytes per character. get_chain2_screen_ptr remaps original interleaved display offsets through gvi.h:491; offset0 legitimately remains get_screen_ptr(0), where the mappings coincide. Dirty rectangle scan, wrap/split refresh, CGA alternating scanlines, upward/downward scrolling and text display callbacks were inspected as complete units. Their remaining explicit changes preserve these distinct units rather than new behavior or diagnostic numbering.

X04119 at gfx_updt.c:3830 is separate: SetMarkPointers(4) selects the real CHAIN2 EGA bitmap provider in ev_glue.c:722. Original selector0 selects simple tracking and fails to mark actual EGA cells. It remains one constant change. This selection also agrees with the real shared-layout writer/consumer contract above.

Prior single-restoration controls (indexed by s23-video-entry-review.md and gfx-updt-whole-file-review.json) support the source analysis but were not rerun here. They are not the sole reason to retain changes. This review does not infer that every original scrolling boundary is perfect; it establishes why reverting these particular layout expressions would break current shared storage.

## v7_ports: display width is not CPU addressing

draw_v7ptr halves horizontal coordinates for extended256-color sequential display. vga_seq_mem_mode explicitly changes get_chain4_mode through SR4 CPU memory access changes. get_256_colour_mode is owned by the GC display shift mode; get_seq_chain4_mode by V7 compatibility display configuration. A CPU aperture change alone cannot change a display pointer's coordinate scale. The current two-display-property predicate is therefore necessary; the original predicate couples pointer position to unrelated CPU addressing. Existing independent historical driver observations support this, but no new live driver test is claimed. Keep the one expression rather than another state/callback.

## v7_video: mode identity and completion

The bit7 memory-preservation flag is not part of a V7 mode number. is_bad_vid_mode already masks it, whereas is_v7vga_mode compares raw ranges40–45/60–69. Original BL E7 rejects supported mode67 before setup, despite later video_mode assignment masking bit7. The one mask at the V7 predicate is required and leaves original clear/no-clear handling intact.

ega_set_mode forwards V7 requests and returns before its ordinary mouse_video_mode_changed call. The added completion call in v7vga_extended_set_mode invokes the existing original mouse owner after successful video setup, updating current mode and VirtualX/Y. It does not add a second mouse state machine. Its #line464 only maintains mapping; that directive alone would not justify retaining behavior. Removing the notification leaves mouse extents at the prior mode. The early return and actual state provider were rechecked in current sources.

## Next validation

No changed candidate is proposed for these five files. Reuse effective evidence for identical source hashes rather than running new tests solely for this read-only review. If later neighboring provider changes alter the shared backing, revalidate BIOS writes, text repaint/scroll/cursor, V7 preserve-bit requests and display-pointer coordinates against the final source. New tests must drive genuine providers and must not confuse unreachable generated bulk helpers with the selected CPU/BIOS paths.
