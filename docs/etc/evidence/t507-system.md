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

Large from F t507s1a passed 104 unit runs and 43 gates,
including Console-17 and Window-17. Dual publication verified.
Product / stage / publish / test in seconds (addons reused) 19s / 8s / 6s / 582s.
Package manifest SHA256 91facf8f21e2d1a131d0a1a6e352ddc161273efca7789f3dcef5a285b3f85fda.

## Stage 2 workload review

No production change accepted. Release A is t507s1a. Candidate B
(t507s2a, private build, never published) replaces the extra remote
PC input PEEK with a local check at NTCON. Feed echo abc7 and exit
in 80x30 fixtures through the real launcher. ABBA orders on separate
physical roots, same optimized release flags and observer per series.
Require current prompt and echo acknowledgements, a separate abc7 line,
exit 0 and clean retirement for each launch. Latency is observed text
availability, including sampling and scheduling. Four-character burst
is the space and abc, single is 7. Next prompt covers Enter and result.
Exit tail starts with the exit echo. No pixel or physical keyboard
claim. The resource run adds a 500 ms idle period and observes process
identities independently, so do not combine its times with latency.
Tiny samples, p95 equals maximum. Values are min / median / max.

latency1 32 launches, observer SHA256 3A1D18CFFAFAC329B0C6C8598215546611A2DE6B509CFE96B1ABD0203199A687.

| Group | n | firstConsolePromptMs | routeChangeMs | burst4Ms | singleMs | nextPromptMs | exitTailMs | run16Ms |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| A-Console-CMD | 4 | 766/820.0/860 | 46/62.0/63 | 516/602.0/657 | 469/593.5/640 | 578/601.5/672 | 172/195.0/219 | 3781/4265.5/4297 |
| A-Console-COMMAND | 4 | 766/851.5/1156 | 47/55.0/63 | 125/164.0/250 | 125/195.0/219 | 594/648.5/672 | 63/78.0/78 | 2453/2492.5/2734 |
| A-Window-CMD | 4 | 812/867.0/922 | 78/94.0/94 | 172/195.5/234 | 172/187.5/203 | 172/203.0/219 | 187/195.0/204 | 2015/2211.0/2313 |
| A-Window-COMMAND | 4 | 734/797.0/829 | 328/367.5/406 | 156/172.0/219 | 156/172.0/218 | 438/531.5/578 | 47/54.5/62 | 2313/2414.0/2563 |
| B-Console-CMD | 4 | 812/836.0/922 | 47/54.5/63 | 594/640.5/688 | 640/656.5/703 | 563/633.0/782 | 187/195.5/204 | 4234/4289.0/4485 |
| B-Console-COMMAND | 4 | 719/820.5/1188 | 46/47.0/78 | 125/195.5/390 | 125/195.5/297 | 578/641.0/687 | 62/70.5/78 | 2281/2500.0/3016 |
| B-Window-CMD | 4 | 703/734.5/1046 | 78/101.5/110 | 172/195.5/219 | 187/195.0/312 | 188/188.0/219 | 188/211.0/266 | 1953/2211.0/2484 |
| B-Window-COMMAND | 4 | 704/718.5/813 | 328/359.0/406 | 125/187.5/234 | 157/172.0/172 | 484/515.5/594 | 47/62.0/62 | 2329/2390.0/2500 |

resources1 16 launches, observer SHA256 A6DC5AD62E75B2EECE22584A1E7445D526DEB5A681FF45F9D6803D42CE1BC1C3.

