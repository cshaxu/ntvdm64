# DBT46 and DBT47 - Windows 98 and Me

[Proposal](../../proposals/proposal-directory-dos-boot-001.md).
Build on [DBT45](directory-dos-boot-dbt45.md) with the
[large volume changes](directory-dos-boot-dbt45b.md).
In listings substitute C: for {boot} and O: for {host}.
Unadmitted experiments on private copies only. No clean SETUP run.

Use the source installation's original IO.SYS. Replace both copies
of the 50620-byte COMMAND.COM only inside the experiment. The matching
Chinese media contain command.com in BASE5.CAB (98, 94282 bytes) and
PRECOPY1.CAB (Me, 93442 bytes). For Me the copied WIN.COM.BAK provides
the 18183-byte WIN.COM. Omit the old PATCH tree, swap, restore archive,
SYSTEM.1ST and ESDI_506.PDR from the copies. Use private hives. Retain
the DBT45 disk settings, release MOUSE.DRV, INSIGNIA.386, MLTITASK.386
and experimental W9XLFN.386. In WIN.INI use run={boot}\PROBE.EXE.
No media or hives are distributed with this evidence.

## DBT47, Windows Me on DOS 8.0

BootGUI=1, Logo=0 and AutoScan=0. Observer 1825450550 captured
Explorer at 55 seconds and the live C file. No AUTOEXEC redirector
receipt or O result. The real-mode W9XLFN initialization below reuses
the existing installation entry after the guest supplies INT 60h.
It detects the loader, without a Me version check. Apply this replacement
at ..start: in w9xlfn.asm. It does not install the mouse service.
Observer 1627110698 captured Explorer, and C and O reported the same
results. The host read DBT45 (five bytes) in both long files. Confirmed
release hashes for both original VxDs and the project MOUSE.DRV. Loading
the binaries does not prove mouse input or payload functionality.

~~~asm
..start:
    pushad
    push ds
    push es
    mov ax,3560h
    int 21h
    mov ax,es
    cmp ax,0c000h
    jb .leave
    cmp dword [es:bx-4],'DB38'
    jne .leave
    mov ah,52h
    int 21h
    push es
    push bx
    mov ax,5d06h
    int 21h
    pop bx
    pop es
    mov ax,3701h
    int 60h
.leave:
    pop es
    pop ds
    popad
    xor ax,ax
    xor bx,bx
    xor si,si
    ret
~~~

~~~text
ver=3221248516
{boot}\=255
flags=16390
FAT
{host}\=255
flags=16386
FAT
local=0
host=0
drive=4
~~~

## DBT46, Windows 98 on DOS 7.1

Observer 1528728643 produced a PRE.TXT redirector receipt before
WIN /D:F. VGA substitution (1550394700) did not yield a desktop.
With 1227848522 the load trace included VMM32, the three configured
VxDs and IOS, followed by WIN.COM again. Guest snapshots at seconds
37, 52 and 70 showed real mode F000:FF33 with INT 60h cleared.
Do not attribute the initial failure to that later invalid-opcode loop.
With BootGUI=1 (1563005060), the safe power-off screen at second 68
was a failed startup. Observer 1055072734 recorded VMM controls
03, 05, 06 after Init_Complete. The guest returned to shutdown before
a desktop probe. WIN.COM and WININIT.EXE compare equal to win.cnf
and wininit.exe on the installation media. The smaller 504 MiB FAT16
experiment 1086461283 likewise produced PRE.TXT but no desktop receipt.

Capture deadlines terminate jobs. No normal shutdown, DOS return, PE
launch or multi-VM acceptance for 98 or Me is inferred. The VDD probe
still assumes a Chinese guest and redirected O. All results refer to
private trials, with no modifications to the original installations.

## Experiment source listings

### probe.c

```c
#include <windows.h>
static char result[2048];
static void note(char *k,DWORD n){wsprintfA(result+lstrlenA(result),"%s=%lu\r\n",k,n);}
static void file(char *name,char *key){
 char buf[32]={0};DWORD n;
 HANDLE h=CreateFileA(name,GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0);
 if(h==INVALID_HANDLE_VALUE){note(key,GetLastError());return;}
 WriteFile(h,"DBT45",5,&n,NULL);FlushFileBuffers(h);CloseHandle(h);
 h=CreateFileA(name,GENERIC_READ,0,0,OPEN_EXISTING,0,0);
 if(h==INVALID_HANDLE_VALUE){note(key,GetLastError());return;}
 ReadFile(h,buf,31,&n,NULL);CloseHandle(h);note(key,!lstrcmpA(buf,"DBT45")?0:999);
}
static void report(void){
 DWORD n;HANDLE h=CreateFileA("{host}\\TMP\\N64\\DBT47\\REPORT.TXT",GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0);
 if(h!=INVALID_HANDLE_VALUE){WriteFile(h,result,lstrlenA(result),&n,NULL);CloseHandle(h);}
}

static void vol(char*drive){
 char fs[60]={0};DWORD max=0,flags=0;
 if(GetVolumeInformationA(drive,NULL,0,NULL,&max,&flags,fs,60)){
 note(drive,max);note("flags",flags);lstrcatA(result,fs);lstrcatA(result,"\r\n");}
 else note("volerr",GetLastError());
}
#define O "{host}\\TMP\\N64\\DBT47\\"


static void verify(char *path,char *key){
 HANDLE h=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
 if(h==INVALID_HANDLE_VALUE){note(key,GetLastError());return;}
 char data[12]={0};DWORD bytes=0;
 note(key,ReadFile(h,data,11,&bytes,NULL)&&bytes==5&&!lstrcmpA(data,"DBT45")?0:999);
 CloseHandle(h);
}
static void local(void){
 DWORD n;HANDLE h=CreateFileA("{boot}\\GUEST.LOG",GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0);
 if(h!=INVALID_HANDLE_VALUE){WriteFile(h,result,lstrlenA(result),&n,NULL);CloseHandle(h);}
}
void start(void){
 note("ver",GetVersion());vol("{boot}\\");vol("{host}\\");

 file("{boot}\\Guest local long file.txt","local");file(O "Host long file.txt","host");
 note("drive",GetDriveTypeA("{host}\\"));local();report();ExitProcess(0);
}
```

## DBT46 follow-up, two distinct failure locations

Observer 1474281199 also recorded control 03 then 05 then 06.
At second 40 the INT 60h pointer was zero. The real-mode interrupt
return address on the sampled stack was F9A9:0571. This is too late
to explain why the desktop never appeared. An experimental 4B preamble
did not record EXEC. This says nothing about other ways to load a file.

In contrast, 1204260165 and 1809784048 only logged IO.SYS, with INT 60h
still D687:0883 at second 17, BIOS ticks 1, SS:SP 00C9:08E9 and an
interrupt frame pointing at 00AE:0AB9, inside the same stack area.
1579934495 reproduced this with WNBOOTNG.STS restored. Neither deleting
nor restoring that file is a general fix. 1234668706 reached VMM with
WIN /B /D:F and BUFFERS=40, before the stack experiment.

1208002214 changed the scratch INT 13h read/write prologue and epilogue
as below. It reached IOS. Of 598 writes, no captured sector supplied a
BOOTLOG.TXT result. The IOS log showed unit 02 using real-mode drivers
and the IO.SYS chain at 0070:03EE. After MSMPU401.VXD, the last change
of file in the read trace was WIN.COM. No desktop receipt. Do not adopt
the stack change without resolving nested calls and proving causality.
The shortened reserved tail belongs only to this diagnostic.

