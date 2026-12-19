# T507 whole-system acceptance

[Scope](../../proposals/proposal-whole-system-architecture-performance-001.md)
and [layer evidence](t506-layers.md). Stage 1 starts from 6a0fe9f7f.
The columns below count tracked files / text lines / bytes by owner, including
documentation, assets and generated inputs when tracked. Use archive bytes
for historical snapshots. Work is the stage 1 checkout with local newline
conversions. Do not interpret byte-only differences as source edits.
For physical code-only counts use the layer evidence. First T497 admission,
component close, horizontal close and current admission have respectively
41/355, 41/354, 41/354 and 40/341 distinct cross-owner include pairs /
resolvable include sites. These are lexical counts including guarded sites,
not runtime process edges. Resolve local path, src path, then unique suffix.
The current graph has 3966 src, 1486 test and 295 tools entries. Each has
a single owner. Mixed observation cases follow their product or shared
observer harness. CPU, DOS, upstream, mirror and addon tests keep their
separate owners and remain outside refactoring. No changes to protected
components. Runtime graph and compiled inputs follow T506 P2, including
the retirement of mvdm_a20. The major C1 reductions between the horizontal
and active baselines belong to T501. No new product speedup is inferred.

| Owner | f031dc7d4 | 72d1a72f29 | e18f1bbd9 | 6a0fe9f7f | work |
| --- | --- | --- | --- | --- | --- |
| src/addon | 94/18243/570592 | 94/18243/570592 | 94/18243/570592 | 113/19351/601199 | 113/19351/601500 |
| src/common | 64/4863/227360 | 62/4761/222165 | 62/4758/221317 | 62/4757/221216 | 62/4757/221216 |
| src/compat | 439/44433/1978078 | 439/43620/1939629 | 439/43503/1935160 | 412/39963/1774702 | 412/39963/1774730 |
| src/frontend-base | 5/441/21164 | 5/443/20674 | 5/441/20811 | 5/441/20811 | 5/441/20811 |
| src/lib-nxvm | 91/7321/397226 | 91/7321/397226 | 91/7321/397226 | 87/6326/353039 | 87/6326/353039 |
| src/lib-win32 | 74/4497/188962 | 72/4470/188210 | 72/4486/189080 | 72/4486/189080 | 72/4486/189080 |
| src/mvdm-guest | 1746/780825/26960114 | 1746/780825/26960114 | 1746/780825/26960114 | 1746/780825/26960114 | 1746/780825/26960114 |
| src/mvdm-host | 1040/415160/10905325 | 1040/415138/10905291 | 1040/415138/10905291 | 1040/415077/10902280 | 1040/415077/10902280 |
| src/mvdm-templates | 74/254829/12255530 | 74/254829/12255530 | 74/254829/12255530 | 74/254829/12255530 | 74/254829/12255530 |
| src/non-mvdm | 346/196638/6261415 | 346/196638/6261415 | 346/196638/6261415 | 197/57357/1976756 | 197/57357/1976756 |
| src/ntcon-exe | 24/5149/253627 | 24/5202/254643 | 24/5198/254290 | 24/5173/253192 | 24/5173/253192 |
| src/nthook-dll | 8/417/20424 | 8/414/20252 | 8/414/20252 | 8/416/20309 | 8/416/20309 |
| src/ntmon-exe | 3/664/33935 | 3/666/33750 | 3/666/33750 | 3/666/33750 | 3/666/33750 |
| src/ntsrv-exe | 24/9559/497131 | 24/9560/497052 | 24/9561/496846 | 24/9560/496738 | 24/9560/496738 |
| src/ntvdm-exe | 56/5110/256195 | 53/4881/247022 | 53/4877/246692 | 48/4482/228586 | 48/4482/228586 |
| src/ntvdmd-dll | 2/46/2545 | 2/46/2545 | 2/46/2545 | 2/46/2545 | 2/46/2545 |
| src/ntvwm-exe | 10/2140/105978 | 10/2137/105627 | 10/2137/105627 | 10/2132/105370 | 10/2132/105370 |
| src/run16-exe | 12/1056/48904 | 12/1041/48469 | 12/1041/48469 | 12/1016/47603 | 12/1016/47603 |
| src/vdmredir-dll | 3/66/3016 | 3/66/3016 | 3/66/3016 | 3/62/2854 | 3/62/2854 |
| src/vjoy-dll | 1/9/619 | 1/9/619 | 1/9/619 | 1/9/619 | 1/9/620 |
| src/worker-base | 8/481/23558 | 8/474/23225 | 8/475/23313 | 8/475/23297 | 8/475/23297 |
| src/wow32-dll | 18/1843/107877 | 18/1816/106875 | 18/1816/106875 | 15/1693/102015 | 15/1693/102015 |
| test/addon | 90/10720/506569 | 90/10720/506569 | 90/10720/506569 | 94/11609/542614 | 94/11609/542711 |
| test/common | 7/880/48775 | 7/916/50703 | 7/937/51670 | 7/936/51634 | 7/936/51634 |
| test/compat | 94/9958/465600 | 94/10022/468795 | 94/10050/470434 | 95/10093/471950 | 95/10093/472048 |
| test/frontend-base | 2/349/17049 | 2/363/16990 | 2/372/17476 | 2/372/17476 | 2/372/17476 |
| test/lib-nxvm | 39/5850/298141 | 39/5850/298141 | 39/5850/298141 | 38/5721/293695 | 38/5721/293695 |
| test/lib-win32 | 37/1820/99514 | 36/1820/99523 | 36/1825/100010 | 36/1825/100010 | 36/1825/100010 |
| test/mvdm-host | 156/22197/1005549 | 156/22249/1007832 | 156/22249/1007832 | 158/22780/1027900 | 158/22780/1028133 |
| test/non-mvdm | 19/1712/74991 | 19/1712/74991 | 19/1712/74991 | 15/1686/73979 | 15/1686/73980 |
| test/ntcon-exe | 15/4970/285420 | 15/5030/287734 | 15/5036/288231 | 15/5063/289818 | 15/5063/289818 |
| test/nthook-dll | 2/189/6599 | 2/189/6644 | 2/189/6644 | 3/205/8039 | 3/205/8039 |
| test/ntmon-exe | 6/763/40931 | 6/784/41956 | 6/784/41956 | 6/784/41956 | 6/784/41956 |
| test/ntsrv-exe | 26/8078/495985 | 26/8150/497334 | 26/8165/498092 | 26/8224/500863 | 26/8217/500594 |
| test/ntvdm-exe | 108/11081/503858 | 108/11106/505907 | 108/11106/505907 | 108/11144/500740 | 108/11144/500906 |
| test/ntvdmd-dll | 2/330/11804 | 2/330/11804 | 2/330/11804 | 2/330/11804 | 2/330/11804 |
| test/ntvwm-exe | 43/7327/400097 | 43/7369/402378 | 43/7369/402378 | 43/7404/404922 | 43/7404/404923 |
| test/observation | 300/48114/1529816 | 300/48113/1529741 | 300/48113/1529741 | 301/48390/1536706 | 301/48390/1537001 |
| test/run16-exe | 13/1429/70969 | 13/1426/70819 | 13/1426/70819 | 13/1426/70819 | 13/1434/71293 |
| test/shared-integration | 251/31112/1631123 | 251/31118/1631465 | 251/31118/1631465 | 252/31681/1652977 | 252/31681/1653253 |
| test/support | 53/5662/319725 | 53/5662/319715 | 53/5662/319715 | 57/5907/331900 | 57/5907/331911 |
| test/vdmredir-dll | 3/343/14627 | 3/343/14627 | 3/343/14627 | 3/343/14627 | 3/343/14627 |
| test/worker-base | 5/376/19811 | 5/421/22068 | 5/424/21993 | 5/424/21993 | 5/424/21993 |
| test/wow32-dll | 213/39111/1895187 | 213/39129/1894915 | 213/39129/1894915 | 207/36837/1791238 | 207/36837/1792143 |
| tools/tools | 280/21727/4879714 | 280/21722/4878619 | 280/21724/4878823 | 295/22568/4889022 | 295/22568/4889535 |

