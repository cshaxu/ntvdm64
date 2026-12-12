# T496 S5 | XMS and the preloaded registry cache

The owner moved this work ahead of pending S2–S4 acceptance. The driver
uses the existing HIMEM entry, XP XMS services and the original handle
table. No host or original guest source, binary or mirror changed. All
installed-system observations below used disposable copies.

## P1 | Provider and consumers

NTDOS HIMEM's ControlJumpTable ends at 11h. The original 88h and 89h
requests both returned BL=80h. In himem4.asm QueryExtMemory returns
XMS_QUERYEXTMEM results directly. SAQueryFree returns total and largest in
that order. xmsQueryFreeExtMem in xms.486/xmsblock.c assigns them to AX and
DX respectively, contrary to the AH=08h contract in both source comments.
No later exchange takes place. On 49152 KiB with a 1024 KiB hole before a
live 1024 KiB allocation, real DOS returned AX=47983 and DX=46959. The
interface correction is scoped to COMPAT95. Plain NTDOS is unchanged.

The installed Me VMM32.VXD real-mode loader obtains the XMS entry via
INT 2Fh/4310h. At file offsets 04CDh–0513h it queries 88h, rounds EAX
down to a multiple of four KiB, allocates with 89h and locks the resulting
handle via 0Ch. The entry's EB 03 90 90 90 prefix remains available to
V86MMGR. The driver does not claim a complete XMS 3.0 implementation.

## P2 | Service boundary

The new resident module follows the existing resident data and code.
Native extended replies and supported errors go back to the caller.
Only unsupported functions fall back. For 08h the largest free block
cannot exceed total free space. Swap the pair only when that invariant
is broken. For 88h the XP XMS_EXTMEM service returns the configured
extended KiB including the HMA. XMSInit in xms.486/xms.c begins allocations
at 110000h and removes 64 KiB from the managed size. The inclusive upper
address is therefore 100000h + configured KiB times 1024 minus one.
That value is independent of fragmentation and remains valid at exhaustion.
An 89h request above 65535 KiB cannot be represented by 09h. Reject it
without truncation. Original HIMEM handles allocation, release and reuse.

The cache warning had a separate cause. At 078Dh–07CDh the loader
interprets a nonzero AX from INT 2Fh/4B29h as a preloaded registry
descriptor at ES:BX. Unhandled NTDOS returned AX=4B29h and the original
pointer. Only that unchanged tuple now returns AX=0. A real provider's
AX or pointer response takes precedence. Windows then calls 1613h and
allocates its own cache. In the diagnostic pair the extra 09h allocation
was 01C5h KiB (453 KiB for the 462880-byte SYSTEM.DAT). The 89h request
for B200h KiB succeeded and the warning disappeared. No logging or
temporary disk-vector changes are present in the release.

## P3 | Release verification

The released COMPAT95.SYS SHA-256 is
6F5C935D5D4EBC9C23E62102174F8CE0006B3C889E3FAC284E34AD6F00E36922.
The addon publisher verified 16 driver images and 12 utilities. Only
COMPAT95.SYS changed binary bytes. Other manifest input hashes reflect
the shared CMake file. The host package was 69516950-56A1-44F8-B424-E82E810BB039.
The driver is released only in assets/release. Existing user installations
were not updated.

- Real instruction checks covered native extended success and errors,
  ordered and reversed 08h, the entry prefix, and unchanged, answered and
  pointer-changing 4B29h results.
- The new compat95-xms integration gate uses the installed HIMEM in fresh
  runtime identities. Both 15360 and 49152 KiB passed allocation, hole
  accounting, 65537 KiB refusal, exhaustion, free and reuse. The ceilings
  were 00FFFFFFh and 030FFFFFh. The 48 MiB pair after fragmentation was
  46959/47983 KiB. Full was not run for this addon-only change.
- The installed-profile observer stops after 60 seconds. Desktop acceptance
  here requires the guest's W31C readiness record and nonzero window handle.
  An observer timeout is never counted as a clean guest exit.

