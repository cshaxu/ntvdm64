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