~~~asm
; after .rw: before pushad
mov [cs:saved_stack],sp
mov [cs:saved_stack+2],ss
push cs
pop ss
mov sp,3f00h
; after popad, before checking req+14
lss sp,[cs:saved_stack]
; instead of times 602 db 0 near last:
times 540 db 0
saved_stack dd 0
~~~

1873193710 temporarily omitted the loose IFSMGR.VXD and IOS.VXD from
the private VMM32 directory. The text plane at 40 seconds explicitly
identified missing IFSMGR.VXD. Both were restored. This does not
implicate either file in the normal failure. Keep the DOS and VMM
failures separate. No 98 desktop, shutdown or long-name pass in those runs. See R24 onward.

## DBT47 R3 - shared registration and mouse presence

Observer 1245013337 captured a Chinese Explorer desktop with arrow at
39 seconds. In probe.c change the two file names to Guest write three.txt
and Host write three.txt and add the following before reporting.

~~~c
note("mouse",GetSystemMetrics(SM_MOUSEPRESENT));
~~~

The private guest GUEST.LOG and redirected REPORT.TXT matched byte for
byte. local=0, host=0, mouse=4294967295 (nonzero), drive=4. The host read
DBT45 in both files. This is presence and file I/O evidence only. No
motion, click, multi-VM, native payload or clean shutdown verdict on Me.
The observer deadline ends the experiment.

Move the following block out of the /mouse launcher (after its jc bad)
into drives.inc immediately after mov [2fh*4+2],cs and before .ok.
Change the failure target from bad to .bad as shown. This lets the
same 3701h registration install the ROM vector even if AUTOEXEC never
runs. In this experiment a failed reset after publishing INT 2Fh does
not roll back the redirector. The VxD ignores CF, so the metric alone
cannot prove which provider serviced an input event.

~~~asm
push ds
push word 0f000h
pop ds
mov dx,0ed00h
mov ax,2533h
int 21h
pop ds
xor ax,ax
int 33h
cmp ax,0ffffh
jne .bad
~~~

## DBT46 R17 - same initialization on 98

With IFSMGR and IOS restored, use the R15 experimental disk stack, the
R3 mouse change above, BootGUI=1, BootLog=1, BootWarn=0, DoubleBuffer=0
and AUTOEXEC limited to environment, VER and PROMPT. No /mouse or
manual WIN invocation. Both release multitasking VxDs and W9XLFN stayed
configured. Observer 1602782811 sampled CS:EIP 0028:C0275914 and
CR0 E0000011 at second 21. At second 33 it sampled F000:6F00 and
CR0 60000010. The observer ended by deadline, no GUEST.LOG. This
confirms a return to real mode before a desktop receipt even without
the manual startup path. A zero worker status at observer cleanup is
not a Windows shutdown verdict. Next isolate the first VMM shutdown
request after Sys_VM_Init. R23 below corrects the message interpretation.

## DBT46 R18-R20 - Windows 98 floppy driver isolation

Use R17's private installation and unchanged AUTOEXEC. Alternate the
original HSFLOP.PDR filename and .OFF in IOSUBSYS. Verify via the
actual file-read sequence. Keep INSIGNIA, MLTITASK and W9XLFN enabled.
The installation is writable across runs. No original media were changed.

| Run | Observer | HSFLOP read | After paging | Desktop |
| --- | --- | --- | --- | --- |
| 17 | 1602782811 | yes | INT 60h cleared | no |
| 18 | 1174307390 | no | WIN.COM and LOGOS.SYS read, INT 60h retained | no |
| 19 | 1214485766 | yes | INT 60h cleared | no |
| 20 | 1305114796 | no | WIN.COM and LOGOS.SYS read, INT 60h retained | no |

All four captured paging at 21 seconds and real mode by 33 seconds.
Comparing changes of file in volume.inc, R17 matched R19 and R18
matched R20 in order. The latter pair omitted HSFLOP and one subsequent
NECATAPI read and added WIN.COM and LOGOS.SYS at the end. None logged
KRNL386.EXE or produced desktop receipts. The observer ended by deadline.

R19 and R20 added temporary VDD diagnostics only. For the experimental
host, the current link map timestamp differed. Verified identical code
bytes in the CPU thread-management region containing all 15 references
to ccpuSimId before interpreting the TLS value. At VDMFAT Serve entry
read ThreadSimBuf.level via TlsGetValue, preserving last error. Log
changes of level or thread and every 512 calls. Both traces reached
call 2561 with only level 1 observed. No coverage inside floppy waits
that never dispatch this VDD. A nested CPU stall has not been proved.
The older T318 S2 P76 wait_int crash involved a separate bootstrap.
Restore the private driver and uninstrumented DLL after observation.

HSFLOP correlates with how the guest leaves protected mode, but omitting
it alone did not fix startup. Trace the initial reason for leaving the
system VM before treating the real-mode symptoms as the root cause.

## DBT46 R21-R27 - system VM initialization and desktop

Correction to R17. In virtual.c, Sys_VM_Terminate is 04, System_Exit
05 and Sys_Critical_Exit 06. There was no recorded 04. The earlier
03 observation alone did not prove completion of Sys_VM_Init.

R21 misplaced temporary diagnostics inside the sector transfer page.
Discard the missing trace. R22 used the unused part of the resident
allocation at offset 1900h (check last and the aligned transfer page
before using this on any other build). For 1204989559, the experiment's
W9XLFN at order 10000000h received 03, 05 and 06. The guest device
list placed SHELL at B0000000h. R23 moved only the experimental observer
to B1000000h. At this position 1095034532 saw 05 and 06 without 03.
The 45-second low-memory snapshot retained the system exit diagnostic
at 0D8668h, 120 bytes into the saved exit stack. It reported that
KRNL386.EXE had insufficient memory or Windowmemsize in SYSTEM.INI
was too large. The copied SYSTEM.INI contains no such entry. No specific
VxD is established as the origin solely by the ordering observation.

R24 1491641464 retained HSFLOP.PDR. In CONFIG.SYS set DOS=HIGH,NOAUTO
and BUFFERS=10 instead of DOS=NOAUTO and BUFFERS=40. Retain LASTDRIVE=Z,
FILES=40, HIMEM.SYS /MACHINE:1 /VERBOSE and IFSHLP.SYS. Append
MEM /C from WINDOWS/COMMAND to AUTOEXEC with redirected output. It
reported 622928 conventional bytes free, largest executable 621888,
DOS in HMA. Run the ordinary BootGUI path. The late observer received
03. KRNL386.EXE, KERNEL32.DLL and Explorer loaded. At 73 seconds the
Chinese Explorer desktop showed a Welcome application error. Both
receipts reported version 3221228036, local=0, host=0 and drive=4.
The host read DBT45 from both newly created long names. No assertion
of a clean desktop, successful Welcome or clean shutdown.

R25 1169122937 failed before reading MSDOS.SYS with the same stack
as R11 despite the private disk stack. R26 1150599551 reverted the
diagnostic VxD and AUTOEXEC, keeping HIGH with BUFFERS=40. It still
left protected mode without reading KRNL386. R27 1292464912 with
HIGH and 10 stopped in IO.SYS, before the CONFIG.SYS change could
take effect. Treat startup reliability and the VMM error independently.

## DBT46 R28-R29 - buffer count

Restore the ordinary experimental W9XLFN order, remove MEM and retain
the R15 disk stack. For R28 and R29 only the first timer interrupt
recorded SS, BP and return IP:CS using a small temporary probe at
1900h. These two runs used the same binaries, AUTOEXEC and CONFIG
options apart from BUFFERS. They use a writable installation, not a
byte-identical reset. The first timer occurred in different locations.

