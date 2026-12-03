# T485 S27 P24: original class recovery and addon relocation

Final cached build and dual publication passed; five native class fixtures and three actual Win16 flows passed. Addon publication, four relocated wrappers and all four launcher profiles passed. Commit/push is the final step.

## Scope and measurements

DIR188–197: ten complete files reviewed in fixed order. Four mirror files changed plus one autonomous class-client precomp binding (five production files). No guest change. Fixed XP SP1 commit a2f6d7c93aa4f11efc51147566d5961c59a8ef89; raw bytes sensitive, only proven original #error arms excluded, #line/EOF/newlines included. Admission denominator remains 237; ten reviewed files are not ten modified files.

|DIR|File|Before points/lines|After points/lines|Delta points/lines|
|---|---|---|---|---|
|188|src/non-mvdm/public/sdk/inc/nt.h|10/34|10/34|0/0|
|189|src/non-mvdm/public/sdk/inc/nt_vdd.h|2/4|2/4|0/0|
|190|src/non-mvdm/public/sdk/inc/ntexapi.h|14/269|14/267|0/-2|
|191|src/non-mvdm/public/sdk/inc/ntpsapi.h|30/248|30/238|0/-10|
|192|src/non-mvdm/public/sdk/inc/ntregapi.h|6/20|6/20|0/0|
|193|src/non-mvdm/public/sdk/inc/ntrtl.h|13/132|13/130|0/-2|
|194|src/non-mvdm/public/sdk/inc/nturtl.h|8/99|8/99|0/0|
|195|src/non-mvdm/public/sdk/inc/vddsvc.h|10/22|10/22|0/0|
|196|src/non-mvdm/windows/core/ntuser/client/btnctl.c|13/69|13/69|0/0|
|197|src/non-mvdm/windows/core/ntuser/client/classc.c|1/259|1/51|0/-208|

Batch: 107 points/1156 lines → 107/934; delta 0 points/−222 lines. Whole inventory 1417 non-guest files, 879 byte-identical, 1186 identical after exclusions, 231 different, 1732 points/32674 lines. Relative to P23 counts are unchanged except −222 lines. Guest 1746/1746 byte-identical. S27 after this batch: 197/237 files, 40 remaining; audited initial points 1526/1809, 283 remaining. Cumulative reduction 77 points/422 lines. These audit progress counts are distinct from remaining live inventory and delivered verification status.

## Restored original units and retained boundary

classc.c: restore complete original _GetClassData, _GetClassLongPtr and _GetClassLong under its original _WIN64 conditional, including original comments and intervening source. The old conclusion that three providers were missing is obsolete: original procedure mapping is now linked by obj_opennt-user_window-procedure-map_obj; GetCPD already delegates through the existing client wrapper. Existing SFI_GETCLASSICOCUR slot now binds GetClassLongPtrW in class-client/precomp.h. No new function, callback, state or copied class-query algorithm. X07622 remains one point: old XP86–343 omission shrinks to XP294–343 GetClassWord; 259→51 lines. It is partial restoration, not closure of the point.

The remaining public GetClassWord body assumes original private CLS class-extra storage immediately after the object and atomNVClassName initialization. Modern USER owns class extra words and native class identity; the borrowed projection does not supply this allocation/layout. Its native boundary remains. Adding empty fields or a second class cache would not restore the original contract. The restored internal units use existing original maps and service binding, so they need not share this omission.

ntexapi.h: remove two overwritten #line directives; 269→267 lines. ntpsapi.h: remove ten; 248→238. ntrtl.h: remove two; 132→130. No declaration/API removed or new exclusion created. Final retained directives still establish the correct logical position before substantive tokens. Diagnostic mapping does not justify underlying omissions; each remaining omission has separate external ABI evidence below.

## Whole-file necessity conclusions