## T507 Stage 1 pre-study — launch, transfer, cancellation and exit

Read-only evidence from the current checkout, no process queries or tests. Product code details and build map are in build/t506-fed/review.md. All times below are gate elapsed milliseconds, excluding the outer gate-finally cleanup. Historical data are not a controlled benchmark.

## Source of elapsed time

Each column is build/delivery-<id>/Full/completed-gates.json. t506s1a was still running with 21 gates at sampling time. Only rows already marked passed are listed.

|Gate|t504s1a|t505s1b|t505p2a|t506s1a|
|---|---:|---:|---:|---:|
|rpc|26212|25873|25813|24210|
|native-gui|12165|15501|15205|13832|
|version-negatives|3079|2759|2530|2374|
|modern-edit-return|54676|49071|45587|44643|
|cooked-return|42097|40744|40760|40879|
|rapid-relaunch|8302|6705|7117|5669|
|interactive-relaunch|9518|8755|8543|8620|
|session-isolation|12783|12498|13056|12020|
|retirement-wiring|5245|7572|6265|6111|

Do not sum lane totals. tools/audit/Invoke-ProductVerification.mjs:635–655 waits for RPC before starting setup and control, then waits for both RPC and units before product and independent-control work. In t505p2a the control lane finished near 286 s, Window-17 near 466 s and the independent WOW tail near 603 s. Shortening the cooked test saves control-lane time and may reduce contention. There is no evidence for an equal Full wall saving.

