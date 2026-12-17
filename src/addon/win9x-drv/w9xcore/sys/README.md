# Win95 compatibility guest driver

`w9xcore.asm` is the independently authored real-mode DOS character driver
used by this project's Win95 launch profile. It is an add-on, not an OpenNT
mirror or host link input. It retains the installed driver formerly built
under the separate Win95 research directory. There is no dependency on that
directory to compile it.

The owner requested this location and the optional boot-logo feature on
2026-10-25. This is separate from the active WOW32 packet. Do not modify the
host components or original NTIO/NTDOS to build/use it.
Original VMM32 runs with the separate IOSCMP95, PDBCMP95 and RMMCMP95
external adapters. This driver is not a complete DOS 7 implementation.

## Extended memory

COMPAT95 joins the standard XMS chain at initialization. It checks the
five-byte HIMEM entry (EB 03 90 90 90) before installing any vectors.
An unsupported entry fails initialization without modifying the provider.
INT 2Fh/4310h stays with the existing provider. A caller that cached the
entry before installation and a new caller both reach the same resident
extension. Windows can take over its five-byte tail for virtual machines,
including local A20 operations. Original HIMEM calls resume immediately
after its prefix to avoid recursion.

The loader can still use 88h and 89h after the Windows startup broadcast.
Unsupported requests use 08h and 09h with the original allocator and handle
lifetime. Free-space queries preserve largest-free / total-free order.
The highest address comes from XP XMS_EXTMEM even with no free blocks.
The driver does not advertise XMS 3.0.

An unchanged INT 2Fh/4B29h response indicates no preloaded registry
cache under NTDOS. Return zero so the loader opens SYSTEM.DAT normally.
Keep a predecessor's explicit response or changed cache pointer intact.

## DOS version selection

Before WININIT runs, discardable initialization reads the Windows version
from the W3 or W4 header of SYSTEM\VMM32.VXD under /ROOT. Versions 4.00,
4.10 and 4.90 select DOS 7.00, 7.10 and 8.00 respectively for the three
bootstrap executables. Missing or invalid headers retain the 7.10 default.
CONAGENT.EXE starts at 7.00. INT 2Fh/1605h supplies the running Windows
version in DI for subsequent agents. INT 2Fh/1606h restores the default.
No installed executable is patched.

## Build

Requires NASM with 386 real-mode instruction support (verified producer:
NASM 3.01). No MASM, Microsoft DDK, original kernel build or external source
generator is needed. From the repository root:

```cmd
tools\build-addon.cmd w9xcore-sys
```

Launch builds/tests in an owned background process under the repository's
execution rules. The canonical target uses `build/.ninja/addon/w9xcore-sys`, writes
`w9xcore.sys`, its listing, `build.sha256` and `build.inputs.json` receipts.
The equivalent assembler command, from this source directory, is:

```text
nasm -f bin -I ./ w9xcore.asm -o <build-output>/w9xcore.sys -l <build-output>/compat95.lst
```

`tools\build-addon.cmd w9xcore-sys-control` defines `COMPAT95_NO_LOGO=1`.
Both profiles contain the same real-mode services; only artwork is optional.
Build receipts enumerate every assembly source, including the resident JFT manager.

## Resident JFT storage

`jft.asm` owns a 4KiB coalescing pool in guest resident memory, its allocation
generations and PSP table updates. It does not allocate host memory or replace
SFT references. Before an LFN open it reserves two free JFT slots for the
observed open/duplicate path. Original DOS allocation is tried first; only
error8 falls back to the resident pool. Unknown storage layouts are rejected.

On an LFN open, COMPAT95 reads the current NTDOS system file table chain
from the AH=52h list of lists after checking JFT capacity. Guest reads
cover each page of the six-byte headers and packed 33-byte entries before
VDDAllocateDosHandle translates them. This gives the guest pager a chance
to resolve absent pages. It neither pins pages nor changes SFT entries.
The one-byte JFT index bounds traversal to 255 entries. A malformed count
or segment overflow returns DOS error 4 before allocation.

Managed AH67 requests use this same allocator. jft_identify checks the
embedded and resident tables. jft_check_dos verifies foreign DOS storage
before jft_resize can grow it. Shrink examines the entire discarded range
before updating the table length. See the [resize review](../../../../../docs/etc/evidence/t498-s3-jft.md).
A verified PSP-owned DOS MCB
can migrate after its entries are copied; original AH49 releases that block.
Release failure rolls back the new allocation without changing the PSP.
Shrinking rejects live truncated entries and can restore the embedded20-entry
table. Pool exhaustion is a real allocation failure, not a fixed handle limit.

