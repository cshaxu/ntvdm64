# S23 P86 file cache and generic thunk review

Files365-366, fixed DIR order and XP revision
a2f6d7c93aa4f11efc51147566d5961c59a8ef89. No guest changes.

| File | XP object | Nonerror before/after | Raw before/after |
| --- | --- | --- | --- |
| wow32/wkfileio.c | 181c39560c3b010a3d37327f01e677fcac68810f | 12/28 to6/18 | 12/34 to8/26 |
| wow32/wkgthunk.c | 214623420af4f31fdb0859b9e45668f1ef4fd193 | 7/10 to2/4 | 7/65 to10/96 |

Final hashes: wkfileio3d4fa436d65bbe2ed39cb6ee0b8c5741bd01490b4cd5e01c63d1068ca1691cde;
wkgthunk c299bccacde4bac0d5eaed5c37733614989fe5547c12c6175fea63500ea8f058.
Build-owned proofs retain exact originals and before bytes. wkfileio's initial
identity is separately stored as before_assertion_restoration, because the
original diagnostic assertion was recovered before layout normalization.

## File I/O points

- X06598-X06601: restore original extents of the two existing DEBUG exclusions
  and remove unnecessary line markers. Original code and branch selection stay.
- X06605-X06606: restore the original FILE_BEGIN/CURRENT/END ABI assertion,
  including its original #error text and null preprocessing directive. This
  original #error is not a project exclusion and none of its bytes are masked
  from the census. The local measurement explicitly distinguishes original
  assertions from replaced branch bodies. No supported-build behavior changes.
- X06602-X06604 remain three blocks/eight lines. Original FlushMapFileCaches
  stops before the tail; FreeMapFileCache calls FindMapFileCache, which promotes
  a matched node to the head and changes its next link. A traversal that reads
  next only after freeing can revisit/reorder the chain. Keep null-node end
  condition plus captured original successor. Same original list, free helper,
  allocation and handles; no alternate cache. Existing wow_file_cache_test.c
  links the selected cache object, checks1-11 real mapped files, promoted nodes,
  holes, exact close/unmap counts, offsets and repeated empty flush. Its source
  also explicitly records the original skipped-tail behavior.
- X06607/X06608 remain one block/two lines each; X06609 one block/six lines.
  These five DEM exports are implemented in dos/dem/demlfn.c under cdecl,
  consumed by WOW32 compiled /Gz. The original unqualified declarations would
  select stdcall name/stack cleanup. Keep explicit __cdecl, preserving all
  symbols and parameter/return types. Same real build/parent-import boundary
  as s23-export-headers-review.md and s23-wdib-wdos-review.md; no replacement
  API or copied implementation. This is ABI evidence, not unused-code removal.

The two DEBUG exclusions and2002 matched nonblank diagnostic mappings are
verified. Six points restored; six functional/ABI blocks remain pending.

## Generic thunk points

X06611-X06614 and the line-marker portion of X06615/X06616 are removed by
restoring original excluded extents. Three exclusions remain;639 original
nonblank mappings match. X06616's separate marker disappears, while X06615
retains its actual condition change (one block/two lines).

X06610 and X06615 remain two blocks/four lines, pending owner decision.
tools/build/wow32/CMakeLists.txt selects CPU_40_STYLE CCPU and adds
WOW_X86_GENERIC_CALL only for wkgthunk.c; units.cmake and link-order.cmake
compile/link the original i386/callpr32.asm. The i386 symbol also selects
the unsupported historical kernel-VDM WOW header profile (inc/wow.h), so
defining it globally is not an equivalent way to select this helper.

Restoring the original generic conditions under the supported profile would
select the RISC implementation despite the existing x86 assembly provider.
That implementation performs fixed4/8/32-argument C calls and may read padded
arguments even for a zero-argument NULL block; it is not the x86 byte-counted
stack/convention contract. Existing wow_generic_helper_test.c checks cdecl,
stdcall, nested and zero-argument calls, exact ESP/EBX preservation and exception
propagation. The retained two guards select the original assembly instead of
inventing an algorithm or duplicating it in compat. No broad new selector or
runtime special case is added by this review.

These are complete-file local reviews. Final-batch build/publication/tests are
pending; existing fixture source evidence is not reported as a new test run.

## P86 delivery

Cached full build0, dual26 hashes, eight core checks and Full32/32 passed.
[Receipt](s23-p86-result.json) supersedes local delivery status above.
370/429 delivered; batch -77points/-94lines;42 residual blocks pending.
