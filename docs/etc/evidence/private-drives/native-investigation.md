# Private drive map native investigation

Owner authorizes independent worktree implementation. Base411150e5a, branch
codex/private-drive-mapping. Configuration is explicitly under
compat_system_root_w(), not directly beside ntvdm.exe.

Test entry: test/integration/private-drives/run-probe.ps1; compiler entry build-probe.cmd.
Runs are background-owned with120s build and40s process deadlines. All files
and sentinels stay below this worktree build/private-drives. No global SUBST or
DefineDosDevice call is used. Parent host C directory listing remains unchanged.

Observed sequence:

1. x86 NtSetInformationProcess(ProcessDeviceMap) rejects tested handle/union
   and extended sizes with c0000004. Private object creation succeeds.
2. x64 accepts sizeof(HANDLE). Creating C: before binding the directory returns
   successful QueryDosDevice but actual C file lookup still uses host state.
3. Binding the directory before creating C: yields actual mapped sentinel read,
   absence of host C:/Windows, and successful restoration in the x64 process.
   Evidence: probe-x64-pass.log and result-x64-pass.json.
4. Installing the map on a suspended x86 child before loader initialization
   returns success, but child exits c0000034 before its test main completes.
   Evidence: probe-child-loader-failure.log.
5. Waiting for x86 child's ready event, then installing its map and releasing
   go, avoids loader failure but mapped sentinel opens with error2. Child sees
   the expected private C target via QueryDosDevice. Disabling WOW64 filesystem
   redirection on that disposable child thread does not fix it (child exit11).
   probe-child-no-redirect.log/result-child-no-redirect.json retain this negative control.

These are native mechanism tests, not DOS/Win95 acceptance. Production has not
been changed and no package has been published. The x86 query/open mismatch is
an unresolved implementation boundary; neither a successful native call nor
QueryDosDevice alone qualifies as virtual-drive acceptance. Next controls must
separate cross-process attachment, directory lifetime and WOW64 file resolution.

Existing declared PROCESS_DEVICEMAP_INFORMATION is in the registered XP header.
The local pinned original psquery.c Set branch checks Set.DirectoryHandle size;
this was inspection only, no original source was copied or modified.
6. Keep the x64 parent attached until the initialized x86 child attaches:
   actual child CreateFileW reads the private marker, C:/Windows is absent,
   child exits zero, and parent restores its original map. Evidence:
   probe-child-live-owner.log/result-child-live-owner.json.
7. Attach child first, then restore parent before releasing child; also remove
   the WOW64 filesystem-redirection override. Child still reads the marker and
   exits zero. Evidence: probe-child-handoff.log/result-child-handoff.json.
   The outside host C listing remains unchanged in both controls.

These controls isolate a lifetime gap in the earlier failing sequence: keeping
only object-directory/link handles did not preserve effective map resolution
across detaching the last process and attaching another. Continuous process
ownership plus attach-before-detach succeeds. This is a measured requirement,
not a claim that object handles themselves own the kernel's device-map cache.

Correction after reconciling the complete authority set: docs/design/CODING.md
Selective native-width migration admission and docs/design/ARCHITECTURE.md S6
explicitly supersede the older blanket x86 restriction for NTSRV. Actual build
selection tools/build/native-family/service.cmake links NTSRV /machine:x64.
The brief pure-x86-product conclusion was wrong. No new helper is necessary.

8. Remote-only installation succeeds: the controller never switches its own
   map. It waits for child ready, attaches an empty private directory to the
   child, then creates C: within it. x86 child reads the private file and sees
   host C:/Windows absent. Both controller QueryDosDevice and outside host
   listing remain unchanged. Evidence: probe-remote-only.log and
   result-remote-only.json. This is the selected NTSRV installation sequence.

Product integration remains unverified. The newly authored service-owned
private_drives module is not yet selected by production build/startup. It reads
an explicit INI path, validates all configured directories before attachment,
then retains private directory/link handles until the caller reports worker
exit. Its caller must abort guest startup on any error after attachment.
## Service implementation and focused controls

New sources src/ntsrv-exe/drives/private_drives.[ch] are independently authored
product behavior over Windows APIs; no external source bodies were copied.
The native API shape was checked against the previously registered XP headers
and local original psquery/obdevmap sources, inspection only. The original
kernel implementations cannot be linked into a user-mode worker; the owning
modern Windows process/device-map API supplies that mechanism.

NTSRV reads the INI using compat_product_path_w during an authenticated,
reservation-bound DOS/WOW worker Connect. Existing same-access reservation
handles supply the target; there is no arbitrary PID endpoint or new RPC ABI.
Native host workers do not receive this mapping. All configured target paths
are resolved in NTSRV's host view before installing any map. Unknown letters,
empty/relative targets, non-directories and missing directories reject startup.
The process-exit watch holds service references, not the RPC context lifetime.
Non-inheritable worker-local link duplicates preserve the map on service loss;
they are closed by process exit. Partial installation failure aborts startup.

INI syntax follows Windows profile APIs. Absent file or absent Drives section
keeps the existing view. Entries must be a single ASCII drive letter and an
absolute directory path (local drive or ordinary UNC); environment-variable
expansion is not performed. Duplicate letter entries returned by the profile
API are rejected. The section buffer is bounded and truncation is rejected.
No reload occurs inside an existing worker. Additional namespace aliases and
unconfigured drive letters retain their original meanings.

Focused runs under build/private-drives:
- run-2c8289a901994e6cb32e5fecd8d35f03: concurrent controllers 27080/28268,
  x86 children read distinct DWORD markers from their own C roots. Creation,
  write, rename, enumeration, deletion, drive-relative and directory operations
  pass; five invalid-configuration controls fail with expected Windows errors.
- run-e81948e6c5b240109fcce526934df0a3: both children start with C:/Windows
  as current directory. Before rebind, relative win.ini opens through the
  inherited host directory handle even though absolute C is mapped. FAIL/23.
- run-9a6efb7ee9014aedbb8b12d49d503a5e: the same control with the authored
  ntvdm-exe/drives/current_directory helper passes; relative host file hidden.
