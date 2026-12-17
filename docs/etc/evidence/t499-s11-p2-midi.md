# T499 S11 P2 — MIDI gain on MPU reopen

Follow [P1](t499-s11-mixer.md). NTVDM64 cbe40b03a, read-only
SoftPC 18306b5d, XP SP1 a2f6d7c93. No external build or test inputs.

## Production path and controls

nt_sb.c closes the mapper on UART reset and opens it on return to UART.
XP remembers the host volume on open. After an explicit guest mute, a
close restored the original host volume and reopen left the guest audible.
The extended sound-dma-physical control returned 105 on P1. The separate
sound-midi control passed. Its standalone translation unit needed a getter
substitute to link after the change. The DMA fixture links the real mixer.

X12486–X12489 distinguish an untouched device from an explicit zero.
Clear one validity flag per initialization, remember settings even while
closed and use SetMidiOutVolume on reopen after saving the device level.
This reuses its read and successful write tracking. X08273 and X08276
apply the same MixerGetMidiGain at guest updates and mapper reopen.
A reopen does not write FM again. No new transport, per-sample work,
snapshot field or public header. The one extra conditional and flag avoid
overriding an untouched device. No performance measurement or claim.

Both focused candidates returned zero. Check untouched initial volume,
mute, changes while closed, independent FM writes and final restoration
of a changed host baseline. The existing ownership and failure checks
still run. Restore the unrelated deferred completion test's original
exit code 97 before the checkpoint. These are substituted WinMM devices,
not a physical synthesizer or end-to-end guest test.

## Three-way review

Recomputed 471 paired files with the S10 common-arm projection. With
the same peer, identical groups 279 to 280, differing overlaps 17 to 17,
NT-only 77 to 80 and peer-only 290 to 289. XP 329 in nt_sbmxr now
matches including both getters. A new overlap at nt_sbmid XP 309–315
reflects the two initialization paths. Total unmatched 384 to 386.
Do not infer fewer differences from one shared formula.
Host lexical census excluding unsupported arms 3080 to 3084 blocks,
33067 to 33081 changed lines, zero unresolved. Git production +21/-7
and tests +33/-2. Four diagnostic directives included.

## Joint audit disposition

- SoftPC nt_sb.c calls softpc_sb_midi_open and softpc_sb_midi_gain.
  Its nt_sbmxr still contains an XP handle branch before MidiApplyMixer.
  In the inspected peer production sources HFM starts null and no caller
  opens HMidiOut via OpenMidiDevice. Cached GCC x86/x64 device objects
  for 386/486 define that function but no other inspected SB object
  imports it. Both new MIDI service calls are referenced. These caches
  are indicative only. Check final links and callback counts before
  changing dormant XP text.
- NT DmaDataToDsp services live PCM directly. DspProcessBlock still
  belongs to the legacy thread body. StartDspDmaThread has no production
  caller in the inspected tree. The NT release map lists DmaDataToDsp
  and DspServiceTransfer, not StartDspDmaThread or DspProcessBlock. SoftPC calls DspProcessBlock from its
  live reader. Both already use DspTransferBuffer and unsigned DmaDelta.
  The peer S8 static B estimate moves from 73 to 75 sites and 1071 to
  1016 changed lines, leaving retired WaveOut references and raising
  reader complexity from 7 to 12. Compare a live-only inline variant
  without reviving WaveOut against A. Require measured counts, both links,
  partial writes, decrement/wrap, auto mode and snapshot replay. No
  transfer rewrite approved by this review.
- Pair EOI traces across reset, negative count, exit and immediate rearm.
  NT checks an old IRQ after BLASTER
  reconfiguration in the physical fixture, plus negative EOI and partial
  writes. SoftPC dispatches by line and
  restores pending data. Compare delivered bytes and interrupt order
  before sharing any guard. Keep local locks and scheduling. CPU calibration
  bindings, SAS setup and display ownership remain as in S10. No change
  to the deferred column limit. No peer runtime was exercised here.

## Small delivery

[Receipt](t499-s11-p2-results.json). Cached build passed. Only
ntvdm.exe changed input digest. The staged manifest and 13 images
matched both destinations before and after the checkpoint.
Both fixtures passed for 486 and 386. Audited units 1076 passed,
200 outside selection. Preparation 1579 ms,
build 233743 ms, execution 140599 ms and elapsed
286467 ms. No Full run. S11 remains open.
