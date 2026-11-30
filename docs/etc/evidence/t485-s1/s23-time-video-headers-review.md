# S23 P50 time and video header review

Ordered files211-218; local source review, not product delivery.
Reference is fixed XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw objects.
[Point identities](s23-time-video-headers-points.json) preserve each original
blob, source hashes, raw/nonerror census and exclusions.

| File under softpc.new/base/inc | Before points/lines | After | Delta |
| --- | ---: | ---: | ---: |
| suplib.h | 2/2 | 0/0 | -2/-2 |
| timer.h | 3/3 | 0/0 | -3/-3 |
| timeval.h | 3/4 | 1/2 | -2/-2 |
| trace.h | 2/2 | 0/0 | -2/-2 |
| vgaports.h | 8/8 | 0/0 | -8/-8 |
| video.h | 7/7 | 0/0 | -7/-7 |
| xt.h | 5/5 | 0/0 | -5/-5 |
| yoda.h | 2/2 | 0/0 | -2/-2 |

Restore original layout outside the existing proved #error bodies. Padding stays
inside those original body extents; no condition or exclusion is added/expanded.
All selected nonblank text remains unchanged. Seven files restore every
nonexcluded original byte and physical position. timeval.h keeps one declaration
replacement on original line57. Original declarations, structures, constants,
comments and unused retained units are not deleted. Numeric #line fragments do
not justify residual differences and are removed where original layout suffices.

## X02297: original host_time provider ABI

Responsibility: the header must describe the actual selected provider's C ABI.
The XP nt_unix.c provider is itself `long host_time(long *)`; its original body
ignores tloc and returns `(long)GetTickCount()/1000`. Current host source preserves
that ABI and body. The XP header instead uses time_t, historically compatible
with long, whereas current UCRT defaults to a 64-bit time_t even for Win32/x86.
The actual product flags do not define _USE_32BIT_TIME_T.

Real compiler evidence under build/t485-s23/p50/timeval-compile.cmd:
the current nt_unix.c compiles with exit0. A build-owned copy changes only its
timeval.h include to an otherwise identical header with the XP declaration;
it fails with exit2, C2371 `host_time: redefinition; different basic types`.
Control and failure logs, candidate and actual product flags are retained there.
This is an original-provider/modern-CRT conflict, not a dependency introduced by
the adaptation. No current CMOS call is claimed: the old register text asserting
one has been corrected. The selected definition and include are direct consumers
even without a present runtime call to this function.

Smallest adaptation is the single declaration matching the untouched original
provider. Changing the global CRT time profile would affect unrelated CRT users;
changing the original provider or adding a wrapper introduces a larger boundary.
No such alternative is implemented. X02297 remains pending owner disposition,
not approved retention. Diagnostic line mapping is not its retention reason.

## Validation and progress

Original-byte/layout assertions pass; nonblank selected code unchanged across
all eight files. Cached full product build, publication and product tests have
not run for P50. Layout-only changes accumulate to the next complete file.

Local reduction31points/31lines; seven newly nonerror-identical files.
Global1340 non-guest files,797 byte-identical,953 nonerror-identical,387 different,
6461points/44828lines (33275removed/11553added). Guest1746 unchanged.
Progress218/429 files,2327/7321 initial points including five coupled points;
4994 initial points remain. Pending506, approved0, unfinished0 within these
eight completed reviews. Delivered reduction1803points/2220lines; local31/31
separate. Next file is keymouse/keyba.c, next Full checkpoint220.

## Final P50 checkpoint

[P50 receipt](s23-p50-result.json) records cached full build0, dual26 verified hashes, source3086/guest1746 identities, UUID-only test derivation, actual controller/PIC90/0 and Full32/32. Earlier local/pending wording records the pre-validation checkpoint. Whole batch restores299points/330lines; cumulative delivered2102points/2550lines. Remaining adaptations are not claimed owner-approved.
