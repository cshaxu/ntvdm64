# MVDM-host `i386` conditional semantic audit

> Archived planning record (2026-12-03): Historical planning; not currently queued or active.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## Candidate package

**MVDM-host `i386` conditional semantic audit and capability recovery plan.**
This is the first candidate after the active packet closes. It receives a
numeric T identifier only when it is admitted into `STATUS.md`.

## Problem

OpenNT MVDM uses `i386` preprocessor conditionals for more than host-CPU
syntax. `i386` means the historical 32-bit x86 compilation target; it is not
evidence that either modern host build has NT4 V86 or MONITOR capability.
The product default is that **neither** x86 nor x64 defines `i386`; a source
unit may receive the macro only as a separately registered, compiler-syntax
exception. Depending on the original package, a
conditional can encode direct 32-bit pointer identity, VDM linear-address
remapping, descriptor handling, monitor callback behavior, CCPU/V86
selection, or an optional WOW/VDD/debug product path. Modern x86 and x64
builds must not discard either branch merely because neither reproduces the
original NT4 VDM product shell unchanged.

## Decision

Every `#if defined(i386)`, `#ifdef i386`, `#ifndef i386`, and equivalent
negated form in selected `mvdm-host` receives one ledger row before a later
owner package relies on it. The ledger must state the original branch intent
and the product's unified selection. `#ifndef i386` is neither automatically
an x64 branch nor automatically removable: the audit must establish whether it
is historical MIPS/RISC material, a compiler-syntax distinction, or actual
machine behavior.

When a conditional selects an unsupported historical platform (for example,
an original MIPS-only arm) and both supported products use one x86-guest
contract, the preferred recovery is an original-source true subset: delete
the conditional and unsupported arm, retain the single x86-guest arm, place a
`DIVERGENCE:` comment at the edit, and register it in the mirror README.
Do not retain a preprocessor split merely because the historical source used
one. `i386` may be defined only for a narrowly scoped compilation-syntax
exception that cannot be recovered otherwise; the exception must state why
the x86 and x64 source paths cannot be unified. All product capability
decisions use a named owner and capability; no conditional may imply the
presence or absence of V86, MONITOR, guest remapping, or device semantics by
itself.

The preferred recovery result is one architecture-neutral implementation of
the original observable contract.  The audit must therefore first attempt to
identify a shared x86/x64 path—just as `__debugbreak()` replaced two spellings
of the same `int 3` contract—rather than preserve an historical `i386` split
by default.  A retained architecture conditional is allowed only for a real
calling-convention, object-layout, compiler-syntax, or irreducible platform
mechanism difference.  If recovery needs a new x64 binding or a shared adapter
to make the contract uniform, that registered divergence is preferred over
silently accepting divergent behavior in the original branches.

If a branch relied on native host pointer/handle identity, both x86 and x64
use the session-owned mapping-manager surrogate and the established bounded
lease rule. The x86 build never gets an identity-map shortcut. If a branch
requires guest execution, remapping, interrupt delivery, stack switching or
monitor behavior, its owner is the selected machine/monitor path; it is not
silently made unavailable by a preprocessor symbol.

## Scope and S breakdown

### S1 — physical conditional inventory

Enumerate all selected `mvdm-host` i386 conditions with exact source location,
enclosing symbol, original package, source identity and both branch bodies.
Detect nested and compound predicates. Separate compile-only syntax selection,
unsupported historical-platform material and any branch that changes
observable MVDM behavior.

### S2 — semantic and owner classification

Classify each behavioral condition as one of:

- host pointer/linear-address identity or external-page remapping;
- descriptor/LDT/DPMI capability;
- CCPU, CPU, V86 or selected-machine prerequisite;
- monitor callback, guest stack or re-entry transaction;
- public Win32 host capability;
- WOW, VDD, BDE, debugger or extension-product profile; or
- explicitly non-host-runtime historical material.

For each, record the original observable purpose, the selected x86 behavior,
the selected x64 behavior, source-recovery rung, capability owner and test
obligation. Pointer-bearing forms explicitly identify the relevant session
mapping-manager instance and the no-raw-alias rule.

The ledger also records whether the final recovery is `unified`,
`subset-remove-unsupported-platform`, `architecture-specific-required`, or
`unresolved`. A `subset-remove-unsupported-platform` row identifies the
retained original arm and requires a mirror `DIVERGENCE:`/README entry. An
`architecture-specific-required` row names the exact irreducible compiler or
platform reason and the mirror/adapter divergence registration; host bitness
or the absence of `i386` is never such a reason by itself.

### S3 — recovery and queue integration

Specify the smallest same-shaped source, adapter, overlay or unavailable path
for every ledger row. Update the immediate owner-package proposal for rows
that need recovery. For an audited unsupported historical-platform arm, the
later owner package may make the registered true-subset edit; otherwise retain
historical source unmodified.

### S4 — audit closure

Review the complete ledger for unclassified branches, branch asymmetry and
x86-only identity shortcuts. Run documentation governance and `git diff
--check`; no host build, BOP implementation or machine behavior change is
part of this candidate.

## Non-goals

- No preprocessor bulk replacement. Branch removal is permitted only after
  this audit proves it is unsupported historical-platform material and the
  later owner package registers a true-subset divergence.
- No source, adapter, overlay, BOP, device, monitor or selected-backend
  implementation change.
- No reintroduction of kernel VDM, CSRSS, a raw host pointer ABI, or
  `src.old` input.
- No claim that an inactive historical product branch is unsupported until its
  owner/disposition is recorded.

## Exit criteria

The ledger classifies every selected `i386` conditional and its exact branch
meaning. Every behavioral condition has a named owner, a product-wide default
without `i386`, and a `unified`/`subset-remove-unsupported-platform`/
`architecture-specific-required` recovery decision; every pointer/handle
identity case names the required session mapping-manager path; and all later
affected package proposals have a precise dependency note. The worktree
contains only governance/evidence records.
