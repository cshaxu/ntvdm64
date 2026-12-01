# S23 P77 timer, UMB and Unix bindings

P77 cached full build, dual26 publication hashes and final-package Product
targeted suite passed. [Receipt](s23-p77-result.json).
[Per-file objects, hashes and line/exclusion proofs](s23-host-timer-umb-unix-points.json).

| File | Initial IDs | Nonerror before | Local after | Disposition |
| --- | --- | --- | --- | --- |
| nt_timer.c | X06054-X06067 | 14/14 | 0/0 | Complete layout restoration |
| nt_umb.c | X06068-X06086 | 19/19 | 0/0 | Complete layout restoration |
| nt_unix.c | X06087-X06089 | 3/4 | 1/2 | Two markers removed; Minimal CRT declaration omission proved |

Counts are points/changed lines against pinned XP raw objects. All selected
nonblank non-line-directive text remains unchanged. Original exclusion guards
and error bodies remain; excluded-body blank padding preserves original
physical line positions. It is not a new excluded region. Timer has14 exclusions
and690 checked original mappings; UMB19 and451; Unix2 and344. No mapping mismatch.
Raw differences remain separately recorded: timer28/121 to17/174,
UMB38/729 to36/1342, Unix5/32 to6/48. Padding inside existing excluded bodies
accounts for the raw increases; it is not omitted from the raw report.

No original function, declaration group or data table was deleted in this batch.
Timer and UMB have no remaining nonexcluded adaptation. The original selected
timer scheduling and UMB management code are unchanged.

Unix X06087 deletes the original array declaration for `_sys_errlist`.
The file includes stdlib.h at line17 and uses `_sys_errlist[error]` in
host_strerror. Installed UCRT10.0.22621.0 stdlib.h lines230-231 declares
`char** __cdecl __sys_errlist(void)` and defines `_sys_errlist` as
`(__sys_errlist())`. Restoring the array declaration verbatim therefore expands
it into a declaration of a function returning an array. This is concrete ABI
source evidence, not lack of a consumer. Actual x86 product command from Ninja was used unchanged except build-owned
input/object/PDB paths. Original declaration fails C2090 (exit2); replacing only
that declaration with a blank compiles (exit0). Final source uses that blank,
not a line directive or new shim. X06087 remains pending owner decision.
Logs and exact command are in build/t485-s23/p77; cached product delivery passed.

Local batch reduction35points/35lines. From P76 global3020/40225 to2985/40190:
1340 nonguest files,797 byte-identical,1004 nonerror-identical,336 different.
Cumulative local reduction5310points/6889lines; delivered5310/6889.
Three complete local files,313/429 delivered. Pending866; reviewed6096/7321,
remaining1225. No new functional behavior; final build/publication passed.
No guest, architecture boundary or build-selection change.
