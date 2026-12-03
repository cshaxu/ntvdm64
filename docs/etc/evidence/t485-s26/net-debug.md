# S26 files12–14: Netlib debug and memory line extents

Fixed XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89; measured with
the unchanged byte-sensitive nonerror scanner. Build evidence under
build/t485-s26/net-debug includes originals, restoration scripts, per-file
measurements and original/excluded arm correspondence.

| File | Original points | Before points/lines | After | Original error arms |
| --- | --- | --- | --- | --- |
| ds/netapi/inc/debuglib.h | X07388–X07389 | 2/2 | 0/0 | 1 |
| ds/netapi/inc/rapdebug.h | X07390 | 1/1 | 0/0 | 1 |
| ds/netapi/netlib/memalloc.c | X07391–X07405 | 15/19 | 0/0 | 7 |

Each point is an added line-number directive compensating for an excluded
arm's shortened physical extent, or a redundant reset. Preserve every original
conditional boundary and existing error directive. Restore the original arm
length using empty lines, then remove the directives. Every retained byte,
including line endings and EOF, equals its fixed original at the original
physical line. No debug branch is enabled; no memory algorithm is changed.
All nine exclusions pair exactly, unresolved0. No residual decision remains
for these files. The files are nonerror-identical, not byte-identical.

This is formatting/line mapping work, accumulated under the owner's batching
rule. No new build/runtime result is claimed.18points/22lines are locally
restored awaiting the next substantive batch delivery. Original files.csv
remains the admission snapshot; s22-files.csv is updated to current hashes.

Progress14/99 files,84/881 original points reviewed plus4 replacement points;
30restored delivered,18local restorations,40pending decisions,797unreviewed.
Current non-mvdm273files:163byte-identical,179nonerror-identical,94different,
837points/30275lines. Cumulative local reduction44points/2645lines;
delivered26points/2623lines. Original guest remains unchanged.

## Final P5 verification

[Receipt](p5-result.json): cached full build, dual26 identity checks,
original Enum2/3 controlled cases, actual NetServerEnumEx DLL binding and
real DOS redirector integration passed. No main integration. Earlier pending
text records audit-stage chronology, superseded by this verification.
