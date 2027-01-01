# Historical W9XFAT contracts and integration tests

> **Retired launch instructions.** Do not run the private-drive commands below.
> Their DOS payloads use fixed drive letters that can now resolve to real host
> files. T520 removed the private host mapping contract. The examples describe
> historical evidence only. Use the [current test entry points](../../README.md)
> for NTDOS on L1 and VDMBOOT guest disks on L4 and L5.

The [driver](../../../src/addon/win9x-drv/w9xfat/dll/w9xfat.c) owns the FAT view.
L0 exercises the x86 provider against in-memory directory records and sectors.
Its named-byte assertions require OEM437.
Coverage includes short-name legality and
existing aliases, Unicode paths, resize/reuse and failed-scan rollback, sector
read/write bounds, unsupported metadata changes, distinct DOS/BIOS identities,
private boot readback, session reset, initialization failure and memory release.
There is no required MARKER.TXT or fixed directory prefix in production.

After publication, use the actual delivered package:

```powershell
node test/integration/private-drives/run-multivol.mjs --package-root build/t490-s2/runtime
node test/integration/private-drives/run-multivol.mjs --package-root build/t490-s2/runtime --missing-dll
node test/integration/private-drives/run-win95.mjs --package-root build/t490-s2/runtime --w9xfat 1
```

The DOS test compares C/D ordinary-file bytes with FAT reads, checks INT25/26
and INT13 volume identity and private MBR/VBR writes, rejects unconfigured
floppy requests, and requires process return. The missing-DLL control verifies
the SYS stays resident with an unavailable backend, owns the three disk
vectors, returns not-ready errors for BIOS reads/writes and DOS absolute I/O,
and leaves the caller buffer and boot state unchanged. `-DuplicateDriver`
loads the SYS twice and requires the first instance to retain its working
or unavailable behavior; it can be combined with the missing-DLL control.
The Windows test
copies the current approved Win95 installation, runs the existing real desktop
matrix, and tests the same two volumes through DPMI 0300 INT13 calls. It checks
the ready record, file/sector witness and accepted Windows exit separately.
The runner assembles MULTIPM in the case directory. If the copied SYSTEM.DAT
registers INTERNAT.EXE in the machine Run key, the witness yields until the
Indicator window responds to WM_NULL and requires INDICATOR_SYNC=1. Other
installations keep the optional lookup. The existing 90-second desktop deadline
also bounds startup synchronization. A late guest frame is requested ten
seconds before timeout. EXITRET.BIN starts at FFFF immediately before
ExitWindows and records AX only if the call returns. FFFF alone proves
neither a shutdown nor a hang.
The known Win95 return-code-one boundary is not described as normal exit zero.

Tests use isolated packages and owned installation copies; shared installed
systems are not modified. The gate uses published W9XFAT files. A targeted test may select a
candidate SYS with --fat-driver. The guest input helper stages it only in
the owned mapped install and the runner checks the copied hash.
The BIOS fixed-disk count must agree with the virtual disk inventory.
The successful WIN.COM path performs two bounded reset passes.

For a prolonged exit, run observe-win95-exit.mjs in this directory with
--package-root, --map (matching ntvdm.exe.map) and --output-root under build.
It uses the same private-drive test and 90-second deadline. It pins only the
worker in that run's stage. After 40 seconds it samples guest execution,
including one quiesced guest RAM snapshot on sample 12. These local diagnostic
files must stay under build and must not be committed or published.

Unsupported FAT allocation, directory mutation, EDD and BIOS boot remain
explicit limitations. Passing these cases is not a fresh Win95 Setup test,
native IOS disk-path verification or proof of arbitrary 26-letter installation.