- nt.h: actual SDK Windows/winternl types own host API layouts (CONTEXT, exception records, image records, security/object/memory/power enums and loader/event structures). Original header aliases overlap those external declarations. NT_INCLUDED placement must not suppress platform winnt declarations. Scoped import modifier handling binds locally implemented RTL routines without changing unrelated host imports. No omission justified by lack of callers.
- nt_vdd.h: original ntvdm import-library decorated symbols independently require WINAPI VdmMapFlat. CCPU must select actual map/unmap/cache functions instead of x86 hardware no-op macros because guest linear mappings and LDT descriptor writes are not host identity pointers.
- ntexapi.h: eleven omitted complete system-information type units are already defined in the actual SDK; original Nt signatures remain with only conflicting import modifiers removed. Individual restoration controls included actual DEM compilation, not only narrower WOW contexts. No second type universe introduced.
- ntpsapi.h: platform owns PEB/TEB, thread/process information, quota/job and related structures. Post-process callback NTAPI matches host ABI. Original NtCurrentPeb macros cannot replace the private environment carrier with the host PEB: retained RTL environment algorithms allocate/free/replace their own environment. No host PEB mutation or duplicate scheduling model introduced.
- ntregapi.h: two SDK-owned registry type groups and four native import-modifier collisions remain; original function signatures retained.
- ntrtl.h: native RtlFirstEntrySList ABI, macro-safe memory declarations, SDK secure-zero implementation, process parameters and message/version structures are external provider boundaries. Two intermediate line directives were not required by these boundaries and were removed.
- nturtl.h: modern synchronization, heap and SxS APIs own critical-section/activation-context layouts and enum definitions; original conflicting units cannot coexist in the same translation unit. Original independent aliases and other declarations remain.
- vddsvc.h: explicit conventions on ten register setter groups match original import symbols, not merely current adapters. Blanket /Gz would change other original exports; retain precise ABI declarations.
- btnctl.c: native atlas bridge preserves original button drawing and style table. WM_NCDESTROY clears spwnd although deferred invocation storage remains alive. Synchronous colour/check/radio notifications may destroy the HWND; existing guards preserve DC release, neighbour ThreadUnlock and avoid sending or drawing through dead state. Memory retention is not proof the window still exists. Original private kernel OEM atlas cannot be read from modern USER.
- classc.c: original internal query composition restored as above; retain only native public GetClassWord boundary. The earlier broad three-provider omission rationale is explicitly superseded.

## Evidence and verification requirements

Source evidence: parallel-dir188-192/review.md, result.json and line-proof.json; parallel-dir193-197/review.md for headers/buttons only; classc-rejudge/review.md and result.json supersede that review's obsolete class conclusion. Current hashes, original blobs, exclusions and raw counts are recorded in review-data.json. Ledger candidates preserve all stable IDs and approval statuses; six unchanged files receive a review note, not implied new approval. No historical zero-size row is removed. Pending residuals remain pending.

Final acceptance must use the actual P24 cached product build, dual-position published hashes, existing native class registration/query and WOW UI tests, with appropriate existing ABI/header consumers compiled. This draft does not report those as passed. No Full is claimed or requested solely for this five-file batch. Source checks do not substitute for the class linkage/runtime verification.

## Final verification and addon integration

The first class compile exposed missing private XP winuser.w constants, now supplied with original values in the existing class assembly header. No class algorithm changed. The initial fixture link used a stale page-native object because this batch script omitted the existing worker lifecycle-inputs prerequisite; restoring that prerequisite fixes the test setup without changing shared production/test providers. Two installer attempts exceeded original PIF field limits; the final isolated build/a24 fixture passes unchanged assertions. All failures are retained in build/t485-s27/p24.

The owner-requested addon migration moves19 files into win95-drv. Five ASM and two include inputs are byte-identical; three accidental CRCRLF conversions were removed. Four wrappers now resolve the additional directory level. CMake source/receipt paths, manifest source paths and current README links follow the new location. Final five driver binaries remain byte-identical to HEAD; no guest driver algorithm changes. Existing WIN.CMD/APPLY consumers use stable release filenames and need no behavior change. Four wrappers reproduce published hashes; isolated dynamic four-profile configuration and negative cases pass. [Move identities](p24-addon-moves.json), [receipt](p24-result.json).

Final3163 mirror source hashes and26 published host-image hashes match. This batch has five content-modified production files since P23 Full; directory-only addon moves retain source and binary identity. No new Full is required. Restored internal class routines are compiled/linked; runtime class and UI checks validate existing consumers, not proof that every restored uncalled branch was dynamically exercised.
