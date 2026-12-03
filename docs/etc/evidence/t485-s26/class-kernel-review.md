# File82: kernel/class.c

Reference: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
Source/XPSP1/NT/windows/core/ntuser/kernel/class.c,
blob1eee60a947dfce9c76531988782d5cdd0dbc4082,
SHA25679598439d9630a9852a221cbe80a5ad3e1437e27ddcc8cae79d3ab2bcaa052f0.

Starting non#error13points/1488lines. Local candidate12points/1487lines:
one entire parameter-spelling point restored (-1point/-2lines), plus one
diagnostic reset (+0points/+1line). Raw1542->1541lines; three original excluded
conditions retained. Product delivery passed; see [P36 receipt](p36-result.json). No original guest changes.

## Actual ownership and original-first checks

The real class is registered by RegisterClassExA in
src/compat/wow_class_words_binding.c. Unregistration calls UnregisterClassA
before detaching metadata. The host USER owner controls native windows,
class clones, cursors, brushes and native CPD tokens. The worker retains WOW
procedure/menu identity and an enrolled-window count; it does not own host
kernel CLS, THREADINFO, desktop pools or USER handle-table entries.

The existing C functions xxxRegisterClassEx, _UnregisterClass, GetClassPtr and
_InnerGetClassPtr preserve original decision ordering with explicit finite
contexts. Register/remove/lookup compile profiles use different typed metadata
views, not interchangeable native kernel pointers. Their implementation providers
are the existing native publication/destruction boundaries and original lookup.
No new provider, queue, callback registry or state machine is introduced here.

Actual compiler counterchecks under all three product profiles reject the
unchanged original file. Its unqualified precomp.h finds WOW32's unrelated
precomp.h in the current search order; that failure alone is not evidence that
each omitted function must stay omitted. A second check gives the complete
original bodies the restored USER declarations, with no register/remove/lookup
replacement macros. It still rejects kernel-only types, tags and desktop/process
state, including tagTHREADINFO::ppi, rpdesk and tagDCE::hdc. Source inspection
below identifies each independent missing provider or kernel-object contract.
These are compile/integration counterchecks, not runtime failure claims.

## Complete omitted-unit dispositions

| XP unit / original line | Specific original dependency and current owner |
| --- | --- |
| ClassAlloc178, ClassFree196 | DesktopAllocAlways/DesktopFree or quota-tagged USER pool; allocations belong to a kernel PDESKTOP. Host USER allocates the real class through RegisterClassExA. HeapAlloc cannot provide the original desktop allocation contract. |
| ValidateAndLockCursor215 | HMValidateHandleNoSecure and Lock on kernel PCURSOR. Public cursor handles are validated/owned by native class registration; a public HCURSOR is not a PCURSOR. |
| InternalRegisterClassEx249 | PtiCurrent's process/desktop, versioned kernel atom names, desktop allocation, object locks and class-list publication. Native publication is RegisterClassExA; the worker adds only WOW metadata. Running this allocator in addition would not register a host class. |
| _GetWOWClass632 | PtiCurrentShared, UserFindAtom and matching/cloning kernel classes by rpdeskParent. Host USER owns desktop clones; finite worker metadata has no kernel desktop identity. |
| _GetClassInfoEx694 | Kernel CLS/THREADINFO, PCURSOR flags and GetCPD/MapServerToClientPfn. Existing query calls GetClassInfoExA then restores enrolled WOW procedure/menu identity. Restoring the kernel body requires inaccessible native class/CPD objects, not merely its declarations. |
| _SetClassWord875 | GETPTI(pwnd)->ppi access check and writes to every kernel CLS clone's extra storage. Host class-word APIs own that storage; worker guest CLS is a projection, not this allocation. |
| xxxSetClassLongPtr922 | Same native process ownership and clone writes, plus xxxSetClassData. Native class setter boundary owns mutations; do not write host kernel-private layout through a projected CLS. |
| UnlockAndFreeCPDs1111 | HMIsMarkDestroy reads USER handle-table flags; HMMarkObjectDestroy/Unlock manage native object destruction. Existing native CPD resolver does not expose an object to mark/free. |
| DestroyClassBrush1147 | PpiCurrent/system class lists, SYSHBRUSH and GreDeleteObject. The final native UnregisterClassA owns class brush retirement and sharing. Independent duplicate brush deletion would cross that ownership. |
| DestroyClass1225 | Recursively frees clones, atoms, pool menu storage, DCE, cursors, CPDs and desktop allocations. Native UnregisterClassA is the real owner and may fail; worker metadata detaches only after success. |
| GetClassIcoCur1316 | Accepts a kernel PWND/CLS and returns PCURSOR, explicitly for the kernel-to-client conversion described above the function. Current public getters return HICON/HCURSOR. The current lookup view has no PCURSOR members; changing it into an opaque cast would not restore the API. |
| SetClassCursor1350 | Kernel HMValidateHandle, Lock, xxxSetClassIcon and iteration of desktop clones. Native class setters already own these objects; public handles cannot satisfy the kernel-pointer contract. |
| xxxSetClassData1420 | Kernel object locks, client/server procedure mapping, CPD, pool menu capture and native clone propagation. The existing native class setter boundaries preserve host ownership instead of modifying kernel records. |
| ReferenceClass1668 | Desktop clone allocation and object locking; original first branch alone is insufficient for other desktops. Host USER manages its window/class references; the worker's association count only tracks enrolled WOW windows. |
| DereferenceClass1760 | Mutates base/clone counts and destroys the last clone through DestroyClass. Worker reference release does not own host class clones. |
| DestroyProcessesClasses1795 | Drains kernel process class lists through void DestroyClass. Current native cleanup must retain a registration on UnregisterClassA failure; the original loop has no native failure contract. |

