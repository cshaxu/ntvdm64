# Directory drive tests

Run from repository root. CMake and CMD build the fixtures. The JavaScript
runners own test processes, observations and cleanup.

- `node test/integration/private-drives/run-dos.mjs --package-root <staged-package>` uses the repository's physical
  staging and private-desktop observer. The package must have a verified component manifest
  and component hashes. Build `observation-tools` first. The probe verifies
  DOS file/relative/directory/rename/enumeration/delete/free-space operations,
  absence of host C:/WINDOWS, a result file and guest exit 37.
- `-NoMapping` expects guest exit 10 and no result file. `-InvalidTarget`
  expects completed startup failure, not a timeout, and no result file.
- `-SkipBuild` is for runs using the already assembled immutable probe.
  Use independent service IDs and private writable drive roots for concurrent cases;
  do not compile into the same fixture output concurrently.
- `-MapRuntimeDrive -ExpectRuntimeDriveRejection` preserves the historical
  process-map prototype's rejection assertion (worker exit 50). It is not a
  current product guarantee. Current acceptance preserves natural failure when
  required guest runtime files are absent from the mapped view.
  `-MirrorRuntimeFiles` is the retained diagnostic control which copies the
  runtime into the mapped view; it is not a product solution.
- `node run-win31.mjs --package-root <staged-package>` copies O:/w31, relocates
  configuration text, verifies copied guest binary hashes and runs the
  enhanced-mode matrix with the authored W31MAP.EXE witness. Build it with
  `build-guest.cmd` first. The witness uses Win16 file APIs to read the mapped
  marker, reject host C:/WINDOWS/WIN.INI and write WIN31-MAP-OK. Acceptance also
  requires the original boot/Program Manager/enhanced-mode/normal-exit records.
  `-NoMapping` uses the standard startup witness as an installation baseline.
  The default serial-warning action is Ignore. Use `--capture-windows` for a
  private-desktop window log. Use `--close-serial-warning` for a dedicated
  termination case that requires the observed serial dialog and a guest exit.

Each run retains a unique evidence directory beneath build/private-drives.
`run-dos.mjs` saves `mapped-tree.json` before cleanup, recording leftover names
and sizes without copying temporary configuration text. Worker exit observation
selects the exact staged executable path. Worker
teardown status is separate from the guest exit reported through Run16.
The script stops only its owned package processes and removes the owned
physical stage; shared installations and original guest media are untouched.

Native passes do not establish Windows guest or internal-resource-drive
mapping support. The investigation linked from Current tracks those remaining
acceptance items.

`build-path-boundary.cmd` builds the alternative x86 `path-boundary-probe.exe`.
Pass a new empty directory below build/private-drives as its sole argument.
It creates a marker and exercises explicit guest-path translation without
changing the process device map, including the runtime drive and MIDI open/close.
It does not execute DOS or implement a production mapping table/current directory.
Its retained marker and exit code are diagnostic evidence only.

`build-guest-paths.cmd` builds `guest-paths.exe` with the project-owned compat
resolver. Pass a new empty build-owned directory; the fixture creates INIs and
targets there and retains them as evidence. It checks per-drive/current-directory
semantics, instance independence, runtime-drive mapping, target disappearance
and configuration failures. It does not attach the resolver to DOS/WOW APIs.
The same fixture exercises explicit guest file adapters through real handles,
readonly deletion errors, wildcard enumeration and mapped directory removal.
Short-path checks reopen the returned guest path and compare file identity.
They distinguish long-name fallback from a read-only existing host alias case;
the test never enables short-name creation or alters host aliases.
Volume checks add an instance-only unused drive letter, compare mapped capacity
and serial with the target volume, then remove the owned target and require
query failure. The actual host drive list must remain unchanged.

The Compat CTest profiles `compat-guest-contract-{paths,temp,files,provider}`
cover bounded directory contexts and sizing, temporary names and handles,
bound ANSI/OEM/RTL file calls, and provider failure and retry behavior.
They use a fresh owned directory and also run when the host comparison is
unavailable.
The Compat provider profile covers the mapped drive and private alias
access policy. The separate `raw-disk-boundary` MVDM host unit uses
in-process I/O substitutes to check that the original fixed and floppy
callers enforce it.