| Installed input | XMS | Outcome |
| --- | --- | --- |
| drivec95 | 48 MiB | Desktop witness 00A8h and Windows 95 welcome screen |
| w98s8e/C | 48 MiB | Desktop witness 011Ch and Windows 98 welcome screen |
| drivec98 | 48 MiB | Windows protection error with both P2 and S5 |
| drivec98 | old PIF default | S5 reached the desktop, witness 0124h |
| drivecme | 48 MiB | No XMS cache warning. IOS displayed a prompt. No desktop |

The Me control adding only the earlier experimental IOS exchange reached
the PDBCMP95 layout rejection. Neither the experimental exchange nor a
fixed DOS data offset belongs in this release. S6 owns both boundaries.
Full V86MMGR completion on the unmodified release still needs verification
after IOS is available. Keep the shared 48 MiB setting pending S4 follow-up.
Removing the wave mapping in a diagnostic clone did not produce a desktop.
No sound configuration was removed from the deployed profile.

A 48 MiB single-input control (boot-syscontrol2) kept the drivec98
installation including USER.DAT and SYSTEM.INI. Only the test copy's
SYSTEM.DAT changed from 1810464 bytes (11B200D1) to the 1720352-byte
w98s8e/C file (8D0FA80E). It reached the desktop, handle 012Ch. This
isolates an installation-dependent effect. It does not distinguish the
hive contents from the cache allocation layout. Neither changing the
user's registry nor lowering the deployed memory budget is an accepted fix.
P4 resolved this regression. [S5 closure](../../history/m0-t496-s5-closure.md) assigns integrated Me verification to S6.

Local evidence under build/t496-s5 includes native2, nt4b29b, boot-trace2,
boot-cache, final-machine, final-xms, boot-final95, boot-known98, boot-final98,
boot-prior98, boot-low98, boot-finalme, boot-ioscontrol and normalized-publication.log.
After normalizing local source line endings to the tracked LF convention,
the publisher refreshed source hashes. The tested binary remained identical.
The installer, NTDOS, loader and registry inputs were never edited in place.

## P4 | Win98 Exec_Int client ownership

The owner requested a formal fix and small delivery on 8c1f99f0c.
During the MSSBLST.VXD open, VMM Exec_Int supplied interrupt 21h.
The VM client at C27F4F70 had AX=3DA0h. The service caller used EBP
C5D94A94 for its stack. The pointer at EBP+1Ch was C5D94C88, whose
second byte falsely selected function 4Ch. The JFT callback wrote zero
at EBP+10h, changing the return address from C0250E9A to C0250000.
This preceded the invalid list traversal and protection error.
The trace is in build/t496-s5/w98/bad12/x98.txt. Allocation layout
explains why a different hive or memory size could mask the fault.

Both JFT classification and nested requests now obtain CB_Client_Pointer
from the current VM, matching Save_Client_State. The original caller's
registers and the predecessor's result survive. The distinct PM interrupt
entry retains its supplied frame. No version, filename or size checks.
No mirror, host, guest archive or installed-system edits.

The cached tools/publish-addons.cmd build and release verified 16 drivers
and 12 utilities. Only LFNCMP95.386 changed binary bytes. SHA-256
732C21CF1F318761856A9EA7D8A5CB55EB9638E414BAB5B2FE6C792894B8BE6D.
The prior assembly failed the expanded machine test. The release source
passed all 10 exit cases and 9 initialization cases, including a decoy
4Ch on open and real exit with unrelated EBP. LFNCMP95 request routing,
COMPAT95 JFT migration and the VDD filesystem contract passed. The
initialization fixture now populates the VM client pointer. The VDD
test used a canonical Windows directory after a mixed-separator input
failed its path-prefix check.

Isolated installed copies of O:/drivec98 and O:/drivec95 used the
13 verified components of 1679864F-D438-45C3-8586-570B8E177939 and the
released addon. The Win98 SYSTEM.DAT hash remained 11B200D11899EFB38246BAD8EA34686741E26927A19BAA8F6F5F69F74F81DF48.
At the shared 49152 KiB request, DESKRDY.BIN recorded 0124h and 00A8h
respectively. Both observations ended on the timer after desktop entry.
Neither tests shutdown. Both scoped runtimes were removed. See local
build/t496-s5/p4/{release98,release95}, unit logs and build-release.log.
Me past IOS and Full were outside this targeted delivery.
