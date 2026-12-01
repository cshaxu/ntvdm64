# S23 P88 control-message review

Complete files in DIR order, fixed XP raw objects. Every mechanical restoration
preserves nonblank/non-line-directive selected tokens and original conditional
#error exclusions. The wole2.c local status macro is also restored to the identical SDK provider.
The wow32.c redundant LPC/provider includes are removed; providers remain included.
Original nonblank diagnostic mappings are verified in the
per-file proof. Raw excluded-body spacing is reported, never hidden as equal.
Source review is not delivery or owner approval of residual adaptations.

| File | XP blob | Nonerror before -> after | Raw before -> after | Mapped lines | Exclusions |
| --- | --- | --- | --- | ---: | ---: |
| wmsgbm.c | 49af3f04e96fff6d72a7a17f221f12fe56a07354 | 1/1 -> 0/0 | 2/21 -> 4/32 | 61 | 1 |
| wmsgbm.h | 5c1649c1f394f7620ebe8fa9cb9da050ff2228e6 | 1/1 -> 0/0 | 2/3 -> 1/2 | 20 | 1 |
| wmsgcb.c | 3f032c86c815fbf6039d40d733908ab5ae7e7b5e | 9/27 -> 5/25 | 9/68 -> 9/97 | 114 | 1 |
| wmsgem.c | 384c1b87c9381898d7782389c7f67a42a902a6c3 | 5/8 -> 3/6 | 5/57 -> 7/94 | 176 | 1 |
| wmsglb.c | f1de367bbeaf8913f3a12141fa994e0bc9e972ef | 5/8 -> 3/6 | 5/60 -> 7/100 | 154 | 1 |
| wmsgsbm.c | 009e35244cee6354458acebdde316dc6be5667ed | 1/1 -> 0/0 | 2/21 -> 4/32 | 90 | 1 |
| wmtbl32.c | 84399c84027385c0252c63adbfa939b9fbf38664 | 1/1 -> 0/0 | 2/4 -> 1/4 | 1192 | 1 |
| wmtbl32.h | 281b27d80bcfdd26ddcb99c8718c92dfd37230c3 | 2/2 -> 0/0 | 4/6 -> 2/4 | 23 | 2 |
| wole2.c | 584fae8bddee0b7803ddb6b3e13ff1c3c1a6b556 | 9/38 -> 4/31 | 9/43 -> 6/37 | 317 | 2 |
| wow32.c | b1246c391d22f03bb2bfbddf5e9f32b086f8d553 | 93/182 -> 14/77 | 95/1329 -> 128/2079 | 1599 | 33 |

## wmsgcb.c residual decisions

- XP line17: Ownership flags shared with the existing call-finalizer; production combo conversion and wow_message_unwind16 consume the same call-local record. No new resource table.
- XP line138: GETPSZPTR can succeed before AddParamMap refresh raises; record successful borrow before the next operation. Existing combo_dir_cases mode3 injects that exact exception and checks the outer mapping remains owned.
- XP line140: AddParamMap can return failure; mark mapping ownership only on success. Otherwise normal or exceptional unthunk removes an outer same-pointer reference. Existing four-mode exact-body combo test covers failure and nested ownership.
- XP line155: Use immutable Parm16 OLDCB_DIR and original guest key, consume flags once. Actual wowhooks.c CallWndProc/filter paths replace mpex.uMsg/lParam from hook output before unthunk; original switch on mutable uMsg can skip release. Existing combo test mutates both fields and checks zero leaks and outer reference preservation. This is synchronous call cleanup, not a second state machine.
- XP line184: Original CB_DIR branch checks current compatibility state and deletes by mutable native lParam without acquisition proof. Reinstating it alongside the immutable-key cleanup permits an unrelated hook-rewritten CB_DIR to delete another mapping. The early owner-specific branch replaces it; FREEPSZPTR is empty in production wow32.h, so its omission does not remove a release provider. No other original switch branch is omitted.

## wmsgem.c residual decisions

- XP line143: EM_REPLACESEL LocalAlloc failure must return converter failure; original logs then returns TRUE with null replacement text. ThunkMsg16/fThunkSucceeded and actual send/hook callers reject failed conversion. Keeping a one-line failure return preserves the original allocator and successful conversion; source control-flow counterexample, not a claimed new runtime test.
- XP line163: EM_SETTABSTOPS STACKORHEAPALLOC uses existing heap fallback; null allocation otherwise reaches getintarray16 with a null destination and positive count. One null check prevents that write and propagates converter failure. No new allocation path or algorithm.
- XP line237: Original allocation tests INT32(wParam)>0 (signed16); original cleanup tests unsigned WORD>0. With wParam=0xffff, allocation is skipped but cleanup can free the unconverted guest lParam. Reuse the exact allocation predicate in cleanup. INT32 macro is signed16 extension; existing STACKORHEAPFREE frees pointers different from the scratch buffer. This is an explicit source counterexample, not inference from adapter dependencies.

