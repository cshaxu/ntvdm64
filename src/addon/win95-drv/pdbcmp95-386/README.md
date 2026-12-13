# PDBCMP95

Independent external CurrentPDB adapter for the registered Windows 95 VMM32
and original XP NTDOS layout. No original instructions are rewritten, and
CurrentPDB is never mirrored over the DTA segment word.

`build.cmd` builds and publishes through the shared addon producer into
`assets/release/pdbcmp95.386`. An optional output filename builds and copies
only this driver. The stable build cache is `build/.ninja/addon/pdbcmp95`.

Before paging, the real-mode entry walks from the current loader's DOS
memory block past its own and free blocks. It asks VMM to reserve one
page if the first foreign MCB ends exactly on a page boundary. Otherwise
it returns an empty request. The driver never writes the MCB.
See [the release evidence](../../../../docs/etc/evidence/t496-s7-p1.md).

Three identity-qualified initialization hooks correct VMM, DOSMGR and VWIN32
cached data pointers from NTDOS+330h to NTDOS+332h. Registered INT 2F and V86
callbacks handle termination, DOSKey and application ownership using the
real CurrentPDB. DOSKey retains the original repeated `exit` command.
The qualified DOSMGR debug-menu selection displays the PSP parent chain and
full PSP contents through VMM debug output services. Other callers chain to
the original services. Unknown or incomplete initialization stops Windows
through Fatal_Error_Handler; it never silently continues partially adapted.

Diagnostic device ID 7FE3h returns EAX=PDBP, EBX=readiness, ECX=faults,
EDX=PSP-service calls, ESI=initialization stage. Readiness bits 1/2/4 identify
VMM/DOSMGR/VWIN32 caches, 8/16 the callback registrations, and 32 the debug
input hook. Expected final readiness is 63 with zero faults. The release
contains no test-only mutation API; PDB_TEST_API is confined to isolated
fixture builds.

DOSMGR must have a unique DOS+330h store between 35h and 2Ah bytes before
the allocation return, immediately followed by a DOS+323h store to the next
dword. Both the allocation arguments and live CurrentPDB pointer must match.
See the [three-system comparison](../../../../docs/etc/evidence/t496-s6-dosmgr.md).

Other layouts remain unverified.
Static provenance and experiment history are in the
[research](../../../../docs/etc/evidence/win95-currentpdb-external-study.md).

The VWIN32 cache-store matcher accepts the observed 0x45 and 0x55 return
distances through one bounded 17-byte search for the same original LEA/store
sequence. The cached value must still equal the original NTDOS CurrentPDB
address before adjustment. This accommodates the observed Win98 layout
without changing original instructions or introducing a version switch.

## Mapped file reads

VWIN32 selects a paging PSP and issues a serialized DOS seek/read pair.
The paging handle and the caller can share one DOS file position.
PDBCMP95 qualifies the paired call sites and read operation, queries the
original position through DOS before seeking and restores it after the read,
including failed reads. The matching frame and return address scope the
saved position. A nested pair fails before seeking. Ordinary DOS seeks,
duplicate handles and writes retain their normal behavior.
