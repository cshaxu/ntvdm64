# Proposal — Win95 restart into MS-DOS investigation

## Status and owner request

The owner now admits this scope as S20 in reopened T490 and removes it from
[Queue](../states/QUEUE.md), without allocating a new T. The sole active packet
and execution obligations are in [Current](../states/CURRENT.md). This file
remains its scope reference. The earlier investigation closed with evidence,
not a repair; its implementation was transferred out of T485 on 2026-11-29.
[Historical closure](../history/m0-t482-closure.md) remains unchanged.

S19 subsequently verified real localized PIF creation and interactive DOS
return with DOSONLY=1 and NTVDM64.386 enabled. Its [receipt](../etc/evidence/t490-s19/return-dos-result.json)
does not prove the other three combinations or Windows re-entry. The old
provider failures below are historical observations to reconcile with the
current coherent LFN trio, not current failures to assume or recreate.

## Objective

Reproduce the selected shutdown option on an appropriately isolated Win95
installation and determine its expected and observed behavior. Trace the
guest shutdown and restart request through the original Windows and OpenNT
paths and the project's host, frontend and lifecycle boundaries. Attribute
the failure to the actual responsible component, implement the minimum justified
repair and verify both retained acceptance obligations.

Distinguish returning to an existing DOS environment, starting another DOS
session, restarting the guest, and exiting the host process. Record which
behavior the original guest requests and which behavior the project can
provide; do not assume they are interchangeable.

## Boundaries and evidence

- Preserve original guest binaries and media; do not modify or rebuild them.
- Use existing launch and diagnostic facilities and isolated test copies.
- Record the exact option, configuration, observable result, control paths,
  component ownership and any unverified lifecycle or input/output boundary.
- Compare a normal Windows shutdown and a normal DOS return where applicable.
- Provide a minimal, evidence-backed solution and its compatibility tradeoffs
  if a project-owned gap is found; this candidate does not presume a root cause
  or authorize a guest workaround.
- Retain the active multitask task and all existing queued candidates.

## Retained implementation and acceptance obligations

This candidate inherits the unresolved work removed from T485. See
[closure](../history/m0-t482-closure.md),
[actual evidence](../etc/evidence/m0-t482-dos-restart-investigation.md) and
[bounded design](../etc/operations/m0-t482-win95-dos-restart-plan.md).

Carry both obligations without dropping either:

1. Trace and supply the filesystem capability required by the real Win95 Shell
   to create/open its localized Exit-to-DOS PIF. The earlier guest volume reported
   maximum component 12, flags 0; long paths fail before DEM CreateFileOem,
   short-name controls succeed. A host-precreated long-name PIF is insufficient.
2. Trace and repair the downstream transition independently. A short-name test
   PIF reaches QUERYENDSESSION/ENDSESSION but does not prove usable DOS return,
   with both companions on, NTVDM64 off or both off. The exact downstream cause
   remains unknown; neither timeout nor a single CPU address proves deadlock.

Evaluate XP guest/host changes against the actual Win95 provider contract;
XP-era LFN support alone is not evidence that Win95 IFS is connected. Preserve
original guest binaries, error semantics, NTSRV lifecycle authority and one
justified implementation. No Shell resource patch, filename special case,
false LFN advertising, forced worker exit or synthetic successful return.

Acceptance must use the real Explorer menu as well as diagnostic controls:
localized/ASCII long-name access, normal shutdown control, real DOS prompt and
command/input interaction, intended Windows return/restart, actual process
cleanup and applicable DOS/WOW/Win3.x regressions. Bind receipts to exact guest,
package and driver settings. Keep code 1's existing approved boundary separate.
Do not reuse predecessor diagnostic job exit 0 as runtime success; those jobs
only prove owned cleanup, except separately identified normal-shutdown controls.
