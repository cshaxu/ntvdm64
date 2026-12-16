# M0 T497 closure

The owner closed T497 on 2026-12-15 after the component and horizontal
passes. [Original plan](m0-t497-proposal-code-architecture-performance-001.md).
The third group was not executed. All three proposed stages, shared test
ownership, measurement and final acceptance moved to the independent
[whole-system candidate](../proposals/proposal-whole-system-architecture-performance-001.md)
at the tail of the [queue](../states/QUEUE.md). No task number is reserved.

## Delivery

- [Component review](m0-t497-s21-closure.md) closed at 72d1a72f29.
  S4 and S6 through S9 were withdrawn before admission.
- [Horizontal review](../etc/evidence/t497-s26-p1.md) closed at e18f1bbd9.
  The owner reused S24 for D. B and A followed as S25 and S26. The five
  deliveries changed 25 production files, 11 tests and one build fixture,
  net -112, +87 and +2 lines respectively. Lexical production complexity
  fell from 1557 to 1464 in the changed files. No whole-system speed claim.
- Each horizontal delivery passed 1075 unit runs and cumulative Full 37/37.
  [Final receipt](../etc/evidence/t497-s26-p1-result.json) records the dual
  publication and all attempts. First pass 32, then four passes, then Win31
  audio alone. Intermittent audio and peer retirement failures remain
  unexplained. Frozen W95C inputs were verified separately from live drift.
  This disposition changes documentation only. No product rebuild or republish.

## Cleanup exception

All T497 experiment roots were cleared. The repository-wide residual check
still fails for the eleven [retained roots](m0-t495-closure.md#retained-local-materials)
and build/dem-jft-review.patch (5937 bytes, separate work). Preserve them.
No clean global build directory is claimed.
