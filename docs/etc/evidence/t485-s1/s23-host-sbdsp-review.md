# S23 P73 DSP complete-file review — in progress

Whole-file review and final corrected-package verification are complete.
[Delivery receipt](s23-p73-result.json) distinguishes residual decisions from acceptance.
[Raw point record](s23-host-sbdsp-points.json) preserves the superseded rows.

## Scope and accounting correction

Fixed XP blob `2ef226261fef08f9d406a79f8877cc3490bb19f6`, original path
`Source/XPSP1/NT/base/mvdm/softpc.new/host/src/nt_sbdsp.c`.
The S22 closure at `9878f082e1b91cd7e038f7adb7e655dc2b075eb3`
recorded this file byte-identical, zero differences. Its later sound repairs
are coupled work, not another member of the original429 differing files.
Ordered progress remains306/429 and6035/7321 initial points examined.

Entry source has75 nonerror points/1355 lines. The file census was current,
but the point/pending tables only retained12 early DMA repair rows, predating
the later SoftPC playback import. These12 rows are preserved in the work
record and withdrawn from current pending decisions; they cannot establish
minimality of the current code. Actual current hunks are explicitly marked
audit-in-progress, never silently treated as proved necessary.

## Concrete restorations implemented locally

- Original `nt_eoi.h`, `sim32.h`, `nt_vdd.h` include sequence. Reuse original
  `VDD_DMA_INFO`, removing its local duplicate. Original C1 header supplies
  the same fields; this does not introduce an outward dependency.
- Restore original local static storage for blockSize and TableMunger state.
  All consumers are within those functions. No snapshot/export binding exists.
- Restore four original DisplaySbMode calls at the actual command cases.
- Restore complete original GenerateHdrs, PrepareWaveInitialization,
  CleanUpWave, DspProcessBlock, StartDspDmaThread, StopDspDmaThread and
  DspThreadEntry source units. Keep the existing original #error boundary in
  the restored thread body. The imported producer still calls StartDspTransfer,
  not StartDspDmaThread; the original thread routines gain no production caller.
- Separate the original allocated DspBuffer from the imported fixed transfer
  buffer. This preserves the original allocation/free pair without repointing
  VirtualFree at static storage. The original initialization and cleanup now
  remain paired; they allocate legacy headers/events but do not start a thread.
- Restore original reset-event cleanup now that the original resources exist.
- Remove new DspGetStatus and DspSetRunning entry points, which have no source,
  registration, export or test consumers. Remove their exclusive suspension
  state. These were added functions, not original unused units.
- Return adapted AutoInitEoiHook and DmaDataToDsp definitions to their original
  source locations, retaining the original documentation where applicable.
  Keep a truthful note about the now-used completion argument.

No active PCM backend has been switched. These are source-review findings;
the final linker closure, initialization failure/cleanup and real playback
must be checked before acceptance. Restoring legacy thread source must not
create a second active playback path.

## Review method and preserved pre-validation cautions

Review every actual hunk, including PCM ownership/progress/quick-event
completion, physical DMA addressing and decrement, MIDI parser behavior,
reset/EOI/position/speaker adaptation. Existing sound receipts prove real
faults and successful playback but do not prove every imported line minimal.
Do not keep a deletion merely because the replacement currently needs it.

Reconcile final #line mapping after all moves. A layout trial reduced hunk
fragmentation but inserted explicit diagnostic anchors; compare the final
complete-file candidate against the delivered entry, not intermediate states.
No line-number concern is itself a functional retention rationale.

## Whole-file source conclusions

Final source candidate37points/529lines (-38/-826 versus entry); raw41/643.
Three exclusions unchanged;2014 matched original nonblank lines mapped correctly.
Original pause query, position locking/recheck and reset-event code restored.
Removed redundant ResetState assignment and constant consumed counter.
The old DMA test exercised the retired thread implementation. It now invokes
actual DspWrite, physical SAS, PCM submission and real quick-event completion;
only external PCM/scheduler/IRQ sinks are observed. This is not an audio endpoint
test. Final-package DOS/WOW/Win31/Win95 playback remains required.

