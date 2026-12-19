# T501 S13 C1 removal pre-study

Originally planned for S13, now [S12 P2](../../history/m0-t501-proposal-mvdm-native-host-services-001.md#s12-p2-exit-criteria-for-headers-and-generators).
Side evidence only. S11 was active. No product edit, delivery or
S13 admission. Snapshot taken while HEAD was 8738981f5 with S11 edits.
The hashes in build/t501-s13-prestudy/review/inputs.csv identify the
actual C1 files. Use the review subdirectory, not preliminary root CSVs.

## Physical candidate ledger

| Scope | Lines | Bytes | Evidence boundary |
|---|---:|---:|---|
| Header groups except paired declarations | 33040 | 1246711 | Source graph and isolated syntax projection |
| Header declarations paired with implementation cuts | 10 | 333 | Remove together with source |
| Extra literal RAP macros in remdef.h | 709 | 35408 | Same preprocessed output for 11 consumers |
| public/internal/base/inc/apcompat.h | 225 | 7252 | No include found, pending clean dependency confirmation |
| Five source ranges | 486 | 14786 | Five objects replaced in private WOW32 link |
| Total, no overlap | 34470 | 1304490 | Candidate, not a production deletion |

The physical baseline excluding README is 245 files, 125940 text lines
and 3977623 bytes. The 132 headers have 82721 lines and 2543425 bytes.
Projection is 244 files, 91470 text lines and 2673133 bytes. Headers
alone would lose 33984 lines / 1289704 bytes and become 131 files,
48737 lines / 1253721 bytes. No credit for comments between declarations,
empty conditionals, orphaned build rules or downstream SDK substitutions.
Do not subtract [S12](t501-s12-prestudy.md) independently without
regenerating the inventory. This study does not change C2 or Compat.

No new mirror code is proposed. Physical deletion of XP text usually
does not reduce counted C1 differences. S10 P11 final points on identical
inputs overlap part of ntdef.h L861-872 and the spans containing
ntpsapi.h L176 and ntrtl.h L153. The S11 snapshot had already changed
user.h, usercli.h and userk.h from S10. Rerun the official subset census
after applying actual changes. No exact mirror-point reduction claimed.

## How to make a single reviewable change

1. Freeze the accepted S11/S12 input. Recreate the inventory in a new
   study directory. Never apply old line numbers to different hashes.
   At the last drift check usercli.h and userrtl.h already differed,
   accounting for 723 and 28 proposed lines. Even unchanged files can
   gain external consumers. Refresh roots as well as file hashes.
2. Inventory all declarations and real consumers. Mark references from
   C2, Compat, tools, tests, generated sources, templates, forced
   includes, assembly, exports, resource inputs and both CPU profiles.
   Treat indirection and token pasting as dependencies. Keep each ABI
   aggregate atomic, including aliases, all fields, enum values, packing
   and surrounding guards. Preserve macro remaps of live definitions.
3. Trace from those roots through definitions until no new node is
   reached. Drop disjoint unmarked groups together. A single pass that
   deletes only identifiers with zero references would miss chains.
   In the initial 33201 header lines, 25505 were direct leaves and
   7696 depended only on other unmarked groups. This initial result
   includes 147 lines of apcompat.h replaced by the whole-file entry,
   and four ntverp.h lines excluded from the final plan.
4. In an owned copy, review plan.csv by file and remove approved ranges
   from the end backwards. Apply coupled source and header cuts in the
   same change. Recompute roots after removal. Remove newly empty guards
   and stale source comments only after checking directive balance and
   generator boundaries. No replacement stubs or line padding in product.
5. Compare active preprocessed bodies, object references, ABI layouts,
   generated message and tag values, import and export maps, and
   resource contents. Check generated extractions including
   tools/build/addon/w9xlfn/CMakeLists.txt L105-111 which reads TIME_FIELDS
   by text. Rebuild affected layers and run Large under the normal
   governance rules. Include both CPU profiles, x64 users, addon PIF,
   RAP conversion, class queries, dialogs and actual Win16 interactions.
   A successful link alone cannot establish ABI equivalence.

## Function and data findings

The five paths are relative to src/non-mvdm/windows/core/ntuser.
The ranges include seven functions plus obsolete class tables and glue.

| File | Original lines | Decision |
|---|---|---|
| client/classc.c | 15-292 | Remove afClassDWord, aiClassOffset, INDEX_OFFSET, _GetClassData, _GetClassLongPtr and the Win64 _GetClassLong. Keep ClassNameToVersion. |
| client/getsetc.c | 26-87 | Remove _GetWindowWord only. Keep GetWindowData and the long reader. |
| kernel/getset.c | 28-142 | Remove _SetWindowWord only. Keep extra-word capture and recovery. |
| rtl/winmgr.c | 189-196 | Remove _GetLastActivePopup, preserve the other window geometry helpers. |
| rtl/wow.c | 303-325 | Remove _GetParent, preserve the other WOW menu and hierarchy helpers. |

The apparent call to _GetClassData at client/ntstubs.c L56 is covered
by src/compat/include/wow_class_query_bindings.h L11-21 for the original
query. Preserve that existing binding and check its fixture. Do not cut
the x86 _GetClassLongPtr macro while retaining the old class body.
Review the now orphaned /DafClassDWord and /DaiClassOffset in
tools/build/wow32/units.cmake L57 and the private class-client precomp
constants with that change. These tool lines are outside the C1 count.

The isolated link replaced the five distinct path-qualified objects
in a 215-input x86 WOW32 graph. All 32 public names and ordinals
matched, ClassNameToVersion remained and both renamed data tables
disappeared. DLL file size stayed 881664 bytes. This is not evidence of
binary size savings. Other objects were reused, not rebuilt against
the projection.

## Header and generator findings

The 33050 header lines before RAP and the whole-file entry include
12527 prototype lines, 10696 aggregate/type lines, 9088 macro lines,
675 lines in 80 header functions, and 64 extern lines. Largest files
by initial candidates include ntrtl.h 3616, winddi.h 2243, smb.h 2214,
userk.h 2206, nturtl.h 1579, ntlsa.h 1515, shimdb.h 1290,
ntuser.h 1239, ntexapi.h 1210, kbd.h 1108 and ntsam.h 1094.

- remdef.h has 77 initial and 709 additional non-overlapping literal
  descriptor macro lines. Identical SHA-256 of MSVC /EP output before
  and after the extra 709 on the same projected headers for all eleven
  selected RAP consumers. All eleven /Zs checks succeeded. This does
  not claim identical preprocessing for the entire 34470-line cut.
- No active source or generated include of apcompat.h found. Cached
  Ninja dependency observations also have no hit. Its FIELDOFFSET name
  collision with guest windows.h is not an include. Check clean builds
  before deleting the file. Keep the four ntverp.h candidates for RC
  review. The addon and C2 consume different pif.h files. Test the
  former through the addon target, not only cmdpif.c.
- Do not delete the six apparently unused gaw tables. In kernel/server.c
  L868-886 INITMSGTABLE forms gaw plus the procedure name with token
  pasting. This reaches the dialog, scrollbar, menu, desktop, static
  and IME tables. The held list is not a deletion list.
- Retain msgdef and cscall inputs pending a value-preserving generator
  change. messages.h L12 includes msgdef.h and usercli.h includes
  cscall.h. userk.h L799 includes ptag.h. listmung is shared by
  message-table.cmake and pool-tags.cmake. Pruning rows can renumber
  live entries. Keep ks386.inc and vdmtib.inc for fastwow.asm L46/64,
  callconv.inc for callpr32.asm, and verify strid.mc and common.ver
  via their resource consumers.

## Reproducibility and limits

Local artifacts are in build/t501-s13-prestudy. Under review, inventory.py
produced inputs.csv, tags.csv, graph.csv, headers.csv and functions.csv.
It recorded 31323 ctags items including 651 function tags, 17036 grouped
nodes and 5327 external inputs. Tags are lexical observations, not
unique live symbols. This is conservative source analysis, not a
complete compiler AST or a proof against every computed reference.
The 64 ungrouped function tags and other opaque spans stay held.
The additional held.py review found 815 singleton macro names, 73
variable names, 35 typedef names, two functions and one prototype.
Only the 709 RAP additions received separate preprocessing proof.

- Run Python scripts with python -B from the repository root. Use
  deps.py for cached Ninja dependencies, held.py for the additional
  scan, syntax.py for the temporary mirror, ledger.py then plan.py for
  deduplicated ranges. plan.csv has 5977 rows with hashes, ranges and
  drift flags. cuts.csv has the individual source graph decisions.
  The raw candidate ledger is not an apply script.
- syntax.csv records 119 successful checks of 124. Uncut baseline.csv
  reproduced all five issues. In rest.csv a relative service.h path
  and queue.c test include were corrected in the probe and passed.
  The remaining three isolated fixture invocations still reported
  PLOOKASIDE in wow_user_task_lifecycle_fixture.c and
  wow_init_notification_fixture.c and TYPE_FREE in wow_page_domain_fixture.c
  on both projections. They are not passes. rest.csv adds 25 passes
  including the two corrected cases, pif.csv one. Across the 145
  successful invocations MSVC reported 130 distinct C1 headers. These
  are sample invocations, not 145 independent runtime tests.
- The syntax experiment replaced candidate lines with blank lines
  only in a temporary copy. The source trial uses PRIVATE_LINK=1 with
  syntax.py and the five WOW32 paths, then relink.py. RAP=1 selects
  the extra remdef.h trial. See objects.csv, relink.txt, rap.csv and
  rap.txt. Recheck generated products, ABI and functional gates on
  physically deleted files before declaring them safe.

## Windows SDK substitution after unused ranges

Use the same S11 snapshot and subtract review/plan.csv first. Of the
15822 lines in 18 same-name headers, 6344 are already in that plan.
Only 9478 lines / 244409 bytes remain. The following is incremental
physical C1 savings, conditional on full consumer verification.

| SDK disposition | Lines saved | Bytes saved | Conditions |
|---|---:|---:|---|
| 14 direct candidates | 6194 | 157275 | Identical sampled objects in separate substitution trials |
| kbd.h private subset | 1050 | 36892 | Keep seven lines including five lines of XP declarations |
| winddi.h | 1948 | 42383 | COFF symbol order differs, verify final link |
| vddsvc.h and ntverp.h | 0 | 0 | Calling convention and version conflicts |
| Total incremental | 9192 | 236550 | 15 fewer files, one renamed subset |

| After both projections | Files | Lines | Bytes |
|---|---:|---:|---:|
| Headers | 116 | 39545 | 1017171 |
| All C1 excluding README | 229 | 82278 | 2436583 |

Direct residual lines by basename in the 10.0.22621.0 SDK trial
were ntddbeep.h 62, ntddkbd.h 252, ntddser.h 399, ntddvdeo.h 1291,
devioctl.h 87, nettypes.h 70, nt_vdd.h 305, ntdef.h 1403, ntlsa.h
1506, packoff.h 34, packon.h 32, vdmdbg.h 432, winnls32.h 91 and
wownt32.h 230. Check W9XLFN DLL provenance for nt_vdd.h before
removing the local provider. Do not silently replace a recorded hash.

MSVC 14.43 trials used /Brepro, /showIncludes and selected Ninja
arguments for x86 worker and WOW32, x64 service and launcher. Compare
each unit with the pruned private copy at the same path. The combined
16-provider trial gave 20 identical objects out of 21 and one changed
object, with no new warning codes. This sampled compilation does not
prove all profiles, assembly, resources, linking or runtime compatibility.

- kbd.h directly omitted escaped to the original through
  wow_user_client_view_layout.h L56. Forcing the SDK there exposed
  missing CLIENTKEYBOARDTYPE at user.h L3454. Restoring only XP
  kbd.h L2136-2140 with a guard and SDK include gave an identical
  editec.c object. The experiment forced the SDK path in isolation.
  Rename the private subset and adjust both that include and usercli.h
  so the real SDK include cannot resolve back to the wrapper. The
  estimate uses LF and a normal angle include. Account for any actual
  include edits and guard or Compat costs separately at implementation.
- winddi.h changed wow32fax.c. DUMPBIN /symbols /rawdata /disasm
  showed relocation of the gpfnTermsrvCORIniFile symbol in the symbol
  list and renumbered entries, no displayed instruction or raw data
  changes. Excluding this trial leaves 7244 lines / 194167 bytes.
- vddsvc.h L134 has WINAPI, SDK L244 does not. In vcdex.c the call
  changes from _setAX@4 to _setAX and caller cleanup from 4 to 8.
  Keep required XP prototypes until each function ABI is proven.
  ntverp.h VER_PRODUCTBUILD changes from 2600 to 10011. Preserve
  required product constants independently of the host kit.

Across the 1807 top-level um, shared and ucrt SDK headers, scanning
4367 remaining declaration groups also found 200 groups / 836 distinct
lines in 32 non-matching basenames with identifier hits. Those include
72 groups / 114 lines in 15 headers with matching token sequences.
These can be partial matches or depend on guards. Neither set is added
to the estimate. Check the actual provider before cutting each group.

Local build/t501-s13-prestudy artifacts include sdk.py, sdk_scan.py,
sdk_ledger.py and sdk/ledger.csv, declarations.csv, single.csv,
combined.csv (negative keyboard trial), check.csv, final.csv,
wow32fax.c.diff and vcdex.c.diff. For final.csv set KBD_PRIVATE=1,
SDK_RUN=final and TOGETHER to the space-separated 16 candidate basenames.
The incremental projection counts no new Compat implementation or C2
changes. No official mirror delta was measured. Rebase on the eventual
S13 inputs and rerun the subset census, especially ntdef.h, without
double counting the initial cuts.
