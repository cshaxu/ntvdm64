# S23 P86: task declarations and memory layout

Files368-370, in DIR order. Fixed XP SP1 raw Git objects and current hashes
are in the synchronized s22-files.csv; mechanical proofs are under
`build/t485-s23/p86/{wkmem.c,wkmem.h}-proof.json`.

## wkman.h: X06694

One nonexcluded block/four lines remains unchanged. RegisterWOWIdle and
BlockWOWIdle are defined by `softpc.new/host/src/nt_eoi.c` under the CCPU cdecl
build. Consumers include wkman.c, wkgthunk.c, wmdisp32.c and wumsg.c under
WOW /Gz. The original implicit declaration would request stdcall names and
callee stack cleanup instead of the actual cdecl ABI. Keep the two explicit
qualifiers, not a trampoline or duplicate implementation. This is one pending
decision, not a newly approved retention. Reuse the existing export/DEM ABI
evidence and final product link; no new test run is claimed here.

## wkmem.c: X06695-X06696

Nonexcluded2points/2lines becomes0/0. Raw4/62 becomes12/96 because original
blank-line layout is recovered inside the two existing excluded arms too.
Original i386 and literal#if0 boundaries and#error texts remain. The selected
memory allocation, release and status functions are token-identical to the
pre-edit product. All108 matched nonblank original logical lines agree.
XP blob934f97da95a34b541f702c3be1669b7fba7427c6.
Beforeaa14f83dda4f5205fdd7e231d47e82acebca18ad05dc9595cc92367539cb3d88;
after7f61902731d647617ffaa3ac65026c3ec855d40d8e504110616026a50deb5a9e.

## wkmem.h: X06697

Nonexcluded1point/1line becomes0/0. Raw2/4 becomes1/4. The original literal#if0
declarations remain excluded, with the same#error. All17 matched original
nonblank lines agree. XP blobda1492627737e1316060f05c98e275da6b432741.
Before78581f59ad0743c6a12ba965f02433a52a8fd35c7184fd22efd721b6d739c515;
afterf933c2ca05cacc6a1040fe84618f9f9fca14774f3d3ad141f4657ab9d13239dd.

These complete the local370-file checkpoint. P86 cached build, dual
publication/hash verification and final-package Full remain required; local
source proof is not delivery. No guest image, allocator or ABI implementation
is changed by these three files.

## P86 delivery

Cached full build0, dual26 hashes, eight core checks and Full32/32 passed.
[Receipt](s23-p86-result.json) supersedes local delivery status above.
370/429 delivered; batch -77points/-94lines;42 residual blocks pending.
