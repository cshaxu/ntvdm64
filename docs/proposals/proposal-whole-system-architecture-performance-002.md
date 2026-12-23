# Whole-system architecture and performance optimization — final quality governance

The owner requested a new review because the previous result was
unsatisfactory. This is a separate candidate in the [queue](../states/QUEUE.md).

## Direction at admission

After [Current](../states/CURRENT.md) admits this candidate, pause and wait
for the owner's specific review and repair instructions for this task.
Do not begin the audit, experiments or implementation until those instructions
arrive. Record the directed scope and acceptance criteria in the active packet.

## Prior evidence

The earlier pass reviewed end-to-end latency and resource lifetimes and accepted no production change.
Keep the [T507 closure](../history/m0-t507-closure.md) and
[measurements](../etc/evidence/t507-system.md) as historical context.
Previous plans, decisions and thresholds do not define this review.

## A-layer lib-win32 rebuild

Transferred from T513 S39 before implementation. Keep this review within
this package and apply the admission pause above.

Rebuild the project-owned part of lib-win32 from an empty
directory against the production callers on the accepted host tree. Keep [S7](../etc/evidence/t513-s7.md) closed. Use its
partial reconstruction as historical evidence. Prefer reusing MinHook
and report its cost separately. Derive the smallest shared API and
internal dependencies from actual caller needs. Avoid duplicate builds
and keep observer-only code in tests.

Measure against the tree at admission of the rebuild. Require reductions in both
lib-win32 and the remaining production components combined. Account for
tests, build code and generated inputs separately to expose any displaced
complexity. Apply all seven quality rules, verify performance parity or
better on comparable workloads and run from-A Large before acceptance.
