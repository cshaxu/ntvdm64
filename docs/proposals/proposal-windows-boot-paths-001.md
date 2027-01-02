# T521 Win9x original Setup and legacy driver retirement

[Current](../states/CURRENT.md) · [Admission inventory](../etc/evidence/t521-s1.md)
· [T518 installation evidence](../etc/evidence/t518-s10.md)

## User path

The user supplies a bootable DOS directory and original installation files.
Run windows-setup APPLY on the writable media in place. Only changed
originals receive adjacent .BAK files. PATCH contains new payloads.
Boot the DOS directory in a dedicated worker and run the original
SETUP.EXE manually. Setup owns file copying, device registration and
restart. No post-install command or destination prompt. UNAPPLY restores
the media. Remove media before verifying independent operation.

Preserve the original operating systems and source media, host, NTDOS,
INSIGNIA.386 and MLTITASK.386. Keep early Windows on NTDOS and Windows
3.x on DOS 6.22 through VDMBOOT. Preserve real mouse, keyboard, native
handoff and enhanced-mode coverage. The four existing SoftPC trees stay.

## Sequence

1. S1 inventory old and new consumers, media identities and gaps. P2 archives and retires
   SFTCON, KRNLEXEC, W9XCORE and W9XFAT ahead of S11.
2. S2 [rebuild win9x-setup](../etc/evidence/t521-s2.md) from win95-setup.
   Verify reversible mouse CAB preparation and first-restart deployment.
   Check bindings on each real installation in S7 through S9.
3. S3 [restore XP retail VCDEX, VJOY and NTVDMD](../etc/evidence/t521-s3.md),
   retain local VDMREDIR and verify both deployment paths.
4. S4 [recover DOS companion PIF lookup](../etc/evidence/t521-s4.md) and publish VDMBOOT.PIF.
5. S5 unify six media profiles, automate driver registration and publish W9XTIMER.DLL.
   P4 retire obsolete staging probes. P5 select by installation layout.
   P6 use adjacent backups. P7 verify observable media behavior and limit reads.
6. S6 measure and optimize fresh RTM installation through a responsive
   first desktop. Count the first restart and hardware setup. Target
   300 seconds with the same components and disk consistency.
   P2 compare word and dword transfers, isolate mouse configuration and
   sample guest execution independently of the timed install.
   P3 assign L0 through L4 test I/O by tier and run Windows 3.x Setup
   directly from extracted host media on separate MS-DOS 6.22 C drives.
   P4 place both early Windows kits and installations at the temporary
   root while retaining the NTDOS setup and launch scripts.
   P5 use the configured root directly for build and test outputs,
   delivery slots, locks and failure evidence.
   P6 run the foundation and L0 through L3 cold and release case storage.
   P7 separate WINPATH unit and CLI coverage from L4 installation and boot.
   P8 run all applicable modes in one DOS session on each installed disk.
7. S7 P1 build the L5 installation and in-place runtime path. The owner
   supplies setup media only. Use pwin95, pwin98 and pwinme at the temp
   root and separate writable w95c, w98c and wmec disks. Start from DOS
   6.22. Cold 95 waits for the L4 Windows 3.1 test to finish successfully,
   then copies w31c/WINDOWS into w95c/W31 for qualification. Windows 98
   and Me need no L4 result. A cold run adds preparation and Setup before the same runtime
   used on a hot run. Prove Windows 95 RTM first, each reboot, hardware setup,
   first desktop and a later cold boot. Verify OSR2 separately with its
   own media. Never substitute RTM evidence.
8. S8 P1 remove the cold Windows 9x installation deadline. P2 install the Chinese Windows 98 kit on a fresh DOS 6.22 w98c
   drive without an L4 dependency. Boot that drive again without media.
   P3 verify hardware detection and synchronized restart. P4 trace the
   BIOS vectors and nested CPU return. P5 restore the SoftPC diskette
   BIOS path. P6 verify normal startup and shutdown with the controller
   enabled. Qualify SE separately. Capture the first rejected write
   and verify persisted data after restart before attributing a failure
   to reboot signaling. P7 reproduce missing RTC dispatch in the driver fixture.
   P8 delegate the affected V86 calls to the SoftPC ROM through VMM.
   P9 qualify the candidate on the failing disk and publish. P10 verify
   Win98 installation and reuse. P11 verify Win95 installation and reuse.
   Both require a 256-colour desktop, WAV and MIDI playback.
9. S9 prove Me on SPC486 through hardware and system configuration,
   restart, first desktop and return to the same system.
10. S10 audit remaining legacy fixtures after S2 retired the old kit.
   Preserve useful CAB preparation and independent checks. Confirm that
   no supported installer requires the six images retired in S1.
11. S11 run fresh installations in L5 and the installed-system matrix.
   Preserve audio, LFN, two DOS VMs, input, display, persistence and
   shutdown. Validate retained Win3.x paths, double publication, Large,
   cleanup and remote synchronization. Report gaps by edition.

Use the shared four-slot topological queue, one slot per task, isolated
desktops and test.ini storage. Keep restart signals, sync outcomes, exit
codes and next-stage evidence distinct. A missing edition stays open.
Each P records verification, commit, push and a clean tree.
