# M0 T496 S6 closure after P3

The owner closed S6 using the combined evidence on 2026-12-12.
[P1 IOS](../etc/evidence/t496-s6-ios.md) shipped at 1342ba32a and
[P2 DOSMGR](../etc/evidence/t496-s6-dosmgr.md) at ddb77c1da.
P3, admitted at 180ddbe00, reused the isolated 48 MiB observations.
All three systems reached readiness 3Fh with zero faults at the check.
Windows 95 and 98 produced desktop handles 00A8h and 0124h. Me halted
with the KRNL386.EXE memory message. No Me desktop or normal shutdown
is inferred. No repeat build, publication or launch was performed.

The owner accepted this narrower exit. P1 keyboard evidence was pre-Windows.
No separate protected-mode keyboard, disk, DOS handle or V86MMGR pass is
claimed across all three systems. S7 P1 starts by establishing the actual
failure before attributing this halt to the earlier DOS resize observation.

## Historical reopening at P2

The owner corrected the stage number after 7914d34ae. The transfer below
is superseded. Keep P1 delivered, resume S6 P2 DOSMGR, then S6 P3 joint
startup. S7 returns to pending VMM memory work.

A fresh isolated 48 MiB Me launch with the P1 release showed the PDBCMP95
incompatible-layout or incomplete-initialization halt. All three captured
frames matched the S5 control, SHA-256
15F9151A16C16C5BFB73AFDEE573E842E58AF044481AC0AF68B3EBD37A1B99A9.
The original capture path build/t496-s7/p2/me predates the correction.
The stage was removed. The same message covers multiple failure paths,
so check fault, ready and actual DOSMGR data ownership before changing code.

## Superseded closure after P1

The owner requested closure after the IOS delivery and admission of S7.
This is a scope transfer. The original three-part S6 exit was not met.
The [shared plan](../proposals/proposal-win95-setup-installation-001.md)
keeps both outstanding checks ahead of the memory investigation.

[IOS implementation](../etc/evidence/t496-s6-ios.md) and
[receipt](../etc/evidence/t496-s6-ios.json) shipped on main at 1342ba32a.
The cached COMPAT95 build and publication to assets/release, 16 machine
scenarios and 886 unit runs across SPC486 and SPC386 passed. The addon-only
rule applies. No Full rerun, host release, original guest or mirror change.

At 48 MiB the released driver preserved pre-Windows keyboard and printer
behavior. Windows 95 and 98 produced desktop witnesses 00A8h and 0124h.
Separate instruction traces confirmed protected IOS exchanges for all three.
Me produced no desktop witness. Timed observation does not establish shutdown.

S7 P1 inherits S6 P2 DOSMGR registration and rejection handling. S7 P2
inherits S6 P3 integrated device and handle verification. S7 P3 retains
the original VMM memory and graphical entry scope. T496 remains open.
