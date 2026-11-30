# S23 P42 RMM compatibility repair

Owner approval, 2026-11-30: identity-bound reversible RMM.PDR binding in the
existing patch95 tool, with an independently authored compat95 provider.
Keep RMM, Sound Blaster and MIDI installed. Do not modify NTIO/NTDOS or original
media. This is a coupled repair during P42, not another audit task.

## Cause and scope

The live RMM list walk at object1+A98 followed IVT/code bytes repeatedly.
Its initialization requests INT2F/0803; NTDOS BIOS `msint13.asm` explicitly
does not provide that table. Its other initialization query uses DOS AH=52,
then hardcodes 88-byte CDS records and a DPB pointer at CDS+45h. NTDOS uses
71-byte records; +45h is the directory-end field. The live drive8 read was
6620/flags4BF0, while its actual record was 6598/flags5400. The observed
CD-ROM not-ready condition may trigger this path; it is not proof of why a
historical package happened to pass.

The complete producer review also matters: `demgset.c::demGetDPBList` sets
only drive/unit/link fields, explicitly not a live block-device table.
`demGetDpbI` supplies placeholder DriveAddr values. Restoring the CDS stride
alone cannot make those addresses into callable DOS7 device entry points.
The existing compat95 profile already refuses physical hard-disk and absolute
sector I/O; ordinary file operations remain on NTDOS's file-level provider.

Build evidence is under `build/t485-s23/p42`: `rmm-chain-findings.json`,
`win95-chain-trace/cpu-chain.txt`, and
`win95-drive-trace/cds-layout-chain.txt`. The RMM-absent control passes but was
explicitly rejected as a production remedy. The disabling trial was reverted.

## Minimal binding and ownership

RMM input: 13221 bytes, SHA256
`209F29406247807C4193BFC443661A003B69F9391C11BB0B4E4F8A60AEFBE2B0`.
Output SHA256:
`B5D9CA8174402F3E53177FDB714A0069C26400DCAEE7975C6B9952B17474517B`.
Exactly 17 bytes change at file2686/2 and26A9/15. The first query becomes
INT2F/E79C; the separate AH52 query is removed. The private query returns both
initialization views. All LE fixups, object sizes and remaining RMM bytes stay
unchanged. patch95 checks entire input/output hashes and can reverse exactly.

`compat95/rmm.inc` owns the private read-only-layout capability view: 26 slots
with no eligible **raw block mappings**, plus a terminal private DDT node.
This does not claim that DOS drive letters are absent or network drives, nor
that a real DOS7 DDT has been implemented. RMM remains loaded and uses its
original per-drive rejection path. No global AH52 interception, copied CDS
authority, polling, second filesystem or successful fake sector I/O is added.
The paired provider is required; standalone use of the bound RMM is unsupported.

The provider is appended after all existing resident entry points/IOS slots.
Comparing bytes before1352h shows only the existing INIT branch displacement
changes at3Bh/3Ch. Ordinary interrupts still chain through root_dispatch.
APPLY prepares the bound copy before replacing any original, keeps the exact
adjacent RMM recovery file, and rolls back this run's replacements on failure.
UNAPPLY restores it. Neither Microsoft RMM image is added to the repository.

## Verification and delivery state

- Canonical cached addon build completed: compat95 and patch95 compile/link.
  `rmm-build-native.log` records success; the first wrapper's malformed CMD
  echo did not record an exit number, so its exit file is not used as proof.
- `rmm-binding-test/result.json`: pass for identity, exact17-byte scope,
  idempotence, reverse, unknown/missing input and existing/in-place output
  rejection. The original installation input was preserved.
- `win95-rmm-candidate/runtime/matrix-results.json`: real desktop and mode
  witness passed (flags6181, hwnd168); all five DOS window/fullscreen witness
  fields passed. RMM/SB/MIDI retained. Exit1 is the existing accepted boundary,
  not normal zero. The owned q98 copy was removed by the runner.
- Candidate compat95 SHA256:
  `C75064CD5E245474C126EEFFE43DE3D585046141AA918CCD1E698E1E52E55734`.
  The candidate run used the P42 host package plus local addon candidates.
- `rmm-publish.exit=0`: canonical cached addon build/publication passed.
  assets/release and O:/WINNT/SYSTEM32 have matching compat95 and patch95 hashes.
  `rmm-launch-tests.exit=0`: four generated profiles, exact RMM install/remove,
  standalone uninstall and failed preparation regressions passed.