`oem-boundary.c` links the real OEM translation units through the worker's
`oem-mapped-boundary-fixture.exe` target. It checks mapped C readback, file IDs,
directory state, attributes, enumeration, rename, short/temp names and volume
queries. Writes use a configured letter absent from the host. This is an OEM
boundary test, distinct from actual DOS or Windows guest execution.

Historical runtime15 DOS results remain in
[COMMAND/DOS results](../../../docs/etc/evidence/private-drives/command-dos-runtime-zh.md).
The [central review](../../../docs/etc/evidence/private-drives/central-filesystem-review-zh.md)
records later package-specific DOS, Windows and isolation evidence. Runtime33
passes mapped native launch, no-map and DOS LFN file controls; these targeted
results do not establish a Full pass or completed delivery.

`compat.guest-fs.path_concurrency` first resolves two paths separately across
a deliberate directory change and requires the parent comparison to reject
that pair. It then runs both instances with four threads, checks each pair
against the same comparison, reads back real file payloads and joins the
threads before closing the instances. Both checks run in the Compat CTest suite.

`run-dos.mjs -LfnPathCheck` selects DRVLFN.COM, built by build-guest.cmd.
It adds real DOS INT 21h/7160h full-path verification after changing guest cwd;
CX=8000h disables SUBST expansion. Exit 11 means API error, 12 unsupported,
13 wrong returned path, and 37 completed all assertions. It does not claim
other LFN calls or multi-VM directory semantics. The same probe is used for
retained pre-fix runtime16 failure and runtime17 success evidence.

`-LfnFileCheck` selects DRVLFIO.COM and includes the path check plus real DOS
LFN directory creation, long-name create/read/write/rename/attributes,
FindFirst/FindClose, deletion and directory removal. It verifies readonly
deletion fails with DOS error 5, restores attributes and then deletes normally.
Failure exits 20–28 identify the action stage in lfn_file_actions.inc; only
exit 37 plus the exact result file and worker exit proves complete execution.
The test is single-session DOS evidence, not Win95 or multi-VM acceptance.

`-AddedDriveCheck` selects DRVADD.COM, requiring host Z absent and configuring
C and Z to the isolated target. It checks selecting Z, marker readback, default
LFN full-path expansion, and space query before returning to C and completing
the ordinary file test. Exit 31 is a basic added-drive failure, 32 the default
LFN query stage, 37 success. Host Z must remain absent after the run. This does
not exercise dynamic DOS SUBST creation/removal or raw disk operations.

`-SubstCheck` selects DRVSUB.COM. With C mapped and host Z absent, it creates
Z through DOS 71AA, queries the target, and pauses on a mapped-file handshake.
The runner acknowledges only after checking host Z remains absent; the probe
then writes through Z, reads through C, deletes the file/alias and checks removal.
Exits 40–45 identify the failed stage. Success additionally requires the live
host-isolation acknowledgement, result text, exit 37 and worker retirement.
Do not run this write test on packages that lack the private DefineDosDeviceW
binding: their original implementation may create a real host drive definition.

`build-niddb-drives.cmd` links the current x86 product virtual.obj and mapping
core into niddb-drive-context.exe. Pass a fresh evidence directory (host Z must
be absent). It controls VMM register/BIOS inputs while exercising actual NIDDB
creation, switch, retirement and reuse with independent cwd/SUBST contexts.
Use a separate directory with `--omit-swap` for the sensitivity control, requiring
exit 1 at A-after-B readback. This is an original-object contract, not a real
Win31/Win95 VM or production selector test. See the VM filesystem context report.


`build-niddb-selector.cmd` builds the worker selector against the
current original NIDDB object. Run `niddb-selector.exe <fresh-existing-directory>`
with the desktop token, then separate fresh directories for `--clone-fail` and
`--register-fail`. Also use a fresh directory for `--abnormal-exit`, which retires active NIDDB
instances without a guest System_Exit. All four should return 0. These are object fixtures with
controlled VMM inputs, not actual guest Windows scheduling acceptance.

