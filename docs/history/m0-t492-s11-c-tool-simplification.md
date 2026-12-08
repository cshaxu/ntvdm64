# Standalone C tool audit and simplification

S11 closed after [delivery and Full acceptance](../etc/evidence/t492-s1/s11-tool-migration.md).

The owner admitted this scope as M0 T492 S11 after S10 closure. The
[execution plan](../etc/operations/t492-follow-on-plan.md#s11-audit-and-simplify-existing-c-tools)
defines inventory order, disposition criteria and verification.

Inventory standalone C and C++ executable targets in repository DIR order.
The owner limits migration to implementations outside `src/` and `test/`
and retains the existing installed-patch dependencies. Trace build, release,
setup, test and diagnostic callers, including manual and packaged entrypoints. Retire
obsolete or redundant tools, reuse shared tools and simplify remaining
orchestration with CMD/BAT or CMake. Use JavaScript where those cannot
preserve the contract cleanly. Keep native tools with evidenced Win32,
ABI or coverage requirements.

Record the target, callers, contracts, evidence and disposition for each
tool. Keep native implementations under `src/` and `test/` in place.
Test callers can exercise the replacement without migrating their native
fixtures. Installed patch packages keep their existing executable tools.
Verify changed entrypoints and affected consumers, then apply the
required delivery and S closure gates.
