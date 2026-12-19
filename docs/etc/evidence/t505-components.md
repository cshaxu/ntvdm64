# T505 component quality and repair

[Plan](../../proposals/proposal-component-quality-review-001.md).
Admission 2540ac912, product 5a4c5abc1. The individual reviews below
start from each component's recorded T497 disposition. The common snapshots
use 72d1a72f29 and e18f1bbd9 as well. The T505 working sample includes
the P1 changes. No call chain, queue, interface or maintained helper added.

## P1 measurements

A pending auto-reset release was consumed by an unrelated zero-time probe
in the input thread. Keep a single release waiter. The lock still orders
consumption and final input return. The deterministic projected carrier
test fails on the original consumer and passes on x86 and x64 with the
fix. The separate observer race was reproduced on the original code and
checked with the full standalone package-identity tool. The native observer
and product still reject unidentified live brokers.

Retire three inherited diagnostic arrays (120 declared bytes). The T503
counter exclusion referred only to the new experimental counters.
Production objects have no remaining reads or writes. Retain the
linear edge budget inside the existing test translation unit.
Observed 291 edges for 32 nodes and 1155 for 128, limits 416 and 1568.
The creation, capture and graph lifetime tests remain active.
Carrier input removes one zero-time wait per eligible wake. No copy,
allocation, ownership transfer or call layer moved to another component.

| Changed C function | CC before / after | Peak brace depth | Return and goto sites |
| --- | --- | --- | --- |
| partial_window_next | 9 / 9 | 2 | 2 |
| partial_window_links_valid | 19 / 19 | 4 | 7 |
| research_checked_try | 14 / 14 | 4 | 8 |
| research_checked_store | 10 / 10 | 5 | 2 |
| borrow_window_relation_indexed | 23 / 23 | 3 | 9 |
| wow_user_borrow_client_graph | 68 / 68 | 5 | 4 |
| project_graph_attempt | 68 / 67 | 5 | 17 |
| consume_input | 7 / 6 | 2 | 1 |

Sum 218 → 216, peak 68. Lexical one plus if, for, while, case, conditional
and short-circuit operators, excluding preprocessor lines, comments and
strings. No generated macro expansion. No assembly edits. Production
+13/-21 including the lock comment. Build scripts +2/-20. Three legacy
worker object declarations had no consumer in the selected Ninja graph.
Remove the unused inert C-VID stub generator, unlinked guest-memory
projection and profile, and unlinked page domain fixture declaration.
Retain the core projection, independent fixture build and real WOW32 test.
Zero saved compiler invocations claimed. Keep the selected worker fixture
and WOW32 flags separate. The first build t505s1a stopped on changed
inputs during review and was never used for host delivery.

| Release image | File bytes before / after | Virtual text | Virtual rdata | Virtual data |
| --- | --- | --- | --- | --- |
| ntvdm.exe | 2349568 / 2349568 | 1705178 / 1705082 | 230424 | 2569368 / 2569336 |
| wow32.dll | 874496 / 873984 | 564449 / 564193 | 80848 | 27424 / 27360 |
| ntvwm.exe | 391680 / 391680 | 161120 / 161088 | 212556 | 7912 |

All ten other images unchanged on these measures. Aggregate bytes
5843456 → 5842944. Section alignment and linker elimination explain why
declarations and disk deltas need separate counts. No claim of a measured
working set reduction or faster user interaction. B without metadata fell
39767 → 39759 lines. C1 197 / 54504 and C2 1039 / 411349 unchanged.
[Mirror baseline](t504-mirror.md) preserved, C1 201/982, C2 2706/7122,
templates 70/281.

## Additional owners and test coverage

The two mirror owners, their template input and immutable guest were
reconciled in T504. No intervening changes. For lib-nxvm preserve the
import boundary and exercise library callers through NTCON and NTVDM.
No new edge, private ABI, include fallback, copy or state there. The
deployment boundary still separates 14 driver images and twelve utilities.
Checked every recorded source hash and guest assembly entry CPU ceiling
in the addon manifest. Document the actual targets including WINLOGO
and the separate system, protected and VDD selections. No add-on source
or installation changes. Host consumers, offline tools and original
guest media keep independent owners. Reuse driver, identity and
cross-package tests rather than counting an unchanged build as a runtime
check.

