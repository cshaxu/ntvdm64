# WOW32 — ToolHelp and WOW debugger interfaces

> Archived planning record (2026-12-03): Historical planning; not currently queued or active.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## Objective and admission

Owner-directed split dated 2026-09-28. This is one unnumbered candidate T in
[Queue](../states/QUEUE.md), not an active task or an implementation approval.
It owns workstream **W17**, formerly successor S17 / T422 S19, under the
[WOW32 program](m0-td-retired-proposal-wow32-production-completion-002.md). Its S identifiers
below are local to this candidate; historical S references resolve through the
program transfer table. Existing code, stable capability IDs, tests and failures
are inherited rather than reset. No new global source audit is required.

## Complete scope and dependencies

The approved 2026-10-14 cross-T audit assigns NT Monitor's individual Win16
task deletion to T447 S5. Reuse its verified request/HTASK/incarnation and
original hung/exit mechanism; do not create another terminator here. That
product operation does not complete this package's ToolHelp/debugger APIs.

Inherited: ToolHelp/debugger slice: enumerate/query and selected callbacks/notifications, OEM-DBG-PATH WOW receiver, stale identity, task loss and release; preserve completed non-WOW debugger evidence.

Expected reuse boundaries: [Messages, callbacks and task execution](m0-td-retired-proposal-wow32-message-task-execution-001.md), [USER objects and shared view](m0-td-retired-proposal-wow32-user-objects-shared-view-001.md), [Modules, memory and resource aliases](m0-td-retired-proposal-wow32-modules-memory-aliases-001.md), [Files, directories, environment and OEM](m0-td-retired-proposal-wow32-files-environment-oem-001.md).
### Minimum-diff admission gate

This candidate is **Red** under the shared [WOW32 minimum-diff admission
governance](../etc/operations/wow32-queue-minimal-diff-admission-governance.md),
which links its work to the external OpenNT-only seam ledger. Before production
implementation, record the original owner, build condition, ABI and
normal/failure/retirement ownership for every changed edge. reuse W01/W02 task identity and notification retirement; it may not create another task terminator. Static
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
| S1 | WOW inspection and notification boundary | Map selected ToolHelp/debugger queries, callbacks and OEM-DBG-PATH receiver. | WOW work is separated from already completed non-WOW debugger behavior. |
| S2 | Enumeration and queries | Complete original enumeration/query and path-conversion providers. | Real guest queries observe correct task/module/identity data and failures. |
| S3 | Notifications and lifetime | Complete selected callbacks, stale identity rejection and task-loss release. | Repeated inspection and task/module exit cannot deliver stale notifications. |
| S4 | Inspection acceptance | Run query/notification/loss cases and non-WOW regression. | Every selected WOW debugger edge closes without replacing the existing debugger owner. |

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
