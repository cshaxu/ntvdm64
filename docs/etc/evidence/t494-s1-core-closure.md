# T494 S1 original MVDM host closure and exposed interfaces

## Scope and result

The supported production core is the original XP SP1 **DOS/DEM, CCPU/SAS,
DPMI/XMS, SoftPC device emulation, WOW16 host dispatch and the selected
VDM DLL services**, with the current standalone launcher/worker/broker
contract. The partition below scopes completeness to the supported CCPU
execution model and established guest workloads. It preserves the guest
media, published ABI and existing C1/C2 direction.

Use the exact source revision and package identity in the [measurement
receipt](t494-s1-core-receipt.json), alongside the [capability and test
matrix](t494-s1-inventory.md). The registered non-excluded mirror census
at this source revision is **1,335 points / 6,344 changed lines for
mvdm-host** and **427 points / 26,320 changed lines for non-mvdm**.
The release package is unchanged from the [unfiltered Full](t492-s13-final-verification.json).
This research did not change or publish a product image or run another Full.

## Production ownership

Follow the link targets for six host-core images through their object
and archive inputs. Exclude order-only dependencies and stop at
co-produced PE import libraries. Preserve the two same-spelling WOW
targets by selecting the retail linker edge, rather than the diagnostic
alias. [All 811 distinct source inputs](t494-s1-core-sources.tsv)
include 461 files in `mvdm-host`, 174 in `compat` and 88 in
`non-mvdm`. These are translation-unit input counts. Build-generated
sources, headers, assets and code eliminated by the linker have separate
roles. The broader 13-image view remains in the [P1 footprint ledger](t494-s1-footprint.tsv).

| Released image | Source inputs | mvdm-host inputs | Sampled outbound COFF references from mvdm-host |
| --- | ---: | ---: | ---: |
| NTVDM.EXE | 534 | 357 | 411 |
| WOW32.DLL | 229 | 83 | 228 |
| VDMREDIR.DLL | 47 | 13 | 32 |
| NTVDMD.DLL | 6 | 6 | 0 |
| VCDEX.DLL | 3 | 1 | 0 |
| VJOY.DLL | 1 | 1 | 0 |

The [671 symbol observations](t494-s1-core-symbol-boundary.tsv) join an
undefined reference in a map-witnessed C2 object to a single distinct
source owner in the same linked image's map. There are 616 to compat,
31 to non-mvdm, 22 to lib-win32 and two to wow32-dll. Compiled references
inside discarded sections may be present in the object. Import tables,
inline calls, runtime registration, ambiguous owners and loaded DLLs
require separate evidence. Zero in this column means no matching
sampled same-image edge. For example, NTVDMD imports 40 NTVDM symbols.

