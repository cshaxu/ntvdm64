# T481 S9: SoftPC import evidence (in progress)

S8 was closed by the owner; its remaining observed-test boundaries are recorded
in [the S8 closure](m0-t481-s8-closure.md). S9 remains active.

Five mirror changes are registered as MVDM-HOST-DIV-894 through 898 and
included in the published S9 candidate. They are selected by the x86 product
build; source selection does not establish that a guest workload hit each
path. The initial three changes are:

- BIOS word and DWORD virtualization fallback: a fixture extracts both
  actual function bodies and uses stubbed address translation and nested
  execution. The prior word cast fails; corrected protected-mode and software
  V86 fallback and successful translation cases pass. This is not proof of a
  real guest fallback path.
- CHAIN2 Copy fill: the actual-provider C-VID fixture failed its full-plane
  comparison before the SoftPC-derived fix. It passes after the fix across
  odd/even addresses, four values and counts including zero.
- Unchained DWORD read: the actual-provider comparison against four consecutive
  byte reads failed before the offset fix and passes afterward.

Cached x86/x64 CMake builds and the separately linked x86 NTVDM worker passed.
An 11-image candidate was staged with a single package identity. Full selected
product gates passed against that package; DOS4GW/Nesticle was skipped because
the external fixture was not supplied. The first Full invocation stopped at
the control tests because the assembled cache lacked four test executables;
the complete second invocation used current built fixtures. The x86 and x64
non-desktop CTest selections each passed 46/46. An isolated Win3.1 matrix
passed standard/enhanced mode with DOSONLY 0/1, including normal exits.

An isolated Win95 test using the candidate host and released NTVDM64.386 passed
two concurrent VM identities, 320 callback checks and four native commands;
the source installation's file hashes were unchanged. The observer reported
guest exit code 1, so normal Win95 shutdown is not established.

The Win95 editor fixture was updated to recognize the activation wait already
present in the shared routine instead of inserting the obsolete version. With
the current CCPU and C-VID libraries linked into a separately built diagnostic
host, `verify-win95-editors.ps1 -MouseMenu -SaveWitness` passed two distinct
prompt VMs, native and DOS editors, mouse menu interaction and both saved
contents; the source installation hashes remained unchanged. The diagnostic
host is not the shipped executable. Its observer reported Win95 exit code 1,
so it does not establish normal shutdown. The exact production-host editor
path, owner's repeated Win3.1 switch sequence and final S10 acceptance remain
unverified.

The CMD multitask installer's synthetic Win3.1/Win95 configuration and exact
restore tests passed. The identity integration fixture now also offers
`-InstallViaTool`: on a Win95 copy it runs the actual installer, checks both
released driver hashes, then runs the ordinary production-host native-command
witness. Two of three runs passed both VM identities, 320 callbacks and four
native commands; the middle run exited `0xC0000420` without the first VM's
result file. This intermittent failure remains unclassified. The observer
exit code alone does not prove which fail-fast site ran. Each run verified the
source Win95 installation bytes unchanged. The failed run is not a pass.

`test/integration/multitask/verify-win31-installer.ps1` additionally exercised
the actual CMD installer on an isolated copy of the owner's Win3.1 installation.
The fixture removed only its own copied driver files and entries to construct
a pre-install state, then applied the tool and checked both released driver
hashes. With the then-published production package, standard/enhanced and
DOSONLY 0/1 all reached the desktop and exited normally. Source installation
file hashes were unchanged. This matrix starts through CMD with a short PATH;
it does not cover the owner's direct inherited-environment failure or full
editor interaction. The installer package is not yet claimed as delivered.

Two subsequent debugger-observed repeats also passed the native-command
witness and recorded no `0xC0000420`; debugger scheduling differs, so neither
is evidence that the prior failure was fixed. The status equals the explicit
invalid virtual-instance fail-fast code, but no exception record or stack was
retained for the failed run, and that equality does not establish its source.
An additional ordinary production-host run with `-Reuse -InstallViaTool` passed
actual VMM handle reuse, rejection of direct and queued old-generation wakes,
new-generation counted completion and 320 callback checks. Its source Win95
installation was verified unchanged. None of these runs proves normal Win95
shutdown; the recorded guest process exit was 1.

SoftPC `1ec0d551` virtual text aperture changes are already registered under
DIV-545; `8c27a3b6` CHAIN2 reads are already DIV-889. CPL access, slave EOI
and virtual text height are already covered by DIV-891, DIV-883 and DIV-890.
SoftPC `42533c7d` matches the S8 mouse fix; its later `421b2fcb` removes the
driver in SoftPC's different runtime, while this project still selects it.
SoftPC `ecf263a8` concerns snapshot interfaces not present by name here; no
claim of equivalent snapshot behavior follows from that observation.

The adjacent SoftPC main was checked through `6acc1193`: its subsequent S42
P3 removes its own `ccpu386/nop.c` and `ccpu386/vglob.c`, P4 removes its
retired DOS mouse snapshot payload, and P6 updates a binary snapshot. These
are not new software-emulation fixes to copy wholesale. The current project's
generated x86 worker `build.ninja` still compiles `ccpu386/nop.c` and the
distinct original `cpu/src/evid/vglob.c`; its generator explicitly uses the
latter as a C-VID accessor source. SoftPC's retirement therefore does not
establish that either selected local translation unit is removable. Its
snapshot changes target a different SoftPC snapshot composition and do not
establish a corresponding local defect. No source or binary was imported or
removed on that basis.

An isolated production-package `verify-win95-identity.ps1 -InstallViaTool`
repeat was started under PID 26008 at 2026-11-09T04:58:13Z using
`package-rotate`, the released addon, and a fresh copy of the historical
Win95 source. The installer completed and the source installation's final
hash check passed. The observer timed out; the guest API witness reported a
zero signature and VM, so the test exited 1 without reaching its two-VM
assertions. This is a failed repeat, not a reproduction of the earlier
`0xC0000420`, not a pass, and not a diagnosis. Output and exact test artifacts
are under `build/t481-s9/win95-recheck2`. An earlier detached attempt was
reaped with its parent and produced no runtime result.

Short-path comparison: `win95-recheck3` stopped before runtime because its
source was itself an older owned test copy containing `SYSTEM.DAT.CANDIDATE`;
the copy helper attempted to reuse that name inside the new destination. The
helper now writes relocation candidates in the fresh test output directory,
leaving both source and copied prior files untouched. `win95-recheck4`
(supervisor PID 37148, start 2026-11-09T05:14:03Z) used a fresh short-path
copy of the old `win95585` no-addon test installation, the same production
package and released addons, and the actual installer. The test exited zero:
two distinct concurrent VMs passed identity, negative API and 320 callback
checks, and all source hashes remained unchanged. The observer recorded
`result=exited`, guest exit 1; normal shutdown remains unproved. Because this
control changed both source copy and destination path relative to recheck2,
it cannot attribute recheck2's failure to the longer path. The earlier
`0xC0000420` also was not reproduced by this run.

`win95-recheck5` (supervisor PID 33640, start 2026-11-09T05:27:50Z)
repeated recheck2's source, package, installer and equal-length destination
shape using a new independent destination. It again timed out with a zero
driver API signature and VM; no two-VM assertions ran. The source inventory
and hashes were verified unchanged. The successful short-path recheck4 uses a
different prepared installation copy: the selected WIN.COM, VMM32.VXD and
SYSTEM.INI hashes match, while its registry hives and WIN.PIF differ. Thus
these two repetitions show a consistent difference between these test inputs,
not whether path length, registry contents, PIF or another setup difference
causes it. Neither failure demonstrates the earlier `0xC0000420`.

Further read-only inspection found a concrete invalid-input difference:
`O:/tmp/vm47995/PATCH/{CONFIG.NT,AUTOEXEC.NT,WIN.CMD}` references the old
`O:/WINDOWS` installation rather than its own root. The copy helper replaces
the stated source root, not arbitrary pre-existing aliases, so recheck2 and
recheck5 retained those references in their isolated destinations. Their PIF
fields did point to the isolated destinations, but the referenced NT config
and environment files then pointed outside them. By contrast, the recheck4
source and destination config files reference their respective own roots.
The failing inputs thus do not meet the intended fully isolated installation
precondition, and these runs must not be used as Win95 product regression or
path-length evidence. This establishes a test setup defect, not the exact
instruction or mechanism that yielded the zero API response. No source or
external Windows installation was modified during this inspection.

The isolated-copy helper now rejects an explicitly absolute `windir` or
`winbootdir` in the source AUTOEXEC.NT when it names another installation.
It does not infer or rewrite a different source root. The negative control
with `vm47995` rejected the stale root before creating either destination or
output directory (supervisor PID 25068). The positive control
`win95-valid-source` used the self-consistent `z97` source, the production
package and the actual installer: two distinct concurrent DOS VMs and 320
callback checks passed, source bytes remained unchanged, and the observer
reported `result=exited` with exit 1 (normal shutdown still unproved).
This guard covers the explicit `windir`/`winbootdir` form, not every possible
foreign path in every configuration file.

`win95-production-native` combined the actual `-InstallViaTool` path with
`-NativeCommand` against the self-consistent `z97` source, released addons
and production `package-rotate`; supervisor PID 39604 started at
2026-11-09T05:36:30Z and exited zero. Two distinct concurrent VM identities,
negative API checks and 320 callback checks passed, followed by four real
native commands with guest return, register, flags and stack assertions.
The source installation's inventory and hashes remained unchanged. The
observer reported `result=exited`, exit 1; this does not establish normal
Win95 shutdown, physical editor input, mouse interaction, or resolution of
the separate Win+R startup failure. This combined installer/production-native
run does not use the diagnostic editor host interposition.

The tested 11-image package `53589968-545f-4d1d-8951-db38d0131d13` was
published to both `assets/release` and `O:/winnt/system32`, with manifest
hashes checked. The two released drivers already match `O:/w31/PATCH`, and
`O:/w31/SYSTEM.INI` was verified unchanged. This is a manual-test candidate;
S9 and the Win95 acceptance work remain open.

Further S9 review of SoftPC `a43c6d24` found that the local x86 GDP layout
uses direct offsets, unlike its translated compatibility accessor. The local
actual-provider fixture failed the CHAIN2 BYTE mode-1 comparison against a
nonuniform low-order mask before correcting the colour-compare/don't-care
subfield offsets, and passed afterward for CHAIN2 BYTE and CHAIN4 WORD cases.
DIV-897 records 56 changed offset literals in two original C-VID files; no
parallel GDP state or helper was added. A related generic-write rotation
offset remains unchanged: an attempted real-write fixture lacked sufficient
state setup and returned zero even with the offset corrected, so it does not
prove the expected write behavior. That test was not retained as a passing
test. The candidate passed all 16 selected Full gates (with the external
DOS4GW/Nesticle fixture skipped), the four Win3.1 mode/DOSONLY startup and
normal-exit combinations, and the production Win95 installer/two-VM/four
native-command witness. The Win95 observer still reported exit code 1, not
proof of normal shutdown. Both source Windows installations were verified
unchanged. The candidate was published as the complete 11-image package
`d29c4100-b9a2-4a80-a3b4-e82dc98896a4` to `assets/release` and
`O:/winnt/system32`; both W31 drivers remained hash-identical to the released
drivers and `O:/w31/SYSTEM.INI` was unchanged. At that point the earlier
intermittent Win95 `0xC0000420` and generic-write rotation remained open.