- R28 1494870509, HIGH,NOAUTO with 10. HSFLOP and KRNL386 were read.
  Chinese desktop and the Welcome error at 45 seconds. Both fresh
  guest and redirected reports agreed byte for byte. Both long names
  contained DBT45 when read independently on the host.
- R29 1505945527, HIGH,NOAUTO with 40. HSFLOP read, no KRNL386 read
  and no application receipt. The problem occurs before the Welcome
  process can run.

Keep the two errors separate. On this installation moving DOS high
alone did not suffice. Do not infer a universal memory threshold or
copy this setting over the DOS 7.0 Win95 shutdown configuration.

## DBT46 R30 - ordinary experimental binaries

1704956419. Restore the R17 COM, DLL and W9XLFN, without CPU or
VxD tracing. Keep HSFLOP, INSIGNIA and MLTITASK. SHA256 prefixes:
VDMBOOT.COM fa61f3a77fbe, VDMFAT.DLL 27fb3986fbbd, W9XLFN.386
1248885d91ec. Only CONFIG.SYS differs from R17 in the boot scripts.
The installation has accumulated changes since R17.

~~~ini
LASTDRIVE=Z
DOS=HIGH,NOAUTO
DEVICE={boot}\WINDOWS\HIMEM.SYS /MACHINE:1 /VERBOSE
DEVICE={boot}\WINDOWS\IFSHLP.SYS
FILES=40
BUFFERS=10
~~~

Use the R17 BootGUI, environment and R2 guest probe with its host
directory changed to DBT46. The read trace includes all three project
VxDs, HSFLOP, KRNL386 and Explorer. REPORT.TXT on the redirected drive
reported local=0 and host=0. Both new long-name files contained DBT45
on the host. This is a desktop and I/O experiment, not Setup, shutdown,
PE execution, input or multi-VM acceptance.
GUEST.LOG matched REPORT.TXT. The Chinese desktop at second 33 again
displayed an illegal-operation dialog from Welcome. The observer
deadline is not an exit receipt.

## R30 Welcome startup exception

At second 62 the isolated observer used Tab and Space on the Welcome
error dialog. At second 73 the detail view showed 015F:004053CD,
ESI=0, EDX=0. Match the displayed bytes to WELCOME.EXE at image
base 00400000, RVA 53CD: F7 F6 (unsigned divide by ESI). This is a
divide by zero in the application after Explorer started. The import
slots 0041540C and 00415410 identify QueryPerformanceFrequency and
QueryPerformanceCounter. The routine retains the smallest of ten
counter deltas around a 4000-iteration bit scan loop. It scales that
delta with 100000 and the frequency, then divides by the rounded
result. The zero divisor is observed. Raw deltas were not recorded.
Do not claim the exact counter source or rounding cause from this
observation alone. The existing W9XTIMER.386 documentation describes
a related VTD timer service. That driver and its companion DLL were
not installed. Keep timer investigation separate from file services.

## DBT46 R31-R48 - disk buffers and the real-mode layout

The Windows 98 CONFIG.TXT documentation (Microsoft KB 232557)
lists a default of 30. R31 1566291558 omitted BUFFERS with FILES=40
and DOS=HIGH,NOAUTO. In this Chinese DOS 7.1 installation the observed
count was 20. The count and circular list agree. KRNL386, Explorer
and both long-name file receipts succeeded. This does not generalize
the default across DOS versions.

Read the DOS list of lists in the low RAM snapshots for this boot:
the first MCB segment 0209 at physical 0CB4h agrees with the SD header
at 02090h. The buffer count is at 0CF5h and the disk buffer head at
0CFDh. Follow the next offset in the same segment until it returns
to the first entry. Confirm the distinct node count and stride against
the SD suballocation type B. For the startup block walk the MCBs from
the SC header through COMMAND, environment, WIN and vmm32, and take
the vmm32 size before SMARTDRV releases its 98064-byte block at 880E0h.
These physical addresses are observations, not a portable API.

| Run | Actual buffers | Buffer segment | Conventional B bytes | MEM largest executable bytes |
| --- | ---: | --- | ---: | ---: |
| 24 | 10 | FFFF (HMA) | 512 | 621888 |
| 31 | 20 | 03DC | 10720 | 611680 |
| 38 | 40 | 03DC | 21440 | 600960 |

Each ring has a 536-byte stride. For 10, offsets EB10h to FDE8h
are in HMA, independently seen on R24, R28 and R30. The 512 bytes
in conventional memory are separate from that ring. Reducing 40
to 10 saved 20928 conventional bytes, not just 30 sectors.

R32-R35 again hit the pre-CONFIG 00AE:0AB9 issue. R35 reproduced
it after changing initial BIOS time to noon. R36 with HLT stopped
at a different point. Discard both changes. R37 onward used the
ordinary R17 binaries except for waiting for the first timer tick
before entering IO.SYS. This is an experimental timing control only,
not a proposed fix. Collect MEM /C as in R24. The same private
installation is writable between runs. No production change.

| Run | Observer | Buffers | FILES | STACKS | SC header | vmm32 MCB | Initial bytes | KRNL386 |
| --- | --- | ---: | ---: | --- | --- | --- | ---: | --- |
| 31 | 1566291558 | 20 implicit | 40 | default | 7CB0 | 8B70 | 521568 | loaded |
| 37 | 1045089577 | 20 | 222 | default | A6A0 | B560 | 510832 | loaded |
| 38 | 1704709311 | 40 | 40 | default | A690 | B550 | 510848 | failed |
| 39 | 1150797309 | 40 | 41 | default | A6D0 | B590 | 510784 | loaded |
| 40 | 1011172329 | 40 | 41 | 9,248 | A680 | B540 | 510864 | failed |
| 41 | 1576094361 | 20 | 222 | 9,254 | A690 | B550 | 510848 | loaded |
| 42 | 1208576042 | 40 | 40 | 10,236 | A6D0 | B590 | 510784 | failed |

R38 and R41 both reported 602000 conventional bytes free and 600960
for the largest executable. Even the MCB chain from SC to vmm32
matched. R41 reached Explorer and both file receipts. R38 did not
log a kernel read. The other pair (R39 and R42) both had 40 buffers,
601936 free, 600896 largest, the same SC and initial vmm32 block.
R39 loaded the kernel and produced both receipts, R42 did not.
In R39 the file table occupied 2144 bytes and the buffer ring
started at physical 03E00h. In R42 the file table occupied 2080
bytes and the ring began at 03DC0h. The stacks compensated for the
64-byte difference. R40 also had the ring at 03E00h but failed
after a stack allocation change. No one of these addresses, total
memory or buffer count alone predicts success. The exact failure
inside Windows remains to be traced. Do not make BUFFERS=10 mandatory
or attribute the error to insufficient conventional memory alone.

The R31 45-second frame shows the Chinese Welcome window, not its
error dialog. That is a single observation, not a timer fix.

R43 1672788643 omitted both MEM and BUFFERS using the ordinary
experimental COM and failed at the earlier 00AE:0AB9 location.
Only IO.SYS appeared in the read trace. Do not score this as a
failure of default buffer allocation.


R44 1260313014 used the R37 timing probe with FILES=40, no BUFFERS
and no MEM. R45 1225405875 sent MEM /C to NUL. R46 1687112987 used
a one-line ECHO to a new file instead. R47 1861133043 sent MEM /C
to a new file. All four measured a ring of 20 at 03DCh and an
initial vmm32 block of 521568 at 08B7h during startup. None recorded
a kernel read. R47 reported the same MEM figures as R31. The boot
timing probe and mutable disk history preclude attributing the
R31 success to the presence of MEM, the extra file or a buffer count.

R48 1654203351 repeated the R44 settings with BUFFERS=10. The
ring was in FFFFh with ten entries. KRNL386.EXE was read and both
file probes returned zero. Observer timeout does not prove shutdown.
Restored the private loader and observer after R48.