## Guardrails and rejected changes

- modern-edit-return uses logon environment reconstruction, a distinct private runtime and a real modern editor (verify-command-native-edit-return.mjs:15–55). At t505p2a path lengths its seven lines request 107 × 100 + 7 × 1800 = 23,300 ms of fixed delay. The observed-control flag alone would fail. Console observer :1494–1509 expects a prompt after an ordinary line, but the absolute edit.exe opens a full-screen UI. Ctrl+Q is also below 32 and rejected as text. Separate work needs a positive File/Edit/View/Help and CRLF/UTF-8/1:1 screen assertion before Ctrl+Q, original Enter semantics, fresh returned native prompt, independent native echo and DOS MEM evidence, original exit 1. Do not silently remove Ctrl+Q or replace logon state with process defaults.
- interactive-relaunch deliberately feeds 12 exit lines with zero line-delay. The observer still applies 100 ms per character when report is non-null, 60 × 100 = 6000 ms. Changing to per-line acknowledgements would change the contract, and removing all pacing risks crossing into the wrong owner. Keep rapid-relaunch as separate batch turnover, retaining both 12-round checks, terminal markers and outer exit 19. Nested-window-handoff already selects actual milestones via verify-broker-io-handoff.mjs:44–84 despite the nonzero delay argument.
- t505p2a Console-17/Window-17 per-case summaries show total body 44320/37909 ms and cleanup 12648/10670 ms. t504s1a cleanup 11019/11082, t505s1b 12965/11118. Totals include stage identity validation, process snapshots and actual retirement. A host process snapshot is not itself proof of the time spent in image hashing or termination. Do not assume proportional savings. Avoid collapsing preflight and explicit postcleanup no-user checks across launches, removing stage identity checks or reusing a live shell. Scope a later measurement to these individual steps if the matrix becomes critical.

## Production authority and actual cleanup

