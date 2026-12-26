# DOS directory boot

Run the targeted `verify-directory-boot` integration serially on Windows
after staging the current host package and building the boot pair.
Use NASM on PATH and build the x64 console startup observer with
`tools\build-fixtures.cmd x64 observation-tools`. The full matrix also
uses the existing x86 and x64 mixed-batch-cui fixtures from
`tools\build-fixtures.cmd x86 native-payload-probes` and
`tools\build-fixtures.cmd x64 native-payload-probes`.

```cmd
node test\integration\vdmboot\verify-directory-boot.mjs ^
  -System32Root "<prepared runtime under build>" ^
  -Observer build\.ninja\fixtures-x64\console-startup-observer.exe ^
  -WindowReader build\.ninja\fixtures-x64\worker-window-snapshot.exe ^
  -BootRoot build\.ninja\addon ^
  -DosRoot "<authorized DOS 6.22 directory>" ^
  -Dos330Root "<authorized NEC DOS 3.30 directory>" ^
  -DosFamilyRoot "<authorized DOS reference tree>" ^
  -RunRoot "<fresh evidence directory under build>"
```

The prepared runtime includes SYSTEM.INI and WINMINE.EXE and can also be
specified by its SYSTEM32 subdirectory. WindowReader defaults to the
worker snapshot executable beside the observer.
BootRoot accepts the addon build tree or the two adjacent binaries.
Omit RunRoot for automatic evidence cleanup. The test pins the three
original files from the [DBT58 sample](../../../docs/etc/evidence/t518-s1.md)
by SHA-256. Supply IO.SYS, MSDOS.SYS and COMMAND.COM separately.
It writes configuration, probes and results only in owned copies.
Omit Dos330Root only for a 6.22-only run. When supplied, the NEC DOS
3.30 case runs first. It must boot and reopen its own directory, write
its version and pass the disk probe twice. Both systems check INT 13h
geometry, disk capacity, a nine-sector read across the resident transfer
page, the BPB and FAT signature, and DOS-reported cluster and free space.
The following session and redirected-drive checks run on 6.22.

The observer runs on a private desktop. Check refusal in a shared console under
both the original name and a different name. For dedicated launches `--dedicated-console`
creates a separate console without inheriting observer handles.
Check missing argument, invalid root and nested COMMAND rejection, then
boot twice from the same directory. Both successful launches give run16
its own console. No application name selects the worker policy.
Each boot must produce the DOS version,
a fresh marker after the BIOS probe and a distinct token read through DEM.
The probe checks the 640 KiB limit, at least 512 KiB allocatable up to
A000h, the high resident vector, clock progress, BIOS keyboard buffer
consumption and a video memory write. Physical input and interactive exit
remain separate checks. END.COM flushes DOS buffers and requests BIOS APM power-off.
ABORT.COM invokes INT 19h without a warm-start marker and must return 34.
DEM must refuse checks and writes under the mounted host directory while
still allowing access to its siblings.

The 6.22 persistence case creates a subdirectory, copies 33,545 bytes
across a cluster boundary, renames the file, sets its local DOS timestamp
and read-only attribute, and renames the populated directory. The probe
resets DOS buffers and requests a warm reboot through INT 19h with
0040:0072h set to 1234h. The caller requires status 35 and checks the
host file after exit. A fresh launch, with no host edits between boots,
must read the metadata, clear the read-only attribute, copy the bytes back
and delete the file and directory. Both a power-off (0) and a warm-start
request (35) require successful volume synchronization and VDD release.

For contention, wait for the first guest's READY file and pin its worker
before launching another copy on the same root. The contender must return
18 while the original worker remains alive. Release the owner through DEM,
check its acknowledgement on C and reopen the root for another distinct
acknowledgement. An ordinary DOS guest must still return 37 afterward.

Finally, use the [DOS and WOW isolation case](../verify-dos-wow-isolation.mjs)
to hold COMMAND and WinMine in the same service instance. Require three
simultaneous workers during boot. After boot exits, check the two original
workers, frontend and WOW window, then run the usual WOW loss and DOS
recovery checks.

Supply both optional media roots above for the full six-version run.
The family phase uses the original v5.0, v7.00.950, v7.10.1998 and
v8.00.3000 media after the standard checks. Use -FamilyOnly 1 for this
phase or give its case name (C500, C700, C710 or C800). Each version
uses the three SHA-256 pinned files under its own extras/baselines/targets
in a fresh drive. All four require two zero exits, readback on cold boot
and unchanged system files. The first three require the matching VER
and a unique marker. Collect all failures before reporting the matrix.

