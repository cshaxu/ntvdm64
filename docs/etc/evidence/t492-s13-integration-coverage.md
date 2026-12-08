# T492 S13 release integration coverage

The current priority is to establish and close the coverage gaps. The
[unfiltered P5 receipt](t492-s13-p5-full-verification.json) is the runtime
baseline. The [DIR audit](t492-s13-integration-execution.md#dir-audit)
records callers and candidate dispositions. A Full witness must verify
behavior of the named component or its consumed output. Manifest identity,
fixture presence, provider units and alternate-package experiments have
their own evidentiary scope.

## Host release images

The 13 rows come from `assets/release/release-manifest.json`.

| Image | Verified in P5 Full | Remaining work or focused candidate |
| --- | --- | --- |
| NTVDMD.DLL | Published image identity | Full gate `ntvdmd-live` now passes in a targeted run with the same release. The worker loaded the DLL, received the debug event and completed register writeback and MEM. |
| VJOY.DLL | Published image identity | P11 `dos-vdd-devices` performed guest gameport I/O, observed byte FF and matched the actual VJOY load path in the staged DOS worker. Joystick button and analog timing remain owner unit coverage. |
| VCDEX.DLL | Published image identity | In the same DOS worker, MSCDEX enumeration returned zero on a host with no CD-ROM-class drive and the exact released VCDEX load path was observed. Drive and TOC positives remain focused in `verify-win16-shell-hook-probe.mjs` and require an optical fixture. |
| run16.exe | DOS command, native launch, and DOS4GW real graphics | Map representative routing and completion assertions to final gates. |
| ntsrv.exe | RPC admission/rejections, actual session management and retirement | Preserve request and lifecycle witnesses in the final suite. |
| ntcon.exe | Console/Window command execution and nested window handoff | Preserve input, display and console return assertions. |
| ntvdm.exe | Real DOS, WOW and Windows guest execution including DOS4GW | Keep execution and normal/failure cleanup assertions. |
| ntvwm.exe | Native editor return, native request and managed frontend processes | Preserve launcher/target and handoff evidence. |
| ntmon.exe | Published image identity; the session-management gate runs `monitor-rpc-test.exe` | Full gate `native-monitor` now passes in a targeted run with the same release. Actual WIN64 Console tree, ESC and exit 0 were verified. The Window input witness stays focused and the live RPC tree stays separately covered. |
| WOW32.DLL | Real WinMine/SOL/WRITE windows and WINOLDAP native launch | Map distinct live crossings, including the focused shared Clipboard scenario. |
| VDMREDIR.DLL | Published image identity | Full gate `dos-redirector-netapi` passed in P8. The DOS probe exercised the local user-name request through the redirector and emitted `NETAPI-OK` without recording the user name. Pipe and remote provider cases remain focused. |
| nthook32.dll | Published image identity | P10 `mixed-batch-hooks` observed both 32-bit native children with the DLL loaded and the expected exit status. |
| nthook64.dll | Published image identity | The same `mixed-batch-hooks` run observed 64-bit hook loading in three native invocations, nested return and continuation. |

The P5 unfiltered run confirms representative behavior for six host images.
Four further Full gates passed when selected with all units in P7, P8 and
P10, bringing standard-entry evidence to eleven host images. The remaining
two images, VCDEX and VJOY, passed together through the standard entry in P11.
All thirteen host images now have selected or unfiltered standard-entry
evidence. Individual contract gaps can remain on a row with a confirmed witness.

## Addon release images

The 23 rows come from `assets/release/addon-manifest.json`. All 23 already
have default unit witnesses from S12.

| Image | Verified in P5 Full | Remaining work or focused candidate |
| --- | --- | --- |
| MOUSE.DRV | Desktop preparation and boot | Prove actual pointer movement, press and release with the selected driver, including a distinct early Windows loader. |
| COMPAT95.SYS | Twelve DOS version, register/FLAGS and provider-presence records | Preserve the separate original, active and SETVER-conflict configurations. |
| MLTITASK.386 | Guest configuration and boot profiles | Verify actual loaded driver and command submission/completion using the existing scheduling/launch matrix. |
| INSIGNIA.386 | Guest configuration and boot profiles | Verify actual loaded driver and VM/mouse handoff using a live guest. |
| SFTCON.SYS | Default unit evidence | P8 `dos-install-drivers` observed the real SFT behavior with the driver installed, plus the distinct missing-provider phase with KRNLEXEC still present. |
| KRNLEXEC.SYS | Guest configuration and boot profiles | P8 `dos-install-drivers` observed three successful EXECs with the expected child status, flag consumption and failed EXEC behavior. The no-driver control emitted its failure record and returned 1. |
| RMMCMP95.386 | Guest configuration and boot profiles | P9 selected `win95-desktop-audio` observed live DDT and list query counts from the released adapter. Four-profile coverage stays focused in `verify-win95-rmm.mjs`. |
| IOSCMP95.386 | Guest configuration and boot profiles | The same Win95 session witnessed one publication of the resident TSR table and intact canaries from the adapter's runtime diagnostic. |
| PDBCMP95.386 | Guest configuration and boot profiles | The same session witnessed full readiness, zero faults and positive PSP service use under the DOS prompt and desktop workload. |
| FATADD.SYS | DOS boot/device variants and Win95 mapped-drive workload | Preserve positive and missing/duplicate configuration results. |
| FATADD.DLL | Real DOS and Win95 multi-volume file witnesses | Preserve VDD-backed file access and missing-provider control. |
| LFNCMP95.386 | Guest LFN behavior exists in Full | Attribute a representative actual request to this VxD. The generic `verify-guest-lfn.mjs` gate has no explicit driver identity assertion. |
| LFNCMP95.DLL | Guest LFN behavior exists in Full | Establish actual paired VDD registration and request/result evidence. The focused DLL dispatch fixture covers a separate boundary. |
| PEHOOK16.EXE | Default unit evidence | Verify an early Windows operation reaches host PE execution and returns through the published addon. |
| HASH.EXE | Produces physical runtime stage hashes; teardown independently checks them | Keep one real package consumer; format and streaming permutations stay in units. |
| CAB.EXE | Default unit evidence | Use Win95 setup media patching and member readback as the setup integration witness. |
| GRP.EXE | Default unit evidence | Use Win31 setup Program Manager group creation and consumed group readback. |
| INI.EXE | Guest launch profile and driver policy consumed by real desktop runs | Keep configuration outcome and live launch tied together. |
| LNK.EXE | Default unit evidence | Verify an actual consumer uses a generated link, or record the supported release boundary when no maintained product consumer exists. |
| SZDD.EXE | Default unit evidence | Find the supported media workflow and verify decompressed output consumed there. |
| PIF.EXE | Prepared launch PIF readback and real desktop execution | Preserve actual mode selection and downstream launch. |
| WINPATH.EXE | `prepareGuestProbeCopy` uses path discovery for installed guests | Keep successful relocated boot and verify the chosen path against the actual copy. |
| REG.EXE | Default unit evidence | Use a real supported registry-hive workflow with independent consumer readback. |

The P5 unfiltered run confirms seven addon Full witnesses, comprising three
driver images and four utilities. P8 adds two driver witnesses verified in a
selected run and P9 adds three in the shared Win95 desktop session. Eleven
remaining images need stronger
behavioral evidence or an explicit, evidence-based decision on their
appropriate focused integration scope. A shared scenario can validate
several images when its output proves each named boundary.