The initial rotation fixture used an incorrect zero latch-XOR mask. Setting it
to the real VGA mode-0 assign value (`0xffffffff`) produced a discriminating
actual-provider test: a rotation count of one wrote `0x81818181` before the
change, rather than `0xc0c0c0c0`. DIV-898 corrects the three direct GDP rotate
subfield offsets in `sevid004.c`; selected generic byte and WORD writes then
passed counts 1 through 7, checking both WORD bytes in all four planes. The
subsequent candidate passed all 16 selected Full gates, the four Win3.1
mode/DOSONLY startup and normal-exit combinations, and the production Win95
installer/two-VM/four-native-command witness. DOS4GW/Nesticle was skipped
for lack of the external fixture; Win95 exit 1 does not establish normal
shutdown. Both source Windows installations remained unchanged. All eleven
host images were published with package identity
`95d80e95-adb7-456e-b82c-e9932054909f`; both W31 drivers matched the release
and SYSTEM.INI remained unchanged. The owner's repeated Win3.1 switch sequence
and final production Win95 editor interaction remain unverified.

After the desktop environment was restored, `win95-post-shell` repeated the
actual installer and production native-command witness using a fresh copy of
`O:/WINDOWS` and the released host package. The two concurrent DOS VMs, 320
callback checks and four native commands passed; source installation bytes
were verified unchanged and the owned copy and package stage were removed.
The observer again recorded an exit code of 1. This repeats the existing
runtime evidence but does not prove normal Win95 shutdown or production-host
editor and mouse interaction.

`win95-shutdown-original` and `win95-shutdown-retry-multitask` compared two
fresh `O:/WINDOWS` copies using the same released host and the same Win16
startup/ExitWindows witness. The first copy had both multitask drivers
removed; the second had both installed. Each recorded the witness boot and
Program Manager readiness files, then the observed launcher exited with code
1. Both source inventories and hashes were verified and the owned copies and
stages removed. Thus exit 1 is not specific to installing these drivers in
this control; it does not establish why the launcher returns 1 or prove that
Win95 completed its normal shutdown. The first combined runner's second case
did not start because its first case had replaced PATH; the separate retry
above is the valid multitask-side observation.

The current adjacent SoftPC main remains `6acc1193`. A further literal scan
of this project's generated `base/cvidc/*.c` found no remaining assignments
of the five affected original subfield offsets 1378, 1379, 1382, 1383 and
1407. The selected accessor and existing actual-provider fixture are retained;
this scan supports completeness for those exact offsets, not correctness of
all C-VID field references or proof that every corrected rule was reached by
a real guest.

`win95-batch-current3` revisited the existing S4 Win95 direct-batch boundary
on the published production host and released pair of drivers, using a fresh
`O:/WINDOWS` copy. Both BATs wrote their `DONE_A` / `DONE_B` markers while
the native CMD redirection files were zero bytes; the observer saw the outer
launcher exit with code 1. This reproduces the historical output symptom,
not its root cause, and does not contradict the separately proven interactive
COMMAND route. The original installation hashes remained unchanged; the owned
guest copy and package stage were removed. The first two attempts did not run
the workload because of test-script setup errors and are not runtime evidence.
This remains a Win95 acceptance investigation, without a guest patch or a new
claim about which guest interpreter emitted the old version error.

`win95-batch-current5` repeated that failure with controls in each BAT. Guest
`ver` wrote `MS-DOS Version 5.00.500`; the test COMSPEC was the isolated
package's `SYSTEM32/COMMAND.COM`, and `%COMSPEC% /c echo CONTROL_A` wrote the
expected text. Both direct native CMD outputs were still empty, both BATs
finished, and the original installation remained unchanged. A read-only byte
comparison found the exact historical `Incorrect DOS version` text in the
deployed NT COMMAND.COM, but not in the installed Win95 COMMAND.COM; the
original NT COMMAND source checks DOS version in `ConProc` before proceeding.
These observations suggest a possible version-check path but do not prove
which process displayed the historical message or why this particular native
command did not reach admission. No guest or runtime change is inferred.

`win95-batch-shells` explicitly set the PIF programs to the copied Win95
COMMAND for A and a byte-identical copy of the released NT COMMAND for B,
each with `/c` and its own BAT. PIF inspection confirmed both fields. B wrote
the version, COMSPEC, internal-command control and DONE files but its native
CMD output was empty. A produced no BAT witness before the observer timed out;
the reason is not established. This shows the NT COMMAND can execute the BAT
in that test while its explicit native command still fails; it does not prove
why native admission is missed or explain A. Source installation bytes were
unchanged, and the owned guest copy and package stage were removed.

`win95-batch-vector2` sampled DOS INT 21h through a disposable test COM in
both failing BATs. Both returned DOS version AX=0005 and the same INT 21h
entry; its first 32 bytes matched `O:/WINDOWS/IFSHLP.SYS` at file offset 1184.
The captured IFSHLP far-jump predecessor began with a stub that calls another
routine before an indirect jump. `win95-batch-vector3` sampled that indirect
pointer without executing the preceding call; it therefore cannot establish
the actual dispatch target during an EXEC request. These observations locate
the first hook only; they do not yet identify the executing DOS loader or a
safe fix. Both runs reproduced empty native output, preserved the installation
hashes, and cleaned their owned copies and stages.

`win95-batch-z` used the production package and ran two otherwise comparable
Win95 BATs: A invoked host CMD directly; B invoked the original guest
`%COMSPEC% /z` with the same CMD and equivalent redirected output. Both BATs
created DONE markers. A's output was empty, while B contained `NATIVE_B`,
establishing that the original `/z` to `cmdExec` backend can execute and
redirect the native command in this environment. The ordinary EXEC route still
did not yield that output. The Win95 observer timed out after the markers, so
this is not a normal-exit or complete lifecycle pass; the cause of the timeout
was not determined. The original installation hashes matched and the owned
guest and package copies were retired. This comparison narrows the missing
boundary but does not prove exactly which classification or conversion step
failed, or authorize a guest mutation.

`win95-batch-svc32` used a separately linked diagnostic host that records
every original COMMAND SVC, with only the PE32 test in each BAT. Both guest
EXEC calls returned status 4, both BATs completed and neither native marker
appeared. The trace contained zero SVC 7, zero SVC 8 and no VM native-command
admissions. In the production-host `win95-batch-classify-short` comparison,
both 64-bit witnesses did write their host markers and the existing classifier
reported two 64-bit results; both 32-bit witnesses returned 4 without markers
or 32-bit classification records. Its observer timed out after both BAT
markers. The diagnostic host result is not exact production-host tracing;
classification records are emitted only after successful host classification,
so their absence alone does not prove that the function was never entered.

A separate Win95 `WinExec` control used a test PE32 with only KERNEL32 imports
and a `GetVersion` file witness. WinExec returned a value above 32, but the
entry-point file was not written before the test controller exited; this does
not prove whether the program ran in guest or host. A Windows process-start
trace subscription was denied access and supplied no process evidence. These
tests do not settle PE32 ownership or justify redirecting all Win95 PE32
programs. Source installation hashes matched and owned copies were removed.

`win95-notepad2-multitask` used the released host and addon pair with a fresh
Win95 copy. An authored Win16 controller first required that the guest USER
tree contain no `Notepad` window, then called WinExec on the copied original
Win95 `NOTEPAD.EXE` (PE32, source SHA-256
`CF2D882D6EC84BB4F9E6475D3B3674E4A480153FF3D34CAAB617F1A799A45AD0`)
and recorded both the successful WinExec return and a subsequently found guest
`Notepad` window. This is a positive guest Win32 ownership control for
WinExec, not proof of the direct DOS EXEC path or interactive behavior. The
observer timed out after the witness; shutdown is not a pass. Original source
installation hashes matched and the owned guest copy and stage were retired.

`win95-dos-notepad` then used an authored DOS EXEC witness to start that
same original PE32 Notepad from VM A, while an authored Win16 controller
looked for the guest `Notepad` window and would close it if found. The DOS
open succeeded and measured 34,816 bytes, matching the original file, but
EXEC returned child status 4 and the controller did not record a Notepad
window. Both BAT completion files were written; the outer observer recorded
exit code 1, which does not prove normal shutdown. This contrasts with the
successful guest WinExec control, but a transient window could have escaped
the controller's observation, and the code returning status 4 remains
unidentified. The runner initially could not perform its own source check or
cleanup because a test-script variable shadowed the source path. A separate
same-format full inventory/hash comparison matched the retained pre-test
snapshot, then the explicitly owned copy was removed. No product or original
guest binary was changed.

`win95-batch-process-watch2` repeated the production-host 32/64 comparison
with a separate process-snapshot observer and delayed native test programs.
Both PE64 targets were observed as Windows processes parented by NTVWM, then
wrote their host markers; neither PE32 target was observed or wrote a marker,
and both DOS witnesses returned status 4. Snapshot polling can miss a short
process, so this is not proof that no PE32 process was ever created. Both
batches wrote their completion markers, the outer launcher returned code 1,
and the original installation was hash-verified and the owned copy retired.
An earlier observer attempt failed before guest startup because the separate
PowerShell runner lacked its file-hash module; it is not runtime evidence.

`win95-batch-exec-controls2` ran an authored COM witness in each failing
batch and recorded real DOS INT 21h open, EXEC and child-status results.
After the witness released excess DOS memory, both VMs opened the native
host CMD successfully, EXEC returned carry clear, and the child's termination
status was `0004`. A missing-file control returned carry set with error 2;
a normal test DOS COM returned carry clear and status `0025`. Both batches
still reproduced empty native CMD output. The initial `exec-controls` run
omitted memory release and its DOS control failed with error 8; it is not a
valid successful-EXEC control. The published host CMD is x64, and its static
MZ stub would exit with code 1, so status 4 alone does not identify the code
actually executed. The source Win95 installation was hash-verified and the
owned test copy and stage were retired. No guest or product binary was changed.

`win95-batch-wowcmd-size`, `win95-batch-pe32` and `win95-batch-z32` narrow
the above conclusion. In both VMs, opening `C:/Windows/System32/cmd.exe`
through the guest returned the 261,120-byte 32-bit CMD, matching SysWOW64;
the 339,968-byte 64-bit CMD copy returned status 0, while hash-identical
copies of the 32-bit CMD returned status 4. Authored PE32 and PE64 controls
have a DOS stub returning 51, native code returning 37 and a per-VM host-file
witness. Ordinary EXEC of PE64 returned 37 and wrote both host witnesses;
ordinary EXEC of PE32 returned 4 and wrote neither. Outside Win95, the
published Run16 executed both controls, returned 37 and wrote their witnesses.
In the separate Win95 `/z` comparison, ordinary EXEC of PE32 A did not write
its host witness, while original COMMAND `/z` for PE32 B did. Both BATs wrote
DONE; the observer timed out, so no normal-exit claim follows. Thus ordinary
EXEC is not generally missing: the reproduced failure is specific to the
32-bit payload route in this VM context. The precise failing component and
any relationship to filesystem redirection remain unproved. All guest copies
were retired and source installation hashes matched.

`win95-batch-termtrace2` captured the DOS termination site for the PE32
failure in both VMs. The exact instruction bytes match the original Win95
`SYSTEM/CONAGENT.EXE` (SHA-256
`086FA12CCD06C56636BF90134F9E2CE98407E6B894CB6E7C3F31622ADCC3348E`),
which exits with `AX=4C04`; the PE64 control returned normally. Static
inspection identifies more than one route to this exit, including agent
initialization and the VCOND 0209 call, so this does not yet identify which
route failed. `Incorrect DOS version` also occurs in CONAGENT; previous
attribution of that message to COMMAND alone was incomplete.

`win95-batch-vcond-self` tried to observe the VCOND query but its positive
self-check did not hit the hook, so zero observed queries are inconclusive.
`win95-batch-open-trace` observed CONAGENT's initialization open call in both
VMs: carry clear and handle 5, while the PE32 result remained 4 and the PE64
control remained 0. The hook did not establish whether later initialization
or VCOND failed. Both runs verified the original installation unchanged and
removed their disposable guest copy; the harness reported missing native
output, and neither run is an acceptance pass. No guest or product code was
changed.

