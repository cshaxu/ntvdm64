# S23 P71 host reset lifecycle review

[Exact source objects and dispositions](s23-host-reset-points.json).
Reference: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
Source/XPSP1/NT/base/mvdm/softpc.new/host/src/nt_reset.c.

## Whole-file conclusion

Nonerror10points/16lines becomes2/4, net-8/-12. Raw22/162 becomes22/250:
restoring the original physical space occupied by twelve excluded branches
changes raw alignment, not selected behavior. All twelve original conditions
and error replacements remain. Numeric line mappings are repairable metadata,
not evidence for preserving a source adaptation.

Restore the original cleanup body without HostApplicationActive: remove its
storage, startup assignment and close guard/reset. The old T483 retention
argument mixed the bounded execution fixture with the production lifecycle.
The fixture adapter is linked only into softpc-fixture-bindings and its close
function is supplied by test seams; it cannot establish a product requirement.

Production mvdm_standalone_worker binds the termination callback, prepares the
original host, and enters CPU execution. Normal termination enters original
terminate -> host_applClose -> host_terminate -> native process exit. The
independent sim32 allocation-failure and private WOW unavailable exits call
B's mvdm_softpc_terminate_current_session, close the host and longjmp to outer
cleanup; they do not execute a second host_applClose tail. Original Console
close calls host_applClose then exits. The original host_main preparation path
enters host_applInit before device/memory startup; merely exposing a callback
registration before initialization does not prove a production pre-start call.

InitSound(FALSE) can enter ICA in session0; this proves cleanup has initialization
requirements, not that a second local mirror boolean is necessary. Its old
commentary is not sufficient evidence to retain the state. No alternate guard
has been moved into compat. The B termination comment is corrected to describe
the actual single-cleanup longjmp route, not promise mirror idempotence.

## Necessary residual

Keep the existing ntvdm_worker_lifecycle_authorize_exit declaration and call.
Original Console cleanup can bypass terminate's authorization call. The
modern process must obtain the service-granted cleanup right and retire VM
producers/frontends before original resources are destroyed. The actual
provider is B's mvdm_softpc_worker_exit.c, using mvdm_softpc_wait_for_exit and
the registered product-control callback; C acquires no direct outer dependency.
Deleting the call would allow direct Console cleanup to destroy resources
before that cross-thread ownership protocol has completed. One call/declaration
is retained; no new queue, state machine, wrapper or provider is introduced.
Both residual points remain pending owner decision after minimization.

## Verification status

Source review is complete; final compiled/published behavior is not yet proven.
Run cached full build, dual publication, final-package Product startup/normal
exit gates and broker retirement. Existing console-client tests cover the B
authorization contract. Failure evidence must be retained and any newly exposed
production path investigated before delivery. No original guest changes.

Local reviewed303/429; delivered302. Initial5996/7321 reviewed,1325unreviewed.
Pending829,approved0. Local non-guest1340,byte797,nonerror-identical998,
different342,3115points/41125lines (deleted33211/added7914).
Cumulative reduction5180points/5954lines. LastFull300,next310.

## Final delivery

[Receipt](s23-p71-result.json): cached build0, dual26 hashes, Product8/8,
broker retirement and console-client authorization passed on the final code.
Source3086 hashes reconcile; original guest1746 exact. No original cleanup
state was reintroduced and no replacement guard was moved into compat.
Reviewed/delivered303/429;5996/7321 initial points reviewed; pending829.
Batch-8points/-12lines; cumulative-5180/-5954.
Global1340/797/998/342,3115points/41125lines,deleted33211/added7914.