The matching LFNCMP95 VxD requests INT2F E7A5/BX4C46/CX3 (private ABI version1)
for the interrupt-style callback and complete mutable instance region.
AX0 captures the current PSP/table/generation token; AX1 retires a captured
token only after the original process-exit path and empty-table verification;
AX2/3 enable/disable automatic growth; AX4 resizes the current PSP table.
Windows exit broadcast1606 disables new automatic growth without invalidating
resident tables. DOSX exit notifications are passed through unchanged.

This implementation targets the qualified Windows LFN/Win32 path. It is not
a general replacement for DOS or Win16 process management. Published-addon
verification is recorded in the [JFT receipt](../../../../../docs/etc/evidence/t495-s5-jft.md);
complete Win98 Setup acceptance remains pending.

## Source ownership

One flat SYS is assembled through NASM includes; no new linker or module ABI.

| File | Responsibility |
| --- | --- |
| w9xcore.asm | DOS device entry, module composition and resident boundary |
| jft.asm | PSP table validation, resident pool and lifecycle callbacks |
| init.asm | Parse ROOT and LOGO, validate, commit hooks and return resident size |
| dispatch.asm | INT 2F diagnostics and service routing |
| startup.asm | Win95 startup and DOS7 callback descriptor |
| root.asm | Resident SYSTEM.DAT root and path state |
| keyboard.asm | BIOS INT 16 chain and VKD return hook |
| disk.asm | BIOS/A20 callback, raw-disk refusal, vector exchange and INT 19h chaining |
| ios.asm | Resident device-header forwarders and atomic IOS slot commit |
| ios-init.asm | Discardable IOS preflight; no resident hook references it |
| rmd.asm | Deferred snapshot of real resident character-driver metadata |
| bootlogo.asm | Optional artwork, timer animation and display handoff |

W9XCORE.SYS is retired. COMPAT95 validates the exact supported NTDOS
LPT3/COM2 headers, device-chain reachability and absence of open SFT references
before relocating them. Their original strategy/interrupt handlers remain
the owners of device behavior. IOS uses 0070:00B4 and 0070:0106 for its two
far pointers in real and protected mode. 0070:00B0 stays untouched.

Before publishing those slots, validate XP NTIO's character dispatch ABI.
Rebind its cdev data pointer and resume the native dispatcher at the packet
load. CON input and PRN use a resident data segment for keyboard functions,
printer selection and retry counts. Other commands use native data without
the conflicting printdev store. Nested requests save the outer view on the
caller stack. The BIOS scan byte stays with the VM, including Ctrl+Break
received during a read. NTIO instructions and the global BIOS data segment
selector stay unchanged. Use the supplied CONFIG.NT order with DOS settings
complete before loading COMPAT95. Do not reconfigure MULTITRACK afterwards.

One interrupt-disabled commit publishes the relocated headers, vector slots
and hooks, with no failing DOS calls inside it. Failed preflight leaves the
device chain, slots and IVT untouched and returns DOS status 810C.
The disk callback, AH=13 exchange and reboot use these same slots directly;
there is no second vector copy, E7A4 provider query or inter-SYS reboot bridge.

For the launcher's close-on-exit PIF, startup.asm reports completion via
XP COMMAND BOP 54h/01h with a 16-bit CMDINFO.ReturnCode and no redirection.
APM 5307h for all devices off returns zero. Win95 requests a warm boot
by returning 43h from the first child after 1606h. The driver lets DOS
finish termination and WIN.COM's 0D43h disk flush before reporting 5242h.
Win98 and Me relay VMM CRIT_REBOOT_NOTIFY (18h) from W9XCORE.386 through
the system VM's nested INT 2Fh (AX=E79Dh, BX=95ABh). The earlier 17h
notification also occurs on shutdown and cannot identify restart.
E7A3/BX=4956 remains a diagnostic returning AX=4956, ES=resident segment,
DI=version/publication-count words, DX=LPT3 and BX=COM2 header offsets.
RMD is collected only at first query, after CONFIG loading and relocation.
W9XCORE.386 and W9XCORE.386 remain separate protected-mode adapters.

## Compatibility services

The shared profile registers WIN.COM, VMM32.VXD and WININIT.EXE
in NTDOS's original version table (DOSDATA:005D, the original
SETVER registration boundary). DOS retains executable matching and PSP
version assignment; COMPAT95 extends AX3306 only when the original AH30
result for the current process is 7.00, 7.10 or 8.00. COMMAND and unlisted applications
retain their native versions. No SETVER executable or separate version wrapper
is required. OEM/serial information, flags and other DOS services retain the
underlying result. The table and hook are published in the same atomic commit
as the existing vectors. An already registered table is rejected before any
mutation; do not load SETVER alongside this profile. This is not complete
DOS 7 API emulation.

