# Proposal: OpenNT XMS Owner-Package Completion

> Archived planning record (2026-12-03): Historical planning; not currently queued or active.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## Supersession

This retained supporting record describes the pre-rebootstrap component model
and queue. It is not an active queue candidate. Its historical component names
and candidate number do not govern the current source layout; see the
[rebootstrap program roadmap](m0-td-retired-proposal-opennt-mvdm-package-mirror-rebootstrap-001.md)
and its five queued candidates for the successor admission order.

## Purpose

The XMS mirror is code-complete except `52:09`; recover its remaining original
keyboard/INT 15 coordination for the declared profile.  The already-closed
A20, allocation/move/lock and empty-UMB failure contracts are not reopened.

## Queue relationship

This was supporting owner guidance for a former queue candidate, **PC keyboard, IVT
and INT 15h compatibility recovery**.  Its admission freezes `52:09` and the
corresponding keyboard/INT15 dependency rows; it does not reopen the other 11
locally closed XMS endpoints.
## Boundary

Bochs owns CPU/memory/A20 machine mechanics through `bx-core` and
`bx-mantle`; OpenNT XMS owns XMS policy and contracts.  The adapter may not
become an allocator, A20 controller or BIOS substitute.

## Admission Plan

1. **S1 — audit:** map every `52:xx` endpoint and its A20/UMB/INT 15
   prerequisites to original source, native owner, ABI and failure rule.
2. **S2 — code complete:** connect the complete XMS provider to admitted
   native mechanics, retaining profile-specific unavailable behavior only
   where source and capability evidence require it.
3. **S3 — verification:** run allocation/move/lock/A20/UMB and failure
   regressions, followed by one bounded source-built integration run.

## Exit Rule

No XMS service is declared successful merely because a memory buffer exists;
the original lifecycle, errors and machine-owner boundary must be covered.
