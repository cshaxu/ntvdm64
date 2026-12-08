# Test coverage and reusable Full environments

Historical scope for T492 S8, S12 and S13. The owner closed T492 after
the final [unfiltered Full](../etc/evidence/t492-s13-final-verification.json)
passed all 37 gates in 548.842 seconds. See the [task closure](m0-t492-closure.md).

The owner rejected the initial S8 delivery. Its [audit and measured baseline](../etc/evidence/t492-s8/audit.md)
remain evidence of the first pass.

First complete the unit-test audit and cleanup. Map every unit test to the
exact source component, actual implementation under test, build target or
runner, and behavior assertions. Organize unit-test components to match
`src/`. Move genuine cross-component runtime tests to integration; classify
fixtures and tools separately. Consolidate duplicate behavior and fixture
setup, remove obsolete checks and retain meaningful boundary and failure cases.
Record counts of unique cases, architecture variants, moved files, removed
cases, and coverage gaps separately. Verify the affected unit families.

Review density against behavior, not target or assertion totals. Merge
equivalent assertions with the same boundary and inputs. Split files where
distinct providers or external prerequisites obscure ownership. Add a case
only for a specific uncovered behavior, especially an error path or lifetime
transition. A package-only artifact inherits its implementation tests from
the source owner and has separate build/ABI evidence where applicable.

Apply the production dependency hierarchy to unit-test ownership. Each layer
asserts its own contracts and has no dependency on a production implementation
in an outer layer. When an outer caller is tested with a real inner component,
retain assertions on the caller's decisions and observable handoff rather than
duplicating the inner component's edge cases.

Both targeted and Full delivery use the same complete unit suite. Selecting
targeted integration gates must not narrow the required unit cases. Record
unit setup, cached compilation, execution, and cleanup separately and include
wall time, component totals and the slowest cases. Group shared build and test
inputs where their state is compatible. Preserve failure and unexecuted results.

Defer Full changes and execution until the unit work is complete. The second
step reviews each Full gate's unique coverage, priority and cost, closes
necessary gaps, and demonstrates the unfiltered default Full in at most
600 seconds including preparation and cleanup.

The owner admits T492 S8 after S7 closure. Audit all existing unit and
integration tests in directory/file order, including test entrypoints outside
test, their native fixtures, helpers, build selectors and live callers.
Count cases, entrypoints and supporting files separately.

Preserve sufficient behavior coverage while removing redundant assertions,
obsolete fixtures and repeated setup. Classify tests by the claim they make:
bounded deterministic provider tests belong to unit suites; real product
end-to-end behavior and required host desktop/audio/device integration belong
to integration suites. An integration test needs explicit unique coverage and
an environment contract; its location or filename is not classification proof.

Prefer one isolated Windows process for compatible scenarios, with explicit
scenario readiness, state reset, result receipts and one final shutdown.
Share immutable staged inputs where boot configuration differs. Keep fresh
processes for startup, shutdown, failure, restart, isolation and incompatible
driver/profile requirements. A failed shared session must fail or invalidate
its dependent scenarios rather than report them as passing.

Use the exact S7 package and its Full 36/36 receipt as the timing and coverage
baseline. Record replacement mappings when a case is merged or reclassified;
test count is not the acceptance target. Compare the final suite against that
coverage and measure setup, startup, execution and cleanup time separately.
Do not modify product algorithms, lib-nxvm or original guest to accelerate tests.
