# Win95 complete-content paint: retained incomplete endpoints

## Scope and result

Five alternating baseline/candidate pairs use the frozen six-repair mechanism comparison and independent packages. This is an instrumented comparison, not an original release rebuild or DWM scanout measurement. The current main COMPAT95.SYS was copied read-only; O:/WINNT was not modified. All collected guests pass the established Win95 acceptance boundary, which retains known exit1 rather than proving normal exit. Collection completion does not imply complete-content acceptance.

[Raw samples and per-endpoint statistics](win95-complete-paint.json); [verified raw evidence archive](win95-complete-paint-evidence.zip). No missing or slow sample is replaced. Only pairs where both variants match the reviewed endpoint contribute to that endpoint's paired statistics. Missing desktop endpoints prevent a general startup/close speedup conclusion.

| Endpoint | Valid pairs | Baseline median ms (range) | Candidate median ms (range) | Faster pairs |
| --- | --- | --- | --- | --- |
| Startup | 1/5 | 18041.717 (18041.717–18041.717) | 19717.472 (19717.472–19717.472) | 0/1 |
| Open | 3/5 | 704.083 (657.064–877.418) | 771.717 (756.108–1255.264) | 0/3 |
| File menu | 3/5 | 330.044 (266.809–392.183) | 391.448 (283.021–437.525) | 0/3 |
| Cancel menu | 3/5 | 438.994 (329.766–441.487) | 441.163 (421.584–596.987) | 1/3 |
| Close/restore desktop | 1/5 | 552.531 (552.531–552.531) | 442.896 (442.896–442.896) | 1/1 |

The three valid open pairs and three valid menu pairs all favor the baseline. Open median increases9.61% and menu18.60%; cancellation increases0.49%. This adverse direction is retained as an unresolved cumulative regression signal, not dismissed as noise or explained by the missing oracle matches. It does not identify which repair or instrumentation interaction is responsible. Startup and close have only one valid pair each, insufficient for a repeated directional conclusion.

Complete runs: 3/10. Logged valid paint records: 254 baseline and 250 candidate. These counts describe observed native paints and diagnostic work, not all guest drawing or mapping calls. Pixel checksum iterations are 74035200 and 72857600 (summed from each recorded frame dimension, including startup text surfaces). No production code, algorithmic complexity, persistent space or mirror diff changes in this measurement round.

## Oracle and limitations

The owned guest closes the exact Welcome window before settling and running the same Notepad open/menu/cancel/close probe. Only the taskbar clock rectangle x[590,638), y[458,477) is excluded from a 640x480 checksum:912pixels,0.296875% of the surface. Pixels are not changed in the renderer. Native contracts verify inside-mask changes preserve the hash and an outside-mask change does not. All remaining desktop content is checked. A file marker, empty invalid region or window disappearance alone cannot pass.

The first baseline lacks desktop matches. One supplemental baseline with snapshots matches the existing oracle; its reviewed desktop differs from the reference by zero RGB pixels outside the clock. That supplemental run is not substituted into the series. The original missing sample has no snapshot, so its cause remains unresolved. Later missing endpoints are likewise retained, without expanding the accepted hashes. The collector was amended only to retain null endpoints and continue the remaining scheduled runs; per-run input hashes remain frozen and the orchestrator hash amendment is recorded.

Intervals begin at host file-notification observation, not exact guest instruction time. Startup includes observer launch. Successful coherent EndPaint plus accepted content is the endpoint, not physical scanout. Instrumentation performs O(F*P) checksum work and O(F) trace storage, with fixed TLS/stack buffers and no frame allocation. At640x480 a separate1000-frame logger-only sample has median0.66175ms/frame; it is not a correction to subtract from guest timings. Uninstrumented controls and the unmatched-content cause remain open. Do not infer that a runtime failure, rendering defect or cursor difference caused an unknown hash.

## Same-pair opening-stage attribution

Reanalysis of existing samples, not new guest runs: [per-run marker/content decomposition and input hashes](win95-open-stage-decomposition.json). Only pairs1,2,4 have recognized open content on both sides, so the decomposition uses those same pairs instead of comparing all five marker pairs with three paint pairs. Baseline/candidate medians: open-visible414.439/367.4062ms; open-content704.0828/771.7174ms; visible-marker-to-content250.1905/433.1665ms. These are separate medians and must not be added or subtracted as if they described one median run.

The latter interval increases in all three pairs:462.979→633.9982ms,250.1905→433.1665ms,227.6957→388.7023ms. Pair1 also has slower guest visibility, while pairs2/4 become visible sooner. Missing open-content endpoints for baseline pairs3/5 remain null. Thus a generic claim that all regression is CPU execution is unsupported; the interval after the observed visible marker warrants tracing residual guest drawing, VGA update/capture, publication, host scheduling and observer overhead. The present data does not isolate which stage causes the increase and does not prove the coalescing repair is at fault.

Uninstrumented control preparation preserves the Win95-specific Welcome dismissal and2000ms settling sequence, distinct from Win31's10000ms wait. All24 non-NTCON input hashes across the two variants match the prior Win95 diagnostic package inputs. The reused control packages carry identity7190A026 while the Win95 diagnostic packages carried44BF2ECF; stamped bytes are therefore not wholly identical. Do not describe this as a byte-identical single-file package comparison. No control guest has been run at this preparation checkpoint; Full remains a separate serial activity. No production change, additional state or claimed performance benefit results from this analysis.


## Uninstrumented control: failed baseline retained

The five-pair alternating control stopped on pair2 baseline after three successful runs. [Complete and partial markers, input/failure identity](win95-uninstrumented-control.json), [raw evidence and runner](win95-uninstrumented-control.zip). Only pair1 is complete: baseline/candidate launch-to-settled-marker30767.1567/29213.4956ms, visible378.7142/496.3406ms, invalid-regions-empty380.4520/562.1948ms and window-gone173.4602/226.1590ms. One pair is insufficient for a repeated direction or stable benefit. Pair2 candidate remains retained without a matching completed baseline.

The failed baseline passed initial environment preflight and reached the guest probe and desktop/mode. It produced P0/P1/P2 near the end of its existing120000ms runtime deadline but not the remaining menu/close markers or accepted exit. This is a late startup/partial-operation failure, distinct from the Win31 candidate that never reached its probe. The marker watcher's own elapsed time includes prelaunch preparation; use the retained launch-clock QPC for startup, not watcher elapsed_ms. No deadline extension or replacement run was used. The failure does not establish whether execution speed, scheduling or another mechanism caused the long startup.

There are24 observed markers:21 from three completed runs and3 from the failed run. No paint checksums or dynamic mapping/event counts were collected. Production changes, new state, mirror delta and complexity/storage changes are0. A separate runtime under O:/tmp/n168 was observed after this sequence ended and was not touched; the host was not claimed exclusive. Combined with the incomplete Win31 series, this control does not close V-01 or explain away the previously observed complete-paint regression. Preserve the local work reductions while investigating the startup and post-visible stages separately.