## wmsglb.c residual decisions

- XP line158: LB_GETSELITEMS requests an output array through STACKORHEAPALLOC (wstruc.h:26-28). For a count exceeding MsgBuffer, malloc_w can return null; the original converter still returns TRUE and hands USER32 a null output buffer for a positive count. The one-line failure return propagates through ThunkMsg16's converter result and prevents sending that invalid host buffer. Preserve original allocation and successful path. Source control-flow evidence; no new runtime result claimed.
- XP line178: LB_SETTABSTOPS with positive signed count larger than MsgBuffer uses malloc_w; on failure original getintarray16 receives a null destination and positive count. The single null check prevents the host write and reports failed conversion. Original allocator, conversion and cleanup remain unchanged.
- XP line240: ThunkLBMsg16 tests INT32(Parm16.WndProc.wParam)>0 before allocating tab stops, while the original UnThunkLBMsg16 uses unsigned WORD>0. For 0xffff the former skips allocation, leaving the initial guest lParam from ThunkMsg16, but the latter calls STACKORHEAPFREE on that value. wow32.h:473 sign-extends INT16; wstruc.h:30-31 frees non-null pointers unequal to MsgBuffer. Reusing the exact allocation predicate prevents invalid free without a new state variable or cleanup path. Concrete source counterexample; not a claimed runtime regression result.

## wole2.c residual decisions

- XP line309: GetHtaskAliasProcessName needs a separate initialized byte-result count to release its VirtualAlloc buffer on all successful-query exits, including no matching process and absent image name. Original cNameBufferSize holds capacity, so returning it on those exits is incorrect. This single local count serves conversion and common cleanup without another state machine.
- XP line375: Original XP passes ImageName.Length (UNICODE_STRING bytes) as WideCharToMultiByte character count, permitting reads beyond the counted name, and allows the entire destination capacity before writing a terminator at that capacity. The actual wkernel.c consumer supplies a bounded guest-name buffer. Existing RtlUnicodeToMultiByteN accepts bytes and receives capacity-1; actual count bounds the terminator. Keep original query/alias algorithm; no copied conversion implementation. Existing wow_module_alias_fixture exercises full, four-byte and one-byte buffers; final-version run pending.
- XP line397: Returning immediately when a matching process has no ImageName skips VirtualFree of the successfully queried process list. Break reuses the single final cleanup; zero initialized copied preserves original return value. This and the successful conversion break are paired with XP line406 cleanup.
- XP line406: Original successful NtQuerySystemInformation buffer leaks on successful-name, nameless-process and unmatched-process exits. One VirtualFree at common exit releases the exact original allocation, returning the initialized conversion byte count. Original allocation/query failure cleanup remains. No new allocation or lifetime registry.

## wow32.c residual decisions

