# Code architecture and performance optimization

The owner assigned architecture and performance work separately from
Windows 9x driver consolidation. [Current](../states/CURRENT.md) defines
the active scope. All stages remain within T497.

## Execution order

The owner requested three passes. Only [Current](../states/CURRENT.md)
admits an active S. The schedule replaces the initial console-first order.
Keep the Windows 9x addon project separate throughout.

### Group 1 - one source component at a time

Use the sorted top-level directory names in Git-tracked src paths, excluding
addon and lib-nxvm. This gives 20 component reviews and 30 stages overall. The empty local src/tools/common
directory contributes no tracked files. Reconcile any new owner before moving
to group 2. Do not count generated C-VID files as additional components.

[S4 was withdrawn](../etc/evidence/t497-s4-withdrawal.md) before admission.
Continue from S3 to S5 without renumbering. S5 retains lib-win32, including
its shared primitives. S1 common is unchanged.

Each row includes implementation **and optimization of the corresponding
unit and integration test code**. The test columns give starting points
relative to test/ and test/integration/ respectively. Follow build and suite
registration, shared fixtures and indirect consumers to complete the scope.
A test folder name alone does not prove coverage.

| Stage | Component | Production review | Unit code | Integration code |
|---|---|---|---|---|
| S1 | common | Protocol, codecs, RPC, memory views, handoff and ownership | common, application and worker consumers | base_client_rpc_first_test.c, verify-s7-rpc-fixtures.mjs, verify-application-search.mjs |
| S2 | compat | Binding ownership, unnecessary conversions and error translation | compat, adapter-basesrv | ntsrv, private-drives, DOS and WOW service boundaries |
| S3 | frontend-base | Transport, channel retirement and service callbacks | frontend-base | verify-frontend-lifetime.mjs, verify-frontend-relaunch.mjs |
| S5 | lib-win32 | Handles, synchronization, thread entry and RPC lifetime | lib-win32 | monitor_rpc_test.c, thread_start_module_fixture.c, thread_start_session_fixture.c |
| S6 | mvdm-guest | Immutable guest inputs and host-side consumption only | external-guest classification and host fixture tests | observation/verify-guest-media.mjs, verify-dos-guest-state.mjs |
| S7 | mvdm-host | Split P batches by directory and consumer. Include CPU, devices, DOS, DPMI, VDD, redirector and WOW providers | mvdm-host, mvdm | ccpu, dpmi, dos, vdd, verify-dos4gw-nesticle.mjs |
| S8 | mvdm-templates | Generator inputs, rule selection and call-frame cost. Preserve original templates | support/cvid-render.mjs, cvidc-vector-binding-fixture | tools/audit/verify-generated-input-stability.mjs, video frame checks |
| S9 | non-mvdm | Selected providers, imported call shapes, USER and service state | non-mvdm, opennt-host | wow-class, wow-controls, wow-callback, ntsrv |
| S10 | ntcon-exe | Presentation, damage, input routing and session retirement | ntcon-exe | ntcon, verify-window-mouse.mjs, verify-text-geometry-handoff.mjs |
| S11 | nthook-dll | Hook installation, forwarding and release | nthook-dll, common/native-hook | nthook_install_test.c, verify-native-hook-chain.mjs, verify-missing-hook-dll.mjs |
| S12 | ntmon-exe | Trace collection, RPC and view refresh | ntmon-exe | ntmon, monitor_rpc_test.c |
| S13 | ntsrv-exe | Session ownership, reservations, wakeups and rundown | ntsrv-exe, broker | ntsrv, broker, verify-broker-retirement.mjs |
| S14 | ntvdm-exe | Worker assembly, startup, dispatch and exit | ntvdm-exe | ntvdm, command-stream, verify-dos-command-continuation.mjs |
| S15 | ntvdmd-dll | Image assembly, exports and debugger provider contract | mvdm-host/dbgdll, debugger-segment-notice-test | debugger, verify-ntvdm-export-live.mjs |
| S16 | ntvwm-exe | Native command handoff, input geometry and lifetime | ntvwm-exe | native-console, verify-native-console-routing.mjs, verify-native-console-close.mjs |
| S17 | run16-exe | Launch arguments, application search and bootstrap | run16-exe | native-launcher, verify-application-search.mjs, broker_frontend_bootstrap_test.c |
| S18 | vdmredir-dll | Linkage, request ownership and completion | vdmredir-dll, mvdm-host/vdmredir | redirector, verify-redirector-guest.mjs |
| S19 | vjoy-dll | Image and VDD registration, gameport contract | mvdm-host/vdd/vjoy, vjoy-gameport-test | verify-dos-guest-state.mjs devices case |
| S20 | worker-base | Input watch, cancellation, joining and task observation | worker-base | verify-continuous-worker-chain.mjs, verify-broker-io-handoff.mjs |
| S21 | wow32-dll | Entry, loading, callback and USER thunk cost | wow32-dll, mvdm-host/wow32 | wow-host, wow-performance, verify-wow-paired-latency.mjs |

