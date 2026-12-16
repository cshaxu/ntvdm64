# Code architecture and performance optimization

The owner assigned architecture and performance work separately from
Windows 9x driver consolidation. [Current](../states/CURRENT.md) defines
the active scope. This historical plan is superseded by the
[T497 closure](m0-t497-closure.md). Only groups one and two were delivered.
Group three and its original stage labels below are historical planning
references. Its unexecuted scope moved to the
[queued proposal](../proposals/proposal-whole-system-architecture-performance-001.md).

## Execution order

The owner requested three passes. Only [Current](../states/CURRENT.md)
admits an active S. The schedule replaces the initial console-first order.
Keep the Windows 9x addon project separate throughout.

### Group 1 - one source component at a time

Use sorted tracked src component names. The owner limits all three groups
to non-mirror, non-NXVM, non-addon src and test code. The current inventory
has 16 source components, five layer reviews and three integrated reviews
(24 stages). The empty src/tools/common directory contributes no tracked
files. Reconcile new owners before group 2.

[S4 was withdrawn](../etc/evidence/t497-s4-withdrawal.md) before admission.
S6-S9 are also withdrawn before admission.
S5 retains lib-win32 including its shared primitives.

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
Track every eligible test file, including shared support, build and observer
fixtures, even without a same-named source directory. Assign each to its
consumer or to S29 for shared infrastructure. Record one owner per file.
Reconcile against git ls-files src test at S29. S15 and S19 cover the
image contracts and project-authored tests only.

### Group 2 - horizontal review from products inward

Follow the [production layers](../rules/ARCHITECTURE.md#production-component-dependency-layers)
from F to A under the owner's revised order. Use consecutive numbers for active layers.
The C mirrors are outside the work. Reconciled 16 eligible owners at
72d1a72f29. Review siblings together. Within a single component review
its submodules. Distinguish headers, forced includes, generated inputs,
linked providers and runtime contracts. No sibling imports or reverse
calls. Keep image entry points, endpoint policy and original ABIs local.

For each opportunity compare direct removal, a simpler existing owner
and the smallest possible shared implementation. Require matching
semantics, ownership and failure ordering in actual callers before
moving a mechanism inward. Include the receiving code and tests in
the same change and recheck it at the receiving layer. Measure net
lines including the receiver, call depth, complexity and performance.
Reorganize files by responsibility where it reduces coupling. Keep
independent expected values and report negative or inconclusive results.

| Stage | Layer | Joint optimization and test scope |
|---|---|---|
| S22 | F | ntcon-exe nthook-dll ntmon-exe ntsrv-exe ntvdm-exe ntvdmd-dll ntvwm-exe run16-exe vdmredir-dll vjoy-dll wow32-dll. Compare launch, session, presentation, worker and image entry paths. Distinguish protocols and loader imports from private implementation dependencies. Test both ends of shared mechanisms. |
| S23 | E | frontend-base worker-base. Compare channel state, cancellation, waits and publication. Keep endpoint policy independent. Check shared transport candidates against close, loss and restart. |
| S24 | D | common. Compare protocol, RPC, client, control and stream owners. Check repeated structures, serialization and failure cleanup across actual callers. |
| S25 | B | compat. Review bindings, adapters, conversions and redundant state across subsystems. Verify typed providers, exceptional returns and absence of outward imports. |
| S26 | A | lib-win32. Reconcile primitive ownership, lifetime and duplicated OS work across consumers. Check retained boundaries and all prior transfers. Keep NXVM external. |

### Group 3 - whole-system integration

| Stage | End-to-end review and acceptance |
|---|---|
| S27 | Trace launch, registration, task handoff, nested execution, cancellation and shutdown across products. Optimize cross-component ownership and lifecycle tests. |
| S28 | Trace the console round trip below, then graphics, audio, file I/O and WOW. Separate CPU cost, scheduling, copies and presentation. Optimize workloads, observers and real bottlenecks. |
| S29 | Reconcile the complete dependency graph, shared test infrastructure and remaining candidates. Compare final behavior and cost with the original and per-stage baselines. Run final Large delivery and record limitations. |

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

Use the [T497 checkpoint cadence](../rules/EXECUTION.md#t497-checkpoint-cadence)
for candidate checks, grouped component tests and deliveries. Trigger Full
at 30 distinct production files and at every S closure.

## Self-review and reporting

Before delivery, review the final code against its baseline, real callers
and ownership contracts. Report counts and effects for each category at
both batch and component level. Keep production and tests separate.

- Count dependency edges removed or added and the actual call layers removed.
  Dead files do not reduce runtime depth. Identify moved responsibilities.
- Record per-function cyclomatic complexity before and after, including
  helpers, peaks and totals. Specify branch counting and macro treatment.
  A file-wide token count alone is insufficient.
- Enumerate redundant guard removals and retained failure cases. Track dead
  state, repeated conversions, copies, allocations, waits and cleanup owners.
- Report added, removed and net lines and file splits, merges and retirements.
  Explain why any new file or interface is necessary. Record zero counts.
- Audit tests for lost assertions and coverage. Report timings, memory,
  image size, regressions and unmeasured effects. Count overlapping categories
  separately without adding them into a single score.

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

All groups exclude src/mvdm-guest, src/mvdm-host, src/mvdm-templates,
src/non-mvdm, src/addon, src/lib-nxvm and corresponding mirror, addon
and NXVM code under test. Classify by ownership in mixed test directories.
Apply the [invariant ownership rule](../rules/CODING.md#check-each-invariant-at-its-owner)
to all eligible code. Exclude upstream implementations
from audit and refactoring. Project-owned callers, bindings and their local
tests stay with the consuming component. Measure end-to-end behavior across
that boundary without auditing library internals. Required regression runs
and import identity checks remain in force.

No driver rename, Setup migration or driver release is part of this task.
Do not shift work across a process boundary or into Compat merely to lower
a metric. Retain the XP mirror accounting rules and documented ABI limits.
Any production delivery follows the repository's build and acceptance rules.
