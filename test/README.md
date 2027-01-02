# Test scope and dependencies

Run `tools\build-test-inputs.cmd "L0,L1,L2,L3,L4"` to build the required
test programs after changing inputs. Run `tools\test.cmd "L0,L1,L2,L3,L4"`
to exercise those images. A missing executable or invalid negative-build
proof fails verification. The build qualifies the launcher and platform
matrix. Each run checks its own desktop and shares four slots across
native, CTest and other ready work. There is no automatic payload regeneration.
The standalone build also accepts small, medium, large and from-LAYER.

Integration runs, including direct cases and retries, use the suite-desktop
fixture automatically. Desktop verification failure stops the run. All UI
stays on the isolated desktop, including visible-mode observers.

Use `integration/observation/surface.mjs` for KVM capture, raster checks,
region hashes and pixel matching. Reuse one pipe per observed frontend when
sampling repeatedly. Text rows use the existing input controller. Keep frame
bytes in memory even on failure. Report dimensions, hashes and failed checks.
Guest and native probes can check pixels in place and return verdicts.
Use support/integration-process.mjs for ordinary tools. Do not import
child_process directly in integration scripts. The test-plan unit checks
this boundary. Real console probes must bind their station and desktop
and validate the allocated HWND. Never use a user-visible negative case.

Tests are classified by what they establish, not the number of components or
processes they touch. Auxiliary files are not extra test cases.

Each test file must fit within 512 MB (512,000,000 bytes of logical length),
including sparse files. Use in-memory sizes for larger offsets.

## Fixed test payloads

Pair each source under src/addon/test/{host,dos,win16} with an image
under assets/test in the same platform directory. Dual host builds use
x86 and x64 subdirectories. Fixed images never enter the fixture build
graph. Missing files fail the run. Changes to sources, includes or flags
require an explicit maintainer refresh and a joint commit. For example,
run `node src/addon/test/refresh.mjs MATCH.COM WTIME.EXE host/x86/PROOF.EXE`.
Tests copy the selected files and supply only runtime data. Product-linked
tests and tools that read the current build's symbol map remain live.

## Local temporary storage

Create an untracked `test.ini` at the checkout root before the first build.
Use these keys in order. The example is illustrative. Throughout the guides,
`<temp-root>` denotes the local Path entry. Choose a dedicated absolute
Windows directory outside the checkout. Nested paths are allowed. Use a short
DOS-addressable directory for guest runs. Changing Path does not migrate
existing read-only fixtures or tools. Provision them before running tests. The budget counts all files under Path in decimal MB.

```ini
[temp]
Path=D:\n64
MaxMB=10240

[cold]
Base=4
L0=10
L1=10
L2=15
L3=20
L4=100

[hot]
L4=45
L5=180
```

Times are positive whole seconds. Base covers startup through queue readiness.
Base and L0 through L3 always execute cold, including infrastructure checks
and the two early Windows script contracts. Release temporary files and
empty case directories after execution. L4 and L5 each use their hot limit when no
installation is needed.
A solo command has its pure limit plus 5 seconds including Base. Check
combined tiers independently and charge shared overhead once. The Large
command allows 480 seconds on a hot L5. Cold Windows 95, 98 and Me installations
record L5 and command duration without a deadline. Other active tier and Base
limits terminate the isolated batch on expiry. Cleanup follows termination.

Run `tools\test.cmd "L0,L1,L2,L3,L4"` without a run ID to use assets/release
and the pinned WINNT archive. This stages a private runtime, uses the ordinary
queue and removes the stage. An explicit run ID selects a published delivery.
Neither entry publishes to the installed system.

