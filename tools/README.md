# Tools

Integration runs, including direct cases and retries, use the suite-desktop
fixture automatically. Desktop verification failure stops the run. All UI
stays on the isolated desktop, including visible-mode observers.

Tool source and operator scripts live here. Generated objects, listings,
logs and probes belong under repository build/. Independently compiled
add-on utilities and drivers are published once under assets/release, with
source and output identity in addon-manifest.json. Vendored original tools
are provenance-bound inputs, not project-generated release copies.

Build and test preparation must follow the
[shared execution rule](../docs/rules/EXECUTION.md#mandatory-host-delivery-entry).
Automate repeatable steps through the owning entry and its runners.
Never rely on local patches or manual staging for scriptable steps.

## Layer options for agents

Use [the execution rule](../docs/rules/EXECUTION.md#layer-selection).
All three public commands accept the same optional leading argument.
The default infers the innermost owner from Git changes including new
files. Shared or unknown changes, and a clean tree, default to all.
Check the printed scope. Use an explicit layer for an identified
dependency or a focused investigation. Never omit a changed owner.

| Option | Include this layer and every layer below it in the table |
| --- | --- |
| from-A | lib, kvm, lib-win32 |
| from-B | compat |
| from-C1 | non-mvdm |
| from-C2 | mvdm-host and template inputs |
| from-D | common |
| from-E | frontend-base and worker-base |
| from-F | final EXE and DLL owners |

For a worker-base change, standalone checks and staged delivery use
the same selector. The standalone example uses a separate evidence ID.

~~~bat
tools\build.cmd from-E
tools\test.cmd from-E small probe1
tools\delivery.cmd from-E build delivery1
tools\delivery.cmd from-E publish delivery1
tools\delivery.cmd from-E test delivery1 small
tools\delivery.cmd from-E full delivery1 "%TEMP_ROOT%\example.review" small
~~~

Choose one route. Do not repeat a checkpoint for a staged delivery.
A host build still checks the complete image link graph. Ninja reuses
current inner products and produces required missing prerequisites.
D/E/F omit addon compilation and addon unit runs. Delivery validates
the existing addon set. A through C2 retain addon coverage for shared
inputs. The all scope also covers tool and test-support units.
The layer selects L0 units only within each suite. Medium runs
L1–L4 at every layer. Large also runs L5. A standalone L1–L5 selects its entire
tier without L0. L0 owns the lib-win32 matrix. The dual-architecture
product build checks the actual library dependency graphs and NTCON map.

## Host delivery

Follow the [mandatory levels](../docs/rules/EXECUTION.md#mandatory-host-delivery-entry).
Use a fresh lowercase run ID. The runners resolve each ID from `run.txt`
across stages. Only a concurrent lock can advance the slot number.
Standalone Small and L0 use one locked `<temp-root>/current/standalone-units`
directory, released after the run. A pending delivery keeps its own slot
and rollback files. Nested Small stays in the enclosing delivery.
Successful full delivery prints receipt hashes and timings, then reclaims
its slot under lock after remote verification. Save that output. Staged
build, publication and test outputs remain pending until finalization.
Review and clean interrupted evidence before reusing its slot. An interrupted
reservation containing only a valid run marker can be reclaimed directly. Existing
`<temp-root>/delivery-ID/` runs remain addressable by ID. Use `<temp-root>` for
short integration copies. Runtime slots use a single hexadecimal digit, starting at
`<temp-root>\0`, to keep the DOS system path short.
Use `w101`, `w203`, `w30` and `w31` under `<temp-root>` for Windows 1.01,
2.03, 3.0 and 3.1 test installations. Use the unsuffixed name first.
Only a live reservation permits the next decimal suffix (e.g. `w31`,
`w311`, `w312`). Reclaim abandoned owned slots before copying. Keep
setup media, build fixtures and evidence separate from installations.
Boot [installed Windows disks](../test/README.md#installed-windows-sources)
through VDMBOOT and VDMFAT from owned copies. The guest keeps
`C:\WINDOWS` and the original hive paths.
Here `%TEMP_ROOT%` denotes the path configured in temp.ini.
Remove owned copies after the last user exits. From the repository root, first review the
release set and write a UTF-8 file under the configured temporary root, for example `"%TEMP_ROOT%\example.review"`:

```text
Fix the selected component
@release
src/example/file.c
test/example/check.c
```

Replace the examples with the approved subject and one exact relative path
per line, including evidence and changed authorities. Use forward slashes.
`@release` includes the enumerated host images, addon outputs and manifests.
Review those files too. Keep the paths unstaged. The list is data.

```bat
tools\delivery.cmd full example "%TEMP_ROOT%\example.review" large
```

This builds, publishes, tests, commits and pushes. Large is the default.
For staged review, use this sequence instead, with a new ID:

```bat
tools\delivery.cmd build review1
tools\delivery.cmd publish review1
tools\delivery.cmd test review1 large
tools\delivery.cmd full review1 "%TEMP_ROOT%\example.review" large
```

The last command checks completed phases and resumes. Use the same level
for test and full. Keep release inputs frozen. Review results and finish documentation
before finalizing a staged run. Unreviewed code changes block finalization.

The default `tools\build.cmd` builds all release targets. Each test level
builds its own dependencies. Use a fresh ID for Small and a matching
published run for integration. Only `delivery.cmd test` creates a resumable
delivery receipt.

| Test invocation | Selection |
| --- | --- |
| `tools\test.cmd small ID` | All in-scope unit tests on the required CPU profiles |
| `tools\test.cmd medium ID` | Small plus all non-9x integration gates |
| `tools\test.cmd large ID` | Medium plus all gates requiring Windows 95, 98 or Me |
| `tools\test.cmd L0 ID` | Alias for Small |
| `tools\test.cmd L1 ID` | Select NTDOS program tests. Use L1 through L5 for individual tiers. |

Use a matching published run for L1–L5. Each invocation selects one
[tier](../test/README.md#test-tiers) and omits the unit checkpoint.
Only unfiltered suite results qualify for delivery.

For diagnosis, `tools\test.cmd targeted ID "strict-dir,modern-edit-return"`
runs the checkpoint and just those two registered gates. Quote lists in CMD.
This filter cannot qualify a delivery. Missing fixtures block the affected
gate. See the [registry](../test/environment-requirements.json).

All suites prepare x86 and x64 compiler search paths before building the
private desktop launcher. For the default native toolset, both existing
fixture graphs must match the installed compiler, resource compiler and
Ninja. Missing graphs, explicit toolchain selection or an ambiguous SDK
use the VS setup scripts. No environment is cached on disk.
Test runners inherit compressed changes
through a Node preload. Only build subprocesses receive the active
compiler environment. Keep private guest environments separate. Start a
new run after changing the toolset. See [MSVC reuse](../docs/etc/evidence/t510-s3.md#p8-share-msvc-activation-within-a-test-run).

Measure Small from command invocation through return, including cleanup.
Standalone tier and suite runs via `tools/test.cmd` report `tierBudgetMs`.
Allow 4 s for queue readiness, 25 s for the L0 checkpoint and 10 s and 20 s
for L1 and L2 active time respectively. These limits apply independently.
An overrun returns failure after cleanup. Named gate probes do not qualify a tier.
Set `NTVDM_TRACE_ENTRY=1` to see times for tool selection, initial storage
checks and layer selection. The compiler setup, desktop build and checks,
unit checkpoint, final storage check, inventory and cleanup have separate
timings. The checkpoint includes the one-slot lib-win32 matrix after CTest.

The delivery runner groups fixed guest prerequisites by architecture
using gate-plan.mjs. See Full/prepare-x86.owner.json, Full/prepare-x64.owner.json
and Full/fixtures.json. A consumer log with a reused field points to the
producer process. The child checks all selected file hashes before reuse.
Standalone verification still builds its own inputs.

Run the CCPU memory suites with
`node test/support/unit/verify-native-contracts.mjs --suite ccpu-shared-xp-sas-disk,ccpu-conditional-transfer --output-root build/memory-check`
using a fresh output root. Each case starts ccpu-memory-suite.exe with
either bios-access or high-linear-page. The callback gate checks the
shared link map. The ROM entry stays separate.

Addon publication uses one generated verify-inputs.cmake to check each
distinct utility input before the existing transaction. Keep the full
per-utility lists in the manifest. A changed or missing input stops publication.

The host unit lane includes the XP subset matcher, pinned declaration
checks and synthetic library boundary cases. Native WOW control checks run
once in the L0 controls graph, including private desktop and reentrant
destruction checks. The L2 Win16 application coverage is being rebuilt
around `win16-desktop` on the private suite desktop. Use `tools\test.cmd L2 ID`
for that selection.

Use the printed `<temp-root>/current/delivery-N/` path for inputs, package, backup, times.txt, Full results
and synchronization. Publication normally verifies the host at O:\WINNT and assets/release.
If the existing stage tool detects a Windows sharing violation opening an
installed image for write without changing it, the run records that path in
backup/occupied.txt and publishes only to assets/release. The same selection
applies to verification, rollback and retry. Other errors still fail.
Addons go to assets/release only. A copy failure rolls back only its own
destination. Each successful site has an independent receipt in backup.
A test failure rejects the candidate at all selected sites.
If an entire installed runtime disappears after a verified publication,
use tools/delivery.cmd restore-runtime RUN before rollback. The command
requires the matching release, runtime receipt and guest archive. It
refuses an existing installation and publishes only guest and host files.
After test-only edits use the same `test RUN LEVEL` or `full RUN REVIEW LEVEL`.
The runner verifies publication hashes and preserves the package and backups.
It archives stale test receipts under attempt-N and runs the selected suite
again. Mixed worker graph changes require matching all 13 incremental host
outputs. Production changes still require a fresh build. If abandoning an
interrupted publication without a final receipt, use `tools/delivery.cmd rollback RUN`.
The script verifies the entire current publication and backup index before
restoring the previous package under the delivery lock. A changed destination,
missing backup or final receipt blocks ordinary recovery. If supplementary
checks reject a passed candidate before commit, use `tools/delivery.cmd
rollback RUN REPORT_SHA256` with the exact report digest in passed.txt.
This also requires the original HEAD, unchanged report and no synchronization
receipt. Preserve the finding and use a fresh run after correction.
For a Medium or Large test failure with verified rollback and retry.sha256,
diagnose the cause, then use the original layer and delivery ID. For example

```cmd
tools\delivery.cmd from-B retry example
tools\delivery.cmd from-B full example "%TEMP_ROOT%\example.review" large
```

Full/plan.json lists planned, retained and scheduled gates before fixture
preparation. These lists describe membership, not execution order.
Use Full/timings.json for actual completion. The unit checkpoint records
progress while active and reports coverage on completion. Each CTest
architecture saves its selected commands and uses the matching name list.

Retry accepts no gate list. It republishes the same package, retains
attempt-N/Full and the original backup, and executes failed and unreached
gates including the unit checkpoint if needed. Full/timings.json references
the previous report by hash. PassedIn names the attempt supplying an old
success. ElapsedMs at the top level measures this attempt only. Retry
does not commit or push. For Medium finish with `medium` as the last
argument. Old runs without a sealed failure, Small
and interrupted publications cannot be resumed this way.

Inspect any conflicts before proceeding. Keep failed or interrupted evidence
until diagnosed. After process exit and evidence extraction, review the inventory
with `tools\delivery.cmd inspect ID` and pass its exact InventorySha256 to
`tools\delivery.cmd clean ID DIGEST`. Preserve unresolved backups.

## Owner-designated operator directories

| Directory | Responsibility |
| --- | --- |
| opennt | Retained original tools requested by the owner. |
| win-path | Discover and reversibly repair installed Windows 3.x and Windows 95 paths. |
| [win9x-setup](win9x-setup/README.md) | Prepare or restore 95 RTM, 98 and Me media independently of the boot DOS. |
| [win3x-setup](win3x-setup/README.md) | Prepare or restore 3.0a, 3.1 and Chinese 3.2 media for DOS 6.22. |
| win95-setup | Windows 95 and Windows 98 installation media preparation, two-stage setup, installed launch and recovery. |
| [win101-setup](win101-setup/README.md) | Windows 1.01 Setup and NTDOS launch profiles. |
| [win203-setup](win203-setup/README.md) | Windows 2.03 Setup and NTDOS launch profiles. |

The project-owned native/driver sources are indexed in
[src/addon](../src/addon/README.md). Scripts consume released components;
PIF/HASH documentation belongs with those source components. The original
SETVER.EXE is retained once in assets/release and shared by the setup packages.
These operator workflows do not authorize changes to original supplied media
or recompilation of original Microsoft guests; apply the
[source policy](../docs/etc/operations/policy/source-policy.md).

## Engineering tools

Run `node tools/audit/DeliveryTiming.mjs <temp-root>/current/delivery-N` for an offline
JSON breakdown of recorded steps, gate overlap and unit lanes. A compact
archive with receipts at its root also works. Read each attempt separately.
Retained passes do not add elapsed work. Missing Full wall time stays null.
The lane model follows the P5/P6 barrier order. This report never approves
a delivery or selects cases. See [P8](../docs/etc/evidence/t510-s3.md#s3-p8-delivery-timing).

`test/tools/build-win95-editor.cmd output destination features [welcome-title-hex]`
uses the same native editor-controller graph as Win31. Features are a quoted
semicolon-separated list selected by the integration runner; the optional
welcome title is1-63 nonzero guest ANSI bytes in hex. Generated code retains
the existing input, geometry and blocking behaviors. Outputs stay below build/.

`test/tools/build-vm-identity.cmd output dos|retirement|reuse|controller [defines]`
assembles the shared Win31/Win95 identity witnesses. Defines are a quoted,
semicolon-separated list of the existing NASM `-DNAME=value` options. Output
must be new and below repository build/. Each source kind uses a stable native
cache and preserves its actual input options; test installation/configuration
and runtime assertions remain with the integration runner.

`test/tools/build-win31-editor.cmd output destination mouse dosonly save first-dos first-before-second`
builds the independent Win16 editor controller with five boolean switches.
Output must be a new file below repository build/. Destination is the isolated
Windows installation path embedded in test receipts. The stable native graph
tracks that path, switches and all assembly includes; it does not rebuild
original guest binaries. DOSONLY rejects save and first-before-second modes.

`build-fixtures.cmd x86 host-thread-boundaries` links the current original
heartbeat/ICA objects. `node test/support/unit/verify-host-object-fixtures.mjs --suite host-thread-boundaries --output-root build/host-thread` runs their suspend,
resume and lock-exclusion checks; no separate historical CPU graph.

`build-fixtures.cmd x86|x64 thread-lifecycle` produces thread alert/join,
session lifecycle and the shared-binding DLL fixtures. The existing
`node test/support/unit/verify-host-object-fixtures.mjs --suite thread-lifecycle --output-root build/thread-lifecycle` delegates compilation to this CMD entry;
`-Architecture` defaults to x86 and also supports x64.

`build-fixtures.cmd x86 console-contracts` uses the worker's current providers;
`presentation-font` supports x86/x64. The L1 selector uses the active
DOS journey registry on the private desktop.

`build-fixtures.cmd x86|x64 package-resources` produces package-layout,
firmware rejection, media-path and WOW initial-environment fixtures.
`test/integration/observation/verify-package-resources.mjs` runs both architectures with
an explicit runtime input and fresh build evidence directory; media copying
belongs to test setup, not a configure-time generator.

`build.cmd` builds all 13 host images and the addons. `build-addon.cmd [component]` builds
all authored addons or one selected target. See the addon source index for
the separate test targets. Both use stable native CMake/Ninja caches.
`build-fixtures.cmd x86|x64 <group>` builds the migrated standalone groups:
guest-memory, redirector-async, guest-location, wow-callback-frame,
redirector-contract, redirector-guest-copy,
xms-mapped and xms-startup (x86 only).
The redirector-contract x86 target also compiles seven original integration
units. T280 and T282 shared one fixture and now share guest-location.
This does not imply that every test producer has already migrated.
Existing test runners execute and validate those binaries.

`build-fixtures.cmd x86 guest-probes` builds44 independently authored DOS COM
programs and2 authored SYS probes under
`build/.ninja/fixtures-x86/guest-probes/<group>`.
Individual groups are guest-redir, guest-video-int10, guest-video-direct,
guest-video-graphics, guest-video-handshake, guest-system, guest-bios,
guest-support, guest-disks, guest-comms, guest-comms-medium, guest-dem,
guest-command and guest-vdd. The variant directories prevent one profile
from overwriting another. These opt-in probes are not release inputs.
`guest-keymouse` builds KMTST.COM and its x86 console observer;
`command-tools` builds S34N.exe, S34E.exe and command-stream-observer.exe.
`system-fixtures` builds NT I/O facade and VDM control tests on x86/x64,
plus the original x86-only DOS find-layout fixture.
The shared unit runner selects the original x86 FM fixture from the worker graph.
`observation-tools` builds five observers on x86/x64 and the x86 clean-console
integration helper. Select the architecture matching the frontend being observed.
`suballoc-lifecycle` builds the original x86 allocator lifecycle runtime test.
`oem-tests` builds17 x86 OEM/COMMAND fixtures in the existing worker graph.
`command-initialization` checks the original COMMAND globals and CMDInit
using the actual x86 product objects.
`dem-declarations` compiles the original DOS/DEM size and offset assertions and
disk-space declaration against the actual x86 DEM profile; it is compile-only.
`redirector-lifecycle` builds one fixture for DOS-process cleanup and failed
initialization on x86/x64. `redirector-capacity` builds the Compat guest-copy
fixture on both architectures. `command-redirection` and `redirector-providers`
use the x86 worker graph. Run these cases with
`node test/support/unit/verify-host-object-fixtures.mjs --suite redirector-family --output-root <fresh-build-path>`.
Run the PIF caller in a short working directory; its separate
`--expect-long-startdir` case verifies the original64-byte rejection boundary.

`test/tools/build-memory-probes.cmd ems <new-build-output> <runtime-test-root>` builds
the three EMS/DOS probes and writes their PIF/configuration files. EMS uses
test/prepare-memory-pif.cmd and the existing PIF editor, with an authored test
template that preserves the prior record fields. The runtime test directory
must already exist.
`test/tools/build-memory-probes.cmd xms <new-build-output> <runtime-test-root>
[default|default-low|reserved] [normal|fault]` selects the XMS/INT15 and
startup-fault variants. Reserved INT15 keeps its original low-DOS behavior.
The output directory must be new and below this repository's build directory.
Runtime paths keep the caller's original spelling and must fit the original
PIF64-byte path fields. These commands do not launch the tests or edit guest
installation files. EMS, pure DOS and XMS share the same PIF template
and CMD preparation. The `memory-profiles` fixture group builds their guest probes.

| Directory | Responsibility |
| --- | --- |
| build | Actual configure/build/package/publication owners. |
| audit | Source/composition observers and current product verification. |
| governance | Current documentation, manifest and execution checks. |
| test | Test-probe builds and isolated guest/test preparation scripts. |
| probe | Reusable diagnostic or read-only inspection entrypoints. |

Do not classify a script as obsolete merely from a T-number in its name:
The former New-T310OriginalSoftpcNinja.ps1 was retired after its five remaining
test consumers were migrated or removed as obsolete. Current call chains,
declared manual entrypoints and evidence dependencies determine retention.

Superseded task-specific generators, completed documentation migrations and retired
startup probes have been removed. Their former implementations remain in Git.
Current build/publication, Full verification, architecture checks and native
probe entrypoints remain. The current XP audit still uses the guest archive
inspector, object comparator and mirror-diff inventory.
They do not grant an exception to the current guest-immutability policy.

## Current cleanup boundary

The owner-requested cleanup removed 76 obsolete scripts (370,505 bytes):
55 audit producers/checks, 19 governance migration/export scripts and two
retired startup probes. No current tracked build/test/authority caller remains;
the current T485 build-script consumers were checked separately. Git retains
the removed implementations; historical reports are not executable callers.
Windows patch/path packages, production build/publication and reusable checks
remain. tools/opennt is a previously owner-retained original asset collection,
not a current production compiler dependency; it was not removed in this pass.

The retired fixed-container startup observer and unused SoftPC composition
candidate inspector are retained in Git history, not as current entrypoints.

## Component ownership gate

tools/build.cmd runs node tools/audit/verify-component-symmetry.mjs
before architecture selection. Run the same command for diagnostics.
It checks lib-win32, compat and mirror test owners, their consumers and test
registrations. The support unit suite runs the positive and negative
fixtures in test/tools/audit/verify-component-symmetry.mjs. Keep the
configured library build boundary and compiler checks for generated
inputs and build-specific definitions.