The default NTVDM unit suite also runs `ntvdm-exe.softpc.guest_fs_instances` on x86
and x64. It checks the worker selector's publication, ownership, error
and cleanup decisions using controlled NIDDB and mapping providers. The
original-object and mapped-file comparisons above remain separately runnable.


Win31 `-VmPair -InstanceDriver` runs two authored DOS alias witnesses with
explicit, hash-checked INSIGNIA.386. `-FirstVm B` reverses release order.
RUN/END data markers are distinct from matrix normal-exit acceptance. Initial
runs timed out with the old four-character extension handshake and WM_CLOSE
protocol. The current test uses 8.3 markers and types EXIT into DOS prompts;
both A-first and B-first runtime21 runs pass including normal Windows exit
and a unique-worker snapshot while both VM witnesses are live.


The stronger current pair protocol launches authored A.BAT/B.BAT wrappers and
requires a per-role RET=OK after COM returns with errorlevel zero. Its first
runtime21 run fails: A.END is followed by B.RET before B is released. Earlier
direct-COM normal-exit runs remain valid only for their narrower assertions.
The runner rejects a RET from the unreleased role immediately; root cause is
not yet established.


`-VmPair -NoMapping` uses absolute paths in the owned installation and skips
SUBST, retaining the BAT/RET protocol. It reproduces the unreleased-role RET
failure without an INI or installed filesystem selector. `-ExecParent` instead
uses an authored DOS EXEC parent, verifies INT21/4D type/code zero, and emits
RET from that parent. This is a diagnostic distinction; it does not waive the
still-failing BAT protocol. Preserve both modes and their separate evidence.


EXEC-parent A-first and instrumented B-first runs have passed. Startup PAR and
PAIR7..9 markers distinguish parent entry and controller input from completion.
`-NoUmb` changes only the owned CONFIG.NT to DOS=high; the BAT return failure
persists. `-LowDos` uses DOS=low, but its first run did not reach the Windows
probe, so it provides no BAT-return conclusion and is not a workaround.


The Compat unit suite runs `compat-guest-search-core` and
`compat-guest-search-binding` on x86 and x64. Both use owned fixture files.
The core test checks explicit list order, drive-relative cwd, guest alias
spelling, capacity, Unicode, overlap and backing-directory disappearance
and restoration. The binding regression checks explicit mapping, hidden
host files, NULL-list guest cwd and PATH, and the unbound native call.

`search-native.c` / `build-search-native.cmd` characterize installed
SearchPathW explicit-list behavior in a fresh owned directory. The Compat
core unit checks empty list items, relative filenames and directory results
against the observed semantics.

The native search observation also sets only its own process PATH/search mode: both modes assert cwd precedes PATH; an empty, never-loaded kernel32.dll sentinel in the owned cwd records the different cwd/system order. A prior contrary PATH-order assertion exits 72 and remains in evidence. System files are queried by name only.

Mapped default order is application, guest cwd, system, Windows, process PATH.
Actual OEM and PIF runtime checks still use their guest integration entry.


`run-dos.mjs -PackageRoot <package> -SkipBuild -PifSearchCheck`
puts DRVTEST.COM only in mapped C:/BIN and launches
its PIF with C:/EMPTY cwd and C:/BIN in PATH. The stage/tests COM copy is removed.
L1 creates this PIF once per stage and uses it with two independent PATH inputs.
Expected guest output/exit remain DOS-MAP-OK / 37; old runtime21 is a retained
negative control. `oem-boundary.c` now tests actual selected OEM SearchPath
capacity, file part, CP437 filename and selector failure in addition to its
previous filesystem checks. DBCS is not proved by this CP437 execution.


`oemuni-dbcs-fixture.exe` now supplements its fixed-result codec checks with
`mapped_search_case`: original SearchPathOem, real mapped C:/表/x.txt and central
search, substituted CP932 output codec only. Capacities 0–13, byte offset 6,
canaries, allocation balance and hidden host are asserted. This does not cover
native CP932-host input conversion or a Japanese guest.


