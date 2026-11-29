# Win3.1 Sound Blaster DMA and completion repair

Owner-authorized side repair in T485 S23; original guest binaries are unchanged.

## Physical memory

XP SP1 `Source/XPSP1/NT/base/mvdm/softpc.new/host/src/nt_sbdsp.c`,
blob `2ef226261fef08f9d406a79f8877cc3490bb19f6`, passes the DMA address through
Sim32pGetVDMPointer. In this CCPU composition that reaches c_GetLinAdd and
translates through the current CPU page tables. ISA DMA addresses are physical.
Use the existing dma_system_address and SAS physical byte operations, preserving
the 8237 page and wrapping its 16-bit counter, including decrement direction.
The three single-byte DMA writes consume the same physical-address contract.
No guest version, driver filename, page-table identity or alternate memory
provider is introduced. CPU linear-access functions remain unchanged.

## Completion lock order

DspThreadEntry previously held DspLock while GenerateInterrupt entered the PIC's
IcaLock. On the CPU thread, ica_outb holds IcaLock, dispatches host_EOI_hook,
then AutoInitEoiHook calls DmaDataToDsp and takes DspLock. This is an ABBA lock
cycle in the current host-thread composition. It is distinct from bad samples.

Finish the existing DMA count/address and completion-state updates, release
DspLock, then call the unchanged GenerateInterrupt. No new lock, queue, thread,
callback system or state is introduced. This also prevents an immediate EOI
from seeing or having its new state overwritten by the previous completion.

The real DspThreadEntry regression uses a test-only IRQ sink to inspect the
completion boundary. Before: exactly one notification, DspLock held and stale
completion flags, exit9. After: one notification, no held DspLock, no stale
flags, exit0. This is deterministic source-path evidence of the defect; it is
not a captured deadlock from the owner's process.

## Runtime observations and limits

The owner reports Media Player TADA playback stops after about half a second;
Windows exit music can also stop and hang. These symptoms are not declared
resolved solely from unit tests.

Before the lock change, an isolated copy of O:/w31 with sndblst2.drv in enhanced
mode successfully ran synchronous sndPlaySound. Diagnostic output contained all
27760 TADA PCM bytes, exactly matching the original (zero mismatches); all112
waveOutWrite calls succeeded. Endpoint RMS showed the approximately1.3-second
target section. A no-log MCI waveaudio test also completed10 play/seek cycles
and guest shutdown. Thus the owner hang was not consistently reproduced here.
The first MCI attempt collided with the Windows startup sound and returned
MCIERR_WAVE_OUTPUTSINUSE; the subsequent run yielded five seconds before opening
the device and returned0. A desktop-startup PASS alone was never audio acceptance.

Diagnostic logging/PCM collection was limited to build-owned packages and
removed from production source. The final no-log package must be validated
separately. [Final side receipt](s23-sound-dma-result.json) records cached build, dual26 hashes,
core, DOS/WOW and final-package Win3.1 MCI/lifecycle results. Joint P5 commit and
main-session Full checkpoint remain separate until recorded.

Core coverage: real DSP source and CCPU/SAS; paging off and nonidentity paging,
forward/decrement DMA, page/64KiB wrap, final partial burst and semaphore counts,
two table-write bytes, and the real completion loop's unlocked/committed IRQ
boundary. The test replaces only the completion IRQ sink, not DMA memory access.

Working evidence: build/side-sound-dma/completion-before.txt,
completion-after.txt, pcm-exact.json, pcm-blocks.json, render-metrics.txt,
w31b/runtime-mci2/matrix-results.json and final receipt below when available.

## Mirror accounting

The file changes from XP byte identity (0points/0lines) to12points/42lines,
with no excluded branches. X08205-X08216 are registered in both point and
pending-decision ledgers. DMA contributes10points/40lines; moving the IRQ
notification adds2points/2lines. Existing diagnostic line mappings remain.

## Subsequent owner acceptance

The owner confirms WAV and MIDI now play, but reports rough WAV output and
a stationary progress indicator on a second Media Player play. The same-open
MCI seek/play loop does not establish actual Media Player repeat behavior.
This follow-up remains active; do not close the audio repair from the prior
targeted passes. The isolated original-MPLAYER witness is being checked before
its timeout is attributed to the product.

## Paused completion IRQ follow-up (2026-11-29)

The original Media Player repeat witness now distinguishes the user-reported
failure from a window-search failure. With runtime2: first Play transitions
playing -> stopped; second Play remains playing after4seconds for a1.259second
TADA.WAV, and Windows does not complete shutdown. The HWND is the original
Media Player class; WM_COMMAND uses the real Play button handle.

The recorded chain is: driver issues PauseDMA after the first play; the DSP
thread still completes an already queued block and emits IRQ5; Win31 VPICD
masks IRQ5 on physical delivery; the EOI hook observes bDspPaused=TRUE and does
not fetch another block. There is no subsequent unmask. The second play submits
its first block, but its IRQ remains pending (IMR=B8, IRR=20, ISR=0), so there is
no EOI/next DMA block. Forcing the PIC mask open would hide this error.

The production change uses the existing bDspPaused flag to suppress this trailing
completion IRQ after unlocking DspLock. No new queue/state, guest mutation,
application-name check or PIC bypass is introduced. Existing PauseDMA/ContinueDMA
scope is unchanged; this does not claim new sample-exact pause/resume support.
Original diagnostic mappings at2827 and2830 are explicit.

Evidence: build/side-sound-dma/trace-repeat-third.txt (before),
trace-pause-fixed.txt (candidate), pause-core-before.txt (exit12),
pause-core-after.txt (pass), w31d/runtime-final4/matrix-results.json,
final4-player-status.bin and publication4.json. Runtime4 is the final no-log
package, built cached, published to assets/release and O:/WINNT/SYSTEM32 with
26matching hashes. Both actual Media Player plays finish; exit music and Windows
normal exit pass. Real DOS SB/DMA/rendering and WOW wave/MIDI/MCI tests pass.

XP non#error file differences:12points/42lines ->12points/45lines, delta0/+3.
The three additional difference lines are one conditional line and two #line
mappings. Global non-guest counts:1340files,801byte-identical,814identical after
exclusions,526different,8196points/45651lines. Versus P5 all counts are unchanged
except difference lines+3. No #error branches or guest bytes changed.

WAV roughness is not declared fixed. The final-package loopback gap probe only
records numerical RMS/zero-run metrics; its old two-tone verdict is inapplicable
to TADA and is not an acceptance result. Actual PCM comparison remains separate.
The unrelated arithmetic overshoot candidate has not been applied or claimed as
the repeat-play root cause.

The follow-up PCM diagnostic confirms three complete27760byte TADA sequences
(startup and both Media Player plays), each byte-identical to the original WAV.
Evidence: build/side-sound-dma/repeat-pcm-analysis.json. There are no missing,
duplicated or reordered samples inside these three source sequences. This does
not certify physical speaker/RDP playback quality or exclude host rendering
artifacts. The numerical loopback observation found only10/20ms zero runs at
playback beginnings, not a repeated internal silence pattern.

## Owner acceptance

After runtime4 publication the owner answered the request to check repeated
TADA playback and remaining roughness with: "验收通过！成功！" (2026-11-29).
This accepts the current audio repair. The preceding roughness statements record
the pre-acceptance investigation boundary, not an outstanding owner failure.
Production repair is committed and pushed as f05121a1c. The owned O:/tmp/qas
installation has been removed; the original O:/w31 installation was not changed.
