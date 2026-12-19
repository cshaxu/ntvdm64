# M0 T506 closure

[Results and decisions](../etc/evidence/t506-layers.md), 9780bbe45, Large t506p2a.
Package BF6F9A15-EA62-47D2-8A70-E688DB0A1948. Reconciled shared ownership and production dependency boundaries.

## Historical plan



Revisit the [prior horizontal review](../history/m0-t497-closure.md) after the
component repairs. Use the [current architecture](../rules/ARCHITECTURE.md)
and [source layout](../design/CODING.md) to refresh the inventory at admission.
Review interactions across owners, including code compiled into another
component. The whole-system candidate retains end-to-end workload acceptance.

### Trace from products to providers

Build a dependency map from source calls, direct and transitive includes,
forced headers, generated prerequisites, link inputs, registrations, public
DLL contracts and runtime calls. Record ownership of state, lifetimes,
failure handling, buffers and tests. Distinguish build-only dependencies from
runtime edges. Check both directions of every boundary after a repair.

| Layer | Review and correction focus |
| --- | --- |
| F Products | Compare all executables and DLLs, including assembly-only owners. Remove repeated policy, transport and setup. Preserve service authority, task results, frontend I/O and image-specific ABI. |
| E Frontend and worker bases | Consolidate genuinely shared behavior within each base. Keep the two bases independent. Check channel handoff, cancellation, teardown and thin product wiring. |
| D Common | Review protocol ownership, codecs, RPC and I/O transport, message lifetime and repeated conversions. Keep product policy with its owner. |
| C2 MVDM host | Check original execution, device, DOS, WOW and VDD contracts and actual import providers. Preserve original call paths and account for protected edits. |
| C1 Non-MVDM | Check retained service providers, selected subsets and C2 consumers. Restore authorized original direct calls, public DLL APIs and registrations. Eliminate artificial indirection and duplicate host implementations. |
| B Compat | Keep necessary XP to modern Windows conversions and binding lifetimes here. Remove pass-through or repeated adaptations. Check typed callbacks and prevent upward dependencies. |
| A Libraries | Recheck shared primitives, ownership and duplicate OS work across all consumers. Respect lib-nxvm protections and verify independent library builds. |

### Rules and acceptance

Allow direct use of a permitted inner owner. Do not force calls through every
intermediate layer. Keep distinct peers independent and apply the original
C1/C2 exceptions precisely. Review read-only providers through their contracts.
Account separately for guest inputs, addons and tools outside the host table.
Do not create a second registry, generic forwarding framework or a new
dependency merely to make an edge count smaller.

Correct confirmed violations and duplicated work, then retest the affected
providers and consumers. Apply the seven component quality areas to each
boundary, including complexity, footprint, failure behavior, test ownership
and execution cost. Report before and after dependency maps, actual call
depth, removed copies, allocations and waits, source and mirror deltas and
measured runtime effects. Check that costs have not moved to another layer.
Run existing library boundary checks, relevant ABI, lifecycle and integration
regressions, and applicable final layered Large delivery under the
[execution rules](../rules/EXECUTION.md). Preserve the verified map and
remaining workload questions for the final whole-system review.
