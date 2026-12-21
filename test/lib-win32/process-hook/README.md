# Process component checks

Use the [lib-win32 test matrix](../README.md) through the project test entry.
Tests select the same active sources as production. The late guard race
build has its own test definitions. The private console observer separately
uses the late guard and patch objects. Neither is a host release input.
The retired source-equality manifest is not an acceptance condition.
