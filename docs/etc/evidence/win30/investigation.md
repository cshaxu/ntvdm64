# Win3.0 Setup kernel investigation

Candidate only; not an installation or runtime acceptance result.

The original KERNEL.EXE SHA256 is
45F32B87821739C9449D6F2BFF510DE2B86AF86864B9771C688E933C983E9028.
The version check at file BE77 accepts DOS 5, but BEB2 calls the CON-name
spacing probe. Failure reaches the same Incorrect DOS version message as
an unsupported version number. NTDOS sf.inc defines 33-byte entries with
sf_NTHandle and no filename field. SETVER 3.20/3.30 instead selects 0x35.

The five-byte candidate at BE95 replaces 33 DB 3C 0A 73 with BB 21 00 EB 23.
It supplies the actual stride and joins the original store and AH52 consumer
at BEBD. Its SHA256 is
664371E3AC63872F849372A6B8F8F9DE103FBD1B01DF2F6EC0133E4BB6611CC3.
No NE header alteration is included. Installation uses a DOSONLY profile.
The original media under O:/assets and the user's O:/ewin30 kernel are unchanged.

src/addon/patch30 builds through the existing native addon CMake/CMD route.
Exact output identity, repeated execution and unknown-file rejection pass in
O:/tmp/w30-research/patcher-test/result.json. No release publication yet.

Real Setup copies the candidate and gets beyond the version error, retaining
the correctly detected Video Seven VGA 512K. It subsequently fails. A diagnostic
worker built only below build/win30 records recent CPU instructions into an
in-memory ring; it changes timing, so it is diagnostic rather than acceptance.
The first diagnostic launch lacked the package identity stamp and was rejected
before Setup. Applying the existing native package-id utility resolved that
harness error, without bypassing the runtime identity checks.

W30I8: graphical Setup calls KERNEL LocalAlloc(flags 0x20), which returns zero.
The Setup CRT then exits through INT21 AH4C with code 9. Later, KERNEL cleanup
returns from USER with ES=0, then calls [ES:002A], reaching 0054:191D and finally
an illegal opcode at 0054:1971. This establishes the final illegal instruction
as a secondary failure; it does not explain the preceding allocation failure.
The original task data segment has local-heap pointer 3BA0. Setup's NE header
requests heap 1000h and stack 2000h, with data segment minimum allocation 7026.
Do not fix the final illegal call by guessing an address or swallowing it.

Full instruction history and module samples are under O:/tmp/w30-research.
W30I9 is the next single-variable check: retain kernel candidate and V7VGA,
but restrict the inherited child environment as win203-setup already does.
Its outcome is not yet recorded here.

W30I9 minimal-environment diagnostic run completed graphical file copying and reached Program Manager with Main/Accessories/Games and populated PROGMAN.INI. File/Exit and confirmation retired all runtime processes, but the expired observer did not capture the exit code. This proves desktop reachability, not final delivery.
Native patch30 was built into assets/release. APPLY/UNAPPLY/reapply on O:/tmp/W30PKG passed: only KERNEL.EXE changed; unapply restored every original file hash. Final normal-package test W30I10 is now running (NTVDM SHA256 5AD7523AF6A78291E025861B8E37F405DAE36629B17D2606C513FDDA410CC737), with production SETUP.CMD minimal child environment and files=128. Graphical Setup reached successfully. Pending final completion and three-mode runtime tests.

W30I10 normal release: Setup completed, returned 0, finalization generated PATCH/WIN.CMD and returned 0. V7VGA unchanged; all three program groups populated. See setup-result.json and O:/tmp/w30-research/release-setup8.bmp. Three-mode startup, mouse and VxD compatibility remain unverified.

Runtime follow-up:
- Normal published runtime + installed WIN.CMD, DOSONLY=1, real mode: desktop,
  mouse203 movement and File menu click, File Manager open/close, Windows exit0.
  Evidence O:/tmp/w30-research/real-held.bmp and launch-mode2.txt.
- Standard mode original KRNL286 returned with "Incorrect DOS version: DOS 3.1
  or greater required". Same CON-name SFT probe at file99F9; 5-byte stride patch
  suppresses that exact error. patch30 now recognizes all three pinned kernels,
  but release patch30 and APPLY currently still cover only the earlier real kernel.
- Standard mode with MOUSE31 exits silently; restoring original MOUSE.DRV reaches
  desktop but the observed injected motion did not move its pointer.