- `rmm-install.exit=0`: actual O:/WINDOWS now has that paired provider/binding;
  its original RMM is retained in the adjacent recovery file. SB/MIDI untouched.
- `win95-rmm-published/runtime/matrix-results.json`: the formal installed-copy
  desktop and five roundtrip witnesses pass, preserving the accepted exit1
  boundary. Host test images use the already recorded isolated UUID derivation
  from the published P42 package; no executable-code changes. Original failed
  runs remain evidence, and passed unrelated gates were not rerun.
- Four additional Win31/Win95 WAV/MIDI gates are now wired into Full. They
  reuse the existing Win16 startup/exit witness and native endpoint observer.
  Existing DOS/WOW audio gates remain. First runs in `audio-new-results.json`:
  Win95 WAV passes, including endpoint tones and two reopen rounds. Win31 WAV
  reports MCI play error320 (output in use); Win31 MIDI reaches open/seek but
  does not complete play before the deadline. Win95 MIDI completes all eight
  MCI operations and accepted retirement, but the endpoint does not recognize
  the expected tones. These are failures, not passes or proved product causes.
  Win31 WAV retry `audio-retry1/win31-wav/result.json` passes with the existing
  witness's startup settling interval: eight MCI operations, two reopen rounds,
  endpoint tones and normal Windows exit. No production audio change; the
  initial failure remains recorded. Endpoint diagnostics now
  distinguish audible energy from the expected spectral match without changing
  the pass threshold. At this intermediate checkpoint Full was30/32, with both MIDI gates outstanding.

### MIDI follow-up, not RMM closure evidence

`audio-retry1/win95-midi` again completed eight MCI operations and accepted
Windows retirement. Endpoint metrics show actual sound: peak RMS0.059563,
16 audible windows, maximum500/1000Hz energy fractions0.570656/0.422139.
The consecutive-window criterion still failed. This is not evidence of silence.
An independent native control using the exact MIDI fixture messages passed
that unchanged criterion (`midi-control.log`, exit0); it does not substitute
for guest execution or prove the criterion stable for every synthesized note.

The next bounded run, `audio-retry2/win95-midi`, used a test-only MCI record
extension to capture guest call timestamps. It completed open/seek but not
play. A read-only frontend frame probe captured an actual guest blue screen,
exception0D at0028:C0001444, caller0028:C002A63C, in
`win95-midi-retry2.bmp`. These addresses identify this occurrence, not a patch
condition or established root cause. `win95-midi-retry2-cpu.txt` contains three
non-atomic post-fault CPU samples; they cannot reconstruct the faulting
instruction's complete entry state. The runtime timed out and its owned
processes were cleaned. No production audio or guest executable was modified.
This additional failure must be investigated rather than accepted by relaxing
the spectral test. Earlier successful startup/WAV and manual audio acceptance
remain their original, narrower evidence; they do not cover this failure.

The build-owned `gp-diagnostic` wrapper records only kernel-mode GP entry
scalars before delegating to the unchanged original exception implementation.
It uses a separate package UUID, never the published runtime. Its first run
recorded reason58 (`FAULT_LOADDS_BAD_SEG_TYPE`, selector27B7), but subsequently
completed both MCI rounds and accepted Windows retirement. Therefore that
record is **not** established as the blue-screen cause. MCI play measured
2260/2747 guest milliseconds; endpoint recognition still failed. A host-clock
recording extension now measures record arrival to investigate timing without
assuming that audible-window counts alone establish clock acceleration.