There is no evidence that VDMBOOT or VDMFAT require an explicit
BUFFERS line. Omitting it can work but is not a reliable startup
fix. Keep R30 as a reproducible configuration example, not an
invariant. Stop using the generic memory message as an allocation
measurement. The next missing fact is the specific failed Windows
operation, including requested size and return status, before control 05.

## DBT46 R49 onward - Windows 98 System VM startup

These private experiments supersede the memory hypothesis above.
Keep the release INSIGNIA.386 and MLTITASK.386 unchanged. No edits to
the DOS kernel, VMM32 or the NTVDM host. No disk image or INI mapping.

### R49 1566643889 - why the first mapping fails

Boot with the R37 timer probe, no explicit BUFFERS, FILES=40. Read
the guest RAM and registers from the isolated observer at 19, 22
and 26 seconds. For protected linear addresses after shutdown use
the last protected CR3 (0070D000h) and check the surviving mappings.
The offsets below describe this installation only.

* INSIGNIA real_init reads the NTDOS-specific word ES:[BX+6Ah] from
  the INT 21h AH=52h list of lists. It then fetches the far pointer
  at offset 8 in DOSWOWDATA. Compare NTDOS msconst.asm and lmstub.asm.
  On DOS 7.1 the list at 00C9:0026 instead contained 4734h there.
  That points to physical 053C4h. The putative pointer at 053CCh
  lies in a live disk buffer. Captured values change with directory
  reads. Do not infer the exact bytes at initialization from a later
  sample.
* The NIDDB descriptor saved **00024B55h** at C02033D0h and passed
  the same address at C02033FEh to instance service 000100A6h.
  The page index at C001382Ch plus 24h contains 9. The ninth 24-byte
  record based at [C0013828h] names page 24h, VM C2920074h. Its
  range node covers B55h through B9Bh inclusive, exactly 71 bytes.
* The path buffer already held the full KRNL386.EXE path. The
  system VM call at C0239678h through [C0056CA0h] enters C0244FBFh.
  Low page 12h through 9Fh inclusive gives 8Eh pages (568 KiB).
  The VM block records this count at offset [C0056D50h]+0Ch.
  The page mapping call at C0245157h uses [C0010DDCh] (C0008AC4h).
  In C0008C0Bh the page test at C0008C86h rejects a registered page
  when its existing frame does not match the requested one. For this
  mapping the expected frame at page 24h is 12h. The snapshots show
  743h before the mapping and 24h after, neither 12h.
* Failure returns through C024525Dh and the cleanup path. The value
  at C032EB28h remained FFFFh, so the success store at C0239684h did
  not execute. The stack retained C023971Dh and message ID 80004h.
  This also rules out the later error branch at C02396C5h. This is
  an inference from executed call sites, data and the saved stack,
  not an instruction-by-instruction recording of EAX at the call.
* R50 1835060688 with BUFFERS=10 gave a zero reference and a zero
  VM registration bit. The desktop alone therefore cannot validate
  NIDDB. Do not deliberately supply a null pointer.

### VDMBOOT experiment

R51 reached the kernel but hit exception 06. R52 was an invalid
installer experiment (wrong vector offset). R53-R56 separated the
AH=52h adapter from /mouse and tried different storage. R54's
2900h scratch area collided with the aligned disk transfer page.
Discard these variants. R57 1682166431 moved the adapter into the
existing redirector initialization. Load W9XLFN.386 first, then
INSIGNIA.386, then MLTITASK.386. No extra AUTOEXEC command or TSR.
The 71-byte object is owned by the resident loader. Ordinary DOS
list queries go to DOS. Only the known private accessor receives
the synthetic field. Restore the vector when still the owner.
The instruction match is specific to this binary and is not a
general DOS ABI. Do not promote it as a production contract.

R57 reached the kernel and later hit exception 06 at 001D:027C.
R58 saw the correct clock vector during redirector setup and an
incorrect segment later. R59 1777708462 observed the segment change
to 001Dh with the original offset still present. Three corrections
by second 35, then Explorer and both file receipts. The last observed
disk caller was 0070:0522, not necessarily the writer. The narrow
guard is a diagnostic workaround. Find the writer before treating
the clock issue as closed. The first-tick wait is also experimental.

### Frozen experimental build R60-R62

Three independent launcher jobs reused the same writable private disk
and unchanged COM. No explicit BUFFERS in CONFIG.SYS. Each 35-second
snapshot reports 20 buffers, reference and CDS D7248h, VM slot B9Ch
set to 1 and clock vector D687:067B. Each read KRNL386 and Explorer,
returned local=0 and host=0, and both physical long files contained
DBT45. The 45-second frames all show Explorer with a Welcome application
error. The observer terminated each job at its deadline. These are boot
and file probes only, not error-free desktop, shutdown, child VM or
other Windows version acceptance.

| Run | Observer | Result |
| --- | --- | --- |
| R60 | 1729361576 | desktop and files, Welcome error |
| R61 | 1727141143 | desktop and files, Welcome error |
| R62 | 1087603339 | desktop and files, Welcome error |

SHA256 of the private binaries:

~~~text
3947f89e0f609cfd262ce1e9f50df8758746e470e0b6c110282502cb3dc66963  VDMBOOT.COM
27fb3986fbbd92869fafe1c1f5ce00b232b7f23c932baf9e35489e0c7e78a1aa  VDMFAT.DLL
549b932003bee2dc9411a9b679ff480efdb25830b02895a73daf306847055182  INSIGNIA.386
05177898d135969e78c5d82436889ce458c2e33ddae64e4676113d654b4ad5a7  MLTITASK.386
1248885d91ecfa31944edf908202128dd18e9d3dda83ba3b225b524260ea7d76  W9XLFN.386
~~~

Delta from the private R27 loader and unchanged R56 redirector.
Use the DBT45 source listings as context.

~~~diff
--- a/vdmboot.asm
+++ b/vdmboot.asm
@@ -296,4 +296,6 @@
 mov dx,pdb
 mov cx,err
+mov word [wow+8],netcds
+mov [wow+10],cs
 mov si,wow
 db 0c4h,0c4h,50h,1bh
@@ -384,4 +386,7 @@
 mov dx,80h
 sti
+.firstirq:
+cmp dword [46ch],0
+je .firstirq
 jmp 70h:200h
 clock:
@@ -491,4 +496,15 @@
 iret
 disk:
+; Experimental guard only for the observed damaged clock vector.
+push ds
+push word 0
+pop ds
+cmp word [68h],clock
+jne .clock_ok
+cmp word [6ah],1dh
+jne .clock_ok
+mov [6ah],cs
+.clock_ok:
+pop ds
 cmp dl,80h
 jne .miss
@@ -646,4 +662,6 @@
 pdb dw 0
 err times 64 db 0
+ntlink dw wow
+netcds times 71 db 0
 wow times 32 db 0
 dw dummy,0
@@ -797,4 +815,46 @@
 prev21 dd 0
 launcher43 db '{boot}\VDMBOOT.COM',0
+ntprev dd 0
+nt52:
+pushf
+cmp ah,52h
+jne .exec
+push bp
+mov bp,sp
+push ds
+push bx
+lds bx,[bp+4]
+cmp dword [bx],6a5f8b26h
+jne .native
+cmp dword [bx+4],0b70f6626h
+jne .native
+cmp word [bx+8],0a57h
+jne .native
+xor bx,bx
+mov ds,bx
+cmp word [84h],nt52
+jne .keep
+push cs
+pop bx
+cmp [86h],bx
+jne .keep
+push dword [cs:ntprev]
+pop dword [84h]
+.keep:
+push cs
+pop es
+pop bx
+mov bx,ntlink-6ah
+pop ds
+pop bp
+popf
+iret
+.native:
+pop bx
+pop ds
+pop bp
+.exec:
+popf
+jmp far [cs:ntprev]
 exec43:
 cmp ax,4b00h
