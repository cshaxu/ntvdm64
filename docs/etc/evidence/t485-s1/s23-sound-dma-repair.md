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