The formal-package Win31 retry `audio-clock/win31-midi` remains a failure but
has an explained wait: `win31-midi-clock.bmp` shows the original MIDI Sequencer
dialog, "This file may not play correctly with the default MIDI setup."
The call waits for OK. An independent Win16 test helper now recognizes that
exact dialog/title/body and its enabled IDOK button before posting the button
command. It leaves the default mapping and suppression checkbox untouched;
`audio-warning/win31-midi` and `audio-spectrum/win31-midi` acknowledge the
warning, complete all eight MCI operations, and exit Windows normally, but
still fail endpoint recognition. The former's host record arrivals bracket
the two plays by approximately2629/3020ms, versus2362/2856ms guest call times;
this does not support the earlier possible clock-acceleration explanation.
The latter's diagnostic-only dominant bands are390/780/1040/1570Hz, not the
requested500/1000Hz. Those short sounds are not yet attributed to MIDI versus
the warning/system sound. No acceptance threshold changed. The next witness
records the original guest's MIDI device capabilities to establish the actual
mapper/device boundary. `nt_sbfm.c` still requires an FM device or historical
VdmAdlibEmulation provider; current `compat/vdm_control.c` returns
STATUS_NOT_IMPLEMENTED. That is a concrete FM capability boundary, but does
not by itself prove which device this particular mapper selected.
`audio-devices/win31-midi/MIDIDEV.BIN` records mapper(-1,technology5),
Creative Labs Sound Blaster1.5(0,technology1,channelsFFFF), Ad Lib
(1,technology4,channels00FF), and Roland MPU-401(2,technology1,channelsFFFF).
All four capability calls succeed. This attempt also completes both MCI
rounds and normal exit, while the endpoint fails. Its diagnostic records
are56bytes: id/result plus52bytes allocated for capabilities; the original
Win16 structure is actually50bytes because VERSION is WORD, not DWORD.
The witness has been corrected to50byte capabilities/54byte records for the
next run; do not decode this earlier evidence with the corrected stride.
The next single-variable control should select the installed Sound Blaster
MIDI port explicitly, preserving the default-mapper failure as separate
evidence and leaving the real installation's mapping unchanged.
The control `audio-port/win31-midi` successfully selects port0 and completes
ten MCI operations (two open/set/seek/play/close rounds), but still fails
endpoint recognition. This disproves treating mapper selection alone as the
remedy. Source inspection then found `nt_sbdsp.c::DspWrite` discards the
byte in MidiOutPoll. The pinned XP object contains `BufferMidi(data)` there;
commit ec0f49b70 removed it during the PCM import. That original call has now
been restored locally. Existing InitializeMidi/DetachMidi and the MPU path
already own the same BufferMidi provider. No alternate output implementation
or speculative UART change is added. `midi-repair-build.exit` and
`midi-repair-publish.exit` are both0; thirteen binary pairs match. The new
published-package port0 test still fails endpoint recognition. Thus original
restoration is necessary, but not sufficient for playback acceptance.

The isolated DSP trace records172 MIDI data bytes through command38h, with
HMidiOut available. It does not use the unimplemented UART branch. Note-on
and note-off arrivals are separated by about1.2seconds, so they are not already
collapsed by the guest driver. The build-owned diagnostic is not published.

`sound-midi-before.log` demonstrates the next defect in the actual original
nt_sbmid.c assembler: after the final byte of a complete Note On, the captured
WinMM short-message count is0 (fixture exit4). SendMidiRequest stops at
LastCommand, which still points to that command's start. The candidate advances
this existing boundary to aligned/wrapped NextData only when BytesLeft is0,
then calls the same sender. No new state or queue is introduced. The same
fixture now passes immediate Note On/Off, two-byte Program Change, single-byte
real-time message, and wraparound with no premature or duplicate output.
`test/mvdm-host/sound_midi_fixture.c` and canonical sound-midi build target are
included in Full's existing guest-audio gate. This adds one mirror point/five
lines, including its diagnostic-line correction, under the owner's standing
one-point/under100-line approval. Final census and playback were pending at this checkpoint; see final verification below.

The RMM binding itself changes no XP mirror source (0points/0lines), separate
from the MIDI repairs above and P42's five ordered files (-8points/-8lines).
The census after only the BufferMidi restoration is1340/798byte-identical/
891nonerror-identical/449different/6895points/45258lines; nt_sbdsp.c decreases
76points/1356lines to75/1355. The later nt_sbmid.c candidate requires a new
census. This intermediate measurement was not P42 delivery or Full completion;
neither MIDI file increments the ordered audit-file count.

## Final published-package verification

[P42 receipt](s23-p42-result.json) records final cached build0, dual26 hashes, four Win31/Win95 WAV/MIDI gates, explicit SB-port control and existing DOS/WOW audio passes. Default mapper passes without changing installed MIDI configuration. Both Windows tests reopen media twice. Win31 exits normally; Win95 retains accepted exit1. Earlier failures remain in consolidated Full. This proves named playback paths, not all MIDI protocols or all guest exception causes. RMM remains enabled with SB/MIDI.