DOS 8 OAK has a separate kernel test. The original CONFIG.SYS SHELL=
facility starts KERNEL8.COM instead of COMMAND.COM. It checks DOS 8.00,
VM 1 and execution mode 3, writes a binary receipt and reads it after
cold boot. The unmodified interpreter requests a restart in that mode.
This case cannot certify the shell, AUTOEXEC.BAT, or Windows Me.

With both roots, the redirection phase boots each original kernel and runs
redirect.asm. Use -RedirectOnly 1 to run just these six. The 112-byte
receipts record table layout, interrupt vectors, memory services, code
page, mouse status, the redirected current directory and file results.
DOS 8 uses SHELL= and rejects record reads with invalid function.
Other versions must read identical data via a handle and an FCB.

The standard run includes two dedicated 6.22 guests using different
current directories on the same host volume. Use -PairOnly 1 to run
just this case. Both must read their own GO.TXT via drive-relative paths.

Use -NativeOnly 1 for all six native launch profiles or select C330,
C500, C622, C700, C710 or C800. On five versions a batch first
resolves a native image via PATH and checks ERRORLEVEL 23. All six
run NATIVE.COM, including DOS 8 via SHELL=. The probe executes
an absolute x86 image and relative x64 image and reads each result
twice via DOS 4Dh. A real DOS child returning 11 must supersede an
unread native 44. Check the host receipts for bitness, order, quoted
argument and hook presence, and the DOS status words for EXEC errors,
37, 11 and 92 with zero on each second read.

The x86 image is named Native App.exe. The probe finds its actual
short name in the mounted FAT. The full native phase also requires the
published PIF.EXE and the observation standard profile. It verifies
DOSONLY on a disposable NTDOS configuration and limits LASTDRIVE to E.
-NativeOnly loss isolates the held-child test. Wait for the native
receipt, terminate only the pinned dedicated test worker, then relaunch
from the same root using a PIF and check status 37.

With RunRoot, failures retain a directory listing, available guest receipts
and observer logs. System files remain outside the evidence.

### Historical early Windows PE launch

P11 restored the NTDOS adapter. Replay this experiment only with the
P9 kit and its matching PEHOOK16.EXE supplied via -Adapter. Current
NTDOS kits are tested separately below.

Build x86 drive-pe-return and x64 private-mouse-tools, observation-tools
and console-live-snapshot through tools\build-fixtures.cmd. Use the
installed English 1.01 EGA or 2.03 VGA profile and NEC 3.30. Run each
version normally and with -Deny 1 in separate evidence directories.
The probe stages a private installation, uses the released addons and
never modifies the input installation.

```cmd
node test\integration\vdmboot\verify-pe-return.mjs ^
  -PackageRoot "<prepared runtime>" -Version 101 -Adapter "<P9 PEHOOK16.EXE>" ^
  -Observer build\.ninja\fixtures-x64\console-startup-observer.exe ^
  -DosRoot "<NEC DOS 3.30>" -WindowsRoot "<installed Windows directory>" ^
  -RunRoot "<fresh evidence directory under build>"
```

For a clean installation replace -WindowsRoot with -Kit pointing to the
fresh [prepared source](../../../docs/etc/evidence/t518-s8.md). Use
-Version 101 or 203 with matching media. The test supplies only the
three DOS system files, normal startup settings and a shutdown probe.
It runs the original installer, checks the installed driver and startup
entry before first boot and never repairs them. Test payloads XPROOF.EXE
and CHECK.BAT exercise native execution and DOS status. A final cold
boot checks the saved text and automatic launch again. Run serially.

## Early media

Run node test/integration/vdmboot/verify-media.mjs -MediaRoot <media> -RunRoot <new-folder> -EarlyOnly 1
with original ewin101 and ewin203 directories. Use a new directory under
build/current. The test applies and undoes the patch on disposable copies
and retains prepared ewin101 and ewin203 NTDOS kits in the run folder.
Use node test/integration/tools/setup/verify-early-windows-setup.mjs
--version 101 --build-root build/current/1p with a fresh short output
folder. For 203 use a separate short folder. This uses a launcher stand-in.
The measure-early-desktop test uses installed copies with the published
adapter and matching launcher on a private desktop.
Omit -EarlyOnly 1 to include the later media profiles.

