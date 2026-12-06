# Cumulative mapping repairs: product and guest checks

## Verified package

Source2a071116f includes four independently committed B repairs: owner direct reference, linear owner alias retirement, merged maintenance lookup and zero-remap resolve. Canonical tools/build.cmd completed with exit0 using this worktree's caches. [Receipt](cumulative-product-check.json) records all13 package identities/hashes and actual Win31/Win95 results. The coherent independent candidate package is EBC85095-0C8B-409E-BCF5-BF7979E2BB64. No O:/WINNT or shared main publication occurred. No mirror modifications are part of these changes.

Win31: copied O:/w31 into an owned short path; configuration relocated, original guest binary bytes checked. Enhanced mode, authored witness start, Program Manager/mode readiness and normal exit passed. Win95: copied O:/WINDOWS into an owned equal-length path, relocated hives/configuration using existing helpers and applied the existing released launch setup only there. Latest main COMPAT95.SYS was copied into that owned PATCH directory with source/destination hash equality. CONFIG.NT was checked for absence of retired IOSCMP95.SYS. Witness start and Program Manager/mode readiness passed. Exit1 remains the explicitly accepted existing Win95 boundary; normalExit=false, knownExitOne=true. This is not a normal-exit0 result or a fix for that known behavior.

Both standalone runners returned0 after cleanup. The owned installation directories O:/tmp/d72c5e92 and O:/tmp/b5a are absent. These are functional smoke tests, not elapsed-time benchmarks; no operation/paint latency improvement is claimed. Independent package and build inputs remain temporarily for the next A/B phase and must be cleaned when that phase ends.

## Mechanism baseline for the next phase

A separate diagnostic NTVDM image uses physical_mapping.c from161b7e9c7, before all four mapping repairs. It compiles with the current private host_context layout so all other product objects remain ABI-consistent; the newer owner pointer is unused by the old implementation. This is a **mechanism baseline**, not a rebuild of the complete historical release. Public ABI and all other components remain current.

The diagnostic object, reconstructed softpc-bindings archive, executable/import-library/map are confined to build/t491-product-validation/mapping-baseline. The existing generated library/link commands were reused with explicit diagnostic output paths and the one object substituted. The normal VdmTib overlap check passed. [674 input hashes](cumulative-baseline-inputs.json) were verified unchanged after linking. Source/build outputs were not rewritten to switch variants.

Staging with a shared package identity allows byte comparison: only ntvdm.exe differs; the other12 host images match exactly. Both packages use the same guest archive baseline. This establishes a controlled comparison input, not a performance result. Repeat uninstrumented A/B with common operation and paint endpoints before attributing whole-guest benefit. Previous microbenchmark percentages cannot be added.

## Remaining acceptance

No Full closure, five-pair guest timing or complete-paint acceptance is claimed here. S-02/S-04/S-05, remaining decoupling/conditional tasks and the complete T491 objective remain open. The heartbeat H1-H4 candidate remains rejected. Continue adaptation-first work and preserve per-point approval for any new mirror increment.
