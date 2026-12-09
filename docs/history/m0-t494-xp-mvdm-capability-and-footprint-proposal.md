# Archived T494 proposal — XP MVDM capability expansion and footprint reduction

The owner closed T494 after S1–S3. See the [closure and retained boundaries](m0-t494-closure.md).

## Status and objective

The owner requests a functionally complete NTVDM host core and the
largest viable original XP SP1 `src/mvdm-host` production closure, with
the smallest necessary mirror delta. Keep `src/non-mvdm` and
`src/compat` to the external providers and adaptations the core needs.
The owner admitted this candidate as T494. The
[admitted research plan](../etc/operations/t494-xp-mvdm-capability-and-footprint.md)
records the executed scope.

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
   [T492 C1 host API audit](../etc/operations/t492-follow-on-plan.md) as an input
   when available. Require evidence of semantic equivalence and preserve
   architecture and ownership rules.
3. For each credible candidate, identify the smallest original source and
   dependency closure, remaining adaptations, relevant consumers, and
   required tests. Preserve original guest sources and binaries. Keep the
   original interfaces, algorithms and observable behavior where they fit
   the supported host boundary.
4. Measure all three components before and after any isolated candidate. Report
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
