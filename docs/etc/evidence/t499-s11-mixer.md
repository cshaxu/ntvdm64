# T499 S11 P1 — Shared BIOS macro and mixer gain

Owner requested a Small P after [S10](t499-s10-vga.md). Compare NTVDM64
931ef186e, SoftPC bf6d33f8 read-only and XP SP1 a2f6d7c93. Exclude the
peer's in-flight VGA work. No peer input to any build, unit or runtime.

## Controls and changes

- X04456 now includes X11857. Define vd_text_mode beside vd_page_offset
  after XP 397. It still reads the BIOS mode table. No intervening use.
  The original comment resumes at 178 without a separate directive.
- X08273–X08276 and X12484–X12485. MIDI level zero previously reached
  the WinMM sinks as FFFEFFFFh. A master write only reapplied PCM gain.
  The old physical DMA fixture with the new assertion returned 88.
  Keep the XP WaveOut sink order. Master now updates MIDI before PCM,
  voice and D1/D3 update PCM only, FM writes update MIDI only.
  Both users share the zero-aware product in MixerGain. The two halves
  of the WinMM word receive the same 16-bit value. Keep the existing
  direct FM handle and send the mapper through SetMidiOutVolume.
- X12481–X12483. The existing WinMM owner read and close logic treated
  success (zero) as false. The old object returned 12 on the first
  successful read and write control. Compare to MMSYSERR_NOERROR and
  advance the last owned value only on write success. Capture an external
  change before a new write. Leave a later external change alone on close.
  This ownership check concerns HMidiOut. HFM retains the XP direct setter.
- The fixed objects passed both fixtures. Test all 64 master and FM
  combinations, both handles, explicit master mute, voice independence,
  successful restoration, read and write failures and an intervening
  external adjustment. The tests substitute WinMM endpoints. They do not
  measure a physical synthesizer or claim an integration result.

## Joint review and cost

Replaying the S10 common-arm method with fixed peer bf6d33f8 gives
276 to 278 identical groups, 19 to 18 differing overlaps, 72 to 77 NT
only and 291 to 290 peer only. The video macro and master update now
match. The shared gain expressions match inside a still different mixer
block. WinMM transport and ownership impose local edits. There are
385 unmatched groups against this fixed peer, previously 382.
Do not treat agreement at two anchors as a global count reduction.

XP census excluding guest files and unsupported arms went from 3076
blocks and 33026 changed lines to 3080 and 33067, zero unresolved masks.
Moving the video macro consolidates two blocks. The three MIDI fixes and
two mixer replacements add five. Production Git +25/-24 across three
files, tests +88/-0. No new stored state, transport, device API or
per-sample work. One private function applies the MIDI setting from two
callers. Another calculates gain for two channels. The prior mixer branch
on both handles and duplicate mapper setter are gone. The mapper checks
write success. No performance claim.

Keep the XP CVIDC calibration dispatcher, legacy WaveOut entry and NT
interrupt ownership as reviewed in S10. The peer's independent MIDI
endpoint does not require a public getter here. No text-buffer rewrite.

## Small delivery

[Receipt](t499-s11-results.json). Cached build and dual release passed.
Only ntvdm.exe changed input digest. The staged manifest and 13 images
matched both destinations before and after the checkpoint. Both sound
fixtures passed under spc486 and spc386. The audited selection passed
1076 runs with 200 outside selection. Setup 1433 ms, cached unit builds
276525 ms, execution 144481 ms, elapsed 333590 ms with parallel lanes.
No integration or physical MIDI playback test. Three production files
since S10 Full. P1 delivered at Small. S11 and T499 remain open.

During verification SoftPC independently committed 18306b5d. With that
peer and the same XP and NT inputs, the six standard VGA clipping sites
agree. Common-arm groups are 279 identical, 17 differing overlaps, 77
NT only and 290 peer only (384 unmatched in 47 files). Do not attribute
the separate peer clipping change to P1.