| Point | XP line | -/+ lines | Necessary boundary / restoration result |
| --- | ---: | ---: | --- |
| X08230 | 14 | 0/2 | Typed B PCM API binds the approved host output provider; its status/progress/types are not supplied by original WaveOut headers. |
| X08231 | 26 | 0/3 | SAS physical access and existing quick-event declarations implement DMA bus addressing and executor-owned deferred completion; guest linear translation and a worker-blocking timer are not equivalent. |
| X08232 | 139 | 0/14 | One bounded 64KiB DMA transfer and one existing quick event track partial acceptance, output epoch and IRQ completion. Original WaveOut ring fields are retained for original routines; they cannot describe the PCM stream contract. Unused imported suspension API and consumed counter removed. |
| X08233 | 170 | 1/3 | Actual DspWrite WriteCommand dispatch reaches WriteCommandByte; original MIDI_WRITE_POLL labels in the state switch do not handle command0x38. UART data otherwise becomes DSP commands. Explicit poll/UART state preserves command/data distinction; test observes MIDI sink and ignores UART payload. |
| X08234 | 264 | 1/1 | DmaDataToDsp must distinguish no eligible/unmasked DMA from a prepared block; StartDspTransfer and EOI only submit/arm after TRUE. Original void return cannot express this existing readiness boundary. |
| X08235 | 523 | 0/210 | Approved executor-owned PCM integration: source DMA stays on CPU thread, background output only signals SIGIO, existing quick events defer IRQ. Original thread lock order has demonstrated DspLock/ICA inversion and playback/reopen failure (sound repair receipts). Keep one active backend, bounded partial enqueue/status/epoch/cancel logic; restore original unselected functions rather than deleting them. Removed unused status/suspension entry points and constant consumed state. |
| X08236 | 693 | 0/4 | Actual DspWrite WriteCommand dispatch reaches WriteCommandByte; original MIDI_WRITE_POLL labels in the state switch do not handle command0x38. UART data otherwise becomes DSP commands. Explicit poll/UART state preserves command/data distinction; test observes MIDI sink and ignores UART payload. |
| X08237 | 757 | 1/5 | DMA mode bit0x20 selects decrement. Original unconditional increment contradicts the controller contract. Preserve direction and16-bit wrap; actual CCPU/DSP directional tests required. |
| X08238 | 769 | 1/1 | These four command sites select the validated executor-owned transfer path. Reverting them starts the old threaded WaveOut backend and reintroduces its demonstrated synchronization failure. Original thread functions are restored but remain uncalled by these sites. |
| X08239 | 789 | 1/3 | ISA DMA supplies physical bus addresses. Original Sim32pGetVDMPointer uses current CPU page tables and native dereference is not physical SAS access. Nonidentity-paging probe and recorded Win31 noise reproduce the mismatch. Keep existing dma_system_address/SAS provider, not a second translator. |
| X08240 | 852 | 0/12 | Actual DspWrite WriteCommand dispatch reaches WriteCommandByte; original MIDI_WRITE_POLL labels in the state switch do not handle command0x38. UART data otherwise becomes DSP commands. Explicit poll/UART state preserves command/data distinction; test observes MIDI sink and ignores UART payload. |
| X08241 | 927 | 1/1 | These four command sites select the validated executor-owned transfer path. Reverting them starts the old threaded WaveOut backend and reintroduces its demonstrated synchronization failure. Original thread functions are restored but remain uncalled by these sites. |
| X08242 | 943 | 1/5 | DMA mode bit0x20 selects decrement. Original unconditional increment contradicts the controller contract. Preserve direction and16-bit wrap; actual CCPU/DSP directional tests required. |
| X08243 | 955 | 1/1 | These four command sites select the validated executor-owned transfer path. Reverting them starts the old threaded WaveOut backend and reintroduces its demonstrated synchronization failure. Original thread functions are restored but remain uncalled by these sites. |
| X08244 | 962 | 1/1 | These four command sites select the validated executor-owned transfer path. Reverting them starts the old threaded WaveOut backend and reintroduces its demonstrated synchronization failure. Original thread functions are restored but remain uncalled by these sites. |
| X08245 | 998 | 11/2 | Active path has no DSP DMA thread. Original waits for DspResetDone/ThreadFinished cannot complete on the same executor. Stop/cancel existing quick event, stream, EOI and pending IRQ synchronously; original resources/init/free/reset operations otherwise restored. |
| X08246 | 1020 | 1/1 | Active path has no DSP DMA thread. Original waits for DspResetDone/ThreadFinished cannot complete on the same executor. Stop/cancel existing quick event, stream, EOI and pending IRQ synchronously; original resources/init/free/reset operations otherwise restored. |
| X08248 | 1115 | 1/1 | ISA DMA supplies physical bus addresses. Original Sim32pGetVDMPointer uses current CPU page tables and native dereference is not physical SAS access. Nonidentity-paging probe and recorded Win31 noise reproduce the mismatch. Keep existing dma_system_address/SAS provider, not a second translator. |
| X08249 | 1120 | 1/1 | DMA mode bit0x20 selects decrement. Original unconditional increment contradicts the controller contract. Preserve direction and16-bit wrap; actual CCPU/DSP directional tests required. |
| X08250 | 1135 | 1/1 | ISA DMA supplies physical bus addresses. Original Sim32pGetVDMPointer uses current CPU page tables and native dereference is not physical SAS access. Nonidentity-paging probe and recorded Win31 noise reproduce the mismatch. Keep existing dma_system_address/SAS provider, not a second translator. |
| X08251 | 1140 | 1/1 | DMA mode bit0x20 selects decrement. Original unconditional increment contradicts the controller contract. Preserve direction and16-bit wrap; actual CCPU/DSP directional tests required. |
| X08252 | 1294 | 1/1 | EOI callback must use active PCM format and reject wrong IRQ, removal notification, reset/pause and outstanding block before starting another. Original callback configures a different WaveOut device. Comment change documents used argument, not a standalone justification for adaptation. |
| X08253 | 1303 | 18/7 | EOI callback must use active PCM format and reject wrong IRQ, removal notification, reset/pause and outstanding block before starting another. Original callback configures a different WaveOut device. Comment change documents used argument, not a standalone justification for adaptation. |
| X08254 | 1323 | 1/1 | DmaDataToDsp must distinguish no eligible/unmasked DMA from a prepared block; StartDspTransfer and EOI only submit/arm after TRUE. Original void return cannot express this existing readiness boundary. |
| X08255 | 1346 | 5/22 | Actual transfer must read physical pages with16-bit DMA wrap/decrement, obey mask/reset/size, and submit only one block. Original linear memcpy and WaveOut semaphore ring are not the active output contract. Original comments/interface location restored; new status is required by actual start/EOI consumers. |
| X08256 | 1352 | 8/10 | Actual transfer must read physical pages with16-bit DMA wrap/decrement, obey mask/reset/size, and submit only one block. Original linear memcpy and WaveOut semaphore ring are not the active output contract. Original comments/interface location restored; new status is required by actual start/EOI consumers. |
| X08257 | 1362 | 0/3 | Actual transfer must read physical pages with16-bit DMA wrap/decrement, obey mask/reset/size, and submit only one block. Original linear memcpy and WaveOut semaphore ring are not the active output contract. Original comments/interface location restored; new status is required by actual start/EOI consumers. |
| X08258 | 1363 | 106/4 | Actual transfer must read physical pages with16-bit DMA wrap/decrement, obey mask/reset/size, and submit only one block. Original linear memcpy and WaveOut semaphore ring are not the active output contract. Original comments/interface location restored; new status is required by actual start/EOI consumers. |
| X08260 | 1493 | 10/4 | Speaker gain must target the active PCM stream; HWaveOut is not that stream and original volume API would not mute it. Reuse mixer gain and one speaker flag. |
| X08262 | 2029 | 2/2 | ISA DMA supplies physical bus addresses. Original Sim32pGetVDMPointer uses current CPU page tables and native dereference is not physical SAS access. Nonidentity-paging probe and recorded Win31 noise reproduce the mismatch. Keep existing dma_system_address/SAS provider, not a second translator. |
| X08263 | 2149 | 4/2 | DMA position is queried on the CPU executor. Original spin waiting for bWriteBurstStarted blocks the same thread that must submit/complete; use readiness gate. Offset is16-bit direction-aware and computed once for both branches. Original lock/recheck/unlock code restored. |
| X08272 | 2164 | 0/4 | DMA position is queried on the CPU executor. Original spin waiting for bWriteBurstStarted blocks the same thread that must submit/complete; use readiness gate. Offset is16-bit direction-aware and computed once for both branches. Original lock/recheck/unlock code restored. |
| X08265 | 2171 | 1/1 | DMA position is queried on the CPU executor. Original spin waiting for bWriteBurstStarted blocks the same thread that must submit/complete; use readiness gate. Offset is16-bit direction-aware and computed once for both branches. Original lock/recheck/unlock code restored. |
| X08266 | 2173 | 1/5 | DMA mode bit0x20 selects decrement. Original unconditional increment contradicts the controller contract. Preserve direction and16-bit wrap; actual CCPU/DSP directional tests required. |
| X08268 | 2188 | 1/1 | DMA position is queried on the CPU executor. Original spin waiting for bWriteBurstStarted blocks the same thread that must submit/complete; use readiness gate. Offset is16-bit direction-aware and computed once for both branches. Original lock/recheck/unlock code restored. |
| X08269 | 2274 | 1/3 | DMA mode bit0x20 selects decrement. Original unconditional increment contradicts the controller contract. Preserve direction and16-bit wrap; actual CCPU/DSP directional tests required. |
| X08271 | 2958 | 0/2 | Removing the auto-init EOI hook must clear registration ownership so the next start registers it again. Otherwise later auto-init has no completion consumer. |

