# T494 S1 P4 source-component closure

## Result

The research root is the production source in `src/mvdm-host`.
The closure follows selected original files and their direct dependencies
through `src/non-mvdm`, `src/compat` and the A libraries. Worker,
frontend and broker composition remain outward-facing consumers or host
service providers. Their product sources do not become core sources
through co-linking. The source inventory supplements the [P3 ABI audit](t494-s1-closure-audit.md).

The selected profile is x86 CCPU40 retail at main `affb40dd5`, using XP
SP1 `a2f6d7c93aa4f11efc51147566d5961c59a8ef89` for comparisons.
The six linked graphs are NTVDM, NTVDMD, WOW32, VDMREDIR, VCDEX and
VJOY. A separate DLL's import library is a terminal in a link graph.
Analyze the DLL's own source graph separately. Exclude order-only
Ninja edges and test/diagnostic aliases. Keep generated units and
resources identifiable.

There are **836 compiler actions**, **820 distinct inputs** including
seven generated C files and two resource scripts, and **823 distinct
C compiler actions** after deduplication by graph and object. The 823
syntax-only MSVC replays all completed, with the same repository file
read sets as the selected compile records. Resource and assembly inputs
use the recorded compiler dependencies, separately from the C include
nesting replay. The prior 811 count omitted those two resource scripts
and seven generated C files. All 811 inputs reconcile.

## Source inventories and dependencies

| Core component | Compiled source | Resource script | Other files read by a compiler | Other tracked files |
| --- | ---: | ---: | ---: | ---: |
| `mvdm-host` | 461 | 1 | 449 | 163 |
| `non-mvdm` | 88 | 1 | 141 | 115 |
| `compat` | 174 | 0 | 255 | 25 |

The [1,873-file role ledger](t494-s1-source-ownership.tsv) records each
tracked path in these three components. The last column above includes
source history, mirror metadata, link-only DEFs, packaged resources,
standalone production routes and fixture/build inputs. In particular
11 of the 25 compat files are C sources compiled by NTSRV or NTVWM.
C1 `srvvdm.c` and `exports.c` enter NTSRV, `listmung.c` generates
WOW tables, and `largeint.asm` and `movemem.asm` enter the RTL
fixture. Use the [13-image evidence and known other roles](t494-s1-footprint.tsv)
before drawing a removal conclusion from a six-image compiler table.

For C2, the selected inputs include 248 compiled files under original
SoftPC base, 51 in SoftPC host, 83 WOW C files plus one WOW resource,
and 28 DOS, 18 host DPMI, 13 redirector, seven XMS, and six debugger
DLL C files. Keep this original ownership. Of the three implementation
files outside this selected C2 route, `genwowit.c` is the historical
generator, `fastwow.asm` is an alternate x86 WOW assembly path, and
`dpmi32/debug.c` is the original debug-side support. Their presence
is not a reason to import or remove production behavior. Verify a
named feature and its actual configuration before widening selection.

| Dependency from C2 | Direct include pairs, including forced headers | Distinct C2 source/header reads, including transitives | Same-image source/symbol references |
| --- | ---: | ---: | ---: |
| `compat` | 237 | 4,127 | 616 |
| `non-mvdm` | 583 | 8,914 | 32 |
| `lib-win32` | 0 | 458 | 22 |
| `lib-softpc` | 0 | 3 | 0 in the C2 symbol census |
| D/E/F product source components | 0 | 0 | 2, both to the WOW32 F translation unit |

The full six-graph result has 1,123 direct cross-component include
pairs and 1,708 grouped compiler-observation rows. No `lib-nxvm`
compiler or same-image provider was observed as part of
this selected C2 closure. The pinned `lib-softpc` PCM facility is
reached through the B Sound Blaster host endpoint. Compiler observations
are in the [unit inventory](t494-s1-source-units.tsv), [direct include
tree](t494-s1-source-direct-include.tsv) and [per-source reached
headers](t494-s1-source-compiler-boundary.tsv). Direct includes mean
observed compiler parent-child paths, including command-line forced
headers rooted at a translation unit. Transitive counts are distinct
file pairs across images, not counts of source include directives.

The [cross-component symbol ledger](t494-s1-source-symbol-boundary.tsv)
contains **1,496** references across the selected graphs. It matches all
671 P2 core references and adds one C2 reference, `win95.c → DrawTextExA`
in C1 `drawtext.c`. Count a row when an undefined selected object symbol
has a named map provider corroborated by the object's definitions or
the mapped LTCG object owner. Two LTCG-only B units
(`physical_mapping.c` and `host_context.c`) were also compiled into
scratch without LTCG and compared to the retained production maps.
That check added no cross-component symbol row. Use the resulting
symbol list as compile/link evidence. It does not prove that every
reference survives dead-code removal or executes at runtime.

