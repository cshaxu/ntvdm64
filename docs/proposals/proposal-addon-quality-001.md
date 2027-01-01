# Add-on driver quality, architecture and source/test ownership review

This [queue](../states/QUEUE.md) candidate includes the
[former ownership proposal](../history/m0-t516-addon-symmetry-merged.md).
Only [Current](../states/CURRENT.md) admits work. Inventory the complete
add-on tree once, review ownership alongside each surviving driver in
the order below, then reconcile all remaining paths and registrations.
Positions below are local planning ordinals.

| Order | Component | Production contract |
| --- | --- | --- |
| 1 | W9XLFN.386 | Guest long names, code pages and DOS callbacks |
| 2 | W9XLFN.DLL | Unicode paths, mapped roots and guest contract |
| 3 | W9XTIMER.386 | Guest timer delivery and VM lifetime |
| 4 | W9XTIMER.DLL | Host timing, cancellation and guest contract |
| 5 | VDMBOOT.COM | BIOS and DOS takeover boundary |
| 6 | VDMFAT.DLL | Sector ownership, redirects and persistence |

## Handoff

At admission reconcile this historical inventory with the [directory boot plan](../etc/operations/t518-directory-boot.md).
Verify retirement evidence for removed rows. Review surviving components
and remaining consumers without reviving deleted drivers.

Review the two LFN images, two timer images and the boot pair.
Keep the shared enhanced-mode drivers with T513. See the
[retirement record](../etc/evidence/t521-s1.md) for former candidates.

## Directory, filename and symbol ownership

Refresh the [T516 inventory](../etc/evidence/t516-s1.md) against the
admitted tree. Pair src/addon and test/addon by driver, utility and shared
role, including components outside the behavior review. Include assembly,
packaging, installers, guest witnesses, external integration fixtures,
build targets, scripts, manifests and selectors. Keep licenses and test
metadata with their owners. Apply the [host review](../history/m0-t516-closure.md)
SoftPC reference and frozen-tree exclusions. Preserve original media,
8.3 names, loader contracts, exports, ABIs and behavior.

Record old and new paths and symbols with their consumers. Move providers
and consumers together. Extend the component symmetry gate and its positive
and negative tests to cover add-on ownership, private imports, case collisions,
registrations and exact justified exceptions. Retire duplicate paths and
stale registrations. Reconcile the full inventory against the delivered
host work. Report production and test deltas separately. Preserve test
identities, assertions and deadlines. Apply the [delivery rules](../rules/EXECUTION.md)
for changed layers, verify publication, commit, push and confirm remote sync.

## Review and acceptance

Use the [add-on inventory](../../src/addon/README.md), release manifest,
[dependency audit](../etc/evidence/t513-s1.md) and latest accepted tree.
Trace callers, providers, production build and link inputs, state ownership,
repeated work, teardown and installed consumers. Review shared includes
with consumers. Reconcile each SYS/386 or guest/host pair on its second
review and consolidate outstanding interfaces at the end. Installation
utilities, guest source, templates and build tools have no separate slots.

Apply all seven quality rules, the guest 386 ceiling and add-on boundary.
Record keep, remove or repair decisions, uncertainties and scoped tests.
For approved changes report component and whole-project costs, C1/C2
deltas, measured performance and scoped verification and publication.
Review alone does not authorize protected changes.