@@ -928,5 +988,5 @@
 saved_stack dd 0
 last:
-%if last-$$ > 1800h
+%if last-$$ > 1900h
 %error UMB
 %endif
--- a/drives.inc
+++ b/drives.inc
@@ -50,4 +50,11 @@
 cmp ax,0ffffh
 jne .bad
+pushf
+cli
+mov eax,[84h]
+mov [cs:ntprev],eax
+mov word [84h],nt52
+mov [86h],cs
+popf
 .ok:
 clc
~~~

## DBT46 R63-R74 - real-mode list ownership and Win98 clock corruption

R65 (1532697851) observed the first write to guest physical 006Ah in
hit65.bin. Win98 RTM HSFLOP.PDR at file offset 490Bh matches the surrounding
instructions at C187569Bh, including the null request load and status
store. The short store alone also occurs in another driver. ESI=C14CE860h,
EDI=[ESI+58h]=0 pages for the controller without drives. At C1875658h
the zero branch skips allocation to C1875696h. EAX=[ESI+28h]=0, so
`mov word [eax+6Ah],001Dh` overwrites the segment of vector 1Ah.
R69 (1241392306) tracked the IOS flag enabling that path to the PAGESWAP
startup sequence. Do not suppress paging or rewrite the clock on tick.

The virtual hardware reported no floppy drives (CMOS 10h=00h, 14h=02h).
The copied installation still enumerated a standard floppy controller.
R70 offline hive repacking reached Registry Checker. R71 DOS import did
not establish a disabled profile and the segment was again 001Dh.
R72 used the saved pre-R70 private hive, changing only bit 0 of the
four-byte binary ConfigFlags at Enum\\ROOT\\*PNP0700\\0000 from 0 to 1.
Resolve the value by key in the actual hive. Never reuse the observed
offset in another hive. This is device configuration for the private
installation, not an automatic migration. HSFLOP.PDR remains on disk,
SHA256 19eb2a5fab46533eaa5031c2a07abe62499b4b2f21bcc924644aa1edcce79b02.

R67 (1295288652) observed DOS list 00C9:0026, an open INSIGNIA386 SFT
entry and real init DS=ES=return CS=2BDDh. R73 uses registration 3701h
from W9XLFN to arm the private list query. DOS-only setup uses 3702h.
Only AH=52h with the real-mode segment convention and an open INSIGNIA.386
gets the NT link and NetCDS. Restore the predecessor when still at the
head. Other requests chain to DOS. No instruction, fixed CS, clock
repair or driver edit. This is a scoped heuristic, not proof of caller
identity. It assumes the Win9x 59-byte SFT format, normal filename,
load order and an open file during real init. Renaming, missing driver
and other loaders remain unverified.

R73 (1804565087) and R74 (1435301905) reused one 6407-byte COM,
SHA256 8644e1db351edd05822ab82f32a64d678c7c6109356e964b29b25f43f7c35fd6.
The private config omits BUFFERS. Both loaded INSIGNIA and MLTITASK,
opened WIN386.SWP, skipped HSFLOP.PDR, reached Explorer, returned
local=0 and host=0 with DBT45 in both long-name files. At 35 s each
had 20 buffers, NIDDB reference and CDS D7237h, slot B9Ch active 1,
INT 21h 07DF:0445 and INT 1Ah D687:067B. Timed observations end by
job cleanup. No shutdown or child VM claim. Welcome still faults.
No source installation, NTDOS, worker or shipped driver changes.

### R73 experiment delta against R62

Context uses {boot} for the guest C drive prefix.

~~~diff
--- r62/vdmboot.asm
+++ r73/vdmboot.asm
@@ -204,5 +204,5 @@
 pop bx
 pop es
-mov ax,3701h
+mov ax,3702h
 int 60h
 push cs
@@ -496,15 +496,4 @@
 iret
 disk:
-; Experimental guard only for the observed damaged clock vector.
-push ds
-push word 0
-pop ds
-cmp word [68h],clock
-jne .clock_ok
-cmp word [6ah],1dh
-jne .clock_ok
-mov [6ah],cs
-.clock_ok:
-pop ds
 cmp dl,80h
 jne .miss
@@ -644,6 +633,8 @@
 iret
 .other:
+cmp ax,3702h
+je install
 cmp ax,3701h
-je install
+je start_ntview
 cmp ax,3700h
 jne empty
@@ -815,5 +806,8 @@
 prev21 dd 0
 launcher43 db '{boot}\VDMBOOT.COM',0
+sft dd 0
 ntprev dd 0
+; Only the real-mode loader query with the NT consumer open needs a private list.
+; Win9x DOS SFT blocks: link, count, then 59-byte entries with FCB names at +20h.
 nt52:
 pushf
@@ -824,11 +818,40 @@
 push ds
 push bx
-lds bx,[bp+4]
-cmp dword [bx],6a5f8b26h
+push cx
+mov bx,ds
+cmp bx,[bp+6]
 jne .native
-cmp dword [bx+4],0b70f6626h
+mov bx,es
+cmp bx,[bp+6]
 jne .native
-cmp word [bx+8],0a57h
-jne .native
+lds bx,[cs:sft]
+.table:
+mov cx,[bx+4]
+push bx
+add bx,6
+.entry:
+jcxz .more
+cmp word [bx],0
+je .skip
+cmp dword [bx+20h],'INSI'
+jne .skip
+cmp dword [bx+24h],'GNIA'
+jne .skip
+cmp word [bx+28h],'38'
+jne .skip
+cmp byte [bx+2ah],'6'
+je .found
+.skip:
+add bx,59
+loop .entry
+.more:
+pop bx
+cmp word [bx],0ffffh
+je .native
+lds bx,[bx]
+jmp .table
+.found:
+pop bx
+pop cx
 xor bx,bx
 mov ds,bx
@@ -841,4 +864,5 @@
 push dword [cs:ntprev]
 pop dword [84h]
+mov dword [cs:ntprev],0
 .keep:
 push cs
@@ -851,4 +875,5 @@
 iret
 .native:
+pop cx
 pop bx
 pop ds
@@ -988,5 +1013,5 @@
 saved_stack dd 0
 last:
-%if last-$$ > 1900h
+%if last-$$ > 1a00h
 %error UMB
 %endif
--- r62/drives.inc
+++ r73/drives.inc
@@ -3,5 +3,31 @@
 cds dd 0
 old2f dd 0
+; 3701h is the enhanced-mode redirector registration. 3702h only installs DOS services.
+start_ntview:
+mov eax,[es:bx+4]
+mov [cs:sft],eax
+call setup
+jc .done
+cmp word [cs:ntprev+2],0
+jne .ok
+push ds
+xor ax,ax
+mov ds,ax
+pushf
+cli
+mov eax,[84h]
+mov [cs:ntprev],eax
+mov word [84h],nt52
+mov [86h],cs
+popf
+pop ds
+.ok:
+clc
+.done:
+retf 2
 install:
+call setup
+retf 2
+setup:
 cmp word [cs:old2f+2],0
 jne .ok
@@ -50,17 +76,10 @@
 cmp ax,0ffffh
 jne .bad
-pushf
-cli
-mov eax,[84h]
-mov [cs:ntprev],eax
-mov word [84h],nt52
-mov [86h],cs
-popf
 .ok:
 clc
-retf 2
+ret
 .bad:
 stc
