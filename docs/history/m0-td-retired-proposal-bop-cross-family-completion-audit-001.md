# BOP Cross-Family Completion Audit And Integrated Verification Proposal

> Archived planning record (2026-12-03): Historical planning; not currently queued or active.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## Rebootstrap owner note

BOP families are package/library groupings within `opennt-mvdm-host`, not
separate production source components. This audit consumes the canonical host
mirror, adapters, session and broker ledgers established by rebootstrap.

## Purpose

This candidate is admitted only after the selected dependency-driven owner
packages in preceding queue candidates have their declared
code/ABI-complete or source-proven unavailable disposition. It is a closure
audit and integration task, not another implementation family.

## Required inputs

- The authoritative full BOP inventory and one package-level source/ABI/failure
  ledger from each preceding task.
- The bound route and provider disposition for every retained identity.
- Complete declared-package regressions, including explicit unavailable/deferred outcomes.
- Declared native integration profiles and the resulting trace evidence.
- The completed post-code-complete dependency/lifecycle ledger: its bounded
  T236 child record, later pipe/Redirector extensions, WOW exclusion and every
  subsequently admitted cross-owner closure must reconcile as one ownership
  chain rather than count as independent `cmdExec32` implementations.

## Required outcome

The task must reconcile catalogue cardinality, selector/service ownership,
provider route, compatibility disposition and whole-package regression for
the complete declared BOP population.  It must then run the approved
cross-family integration matrix and classify each observed gap by original
owner.  A gap becomes a later owner-package repair only through a new admitted
T; neither a trace hit nor this audit authorizes a leaf handler patch.

## Non-goals

This task does not reopen an already closed package merely because a trace
reaches a service.  It does not claim that historical optional host
compositions or broad guest execution exist.
