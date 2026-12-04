# T486 S1 — A01–A14 integration and acceptance

The owner requests a new task to bring the adjacent worktree's A1–A14 fixes
into main and accept them. Main starts clean at
fcdc9a09e615e36caefd643744d28ff7ca2ffd6e after T485 closure.

## Fixed inputs and scope

- Source branch: codex/wow32-architecture-remediation.
- Source worktree: O:/.codex/worktrees/wow-multiwindow-performance/ntvdm64.
- Included endpoint:112586ecc256540ba2f0b6e360b24345661c3023 (A14).
- Integration range:b0e437121..112586ecc,21 ordinary commits,71 changed paths
  (34 source,26 test,9 build/tool,2 evidence/index paths).
- The earlier WOW performance squash787d4c175 is already integrated in main.
  Do not apply it or the source worktree's old main baseline a second time.
- Source HEAD8b4015c00 and its later uncommitted work belong to A15. They are
  outside this admission. Preserve that worktree, commits, caches and evidence.

Apply the21 bounded commits without committing intermediate unverified main
states; preserve their original IDs in the integration receipt. Resolve against
current main rather than copying an older entire tree. Existing main fixture,
build, source/ledger and publication corrections must survive. The source
branch's local tests are evidence for review, not final merged-package acceptance.

## Functional groups

| Items | Contract to preserve and verify |
| --- | --- |
| A01–A02 | Source-owned compilation dependencies and caller error state across registration diagnostics. |
| A03–A06 | Call-local input-plan indexing, stable GDI slot identities, immutable procedure entries, registry token/provider ownership and synchronous lifetime. |
| A07–A08 | Demand-only DrawState/button atlas work and precisely consumed button/dialog environment inputs; preserve pixels, callbacks, failure cleanup and nested calls. |
| A09–A11 | Scalar/topology separation, text snapshot ownership and batched window/class/menu retirement; preserve freshness, generations and all incoming references. |
| A12–A14 | Native capability resolution, callback error preservation, projection declarations and disabled-trace work; retain retry and independent-operation availability. |

Three parallel read-only reviews cover A01–A06, A07–A11 and A12–A14 using fixed
Git objects. Main alone owns integration, shared build cache, publication and
delivery. The source worktree remains free to continue A15 independently.

## Acceptance and delivery

1. Review the fixed changes, original validation limits, main overlap and any
   dependency on A15. Required integration repairs remain bounded and documented.
2. Reconcile the one affected mirrored button file against fixed XP originals;
   report non-error point/line delta and update existing registers if needed.
   Do not change or rebuild original guest components.
3. Run cached full compilation and dual-location publication of the integrated
   host package. Use current addon/material standards already delivered in T485.
4. Run the affected actual lifecycle/drawing/input/registry/native-capability
   contracts and Full. Exercise actual SOL Options and WINMINE Custom/Best Scores
   controls/painting; distinguish local microbenchmarks from guest speed claims.
   Fresh integration invalidates prior whole-package acceptance; unchanged
   final-package passing gates are preserved if a targeted retry is needed.
5. Synchronize evidence, architecture and residual inventories, commit and push
   reviewed task changes, then confirm a clean main tree and remote identity.

The remaining A15 and broader performance research stay outside this task.
Do not delete the adjacent worktree or silently include its new edits. A1–A14
acceptance does not close every broader performance proposal item.