-retf 2
+ret
 mux:
 cmp ah,11h
~~~

## DBT46 R75-R77 - Windows 98 Welcome, concurrent VMs and shutdown

R75 (1684528218) retained the R73 COM, isolated device settings and paging.
Place released W9XTIMER.DLL alongside VDMFAT.DLL in the working directory
and W9XTIMER.386 in the guest root ahead of W9XLFN, INSIGNIA and MLTITASK
in SYSTEM.INI. SHA256 values in that order are
51593d1095fac2debecca22e2137606003a1d29d037eb04464c5de07b325e7d0
and 15d50a0a4d168c7b5e81bc382b8a406da06ccb074d9d29f9dcce38d5280654c1.
The 45-second capture shows Chinese Welcome without key input.

R76 (1477984270) added VDMBOOT /mouse in AUTOEXEC and reused the
[DBT45 paired batch and AMD64 tests](directory-dos-boot-dbt45b.md)
under DBT46. Timer phase 4, 36790 calls, zero failures at sample.
COMMAND sessions returned VM IDs 0002 and 0003 and distinct VA and VB
directories on the same redirected drive after rendezvous. Subsequently
EXEC25 launched HOST64.EXE arg25. PID 14676 and nested launcher 22188
exited 37. COMMAND wrote PASS37. Welcome rendered. A long-name file
was flushed and read before shutdown.

R77 (1200567655) omitted /mouse and the child tasks. Timer phase 4,
42470 calls, zero failures at sample. Cold read verified five bytes DBT45.
Both probes requested ExitWindowsEx with EWX_SHUTDOWN inside Win98.
Both read LOGOW.SYS then LOGOS.SYS and displayed fatal exception 06
at 0000:00000022 (82 s and 56 s captures). Observer deadlines ended
the jobs. No normal shutdown or natural launcher exit. The fault does
not require these children. Its origin and any relation to timer teardown
remain unknown. Restored the ordinary probe. Original installations untouched.

## DBT46 R78-R85 - Win98 shutdown and A20 state ownership

R78 (1767577072) saved a V86 exception frame with CS:IP 0000:0022.
R79 (1852027662) captured the first fetch at 0000:0000, SP=0248h,
before the CPU interpreted IVT bytes as instructions. The earlier VMM
client frame had AX=5300h (APM installation check), CS:IP 020B:0240,
HIMEM's INT 15h entry. Its chain at 020B:001E pointed at 0070:0315
instead of 0070:03F6. The former is IO.SYS display code, not a handler.

R80 (1304121578) caught the first change to 020B:001E at 0254:097C
during REPORT.TXT path processing. IFSHLP.SYS file bytes 74 12 (JE)
had become 01 12 (ADD [BP+SI],DX). SS:BP+SI = 00C9:143D,
linear 20CDh, so the high byte of this unaligned word overlaps the
chain. At the first hit, DX=0FE4h and the word changed F600h to 05E4h.
Further operations changed the pointer again. R81 was already too late
at three seconds. R82 first caught disk staging. R83 delayed boot only
for observation, filtered for the adjacent CMP and observed the store
at linear 2EBCh from HIMEM 020B:0432, OUT 60h with AL=DDh. In the
owned x86 worker the writing PC was image RVA 1581F1h (check the exact
build map before reusing addresses). The DOS HIMEM A20 cell had outlived
its original owner. See [original registration](../../../src/mvdm-guest/dos/v86/dev/himem/himem2.asm),
[XMS binding](../../../src/mvdm-host/xms.486/xmsumb.c) and
[A20 transitions](../../../src/mvdm-host/xms.486/xmsa20.c).

R84 and R85 used the ordinary startup delay and no diagnostic watch.
Transfer the A20 notification byte to the resident segment before
reusing low memory via existing XMS_INITUMB (BOP 52h service 06h).
This also initializes UMB ownership and enables wrapping. The worker
resets its XMS list head without freeing earlier nodes. This experiment
is a one-way takeover in a dedicated worker, not a reusable XMS reset.
Revisit that lifetime before product integration. No DOS, VxD, guest
application, host or hardware setting change for this fix.

~~~diff
--- before/vdmboot.asm
+++ after/vdmboot.asm
@@ -269,2 +269,5 @@
 mov sp,4000h
+; Transfer the old HIMEM A20 notification byte before recycling DOS memory.
+mov bx,a20_state
+db 0c4h,0c4h,52h,06h
 xor ax,ax
@@ -1013,2 +1016,3 @@
 saved_stack dd 0
+a20_state db 0
 last:
~~~

6415 bytes, SHA256 8ec67856609aea77dcb0443b55eb5d359171a0012f1501564c185366e2130887.
R84 (1795934245) retained 74h and 0070:03F6 across all observations,
cold read passed, safe power-off screen at 73 s. R85 (1144061001)
also reached safe power-off at 68 s with two DOS VMs (2 and 3, distinct
directories), native HOST64 11024 and nested launcher 12052 both exiting
37 and PASS37 in the guest. These are successful Win98 guest shutdowns,
not automatic ATX power-off or natural run16 exit. Observers cleaned
the jobs at their deadlines.

## DBT47 R4-R6 - Me on DOS 8.0 with the transferred A20 byte

Keep the R84 sources but use DBT47's 32-head geometry (1F01h for
AH=08h and 31:32768 decimal for AH=15h), paired with the original
DBT47 1 GiB VDMFAT. Remove BUFFERS=80. Load W9XTIMER before W9XLFN,
INSIGNIA and MLTITASK. Keep the existing Me media and hive constraints
above. This is not a clean Me installation.

R4 (1334041585) reached the desktop and safe power-off with both DOS
VMs and C and O long-name writes. No AUTOEXEC marker, and the resident
EXEC predecessor remained zero in the snapshot. R5 (1166162744)
relocated the DOSONLY-gated EXEC registration from the /mouse frontend
to the same one-time service setup used by enhanced boot. No OS check.
This change is tested in DBT47 only. Do not attribute R85 to this build.
R5 reached the safe screen but the bare payload name still failed.
The R5 cold read returned 2 because staging had archived the input.

R6 (1406092004) preserved the R5 file. COMMAND recorded PATH after
changing to WINDOWS. It omitted the root containing HOST64. Use the
absolute guest path {boot}\HOST64.EXE arg25. The existing limited
probe classifier and execution log show requests 4 then 3, H25.OK
has the physical path and argument, RC25.TXT has PASS37. No claim
about arbitrary native applications. VM IDs 0002 and 0003 returned
their own VA and VB directories after the rendezvous. Timer phase 4,
5868 calls and zero failures at sample. Cold read and local and host
long-name readbacks returned 0. Safe power-off visible at 95 seconds.
No claim of automatic worker exit. Later state snapshots were unavailable,
so use application receipts, process exits and screen evidence.

6402 bytes, SHA256 5edcbab5914d8f63e9450b1b2607cf729e0e8f52ef88e9b8164618a0f145e0d0.

~~~diff
--- before/vdmboot.asm
+++ after/vdmboot.asm
@@ -178,21 +178,2 @@
 jne bad
-cmp byte [es:bx-5],0
-jne .noexec
-cmp word [es:prev21+2],0
-jne .noexec
-push es
-mov ax,3521h
-int 21h
-mov dx,es
-pop es
-mov [es:prev21],bx
-mov [es:prev21+2],dx
-push ds
-push es
-pop ds
-mov dx,exec43
-mov ax,2521h
-int 21h
-pop ds
-.noexec:
 mov ah,52h
--- before/drives.inc
+++ after/drives.inc
@@ -77,2 +77,15 @@
 jne .bad