- run-723271cf70744ec1af64194e780f84b2: service-side owner released before
  child I/O; worker duplicates preserve both map and correct file behavior.
  Both concurrent children exit 0; outside host C listing remains unchanged.

The directory helper captures current drive resolution before Connect. If it
changes, it reopens the current path via extended drive syntax, avoiding the
inherited directory handle; a missing mapped subdirectory falls back to that
mapped drive root. No change is made when drive resolution is unchanged.

Both build compositions select the service module; worker-shell selects the
current-directory helper. Product cached build receipt product-build-3-exit.txt
is 0. Earlier build-1 observer produced a null exit property, and build-2's CMD
redirection accidentally consumed the numeric echo; those are not exit-code
receipts. Build-3 fixes receipt writing and confirms the final cached graph.

These remain native composition tests. No real DOS/Windows guest, nested-worker,
all-drive internal-resource mapping or full product regression pass is claimed.
The current runtime staging uses the archive hash in guest-archive-identity.json
and the existing package UUID/component-hash staging tool. No shared install or
release assets have been modified, and no commit/publication has been made.
## First real DOS contrast

The initial stage entry failed because build-addon's configure step requires
wlink even for the native HASH target. No original/guest binary was altered.
The same project HASH source was compiled with the declared /MT /TC /std:c11
/W4 /WX flags and bcrypt link, then the existing generated staging script ran
successfully (stage-2-exit.txt = 0). All 75 archived member identities and 13
staged component hashes were verified in runtime-validation.json and
runtime-components.json. The package is build/private-drives/runtime.

The existing observation-tools fixture build completed with exit 0. The new
independently authored DRVTEST.COM reads C:/MARKER.TXT, checks C:/WINDOWS is
absent, writes C:/RESULT.TXT, prints DOS-MAP-OK and returns 37. Failure returns
10. Real-run script uses project physical staging, private-desktop observation,
exact package process cleanup and stage removal; it never asks for hand testing.

- dos-428bd91dfcbf43a38bc6826c2a304000, mapped C: FAIL. Run16 exits 1067,
  no result file. This does not establish that the guest probe ran.
- dos-75c12bdaaf7e4d7683e6bf1d571480ee, same package without INI: expected
  negative PASS. Run16 returns guest probe code 10, no result file. Thus the
  package can start this DOS probe; mapped startup is the remaining failure.

Both runtime scopes were stopped and physical stages removed. The next action
is to capture the exact mapped worker startup/exit result rather than infer it
from Run16's generic worker-aborted result. Native mechanism passes do not
supersede this failing integrated guest result.
## Resolved mapped-startup and failed-startup boundaries

Exact-path read-only worker observation in dos-0486dd49411b434982bdb215c7dc9bd6
captured worker c000009a, distinct from Run16 1067. Read-only original nt_nls.c
inspection identifies the nls_init resource-check exception; no mirror changed.
Native cold run-d04ddbeccd2547deadd539b2cd549ce7 reproduces FormatMessage(8)
failure after mapping with Windows error 15100. Warm run-d55755e539e340eca4cfbc6463c1d1b5
returns the same 68-character message before and after mapping. Worker startup
now prepares that host system-message resource before Connect installs maps.
This is a bounded measured fix, not an all-resource-loader compatibility claim.

nls-build-stage-exit.txt = 0 produced runtime2. Real mapped DOS then passes:
- dos-01d21b13341747e79438df95649ac77e: marker read, host C:/WINDOWS absent,
  mapped result file DOS-MAP-OK and Run16 guest exit 37. Observed worker final
  exit ff is teardown evidence, not substituted for guest exit.
- dos-f7713d19ae94477fa94209d001efa4d6 adds real INT21 directory creation,
  drive/current-directory selection, relative create, rename, FindFirst DTA
  name comparison, delete/remove and free-space query; PASS/37.
- dos-6f54e7418fff4cee81bec363acab099d and
  dos-86d2c632f3ff4e99bc41d8ec7cea6c14 use concurrently started runners and
  distinct freshly bound package identities. Both independently produce the
  expected file in their own mapped roots and return 37.

Invalid target dos-b6b0a2b105204a1abc8ea0eca719ecf8 exposed a real lifecycle
failure: worker correctly exited 2, but Run16 timed out because configuration
failed before its worker-exit watch was registered. Map attachment now occurs
after watch registration/insertion. Failed Connect retains the watch, which
observes worker abort and completes the launcher's existing reservation.
No new lifecycle registry or RPC protocol was introduced.

failure-build-stage-exit.txt = 0 produced runtime3 with that fix:
- dos-7a95256ed66049ecae03ce2717a7147a: invalid target returns completed
  Run16 failure 1067, worker exit 2, no guest output; no timeout or fallback.
- dos-fe94cb32c6864f9db2a7acd6150bbc15: full DOS positive still passes/37.
- native default run-a06ad1eb7a3243d1a81a6d39039fac0b passes both children,
  including normal system messages after mapping, with unchanged host listing.

Documentation governance initially identified missing independent-worktree
status structure/admission links. Restoring the required sections and baseline
closure indexes, and recording the owner's already-admitted proposal, passes
(governance-4-exit.txt = 0). No new permission or task scope was inferred.
Windows guest, nested-worker and runtime-owning-drive mappings remain open.
## Runtime-owning drive: failed aliases and explicit prototype limit

The ordinary C override must not be confused with overriding the drive holding
NTVDM itself. The root-drive test puts the requested DOS probe at the expected
path in the new O view, so a missing test executable is not the explanation.
Copying the runtime system32/system/softpc/SYSTEM.INI into that same view
restores DOS exit 37 (dos-9479be50a52f4a0e83e7a98b742430bc). This is a diagnostic
control only; installing runtime files into a user's mapped directory is not
an acceptable transparent implementation.

