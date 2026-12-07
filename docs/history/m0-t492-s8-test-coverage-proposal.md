# Test coverage and reusable Full environments

Closed under T492 S8. The [audit and final disposition](../etc/evidence/t492-s8/audit.md)
record source coverage, preserved assertions, reused guest sessions and
31 passing Full gates against the S7 product identity.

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