| Group | n | workerIdleCpuMs | workerInputCpuMs | workerTotalCpuMs | workerPeakWSBytes | workerPeakCommitBytes | ntconIdleCpuMs | ntconInputCpuMs | ntconTotalCpuMs | ntconPeakWSBytes | ntconPeakCommitBytes |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| A-Console-CMD | 2 | 109.375/132.8125/156.25 | 140.625/164.0625/187.5 | 546.875/578.125/609.375 | 26722304/26722304.0/26722304 | 22781952/22784000.0/22786048 | 0/0.0/0 | 15.625/54.6875/93.75 | 140.625/164.0625/187.5 | 9015296/9023488.0/9031680 | 2977792/2981888.0/2985984 |
| A-Console-COMMAND | 2 | 15.625/15.625/15.625 | 218.75/257.8125/296.875 | 578.125/640.625/703.125 | 13418496/15120384.0/16822272 | 31907840/31913984.0/31920128 | 0/0.0/0 | 0/7.8125/15.625 | 78.125/85.9375/93.75 | 14389248/14436352.0/14483456 | 8253440/8312832.0/8372224 |
| A-Window-CMD | 2 | 62.5/93.75/125 | 62.5/78.125/93.75 | 343.75/359.375/375 | 26705920/26728448.0/26750976 | 22753280/22769664.0/22786048 | 187.5/218.75/250 | 31.25/46.875/62.5 | 375/437.5/500 | 36970496/36997120.0/37023744 | 9854976/9902080.0/9949184 |
| A-Window-COMMAND | 2 | 31.25/31.25/31.25 | 343.75/382.8125/421.875 | 703.125/796.875/890.625 | 13586432/13649920.0/13713408 | 31997952/32008192.0/32018432 | 187.5/195.3125/203.125 | 31.25/39.0625/46.875 | 390.625/398.4375/406.25 | 36491264/36591616.0/36691968 | 9420800/9484288.0/9547776 |
| B-Console-CMD | 2 | 31.25/54.6875/78.125 | 203.125/242.1875/281.25 | 484.375/515.625/546.875 | 26714112/26718208.0/26722304 | 22773760/22781952.0/22790144 | 0/0.0/0 | 46.875/54.6875/62.5 | 140.625/140.625/140.625 | 8937472/8962048.0/8986624 | 2895872/2930688.0/2965504 |
| B-Console-COMMAND | 2 | 15.625/15.625/15.625 | 328.125/335.9375/343.75 | 687.5/726.5625/765.625 | 13533184/15202304.0/16871424 | 31899648/31934464.0/31969280 | 0/0.0/0 | 0/0.0/0 | 78.125/85.9375/93.75 | 14364672/14383104.0/14401536 | 8253440/8273920.0/8294400 |
| B-Window-CMD | 2 | 46.875/54.6875/62.5 | 125/125.0/125 | 359.375/382.8125/406.25 | 26730496/26734592.0/26738688 | 22777856/22784000.0/22790144 | 203.125/210.9375/218.75 | 15.625/31.25/46.875 | 421.875/437.5/453.125 | 36814848/36947968.0/37081088 | 9932800/10012672.0/10092544 |
| B-Window-COMMAND | 2 | 15.625/46.875/78.125 | 468.75/476.5625/484.375 | 765.625/851.5625/937.5 | 13578240/13592576.0/13606912 | 31866880/31909888.0/31952896 | 187.5/187.5/187.5 | 31.25/78.125/125 | 437.5/468.75/500 | 36741120/36771840.0/36802560 | 9527296/9654272.0/9781248 |

The I/O path through nt_event.c, ntvdm_console_read_pc_input,
ntvdm_console_read_input_tagged, ntcon_worker_exchange, frontend-base
and NTCON console_channel.c uses returnable records. worker-base input
watch handles notification separately. The native consumer delivers
Console records to the hidden Console and samples it, it does not use
the DOS five-record conversion. Both routes return frames through the
frontend. Service authority and teardown stay as in stage 1.
The slower native Console observation is present in A and B and
does not identify which process accounts for the extra elapsed time.

The measured reduction in exchanges did not deliver a consistent latency
or CPU gain. All four burst medians increased. Native controls also
varied. No causality claim. Reject the added complexity and extra
empty-wake costs. Neither latency nor CPU figures support moving state
between workers. No peak summation across processes.

Candidate-only costs use T505 CC/depth/return or goto counts and PE file,
text, rdata and data. Peak CC 179 to 180, touched production total
including collect_console 235 to 238. No new heaps or threads. Private
candidate results below precede the production trial.

```text
src/compat/console_compat.c -178
ntvdm_console_read_pc_input (15, 4, 7) (12, 4, 5)
src/compat/console_services.c 305
ntvdm_console_read_input_tagged (31, 3, 3) (33, 4, 4)
src/compat/include/conapi.h -10
src/compat/include/console_input.h 400
ntvdm_read_input_provider added (1, 1, 1)
src/ntcon-exe/console_channel.c 296
read_input (4, 2, 2) (6, 2, 3)
src/ntcon-exe/console_frontend.c -46
frontend_console_dispatch (179, 6, 8) (180, 6, 8)
src/ntcon-exe/frontend_session.c -78
test/integration/console-input-batch/console_input_batch_test.c 55
main (84, 4, 1) (85, 4, 1)
test/integration/console_input_contract_fixture.c 117
test/integration/native-console/console_client_test.c 550
main (251, 5, 4) (255, 5, 4)
test/integration/ntcon/console_channel_lifetime_test.c 300
Images 13 5843968 5843968
ntcon.exe [425984, 195872, 210264, 7944] [425984, 195952, 210296, 7944]

```

