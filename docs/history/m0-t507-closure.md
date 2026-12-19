# M0 T507 closure

[Results and decisions](../etc/evidence/t507-system.md), 13c76d1ab, Large t507s3a.
Package E2EEFB09-95F8-4982-8A37-F03968ABC19A. Reviewed whole workflows, including latency and resource lifetimes.

## S1 Closure Record

900de5a1b, 250dee311, 13c76d1ab. No production change accepted.

## Historical plan


Original proposal dated 2026-12-15, completed across all three stages in S1.
This package carries forward the complete third group of the
[archived plan](../history/m0-t497-proposal-code-architecture-performance-001.md#execution-order).
Rows are in execution order.

Start from the [T497 handoff](../history/m0-t497-closure.md).
Compare the original baseline recorded in the [component review](../history/m0-t497-s21-closure.md),
the horizontal pass from 72d1a72f29 through e18f1bbd9 and the actual admission
revision. Reconcile intervening changes before drawing performance conclusions.
Map every eligible tracked src and test file, including shared test infrastructure,
to one owner. Recheck cross-component contracts and unresolved test timing,
fixture contention and benchmark regressions. Preserve earlier failures.

### Proposed order

| Stage | End-to-end review and acceptance |
|---|---|
| 1 | Trace launch, registration, task handoff, nested execution, cancellation and shutdown across products. Optimize cross-component ownership and lifecycle tests. |
| 2 | Trace the console round trip below, then graphics, audio, file I/O and WOW. Separate CPU cost, scheduling, copies and presentation. Optimize workloads, observers and real bottlenecks. |
| 3 | Reconcile the complete dependency graph, shared test infrastructure and remaining candidates. Compare final behavior and cost with the original and per-stage baselines. Run final Large delivery and record limitations. |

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

Use the delivery rules in force at admission. The T497-only checkpoint
exception does not transfer automatically. Run Full at each stage closure.

### Self-review and reporting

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

### Measurement method and console workload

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

### Boundaries

Exclude src/mvdm-guest, src/mvdm-host, src/mvdm-templates,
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
