# T495 S5 unified Setup media preparation

Windows 95 and Windows 98 use tools/win95-setup directly. Both use the same
media preparation, Setup launcher, installed PATCH deployment, WIN.CMD, and
rollback. The old tools/win98-setup package was removed.

CAB.EXE scanned all 29 original Win95 cabinets and all 76 original Win98
cabinets. The planner joins cabinet continuations and processes every copy
of the requested members. The INF edits follow the published member locations.
The Win98 copy of COMMAND.COM in a through-folder moved from BASE5.CAB to
BASE6.CAB. The original compressed streams stayed byte-identical.

- Win95 changed exactly MINI1.CAB, PRECOPY1.CAB, PRECOPY2.CAB, and WIN95_10.CAB.
  The test verified 1,968 members across the affected chains.
- Win98 changed exactly BASE5.CAB, BASE6.CAB, MINI1.CAB, PRECOPY2.CAB, and
  PRECOPY3.CAB. The test verified 5,584 members across the affected chains.
- Both tests verified every cabinet hash after APPLY and UNAPPLY, refusal
  with a modified backup or replacement, and preservation of unrelated PATCH
  files. The original media files were verified unchanged.

The released CAB tool passed its 24 existing checks. The existing launch
profile test passed. An isolated copy of the Win98 first-stage installation
passed all four launcher-return cases and the installation profile checks
for a pending WININIT.INI and an ordinary launch. Original guest core files,
the XP mirror and assets/winnt.zip were unchanged.

Raw results are under build/t495-s5-unified-setup. S5 still tracks real Win98
installation and desktop acceptance.

On the SPC486 runtime the shared WIN.CMD launched the original WININIT.EXE
against an isolated copy. Win98 displayed the configuration-update screen and
produced WININIT.BAK. Both the inherited and compact host environment runs
then reached the 16-bit subsystem environment-setup error and timed out at
95 seconds. Neither run established a Win98 desktop. The two observer reports
and timeout window observations are in win98-live and win98-live-compact under
the local evidence directory.