## T507 candidate B, private study on 29bee1222

Use nowait.diff. git apply --check succeeds. No tracked changes here. One existing READ instead of PEEK and READ for a nonempty PC input batch. No new opcode, IPC, object, cache, thread, change in wire layout or MVDM mirror. The existing internal tagged function's sixth argument now names a DWORD flag rather than a Boolean. Existing FALSE/TRUE values still designate consuming READ and explicit PEEK. The only new value on that local call is the existing CONSOLE_READ_NOWAIT (=2), not sent on the wire. PC input always asks for receipt storage. Shared static inline GetProcAddress resolution removes duplicate dynamic provider declarations, adds no exported API. The machine's SDK 22621 x86 Kernel32.lib had no import symbol for ReadConsoleInputExW.

### Semantic review

- Production src/mvdm-host/softpc.new/host/src/nt_event.c:420 calls the PC reader after WaitAny handling of suspension. Validate capacity and flags, leave queue untouched at zero mouse capacity, preserve one five-record batch and up to forty expanded transitions. Worker history appends zero records on an empty read, not one. nt_keyboard_history is reset by InitKeyHistory at startup and flush. Explicit PEEK callers remain non-consuming.
- Local unbound NOWAIT uses ReadConsoleInputExW(...,2), never blocking ReadConsoleInputW after an observation that can go stale. Absent provider yields ERROR_CALL_NOT_IMPLEMENTED. Ordinary local blocking reads and explicit peeks keep their native APIs. A bare frontend dispatch with no owner->read_input or owner->enter uses the existing nonblocking provider for receipt-bearing READ as well. Zero-mode blocking native tests are unaffected.
- Real frontend_io_channel has enter/leave and read_input. While holding the existing I/O lock, use frontend_session_read_owned(peek=TRUE,returnable=FALSE) for at most one visible record. Empty/failed observations leave live history and retirement markers alone. This deliberately reuses the simulated release logic for markers; a raw input_count check would be wrong. Only then reconcile the original live receipts once and consume. Actual output records, receipt reconciliation, PREPEND_KEYS and pending readiness reset remain with their original owners. No speculative input payload or lock is retained. The normal source-retirement PEEK may still temporarily clone ledgers as before.
- VM frontend through mvdm_vm_executor.c registration, ntvdm-exe/softpc/mvdm_vm_io.c and compat/mvdm_vm_input.c:91 already consumes min(queued,capacity), with no OS input wait. Copied VM input and accepted prepends have zero receipts, mvdm_keyboard_history_live omits zeroes. Preserve rejection of live payload for this endpoint. Existing VM direct tests in mvdm_vm_executor_test.c. Not a real nested guest replay.
- Failed final READ still reports the checked exchange/error path and terminal failure event once. The obsolete gap for detachment or a new input source between separate worker PEEK and READ goes away. A disconnect after frontend consumption before receipt delivery remains a terminal transport fault; no new exactly-once guarantee.
- Wire v32, 112 + 120 + 60 = 292 bytes and one exchange, one ready acknowledgement and one direction lookup removed per nonempty PC batch. The controlled 1,000-input case saves 200 exchanges, 58,400 bytes. Empty readiness wakes still use one exchange and may now send the current live payload, 0 to 800 extra bytes and one bounded history scan. No end-to-end timing claim. No static code savings claimed; production 30 additions/18 deletions and test 22 additions/8 deletions. C1/C2 unchanged.

### Cost by changed function

cost.py counts physical lines and lexical if/case/for/while/do/?:/&&/|| tokens, comments/literals stripped. No callback added to the wire.

| Source function | Lines | Tokens | Effect |
| --- | --- | --- | --- |
| ntvdm_console_read_pc_input | 47→43 | 14→11 | no remote duplicate probe |
| ntvdm_read_input_provider | 0→4 | 0→0 | one static resolver shared by three sites |
| ntvdm_console_read_input_tagged | 44→48 | 30→32 | native no-wait branch and unavailable API |
| collect_console | 18→18 | 5→5 | uses the same provider |
| read_input | 10→14 | 3→5 | guarded local one-record read before live folding |
| frontend_console_dispatch | 434→433 | 178→179 | owner->enter absent no longer blocks receipt reads |

### Private x86 verification

MSVC compiled the changed units under this directory only. No production broker. Private desktop via Windows CreateDesktop. Existing credentials and global BaseSrv never used. Tests use controlled queue or isolated native consoles.