`win95-batch-io-trace` and `win95-batch-vcond-query` extended the disposable
DOS witness to record file service return values. In each PE32 case the agent
successfully opened its executable, read its header and resource records, and
read its message resources; the witness still returned 4. This excludes a
simple failure to open or read the agent executable, but does not prove the
rest of initialization or the subsequent VCOND call succeeded. The INT 2F
query counter was corrected to include null service results, yet its parent
self-query still did not reach the hook; the query observation is therefore
not usable as a negative witness. PE64 controls still returned 0. Original
installation hashes were verified and the owned guest copies removed. These
are diagnostic results, not a passed native-output regression.

`win95-batch-dos-version` captured INT 21h/AH=30h at the original
CONAGENT initialization call (return IP 0299): AX=0005 in both VMs. Its
original code requires AX=0007 and returns carry on a mismatch; on both
exits the agent's VCOND pointer and state were still zero and carry was set.
This identifies a concrete pre-VCOND DOS-version failure in this scenario.
The existing launch package's SETVER table supplies 7.0 for WIN.COM and
VMM32.VXD but does not list CONAGENT.EXE. That omission is a possible
configuration remedy, not yet a demonstrated complete fix.

A test-only INT 21h version substitution (`win95-batch-dos7-control`) timed
out and did not produce both requested witnesses; its only observed B record
returned 0 but does not establish the intended agent path. It therefore does
not prove that 7.0 resolves the operation, and no equivalent substitution was
added to product code. The source installation was hash-verified unchanged
and the temporary guest copy retired.

`win95-batch-dos7-scoped` repeated the test-only version substitution with
the caller segment constrained to the observed CONAGENT initialization.
The observer timed out, neither VM produced the requested completion record,
and the harness reported missing native output. This still does not show a
working version-only remedy. The original source matched its recorded hashes
and the disposable copy was removed.

`win95-editors-production` ran the formal two-VM editor fixture with mouse
menu and save witnesses against package-rotate (NTVDM SHA-256
`695801153810E17C0767A42DE1D735CC730307578147E1CD31DAB81018AB3D1A`,
matching deployed O:/winnt) and the released drivers. The test observed its
startup READY marker, but the observer timed out and both saved witness files
remained empty; it did not establish editor interaction or normal shutdown.
The fixture requires a diagnostic host for its test-only BOP markers, so this
production-package invocation was invalid and is not evidence of a product
regression or a substitute for the earlier diagnostic-host pass.
The source installation hashes matched and the owned guest copy was removed.

`win95-editors-production-welcome` repeated the production editor run with
the exact welcome-window dismissal used by the earlier diagnostic pass. It
still timed out with READY but without completed editors or saved text.
This invocation is also invalid because the fixture requires diagnostic BOPs.

`win95-editors-diag-control` used the same current source installation,
driver pair, observer, dismissal and fixture with the retained diagnostic
package. It passed two editor VM identities, both menus, five mouse receipts
and both save contents; its outer Win95 exit was 1 and normal shutdown is not
proved. `win95-editors-ab-ntvdm` then used that diagnostic package with only
its NTVDM replaced by the deployed production NTVDM, restamped together as a
private test package. It timed out at READY with no editor or save witnesses.
The fixture requires the diagnostic-only BOP interposition; replacing NTVDM
removed the very test interface, so the mixed run is invalid and cannot
attribute any product regression to NTVDM. The mixed package was used
only in isolation and was not published. All three runs hash-verified the
original installation and retired their guest copies.

`win95-production-native-recheck` used the released driver pair installed
by the actual multitask installer and the production package, with the
production-native-only witness (no diagnostic BOP markers). Both concurrent
VMs passed identity and generation checks, 320 callback checks, and four
native command return/register/flags/stack checks. The observer saw exit 1;
this is not proof of normal Win95 shutdown, physical input, or editor menus.
The original installation hashes matched and the guest copy was removed.

The Win95 editor fixture now preflights the expected diagnostic-host marker
strings before creating a guest copy. The retained diagnostic image contains
both; the ordinary production image was rejected immediately and no output or
guest-copy directory was created. This is an applicability check, not proof
that a package with those strings implements the test interface correctly.

Original DOS source tracing identifies the existing per-program version
mechanism: `Scan_Special_Entries` searches the loaded SETVER table by executable
name; EXEC writes the selected `Special_Version` to the new PSP; `Get_Version`
returns that PSP field. The installed private Win95 launch SETVER table was
read-only inspected and contains WIN.COM=7.0 and VMM32.VXD=7.0, ending there;
it does not contain CONAGENT.EXE. The original runtime SETVER table was also
read-only inspected. This is a source-level explanation consistent with the
observed AX=0005, not a runtime proof that adding an entry alone completes the
Win95 operation. No guest binary or installed configuration was modified.

`win31-production-native` used the ordinary current package, released driver
pair and the production-only DOS witness. Enhanced-mode DOSONLY=0 reached the
desktop and exited normally. Two concurrent DOS VM identities, 320 callback
checks, and both 54:08 native command returns per VM passed; this witness
intentionally excludes 54:0A and physical keyboard/mouse. The original Win3.1
installation was hash-verified and the disposable copy removed.

A read-only inspection found that the existing user installation's
`O:/WINDOWS/PATCH/WIN.CMD` contains two references to the removed test stage
`O:/tmp/nca7/system32`; the referenced Run16 is absent, while the deployed
`O:/winnt/system32/run16.exe` exists. The generated launcher template in
`tools/win95-launch/APPLY.CMD` instead writes the selected Run16 path. The
origin of the pre-existing installed launcher has not been established.
An attempt to correct only those two paths in the existing installation was
rejected by automatic approval review because it would write to the guest
installation; no installation file was changed. This launcher observation
is separate from the isolated tests, which use their own copied WIN.PIF.

`win95-shutdown-witness2` extended the production-native-only test with a
Win16 marker immediately before its `ExitWindows` call. After installation
via the real tool, both VM identity and 320 callback checks passed, all four
native calls returned, and the marker was present after both VM retirements.
The observer saw the outer process exit with code 1, so the marker establishes
that the call site was reached, not that Windows shut down normally. The first
attempt failed before launch because the new PowerShell field was incorrectly
nested; the corrected attempt above is the actual runtime result. Original
installation hashes matched and the disposable copy was removed.

`win95-shutdown-return` extended the call-site witness with a second file
written only after `ExitWindows` returns, including its AX value. Both VM
retirements and the pre-call marker were observed, the outer process exited
with code 1, and the return marker was absent. This does not distinguish a
successful non-returning shutdown from termination during shutdown. Prior
same-host controls with and without the multitask drivers both returned 1, so
this exit code alone is not evidence that the multitask driver caused it.
The original installation hashes matched and the disposable copy was removed.

The current launcher source was also traced read-only: the PIF route waits for
the service's parent-completion event and obtains its result through
`BaseCheckForVDM`; `run16` returns that result unless a separately latched
service failure supersedes it. In the original DOS command path,
`cmdmisc.c` takes `VDMInfo.ErrorCode` from the guest command return and can
assign it to `VdmExitCode` at terminal shutdown. These source paths identify
possible owners of a numerical result, but the existing Win95 logs did not
capture which value or branch produced the observed 1. They therefore do not
establish either clean shutdown or a guest/host fault.

`win31-production-comspec43` and `win95-production-comspec43` ran the
ordinary production package and released drivers with a test-only native
COMSPEC returning 43. In each system both concurrent DOS VMs issued 54:0A,
observed that exact exit value with preserved registers, flags and stack,
and passed the 320 callback checks. Win3.1 reached desktop and exited
normally; the Win95 observer exited 1 after reaching the ExitWindows call
site, without a return witness. The initial Win3.1 zero-exit COMSPEC control
also passed. This tests actual execution and continuation, not physical or
interactive shell input. Both source installations matched their hashes and
the disposable copies were removed. After adding this mode, production 54:08
regressions passed again for both Win3.1 and Win95.

A fresh read-only deployed-hash check matched all 11 host-image manifest
entries against `O:/winnt/system32`. The two installed `O:/w31/PATCH` drivers
matched the released NTVDM64.386 and INSIGNIA.386. The existing
`O:/WINDOWS/PATCH` contains neither driver, and its SYSTEM.INI has no entry
for either, so that Win95 installation is not presently prepared for the
multitask feature. Isolated Win95 tests explicitly install the drivers in
owned copies; their passes do not show that the user's existing Win95 tree is
installed or ready for manual acceptance. No installation was changed.

The owner subsequently granted permanent authorization to modify the Win95
installation. After confirming no project processes were active, the two
expired `O:/tmp/nca7/system32` paths in `O:/WINDOWS/PATCH/WIN.CMD` were
replaced with `O:/winnt/system32`. The actual `win-multitask/APPLY.CMD`
installed INSIGNIA.386 and NTVDM64.386 in that installation; both hashes
matched assets/release, and SYSTEM.INI contains both device entries. This is
installation and configuration evidence, not a Win95 runtime or manual
acceptance pass. The installed original guest binaries were not modified.

After the owner authorized Win95 installation changes and requested the agent
run tests first, the deployed Run16 launched the installed WIN.PIF in a private
desktop. The Windows 95 frontend appeared without an observed host error
dialog during 15 seconds; this title alone does not establish desktop readiness
or normal shutdown. `win95-installed-native` then used a disposable copy of
the now-installed tree, explicitly staging both released driver images, and
the production package. Two VM identities, 320 callbacks, four native command
returns and the post-retirement ExitWindows call-site marker passed. The outer
process exited 1 without an observed ExitWindows return; normal shutdown is
not proved. `win95-installed-editors` used a separate diagnostic host to drive
two editor VMs; both menus, five mouse receipts and the saved `aaa`/`bbb`
contents passed. This is diagnostic input, not physical-input or production
editor acceptance. Both test runners verified the installed source inventory
and hashes unchanged and removed their owned copies. An optional instance
image parameter was added to the identity runner so this check does not
silently drop the installed instance driver in its copy.

On owner request the deployed Run16 was launched against the installed
Win95 PIF. A private-desktop observer saw a frontend titled Windows 95, but
that title did not prove desktop readiness. A separate visible-desktop attempt
produced a black capture; window activation failed twice and no UI input was
performed. A further direct launch using a cleaned process environment stayed
alive for 30 seconds, after which the owned test process was terminated; all
project processes were absent afterward. These observations do not distinguish
capture/activation failure from a guest display/startup failure and are not a
production interactive pass. The independently run diagnostic editor checks
and production command checks remain scoped as recorded above.

A privileged, read-only process-tree check corrected the earlier cleanup
assumption: ordinary sandboxed process enumeration had missed the agent's
live Win95 Run16/NTSRV and related workers. The explicitly identified owned
processes were stopped under the owner's standing authorization, and an
elevated process-tree check confirmed no project processes remained. The
prior black desktop capture and intervening runs with these residual instances
are not evidence of a product black-screen regression.

`win95-clean-instance-frame` then ran the installed WIN.CMD with the production
host on a private desktop, from a clean process state. The task-only observer
read the actual NTCON-published 640x480 graphics frame before ending its owned
process. It shows the Win95 desktop, taskbar and welcome dialog; the PNG SHA-256
is B6B638072D86E37B2E278486DF3045514D65599C75DB7426EEDDAEF28829BF3B.
This establishes installed-system desktop readiness for this run, not physical
editor input, 54:0A interaction or normal Windows shutdown. The observer ended
its own timed test; an elevated process check found no surviving project
processes. No original guest binary was modified.

