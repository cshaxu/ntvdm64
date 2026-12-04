# Proposal - Redundant queues and state-machine cleanup

> Archived planning record (2026-12-03): Cleanup completed within T485 S24.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## Status and owner objective

Owner request dated 2026-11-20: audit and repair unnecessary queues, state
machines and handoff layers, especially same-thread logical decoupling that
should use inward implementation ownership or an inner-defined callback.
Owner admits implementation as M0 T485 S24 on 2026-12-01; the former standalone candidate is no longer queued.
[Current](../states/CURRENT.md) owns the active packet and links its ordered per-item execution register.

## Scope and evidence

Inventory non-mirror production host components, including
shared libraries, compat, common, frontend-base,
worker-base and executable/DLL composition. Follow actual producer/consumer
chains and indirect callback targets. Search tools identify candidates; names
such as queue, dispatch or state alone do not prove redundancy.

Owner scope clarification: mirror files are excluded from this audit and its
cleanup targets. Read them only as caller/provider/lifetime evidence when
tracing non-mirror mechanisms; their separate mirror audit remains unchanged.

Process component/file paths in stable directory order and keep one tracked
record per complete mechanism. Record:

- Source locations, callers, actual producer and consumer threads/processes,
  execution timing, and the reason work is deferred.
- State/resource authority, ownership transfer, ordering, cancellation,
  completion, error propagation, reentry, lock/thread affinity and shutdown.
- Existing queue, scheduler, state machine or provider that could already
  perform the responsibility, with evidence of duplication or necessity.
- Disposition: retain with evidence, move inward, replace with synchronous
  callback/direct call, merge with the existing owner, or delete unused code.
  Identify exact affected callers and tests; uncertain findings remain open.

Prioritize eliminating artificial asynchronous handoffs introduced solely to
avoid a source-layer dependency, forwarding queues that duplicate an existing
transport, multiple competing lifecycle authorities, redundant pending/running/
completed flags, and speculative retry/fallback state without a supported
behavioral requirement. Do not equate all state or all queues with defects.

## Implementation contract

Follow [Architecture Rules](../rules/ARCHITECTURE.md): same-thread logical
decoupling uses correctly placed code or a typed callback owned by the inner
component and registered by the outer composition. No new queue, event pump,
polling loop or worker thread may disguise that dependency.

A queue requires a real cross-thread/process handoff and a demonstrated need
for buffering/order/lifetime. Crossing a thread boundary alone does not prove
an extra queue is necessary; first reuse the existing scheduler/transport.
Do not introduce a queue merely because separate files or layers communicate.

The inner body must own its real preparation, validation and mechanism state;
a callback must not forward that whole body outward. Record callback registration,
borrowed-context lifetime, calling thread, error return and unregister/join.
Keep product policy and process/guest lifecycle authority with their actual owner.

Use one authoritative state machine per responsibility. Derived state must have
an explicit synchronization/invalidation rule and cannot independently decide
completion. Linearize or merge transitions only when the required behavior,
concurrency and ownership remain intact. Do not replace a necessary asynchronous
handoff with a blocking callback that introduces deadlock, reentry or CPU stalls.

Preserve error/completion ordering, exactly-once ownership transfer, cancellation,
shutdown and existing product/guest contracts. Avoid new fallback paths and
unbounded recovery. Do not modify or rebuild original guest binaries. Mirror
changes retain #error/#line and follow the existing non-error diff approvals;
prefer reducing both diff points and lines over relocating equivalent complexity.

## Proposed stages and verification

1. Establish the finite mechanism inventory and full-chain evidence, grouped
   into same-thread indirection, redundant cross-thread handoff and duplicate
   state ownership. Report audited, repaired, retained and unresolved separately.
2. Repair proven same-thread cases by inward relocation or typed callbacks.
   Complete each ownership chain, including callers, cleanup and tests.
3. Consolidate redundant handoffs and state machines with one authority and
   retained supported concurrency; remove superseded providers and wrappers.
4. Recheck production build/link providers and remaining callbacks. Record
   queue/state/transition counts and code/mirror diff changes before and after.

For each changed mechanism, verify the real calling thread, synchronous versus
asynchronous result contract, ordering/reentry, failure rollback, cancellation
and shutdown as applicable. Use existing focused tests and isolated integration
runners; do not create a duplicate test framework or merely mirror the code.
Complete cached full builds, coherent dual publication, affected targeted tests,
documentation gates, commit and push under the delivery rules at admission.
Every retained mechanism needs a concrete responsibility and evidence; every
removed mechanism needs final-code verification, not just a shorter implementation.

## Completed precursor

T483 S14 P161/P163 removed eight artificial COMMAND/control handoffs; one
Console cleanup handoff remains with an actual thread-transfer requirement.
[Evidence](../etc/evidence/historical-audits/mvdm-audit/t483-c-layer-dependencies/s14-control-callbacks.md.txt).
Do not reclassify these as outstanding; the wider inventory remains queued.

## Source audit completed — 2026-12-01

The owner authorized the production audit. [Inventory and findings](../etc/evidence/queue-state-audit.md)
record 328 reviewed production files, 58 mechanism records and originally eight machinery simplification candidates. The owner subsequently withdrew Q030: retain its existing implementation, leaving seven active candidates. This scope adjustment is not a code simplification completion. Source follow-ups are resolved; implementation and runtime validation remain pending. This does not close the cleanup
package or replace the concurrently active mirror-audit packet. No product
changes have been made by this audit.
