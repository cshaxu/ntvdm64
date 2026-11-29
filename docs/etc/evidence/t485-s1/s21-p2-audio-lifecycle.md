# T485 S21 P2: queued audio lifetime and DOS DMA output

Question: do the existing original WOW and DOS audio providers complete real
output and preserve pending-buffer/reset/completion lifetime?

Reuse P1's media runner and render-loopback observer. No product source,
original guest, mirror or archive change is needed by the observed results.
The existing independently authored NE probe now plays its tone sequence,
pauses, queues the same prepared header, tests busy close/unprepare, restarts,
resets, waits for buffer return, unprepares/closes and opens/closes afresh.

Candidate lifecycle result, build/t485-s21/p2/lifecycle:

| Operation | Observed |
| --- | --- |
| Pause and second write | Both0 |
| Pending header flags |18: prepared and queued, not done |
| Close and unprepare while pending | Both33, WAVERR_STILLPLAYING |
| Restart and reset | Both0 |
| Returned header |3: done and prepared, no queued flag |
| Unprepare/close and fresh open/close | All0 |

The original WMM32waveOutWrite creates its host header and uses the existing
completion path to reflect flags and release that header. The test observes
the guest-visible completion; it does not substitute a mock callback or claim
an independent Win16 application wave callback. The existing Win16 multimedia
timer callback/userdata/cancellation probe is separately included in Full.

DOS uses an independently authored COM witness for the original SB2 provider
defaults in softpc.new/base/inc/sndblst.h and host/src/nt_sb.c: A220,I5,D1.
It resets/queries DSP, allocates a DMA buffer with no64KiB crossing, plays8kHz
unsigned8-bit mono PCM, acknowledges the real completion IRQ and restores
the guest interrupt vector/PIC mask before normal exit. The same endpoint
observer requires500Hz then1000Hz output. This tests the existing DSP/DMA and
host waveOut providers, not a newly implemented audio path.

Candidate build/t485-s21/p2/dosaudio passes: resetAA, DSP2.01, one completion
IRQ, both rendered frequencies, normal exit0. Callback and device boundaries
remain original. This proves the selected PCM output path, not every FM/MIDI
command, capture device or physical-speaker behavior. Existing MIDI and MCI
query/open/close coverage is retained without calling it synthesized output.

Full gains one guest-audio gate containing real WOW output/lifetime, real DOS
DMA output and the existing Win16 timer callback test. Each completed gate
also writes the existing timing list to completed-gates.json, so an interrupted
supervisor need not lose finished-gate evidence. It adds no scheduler or second
test state machine. The final total is28 gates.

Final delivery under build/t485-s21/p2: cached build exits0 and dual publication
passes26 host-image hash checks. Full against runtime2 is running. Its persisted
completed-gates.json records passing guest-media, Win3.1 standard/enhanced and
Win95 desktop gates. Win95 normal-exit remains the existing approved boundary,
not a repair claimed by audio work. Candidate passes do not close S21.

The final runtime2 guest-audio gate also passes. Evidence under
build/t485-s21/p2/completion-full records:

- audio-media: both rendered tones, lifecycle values
  [0,0,18,33,33,0,3,0,0], normal guest exit.
- audio-dosaudio: both rendered tones, reset170, DSP2.01, completion IRQ1,
  normal guest exit.
- audio-timer: timer16, before37, stop0, settled37, final37, bad0; original
  MMSYSTEM SHA256 4A7378585884E392496C0B62D8FF0C629864204F698CE03B868100A2096F7BDB.

Both output observers report HRESULT0 and two consecutive accepted windows
for each tone. The timer confirms no additional callbacks after cancellation
settles. These are final-package targeted results; remaining Full gates and
commit/push are still required before S closure at that checkpoint.

Final update: the same Full completed28/28 with no failed gates or rerun.
The final package and individual results are preserved in the
[receipt](s21-final-result.json); [closure](s21-closure.md) records the bounded
capability and architecture review.

Code-quality/architecture review: test logic shares the existing runner,
fixture build and output observer; no duplicate product provider, autonomous
guest replacement, inward-layer dependency or new product queue/state exists.
Negative and cleanup checks remain explicit. No unsupported-device skip can
produce an audio pass. Non-guest mirror delta is0points/0lines, with census
1340/801/812/528 files and8192points/45674lines unchanged.
