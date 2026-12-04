# OpenNT MVDM package-mirror rebootstrap program

> Archived planning record (2026-12-03): Historical planning; not currently queued or active.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## Decision

Reconstruct `src/` into twenty production components while preserving the non-invasive `ntvdm.exe` direct
COM/EXE/BAT/PIF launch contract. Recovery is package-led, not trace-led:
original source, same-shaped adapter, registered private overlay, then a
last-resort authored exception.

The quarantined existing project tree is an important audited recovery source,
not discarded work: existing `app`, `session`, `bochs-core` and `adapter-*`
files must be considered before authoring a replacement and may be copied into
their new owner roots or used as implementation references after a per-file
provenance, owner, dependency and architecture review. This is a reuse order,
not permission to retain `src.old/` as an input.
`src.old/` itself remains outside all formal source/build/link/runtime inputs.

## Recovery precedence

Before an implementation subtask authors or imports a production file, it
applies this fixed order:

1. audit a same-owner candidate in the existing `app`, `session`,
   `bochs-core` or `adapter-*` component trees and reuse/copy it when its
   provenance, dependency direction and architecture contract comply;
2. for an OpenNT or Bochs mirror, import the selected upstream original only
   when no compliant project-owned candidate can supply the project-owned
   composition around it;
3. author a new implementation only after both earlier choices are recorded
   as unsuitable.

This preference saves recovery work without turning `src.old/` into a live
input.  The per-file disposition records the candidate examined, the selected
destination and the reason a candidate was reused, split, or rejected.

## Final expected-integration disposition

The T276 audit is an end-state planning audit, not a report of what happens to
be enabled in the current worktree. Each of the 1,689 selected MVDM paths has
one final expected-integration disposition in the authoritative tracker:
`direct`, `binding-only`, `adapter-backed`, `overlay-required`,
`not-host-runtime`, `guest-only`, `firmware-only`, `tool-only` or
`unresolved`. `unresolved` is an explicit audited deficit; it is never used to
mean merely “currently disabled.” The package-level source/build/interface
records remain evidence for that decision.

For every final host-linked conclusion, the tracker additionally records the
original file, final owner/link boundary, whether the mirror needs no change,
only a binding change, or a private overlay, any named same-shaped adapter, and
the x86/x64 mapping consequence. A package cannot be called dispositioned
until every selected path has one such conclusion. The classification and its
required evidence are defined in the [final disposition taxonomy](../etc/evidence/historical-audits/documentation-archive/20260910/strict-topology/etc/operations/m0-t276-final-integration-disposition-taxonomy-001.md.txt).

The current profile binds one active imported MVDM host context to each
`ntvdm.exe` process and permits multiple processes. DOS child programs,
COMMAND re-entry and WOW16 tasks are intra-session lifecycles. Project-owned
session/adapter contracts are multi-instance-safe; imported MVDM globals are
not rewritten for in-process multiple sessions until a package-wide
reentrancy audit proves the required state split.

A formal `broker` component recovers required cross-process registration,
identity, command queue, notification, lease and cleanup contracts through
public IPC. It does not recreate CSRSS/BaseSrv internals or transport local
machine/resource identities.

Both x86 and x64 hosts present imported MVDM code with a session-owned 32-bit
compatibility object space. One mapping-manager implementation has separate
`guest_memory`, `host_resource` and `completion_callback` instances per
session. Opaque native x86/x64 resources receive surrogate32 identities on
both host architectures; numeric data retains original semantics.

## Production roots

```text
src/
  bochs-core/
  opennt-mvdm-host/
  opennt-mvdm-support/
  opennt-mvdm-tools/
  opennt-mvdm-firmware/
  opennt-platform-abi/
  opennt-guest-dos/
  opennt-guest-wow16/
  adapter-bochs/
  adapter-bop/
  adapter-softpc/
  adapter-win32/
  adapter-vdm-monitor/
  adapter-redir/
  adapter-wow/
  adapter-vdd/
  adapter-debugger/
  session/
  broker/
  app/
```

## Canonical source union

The host and machine source baselines are:

- `O:\repos.external\OpenNT\base\mvdm`;
- `O:\repos.external\OpenNT-4.5\nt\private\mvdm`;
- `O:\repos.external\bochs-2.6-compat\bochs-2.6`.

Non-guest OpenNT MVDM inputs form one canonical package-scope union. Each target-relative
path has one selected file. Identical inputs retain dual provenance;
one-sided inputs are included; conflicts are resolved at complete owning
package scope using source, build, resource and artifact lineage. The rejected
variant remains external evidence, not a second product path.

Owner mapping:

- `opennt-mvdm-host`: selected MVDM host-runtime provider packages, including
  DEM, COMMAND, XMS, DPMI32, VDMREDIR, WOW32, VDD/debugger, `softpc.new` and
  SIM/monitor packages;
- `opennt-mvdm-support`: original shared MVDM build/header carriers and
  support libraries: `dirs`, `makefil0`, `inc`, `oemuni` and `suballoc`;
- `opennt-mvdm-tools`: original standalone utility products/resources under
  `vdmutils`, including `forcedos`, `graftabl`, `pifedit` and `win`; these may
  be independently built but never link into the main runtime;
- `opennt-mvdm-firmware`: original machine firmware/input packages under
  `softpc.new/base/bios`, `softpc.new/bios`, `softpc.new/roms` and
  `softpc.new/data`; retained as immutable selected inputs, not host runtime
  code or a second machine implementation;