A non-drive private device alias was tested without exposing another letter.
Native run-0ee352f1bf5a4b5bac56de350ed6d52b opens the alias and obtains its short
path. However, real DOS run dos-163212936b8e4cef951e7cea6c372734 does not execute
the probe and returns Run16 0 / worker ff, with no mapped result. The shorter
NTVROOT alias has the same failure (dos-6ecbb913c90242458cf904c450d51427).
Thus Win32 path acceptance is insufficient evidence for original DOS bootstrap
acceptance. Read-only cmdconf.c inspection shows the root enters SHELL= and
original sysinit1.asm loads the interpreter through DOS INT21. No original
source or guest image was changed. These observations do not identify the
exact failing DOS canonicalization step.

Both alias implementations were removed from production source, including the
compat_system_root_w change and post-Connect media-root rebinding. Failed
experiment snapshots remain under build/private-drives, alongside runtime4/5
and their exact run records. The configuration lookup still uses the existing
compat_system_root_w-backed product path.

Until internal package paths and guest paths are separated at the DOS boot
boundary, the provider rejects an override of the drive containing its INI
with ERROR_NOT_SUPPORTED (50), before any private map is installed. This is an
explicit prototype restriction, not completion of arbitrary-letter mapping.
Runtime6 builds/stages successfully (root-guard-build-stage-exit.txt = 0).

- Native run-c284a8c3c5ce4b91b20bd3bc73a0f431: both controllers observe error50
  for the runtime-drive negative, then successfully map C; both children pass
  file operations and distinct markers; host C listing is unchanged.
- dos-e979ce3660184bb2a59fe696b5e5ccad: runtime6 ordinary C mapping passes all
  DOS assertions, mapped result and guest exit37.
- dos-411a2c8a81f2466e945db4dbd5f0f0cb: runtime-drive rejection completes with
  Run16 startup failure1067, observed worker50, no result and no timeout.

A future replacement must distinguish internal package resource accesses from
user guest paths. Blindly translating every CreateFile path would recreate the
same ambiguity. Coverage must include OEM file wrappers, LFN NtOpenFile and
RtlGetFullPathName_U paths, current directories, drive/volume queries and raw
volume requests (read-only inventory in original dos/dem). Merely adding a
CreateFile wrapper is not a complete replacement. Windows guests, nested
workers and native host-program boundaries remain unverified; no S closure,
shared publication or full-feature completion is claimed.
## Win31 enhanced-mode contrasts (runtime6)

New authored Win16 witness drive_win31.asm reuses the existing startup witness
and its relocation generator. After Program Manager exists it uses _lopen,
_lread, _lcreat and _lwrite to require C:/MARKER.TXT=MAPPED, reject
C:/WINDOWS/WIN.INI, and write C:/W31MAP.TXT=WIN31-MAP-OK. The runner also requires
boot, enhanced-mode flags, Program Manager HWND and normal exit, independently
of the matrix process exit code. No original guest binary changes. Installation
copies are owned O:/tmp directories; configuration text is relocated and
non-INI/NT input hashes are compared to O:/w31. Known serial dialogs use Ignore.

The missing wlink prerequisite was resolved using the existing third-party
OpenWatcom tool installation under O:/tmp/w203-worktree/build/.tools/openwatcom.
Only wlink.exe/wlinkd.dll/wlink.lnk were copied, not another project's source or
product output. Tool identities are in win31-tool-identities.json; wlink.exe
SHA256 is 2F6BE799C84E0534C656B3C535D6EF210C44E5A8E34C026FD3540A5AFA7EFFBC.
The unchanged local build-addon.cmd ini now succeeds; no fake tool substitute.
Installed NTVDM64.386, KRNLEXEC.SYS and SFTCON.SYS match this worktree's released
asset hashes. Win16 witnesses remain independently authored NASM binaries.

All run names below are prefixed build/private-drives/win31-:

- 47f1b3455bba4d22a59ce05753eb54eb: preparation failure. The matrix rejects
  a physical stage as source; corrected to a build-owned package copy.
- 725e0806374c4213a5d08e9c0d929e12: incorrect CloseSerialWarning test parameter
  intentionally closed the serial dialog and ended startup. Matrix's special
  lifecycle verdict was true but no Win16 witness ran; the mapping runner
  correctly failed for missing result. Default Ignore and explicit boot/mode/
  normal-exit checks now avoid this false inference.
- 0751921b1f6f40cca43e5a33f2de53d8: C mapping with new witness, Ignore serial,
  observer timeout90s, no boot/ready/result. DOSONLY record is 0; a guest-created
  WIN386.SWP in the mapped directory is partial evidence, not startup success.
- 11f6cadf1a4342fb994e1e7530a51576: no-mapping standard-witness baseline PASS;
  boot=true, mode=true, flags2085, HWND4456, DOSONLY0, normal exit0.
- 7bd4d0ca38f8417491d58c9da3655807: C mapping with the SAME standard witness
  as baseline also times out without boot/ready. Thus failure is not unique
  to the new Win16 mapping witness. Read-only CCPU snapshots identify an
  initialized worker with CR0=8000001B; snapshot bytes labelled linear do not
  walk paging and cannot be interpreted as executed code in this state.
- 68a3e4c456264b208982465eaf22ef8c and 1c0fedea09b846a9be78dbd341882ca8:
  paging-off preparation failures; not guest runs. The INI tool's set requires
  an existing key, whereas Paging was absent. Corrected to append/set selection
  and preserved input PIF/SYSTEM.INI and errors; no missing-results exception
  masks the primary matrix error now.
- 86302e06eb354f5ebef5639c32d88615: confirmed Paging=Off and correct /3 PIF,
  C mapping still times out without boot/ready. This does not support treating
  disabling paging alone as a fix, nor prove the exact cause of the failure.

Native run-861190ee64ce45f689c59f164778d418 adds explicit drive-mask comparison:
before/after are both 0180415c, and both children pass. Unconfigured drive
letters were not lost from Win32 GetLogicalDrives in this contrast.