Imports, runtime-resolved names, compiler/runtime objects, common
storage and generated glue have distinct evidence. Of the 1,208 C2
object references that matched a non-project map label, 423 are the
named NTVDM image import and the remainder are compiler/runtime
objects or absolute entries. One separate C2 reference maps to
generated `wowit.c`, whose tool belongs to the build. No D/E/F
implementation was inferred from those rows.

## Actual ownership exceptions and repair decisions

| Finding | Source evidence and decision |
| --- | --- |
| **C2→F, two direct display calls** | XP SP1 `base/mvdm/wow32/wkman.c:6518–6542` calls the regular USER32 `EnumDisplaySettingsA` and `ChangeDisplaySettingsA` APIs. The XP USER implementation is in `windows/core/ntuser/client/ntcftxt.h:1300,1488`, selected through `csenda.c:31` and exported by XP USER32. Today `src/wow32-dll/source/wow_class_client.c:11` includes the C1 header, so an F object supplies both definitions to `wkman.c`. Compare the host public API and restore the original import route if it preserves `dmSize`, `dmDriverExtra`, flags, query/change/restore behavior and failure results. If host parity fails, retain the selected original bodies under a C1-owned ANSI client entry, independently of F class registration. Do not import all USER/private CSR merely to compile `csenda.c`. Neither proposal requires rewriting the C2 caller. The P3 export change alone leaves these two source links in place. |
| **A→C1, one accidental symbol binding** | `src/lib-win32/process-image/native_image.c:38` intends the host status conversion but emits `_RtlNtStatusToDosError@4`. NTVDM resolves it to C1 `error.obj`. An explicit static `__imp__` declaration moved the caller's COFF relocation but failed the isolated worker link with LNK2005/LNK1169 because ntdll.lib also provides the decorated thunk. A scratch A-only resolver using the loaded system NTDLL compiled and linked with both affected archives replaced. All 316 NTVDM names and ordinals remained unchanged and C1's original provider stayed in the map. No mirror edit is needed for this design. Before implementation, compare relevant failed-query status mappings and exercise invalid executable/launch cases. The probe did not exercise those runtime outcomes or change any published file. |
| **C1→C2, 11 original WOW OLE API references** | `thoputil.cxx` calls the original WOW pointer, handle, global allocation/lock and drop-file APIs. Origin and input/output ownership remain in the pinned C1 and C2 originals. Keep the original connection under the inter-mirror rule. Shared image placement does not make these F providers or justify a new callback table. |
| **C1→C2, one USER shared data dependency** | The help RTL object reads `gpsi`. The current link resolves the C2 WOW variable set by `UserRegisterWowHandlers`, while original USER32 keeps its `PSERVERINFO gpsi` in `clglobal.c` and upstream WOW32 has its own DWORD of the same name. Treat the selected co-link as a distinct ownership coupling. Before changing it, verify actual address and lifetime from registration through Win16 context help and teardown. Compare restoring C1 ownership and separate C2 registration storage without a second state machine. No blanket exception approval is inferred from the 11 OLE calls. |
| **13 physical B-header→C1 include edges** | These occur in original USER assembly/precomp/layout headers stored under `compat/include`. All 13 were witnessed from C1, C2, F or the generated WOW32 DLL entry. No selected B translation unit reads C1/C2. This is an ownership and placement issue for C-specific assembly headers, not 13 B implementation dependencies. File-local precomp headers should follow their consuming configuration while shared layout carriers require a joint review of C1/C2/F witnesses. Prefer original directory placement and measure include-site mirror cost before relocating. |

## Runtime assembly and the stopping boundary

