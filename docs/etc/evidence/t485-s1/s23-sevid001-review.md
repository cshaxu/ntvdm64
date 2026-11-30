# S23 P40: backward generated VGA read rules

## Identity and complete-file result

Ordered file140: `src/mvdm-host/softpc.new/base/cvidc/sevid001.c`.
Fixed XP SP1 blob fc84d966838df06656befcc553281a7e22adde06,
original SHA25677b08a47e90ab64182118de473a1b7f0c921585a5a92acc0454a3b773d542644.
Current SHA2568b602625cd26cb1e694d9252529a7d85dfb38af10b85b92977433bdb6479e1ee.
All3498physical lines remain; there are no#error branches or#line directives.
Raw and nonexcluded difference:25points/50lines,25deleted+25added,
unchanged this batch. No restoration, removal, extraction or new code.

[Individual25point register](s23-sevid001-points.json) follows
X01819-X01843 and original line order. Each one-line difference has an
original-restoration failure, not merely a current-implementation dependency.

## Provider, ownership and necessity

The selected `ev_glue.c` backward reader supplies RAM destination, CPU aperture
offset, count and destination direction in the existing generated ABI.
`evidfunc.c` mode tables select S_2119, S_2122 or S_2123. These consume shared
planes and publish the final latch; they do not start a new guest, change
component ownership or acquire product callbacks.

| Points | Original lines | Actual problem and minimal retained correction |
| --- | --- | --- |
|X01819-X01824 |1166-1228 |Mode0 CHAIN2 backward read uses f(a)=4*(a&~1)+(a&1), with alternating distances1/7 and final8byte-cell alignment. Restoring individual original stride/address/latch expressions fails48-128 of128 cases. Preserve each local arithmetic correction; do not replace the shared plane model. |
|X01825-X01827 |1478-1492 |Mode1 CHAIN2 must preserve scale8 after extracting address/2 and retain its odd lane. Original controls fail112,512 and192 of512 cases. |
|X01828-X01831, X01833-X01836 |1505-1565 |Compare/care high-byte offsets are wrong for the bounded actual updater transition UNCHAINED5/10 to CHAIN2 uniform15/0. Individual restoration fails128 or192 of512 cases. Low-byte offsets retain that observable behavior; they do not prove arbitrary mode1 state ownership. |
|X01832,X01837-X01839 |1532,1577-1587 |Both destination directions need backward source1/7 steps; final latch correction/alignment must select the actual final cell. Original controls fail192 or256 of512 cases. |
|X01840-X01843 |1640-1674 |CHAIN4 original updater supplies scalar0/ff. Original high-byte offsets select zero on x86; individual restoration fails64 or128 of512 cases while current CHAIN4 has0failures. |

Responsibility alone does not prove a particular diff: the point register links
its exact failure as well. The plane-layout requirement has the documented
cross-mode guest evidence referenced by the original control records, rather
than deriving necessity only from a fixture's seeded memory. Each correction
already occupies one changed original-relative expression. No smaller valid
restoration was found, and no equal-complexity shim is introduced.

## Reuse of evidence and limits

Historical control commit2d32ea8b3 used SHA256
2b2fcf93fef5832960ab799fe86c8115fb21db495e6c3fe0414de4d0080eb0b5.
Fresh byte comparison proves its only difference from current is CRLF versus
LF; normalized contents match exactly. The original used by those controls
has the same SHA256 as the fixed XP object. Fresh proof is
build/t485-s23/p40/history-proof.json. Historical controls are not described
as newly run tests. Current provider/table/ABI chain was reread during P40.

Four generated internal-label-call restorations and four ineffective
unchained field-offset restorations were already made in T483 P56 and remain
original here. They are not counted again. In particular, the independent
original unchained mode1 backward string width defect still has512/512 failures
in its historical control. This audit does not label it fixed or all VGA modes
conformant. All surviving25points have bounded proven restoration failures;
this boundary is not used to justify unrelated deleted code.

## Accounting and delivery

This file's points/lines and global totals have zero delta. S23 cumulative
reduction remains1383points/1776lines; ordered140/429files,1843ordered initial
points plus5coupled=1848/7321,5473remaining. Pending465audit+12audio=477;
approved retained0. Non-guest1340files,800byte-identical,888nonerror-identical,
452different,6832points/43938lines(deleted32337,added11601).
No guest source or binary changes; all1746guest hashes remain original.

The140file checkpoint requires cached full build, dual publication, Full,
commit and push despite this file needing no source change. The P40 receipt
records actual outcomes; prior P39 runtime checks do not substitute for Full.
CVIDC real-provider fixture remains a targeted complement. Architecture review
finds no new ABI, provider, dependency, condition, queue or state machine.