A read-only check of the owner's named editor files identifies
`O:/winnt/edit.exe` as AMD64 PE (SHA-256
`5F54A0FA8CBF5423AEF8BE8502173A59183CF3ADBC913212B1066EF8FFF3D9C0`)
and `O:/winnt/edit.com` as a DOS COM image (SHA-256
`E0A0B24FEE4037CB050670661C30AD7ECC0EA9483938152FCA3D807C443E8A46`).
The latter contains the `QBASIC.EXE` and `/EDCOM` launcher strings, and
`O:/winnt/QBASIC.EXE` exists. Therefore the separately reproduced Win95 PE32
CONAGENT failure is not itself proof that either of these specific files fails;
it remains an independently recorded compatibility gap. File classification
alone does not prove interactive operation or the complete child chain.

`win95-guest-input-mode-restore` used the production host package and released
drivers in an isolated copy of the installed Win95 tree. Two DOS VMs and their
native 54:0A children were simultaneously live. A Win16 controller focused
each VM in turn and used guest USER `keybd_event` to send its distinct key;
the native children received A=`a` and B=`b`, and both guest continuations
passed. The 320 callback identity, register, stack and flags checks also
passed. The controller reached `ExitWindows`, but its return was not observed;
this is not proof of normal shutdown. The original installation's bytes were
verified unchanged and the temporary copy was removed.

`win95-guest-input-reverse-mode-restore` compiled the same test helper with
reversed expected keys. It failed the native continuation as intended, and
the source installation was verified unchanged. These tests exercise guest
USER-synthesized input through the production host path, not physical input,
mouse interaction or the actual EDIT programs.

`win95-guest-input-reverse-order` repeated the production guest-input witness
with VM B focused and keyed before VM A. Both distinct receipts and all 320
callback checks passed. The ExitWindows return remained unobserved; the
original installation was verified unchanged and the owned copy removed.

The owner reported that Win95 blue-screened on mouse movement immediately
after desktop startup. `win95-mouse-repro3` and `win95-mouse-burst100` ran
the installed production package and addon pair on a private desktop. A
test-only frontend hook delivered one, then 100 alternating relative motion
records to the production input sink; the sink acknowledged both deliveries.
The captured frame after each run still showed the Win95 desktop. These runs
did not reproduce the report and do not exercise physical Raw Input or prove
the owner's failure absent. The observer ended each owned run after capture.
The first hook attempt targeted a window recreated during startup and did not
deliver input; it is not a negative test. No product or guest code was changed.

`win95-mouse-before-after` repeated a single motion with the installed launcher's
IME environment and captured the same frontend immediately before and after
the sink acknowledgment. The visible guest pointer moved from approximately
(320,240) to (160,80), and the desktop remained visible. This establishes guest
motion for that injected record, but not physical Raw Input or the blue-screen
report. The observer terminated its owned run after the final capture.

`win95-mouse-script-chain` used `run16` on the installed `PATCH/WIN.CMD`
instead of submitting WIN.PIF directly. The frontend acknowledged one injected
motion, the before/after captures show the guest pointer moving from roughly
(320,240) to (160,80), and the desktop remained visible. This also bypasses
physical Raw Input; it neither reproduces nor disproves the owner's blue screen.

`win95-mouse-menu08` used the installed launcher, production package and
drivers on a private desktop. A test-only frontend input-sink hook moved the
guest pointer and clicked Welcome's close button, Start, Programs and the
MS-DOS item. Sequential graphics captures show each menu state. The prompt
transitioned to the Console; its captured `ver` output reported the host
Windows version, `dir` produced a directory listing, and after `exit` a
captured Win95 desktop was visible again. This run did not reproduce the
reported intermittent blue screen. Mouse events bypassed physical Raw Input,
and Console keyboard records were synthesized; this is not physical-input
acceptance, proof of normal Win95 shutdown, or proof that every run succeeds.
The observer ended its owned processes after the capture.

`win95-mouse-edit-com2` continued the mouse-menu scenario into the Win95
MS-DOS Console. After the visible `EDIT.COM` welcome, a synthetic Escape and
Alt-F exposed the File menu including Exit; selecting Exit returned to the
DOS prompt, and `exit` returned to the Win95 desktop. It used production host
and addon images, frontend mouse injection and Console keyboard records.
`win95-mouse-edit-exe` and `win95-mouse-edit-exe2` also reached the native
EDIT.EXE File menu, but the probe did not establish editor exit or desktop
return; the latter reported an invalid handle while the menu remained in the
captured Console snapshot. That is a failing probe result, not a diagnosed
product defect. Neither case proves physical input or two-VM isolation.

`win95-mouse-edit-exe3` narrowed the native-editor probe failure: its input
writer returned success for Escape, but the observed File menu did not close
before the probe deadline, so Ctrl+Q was not sent. A successful input write is
not proof the native editor consumed that record; the captured view may also
be stale across Console handoff. This remains undiagnosed and is not a product
fix or acceptance result.

`win95-mouse-edit-exe4` re-opened active CONOUT at each probe milestone to
test the stale-output-handle hypothesis. The File menu remained visible after
Escape and the menu-dismiss milestone still failed, so that change alone did
not explain or fix the result. Input ownership/consumption remains unproved;
the diagnostic observer change was not incorporated into product code.

`win95-mouse-edit-exe5` repeated the current-buffer observation and queried
the probe's Console input queue after the unchanged-menu timeout. The queue
query succeeded with zero pending records; this proves only that no input
records remained on that queue, not which reader consumed Escape or whether
the native editor received it. The File menu remained visible in the
observation. The failure remains open and no runtime change is inferred.

`win95-native-escape-probe` used the same mouse-menu and DOS launch route to
run a test-owned native console program. After its readiness marker, the
program's `ReadConsoleInputW` received a key-down with VK_ESCAPE=27 and
UnicodeChar=27; it returned to the DOS prompt, and EXIT returned to the Win95
desktop. This proves Escape reached that native test program in this run,
not that EDIT.EXE consumed it: the editor may use a different Console mode or
read API. Its temporary `O:/tmp/KREC.EXE` was hash-checked and removed.

`win95-native-escape-vt` repeated that route with a test-owned native program
which enabled `ENABLE_VIRTUAL_TERMINAL_INPUT` and read through `ReadFile`.
It observed byte 27, returned to the DOS prompt, and the desktop was visible
after EXIT. The installed EDIT.EXE imports `NtReadFile`, but its exact mode
and complete input sequence were not captured; this control does not prove
the editor received Escape. The temporary probe was hash-checked and removed.

During `win95-edit-mode`, a separate read-only process attached to the unique
test-owned EDIT.EXE Console and observed input mode `0x288`, including VT
input. `win95-mouse-edit-exe6` then attempted File-menu End and Enter instead
of Escape. The menu disappeared, but the DOS parent prompt did not return;
the resulting editor frame contained a `1`. This does not establish whether
the synthetic navigation was interpreted as intended or identify a product
failure. Both test processes were retired by their owner.

`win95-mouse-edit-exe7` used the same production-package mouse-menu route,
opened the actual native EDIT.EXE File menu, and sent `x` to select Exit.
The test observed the parent DOS prompt return and, after DOS EXIT, captured
the Win95 desktop again. This is a positive synthetic keyboard/menu and
frontend-injected mouse result; it does not explain the preceding Escape or
End observations, prove physical Raw Input, or exercise two simultaneous
editor VMs. The observer retired its owned processes after capture.
The one-off observer source delta is retained as
[`win95-mouse-menu-probe.patch`](../../../docs/etc/evidence/historical-audits/t481-s9/win95-mouse-menu-probe.patch)
(SHA-256 `E401DADF3A89FFE2CAE3DDAC3D02FFAC0A9BC93251AF5457D5B0FC74D65791AE`);
it contains fixed installation paths and screen coordinates and is not a
general-purpose or physical-input test.

`win95-production-editor-guest-mouse4` and the final renamed-runner repeat
`win95-production-editor-guest-mouse5` used two prompt windows in an isolated
Win95 copy and the production host and addon pair. Guest USER synthesized
keyboard and absolute mouse events saved `aaa` and `bbb`, six checked mouse
receipts matched target coordinates, and both prompt windows closed. The source
installation hashes matched and the owned copy was removed. The original
relative-motion test overshot both coordinates by a factor of two; the test
uses guest USER absolute coordinates instead. The two window titles do not
independently prove VM identities or simultaneity of both editors. The outer
Win95 exit was 1, so normal shutdown is not established. Physical Raw Input
and the owner's intermittent mouse blue screen remain unverified.

`win95-production-editor-pwsh3` repeated the guest USER keyboard and mouse
case under modern pwsh, PID 23932, started 2026-11-09T18:38:59Z, using
`build/t481-s9/package-rotate`; its NTVDM SHA-256 was
`695801153810E17C0767A42DE1D735CC730307578147E1CD31DAB81018AB3D1A`,
matching the deployed NTVDM. The runner exited 0, saved both expected texts,
checked six mouse receipts and verified source installation bytes; its owned
`O:/tmp/q98` copy was removed. The outer Win95 result remained 1, and VM
identity, physical input, and normal shutdown were not proven. The earlier
`win95-production-editor-pwsh2` run mistakenly used the diagnostic package;
it is not evidence for the released host package.

The older diagnostic editor case timed out with both the current runner and
the committed HEAD runner under the same modern pwsh invocation: PIDs 5984
and 5468, starts 2026-11-09T18:35:04Z and 18:37:04Z, respectively, both
exited 1 after the observer timed out. Their guest controllers and the prior
passing diagnostic control share SHA-256
`F59466BA27849EB64742D16B6400868E60B4F644029F0B776F9FB38C9774EF90`.
This comparison does not establish the timeout cause or prove the diagnostic
test passed; it does not demonstrate a regression caused by the runner edit.
Both timed-out runs reached two prompt readers but produced no EDITORS.BIN;
the earlier passing control also reached two readers and did produce it.
The temporary HEAD runner and isolated guest copy were removed.

`win95-editors-diag-focus` repeated the diagnostic case after making the
existing optional Welcome dismissal run during each prompt activation wait,
as the production-input path already did. Background modern pwsh PID 30164
started 2026-11-09T18:43:18Z and exited 0. The fixture observed both editor
menus, distinct diagnostic VM identifiers, two completions, five mouse
receipts and both saved texts; the source hashes matched and `O:/tmp/q98` was
removed. The timed-out runs issued no diagnostic keyboard injections, while
this run reached both command admissions. This supports a fixture activation
wait problem; it does not prove exactly which guest window blocked focus.
Outer Win95 exit remained 1; physical input and normal shutdown remain open.

`win95-mouse-menu-burst` queued 100 alternating mouse-motion records before
repeating the same menu, VER, DIR and EXIT scenario. Captures and console
snapshots show the menu path, command output and desktop return; no blue screen
was observed. Because the fullscreen handoff destroyed the original hook
window before its FIFO acknowledgement, the report's generic
`input-sink-acknowledged=yes` only reflects the test's console-success branch:
it does not prove all 100 queued motions were accepted. This is not physical
Raw Input or normal Win95 shutdown acceptance.

## Owner's reproduced Win95 blue screen

On 2026-11-09 the owner reproduced the fault and requested live observation.
Read-only process inspection identified deployed Run16 PID 7040, NTSRV
18540, NTCON 4952 and NTVDM 39836. A read-only NTCON graphics-frame probe
captured the actual 640x480 frame (`owner-blue-native.ppm`, SHA-256
`EFB218666C0929037A281EF1165AFF8D75D5F4837FA26CE1AF7AEBAC95939CBA`).
The frame displayed a Windows blue screen whose Chinese glyphs were corrupted.
A bounded NTVDM full-memory snapshot in `build/t481-s9/owner-win95-blue.dmp`
(47,518,218 bytes; SHA-256
`3D0D1E0E8857E7CBBADCB069B2B41E4CC933CDF294EE8641DEA742C29D062DCC`)
contained the original GBK text: fatal exception `0D` at `032F:00000799`,
and the current application would be terminated. This proves the displayed
guest exception and its text, not the responsible instruction or component.
The deployed NTVDM and NTCON hashes match the published package; both authored
drivers were present in the Win95 installation. The instance was not closed
or manipulated. The snapshot is task-owned evidence and must be retired after
its useful findings are recorded; it is not a release artifact.

