# WHP experiment checkpoints

[P172–P181 dual worker and VDMBOOT validation](p181/README.md)

[P144-P149 dual-engine build, x64 projection audit and measurements](p149/README.md)

[P136-P143 pristine NXVM executor and VGA measurements](nxvm/README.md)

This independent branch records the CPU30 monitor prototype, the CPU40 interface trials,
and a single experimental x64 NTVDM with both CCPU40 and WHP. See [backend selection and
limitations](cpu40-dual/README.md), [P124 desktop and application results](windows/p124/README.md),
[the earlier 12/15 result](windows/p127/README.md) and the
[P133 Windows 9x matrix](windows/p133/README.md). P133 recorded **15 of 15**
on the supplied installed copies. The remaining limits include immediate
shutdown races and the incomplete historical 98 exit trace.
[P134](windows/p134/README.md) removes the test delays and records the
new runs separately, without attributing the absence of a failure to a CPU fix.

## Rebuild the current research binaries

See [recovery notes](recovery/README.md) for the history, inputs and limits.
Use a fresh checkout of `research/whp-monitor-x64` **inside its own empty
temporary parent** on a local drive. Use a short path without spaces, such
as `O:\tmp\whp-test\src`. Do not run this in a production installation.
Use Windows x64 with WHP enabled, VS 2022 Build Tools (x64 C/C++ with Windows
SDK), CMake 3.25+, Ninja, Python 3, Node.js and NASM on PATH.
Run in cmd.exe from the root of the checkout.

```cmd
research\whp\rebuild.cmd && python -B research\whp\check.py --probes
```

With no test.ini, the entry point creates an ignored local file from
`research/whp/test.ini.in`. Its short temporary root is the dedicated parent.
Existing operator settings take priority. The nested checkout uses `scratch`
for intermediates and `build/.ninja` for compiler graphs. Do not copy another
worktree's test.ini, generated graph, private disk or release package.
The entry point expects a clean experiment and refuses to overwrite old stages.

* `scratch/p124` contains the dual CPU40/WHP worker, Run16, W9XTIMER and six
  independently authored probes. Select `--cpu=whp` or `--cpu=ccpu40` at
  service creation. Use a new service ID for each engine. For optional tracing,
  set `NTVDM_WHP_TRACE` to a writable file in an existing private directory.
* `build/.ninja/addon-vdmfat-x64/VDMFAT.dll` and
  `scratch/p181/VDMBOOT.COM` are the current x64 VDD and project boot addon.
  The build checks the WHP machine, CPU batch and IDTR boundaries, debugger
  register writeback, compiled source selection, delay imports and synthetic
  622/330 volumes. The six probe hashes come from [P124](clean-build.tsv).
* `python -B research/whp/check.py` alone checks historical records without
  a build, guest installation or running guest. It includes known failures.
  A successful rebuild does not establish an interactive Windows boot or
  qualify this branch as a production package.

## Historical checkpoints

Older instructions below describe their own commit, source projections and
local inputs. Earlier x64 NTVDMD, W9XFAT and W9XLFN DLLs are outside the
current target set. Do not install x86 DLLs in the x64 worker.

### Independent x64 WHP monitor research

Baseline 0b767bd8eff20e24b1839118f1f696f8c5bf4d19. No product deployment.
Run research\whp\probe.cmd with the local XP source checkout, Windows SDK 22621,
VS2022 BuildTools, Python and WHP available. It rebuilds under build\whp-probe.
The probe uses CPU_30_STYLE + MONITOR, XP monitor.c, IVT setup and memory_size,
the project BIOS ROM and guest lease implementation. The test boundary replaces
the rest of reset, other devices and process startup. It stops at INT 19h.
It does not boot DOS. No CCPU fallback.

## x64 DOS worker checkpoint

In the populated independent build\whp directory run final.cmd. This compiles
gdt.c and pass6/engine.c and links the prebuilt x64 dependencies in
linktest/final.rsp. The populated manifest is required. This is not yet a
clean build recipe. The template linktest/final.in records the input set.
The original XP checkout is read only. The pass scripts are experiments
projecting sources into the build tree. Do not deploy this package.

verify.py uses a private copy in O:\tmp\WHP64A and a fresh run16 ID.
It retains the installed CONFIG.NT and AUTOEXEC.NT entries, adjusting the
installation paths to the test copy. It uses pass18/NTVDMD.DLL and
linktest/ntvdm.exe, not the instrumented trace.exe. A Windows job ends
the isolated processes. Remove only this owned copy after the job exits.

Observed in accept.log with DOSX enabled: COMMAND echo, DIR (correct
five-byte COM size), TYPE, BAT with redirection and ERRORLEVEL, COM 42,
MZ output and exit 37, DPMI installation check INT 2F/1687h. Separate
linktest/dpmi-ok.trace records DOSX protected mode and return to DOS.
Default verification must not use --base or --without-dosx.

The WHP SAS arena supplies Start_of_M_area, embedded ROMs and private
descriptor tables. A temporary GDT implements selector 0040h. PM segment
caches come from DOSX's LDT. The IDT projects XP's interrupt handlers.
The heartbeat binds the existing monitor context. The experimental worker
uses the project Console path on both startup and exit, mapped video
addresses, fixed DOS DTA layout and host-side redirection IDs.

## WHP input, interrupt and protected-mode checkpoint

Run live.cmd in the populated build\whp directory with the updated research
scripts there. This is a separate experimental target. live.py projects the
monitor, keyboard event thread, EOI delay, mouse/video and two-byte text
registration into build only. The heartbeat checks delayed ICA requests.
The processor is cancelled on hardware interrupts and injects the acknowledged
vector at a WHP interrupt window. Nonzero ICA hooks are not implemented.
The VGA aperture is linear, not a complete planar VGA implementation.

Final uninstrumented run (build\whp\results.log):
- dp.com entered protected mode (SMSW), called INT 31h 0400h, allocated
  and released one LDT descriptor, returned 54.
- irq.com chained four INT 1Ch callbacks and returned 4 (initially 0).
- XMS reported 15215 KiB free and locked 4096 KiB at 00124400h.
- Both direct text VRAM and DOS teletype probes received K via INT 16h
  and a mouse button via INT 33h at cell (10,5); both returned 39.
- EDIT.COM / QBASIC.EXE passed the actual Console test. Read the active
  CONOUT$ on each observation. Type whptest, click File, choose Save by
  keyboard, verify exact bytes whptest CR LF, verify menu closed, click
  File again and choose Exit. Exit 0. No diagnostic VRAM observation used.
- verify.py --default passed, including COMMAND, BAT, COM and MZ.

Separate python w31.py stages a private O:\W31 copy and starts WIN.COM /S.
The original install is never launched. Exit 1, no desktop. INT 10h
teletype trace reported insufficient extended memory. XMS BOP 52h
subfunction 02h had DX=3bc0h, then 0 and 54h; later 03h freed the first
block at 0440h. The exact relationship to the error is still open. Trace
allocation return values, owner and the caller branch next. Prior boot logs
from the installation do not count as run evidence.
