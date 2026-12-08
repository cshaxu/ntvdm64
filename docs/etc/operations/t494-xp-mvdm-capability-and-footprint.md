# T494 XP MVDM capability expansion and footprint reduction

## Status and objective

The owner requests research into which additional XP MVDM capabilities can
run under NTVDM64 and where the project can reduce the footprint of
`src/compat` and `src/non-mvdm`. The owner admitted the first candidate in
[Queue](../../states/QUEUE.md) as T494 S1. Implementation requires review
and a separate admission of its scope.

## Admission and baseline

Use main `1e2728a3bcb8890380f06ad72c6fbf39974e1ed9` and the registered
XP SP1 source object `a2f6d7c93aa4f11efc51147566d5961c59a8ef89`.
The preceding main task is [T492](../../history/m0-t492-closure.md).
Number T493 was assigned to the separate Win1.01 and Win2.03 launch effort.
The independent branch `codex/t493-win101-launch` at
`d6f637de3526eda2aa71a8b241ced8892519fffb` records that admission. No
T493 worktree is attached, and this reservation makes no claim of T493
closure or new T493 work. See [T493 evidence](../evidence/t493-s1-win101-launch.md).

## S sequence

1. **S1, active.** Inventory the shipped capabilities by subsystem against
   the pinned XP SP1 baseline. Map production consumers, build selection,
   providers and runtime evidence in `compat` and `non-mvdm`, with the
   necessary adjacent callers. Record source retained for tests separately.
2. **S2, planned.** Use the inventory to rank feasible capability additions
   and footprint reductions. Specify the smallest dependency changes,
   measurable deltas and focused verification. Present the implementation
   candidates for owner review.

## Research scope

1. Compare the live NTVDM64 build and guest-visible behavior with the
   project's pinned XP SP1 sources. Inventory capabilities by subsystem and
   distinguish supported, partial, and missing behavior. Establish real
   workloads and trace entrypoints, selected branches, required host services,
   and guest contracts before proposing an import.
2. Map the production consumers and linked providers of `compat` and
   `non-mvdm`. Identify duplicate compatibility paths, dependencies that
   can use the original MVDM implementation, unused build inputs, and calls
   that can use a modern host API with equivalent behavior. Use the delivered
   [T492 C1 host API audit](t492-follow-on-plan.md#s10-use-host-apis-for-eligible-c1-call-sites)
   as an input. Require evidence of semantic equivalence and preserve
   architecture and ownership rules.
3. For each credible candidate, identify the smallest original source and
   dependency closure, remaining adaptations, relevant consumers, and
   required tests. Preserve original guest sources and binaries. Keep the
   original interfaces, algorithms and observable behavior where they fit
   the supported host boundary.
4. Measure both components before and after any isolated candidate. Report
   source footprint, production-linked objects and per-image contribution
   where measurable, and non-excluded mirror diff points and lines using the
   registered baseline. Attribute moved code to its new owner so a transfer
   cannot be counted as a net reduction. Distinguish source retained in a
   mirror from code required by production and from code reached only by tests.

## Research exit criteria

Produce a prioritized list of capability gaps and simplification candidates.
For each, state the user-visible benefit, evidence, feasibility, compatibility
risk, footprint and mirror-diff estimates, and the focused acceptance cases.
Separate candidates ready for implementation review from items that require
more evidence or depend on unavailable host services. Recommend an ordered
implementation plan for owner review.
