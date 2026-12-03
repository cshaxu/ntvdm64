# Files68 and71-73: original line restoration

Pinned XP SP1 raw blobs and hashes are in the main files register and
build/t485-s26/p28/census. No guest source or binary changed.

| File | Nonerror before -> after | Raw before -> after | Excluded arms | Matched logical lines |
| --- | --- | --- | --- | --- |
| globals.h68 |2/2 ->0/0|5/20 ->4/26|3|151|
| lboxctl1.c71 |2/2 ->0/0|3/9 ->1/12|1|1045|
| lboxctl2.c72 |1/18 ->1/6|1/18 ->1/6|0|3161|
| lboxctl3.c73 |6/6 ->0/0|10/19 ->4/18|4|951|

Ten complete points are restored locally: X07786-X07787, X07791-X07792,
X07794-X07799. Original excluded guards and #error remain, with original
body heights; redundant #line insertions disappear. All retained nonblank
original lines retain their original logical positions. Original LF/EOF
remain. These three files become only-error identical, not byte-identical.
Raw excluded-body padding differences are shown explicitly above.

X07793 remains one partially restored point. Original explanatory comments
are restored, while original lines1336-1340 requiring
SERVERINFO.bLastRITWasKeyboard remain omitted. The owner previously approved
this specific omitted RIT filter. The original field represents the kernel
input source, not the currently dispatched message; the B drawing context
has no equivalent native state, and fabricating one from WM_MOUSEMOVE would
not preserve the original meaning. No new input tracker/hook is added.
One #line1341 maps the following original code after that necessary omitted
filter. Line-number preservation is not justification for omitting the filter.
The remaining5deleted/1added lines are pending the S26 residual decision;
this is not counted as a wholly restored point.

The changes are comments/line mappings only, with no behavior or binding
change. They accumulate in P28 until the next complete substantive file.
The unchanged hdata and lb1 classifications have separate per-unit reviews.