- console-input-batch: absolute and relative 1,000 events, queue pressure, scanless expansion, key receipts and return PASS, 200 READ and 0 implicit PEEK, explicit PEEK still tested.
- console-input-contract: local NOWAIT empty and existing native read PASS, exit 0.
- console-channel-lifetime-test --private-desktop-full: exit 0, life.txt, 443→443 handles. Mode 1 round 0 now includes an empty READ omitting the live list before original receipt is returned and reread unchanged.
- console-client-test --broken-pipe: final rebuilt fixture exit 0, client.log. Adds bare frontend, one sequence step for a nonempty batch, empty NOWAIT and disconnect. First mixed private link using existing worker test objects stopped at :382 before the read tests with a NULL mouse binding. Recompiling actual console_client.c and mvdm_softpc_mouse_context.c with the fixture resolved the mismatch. The identification of which old object caused it is unproven. No shared objects replaced. Require the normal layered build including all affected consumers after admission. Default idle-peer run not claimed.

## T507 S1, phase 3 fixture reuse review

Read-only inspection of checkout 6a0fe9f7f and existing builds. No product or fixture execution, no generated-tree edits. The earlier isolated observation belongs to build/t506-io-prestudy-b, not a delivery gate.

### Confirmed cause of the private failure

The old test-specific console_client.obj was indeed selected by the private linker. In build/t506-io-prestudy-b/link.py the alias substitution falls back to the existing worker object unless the corresponding private .c.obj exists. Only the changed files had initially been compiled. The command taken from build/.ninja/msvc-x86-release/worker/build.ninja uses obj/tests/console_client.obj, which is separate from obj/adapter-win32/console_client.obj used by the product. The fresh test saw a null owner.host_context.mouse and failed the service check at test/integration/native-console/console_client_test.c:381-382 before it exercised any READ.

Actual COFF evidence from MSVC dumpbin /DISASM:NOBYTES on Dec 19, paths below relative to that worker cache. Hashes are SHA256 prefixes.

| Input | Date | Digest | x86 offset |
| --- | --- | --- | --- |
| obj/tests/console_client.obj | Dec 15 | f21652d4e51c | writes mouse at session + 80h and console_client at +588h |
| obj/adapter-win32/console_client.obj | Dec 19 | 346da9abc753 | +7Ch and +584h |
| Private fresh console_client.c.obj | Dec 19 | fd605863693f | +7Ch and +584h |
| obj/compat/mvdm_softpc_mouse_context.obj | Dec 16 | fb391d7ceb1f | reads context + 24h |
| Private fresh mvdm_softpc_mouse_context.c.obj | Dec 19 | 7ef4f66443fe | reads context + 24h |

Commit 7bd0e85fa (T500, Dec 16) removed a four-byte mvdm_command_guest_state pointer at src/compat/include/host_context.h:63. session.host_context starts at 58h in both writers. The stale writer and the fresh reader demonstrably disagree by four bytes. Rebuilding the reader did not change its access. No product layout change or extra runtime check is appropriate.

### Real build ownership

- tools/build/worker/units.cmake:560-569 creates the two test objects and links console-client-test.exe. tools/build/worker/targets.cmake:13-40 selects OBJECT libraries, and tools/build/ObjectAliases.cmake:12-51 batches aliases only by common consumers, copying only differing bytes. Here obj/tests/console_client_test.obj and obj/tests/console_client.obj share a single explicit Ninja output rule with both real CMake objects as prerequisites. Those two aliases each match their CMake objects. The product has its own source-profile alias. A stale optional target on disk is expected when nobody requested it.
- Read the worker's binary .ninja_deps directly, without running Ninja. The old producer has 27 recorded headers including both session.h and host_context.h. The test has 38 including both. Both are newer than the Dec 15 objects, and the test source itself changed Dec 19. The product writer has 41 headers including both. The shared mouse reader has host_context.h. An ordinary explicit build of this fixture will invalidate the old objects. Do not infer freshness from the source alone, copy an object between profiles, or bypass the build graph.
- The old optional console-client-test.exe (Dec 15, fc1097fa29fa) is absent from the Full manifest of test gates. It is selected by the dedicated standalone transport runner. Likewise console-input-contract.exe is a separate integration case. Its runner test/integration/observation/verify-console-contracts.mjs:44 requests console-contracts before execution.
- Full uses tools/audit/Invoke-ProductVerification.mjs:619 → test/integration/observation/verify-console-input-batch.mjs:38 → buildFixture(x86, console-input-batch). The controlled fixture includes console_compat.c and console_legacy.c, and its own graph compiles console_services.c. Both source inclusions plus console_input.h and host_context.h are in fixtures-x86/.ninja_deps. It does not link the old test-specific worker alias. Worker-base.lib is an explicit file dependency. The Dec 19 04:42:16 executable is newer than console_services.c (04:36:32) and worker-base.lib. build/delivery-t506p2a/Full/console-input-batch/build.log records a valid cache hit and run.log includes the pressure and order witnesses. This does not prove the standalone transport fixture ran in Full.

