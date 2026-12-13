# M0 T496 S6 reopening at P2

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