| Runtime connection | Retained owner and disposition |
| --- | --- |
| Worker → B CPU, DPMI, monitor and video binding | `mvdm_dpmi_binding.c:78–106` fills the B CPU and DPMI interfaces. `mvdm_standalone_worker.c:168–173` registers C2 `mvdm_original_monitor_provider`, `mvdm_original_text_video_provider` and `host_applClose`. These CPU, interrupt, video and teardown algorithms remain in C2. The worker composes them. DPMI also uses the bounded debugger and B WOW page-domain notifications. Keep the authoritative CCPU state and ABI lease semantics. |
| COMMAND and BASE | C2 command/DEM retains guest semantics, with B launch preparation and synchronous host leaf operations. `mvdm_command_binding.c` registers the original `cmdXformEnvironment` and DEM directory provider alongside B input/handle services. C1 BASE calls B's CSR-shaped dispatch, and D `base_rpc_client_launch.c` registers protocol, authentication and connection ownership. Those lifecycle and wait contracts remain with existing providers. Retain the C1 algorithms. |
| VM input and launch BOP | Worker initializes the C2 BIOS slot through B `mvdm_vm_binding.c`. B `mvdm_vm_bridge.c:62–66` handles operation 11 through B `mvdm_vm_ingress.c`, which prepares the request and calls the registered worker executor to return a real synchronous token. This is a real runtime dependence for the additional guest protocol. Keep the worker's executor, frontend and process ownership outside C2. No extra architecture layer or guest patch is required to describe it. |
| Hard error and frontend | C2 `nt_error.c` calls the B hard-error API. The worker registers its F interactive error provider. Caller preserves the original meaning of the buttons. B console state and transport bind to the independent frontend; presentation, input-source ownership and fallback stay with the host product. An unavailable host resource is part of the contract rather than a missing core algorithm. |
| WOW32 DLL attach | The generated entry matches the [32 bind sites and mapped source providers](t494-s1-source-wow-registrations.tsv) in the checked template. Original C1 targets provide USER window/client, menu, OLE and class behavior, and original C2 targets provide thunk/Win16 task/callback behavior. Host project F targets supply additional layout/state adaptation for the selected class/control path. The lookaside critical section maps as common storage and is defined in original C1 `clglobal.c`. Type names and constants remain explicit in the table. A registration is a real runtime relationship even though B has no outer include. Audit F targets separately from glue that registers original C1/C2 functions. |
| Public inter-image and host API boundaries | Keep the original WOW32, VDMREDIR, NTVDMD and VDD runtime loader/API relationships from [P3](t494-s1-closure-audit.md#runtime-provider-and-missing-path-checks). Public DLL API calls remain image dependencies, outside the forbidden-source-edge count. Broker, Run16, Windows native APIs and physical device endpoints remain intentional stopping points. |

The minimal viable component split for the measured profile is C2
original core, C1 selected original surrounding algorithms, B narrow
historical ABI and host resource adapters, and A independent native
primitives. Current B has additional product-only sources that must be
evaluated against their own NTSRV/NTVWM owners. Current C1 includes
selected build tools, resource inputs and original providers not common
to all host products. Those categories cannot be eliminated by a
subtractive pass over the core compiler list.

## Proposed implementation order

1. **Remove the two C2→F display-symbol bindings.** Try real public
   USER32 binding with preserved contract, or move the original
   selected ANSI provider to the original C1 boundary. Verify exact
   providers, affected WOW display behavior and class/resource/WOW
   regression. Keep the C2 mirror diff at zero for the candidate.
   Measure any C1 mirror change before approving a new build entry.
2. **Remove the accidental A→C1 bind.** Start from the successful A
   lookup experiment and its failed static-import control. Reuse an
   existing A native resolver if available. Preserve scheduler and
   launch error ABI across NTVDM, Run16 and native consumers. This
   requires zero mirror changes and preserves the C1 error table.
3. **Restore the USER shared-data ownership and C-only include
   placement where supported.** Investigate `gpsi` continuity
   independently of the legal OLE DLL API calls. Process the 13
   witnessed header pairs as shared assembly families, checking actual
   consumer layers after each change. Do not recast physical layout
   as a new B-owned ABI or count a renamed header as reduced source.
4. **Narrow the large B groups where original call chains survive.**
   Keep the guest-storage, B lifetime and direct native API projection
   distinct. Prioritize complete RTL conversion/free families,
   already-native WOW handles and resolved filesystem leaf paths
   from P3. Demand a reduction in owned code or guest-visible parity
   with a recovered original path. Keep the C1 RAP/NetLib members
   P3 showed are necessary at link time with the present graph.

No new original feature was enabled, no product/guest was changed or
published, and non-excluded mirror changes were zero points and zero
lines. The source audit reuses the existing published package runtime
qualification. The limited A linker experiment is not Full or runtime
acceptance of a change. Formal S closure and implementation admission
remain separate from the completed research.

## Reproduction

Read the selected link rules and their object and archive inputs in
`build/.ninja/msvc-x86-release/{worker,wow32}/build.ninja`. Join all
836 actions to `ninja -t deps` records. Reproduce C parent-child
edges with real flags, defines and include order, replacing code
generation with MSVC `/Zs /showIncludes`. Indentation determines
the including file. Compare each replay's tracked read set with
Ninja, and represent each flag-forced header at the source root.
For symbols join undefined external COFF entries to linked
name/object pairs in the retail map. For the A linker controls,
replace only the `native_image.obj` member in scratch copies of
`common-base-srv-bindings.lib` and
`common-native-hook-installer.lib` and use the matching NTVDM link
parameters and DEF. Compare the resulting PE export names and ordinals
to the published package before interpreting the map.

The successful scratch NTVDM link was 2,407,936 bytes
(`a4a955eb46716b5f21ff96ffff44faa829354c5a6d113e73b8adc0b4945a0fc6` SHA-256).
Its map hash was
`fbc70b67c12b4f6f0102788ababd3daef51d8fa013b8823b095069561f86f691`.
The control's native-image COFF entry was `_RtlNtStatusToDosError@4`;
the successful candidate referenced `__imp__GetModuleHandleW@4`
and `__imp__GetProcAddress@8` and retained C1's named conversion
function in its own archive.
