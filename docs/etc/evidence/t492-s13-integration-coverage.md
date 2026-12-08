# T492 S13 release integration coverage

The [unfiltered P5 receipt](t492-s13-p5-full-verification.json) is the
intermediate runtime baseline. The [DIR audit](t492-s13-integration-execution.md#dir-audit)
records callers and candidate dispositions. A Full witness must verify
behavior of the named component or its consumed output. Manifest identity,
fixture presence, provider units and alternate-package experiments have
their own evidentiary scope.

## Host release images

The 13 rows come from `assets/release/release-manifest.json`.

| Image | Verified in P5 Full | S13 witness and focused boundary |
| --- | --- | --- |
| NTVDMD.DLL | Published image identity | Full gate `ntvdmd-live` now passes in a targeted run with the same release. The worker loaded the DLL, received the debug event and completed register writeback and MEM. |
| VJOY.DLL | Published image identity | P11 `dos-vdd-devices` performed guest gameport I/O, observed byte FF and matched the actual VJOY load path in the staged DOS worker. Joystick button and analog timing remain owner unit coverage. |
| VCDEX.DLL | Published image identity | In the same DOS worker, MSCDEX enumeration returned zero on a host with no CD-ROM-class drive and the exact released VCDEX load path was observed. Drive and TOC positives remain focused in `verify-win16-shell-hook-probe.mjs` and require an optical fixture. |
| run16.exe | DOS command, native launch, and DOS4GW real graphics | `Console-17`, `native-gui` and `dos4gw-nesticle` observe routing and execution completion. |
| ntsrv.exe | RPC admission/rejections, actual session management and retirement | `rpc`, `session-isolation` and `retirement-wiring` retain request and lifecycle witnesses. |
| ntcon.exe | Console/Window command execution and nested window handoff | `Console-17`, `Window-17`, `nested-window-handoff` and `cooked-return` retain input, display and console return assertions. |
| ntvdm.exe | Real DOS, WOW and Windows guest execution including DOS4GW | `dos4gw-nesticle`, desktop gates and `retirement-wiring` verify real execution, shutdown and cleanup. |
| ntvwm.exe | Native editor return, native request and managed frontend processes | `modern-edit-return`, `native-gui` and `nested-window-handoff` verify native launch and front-end handoff. |
| ntmon.exe | Published image identity; the session-management gate runs `monitor-rpc-test.exe` | Full gate `native-monitor` now passes in a targeted run with the same release. Actual WIN64 Console tree, ESC and exit 0 were verified. The Window input witness stays focused and the live RPC tree stays separately covered. |
| WOW32.DLL | Real WinMine/SOL/WRITE windows and WINOLDAP native launch | `wow-frontiers`, `wow-native-launch` and `wow-sol-options` retain distinct crossings. The shared Clipboard scenario remains focused. |
| VDMREDIR.DLL | Published image identity | Full gate `dos-redirector-netapi` passed in P8. The DOS probe exercised the local user-name request through the redirector and emitted `NETAPI-OK` without recording the user name. Pipe and remote provider cases remain focused. |
| nthook32.dll | Published image identity | P10 `mixed-batch-hooks` observed both 32-bit native children with the DLL loaded and the expected exit status. |
| nthook64.dll | Published image identity | The same `mixed-batch-hooks` run observed 64-bit hook loading in three native invocations, nested return and continuation. |

The P5 unfiltered run confirms representative behavior for six host images.
Four further Full gates passed when selected with all units in P7, P8 and
P10, bringing standard-entry evidence to eleven host images. The remaining
two images, VCDEX and VJOY, passed together through the standard entry in P11.
All thirteen host images have representative evidence in the unfiltered P12
run. Focused paths remain in scope when their contracts or prerequisites differ.

## Addon release images

The 23 rows come from `assets/release/addon-manifest.json`. All 23 already
have default unit witnesses from S12.

| Image | Verified in P5 Full | S13 witness and focused boundary |
| --- | --- | --- |
| MOUSE.DRV | Desktop preparation and boot | The focused Win95 scheduling run verified release driver bytes, actual pointer movement and press/release in both configurations. The early Windows loader remains a distinct focused boundary. |
| COMPAT95.SYS | Twelve DOS version, register/FLAGS and provider-presence records | Preserve the separate original, active and SETVER-conflict configurations. |
| MLTITASK.386 | Guest configuration and boot profiles | The focused Win95 pair verified the same native child and return with MLTITASK disabled/enabled. Guest heartbeat stopped and resumed without the driver, and continued with it. Retain the two-profile differential as one targeted scenario. |
| INSIGNIA.386 | Guest configuration and boot profiles | P12 `win95-desktop-audio` queried the live DOS mouse instance and callback before the fullscreen return, and matched the staged release image. |
| SFTCON.SYS | Default unit evidence | P8 `dos-install-drivers` observed the real SFT behavior with the driver installed, plus the distinct missing-provider phase with KRNLEXEC still present. |
| KRNLEXEC.SYS | Guest configuration and boot profiles | P8 `dos-install-drivers` observed three successful EXECs with the expected child status, flag consumption and failed EXEC behavior. The no-driver control emitted its failure record and returned 1. |
| RMMCMP95.386 | Guest configuration and boot profiles | P9 selected `win95-desktop-audio` observed live DDT and list query counts from the released adapter. Four-profile coverage stays focused in `verify-win95-rmm.mjs`. |
| IOSCMP95.386 | Guest configuration and boot profiles | The same Win95 session witnessed one publication of the resident TSR table and intact canaries from the adapter's runtime diagnostic. |
| PDBCMP95.386 | Guest configuration and boot profiles | The same session witnessed full readiness, zero faults and positive PSP service use under the DOS prompt and desktop workload. |
| FATADD.SYS | DOS boot/device variants and Win95 mapped-drive workload | Preserve positive and missing/duplicate configuration results. |
| FATADD.DLL | Real DOS and Win95 multi-volume file witnesses | Preserve VDD-backed file access and missing-provider control. |
| LFNCMP95.386 | Guest LFN behavior exists in Full | P12 `win95-desktop-audio` observed one driver request and one successful operation from a real Win95 Win32 caller in the shared desktop session. |
| LFNCMP95.DLL | Guest LFN behavior exists in Full | The same call used the published Unicode adapter and verified its exact long name and content independently on the host. Codec, lifetime and concurrency cases stay focused in the existing LFN suite. |
| PEHOOK16.EXE | Default unit evidence | [T493 S1](t493-s1-win101-launch.md#reuse-of-the-runtime-commandcom) qualifies the current addon SHA-256 on Win1.01 and Win2.03, with actual native Calculator launch and a responsive Executive menu afterward. The runtime packages are recorded in that review. Treat this as focused addon evidence, separate from S13 Full results. |
| HASH.EXE | Produces physical runtime stage hashes; teardown independently checks them | Keep one real package consumer; format and streaming permutations stay in units. |
| CAB.EXE | Default unit evidence | Focused installed-media preparation reused the released CAB tool and checked 1968 actual members, preserved compressed streams and exact rollback. Keep the media-specific recovery matrix targeted. |
| GRP.EXE | Default unit evidence | Focused relocation passed with the released tool editing a copy of an installed MAIN.GRP. WINPATH consumed it, and GRP read back the relocated item and verified exact undo. |
| INI.EXE | Guest launch profile and driver policy consumed by real desktop runs | Keep configuration outcome and live launch tied together. |
| LNK.EXE | Default unit evidence | Focused relocation passed using a link created by the release tool, consumed by WINPATH and read back with exact target, working directory, icon and arguments. |
| SZDD.EXE | Default unit evidence | The existing default suite already uses Windows `expand.exe` as its independent consumer. The released binary passed six byte-exact round trips and missing-source/existing-output controls. No separate guest launch is required. |
| PIF.EXE | Prepared launch PIF readback and real desktop execution | Preserve actual mode selection and downstream launch. |
| WINPATH.EXE | `prepareGuestProbeCopy` uses path discovery for installed guests | Keep successful relocated boot and verify the chosen path against the actual copy. |
| REG.EXE | Default unit evidence | Focused relocation passed with the released tool and a real Win95 hive source. WINPATH consumed REG output, relocated string data while preserving binary data, and its registered-root result matched independent REG readback. |

The P5 unfiltered run confirms seven addon Full witnesses, comprising three
driver images and four utilities. P8 adds two driver witnesses verified in a
selected run and P9 adds three in the shared Win95 desktop session. The
focused setup/relocation workflows and native expand consumer establish five
more actual addon boundaries. The Win95 scheduling pair and the existing
early-Windows release qualification establish three further focused
boundaries. P12 covers the remaining three images in a single Win95 session.
All 23 have direct behavioral or consumed-output evidence across these runs.
The first unfiltered P12 run included all 30 S12 gates and the seven additional
gates, completed in 595.810 seconds, and confirmed the shared desktop and
relocation witnesses. The [execution record](t492-s13-integration-execution.md#full-scheduling-measurement)
separates Full, required unit and focused evidence.

The [final unfiltered receipt](t492-s13-final-verification.json) confirms
all 37 gates and both shared desktop sessions in 548.842 seconds.
