# T490 S1 admission — directory-backed drive integration

Owner revision after read-only review: S1 first imports the existing directory
mapping implementation and its unit/integration tests from a4d536fe2. The
installation baseline described below becomes subsequent T490 work. This is
not acceptance of the independent FAT experiment or uncommitted Setup work.

The reviewed feature is merged without rewriting its production behavior.
Main CURRENT and both documentation indexes must be reconciled; independent
T486/T488 identifiers remain historical provenance, not active main packets.
The retained [mapping scope](../../../history/m0-t486-private-drive-scope.md)
describes the configuration and supported behavior.

S1 delivery requires cached full build, publication of the final 13-component
package to assets/release and O:/WINNT/SYSTEM32, relevant native and actual
guest mapping checks, Full, commit and push. No old independent Full is counted
as merged-package acceptance. Follow the current no-repeat-Full rule on retries.
Source and binary original guests remain unchanged. See [integration](integration.md).

## Original admission and subsequent installation scope

Owner2026-12-03 closes T489 and admits the next queued package. The next
candidate is Windows95 Setup installation, not the already accepted Win95
launcher or WOW performance work. Ordinary Mode; S1 starts with an inventory
and baseline investigation, not unverified product changes.

## Objective and finite first stage

Identify approved local Windows95 installation media, its version and hashes,
the existing setup/launch operations and released asset consumers. Establish
the original Setup lifecycle on an owned media copy and isolated target using
the current product package. Record actual prerequisites/failures, text and
graphics transitions, storage, mouse and restart handoffs. Baseline progress
at admission is0 identified media sets and0 Setup runs; no installation claim.

Reuse tools/win31-setup patterns, tools/win95-launch and existing released
utilities where their contracts apply. Preparing an existing Windows directory
does not count as running Setup. Preserve original media and existing installs.
No guest binary modification/rebuild or additional patch exception is implied
by admission. Any concrete unsupported version or required new adaptation
must be explained before implementation under source and mirror rules.

The subsequent package design must provide CMD entrypoints, recoverable
APPLY/UNAPPLY, asset-only materials, explicit source/destination selection,
integration with the existing installed launcher and truthful failures.
End-to-end installation, desktop interaction and restart acceptance remain
later work; do not substitute a preinstalled image or script-only tests.

## Verification and reporting

S1 reports identified inputs, provider/reuse inventory, actual original Setup
results, failure attribution and the smallest implementation plan. Use existing
isolated runners and explicit process ownership. No Full for read-only evidence
or test-only changes; apply the current production delivery cadence if later
authorized product work is necessary. The admitted proposal preserves full
package scope; CURRENT alone owns active progress and successor admission.
