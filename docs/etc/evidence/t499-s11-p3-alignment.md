# T499 S11 P3 — InPort reads and CGA trace arity

Compare NTVDM64 61ea6af75 and SoftPC 18306b5d against XP SP1
a2f6d7c93. Continue [P2](t499-s11-p2-midi.md) within the owner's
explicit limit of fewer than five new lexical lines and at most two
additional points. Keep the 80-column registration. No peer input to
build, test or runtime.

## Changes

- X12490, mouse.c after XP 112 (inventory insertion at 113). The IOS
  dispatcher passes the existing output byte to the registered adapter.
  Only an empty adapter supplies FFh itself. InPort owns 23Ch through
  23Fh but previously left the byte untouched on 23Ch, 23Fh and data
  indices 3 through 6. Default to IO_EMPTY_PORT_BYTE_VALUE as in SoftPC.
  No new branch, state or adapter. The extended CVIDC fixture on
  the original objects read DEh then 10h and failed at the following 23Ch read
  (exit 1). The fixture binds real handlers to IOS without invoking
  host mouse installation. It checks both IDs, both unused ports and
  all eight data register choices. Valid zero values must override the
  seeded byte. X11404–X11427 stay, 22 physical line references shift.
  24 to 25 points, +24/-0 to +25/-0.
- X12491, nt_cga.c XP 486. Remove an empty seventh argument to the
  six-parameter sub_note_trace4. Matches the peer spelling. The MSVC
  production macro expands to nothing. No repaint behavior change.
  X05168, X05169, X05173, X05176 and X05177 retain CHAIN2 access and the
  registered destination pitch. X12465 and X12466 retain last-cell
  clipping. Keep the eight diagnostic anchors. 15 to 16 points,
  +21/-20 to +22/-21. See [the stride controls](t495-s17-p154.md).
- Both files retain identical #error and #line sequences. Census 3084
  to 3086 host points, 33081 to 33084 changed lines, no unresolved
  masks. Two additions, no XP restoration or existing point retirement.
  Production Git +2/-1, fixture +28/-0. No new path or helper in the
  product. No speed claim.

## Remaining common-arm differences

Replayed the same 471 matched files and common-arm grouping as P2.
Identical 280 to 282, SoftPC only 289 to 287, NT only 80 and differing
overlaps 17 unchanged. Both new groups match at the same XP location.
The counts below group files by subsystem. A group is a source
comparison, not a defect. This is a source triage, not a runtime test
of every candidate.

| Subsystem | Peer only | Differing overlap | NT only |
| --- | ---: | ---: | ---: |
| CCPU and CVIDC | 42 | 5 | 33 |
| Video, CGA, EGA, munge and graph | 77 | 3 | 15 |
| Sound including device headers | 111 | 9 | 15 |
| Remaining devices, BIOS, communications and headers | 57 | 0 | 17 |

### Keep the NT implementation

- c_main, c_page, c_tlb and zfrsrvd. Standalone restart, debug stops,
  translation snapshots and event delivery do not own NT wait and
  atomic event consumption. Keep the CVIDC calibration dispatcher,
  typed generated bindings, and SAS mapping and lease ownership.
  No proof that removing the ev_glue store improves the NT binding.
- nt_cga XP 383, 424 and 437–470. NT registers 80 by 50, even for a
  visible width of 40. SoftPC prepares a matching buffer at paint time.
  NT registration, unregister and re-registration preserve a session
  pointer. Both NT consumers read by registered pitch. The existing
  writable allocator already supports replacement. Changing just the
  stride corrupts subsequent rows. nt_fulsc uses a distinct VGA_WIDTH
  copy buffer. Keep nt_graph's presentation ownership and dimension
  bounds. The selected jazz updater already uses CHAIN2.
- nt_sb, nt_sbdsp, nt_sbfm, nt_sbmid, nt_sbmxr and nt_sound. Keep
  NT service, ownership, partial transfer, IRQ and WinMM behavior.
  Standalone snapshot and restoration require different consumers.
  See [the joint DSP comparison](t499-s11-p2-midi.md). No XP playback
  reactivation or migration of snapshot structures.
- Keep NT serial/printer lifetimes, RTC and keyboard history, DMA
  interfaces, reset handling and real floppy DMA. The peer's non-DMA
  floppy path needs its image backend. Do not import private snapshot
  exports, callback IDs, standalone headers or GCC-only EOF changes.

### Candidates requiring separate evidence

- Planar panning. Pair gfx_updt dirty neighbours, row residues and
  split wrap with vga_prts and the nt_ega/nt_munge sampling changes.
  Test odd pitch, split lines, partial final groups and both scales
  before adoption. Neither a lone register refresh nor an isolated
  painter change implements that behavior.
- Underline. SoftPC samples the VGA underline row and attribute.
  NT's VGA publisher emits two-byte cells. The frontend currently
  gets underlining from flagged three-byte cells and uses the final
  font row. Refresh alone has no matching VGA consumer.
- PIC. Standalone withdrawal clears the CPU pending bit. NT CCPU
  host_clear_hw_int is empty. Check pending, withdrawn and reasserted
  IRQs with concurrent delivery before moving the PIC branch.
- InPort repeat initialization and PIT channel 2. Test a second reset
  after motion, latched buttons and gate changes. The peer resets
  extra history and selects a low initial gate. NT uses the host
  speaker path. The new read test does not establish reset behavior.
- BIOS disk geometry. Pair DH, maximum head and cylinder translation
  if a production backend exposes translated CHS. Test 1024 cylinders
  and heads 15/16 and 127/128 before removing the masks.

## Small delivery

[Receipt](t499-s11-p3-results.json). Cached build passed. Only
ntvdm.exe changed input digest. Both manifests and 26 deployed images
matched staging before and after the checkpoint. CVIDC and planar
checks passed under both profiles. Audited units 1076 passed,
200 outside selection. Preparation 1435 ms,
build 248082 ms, execution 140373 ms and elapsed
308928 ms. No Full, physical mouse or guest session test.
S11 remains open.