### Narrow correction and scope

Two standalone consumers previously ran pre-existing executables without asking the graph to refresh them. test/integration/verify-frontend-transport-contracts.mjs recorded a hash, which only identifies the old file. test/integration/observation/verify-input-source-handoff.mjs compared before/after hashes but still did not prove the build inputs were current. Private selected.diff requests the selected targets through the existing buildUnitGroups before sampling the executable identities, coalescing repetitions and retaining alternate explicitly frozen caches. It also checks for input drift after transport runs. No unselected product matrix or test suite is requested.

Static checks: git apply --check succeeded, node --check passed on both private scripts. All ten targets exist in the live Ninja descriptions: three x86 worker images, five x64 frontend images, one x64 worker image and one fixtures-x64 target. No test or desktop was started during this review. For acceptance use the registered worker transport, private desktop and handoff paths, including an unchanged second invocation only if tracing incremental cache behavior is required.

Other external references: tools/build/fixtures/{console-contracts,private-drives,base-contracts}.cmake consume worker-base.lib, obj/bios/virtual.obj and the resources, classifier-path and config product aliases. These are file dependencies, not producers in the fixtures graph. A bare direct-only fixture build does not regenerate the external product. Normal layered delivery first builds product prerequisites, and verify-host-object-fixtures.mjs intentionally freezes its selected external inputs. No observed stale gate from those references. Do not start a second uncoordinated worker-cache writer inside a running Full lane or silently rebuild a frozen unit input. For standalone drive/console probes request the specific prerequisite from its owning graph first. No automatic change to these paths is included.

## Stage 2 delivery

The private trial was removed in full. Keep the existing PEEK followed
by READ on available input. The new batch assertion verifies that an
empty probe does not call READ. The real pipe fixture probes an empty
queue without live data before returning the same receipt byte for byte.
New checks raise main from 84 to 85 and run_case from 140 to 143 CC,
depth 4/5 and return or goto counts 1/0 unchanged. One extra test-only
PEEK with its reply, no additional product traffic or shared history.

Both standalone scripts now request only their selected targets with
the existing buildUnitGroups API. Existing external frozen caches stay
read-only. Two JS import sites, one selection branch, two graph/target
selectors plus one architecture choice, one postrun hash loop. No
new module or protocol. Tests +29/-7, production +0/-0. The selected
input list survives until the second hash check. Extra Ninja checks and
MSVC environment preparation are deliberate. No test memory measurement.
5/5 private transport contracts (channel lifetime, variable, normal,
broken, close-hang) and 14/14 source handoff cases passed in transport1
and source1. No launch timeout or cleanup gate was lowered.

t507s2b uses F for NTCON and final client tests and retains the
console-input-batch gate. All 13 image file and section sizes equal A.
No B, C1 or C2 changes. C1 201/980 and C2 2706/7122.

Large from F t507s2b passed 104 unit runs and 43 gates,
including Console-17 and Window-17. Dual publication verified.
Product / stage / publish / test in seconds (addons reused) 47s / 8s / 6s / 564s.
Package manifest SHA256 c7b5ea155e0df774603c3696a5f4b08e5e617130e724544b6181dbd7c15e3dbc.

## Stage 3 cross-check

## T507 media, I/O and WOW evidence

### Reproduction and limits

Run python -B build/t507-media/extract.py from the repository root after each completed delivery. The default discovers delivery-t507* or append explicit delivery IDs (without the delivery- prefix) for any of stages 1, 2 or 3. Extraction reads existing evidence only. It writes attempts.csv, gates.csv, matrix.csv, bitmap.csv, ole.csv, images.csv, audio.csv and witnesses.json here. No rebuild, launch or test is hidden in extraction. Gate names are exact. Carried PassedIn records do not count as new observations. Missing files or gates do not mean zero elapsed. Review every attempt including interrupted runs, not only the latest report. Read matrix.csv alongside attempts.csv for first-attempt scope.

