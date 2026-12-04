# WOW32 — Winsock

> Archived planning record (2026-12-03): Historical planning; not currently queued or active.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## Objective and admission

Owner-directed split dated 2026-09-28. This is one unnumbered candidate T in
[Queue](../states/QUEUE.md), not an active task or an implementation approval.
It owns workstream **W13**, formerly successor S13 / T422 S15, under the
[WOW32 program](m0-td-retired-proposal-wow32-production-completion-002.md). Its S identifiers
below are local to this candidate; historical S references resolve through the
program transfer table. Existing code, stable capability IDs, tests and failures
are inherited rather than reset. No new global source audit is required.

## Complete scope and dependencies

Inherited: network family: selected socket operation/conversion, async notification, failure/cancel/peer loss and task cleanup, real guest/local controlled peer tests.

Expected reuse boundaries: [Messages, callbacks and task execution](m0-td-retired-proposal-wow32-message-task-execution-001.md), [Modules, memory and resource aliases](m0-td-retired-proposal-wow32-modules-memory-aliases-001.md), [Files, directories, environment and OEM](m0-td-retired-proposal-wow32-files-environment-oem-001.md).
### Minimum-diff admission gate

This candidate is **Red** under the shared [WOW32 minimum-diff admission
governance](../etc/operations/wow32-queue-minimal-diff-admission-governance.md),
which links its work to the external OpenNT-only seam ledger. Before production
implementation, record the original owner, build condition, ABI and
normal/failure/retirement ownership for every changed edge. first prove async notification, unhook and peer-loss cleanup without a new callback carrier. Static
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

Source handoff from the callback-foundation audit: selected wsext.c
WWS32WSAUnhookBlockingHook tests the nonnull WOW_WSAISBLOCKING function
pointer rather than calling it. The same expression exists in pinned OpenNT
base/mvdm/wow32/wsext.c (5c5b979ec08c17d3ca2eb70e8aad62d26515d01c).
This is a source-established unhook-operation concern, not evidence of an
unbound callback thread or a newly introduced integration regression. Retain
it for this candidate's hook removal/failure/cleanup acceptance; no runtime
reproducer or correction is claimed. Original host-fix source policy still
applies. Do not transfer generic callback ownership defects here, nor expand
the foundation task into full network functionality for this expression.

| S | Scope | Work | Required closure |
| --- | --- | --- | --- |
| S1 | Socket and notification surface | Map selected calls, structures, async notifications and original errors. | Real guest/local controlled-peer cases cover every selected operation family. |
| S2 | Socket operations | Complete connect/listen/accept/data and selected conversion paths according to the inventory. | Actual guest and controlled peers exchange asserted payloads and errors. |
| S3 | Async and teardown | Complete notifications, cancellation, peer loss and task cleanup. | No socket, buffer or callback leaks on failure or repeated task exit. |
| S4 | Network acceptance | Run operation/async/loss tests and retained regressions. | Network capability is independently verified even when the three target apps do not call it. |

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
