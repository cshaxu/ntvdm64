# Test scope and dependencies

Integration runs, including direct cases and retries, use the suite-desktop
fixture automatically. Desktop verification failure stops the run. All UI
stays on the isolated desktop, including visible-mode observers.
Use support/integration-process.mjs for ordinary tools. Do not import
child_process directly in integration scripts. The test-plan unit checks
this boundary. Real console probes must bind their station and desktop
and validate the allocated HWND. Never use a user-visible negative case.

Tests are classified by what they establish, not the number of components or
processes they touch. Auxiliary files are not extra test cases.

Each test file must fit within 512 MB (512,000,000 bytes of logical length),
including sparse files. Use in-memory sizes for larger offsets.

## Local temporary storage

Create an untracked `temp.ini` at the checkout root before the first build.
Use these keys in order. The example is illustrative. Throughout the guides,
`<temp-root>` denotes the local Path entry. Choose a dedicated absolute
Windows directory outside the checkout. Nested paths are allowed. Use a short
DOS-addressable directory for guest runs. Changing Path does not migrate
existing read-only fixtures or tools. Provision them before running tests. The budget counts all files under Path in decimal MB.

```ini
[temp]
Path=D:\work\scratch
MaxMB=10240
```

Only build/.ccache and build/.ninja may contain persistent compiler caches.
Use Path/current for delivery and logs, Path/fixtures for read-only baselines,
Path/.tools for provisioned tools and Path for short guest slots. Missing or
invalid settings, non-cache build entries and over-budget trees fail the gate.
Checks at script boundaries are not a filesystem quota. Never delete evidence
just to meet the limit.