Only build/.ccache and build/.ninja may contain persistent compiler caches.
Use Path for delivery and logs and Path/fixtures for read-only baselines.
Follow the [fixed media and installation paths](../docs/rules/EXECUTION.md#test-io-by-tier)
relative to Path. L3 media and installations and L4 media and C drives sit
directly under Path. Other case
work uses Path/test-io (L0–L2), Path/test-l3 (L3) and Path/test-l4 (L4).
Keep OpenWatcom (openwatcom/binnt64), the
pinned Unicorn wheel (unicorn) and headless-run under ignored assets/toolchains.
Install the latter with cmake -P tools/build/InstallHeadlessRun.cmake. Missing or
invalid settings, non-cache build entries and over-budget trees fail the gate.
Checks at script boundaries are not a filesystem quota. Never delete evidence
just to meet the limit.

See [directory boot integration](integration/vdmboot/README.md) and
[installed Windows sources](#installed-windows-sources) for the
VDMBOOT inputs. Use the [shared test levels](../docs/rules/EXECUTION.md#mandatory-host-delivery-entry).

## Scripted setup

Follow the [execution rule](../docs/rules/EXECUTION.md#mandatory-host-delivery-entry).
Runners supply repeatable fixture setup and cleanup. The suite launches
integration tasks on a private desktop. No foreground switch or manual
focus preparation is required.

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

Keep screenshots, thumbnails and visual comparisons in memory even on failure.
Use the shared surface, input and Console controllers under integration/observation.
Pass preflight results and observer reports through existing pipes. Guest files,
CMD exit handoff, production traces, proof caches and delivery receipts have
independent consumers. Collect editor diagnostics only on failure. The suite
desktop checks directory notifications during execution and rejects retired
report formats, transient writes and lost notifications within its scope.
The guard cannot identify writers or measure writes outside the watched tree.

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
Full L0 first runs project infrastructure self-checks as foundation work.
Use `tools\build-test-inputs.cmd L0` once for a full inventory. Then run
`tools\test.cmd only-public L0`, `tools\test.cmd only-A L0` or substitute
B, C1, C2, D, E, F or addon. These standalone selections run only their
own component units. The public group uses the imported registrations.
The A group contains lib-win32. The addon group is separate from C2.
Use from-LAYER for downstream impact, never to claim exact selection.

L0 orders owners from A through F and dispatches by dependency readiness.
The full selection includes the shared Lib and KVM checks. Standalone
execution reports the selection digest and counts through stdout.
The unit checkpoint keeps individual identities, inputs and fault checks
in memory. A numbered delivery or failure may retain its detailed receipt.
The desktop supervisor watches the managed result tree for forbidden
writes using asynchronous Windows directory notifications. Each unit
case that needs a real file owns its contents and lifetime. The supervisor
checks loss of notifications and transient writes during execution.
L0 creates no test files or directories. Pass data and results through
memory or pipes. Use test doubles for paths, file identity, locks, storage,
registry and rollback. The isolated supervisor rejects transient writes under
the configured test root during standalone execution. Keep failure evidence
and delivery receipts separate from unit execution.
Rebuild changed inputs explicitly. The build publishes registrations and
compiled inputs, never an earlier run in place of selected test cases.

The explicit build publishes both CTest plans, CPU aliases, link and compiler checks together. L0 consumes this selection and never reconstructs build proofs from sources or generated files. Each binary runs on its own
architecture. Audited Lib/KVM source checks share one successful execution
only when the owner, command and properties agree after scratch relocation.
Keep both registrations in coverage and record shared identities separately. Independent cases use separate architecture
directories. Exclusive cases run serially. Linked fixtures stay together.
At build time compare the two images for approved CPU pairs, allowing only PE
linker and debug timestamps to vary. Each shared case must have the same
inputs and assertions and a passing primary receipt. Report it separately
from actual executions. WOW EDIT cases reset their state between variants.
Fault paths that abandon a simulation frame still use separate processes.
Console output reports per-group build, preparation, execution and elapsed milliseconds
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

For Windows 1.01 and 2.03 run the [media and installation tests](integration/early-windows/README.md).
The media check runs the restored CMD tools. The setup contract test uses a launcher stand-in.

For Windows 3.x use [media restoration and real guest installation](integration/vdmboot/README.md#windows-3x-on-dos-622).
The L5 cold install verifies the [VDMBOOT kit](../tools/windows-setup/README.md)
and real Setup, including file copy and driver registration.

## Integration tests

Integration preparation scripts live in `test/integration/setup`. Native observers,
guest stimulus and runtime diagnostics live in `test/integration/observation`.
The support runner discovers test/support/*.test.mjs and test/tools
recursively. The foundation runs the pure self-checks. L1 basic-tools runs the real
CLI workflows, physical tool contracts under test/tools/build and support
fixtures marked // @tool-integration. Use that marker only when the test
itself observes a real OS or tool boundary. Keep decision logic in L0.
Release validation uses isolated copies. Run every selected self-check on every invocation. Every batch validates its own runtime and runs real tool CLI,
DOS and native sessions. Build tool inputs before running the selected tiers.
Within L1 each active tool process takes one slot in the isolated suite job.
Only short process-neutral contracts marked `// @tool-integration shared` may share a sequential child.
Give deadline and transaction tests their own lease so they can overlap other ready work.
Count each file separately and isolate process-sensitive checks. The marker classifies the input only. One DOS test holds one slot until both cooperating shells retire and checks
actual overlap of their prompts.

`integration/` owns entrypoints that actually start the selected product,
exercise real RPC/worker/frontend/guest behavior and inspect its output or
completion. Original guest binaries remain immutable. Independent test guests
and observers are stimulus/measurement dependencies, not substitute providers.

### Installed Windows sources

Windows 98 starts directly on a fresh DOS 6.22 drive in w98c without L4.
Supply original 9x installation kits in `<temp-root>/fixtures/media/`.
The 95 cold run waits for the Windows 3.1 gate and copies its installed
WINDOWS directory into w95c/W31 for the RTM upgrade check. Setup installs
into C:\WINDOWS. Win98 runs full hardware detection, configures its
detected sound card and selects 256 colours. Me installation is pending.
Installed drives w95c, w98c and wmec are booted in place. The editor harness checks those
files without repairing them. The batch SYSTEM32 supplies VDMBOOT.COM,
VDMFAT.DLL and W9XTIMER.DLL. Installed disks do not establish Setup coverage.

| Directory | System | First required by |
| --- | --- | --- |
|  `assets/setups/msdos{330,500,622,700,710,800}.zip` (IO.SYS, MSDOS.SYS, COMMAND.COM) | DOS reference and family inputs | Medium, `dos-vdmboot` |
| `assets/setups/ewin101.zip`, `assets/setups/ewin203.zip` | L3 extracts each kit directly under Path, runs APPLY.CMD and PATCH/SETUP.CMD on NTDOS, removes the kit and runs the installed PATCH/WIN.CMD twice for PE32, PE32+, File/Run, DOSONLY and NE shutdown. | Medium, `win101-ntdos` and `win203-ntdos` |
| `assets/setups/{ewin30,ewin31,pwin32}.zip` | Windows 3.0, 3.1 and Chinese 3.2 on DOS 6.22 | Medium, three Windows mode and editor gates |
| `pwin95`, `pwin98`, `pwinme` | Chinese Windows 95, 98 and Me | Large, the three 9x editor gates |

The 1.01 and 2.03 gates load PEHOOK16.EXE in a private installation copy
and exercise Executive selection, File/Run and normal NE shutdown with
both DOSONLY settings. The timing receipt includes interactive actions.
Keep END.COM on each installed DOS 6.22 disk. Run the real, standard
and enhanced modes of 3.0 and the standard and enhanced modes of 3.1
and 3.2. WIN /3 must return to the DOS batch. For 9x use SPC486 and
complete boot disks including the original COMMAND.COM and LOGOS.SYS.
See the [9x shutdown contract](integration/vdmboot/README.md#windows-9x-runtime).
L0 checks WINPATH discovery and code pages in memory. L1 basic tools exercise
relocation and exact undo with small SHCC, INI, GRP, PIF and LNK fixtures. Only Large
loads the 95 SYSTEM.DAT for `patch-relocation-95`.

For a diagnostic selection after publication use the original run ID.

```cmd
tools\test.cmd targeted RUN "win31-vdmboot-windowed-editors,win95-vdmboot-windowed-editors"
```

A targeted cold 95 selection automatically includes the Windows 3.1 gate.
All cases share DOS.zip and WIN32.zip inputs, use DOSONLY=0, MULTITASK=1,
a private desktop and a dedicated writable drive per version.
The two windowed prompts run native EDIT.EXE and DOS EDIT.COM concurrently.
The controller uses NTCON keyboard and mouse input, checks six mouse targets,
and requires independent saves of `aaaseedA` and `bbbseedB` plus editor exit.
Windows 3.0 WINOLDAP owns text selection. On the 3.0 boot disk the
controller verifies the Select title on real clicks and its removal by
Escape, then uses keyboard menu commands. Windows 3.1 and 3.2 require
in-editor mouse actions. Compare the repeated inserted glyphs, shifted seed
and DOS horizontal rule in memory. Verify both saved documents in place.
The Win9x gates also validate both VM receipts and the long filename results
on the owned disk. Retain the controller's inputs, timings and guest witnesses
only on failure, under `failure/` for Win9x. Captured pixels never go to disk.
The matrix does not certify a full OS shutdown.

A product batch uses the winnt directory below the configured temporary
root. Keep the resulting DOS path within 14 bytes. WINNT.zip supplies
the system files. The selected host images live in winnt/system32.
Extract DOS.zip, WIN16.zip and WIN32.zip on demand into dos, win16 and win32 alongside winnt. Use fixed
assets/test programs directly unless the guest needs a short path,
a specific filename, a writable copy or its own virtual disk.
Use 0 through f for short writable directories. Keep BOOT/C private.
Select a nonzero RUN16_ID per case and supervise its process tree in
a nested Job. Verify membership on the same handle used to retire
the process. A directory, PID or instance number alone cannot establish
ownership. The batch checks for leaks before releasing its candidate.
Only live owners justify extra slots. Recover abandoned slots by checking
their ownership records and directory IDs. Refuse ambiguous contents.
Windows test runners use an exclusive delete-on-close handle for liveness
and an atomically replaced JSON receipt for recovery. A receipt alone
does not indicate a live owner. Keep both under <temp-root>.
The Win31 LocalDirectoryControl diagnostic requires a physical system-drive
witness and is disabled. Mapped guest drives do not exercise that control.
Keep the source paths and product manifest digest with the results.
Cold and hot sessions use the same functional checks.

Win1.01 and Win2.03 setup tool tests use the constructed fixtures described
above. The runtime comes from `assets/WINNT.zip`. Test applications come from
`assets/DOS.zip` and both Windows application archives outside the runtime package.

A few examples of the distinction:

- `integration/dos/user-shell.mjs` runs the current NTDOS interactive journey.
- `integration/monitor_rpc_test.c`: actual NTSRV/Run16 management RPC and task
  lifecycle, built as the unchanged `monitor-rpc-test.exe` integration fixture.
- L2 is being rebuilt around `win16-desktop` for interactive Win16 applications.
- `integration/observation/verify-dos-identity-pair.mjs`: a diagnostic run
  reproducer of the still-unresolved identity defect, not a passing gate.

`integration/observation/runtime-package.mjs` provides package staging and cleanup for
Node runners. Windows 3.x and 9x use VDMBOOT for scheduling
and mouse checks. The S44 witness runs through
`integration/verify-s44-vdd-shadow.mjs` with `--package-root`, `--observer`,
`--vdd` and `--log-root`. Select `--case startup|memory|terminate|multiline`
or `--worker-loss` for worker replacement. Run the read-only component integrity
check with `integration/observation/verify-cleanup-identity.mjs --output-root <fresh-build-path>`.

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

Use the unified L0 checkpoint after explicit input preparation.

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
component fixtures.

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
Each test including a CTest batch holds one slot through cleanup.
Coordinators waiting for independently scheduled children hold none. Full DOS retirement checks cover both peer failures
and natural service exit. A competing suite must fail before launch.
All lanes in one integration run share four gate slots by default.
NTVDM_GATE_LIMIT accepts an integer from 1 through 4. A slot is held
through cleanup. Do not run simultaneous suites. A gate can require
multiple cooperating guest processes.

Follow the [architecture rules](../docs/rules/ARCHITECTURE.md#integration-test-tiers)
for capability ownership. L1 covers NTDOS, text Win32 and basic tools, L2 NTVDM WOW,
L3 early Windows on NTDOS, L4 standalone DOS and Windows 3.x on VDMBOOT,
and L5 Windows 9x on VDMBOOT with the W9X drivers.

Package checks run once during preparation. Component units run in L0.
L1 runs DOS4GW.EXE and NESTICLE.EXE from DOS.zip. The protected-mode program prints its own help and returns to DOS.
No game image is needed.
WIN32.zip supplies edit.exe for L4 and L5 and madshow.exe for native GUI use.

L1 owns NTDOS and separately owns all live NTVWM checks. L2 owns WOW
and the inseparable DOS/WOW scenarios. Fixture preparation follows the
selected gates. See the [ordered rebuild](../docs/etc/operations/t519-integration-suites.md#s11-ordered-user-journeys).

The [registry](environment-requirements.json) assigns each gate once.
Medium combines L0–L4, Large combines L0–L5. Per-tier ActiveMs merges
overlapping intervals including cleanup. SpanMs also includes gaps.
Both exclude receipts retained from earlier attempts. Do not sum across
tiers. The Windows 3.x mode report times five profiles covering eight starts.
L4 unpacks ewin30, ewin31 and pwin32 from assets/setups and verifies
in-place windows-setup media round trips around original SETUP on DOS 6.22. One
installation per required version uses one execution slot. Its install
receipt records time separately from the consuming gates. The overall
elapsed time includes prerequisites. Cold runs add APPLY, UNAPPLY, APPLY
and full Setup. Both paths then boot each writable C drive once in place.
Windows 3.0 runs real, standard and enhanced modes. Windows 3.1 and Chinese
3.2 run standard then enhanced. The 3.1 display variants, DDE, profile,
audio and dual editors share the session. Keep normal Windows changes. L3 owns early Windows media reversal.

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
| dos-shell | Interactive COMMAND on Console and Window, directory and environment, recovery and exit. Separate NTVWM terminal, GUI, x86 and x64 carrier checks |
| basic-tools | Tool CLI and infrastructure. WINPATH updates standalone files and restores originals without booting a guest. |
| win30, win31, win32 windowed editors | Applicable Windows modes, returns to DOS 6.22 and enhanced dual editors |
| win16-desktop | Shared WOW desktop and recovery during service loss |
| win16-interop | WINOLDAP, x86 and x64 command batches, DOS stub and WOW callbacks |
| patch-relocation-95 | 9x hives and shell links, 9x media round trips |

Medium uses the owner ZIPs above and assets/setups/MIDIMAP.CFG from the configured installation.
Each selected tier declares its own inputs. The queue expands the union once
under its owned output and supplies private copies to mutable guests. L0
classifies real DOS and Win16 binaries. L1 uses DOS.zip, L2 uses WIN16.zip,
and L4 uses the selected MS-DOS kits and test programs. L4 and L5 use DOS.zip and WIN32.zip for
editor sessions. Cold 95 uses the completed 3.1 installation and the original pwin95 kit.
The hot gate needs neither input.

### Win9x startup audio

Each Windows 95, 98 and Me editor gate records startup audio on the installed
disk with the original WAV enabled. The x64 observer streams levels through
stdout. Compare the samples in memory. A completed capture releases the
shared recording resource, while the editor gate keeps its slot and must
still pass all audio, input and shutdown assertions.
The worker loopback records first-channel RMS every 10 ms. Compare the
audible span within 120 ms of the source WAV and require a 20-segment cosine
similarity of at least 0.95. Reject any interior bin below 5 percent of
both neighboring 100 ms medians. This measures gross interruptions and
truncation, with no claim of sample accuracy or normal guest shutdown.
Win95 and Win98 also check the live 8-bit screen DC and play WAV and
MIDI twice each, verifying MCI results and rendered tones separately.

### Broker instance regression

The RPC gate uses two nonzero instance IDs against one physical package.
The authenticated fixture holds both connections, checks application and
protocol rejection, stops one service and proves independent reconnection.
Do not select the user's default endpoint for live tests. Use the existing
console observer option --observe-run16-id N for a controlled root launch.
Selection alone gives no permission to terminate a process. Keep mutating
fixtures in owned physical stages and use process handles for teardown.
