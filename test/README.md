# Test scope and dependencies

Tests are classified by what they establish, not the number of components or
processes they touch. Auxiliary files are not extra test cases.

See the [directory boot integration](integration/vdmboot/README.md) for the
optional original DOS 6.22 inputs and mandatory addon tests.

## Scripted setup

Follow the [execution rule](../docs/rules/EXECUTION.md#mandatory-host-delivery-entry).
Runners supply repeatable fixture setup and cleanup. The WOW controls
runner sets the existing MVDM_OBSERVER_PRIVATE_DESKTOP flag for its
children and checks the button focus probe's private_desktop=1 marker.
The probe owns the Win32 desktop handle. No foreground desktop switch
or manual focus preparation is required.

Standalone Small releases its fresh slot. Standalone Medium and Large
release only their Full directory and preserve the pending publication.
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

Run the x86/x64 CTest unit registrations with
`node test/support/unit/verify-unit-ctest.mjs --output-root build/<fresh-unit-result>`.
This builds the registered unit targets with the existing cached presets,
excludes the labeled desktop integration tests, and records per-case,
build and execution times. The separate fixture runners described below
have additional cases outside CTest.

Use `tools\test.cmd small ID` for a fresh standalone unit run.
For delivery follow the [operator procedure](../tools/README.md#host-delivery).
It runs the CTest registrations, both component fixture catalogs,
and the test-tool self-tests under `test/support`. Each self-test runs once
in the host Node process and is reported separately from x86/x64 product
coverage. The checkpoint records phase times, component totals, slow cases
and the explicit classification of excluded cases. Product verification runs
the same unit suite once before its integration gates. `--only-gates`
selects the integration scope and leaves the unit selection intact.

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
Tool unit tests follow the tool tree in `test/tools` and tool integration tests live in `test/integration/tools`.

For instance selection, staging or broker ownership changes, run the focused
regression with `node test/tools/build/Test-PackageStage.mjs --build-root build/package-stage-check`
using a fresh output directory, built native tools, the x64 console startup
observer and `assets/release`. The test replays missing broker image paths
with a retired PID, a still-listed PID and a failed second enumeration.
It also starts a private broker with an explicit instance ID and checks safe cleanup under
`O:\tmp\n64`. This standalone test runs outside the timed Full matrix.

`integration/` owns entrypoints that actually start the selected product,
exercise real RPC/worker/frontend/guest behavior and inspect its output or
completion. Original guest binaries remain immutable. Independent test guests
and observers are stimulus/measurement dependencies, not substitute providers.

### Installed Windows sources

For the real installed Windows gates in `tools/audit/Invoke-ProductVerification.mjs`,
use the following prepared installations on the Windows test host.

| Guest | Default source directory | Full runner override | Gates using the source |
| --- | --- | --- | --- |
| Windows 3.0 | `O:/W30` | `--win30-install-root` | Enhanced-mode desktop and DOS fullscreen round trip |
| Windows 3.1 | `O:/W31` | `--win31-install-root` | Standard and enhanced desktops, enhanced-mode audio and DOS fullscreen round trip, Program Manager group relocation, windowed editors |
| Windows 95 | `O:/W95C/WINDOWS` | `--win95-install-root` | Desktop and audio, DOS fullscreen round trip, FATCMP95, registry-hive relocation |
| Windows 98 | `O:/W98C/WINDOWS` | Default root | Installed-system NLS test and targeted windowed editors |
| Windows Me | `O:/WMEC/WINDOWS` | Default root | Targeted windowed editors and startup audio |

All five installations support the following explicit Medium selection. Use
a fresh RUN with a matching published delivery. Select one name to run one
guest. Full retains the independent NTDOS win31-windowed-editors gate.
Its 3.0, 95, 98 and Me counterparts remain targeted only.

Full also runs win30-vdmboot-windowed-editors, win31-vdmboot-windowed-editors
and win32-vdmboot-windowed-editors serially. Provision `build/fixtures/vdmboot/`
with subdirectories 30, 31 and 32 from the respective S9 installed DOS 6.22 disk roots, including
END.COM. These are Windows 3.0, 3.1 and Chinese 3.2. Each run copies its
source into a private boot stage, installs the published INSIGNIA and
MLTITASK pair there and launches VDMBOOT.COM with VDMFAT.DLL. WIN /3 must
return to the DOS batch before the worker can report success.

Full continues on win95-vdmboot-windowed-editors,
win98-vdmboot-windowed-editors and winme-vdmboot-windowed-editors.
The installed disk roots are `build/fixtures/vdmboot/`
followed by `95`, `98` or `me`. Keep these read-only and independent of
the NTDOS installations above. Provision entire installed Chinese
directory-boot disks, including the original Windows COMMAND.COM and
LOGOS.SYS, from the S10 95 installation and the DBT46 and DBT47 reference
disks. Use SPC486. The test operates only in an owned short-path copy.
See the [runtime contract](integration/vdmboot/README.md#windows-9x-runtime).

```cmd
tools\test.cmd medium RUN win30-windowed-editors,win31-windowed-editors,win95-windowed-editors,win98-windowed-editors,winme-windowed-editors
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

Use the directory containing the installed `WIN.COM` and `SYSTEM.INI`, with
`SYSTEM.DAT` also required for Windows 95, 98 and Me. For a focused desktop, audio or
private-drive runner, pass the same installation as `--install-source`.
Use `O:/tmp/n64` for guest and media fixtures. DOS runtime packages use
`O:/tmp/n64/0 through O:/tmp/n64/f`. Use `w101`, `w203`, `w30` and `w31` under `O:/tmp/n64` for Windows 1.01,
2.03, 3.0 and 3.1 test installations. Use the unsuffixed name first.
Only a live reservation permits the next decimal suffix (e.g. `w31`,
`w311`, `w312`). Reclaim abandoned owned slots before copying. Keep
setup media, build fixtures and evidence separate from installations.
The W95C, W98C and WMEC tests map guest C: to
`O:/tmp/n64/w95c`, `O:/tmp/n64/w98c` and `O:/tmp/n64/wmec` respectively.
Join owned processes and remove these copies on success
or failure after retaining concise evidence; original installations remain
read-only. Source and logs stay in the task build directory.
The shared stage planner overwrites matching runtime files in place within
a batch and removes obsolete inputs. Retire results and the active marker
in place under the exclusive lease. Do not rename the directory while
readers can still hold an input open. Clear parked packages on batch exit.
Cases that attest immediate physical removal use removeOnExit.
Only live owners justify extra slots. Recover abandoned slots by checking
their ownership records and directory IDs. Refuse ambiguous contents.
Windows test runners use an exclusive delete-on-close handle for liveness
and an atomically replaced JSON receipt for recovery. A receipt alone
does not indicate a live owner. Keep both under build/current.
The Win31 LocalDirectoryControl diagnostic requires a physical system-drive
witness and is disabled. Mapped guest drives do not exercise that control.
Mapped tests copy the installed drive and verify SYSTEM.DAT and USER.DAT
before boot. The PIF program, current directory and batch use `C:\WINDOWS`.
CONFIG.NT and AUTOEXEC.NT are host inputs in the private WINDOWS/PATCH.
Only a legacy native-path fixture may need equal-length relocation within
the scratch root. Leave `--probe-install-root` and `--win95-probe-root`
unset for automatic drive allocation. Keep source paths and the product
manifest digest with the results. If a default is missing, select an approved
alternate explicitly or record the gate as blocked.

Win1.01 and Win2.03 setup tool tests use the constructed fixtures described
above. DOS and Win16 media from the audited `assets/winnt.zip` are supplied
separately through the staged runtime package.

A few examples of the distinction:

- `integration/ntsrv/verify-service-fixtures.mjs`: the 50 unique service scenarios
  formerly selected across this runner and the Console-close runner. Uses the
  private-desktop observer for native Console/window subcases; this is not
  real guest acceptance. Its receipt distinguishes failed and unexecuted cases.
- `integration/verify-frontend-transport-contracts.mjs --only console-client-test`
  selects the Console callback, hung-callback and pipe-error contracts. The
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
Node runners. Use `integration/run-prepared-windows-desktop.mjs` for an isolated,
prepared desktop profile. `--windows95 1` selects Windows 95, and
`--win95-exit-boundary 1` accepts its recorded exit-1 boundary.
Use the Win31 setup modes and Win95 launch matrix runners for scheduling and
mouse checks. The S44 witness runs through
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

[Environment requirements](environment-requirements.json) classifies every
Full/Product gate and the standalone interactive test families. Labels are
capabilities, not a blanket requirement to use RDP:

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
incomplete. Guest startup inherits wave-output when Win31 SYSTEM.INI enables
sound; the current Win95 fixture retains SB/MIDI and requires it too.
Standalone guest startup, guest audio and shared Clipboard entrypoints use
the same preflight. Other interactive family entrypoints must apply their
listed capabilities before execution; pure provider mocks need no RDP label.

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

`tools\test.cmd large ID` builds the test dependencies and runs the complete
product regression contract against the matching publication. Medium adds
task-selected integration gates to the same unit checkpoint. Component CMake targets and focused runners
select unit contracts. Existing source/argument requirements are authoritative;
this directory is not a suite that should be executed by importing every file.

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

Run the AMD64 frontend fixtures with the existing x64 cache and observation tools.

```cmd
node test/integration/observation/verify-native-frontend.mjs --native-build build/.ninja/msvc-x64-release/frontend --log-root build/frontend-check
```

The native frontend smoke command covers the local window controls and frame
failure. The Console transport and handoff cases use
`test/integration/verify-frontend-transport-contracts.mjs`; add
`--expanded-backend` for the text handoff.
The bounded NTCON pointer, keyboard-layout reply and video dispatch cases use
the `ntcon-dispatch` unit profile. The synthetic mouse record case uses
`ntcon-local-input`. Both profiles can run without a private desktop.
The corresponding NTVWM units use `ntvwm-next-command` for command ownership
and `native-input-geometry` for dispatch with controlled Console boundaries.
The `softpc-text-video` profile checks the MVDM Host provider against
synthetic EGA data. The Compat `softpc-text-video-binding` CTest case checks
registration and forwarding with a controlled provider.
The `compat-relative-mouse-bridge` CTest case covers relative-motion scaling,
route isolation and queue pressure with a controlled IRQ boundary.
Win95 loader runs produce the input for the offline
`integration/observation/verify-win95-paging-result.mjs` comparator.
The `wow-start-glass-forwarding` unit profile covers the Compat forwarding
contract. The `wow-start-glass` x86 fixture covers the actual private desktop.

The System32 staging suite exercises worker input rejection. Supplying its native
frontend and monitor selections also exercises their package input rejection.

The CPU, BIOS and EMS guest suite uses `test/integration/verify-cpu-guest-programs.mjs`.
Pass `--workload all` for the complete workload matrix or select one workload by name.
Provide `--package-root`, `--observer` and a fresh `--build-root`. The ALU reference
generator is built through the existing fixture target unless `--oracle` is supplied.

Use `node test/support/unit/verify-host-object-fixtures.mjs --suite all --output-root build/host-object-check`
for the native BASE, DEM, DPMI, redirector, painter and guest-memory fixtures.
Select a target by suite name or use `--suite redirector-family` for the lifecycle and provider group.

Use `node test/integration/observation/build-win95-probe.mjs --kind all --output-root build/win95-probes`
to build and check Win95 diagnostic images. Select loader, menu, dos_restart or bootlogo for one probe.

Use `node test/integration/verify-wow-diagnostic-cost.mjs callback --build-root build/wow-cost --observer <observer>`
for the instrumented WOW callback workload. It checks installed images against the release manifest.
Select an independent installed package for that comparison with `--installed-package-root`.
Use `test/integration/verify-wow-paired-callback-cost.mjs` for the fixed ABBA callback run.

Use `node test/addon/tools-exe/verify-patch-utilities.mjs --suite all --build-root build/patch-utilities` to check PIF, HASH and SZDD. The individual suites are `pif-hash`, `pif-root` and `szdd`.
The default unit checkpoint invokes the deterministic addon suites with cached
products from the current checkout. It records addon runs, architectures and
executable hashes in the same unit receipt as the host contracts.

Use `test/integration/verify-win31-groups.mjs` with Node to check configured program groups or GRP byte edits. Run `node test/integration/tools/win-path/verify-relocation.mjs packages --bin assets/release --out build/<short-name> --win31-fixture <installed-copy> --win95-source <hive-directory>` for Win30, Win31, Win32 and Win95 CMD apply and rollback. Add `--win30-fixture` for a separate Win30 source. Use a short output directory because legacy PIF fields limit the length of relocated paths. The same runner has `ini`, `link`, `multisz`, `registry`, and `win30` subcommands for focused checks.

After the cached product build, run `node test/integration/tools/build/verify-build-tools.mjs --suite all --output-root build/check-build-tools` for the font and C-VID generator tests and the x86 product TIB map/COFF checks.

To rebuild the Win1.01 control fixtures using the current worker cache, run `tools/build-fixtures.cmd x86 win101-control-fixtures build/.ninja/msvc-x86-release/worker`.

For the current guest INI contract, run `tools/build-addon.cmd ini` and then `node test/addon/tools-exe/ini/verify.mjs --tool build/.ninja/addon/ini/ini.exe --out build/check-ini`. The driver staging integration is `node test/integration/tools/guest-ini/verify-driver-policy.mjs --tool build/.ninja/addon/ini/ini.exe --out build/check-driver-policy`.
For standalone GRP, LNK and PIF contracts, run `node test/addon/tools-exe/verify-formats.mjs grp|lnk|pif --tool <exe> --out build/<new-directory>`; the `grp` case takes `--source <tagless-grp>`.

Use `test/addon/tools-exe/reg/verify-layout.mjs` for REG layout contracts. Its
`batch` selector expects a Win3.1 REG.DAT file via `--win31` and a Win95 hive
directory via `--win95`. Use `test/integration/tools/win-path/verify-win95-relocation.mjs`
for WINPATH's standalone Win95 relocation contract. The publication integration
is `node test/integration/tools/addon-publication/verify-addon-publication.mjs --run-root build/<new-directory>`.

Run `node test/integration/verify-win16-guest-contracts.mjs --case CASE --package-root PACKAGE --observer OBSERVER --build-root build/win16-case` for DC, raw spool, HDC printing, or dialog checks. Case names are `dc`, `raw-spool`, `print`, `dialog` and `common-dialog`. For Win95 RMM, use `node test/integration/verify-win95-rmm.mjs --package-root PACKAGE --install-source WINDOWS --output-root build/win95-rmm`. The copied installation is checked with DOSONLY 0/1 and multitask disabled/enabled.

For Win95 DOSONLY routing run `node test/integration/multitask/verify-win95-guest-only.mjs --package-root PACKAGE --install-source WINDOWS --observer OBSERVER --output-root build/win95-guest-only`. Supply `--reject-native-image` to validate a pinned AMD64 DOS refusal stub.

The DDEML runner takes an explicit `--ddeml-image` and `--expected-ddeml-sha256` for the approved app-local input.

Use the Node integration runners for `verify-wow-host-attach-failure` (explicit diagnostic WOW32 package
and SHA256), `verify-ntvdm-export-live` (explicit VDD test DLL), `verify-win16-directory-probe`
(the independently assembled `DIRP.EXE` and free Z:), and `verify-win101-mouse-driver-guest`
(Mock or Real fixture from `build-mouse-driver-fixtures.mjs`). For VGA cursor disable/enable use
`verify-dos-frame-publication.mjs --case Registers --display Window` with the wire observer.

For DIRECT task trace checks, use `node test/integration/verify-direct-task-trace.mjs --package-root PACKAGE --observer OBSERVER --monitor-rpc MONITOR --log-root build/direct-trace --case All`. For the native CMD chain, use `node test/integration/verify-native-hook-chain.mjs --runtime-root PACKAGE --observer OBSERVER --window-observer WINDOW_OBSERVER --native-machine I386 --log-root build/hook-chain`. Repeat with `AMD64` to exercise the native 64-bit route.

Use `test/integration/verify-dos-observation.mjs` for DOS EXEC, PSP reuse, TSR and root completion checks. Build the authored inputs with `tools/build-fixtures.cmd x64 dos-observation-probes` and supply the resulting observation fixture directory as `--probe-root`. The optional `--monitor-ui` captures the live NTMON main view and task modal in both BMP and PNG.

Use `test/integration/multitask/verify-win31-setup-modes.mjs` for the installed Win3.1 DOSONLY, prompt scheduling and fullscreen controls, or `test/integration/multitask/verify-win95-launch-matrix.mjs` for the four Win95 launch profiles. Both accept `--package-root`, `--install-source`, `--observer` and `--output-root`. Use `--dos-reentry 1` for the DOS reentry scheduling pair. The Win95 runner also accepts `--native-scheduling 1` or `--restart-check 1`.

Run `node test/integration/observation/verify-owned-guest-cleanup.mjs --output-root build/<fresh-directory>` to check owned setup-copy cleanup and witness retention. The shared cleanup runs the Windows Script Host WMI query to detect live processes referring to the copy.

For guest XMS checks, use `node test/integration/verify-xms-block-guest.mjs --package-root PACKAGE --observer OBSERVER --output-root build/xms-guest --case All`. The observer pins the worker before releasing each invalid-transport probe.

For the unified MOUSE.DRV, use `verify-win31-mouse-mocks.mjs --case all`
under test/integration with --driver-build, --package-root, --observer
and --build-root. It runs five COMs including real DOSX. For Win3.1
pass --mouse-only 1 to the setup modes runner for both USER modes
without the preceding DOS scheduling exercise. Keep the default
scheduling matrix separate. For an owned Win9x desktop run
`test/integration/observation/verify-w9x-mouse.mjs` with --package-root,
--install-source (the WINDOWS directory), --observer (private-desktop
console observer), fresh --output-root, --mouse-driver (published DRV)
and --multitask 0 or 1. Use SPC486 for Me. Preserve the output on
failure. Check the observer report and the USER position/button
receipts MREADY, MDOWN and MUP before counting a successful exit.

For DOS window mouse checks, use `node test/integration/verify-window-mouse.mjs --package-root PACKAGE --observer OBSERVER --output-root build/window-mouse`. Use `--only` with a comma-separated case list for a subset.

For WOW idle and retirement, use `node test/integration/verify-wow-idle-shared.mjs --package-root PACKAGE --observer OBSERVER --build-root build/wow-idle --case CASE`. The cases are `cbt`, `dialog`, `separate`, `lifecycle`, and `shared`. The worker cases accept `--build-only 1` for fixture production without launching a guest.

For WOW application interaction, use `node test/integration/verify-wow-app-interaction.mjs --package-root PACKAGE --observer OBSERVER --build-root build/wow-app --case sol` or select `--case dialog --mode MODE --guest APP.EXE`. The dialog modes are `notepad`, `progman`, `winmine`, `calc`, `calc-arithmetic`, and `write`. Private desktops are the default.

For the guest redirector, run `node test/integration/verify-redirector-guest.mjs --package-root PACKAGE --observer OBSERVER --output-root build/redirector --case CASE`. Use `remote` for the native-provider/DOS comparison or `guest-boundary --terminal-observer TERMINAL` for async and NetAPI contracts. `--modes async,async-write,netapi,message` also selects the message case. The async fixture requires its configured local machine name.

For native Console routing, run `node test/integration/verify-native-console-routing.mjs --package-root PACKAGE --observer OBSERVER --output-root build/native-console --case CASE`. Use `redirection` for outer CMD, `host-root --probe HOST_ROOT_PROBE` for host path retention, or `root-console --gui-probe GUI_PROBE --identity-probe IDENTITY_PROBE` for the eight root cases. `--selected-cases` accepts a comma-separated subset of root cases.

For the projected BIOS and keyboard controller unit group, run
`node test/support/unit/verify-host-object-fixtures.mjs --suite keyboard-contracts --output-root build/keyboard-contracts`.

For Win31 enhanced-mode observation, run `node test/integration/observation/observe-win31-enhanced.mjs --observer OBSERVER --package-root PACKAGE --pif WIN.PIF --build-root build/win31-observation` with an isolated prepared PIF and the current native observation tools. Use `--surface-observer PROBE` for window pixels. To forward extra native observer arguments, put them after `--`. Optional diagnostic retention is bounded by `--retain-after-controller-exit-ms`. The runner records an unobserved guest exit as a failure.

Full runs `win31-desktop-audio` and `win95-desktop-audio`. Each starts one
isolated enhanced mode guest, exercises the DOS window/fullscreen roundtrip
followed by WAV and MIDI, checks both MCI logs and endpoint captures, and
observes the final guest exit. The individual `win31-wav`, `win31-midi`,
`win95-wav`, and `win95-midi` gate names remain available with `--only-gates`
for focused reruns. Select `--kind both` in `verify-guest-windows-audio.mjs`
to run the paired audio case directly, with `--fullscreen-roundtrip 1` to
include the desktop controls. Its `wav` and `midi` evidence directories
contain the independent capture, operation and result files.

Use `--paged-guest-snapshot --guest-map <worker MAP>` to collect paging, CPU,
BIOS, and display evidence from the pinned test worker. The MAP's sibling
`ntvdm.exe`, or the path supplied via `--guest-worker-input`, must match the
worker input recorded in the staged runtime manifest. Use
`--quiesced-guest-snapshot` for a briefly paused diagnostic sample. Paused
samples give no timing evidence.

For an explicit offline snapshot of an owned stage, run
`node test/integration/observation/read-ccpu-paged.mjs --pid PID --created FILETIME_HEX --stage STAGE --map MAP --output build/sample.json`.
The creation time comes from the exact process pin. Optional `--freeze`
takes the paused sample; optional `--save-ram` writes the isolated guest
RAM next to the JSON and records any unreadable pages.

For Win31 PATINVERT, use `node test/integration/verify-win31-patinvert.mjs --package-root PACKAGE --install-source WINDOWS --vga-driver VGA.DRV --observer OBSERVER --output-root build/win31-patinvert`. The Mini-Windows VGA input must match the recorded original SHA256.

For Win31 empty INI and Program Manager DDE checks, use `node test/integration/multitask/verify-win31-profile-witness.mjs --witness profile --package-root PACKAGE --install-source WINDOWS --observer OBSERVER --output-root build/win31-profile`. Use `--witness dde` for the DDE probe. Optional `--case` selects the DOSONLY and Windows mode.

For installed Win95 launch configuration, run `node test/integration/tools/setup/verify-win95-launch-profiles.mjs --win95-source WINDOWS --build-root build/win95-launch-profiles`. The runner checks two launch profiles, four no-write controls, and repeated install with original backup preservation.

Use `test/integration/observation/verify-wow-task-lifecycle.mjs` with Node and a fresh `--build-root` to run a named native WOW lifecycle case. The `verify-wow-selected-fixtures.mjs` runner selects the Alias, Subclass, Create, Bitmap, Lock, Input, Class and Cleanup groups. These fixtures verify native and CCPU contracts. Real guest acceptance runs through the integration suite.

Use `node test/integration/observation/build-wow-diagnostic.mjs --kind all --output-root build/wow-diagnostics` to build all WOW diagnostic providers against the current cached WOW32. Use an individual kind to select one provider. The command records distinct diagnostic and normal DLL hashes.

### Win9x startup audio

Full runs win95-startup-audio, win98-startup-audio and winme-startup-audio
serially on fresh private copies of O:/W95C, O:/W98C and O:/WMEC.
Each expects the C:/WINDOWS installation and its original enabled startup WAV.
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