See [directory boot integration](integration/vdmboot/README.md) and
[installed Windows sources](#installed-windows-sources) for the
VDMBOOT inputs. Use the [shared test levels](../docs/rules/EXECUTION.md#mandatory-host-delivery-entry).

## Scripted setup

Follow the [execution rule](../docs/rules/EXECUTION.md#mandatory-host-delivery-entry).
Runners supply repeatable fixture setup and cleanup. The WOW controls
runner sets the existing MVDM_OBSERVER_PRIVATE_DESKTOP flag for its
children and checks the button focus probe's private_desktop=1 marker.
The probe owns the Win32 desktop handle. No foreground desktop switch
or manual focus preparation is required.

A direct Small run releases its fresh slot. Direct Medium, Large and
diagnostic runs remove only their Full directory and preserve the pending publication.
Delivery-owned runs retain their reports for receipt verification and retry.
Use `withScratchDirectory` for disposable fixtures and await every consumer.
COMMAND and paired WOW performance probes print results and clean default
slots. Private-drive DOS worker pairs keep child results under the parent
report for post-exit checks. Use --output-root to retain Win31 mapping
diagnostics. Setup handoff captures still belong to the next stage.
When a caller specifies an evidence path it owns the cleanup.

## Coverage and environment reuse

T492 S8 audits every current test family and its live callers. Preserve a
behavior-to-test mapping when merging, removing or reclassifying tests; a
larger case count is not proof of better coverage. Repeated assertion of the
same contract needs a distinct boundary, configuration or failure reason.

Keep deterministic provider logic in unit tests. Tests whose result requires
the real product chain or host desktop, clipboard, audio or device environment
are integration tests, including native-only cases without a guest. Ordinary
owned temporary files or native primitives alone do not make a test end to end.
Split environmental acceptance from bounded logic where both are currently
mixed. New integration cases require an identified coverage gap and explicit
environment requirements.

Reuse an isolated prepared environment and, where compatible, a running guest
for multiple scenarios. Each scenario needs its own assertions, readiness,
state reset and result. Keep distinct startup/exit and failure-isolation tests;
incompatible boot profiles must not share a process. If a shared environment
fails, mark dependent unexecuted scenarios explicitly and rebuild it before
continuing. Never report skipped assertions as passing. Shared setup owns
lifetime and cleanup, not individual scenarios' expected results.

## Unit tests

A unit test calls a selected provider or bounded component contract, optionally
with its inner dependencies, test doubles and owned native child processes.
It does not establish that a real DOS/WOW/Windows workload works end to end.

| Source/test family | Scope and dependency owner |
| --- | --- |
| common, lib-win32, lib, kvm | Public library contracts and their inner dependencies. Pinned shared-library fixtures retain upstream identity. |
| ntcon-exe, ntvwm-exe, run16-exe, ntvdm-exe, worker-base | The named product component and its inner providers. |
| ntsrv-exe | BaseSrv service contracts and explicit peer doubles. The service runner starts bounded service fixtures. |
| mvdm-host, non-mvdm | Original host and compatibility-boundary fixtures. Mocked guest state does not establish guest acceptance. |
| addon | Independently authored add-on logic/ABI fixtures; a host mock alone does not prove a working guest driver. |
| tools/build, tools/audit | Bounded unit checks for repository tools. These do not count as production-component unit cases. |
| support | Shared test mechanics used by component fixtures and integration tests. |

The BaseSrv unit runner lives in ntsrv-exe/service; native-worker fixture tests
live in ntvwm-exe. A unit may link multiple inner components. Production code
and generic libraries must never depend on test helpers or outer fixtures.

Follow the [unit-test hierarchy](../docs/rules/ARCHITECTURE.md#unit-test-hierarchy)
for component paths, allowed dependencies and assertion ownership.

Use `tools\test.cmd small ID` or `tools\test.cmd L0 ID` for the selected unit scope.
For example, `from-F` selects only F units. It cannot remove integration
cases from a tier or from Medium or Large. Standalone L1–L5 skip L0.
Use `tools\test.cmd "L0,L1" ID` to select several tiers for diagnosis.
The shared four-slot queue admits ready tasks in L0–L5 order, then shared
host checks. A blocked task holds no slot. Independent work may overlap.
See `dependencies.json` for producers and `timings.json` for actual leases.
Shared Lib/KVM have no standalone integration suite. The MSVC archive
link check is an A-layer build prerequisite. NTCON exercises the viewport.
L0 orders owners from A through F and dispatches by dependency readiness.
The full selection includes the shared Lib and KVM checks. Inspect
`current/unit-coverage.json` under the configured temporary root for the
latest full unit identities, inputs, fault checks and dispositions.
Only audited deterministic checks can consume `current/unit-proofs`.
Missing or changed inputs trigger real execution. The coverage report
itself cannot authorize reuse.

L0 builds and discovers both CTest architectures. Each binary runs on its own
architecture. Audited Lib/KVM source checks share one successful execution
only when the owner, command and properties agree after scratch relocation.
Keep both registrations in coverage and record shared identities separately. Independent cases use separate architecture
directories. Exclusive cases run serially. Linked fixtures stay together.
For approved CPU pairs compare the two built images, allowing only PE
linker and debug timestamps to vary. Each shared case must have the same
inputs and assertions and a passing primary receipt. Report it separately
from actual executions. WOW EDIT cases reset their state between variants.
Fault paths that abandon a simulation frame still use separate processes.
The log retains per-group build, preparation, execution and elapsed milliseconds
and the sorted selection digest. Groups overlap, so use checkpoint elapsed time
for wall time.
For delivery follow the [operator procedure](../tools/README.md#host-delivery).
It runs the CTest registrations, both component fixture catalogs,
and the test-tool self-tests under `test/support`. Each self-test runs once
in the host Node process and is reported separately from x86/x64 product
coverage. The checkpoint records phase times, component totals, slow cases
and the explicit classification of excluded cases. Product verification runs
the same unit suite once through the shared queue when L0 is selected.

## Setup tool integration tests

For Windows 1.01 and 2.03 run the [media and installation tests](integration/vdmboot/README.md#early-media).
The media check runs the restored CMD tools. The setup contract test uses a launcher stand-in.

For Windows 3.x use [media restoration and real guest installation](integration/vdmboot/README.md#windows-3x-on-dos-622).
For offline Win95 configuration give
`test/integration/tools/setup/verify-win95-setup-profile.mjs` a fresh short
`--build-root` for its PIF fields. The launch input preparation check
`test/integration/setup/verify-guest-launch-inputs.mjs` uses its own disposable stage.

## Integration tests

Integration preparation scripts live in `test/integration/setup`. Native observers,
guest stimulus and runtime diagnostics live in `test/integration/observation`.
Tool unit tests mirror the tool tree in `test/tools`. The L0 support runner
discovers all `.mjs` files there and all `.test.mjs` files in `test/support`.
Each selected file must register at least one passing Node test. Keep shared
helpers under `test/support`. Tool integration tests and their fixtures,
including package staging, live under `test/integration/tools`.

Check instance selection, staging and broker ownership through the
registered integration gates. The package-stage probe covers missing
broker images, retired and active PIDs, a failed second enumeration and
private broker cleanup. Keep any assertions awaiting migration visible
in the [suite plan](../docs/etc/operations/t519-integration-suites.md).

`integration/` owns entrypoints that actually start the selected product,
exercise real RPC/worker/frontend/guest behavior and inspect its output or
completion. Original guest binaries remain immutable. Independent test guests
and observers are stimulus/measurement dependencies, not substitute providers.

### Installed Windows sources

Read-only installed disks live under `<temp-root>/fixtures/vdmboot/`. Select the
disk root containing DOS and WINDOWS. Never boot the source in place.
For Windows 3.x and 9x the test stages private copies with the release VDMBOOT.COM, VDMFAT.DLL,
INSIGNIA.386 and MLTITASK.386. The 9x copies also receive their matching
long filename and timer drivers.

| Directory | System | First required by |
| --- | --- | --- |
| `dos622`, `dos330`, `dos` | DOS reference and family inputs | Medium, `dos-vdmboot` |
| `assets/setups/ewin101.zip`, `assets/setups/ewin203.zip` | L3 extracts each kit in its own temp.ini stage, runs APPLY.CMD and PATCH/SETUP.CMD on NTDOS, removes the kit and boots the installed PATCH/WIN.PIF twice for PE32, PE32+, File/Run, DOSONLY and NE shutdown. | Medium, `win101-ntdos` and `win203-ntdos` |
| `30`, `31`, `32` | Windows 3.0, 3.1 and Chinese 3.2 on DOS 6.22 | Medium, `win3-vdmboot-modes` and the three editor gates |
| `95`, `98`, `me` | Chinese Windows 95, 98 and Me | Large, the three 9x editor gates |

The 1.01 and 2.03 gates load PEHOOK16.EXE in a private installation copy
and exercise Executive selection, File/Run and normal NE shutdown with
both DOSONLY settings. The timing receipt includes interactive actions.
Keep END.COM on each installed DOS 6.22 disk. Run the real, standard
and enhanced modes of 3.0 and the standard and enhanced modes of 3.1
and 3.2. WIN /3 must return to the DOS batch. For 9x use SPC486 and
complete boot disks including the original COMMAND.COM and LOGOS.SYS.
See the [9x shutdown contract](integration/vdmboot/README.md#windows-9x-runtime).
The offline `patch-relocation` gate needs the 3.1 MAIN.GRP. Only Large
loads the 95 SYSTEM.DAT for `patch-relocation-95`.

For a diagnostic selection after publication use the original run ID.

```cmd
tools\test.cmd targeted RUN "win31-vdmboot-windowed-editors,win95-vdmboot-windowed-editors"
```

The desktop lane runs the selected editor cases serially and records each
outcome even if an earlier case failed. Keep both `O:/WINNT/EDIT.EXE` and
`O:/WINNT/EDIT.COM` available. Each case uses DOSONLY=0, MULTITASK=1,
a private desktop and an owned installation copy with release drivers.
The two windowed prompts run native EDIT.EXE and DOS EDIT.COM concurrently.
The controller uses NTCON keyboard and mouse input, checks six mouse targets,
and requires independent saves of `aaaseedA` and `bbbseedB` plus editor exit.
Windows 3.0 WINOLDAP owns text selection. On the 3.0 boot disk the
controller verifies the Select title on real clicks and its removal by
Escape, then uses keyboard menu commands. Windows 3.1 and 3.2 require
in-editor mouse actions. Under each gate, `runtime/frames.json` records the client origins and BMPs
before and after insertion. The checks compare the repeated inserted glyphs,
the shifted seed and the DOS horizontal rule. File contents are checked
separately. A successful case writes `editor-result.json`. Inspect
`failure.txt`, `runtime/observer.txt`, stall captures and the original-file
hash receipt on failure. The matrix does not certify a full OS shutdown.

All runtime slots are under `<temp-root>/`, named 0 through f.
Use the private BOOT/C subdirectory as guest drive C. Keep the source
and logs separate. Join owned processes and remove the copies on both
success and failure after retaining concise evidence.
The shared stage planner overwrites matching runtime files in place within
a batch and removes obsolete inputs. Retire results and the active marker
in place under the exclusive lease. Do not rename the directory while
readers can still hold an input open. Clear parked packages on batch exit.
Cases that attest immediate physical removal use removeOnExit.
Only live owners justify extra slots. Recover abandoned slots by checking
their ownership records and directory IDs. Refuse ambiguous contents.
Windows test runners use an exclusive delete-on-close handle for liveness
and an atomically replaced JSON receipt for recovery. A receipt alone
does not indicate a live owner. Keep both under <temp-root>/current.
The Win31 LocalDirectoryControl diagnostic requires a physical system-drive
witness and is disabled. Mapped guest drives do not exercise that control.
Keep the source paths and product manifest digest with the results.
A missing installation blocks the gate. Never reuse a previous test copy.

Win1.01 and Win2.03 setup tool tests use the constructed fixtures described
above. DOS and Win16 media from the audited `assets/winnt.zip` are supplied
separately through the staged runtime package.

A few examples of the distinction:

- `integration/ntsrv/verify-service-fixtures.mjs`: the 50 unique service scenarios
  previously split between this runner and the Console-close runner share one
  scheduler slot. Each runs in a fresh process on the private suite desktop
  with its own 45-second deadline, exit code and stdout assertion. The receipt
  distinguishes failed and unexecuted cases. Guest acceptance runs separately.
- `integration/verify-frontend-transport-contracts.mjs`
  includes the Console callback, hung-callback and pipe-error contracts. The
  service runner covers service state.
- `integration/monitor_rpc_test.c`: actual NTSRV/Run16 management RPC and task
  lifecycle, built as the unchanged `monitor-rpc-test.exe` integration fixture.
- `integration/verify-s7-rpc-fixtures.mjs`: actual package RPC and participants.
- `integration/verify-wow-guest-api.mjs --case palette`: actual Win16 GDI caller and report.
- `integration/observation/verify-dos-identity-pair.mjs`: a diagnostic run
  reproducer of the still-unresolved identity defect, not a passing gate.

`integration/verify-wow-guest-api.mjs` shares assembly, runtime staging,
observer lifetime and cleanup across the palette, kerning, embedding and
controls cases. Each case checks its own guest receipt.
`integration/observation/runtime-package.mjs` provides package staging and cleanup for
Node runners. Windows 3.x and 9x use VDMBOOT for scheduling
and mouse checks. The S44 witness runs through
`integration/verify-s44-vdd-shadow.mjs` with `--package-root`, `--observer`,
`--vdd` and `--log-root`. Select `--case startup|memory|terminate|multiline`
or `--worker-loss` for worker replacement. Run the read-only component integrity
check with `integration/observation/verify-cleanup-identity.mjs --output-root <fresh-build-path>`.
`integration/verify-run16-service-loss.mjs` checks a native CMD/PING or WOW
WinMine request using `--kind native|wow`. The WOW case requires `--readiness-probe`
from the `wow-mine-host` fixture. Use `--require-carrier-cleanup` to verify
natural carrier and native descendant retirement before containment.
`node test/integration/broker/verify-broker-packages.mjs lifecycle --package-root <package>
--output-root <fresh-build-path>` checks two live DOS sessions, duplicate
broker rejection, an isolated worker interruption, and natural broker restart.
Use `--fault launcher|frontend|broker` to select another direct interruption
and verify an independent DOS command afterward.
`node test/integration/verify-native-console-close.mjs --package-root <package>
--output-root <fresh-build-path>` checks the native close event and each
process exit in the direct and nested Console layouts.
`node test/integration/verify-dos-native-loss.mjs --package-root <package>
--output-root <fresh-build-path>` checks DOS and native CMD exits in five
layouts. Use the x64 `wow_message_observer` build target and optionally select a
single layout with `--case`.
`node test/integration/verify-nested-broker-lifecycle.mjs --package-root
<package> --output-root <fresh-build-path> --case normal,broker` runs the
nested lifecycle diagnostics. The `--case` list can also select
`worker`, `worker-interactive`, `launcher`, `launcher-interactive`,
`root-launcher`, `root-target`, and the `middle-target` and
`middle-launcher` variants with or without the `-input` suffix.
Omit `--case` to exercise the entire diagnostic matrix. Known historical
expectation differences fail explicitly and retain per-role exits.
An optional `--worker-window-observer` records a surviving worker on failure.
The `integration/verify-dos-wow-isolation.mjs` runner uses the existing
console observer and worker window snapshot to prove DOS recovery after a
separate WOW worker stops. Supply `--observer`, `--window-reader`,
`--package-root`, `--build-root` and `--log-prefix`.
`integration/verify-mixed-batch.mjs` accepts `--cases Mixed,Search,Native,Wow`
with `--shells COMMAND,CMD32,CMD64` and `--modes Console,Window`.
Use the authored CUI and GUI probes, G7.COM, and the worker window snapshot for WOW.

`integration/verify-native-machine-projection.mjs` checks authenticated
I386/AMD64 direct CMD and detached GUI projection. Use `--reentry` to check
an opposite-width child and its resumed parent in the same native worker,
or `--gui-target` with a matching authored PE fixture. The
`integration/verify-monitor-tree-integration.mjs` runner holds DOS, native CMD,
WOW and detached GUI identities in one private package and checks independent
retirement using the actual management client.
The `ntmon-layout-logic` unit profile checks NTMON formatting and selection
with controlled snapshots. The same `monitor-layout-test.exe` without
arguments checks the actual Console layout and input-mode restoration.
The independent Windows Console references use
`integration/observation/verify-native-console-reference.mjs`.

`integration/verify-native-observation.mjs` uses a staged runtime, a
native observation probe and an identity-bound monitor client. Select a
specific case with `--case`. The ReportDenied and ReportSlow selectors
require diagnostic packages for a denied publication or a 2-second server
delay. Delayed publication must return the real child fact and must preserve
child exit 23 and Direct exit 37.

Dependencies point from a case to helpers and selected providers. Shared setup
must not import individual cases or silently decide their expected result.

### Application timing

Use the [T512 S4 workloads](../docs/etc/evidence/t512-s4.md) serially.
Keep measurements separate from product pass/fail gates. Only the
timed-api witness requests a normal Win9x exit after checking the shell
and file receipt. The early-desktop observer records InitApp and exits
the copied guest. Both require fresh short-path stages.

## Native contract runner

Run one suite with `node test/support/unit/verify-native-contracts.mjs --suite wow-dib-contracts --output-root build/dib-check`.
Use a fresh output directory under `build/`. The suite builds the existing CMD targets and saves their logs and fixture output.

The suite names are `redir-contracts`, `wow-dib-contracts`, `wow-provider-contracts`,
`wow-font-contracts`, `wow-metafile-host`, `wow-session-contracts`, `wow-file-contracts`,
`common-native-hook-packet`, `netlib-packstr`, `ccpu-event-consumers`, `wow-user-declarations`,
`wow-dde`, `wow-copydata-lifetime`, `wow-common-dialog`, `wow-hook-native-binding`,
`wow-hard-error-decoder`, `wow-winsock-provider`, `wow-owned-read` and `wow-parameter-map`.
Use `--suite all` to run them sequentially with a separate evidence subdirectory for each.
Use `--suite audited-units` for the explicitly classified native unit cases.
Its timing receipt lists pending reviews, host integration and compile-only
selections separately. DDE conversion runs through `wow-dde`; the file
contracts target covers only file behavior.
Use `--suite wow-output-contracts` for the embedding, fax and font output
component fixtures. The Win16 GDI witness runs independently through
`test/integration/verify-wow-output-contracts.mjs`.

## Basic acceptance and selective execution

### Environment labels: check before diagnosing a product regression

[Environment requirements](environment-requirements.json) lists capabilities
for registered gates and interactive probes. A private desktop does not
require an active RDP session.

| Label | Preflight | Recovery before retry |
| --- | --- | --- |
| private-desktop | Create and close an owned desktop without switching to it | Restore the runner's desktop/window-station rights; locked or disconnected RDP alone is not proof of failure. |
| input-desktop | Open input desktop and query pointer access without moving it | Reconnect/unlock the same interactive session when that is the missing capability. |
| clipboard | Open/close Clipboard without reading, clearing or changing it | Restore access and resolve real contention; error5 is not automatically a product bug. |
| wave-output | WinMM enumerates an output supporting the original SB formats | Restore the audio endpoint, including RDP audio redirection when Remote Audio is used. Connection status alone is insufficient. |
| midi-output | WinMM enumerates a MIDI output | Restore the selected MIDI route; actual rendering remains an audio-test assertion. |

Full records required labels, native environment evidence and a separate
`environment-blocked` status. On an executed gate's failure it probes again;
`environment-changed` retains both the original error and the missing capability,
without claiming the environment is the sole cause. Such gates are **not passed** and Full remains
incomplete. The guest audio gate requires both WAV and MIDI output. Apply the
same preflight to all interactive probes. Pure mocks need no RDP label.

The existing console-startup-observer supports `--environment-check MASK REPORT`
without launching a product: bits1 private desktop,2 input desktop,4 Clipboard,
8 compatible WAV output,16 MIDI output. Exit42 means environment-blocked;
exit0 establishes prerequisites only. Run in the same session/token as the
test. It never switches desktops, moves the pointer or plays/captures audio.
Preflight cannot guarantee a session remains connected: after a GUI/audio
failure repeat this check before interpreting it as a product regression.
Keep original failure evidence; restore the missing capability, then retry
only affected/unexecuted gates with the same package. Do not replay Full or
restart source-level investigation while an evidenced prerequisite is absent.

P54's concrete precedent: zero WAV devices stopped original SB initialization
before DSP access; after Remote Audio returned, both P53 and P54 passed desktop,
fullscreen roundtrip and normal exit. No production sound change was needed.
This does not excuse failures when prerequisites remain present, nor does it
turn all timeouts or error5 results into RDP faults.

Run `tools\test.cmd small ID` for the in-scope unit checkpoint.
`tools\test.cmd medium ID` adds all non-9x integration gates.
`tools\test.cmd large ID` adds every Windows 95, 98 and Me gate to Medium.
Integration builds its prerequisites against a matching publication.
### Test tiers

Use `tools\test.cmd L2 ID` to run or repeat just the Win16 tier. L0 uses
a fresh Small ID. L1–L5 use an existing published ID before delivery
verification. They prepare their own fixtures and skip other tiers.
The optional from-layer prefix still selects the component scope.
L0 reserves two slots for CTest. Support, addon, primary build and CPU
replay each take one slot. After the primary build, native checks keep its
slot. Host objects and the independent port/shutdown queue each wait for
another grant. The combined allocation cannot exceed four. Grants are
checkpoint-relative start times and last until primary cleanup. The two DOS state lanes share the integration budget and run
serially with one slot. Full DOS retirement checks cover both peer failures
and natural service exit. A competing suite must fail before launch.
All lanes in one integration run share four gate slots by default.
NTVDM_GATE_LIMIT accepts an integer from 1 through 8. A slot is held
through cleanup. Do not run simultaneous suites. A gate can require
multiple cooperating guest processes.

Follow the [architecture rules](../docs/rules/ARCHITECTURE.md#integration-test-tiers)
for capability ownership. L1 covers DOS programs on NTDOS, L2 NTVDM WOW,
L3 early Windows on NTDOS, L4 standalone DOS and Windows 3.x on VDMBOOT,
and L5 Windows 9x on VDMBOOT with the W9X drivers.

Package checks run once during preparation. Component units run in L0.
L1 owns NTDOS and its launch, isolation and lifetime boundaries. L2 owns WOW
and the inseparable DOS/WOW scenarios. Fixture preparation follows the
selected gates. See the [L1 inventory](../docs/etc/evidence/t519-s4-l1.md).

The [registry](environment-requirements.json) assigns each gate once.
Medium combines L0–L4, Large combines L0–L5. Per-tier ActiveMs merges
overlapping intervals including cleanup. SpanMs also includes gaps.
Both exclude receipts retained from earlier attempts. Do not sum across
tiers. The Windows 3.x mode report times five profiles covering eight starts.
L4 unpacks ewin30, ewin31 and pwin32 from assets/setups and verifies
win3x-setup media round trips before original SETUP on DOS 6.22. One
installation per required version uses one execution slot. Its install
receipt records time separately from the consuming gates. The overall
elapsed time includes prerequisites. Each consumer uses a private copy
or reads immutable files. L3 owns early Windows media reversal.

`tools\test.cmd targeted ID "gate,gate"` accepts individual gate names.
A filtered result does not count toward delivery. Product and Control
are internal views of the same registry. Every retained case must have
an owning checkpoint or gate. See the [migration plan](../docs/etc/operations/t519-integration-suites.md)
for pending coverage.

Keep happy paths, essential failure/lifecycle checks and regressions for known
fixed defects. Extend coverage for an actual uncovered contract, not to increase
file or assertion counts. Use the focused suite for changed test helpers; retain
normal product gates when product inputs or shared integration entrypoints change.
A missing external fixture is an explicit non-pass, never a fabricated success.

Retired runner/WHPX, replacement monitor/transport implementations and completed
batch-specific source-format replays were removed in T481 S20. Their exact source
and old evidence remain in Git at eb1acd565 and in indexed immutable audit receipts;
they must not be resurrected as current tests merely because a historical note
mentions them. No current product failure was removed to make a gate pass.

### Functional test ownership

Run the level that owns the behavior. Filter a registered gate only to
diagnose a failure. Do not maintain a second standalone acceptance list.

| Gate | Evidence |
| --- | --- |
| Unit checkpoint | Component contracts, format parsers, build and delivery infrastructure, positive and negative compilation |
| dos-instances | Real RPC clients, version refusal, independent service instances and worker selection |
| nested-window-handoff | Native presentation, input ownership, transfer and return, worker shutdown and nested Window interaction |
| dos-guest-state | DOS API, device, memory, display and interrupt behavior |
| dos-redirector-netapi | Guest redirector and local asynchronous pipe operations |
| wow-guest-controls | Win16 applications using the native WOW subsystem |
| patch-relocation | Real 3.x registry and groups, early and 3.x source media round trips |
| patch-relocation-95 | 9x hives and shell links, 9x media round trips |

Use immutable installation inputs under `<temp-root>/fixtures/media/`. Medium
reads ewin101, ewin203, ewin30, ewin31 and pwin32. Large also reads
pwin95, pwin98 and pwinme. Keep the driver and configuration inputs for
the Windows 3.1 playback checks in `<temp-root>/fixtures/vdmboot/audio31/`.
Media patch round trips and runtime checks on installed disks have distinct
assertions. Neither certifies a fresh installation.

### Win9x startup audio

Each Windows 95, 98 and Me editor gate requests `--startup-audio` on a
private copy with the original startup WAV enabled. The x64 audio
observer must record a successful comparison in `continuity.json`.
The worker loopback records first-channel RMS every 10 ms. Compare the
audible span within 120 ms of the source WAV and require a 20-segment cosine
similarity of at least 0.95. Reject any interior bin below 5 percent of
both neighboring 100 ms medians. This measures gross interruptions and
truncation, with no claim of sample accuracy or normal guest shutdown.

### Broker instance regression

The RPC gate uses two nonzero instance IDs against one physical package.
The authenticated fixture holds both connections, checks application and
protocol rejection, stops one service and proves independent reconnection.
Do not select the user's default endpoint for live tests. Use the existing
console observer option --observe-run16-id N for a controlled root launch.
Selection alone gives no permission to terminate a process. Keep mutating
fixtures in owned physical stages and use process handles for teardown.
