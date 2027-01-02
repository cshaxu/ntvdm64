# DOS directory boot

The medium and large suites use the dos-vdmboot gate.
Its fixture plan builds the observer, window reader and native payloads.
The prepared runtime includes SYSTEM.INI and WINMINE.EXE and can also be
specified by its SYSTEM32 subdirectory. WindowReader defaults to the
worker snapshot executable beside the observer.
BootRoot accepts the addon build tree or the two adjacent binaries.
Omit RunRoot for automatic evidence cleanup. The test pins the three
original files from the [DBT58 sample](../../../docs/etc/evidence/t518-s1.md)
by SHA-256. Supply IO.SYS, MSDOS.SYS and COMMAND.COM separately.
It writes configuration, probes and results only in owned copies.
The suite leases an isolated stage per journey from the common queue.
The six kernel versions, policy and recovery run independently. The
6.22 peer provides the regular session while its sibling holds a disk.
The NEC DOS 3.30 case must boot and reopen its own directory, write
its version and pass the disk probe twice. DOS 3.30 and 6.22 check INT 13h
geometry, disk capacity, a nine-sector read across the resident transfer
page, the BPB and FAT signature, and DOS-reported cluster and free space.
The following session and redirected-drive checks run on 6.22.

The observer runs on a private desktop. Check refusal in a shared console under
both the original name and a different name. For dedicated launches `--dedicated-console`
creates a separate console without inheriting observer handles.
Check the invalid root independently. A single dedicated COMMAND checks
the lower execution policy, missing argument and nested PSP rejection.
The owner reopens its directory. Both successful launches give run16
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

The 6.22 owner creates a subdirectory, copies 33,545 bytes
across a cluster boundary, renames the file, sets its local DOS timestamp
and read-only attribute, and renames the populated directory. The probe
resets DOS buffers and requests a warm reboot through INT 19h with
0040:0072h set to 1234h. The caller requires status 35 and checks the
host file after exit. A fresh launch, with no host edits to that volume,
must read the metadata, clear the read-only attribute, copy the bytes back
and delete the file and directory, then issue the setup keyboard reboot
request (35). Both a power-off (0) and a warm-start
request (35) require successful volume synchronization and VDD release.

For contention, wait for the first guest's READY file and pin its worker
before launching another copy on the same root. The contender must return
18 while the original worker remains alive. Release the owner through DEM,
check its acknowledgement on C and reopen the root for another distinct
acknowledgement. An ordinary DOS guest must still return 37 after the
6.22 abort.

Finally, use the [DOS and WOW isolation case](../verify-dos-wow-isolation.mjs)
to hold COMMAND and WinMine in the same service instance. Require three
simultaneous workers during boot. After boot exits, check the two original
workers, frontend and WOW window, then run the usual WOW loss and DOS
recovery checks.

Supply both DOS media roots for the full six-version run.
The family cases use the original v5.0, v7.00.950, v7.10.1998 and
v8.00.3000 media. Each uses the three SHA-256 pinned files under its own
extras/baselines/targets in a fresh drive. Each regular session must
identify the kernel, write and read a file, run native programs, verify
redirection, exit with zero and leave system files unchanged. Real cold
remounts cover all VDMFAT boot layouts. NEC 3.30 uses the compact disk,
6.22 the ordinary disk, and 7.10 the packed kernel with no CONFIG.SYS
on its initial boot. DOS 5.00 shares the 6.22 layout. DOS 7.00 and 8.00
share the packed layout. Their readbacks run within the regular session.

DOS 8 OAK uses CONFIG.SYS SHELL= to start KERNEL8.COM in place of
COMMAND.COM. It records DOS 8.00, VM 1 and execution mode 3, seeks to
the beginning and checks all five bytes. It runs NATIVE.COM, checks
the exit code and runs PROBE.COM. The original COMMAND requests a
restart in that mode.
This case cannot certify the shell, AUTOEXEC.BAT, or Windows Me.

Each original kernel runs PROBE.COM from src/addon/test/dos/vdmboot/probe.asm.
The 112-byte
receipts record table layout, interrupt vectors, memory services, code
page, mouse status, the redirected current directory and file results.
DOS 8 uses SHELL= and rejects record reads with invalid function.
Other versions must read identical data via a handle and an FCB.

The standard run includes two dedicated 6.22 guests using different
current directories on the same host volume. Both must read their own GO.TXT via drive-relative paths.

On five versions one batch runs native EXEC and redirection before
powering down. The batch first
resolves a native image via PATH and checks ERRORLEVEL 23. All six
run NATIVE.COM, including DOS 8 via SHELL=. After startup, this text
application sets standard BIOS mode 03h on DOS 7 and 8 before EXEC.
The probe executes
an absolute x86 image and relative x64 image and reads each result
twice via DOS 4Dh. A real DOS child returning 11 must supersede an
unread native 44. Check the host receipts for bitness, order, quoted
argument and hook presence, and the DOS status words for EXEC errors,
37, 11 and 92 with zero on each second read.

