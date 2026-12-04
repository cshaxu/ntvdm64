# WOW32 — Dialogs, input, hooks and timers

> Archived planning record (2026-12-03): Historical planning; not currently queued or active.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## Objective and admission

Owner-directed split dated 2026-09-28. This is one unnumbered candidate T in
[Queue](../states/QUEUE.md), not an active task or an implementation approval.
It owns workstream **W06**, formerly successor S6 / T422 S8, under the
[WOW32 program](m0-td-retired-proposal-wow32-production-completion-002.md). Its S identifiers
below are local to this candidate; historical S references resolve through the
program transfer table. Existing code, stable capability IDs, tests and failures
are inherited rather than reset. No new global source audit is required.

## Complete scope and dependencies

Approved T447 transfer (2026-10-14): basic dialog lifecycle, standard controls
and internal children, original EDIT callbacks/shared DS and their release
belong to T447 S3; the already admitted hook callback-entry foundation stays
with T447 S2. Broader input/caret/keyboard, complete hook registration/removal
and timer families remain here. C08 is not closed by entry-scope fixtures.
The local S table below covers residual cases and consumes T447 evidence,
not another implementation of its transferred paths. See the approved
[transfer audit](../etc/operations/t447-wow-execution-plan.md#owner-requested-cross-t-planning-audit).

C08 and inherited USER families: real dialog init/control/procedure/cancel/release; selected input, caret, keyboard, hook and timer operation families, callbacks and task-loss cleanup. Reuse W01/W02, never a second input router or scheduler.

Expected reuse boundaries: [Messages, callbacks and task execution](m0-td-retired-proposal-wow32-message-task-execution-001.md), [USER objects and shared view](m0-td-retired-proposal-wow32-user-objects-shared-view-001.md), [Resource discovery and loading foundation](m0-td-retired-proposal-wow32-resource-loading-001.md).

### Minimum-diff admission gate

This candidate is **Red** under the shared [WOW32 minimum-diff admission
governance](../etc/operations/wow32-queue-minimal-diff-admission-governance.md),
which links its work to the external OpenNT-only seam ledger. Before production
implementation, record the original owner, build condition, ABI and
normal/failure/retirement ownership for every changed edge. first prove callback admission, native input ownership and task retirement; it may not create a second router or scheduler. Static
ledger closure, a symbol match or a successful link does not prove this
candidate's product/runtime behavior.

Queue order is the planned execution order; it does not assert an unproved
runtime dependency. At admission, prove which listed reuse edges are actual
prerequisites; do not require an unrelated service merely because it is listed. A missing
original-owner dependency receives an explicit bounded promotion; do not build
a temporary provider or silently absorb another candidate's implementation.
Necessary error and fatal-cleanup paths belong to the earliest consuming owner,
with stable-ID handoff, even when general hard-error recovery is later.

## Proposed S tasks

| S | Scope | Work | Required closure |
| --- | --- | --- | --- |
| S1 | Dialog and callback contract | Bind C08 and selected input/hook/timer families to completed execution, object and resource services. | Every selected family has guest tests and callback/cancel/cleanup assertions. |
| S2 | Dialogs and input | Complete dialog initialization, controls, procedures, cancellation, caret and keyboard/input operations. | Real dialogs and controls receive correct callbacks and cleanly close or cancel. |
| S3 | Hooks and timers | Complete registration, notification, reentry, removal and task-loss cleanup. | Async callbacks neither outlive their owner nor enter a retired task. |
| S4 | UI acceptance | Run normal/error/reentry cases and retained application interaction tests. | C08 and all selected input/hook/timer edges close without a second router or scheduler. |

## Verification, boundaries and handoff

The program's [architecture and immutable-input rules](m0-td-retired-proposal-wow32-production-completion-002.md#architecture-and-immutable-inputs),
[executable-test requirements](m0-td-retired-proposal-wow32-production-completion-002.md#mandatory-executable-tests-for-each-implementation-s),
[production regression and publication gates](m0-td-retired-proposal-wow32-production-completion-002.md#every-production-code-p-regression-and-owner-side-testing)
and [inherited evidence](m0-td-retired-proposal-wow32-production-completion-002.md#inherited-research-code-and-evidence)
apply in full to this candidate. Build the selected MSVC Win32/x86 /MT CCPU40
production path. Preserve immutable guest media, one original owner per
mechanism, modern USER transport and the prohibition on a second scheduler.

Check in tests for every owned row: exact callers, inputs, assertions, normal
behavior, failures, reentry/asynchrony where relevant and resource/task cleanup.
Real guest/native interactions and content are required where available;
compile, symbol, process-exit or mock-only results are insufficient. Explicit
unavailable external or approved original-guest limitations stay non-pass.
Each production-code delivery retains DOS17, independent WRITE/WINMINE/SOL
frontiers and all applicable accepted package regressions; use the current
complete package and verify its hashes. No progress in one app offsets another's
regression. C11/C12 apply locally, not only at final program acceptance.

Close only this candidate's complete owner scope, with exact artifacts, test
entrypoints, remaining approved limitations and stable handoff IDs for consumers.
Do not defer unfinished implementation, errors or cleanup to integrated acceptance.
This planning split itself modifies no runtime, admits no active packet and
requires no commit or publication; the owner requested working-tree edits only.