The first no-mapping baseline retained the installed PagingFile=C:/WIN386.SWP;
no residual file was found after normal shutdown, but there was no pre-run
identity record proving host-root noninterference. Future runner profiles
explicitly place PagingFile under their owned installation PATCH directory,
including baseline cases. This test-isolation correction is not a product fix.
Root-drive masking remains rejected; Win31 mapped startup is not accepted.
Win31 e39fdf54f75c482f947175ffeb407c86 confirms the revised profile explicitly
sets PagingFile=O:/tmp/de39fdf5/PATCH/WIN386.SWP, outside mapped C. It also times
out without Win16 boot/ready/result. Relocating the swap file alone is therefore
not a measured fix. All these owned runner processes have ended; their guest
copies and physical package stages were cleaned. Read-only checks found no
C:/WIN386.SWP residue. No Windows mapping pass is claimed.

Next diagnostic boundary: compare native ProcessDeviceMap drive types (not
just GetLogicalDrives masks), then obtain page-aware guest execution evidence
or host access failures for the mapped startup. Original DEM classifies physical
drives using ProcessDeviceMap.Query.DriveType, and raw-volume consumers are
separate from file opens; current passing file tests do not cover that boundary.
## Win31 timeout identified as Sound Blaster dialog; native audio contrast

Native run-53a010b326da418a949c5f30475ec457 queries the same ProcessDeviceMap
class used by DEM: status0, mask0180415c, C type3 and O type3 before and after
mapping. Win32 C type is also3. No classification difference was observed.

Read-only run win31-95adc4ad535c440082b316661de0714c uses the exact runtime6
link map and a page-aware CCPU snapshot. The snapshot now reads the actual four
CCPU_CR entries (c_main.c declares four), not eight, and walks 386 4KiB guest
page tables without changing accessed/dirty bits. Three instruction samples
match O:/w31/SYSTEM/USER.EXE at file offsets a8ff,50ca,5376. This is execution
localization, not guest startup acceptance or an atomic debugger trace.

Run win31-64ebd88b5ac8472fbdc84de23d1364fd adds the existing read-only native
window_surface_snapshot observer. surface-9.bmp shows the real guest Sound
Blaster configuration/hardware-error dialog, waiting for OK. No input was sent
to dismiss it. The observed timeout is therefore not evidence of a stopped CPU.
The surface observer initially lacked its existing lib-nxvm include path;
correcting the diagnostic compile command produced exit0. No lib source changed.

Same-token x86 native audio baseline activates MMDeviceEnumerator, default
render endpoint and IAudioClient successfully (audio-baseline.log/exit0).
Using the same API sequence after C mapping:

- run-85acaf3b17f64ee7abbc750551724b35: cold activation fails at enumerator
  creation with HRESULT80040154, both child probes fail, host listing unchanged.
- run-d10943778cce4934ade215f0feef89aa: activation before mapping and retaining
  the client permits all three activation steps after mapping (HRESULT0).
  Both children then pass their ordinary file/isolation assertions.

This motivates a bounded worker-owned preparation object, before Connect maps
the Windows host drive. It is selected only when that drive has an INI entry,
activates but never initializes/plays a stream, and is best effort when no
endpoint exists. NTSRV remains the sole configuration validator/map installer.
The object retains host COM resource lifetime until worker cleanup. Actual
Win31 verification of the integrated change is pending; native activation is
not audio playback or proof that all delayed host resource loads are covered.
## Integrated audio preparation: measured improvements, Win31 still fails

Runtime7 (audio-resource-build-stage-exit.txt=0) retains a preactivated
IAudioClient but Win31 e692aaeee10e43ef8ad547ebc1ac4d17 still shows the Sound
Blaster dialog. DOS positive7537bb9eb8cb440ea93b8fd5f9d767c5 and invalid-target
cfb764a876ac4c90ad5a3c1ec80c8d0d pass their separate lifecycle assertions.

Original SbInitialize additionally loads WINMM.DLL and resolves its exports.
That path was absent from the initial WASAPI-only native contrast. With a warm
WASAPI client, run-d63eeaa8ec6140de8a9e49cc4b8c5179 still fails LoadLibraryW
with126. Preloading the real system WINMM before mapping fixes the same call
(run-80d405c1d23041009896bfa61b2aa00b); both native children pass. Earlier native
activation-only run-678fb4ca48fa4ae98904360c562cd33c and initialized-client
run-101876aff39a4f708e335171214e7dc8 both successfully initialize 48kHz stereo
PCM after mapping. These results must not be reported as guest-driver success.

Runtime8 (winmm-resource-build-stage-exit.txt=0) retains WINMM, the enumerator,
endpoint and client; it moves the long INI path off the worker stack. Cleanup
releases resources on their creating thread after guest producers retire.
The preparation is optional and does not play a stream. Source keeps the
original Sound Blaster and lib-nxvm implementation unchanged.

- DOS c7fc831778ad492abee13a76a7f5a533: positive guest file/exit assertions pass.
- DOS fe398fdaf34b4df58800b8d8726e207a: invalid-target startup failure completes.
- Win31 934045e361e044bea4c9dea808d20059: shared environment preflight9 reports
  ready (private desktop and wave endpoint). Actual mapped guest still waits
  at the Sound Blaster dialog; no Win16 acceptance result.
- Win31 cf301ac991e949dc9be97276e7572359: automatic exact-image read-only
  snapshot confirms worker_drive_resources nonzero, hWinmm nonzero and
  bSBAttached=1. Thus preparation and original I/O hook attachment occurred;
  the remaining driver failure is downstream, not a skipped preparation call.

The native PCM diagnostic was extended to 22050Hz mono, matching the product's
single-channel path more closely. With WINMM preloaded, both activation-only
run-0698246855714cf8b043d03e193bf4fb and initialized-client
run-edcc30ad777d40b185a6289f90357688 pass. This still uses the native fixture's
calling thread; it does not establish the product PCM worker thread, DMA,
interrupt or guest-driver initialization path. Next work must observe those
actual provider states rather than add speculative resource preloads.

The Win31 runner now invokes the shared observer environment preflight and
records exit/requirements before copying or launching a guest. Its gate is
registered as private-drives-win31 (private-desktop,wave-output). The automatic
SnapshotMap option requires the caller's exact link map and selects only the
worker under the observed physical package path. These checks are prerequisites
and diagnostics; acceptance still requires guest boot/mode/output/normal exit.

### WINMM lazy device enumeration contrast

