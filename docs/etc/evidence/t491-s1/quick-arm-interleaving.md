# Quick-mode arm interval and selected device paths

## S-04 question and method

Can an event producer clear quick_mode after an empty event snapshot, only for the CPU to overwrite the hint while arming quick mode? Baseline44506868b; production sources unchanged. Extended test/mvdm-host/ccpu_event_consumers.c and its existing tools/build/worker/cpu-tests.cmake source projections. The test compiles the current c_cpu_interrupt producer and quick-mode arming block, alongside the existing actual notification/consumer projections. It does not implement replacement production functions.

A test-only snapshot wrapper reads the actual event word, then synchronously invokes the actual producer before returning the saved snapshot. This is deterministic serial replay of an allowed source-order interval, not a multithread stress test, a demonstration of actual guest occurrence, or a complete C memory-model proof. Before/after controls place the same timer producer on either side of arming.

Observed before/inside/after results: slow / quick-with-pending / slow. Each producer sets the timer bit and signals once; all three event bits remain consumable. In the inside case the producer's quick_mode=false is overwritten by the consumer's quick_mode=true. The next normal fast gate checks quick_mode and DR_DSR, not the pending event word. This is delayed entry to the event consumer, not evidence that the event bit was dropped.

## Original comparison and attribution

Read the already registered local XP c_main blob24b5582a5e7536f35cfbe600f050d6032536c587 and recomputed its Git object identity. Its quick-mode arm uses a plain cpu_interrupt_map==0 check before quick_mode=true; its producer ORs the event bit then writes quick_mode=false. Current code replaces event-word access with atomic helpers and adds a wake signal, but retains the same two-variable arming order. Thus the source-order gap predates these current adaptation changes. Original host scheduling and compiler assumptions are not established by this comparison; it does not prove stock XP manifests the same runtime symptom.

QUICK_EVENT_TICK decrements a nonzero cpu_heartbeat, dispatches at zero, and clears quick_mode. Other paths also clear quick_mode. The present test does not execute these instruction/timer paths or establish a universal delay bound. No infinite hang, guest slowdown attribution or production fix is claimed.

## Verification and costs

The first build attempted the top-level cache target and returned unknown target without compiling. Correct invocation uses build/.ninja/msvc-x86-release/worker/run-ninja-parallel.cmd ccpu-event-consumers. It regenerated the source projections and built the target successfully; only the inherited unused CPU_RESTORED_RESET label warning appeared. All prior HALT/RESET/timer/SAD/INTR/SIGIO and callback reassertion assertions still pass. Five additional runs pass, with [raw identities/output/times](quick-arm-interleaving.json). Median 17.5432 ms; range 13.9141-37.1193 ms, including process startup. These are fixture costs, not an A/B optimization measurement.

Added test workload: three arm attempts, three actual producer calls/signals and three successful timer-bit takes, bounded O(1) test work/storage. Production calls/state/storage/time-complexity and mirror diff increment all remain zero. A fix which adds an event read to every quick branch must account for that per-instruction cost separately; the empty-take optimization cannot be assumed to pay for it without measurement.

## S-02 selected-device correction

[Current final-link evidence](device-thread-link-evidence.json) records map identity and symbols. nt_sbdsp.c is compiled, but StartDspDmaThread, StopDspDmaThread and DspThreadEntry are absent from the final map; repository references have no current call of the old start/stop functions. Current DSP command handlers use StartDspTransfer/StopDspTransfer and DspServiceTransfer. The earlier source-only DSP native-tail concern in thread-admission-review.md must not be presented as an active product thread defect. Do not modify these historical mirror bodies merely to repair a nonselected path.

host_com_close and fdc_thread remain linked. COM worker creation follows a successful configured port open; close waits up to30s but does not inspect that wait result. FDC command-vector installation follows successful raw-drive open, alignment/media queries and a supported drive type in nt_gfi_rdiskette_init. A mapped-volume raw-open rejection returns before installing those vectors, so a raw denial alone does not prove the later FDC polling thread starts. The no-media FDC path can create a worker with an unslept polling loop; whether the admitted guest scenarios reach it is not established. Neither conditional device concern is counted as a demonstrated cause of ordinary Win31/Win95 latency.

## Actionable next gates

S-04: measure the actual quick-event escape path and pending-to-consumption instruction/time bound in an independent diagnostic; keep normal/HALT, IF transition and RESET/reassertion contracts. Compare candidate state ownership/atomic-load costs before preparing a point-approved production patch. Do not replace one hot atomic RMW with another and call it a cheap read. Current source replay justifies investigation, not silent mirror changes.

S-02: retain the tested event-thread protocol; establish actual COM/FDC/WOW/redirector producer use and retirement before adding generic pending reservations. S-06 heartbeat H1-H4 remains rejected. No new mirror candidate was applied. T491 and V-01 remain open; previous local mapping repairs retain their separately evidenced benefits and costs.

## Conditional quick-event escape boundary

The permanent event-consumer fixture now projects the actual non-SYNCH_TIMERS QUICK_EVENT_TICK macro as well as the producer and quick-arm bodies. With positive counts1 and7, dispatch occurs on exactly the first and seventh tick, clears quick_mode and preserves the pending timer bit for consumption. With count0,1000 ticks produce no dispatch and retain quick_mode plus the pending bit; a subsequent actual c_cpu_interrupt clears quick_mode. [Three repeated executions and identities](quick-escape-contract.json) pass; their process times include startup and concurrent Full and are not optimization A/B timings.

This is a conditional instruction-tick bound, not a wall-time bound: absent another writer, countH>0 dispatches afterH invocations; count0 has no escape in this macro. qevnt.c:init_q_event and ResetCpuQevCount explicitly set the count to0 when QuickEventListHead is empty, so zero is a supported state rather than an arbitrary invalid test value. DO_INST invokes the macro before instruction decode; instruction prefixes, REP/native work, later event producers and other slow-path transitions prevent equating one tick to a fixed duration. The fixture does not prove that the raced quick-arm interval and an empty queue coincide in the measured guest, nor run dispatch_q_event internals. Actual frequency and latency remain open; no per-instruction synchronization or new state is added.

Additional test work is1008 macro invocations,2 dispatches and1 producer call, O(H+K) test time for positive countsH and zero-case sampleK, O(1) storage. Production operations, memory, time/space complexity and mirror diff remain unchanged. The diagnostic compiles the exact CMake-generated macro after normalized equality verification; all other existing projection hashes match the current c_main source. Preparation initially rejected an ambiguous delimiter, then a raw CRLF/LF byte comparison; both are documented rather than counted as test failures or speed regressions. The unique full boundary and CMake-generated output resolved these preparation issues.