| Original subsystem | Core owner and reached entry | Smallest demonstrated outer responsibility |
| --- | --- | --- |
| SoftPC startup, CPU and guest memory | [Original host startup and run loop](../../../src/mvdm-host/softpc.new/base/support/main.c), CCPU, SAS and base BIOS/device code. | The [standalone worker](../../../src/ntvdm-exe/softpc/mvdm_standalone_worker.c) owns worker lifetime and composition. Host allocation, mappings, clocks and thread events remain host facilities. Keep protected-mode descriptor, CPU flag and interrupt semantics C2-owned. |
| DOS EXEC, DEM and host command delivery | Original [COMMAND execution](../../../src/mvdm-host/dos/command/cmdexec.c) and [DEM program-entry](../../../src/mvdm-host/dos/dem/demmisc.c) and [PDB termination](../../../src/mvdm-host/dos/dem/demsrch.c) produce the guest transitions. | Guest filesystem mapping, host process and standard streams, broker admission and frontend ownership require standalone services. Original [Base client](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/non-mvdm/base/win32/client/vdm.c) still owns its shaped request. [The compat binding](../../../src/compat/base/base_client_interface.h) directs that call to the named standalone implementation. Keep request ownership with the broker. |
| DPMI, XMS and VDD memory | Original [DPMI dispatch, ownership checks and stack](../../../src/mvdm-host/dpmi32/dpmiint.c), XMS, CCPU and SAS. | Map/unmap and device leases carry the original guest memory contract across the host boundary. Preserve real guest interrupt fallback and buffer lifetime. The original native V86 monitor is an alternate CPU/backend boundary outside the supported CCPU path. |
| Display, keyboard, mouse and audio | Original [SoftPC graphics](../../../src/mvdm-host/softpc.new/host/src/nt_graph.c), VGA/text algorithms, keyboard/mouse and emulated device timing. | The host owns screen-buffer presentation, input and physical audio endpoints. [Console graphics](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/console_graphics.c) handles buffer visibility, and [console services](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/console_services.c) handles frame transport. Preserve the distinction between releasing an old buffer and requesting a real presentation change. |
| WOW graphics, windowing and services | The original [BOP loader](../../../src/mvdm-host/softpc.new/host/src/nt_bop.c) resolves WOW32 initialization and dispatch. The original [WOW32 body](../../../src/mvdm-host/wow32/wow32.c) owns the dispatch. | Selected original USER providers in C1 and the system USER/GDI/COM services supply external behavior. The WOW page/handle bridge in B projects original guest-facing data across the existing CPU access boundary. F owns actual product shutdown/control. Preserve this split while auditing wrappers for consolidation. |
| Redirector and DOS devices | Original [redirector BOP](../../../src/mvdm-host/softpc.new/host/src/nt_bop.c) resolves the VDMREDIR paths at runtime. C2 redirector and VDD code retains command semantics. | Original C1 RAP/NetLib providers, public NetAPI and selected device resource providers handle external operations. Keep provider availability, mapped drive identity, return status and guest buffer lifetime as separate contracts. |
| Debugger and optional extensions | The original [debugger loader](../../../src/mvdm-host/dbg/dbg.c) resolves the NTVDMD service. [NTVDMD](../../../src/mvdm-host/dbgdll/dbgdll.c) retains event and context ownership. | Keep original VDD/debugger interfaces. VDMDBG and VDMEXTS are separate upstream targets and may be assessed for a named caller. Their absence alone does not leave the supported worker's startup or live debugging path incomplete. |

The largest observed outer-provider groups are the NTVDM RTL/TEB support,
guest filesystem, console services and the WOW32 USER lifetime, native-call
and registry bindings. For each group, measure the actual public host
operation, original reusable C1/C2 behavior and local state ownership
before changing placement. Keeping a provider's declarations while
replacing its original algorithm would not increase original host closure.

## Public and private image surface

The [export census](t494-s1-core-exports.tsv) pairs each live PE name and
ordinal with the selected pinned XP declaration, explicit worker-private
DEF membership, static/delay package importers, and literal
`GetProcAddress` references. XP NTVDM uses the selected x86 CPU40
preprocessing flags. Production binaries are enumerated from the
published manifest. Names in dynamic registration tables, calls through
lookup results and external VDD/debugger clients need their own call-chain
checks. A blank importer cell is evidence only about the inspected method.

| Provider | Named exports | Names in selected XP declaration | Additional names | Observations |
| --- | ---: | ---: | ---: | --- |
| NTVDM.EXE | 316 | 167 | 149 | 223 distinct exported names imported by the five shipped core DLLs. The additional set includes 147 explicit worker-private DEF names and two ordinal-ledger additions. Of the 149, 110 are statically imported and five other names have source literal resolver references. |
| WOW32.DLL | 49 | 28 | 21 | Original initialization and dispatch are loaded by name. `W32TerminateTaskTicket` has a standalone worker caller. Twenty decorated names came from COFF export directives. |
| VDMREDIR.DLL | 10 | 10 | 0 | All ten have production literal resolver references in the original BOP/pipe paths. |
| NTVDMD.DLL | 12 | 12 | 0 | All twelve have production literal resolver references in the existing debug paths. |
| VJOY.DLL | 1 | 1 | 0 | The original `DllEntryPoint` export shares the actual PE entry RVA, 0x12B0. Loader entry does not appear in IAT or literal-resolver searches. |
| VCDEX.DLL | 3 | 3 | 0 | `VDDInitialize` shares the PE entry RVA, 0x1E60. [MSCDEXNT](../../../src/mvdm-guest/vdd/mscdex/tsr/mscdexnt.asm) supplies the `VDDRegisterInit` name through guest registration. Host DPMI resolves `VDDDispatch` by name. |

