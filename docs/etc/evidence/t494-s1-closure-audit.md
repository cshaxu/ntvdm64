# T494 S1 P3 original host closure decisions

## Closure and scope

Keep the original XP SP1 DOS/DEM, CCPU/SAS, DPMI/XMS, SoftPC devices,
WOW16 dispatch, debugger service and VDD/redirector cores in
`mvdm-host`. Keep C1 original providers selected for BASE, RTL, USER
and NetAPI. C1 builds parts of the original surrounding NT stack that
those cores actually call. Keep host resources, path projection, native
window/handle projection and the standalone request and frontend lifecycle
outside the core. Neither guest-facing state ownership nor a host
resource's owner changes when the two happen to be in one PE.

This determination covers the [21 XP source-directory entries](t494-s1-inventory.md#xp-capability-matrix),
the [811 selected core inputs](t494-s1-core-sources.tsv), the [P2 symbol
census](t494-s1-core-symbol-boundary.tsv), and the two images with
additional named exports. The worktree baseline is `ba94a7198`, the
fixed XP SP1 source is `a2f6d7c93aa4f11efc51147566d5961c59a8ef89`,
and the published package is `072A06B4-91F0-4023-954E-D83A35BBD23D`.
The existing [37-gate Full receipt](t492-s13-final-verification.json)
applies to that published package. The experiments below used its
matching release build graph and were linked into an isolated build
directory. No candidate was run as a packaged guest, published or
used to qualify a release. No product or guest source changed.

| Component | Baseline | P3 production change |
| --- | --- | --- |
| mvdm-host | 461 source inputs across six images, 1,335 non-excluded mirror points and 6,344 changed lines | 0 points, 0 lines |
| non-mvdm | 88 source inputs across six images, 427 non-excluded mirror points and 26,320 changed lines | 0 points, 0 lines |
| compat | 174 source inputs across six images, 454 tracked paths across the product | No production change |
| Image entry points | 391 total named exports across six core images | No production change |

The final audit classifies all **671** P2 rows and all **170** additional
names. It establishes a practical closure for the selected product and
the measured build. Independently distributed VDD/debugger binaries,
dynamic host providers and alternate compile profiles have narrower
evidence. The report names the checks required to change those interfaces.

## Same-image references

The [per-reference decisions](t494-s1-boundary-decisions.tsv) retain the
same row identity and order as P2. Each row records the actual C2 consumer,
the map-matched owner, the COFF spelling and the family decision below.
The join is a build observation. Keep call, link and runtime necessity
separate. The failed redirector link below shows why absence from the
final public map cannot authorize deleting an archive member.

Counts by action are 31 retain selected original providers, 311 retain
independent host behavior, 158 retain a guest-to-host translation boundary,
166 examine for narrower operations, 3 examine for original providers, and
2 retain the body and test a link visibility change. Totals are 671 rows
from 92 providers. A prospective narrowing is tied to the stated contract
and validation, so it supplies no automatic removal authorization.

| Family | Rows | Decision and concrete check before narrowing |
| --- | ---: | --- |
| CRT | 22 | Keep A's selected formatting/scanning ABI. Preserve the original call sites. Retire the local CRT glue only with equivalent x86 varargs, return values and formatting for the selected toolchain. |
| C1BASE | 18 | Keep 3 original RTL environment references, 8 NTSTATUS translations and 7 original BASE VDM references. `cmdenv.c` still builds guest environments. The original VDM request shape survives through the standalone transport. Native OS BASE cannot own this project's request or wait handles. |
| C1RAP | 10 | Keep original NetLib and XACTSRV services that consume packed guest data. These are actual C1 providers reached by VDMREDIR. The trimmed-archive negative control below also verifies a separate link dependency. |
| C1USER | 3 | Retain original `DrawStateA` and character conversion. These are already reached C1 bodies. The WOW export experiment targets declaration linkage without replacing those bodies. |
| RTLSTATE | 27 | Keep the projected x86 TEB/PEB, environment snapshot, lock and tagged heap ownership as a group. `opennt_support_rtl.c` builds its own projected state and uses the host process heap. Feeding the live modern process structures to historical callers would change what those callers read. |
| RTLPATH | 3 | Review the explicit `Rtl*Directory_U` and path leaves apart from PEB projection. Require exact output units, returned filename offset, short-buffer result and per-drive current-directory behavior. Preserve the selected guest-path mapping at each call site. |
| RTLCRYPT | 3 | Three old NetAPI helpers already dispatch the corresponding host functions with their old argument shapes. Keep the narrow loader and failure contract until the supported host import compatibility is demonstrated. |
| RTLTEXT | 71 | Candidate for reduction only as allocation/conversion/free families. The current counted OEM conversion handles default-character reporting and the UTF-8 OEM case. The paired free routines assume process-heap ownership. Compare status, length, allocation and overflow using `rtl_counted_oem_test.c` and DOS/WOW file paths. A same-named NT export alone proves neither contract. |
| FS | 68 | Preserve guest drive/current-directory mapping, OEM versus ANSI handling, mapped device names and final native I/O. `guest_fs.c` selects the active mapping before invoking Win32, and `ntioapi_facade.c` provides legacy handle/query shapes. Narrow only leaf operations already operating on resolved native paths. Test relative and drive-qualified DOS paths, LFN, short paths, remaps and failed open. |
| BOOT | 9 | Keep the package-root, guest environment, PIF conversion and embedded ROM sources outside BIOS/CPU policy. The original main and DOS config consumers need the selected installation, not the host OS root. Check relocation and DOS/WOW startup before replacing any selector. |
| CMD | 12 | Keep original DOS SVC/command bodies and the existing host child, restart and command entrance bindings. The broker owns admission, completion and wait while the guest may continue running. Check COMMAND environment and standard streams, restart and correct waiter/exit status before changing the return chain. |
| WORKER | 22 | Host thread, wait, termination and attachment lifetime remain outside C2. Original CPU execution and instance semantics remain with C2. Test time-slice wake, blocked input termination, nested execution and final worker retirement before collapsing any helper. |
| MEM | 43 | Preserve guest address/descriptor operations in C2 and the existing typed access, lease and physical backing boundaries. Some B symbols delegate through the CCPU provider. Keep one backend. A new native or C1 reader must match selector, page/fault, stale lease, XMS cancel and DOSX handoff semantics before it can replace anything. |
| VECTOR | 3 | The selected CCPU bindings provide `EDL_fast_bop`, `c_sas_touch` and `c_VirtualiseInstruction` defaults. Check each caller and the pinned CPU40 branch, including unavailable vector behavior. The `xt.c` exact-flags experiment separately failed at legacy `mreg MSW`; it shows why a matching filename or symbol is insufficient. |
| REG | 38 | Keep guest/VDD registry projection distinct from WOW registry handle ownership and native registry resource handling. Test aliases, class and value enumeration, root mapping and close. Direct native handle calls are valid only after the binding has selected a native handle. |
| INPUT | 26 | Keep actual input routing, mouse ownership and keyboard history with current host input lifetimes. C2 still owns emulated guest events, IRQ and vectors. Check CAF, suspend/resume, held key/button release and frontend replacement. |
| FRAME | 65 | Preserve host console grid/graphics/text presentation, real buffer release and title/mode/caret operations. Original display code owns VGA/BIOS behavior. A buffer-free operation and actual presentation switch have different outcomes. Use T492 S7 continuity and real text↔graphics/return gates before consolidating. |
| CONSOLEIO | 10 | Retain fault dialog result, file handle kind, cursor capture and input-wait semantics in the attached host service. Original DOS/SoftPC owns the action after response. Check Ignore/Close and console retirement, plus held mouse behavior on real owner change. |
| DEVICE | 9 | Host PCM and physical printer endpoints stay outside emulated device state. Verify partial transfer, unavailable device and host cleanup before changing boundaries. Existing real WAV and MIDI checks do not establish physical print output. |
| REDIR | 7 | Keep C2 guest buffers and DOS status owned by the redirector, with the bounded native copy/transport adapters outside. Check malformed/stale guest buffer, named pipe I/O and local NetAPI. A public local API does not implement private legacy remote browser transport. |
| USERDISC | 44 | Compare the exact `wow_native_*` and private USER leaves with already-selected C1 USER bodies and public HWND implementations. The B projection converts guest identities and maintains Win16-visible window/class relationships. A call with an already-native HWND can be a candidate only when thread, class/owner and enumeration results stay equivalent. |
| USERMSG | 30 | Preserve C2 dispatch, callback frame lifetime and the original W32 task semantics, with host registration, wait, terminal and native handle bindings around them. Do not restore XP USER-private registration blindly. Verify callbacks during create/destroy, task schedule and callback unwind. |
| USERCALL | 48 | The native-call macros in `wow_user_task_lifecycle.c` centralize mapped handle selection, sequencing and before/after work. Review one shared wrapper contract before individual APIs. `SendMessageA`, `DispatchMessageA`, paint and capture must preserve reentrancy and destruction ordering. Compare against the bounded C1 implementation where present. |
| USERGUI | 41 | Preserve C2 resource/dialog/menu algorithms and the C1 selected USER bodies. B owns callbacks, native slots and translated Win16 structures crossing the boundary. Check modal reentrancy, real callback order, ANSI/OEM resource names and both success/failure cleanup. |
| WOWHOST | 37 | Keep loaded DLL lifetime, host font/GDI, shell, clipboard epoch and OLE projection around original C2 thunks. Prefer existing native system calls at the leaf. Confirm native handles and ownership, then focused Win16 clipboard/print/file/dialog tests. |
| FDISPLAY | 2 | The F display wrappers supply two WOW32 compiled calls and currently leak their decorated symbols. Retain the implementation and change only DLL linkage visibility if approved. The isolated five-object link below tests that boundary. |

## Additional named exports

The [per-export decisions](t494-s1-export-decisions.tsv) retain original
names, ordinals, known importers and resolver call sites. The 34
unwitnessed NTVDM names also have exact tracked identifier locations
in `src`, `test` and `tools`. Declaration, definition, DEF and
ordinal-ledger matches are included deliberately so a reviewer can
distinguish them from executable callers. Third-party clients and
runtime-computed names remain outside this search.

| Action | NTVDM | WOW32 | Basis |
| --- | ---: | ---: | --- |
| Keep witnessed package import | 110 | 0 | Actual named importer from the published package |
| Keep named source resolver | 5 | 0 | Source literal with no package import |
| Keep product task ticket | 0 | 1 | Standalone worker uses `W32TerminateTaskTicket` by name |
| Keep legacy ABI | 6 | 0 | OEM host helper or legacy VDD surface. In particular `VdmFlushCache` and `VdmUnmapFlat` occur in the original architecture-conditional DEF and SDK declarations. They are absent from the selected XP name set for this profile. |
| Review external consumption and ordinal compatibility | 26 | 0 | No observed separate package importer or literal resolver. The source identity and DEFlists alone cannot establish safe unexporting. |
| Candidate research-only removal | 2 | 0 | Only one definition and one private DEF entry per name, plus a successful isolated removal link |
| Candidate compiler export removal | 0 | 20 | Five witnessed COFF directive sources, reproduced and removed in an isolated link |
| **Total** | **149** | **21** | All additional names in the measured image tables |

The 26 names include BASE task notifications, native directory/path
helpers, guest-address and redirector copy helpers, WOW observation/audit
operations, registry/GDI and local thread lifecycle. For each name, use
the exact locations in the ledger to classify local calls versus interface
consumers. Keep an internal function if another translation unit needs it.
Unexporting it requires checking supported extension callers and published
ordinal use. The large WOW page-domain exported set likewise has real
active imports. Preserve guest memory behavior while reviewing operations
in groups, and count a reduction only when it actually shrinks the ABI.

## Runtime provider and missing-path checks

| Connection | Evidence and scope |
| --- | --- |
| DOS and DOSX | Original DEM SVCs, COMMAND, DPMI and XMS dispatch remain reached. Worker composition in `mvdm_standalone_worker.c`, `mvdm_dpmi_binding.c` and `mvdm_vm_executor.c` supplies host services. The native XP V86 monitor is an alternate backend. It would require its own host/kernel contract and adds no supported CCPU guest path by being compiled. No missing supported DOSX dispatch was demonstrated. |
| WOW32 and VDMREDIR | `nt_bop.c` resolves the original named WOW startup/dispatch and VDMREDIR initialization, dispatch and pipe calls. This also explains the DLL-to-runtime dependency across images even where the COFF census has no edge. The optional Enter/LeaveVxDMutex lookup and alternate branches require selected-build proof before any change. |
| NTVDMD and debugger clients | `dbg.c` explicitly resolves all 12 debugger names. Current `ntvdmd-live` exercises the service. Original `vdmdbg` and `vdmexts` are separate, unshipped targets. A named client and a working debug attach/enumeration case would establish their benefit and additional closure. |
| VCDEX, VJOY and registration | The real entry RVAs explain the VDD startup dependencies absent from import tables. Guest `mscdexnt.asm` provides the registration name. `nt_bop.c` resolves extension DLL/init/dispatch strings supplied at runtime, and DPMI `int2f.c` calls VCDEX by name. Shipped device cases establish the declared scope. A scanner or independent VDD binary needs its own fixture and loader/ABI trace. |
| Optional WOW integrations | `wmmedia.c`, `wgprnset.c`, `wkfileio.c`, `wkgthunk.c` and `wow32fax.c` contain runtime provider lookup sites. Keep actual multimedia/printing/WOW callbacks separate from availability of optional providers. In particular the observed fax coordination path does not establish standalone XP fax UI, driver, or service behavior. |
| Guest startup materials and controls | XP setup, PIF files, firmware, guest binaries and standalone launch composition are distinct inputs. Presence in the pinned sources is evidence of an artifact, not an additional host algorithm. Existing package relocation and desktop gates cover the delivered route. |

No additional original host feature reached in P3. For partial upstream
capabilities, the material next proof is a specific, supported workload
and its original host resource. Restoring the XP native monitor or adding
unshipped fax/debugger products would expand a different boundary. An
original restoration claim still needs a candidate link and equivalent
guest result, as illustrated by the earlier `xt.c` compile failure.

## Verified candidates and order

1. **Remove two obsolete NTVDM research exports.** With the unchanged
   worker link inputs, rebuild a control and rebuild with only the two
   names dropped from a scratch copy of the generated DEF. Pin the
   nine other surviving implicit-ordinal names to the published values
   for the candidate. Both links succeeded, from 316 names to 314 with
   no surviving name, ordinal or map-target change. Ordinals 142 and
   146 were empty in the resulting PE address table. The two functions disappeared
   from the candidate map without changing their source. Expect two
   names and 24 function-body lines to be removable on approval.
   The isolated PE was 512 bytes smaller. Non-excluded mirror delta
   would be 0 points and 0 lines. Confirm external-client policy,
   preserve ordinal holes 142/146, and run WOW page-domain, observation,
   debugger and VDD integration against the final packaged candidate.
2. **Remove 20 unintended WOW32 exports at the declaration boundary.**
   Recompile five production objects with their cached build flags
   plus `/DWINUSERAPI=` in an isolated output. Unchanged control link
   matched all 49 published names and ordinals. The first candidate
   yielded 29 names and moved every surviving ordinal. A second
   candidate explicitly pinned all 29 in a scratch DEF. It retained
   all published ordinals for retained names, the same symbol and
   normalized object target for each of those 29 exports, and a
   matching 1,142-entry import set including named/ordinal imports.
   All 20 removed ordinals were empty in the resulting address table.
   The PE was 2,048 bytes smaller. The five source files were unchanged.
   Six previously exported decorated definitions still appeared in the
   candidate map, and 14 no longer had separate named definitions there.
   That distinction is consistent with removing the export roots.
   It does not prove that runtime call routing is unchanged.
   The candidate changes 0 C2/C1 mirror points and 0 mirror lines.
   Before delivery, check the affected internal call sites and
   external compatibility, and run
   Win16 resources, dialogs, drawing, COM and WOW startup/exit.
   Prefer a bounded build definition for the five objects. The scratch
   linker reported existing duplicate COMM export declarations and the
   isolated output filename warning. The packaged DEF should normalize
   duplicates only with the same actual symbol target and ordinal.
3. **Retain the C1 sources and prune one candidate build edge at most.**
   A WOW32 link omitting only the production `probe.c.obj` succeeded
   with all 49 names/ordinals intact, no matching ProbeForRead/Write in
   either map, and unchanged section sizes. The `.text` section differed
   by 1,711 byte positions, so this is a link result with no proven PE
   size saving or runtime equivalence. It would remove one 199-line
   translation unit from the WOW production input list while keeping
   the original C1 source and fixture branches intact. The redirector
   test rebuilt its two archives without three suspected unused
   members. It failed with six unresolved symbols: the two NetpAlloc
   conversions from `copystr.obj`, two RapAuxDataCount operations from
   `xssubs.obj`, and MIDL allocate/free from `packstr.obj`.
   Keep `allocstr.c`, `auxdata.c` and `midluser.c` in the current
   production graph. A future proposal must reduce actual source
   dependencies or verify a supported link-mode change. Retain the
   fixture-only uses. No removal or savings assigned for these three.
4. **Study groups that can reduce outer code without losing original
   behavior.** In order: counted text and matched allocation/free,
   native WOW call/discovery when handle projection has completed,
   then filesystem leaf operations after guest mapping. Require
   contract parity and positive savings before creating a patch.
   Leave the C1 BASE and USER original bodies in place. The evidence
   supports these as narrowly bounded studies, with no measured
   restoration or byte reduction yet.

### Isolated link receipt

| Object | SHA-256 | Result |
| --- | --- | --- |
| WOW32 control | `09a9894e7f783fd6c7ec7e60f74b1bac36a237a9a3055fda5231b3e6e0c60e3c` | 983,040 bytes, 49 names |
| WOW32 unpinned | `53c6c79d0c51aa62e33624156a427368eb224aa42d5b67948e48c979d475f62d` | 980,992 bytes, 29 ordinal moves |
| WOW32 pinned | `60178cf336987d0fc0fa9f8a0de24e0d67d009a31651a38708cae5a8709f8557` | 980,992 bytes, 29 names, zero ordinal moves |
| NTVDM control | `132577278f96bd309f96a3edbc629c149faa9ef87668b59fd8934b97b1cb743d` | 2,407,936 bytes, 316 names |
| NTVDM reduced DEF | `fc530c3f3ba983e676420fdb6c228e9644690bcdcc1e27db5747d5ad8b105d1a` | 2,407,424 bytes, 314 names, zero surviving ordinal moves |
| WOW32 without Probe object | `2bf23e204117068e9d5c37dfc1069547ae037888c440d3b4cecdfec4ceecae43` | No size change, 49 unchanged names/ordinals, code bytes differ |
| VDMREDIR control | `c04b10f9f73bc9c9eef4a8f9138572430f759f8200a941261eb34614d759725e` | Original link succeeds, three-member removal fails |

Reproduce by using the release graph at the fixed revision from
`build/.ninja/msvc-x86-release/{worker,wow32}/build.ninja`. Take each
retail link edge's exact inputs, DEF and MSVC environment, changing output,
map and import-library paths to scratch. Enumerate the candidate and
control PE names/ordinals with `test/integration/observation/pe-image.mjs` and use
`link /dump /imports` for the WOW32 import comparison. For the pinning
tests, assign explicit ordinals to the surviving names from the published
PE. For WOW32 use the five object paths in the [P2 candidate table](t494-s1-core-closure.md#ordered-decision-candidates).
For the VDMREDIR negative control, build scratch replacements for
`original-opennt-netlib.lib` and `original-opennt-xactsrv.lib` retaining
all other member order and substitute those two archives in the VDMREDIR
link. The hashes identify the exact inspected local files. Renamed output
paths and link timestamps can change whole-file hashes on repetition.
