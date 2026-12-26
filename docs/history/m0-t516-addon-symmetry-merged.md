# Addon directory, filename and symbol ownership

The owner merged former queue item 3 into item 1. The
[combined proposal](../proposals/proposal-addon-quality-001.md#directory-filename-and-symbol-ownership)
retains the full scope. The merger records no implementation or acceptance.

## Original proposal

Queued independently after the [host work](m0-t516-closure.md).
The [driver quality review](../proposals/proposal-addon-quality-001.md) addresses
architecture and behavior. This candidate governs naming, placement,
dependencies and registration across the complete addon tree. Reconcile
earlier driver changes at admission without repeating completed work.

## Scope

Refresh the [inventory](../etc/evidence/t516-s1.md) against the admitted
tree. Pair src/addon and test/addon by driver, utility and shared role.
Include assembly, packaging, installers, guest witnesses, integration
fixtures outside test/addon, build targets, scripts, manifests and selectors.
Keep licenses and test metadata with their owners. Apply the same SoftPC
reference and frozen-tree exclusions as the host work. Preserve original
media, 8.3 names, loader contracts, exports, ABIs and behavior.

## Acceptance

Record old and new paths and symbols with their consumers. Move providers
and consumers together. Extend the existing component symmetry gate and
its positive and negative tests to cover addon ownership, private imports,
case collisions, registrations and exact justified exceptions. Retire
duplicate paths and stale registrations. Reconcile the complete inventory
against the delivered host work and report production and test deltas.
Preserve test identities, assertions and deadlines. Apply the
[delivery rules](../rules/EXECUTION.md) for the actual changed layers,
verify publication, commit, push and confirm remote synchronization.