The current NTVDM importers require 173 names for WOW32, 40 for VDMREDIR,
40 for NTVDMD, 14 for VCDEX and three for VJOY. Counts overlap across
importers. Preserving the 167 selected XP names and the 115 additional
names with witnessed package references gives a **known floor of 282**
names for the current NTVDM arrangement. Establish separate authority
and compatibility evidence before changing any of the other 34 names.
WOW32 has a corresponding known floor of 29 names. The floor is scoped
to the existing arrangement and known consumers. It is not an
authorization to change published ABI.

The largest worker-private family is guest WOW page-domain access.
Of its 49 exported names, 41 have static imports. That consumption belongs
to same-process WOW32 and shares ownership rules with the original CCPU/SAS
implementation. Narrow this family by operation and lifetime only when
both endpoints, fault behavior and named-image ABI have been checked.
Avoid a wider callback interface that simply replaces the names.

## Ordered decision candidates

| Order | Change and evidence | Expected delta and decision gate |
| --- | --- | --- |
| 1 | **Stop accidental WOW32 exports at their declaration boundary.** The 20 decorated names come from five production objects: 11 from C1 `clres.c`, four from C1 client `drawtext.c`, two from C1 `mngrayc.c`, one from C1 `winmgrc.c`, and two from F `wow_class_client.c`. Current objects contain matching `/EXPORT` directives. An isolated exact-flags compile of `clres.c` reproduced its 11 directives. The preprocessed SDK declarations carry `dllimport`, and MSVC C4273 identifies inconsistent DLL linkage when the original bodies define those names. | Target **20 fewer unintended WOW32 exports**, **0 C2 mirror points / lines**, and **0 removal of original C1 bodies**. Fix only the conflicting declaration shapes in the bounded WOW build context. Verify the 29 intended names and all retained ordinals, internal call targets and existing USER resource, drawing, dialog and Win16 integration gates. Verify third-party use/documentation before altering the shipped export table. |
| 2 | **Retire obsolete NTVDM research exposure if approved.** `mvdm_research_read_window_keys` and `mvdm_research_read_keyed_window_view` occur in two definitions and two private DEF entries. Neither has a shipped importer, source resolver nor other tracked consumer. The production graph uses the distinct graph-fields and observations calls. | Possible **two fewer NTVDM names**, **24 lines of compat function bodies** and two private DEF entries removed, **0 mirror points / lines**. The numbers 142 and 146 are resolved in the released image but the two names are not pinned in the CSV. Before any rollout compare every surviving name and ordinal, ensure external compatibility, and preserve old ordinal holes. |
| 3 | **Keep the CPU40 semantics and verify narrower core ownership.** The original XP `xt.c` defines `verbose` and includes legacy CPU state. The selected original `main.c` writes `verbose`; the current B unit supplies just that storage. The original CCPU owns descriptor and selector operations used by the current effective-address binding. Compiling the byte-exact 652-line XP `xt.c` with this worker's production `main.c` flags failed on legacy `mreg MSW` at line 133. | Retain the present storage unit until the original selected build contract is reconciled. A storage-only ownership change could remove three compat lines while adding a mirror delta; it restores no behavior by itself. Do not count this as a zero-diff restoration. Validate CCPU/EMS, debugger context and DPMI/real-mode address results before changing providers. |
| 4 | **Recover original bodies only with a complete caller and host-provider chain.** Audit original COMMAND/DEM routes and already-linked WOW USER wrappers ahead of introducing new external service code. Use the identified RTL/TEB, filesystem, presentation and WOW lifetime groups as the work order. | Keep capability gain, C2 mirror points and lines, the size of C1 and B, and emitted interfaces as separate measurements. No positive size saving is assigned before a named original path and a candidate are compared. Keep broker lifecycle and host device authority on the established outer side. |

The best-supported first change is restricting the WOW32 accidental
export directives while leaving the original internal implementations
and API behavior intact. The other measurements provide an ordered
research boundary for implementation review. No production candidate in
this record has been published or claimed to pass Full.
