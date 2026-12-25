# Directory boot for NEC MS-DOS 3.30 and MS-DOS 6.22

Build with `tools\build-addon.cmd vdmboot`. Place VDMBOOT.COM and the
x86 VDMFAT.DLL together outside a disposable writable DOS directory.
Use the standard run16 launcher. The pair ships as
addons, separate from the host system directory.

Supply original IO.SYS, MSDOS.SYS and COMMAND.COM in the directory.
Use a plain local absolute DOS path with short names, no spaces or
quotes. Use CONFIG.SYS with LASTDRIVE=Z for host drive access. Start
from the folder containing the pair. From an existing CMD session,
use START without /B to give run16 its own console.

~~~bat
start "" /wait run16.exe VDMBOOT.COM O:\DOS622
~~~

The directory becomes guest C. Changes can write through to real files.
Do not use a host volume root, an installed system, links or valuable
data. Keep all other writers away, including access through other
drive letters. Other host drives can remain writable through DEM.
The DOS environment provides no security isolation.

Only a dedicated top-level launch can replace the DOS kernel. A shared
or nested DOS invocation returns 32. Missing arguments return 7, mount
failure or contention 18, unavailable upper memory 33, and a failed boot
or synchronization after takeover 34. A clean exit requires DOS to flush
its buffers and request BIOS APM power-off (INT 15h AX=5307h BX=1 CX=3).
EXIT cannot restore the overwritten DOS. Reboot, interactive shutdown,
other DOS versions and Windows installation remain outside this release.

See the [real guest test](../../../test/integration/vdmboot/README.md).