The inventory uses files / text lines / bytes, including owner metadata,
skipping NUL-bearing inputs for line count. Git archive bytes at revisions,
working bytes for the last column. Local build/t505/*-owners.tsv enumerates
all tracked paths, owner and digest. Production groups follow the layer
manifest. Tests use directory responsibility, named integration slices,
and shared observation, integration or support owners for multi-product
cases. The registered test owner takes precedence for execution.
Tracked totals 5898 → 5754. Source 4135 → 3972, test 1483 → 1487 and
tools 280 → 295. Exactly resolved relative and qualified cross-owner
includes shifted 354 → 343 with 41 distinct owner pairs, unchanged
within P1. Unqualified and generated includes require the build checks.
No runtime dependency removal is inferred from that count.


| Owner | 72d1a72f29 | e18f1bbd9 | 2540ac912 | work |
| --- | --- | --- | --- | --- |
| src/addon | 94/18243/570592 | 94/18243/570592 | 113/19350/601519 | 113/19351/601500 |
| src/common | 62/4761/222165 | 62/4758/221317 | 62/4757/221216 | 62/4757/221216 |
| src/compat | 439/43620/1939629 | 439/43503/1935160 | 412/40155/1783348 | 412/40147/1782697 |
| src/frontend-base | 5/443/20674 | 5/441/20811 | 5/441/20811 | 5/441/20811 |
| src/lib-nxvm | 91/7321/397226 | 91/7321/397226 | 87/6326/353039 | 87/6326/353039 |
| src/lib-win32 | 72/4470/188210 | 72/4486/189080 | 72/4486/189080 | 72/4486/189080 |
| src/mvdm-guest | 1746/780825/26960114 | 1746/780825/26960114 | 1746/780825/26960114 | 1746/780825/26960114 |
| src/mvdm-host | 1040/415138/10905291 | 1040/415138/10905291 | 1040/415077/10902280 | 1040/415077/10902280 |
| src/mvdm-templates | 74/254829/12255530 | 74/254829/12255530 | 74/254829/12255530 | 74/254829/12255530 |
| src/non-mvdm | 346/196638/6261415 | 346/196638/6261415 | 198/57649/1984632 | 198/57649/1984632 |
| src/ntcon-exe | 24/5202/254643 | 24/5198/254290 | 24/5168/252980 | 24/5168/252980 |
| src/nthook-dll | 8/414/20252 | 8/414/20252 | 8/416/20309 | 8/416/20309 |
| src/ntmon-exe | 3/666/33750 | 3/666/33750 | 3/666/33750 | 3/666/33750 |
| src/ntsrv-exe | 24/9560/497052 | 24/9561/496846 | 24/9560/496738 | 24/9560/496738 |
| src/ntvdm-exe | 53/4881/247022 | 53/4877/246692 | 50/4536/231597 | 50/4536/231597 |
| src/ntvdmd-dll | 2/46/2545 | 2/46/2545 | 2/46/2545 | 2/46/2545 |
| src/ntvwm-exe | 10/2137/105627 | 10/2137/105627 | 10/2132/105376 | 10/2132/105370 |
| src/run16-exe | 12/1041/48469 | 12/1041/48469 | 12/1029/48070 | 12/1029/48070 |
| src/vdmredir-dll | 3/66/3016 | 3/66/3016 | 3/62/2854 | 3/62/2854 |
| src/vjoy-dll | 1/9/619 | 1/9/619 | 1/9/619 | 1/9/620 |
| src/worker-base | 8/474/23225 | 8/475/23313 | 8/475/23297 | 8/475/23297 |
| src/wow32-dll | 18/1816/106875 | 18/1816/106875 | 18/1814/106329 | 18/1814/106329 |
| test/addon | 90/10720/506569 | 90/10720/506569 | 94/11609/542614 | 94/11609/542711 |
| test/common | 7/916/50703 | 7/937/51670 | 7/936/51634 | 7/936/51634 |
| test/compat | 94/10022/468795 | 94/10050/470434 | 95/10168/475080 | 95/10166/475089 |
| test/frontend-base | 2/363/16990 | 2/372/17476 | 2/372/17476 | 2/372/17476 |
| test/lib-nxvm | 39/5850/298141 | 39/5850/298141 | 38/5721/293695 | 38/5721/293695 |
| test/lib-win32 | 36/1820/99523 | 36/1825/100010 | 36/1825/100010 | 36/1825/100010 |
| test/mvdm-host | 156/22249/1007832 | 156/22249/1007832 | 158/22791/1028709 | 158/22791/1028942 |
| test/non-mvdm | 19/1712/74991 | 19/1712/74991 | 15/1688/74126 | 15/1688/74127 |
| test/ntcon-exe | 15/5030/287734 | 15/5036/288231 | 15/5033/288153 | 15/5033/288153 |
| test/nthook-dll | 2/189/6644 | 2/189/6644 | 3/205/8039 | 3/205/8039 |
| test/ntmon-exe | 6/784/41956 | 6/784/41956 | 6/784/41956 | 6/784/41956 |
| test/ntsrv-exe | 25/8023/489725 | 25/8038/490483 | 25/8097/493254 | 25/8097/493254 |
| test/ntvdm-exe | 108/11106/505907 | 108/11106/505907 | 108/11144/500740 | 108/11144/500906 |
| test/ntvdmd-dll | 2/330/11804 | 2/330/11804 | 2/330/11804 | 2/330/11804 |
| test/ntvwm-exe | 43/7369/402378 | 43/7369/402378 | 43/7378/403186 | 43/7396/404371 |
| test/observation | 300/48113/1529741 | 300/48113/1529741 | 301/48390/1536715 | 301/48390/1537001 |
| test/run16-exe | 12/1351/66624 | 12/1351/66624 | 12/1351/66624 | 12/1351/66624 |
| test/shared-integration | 253/31320/1643269 | 253/31320/1643269 | 254/31881/1664675 | 254/31881/1664951 |
| test/support | 53/5662/319715 | 53/5662/319715 | 57/5874/330168 | 57/5908/331970 |
| test/vdmredir-dll | 3/343/14627 | 3/343/14627 | 3/343/14627 | 3/343/14627 |
| test/worker-base | 5/421/22068 | 5/424/21993 | 5/424/21993 | 5/424/21993 |
| test/wow32-dll | 213/39129/1894915 | 213/39129/1894915 | 208/37124/1804767 | 208/37120/1805300 |
| tools/tools | 280/21722/4878619 | 280/21724/4878823 | 295/22613/4894072 | 295/22594/4892126 |


Selected unit invocations by registered owner, including repeated profiles.

35 addon, 9 common, 219 compat, 4 frontend-base, 433 mvdm-host, 14 non-mvdm, 12 ntcon-exe, 4 nthook-dll, 6 ntmon-exe, 10 ntsrv-exe, 49 ntvdm-exe, 9 ntvwm-exe, 6 run16-exe, 1 vdmredir-dll, 8 worker-base, 7 wow32-dll.

## T505 S1 broker and launcher review

Admission 5a4c5abc1 compared with T497 group-one closure 72d1a72f2. Seven checks per owner below. Test evidence uses the sealed T504 t504s1a Full/timings.json and the newly run standalone package tool. See the combined receipt for the current gates. This slice changed test logic only.

### Common measurements

Read Git blobs at both revisions for each src owner. Physical counts include C, headers, IDL, ASM, DEF and RC, including blanks, excluding generated products. C estimate follows docs/rules/CODING.md and t497-s1-p5. Count brace-delimited C functions, including static helpers, one plus if, case, for, while (including final do condition), ?: and &&/||. Ignore comments, strings and directive lines, no macro expansion or generated RPC. Count conditional arms as written. Peak nesting counts braces including outer body. Length counts logical C lines after continuation splicing. Includes count unique direct literal header names per owner. No file moves for these five owners in this comparison. This is a lexical estimate, not runtime stack depth.

| Owner | Files | Lines | Functions | Total | Peak and function | Maximum nesting | Maximum length | Includes |
|---|---:|---:|---:|---:|---|---:|---:|---:|
| common |59|4525→4521|168→169|1256→1216|35 nthook_install|5|73|66|
| ntsrv |22|9331|320→321|3332→3326|66 service_copy_management_tree|7|159→154|29|
| run16 |11|976→964|31|303→299|52→48 wWinMain|5|136→127|30→28|
| nthook |7|385→387|20→21|187→188|33 hooked_a|4|55|13→11|
| ntmon |3|666|33|288|33 wmain|5|63|12|

Read the PE file length and section VirtualSize from assets/release at the same revisions. Units are bytes. Shared link inputs changed across tasks, so these totals cannot be credited to a particular component edit. Common is linked into its consumers.

| Image | File | .text | .rdata | .data |
|---|---:|---:|---:|---:|
| ntsrv.exe |482816→478208|244064→242656|215236→212048|8560|
| run16.exe |377856→372736|155392→153744|205626→202432|8056|
| nthook32.dll |289792→284160|108130→105906|170940→167448|9964→9972|
| nthook64.dll |337408→199168|120560→118016|201082→65366|13864→13752|
| ntmon.exe |169472|93616|62648|7624|

T504 delivery times.txt measured 37s product, 28s addons, 9s stage, 6s publish and 634s testing. Full elapsed 606876ms, preparation 26906ms and unit gate 201738ms. The per-owner numbers below are shared, overlapping gate intervals. They are not user-facing latency. No matched end-user CPU, working-set, variation or tail data for this baseline pair. No new claims of product performance improvement. Relative to T505 admission production source, build edges, launcher depth and binary changes in this patch are all zero.

### common

1. Performance. base_srv/base_command.c uses one 40-byte fixed startup block comparison on GetNext rather than repeated field tests. protocol/vdm_protocol.h has exactly ten uint32 fields. No host pointer or uninitialized padding in this compare. The expected present marker is 1.
2. Complexity. frontend_client.c begin_frontend_request removes repeated connection and key setup with one extra internal call level. Keep FrontendCloseQuiesced separate because a previously latched failure precedes invalid-binding rejection there.
3. Ownership. Shared RPC and VDM envelope validation stay under common. The private frontend location protocol and both MIDL peers use revision 68. No second binder supplies the deleted payload.
4. Simplicity. OpenNtBaseClientControlConnection returns a borrowed server handle. common_rpc_end_async consumes the async state on normal completion or exception. Keep the different root registration and keyed acquisition lifetimes.
5. Dependencies. Frontend join caller → begin_frontend_request → OpenNtBaseClientControlConnection returns the client view. Async begin and end bracket the actual service stub. Header count unchanged. No change to the worker I/O channel.
6. Tests. test/common/base_srv/vdm_payload_test.c fixes startup size at 40. test/common/rpc/frontend_control_test.c updated for controls, plus worker_control_test.c, native_command_test.c and management_test.c. The targeted broker observation correction belongs to shared test infrastructure only.
7. Execution. T504 rpc 26212ms. Shared observer is the only --package-brokers consumer. No new waits in normal enumeration. See regression below.

### ntsrv

1. Performance. t497-s13-p1 measured 64 reverse roots 42.8904→21.5839ms per batch and ordered 0.0776→0.0955ms, nine samples, excluding RPC and allocation. Retain this ordering boundary. No claim on end-user speed.
2. Complexity. management.c service_copy_management_tree still peaks at 66. It must produce one consistent ordered management snapshot across roots, worker identities and active tasks. No new decision there.
3. Ownership. main.c registers and unregisters interface v68. frontend_registry.c and common frontend_instance.h agree on VM and incarnation. Keep worker ownership in server, display rendering in NTMon.
4. Simplicity. service_core.c initializes wow_task_closes at 201. Failure at 261 and worker_registry.c:161 both use service_free_worker_watch. It releases management labels, pending close nodes, process and owned events. lifecycle.c enqueues and consumes these nodes. No duplicated success-only cleanup.
5. Dependencies. Two call sites → one additional cleanup helper → service_clear_management_labels. The helper owns the complete release. Common binding names and MIDL change together. No include growth.
6. Tests. test/integration/ntsrv/base_service_fixture.c updated, worker_wait_test.c, base_service_reservation_test.c and native_observation_fixture.c cover distinct wait, reservation and ownership lifetimes. Test service and actual observer exercise different boundaries.
7. Execution. T504 session-isolation 12783ms. test/integration/ntsrv/verify-service-fixtures.mjs owns scheduling. Each stage must protect a different live identity even after another stage retires.

### run16

1. Performance. wWinMain no longer initializes a capture heap before launching. No timing claim. Avoid attributing package staging cost to binary identification.
2. Complexity. wWinMain peak falls four. Preserving the launch_vdm and launch_native distinction keeps asynchronous GUI completion separate from text completion.
3. Ownership. src/run16-exe/main.c:468 resolves the target through win32_application_identify. XP retains CheckVDM, NTSRV owns worker setup. No local process graph added.
4. Simplicity. Capture heap begin/end flag and cleanup removed together. Keep wait semantics at launch_native:409–412 and completion handling for launch_vdm after parent waits.
5. Dependencies. Two fewer includes. wWinMain → win32_application_identify → GetBinaryTypeW (lib-win32/process-image/application.c:55). Native subsystem mapping is separate. The launcher does not reparse an unsupported image.
6. Tests. test/run16-exe image_admission_test, run16_launch_options_test, broker_bootstrap_test, control_event_test and frontend_request_client_test. verify-run16-service-loss.mjs exercises native and WOW loss. verify-guest-lfn.mjs:22 failed before launch in T502, not a guest failure.
7. Execution. T504 Console-17 58512ms, Window-17 56337ms, native-gui 12165ms. Retain both visible and window input routes. No new test process on the ordinary successful path.

### nthook

1. Performance. The resolved file passes once to GetBinaryTypeW. No lookup loop in hook_classification.c. Do not infer a launch improvement from the DLL size reduction.
2. Complexity. One additional function and one extra initial cyclomatic unit. The policy now takes a classified value, allowing deterministic OS/2 and FORCE_DOS inputs. No new parser.
3. Ownership. Both widths build from src/nthook-dll. create_process.c legacy_application excludes detached, new-console and no-window requests before classifying. A redirected target still goes through the launcher.
4. Simplicity. The classifier return type is consumed as success/failure by legacy_application. Its accepted type output also lets the existing system comparison check the exact classification. No function exists solely to keep tests linked. Failure remains with the host when admission fails.
5. Dependencies. Two fewer direct headers. legacy_application → nthook_legacy_type_flags → GetBinaryTypeW, then nthook_legacy_type. Policy extraction adds one internal edge but removes the private classifier dependency.
6. Tests. test/nthook-dll/hook_classification_test.c checks DOS/WOW/PIF, rejected PE widths, OS/2 flag and invalid parameters. system_classifier.c compares native classification. test/integration/nthook_install_test.c and mixed batch cover installed hook behavior.
7. Execution. T504 mixed-batch-hooks 15729ms. Keep true mixed widths and no-fallback assertions, do not replace with a policy-only probe.

### ntmon

1. Performance. t497-s12-p1 reported matched row content and format-only medians 335.6961→251.4109ms excluding RPC. No change since then to renderer owner.
2. Complexity. wmain peak and totals unchanged. Key and navigation handlers remain separate to preserve modal escape and selection behavior.
3. Ownership. main.c:445 obtains common_rpc_task_snapshot. accept_snapshot keeps display positions separate from stable identities. No local process enumeration.
4. Simplicity. main.c:447 invalidates queued management action if authoritative snapshot unavailable. Do not remove this failure branch or duplicate state in the view.
5. Dependencies. UI update → common_rpc_task_snapshot → service snapshot. Same header set. Same PE section and file sizes. No new presentation dependency on a worker.
6. Tests. test/ntmon-exe monitor_layout_test.c and trace_view_test.c cover modal navigation and clipping. integration/ntmon monitor_session_test and monitor_live_view_test retain session and real renderer boundaries.
7. Execution. T504 native-monitor 12848ms. Keep layout-only checks independent of the live monitor gate.

### Shared test repair

T502 attempt-1 Full guest-lfn/failure.txt and commands/040-node.exe.txt show PID 10028 with no image. Window-17-native-eof.txt:11 identifies the isolated n059 stage. interactive.txt records exit. The observer's process query can lose an exiting PID after enumeration, and access or conversion failure can also yield an empty image. There is no proof of which native query returned that row. An unknown image alone cannot authorize anything.

runtime-package.mjs:74 now checks a second independent broker list for either an empty name or missing image file. Still-listed PID, unreadable existing file, same identity or failed observation are not waived. No termination or ownership expansion. T501s13i commands/023-node.exe.txt is a different, named conflict and continues to be rejected. Mutable observer substitution only during the synchronous standalone test is restored in finally. No new test entry in production. Condition expression remains three short-circuit decisions and one if. One additional observer call on unknown path, no sleep.

Standalone command from test/README.md with --build-root build/t505-broker/old reproduced the original error. The sandboxed build/t505-broker/fixed passed the three new assertions then failed to write the physical stage. Full focused execution with O:\tmp access and --build-root build/t505-broker/identity passed exit 0, including live-stage cleanup refusal. See identity/result.json. Test-only diff runtime-package.mjs +3/−3 and Test-PackageIdentityTool.mjs +28/−2, documentation +8. No Full gate duplication. Test-only JS function complexity convention one per function and one per branch or short-circuit operator. checkBrokerSnapshots adds a function and a synchronous replacement closure, one if and one ternary. Two new arrow callbacks for throw assertions are counted separately, for six additional JS units overall.


## T505 I/O component review

The comparison spans T497 closure 6bb8f8773 through T505 product baseline 5a4c5abc1. See build/t505-io/stats.py and stats.json for tracked component inventory, function estimates, nesting, include prefixes and PE raw section sizes. Counts cover .c/.h/.cpp/.inl/.inc, exclude expanded macros and build-generated C and treat the largest brace depth as a proxy for nesting. CC follows docs/etc/evidence/t497-s1-p5.md, counting branches, case, loop tests, ?:, && and || plus one per recognized function. No source rename or new product in these five directories. The new repair is reported separately from the committed comparison.

### Repaired defect and independent verification

NTSRV worker_registry.c:398-402 creates an initially clear auto-reset worker_io_release event and exports a SYNCHRONIZE duplicate. frontend_registry.c:39-60 signals the previous native owner while keeping its route until both sides close. It cannot safely release the next worker earlier. In ntvwm-exe/main.c:233 the input callback's zero-time wait could consume that sole signal while the presentation loop was outside its wait set, then unbind without final paint or release. This predated the T497–T505 build changes. The presentation timeout only samples output and never reconstructs a lost release.

Remove the competing wait. The membership lock still serializes callback and release. A ready callback entering first reads the current route and acknowledges its source. Presentation then unbinds under the same lock, drains publication, captures the last frame and returns unconsumed keys via ntvwm_presentation_end, then closes and sets io_released. A queued callback arriving after that lock transition can only unbind. There is no new event, policy, timeout, polling interval or thread. Existing stop and shutdown priorities remain. The only other inputs of input_thread, stop, rearm and management events, continue to have their original wait and acknowledgement rules. Do not use SetEvent to attempt to reissue a wait-only signal.

The permanent test uses the real consume_input projected by tools/build/fixtures/window-tests.cmake into the existing ntvwm-carrier-order fixture. It arranges a pending auto-reset event before a queued input callback, asserts the next wait still receives the signal and verifies the retired callback does not issue a second read. The fake endpoints record input, ack, unbind and release order. It covers the deterministic interleaving, not a claim to have run a nested end-to-end shell manually. test/support/unit/verify-host-object-fixtures.mjs:100-103 registers both widths. Local CMake 4.4.1 -P project.cmake uses the actual projection instructions. MSVC /O2 /W4 order.cmd x64 returned 5 before and 0 after. order.cmd x86 after returned 0. Both after runs printed the new input-wake marker and the eight existing final-I/O results. git diff --check passed on the three files. No product gate or shared build launched here.

Source net 0 lines, consume_input CC 7 to 6, production total 783 to 782. Test +18 lines, two substitutes and decisions raise carrier-order CC 20 to 30. Build +1 line with no new image. Recheck final package identity, section size, timings and product regression in parent delivery.

### Component matrix

Columns P, CC, O, S, D, T and E stand for performance, complexity, organization, simplicity, dependencies, tests and execution efficiency. T504 data is prior evidence. No matched new gameplay, CPU or memory claim is inferred from a pass.

| Component | P | CC | O | S | D | T | E |
|---|---|---|---|---|---|---|---|
| frontend-base | No changed hot function. channel.c:12-43 remains event-driven, no new allocation on same-size payload. | 15 functions 163 unchanged, peak channel_main 22, depth 5. Keep wire checks, readiness reset and cancellation separate. | 5 files, 398 C/header lines. service.c:22-57 joins endpoint before disconnect ack. No reconnection policy. | Same grow-on-demand payload, failed join retains owner. | NTCON console_channel.c:436 and NTVDM frontend/vm_frontend.c:97 both call channel_start. Channel transfer to common_pipe_begin, finish or drain. No worker-base edge. | test/frontend-base/channel_test.c and service_test.c cover cancellation, malformed traffic and failed join. verify-host-object-fixtures.mjs:719-724. | One pair per architecture, worker x86 and frontend x64. T504 host-objects.stdout:532-537 confirms both. |
| worker-base | Shared input watch blocks indefinitely, rearm and source changes are signaled. Publication actually belongs to Compat. | 29 functions 148 unchanged, input_thread 30 depth 4. Recheck of close priority precedes owner callback. | 8 files, 434 lines. connection.h comment now reflects removal of private capture heap. | Duplicate borrowed source under lock, close duplicate before callback, stop and join before freeing provider. | NTVDM console_client.c:142 and worker_lifecycle.c:209, NTVWM main.c:357 share watch. No frontend-base link. | test/worker-base connection, join, observation, shutdown and input watcher. verify-host-object-fixtures.mjs:758. | No added poll or gate. T504 host-objects.stdout:547 worker input watch x86. New NTVWM test directly covers caller-specific event ownership. |
| NTCON | No changed input or painting algorithm. Retains one returned-key allocation. | 173 functions 1781 to 1780, peak frontend_console_dispatch 178 depth 6. Dispatch is a wire switch over distinct operations. Splitting cases alone does not remove decisions. | 24 files. nxvm-import.json drops retired PCM files, Window sync remains. | 4347 to 4345 lines. main.c drops caller-managed CSR capture heap because service admission uses RPC only. | session_service.c:65 -> console_channel.c:436 -> frontend-base. channel_main -> dispatch:271 -> frontend_console_dispatch:128. native-family/frontend.cmake drops capture-heap object. | test/ntcon-exe keyboard/mouse, arguments, video, pointer and library. verify-frontend-transport-contracts.mjs:14-25 requires equal handle counts and close/fault outcomes. | Reuse native x64 fixture graph. test/integration/ntcon unchanged. Do not repeat the private desktop transport suite as a latency test. |
| NTVWM | Repaired potentially unbounded handoff stall. Active hidden output sampled every 20 ms, inactive waits indefinitely. No claimed change to median. | 76 functions 785 to 783, then 782. Peak presentation_seed 60 depth 3. Keep snapshot begin/end and fallible cleanup together. | 10 files. GUI and CUI entries drop private heap, native-family/worker.cmake uses compat-rtl-status rather than private XP RTL. | 2030 to 2025 lines before repair. presentation.c:390 passes NULL receipts, matching console_transport.c:43-61 zero-initialized wire and FIFO tail batching. | watch input_thread -> consume_input -> ntvwm_presentation_input. Release order under state lock as above. No added production edge. | Existing carrier, close, join, geometry and real presentation/input-return/lifetime tests in verify-component-fixtures.mjs:98-110. Added pending-release coverage. | Reuse one projected function, no sleep or extra process in existing fixture. T504 host-objects.stdout:71-73 pre-repair tests alone did not detect the race. |
| lib-win32 | No code deltas. Pipe operations use the caller's cancellation/death priority with overlapped completion. | 130 functions 1293, largest 97 in vendored decoder, depth 5. No change to pinned implementation. | 72 files, 4338 lines. Provider remains Windows mechanisms only. | No retained policy change. pipe/pipe_transfer.c drains pending transfer before owner cleanup. | frontend-base/channel.c:20 uses lib-win32/pipe directly. RPC, handles, observation, file identity and launch primitive clients remain above A. No upward product include. | test/lib-win32/CMakeLists.txt and verify-matrix.mjs cover x86/x64 shared contracts. T504 ctest discovery has shared-pipe-pipe_transfer_test. | No A change. Do not rebuild or rerun A tests for only the F repair. |

#### Additional accounting

The two executable clients removed one capture-heap object edge each. NTVWM changed one RTL provider. Its presentation and execution fixture links follow the same provider. No new component include prefix in the five measured directories. The changed input path still has two callback edges from input_thread to ntvwm_presentation_input and removes one system call. The executable closure includes generated family sources and is not identical to the five-directory count. Shared input readiness, publication and transport remain Compat dependencies.

The test directory totals before repair are frontend 372/92, worker 424/139, lib-win32 1491/662, NTCON 1190/328, NTVWM 417/210 (physical lines/CC). The shared integration ntcon directory remains 3501/1169 and native-console changes 6814/2791 to 6823/2796. The latter touches console_client_test, frontend_chain_target and frontend_loss_noio_test. The startup observer also adds a nine-line optional prompt signal. This is readiness only. It does not measure first paint.

T497 to admission PE raw bytes under assets/release: NTCON 427008 to 425984, .text 196608 to 196096, .rdata 210944 to 210432, .data/.pdata/.rsrc/.reloc stable. NTVWM 391680 unchanged with .text 161280 and .rdata 212992. There are no separate release PE images for the three libraries. T504 build/delivery-t504s1a/times.txt records 37 s product, 28 s addons, 9 s stage, 6 s publish and 634 s test. This was from C1 according to Full/unit-tests/checkpoint.json, not a repeatable benchmark of a single component.

### Measurement handoff

* test/integration/observation/verify-command-performance.mjs:17-39,65-103 supports a staged baseline and alternating paired COMMAND empty/edit/direct-seven runs. Compare rejects any difference outside ntvdm.exe. Do not use it to assert a matched NTVWM change. Stages and desktop checks belong to runtime-package.mjs. Serialize BaseSrv use and keep O:\tmp short physical stages.
* console_startup_observer.c:1370-1403 and 1494-1517 record after submissions with at most four outstanding characters and a nominal 10 ms wait. test/support/input_milestone.h:19-79 reads Console viewport cells or a double-checked NTCON text snapshot. Neither is proof of compositor presentation. mouse-burst-to-target-exit-ms measures exit, not final pointer appearance. Retired worker_performance instrumentation has no current supported builder (docs/etc/evidence/t484-s3-performance-retirement.md). WOW-only probes must not be presented as NTVWM results.
* For the system review, take QPC immediately before the first submission, save first observed changed cell and matching final unique marker time separately. Validate image identity, focus and geometry before sampling. Use a single fresh glyph and independently a true continuous burst, with no intermediate waits or reinjection. Retain missing and out-of-order results. For visible pixels, adapt the test-only screen region BitBlt plus GdiFlush pattern from test/integration/wow-performance/visual-observer.h to an unobscured visible desktop without saving every frame. Exclude blinking caret regions. Distinguish compositor-visible samples from Window text state and physical monitor latency.
* Sample each owned process handle at the same boundaries. Use kernel+user GetProcessTimes deltas, GetProcessMemoryInfo working set and private bytes, QPC elapsed time, and disclose observer cost, sampling limits, startup and warm-up. Report per-run count, median, tails and misses separately by frontend, guest and route. New runtime CPU, memory and pixel latencies remain unmeasured in this scoped source audit.



## T505 P1 component review

T497 closure 6bb8f8773 to T505 opening 5a4c5abc1, then the P1 counter deletion.
The seven numbered checks below follow proposal-component-quality-review-001.
All image figures below compare the two historical assets/release x86 images.
They do not attribute a dependency or linker change to a single component.
Physical counts include tracked files and documentation under each src owner.
The three small DLLs additionally include mvdm-host/vdmredir, dbgdll and
vdd/vjoy respectively. The WOW and worker columns cover their project-owned
directories, excluding their large shared mirror closures. These measures do
not add up to the repository size. C metrics count source bodies in .c files
before preprocessing, all arms, ignoring comment, literal and directive
text. One per function plus if/for/while/case/?:/&&/||, counting do-while
at while. Brace depth includes the function. Macros are not expanded.
Treat lexical totals as a comparable indicator, especially in conditional C.

|Owner|Files / lines|C bodies / complexity / peak / maximum depth|Image bytes / .text and .data virtual bytes|
|---|---|---|---|
|compat|439/43503 → 412/40155 → 412/40147|1576/10573/89/7 → 1475/10120/89/7 → 1475/10119/89/7|Static providers in the worker and WOW DLL|
|wow32-dll|18/1816 → 18/1814|13/60/13/3 → 14/56/9/3|976384/652970/31932 → 874496/564449/27424|
|ntvdm-exe|53/4877 → 50/4536|160/839/54/5 → 144/738/54/5|2374656/1727002/2569464 → 2349568/1705178/2569368|
|vdmredir-dll|29/24703 → 29/24699|168/1126/91/10 unchanged|276480/100231/15844 → 264192/92615/14788|
|ntvdmd-dll|14/2094 unchanged|30/142/17/6 unchanged|16896/9974/2080 unchanged|
|vjoy-dll|7/419 unchanged|5/35/14/5 unchanged|6144/1088/188 unchanged|

### compat

1. The three counter arrays originated in eb5cfc6e8, prior to T503. T503
   did not add these counters. The T504 production link maps showed them in
   wow32.dll and ntvdm.exe. Their consumers were exclusively tests. P1
   removes 15 x 8 bytes of global storage and the increments. No claim of
   faster guest UI or measured working-set reduction. T503 real-guest repeat
   visibility ranges overlap (docs/etc/evidence/t503-window-refresh.md).
2. project_graph_attempt 68 → 67 and 144 → 142 body lines, depth five.
   partial_window_links_valid stays 19. Peak ntvdm_vm_text_dispatch 89
   dispatches distinct messages. The four fixture files combined stay at
   115 bodies / 2179 / peak 381 run_fixture / depth nine, 7647 → 7641 lines.
3. B excluding README 411 files 39767 → 39759 lines (+10/-18), no moves.
   The four test sources change +6/-12. No guest or mirror changes.
4. Unchanged view equivalence still selects current vs observed projection.
   Fresh relation, generation and pin checks stay. Preserve the scalar writes,
   cycle rejection, restoration, alias checks and linear traversal budget.
5. Removes one cross-object data reference from borrow scope to bindings.
   No added production call depth, import or exported contract. Only the
   existing test access TU defines WOW_COUNT_PARTIAL_EDGE for page-real.
6. Independent CMake 4.4.1 projection of wow-capture.cmake, required-root 0,
   reacquire 15/15 on a private desktop (initial sandbox exit 2 creating
   desktop, same image succeeded outside it). Three separately rebuilt
   production objects lack the arrays and test counter. Lifecycle graph-
   snapshot and window-borrow relinked with current access objects, page-real
   and fixture, both returned 0 from a private short directory. Chain reads
   291/416 and 1155/1568 at 32 and 128 nodes. Both ran nine 1000-call scalar
   samples, wall min/median/max microseconds 1909.9/2098.7/2361.9 and
   1717.4/2178.4/2310.5. No CPU or RSS data in those fixtures.
7. Private uncached compilation of the three production objects took
   1442/812/903 ms for domain/bindings/scope, test object compilation
   1849/2009/801/765/898 ms, two isolated links 1065/1090 ms. Preserve
   shared profile inputs. No full gate or deployment in this subreview.

### wow32-dll

1. Review T503 visibility and sample evidence above. The DLL still resolves a
   stale color service even though the old two drawing callers do not survive
   linking. No measured user gain assigned to its proposed removal.
2. Old wow_original_combo_info peak 13 gave way to W32TerminateTaskTicket 9.
   Extent registration is an eight-row FNID lookup, status bits masked first.
3. T497 changes in wow_original_entry_points.h, wow_control_extent_bindings.c,
   wow_control_brush.c and README. The extra brush body needs P2 treatment.
4. COFF inspection of all 209 production object inputs found no foreign
   references to wow_control_brush or client PaintRect. Both absent from
   wow32.dll.map. Only those two consumed wow_edit_NtUserGetControlColor.
   The DLL still has the resolver string. See P2 research separately.
5. tools/build/wow32/templates/wow32-dll-entry-bridge.c:77 binds real
   registered extents. editec.c:1365/1367 → ECGetControlBrush:3558 →
   SendMessageWorker or wow_edit_default_control_color is the actual path.
6. Existing dialog-getset and edit-call tests exercise extent failures.
   The brush fixture currently proves the wrong path. Retarget to the actual
   selected editor. Keep native FillWindow, its pixel and lifetime checks.
7. Remove obsolete compilation edges only together with fixture changes.
   Separate direct call boundary builds from worker/host assembly.

### ntvdm-exe

1. No P1 change to scheduling, waits or VM registry. Worker page reads
   measured under compat, separately from guest workloads.
2. Peak create_frontend_child 54, 107 body lines, depth four. The total
   fell 101. Retain startup and child-exit failure stages separately.
3. vm_host.c/.h retired into vm_frontend.c. vdd/lfn.c and 14 ordinal
   ledger lines retired. Changes include command, DPMI, guest FS, executor
   and standalone startup boundaries.
4. vm_frontend.c retire releases the lock around joins and reselects
   current entry. Error clears busy but preserves entry for recovery.
   guest_fs_instances.c rejects wrong CPU thread and non-final active
   NIDDB end before unbinding the provider.
5. Registry → broker and callback join remain two distinct edges. The VM
   drive owner selects the instance before borrowing its mapping. Changing
   a process drive variable cannot replace per-VM isolation.
6. verify-host-object-fixtures.mjs VM frontend and private-drives.cmake
   instance selectors are separate from WOW page-domain link checks.
7. Worker object is common to WOW scenarios. Rebuild the changed provider
   once, avoiding a second independent copy of unchanged CCPU inputs.

### vdmredir-dll

1. Loader and original request handling unchanged. T501 S9 shifted NetAPI
   dependencies. The smaller image is not a throughput measurement.
2. MapDosCommandsToNt 91 in the original DLC router. No new adapter branch.
3. Only binding README changed, with original source retained under vdmredir.
4. Loader BOOL conversion of BOOLEAN handles nonzero 0x80. Removing this
   step or changing calling convention does not preserve the x86 entry.
5. WINAPI loader → cdecl VrDllInitialize is one conversion. vrdisp dispatch
   still reaches NetAPI handlers. See docs/etc/evidence/t501-s9.md for RAP.
6. Keep entry, lifecycle, remote unavailable and DLC event combinations.
   Fixtures/CMakeLists.txt:302–314 owns remote and lifecycle builds.
7. Retain existing single owner fixtures. No separate network setup or
   repeated guest launch for a loader-only contract.

### ntvdmd-dll

1. Same executable section size and unchanged event callback source. No new
   timings or debugger latency inference.
2. Peak xxxDbgBPInt 17. Alias setup is compile-time only.
3. target.cmake selects six XP objects and the version resource. The second
   component file verifies the retail image. Neither owns runtime policy.
4. No duplicated bridge. Keep DbgDllInitialize@12, register decorations and
   VdmMapFlat stdcall aliasing for the original x86 ABI.
5. DEM demmisc.c → DbgSegmentNotice → receiver, module basename limited to
   eight. MAX_MODULE and the public vdmdbg.h notice layout differ.
6. host-objects/debugger-segment-notice-test covers the terminating NUL at
   that actual limit (docs/etc/evidence/t497-s15-p1.md).
7. The registered host-object test uses the original object. No duplicate
   test DLL or debugger launch is needed for that producer boundary.

### vjoy-dll

1. No gameport timing changes or physical hardware measurements.
2. JoystickPortRead peak 14. The four counter expirations are independent.
3. target.cmake selects the XP object, resource and definition. No second
   gameport implementation appears in the project-owned directory.
4. Preserve install failure and deinstall paths in vjoy.c:73–86.
5. DllEntryPoint → VDDInstallIOHook → JoystickPortRead. ntvdm.lib owns
   the backend. The test supplies its VDD services and timer.
6. vjoy-gameport-test includes the four-way tie along with the one- and
   three-axis controls (docs/etc/evidence/t497-s19-p1.md).
7. observation-tests.cmake:233–237 reuses obj/vjoy/vjoy.obj directly.
   Unit coverage records the native-contracts profile, not an empty owner.

Except for the four private cases stated above, registration and code
inspection indicate intended coverage only. Current delivery results,
process observations and final PE deltas belong to the coordinated run.

Large from B t505s1b passed 826 unit runs and 44 gates,
including Console-17 and Window-17. Dual publication verified.
Product / addons / stage / publish / test in seconds: 47s / 26s / 8s / 6s / 675s.
Package manifest SHA256 a927a8b5773e0af97a831af0d1a0e658206165c44c5c46261c3c0348c22d84b8.

## P2 production consumers

Starting 0a418d013. The live x86 map, all 209 WOW32 link inputs,
preprocessor names, dispatch tables and source search identified paths
kept alive by fixtures alone. A missing MAP entry by itself does not prove
a routine dead. The selected code and its consumers were checked separately.

* Retire PaintRect and the unused NtUserGetControlBrush adapter and its
  color resolution. The name was still resolved at startup. The active
  Edit owner is ECGetControlBrush, with same-thread message delivery and
  foreign-thread default handling. The updated fixture projects that body
  directly. Its 48 checks and the 24 resolver variants passed separately.
  Keep FillWindow and the active dialog monitor.
* Retire the unused TDB parent reader and its protected/linear leases.
  Retain the actual CallBack16 protected pointer tests, control capture
  and restore, guest memory for DPMI and the redirector, including
  ordinals 148, 149 and 151. The WOW build no longer depends on the
  guest memory access header. Compiler graph and five negative controls
  passed. ABI test now exercises actual state restoration, inactive
  no-op and seven active writes. x86 /Gz stack delta zero, x86 and x64
  /Gd passed. Keep the header path included by the original WOW mirror.
* Capture the five window links in the real observation directly.
  No live consumer needed the extra output structure. Move the relationship,
  stale handle, re-acquisition and process retirement checks to the actual
  capture. The 15 capture cases and retirement passed in private runs.
* Creation uses the wide menu loader and native SetMenu. Remove the
  uncalled XP ANSI entry, its test projection and the unused SetMenu.
  Keep named and ordinal resources, failure paths, parser and invalid
  inputs. Remove unused client GetClassInfoEx, kernel compatibility
  helpers and unused caches. Keep the original class path and the
  selected client GetAppCompatFlags2 version and LastError checks.
  Declaration checks passed 3/3. No deleted fixture contract is claimed
  as coverage of a surviving API.

B +11/-199, C1 +0/-276 and WOW32 +0/-117. Tests +171/-538,
build +14/-39 and component notes +18/-45. No replacement provider.
C1 drops client/draw.c (the separate rtl/draw.c stays). Working source
excluding README metadata now B 411 files / 39571 lines / 1722290 bytes
and C1 196 / 54228 / 1765217. C1 fixed score 201/982 → 201/980,
lexical 2227/87470 → 2229/87657, omitted XP side 86488 → 86677.
55 byte-identical, 89 deletion-only and 52 charged files. Both live
coordinates and widths reconciled. C2 and guest identities unchanged
from T504, including all exclusion records. No new data transport or
synchronization. Disk size of the thirteen files remained 5842944.
WOW32 virtual text 564193 → 563985, rdata 80848 → 80784, data unchanged.
No observed user speedup attributed to linker-discarded routines.

Same lexical convention as P1. Entries below give CC, brace depth and
return/goto sites before and after. Zero denotes removal. The capture
body absorbs one branch from the former helper.

```text
wow_callback_frame_lease.c wow_callback_frame_acquire_linear (6, 1, 3) (0, 0, 0)
wow_callback_frame_lease.c wow_callback_frame_acquire_protected_vp (3, 1, 3) (0, 0, 0)
wow_callback_frame_lease.c wow_callback_frame_release (11, 1, 2) (0, 0, 0)
wow_edit_call_bindings.c wow_edit_NtUserGetControlColor (4, 2, 2) (0, 0, 0)
wow_edit_entry_bindings.c wow_control_monitor (4, 2, 1) (0, 0, 0)
wow_native_controls.c resolve_exports (19, 2, 2) (18, 2, 2)
wow_native_controls.c wow_control_native_ready (19, 2, 4) (18, 2, 4)
wow_native_controls.c wow_edit_native_NtUserGetControlColor (2, 1, 2) (0, 0, 0)
wow_window_capture.c read_window_links (2, 2, 0) (0, 0, 0)
wow_window_capture.c wow_user_window_sample_links (4, 2, 3) (0, 0, 0)
wow_window_capture.c wow_native_window_capture (16, 2, 9) (17, 2, 9)
clmenu.c SetMenu (1, 1, 1) (0, 0, 0)
clmenu.c LoadMenuA (2, 1, 2) (0, 0, 0)
draw.c PaintRect (8, 3, 3) (0, 0, 0)
ntcftxt.h GetClassInfoEx (2, 2, 0) (0, 0, 0)
winmgrc.c GetAppCompatFlags (1, 1, 1) (0, 0, 0)
queue.c GetAppCompatFlags (2, 1, 1) (0, 0, 0)
queue.c GetAppCompatFlags2 (1, 1, 1) (0, 0, 0)
userk.h GetAppCompatFlags2ForPti (2, 2, 2) (0, 0, 0)
wow_control_brush.c wow_control_brush_retain (3, 1, 0) (0, 0, 0)
wow_control_brush.c xxxGetControlBrush (3, 1, 1) (0, 0, 0)
wow_control_brush.c wow_control_brush (6, 3, 2) (0, 0, 0)
wow_task_parent.c wow_task_parent (8, 2, 5) (0, 0, 0)
deleted complexity 76
```

Large from B t505p2a passed 826 unit runs and 44 gates,
including Console-17 and Window-17. Dual publication verified.
Product / addons / stage / publish / test in seconds: 75s / 29s / 9s / 7s / 636s.
Package manifest SHA256 26225e004c598d1ee881cf31dd861643af28ac6c14cafcc0609385c666bedee2.