- XP line22: Declares the synchronous thunk borrow/exception boundary used at XP1244/1288. wow_user_thunk_scope.c owns bounded USER borrowing and restores fWhoCalled/fThunkDDEmsg across nested original thunks in finally. Direct original dispatch has neither the modern private-USER view lifetime nor nested-mode restoration. Keep typed declarations; duplicate provider include at EOF removed.
- XP line37: wow_registry.h binds the original registry calls to the existing per-worker registry projection. Host HKLM is not the portable runtime's registry identity; mvdm_shadow_registry.c open_section/query functions consume package projection and controlled host sections. Removing only this include silently binds different storage, not original guest registry semantics. Preserve original read algorithm rather than moving it to a shim.
- XP line287: Original GdiQueryTable call requires the private XP GDI table ABI. Current native GDI32 does export that name (verified; absence is NOT claimed), but selected Windows SDK10.0.22621 x86 gdi32.lib contains no GdiQueryTable import; repository has no provider/import binding. Direct restoration introduces an unresolved link and initializing this XP ENTRYWOW layout with a modern undocumented table is not a proved equivalent boundary. Existing public GDI/alias binding remains. Minimal present choice is the one omitted call; declarations/original conversion code are retained. Adding a private import/table adapter is not justified merely to remove one diff.
- XP line590: W32Init stores pszSystemDirectory for subsequent guest module/file lookup. system_root.c returns the configured package system directory, whereas GetSystemDirectory selects host Windows System32, which does not contain this package's original guest media. Failure check prevents publishing an uninitialized/partial directory. Same original initialization flow and bounded buffer are retained.
- XP line596: W32Init pszWindowsDirectory must identify the runtime's Windows/package directory; host GetWindowsDirectory names the unrelated modern installation. Uses the existing shared system_root provider, not a second path search. Original failure branch remains.
- XP line675: Capture the original RegOpenKeyEx return code so missing optional WOW configuration can use the original defaults while real errors still fail. This is paired with XP680/682; no new key or registry state.
- XP line680: Closing parenthesis pairs the captured RegOpenKeyEx result at XP675. Necessary syntax for discriminating ERROR_FILE_NOT_FOUND from allocation/access errors; keep as one original call.
- XP line682: A portable modern installation need not contain XP Control/WOW. open_section explicitly returns ERROR_FILE_NOT_FOUND for missing sections; XP would abort W32Init before its existing SharedWowTimeout and compatibility defaults. Only that error continues with null key; other errors remain failure. Original query/default/close flow remains, no synthetic success/key creation.
- XP line1162: Exception filters run before finally/unwind and can run before PTD/stack acquisition. Initialize ptd and vpCurrentStack and record whether the original API stack was established; otherwise passing uninitialized values or restoring a nonexistent frame corrupts error handling. Actual selected W32Dispatch/W32Exception fixture covers phase1 pre-setup and later callback phases.
- XP line1196: Set fStackEstablished only after original current API frame/stack acquisition. Paired with XP1162/1288: the exception path must distinguish failure before setup from a callback failure after it. Existing dispatch exception fixture asserts no stack restore in pre-setup phase and exact restoration in established phases.
- XP line1244: Modern USER private views are borrowed for one synchronous thunk, and nested calls can change original fWhoCalled/fThunkDDEmsg. wow_user_invoke_thunk captures original mode, enters the existing borrow scope and releases/restores in finally. Direct thunk invocation bypasses those required view lifetimes. The original thunk and W32Exception policy remain owners; no queue or replacement dispatcher.
- XP line1288: A callback can leave ptd->vpStack on a nested frame when first-pass W32Exception runs. Passing the established API entry lets the original policy target RET_FORCETASKEXIT at the frame actually resumed; after unwind the handler restores logical and CPU stacks only if established. wow_dispatch_exception_fixture phases5/6 verify pending callback identity and correct kill target, phases7/8 native modal handoff. Original filter alone targets the nested frame. Existing final-version fixture will be rerun.
- XP line2655: W32ExitWowProcess retains original ExitVDM then ExitProcess, preceded by NtvdmAuthorizeExit. mvdm_softpc_event_thread.c waits for the existing server/worker-close owner and accounts for service loss. Direct ExitVDM/ExitProcess bypasses that broker-owned lifetime and can destroy a shared worker before authorization. Reuse the single existing exit entry, no alternate cleanup.
- XP line2947: Four narrow C-owned projections expose original private mode/frame state and original W32Exception policy to B through wow_thunk_provider, bound by wow32-dll-entry-bridge.c. B cannot directly depend on C private layouts under the approved architecture. Exception projection temporarily selects the established API frame only during the original filter and restores pending callback identity in finally. Removing it either breaks the binding or recreates C layout/policy in B. Capture/restore/frame operate existing data, no second registry/state machine. Redundant include removed; original symbols/types retained.

## Status

Reviewed390/429,380delivered,10local. Initial points7003/7321,remaining318;pending1195. Global1340files,798byte-identical,1047nonerror-identical,293different,2401points/39513lines. Batch-98/-124;cumulative5894/7566. Final build/publication/tests pending. Proofs: build/t485-s23/p88/<filename>-proof.json. No original guest change.

## P88 verification in progress

Cached full build and dual-location26 hash verification passed. All five targeted
suites passed: construction, COPYDATA, DDE, module alias and dispatch exception.
The dispatch fixture initially failed compilation due to stale calling convention
and the retired WW.iClass field; corrected only the fixture to current cdecl/XP
layout, preserving all assertions, then retried only dispatch successfully.
Initial failure: build/t485-s23/p88/core-dispatch/build.log; successful retry:
build/t485-s23/p88/core-dispatch-retry/fixture.out. No production change after
publication. Full PID21524 is running; no Full completion or delivery claimed.

## P88 delivery

Cached full build0, dual26 hashes, five targeted suites and Full32/32 passed.
[Receipt](s23-p88-result.json) supersedes local validation status above.
390/429 delivered; batch -98points/-124lines;29 residual points remain pending.
