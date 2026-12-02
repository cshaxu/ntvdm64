# Windows 3.0 Setup delivery

Owner-directed side task, 2026-11-30. Main T485 S23 mirror audit is unchanged.
The owner subsequently authorized main-thread audit, commit and push together
with the Setup/addon changes. The owner authorized
Windows-media-copy adaptations through an addon based on patch31; original
NTDOS and the source media directory remain unchanged.

## Delivered workflow

`tools/win30-setup` follows win31-setup: no-argument APPLY/UNAPPLY prompts,
assets/release-only native materials, original Setup, then installed PATCH/WIN.CMD.
Choices are DOSONLY0/1, mode0 enhanced/1 standard/2 real, and enhanced-only
NTVDM64.3860 on/1 off. All defaults are0. INSIGNIA is fixed on in enhanced mode.
No enhanced driver is selected in standard/real mode. One PIF and NT profile
pair is regenerated per launch; the existing INI utility owns configuration.

The prepared user copy is `O:/ewin30/PATCH/SETUP.CMD`. Original source is
`O:/assets/mswindos/ewin30`. Four compressed media kernels and the mouse driver change;
UNAPPLY restores their exact original bytes. Unknown inputs are rejected.
Installed PATCH contains no kernel backup or diagnostic driver.

Owner correction: the initial media PATCH layout incorrectly retained
`.ORIGINAL`/`.ADAPTED` files. It is superseded by original-location
`KERNEL.EXE.BAK`, `KRNL286.EXE.BAK`, `KRNL386.EXE.BAK`, `WIN386.EXE.BAK`.
The old directory listings in historical receipts are not the current layout.
All four Setup packages' adjacent-backup and byte-exact unapply checks are
recorded in [the corrected layout receipt](setup-adjacent-backups-result.json).

## Required adaptations

- NTDOS reports DOS5 but has 33-byte SFT records with an NT handle and no
  filename. Win30's CON-name spacing probe fails. patch30 supplies0x21 at
  three kernel probes and the independent WIN386 probe, retaining original
  continuations. [Historical ranges and provenance](https://github.com/cshaxu/ntvdm64/blob/1ba3fda1ea5e64a2f715eeab0a19915c4e9f3b7c/src/addon/patches/patch30/README.md).
- DOSONLY0 exposed KERNEL/KRNL386 as NE images to host EXEC, producing a
  separate WOW worker and Cannot find NETWORK.DRV. Their DOS stubs find the
  aligned NE header independently. One external pointer byte is cleared in
  each; KRNL286 needs no such change. Final image identities are pinned.
- Original DOS `SWITCHES=/W` suppresses WINA20.386. No DOS/VMM replacement.
- MOUSE30 shares mouse31.asm, changing only NE position and minimum version.
  MOUSE31 output remains byte-identical. Real mode uses existing MOUSE203.
- Setup receives a minimal private child environment, like win203-setup.
  The caller's environment and V7VGA detection remain unchanged.

## Verification

Normal runtime: O:/tmp/W30RT/SYSTEM32, ntvdm SHA256
5AD7523AF6A78291E025861B8E37F405DAE36629B17D2606C513FDDA410CC737.
No diagnostic host is used for acceptance. Other sessions' newer host releases
are not substituted for this identity or claimed tested here.

| Check | Result and scope |
| --- | --- |
| CMD addon build/publication | Passed; patch30 and MOUSE30 in assets/release |
| Media apply/unapply/reapply | Passed on W30PKG4; all original files restored exactly |
| Final original Setup | W30PKG4 to W30I12, Setup0 and finalization0, three program groups |
| Real, DOSONLY0 | Actual desktop, mouse File menu, normal exit0; final KERNEL identity |
| Standard, DOSONLY0 | Actual desktop, mouse File menu, normal exit0; unchanged NE pointer |
| Enhanced, DOSONLY0, both drivers | Actual desktop, mouse File menu, normal exit0; final KRNL386 identity |
| DOSONLY1 | All three modes reached desktops and mouse menus; real exit0, standard/enhanced returned to DOS |
| Enhanced without drivers | Desktop and return to DOS; no full DOS-child acceptance claim |
| User media update | Old package unapplied, originals checked, new package applied; source media unchanged |

Earlier DOSONLY1 observations predate the two external-header changes. Those
changes are verified by final Setup and DOSONLY0 paths; do not represent the
older DOSONLY1 runs as a separately repeated final-image matrix. Enhanced
driver evidence covers startup, mouse and exit, not every multitask service.
Private native probes enter the existing frontend input sink. Physical/RDP
capture remains for owner hand testing. No Computer Use or host Full claim.

The [receipt](win30-setup-result.json) records hashes and retained reports.
Compact screenshots and reports are retained under evidence/win30/. Temporary
runtime/install copies are not repository inputs. No winnt.zip change is made.
Win30 temporary runtime/install/media trees were removed after evidence capture
(166625293 bytes). Early private Setup processes were stopped. The user media
copy remains prepared; do not use the now-removed test installation paths.

## Graphical Setup mouse correction

The earlier installation acceptance used keyboard input and did not verify
the original media mouse. Owner testing exposed a stationary pointer.
SETUP.INF selects `win.com /r /q:` and its Microsoft/PS2 entry selects MOUSE.DRV.
APPLY now compresses the existing released MOUSE203.DRV into media MOUSE.DRV,
renaming the original in place to MOUSE.DRV.BAK. UNAPPLY restores all five
replaced files. No new driver, host change or legacy migration branch.

Private original Setup from O:/tmp/W30MSRC reached the graphical options page.
The pointer moved and mouse clicks changed Set up Printers from checked to
unchecked. Captures: [before](win30/setup-mouse-before.bmp),
[moved](win30/setup-mouse-moved.bmp), [clicked](win30/setup-mouse-clicked.bmp).
The test was then intentionally cancelled through Setup's own F3/Yes path;
this is targeted mouse acceptance, not another full installation pass.
Native input entered the frontend sink; physical/RDP capture remains for owner testing.

O:/ewin30 is updated. Compressed MOUSE.DRV SHA256
23F3317EDE8AD99399CEF040EE9DC33A32229396C84A9566D355320D66DA07A6;
original MOUSE.DRV.BAK SHA256
DF643F4BB2C0F5DB18DD28B82B82E4FE8FAFFA0E6FEB19B9F0EED2D12703BB78.
Expansion matches released MOUSE203.DRV
67C8BFB25511C00575C15DC218466C9F81C4A5E3FCDED1B9056B25F0968208F8.