The initial wave-enum build failed because mmsystem.h was missing. Runs
5fb1c23e943f407ba11a25f20e321f72 and 9cc81ea264004417b08aa819cd698fa0
used stale executables and provide no wave-enumeration evidence. After adding
the header, build-probe.cmd completed with exit 0 for both architectures.
The test checks the original FindWaveDevice required format mask (1M08/4M08).

- run-90ab971142d44af3b9bcd6b68ad01b0b: retained WINMM and prepared WASAPI
  activation still leave waveOutGetNumDevs at zero after mapping; child exit33.
- run-26506837ebdc46af98838e3270d17055: enumerate WINMM before mapping;
  before/after count1, caps0, formats000fffff; both isolated children pass,
  host root listing unchanged.

Runtime9 candidate adds a best-effort waveOutGetNumDevs call on the retained
system WINMM before map installation. It opens no stream and does not alter
original SB sources. Native success alone does not establish guest startup.
The native runner now records executable and test-source hashes per run.

Count-only preparation also passes in run-23654f40dda24f93aff00c32219af269.
Runtime9 build/stage exits 0; source/image/map hashes are retained in
build/private-drives/runtime9-source-hashes.json. Real DOS positive
b8158f99d8984780affe01f0859228cf and invalid-target
9ac9b508cf894ade8060c33eef7fe4cf pass their respective assertions.

Win31 8aae6b0373684e60a7c439cdf970cffe still times out without guest witness.
Diagnostic repeat cd76a70ef2a9479a99eedbab26c89a1f shows a different dialog:
Roland MPU-401 configuration/hardware error (surface-36.bmp), rather than the
earlier Sound Blaster error. Exact-worker read-only ccpu-devices.log records
bDevicesActive=1, WaveOutDevice=0, DspOutputRate=0, PCM stream null. This is
evidence of advancing past wave-device initialization, not Win31 acceptance.

Native MIDI contrasts use MIDI_MAPPER/CALLBACK_NULL and send no MIDI messages.
run-191d35f440f04f6ba69a8bb6719931fa: after-map midiOutOpen returns1.
run-149fa7c237a14297bb62416e49f83f7d: before-map open succeeds, but retaining
that handle leaves after-map open returning4 (MMSYSERR_ALLOCATED). Both fail
with child34 and unchanged host root listing. No MIDI retention was added to
production: keeping an exclusive device open is not a demonstrated remedy.
Opening then immediately closing before mapping also fails: native run
6fe8942e5a5e468c97a834d2383f8fb9 reports before0/after1, child34. Thus simple
MIDI open/close warming does not preserve the needed host resource access.
Documentation governance9 exits0 and git diff --check passes for this batch.

### Host/guest namespace boundary alternative

MIDI module-retention diagnostic run-8f693c6881e94a74ab4d79e62c380cb3 retains
references to every loaded module before closing the pre-opened MIDI handle.
After-map open still returns1. Retaining DLLs alone is therefore insufficient.
Run-1144ba7eef164519821f34d3d6130fbe uses same-user ImpersonateSelf only around
the after-map MIDI call: QueryDosDevice sees host C (HarddiskVolume3), but MIDI
open still returns1. The test restores the thread context; no global drive or
other user's token is used. This does not establish a production thread-scope
solution. Microsoft describes per-thread DOS device contexts in
[Local and Global MS-DOS Device Names](https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/local-and-global-ms-dos-device-names);
the observed MIDI result is our runtime evidence, not a claim made by that page.

The independent path-boundary-probe.c experiment leaves the process map alone.
It resolves an explicit target directory handle to a native volume path, then
translates absolute guest drive paths into that directory through GLOBALROOT.
It normalizes absolute dot segments before appending the suffix. This is a
test-only experiment, not a registered production guest I/O adapter.

path-boundary-3e22fbf2a68d4bfea98ca0ed5f5049ad contains two sequential x86
instances, separate roots, process/exit receipts and source/binary hashes:
both exit0. Each writes a unique marker through guest C, reads it through the
runtime-owning guest drive, rejects host Windows visibility through the guest
path, opens the real host executable, and opens/closes MIDI successfully both
before and after guest I/O. Relative and explicit device-namespace inputs are
rejected by this limited prototype. This proves a useful boundary distinction,
not complete drive mapping, concurrent isolation, DOS, WOW or Win31 acceptance.

Read-only guest-path-api-inventory.json records lexical API call candidates.
OEM file thunks alone are insufficient: demlfn.c directly uses FindFirstFileW,
CreateFileW, NtOpenFile and RtlDosPathNameToNtPathName_U; demGetDrives in
demgset.c queries the process device map. Any replacement must also own guest
current directories, drive masks/types, returned guest path names and DOS
bootstrap internal resource paths. No original mirror or lib-nxvm changes were
made for this experiment; runtime9 remains the last production candidate.

### Instance-owned path resolver implementation

Project-owned src/compat/guest_drives.c and include/guest_drives.h now implement
the alternative's reusable filesystem-path state. They are built by the focused
test only, not wired into runtime9 or original guest-facing call sites yet.
The caller supplies the explicit package INI path. Configuration is validated
as one immutable mapping set; any invalid entry destroys the partial instance.
Absent INI is accepted with no mappings. Configured targets are resolved in
the unchanged host namespace, including the runtime-owning drive.

Each instance owns a current drive and 26 current-directory strings. Mapped
drives start at their guest root rather than inheriting a host directory handle
or host =X: environment value. Relative names and X:relative names are expanded
against that instance before normalization. Guest absolute strings remain
separate from native-backed host paths. Directory changes verify the mapped
directory and commit only on success; the host process CWD/map never changes.
A critical section serializes state access; close requires retired users.

build-guest-paths.cmd compiles the x86 module/fixture with /W4 /WX. Final run
guest-paths-9fc451ff728046c58fd3bb627e52cdf7 exits0 and records source/binary
hashes. It checks actual write/read via relative and per-drive paths, rooted
dot normalization, mapped runtime-drive access with host image still readable,
host C:/Windows absence through the mapped path, failed directory-change
rollback, two independent instances, removed target without fallback, duplicate
letters, invalid key/relative target/file target/missing target, and absent INI.
Earlier successful runs 3650f319697a4dd280e6dcb1d8921e1f and
2982a92dec9d43d5a8a440f13356ff62 preceded the added runtime/removal assertions.

