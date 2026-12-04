# Proposal: Native Console mouse-delivery policy

> Archived planning record (2026-12-03): Historical planning; not currently queued or active.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## Withdrawal

Withdraw this proposal.  It inserted a non-OpenNT guest-input policy and its
readiness evidence conflated a stage that P8 did not emit with a real source
transition.

## Evidence and source-first audit

The direct original source owner is `softpc.new/host/src/nt_event.c`, which
enqueues movement, press and release.  The original guest mouse entry
`softpc.new/base/keymouse/mouse_io.c::mouse_io_interrupt` exits stream I/O
before servicing INT 33h.  The correct recovery boundary is therefore the
original host Console transition, not the guest event queue.

## Scope and acceptance

The P10 gate and its `MVDM-HOST-DIV-265` record are removed.  Follow-on work is
tracked by [Native Console OpenNT mouse-contract recovery](m0-td-retired-proposal-native-console-opennt-mouse-contract-recovery-001.md).