- mouse31 NE expected-version030A->0300 alone still exits. Adding zero padding
  to put the NE header at0400 (same as original driver) reaches desktop and
  actual movement + File-menu press pass. No mouse algorithm change.
  Candidate build/win30/mouse31-header30.asm -> O:/tmp/W30I10/PATCH/MOUSE30H.DRV.
  Screenshot std-header-menu-later.bmp is actual menu response; sink acceptance
  alone was not used as proof. Physical Raw Input/capture is not covered.
- Remaining: choose shared container deployment, standard normal-exit result,
  enhanced mode/WIN386/VxDs, integrate all necessary patches into APPLY, final
  complete installation using those assets, revalidate Win203. No commit.

Enhanced follow-up and package integration:
- Original DOS required WINA20.386. Original sysconf SWITCHES=/W sets
  SUPPRESS_WINA20 consumed by mscode Vxd31; use configuration, no DOS patch.
- WIN386 has the same independent CON-spacing probe. At2831E the original
  scratch allocation/open/scan is replaced by BA21000000 E917010000, joining
  original store2843F. Original EFBCBDDB561F8CDF5C4BB2FAD0B1D9AC4148E172AC939E9CD60FE1555266E6A7;
  adapted57A5F3ECA8872EC9DBA5C33286464971CD690390DF378C98C14A5B0089339D42.
- Enhanced no-driver and both-driver configurations reached Program Manager.
  Both-driver actual pointer movement + File menu press passed, then returned
  to guest DOS via Exit Windows. Screenshots enhanced-sft.bmp and
  enhanced-drivers-menu.bmp. DOSONLY=1 so far; default DOSONLY=0 still pending.
- Shared mouse30 container is now in src/addon; addon build/publication completed.
  MOUSE30 matches tested candidate B2F5DE7A5B88E6E2AC79441D9A888CE311EAE4A7E12018613DA1401581C866FC.
  Rebuilt MOUSE31 byte-identical to published5FA167B7...; no shared algorithm edit.
- Four-kernel APPLY/UNAPPLY/reapply passed on W30PKG2, every original file restored
  exactly after unapply. Final full installation from this prepared package,
  DOSONLY=0 and Win203 revalidation still pending. O:/ewin30 not yet updated.
- Broker may reuse prior private desktop. Probe's own newly-created desktop
  alone is insufficient to locate COM-port dialogs; find-window identifies the
  actual worker desktop. This caused one waiting observation, not a driver hang.

Default DOSONLY=0 follow-up:
- Original external NE pointer caused guest KRNL386 to be submitted through
  Run16 to a separate WOW worker; actual File Error said Cannot find NETWORK.DRV.
  This is distinct from the corrected SFT probe and not a missing media fix.
- KRNL386 DOS entry at file0200 computes its NE location from0150 rounded to0200,
  relative to the loaded image; it does not consult file003C. Same bounded
  external-pointer adjustment as patch31 (file003D 04->00) reaches Program Manager.
- Candidate hash C55A237FAC02669D4AE384DA2609A55A59071C8436FCEA5083C23C971F0F017A.
  Installed W30I10 only; not yet integrated in production patch30.
- Actual default choices0/0/0, private desktop NTVDMConsoleTest-8608:
  one DOS worker10512, frontend20232; no WOW worker. Real desktop and mouse File
  menu press captured in default-header-desktop.bmp/default-header-menu.bmp.
  Exit Windows confirmation produced WIN-RESULT=0 in the launcher console.
  This proves default enhanced startup/menu/normal exit for this candidate;
  final package installation and other default mode checks remain pending.

Final-media follow-up:
- Published patch30 containing KRNL386 header correction: W30PKG3 apply/unapply/
  reapply passed with byte-exact restoration. Original Setup into W30I11 and
  final PATCH generation both exited0. Three program groups are populated.
- W30I11 standard DOSONLY0: mouse File menu and normal Windows exit0 pass;
  KRNL286 external NE pointer remains unchanged.
- W30I11 real DOSONLY0 exposed the same external WOW misclassification for
  KERNEL.EXE. Its DOS entry uses the same aligned NE discovery. One-byte
  external pointer correction gives hash69ABF13D7A5CB23B610A9133C5C8703D1C9BE14496695ACDE6F2781BF66CA7EC.
  Real mouse File menu and normal exit0 pass. Candidate now integrated in
  patch30 and published; full installation with this last KERNEL byte pending.
- Evidence: setup-final.txt, final-setup5.bmp, final-standard-menu.bmp,
  final-real-menu.bmp, launch-mode1-dos0.txt, launch-mode2-dos0.txt under
  O:/tmp/w30-research. Header-candidate tests do not substitute for final
  publication identity checks and final media rerun.