The dumped CCPU state identified current CR3 `002f3000` and current LDT base
`80099000`. Walking the captured guest page tables resolved selector `032f`
to descriptor bytes `bf 0e 00 90 12 fb 00 80`: code base `80129000`, limit
`0ebf`, 16-bit, present ring-3 code. The captured page-table mapping of
`80129799` yielded bytes `64 88 0d`, decoded in 16-bit mode as
`mov [fs:di], cl`; nearby instructions form a byte-copy loop. The exact
18-byte loop occurs at file offset `0xdd0` in the installed original
`SYSTEM/DIBENG.DLL` (SHA-256
`E9A819064F841185370EF62E1F49DA8E80596D53FD49001390DF7849C68EB2CD`),
whose NE segment 1 begins at file offset `0x640`. Thus the faulting offset
`0x799` matches that module's first segment. These are snapshot-derived
observations, not proof of the invalid operand, failing state owner, or root
cause. The page-table and descriptor values were read after the exception;
subsequent mapping changes cannot be excluded without further evidence.
The original NE export table identifies segment 1 offset `0219` as
`DIB_MOVECURSOREXT`. Static disassembly shows a call from `02d9` to `0471`,
then from `0566` to `06a3`; that routine loads `FS:DI` from `[BX+78]` and
branches to the `0799` copy loop. This establishes a cursor-movement code
path reaching the same instruction, consistent with the owner's mouse action;
the saved exception does not by itself prove that this was the precise caller
or establish the fault-time FS selector, DI value, or descriptor limit.

Further snapshot reconstruction found LDT aliases `03b7` and `03e7` for a
data segment at `80123120` containing the expected DIBENG fields: pitch 1024,
640x480, 8-bit and two cursor-save records. The first and second records
contain pointers `1fd7:0000` and `1fd7:1980`, respectively, and a 48x34
extent. Snapshot selector `1fd7` describes a writable present segment at
`80184900` with inclusive limit `32ff`; the two offsets and limit correspond
to two 0x1980-byte buffers. Adjacent to the saved `032f:0799` return frame,
the snapshot contains the sequence `1fd7`, `00d3`, `03b7`, `12a73300`,
`00083072`, followed by other register-sized values. The selectors match
the cursor-save pointer, DIBENG's source selector and this data segment;
the low word `3300` is exactly one beyond the cursor-save segment limit.
This is strong evidence of a target-segment boundary violation, but the
surrounding exception-handler save layout has not yet been verified, so the
`3300` word is not yet asserted as the fault-time DI register. Nor does this
establish why the offset reached that value or which component corrupted it.
If that value is confirmed as the attempted offset, the selected CCPU
`limit_check` treats a byte access beyond an expand-up segment's inclusive
limit as `GP(0)`. This is the expected bounds check; a fix must explain the
out-of-range offset or prove the descriptor/state is wrong, rather than
silencing the exception.
For an independent cross-check, the captured system VM control block at
`c15200e8` has `CB_Client_Pointer=c13a1f70`; the first dword of that VMM
client frame is also `12a73300` (EDI, low word `3300`) according to the
locally retained VMM `Client_Reg_Struc` definition. This client frame is the
post-fault state, so it corroborates but does not independently prove that DI
was unchanged from the faulting instruction.

The same `EDI=12a73300` / `ESI=00083072` pair also appears in a
pushad-shaped sequence in guest stack memory at linear `80001f6e`, with
`EBP=0000ce50` and a nearby `0799:032f`, flags `0286`, and stack
`0087:0fc4` record. `BP=ce50` is consistent with the recorded sign and parity
flags following the loop's 16-bit `dec bp`; DIBENG loads that counter from
the cursor-record width, which is 48 in the later snapshot. This strengthens
the corrupted-loop-state hypothesis, but guest stack memory contains saved
historical frames and the exact exception save path still needs confirmation
before treating the entire sequence as an unambiguous fault-time register set.

The saved privilege-transition frame records `SS:SP=0087:0fc4`; the captured
LDT and page tables resolve that stack, whose first words are `0fe8 0569
0fe8 01a4`. In DIBENG segment 1, `0569` is the return from the call at
`0566` into the failing copy helper, and `01a4` is the return from the call
at `01a1` into its caller `0471`. The NE export table places `01a1` in
`DIB_CHECKCURSOREXT` (export begins at `012a`). This stack evidence identifies
the actual cursor-check path for the saved frame; the earlier
`DIB_MOVECURSOREXT` observation was only another static caller of `0471`.

The selected mouse source was traced without modification. The original
`BOP BF` routes to `mouse_EM_callback`; its movement case calls
`mouse_EM_move`, which updates the mouse state and passes the event to
`mouse_update`. The latter can suspend mouse interrupts and enter a registered
guest callback, then issues the original PIC EOIs; `mouse_int2` restores the
saved 16-bit registers and resumes interrupts. This is an actual selected
source path, not evidence that the owner's fault entered it or that its
register restoration is wrong. A fault-time witness is still required before
changing the original behavior.

`win95-start-stress3` used a separate copy of the live installation and the
hash-matched published host/addons on a private desktop. The test-only
frontend sink received 40 movement/click cycles at Start and acknowledged
the full FIFO; the captured final 640x480 frame shows the Win95 Start menu
and no blue screen. The receipt proves frontend acceptance, not delivery of
every record to Windows or physical Raw Input. The observer was intentionally
retired at its deadline, so its timeout is not a Windows shutdown result.
The source inventory was hash-verified except the active `WIN386.SWP`, which
was excluded rather than read or copied; `O:/tmp/q98` and the owned stage
were removed. The user's faulting instance was not touched. The first attempt
could not hash the live locked swap; the second reached a frontend but the
probe's mixed-separator launcher path failed its image-identity check before
input, and is not a product result. The third used a native Windows path.
The one-off observer delta is retained as
[`win95-start-stress.patch`](../../../docs/etc/evidence/historical-audits/t481-s9/win95-start-stress.patch)
(SHA-256 `025140771185A18F5856C1FAEFD2B974C18357B65C0079DE3C47A57B91153FE4`).
This non-reproduction does not invalidate the owner's captured exception.

The concurrent Win3.1 batch comparison was already running when the owner
moved batch work to S10. Its isolated runner exited 1 without its VMLOAD
witness; it cannot answer the batch question. The source hashes were verified
and `O:/tmp/q98` was removed. No further batch investigation is admitted to S9.

The owner subsequently observed another blue screen while using `EDIT.COM`:
mouse clicks did not work, and Escape was pressed in an attempt to dismiss
the Welcome message. The retained frame shows exception 0E at 0137:BFF70020,
distinct from the previous 0D at 032F:00000799. The post-fault NTVDM snapshot
`build/t481-s9/owner-after-user-click.dmp` has SHA-256
`5306b623ad7f48a4a36dc0a02dd094f3b22b80183a50feca34064242eda76e49`;
the frame `build/t481-s9/owner-after-user-click.ppm` has SHA-256
`b4e94420f34c790a71b87f33a636aa18000add9659906754f3a8d26f1ce6b6d6`.
Installed `KERNEL32.DLL` has preferred image base BFF70000; its first code
section begins at BFF71000, so offset 20 is in the image-header range. This
is an address relationship, not proof of cause or of a shared cause with 0D.
The snapshot was captured after the blue screen, not at the fault instruction.

A read-only scan of the post-fault dump found guest memory records matching
the 32-bit `EXCEPTION_RECORD` layout: access violation, instruction address
00000005, write access to BFF70020. Other records identify reads at
BFF766A9 and BFF85C39 while handling exceptions, and 970 matching records
have address 83FC83FB; the latter may include stale or repeated stack data.
The pre-input and previous blue-screen snapshots had no matching records by
this scan. Their presence is evidence of an exception cascade, but memory
scanning alone does not establish chronology, the first fault, or causation.
The installed KERNEL32 code at BFF766A9/BFF85C39 is exception-dispatch code.

The repeated 83FC83FB records were checked against their adjacent x86 guest
CONTEXT: 970 have the same exception address as saved EIP; 963 consecutive
record offsets differ by 0x1c8 bytes. For two sampled records, saved EBP+18h
contains 83FC83FB, and saved EBX is 0084FF50. The bytes at 0084FF50 include
`f9 83 fa 83 fb 83 fc 83 fd 83 fe 9f e5 ...`; this is consistent with a
record pointer being interpreted from non-handler data. The installed
KERNEL32 exception dispatcher at BFF85C39 reads `[ebx+4]` as a handler, and
BFF766B5 calls the corresponding argument `[ebp+18h]`. These observations
support repeated dispatch to an invalid handler value, but do not establish
when or why that record pointer acquired this value, nor a specific mouse or
CPU defect. The snapshots preserve after-fault state, not a live first-fault
trace.

The saved guest FS selector 1F2F resolves through the saved LDT to base
81546858. Its FS:0 value is 007E2FB8. Walking the linked exception records
from that head in the post-fault snapshot reaches 976 nodes whose handler is
BFF766C4, followed by record 0084FF50 with next value 83FA83F9 and handler
83FC83FB. The previous record is 0084F9EC. Thus the invalid handler is not
just a loose byte pattern in the dump: it is reachable from the saved active
exception chain. This still does not show when the original chain became
invalid or what wrote those bytes.

For the same saved FS selector, the pre-input snapshot has FS:0 = 0084FFB8,
whereas the post-fault snapshot has FS:0 = 007E2FB8. Guest bytes at 0084FF50
also differ between these snapshots. They are snapshots of different points
in a live session, so this comparison does not by itself identify a writer;
it does confirm that the bad chain is not simply the pre-input state.

The owner reports that text-mode mouse movement and clicks work in Console
and Window, graphics-mode operation remains stable without mouse movement,
while graphics-mode mouse movement can lead to blue screens or illegal
operations. These are owner observations, not yet a controlled A/B test.
A later live session displayed a guest `Kernel32` illegal-operation dialog
over an MS-DOS Prompt containing an `edit.exe` session. Its NTVDM PID was
4828; the previous blue-screen instance had already exited. The read-only
snapshot `build/t481-s9/owner-illegal-operation.dmp` has SHA-256
`25ff45f81b59598c5ad9c4bda8e6636acebdf4572b59fda20f84427f42661c46`;
`build/t481-s9/owner-illegal-operation.ppm` has SHA-256
`556b3a42aabdaf7607d5a9a78975c43e383361318979bb53d54f4dd9a02e6a8b`.
A keyboard probe to expand Details could not acquire foreground and sent no
input. A scan for the previous 32-bit exception-record layout found no match;
this does not prove that the faults are unrelated.

The owner subsequently reported that the illegal-operation dialog vanished
and the guest no longer responded except for mouse-pointer movement. NTVDM
PID 4828 and NTCON PID 16440 remained alive. Two samples showed NTVDM CPU
accumulation increasing (632.94 to 646.78 seconds); thread 36280 was running.
The read-only snapshots `owner-unresponsive-after-error.dmp` and
`owner-unresponsive-sample2.dmp` retain two different native instruction
addresses for that thread. These observations distinguish a live busy process
from exit, but do not yet identify the guest loop or its cause. Do not use
the separately built diagnostic map as if it matched this released binary.

The released image has no available matching symbol map. Its instruction
pointer global was inferred from the deployed image's disassembly and the
independently matching CCPU register-array layout; the inferred control
registers include CR3=002F3000, matching the guest paging snapshot. Read-only
samples report guest IPs C000397A and C0003828 after the loss of response,
while the earlier dialog snapshot reports C000A0C4. Guest bytes at each IP
are mapped and readable. These are samples, not proof of a repeating loop,
not a matched-symbol attribution, and not the triggering fault.

