# S23 P87 multimedia layout review

Files374-378 in DIR order. Every initial nonerror difference is a line directive;
there are no changed functions, declarations or data in selected code.
Restore original physical spacing and remove redundant mapping directives.
All selected tokens and original conditional exclusions are unchanged; every
matched nonblank original line maps to its XP line. Original callbacks,
multimedia aliases and synchronization are not modified.

| File | Nonerror points/lines | Raw points/lines | Exclusions | Mapped lines |
| --- | --- | --- | ---: | ---: |
| wmmalias.c | 10/10 -> 0/0 | 20/119 -> 23/172 | 10 | 214 |
| wmmalias.h | 1/1 -> 0/0 | 2/5 -> 1/6 | 1 | 77 |
| wmmedia.h | 1/1 -> 0/0 | 2/33 -> 5/50 | 1 | 231 |
| wmmstruc.h | 1/1 -> 0/0 | 2/13 -> 1/22 | 1 | 113 |
| wmmtbl.h | 1/1 -> 0/0 | 2/3 -> 1/2 | 1 | 17 |

Raw diff growth in some files is blank spacing inside already-excluded original
bodies, not hidden functional changes. Both primary nonerror metrics decrease.
No new conditional frame or exclusion is introduced. Fixed XP identities,
before/after hashes and each original point are preserved in the adjacent JSON.
Build-owned proofs: build/t485-s23/p87/<filename>-proof.json.

All14 initial points fully restored, no residual pending entry. Existing raw-XP
identical wmmedia.c, wmmedia1.c, wmmedia2.c, wmmstru1.c, wmmstru2.c and
wmmstruc.c are not counted again. Final-code build and delivery remain pending.
Reviewed378/429,370delivered,8local. Initial points6826/7321,495remaining;
pending1128, approved retained0. Global1340files,798byte-identical,
1041nonerror-identical,299different,2511points/39647lines.
Batch-48points/-43lines; cumulative5784points/7432lines.

## P87 delivery

Cached full build0, dual26 hashes, three targeted suites and Full32/32 passed.
[Receipt](s23-p87-result.json) supersedes local delivery status above.
380/429 delivered; batch -60points/-53lines;119 residual initial points pending.