- `opennt-platform-abi`: exact required declarations outside MVDM;
- `opennt-guest-dos`: the already-established repository-local DOS/V86 and guest
  DPMI mirror, recovered directly from the existing guest mirror without a
  second external-tree import;
- `opennt-guest-wow16`: the already-established repository-local WOW16 mirror,
  recovered by the same direct route without a second external-tree import;
- `tools/opennt`: historical build tools; never a runtime component.

The guest roots recover the complete existing guest mirror's source, resources,
build descriptions, tools inputs, intermediates and products directly from the
repository-local guest tree. Their provenance/hash inventory is preserved and
audited, but they are not copied again from OpenNT/OpenNT-4.5 merely to
recreate an already-complete mirror. Their objects/libraries never enter the
host graph. The existing
`build/output/dos` and `build/output/wow16` binary trees remain in place as
prior build outputs/evidence; they are not moved into production roots. App
loads manifest-selected immutable products through `adapter-bochs`.

The DOS and WOW16 recovery path is deliberately repository-local: the existing
guest inventories are copied directly into their matching guest roots as the
complete carried guest inputs.  The external OpenNT trees remain provenance
evidence and are not revisited merely to make a second guest mirror.  Likewise
`build/output/dos` and `build/output/wow16` are retained in situ; neither is a
candidate for relocation, reimport, host linkage, or a substitute source root.

## Adapter and session contracts

- `adapter-bochs` is the sole production caller of `bochs-core`.
- `adapter-bop` is selector-blind copied-frame transport.
- `adapter-softpc` preserves reached SoftPC/CCPU/SAS calls and uses only typed
  `adapter-bochs` mechanics.
- `adapter-win32` preserves unavailable historical Win32/NTDLL calls using
  public Win32 APIs.
- `adapter-vdm-monitor` declares and dispositions the complete same-shaped
  `NtVdmControl`/`VDM_TIB`/V86-event/handler family from the start.
- `adapter-redir`, `adapter-wow`, `adapter-vdd` and `adapter-debugger` own
  the respectively named historical product-interface families. They are
  established before importing a source unit that reaches a missing interface;
  no mirror function is rewritten merely to bypass that boundary.
- `session` owns per-instance mappings/resources/events and thread-bound
  monitor context; no hidden singleton is allowed.
- `broker` owns only cross-process coordination through versioned copied IPC.

The mapping manager allocates candidates monotonically from zero, skips
source-proven ABI sentinels, keeps bidirectional lookup and stale tombstones,
and does not reuse IDs during a session. Guest-memory pointers require checked
synchronous leases. HANDLE/pointer-bearing structures are translated to
native x86/x64 layouts inside the owning adapter.

## `src.old/` policy

`src.old/` is comparison/reference evidence and never a formal
source/build/link/runtime input. Audited project-owned app, session,
broker-independent mechanics, Bochs foundation and adapter code may be copied
from it into their new roots only by explicit per-file disposition. OpenNT and
Bochs mirror identity still comes from their pinned upstream baselines.
Existing mapping-manager code is evidence that may be reintroduced only after
its owner, width model and original caller contract pass review.

## Candidate task sequence

The neutral runtime, Bochs foundation, canonical source supply and historical
adapter-boundary inventory are closed program prerequisites. The next candidate
is the [MVDM package dependency and interface-closure tracker](m0-td-retired-proposal-mvdm-package-interface-closure-tracker-001.md).
It must close before an original host provider or adapter ABI is enabled.

Thereafter the queue admits complete owner packages in the dependency order
defined by the [MVDM recovery-wave plan](../etc/evidence/historical-audits/documentation-archive/20260910/strict-topology/etc/operations/mvdm-package-recovery-wave-plan-001.md.txt):
low-dependency support; host control/DEM; COMMAND; XMS; monitor; DPMI;
Redirector/brokered COMMAND; WOW; VDD/debugger; then product composition.

Each candidate receives its numeric T identifier only when admitted. A later
candidate cannot silently pull an earlier candidate's unfinished work into its
scope. This structure imports original source first and grows an adapter only
for a pre-recorded missing interface; it does not split work by component name
or by trace hit.

## Exit criteria

- `src/` contains exactly the twenty declared roots; no transitional or
  stale component root is a production input.
- Every selected original file has path/hash/provenance and a package-scope
  OpenNT/OpenNT-4.5 disposition.
- Mirrors satisfy exact/subset/same-shaped rules and all material differences
  are registered private overlays.
- Both host architectures compile the admitted graph with MSVC `/MT`; x86 and
  x64 use the same surrogate mapping behavior.
- Mapping tests cover reserved zero/sentinels, bidirectional stability, stale
  IDs, type/instance isolation, overflow, teardown and checked memory leases.
- One app process owns one admitted MVDM session; multiple app processes can
  register independently with the broker; no local pointer/HANDLE/token crosses
  IPC.
- The monitor family has a complete operation/disposition ledger and bounded
  thread binding; unsupported kernel/CSRSS behavior is explicit.
- Guest inventories are complete, host-link exclusion is proved, and every
  loadable image is selected by manifest.
- `src.old/` is absent from every formal manifest/include/build/runtime path.

## Non-goals

The program does not complete every dormant MVDM provider, reconstruct CSRSS
or NT4 kernel VDM, prove in-process multiple imported MVDM contexts, or claim
full DOS/WOW execution continuity. It establishes the clean package mirrors,
width-safe foundations and complete interface boundaries needed for later
owner-package recovery.