Disassembly of the installed DIBENG cursor-save helper shows that at 0791
it loads BP from the cursor record width, then 0795-07A0 copies one byte and
executes `dec bp; jnz` for each pixel. The post-fault frame contains BP=CE50
and DI=3300; the later cursor records report width 0030. If these values
belong to the actual fault and no nested state change occurred, a count that
began at 0030 could not naturally reach CE50 without passing zero. A count
that began at zero would wrap and could reach CE50 after 31B0 iterations; the
corresponding initial DI would be 0150. These are arithmetic possibilities,
not a demonstrated initial width or proof of faulty DEC/JNZ behavior. The
existing real-mode throughput fixture tests DEC ECX/JNZ, not this exact
protected-mode 16-bit BP/cursor-save context.

Static disassembly narrows the zero-width hypothesis: the caller at 0471
chooses a cursor-record index at DS:0168, explicitly writes width 0030 at
record+74h at 04AB, adjusts it for pixel depth, writes height 0022 at 0560,
and calls the faulting helper at 0566. With the later observed 8-bit depth,
the width shift at 04F8 is zero. Therefore a zero width is not the ordinary
caller setup: it would require a changed record/index/depth, altered CPU or
control flow, or that the after-fault evidence is not the original context.
The saved frame remains insufficient to select among those causes.

Static CCPU tracing: opcode 4D enters TYPE40 with USE16, reads and writes
word register index 5 through CCPU_WR, and calls original DEC with size 16;
DEC sets ZF from the masked result. Opcode 75 dispatches original JNZ,
which reads that ZF. This confirms the intended selected source sequence but
is not an execution witness and does not exclude interrupts, register changes,
or a bug elsewhere in address/state handling.

Owner clarified that DOS Prompt and Start are not necessary for reproduction:
repeated graphics-desktop movement and clicking can suffice. After owner
confirmed PowerShell is permitted for tests (restriction applies to patch
packages), `desktop-repro/run01` ran on a private desktop and isolated Win95
copy: 160 movement/down/up cycles were accepted by the test-only frontend
input sink. Four intermediate frames and a final frame were captured; no blue
screen was visible. Welcome remained open and most later screenshots were
identical, so actual guest delivery of every event, broad pointer coverage,
physical Raw Input, and normal Win95 exit are unproved. The observer ended at
its observation deadline (`result=timeout`), not a product exit or pass. The
copy helper verified source hashes apart from the active swap excluded by
design, and the owned `O:/tmp/q98` copy was removed. This non-reproduction
does not contradict the owner's physical-input reproductions.

A second desktop-only isolated run (`desktop-repro/run02`) used the existing
private-desktop keyboard probe to dismiss Welcome, then sent 160 ordered
movement/down/up cycles in four sustained directions with eight frame
checkpoints. The frontend acknowledged all 480 injected mouse events. Captured
frames demonstrate visible pointer movement and no blue screen at those
checkpoints. The sampled positions covered only a small top-left region and
this test injected below Raw Input; it does not demonstrate guest receipt of
every input, physical-device behavior, or broad desktop coverage. Its observer
retired at its deadline, not a normal guest exit. Source hashes were checked
except the excluded active swap and `O:/tmp/q98` was removed.

`desktop-repro/run03` repeated the 160-cycle desktop-only probe with larger
12-pixel relative steps. Eight intermediate frames show the guest pointer
moving between the upper-left region and the desktop interior, with no blue
screen visible at the checkpoints; the frontend acknowledged all 480 mouse
records. This still injects below Raw Input, samples rather than proves guest
processing of each record, and intentionally ends at the observer deadline,
so it is neither a physical-input reproduction nor normal-exit acceptance.
Source hashes were unchanged except the deliberately unexamined active swap;
the owned temporary guest copy was removed.

`desktop-repro/run04` increased the desktop-only sweep to 640 movement/down/up
cycles, with eight intermediate graphics captures and an early blue-frame
check. The frontend reported 1,920 accepted records and no blue checkpoint;
images differ as the mouse moves. The same caveats apply: injection bypasses
Raw Input, sink acceptance does not prove each record was processed by the
guest, and observer deadline termination is not normal guest exit. Source
hashes were unchanged except the active swap deliberately excluded; the owned
`O:/tmp/q98` copy was removed. This remains a non-reproduction, not a fix.

The separate PUSHAD-shaped sequence near guest stack 80001F6E is not itself
proven to be a VMM `Client_Reg_Struc`: the words following its eight candidate
registers do not align with that structure's error/EIP/CS positions in the
referenced VMM definition. Consequently none of those candidate values can be
promoted to fault-time register facts merely by matching the surrounding
0799:032F return frame. The separately located post-fault client record is a
different structure at C13A1F70.

An isolated visible-desktop Raw Input probe (`desktop-repro/raw03`) pinned
its target to the isolated frontend image and would stop on focus/capture
loss. It stopped before any input because `GetCursorPos` returned error 5;
`quser` contemporaneously reported the user's session disconnected. No
`WM_INPUT` and no guest mouse operation occurred, so this is not a product
result. The test-owned runtime retired at its observer deadline, the source
hash check passed except for the deliberately excluded active swap, and
`O:/tmp/q98` was removed. The earlier `raw01` attempt failed during script
setup before launching the observer and likewise cleaned its owned copy.

A targeted CCPU fixture now executes the exact 8-bit DIB cursor inner-loop
opcodes in 16-bit protected code using the original CCPU: a 48-byte source is
copied into an FS segment whose inclusive limit is the final destination
byte. Case 173 verifies all copied bytes, BP=0, the expected ESI/DI, and an
untouched byte just beyond the limit. Case 174 requests 49 bytes and requires
a general-protection exception exactly at the FS write, with the out-of-range
sentinel unchanged. Both exited zero; the existing monitor-boundary suite,
now including these cases, reported 141 cases passed. These tests have no
paging, asynchronous mouse IRQ, guest callbacks or VM switches and do not prove
the Win95 failure fixed or identify its cause. The x86 fixture was built with
the generated Ninja graph and configured ccache using historical Node 22;
no product image was deployed.

After the owner connected RDP, `raw05` again stopped before sending input:
GetCursorPos returned access denied. At one subsequent read, `quser` reported
the session Active and a minimal probe resolved both thread and input desktop
as Default; GetCursorPos still returned error 5. A second probe opened WinSta0
with read attributes, selected it in its own process, and bound its own thread
to the input desktop successfully, but GetCursorPos still returned error 5.
This is a probe-access failure, not evidence of a Win95 failure or of missing
RDP connectivity. No desktop or product action was sent; test-owned runtime
retired and the temporary guest copy was removed.

At the owner's request, `win95-editors-readwrite01` repeated the checked-in
private-desktop Win95 two-prompt production-package editor witness, with the
new `-ReadWriteWitness` mode. It seeded existing files with `seedA` and
`seedB`, launched O:/WINNT/EDIT.EXE and EDIT.COM in the two prompts, used
guest USER mouse/keyboard input, checked six menu-coordinate receipts, saved,
and observed both prompt windows close. The resulting files contained
`aaaseedA` and `bbbseedB` (the latter followed by CRLF). Runner reported PASS;
the original installation hashes were verified unchanged, and owned
`O:/tmp/q98` was removed. NTVDM hash matched the deployed image. Input is
synthesized in guest USER, not physical NTCON Raw Input; production witness
does not establish distinct VM IDs. The observer saw Win95 exit status 1, so
normal Win95 shutdown remains unproved.

The same exact instruction loop was then exercised with paging enabled and
the 48-byte FS destination crossing from one guest linear page to a
non-contiguous physical page. Cases 175 and 176 passed the 48-byte copy and
49th-byte segment-limit fault controls; the existing CCPU boundary suite
reported 143 cases passed. This rules out neither a different mapping nor
interrupt, callback, reentrancy, or VM-switch behavior in the live failure.

On a later Active RDP observation, a minimal probe also received access denied
from GetCursorInfo and GetPhysicalCursorPos; GetForegroundWindow returned
NULL. These are host probe results, not guest behavior, and opening/binding
an input desktop with the same displayed name did not make GetCursorPos
succeed. The actual object/session or policy cause has not been established.

