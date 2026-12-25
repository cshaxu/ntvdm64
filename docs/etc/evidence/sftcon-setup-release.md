# SFTCON Setup-package release candidate

Historical intermediate delivery: the later [KRNLEXEC delivery](krnlexec-release.md)
retired patch30/patch31 and their NE-header changes. Current packages retain
original kernel bytes; the SFTCON driver and its evidence remain applicable.

## Request and ownership

Owner request on 2026-12-02: place the driver in the main worktree at
`src/addon/sftcon-sys`, provide build.cmd, publish assets/release, and replace
the Win30/Win31 SFT instruction patches with driver loading while retaining
only NE-header adaptations. Manual installation acceptance belongs to the owner.
This follows the [driver experiment](sftcon-win31-test.md).

The driver assembly bytes are unchanged from that experiment. The independent
source is now [sftcon.asm](../../../src/addon/win3x-drv/sftcon-sys/sftcon.asm), with
[build.cmd](../../../src/addon/win3x-drv/sftcon-sys/build.cmd). CMake/Ninja owns the sftcon
target and source/tool receipt. The normal addon publisher includes five
drivers and eleven utilities. The source/output identities are registered in
`assets/release/addon-manifest.json`. No original DOS or Windows source is rebuilt.

## Package behavior

- Win30: only KERNEL.EXE and KRNL386.EXE byte 3Dh change from 04 to 00.
  KRNL286.EXE and WIN386.EXE, including their compressed media, remain original.
- Win31: only KRNL386.EXE byte 3Dh changes. WIN386.EXE and its compressed
  media remain original. The checker validates WIN386 before modifying KRNL386.
- All original SFT probe instructions remain unchanged. SFTCON.SYS is copied
  from assets/release to both media and installed PATCH directories. Both
  Setup's temporary CONFIG.NT and each installed launch CONFIG.NT load it low.
- Win31 Setup now uses a dedicated PIF/minimal child environment, like Win30,
  so the driver is present before Setup's graphical phase. Installed WIN.CMD
  retains the existing mode, DOSONLY and multitask prompts.
- Backup/recovery behavior is retained. Older SFT-patched images are rejected;
  unapply an older package before applying the new one to a media copy.

## Verification

Build/publication used the normal cached addon producer. Background process
26404 completed with exit 0; the new wrapper also completed with exit 0
(PID 23916). SFTCON.SYS is 462 bytes, SHA-256
`BD2A21D22E12294EE21990752347C18201DFEBC3FA771C29243E99D6B457AE4D`,
identical to the driver that passed actual Win31 standard/enhanced-mode startup
and normal exit in the preceding record. Only packaging/native patchers changed.

Executed against the published utilities:

- Win30 APPLY/UNAPPLY: exact NE-only byte differences, original compressed
  KRNL286/WIN386, driver identity, native patch idempotency, malformed-input
  rejection without writes, existing-package rejection and full original restore.
- Win31 APPLY/UNAPPLY: exact NE-only byte differences, unchanged WIN386,
  repeated application, driver identity, malformed-input rejection without
  writes, original backups, unknown-helper rejection and full original restore.
- Profile generation for Win31 and Win30: Setup/run16 shims, driver copying,
  all mode/DOSONLY combinations (including Win30 real mode), enhanced-driver
  toggles, generated PIF/CONFIG, unrelated INI preservation, invalid-choice
  rejection and child exit-code propagation. These are configuration tests,
  not proof that a new graphical Setup run completed.
- Addon publication test: five drivers, source/output hashes, metadata retention,
  stale receipt rejection, changed-driver candidate status, missing destination,
  locked alias/output rejection and recovery. Retry PID 28984 passed.

Documentation governance, relative-link verification and the scoped whitespace
check passed. Final released SFTCON/patch30/patch31 source and output hashes
were checked against the addon manifest after publication testing.

Raw logs: `O:\winnt\logs\sftcon-release`. The first profile fixture was too long
for the PIF's fixed-width AUTOEXEC path; the shorter `build/p3` fixture passed.
The first publication test coincided with a separate compat95 -> compat95-sys
directory migration. After confirming source identity was unchanged, shared
CMake/manifest paths were aligned with that actual directory; the fresh
`build/sfpub2` publication/rejection test passed. Neither failed attempt is
counted as acceptance or attributed to SFTCON runtime behavior.

## Hand-off

For new installations see [Win3x Setup](../../../tools/win3x-setup/README.md).
The retired Win30 and Win31 kits used APPLY.CMD on a media copy, then
PATCH/SETUP.CMD and installed PATCH/WIN.CMD. Original installations/media were
not modified for this release. Full graphical installation and interactive
Win30/Win31 package acceptance remain pending the requested owner manual test.
This does not close or commit unrelated concurrent T485 work.

## Backup-scope clarification

Owner clarification: UNAPPLY handles only backups produced by the new APPLY,
not older kernel backups. Win30 now creates/restores only KERNEL.EXE.BAK,
KRNL386.EXE.BAK and MOUSE.DRV.BAK; Win31 only KRNL386.EX_.BAK and MOUSE.DR_.BAK.
Neither apply, rollback nor unapply reads/writes the older unchanged-kernel
backups. The follow-up roundtrip tests passed for both packages, with deliberately
invalid legacy KRNL286/WIN386 backup sentinels verified unchanged after recovery.
Logs are backup30/backup31 under the same release log directory. No driver or
native executable changed, so their published hashes remain valid.
