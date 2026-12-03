# S26 ninth and tenth files: srvvdm.c and srvvdm.h

Source review complete; P3 final build/publication/Full verification pending.
srvvdm.c changes13points/87lines to6points/78lines. srvvdm.h remains2/4.
Together with basesrv.h, P3 removes7points/10lines, all line-extent,
comment or redundant-include cleanup. No runtime algorithm changed.

## Ordered dispositions

- X07351: original UserNotifyProcessCreate storage has two guarded original
  call sites. No other product definition exists. Origin is srvtask.c:23;
  importing an additional task-server source closure for this one zero cell
  does not restore this standalone service's ownership. Retain2lines pending.
- X07352: x86 ResolveDesktopForWOW is resolved from host USER32. Both product
  and original lifecycle test call the real API; NTAPI is its stack contract.
  Default cdecl is not equivalent. Retain2lines pending, no wrapper added.
- X07353/54/55: restored excluded-arm extents, removed redundant #line anchors.
- X07356/57: consume the existing pending native-completion bit when the queue
  is empty and RETURN_ON_NO_COMMAND is requested. The original no-command
  path resets the wait event; if native completion arrives before that Get,
  only its event would be lost. The existing fixture fixes both orderings
  without sleeps (base_service_reservation_test.c --reenter-before-return and
  --reenter-after-return), plus nested, queued-command and startup orderings.
  Keep the4line condition and2line consume adaptation pending; no new state.
- X07358/59: restored excluded-arm extents and removed line anchors.
- X07360: sets that same pending bit under the original critical section when
  reentrancy decrements; its paired consumers above preserve notification
  across the subsequent event reset. Retain2lines pending.
- X07361/62: restored DEVL excluded-arm extents, removed redundant anchors.
- X07363: remove two divergence comments, retain66lines of real boundaries.
  BaseSrvDOSWorkerWaitPending queries the original event under the original
  lock. base_service.c:355 distinguishes a worker that reached command wait
  from a merely READY record; record state alone is insufficient.
  BaseProcessProvider exposes original CSR record/message layout to B's
  existing registry and capture validator. Moving these layout reads into B
  recreates the prohibited direct dependency; callbacks retain C ownership.
  BaseSrvFindSharedWowBySequence uses the authenticated sequence already
  written by original UpdateVDMSequenceNumber. NTSRV management/cleanup uses
  this original list under existing synchronization, not a duplicated map.
- X07364 (srvvdm.h): same pending-completion field and logical line anchor,
 2lines. Required by X07356/57/60; not a second state machine.
- X07365 (srvvdm.h): declaration for shared-WOW sequence lookup,2lines.
  Used by real lifecycle cleanup and management callers, not test-only.

All residuals remain owner decisions, not blanket-approved retention. Seven
restored line-anchor points await P3 delivery. Existing #error boundaries
remain; paired exclusions unresolved0. Current source review10/99files,
44/881 initial points plus2 replacement points;837initial points unreviewed.
Seven restored points already delivered and seven restored locally awaiting
P3 verification;32 residual decisions. Cumulative local reduction12points/
128lines; delivered reduction5points/118lines. Non-mvdm869points/32792lines.

## Evidence

Pinned XP source and initial diff: build/t485-s26/srvvdm/original.c and diff.txt.
Final unchanged scanner: build/t485-s26/srvvdm/measure. Actual provider and
call-chain checks include src/compat/base_process.c, ntsrv-exe base_service.c,
service_core.c and management.c. Earlier XP desktop migration evidence is
[N006](../t485-s1/n006.md), not substituted for this batch's final tests.

## Final P3 verification

[Receipt](p3-result.json): cached full build0, dual13images/26identity checks,
five early/late completion controls and original server lifecycle pass,
Full33/33 against final package. No main integration; residual decisions
remain pending. Earlier verification-pending text above records the audit stage.