An isolated desktop-only mouse sweep reproduced an Explorer illegal-operation
report at cycle 256 (`desktop-repro/details02`). The guest dialog's expanded
details identify a page fault in USER.EXE at module offset 001C:00003AC8;
the displayed CPU context has CS:EIP 16A7:00003AC8. The diagnostic worker's
protected-mode exception record independently matches that CS:EIP with vector
14, error 00000004 and CR2 00676FD4. The saved diagnostic dump has SHA-256
31ED629D6E8578A224716D440422722FE1CA5872D9A5795146DF76C3CF3C7122;
the expanded dialog capture has SHA-256
A54D831C8A90056EBA9CB4AF75840949C143CCD8011D68CCFC8C991A3339FF27.
The test uses synthetic guest-facing input rather than physical Raw Input.
The faulting address's provenance and its relationship to the separate owner
blue-screen report remain unproved. A preceding `details01` run completed
512 injected mouse cycles without the sampled dialog or blue frame; it is a
non-reproduction, not evidence of a fix.
In that saved snapshot, the SS selector 1C07 has base 00667000 and the
fault-time BP low word is 0002. The displayed instruction begins `FF 76 D2`
(`push word ptr [bp-2e]` in the 16-bit code segment): 16-bit offset wrap gives
FFD4 and linear address 00676FD4, matching the exception record. The saved
snapshot's page table contains a non-present PTE 00057000 for that linear
address. Descriptor and page-table observations are from the saved snapshot,
not independent proof of their state before the fault. Why the stack access
occurred or why its page was unavailable is not yet established.
A decoded snapshot of USER.EXE shows the faulting `push [bp-2e]` following
an indirect path through a far call at 3AAB or 3AB9. BP is 0002 in the saved
exception context, while SP is 8AFC. This is a lead to investigate the caller
and return path, not proof of which component changed BP or whether the stack
page should have been present.
A separate isolated sweep (`desktop-repro/stacktrace02`) produced an
Explorer illegal-operation dialog after 256 cycles. Its expanded details name
KERNEL32.DLL at 0137:BFF715A9; the captured protected-mode exception record
at that address is vector 13, error 00008004, with EDX FFFF8007. This is a
different displayed fault from the USER.EXE page fault; a common cause remains
unproved. The initial instruction trace did not freeze at the fault and was
overwritten during subsequent guest error handling, so it cannot establish the
preceding register transition. A diagnostic-only rebuild changes the trace to
freeze on either observed fault site; it does not change product code.
The lighter diagnostic sweep `desktop-repro/stacktrace05` reproduced an
Explorer illegal-operation dialog at cycle 64, showing KERNEL32.DLL at
0137:BFF71556. The protected exception history contains a page fault there
with error 6 and CR2 0065800A; an earlier page fault at the same address was
also observed, so address alone cannot distinguish an unrecovered fault from
normal guest page handling. The initial fixed-site trace freeze did not cover
this site. The next diagnostic snapshots the preceding instruction history
for faults in the small observed KERNEL32 address range rather than assuming
only one fixed address. This remains diagnostic-only, and its timing can
change the reproduction.
On owner correction, the investigation stopped using a single exception address
as the trigger. A matched, production-host desktop input control used the same
Win95 source, native payload addon, private observer and 512 mouse cycles with
and without the INSIGNIA.386 companion (`no-insignia01` / `with-insignia01`).
Neither sampled run displayed the error; both reported input-sink FIFO
acknowledgment, verified original-source hashes except the excluded live swap,
and removed their owned guest copies. Each is a single non-reproduction and
uses synthetic input below Raw Input; it neither proves stability nor isolates
INSIGNIA. A diagnostic-only worker was then built to record the original BOP
mouse callback entry/exit and selected VM identity independent of fault address.
The address-independent `mouse-lifecycle01` diagnostic captured 8,938 BOP
wrapper entry/exit records in one 512-cycle desktop sweep with no sampled
fault. Records contain 3,077 mouse_int1 entry/exit pairs and 1,392 mouse_int2
entry/exit pairs; mouse_EM_callback had no recorded entry. All captured records
reported virtual instance 0. A LIFO check found 1,392 nested wrapper entries,
no unmatched completed pairs, and no VM-identity mismatch within matched
pairs. BP at mouse_int2 entry and return matched for its 1,392 pairs. These are
wrapper observations in a single no-fault run; they do not establish that each
injected event reached guest application code, prove the full asynchronous
callback contract, or exclude a different failing execution. This diagnostic
uses the production CCPU and host exception code and only instruments the
BIOS BOP wrapper, not an exception-address trigger.
A second address-independent diagnostic (`mouse-callstate01`) also recorded
when the original INT 33 mouse callback saved its per-instance register state
and when mouse_int2 consumed and restored it. In a no-fault 512-cycle sweep,
all 1,392 save / pre-restore / post-restore triplets paired under a LIFO
check, all used virtual instance 0, the saved AX/BX/CX/DX/BP values had not
changed before restoration, and restored BP matched the saved word. This is
one non-reproducing execution, not evidence that the failing execution has the
same state or that no other register, interrupt, or display path is involved.
A second no-fault `mouse-callstate02` sweep independently recorded 1,392 more
save/pre-restore/post-restore triplets; all paired, retained the recorded
per-instance saved words, and restored BP as saved. This does not cover a
faulting execution and must not be interpreted as complete mouse correctness.
An address-independent `mouse-draw01` diagnostic counted entry to the
project-routed original software cursor painter during the same isolated
Win95 desktop mouse sweep. In the 512-cycle run, the painter entry count was
zero; the callback instrumentation remains present in that diagnostic worker.
The sampled run did not reproduce the fault. The zero count rules out that
painter only for this observed run, not for every mode or a faulting run.
An address-independent ordering control (`mouse-ordered01`) used a diagnostic
sequence number shared by mouse callback and protected-exception records. In
one 512-cycle no-fault sweep it recorded 1,392 paired callback windows and
7,705 protected exceptions; 4,969 of those records fell between callback
save and return (3,812 vector 13 and 1,157 vector 14). This is direct evidence
that exceptions in a mouse callback interval alone are not a failure signal;
the diagnostics did not observe the reported crash in this run. Sequence
ordering is diagnostic observation from the worker, not a proof of physical
input delivery or a complete exception-recovery audit.
A second ordered run (`mouse-ordered02`) completed the same 512-cycle
sweep without a sampled error dialog; it does not establish stability. Both
ordered runs inject below Raw Input. Further identical retries would not
establish root cause without a failing ordered witness or independent source
and state evidence, so the investigation should not treat them as a substitute
for identifying the state transition.
`mouse-fullreg01` extended the address-independent diagnostic to capture the
full EAX/EBX/ECX/EDX/ESI/EDI/EBP values on original mouse callback entry and
return. In one 512-cycle non-faulting sweep, all 1,392 observed pairs retained
the high 16 bits of those seven registers. This checks a limitation of the
previous low-word-only witness, but it does not prove preservation for an
unseen failing execution or other registers and flags. The tested route uses
synthetic input below Raw Input.
The editor read/write assertion was tightened to compare the complete ASCII
content, allowing only an optional terminal CRLF instead of stripping arbitrary
whitespace. `win95-editors-readwrite02` passed on the production host package
with guest USER input: A.TXT was exactly `aaaseedA` (8 bytes) and B.TXT was
exactly `bbbseedB\r\n` (10 bytes); the six pointer-coordinate receipts and
both prompt closures passed. The original installation hashes were verified
unchanged and the owned `O:/tmp/q98` copy was removed. The observer returned
1, so this is neither physical Raw Input nor normal Win95-shutdown acceptance.
`mouse-thread01` added the native thread ID to the address-independent BOP
wrapper trace. During a non-faulting 512-cycle sweep, all 8,938 records came
from one worker thread. The 1,392 nested wrapper entries were all on that same
thread; LIFO entry/exit pairing remained complete, with no cross-thread nested
pair in this sample. This distinguishes observed same-thread reentry from
concurrent thread entry, but does not establish behavior in the failure run.
`mouse-stack01` attempted to distinguish true C-stack recursion from
same-thread event interleaving by recording native call stacks at mouse_int1
wrapper entry. The run completed 512 injected cycles without a sampled fault;
the 3,077 entry captures had only one or two recoverable frames in this
optimized x86 build, and the first two entries of a nested-looking sequence
both resolved only to the diagnostic recorder. Therefore the earlier LIFO
sequence establishes same-thread event ordering, not that recursive native
call frames were proved. No claim about recursion as a cause is supported.
The frame-pointer diagnostic `mouse-stackfp01` resolved the earlier nested
mouse-entry sequence to two CCPU simulations: the outer caller was host_main,
and the inner caller was the original CCPU `biosDoInst` helper. The first
version of the diagnostic itself read the guest virtualizing byte, so that
read could have caused nested simulation. In `mouse-stackclean01`, both
recorders were changed to read the NIDDB manager's already selected host-side
instance instead of issuing a guest-memory read. The same inner biosDoInst
caller and same-thread nested sequence remained in this non-faulting run.
Thus the observed nested simulation is not solely caused by the recorder's
former guest-memory read. Its precise initiating caller and relation to the
Win95 failure are still unproved; original NIDDB selection itself performs a
guest-memory read and the mouse code contains other guest-memory accesses.
`mouse-caller01` additionally preserved frame pointers for CCPU's SAS helper.
A sampled nested mouse wrapper stack resolved to the outer `mouse_int1`,
`outb`, `c_IOVirtualised`, `biosDoInst`, inner `c_cpu_simulate`, and inner
`mouse_int1`. Source shows that mouse_update sends the slave and master PIC
EOIs through outb, while c_IOVirtualised forwards VM-mode I/O through the
original BIOS instruction helper. The outer mouse callback-save record
occurred before the inner entry; that sampled inner entry did not produce a
second callback-save record. Thus this is a real nested virtualized-I/O path
in the non-faulting trace, not solely an observer guest-read artifact. This
is not proof that EOI is misordered or that the path causes the Win95 crash;
the run finished its 512-cycle sweep without a sampled error.
`mouse-bioscontext01` recorded the original biosDoInst entry, guest helper
entry/return and host register restoration while mouse_int1 was active. The
ring retained the latest 16,384 records of 24,608 total: 4,096 complete
entry/setup/return/restore groups. Their recorded simulation level, CS, EIP,
EAX, DS, EDX, EBP, SS and ESP matched at entry and after restoration. The helper
ports were A0 and 20, 2,048 each. In 105 groups the observed flags differed
only in the IOPL bits (xor 00003000); 3,991 groups had identical observed
flags. For one sample, the change 00023846 to 00020846 occurred inside the
nested guest helper. Original biosDoInst does not explicitly save and restore
flags, so this observation is not by itself proof of a defect or causation;
Win95 virtual interrupt/IOPL semantics and the guest's intended state must be
traced before proposing any change. The run did not show the reported failure,
and the finite ring contains only the latest operations.
`mouse-ioplwriter01` instrumented both selected CCPU IOPL writers while
mouse_int1 was active. In its non-faulting sweep, all 283 observed changes
went through original setFLAGS at CPL0; none used c_setIOPL. A further
frame-pointer control `iopl-stack01` resolved all 244 recorded writes to
original CCPU IRET -> c_setEFLAGS -> setFLAGS, including both positions
previously observed. Original IRET takes the restored flags from the guest
return frame; the evidence therefore identifies an original guest IRET path,
not an unobserved project C-VID direct IOPL setter. The sample does not prove
that every guest return frame is correct or establish the crash root cause.
`mouse-fullcontext01` extended the biosDoInst trace to EBX, ECX, ESI, EDI,
ES, FS, GS, CR0 and CR3. In a non-faulting 512-cycle sweep, the latest 4,096
complete virtual-I/O groups paired successfully and all those fields, as
well as the previously recorded CS, EIP, EAX, DS, EDX, EBP, SS, ESP and
simulation level, matched at entry and after return. EFLAGS was intentionally
excluded from that equality assertion: the separately recorded IOPL changes
were traced to original guest IRET. This finite non-faulting sample does not
prove exception, interrupt or guest state in a failing execution.
`reproduce-long01` reran the same private-desktop edge-sweep pattern with
2,048 movement/button cycles using the previously reproducing diagnostic
NTVDM SHA-256 212E1BC42C194D11524730C13EA3B7ACA682EF46C5A0F335CAC597A40B6EE3C7.
No blue or illegal-operation frame was detected at the sampled checkpoints;
the frontend acknowledged the FIFO. This is a non-reproduction using
synthetic input, not proof that every event reached guest USER or that the
owner's physical-input failure is fixed. Earlier `details02` and `trace06`
remain separately recorded positive reproductions using the same diagnostic
image with shorter runs.
The source inventories for the earlier positive `details02` reproduction
and the later 2,048-cycle `reproduce-long01` non-reproduction contain the same
1,166 paths and matching SHA-256 values for every inventoried file. Both
exclude the potentially active WIN386.SWP and use the same saved diagnostic
NTVDM hash; this rules out changes in inventoried source files as the
explanation, but does not establish identical scheduling, complete guest
input delivery, transient state or physical Raw Input behavior.
An offline comparison of the retained protected-exception histories for
positive `details02` and no-fault `details01` normalized each record to
(vector, error code, CS base + EIP), without using the unstable selector as
identity. From positive record 4,000 through 4,870, every such key also
appeared somewhere in the control; the first new key after that interval was
the reported USER.EXE page fault at record 4,871. This comparison does not
compare full instruction streams, memory writes, scheduling, or prove that
prior equal-address exceptions had equal state; it shows only that looking
for an earlier new exception address in this interval does not isolate the
state corruption. The immediately preceding records already had changing EBP
values, including low word 0002; their intent and causal relationship to the
subsequent fault remain unproved.
Following the owner's RDP observation, `reproduce-start01` swept to the lower
left and then issued small alternating movement/click cycles near the Win95
Start region for 1,024 cycles. No sampled error frame appeared and the
frontend FIFO receipt succeeded. This synthetic relative-input probe does not
establish that each click opened Start or reproduce the RDP Raw Input path.
The owner's report of an immediate pointer jump to the guest desktop edge is
therefore still an active reproduction clue, not disproved by this control.

