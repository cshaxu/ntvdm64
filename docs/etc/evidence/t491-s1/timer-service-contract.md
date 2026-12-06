# Timer service ownership and cadence contract

## Question and result

D-03 asks whether guest clock, device service and display publication can be simplified without mixing their authorities. Baseline9c82862ab. The existing two execution domains are intentional: nt_timer heartbeat calls time_tick then RtcTick under the ICA lock, unlocks, and only then raises the CPU_TIMER_TICK event when TimerEventUSec expires. It schedules the next service deadline from current time and deliberately does not replay missed service ticks. The CPU consumes that event in both the HALT loop and inter-instruction path before calling host_timer_event. This is not one interchangeable periodic callback.

The actual selected host_timer_event body is compiled into timer_service_order_fixture.c using the repository's function-body projection, with recording consumers. Six cases cover DOS/WOW, foreground/background selection and priority below/at100. All passed on the same caller thread; [results and source identities](timer-service-contract.json). The test process wall time was296.0287ms including startup. It does not time real devices, test heartbeat races or assert guest latency improvement.

## Consumers and order

DOS invokes graphics, scale events, idle accounting, optional priority wait, quick-tick recalibration, COM, LPT, floppy, DEM, time_strobe and tone service in that order. WOW skips the first three and priority wait. The observed service calls are10 per ordinary DOS invocation,11 with priority wait,7 in WOW; all unchanged by this work. Consumer internal operations are not included in those call counts.

| Consumer | Actual selected responsibility and cadence constraint |
| --- | --- |
| Graphics/scale | Original mode debounce and painting, followed by frontend scale processing. The separate B publisher coalesces captured output; it does not replace original mode/register updates. |
| IDLE/priority | Per-service accounting; optional wait uses current foreground/background percentage. Moving it to a sender thread changes execution throttling. |
| quick_tick_recalibrate | CPU quick-event calibration remains on its existing execution path. |
| host_com_heart_beat | Iterates adapters: closed-port reopen counters decrement; active ports flush pending TX, advance heartbeat and RX-flush counters. |
| host_lpt_heart_beat | Increments active printer inactivity counters and closes at the configured threshold. |
| host_flpy_heart_beat | When direct access is enabled, decrements open-drive idle counters, closes on zero and services fixed disks. |
| DemHeartBeat | Advances find-file ticks when buffers exist; scans the current PSP's list at its due threshold and expires searches. |
| time_strobe | Despite the caller's time/date comment, selected NTVDM code checks video enable state and clears after19 disabled service invocations; it is not simply another guest clock update. |
| PlayContinuousTone | ICA-protected PPI wall-clock expiry/PlaySound, plus session0 beep-close countdown. Combines elapsed time and call-count state. |

## Disposition and implementation boundary

D-03: retain the existing guest-time versus CPU-service boundary. Do not introduce a service thread, callback queue or duplicate scheduler. The allowed B publication optimization is independently committed in9c82862ab; cadence/control ownership remains in the original code. Extracting original service bodies into new adaptation modules would add mirror points and duplicate ownership without a demonstrated benefit, so no such refactor is admitted.

A-06: do not implement the proposed blanket phase/deadline rewrite in this batch. Increasing service deliveries would alter COM/LPT/floppy/DEM/video/beep counters and foreground throttling, even when hardware time_tick/RtcTick are unchanged. Existing replay showing earlier opportunities is not an equivalence proof or a performance saving. Reopen only for a specific consumer with measured missed-service harm, a preserving elapsed-time/count policy, stop/resume/wrap contracts, an exact approved mirror patch and actual guest A/B. Rejected heartbeat H1-H4 is not a prerequisite. This is a documented non-implementation decision for the blanket candidate, not a claim that all timing mechanisms are optimal.

Production delta this round0; runtime time/space complexity, allocations and absolute device work unchanged, measured savings0. Test work is six bounded O(1) invocations with recording consumers and no production state.

## Cumulative build

The isolated tools/build.cmd x64-plus-x86 cached build completed exit0 after publication repair9c82862ab, including worker-base publication object/archive, NTVDM relink, native targets and WOW32. VdmTib nonoverlap passed (owner dpmiint.obj,1652bytes). The receipt identifies the built NTVDM and build log. This is a full build, not publication, Full regression or new guest acceptance; previously staged A/B packages remain older identified inputs. O:/WINNT and main-tree publication were untouched.
