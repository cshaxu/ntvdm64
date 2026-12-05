# Win31 complete-content paint: five alternating pairs

## Inputs and acceptance

The six-repair candidate is compared with the recorded mechanism baseline, not a historical release rebuild. Both packages use identity7190A026-0CD7-4730-8604-85918F463824 and the same diagnostic NTCON; only NTVDM and NTVWM differ. Product Full35/35 and documentation governance were terminal before this series. Five pairs alternate baseline/candidate then candidate/baseline. All10 guests exited normally and all five content endpoints matched. No failed or slow measurement was removed. Frozen probe inputs retain their hashes. [All times, counts and run identities](win31-complete-paint.json); [lossless raw evidence and source archive](win31-complete-paint-evidence.zip), with verified member SHA256 records.

The probe uses the established NoMapping profile, waits10seconds through normal USER messages before Notepad operations, and holds each target state3seconds. Markers describe window visibility, empty client invalid regions, menu request/cancel and window retirement. Timing starts at host observation of the corresponding file marker, not the exact guest instruction. Startup starts before launching the runtime observer and includes that launch. The final endpoint requires a coherent successful native EndPaint with RGB content matching visually reviewed references; it does not prove DWM scanout. Full-desktop hash equality is a diagnostic oracle, not a proposed production full-desktop algorithm.

Reviewed references cover complete Program Manager, complete Notepad with either caret phase, File menu, menu cancellation and restored Program Manager. Reference7 is specifically rejected as menu completion because the marker already exists but the menu has not appeared. Reference10 is rejected as cancellation completion because the menu remains. Merely reaching a phase or an empty client update region cannot pass. The functional pilot used bounded snapshots; measured pairs capture no screenshots and reuse the reviewed content hashes. Unknown content fails the measurement rather than being silently accepted.

## Repeated observed intervals

| Complete-content endpoint | Baseline median ms (range) | Candidate median ms (range) | Candidate faster pairs |
| --- | --- | --- | --- |
| Startup | 6878.862 (6297.453–8326.089) | 8031.802 (6255.233–12148.575) | 3/5 |
| Open | 394.234 (269.041–442.333) | 383.550 (267.556–443.720) | 3/5 |
| File menu | 333.843 (269.518–394.841) | 318.884 (271.309–332.764) | 4/5 |
| Cancel menu | 331.694 (168.654–395.191) | 332.718 (218.201–425.667) | 2/5 |
| Close/restore desktop | 393.419 (282.245–530.630) | 282.093 (270.875–372.802) | 4/5 |

Open median decreases2.71%, menu4.48%, close28.30%; cancellation increases0.31% and startup16.76%. This is not consistent end-to-end acceleration. In particular the slower startup median is retained, not declared noise or explained away. These instrumented results do not isolate one repair, prove an uninstrumented speedup, or justify reverting the separately established correct mapping/publication/thread simplifications. A controlled uninstrumented comparison remains needed to assess observer perturbation and startup direction.

## Absolute work, complexity and observer cost

Across five runs per variant, successful logged paint records206→187 (19fewer,9.22%); one pair increases40→42. Logged pixel-hash iterations63283200→57446400. Each iteration adds one pixel load, mask, XOR and multiply at source level. These are observer calculations associated with observed paints, not counts of all upstream guest drawing, mapping queries or SetEvent calls. Prior repair-specific absolute counters remain their own evidence and are not added to this total.

The diagnostic performs O(F*P) work for F painted frames and P pixels, O(F) trace storage, fixed nominal32bytes TLS per participating thread and768bytes local buffers plus locals, with no per-frame pixel allocation. Each logged frame incurs four QPC calls and one record write, plus per-file header/footer/setup. Production complexity and mirror diff change0 in this round. Observed renderer paint counts do not establish a new production asymptotic bound.

At640x480, a separate1000-frame logger-only sample after Full scans307200000pixels, adds4000QPC calls and1000record writes: total653.116ms, median0.6421ms/frame, range0.6189–1.4596ms including first-use setup. This is not real native painting or a subtraction-based correction. The actual paired trace records retain their observer cost per run; instrumentation can perturb subsequent scheduling, so identical observer code on both sides is insufficient to claim zero perturbation.

