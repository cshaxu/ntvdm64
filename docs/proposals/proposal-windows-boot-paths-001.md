# T521 Win9x original Setup and legacy driver retirement

[Current](../states/CURRENT.md) · [Admission inventory](../etc/evidence/t521-s1.md)
· [T518 installation evidence](../etc/evidence/t518-s10.md)

## User path

The user supplies a bootable DOS directory and original installation files.
Use win9x-setup APPLY on a separate copy, place the prepared kit on the
directory disk, start VDMBOOT in an exclusive worker and run SETUP.EXE
manually from DOS. Setup owns IO.SYS, MSDOS.SYS and COMMAND.COM. Reopen
the same disk for every restart. Keep the kit available until installation
finishes. No host drive substitution, NTDOS graft, startup script that
chooses a DOS version, preinstalled disk or post-install driver injection.

Preserve the original operating systems and source media, host, NTDOS,
INSIGNIA.386 and MLTITASK.386. Keep early Windows on NTDOS and Windows
3.x on DOS 6.22 through VDMBOOT. Preserve real mouse, keyboard, native
handoff and enhanced-mode coverage. The four existing SoftPC trees stay.

## Sequence

1. S1 inventory old and new consumers, media identities and gaps.
2. S2 establish installation regressions and a common reversible kit.
   Prove each required driver is installed by Setup. Supply the host DLLs
   beside the boot runtime. Verify the LFN and timer bindings on each
   version. Test installed state before any observer can change it.
3. S3 prove Windows 95 RTM from fresh media, each reboot, hardware setup,
   first desktop and a later cold boot. Verify OSR2 separately with its
   own media. Never substitute RTM evidence.
4. S4 prove Windows 98 and separately SE. Capture the first rejected write
   and verify persisted data after restart before attributing a failure
   to reboot signaling.
5. S5 prove Me on SPC486 through hardware and system configuration,
   restart, first desktop and return to the same system.
6. S6 remove superseded drivers, old win95-setup and exclusive consumers
   from source, build, packaging, tests, manifests, release and guides.
   Target W9XCORE.SYS/.386, W9XFAT.SYS/.DLL and KRNLEXEC.SYS. Check
   SFTCON.SYS against remaining Windows 3.x users before retirement.
   Migrate independent acceptance assertions before dropping an old path.
7. S7 run fresh installations in L5 and the installed-system matrix.
   Preserve audio, LFN, two DOS VMs, input, display, persistence and
   shutdown. Validate retained Win3.x paths, double publication, Large,
   cleanup and remote synchronization. Report gaps by edition.

Use the shared four-slot topological queue, one slot per task, isolated
desktops and test.ini storage. Keep restart signals, sync outcomes, exit
codes and next-stage evidence distinct. A missing edition stays open.
Each P records verification, commit, push and a clean tree.
