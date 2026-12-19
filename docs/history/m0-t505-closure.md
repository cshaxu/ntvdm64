# M0 T505 closure

[Results and decisions](../etc/evidence/t505-components.md), e5c32433d, Large t505p2a.
Package 18D0D720-963B-4280-A2C0-DB648DEA86E0. Reviewed component selection, production usage, tests and failure behavior.

## Historical plan



Repeat the [prior component pass](../history/m0-t497-s21-closure.md) against
the actual admission revision. Apply the seven completion areas from SoftPC
`5afc8de023b7d9103b0b879c6347c1ecfc435791`, `docs/rules/EXECUTION.md`,
alongside this repository's [code review rules](../rules/CODING.md#six-areas-of-code-review).
The checklist below needs no external checkout.

### Scope

Inventory tracked components, production configurations, tools, generated
inputs and registered unit and integration tests. Map each to its real owner,
including shared fixtures, indirect consumers, image-only targets and addons.
Reconcile additions, renames, removals and earlier exclusions explicitly.
Respect [protected sources](../rules/CODING.md#explicit-approval-for-protected-source)
and immutable guest boundaries. Inspect interfaces, build selection and
test coverage even where an implementation cannot be edited.

Work one component at a time. Within each review trace callers, record the
baseline, implement authorized repairs, test them and review the cumulative
result. Separate production, tool and test effects. Record concrete evidence
for unchanged areas and distinguish missing data from zero change.

### Seven criteria for each component

| Area | Audit, action and required evidence |
| --- | --- |
| Performance | Verify results before comparing real user workloads. Match inputs and builds, measure CPU, elapsed time, memory, variation and tails where supported. Investigate regressions and remove unjustified optimization complexity. |
| Cyclomatic complexity | Use the local counting method consistently. Compare peaks and totals including extracted helpers, nesting and repeated decisions. Simplify hotspots and justify increases. |
| Components and files | Correct misplaced ownership, unrelated responsibilities, excessive fragmentation and obsolete names. Update callers, build inputs, fixtures and packaging together. |
| Code simplicity | Remove dead paths, redundant state, conversions, wrappers and duplicate defensive checks. Keep invariants at their owner and verify failure, partial initialization and cleanup. Report physical lines, moves, binary and section sizes separately. |
| Dependencies | Trace actual callers, headers, generated prerequisites, symbol providers and public contracts. Repair cycles, outward dependencies and bypasses. Count changed edges and real call depth. |
| Source and test correspondence | Map behavior to registered tests and independent expectations. Repair gaps, stale tests, wrong ownership and missing failure or lifetime coverage. Preserve coverage when consolidating tests. |
| Execution efficiency | Measure build and test phases separately from user performance. Remove unnecessary rebuilds, waits, repeated setup and cache misses. Audit isolation, failed attempts and safe concurrency. |

### Completion

Deliver a component-by-criterion matrix with findings, corrections, evidence
and recheck outcomes. No component may disappear through directory filtering.
Do not replace in-scope repairs with a list of future suggestions. Resolve
protected changes with the owner when required. Hand verified component
contracts and shared ownership findings to the layer review. Use current
[layered delivery rules](../rules/EXECUTION.md), integrate targeted regressions
and run the applicable final Large delivery. Earlier task exceptions do not
carry over.
