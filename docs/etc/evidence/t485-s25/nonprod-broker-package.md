# S25 broker package tests and detached fixture retirement

## Broker isolation tests

The two broker isolation runners confused the 11 RPC identity participants
in `src/common/base_srv/scope.c` with the release manifest. Both rejected the
current 13-file package before starting a process. The release manifest
parser accepts its supported 10–13 component layouts, including the current
VCDEX and VJOY members. The synthetic broker identity fixture still tests the
11 participants actually checked by the broker.

| File | Contract and current dependency |
| --- | --- |
| `test/integration/observation/isolated_package_cleanup.ps1` | Uses the existing native `ntvdm-package-id --manifest` parser for supported component sets, relative paths and common GUID. It also checks every image hash and compares the manifest GUID to the embedded NTSRV identity. The existing partial snapshot helper keeps its behavior. |
| `test/broker/verify-package-fresh-stage.ps1` | Creates two fresh package IDs independently. Reuses physical staging with `-BindTestIdentity` to bind the fixture probe without editing a published file. |
| `test/broker/verify-package-identity.ps1` | Keeps the selected synthetic identity participants, distinct endpoints, mixed-file rejection and missing-resource rejection. The source comment distinguishes broker scope from the release manifest. |
| `test/broker/verify-package-isolation.ps1` | Reuses the manifest and embedded identity check. Tests two live NTSRV instances, expected same-identity guard rejection, B reconnecting after A is stopped, and no fallthrough from A to B. |
| `test/broker/verify-package-session-isolation.ps1` | Reuses the same validation and establishes independent sessions using the staged original XP COMMAND in the DOS case. Observed actual exit status is required. |

### Validation

The MSVC x86 package-identity and package-rpc-client fixtures rebuilt from
the current worker graph. The first direct build lacked the toolchain LIB
environment and failed before producing test executables. The retry with the
x86 developer environment succeeded. Both attempts remain in
`build/t485-s25/p26/broker-package-build*.log`.

The preflight accepted the final 13-member package
`3EB061B7-4CA4-4963-B556-8DAB13941155` and a byte-for-byte copy. It rejected a
missing mandatory row, altered digest, mixed manifest GUIDs, and a single
coherent manifest GUID that did not match the embedded broker identity.

The broker fixture ran with output `build/t485-s25/p26/broker-scope.log` and
passed distinct endpoints, mixed identity and missing identity resource.
The fresh-stage test passed with output
`build/t485-s25/p26/broker-fresh.log` and per-child evidence under
`build/t485-s25/p26/broker-fresh`. Separate stages had IDs
`138ebe77-64de-4d47-8cfd-e0491d477c19` and
`eff0663d-5892-4209-bdbd-feeb0c1c0860`. Both RPC clients connected and both
original DOS `COMMAND.COM /c exit` sessions reported actual exit 0. A could
not reconnect after its own service stopped (expected 1722), and B continued
and reconnected successfully. Both owned O:/tmp stage paths were removed.
The optional native session variant was not rerun in this focused test.

## Detached legacy fixture retirement

No current CMake target, script, workflow or product consumer references these
five fixtures under `test/integration/fixtures`. Each depends on removed
private headers or service shapes. Test coverage that remains relevant belongs
to the current providers and probes below.

| Retired fixture | Former assertion and disposition |
| --- | --- |
| `t232-s1-host-handle-manager-fixture.c` | Synthetic token allocation, duplicate/borrowed identity, release and reset through the removed host-handle manager. The actual XP DEM and native NT I/O owners use native file handles. Directory cleanup and real DOS D33 verify relevant file-handle ownership without resurrecting a token scheme. |
| `t245_s14_command_bootstrap_observation_fixture.c` | Old observation ABI triggers on a fixed NT4 CS:IP. XP guest-media identity and the actual COMMAND startup gates verify the effective bootstrap behavior. The old diagnostic address is build-specific. |
| `t245_s17_command_current_dir_observation_fixture.c` | Old BOP 54:04 snapshot ABI captured a machine-specific path. Current `ntvdm-command-directory-test` checks live DOS CDS address resolution and ownership through thread and session teardown. |
| `t245_s18_dem_open_observation_fixture.c` | Old BOP 50:12 snapshot ABI asserted mock path and register publication counters. Current COMMAND verifier records that the observer has left the product graph. Real D33, FCB and guest LFN tests own file open/create/search evidence. |
| `t258-s1-guest-pointer-manager-fixture.c` | Last reference to the removed T232 manager in another fixture and requires the removed guest-pointer manager. Existing `guest_memory_lease_boundary_test` and session guest-memory tests cover production bounds, lease lifetime and release. The synthetic combined session-data/handle token scheme has no current consumer. |

No production source, original guest, release package or architecture changed.