+; Bind EXEC at the common DOS service registration, including enhanced boot
+; without an AUTOEXEC call. The outer DOSONLY policy stays authoritative.
+cmp byte [cs:dosonly],0
+jne .ok
+mov ax,3521h
+int 21h
+mov [cs:prev21],bx
+mov [cs:prev21+2],es
+push cs
+pop ds
+mov dx,exec43
+mov ax,2521h
+int 21h
 .ok:
~~~

## DBT48 cross-version EXEC and DOSONLY

Isolated runs only. Each pair lists observer IDs in order of outer
DOSONLY off and on. The restricted boot stages a private single-link
CONFIG.NT with DOSONLY. A guest COM reads the DB38 resident policy byte
via interrupt 60h vector lookup before either attempt. All boots reported
the expected bit. The ordinary attempt names HOST64.EXE by absolute
guest path. The second calls VDMBOOT /z with the same payload. Each
allowed success needs guest ERRORLEVEL exactly 37 and an AMD64 receipt.
Both restricted attempts must miss 37, with no host receipt, no observed
HOST64 process and no kind 3 launch request. Do not infer an exact DOS
error from the miss. Fast processes can escape process sampling. Use
both payload receipts and the launch log as positive evidence.

| DOS and Windows | Off | On | Ordinary and explicit when allowed |
| --- | --- | --- | --- |
| 3.30 and 1.01 | 1360815155 | 1709779910 | both 37 |
| 3.30 and 2.03 | 1670479231 | 1647417563 | both 37 |
| 6.22 and 3.0 /r | 1086352425 | 1396875880 | both 37 |
| 6.22 and 3.1 /s | 1080250713 | 1794713274 | both 37 |
| 6.22 and 3.0 /3 | untested | 1061487908 | untested |
| 6.22 and 3.1 /3 | untested | 1819832033 | untested |
| 7.0 and 95 | 1031202170 | 1133346656 | both 37 |
| 7.1 and 98 without early setup | 1033048631 | 1831939132 | ordinary missed, explicit 37 |
| 7.1 and 98 with early setup | 1838434358 | 1656328395 | both 37 |
| 8.0 and Me | 1479747628 | 1710043181 | both 37 |

DBT38 and DBT40 layouts use separate early builds with the R6 EXEC
handler and policy check at service setup via /mouse. They keep the
early DOS launch backend. These are single registration tests. DOS
executes both attempts before Windows. The before and after VER output
matches, MS-DOS Executive or Program Manager appeared, keyboard exit
returned to DOS, the post-Windows marker persisted and run16 exited 0.
The 2.03 fixture contained a pre-existing AFTER.TXT. Setup rejected it
before launch and the test used a fresh POST48.TXT. No PEHOOK16 or
in-Windows host launch assertion is implied for these early versions.

95 and Me use R6 unchanged. 98 uses its 16-head geometry. In each
Win9x case the Windows probe checked long-name file contents on the
local and redirected volumes and invoked COMMAND to perform the two
attempts. A fresh COMMAND /C VER matched the earlier VER. The batch
finished, both file receipts persisted and the safe power-off screen
appeared after ExitWindowsEx. The observer stops the powered-off
session on its deadline. This is not automatic worker exit.

98 without early setup loaded the payload but logged only the explicit
kind 3 request. With the same binary and VDMBOOT /mouse added to
AUTOEXEC before Windows, kind 4 classification and kind 3 execution
were visible for the ordinary attempt as well. Both restricted cases
blocked both paths. Retain early registration for this 98 installation.
The precise reason late registration alone misses the ordinary call
remains open. No version branch, host change or original installation
edit. This is a targeted probe, not broad PE classification coverage.

## D49 boot-only Me probe

This supersedes DBT48 for direct launch on Me only. The first experiment
directory exceeded 8.3 and NTDOS could not execute the loader. Short
directory run 1150857567 used the isolated Me tree with no VDMBOOT.COM
anywhere in the guest volume. The boot executable no longer dispatches
guest switches or chains to a second COM. COMMAND changed to the boot
root and ran `HOST64.EXE normal` by name. Requests 4 and 3 reached the
test classifier and path resolver. The resident EXEC handler passed
the environment and command to the existing multitask service. The
AMD64 process received normal and exited 37. Guest ERRORLEVEL matched
37 and a fresh COMMAND returned the same VER. Both file checks returned
zero. The 104 second image shows safe power-off. Observer timeout ended
the session.

VDMBOOT SHA256 03f327e353e7115a663eda661c9cc958f9ab7a9bf8d2e84c94057adaaca20fb6.
The experiment uses one pending PSP and status for AH=4Dh. It does
not prove concurrent VM isolation or full DOS EXEC semantics. The
classifier remains limited to the fixture. Recheck DOSONLY, earlier
versions and argument rejection with the final implementation. Treat
the command tail as a directory only, never as a command line.

## DBT50 through DBT55 directory-only multitask probe

The old /z, /mouse and /end tests are historical. No guest volume in
this matrix contained VDMBOOT.COM. The launcher passed only the boot
directory. All runs used private copies, original COMMAND, no INI drive
map, no host or NTDOS changes. Keep the DOS and Windows versions paired
as below. The two policy runs per row have identical loader hashes.
These are separate prototypes, not a common production binary.

| Target | Allowed ID | Restricted ID | A / B VM IDs when allowed | Loader SHA256 prefix |
| --- | --- | --- | --- | --- |
| 6.22, 3.0 /3 | 1791438839 | 1261290979 | 2 / 3 | eb0a9d77a0af |
| 6.22, 3.1 /3 | 1007446417 | 1343653326 | 3 / 2 | eb0a9d77a0af |
| 7.0, 95 | 1744904258 | 1475384620 | 2 / 3 | 8c4ea2f16788 |
| 7.1, 98 | 1809299747 | 1453557496 | 2 / 3 | 180b5256d06a |
| 8.0, Me | 1383431991 | 1179372152 | 2 / 3 | f2539c656644 |

The 3.x WIN.INI load list starts two PIFs. On 9x a Windows test
application starts two COMMAND batches. Both use INT 2Fh 1683h for VM
identity and check the MLTITASK API signature. Both drivers remain in
SYSTEM.INI. The 98 load log explicitly records INSIGNIA and MLTITASK.
The Me stage copied the original configuration and its temporary WINDOWS
tree was reclaimed after the run. Check that configuration at the input.

Each DOS probe uses 4B00h to execute HOST64.EXE with argument A or B,
writes its own completion marker, waits for the other marker and only
then requests 4Dh. All allowed pairs met the barrier with no timeout and
returned 37 and 73 respectively. A second launch by bare filename from
the original shell checked exact ERRORLEVEL. Both host receipts contain
two matching command lines per VM. An earlier 3.x pair shared a host
receipt staging path and was discarded. Use separate paths or serialize.

In restricted runs both VMs reported policy 1, neither host process
appeared, no host receipt or launch request existed, neither shell saw
its host result and both ran VER. VM A reached the 20 second marker wait
limit on 98 and Me under restriction. Do not count those waits as proof
of overlapping completions. No host result was expected in those runs.

3.x returned from Program Manager through Exit Windows. DOS wrote QUIT50
after WIN returned. A test-only COM then flushed DOS and called the
resident export/stop interrupt. Both saved the volume and run16 returned
zero. On 9x the Windows application read back local and redirected long
names, observed both batches finish and requested EWX_SHUTDOWN. Each
reached safe power-off. Observer deadline ended the powered-off VM,
not an automatic worker exit.

### Scope of the experimental changes

