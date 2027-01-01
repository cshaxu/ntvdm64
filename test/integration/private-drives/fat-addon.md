# W9XFAT contract

The [driver](../../../src/addon/win9x-drv/w9xfat/dll/w9xfat.c) owns the FAT view.
L0 exercises the x86 provider against in-memory directory records and sectors.
Its named-byte assertions require OEM437.
Coverage includes short-name legality and
existing aliases, Unicode paths, resize/reuse and failed-scan rollback, sector
read/write bounds, unsupported metadata changes, distinct DOS/BIOS identities,
private boot readback, session reset, initialization failure and memory release.
There is no required MARKER.TXT or fixed directory prefix in production.

The multi-volume launch recipes at 5474e97953 depended on private host
drives and retired in T520. VDMFAT integration does not prove those
historical W9XFAT scenarios.
