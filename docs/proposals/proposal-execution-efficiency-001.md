# T498 S12 — Codex execution efficiency

Owner-admitted directly in [Current](../states/CURRENT.md) on 2026-12-15.
Scope is independent of the [driver delivery](../history/m0-t498-closure.md).

## P1 — Measure before changing policy

Trace T admission, S planning and closure, candidate and delivery P through
scripts, CI and receipts. Inventory every gate, unit suite and integration case
with its caller, input identity, assertions, variants, retries and resources.
Separate process startup, setup, compilation, copying, hashing, running and
cleanup. Include Codex calls, rereads and polling where traces exist.
Count missing measurements as unknown. Compare actual elapsed time with
the union of intervals and the longest dependency chain.

## P2 — Remove work before adding workers

For each action retain, merge, reuse or retire with a reason. Require identical
input, binary, profile, environment, assertions and isolation for result reuse.
Test invalidation by changing one input, injecting a failure and interrupting
a run. Share immutable preparation only. Preserve distinct negative controls,
architecture, CPU and guest variants. Keep mandatory checks until an explicit
rule change is approved. Compare the current runner with a reduced serial run.

## P3 — Schedule the remaining actions

Measure the existing lanes. Schedule independent long jobs early subject to
CPU, memory, disk and private desktop limits. Serialize writers per cache,
package, mutable guest and exclusive device. Publish before acceptance, join
before cleanup and commit. Verify failure, cancellation and retry scope.
Compare equivalent cold and warm workloads with repeated paired runs.
Report wall time, total CPU, temporary bytes, case identities and failures.
Reject a speedup that loses coverage or shifts costs to another session.

## Disposition

S12 closed on the independent branch. See the [measured results and limits](../etc/evidence/t498-s12-costs.md).
Keep the existing gate set. Use the shared cached graphs and selective
preparation. Retain failure evidence and avoid extrapolating timings across
different workloads.