Remaining adapter contracts are explicit: the resolver handles filesystem
names, not DOS device dispatch. UNC and explicit device-namespace guest input
currently return NOT_SUPPORTED; UNC host current directory is also not yet
supported. No DOS/WOW call coverage, guest boot, raw-disk behavior, concurrent
retirement or guest-returned short paths is established by this focused test.
The current process-map candidate remains unchanged while these are completed.

### Explicit guest file adapters and mixed OEM callers

src/compat/guest_files.c provides instance-explicit filesystem adapters for
create/open, delete, attributes, directory create/remove and FindFirstFileW.
They preserve Win32 handles and error codes; subsequent handle-only operations
use their normal APIs. These functions are not a global Win32 interception or
an OEM replacement, and remain outside the production graph for now.

The focused x86 /W4 /WX build passes. Run
guest-files-c0be38479abe460a9d3f0567d1ff4955 exits0, retaining binary/source
hashes. Added checks create a mapped directory and file, write through the
returned handle, set/read readonly attributes, verify failed deletion retains
ERROR_ACCESS_DENIED, enumerate the filename, remove file/directory and confirm
mapped C:/Windows/win.ini never opens the host file. Earlier resolver assertions
also pass. This remains native adapter evidence, not guest execution evidence.

Read-only call-site review confirms why wholesale OEM replacement is wrong:
demmisc.c calls CreateFileOem on pszDefaultDOSDirectory after appending ntdos.sys.
That is trusted internal boot loading, while demfile.c has four guest file
open/create calls. COMMAND's cmdpif.c uses OEM path and directory operations
for launch preparation, and cmdenv.c uses short-path conversion. These mixed
callers require explicit guest/internal classification before activation.
Original mirror changes remain subject to the scoped approval rule; none were
made in this batch. Device dispatch, rename pair semantics, volume queries,
UNC, LFN direct NT calls and internal COMMAND bootstrap remain pending.

### OEM bridge and first protected-source proposal

guest_drives now resolves two-name operations under one instance lock, with
no partial output on failure. guest_files uses that snapshot for MoveFileExW;
DOS cross-drive/same-name checks remain in demRename. Deferred reboot renames
are unsupported because they outlive the guest instance. The fixture verifies
real rename and failed destination resolution preserving the source.

Project-owned guest_oem.c supplies the proposed guest-only CreateFileOem ABI
bridge. A worker-owned instance is bound before guest producers and unbound
after their retirement. It converts OEM input to Unicode, resolves once, and
preserves the original read-plus-write-attributes attempt/read-only retry
contract. Both attempts use the same resolved target; there is no host-drive
fallback. No bound mapping preserves the ordinary host OEM-open behavior.

Final /W4 /WX build and run guest-oem-b04824728f4f466c95edcdad3c004a99 pass,
including bound marker reads/hidden-host-file rejection, unbound host file
open, rename and all prior resolver/adapter assertions. This is native evidence.
The earlier 62a94d6e23cb4527a095da5c71ec6230 run used the same implementation
with an extra unused include; final run rebuilt after removing that include.

build/private-drives/demfile-guest-create-proposed.patch is a review-only
proposal: one compat header and four guest CreateFileOem call substitutions in
src/mvdm-host/dos/dem/demfile.c, +5/-4 lines. git apply --check succeeds; the
original remains unchanged. The source hash is recorded beside the proposal.
Applying it requires the explicit protected-source approval from CODING.md.
It is only the first integration step, not complete DOS interface coverage.
Worker binding/build composition and replacing the current service map must
accompany activation; the bridge alone changes no current production behavior.

Internal bootstrap remains distinct: cmdconf constructs a package COMMAND
SHELL path; cmdexec also substitutes package COMMAND for native launch. Its
IsFirstCall flag spans autoexec processing, so it is not by itself a precise
internal-file capability. No filename whitelist or broad startup bypass was
added to the guest adapter.

### DOS device-name boundary while mirror approval is pending

The automatic continuation is not the requested explicit demfile.c approval;
the proposal remains unapplied. Independent compat work added an OEM device
classification step using the existing RtlIsDosDeviceName_U ABI declared in
the selected nturtl.h. Recognized ordinary DOS device names use the original
device open path; all other names still resolve through the guest instance.
Explicit UNC/device namespaces remain subject to resolver admission, so this
does not permit raw host C access.

The new NUL check initially failed with error50 in
guest-device-before-761adfb2dcb54f04889433442a3a9cbd. After classification,
NUL and C:/NUL succeeded as FILE_TYPE_CHAR. The initial extension-name assertion
was too broad: both baseline CreateFile and the adapter returned2 for C:/NUL.txt.
Read-only classification comparison in
guest-device-classify-684b49b9e4314112be17976113236705 records NUL=00000006,
C:/NUL=00060006, C:/NUL.txt=0 on this host.

