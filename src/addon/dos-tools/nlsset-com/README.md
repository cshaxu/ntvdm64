# NLSSET.COM

`NLSSET country codepage [program ...]` applies a positive16-bit country and
codepage through original DOS INT21h38FF/6602 and verifies38/6601 readback.
Original NLSFUNC must already be resident; it reads COUNTRY.SYS and owns the
NLS tables. System codepage is not rewritten. This authored caller neither
patches DOS nor duplicates NLS table parsing.

Optional space-separated DOS program paths execute in order with an empty
command tail and inherited environment, using INT21h4B00. Each path is first
resolved by original DOS INT21h60, so children receive an absolute executable
path even when the command tail uses relative names. Resolution failure stops
the chain. Only successful
settings/readback and successful predecessors permit the next program. Names
must not contain spaces. DOS EXEC errors, abnormal child termination and
nonzero child exits stop the chain. Exit64 rejects numeric syntax; exit1
reports initialization/EXEC failures; a normal nonzero child exit is preserved.
The caller resizes its memory block and keeps only its own stack while waiting
for children; it installs no interrupt hook and does not stay resident.
Build: `tools/build-addon.cmd nlsset`. The setup script selects programs and
configuration; this utility knows no Windows versions, locales or filenames.