Original source reference 40a633e0d, component boundary 72d1a72f29, horizontal e18f1bbd9 and admission 9780bbe45. The original source revision has no matched Full or media CPU receipt in the supplied comparable set. S1 P6 below is an early post-change observation. It is not a measurement of 40a633e0d. Sources are docs/etc/evidence/t497-s1-p6-result.json, t497-s21-p1-result.json, t497-s26-p1-result.json and build/delivery-*/Full/timings.json. T501 changed the audio backend, source subsets, tooling and test selection, T502 font gathering, T503 WOW identity refresh, T504 mirror audit, T505 component cleanup and T506 provider/build ownership. Different tests, input identities, build layers, wall-clock contention, profile and inclusion of unit tests prevent attributing whole-run differences to product speed. No driver or mirror implementation was audited or changed here.

### Gate observations

First-attempt wall time in seconds. F means failure. Dash means unavailable under that exact name. Last column is the median and observed min–max of six passing T503s1a, T504s1a, T505s1b, T505p2a, T506s1a and T506p2a runs. These different packages are useful for scheduling estimates only. Max is an observed tail, not a percentile estimate. Concurrent gates overlap. Do not sum them.

| Workload | T497 S1 | S21 | S26 | T506 P2 | Recent n=6 median [range] |
|---|---:|---:|---:|---:|---:|
| DOS audio | 94.653 | 123.384 | 147.555 | 63.133 | 57.706 [47.833–63.133] |
| Windows 3.1 desktop audio | 137.804 | 139.370 | 240.704 F | 129.417 | 119.556 [106.904–141.018] |
| Windows 95 desktop audio | 409.118 F | 227.797 | 370.744 | 177.706 | 159.822 [148.213–177.706] |
| DOS4GW NESticle | 21.824 | 21.747 | – | 28.667 | 27.342 [26.823–28.667] |
| DOS redirector | 41.725 | 38.511 | 61.055 | 24.870 | 22.523 [20.058–28.913] |
| Guest LFN | – | 29.572 | 36.206 | 24.706 | 20.642 [18.513–24.706] |
| W9XFAT | – | – | – | 188.171 | 167.952 [156.402–188.171] |
| WOW frontiers | 67.675 | 67.616 | 67.645 | 72.955 | 70.014 [69.320–72.955] |
| WOW bitmap | – | – | – | 11.620 | 9.747 [8.460–11.620] |
| WOW controls | – | – | – | 23.694 | 22.389 [15.396–48.861] |
| WOW guest controls | – | – | – | 40.917 | 33.545 [31.724–41.011] |
| WOW OLE descriptors | – | – | – | 190.168 | 154.326 [152.816–190.168] |
| WOW native launch | 35.326 | 31.888 | 44.902 | 22.076 | 16.914 [15.967–22.076] |
| WOW SOL options | 55.466 | 37.624 | 48.555 | 22.691 | 17.457 [16.923–22.691] |
| WOW window borrow | – | – | – | 18.151 | 16.885 [12.383–27.746] |

S1 first attempt passed 34/36, then 0/1, 2/2 and 1/1. S21 passed 37/37. S26 passed 32/34, 4/5 and 1/1. The first failed retirement and Win31 audio. The second still failed Win31 audio. Retain the later 229212 ms audio pass separately. T502 failed guest-lfn at environment guard, 42/43, then ran only that gate in the 47818 ms supplement. T506 P2 from C1 passed 43/43 in 672422 ms including unit-tests (213274 ms). package digest A7EA209DB11D592CCD93B7695133ACA34DFAF3441B52171F4FA7888FF3DE5D2A. The execution and publication wrappers are separate.

### Endpoint evidence and ownership

