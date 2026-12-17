# T499 S11 P6 — minimizing unilateral changes within functions

Start from [P5](t499-s11-p5-unilateral.md), main 9f7bccbfa, XP SP1
a2f6d7c93. Three independent read-only reviews covered CCPU/CVIDC, SAS
and display. Main traced the remaining device paths, selected changes,
edited and verified the integrated candidate. [Receipts](t499-s11-p6-results.json)
record the build, publication and controls. No change to guest files,
fixtures, peer source or public ABI.

## Decisions from producers and consumers

- N023 and N024. A simulation entry runs the tick and stack check before
  ntthread.c claims the next thread-local jump buffer. The local pointer
  has no earlier user. Bind it where acquired, inside the original NT
  conditional and before the protected region. XP's prologue is restored
  and X00960 retired. Keep X00961 and the cleanup in X00963. Normal
  unsimulation consumes the frame. A Windows exception can bypass that
  exit. The finalizer supplies the exact frame to ccpu386AbandonSimulate,
  which only pops a matching current frame. Popping an arbitrary top
  frame could lose the parent after reentry. See [P62](t495-s17-p62.md).
- N003 and N025. The DPMI binding still has three consumers of debug
  register state. Capture reads DR0–3, DR6–7 and pending status. Apply
  and restore must retain their different effects on pending state and
  resumption. Group capture with the other two at X00852 and restore the
  file ending. X00968 is consolidated. No debug behavior retired.
- N033, X01748. The private vector has static lifetime. Only setup wrote
  its SetCPL slot, always with the same c_setCPL. Initialize that field
  once. Keep setup assigning Cpu.Private on each activation since the
  CPU binding can be cleared independently. Keep public slots, video
  selection and FLAGS/IF/IOPL handling. The vector fixture exercises
  subsequent activation. See [P183](t495-s17-p183.md).
- N083–086, X08273–74 and X12484–85. MIXER_DATA enters MixerDataWrite
  through nt_sb.c. Guest FM writes, device initialization and reset
  already call MixerSetMidiVolume. Master changes must also update the
  FM synth and MIDI mapper, using the raw current FM register. Reuse
  that XP setter, which assigns the same byte again on master changes.
  Remove MidiApplyMixer and restore the XP volume local. Leave the unused
  handle out. Preserve the original master and voice WaveOut logic.
  The gain computation still uses both channels. Do not restore the XP
  handle gate. With both devices closed the guest may explicitly mute.
  SetMidiOutVolume records the setting even then. The subsequent open
  reapplies it, and close restores a prior volume only when the current
  value still belongs to the mapper. See [P1](t499-s11-mixer.md) and
  [P2](t499-s11-p2-midi.md). No performance claim for a register write.

## Rejected reductions

- N026–029. Translation failure on a protected BIOS load can follow the
  retained B1 registration path. [P142](t495-s17-p142.md) established
  the guest-visible widths. XMS also uses standalone validation. A write
  spanning a valid page and a rejected next page must leave the first
  page intact. A single copying pass would change that. Preflight also
  has a constant-time unpaged path. Sharing a page iterator by checking
  paging, CPL and VM again per page adds work there. A lease can outlive
  preparation, so commit must validate the current owner and epoch.
  An unbound location release preserves the handle for its owner. A
  rejected commit consumes its handle. Reacquiring the TLS owner per chunk
  could silently switch sessions. Retain those distinctions. See
  [P179](t495-s17-p179.md) and guest_location_test.c. No edits for
  expression compression alone.
- N055–068. The mode owner can retire a graphics buffer between ticks.
  The text route needs reactivation before paint and dirty publication
  after paint. A queued copy is distinct from a submitted RPC. See
  [P92](t495-s17-p92.md) and [P94](t495-s17-p94.md). Keep the fixed
  backing limit. console_text.c copies full glyph banks, including unused
  rows. The two font selectors may differ. Preserve clearing, both banks
  and split cursor fields. Combining declarations would change only style.
  Unrolling the bank loop duplicates the copy expression.
- N038–045. Queue insertion at the head represents controller replies,
  distinct from the tail's host events. FEh resend can decrement the
  head without a dequeue. Do not infer that every head slot was just
  cleared by removal. Held events must preserve distinct receipts even
  for equal scan codes. Prefix state spans command replies. See
  [P60](t495-s17-p60.md). Keep the saved mouse origin and type because
  restoring a cursor after a page or mode change needs the old address.
- The other [P5 dispositions](t499-s11-p5-unilateral.md) remain in
  force. No proof that every residual line is minimal. These decisions
  follow dependency analysis and prior controls, without a blanket
  restoration or a change to test expectations.

## Inventory

| Mirror | Before | After |
| --- | ---: | ---: |
| c_main.c | 92 (+190/-31) | 90 (+187/-31) |
| ev_glue.c | 3 (+31/-0) | 3 (+30/-0) |
| nt_sbmxr.c | 6 (+33/-16) | 6 (+28/-14) |
| Non-guest census | 3102 / 33181 | 3100 / 33170 |

Both populations have 1384 files, 858 byte-identical, 1056 identical
after exclusion and 328 differing. Same pins and paths. One less
diagnostic line at XP 4833. No exclusion edits. The original tick again
follows the original brace. Line controls at 547, 4843, 765 and 328
still reset the following XP statements. Excluding the one removed
directive gives ten fewer effective changed lines in these groups.
No template change or omission-boundary exemption. Net since pre-T
is +23 points and +169 lexical lines. Product Git change +15/-22.

| 471-pair projection | NT only | Peer only | Same | Different overlaps |
| --- | ---: | ---: | ---: | ---: |
| P5 vs 18306b5d | 85 | 282 | 281 | 23 |
| P6 vs 18306b5d | 84 | 282 | 280 | 24 |
| P5 vs 887c4518 | 85 | 281 | 281 | 23 |
| P6 vs 887c4518 | 84 | 281 | 280 | 24 |

SoftPC independently restored the XP medium VGA bounds at 444. The
master-volume call at XP 244 now differs. Keep the smaller NT solution.
In the CCPU projection the new insertion at 546 and changed insertion
at 545 replace one combined insertion. The separate declaration and
end-of-file insertion disappear. Count the net reduction once.

## Medium verification

Focused runs used both CPU profiles for audio, debug contexts, original
C-VID binding and text rendering. The audio control covers 64 master/FM
combinations, explicit mute, voice independence, closed writes, reopen
and external volume ownership. Its WinMM endpoints are controlled.
The cached build and dual publication passed. Only ntvdm.exe changed
input digest. The new package identity applies to all thirteen members.
The unit checkpoint passed 1078 selected runs. The 216 outside selection
are accounted separately. Monitor controls passed 62 per profile,
including restored debug state and nested input. Both WOW controls
verified frame consumption and reuse, three nested exception exits,
continuation, normal FE return and last error preservation per profile.
No physical synthesizer or Full run in this P. Four distinct production
files since P4 Full. S11 and T499 remain open.
