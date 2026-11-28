# G017-G020 original device source preparation

T485 S16 source preparation, not delivered directories. The reference is
winxpscodes a2f6d7c93aa4f11efc51147566d5961c59a8ef89; files are raw Git
objects, including original line endings and EOF. G010's tested archive and
runtime10-completion remain unchanged.

| Batch | Frozen entries | Unique XP files | Retired entries | Retained old diff | XP final diff |
| --- | ---: | ---: | ---: | --- | --- |
| G017 DEV/ANSI | 22 | 10 | 12 | 1 point / 158 lines | 0 / 0 |
| G018 COUNTRY | 24 | 20 | 4 | 1 point / 48 lines | 0 / 0 |
| G019 HIMEM | 19 | 8 | 10 | 1 point / 122 lines | 0 / 0 |
| G020 KEYBOARD | 95 | 60 | 35 | 1 point / 256 lines | 0 / 0 |

Detailed three-way identities and dispositions:
[G017](g017-sources.json), [G018](g018-sources.json),
[G019](g019-sources.json), [G020](g020-sources.json).
Before/XP snapshots are under build/t485-s16/g017 through g020.

ANSI's message template and HIMEM's messages use XP's usa directory; HIMEM's
two old message copies converge on one original. Component makefiles move
to makefile.sub. The old DEV root makefile recursively built four components;
XP instead uses dirs. That obsolete makefile is removed, without importing
the independent new display/font components listed by XP dirs. This task
does not rebuild original guest code. Other retirements are upstream-absent
objects, maps, generated messages and device binary products. Current
host/test/tool sources have no direct dependency on these removed paths.

There are no added exclusions or guest adaptations. Retained ANSI, country
tables, HIMEM and all existing keyboard-layout files equal their XP objects.
The runtime archive supplies original device images separately. KEYBOARD.SYS
is already a G010 archive dependency, exercised by its original KB16; that
does not by itself count G020's source cohort as delivered. Reconcile the
remaining device archive members and run affected device checks before
delivery. Non-guest mirror delta for this preparation is zero.
