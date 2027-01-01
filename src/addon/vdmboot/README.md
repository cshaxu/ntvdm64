# Directory boot for original DOS kernels

Host delivery installs VDMBOOT.COM, VDMBOOT.PIF and the x86 VDMFAT.DLL beside
RUN16.EXE in SYSTEM32 and publishes the same files in assets/release/addon.vdmboot.
Keep SYSTEM32 on the host PATH. The addon publisher alone refreshes the
repository artifacts. Use host delivery to update the installed runtime.

Supply original IO.SYS, MSDOS.SYS and COMMAND.COM in the directory.
Use a plain local absolute DOS path with short names, no spaces or
quotes. Use CONFIG.SYS with LASTDRIVE=Z for host drive access. From any
working directory without a shadowing local executable, open CMD and
launch the profile explicitly. Alternatively, use START without /B for
the COM file. Choose one of these commands.

~~~bat
run16.exe VDMBOOT.PIF O:\DOS622
start "" /wait run16.exe VDMBOOT.COM O:\DOS622
~~~

A same-name profile supplies settings to an ordinary DOS application.
It does not request a separate console. In an existing shared console,
bare VDMBOOT and VDMBOOT.COM can therefore return 32.

The directory becomes guest C. Changes can write through to real files.
Do not use a host volume root, an installed system, links or valuable
data. Use a dedicated local directory with no concurrent writers. Nested
mounts and redirected names inside the mount are rejected. Checks at
open time cannot prevent a concurrent external path replacement.
Each committed operation can persist before exit. There is no rollback
of earlier writes after interruption or a failed flush. Other host drives can remain writable through DEM.
The DOS environment provides no security isolation.

Only a dedicated top-level launch can replace the DOS kernel. A shared
or nested DOS invocation returns 32. Missing arguments return 7, mount
failure or contention 18, unavailable upper memory 33, and a failed boot
or synchronization after takeover 34. A clean exit requires DOS to flush
its buffers and request BIOS APM power-off (INT 15h AX=5307h BX=1 CX=3).
A warm restart (INT 19h with the BIOS marker 1234h or the Setup
Ctrl+Alt+Del notification through INT 15h AX=4F53h with 40:17=0Ch) returns 35 after
synchronization. Relaunch with START for a new worker. EXIT cannot
restore the overwritten DOS. Windows installation is outside this release.

Tested COMMAND boot profiles include NEC 3.30, 5.00, 6.22, Windows 95
4.00.950 and Windows 98 4.10.1998. Windows Me requires separate testing.
The Me 8.0 OAK command interpreter can request a restart instead of
running AUTOEXEC on a hard disk. Do not assume a real-mode prompt.

After takeover, the original command interpreter chooses the executable.
Use DOS paths and PATH as usual. For a Windows x86 or x64 program,
the addon resolves the FAT short name to the real host image and submits
it to the existing command service. DOS receives the low byte of the
exit status. Native programs run with host access. Only boot trusted
content. DOSONLY in CONFIG.NT disables this dispatch.

The host executable path, quoting and arguments together must fit 123
OEM bytes. Guest drive mappings in arguments are not rewritten. Native
standard streams use the command service defaults. The host launcher
handles PIFs. No PIF search is added to DOS.

See the [real guest test](../../../test/integration/vdmboot/README.md).

### Historical Windows 1.01 and 2.03 experiment

The current PEHOOK16 is the NTDOS adapter. Use the separate win101-setup
and win203-setup packages, which register it and create PEHOST.PIF.
Only the S7 experimental adapter used the following interface.

WINOLDAP can load the DOS stub without issuing EXEC. The PEHOOK16 request
task calls the guest VDMBOOT INT 2Fh handler with AX=D74Bh, CX=4456h,
SI=424Dh and the normal EXEC name and parameter block in DS:DX and ES:BX.
Set carry before calling. Require clear carry and AH=0 on return. AL is
the child's exit byte. DOSONLY rejects the call and a non-native request
cannot fall through to the DOS loader. The ordinary INT 21h path retains
its own DOS fallback. This adds no host service.

## DOS boxes on Windows 95

For redirected long opens the VxD asks INT 2Fh D74Ch, BX=4C46h,
CX=1 for the V86 callback. The original DOS 6C00h service allocates the
handle and calls redirector 112Eh. A one-call reference identifies the
unshortened name in that VM. VDMFAT uses that drive's CDS and the active
DOS code page. Normal DOS reads and closes keep their existing routes.
Local C stays with the original Windows filesystem.

## Firmware ownership

The exclusive worker keeps its SoftPC BIOS. Before reuse of conventional
RAM, VDMBOOT relocates the packaged NTIO SpcKbd table prefix and rebinds
the firmware callbacks through BOP 5Fh. A different NTIO layout requires
checking the offsets and the takeover probes before deployment. IRQ1
selects the host keyboard service with AH zero. INT 16h consumes the BDA
queue without touching NTIO's old virtual interrupt flags.

SoftPC handles equipment and memory queries, IRQ0, RTC, time and VGA.
INT 10h also arms the DOS service on initial entry. INT 15h forwards
ordinary requests to ROM and keeps XMS sizing, power and restart handling.
The fixed disk table describes the directory volume. No serial or parallel
ports are advertised. See [firmware evidence](../../../docs/etc/evidence/t518-s11.md).