No function above is retained as an omission merely because it has no current
caller. Their original object/service contracts are the modern-host boundary;
adding declarations or false-success services would not restore those contracts.
The original _WIN64 setter, FE_SB allocation arm and DBG diagnostic arm remain
explicit #error exclusions under their original conditions, not new guards.

## Point dispositions and minimization

- X07917: the original kernel precompiled-header composition cannot be replaced
  by the unrelated WOW32 precomp.h. Keep explicit existing class bindings.
- X07918/X07922/X07925/X07926/X07927/X07928: preserve the existing three finite
  compile views and original diagnostics; no extra selection framework added.
  Omitted units are individually explained above. The detached DBG ending
  lacked its original line1211 mapping; add that one reset, not a new exclusion.
- X07919: C-owned helpers initialize original CLS atoms, copy original menu
  pointers and publish unregister output only after successful native removal.
  B may not directly dereference the original private layout. No helper removed
  solely because its body is small; no algorithm moved out of the mirror.
- X07920: restore original LPWNDCLASSVEREX parameter spelling. The register
  binding already contained an unused LPWNDCLASSEX alias to WNDCLASSEXA;
  rename that alias to the original private parameter name. The actual parameter
  remains the same native ANSI request pointer; no extra type body or allocation
  is introduced. This does not claim native WNDCLASSEXA contains XP's trailing
  lpszClassNameVer. Version resolution remains in the original client and native
  registration boundary, exactly as before this change.
- X07921/X07923: explicit per-invocation contexts supply current task/list and
  register/remove operations. Removing them would require ambient mutable state
  or access to native kernel THREADINFO; neither is a simpler equivalent.
- X07924: keep failure propagation from native class destruction. Original void
  DestroyClass cannot fail this way; returning success on failed UnregisterClassA
  would transfer menu ownership and remove a live registration incorrectly.
- X07929: complete trailing kernel object/clone units enumerated above remain
  outside the native owner boundary. Do not replace them with no-op stubs.

Three actual product-profile compiles pass after the parameter restoration.
293 matched nonblank original lines have correct diagnostic mappings after the
DBG correction. Evidence: build/t485-s26/p36/{counterchecks.cmd,original-*.log,
current-profiles.cmd,current-*.log,line-mapping.json,final-census2/}.
Cached product build0,dual26,three class gates and real SOL Options passed.
Residual points remain pending decisions; source classification is not approval.
