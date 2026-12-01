# S23 MAPEMBED layout review

File344: src/mvdm-host/wow32/mapembed.c. Fixed XP SP1 original relative
path Source/XPSP1/NT/base/mvdm/wow32/mapembed.c,
blob9bddf30a778952f0ce77a3dd5f08a4b9a79f892d.
[Raw-byte and mapping proof](s23-mapembed-points.json).

The only nonerror difference is a numeric#line at original line94, compensating
for one excluded body. Restore that body's original line extent using its
existing#error and blank padding. Keep original conditions, selected source
tokens and all341 retained nonblank line mappings unchanged. Nonerror1point/
1line becomes0/0. Raw2points/14lines becomes3points/20lines; additional raw
padding lies inside the excluded body. No functional code or ABI changes.

No residual pending decision. Format-only change accumulates for the next
complete-file delivery. No build/publication claim yet. Reviewed344/429,
delivered343. Initial6457/7321 reviewed,864remaining; pending914,approved0.
Local global1340files,798byte-identical,1026nonerror-identical,314different,
2670points/39824lines. Batch-1/-1; cumulative5625points/7255lines reduced.

## P83 delivery

Cached full build0,dual26 hashes,Product8/8 and window-borrow,standard-class,
class-procedure passed. [Receipt](s23-p83-result.json) supersedes local delivery
status above.347/429 delivered; batch-9points/-14lines. Three residuals pending.
