# T485 S21 closure

Audio output and lifecycle are verified on the final published runtime2.
[P1](s21-p1-audio-output.md) establishes real rendered output and a silent
negative control. [P2](s21-p2-audio-lifecycle.md) adds queued-buffer lifetime,
DOS DMA output and the permanent guest-audio Full gate.
[Final receipt](s21-final-result.json).

Original WOW MMSYSTEM produces the expected 500Hz then1000Hz sequence.
Paused requeue exposes prepared/queued flags18; busy close and unprepare
return33. Restart/reset returns the header with flags3, followed by successful
unprepare, close and fresh open/close. Original DOS SB2 reports DSP2.01,
produces the same rendered tones through DMA and completes IRQ1 before normal
exit. The existing Win16 timer test verifies callback userdata and cancellation:
37 callbacks, stop0, settled37, final37, bad0.

Cached full build and dual26 host hashes pass. One uninterrupted final-package
Full passes28/28, including Win3.1 standard/enhanced and Win95 desktops,
fullscreen round trips, SOL Options, LFN, audio, input/lifecycle and real
DOS4GW/NESticle menu rendering plus Escape hide/restore. The temporary suspicion
that the supervisor disappeared was disproved by CIM identity; no restart or
duplicate Full was performed. Win95 normal-exit retains its approved boundary.

Self-review: all changes extend existing tests/build registration. Product
source, original guest binaries and source mirrors are unchanged. The shared
runner owns its isolated runtime and output observer; no second audio provider,
product queue or state machine is introduced. Actual endpoint PCM output is
proved, not physical-speaker behavior or input capture. Existing MIDI/MCI
query/open/close results are not claimed as complete synthesized-output support.

Non-guest census remains1340 files,801 byte-identical,812 identical after
error exclusions,528 different,8192points/45674lines; all P2 deltas are zero.
These are inherited counts for unchanged mirror trees. S22 refreshes the
census rather than treating them as a new audit. All159 migration directories
remain complete; T485 stays active through S22-S25 mirror audit/simplification.