Respect the [unit ownership map](../../test/support/unit/unit-component-coverage.mjs).
S6 has no guest unit target. Verify host-side checks without modifying or
rebuilding guest code. S8, S15 and S19 reuse C2 test providers. S7 owns
the underlying implementations, S8 the template source, S15 and S19 the
image contracts. Record shared test ownership once and reference earlier
changes when a later component consumes the same fixture.

### Group 2 - bottom-up architecture review

Follow the [production layers](../rules/ARCHITECTURE.md#production-component-dependency-layers).
Audit each entire layer against its actual consumers and accepted lower
layers. Check forced includes, generated prerequisites, linked symbols and
runtime providers. Do not introduce lateral dependencies or reverse calls.
Treat guest inputs and generation as inputs to their consumers.

| Stage | Layer | Joint optimization and test scope |
|---|---|---|
| S22 | A | lib-win32 only. Review primitive ownership, lifetimes and boundary tests across consumers. Treat lib-nxvm as an external dependency. |
| S23 | B | compat. Audit callback ownership and conversions across bindings. Prove failure contracts and absence of upper-layer imports. |
| S24 | C1 | non-mvdm. Review provider families together, duplicate state and their consumer and projection fixtures. |
| S25 | C2 | mvdm-host with generated units and guest contracts. Match original C1 calls, CPU and device dispatch, DOS and WOW provider tests. |
| S26 | D | common. Check shared protocol and buffer ownership across all actual endpoints, with serialization and interoperability tests. |
| S27 | E | frontend-base and worker-base. Reconcile duplicated transport work without sharing endpoint policy. Test close, loss and restart ordering. |
| S28 | F | All eleven product owners in S10-S19 and S21. Trace cross-process handoffs, image roles and failure propagation. Audit launch and retirement fixtures together. |

### Group 3 - whole-system integration

| Stage | End-to-end review and acceptance |
|---|---|
| S29 | Trace launch, registration, task handoff, nested execution, cancellation and shutdown across products. Optimize cross-component ownership and lifecycle tests. |
| S30 | Trace the console round trip below, then graphics, audio, file I/O and WOW. Separate CPU cost, scheduling, copies and presentation. Optimize workloads, observers and real bottlenecks. |
| S31 | Reconcile the complete dependency graph, shared test infrastructure and remaining candidates. Compare final behavior and cost with the original and per-stage baselines. Run final Large delivery and record limitations. |

### Requirements for every stage

- Inventory the source and tests selected by the real build. Include tests
  outside matching directories. Map each production change to its unit and
  integration cases. Check both CPU profiles where applicable.
- Review test structure as code. Consolidate duplicated setup and teardown
  where semantics agree. Remove unnecessary work and measured redundant waits.
  Preserve independent expected results, negative cases, coverage, original
  deadlines, diagnostic detail and cleanup. Do not weaken assertions or use
  retries to hide regressions. Add missing cases where a gap is demonstrated.
- Record before and after complexity, ownership and cost separately for
  product and test code. Distinguish test execution time from application
  performance. If no safe edit survives, document concrete rejected candidates
  and evidence. Do not force a change in an immutable component.
- Split large directories into sequential P deliveries within the same S.
  Recheck shared code at the layer and whole-system passes. Use the project
  delivery gates and retain measured regressions and unresolved limitations.

## Measurement method and console workload

1. Locate the actual NTCON, NTVDM and NTVWM build inputs. Trace a single
   input, a burst and the resulting display update. Start at console_channel.c,
   frontend-base/channel.c and worker-base/input_watch.c. Verify which paths
   actually use each file. Identify who owns the buffer, the wait, the
   acknowledgement and shutdown. Compare native and guest cases separately.
2. For each candidate record function, callers, branch count, maximum nesting,
   cleanup edges, copied bytes, allocations and waits. For cyclomatic complexity
   use one plus decisions in each selected C function, counting if, loops,
   non-default cases, conditional operators and short-circuit operators.
   State the selected configuration. Check the total across extracted helpers
   as well as the worst function. Report assembly control flow separately.
3. Test whether a wrapper has a distinct role in conversion, error handling,
   synchronization or lifetime. Prefer direct calls within one owner when
   nothing changes. Separate policies with different lifetimes. Preserve
   service authority, acknowledgement order and buffer validity. Do not add
   a generic framework for a single consumer.
4. Freeze package and fixture identities. Measure startup, idle, keystroke
   to visible output, screen bursts and close separately. Compare windowed
   and console modes where available. Use the same input trace, geometry,
   build flags and host conditions. Check output and completion before
   comparing timings. Record sample count, median, tail and variability.
5. Rank candidates by observed cost and maintenance impact. State which
   measurements are unavailable. For each later implementation use alternating
   control and candidate runs, behavior tests, and size and memory comparisons.
   Reject added complexity without demonstrated benefit. Keep structural
   simplification and measured speedups distinct.

## Boundaries

All three groups exclude the shared NXVM sources and their upstream tests
from audit and refactoring. Project-owned callers, bindings and their local
tests stay with the consuming component. Measure end-to-end behavior across
that boundary without auditing library internals. Required regression runs
and import identity checks remain in force.

No driver rename, Setup migration or driver release is part of this task.
Do not shift work across a process boundary or into Compat merely to lower
a metric. Retain the XP mirror accounting rules and documented ABI limits.
Any production delivery follows the repository's build and acceptance rules.