D49's one pending result is replaced by a bounded table keyed by Windows
VM number and DOS PSP. The BOP runs with a caller-local command tail.
Do not retain the first stack draft for 3.0. Its early 144-byte reservation
corrupted a native WIN386.EXE path. The revised draft classifies first,
then copies the confirmed command. An intermediate two-byte argument
offset error produced 87 and was corrected. Me tested the earlier stack
layout. The fixture classifier still accepts only the test executable.
Sixteen entries, stale unclaimed results, VM ID reuse, aborted VMs and
nested same-VM calls need lifecycle review before production.

Late 3701 registration alone missed ordinary launches on 95 and 98.
The temporary DOS initialization vector on 95 was 8ED8:41E7 and the
new VM used 0E8A:04A0. The 95 experiment arms a one-time setup on a
DOS shell PSP observation before EXEC. On 98 the real-mode 2Eh vector
was 07D1:0000 before the child shell PSP was visible. The successful
98 probe also accepted a populated conventional segment with zero offset,
without adding WIN.COM to AUTOEXEC. That offset is an observation, not
a general DOS readiness guarantee. The 3.x prototype uses an earlier
one-shot setup. Me retains enhanced registration. Replace experimental
BIOS video-triggered readiness with a validated common lifecycle boundary
before shipping. No boot switch was restored.

### Experimental source anchors

Private DBT50 cases 300e, 301e, 310c, 311e, 470 and 471, DBT53 450f and 451f, and DBT54 460i and 461i retain case-specific assemblies. DBT50 check.py reads the receipts. These snippets preserve the later handler, 98 setup and barrier probe for review, not a production import.

EXEC

~~~asm
; DBT50, experiment slots, one pending status per VM and PSP
keys50 times 16 dd 0
codes50 times 16 db 0
lookup50:
mov ah,51h
int 21h
push bx
mov ax,1683h
int 2fh
movzx eax,bx
shl eax,16
pop ax
mov esi,16
mov di,16
.scan:
dec si
cmp [cs:keys50+esi*4],eax
je .found
cmp dword [cs:keys50+esi*4],0
jne .more
mov di,si
.more:
test si,si
jnz .scan
mov si,di
stc
ret
.found:
clc
ret
exec43:
cmp ah,4dh
je .read
cmp ax,4b00h
je .check
.pass:
jmp far [cs:prev21]
.read:
pushad
xor esi,esi
call lookup50
jc .unhandled
mov al,[cs:codes50+si]
mov dword [cs:keys50+esi*4],0
mov bp,sp
xor ah,ah
mov [bp+28],ax
popad
clc
retf 2
.unhandled:
popad
jmp .pass
.check:
pushf
pushad
push ds
push es
cld
mov bp,sp
cli
push cs
pop es
mov di,root
mov si,dx
mov cx,116
.copy:
lodsb
stosb
test al,al
jz .classify
loop .copy
jmp .reject
.classify:
mov ax,root+6
cmp di,ax
jb .reject
mov eax,[es:di-5]
or eax,20202000h
cmp eax,'.exe'
jne .reject
mov bx,[bp+20]
mov ds,[bp]
lds si,[bx+2]
dec di
xor cx,cx
lodsb
mov cl,al
mov ax,di
add ax,cx
cmp ax,root+128
jae .reject
rep movsb
mov byte [es:di],0
push cs
pop ds
mov si,req
mov word [si],3
mov word [si+14],1
mov ax,[cs:handle]
db 0c4h,0c4h,58h,2
cmp word [si+14],0
jne .reject
sub sp,128
mov di,sp
push ss
pop es
mov si,root
mov cx,64
rep movsw
sti
xor esi,esi
call lookup50
cmp si,16
jae .fail
mov [cs:keys50+esi*4],eax
push si
mov es,ax
push word [es:2ch]
mov ax,1684h
mov bx,7f80h
xor di,di
mov es,di
int 2fh
mov [cs:api43],di
mov [cs:api43+2],es
mov ax,es
or ax,di
jz .badapi
xor ax,ax
call far [cs:api43]
cmp eax,4e544d56h
jne .badapi
mov ax,9
call far [cs:api43]
jc .badapi
pop es
push ss
pop ds
mov si,sp
add si,2
push dword -1
push dword -1
push dword -1
mov bp,sp
mov ax,2
db 0c4h,0c4h,54h,8
lea sp,[bp+12]
pop si
jc .cancel
mov [cs:codes50+si],al
add sp,128
pop es
pop ds
popad
popf
clc
retf 2
.badapi:
pop es
pop si
.cancel:
movzx esi,si
mov dword [cs:keys50+esi*4],0
.fail:
add sp,128
pop es
pop ds
popad
popf
mov ax,5
stc
retf 2
.reject:
pop es
pop ds
popad
popf
jmp .pass
~~~

98 setup

~~~asm
old50 dd 0
arm50:
pushf
push ds
push ax
xor ax,ax
mov ds,ax
mov ax,[2eh*4+2]
test ax,ax
jz .done
cmp ax,0c000h
jae .done
cmp word [2eh*4],0
je .bound
mov ds,ax
cmp word [0],20cdh
push word 0
pop ds
jne .done
.bound:
mov ax,[86h]
cmp ax,0ffffh
je .high
cmp ax,0c000h
jae .done
.high:
test ax,ax
jz .done
cmp word [cs:old50+2],0
jne .done
cli
mov [cs:old50+2],ax
mov ax,[84h]
mov [cs:old50],ax
mov word [84h],init50
mov [86h],cs
.done:
pop ax
pop ds
popf
ret
init50:
cmp ax,4b00h
je .activate
jmp far [cs:old50]
.activate:
pushf
pushad
push ds
push es
push word 0
pop ds
cli
mov eax,[cs:old50]
mov [84h],eax

sti
mov ah,52h
int 21h
push es
push bx
mov ax,5d06h
int 21h
pop bx
pop es

mov ax,3702h
int 60h
pop es
pop ds
popad
popf
jmp far [cs:old50]
~~~

A probe

~~~asm
bits 16
org 100h
mov sp,stk
mov bx,(stk-$$+10fh)/16
mov ah,4ah
int 21h
jc fail
mov ax,1683h
xor bx,bx
int 2fh
mov [vm],bx
mov ax,1684h
mov bx,7f80h
xor di,di
mov es,di
int 2fh
mov [api],di
mov [api+2],es
mov ax,es
or ax,di
jz .noapi
xor ax,ax
call far [api]
mov [magic],eax
.noapi:
push cs
pop es
mov [param+4],ds
mov [param+8],ds
mov [param+12],ds
mov dx,path
mov bx,param
mov ax,4b00h
int 21h
push cs
pop ds
setc [err]
mov [status],ax
mov dx,first
call save
mov ah,0
int 1ah
mov [tick],dx
.wait:
mov dx,other
mov ax,4300h
int 21h
jnc .get
mov ax,1680h
int 2fh
xor ah,ah
int 1ah
sub dx,[tick]
cmp dx,360
jb .wait
mov byte [timeout],1
.get:
mov ah,4dh
int 21h
mov [rc],ax
mov dx,final
call save
mov ax,4c00h
int 21h
save:
xor cx,cx
mov ah,3ch
int 21h
jc fail
mov bx,ax
mov dx,vm
mov cx,ends-vm
mov ah,40h
int 21h
mov ah,3eh
int 21h
ret
fail:
mov ax,4c05h
int 21h
api dd 0
tick dw 0
vm dw 0
magic dd 0
err db 0
status dw 0
timeout db 0
rc dw -1
ends:
param dw 0,tail,0,5ch,0,6ch,0
tail db 2,' A',13
path db 'C',58,'\HOST64.EXE',0
first db 'C',58,'\A50.RDY',0
other db 'C',58,'\B50.RDY',0
final db 'C',58,'\A50.OUT',0
times 1536 db 0
stk:
~~~
