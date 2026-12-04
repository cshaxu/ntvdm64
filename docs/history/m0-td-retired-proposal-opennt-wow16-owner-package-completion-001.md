# Proposal: OpenNT WOW16 Owner-Package Completion

> Archived planning record (2026-12-03): Historical planning; not currently queued or active.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## Rebootstrap owner note

WOW16 guest source/products remain in `opennt-guest-wow16`; WOW32 and other
host-side MVDM packages remain within `opennt-mvdm-host`. Cross-process shared
or separate WOW VDM command routing uses the formal broker contract.

## Purpose

Recover a complete, declared WOW16 profile: source-built guest NE artifacts,
WOW/DPMI transition, host hooks, lifecycle and a bounded non-GUI execution
contract.  WOW16 is a target capability, not a permanent negative fixture.

## Queue relationship

This is the admission plan for queue candidate 6, **OpenNT WOW16 owner-package
recovery**.  It may be admitted only after its NE guest, COMMAND and required
DPMI dependency rows have a declared closure/disposition.
## Boundary

Guest NE loader/runtime and DPMI guest code remain OpenNT guest owners.
Historical WOWEXEC/WOW32 host composition is source evidence and must be
reused where independently composable or recovered through minimal CLI host
capability seams. Neither Bochs nor an adapter implements Win16 APIs.

## COMMAND Lifecycle Dependency

T236 owns the bounded local, non-pipe COMMAND child record used by
`54:08`/`54:0A`/`54:0B`. It deliberately excludes `VDMForWOW`, WOW command
line publication and the historical WOWEXEC/WOW32 broker. This package may
not silently reinterpret the local child record as WOW support or add WOW
policy to COMMAND. Its admission must source-map the separate
`GetWowKernelCmdLine`/shortcut and host-hook contracts, then either consume a
future explicitly versioned session capability or produce the original-shaped
unavailable outcome. No host pointer, handle or WOW callback may enter guest
state.

## Admission Plan

1. **S1 — audit:** inventory each required guest artifact and map every
   WOW32 hook, callback, thunk, loader, host dependency, layout and failure
   route for one non-GUI profile.
2. **S2 — code complete:** compose that whole profile using the recovery
   ladder; separately classify GUI, USER/GDI, printer and input capabilities.
3. **S3 — verification:** run a bounded NE/DPMI load-entry-return regression
   and one native guest integration observation.

## Exit Rule

The package cannot claim generic Win16 or GUI support; it closes only the
declared profile and its full original host/guest composition.
