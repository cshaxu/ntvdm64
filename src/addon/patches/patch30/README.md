# Windows 3.0 offline kernel adaptation

The owner requested this addon by analogy with patch31. It operates only on
recognized staging copies of the supplied Windows 3.0 installation media.
It does not modify NTDOS, rebuild original guest code, or patch live memory.

The original DOS reports version 5 but its `sf.inc` records are 33 bytes and
contain an NT handle rather than a filename. These Windows kernels probe for
CON-name spacing and reject that layout. Supply the actual 0x21 stride and
join the original continuation; retain the subsequent version handling.

| Original file | File offset | Replacement bytes | Purpose |
| --- | --- | --- | --- |
| KERNEL.EXE | BE95 | BB 21 00 EB 23 | Real-mode SFT stride |
| KRNL286.EXE | 99F9 | BB 21 00 EB 23 | Standard-mode SFT stride |
| KRNL386.EXE | 9FA9 | BB 21 00 EB 23 | Enhanced kernel SFT stride |
| WIN386.EXE | 2831E | BA 21 00 00 00 E9 17 01 00 00 | VMM independent stride probe |
| KERNEL.EXE, KRNL386.EXE | 003D | 00 (was 04) | Keep guest kernel startup out of host WOW classification |

Both adjusted DOS startup stubs start at file0200 and compute their aligned
NE location themselves. The NE signature, tables and executable code remain.
KRNL286 starts successfully without changing its external NE pointer.
Original and final SHA256 identities are pinned in patch30.c. Repeated use
accepts only the exact final image; unknown inputs are rejected unchanged.

The input is the owner's `O:/assets/mswindos/ewin30` media copy. The patcher
contains identity constants and bounded edits, not an embedded kernel.
APPLY expands and patches copies, recompresses them, checks roundtrip bytes,
and renames compressed originals in place to `<filename>.BAK` for UNAPPLY;
no permanent original/adapted copies are stored in PATCH. Build with
`tools/build-addon.cmd patch30`; package consumers use assets/release only.

Verification records live in the win30 setup delivery evidence. Private input
probes cover guest menu delivery; physical/RDP capture requires owner testing.
