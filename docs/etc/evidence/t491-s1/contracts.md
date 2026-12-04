# T491 S1 first owner and mapping contracts

## Question and inputs

Can the admitted lifecycle work begin on an isolated current-main baseline, and do existing observers actually validate current production contracts? Base fd2a5fb84c89b0e57193278d37f987cc0ef70e56. Worktree t491-win31-performance, branch codex/t491-win31-performance. This is the first bounded test delivery, not S1 closure or a performance fix.

## Procedure and observations

Built `tools/build-fixtures.cmd x86 thread-lifecycle` in this worktree's own Ninja and compiler cache. No main cache, guest execution, publication or O:/WINNT access. Initial native fixture programs exited successfully but `verify-thread-start-boundary.ps1` failed because it demanded the obsolete THREAD_PRE_CCPU/unbind_before_cpu marker. The selected original exit projection and current fixture assert CPU release before unbinding. Updated the observer to demand that actual assertion; no production exit ordering changed.

Added deterministic CREATE_SUSPENDED owner contract: parent detaches, count is zero, composing owner retains storage, child resumes and binds correctly, native join completes before owner disposal. This establishes the supported ownership order and the limit of count; it does not demonstrate a reachable production use-after-free. No reservation or new state was added. Actual shutdown callers still need explicit join/retirement review before direct owner mapping references are enabled.

Added a B-only mapping fixture with host_context and physical_mapping providers; no session/product dependencies. Covers overlapping range precedence, update without reprioritization, uncovering the older range on unmap, exactly one alias translation, repeated explicit release, deduplicated cleanup after remap, and owner address reuse. Existing session-composed mapping fixture remains unchanged and is not reclassified as a pure B test.

The repaired observer passes all four fixtures. Then all four ran three more times: 12/12 exit0. [Raw outputs, timings and binary identities](contracts.json). Process wall times include startup and cold-cache effects; they are test execution cost, not guest latency or candidate A/B. Thread fixture 257.323–631.778ms; mapping15.795–131.658ms; shutdown14.502–123.040ms; alert16.978–116.870ms.

## Benefit, cost and complexity

Production files changed:0. Production mirror files/points/added/deleted lines:0/0/0/0. Runtime time/space complexity, production calls and allocations unchanged; performance gain claimed:0. Proven benefit is a repaired false-failure test path plus executable lifetime boundaries needed for later changes. Mapping fixture performs five Map calls, one Unmap, two explicit releases and two owner disposals; cleanup registration remains one before disposal. The suspended case adds one native child/create/resume/join to the test only; production state/storage increase0. Contract instrumentation is outside production.

## Verification and limits

The targeted observer passed and all repeated runs passed. Generic full product library-build audit requires a full worker graph absent from this fresh checkout; an attempted help invocation revealed that script runs immediately and failed for missing graph. No library-boundary pass is claimed. The new mapping target's explicit sources contain only B providers and its test; source and build selection were reviewed. Build emits inherited SDK/original-header macro warnings. Full/guest performance and production failure-interleaving coverage have not been run.

Admission migrated four planning documents and only their small referenced numeric evidence; no previous diagnostic packages or binaries copied. Main's working files remain untouched. Inherited documentation defects (two missing evidence index entries and one mojibake dash in copied Current history) were repaired only in this checkout.

## Next bounded work

Continue S-02 production create/stop/join paths and controlled bind/dispose interleavings, then S-03 initialization allocation/registration failures and source remap contracts. Do not infer safe concurrent mapping publication from these sequential fixtures. Zero-mirror state fixes require a demonstrated violated contract; original mirror fixes remain individually approved. First test delivery does not close S1 or claim the entire admission plan is complete.

## Mapping failure follow-up

The next fixture revision injects calloc failures only through target-local compiler definitions. Its wrapper calls the real CRT allocator and counts live blocks; production source and normal targets remain unchanged. Tested first/second initialization allocation failures, full cleanup registry for initialization and alias creation, then successful retry and source-page remap/normal restoration. All failure paths retain zero live blocks. [Three repeated runs](mapping-failures.json) passed after the complete thread-boundary runner passed again. This is controlled fault injection, not guest performance evidence.

Absolute fixture work in the new failure case: allocation failure points2, registration failure paths2, successful initialization1, explicit release1, source Set operations2. The first failed initialization attempts1 allocation; the second attempts2 and frees the successful record; registration rejection allocates and frees2 blocks. The alias registration rejection allocates and frees1. Production complexity/calls/storage and mirror diff remain unchanged. Test-only storage consists of three unsigned counters; no production telemetry remains. Bounded inputs mean constant fixture work; the provider algorithm is not changed.

Source exit-chain audit: worker_lifecycle_end waits its threadpool callbacks and destroys its watcher; it does not itself establish heartbeat termination. nt_timer::TerminateHeartBeat ignores its alertable wait result; HeartBeatThread closes/zeros its public handle before ExitThread runs the unbinding path. Thus neither the public handle nor binding count alone proves completion of the whole lifetime. This is a source-proven protocol gap requiring a controlled timing test, not an observed guest crash. No production reservation or heartbeat patch is applied by this test commit; S-02/S-06 remain open.

## Heartbeat stop controlled reproduction

Baseline ce8d508d2210b96b4e0f259959e669e799b3ce39. MSVC Win32/x86 /MT. The fixture uses the existing source-projection mechanism to compile the exact current TerminateHeartBeat body; it does not copy a second implementation. An NtAlertThread test double establishes a deterministic interleaving: a real native thread closes and zeros its public handle, signals a barrier, and stays alive at an exit-tail barrier. This models the public-close-before-ExitThread sequence in DelayHeartBeat; it does not execute the full heartbeat or real NtAlertThread provider.

All five runs reproduced TerminateHeartBeat returning with ERROR_INVALID_HANDLE while a separately retained native handle remained unsignaled. The fixture releases and joins its owned thread afterward. Exit0 means the defect was reproduced, explicitly not a successful production stop contract. [Raw measurements and source/binary identity](heartbeat-stop.json). Wall samples151.456,15.225,15.059,15.341,18.418ms; median15.341ms, range15.059–151.456ms. Startup/cold effects included; no guest performance A/B.

The source function performs1 alert and1 alertable wait per trial, O(1) work/space; production changes and claimed speedup0. The new evidence narrows S-06 from a static risk to a reproducible failure of the stop protocol under an explicitly controlled interleaving. It does not establish a real-workload UAF or its frequency. A binding count or the public handle cannot replace a native completion proof.

Repair direction: acquire a retained handle before startup/resume permits public-handle retirement, keep native join coverage through thread-unbinding tail, and handle wait failure instead of authorizing subsequent resource destruction. Preserve the existing owner of exit/failure policy. Capturing or duplicating only inside TerminateHeartBeat is insufficient if the public handle has already closed. The existing event-thread retained mechanism is evidence for the mechanism, not permission to reuse its singleton for a distinct heartbeat. Exact heartbeat creation/resume/termination mirror patches and per-point original-diff accounting remain to be prepared for approval. Production changes are not authorized by diagnostic approval.