The owner's live RDP Win95 failure was retained without input or window
closure. Read-only capture saved `owner-rdp-current-20261109.dmp` (SHA-256
9D002308130D5DB28D428E3D8F18913D07A9E4A512C174FCF4B14C1E0669E0DE) and
`owner-rdp-current-20261109.ppm` (SHA-256
D4C7646B9F2EA66B4A7A65129EB02811431A817493CC5E0249E62F30EE1C94F7).
The screenshot shows Explorer's illegal-operation dialog with the pointer at
the desktop's left edge. The saved guest error text identifies a USER.EXE
page fault at 001c:00000744, CS:EIP 16a7:00000744, SS 1c17, ESI 0000ffd0,
EBP 00000000; instruction bytes begin 36 89 44 f6. This is direct evidence
of the owner's failure, not evidence that the earlier USER.EXE failure had
the same cause. The deployed NTVDM SHA-256 is
695801153810E17C0767A42DE1D735CC730307578147E1CD31DAB81018AB3D1A,
different from the earlier diagnostic and package binaries. Applying the
previous run's page-table and LDT addresses to this dump did not validate;
its stack mapping and fault address therefore remain unproven. The owner's
report of mouse movement and edge jumps remains an input-path clue, not a
proven cause.
The captured image was matched byte-for-byte to `cache-rotate/ntvdm.exe`.
Independent page-table and descriptor scanning located CR3 002f3000 and LDT
80099000, validated by recovering the exact reported 15 instruction bytes
from CS 16a7:0744. SS 1c17 has base 00667000 and limit 0000ffff; the 16-bit
instruction accesses 00676fc6, within that limit. Its post-fault captured PTE
is 00057000 (not present). The earlier positive control accessed 00676fd4;
this is a shared stack-region observation, not proof of the original fault's
PTE or proof of its cause because this snapshot was taken after Windows had
raised the error. See `owner-find-paging-fast.py` and
`owner-validated-stack.py` in the S9 disposable workspace.
The decoded USER code at 0712–0744 writes several fields through SS:SI,
then calls 2c0e and writes another through SS:SI. At the captured failure SI
is ffd0 (-48 signed). The original INT 33 mouse callback places the mouse X
motion in SI and `mouse_int2` restores its saved SI; the host uses a
suspension flag to defer additional mouse IRQs until the callback completes.
This makes callback register restoration or an intervening nested path a
specific testable hypothesis, not a demonstrated cause: the actual earlier
SI, execution path, and live fault-time PTE were not recorded. The existing
non-faulting full-register control recorded correct restoration for all 1,392
observed callback pairs, so changing the mouse callback without a failing
witness would be unsupported.
Owner-directed diagnostic delivery: the separately identified complete
11-image package was installed at O:/tmp/w95dbg, and the existing
O:/WINDOWS/PATCH/WIN.CMD was changed to use its system32 directory for both
PATH and run16. Package identity bdc586d6-0024-48d0-98b6-a43d9371d16f
was assigned consistently to all images; manifest hashes were verified after
copy. The instrumented NTVDM SHA-256 is
ECF18C088A8A9EB3EF20C952C7DB87E9B25F666E7850D22E93FCC2FF3BC077F0.
Its rolling in-memory traces retain mouse callback registers, saved SI/DI,
motion, position, selected instance, nested mouse and protected exceptions;
they do not automatically persist after the process exits. The previously
saved owner dump remains separate. A hidden MEM smoke attempt did not finish
within its diagnostic deadline; its four owned diagnostic processes were
identified by exact path/PID and stopped. This is not a passing startup or
Win95 acceptance result. Do not claim the owner's graphical failure fixed.
A task-local decoder for the diagnostic image's callback and exception
rings is available at build/t481-s9/decode-owner-diagnostic.py. A synthetic
fixture verified both ring header layouts and wraparound chronological order;
this is a parser check, not a product or mouse-behavior test. No diagnostic
Win95 process was present when last checked. The ring data require a live
process capture before its exit; they are not persistent event logs.
The owner diagnostic package was additionally launched in an independent
Win95 copy using the private probe stage. A read-only live dump of the owned
NTVDM was decoded with the task-local parser: 4,285 callback records
(events 1/2/3), 3,214 records with nonzero motion, and 10,485 protected
exception records were recovered with the shared sequence numbers. This
validates actual diagnostic collection and decoding, not any inference that
these exceptions were abnormal or that the Win95 graphics-mouse bug is fixed.
The isolated runner remains responsible for completion and cleanup.
The diagnostic package's isolated private-desktop validation completed its
512 injected mouse cycles with a frontend FIFO receipt and returned normally
from the runner. Its observer intentionally ended at its deadline while the
guest remained active; sampled final frame shows a Win95 desktop. A heuristic
saved a fault dump, but no actual failure is established by that flag alone.
The owned guest copy O:/tmp/q98 and runtime stage O:/tmp/n3e2 were removed;
source hashes were unchanged except the excluded active swap. This does not
validate actual RDP input or normal guest shutdown.
The isolated diagnostic capture contains a concrete nested callback failure,
not merely an inferred one. For VM 0, event sequence 46377 entered an outer
callback and saved SI=1f8f and BP=8f90. During its virtualized master-PIC
EOI, sequence 46385 entered another callback in the same VM and overwrote the
same instance save slots with SI=0780 and BP=0000. The inner return completed;
outer `mouse_int2` then returned at sequence 46414 using the inner save slots.
AX, BX, CX, DX, SI, DI and BP differed from the outer entry's saved values.
The lifecycle and BIOS-I/O records place the nested entry during the outer
`biosDoInst` for port 20h. This establishes broken register preservation in
the existing runtime under that synthetic 1920-pixel edge-jump workload; the
run ended at its observer deadline with a visible desktop, so it alone does
not prove this caused the owner's illegal operation. The finding invalidates
any broader claim that the previous non-faulting callback sample proved all
returns were paired correctly.
Candidate fix (not published): `mouse_io.c` places each callback's nine
16-bit saved register values and condition mask on that callback's existing
guest stack, followed by the original INT2 far-return address; `mouse_int2`
consumes that frame in reverse order. This preserves the guest binaries and
does not add host-owned per-VM state or a fixed nesting limit. The retained
NIDDB structure fields remain in place for layout compatibility.
`test/integration/observation/verify-mouse-callback-reentry.py` compiles the actual
tracked baseline and current selected callback bodies with a memory/register
fixture: the baseline fails the outer nested restore and the candidate passes
single, nested, condition-mask, stack-balance and 16-bit stack-wrap checks.
The x86 cached NTVDM build and mocked-ICA relative mouse bridge test passed.
A diagnostic candidate's isolated Win95 run retained 1,536 correctly restored
callback pairs but encountered no nested callback, so that runtime sample does
not itself prove the nested correction. Its 512-cycle private probe ended at
its own observation deadline; the temporary guest and stage were removed.
The production candidate passed Win3.1 std and 386 DOSONLY=0 desktop/normal
exit witnesses. Physical RDP and full Win95 regressions remain outstanding.
Win95 production-candidate editor witness passed after using the same exact
welcome-window title setting as the earlier successful run. Two DOS prompt
editors used guest USER keyboard and mouse, saved the checked distinct file
contents and closed. The observer exited 1 and normal Win95 shutdown and
physical RDP input remain unproved. An earlier attempt omitted the welcome
window dismissal and timed out before editing; it is not a product pass or a
proved product failure. Both nested isolated copies were removed, and the
non-swap source inventory was verified unchanged.
After the baseline/candidate fixture, Win3.1 startup/exit and Win95 editor
witnesses, the owner-requested isolated diagnostic package at O:/tmp/w95dbg
was replaced as a complete 11-image set with the nested-frame candidate;
its UUID is 8d9804b3-b059-4e2b-98ea-abbc6e244aed and NTVDM SHA-256 is
F535E3B05EAC7CB9C123AB9DF6FEE78ECAD24235A0616432001532F648C17E2F.
Every installed image matched its manifest and the task-owned previous
staging directory was removed. WIN.CMD still points to this diagnostic path;
the ordinary O:/winnt package was not modified. This is a diagnostic
candidate for the owner's actual RDP exercise, not a formal product release.
The owner reported repeated failures on mouse click and retained the latest
scene. Read-only process inspection identified run16 PID 39932 and NTVDM PID
35604 under O:/WINNT/system32, not the O:/tmp/w95dbg diagnostic package;
its command was `run16.exe o:\windows\patch\win`. Thus the matching debug
collector did not attach and these runs cannot accept or reject the candidate.
A live NTVDM dump was saved as owner-click-blue-20261109.dmp (SHA-256
EF663AE41AA53C6862E578930EDBB9616A53758993B1DA41BC02A9BC6F6EB67B);
the PPM is owner-click-blue-20261109.ppm (SHA-256
450345DE4964A026C7568F2CAD842CC4B536EA811ED69491B017130C2303C824).
The captured screen shows an Explorer illegal-operation dialog. The owner
also reports blue screens on clicks; do not conflate the observed screenshot
with a captured blue-screen image. No input was sent to the owner's session.
The owner was given the explicit WIN.CMD invocation; a separate collector
continues to watch only the independent diagnostic executable path.
Full candidate gate run 2 passed guest-media, export, WOW frontier, both
17-case console/window matrices, RPC and native-GUI gates, then failed its
version-negative fixture compilation: the selected flat image cache had no
`obj/basesrv/service.h` (C1083). This is a missing native build-tree input,
not a passed gate or a demonstrated runtime regression. A cached x64 service
build was started to supply the expected generated header, objects and
archives before repeating the gate. The owner-reported click failure remained
on the ordinary O:/WINNT binary; its retained scene was saved separately.
The external read-only collector for the owner diagnostic package uses the
candidate link map's two data RVAs, validates both markers, and continuously
replaces a bounded trace snapshot while the exact diagnostic NTVDM is live.
Its two RVAs were independently checked against a captured live candidate
process and both markers matched. A single saved snapshot contains callback
and exception ring data, not a full guest memory dump. The collector PID and
output are task-owned and retained in build/t481-s9.
The independently identified candidate diagnostic process PID 34460 was
observed by the background ring collector and then exited; its bounded final
snapshot was saved as owner-rdp-live-rings.bin and decoded to
owner-rdp-click-records.json. The saved callback data contain 11 left-button
press/release pairs and one right-button press/release pair. All 226 paired
callbacks, including several nested same-VM callbacks, restored all seven
recorded 32-bit general registers to their entry values. This is real input
coverage of the candidate fix, but the snapshot was sampled at 250 ms and
no fault screen or process exit reason was captured, so it is not proof that
the owner-reported blue-screen cause is fixed or identified. The owner was
asked whether this captured run was the failing click run; answer pending.
Owner acceptance: with the candidate diagnostic package started directly via
O:/WINDOWS/PATCH/WIN.CMD, Win95 graphical mouse clicks and EDIT.COM window
clicks worked. The owner also reported EDIT.EXE in a window did not respond
to clicks; by explicit direction, investigate that separately after this
repair's formal delivery, under the later multitask acceptance scope. Earlier
`run16 O:/WINDOWS/PATCH/WIN` exercised the formal O:/WINNT worker; the actual
resolver tries .COM, .EXE, .BAT, then .PIF and does not try .CMD, so the
extensionless request finds WIN.PIF instead of invoking WIN.CMD. This explains
the different package selection; it is not evidence that the outer Run16
binary alone caused the guest mouse failure.
The candidate passed the complete selected Full gate: 16 passed, zero
failed, against its identical 11-image package. The external DOS4GW/Nesticle
fixture was not supplied and that gate was explicitly skipped. Version
negative peers passed once the genuine x64 service graph and object/archive
inputs were rebuilt; the earlier missing-header result remains recorded as a
failed harness setup, not a product pass.
The cached x86 NTVDM, WOW32, VCDEX, VDMREDIR and nthook32 targets, and
cached x64 native worker/frontend/monitor/launcher/service and nthook64
targets built successfully. All 11 were compared with the Full-tested
package by PE section and resource contents: code and other non-resource
sections match; each .rdata mismatch is the link timestamp duplicated from
its PE header, and resource payloads match except the injected package-ID
resource. Raw files therefore differ, but no other content difference was
found. `compare-reentry-resources.py` records the resource comparison.
Formal delivery: candidate package 90b4ec7f-bdf0-4011-8b2d-af156031f27d
was published as a coherent 11-image set to assets/release and
O:/winnt/system32. Both destinations were rehashed against the Full-tested
manifest. The W31 installed .386 files were hash-equal to the released addon
manifest and W31 SYSTEM.INI was unchanged. The owner-selected temporary Win95
WIN.CMD diagnostic path was switched back to the newly published formal
package; the isolated diagnostic package remains available for the deferred
EDIT.EXE investigation. The owner accepted Win95 desktop and EDIT.COM mouse
interaction with this fix; native EDIT.EXE physical mouse input is deferred.
A separately attempted historical `test_mirror_rejected_conditions.py` check
failed on its stale S13 c_main.c:519 inventory; that file is unchanged from
HEAD, and the Full 16-gate result does not include or cure that old check.
