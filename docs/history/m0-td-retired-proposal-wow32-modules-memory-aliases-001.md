# WOW32 — Modules, memory and resource aliases

> Archived planning record (2026-12-03): Historical planning; not currently queued or active.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## Objective and admission

Owner-directed split dated 2026-09-28, admitted on 2026-10-24. The active
packet is owned solely by [Current](../states/CURRENT.md); the
[working plan](../etc/operations/t452-modules-memory-aliases-plan.md) records
its audit receipt and stages. This retained proposal does not admit parallel work.
It owns workstream **W03**, formerly successor S3 / T422 S5, under the
[WOW32 program](m0-td-retired-proposal-wow32-production-completion-002.md). Its S identifiers
below are local to this candidate; historical S references resolve through the
program transfer table. Existing code, stable capability IDs, tests and failures
are inherited rather than reset. No new global source audit is required.

## Complete scope and dependencies

Under the approved 2026-10-14 cross-T replan, T447 coordinates actual
SOL/WRITE startup-failure attribution and owns the reached original EDIT
local-memory/dialog shared-DS integration in S3. W03 retains general module,
loader, allocation and unrelated alias families. An OOM dialog is not proof
of heap failure. Promote a demonstrated missing dependency to its earliest
consumer, without duplicating the memory owner or deferring failed startup
to comprehensive interaction/final acceptance. The local S table below
applies to the residual scope. See the approved
[transfer audit](../etc/operations/t447-wow-execution-plan.md#owner-requested-cross-t-planning-audit).

Inherited: loader/memory slice: original module/loader-facing services, allocation/rollback and alias lifetimes, module release without live-task destruction. Consume W01 execution and W02 identities.

Expected reuse boundaries: [Messages, callbacks and task execution](m0-td-retired-proposal-wow32-message-task-execution-001.md), [USER objects and shared view](m0-td-retired-proposal-wow32-user-objects-shared-view-001.md).

### Minimum-diff admission gate

This candidate is **Yellow** under the shared [WOW32 minimum-diff admission
governance](../etc/operations/wow32-queue-minimal-diff-admission-governance.md),
which links its work to the external OpenNT-only seam ledger. Before production
implementation, record the original owner, build condition, ABI and
normal/failure/retirement ownership for every changed edge. reuse the selected allocation and alias owner; it may not add a mapping, heap or task-retirement provider. Static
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
| S1 | Loader and memory boundary | Reuse inherited module/loader and alias evidence; identify exact allocation, publication and release owners. | Selected guest callers and failure/lifetime assertions are complete. |
| S2 | Module and allocation services | Complete original loader-facing services, allocation and failure rollback using the selected memory owner. | Actual guest module and memory operations return source-defined success and failure results. |
| S3 | Alias and module lifetime | Complete alias reuse/retirement and release modules without destroying live tasks. | Repeated loads, failed loads and module/task exit show no stale alias or leaked allocation. |
| S4 | Package acceptance | Verify loader/memory/alias contracts and hand storage semantics to resource loading. | Owned production tests and inherited regressions pass; no duplicate memory manager is introduced. |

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
The original planning split modified no runtime. Subsequent owner admission
is recorded in Current; normal reviewed commit/push and production delivery
rules apply to the admitted work.