## Actual completion regression and final correction

The first runnable core fixture reached the production DSP command/completion
path and exited13: command D0 paused DMA, but the queued tail completion still
generated an IRQ. The former test exercised the retired DspThreadEntry and
therefore did not cover this active path. DspCompleteBlock now tests the existing
bDspPaused before GenerateInterrupt; no new state or event is introduced.
This is the same already-established paused-tail contract, now applied to the
actual provider. The final cached build/publication and related tests passed; see the receipt below.
The one-line correction changes no raw point/line counts (37/529).

Initial package WOW media and Win95 audio passed. Core build first failed due
to missing fixture header/link dependencies; those failures are preserved. DOS
assembly and missing O:/w31 fixture did not establish product failures. Final
Win31 validation uses the previously accepted O:/w31-o installation.

## Isolated Win31 startup failure

The final package and prior P72 both timed out on the same unchanged W31-o
input. Read-only surface40 shows Program Manager blocked by a Group File Error
for O:/W31/STARTUP.GRP. The installation had been renamed; the copy helper
previously replaced only its current folder name. The new helper reuses released
PATH31 root discovery, then the existing rebase tool, solely on the owned copy.
No user installation or guest binary is changed, and the modal error is not
auto-dismissed. Surface observer forwarding resolves its path before the runner
changes directories. Only failed Win31 was retried after this fixture correction.

## Final delivery

Cached full build0; dual26 hashes; real DSP/CCPU core, DOS audio, WOW media,
Win31 and Win95 WAV tests passed on the corrected package. Earlier failures and
first-package passes are preserved separately. Remaining37 points are pending
owner disposition, not approved automatically. All3086 source hashes reconcile;
guest1746 remain exact. Global1340/797/999/341,3042points/40265lines.
Batch-38points/-826lines; cumulative-5253/-6814. Original scope306/429 remains.
