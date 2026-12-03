# Win95 compatibility guest driver

`compat95.asm` is the independently authored real-mode DOS character driver
used by this project's Win95 launch profile. It is an add-on, not an OpenNT
mirror or host link input. It retains the installed driver formerly built
under the separate Win95 research directory. There is no dependency on that
directory to compile it.

The owner requested this location and the optional boot-logo feature on
2026-10-25. This is separate from the active WOW32 packet. Do not modify the
host components or original NTIO/NTDOS to build/use it.
The already adapted installation's VMM32 consumer bindings remain necessary;
this driver is not a complete DOS 7 implementation.

## Build

Requires NASM with 386 real-mode instruction support (verified producer:
NASM 3.01). No MASM, Microsoft DDK, original kernel build or external source
generator is needed. From the repository root:

```cmd
tools\build-addon.cmd compat95
```

Launch builds/tests in an owned background process under the repository's
execution rules. The canonical target uses `build/.ninja/addon/compat95`, writes
`compat95.sys`, its listing, `build.sha256` and `build.inputs.json` receipts.
The equivalent assembler command, from this source directory, is:

```text
nasm -f bin -I ./ compat95.asm -o <build-output>/compat95.sys -l <build-output>/compat95.lst
```

`tools\build-addon.cmd compat95-control` defines `COMPAT95_NO_LOGO=1`.
The historical pre-RMM control was a 2435-byte binary: SHA-256
`EDA2454FD4A356D42FA2D6ABB432E0E3F4B944B436E4B823CC045C981E7C1156`.
That historical identity is source-migration evidence, not the current output
identity: the RMM provider is included in both current profiles.

## Compatibility services

The retained providers implement the installation's system-registry pathname,
BIOS/A20 callback, actual loaded-character-driver RMD description, keyboard
return bridge, driver-owned disk-vector exchange, file-only physical-disk
refusal and bounded TSR state. They query original NTDOS data rather than
patching its instructions or reserved data. Existing private diagnostic
queries E795/E797/E798/E799/E79A/E79B are preserved. Hardware disk boot,
arbitrary DOS 7 callers and full reboot/TSR history are not supplied.

Historical RMM-bound installations used private E79C in `rmm.inc`.
patch95 no longer prepares or restores those bindings; current win95-launch
uses rmmcmp95.386 with original RMM.PDR. The retained E79C provider remains
for that historical ABI. The returned immutable-layout view describes 26 drive-letter
slots with no eligible raw block devices, plus a terminal private DDT node.
It does not describe whether those letters exist as DOS file-level drives;
it is not a global AH=52 hook, shadow working directory, or sector-I/O success.
Original RMM initialization and per-drive rejection use their existing paths.
The NTDOS DPB list only populates drive/unit/link fields; its per-drive query
uses placeholder driver addresses. These cannot be exposed as callable DOS7
block drivers. Ordinary file access and original DOS data remain unchanged.

Historical source and extractor provenance is recorded in
[provenance.json](provenance.json). The current four assembly input hashes
are in `assets/release/addon-manifest.json`.
The original COM-provider composition has been flattened into this single
portable NASM source. Its private ABI comments and implementation remain;
the source includes no original Microsoft machine code.

## Optional startup artwork

The base configuration remains:

```text
device=O:\WINDOWS\PATCH\compat95.sys
```

The opt-in configuration is:

```text
device=O:\WINDOWS\PATCH\compat95.sys /LOGO=O:\WINDOWS\PATCH\LOGO.SYS
```

Use one unquoted DOS path without spaces, at most 127 bytes. No `win.cmd`,
PIF program, autoexec helper or production delay is added. The driver handles
WIN.COM's existing INT 2F AX=160E/BL=0 query. It validates a complete
uncompressed 320x400, 8-bit BMP and V7 capability before setting mode 66h,
then displays the original pixels at the original 640x400 physical aspect
(each source pixel spans two horizontal pixels). V7 packed scanout uses the
already present video BIOS/memory implementation. No alternate renderer or
host presentation path is introduced.

The V7 extension register gate is enabled before bank writes. Original BIOS
text bookkeeping is saved/restored around the hardware image, so DOS and
WIN.COM retain the original startup mode. This is distinct from restoring
the hardware mode: the picture remains until Windows takes the display.
New code/data is appended after the original resident prefix. The adapted
IOS consumer's existing data offsets must not shift; the prefix regression
permits only relocation of the branch to discardable INIT.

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
build receipt and all four assembly input hashes before staging. A changed
image publishes as a candidate until runtime evidence qualifies it. The
add-on manifest is separate from the host release manifest.

Follow the [Win95 launch instructions](../../../tools/win95-launch/README.md)
to apply the released driver to a recoverable Win95 copy with
`tools/win95-launch/APPLY.CMD`. The installed `PATCH\WIN.CMD` uses the artwork
when `PATCH\LOGO.SYS` exists and launches without artwork when that file is
absent. The apply and unapply tools own installation and restoration.

`LOGO.SYS` contains Microsoft artwork and is deliberately absent from this
repository and independent add-on release. Use the owner's existing extracted
IO.SYS copy, never mount or write the original disk image. The extractor is
identity-bound to the supplied localized retail IO.SYS SHA-256
`325695A4B4022A6FB373263D41E51F8CA0947F449DBA61741EAFAABC8AD34673`:

```text
python extract-logo.py --io-sys <existing-read-only-copy>/IO.SYS --output <fresh-local-output>/LOGO.SYS
```

It reads the DS-compressed bitmap, checks every block and exact BMP geometry,
and refuses existing outputs or unrecognized inputs. Expected output is
129078 bytes, SHA-256
`D955E60ED9BFF8056DC3829832DE7AB35CCD33752DB4481287B4B1CA9524C62F`.
The offline DS decoder's MIT attribution/license is in the Python header and
[DS-LICENSE.txt](DS-LICENSE.txt); it never enters the runtime binary.

## Verification

[verify-win95-bootlogo.ps1](../../../test/integration/verify-win95-bootlogo.ps1)
uses the existing owned Win95 copy, physical package stage and private desktop.
Provide the source installation and a fresh short path of equal length under
`O:\tmp`, plus a build-owned directory for evidence. The current launcher
generates the copied profile and retains its `/ROOT` option. The source
installation is read-only throughout the test.

Supply the sealed runtime, matching worker build directory (EXE and MAP),
matching native-layout JSON, released add-on build (SYS and NASM listing),
local BMP, native observer and Python. Build the authored guest shell witness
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
static `compat95.sys` is 4554 bytes, SHA-256
`F918A0A068BF083049B84AEA5414454A741BDF943E9B083C375CEDEAA5B5359C`.
Retained results are in `O:/WINNT/logs/win95-compat-logo`; the previous installed
profile is in `O:/WINNT/builds/pre-compat95-logo-20261025`.

The animated 2026-10-25 release passes all four cases with the stronger gate:
three actual ring phases (11/12/14), unchanged logo pixels/non-ring colours,
Explorer desktop, and 51 post-handoff samples with the frame counter frozen.
Windows owns the vectors; its chained tick callback is passive (state 2).
The new `compat95.sys` is 4856 bytes, SHA-256
`BFD8E8D3AF62D4398BE414087B36E30EFF9798308387B5454C4B109ED4490D17`.
Results are in `O:/WINNT/logs/win95-compat-animation`; the replaced static
driver/profile is in `O:/WINNT/builds/pre-compat95-animation-20261025`.
