# T494 XP MVDM capability expansion and footprint reduction

## Status and objective

The owner closed T494 after S1–S3. The [closure](../../history/m0-t494-closure.md)
records the accepted delivery and retained boundaries.

The primary goal is a functionally complete NTVDM host core, with the
largest viable production closure owned by the original XP SP1
`src/mvdm-host` and the smallest necessary mirror delta. Recover each
supported core behavior through its original implementation and callers
where the standalone host can preserve the contract. Keep `src/non-mvdm`
to the original external providers the core needs. Keep `src/compat`
to the host adaptation required at that boundary.

The owner admitted the first candidate in [Queue](../../states/QUEUE.md)
as T494 S1. Implementation requires review and a separate admission of
its scope.

## Decision order

1. Trace from the XP MVDM entrypoint through its original implementation
   to the observable guest or host result. Establish which provider
   currently owns each step, including work that an external adapter
   performs today.
2. Restore the original path and selected branches where the complete
   contract fits the supported host. Keep original mirror code intact
   wherever it can remain. Count a capability as integrated when the
   production path reaches it and its behavior is verified.
3. For a dependency outside MVDM, retain the smallest existing
   `non-mvdm` provider or use an equivalent public host API when that
   preserves the original contract. Keep a narrow `compat` binding only
   where the host boundary requires one. Preserve the existing C1/C2
   architecture and registered exceptions.
4. Measure all three components together. A smaller outer layer does
   not justify replacing an original MVDM path, weakening behavior, or
   relocating the same logic into a new owner. Record unavoidable
   boundaries and the evidence for the smallest supported adaptation.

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

1. **S1, research delivered.** Inventory the shipped capabilities by subsystem against
   the pinned XP SP1 baseline, starting at `mvdm-host` entrypoints. Map
   reached original implementations, gaps and paths partly owned by
   `compat` or `non-mvdm`. Trace their production, build-time and test
   consumers separately. The [P3 research record](../evidence/t494-s1-closure-audit.md)
   resolves the sampled references and additional export inventory and
   records isolated candidate results for owner review.
   The [P4 source-component research](../evidence/t494-s1-source-closure.md)
   records the compiler include graph, source providers, assembly routes
   and proposed ownership changes. Keep that source graph as the primary
   closure record, with the image/ABI audit as corroboration.
2. **S2, closed.** The [four source-boundary deliveries](../evidence/t494-s2-delivery.md)
   and [final Full receipt](../evidence/t494-s2-full-verification.json)
   record the approved implementation, per-issue checks and final acceptance.
3. **S3, closed.** Record the debugger and joystick DLL image ownership,
   verify the Win16 display path restored in S2, and trace the counted
   RTL conversion/free family to a supported reduction or a justified
   retention decision. The owner subsequently approved the five
   [follow-on candidates](../evidence/t494-s3-follow-on-candidates.md)
   and the complete host delivery. The [S3 evidence](../evidence/t494-s3-architecture-display-rtl.md)
   records the architecture reconciliation and OEM conversion counterexamples.
   The current host cannot exercise a real 8-bpp display transition.
   The [S3 delivery](../evidence/t494-s3-delivery.md) and
   [Full receipt](../evidence/t494-s3-full-verification.json) record the
   five changes and final dual-published package, accepted at 37/37 Full gates.

## S2 delivery sequence

1. Remove the accidental A-to-C1 status conversion binding with an
   independent host operation. Cover PE classification and failure routing.
2. Restore the display query/change provider boundary and preserve the
   Win16 DEVMODE contract. Cover original WOW launch and display behavior.
3. Give the C1 USER shared-data consumer its original owner while preserving
   the WOW registration pointer and initialization/retirement order.
4. Assign the C-only include files to actual compile owners. Preserve B's
   valid dependency rules and all original OLE API connections.
5. Verify final original-source ownership and run Full as the S2 closure
   delivery. Larger size-reduction studies without proven parity remain
   research findings.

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
4. Measure all three components before and after any isolated candidate.
   Record the original `mvdm-host` capabilities newly reached, the source
   footprint and production-linked objects in each layer, per-image
   contribution where measurable, and the change in non-excluded mirror
   points and changed lines against the fixed baseline. Attribute moved code
   to its new owner. Count mirror retention, build-time inputs and test-only
   paths separately from shipped behavior.

## Research exit criteria

Produce a prioritized list of original host restoration and outer-boundary
reduction candidates. For each, state the original caller and provider,
what remains outside the core and why, the user-visible effect, compatibility
risk, deltas for the three components, and the focused acceptance cases.
Separate candidates ready for implementation review from items that require
more evidence or depend on unavailable host services. Recommend an ordered
implementation plan for owner review.