[Microsoft's naming documentation](https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file)
describes the traditional reserved-extension equivalence. That description
does not override the observed current-host ABI results. The fixture now
distinguishes recognized devices from names the host classifier treats as
files: the latter must be created only in the mapped root. No hard-coded
NUL-prefix exemption was added.

Final /W4 /WX build and run
guest-device-final-68630848d9414a2d8880723d912e8502 exit0, with hashes. NUL
and C:/NUL accept writes through character-device handles. NUL.txt is created,
observed and deleted inside the owned mapped directory; raw \\.\C: remains
NOT_SUPPORTED. Prior mapping, file, rename, configuration and OEM assertions
also pass. This establishes NUL behavior only, not actual console/serial/
printer devices or DOS guest dispatch. No production package was rebuilt.

### Guest short-path results

compat_guest_drives_short_path now returns names in the guest namespace.
The first implementation tried GetShortPathNameW on the native-backed path;
run guest-short-d7790fceb1284345b780351a5c9f8c56 failed. Diagnostic
guest-short-diagnostic-31aa532cc256499fade39a1c21c1c9a0 confirmed the API itself
returns123 for GLOBALROOT on this host, despite working file opens/enumeration.

The final implementation queries each exact guest-relative component through
FindFirstFileW and uses cAlternateFileName when present, otherwise the actual
long name. It starts its result at the guest drive root; no host root prefix is
copied into returned names. Wildcards are rejected instead of selecting an
arbitrary directory entry. The mapping-root resolver also removes trailing
native separators so mapped volume roots do not produce doubled separators.
There is no global short-name policy change or added alias in the host volume.

Final /W4 /WX build and run
guest-short-existing-827baf3b18e54887a02a1b767ed5f516 exit0 and retain hashes.
The owned long-name fixture has no generated 8.3 alias: returning its long
components is therefore recorded as fallback, not an actual-short-name pass.
Reopening the guest result matches volume serial and file index. Root C:/ and
missing-path behavior are also checked. A separate read-only case maps the
existing ProgramW6432 volume root and obtains C:/PROGRA~1; the opened directory
identity matches the original host directory. This establishes real alias
returning without host path exposure, in addition to the fallback case.
All previous mapping/OEM/device/file tests pass. Original guest short-path
call sites are not yet connected, and the demfile approval remains pending.

### Drive enumeration and mapped volume queries

Native diagnostic guest-volume-diagnostic-7f3ba8ad788b4d40ba12d9c64196be27
confirms GetDiskFreeSpaceW and GetDriveTypeW accept the native-backed mapped
directory path on this host (unlike GetShortPathNameW). A successful API's
stale last-error value is not treated as failure.

compat_guest_drives_logical_mask merges only this instance's configured letters
with the unchanged host list. compat guest_files now has drive-type, legacy
cluster-space and volume-information adapters. They resolve in the guest
instance, require an existing target directory, and never try the host same-letter
drive after failure. Volume information is obtained through an opened directory
handle. No volume label, drive definition or raw volume is modified.

Final /W4 /WX build and run guest-volume-aad45da5dfc143a6bce75b62d49bd3ad
exit0 and retain source/binary hashes. The second instance adds previously
absent Z; the first instance and actual GetLogicalDrives remain unchanged.
Mapped C reports target-volume type3, sectors8/bytes512/total104857343, and its
volume serial matches the target's physical volume. Free-cluster counts are
not asserted equal across separately timed calls. Deleting the owned mapping
target makes type report NO_ROOT_DIR and space/volume information fail; the
host drive list remains unchanged. Prior adapter tests pass as well.

These are native entry points only. demGetDrives still reads the original
process-map information, and original OEM volume callers have not been wired
to these adapters. Remote/removable-media cases, guest DOS/Windows disk
queries, formatting and raw-sector semantics remain unverified or pending.
The protected demfile proposal is still unapplied while approval is pending.

### Concurrent directory state and two-path sensitivity control

guest-path-concurrency.c runs two explicit mapping instances with different
roots and different directory names. Each has a directory-switching thread
and an I/O thread. I/O resolves a source/destination pair, requires one parent
and the correct instance root, then creates/writes/renames/reads/deletes a file
containing its instance identity and iteration. It checks unchanged process
CWD and actual host drive mask. Close occurs only after all owned threads
join; an unretired thread triggers owned-process exit rather than freeing
live state. This tests the documented join-before-close contract, not racing
close against live callers.

Initial run guest-concurrency-fc37178a17e547f2b59327358ef8a459 passes with
29307/29071 directory switches and 256 complete file cycles per instance.
The final /W4 /WX fixture adds --split-pair as a test-only negative control:
it resolves the two names separately with a scheduling interval between them.
No production resolver behavior is altered for this control.

guest-concurrency-controls-af4ceaf572c84212af5c71f9a2998974 records the final
binary/source hashes and both exit statuses. Positive exit0: 23375/23439
switches and 256 pair/file cycles each, no mismatches. Negative exit1:
directory mismatches are detected at iterations1 and3; cleanup still joins
all threads. The orchestrator requires both positive0 and negative1 plus an
explicit mismatch marker, so arbitrary negative startup failure cannot pass.

This is same-process instance concurrency with native file I/O. It does not
establish guest VM scheduling, nested workers, active-operation cancellation,
the OEM singleton bridge's worker lifetime, or DOS/Windows integration. The
protected demfile proposal remains unapplied pending explicit approval.

### Approved DEM integration and startup temporary-file mismatch

Owner explicitly approved the previously reviewed demfile.c patch (+5/-4).
It is applied exactly: one include, four CreateFileOem substitutions. Other
original mirror sources remain unchanged. Project-owned worker startup now
opens the mapping after Connect and binds the OEM bridge; producer retirement
precedes unbind/close. NTSRV no longer attaches the process device map.

build/private-drives/guest-boundary-build-stage.cmd built and staged runtime10,
exit0, including the guest_drives/guest_files/guest_oem objects. The link map
selects compat_guest_file_create_oem from softpc-bindings. This is an isolated
package, not shared publication. No Full or S closure is claimed.

The checked-in run-dos.ps1 now supports OpenCreateOnly, selecting DRVOPEN.COM
assembled from the same source with OPEN_CREATE_ONLY. It requires mapped marker
input, mapped RESULT.TXT content DOS-OPEN-CREATE-OK and launcher guest exit37.
The full DRVTEST.COM assertions are unchanged. This diagnostic deliberately
excludes the still-unconnected attribute/directory/enumeration/volume routes.

Runtime10 real-package results (all under build/private-drives):

- dos-a41567fadd1546e6a78b5f0aa9e30d56: OpenCreateOnly fails, observer timeout,
  no guest result file. Private desktop observation reports config.nt error.
- dos-a27222af4b7d4defafdf2259818d94bc: same case NoMapping passes expected
  guest exit10 with no result file, proving baseline startup reaches the probe.
- dos-89a891f64eaa42c697e81d211434c79f: InvalidTarget passes expected startup
  exit1067 with worker exit observed and no guest file. This is a failure-path
  assertion, not execution of the guest probe.
- dos-c3784950954948b183a8eb1a8eb8fae8: PackageTemp sets only test process
  TEMP/TMP to an isolated package subdirectory; same config.nt failure.

Runtime11 is a separately staged diagnostic package, with temporary owned OEM
path logging. Source copies guest_oem-before-diagnostic.c and
guest_oem-diagnostic.c retain the exact distinction under build/private-drives.
The product source was restored byte-for-byte after diagnosis; runtime11 is
not the final production candidate and the build cache contains that diagnostic
object until the next build. runtime10 retains the non-instrumented package.

Diagnostic run dos-5a155add66564011a6bc7d4d6eabe50d logs in runtime11-paths.txt:
C:/TEMP/SCS5A3A.TMP resolves to native volume6 /tmp/n227/drivec/TEMP/SCS5A3A.TMP
and fails error3; C:/COMMAND.COM resolves beneath the same mapped root and
fails error2. No host-path fallback occurs. PackageTemp diagnostic
 dos-5c0257459b6d4d35a45452ee5acad18b still requests C:/TEMP/SCSC01F.TMP;
see runtime11-temp-paths.txt. Both terminate through the observer's owned
30-second deadline and scoped cleanup, not normal guest completion.

Read-only source review: cmdconf.c creates a generated startup config through
cmdCreateTempFile, then supplies its name to DOS. cmdredir.c obtains its path
through cmdGetTempPathConfig and writes through host CreateFile. cmdenv.c uses
cmdCreateTempEnvironmentVar with an empty variable name; registry RootDrive,
userenv system-temp selection and SystemRoot fallback decide that directory.
Ordinary TEMP/TMP overrides therefore do not establish a consistent namespace.
The mapped DEM read sees a different file from the host producer. The generic
config.nt dialog is not proof that the installed config.nt bytes are damaged.

Conclusion: four-call integration compiles and has valid negative controls,
but mapped real DOS open/create acceptance has NOT passed. Internal startup
file production and guest consumption require an explicit common namespace
contract before extending other protected calls. No filename-based bypass,
IsFirstCall-wide exemption, shared registry mutation or host-drive fallback
was added. The next design must also cover internal COMMAND and runtime-owning
letters, rather than declaring a test TEMP workaround a product fix.

### Startup configuration bridge prepared for scoped integration

The preceding turn made progress: it applied the approved DEM patch, built the
actual package and isolated a startup producer/consumer namespace mismatch.
The next step is a matched configuration-file lifetime, not a host-path bypass.

compat_guest_temp_create in guest_files.c resolves an existing guest directory
once, creates an inheritable temporary file with CREATE_NEW in the native backing
directory, and returns its guest absolute 8.3 filename plus the write handle.
Collisions retry at most 256 times; other failures are returned immediately.
It neither creates a missing directory nor falls back to host TEMP. The caller
owns close, guest-aware deletion and the allocated name. A mapped root removed
or inaccessible therefore remains an error.

The startup-only compat_guest_config_create bridge chooses the first configured
guest root and returns a malloc-allocated MAX_PATH+13 buffer, as required by
cmdconf.c. Only independently generated config/autoexec scratch content is
written there. No installed config or guest image is changed. This root choice
keeps the supplied guest filename short without relying on backing-directory
8.3 aliases. compat_guest_config_short_path and config_delete use the same
instance. With no mapping, a supplied original cmdCreateTempFile callback and
native short/delete APIs retain the original path. The callback test proves
branch selection only; it does not replace real no-mapping guest acceptance.

Focused x86 /W4 /WX build guest-config-build.log exits0. Native run
 guest-config-ec985ffc27864743a819fdda848753b4 exits0: two scratch names differ,
handles are inheritable, a producer writes CONF, the bound OEM read reopens the
returned guest short path and reads exactly CONF, short-path sizing works,
delete succeeds and repeated delete fails. Missing mapped Windows directory
cannot create scratch files in host C:/Windows. Existing resolver/file/device/
volume/instance tests also pass. Earlier explicit-instance scratch run
 guest-temp-a9aa004cab39404b81ecaf254fd428c8 exits0.

Review-only patch build/private-drives/cmdconf-guest-config-proposed.patch
adds one include before the existing #line reset and changes exactly four
calls: config scratch create, scratch GetShortPathNameA, two DeleteConfigFiles
deletes. Diff cost +5/-4; git apply --check passes. The source preimage hash is
in cmdconf-proposal-source.sha256. The original file is unmodified. Other
cmdCreateTempFile users (native-command pipe redirection) are intentionally
outside this configuration-only integration and must be reviewed separately.

This bridge is not yet selected by original production callers. No runtime12
package or passing mapped DOS result is claimed. Approval of demfile.c did not
authorize cmdconf.c: docs/rules/CODING.md explicitly requires exact scope,
reason, diff cost and owner approval before original mirror changes. The
prepared patch is the next approval item. Following approval, run mapped
OpenCreateOnly, no-mapping, invalid-target and the unchanged full DOS case;
report remaining original-call failures. Runtime-owning drive internal COMMAND
loading, guest Windows, native child boundaries, cancellation and abrupt-exit
scratch cleanup remain open; this native result does not prove them.

### Removed-target startup scratch negative control

While cmdconf.c approval remains pending, native run guest-config-negative-fd293944f37648719ac90eb21ec03b7b passes
with exit0 after the /W4 /WX guest-config-negative-build. After opening the
second mapping instance, the fixture deletes its backing root and attempts
configuration creation. It requires a null name, invalid handle, a filesystem
error and an unchanged host-callback invocation counter. Thus the failure
cannot silently invoke the legacy host temp creator. This is native lifetime
coverage, not guest startup or abrupt-process cleanup acceptance.

Review also corrected the config short-path adapter's DWORD-to-int capacity
conversion: after computing the exact encoded length it passes that length to
WideCharToMultiByte instead of casting the caller's potentially larger capacity.
The test advertises MAXDWORD with a sufficiently sized actual output array and
requires the correct 15-character result. The full focused suite passes and
source/binary hashes accompany the run. cmdconf.c remains byte-unmodified;
its prepared +5/-4 patch is still the outstanding protected-source approval.