For the historical 1.01 experiment only, add -Separate 1 to -Version 101 -Kit to exercise
[guest COPY and original /Q](../../../docs/etc/evidence/t518-s8.md#source-selection-and-a-separate-target-without-drive-mapping)
into a separate directory. The staged kit is deleted before first WIN.
This mode does not exercise the interactive installer.

## Windows 3.x on DOS 6.22

See [installation](../../../tools/win3x-setup/README.md). To verify all
eight media profiles, run the media command above without -EarlyOnly.
It retains the prepared ewin30, ewin31 and pwin32 kits. Build the
observation tools above and run tools\build-fixtures.cmd x86 win31-matrix.
For each run use a fresh folder. Example for English 3.1:

~~~cmd
node test\integration\vdmboot\verify-win3.mjs -Version 31 ^
  -PackageRoot <package> -Observer build\.ninja\fixtures-x64\console-startup-observer.exe ^
  -DosRoot <dos622> -Himem <kit>\HIMEM.SY_ -Kit <kit> -RunRoot build\current\install31

node test\integration\vdmboot\verify-win3.mjs -Version 31 ^
  -PackageRoot <package> -Observer build\.ninja\fixtures-x64\console-startup-observer.exe ^
  -Installed build\current\install31\installed -Mode 3 -RunRoot build\current\enh31
~~~

Use 30, 31 or 32 with the corresponding source. An expanded HIMEM.SYS
is also accepted. The installation stage starts in a fresh FAT tree,
removes KIT after SETUP and retains an installed test tree locally.
Run mode s and 3 on separate cold copies, and mode r for 3.0.

## Windows 9x runtime

The [installed sources](../../README.md#installed-windows-sources) for
Full are whole disks. Use the 95 disk with its original Windows startup
and INSIGNIA and MLTITASK entries in SYSTEM, and 98 and Me disks with
the four device entries at the disk root. On the private copy the gate
supplies the release W9XTIMER and W9XLFN pairs, INSIGNIA and MLTITASK.
Both PIFs invoke the installed Windows COMMAND.COM. The /K probes
synchronize the two VMs and check different current directories, long
names, missing names and CP936 updates before the editor commands.

Wait for the installed desktops' input indicator and check the active
prompt before typing each command character. A missing initial seed or a
missing edit must fail the gate before sending further input.
The controller uses the Chinese DOS window's toolbar to select single-byte
display for the DOS editor. Both windows receive keyboard input and menu
clicks. Check seven mouse receipts, both original and changed displays,
saved bytes and closure. Match the final NTCON surface to the installed
LOGOS.SYS after the shutdown request, then retire the private observer job.
This proves guest safe power-off. It does not assert a natural host exit.

For a targeted delivery, select one or more of the three gate names
listed in the installation table. Installation and the continuation of
Setup after warm restart remain separate tests.

## Windows 9x installation experiments

Use [Win9x Setup](../../../tools/win9x-setup/README.md) to prepare the
source. The full verify-media command also tests the three CAB profiles.
For a fresh directory disk run the following from the repository.

~~~cmd
node test\integration\vdmboot\win9x-install.mjs -Version 95 ^
  -PackageRoot <package> -Observer build\.ninja\fixtures-x64\console-startup-observer.exe ^
  -DosRoot <dos622> -Kit <prepared-source> -RunRoot build\current\setup95
~~~

Select 95, 98 or me. The test copies the starting DOS and the prepared kit
into an owned stage. It types the directory and Setup commands and accepts
the initial routine disk check. Inspect the private desktop through the
test input and display tools. A warm reboot must return 35. If Setup has marked Restart=Passed but the
worker did not return 35, the unsynchronized copy is diagnostic only.
The same applies to failed continuation boots. The private RunRoot/unsynchronized
copy stays with its unsynchronized.json receipt. Do not publish its contents. Supply
-Installed with the previous installed directory instead of -DosRoot and
-Kit on subsequent boots. A restart receipt alone does not qualify a
complete installation. Do not submit private media, keys or screenshots.

For the 95 upgrade kit use -QualifyingMedia with an installed Windows
3.1 directory. Select a new WINDOWS directory rather than upgrading W31.

For paired DOS-box reads add -LfnPair yes to the -Version 95 command
with -Installed pointing at a clean Chinese Windows 95 installation.
Use -BootRoot build/.ninja/addon for current candidates. Two programs
synchronize after choosing different C and O directories. The test checks
distinct VM identifiers, code page 936, status and byte contents in both
receipts. It also checks the missing-file error with a matching 8.3 prefix
and verifies that each VM updated only its own Chinese file, leaving the
CP437 collision untouched. boot.json records the host uptime and boot
binary hashes separately from the guest input and driver inventories.
It retires the private observation after reading both receipts.
It makes no shutdown or fresh installation assertion. To verify candidate
driver placement in media use -AddonRoot build/.ninja/addon with
verify-media.mjs and a fresh RunRoot.

## Firmware takeover checks

The directory boot matrix assembles bootcheck.asm. It changes BDA values
while testing firmware reads, checks the midnight flag, RTC, disk tables,
extended memory, IRQ1 and INT 16h, then exercises text geometry and scroll.
Keep the original DOS media read-only. For installed Windows 3.x checks,
verify-win3.mjs accepts -BootRoot build/.ninja/addon to stage VDMBOOT.COM,
VDMFAT.DLL and both matching 386 drivers on the private copy. Omit this
option to retain the release and installed driver selection.