The retained providers implement the installation's system-registry pathname,
BIOS/A20 callback, actual loaded-character-driver RMD description, keyboard
return bridge, driver-owned disk-vector exchange, file-only physical-disk
refusal and bounded TSR state. They preserve original NTDOS instructions;
the validated device-layout data adaptation is described above. Private diagnostic
queries E795/E797/E798/E799/E79A/E79B are preserved. Hardware disk boot,
arbitrary DOS 7 callers and full reboot/TSR history are not supplied.

The obsolete private RMM E79C provider has been removed with the offline
patching workflow. Original RMM uses the separate w9xcore.386 provider.
The existing E79C/95AB boot-logo diagnostic remains owned by bootlogo.asm.

## Optional startup artwork

The base configuration remains:

```text
device=O:\WINDOWS\PATCH\w9xcore.sys
```

The opt-in configuration is:

```text
device=O:\WINDOWS\PATCH\w9xcore.sys /LOGO=O:\WINDOWS\PATCH\LOGO.SYS
```

Use one unquoted DOS path without spaces, at most 127 bytes. No `win.cmd`,
PIF program, autoexec helper or production delay is added. With /LOGO enabled,
the driver draws at DOS EXEC (INT 21h AX=4B00h) for the absolute WIN.COM
path under the configured Windows directory (ASCII case insensitive). This
skips WININIT.EXE and unrelated WIN.COM paths. The legacy INT 2F AX=160E/BL=0
query shares the same one-shot draw, so systems that omit it still show
artwork and later queries cannot redraw it. If EXEC fails or returns before
display takeover, the driver restores the previous video mode.

The driver validates a complete
uncompressed 320x400, 8-bit BMP and V7 capability before setting mode 66h,
requires the declared and actual file lengths to contain the full palette and
pixel array, accepting the embedded Me bitmap unchanged and allowing Win98 tail padding,
and then displays the original pixels at the original 640x400 physical aspect
(each source pixel spans two horizontal pixels). V7 packed scanout uses the
already present video BIOS/memory implementation. No alternate renderer or
host presentation path is introduced.

The V7 extension register gate is enabled before bank writes. Original BIOS
text bookkeeping is saved/restored around the hardware image, so DOS and
WIN.COM retain the original startup mode. This is distinct from restoring
the hardware mode: the picture remains until Windows takes the display.
Private resident offsets are not an external ABI. Consumers use the original
IOS slots or the driver's diagnostic queries. The VKD return-hook instruction
signature is preserved.

DX=0 deliberately declines WIN.COM's native planar-checksum takeover; no
planar checksum or successful native-logo ownership is fabricated. The next
normal BIOS mode change retires this driver's active-logo state and hands
display ownership to Windows. BL=4/5 maintain the queried flag; other native
subfunctions retain the old provider chain. The supplied original artwork's
bottom strip animates by rotating DAC entries 236..255 left by one entry on
each even BIOS tick, matching the supplied IO.SYS. Pixels and the other 236
palette entries stay unchanged. NTIO's existing INT 1C callback drives it;
there is no PIT/PIC reprogramming, new IRQ handler or startup delay. The INT 2F
receiver permits interrupts while loading/showing the bitmap, as the original
animation does, and preserves its interrupt-return flags.

Video/tick hooks are installed only after image validation and mode/palette
setup. Before the next normal mode change, DAC writes stop and both vectors
are restored if still directly owned. A later provider's vector is never
overwritten; a retained chained callback is passive (diagnostic tick state 2,
compared with 0 for an unlinked callback and 1 while animating). The observed
Windows timer provider chains the callback before changing display mode;
stopping at the earlier AX=1605 broadcast would prevent any visible animation.
Missing/invalid/disabled
art installs neither hook. A read/mode error restores the previous mode.

Animation provenance is the owner's already extracted, read-only IO.SYS
identified below: file offsets `0xDD22..0xDD3C` read `biClrImportant` as the
palette boundary; `0x08E3..0x0978` select even BIOS ticks and rotate each next
DAC entry into its predecessor, wrapping the first to the last. For this
bitmap, the header's value is 236 and the ring contains 20 entries. The
project receiver uses that contract without embedding original machine code
or copying DOS boot/retrace-wait/self-modifying code. Other BMP animation
metadata variants are not claimed; they display statically.

The existing system must support the V7 640x400 packed mode. Supplying the
option is not permission to change the generic host or DOS core. E79C/95AB
returns ES:DI to six diagnostic words: query count, attempt count, completed
draw count, later BIOS-mode-change count, last error, record version 1.
Errors: 1 capability, 2 file/header, 3 pixel-read/mode failure.

## Obtain the image locally

Publish through `tools/publish-addons.cmd`. The publisher checks the driver
build receipt and all assembly input hashes before staging. A changed
image publishes as a candidate until runtime evidence qualifies it. The
add-on manifest is separate from the host release manifest.