## Preparation failures, cleanup and remaining scope

Two functional pilot attempts precede the accepted pilot and are not performance samples: first failed parameter binding before guest launch because mapping and operation probes were both specified; second started the guest but lacked the requested surface snapshot executable. The independent observer was compiled and dependency/NoMapping guards added before the successful pilot. The accepted pilot and paired inputs are separately identified. Subsequent Win95 pilot activity starts only after all10 Win31 runs terminate.

Each measured run's redundant copied package was hash-verified, checked for live processes and removed:88987660bytes total. The compact evidence archive preserves source, raw traces, clocks, all timings and eight lossless content witnesses. Final production publications and current diagnostic A/B inputs are not deleted while they remain necessary. Overall V-01/T491 remains open: Win95 complete-content validation, uninstrumented controls and remaining task-specific dispositions are not supplied by this Win31 result.

## Common-marker control preparation

To avoid comparing unlike endpoints when evaluating observation overhead, the existing ten instrumented runs were reanalyzed using the same guest file markers available without paint instrumentation. [Raw per-run intervals, medians and input hashes](win31-common-markers.json) are derived evidence, not additional guest executions. The five baseline/candidate median pairs are: launch to settled-shell marker16872.4697/17972.8243ms; open to visible142.7026/124.0106ms; open to guest invalid-regions-empty144.4034/125.4016ms; close to guest window gone102.4449/116.9914ms. The first includes the probe's intentional10000ms shell-settling wait, not an exact startup-to-complete-paint endpoint. Menu/cancel markers include fixed waits and are not reported as completion latency.

The visible-open median improves while guest-window-close becomes slower, although complete-paint close became faster. Therefore guest operation completion and host content completion must remain separate; neither invalid-region emptiness nor a destroyed guest window proves host painting complete. This does not attribute the discrepancy to instrumentation. The independently prepared five-pair uninstrumented control will use these exact marker definitions and frozen earlier six-repair inputs; it must not be described as acceptance of the newer combined-query package. Full currently runs separately, so no control guest is started concurrently. No new production work, state, mirror delta or measured performance benefit is introduced by this reanalysis.


## Uninstrumented control: incomplete series retained

The independent five-pair alternating control stopped after three complete pairs and the fourth pair's candidate failed startup. [All successful intervals and failure identity](win31-uninstrumented-control.json), [raw inputs, scripts and run records](win31-uninstrumented-control.zip). This uses the frozen six-repair pair7190A026, not the later combined-query package. No failed or slow sample was replaced. The failed guest produced no operation marker or probe-start witness before the90000ms runtime deadline; the subsequent watcher wait reported incomplete markers. Its initial desktop preflight passed. Neither reconnection nor product regression is established as the cause. The remaining three scheduled samples were not executed.

| Guest marker endpoint | Baseline median ms | Candidate median ms | Faster pairs |
| --- | --- | --- | --- |
| Launch to settled shell, including intentional10s wait | 26159.5775 | 27186.8505 | 2/3 |
| Open visible | 113.7721 | 113.7574 | 2/3 |
| Open invalid regions empty | 115.2296 | 114.9210 | 2/3 |
| Close window gone | 105.0271 | 97.2566 | 3/3 |

Opening medians are nearly unchanged; closing improves7.40% on the three valid pairs. Startup varies substantially and the incomplete series cannot satisfy the planned five-pair acceptance. These are guest markers, not complete painting. The earlier instrumented full-content observations remain separate; this control does not explain or dismiss their Win95 adverse direction. A concurrently existing O:/WINNT instance was not touched; two read-only CPU observations27.136s apart increased by0.03125s, insufficient to characterize the entire run environment.

Production changes0; no new state, mirror delta or algorithm/storage change. Six successful runs yield42 marker observations and no pixel-checksum observations. Mapping/query/event absolute counts were intentionally not instrumented and cannot be inferred from timings. Existing repair-specific counts and maintenance costs remain in their respective records. All raw failures and slow samples are retained. Continue the independent Win95 series rather than repeatedly replacing this candidate's failing startup.
