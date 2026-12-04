# Proposal — reconcile the preserved guest I/O candidate

> Archived planning record (2026-12-03): Completed reconciliation; no missing candidate feature demonstrated.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## Status and owner request

On 2026-12-03 the owner directed a separate candidate at the end of Queue
while retiring the former publication directory. Owner update2026-12-03 admits this reconciliation as T488 S1 through CURRENT. This does not reopen the completed multitask task.

## Inputs and question

The preserved candidate was frozen against
`cedebcab55ec1da1b15557454985da78dca7ccf8` and contains ten source/test files.
The [candidate patch](../etc/evidence/historical-audits/t479-s6-handoff/candidate.patch),
[identity manifest](../etc/evidence/historical-audits/t479-s6-handoff/manifest.json),
and [original handoff](../etc/evidence/historical-audits/t479-s6-handoff/README.md.txt)
retain the implementation and its limited evidence. The later
[I/O completion proposal](m0-td-retired-proposal-guest-multitask-io-completion-001.md)
was admitted and the multitask task subsequently closed. Therefore the first
question is what, if anything, remains useful and unintegrated today.

## Required work

1. Compare every candidate change with the then-current source and the
   intervening multitask delivery. Classify it as integrated, superseded,
   rejected with reason, or a demonstrated outstanding requirement.
2. Recover any independently useful test or source contract into its proper
   owner. Never replay the entire old patch merely because it applies.
3. For a remaining defect, obtain a current reproducer and identify the actual
   producer, consumer, ordering, VM identity and lifetime contract before repair.
4. Verify relevant input return/order, nested chains, VM isolation, cancellation
   and teardown for any accepted change. Reuse historical evidence only within
   its stated scope; never reuse historical PIDs, runners or binary acceptance.

## Constraints and closure

Preserve original guest media, the current architecture and unrelated work.
No new I/O provider, polling loop or additional state ownership is authorized
by this planning record. Closure requires a disposition for all ten candidate
files, evidence for any actual repair, and an explicit decision to retire or
retain the frozen candidate. An already integrated candidate may close through
documented reconciliation without implementing it a second time.

## Final disposition

Owner accepted the10/10 reconciliation and closed T488 on2026-12-03. No missing candidate change was found; preserve the archive as historical evidence only. See [closure](m0-t488-closure.md). This is not pending work.
