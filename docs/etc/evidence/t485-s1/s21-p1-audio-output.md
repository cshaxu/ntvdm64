# T485 S21 P1: actual WOW audio output

Question: does the original XP Win16 multimedia path render distinguishable
audio, rather than merely finish a silent buffer or skip an unavailable device?

Reuse the existing independently authored MEDPROBE and its existing media
runner. The probe now sends half a second each of quiet 500Hz and1000Hz PCM
through original MMSYSTEM and WMM32waveOutWrite. The host algorithm and
original guest binaries remain unchanged. The runner requires a real output
device and accepted format, successful open/prepare/write/reset/unprepare/
close, WHDR_DONE and no queued flag. Existing MIDI query/open/close and MCI
waveaudio open/close checks remain; they do not prove MIDI synthesis or MCI play.

No existing output observation helper was found. A small test-only native
observer uses the public default-render WASAPI loopback interface. It keeps
only spectral accumulators, not recorded audio, and recognizes500Hz followed
by1000Hz in two consecutive100ms windows per tone. It requires nonzero RMS,
dominant expected-frequency energy and rejection of the other frequency.
The endpoint is shared: this is not per-process isolation or a physical-speaker
claim. Test execution is serial; do not play competing tones during acceptance.
The runner owns readiness, timeout, process cleanup and exact helper hashes.
No microphone, settings change, driver installation or product code is added.

Observed candidate evidence:

- build/t485-s21/p1/tone: real500Hz buffer and guest lifetime operations pass.
- rendered/rendered2: observer failed to link SDK GUID declarations; no guest
  or product failure was inferred. The final C binding uses exact UUIDs from
  installed Windows SDK22621 mmdeviceapi/audioclient IDL and SDK wave GUID macros.
- rendered3: original guest and host loopback pass; mix format48000Hz,
  two channels,float32; both frequencies recognized in two windows each.

P1 final verification passes under build/t485-s21/p1: cached full build exit0,
independent no-playback control correctly returns failure with zero tones,
all26 dual publication hashes match, and the same media runner against runtime1
observes both rendered frequencies and successful guest lifetime operations.
[Receipt](s21-p1-audio-output.json). Candidate runs are not substituted for
this final-package evidence. Full is reserved for S closure; this ordinary P
uses the affected audio integration test.

Self-review: one shared media probe and runner; no parallel multimedia provider,
product state machine or mirror adaptation. The observer releases COM/audio
resources and retains only measurements. Unsupported endpoint formats and
missing audio cannot become passes. The negative control must fail to find
tones, and the real guest must complete normally as well as produce output.

Remaining S21 work includes DOS sound output and active-playback reset/close
and callback lifetime qualification, relevant final Full registration and S
closure. P1 does not claim complete audio support. Non-guest mirror census
remains1340/801/812/528 files,8192points/45674lines; P1 mirror delta0.
