# Mapping repair operation measurements

## Question and controlled inputs

Do the four zero-mirror mapping repairs improve guest application operation latency? Candidate production source is 2a071116f; the mechanism baseline substitutes physical_mapping.c from 161b7e9c7 against the current private ABI. This is not an old complete release. The [product check](cumulative-product-check.md) records coherent package EBC85095-0C8B-409E-BCF5-BF7979E2BB64 and the one differing host image. No production changes were made for this round. No shared publication or O:/WINNT access was required.

## Procedure and observation boundary

Five alternating Win31 baseline/candidate pairs ran using independent packages and fresh owned copies of the installed guest. The diagnostic wrapper derives from test/integration/private-drives/run-win31.ps1, with the existing test/integration/observation/win31_startup_contract.asm extension seams. Authored probe inputs are [actions](operation-actions.asm.txt), [routines](operation-routines.asm.txt), [data](operation-data.asm.txt), and the [host watcher](operation-watch.c.txt). Raw phases, pair order, outcomes and paths are in [the measurements](win31-operation-pairs.json). [Input equivalence](win31-operation-inputs.json) checks 216 nonconfiguration files and normalizes only the owned installation path in configuration/probe identity.

After Program Manager appears, P0 precedes WinExec of the installed Notepad; P1 observes its visible window; P2 observes at least two visible windows and empty client invalid regions throughout that tree, using Yield and GetUpdateRect without forcing UpdateWindow. P3 precedes WM_CLOSE and P4 observes disappearance. Host QPC timestamps observe completed two-byte marker files. Five marker create/write/close operations and watcher wake/check work are measurement overhead, not product speedup. Startup preparation is included before P0 and must not be reported as guest startup latency. This is startup-adjacent operation, not stable-idle interaction. Client invalidation completion does not prove nonclient or final host presentation.

## Win31 results

| Endpoint, ms | Baseline median [min,max] | Candidate median [min,max] |
| --- | --- | --- |
| Window visible | 126.0739 [123.8277,138.8705] | 125.8939 [121.0773,128.2193] |
| Client painting | 127.7765 [125.3778,140.3830] | 127.4923 [123.4372,130.3275] |
| Close | 91.3205 [87.8336,93.3270] | 92.1791 [87.3575,102.9151] |

All ten functional runs passed and owned guest copies were removed. Seven of ten visible/paint notifications coalesced into one wake; their small timestamp separation is not a resolved painting interval. Paired differences change sign. No consistent end-to-end improvement is established. This does not negate the independently measured local work reductions or justify summing their microbenchmark percentages. Complexity, space and absolute production operations remain those recorded in the four individual repair records; this round adds zero production state, calls or mirror differences. Exact guest query counts were not collected by these uninstrumented packages.

## Win95 exit limitation

[Four attempts](win95-operation-exit-checks.json) preserve both failures and subsequent observations. The initial baseline operation attempt and candidate exit-trace attempt reached all five operation markers but exceeded the unchanged 90-second shutdown limit. A later candidate and baseline with read-only surface observation both passed the existing known-exit1 contract, not normal exit0. These different observation conditions are not a valid paired latency series. The earlier failed attempts are not removed from acceptance history.

The pre-ExitWindows FFFF marker also remains on passing runs, so it cannot by itself prove deadlock. The candidate surface showed the Windows95 shutdown wait screen, not a confirmation prompt. Screenshots are non-atomic diagnostic reads and may perturb scheduling; neither they nor the passing retries prove the intermittent exit cause repaired. No heartbeat patch was applied or made necessary by these results. Latest main COMPAT95.SYS was frozen into owned guest inputs; IOSCMP95.SYS was not used.

## Disposition and follow-up

Retain the four committed adaptation repairs with their disclosed costs. Keep T491 and V-01 open: stable-idle operation, menus, full presentation, Win95 reproducible exit attribution, and applicable Full/delivery remain outstanding. Continue adaptation-layer lifecycle/state ownership review before any new mirror candidate. New mirror increments still require point approval; the rejected heartbeat proposal stays rejected. These observations are evidence, not task closure or an additional product fix.

## Host presentation endpoint audit at307d52025

[Actual-source chain and identities](presentation-endpoint-review.json) distinguish four completion domains. frontend_window_decode_frame assigns published_serial to the decoded frame sequence. win32_window_consume_frame renders the incoming frame into its retained RGB surface and invalidates the changed rectangle, then calls kvm_component_mailboxes_finish_frame(..., TRUE). The later WM_PAINT branch calls win32_window_paint/StretchBlt and EndPaint. Therefore mailbox acknowledgement is consumption completion, not native paint completion. No defect in that existing contract is asserted; interpreting it as a full-paint timestamp would be a measurement defect.

The existing window_surface_snapshot reads a private context prefix and pixels through ReadProcessMemory. Its own contract explicitly says non-atomic; it does not observe EndPaint and cannot establish a coherent final displayed image by dimensions alone. Neither this surface snapshot nor the current P2 guest-client-empty marker may close the complete-paint requirement.

V-01 final-paint admission therefore needs both content and presentation witnesses: identify the frame containing the complete target window/control content, then observe successful native painting of that frame or its equivalent content. Diagnostic EndPaint sequence/time observation can establish application drawing completion, but does not by itself establish which target controls are present or physical DWM scanout. An external pixel oracle must include target nonclient/control content and disclose any caret/cursor/time masking and polling interval; it must not force UpdateWindow/WM_PRINT or equate an unchanged partial image with completion. Correlate operation P0 and open/menu/close markers in the same host QPC domain. Retain raw failures and bound observation overhead separately from uninstrumented operation timings. This source audit narrows the outstanding implementation; it is not a completed timing run or proof of complete presentation.

No production code, state, allocation or mirror delta this audit. Time/space complexity and absolute product work unchanged; new measured performance benefit0. Existing controlled mapping/publisher benefits remain valid independently of this stronger UI endpoint requirement.

Follow-up: [five complete-content Win31 pairs](win31-complete-paint.md) now connect reviewed native RGB content with successful EndPaint. Results are mixed and instrumented; this does not close Win95 or uninstrumented acceptance.