* Audio. T501 S2 settled on the single MVDM WinMM provider. CPU owns DMA progress and IRQ, audio completion wakes it, reset cancels pending output. A submitted header or IRQ cannot establish rendered sound. See docs/etc/evidence/t501-s2.md lines 40–62 and 271–316. The T506p2a DOS receipt has reset 170, version 2.01, one IRQ and one probe IRQ and rendered 500/1000 Hz. Each Windows desktop made one guest start and a fullscreen round trip, both WAV and MIDI reopened twice with eight MCI operations each. verify-guest-windows-audio.mjs:73–94 validates the audio output and ordered operation results. Phase 3 guest milliseconds and peak spectral ratios in audio.csv are distinct from host elapsed time.
* Windows 3.1 WAV 1209/1263 and 0.999915/0.999888, MIDI 2801/2856 and 0.960420/0.858888. Windows 95 WAV 1947/1866 and 0.999915/0.999888, MIDI 2202/2593 and 0.960390/0.854811. T501 S2 Windows 95 WAV 2413/1855 and MIDI 2293/2700. Two rounds do not establish throughput, exact reproduction, host CPU or scheduling latency. Keep the independent output witness, no shorter dwell based on IRQ.
* Graphics. ntvdm-exe/win32/console_client.c:138–140 attaches the publisher, compat/console_graphics.c:129 signals source work, compat/publication.c:121–163 owns events, pending payload and heap-copy lifetime. compat/console_services.c:797–815 bridges transmission. ntvwm-exe/presentation.c:194 offers a captured snapshot with distinct lifetime. Removing the deferred copy requires proof that the producer retains the source until handoff and final drain. NESticle graphics-result recorded three 640×400 frames with menu present, hidden and present again. This is an image transition witness, not frame rate. t502-runtime.md reports eight alternating 30000-call pairs for each profile. Equal font-bank wall medians decreased from 10.043 to 4.594 μs (386) and 10.105 to 5.251 μs (486). Distinct 486 CPU rose from 8.659 to 8.854 μs. Actual Window EDIT, four measured rounds per configuration after warmup, gave 386 worker wall median 3287 [3219–3538] to 3285 [3109–3306] ms, CPU 1398 to 1375. 486 wall 3330 [3212–3472] to 3221 [3127–3369], CPU 1516 to 1398. Overlap precludes a general speed claim.
* File I/O. compat/guest_fs.c:369 retains the single wide path resolution and encodes the prefix for DBCS-safe offsets. Its 32768-WCHAR output allocation is 65536 bytes per reached call, no lifetime or concurrency evidence supports a global scratch buffer. T506p2a LFN COM and EXE had code page 437, phase 7 and exact enumeration bytes. W9XFAT DOS, missing, duplicate, combined negative and Win95 guest file checks passed. Do not generalize the 437 cases to multilingual validation. dos-redirector-netapi/timing.json reports 8654 ms preparation, 3797 body, 425 reset and 253 cleanup within 13132 ms, compared with 24870 ms outer. Neither is isolated file throughput. t502-runtime.md lines 117–145 reports two 486 pairs per system from staged process creation to successful LFNAPI receipt. Windows 95 baseline wall/CPU pairs 13280/9234 and 12785/8672, font 12718/8844 and 12545/8797. Windows 98 baseline 33957/28344 and 35029/29891, font 33764/28344 and 33998/28516. ME baseline 52058/45031 and 49431/43094, font 50043/43250 and 49654/42875. A 20 ms sampler and small samples do not establish file service regression.
* WOW. T506p2a guest controls ended at phase 8, 14 created, 12 destroyed, two leaving, zero errors. Preserve native registration and nested calls, not just exit status. docs/etc/evidence/t503-window-refresh.md lines 87–110 records two fresh processes per variant in ABBA order, two opens each, 15-second observation and game-thread CPU. SOL first open wall/CPU 317.6/211.0 to 293.2/203.0 ms. Repeat 67.2/62.5 to 70.6/62.5, ranges 64.8–69.6 and 69.2–72.0. Repeat custom +4.0 ms and scores +2.3 ms, paint stabilization +24 and +31.5 ms. Intervals overlap. Preserve these possible regressions, 15.6 ms thread CPU granularity and sample count. T503 isolated requested allocation reductions (5468 and 245212 bytes to 5200) are separate from process memory.

### Stage 3 recommendation

