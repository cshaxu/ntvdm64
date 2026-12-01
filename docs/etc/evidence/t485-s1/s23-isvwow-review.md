# S23 ISVWOW declaration review

File343: src/mvdm-host/wow32/isvwow.h. Fixed XP SP1 blob
68b8072b85239a4d2c0d7da2f923f190f6afe3dc; original relative path
Source/XPSP1/NT/base/mvdm/wow32/isvwow.h. Restore its exact raw bytes.
Nonerror1point/2lines becomes0/0; there are no#error exclusions or#line edits.

The sole change added APIENTRY at line23 to WOW32ResolveMemory. XP wmmedia.c
lines184-193 already define that function APIENTRY. Production WOW CMake uses
the /Gz profile for that body and its original precomp.h consumers. Searches
for the symbol found the definition, original export, internal declaration and
declaration fixture, not a production /Gd caller. The fixture's CMake explicitly
replaced production /Gz with /Gd; that artificial context is not evidence that
the production mirror requires modification. Restore the header and remove
only that fixture flag substitution, preserving its strict type assertions.
The original header remains internal; no export/provider algorithm changes.

MVDM-HOST-DIV-342's old retention rationale is superseded. This is a complete
single-point restoration, not an approved residual. Cached full product build,
dual publication and affected ABI/WOW checks are pending. No passing build or
runtime result is claimed here yet. File343 reviewed locally,340 delivered.

P82 local total: -9points/-10lines. Global1340files,798byte-identical,
1025nonerror-identical,315different,2671points/39825lines. Initial6456/7321
reviewed,865remaining; pending914,approved0. Cumulative reduction5624points/
7254lines includes this undelivered batch.

## P82 final delivery

Cached full build0,dual26 hashes,Product8/8,remote-name4/4 and production
ABI compile passed. [Receipt](s23-p82-result.json) supersedes local delivery
status above.343/429 delivered; batch-9points/-10lines. Two residuals pending.
