# Process component checks

Use the [shared matrix](../README.md) for both widths. The test library
compiles fixture_staging.c instead of compiling staging.c separately.
This keeps the test-only entry and its declaration outside the product.

The private Win31 observer and link and race tests share
test/support/process-hook. The race test has independent definitions.
Neither the normal nor the fault observer belongs to the release.