1. Remove repeated OLE graph invalidation. The actual control lane in tools/audit/Invoke-ProductVerification.mjs:477–488 runs two clipboard formats times reject and roundtrip, with separate evidence, test processes, ownership and cleanup. verify-win16-shell-hook-probe.mjs:90–91 and 113–129 requests default shell probes then the OLE peer with an explicit WOW32 path. BuildFixtureGraph.cmake resets NTVDM_OLE_PROVIDER to empty on the next default call. The signature includes options and the cache digest. This changes graph identity even when no native inputs changed. On T506p2a the three serial configure + generate costs were 22.0, 17.9 and 18.1 s, including two no-work invocations. Across six recent runs 50.6/52.6/56.0/51.6/52.1/58.0 s, median 52.35 s. These are CMake-reported durations, not a promise of equal savings. Build lock, process launch, guest work and other lanes remain.
2. ole.diff is a proposed test/build-only change (+6/-1, two files). Keep the same command, validation and existing configure-build.lock. Append -ole to the binary directory after acquiring the lock for just this target. Only the OLE DLL source path in the test changes. No production or mirror changes, calls, allocations, data copies or waits added to the product. One conditional CMake decision. No C functions change. Existing guest-probes/shell CLIPREJ remains in the default graph. A second cache costs disk and first configuration. No declarations of unconditional providers, no environment mutation, no bypass of Ninja. A standalone caller uses the same command, but must look for OLEHOST.DLL in fixtures-x86-ole. Verify both formats and both directions, checked original rejection, malformed input, exact image and map RVA, guest cleanup and hash records. Missing or mismatched providers must still fail. Warm repetitions must retain Ninja dependency checks and no forced default graph reset. Compare ole.csv to the old gate and track first-time configuration separately.
3. WOW bitmap scheduling. unit-targets.mjs:46–53 begins timing before prepareUnitBuilds. fixture-process.mjs:68–90 prepares the MSVC environment per Node process. Across six passing runs the difference between inclusive group time and child wall was 7017–9734 ms, median 7899. Ninja's child was 740–1379 ms, fixture 216–335 ms. T506p2a no work, 9734/1041/246. The interval before child launch cannot be Ninja lock time for this target. It includes setup and possible process scheduling. Unit writers already finished per Invoke-ProductVerification.mjs:639–646. Do not skip the build based on presence or carry compiler environment into a guest to reduce this cost.
4. Memory. No matched peak working set, private bytes, capture-to-display latency or per-gate CPU series in the inspected Full witnesses. T506p2a NTVDM 2350592 disk bytes, WOW32 873984, NTCON 425984, NTVWM 391680. images.csv records hashes and sizes against runtime manifests. No claim of reduced RSS. Keep stages and profile selection explicit. Retain the original nonzero failures and timing outliers. This evidence-only pass did not run the product or modify tracked files.


### Final acceptance

The media notes above record the pre-change diagnosis. The approved
implementation isolates the peer under fixtures-x86-ole after acquiring
the original x86 graph lock. Only the caller that consumes OLEHOST.DLL
changes path. Separate cache and configuration stamps cost disk space
and one cold configure. Retain all map, DLL, guest probe and toolchain
dependencies. Shared graph dispatch requires selection from A. One
additional CMake condition at module scope, no functions introduced.
Test +1/-1, build +5/-0, no assembly changes. No relaxation of timeouts,
guest behavior, independent probe contexts or release-hash checks.

Gate elapsed in ms, OLE configure plus generate in seconds for all
four probes including cold configuration. Gate times can overlap.

| Delivery | Scope | Full ms | Cooked | Console | Window | WOW bitmap | OLE | OLE configuration s |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| t506p2a | C1 | 672422 | 40797 | 67234 | 62842 | 11620 | 190168 | 58.0 |
| t507s1a | F | 554167 | 4820 | 68344 | 55933 | 9983 | 149362 | 49.3 |
| t507s2b | F | 538799 | 4620 | 67490 | 54950 | 9674 | 152859 | 50.4 |
| t507s3a | A | 516414 | 4292 | 60116 | 57563 | 8198 | 132676 | 21.8 |

Final graph audit using T506 native-source-graph on the 13 actual
images matched every compiler owner set. Relative to the T506 P1 table
only NTVDM changed from 526/525/531 compiler records/sources/project
inputs to 525/524/530 after A20 removal. Within T507 no product changes,
no new product edges, owners, call layers, copies, heap objects, waits,
cleanup paths or shipped files. Total 8 test/build files +48/-20 across
the three stages. No new runner or duplicated product path.

B plus C1 ended at 93,799 physical lines compared with 107,332 at
T501 S15 entry. The 13,533 reduction (12.61 percent) falls 40,133
lines short of the stretch. No credit for code movement. The remaining
XP obligations and rejections are recorded in [T501](t501-s15-prestudy.md),
[component review](t505-components.md) and [layer review](t506-layers.md).
C2 closure preserved. No unsupported performance extrapolation across
hosts, CPU profiles or historical suites.

Large from A t507s3a passed 1039 unit runs and 44 gates,
including Console-17 and Window-17. Dual publication verified.
Product / addons / stage / publish / test in seconds: 24s / 27s / 9s / 6s / 543s.
Package manifest SHA256 184fa0a76e45f8d9891c6e02929ad201370d6c50a71799948b7c6b2851ced7c5.

The four OLE runs retained all ten step logs and all verdicts. Only
the first native peer needed configuration (20.5 s plus 1.3 s generation).
The second peer and all ordinary probe configurations were reused. The
observed gate delta vs stage 2 was -20.183 s. Different layer selection
and concurrent work preclude attributing the entire Full difference
to that change. Final thirteen-image file and principal section sizes
match stage 1. Full gate time excludes preparation by delivery.cmd.
