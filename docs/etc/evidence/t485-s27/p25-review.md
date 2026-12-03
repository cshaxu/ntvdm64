# T485 S27 P25 / DIR198 clglobal.c review

Final cached build, dual publication, five native class fixtures, registration contract and three actual Win16 dialog flows passed. Commit/push is the final step. Scope is four production files: clglobal.c (mirror), existing compat/ntuser_rtl_compat.c and two existing headers user-globals/precomp.h and wow_user_globals_binding.h. No build unit, guest code, callback registration table or new component is introduced.

## Corrected necessity decision

The earlier claim that six missing default providers required full USER initialization was incorrect. XP windows/core/ntuser/client/clinit.c lines1166–1223 contain six independent DispatchLocal* wrappers. They invoke LocalAlloc, LocalReAlloc, LocalLock, LocalUnlock, LocalSize and LocalFree. They use no initialization state, original kernel objects or guest-memory service. hInstance is deliberately ignored in every wrapper; realloc ppv is also deliberately ignored. Their exact symbols/signatures/bodies remain valid native host primitives. A failed link before supplying these independent units did not prove their omission necessary.

Restore original pfnLocalAlloc, pfnLocalReAlloc, pfnLocalLock, pfnLocalUnlock, pfnLocalSize and pfnLocalFree globals and initializers. Place the original six bodies, with fixed-source path/line attribution, in existing ntuser_rtl_compat.c already owning native local heap support. This is restoration of previously absent independent original code, not transfer of a mirror adaptation or duplication of a guest allocator. Existing WOW edit callback bindings remain separate and authoritative for Win16 calls; user-globals/precomp does not include their macro binding header. Preserve original deliberate casts and ignored arguments rather than invent a new ppv output contract.

The original w32err.h supplies ALWAYSZERO. Move that prerequisite into the existing user-globals/precomp context, removing the mirror's extra include/#line pair without duplicating the union definition. All other original text is retained. Existing #error arms and their original conditions stay unchanged; no blank padding hides differences.

## Remaining four points

Two diagnostic anchors follow excluded original conditional bodies; their representations remain accounted for and are not proof for omitting functional source. The complete USERAPIHOOK guah table remains omitted: its private original real-procedure/hook loader/count/unload providers are not modern USER32's exposed ownership, and populating names with unrelated public APIs could recurse or change hook lifetimes. The existing registration block still exchanges typed original WOW callback structures, maintains the guest-visible shared view/class map and XP target build identity. Actual DLL attach invokes its eight callback registrations. No second state machine or alternate callback table was added by this restoration. Remaining IDs and prior approval status must remain; this correction does not approve new residuals.

## Metrics and scope

Final-census-asserted clglobal 6 points/163 lines →4 points/154 lines: −2 points/−9 lines. These are byte-sensitive non#error mirror differences against fixed XP a2f6d7c93aa4f11efc51147566d5961c59a8ef89, not source line counts. The original helper58 lines newly restored in compat are not mirror diff reduction metrics. Non-guest inventory measured1730 points/32665 lines. File totals remain1417, byte-identical879, after-error identical1186/different231. Guest1746 original-byte-identical remains unchanged.

S27 after DIR198:198/237 files reviewed,39 remain;1532/1809 initial admission points reviewed,277 remain. Cumulative reduction79 points/431 lines. Initial admission237 remains fixed. Audit counts, current residual inventory and delivery state are separate.

## Required actual verification

Root must compile/link real user-globals and ntuser_rtl_compat under selected x86 WINAPI profile, publish matching final package and run existing scoped Local* default checks plus WOW callback/lifecycle controls. Exercise fixed and movable allocations via original global pointers, lock/unlock/size/reallocate/free, including ignored hInstance/ppv behavior. Never use a test that invents a requirement for realloc to write ppv. Existing registered Win16 edit behavior should remain unchanged. No Full is newly requested for this one-file mirror batch.

Evidence: parallel-dir198-202/clglobal-restore/review.md/result.json/clinit.c.xp; p25/ledger-census; four candidate registers and input hashes in p25/ledger-candidates. The broad prior clglobal review is superseded only for the six-provider and include-composition findings, not rewritten as if it had always reached this result.
Restored IDs are X07628 and X08311. They are verified-delivered zero-size historical rows and are removed from pending decisions. Remaining X07626/X07629/X07630/X07631 retain approval status and are re-aligned. Exact new source body was verified against original clinit1166-1223 after newline normalization; only the candidate attribution endpoint was corrected from1224 to1223 in the final compat file. source-check.json records this harmless candidate hash difference explicitly.

## Final delivery evidence

The extended existing class fixture calls all six real default pointers. Fixed/movable allocation, nested lock counts, size, preserved data through realloc/free and ignored hInstance/ppv checks pass, errors0. Existing class contracts remain green. Actual SOL Options and WINMINE Custom/Best Scores all pass on final P25 package. Existing registration ABI check passes. All3163 mirror source hashes and26 publication hashes were rechecked. Nine content-modified production files since P23 Full, so this ordinary batch uses targeted verification. No unchanged Full rerun. Side-session installation tools remain excluded.

Restored original clinit.c units retain the source notice: Copyright (c) 1985 - 1999, Microsoft Corporation. Attribution and exact bodies are recorded in [receipt](p25-result.json). Restored X07628/X08311 are now delivered zero-size history, removed from pending; remaining four points retain their prior decision status.