The x86 image is named Native App.exe. The probe finds its actual
short name in the mounted FAT. The full native phase also requires the
published PIF.EXE and the observation standard profile. It verifies
DOSONLY on a disposable NTDOS configuration and limits LASTDRIVE to E.
The held-child check waits for the native
receipt, terminates only the pinned dedicated test worker, then relaunches
from the same root using a PIF and checks status 37.

With RunRoot, failures retain a directory listing, available guest receipts
and observer logs. System files remain outside the evidence.

## Windows 3.x on DOS 6.22

The medium and large suites prepare the [installation](../../../tools/windows-setup/README.md)
kits from assets/setups/ewin30.zip, ewin31.zip and pwin32.zip in the
configured temporary root. On a miss each ZIP is unpacked for one real installation.
All three use HIMEM 3.07 from pwin32.zip. Check APPLY, UNAPPLY and reapplication in place. Run the original SETUP.EXE
from the host drive in DOS, leaving the kit outside the mapped C drive.
Remove the medium after checking the installation.
The fixture plan supplies observers. Guest programs are built separately
from src/addon/test and staged from assets/test. The suite verifies
installation inputs and every installed file before reusing a tree in
w30c, w31c or w32c. SETUP and the media checks must pass before publication.
A changed package, setup test, disk, driver, media or installed file
invalidates the proof. Mode and editor results are never cached.
SETUP runs in a fresh DOS 6.22
FAT tree. The installed copy runs without setup media. Each incompatible mode
gets its own cold copy. Standard and enhanced modes cover all three
versions. Real mode covers 3.0 and Mini VGA covers 3.1. The enhanced
desktop session also runs the dual editor controller below. The installed
3.0 tree must pass whole-directory migration and exact undo before reuse.
3.1 standard mode returns to the same DOS shell for three further Windows
launches. Empty-profile writes and both DDE launches have separate
directories, flags, group files and exit receipts. Version 3.0 starts
both editors via /K. The later versions need an active command prompt
before the keyboard starts each editor.

## Windows 9x runtime

The [installed sources](../../README.md#installed-windows-sources) for
Full are persistent test drives. Setup supplies the guest drivers. The
batch supplies the host DLLs. Run directly on the installed system.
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

Both Windows families use the same enhanced-mode editor controller.
The DOS editor makes two Alt+Enter round trips. Each full-screen frame
must show the current file, react to a File menu click and dismiss that
menu with Escape. The controller verifies the original window handle
and rectangle. Both editors must still accept windowed input and save.

`--startup-audio` records the exact worker's startup energy envelope
against that disk's original `WINDOWS\MEDIA\The Microsoft Sound.wav`.
Windows 95 and 98 also report BITSPIXEL and PLANES from the live screen
DC. Require 8 bits per pixel, the editor image checks and two rounds each
of WAV and MIDI. Check MCI operation results and the worker's rendered
500/1000 Hz sequence. Both select Roland MPU-401 on MIDI port 0 for
the MCI session. Run audio capture serially. A silent guest fails.

## Windows 9x installation experiments

### Windows 95 RTM cold install

Use the Chinese RTM kit in fixtures/media/pwin95. When w95c is absent
the 95 gate selects the L4 Windows 3.1 gate first. Copy its released
WINDOWS directory to W31 on a fresh DOS 6.22 drive for qualification.
Run APPLY, UNAPPLY and APPLY in pwin95 outside the drive. Run SETUP /IS
from that path and select a new C:\WINDOWS. Restart on exit 35.
Finish hardware configuration and retire at safe power-off. Remove W31
and the kit before exercising the same desktop gate as a hot run.

### Windows 98 RTM cold install

Use the Chinese RTM kit in fixtures/media/pwin98. Start from a new w98c
with MS-DOS 6.22, independent of L4. Patch and restore the working kit
in pwin98, reapply, then run SETUP /IS from there. Use Typical setup,
the default directory and recommended components. Verify the installed
mouse and four registered drivers before continuing on the same disk.
Allow full hardware detection, including the ATA and Sound Blaster probes.
During Setup, select Ignore only for the test worker's missing COM1 through
COM4 port prompts. Leave the original time zone selection in place.
Use Device Manager to assign IRQ 5 to the detected Sound Blaster
(ports 220/388, DMA 1). The default manual IRQ 3 conflicts with COM2
and COM4. Select 256 colours in Video Seven display properties. Apply
both settings on the same power cycle. No registry image is imported.
Measure cold installation through the desktop gate without a total time
limit. A subsequent hot boot uses w98c directly without installation media.

For an explicitly requested foreground installation set NTVDM_VISIBLE_SETUP
to 98 for that invocation only. The observer owns the installer process tree.
The first desktop must respond to Start and Shut Down and reach LOGOS.SYS.
The subsequent editor and audio checks run on a private desktop.

## Firmware takeover checks

The directory boot matrix assembles bootcheck.asm. It changes BDA values
while testing firmware reads, checks the midnight flag, RTC, disk tables,
extended memory, IRQ1 and INT 16h, then exercises text geometry and scroll.
Keep the original DOS media read-only. For installed Windows 3.x checks,
verify-win3.mjs accepts -BootRoot build/.ninja/addon to stage VDMBOOT.COM,
VDMFAT.DLL and verify the installed mouse and 386 drivers against the selected
package. No installed driver is replaced. Omit the option for assets/release.