`niddb-selector.exe <fresh-directory> [--clone-fail|--register-fail|--abnormal-exit|--stale-search]`
now covers central search plus original NIDDB context switching and real file
readback. The normal, clone-failure, registration-failure and abnormal-exit
cases expect exit 0. The isolated --stale-search diagnostic forces a
previously retired slot. Commit 8c169c1ff retired the invalid-instance
assertion, so the old 0xc0000420 expectation no longer applies. At
T497 S2 P13 the baseline and candidate both ended in 0xc0000005. This
is an unresolved diagnostic failure outside normal VM scheduling. Keep
it separate from the successful retirement and slot-reuse cases.
The fixture requires
native QueryDosDeviceW(Z:) to return FILE_NOT_FOUND; a restricted-token access
denial is an explicit prerequisite failure (66), not a runtime verdict. Use the
desktop-capable token. These controlled BIOS inputs do not replace guest tests.


`run-win95.mjs --package-root <package> [--no-mapping 1]` uses the
[standard Windows 95 installation](../../README.md#installed-windows-sources)
at `O:/W95C/WINDOWS` as read-only input. Use `--install-source` for an
explicit alternate. The runner maps C: to the owned drive copy including WINDOWS.
`--no-mapping 1` requires a native-path source. Both use the shared
Win95 matrix. Run as an owned background process under the desktop-capable token.
The mapping case reuses W31MAP.EXE; its WIN31-MAP-OK marker names the authored
probe, not the guest OS. Results distinguish normalExit from the existing
Win95 knownExitOne boundary. Original hashes and cleanup are verified; this
single Win16 file case is not general Win95 multi-VM/lifecycle acceptance.

Native and mapped search fixtures also compare an invalid quoted list item followed by a valid directory. The original core fails with error 123; the corrected core must find the later mapped file.

`run-dos.mjs -PifSearchCheck -InvalidSearchItem` prepends an invalid quoted directory to PATH before a separate valid mapped C:/BIN entry. The probe exists only in mapped BIN; the runner records the effective PATH. Use this to compare runtime23 with the retained runtime22, in fresh isolated physical packages.

`-MapRuntimeDrive -RuntimeCommandOnly` provides only a hash-verified original COMMAND.COM at its guest system32 path, alongside the test COM. It excludes -MirrorRuntimeFiles and requires -MapRuntimeDrive. This isolates bootstrap media requirements; it is not automatic product provisioning or proof of all runtime-drive scenarios.


Owner-directed no-compensation contract: runtime27 removes automatic COMMAND
copies, SHELL rewriting and the NTDOS host-open exception. Missing guest-visible
runtime files are allowed to fail normally. `-MapRuntimeDrive` supplies only the
authored probe, while `-MirrorRuntimeFiles` explicitly supplies original runtime
files as test input. Neither switch is production provisioning.

`-SubstCheck -RequireBootCleanup -CancelOnReady` tests management cancellation
using the instance-selected monitor-rpc-test.exe. From the x64 Visual Studio developer prompt at the repository root, run `cmake --build build/.ninja/msvc-x64-release/monitor --target monitor-rpc-test.exe`.
The legacy cleanup switch name now checks the original guest temp directory;
there is no extra boot-media owner. `-ForceKill` instead kills only the pinned,
exact-stage worker after readiness. These modes do not make original DOS temp
cleanup after arbitrary termination a new automatic file-provisioning feature.
Historical boot-media and device-map source fixtures were withdrawn; retained
logs in build/private-drives and evidence documents describe their old behavior.
AddedDriveCheck now requires Z in the initialized DOS DPB chain (INT21/52), then runs the existing file assertions. Missing Z returns guest33 before the success file. Runtime27 is the negative control; runtime28 passes. build-device-map-query.cmd separately builds native query-table controls; they do not replace guest acceptance.

Build the optional read-only CPU/drive-table observer with build-snapshot.cmd. `node run-win31.mjs --snapshot-map <map>` requires the exact worker link map; the observer reads PhysicalDriveTypes (26 bytes) and nDrives (WORD), with no guest writes. Missing optional symbols omit this diagnostic only; neither a table nor a CPU sample proves successful guest completion.

For VmPair diagnostics, -SnapshotAfterPairInput delays the optional snapshot until PAIR9.STP (A window found and keys sent). It does not assert the DOS program has entered; A.PAR and A.RUN remain separate witnesses. The flag requires -VmPair and -SnapshotMap.

Configure the root `msvc-x86-release-ccache` preset in the x86 developer
environment, then build `command-path-contracts` with the same build preset.
The three executables are in the preset's `compat-command-tests` directory.
`guest-application-test.exe` takes a mapped-drive INI with `C:\APP.EXE` and
`C:\WORK`. `guest-launch-directory-test.exe` takes an INI and expected native
directory. The Compat unit suite runs its directory, provider rejection,
missing directory, and three direct-image profiles. Use `spawn` for an
owned child that checks its current directory, and `cmd` for the same check
through host COMSPEC. `mvdm-command-guest-launch-test.exe` checks bounded
command composition and exit without an installed guest.

Build-native-launch.cmd prepares DRVNAT.COM and HOST.EXE. run-dos.mjs -NativeLaunchCheck -SkipBuild executes a native image present only in mapped C, checks guest return42 and a native cwd marker before accepting guest37. EXECSTAT.BIN retains AX/FLAGS from DOS EXEC. Host C:/HOST.EXE and C:/WORK must be absent; the runner never supplies original runtime media.

L1 runs both native probes at the end of the mapped-drive batch. Each must
exit 37 after the native image returns 42, leave its own EXEC status and result,
and create HOST.OK in the expected mapped directory (WORK or WORK/ALT).

### Native image handoff control

`run-dos.mjs -NativeLaunchCheck -NativeLaunchHostPathControl` uses DRVNHST.COM.
The fixture supplies IMAGE.TXT containing the same helper's explicit path on the
unmapped stage drive. C remains mapped and the helper must create WORK/HOST.OK,
return42 to DOS, and let the DOS probe produce RESULT.TXT and exit37. This is a
contrast for the unresolved mapped image-name handoff, not product fallback or
acceptance of C:/HOST.EXE. The switch excludes the snapshot variant.

### Configuration encoding

The Windows profile reader consumes ANSI or UTF-16LE with BOM. UTF-8 BOM,
UTF-16BE BOM and UTF-32 BOM inputs now return ERROR_NO_UNICODE_TRANSLATION
without a context; they are not treated as an absent [Drives] section.
Use UTF-16LE for Unicode directory names. This is explicit rejection, not
UTF-8 support. The application fixture's third argument selects this rejection
assertion; its ordinary mode checks mapped application lookup.

The launch-directory fixture's `direct`, `direct-path`, and `direct-missing`
modes exercise real multi-VM prepare_guest image mapping while a delegate
checks selected file identity and an unchanged argument tail. They do not
launch native processes. Runtime32 Win31 VmPair EXEC-parent both-order tests
cover DOS VM cwd/private SUBST isolation and return witnesses, not concurrent
native image execution. Keep these evidence scopes distinct.

### Concurrent native image experiment (not yet passing)

Build build-native-pair.cmd, then use `node run-win31.mjs` with -VmPair -NativePair
-ExecParent -InstanceDriver. It installs the existing hash-checked NTVDM64 VxD
in the owned copy using prepare-guest-ini.cmd. Each guest uses mapped C:/A or
C:/B, retains a private Z alias, and requests C:/HOST.EXE through production
BOP54:08. The helper verifies OWN.TXT in its cwd, writes HOST.RUN, waits for
HOST.GO and returns42 after HOST.END. Release of the second helper requires
both the first guest END and its EXEC-parent RET; swapping FirstVm reverses
the order. Files are retained under native-A/native-B. A failure DBG records
five words: stage, BOP AX, BOP flags, failure-site AX, failure-site flags.
Current runtime32 runs fail before BOP while querying the VxD API; this mode
is not concurrent-native acceptance. Preserve the earlier passing DOS-only
pair evidence separately.

The established verify-win31-identity protocol accepts -GuestOrderedImage with
an explicit guest drive path. -ProductionNative -DirectImageOnly limits this
experiment to direct AH0 (one checked continuation per VM), keeping shell
branches as separate tests. Supply the helper in the mapped folder explicitly.
ordered-command confirms both native programs are live and orders their native
exits; it does not wait for the first guest's restoration before the second
native exit. The matrix now saves a supplied staged INI as effective-drives.ini.

`node verify-win31-identity.mjs --production-native --direct-image-only --guest-resume-order`
adds a strict guest-restoration gate to the ordered native test. Both helpers
must be alive before the first exits. The second waits for the first process
exit and then for its guest's one-byte role acknowledgment, written only after
the continuation macro checks returned registers, flags and exit code. The
acknowledgment wait is bounded at 60 seconds. Both acknowledgment files and
existing VM result/frame checks are required. This is an authored test witness,
not product media provisioning or a resident DOS agent. It covers direct AH0;
COMSPEC and shell semantics are not inferred from it.

`-NativeGuestDirectoryRoot C:\CWD1 -NativeHostDirectoryRoot <mapped-root>\CWD1`
with GuestResumeOrder selects supplied VA/VB subdirectories for the two guests.
The caller supplies fresh OWN.TXT files containing exactly A/B in the native
backing directories. Each native helper must read the matching relative file,
compare directory volume/file IDs against EXPECTED_CWD, create CWD.OK with its role, GetCurrentDirectory result and identity verdict, and still pass the
strict restoration ordering. The runner checks the actual backing paths and
copies CWD-A.OK/CWD-B.OK into the result directory. These are explicit test
inputs, not automatic guest startup media or product directory compensation.

The nested mapped-file witness uses `assets/test/NESTCHK.COM` directly.
The diagnostic identity runner accepts -NestedCommand -NestedMapImage <COM>
-NestedMapRoot <backing directory> with a vm-continuation diagnostic package.
The caller supplies NESTED.TXT containing exactly NESTED-MAP and configures guest
C to that backing directory. Host C:/NESTED.TXT and NESTA/B.OK must be absent.
The injected host-shell command invokes DOS COMMAND /c NESTCHK with ROLE,
then reports its errorlevel. Acceptance requires role-specific mapped writes,
37/38 returned to the host shell, both outer guest frame checks and normal exit.
-NestedMapMissing instead requires51 and no success markers; use a separate
no-map or missing-file input. These options do not provision product boot media.
Input remains provider stimulus, not a physical keyboard claim.

-NestedMapDirect removes only the additional COMMAND /c in the diagnostic input line. It retains the inner DOS worker and expected37/38, allowing return propagation to be compared with the preserved wrapper case.

node test/integration/private-drives/run-worker-pair.mjs --package-root <package> --output-root <fresh directory> runs two fresh UUID packages with SUBST gates. It requires simultaneous exact-stage worker handles, A completion while B remains held, then B completion, both mapped results and cleanup. Build guest fixtures first; runners use SkipBuild to avoid shared compiler outputs.

The Win31 identity runner's -Reuse -ReuseMapRoot <backing root> additionally checks mapped read/write in the reused VM after old-generation rejection. Caller supplies REUSE.TXT=REUSE-MAP and fresh output; host C paths must be absent. Ordinary package suffices; no continuation input hook is used.

### Win95 Setup stage 2 and Calculator input

Run `node test/integration/private-drives/run-setup-stage2.mjs` with
`--installed-root` pointing to a read-only C-drive input, `--package-root`
and a fresh `--output-root`. The runner builds the native copy fixture to preserve
NTFS alternate names and timestamps on its isolated copies. Build the guest witnesses with
`test/integration/private-drives/build-setup-stage2.cmd` first.
The observation retains the copied tree and cleanup receipt. Use the
separate stage2 verifier when the input comes from an actual first-stage install.

Run `node test/integration/private-drives/verify-mouse-click-order.mjs`
with the same roots and `--dos-mode 0` or `--dos-mode 1` for the live
Calculator test. Its input needs both the installed and media PATCH files.
It records six quick clicks, one held release, the Calculator display,
and cleanup of the private session.

### Main integration runner requirements

Run `run-win31.mjs` with Node.js. It uses the shared prepared desktop runner. The VM-only
`-VmPair -ExecParent -InstanceDriver` profile now uses the shared DRVCFG tool to
select one INSIGNIA and disable NTVDM64 in its owned copy, independently of the
source installation's last launch selection. `-NativePair` keeps its separate
explicit two-driver preparation. Never change the user's installation to make
a test profile pass. Main integration evidence: T490 S1 integration record.