- run16 launch_vdm preserves original CheckVDM admission. Resident workers return a parent receipt, newly started workers use StartVdmWorker. Native launch receives a target for startup diagnostics and retains the service receipt. run16/frontend_scope.c:191–223 waits on the broker before the receipt in a simultaneous signal, then retrieves the outcome, and finally asks for Console restoration separately. WOW startup and GUI return have different policies. Do not turn them into process-exit waits. NTVWM reports the real result and I/O status via common/rpc/native_command.c. NTSRV native_commands.c owns completion and failure, frontend_registry.c:64–159 owns route decisions. Only the selected channel closes after final I/O and both endpoint acknowledgements. A task completion alone does not require a worker exit. NTCON and embedded NTVDM join frontend-base channels before acknowledging disconnection. Keep NTVWM presentation_loop as the sole release-event consumer.
- RPC suite runs owned observer jobs and separately stamped fixture packages where required. verify-s7-rpc-fixtures.mjs:88–126 stops only directly created service objects, awaits their exit and independently checks all package users. The native worker-loss tests distinguish pending receipt from already completed receipt in broker_frontend_bootstrap_test.c:183–217. Tests of broker/client loss and service startup rejection are distinct even when the same EXE is launched.
- Full retirement-wiring does not by itself prove natural broker retirement. FullDeadlines defaults to 0. For all sampled reports retirement-dos-frontend.txt.assertions.txt explicitly says broker=fixture-cleanup. verify-broker-retirement.mjs:23–50 unsets observer OWN_JOB, selects DOS/native frontend faults, requires direct exit 1067, fault 91, observer 0 and no users. native-console/frontend_loss_noio_test.c:105–177 owns participant handles after a visible-prompt event, terminates the selected peer, waits for worker/front and launcher, then cleans residual processes including the broker. FullDeadlines=1 adds worker faults and requires a natural broker exit before cleanup. Preserve both contracts and their timelines.
- verify-ntvwm-session-management.mjs closes only owned workers via monitor RPC, aborts remaining controller children, releases pinned holds, joins sessions and verifies the independent CMD output/exit 23. Its stage-finally cleanup does not confer task success. verify-frontend-relaunch.mjs uses a supplied control stage. Invoke-ProductVerification.mjs:591–605 conditionally retires remaining users. verify-command-native-edit-return.mjs and verify-broker-io-handoff.mjs explicitly use an observer job, whose last handle closes when the observer exits (console_startup_observer.c:3019–3028).
- Verify-CommandExitStatus.mjs:282–333 owns generated files and conditionally retires users of each physical case, followed by the outer gate check. runtime-package.mjs:115–220 checks the real O:\tmp\nxxx, ownership marker, source and hashes. console_startup_observer.c:2348–2410 validates stage, exact image directory/basename and live handles for retirement. Cleanup in fixture-process.mjs:100 onward is supervisor fallback for a child deadline or abort. Remove none of those protections. No real-product proof comes from a cleanup action.

## Stage 1 delivery

Only the F integration scripts for run16 and NTSRV changed. No shared
fixture inputs changed. No image code or production edges changed.
The relaunch script gains nine lines and removes one. One additional
loop and two conditional expressions in module code. The RPC script
adds four lines and removes eleven. The deleted packageUsers function
had CC 2, brace depth 1 and one return. Its two callers use the already
imported runtime package module's equivalent runtimePackageUsers with
the identical process timeout and failure handling. No additional
allocation or process in that path. No test split or merge.

The cooked case now uses 45 current-cursor milestones including prompt
readiness before another line. Keep the existing observer's nonzero
line-delay selector. No 1 ms sleep on this path. No change to explicit
typeahead, physical chords or EDIT. Require new command text and the
matching result in snapshots 2/4/6 in addition to original snapshots
3/5/7 and the exact outer exit 19. The private physical trial first.txt
passed with 17234 ms milestone time. Under t507s1a the waits accounted
for 2796 ms and the gate took 4820 ms plus 218 ms cleanup. The new
assertions keep one small extra snapshot at a time. No test heap
instrumentation. No product behavior or memory change claimed.