Follow the [Win95 launch instructions](../../../../tools/win95-setup/README.md)
to apply the released driver to a recoverable Win95 copy with
`tools/win95-setup/INSTALL.CMD`. The installed `PATCH\WIN.CMD` uses the artwork
when `PATCH\LOGO.SYS` exists and launches without artwork when that file is
absent. The apply and unapply tools own installation and restoration.

`LOGO.SYS` contains Microsoft artwork and is deliberately absent from this
repository and independent add-on release. Use the owner's existing extracted
IO.SYS copy, never mount or write the original disk image. The extractor is
identity-bound to the supplied localized retail IO.SYS SHA-256
`325695A4B4022A6FB373263D41E51F8CA0947F449DBA61741EAFAABC8AD34673`:

```text
node test/integration/observation/extract-win95-logo.mjs --io-sys <existing-read-only-copy>/IO.SYS --output <fresh-local-output>/LOGO.SYS
```

It reads the DS-compressed bitmap, checks every block and exact BMP geometry,
and refuses existing outputs or unrecognized inputs. Expected output is
129078 bytes, SHA-256
`D955E60ED9BFF8056DC3829832DE7AB35CCD33752DB4481287B4B1CA9524C62F`.
The offline DS decoder retains its MIT attribution in the script header and
[DS-LICENSE.txt](DS-LICENSE.txt); it never enters the runtime binary.

## Verification

[verify-win95-bootlogo.mjs](../../../../../test/integration/verify-win95-bootlogo.mjs)
runs with Node and uses the existing owned Win95 copy, physical package stage and private desktop.
Provide the source installation and a fresh short path of equal length under
`O:\tmp`, plus a build-owned directory for evidence. The current launcher
generates the copied profile and retains its `/ROOT` option. The source
installation is read-only throughout the test.

Supply the sealed runtime, matching worker build directory (EXE and MAP),
matching native-layout JSON, released add-on build (SYS and NASM listing),
local BMP and native observer. The Node runner builds the read-only frame sampler.
Build the authored guest shell witness
with `tools\build-fixtures.cmd x86 win95-probes` and use
`build\.ninja\fixtures-x86\win95-bootlogo\DSP95.EXE` as `GuestObserver`.
The witness logs actual taskbar and Program Manager windows inside the guest
and requests a normal Windows shutdown after the observation interval.

The gate requires an actual host DIB exactly equal to the extracted image
after horizontal expansion, then a 640x480 populated desktop and guest
Shell_TrayWnd/Progman plus OBSERVE_COMPLETE. Guest GDI success alone is not
splash acceptance. Animation additionally requires at least two actual DAC
ring phases while the image pixels and non-ring palette remain unchanged,
followed by Windows-owned vectors, a disabled/unlinked callback, and a frozen
animation counter across at least
three desktop observations. Negative cases must not install either hook.
This uses no Computer Use or input injection. Passing
stages are removed through the existing cleanup owner; failing stages are
retained with their ownership marker for diagnosis. Physical input and
unbounded desktop lifetime require separate owner testing.

Interface references: [RBIL AX=160E](https://fd.lod.bz/rbil/interrup/dos_kernel/2f160e.html),
the supplied unchanged WIN.COM's actual 160E call sites, and the selected
original V7 BIOS mode table and `set_v7_bank_for_seq_chain4` contract in
`src/mvdm-host/softpc.new/base/video/video.c` and `base/inc/egaports.h`.

The initial static 2026-10-25 release passes all four LogoCase values (Enabled, Missing,
Invalid, Disabled). Enabled captures the exact original bitmap and then the
Explorer desktop; the other cases reach the desktop without a logo. Installed
static `w9xcore.sys` is 4554 bytes, SHA-256
`F918A0A068BF083049B84AEA5414454A741BDF943E9B083C375CEDEAA5B5359C`.
Retained results are in `O:/WINNT/logs/win95-compat-logo`; the previous installed
profile is in `O:/WINNT/builds/pre-compat95-logo-20261025`.

The animated 2026-10-25 release passes all four cases with the stronger gate:
three actual ring phases (11/12/14), unchanged logo pixels/non-ring colours,
Explorer desktop, and 51 post-handoff samples with the frame counter frozen.
Windows owns the vectors; its chained tick callback is passive (state 2).
The new `w9xcore.sys` is 4856 bytes, SHA-256
`BFD8E8D3AF62D4398BE414087B36E30EFF9798308387B5454C4B109ED4490D17`.
Results are in `O:/WINNT/logs/win95-compat-animation`; the replaced static
driver/profile is in `O:/WINNT/builds/pre-compat95-animation-20261025`.
