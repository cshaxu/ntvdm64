# Source And Research Policy

The following SFTCON approval records the earlier package stage. The later
KRNLEXEC approval below supersedes its NE-header rewrites and patch30/patch31
tools; current packages retain original kernel bytes and load both addons.

Owner request dated 2026-12-02 admits publishing the independently authored
`src/addon/sftcon-sys` driver and integrating it into win30-setup/win31-setup.
The driver writes CON markers only in the selected NTDOS SFT chain field;
NTDOS/NTIO files and original guest code remain unchanged. Recoverable media
copies retain all original SFT probe instructions; patch30/patch31 now change
only the already-approved DOS-launch NE-header classification byte where
needed. Setup and installed launch profiles load the released driver.
The new packages are manual-acceptance candidates, not blanket compatibility
approval for other DOS layouts or external SFT consumers.

The selected original MVDM mirror is partitioned between `src/mvdm-host`
and `src/mvdm-guest`. The guest root contains guest-executed DOS/WOW, DOSX,
SIM16, guest tools, BIOS, firmware and guest-side VDD examples; the host root
retains CCPU, devices, DPMI32, WOW32 and other host-executed source. This is a
path and ownership distinction, not permission to modify or rebuild guest.

The selected non-MVDM original sources live at their original relative paths
under `src/non-mvdm`; every source retains its registered upstream origin and
mirror restrictions. `src/compat` is project-owned shared compatibility code,
not a mirror or authority to import a broader system implementation. Where
original header cohorts collide, the selected source and its original subset
or registered changes must be justified by actual consumers and build evidence.

OpenNT NT4 MVDM/NTDOS is the primary historical guest/service source family.

### Owner-supplied independent add-on audit — T460 S3

The owner requests joint audit/submission of the supplied `src/addon` and
launch tools. `compat95` has independently authored driver sources;
its offline `extract-logo.py` adapts the already supplied MIT-licensed
`JHRobotics/patcher9x pe/ds_decompress.c`, revision
`b6e30d4b5a396dcd453b6c8e6733fd5b5cbce59e`. The adjacent provenance manifest
records the derived file hash and `DS-LICENSE.txt`. This source attribution
does not admit an external fetch, patcher9x runtime/link dependency, or
Microsoft artwork in release assets. The helper reads an identity-bound
owner-supplied IO.SYS copy and creates separate local artwork only.

### Permanent guest-media immutability

T473 S10 companion-tool scope, owner request dated 2026-10-27: audit and
commit the supplied `tools/win31-setup` changes. The reviewed APPLY/UNAPPLY
workflow additionally substitutes the already released, independently authored
MOUSE31.DRV as compressed MOUSE.DR_ in a user-selected **media copy**, retaining
and verifying the exact original compressed adjacent backup. Validation uses
build-owned copies only. Original media, NTIO/NTDOS and existing installations
remain unchanged. SETUP.CMD generates installed launch profiles without
patching installed guest binaries again. This scoped tool delivery does not
admit other media replacements, guest recompilation or runtime guest patches.

Owner-scoped standalone Win95 toolkit exception dated 2026-10-25: package the
already proven VMM32.VXD IOS/VMM/VWIN32/DOSMGR consumer adaptations in an
identity-bound offline patcher for recoverable installed copies. Retain exact
input identities, before/after ranges and rollback; preserve original media,
NTIO/NTDOS and all unrelated guest binaries. This also admits configuration,
registry/path relocation and independently authored compatibility/mouse add-ons
for the user-selected installation root. It is not permission for unrelated
guest fixes, runtime hot patches or unverified universal-build support.

Owner extension dated 2026-11-30 authorizes a minimal RMM.PDR consumer binding
in the existing patch95 tool and its independently authored compat95 provider.
The scope is RMM's DOS7 drive-metadata assumptions on the NTDOS-backed Win95
profile. Validate exact input identities and byte ranges, preserve recoverable
originals, reject unknown inputs, and verify rollback. Keep RMM, Sound Blaster
and MIDI installed; do not replace this repair with disabling RMM. NTIO/NTDOS
and original installation media remain unchanged. This permits a scoped
offline RMM adaptation, not a global DOS AH=52 replacement, live-memory patch,
or claim that other RMM versions are supported. Final acceptance must exercise
the repaired installed copy with its sound drivers retained.

Owner-scoped T436 exception: after verified ten-CON DOSMGR SFT failure, owner
explicitly approves adapting the supplied retail WIN386.EXE DOSMGR and the
previously established retail KRNL386.EXE SFT probe on recoverable installation
copies. Preserve the original media, NT DOS/OpenNT guests and default profiles.
Record each exact original hash, before bytes, changed range, cleanup/recovery
proof and downstream tests. No live memory hot-patch, unrelated guest change
or universal compatibility claim is authorized.

T436 additionally permits a build-owned **derived installation-media copy**
only when Setup itself must load one of those two approved adaptations before
its first post-copy `WIN.COM` launch.  The supplied media remain byte-for-byte
unchanged.  The derived copy must identify itself as such, carry an original
media manifest plus the two replacement identities, and differ only by the
minimal source-file representation required for Setup to copy the approved
candidate.  This is not permission to alter SETUP.EXE/SETUP.INF, patch loaded
guest memory, or add other media replacements.

Owner-scoped T437 exception: the two already approved, identity-bound
`KRNL386.EXE` and `WIN386.EXE` candidate images and released `MOUSE31.DRV` may
be installed into a recoverable, user-selected **already installed** Windows
3.1 tree. Preserve the first matching installed originals as adjacent `.BAK`
files; the tree-owned `PATCH` directory owns only generated launch
configuration. Verify hashes before every replacement, and record every
configuration/path rewrite. This authorizes portable-launch preparation
only; it does not authorize retail-media mutation, any additional guest-binary
change, Setup modification, runtime hot patch, enhanced-mode success claim, or
a replacement for the separately queued ordinary-Setup transition recovery.

Owner-scoped T435 exception: after choosing an independently authored Win1.01
INT33 mouse driver, the owner explicitly approves investigating original Setup
image changes and binary installation of that driver. Work only on recoverable
copies, preserving the original media/installation and hashes. This admits
audited mouse-module/header/segment/relocation installation in WIN100 images,
not arbitrary original core rewrites, changes to original NTVDM execution/device
semantics or runtime hot patches. Separately admitted project-adapter repairs
remain governed by their original-owner and minimal-diff rules.
Record every changed range, unchanged-module proof, failure/recovery and real
Windows acceptance. Other guest-media immutability rules remain in force.

The owner permanently prohibits modifying original guest media. Do not
recompile it for replacement, patch its binaries, or hot-patch its loaded
code/data to work around a defect. Original execution and normal guest writes
are not patches. Independently authored disposable test probes remain test
inputs, never replacements for original guest components. Diagnose host
integration against the original contract; record any demonstrated original
guest limitation without claiming a workaround as restored functionality.

The owner grants standing disposition authority for limitations proved to
originate in the unchanged original guest: register the source attribution,
reproducer, affected capability and retained behavior in TODO and indexed
evidence, then continue the remaining acceptance without requesting another
case-by-case approval. Do not repair or conceal those limitations through
guest changes or host workarounds. A recorded limitation is not a passing
test. An unexplained failure, an original host-code defect, or a project
host/adapter integration defect does not qualify merely because the guest
triggers it; establish causality before applying this disposition.

### Canonical source ownership

Owner superseding clarification during T447 S2: the demonstrated non-fast
W32Dispatch handled-exception stack restoration defect is approved for a
minimal host correction. Similar source-proven original-host corrections may
be designed, exception-registered and implemented without repeated approval,
even when no matching existing SoftPC patch is available. Every retained
mirror diff needs its exception/provenance record, original contract, rejected
reuse alternatives, bounded diff budget and
positive/negative/lifecycle evidence. Prefer composable original logic and
existing matching corrections; this is not permission for guest changes,
silent semantic relaxations, wholesale rewrites or unverified publication.
This supersedes only the no-new-original-host-correction restriction below.

Owner clarification: for removed original conditional bodies, preserve the
outer conditional boundary and replace the body with `#error` alone, not a
divergence comment. Do not retain nested conditions inside that removed body;
preserve selected alternatives and retain or add `#line` when needed for
diagnostic line numbers. Record the deletion and provenance externally; other
actual code adaptations retain their applicable local divergence explanations.
Classification and verification follow the [mirror conditional rules](../../../rules/CODING.md#original-mirrors),
including supported test configurations and deliberate rejection controls.
This does not authorize modifying or rebuilding guest.

Owner clarification dated 2026-10-04 distinguishes defect cause, not location:

- Defects in unchanged original guest media remain recorded and unmodified.
- Inherited original MVDM/OpenNT host defects may adopt only an already
  existing matching SoftPC correction, with the same semantic fix/minimal
  diff, provenance and affected-profile tests. Without one, retain TODO for
  later research and do not invent a correction now.
- Project-owned code and added-adaptation defects require designed, verified
  corrections. A project hook inside a mirror is still project-added; moving
  an inherited algorithm outside a mirror does not authorize rewriting it.
- Unknown cause or missing evidence requires bounded investigation, not a
  presumed repair or original-defect exemption.

This does not authorize bulk SoftPC imports, a runtime/build dependency,
guest modifications or unverified publication. Restoring a missing project
host binding is distinct from inventing a fix to an original algorithm; it
still follows the source-first recovery ladder below.

The mirror-file rule prohibits project-invented files, not recovery of files
that exist in original OpenNT. An audited original file may be added under
`mvdm` or `non-mvdm` at its original relative path as byte-exact source,
a registered true subset or a registered minimal same-shaped adaptation.
The package-boundary, provenance and stopping-boundary requirements below
still apply; original filename existence alone is not runtime admission.

The pinned local OpenNT and OpenNT-4.5 MVDM trees are merged into one canonical
component superset: identical target paths collapse with dual provenance,
one-sided paths are included, and content conflicts are resolved once at
complete-package scope using source/build/resource/artifact lineage. Product
source never retains parallel edition roots or applies an undocumented
file-level precedence. The selected file's source path/hash and the rejected
alternative are recorded. DOS/WOW16 guest components also retain every
selected original source, resource, intermediate and binary product, but none
of their objects is a host link input.
T414 recomposed that selected `base/mvdm` union at its original relative paths.
The owner subsequently separated guest-executed source and firmware into
`src/mvdm-guest/`; host-executed paths remain under `src/mvdm-host/`. Guest,
independent-tool and immutable-firmware paths retain their no-link roles.
Executable
`softpc.new/base/*`, including `base/bios` and `base/keymouse`, remains in the
host slice even when it initializes firmware state. Exact declarations required
from outside MVDM belong to `mvdm-platform-abi`.
`mvdm-host` is recovered as a complete selected original host-package union,
not as a collection of trace-reached files. `non-mvdm` is the single mirror
root for **all** separately accepted original OpenNT host packages outside
MVDM; BaseSrv/BaseClient VDM is only its first accepted slice. An original
OpenNT package outside MVDM may enter that mirror only after complete-package
audit proves that its **required original slice** is directly required by a
selected MVDM package, retains
substantial original state/algorithm value, and has a finite outgoing closure
through public modern APIs, an existing bounded adapter or a specifically
admitted small adapter. Every accepted **and rejected** candidate records its
source package, direct MVDM caller, complete outgoing boundary, file/interface
and build disposition, reason for acceptance/rejection, and superseded current
project implementation in the same host tracker that covers the 1,689 MVDM
paths. The audit never authorizes importing unrelated files from an accepted
source directory. CSR/CSRSS, NTDLL CSR transport, full BaseClient/Kernel32,
Win32k and USER/GDI server are explicit stopping boundaries: their source may
be cited as evidence but is not recursively imported for host runtime. Kernel
VDM follows the narrower semantic-carrier admission below; it is not a
recursive host-runtime import.
A package-specific subfamily below `adapter-opennt-host` supplies a
same-shaped modern binding only for private host interfaces identified in its
accepted imported package; it must not become a generic compatibility layer.
The
shared declaration-only `mvdm-platform-abi` remains separate unless a tracked
declaration is proved private to one admitted `non-mvdm` package.

### Kernel VDM semantic-carrier admission

Kernel VDM source is eligible only as a file- and function-scoped semantic
carrier for a directly reached selected `mvdm-host` caller. Its origin in the
kernel is not itself a prohibition; an admission must instead prove that the
selected state transition, structure/layout, validation, ordering or failure
rule can execute through a finite standalone ABI. The imported source remains
under `non-mvdm/<original-relative-path>` when its upstream owner is
outside MVDM (including `base/ntos/vdm`), with its upstream filename and
source shape. Original `base/mvdm` owners remain in `mvdm-host`; a kernel or
monitor label does not change provenance. Neither belongs in an adapter or
a project-owned replacement root. The consuming MVDM
owner remains its only production caller.

Each admission records the exact original file, revision/hash and function
range; the direct MVDM consumer; retained structures and observable ordering;
every unavailable kernel dependency; the smallest replacement ABI and its
owner; x86 build selection; positive and negative boundary evidence; and the
disposition of any existing adapter implementation it supersedes. An adapter
may marshal the finite unavailable operation, but may not own the imported
Kernel VDM state machine or provider policy. A missing interface must first
be traced to its original owner and audited for reuse, not replaced by an
invented state machine. Any unavoidable non-original binding requires a
documented unavailable boundary and the smallest registered divergence;
moving autonomous replacement logic into a mirror does not make it an
original implementation; private overlays are not production roots.

The admission excludes kernel scheduling, process/thread-object internals,
APC delivery, IDT/trap or fault installation, ring-0 V86 context switching,
private CSR transport, and any `CPU_30_STYLE` monitor path. Those dependencies
are named stopping boundaries for the selected carrier; they are never
recreated wholesale. A candidate must demonstrate that excluding them leaves
a finite caller-owned contract. No directory-wide import, kernel product
shell, second executor, or architecture-profile revival is authorized.

For source-function dependency audit, zero-degree starts with every original
definition in `mvdm-host` and expands through its transitive resolved calls
only while each physical original definition remains within the selected OpenNT
`mvdm` source tree and is already mirrored under a project `mvdm-*` component.
The first resolved call outside that universe is one-degree. Existing but
unreachable support, tool, firmware and guest functions remain outside zero.
This is only a source-graph classification: it cannot make tools, firmware or
guest inputs host-runtime providers. The match is selected source
path/provenance/signature and content identity where applicable, never a
name-only match.
The product machine backend is the original SoftPC `CPU_40_STYLE`/CCPU40
source under `mvdm-host`; it is the sole production CPU and device route for
each session. `CPU_30_STYLE` is the original NT4 kernel-VDM V86 monitor rather
than a CCPU interpreter profile. It is retired, remains historical source
evidence only, and is prohibited from project-owned source selection,
compilation, linking, fixtures, runtime and acceptance. Bochs 2.6
under `O:\repos.external\bochs-2.6-compat\bochs-2.6` is retired comparison
material only: it cannot be a source, build, link, runtime or acceptance
dependency.  Later source trees, `ntvdm64`, PCjs, and similar projects remain
comparative evidence only and cannot become runtime/acceptance dependencies.

### NTVDMx64 SoftPC patch exception

The owner has expressly approved a narrow exception for
`O:\repos.external\ntvdmx64`: an individually audited SoftPC patch body or
generated SoftPC build carrier may be copied only into its named adapter/ABI
carrier; it must not create a file below `src/mvdm-host`, `src/mvdm-guest`
or `src/non-mvdm`. Each
imported file must have a register row naming
the exact NTVDMx64 path and hash, the original SoftPC caller/interface it
serves, the original-source alternative, the reason that alternative lacks a
usable x86 build carrier, mapping-manager handling if applicable, and focused
x86 evidence. Native x64 compile/link is not an import admission or source
repair criterion unless it exposes a demonstrated architecture-neutral
mapping-manager correctness defect. This exception does not admit NTVDMx64's injector,
loader, HAXM path, driver, CSRSS stubs, registry policy, host mutation, or its
product composition. `src.old` remains evidence only. Original SoftPC callers
remain in the MVDM mirror and may use only a minimal registered `DIVERGENCE:`
hook to enter the bounded adapter/ABI carrier.

Every imported file, copied fragment, ABI conclusion, or historical-source
change records its source tree/path/revision, role, notices present, rationale,
alternatives, and validation. The mandatory recovery ladder is: reuse
independently composable OpenNT source; reuse it through the smallest adapter,
compatibility seam or build shim; use a registered exceptional intrusion into
adopted external code only when essential mechanics cannot otherwise cross the
boundary; and author new behavior only when no usable source remains. The
record must demonstrate the preceding rung was attempted or name its specific
unavailable dependency; a trace hit, a convenient Win32 API, a temporary
buffer limit, or an easier rewrite is not such a demonstration. A
source-derived rehost belongs to the adapter/shim step, not to free-standing
new behavior: it must identify the original owner, source path, retained
layout/order/failure rules and the reason the original translation unit cannot
be composed. Prefer an OpenNT-shaped compatibility facade: keep the original
function/macro/structure form in the mirror, then map unavailable historical
dependencies through a named bounded session seam. Internal implementation may
be isolated, but same naming alone never proves behavioral equivalence. Where
mapping is required, the session owns separate fixed mapping-manager instances
rather than one shared numeric namespace. The
sole permitted historical guest-pointer compatibility route is the `softpc`
family of `adapter-mvdm-host-out` using an applicable `session`-owned mapping-manager
instance: it may return a native pointer for an
exact `GetVDMAddr`/`Sim32GetVDMPointer` call only under a bounded synchronous
mapping lease, and that pointer may not enter guest state, cross a component
ABI, outlive its call epoch, or reach asynchronous work. A facade must not
recreate an unbounded NT4 product shell. Minimize new replacement interfaces: use a public Win32 API directly
when it retains the reached contract, otherwise preserve the unavailable
Win32/CCPU/SoftPC call's signature and call shape in the facade where possible.
Every imported-source divergence records the exact unavailable
dependency and why the facade cannot express it. Owner-approved product
requirements may explicitly constrain this order. Prefer isolated adapters and
build shims to editing historical code.

Opaque host identity uses the same session-owned 32-bit surrogate path on x86
and x64; native-value identity pass-through is forbidden. Numeric data is not
tokenized. Cross-process broker command records use separate fixed-width broker
IDs and never contain local surrogates, native/guest pointers or trusted
sender-local handle values. The owner-approved architecture exception permits
separate authenticated OS-managed resource attachments, preserving original
file/pipe/event/process rights, aliasing and lifetime. This is a finite binding
behind retained source policy, not admission of a generic duplication service
or a kernel/CSR shell; Console resources remain a separate local contract.

User-approved binary research artifacts must live below `artifacts/`, include
a source/role/hash/size/redistribution manifest, and remain outside source,
default build inputs, runtime discovery, and release packaging.

### OpenNT-src-2 MVDM supplement exception

The owner has expressly approved one bounded exception for
`O:\repos.external\opennt-src-2\nt\private\mvdm`: paths absent from the
current `mvdm-*` mirrors may be copied byte-for-byte into their corresponding
original-relative component path, including historical `.obj`, `.lib`,
`.exe`, `.dll`, map, symbol, log and build-control products.  This is a
mirror-completeness exception, not a source-selection, build or runtime
admission.  It must never overwrite an existing selected/mirrored file; every
row carries source path, SHA-256, size, target path and its no-build/no-runtime
disposition in the import manifest.  The OpenNT/OpenNT-4.5 union remains the
only T301 BFS source-definition input unless separately re-admitted.

### T483 remaining-diff original-first review

Owner direction after S5 P2: presume original mirror code valid. Retaining a
local deviation requires concrete evidence that original restoration fails in
an actual supported build/ABI/runtime context. Hypothetical risk, generic
hardening, historical retention or tests only of modified code are not proof.
Restore original where appropriate; otherwise seek the smallest necessary
adaptation with correct original logical lines. A proposed unchanged or larger
mirror diff requires stopping at that ordered point for owner approval.
Completed points and deleted files are excluded from the new review population.
This does not authorize guest modification/rebuild or override source provenance.

The owner's consolidated [execution rules](../../../rules/EXECUTION.md#original-first-mirror-diff-audit)
supersede earlier per-point approval and batch instructions. Evidence-backed
reductions of necessary deviations are directly authorized substantive work,
without requiring another restoration in the same file. Residual deviations
remain pending owner decisions; only complete original restoration removes a
point. Net increases require approval before implementation. Missing evidence
remains unfinished investigation, never a pending owner choice. Complete the
whole file and coupled batch changes before final-identity verification and
delivery. Do not transfer equal complexity into autonomous code or shims.

### T483 S6 P19 owner-approved FNID extraction

Historical scope for P19 and the P24 RegisterClassWOWA extraction below:
T510 replaced the corresponding production consumers. T513 S24 retires the
unlinked extracts from the product tree. Preserve the original notices,
bodies and exception history at revision 39c2ec27f0. See the
[S24 call-chain audit](../../evidence/t513-s24.md). Neither exception applies
to new implementations.

The owner explicitly retires non-mvdm/windows/core/ntuser/kernel/ntstubs.c:
only NtUserSetWindowFNID (original lines 6170-6188) was used. Preserve that
OpenNT-derived operation in src/wow32-dll/source/wow_control_fnid.c with its source
notice and the existing local HWND validation binding. This file-specific
exception removes the former mirror from the current diff census and pending
backlog; it does not count as restoration of the omitted kernel USER server,
authorize other extractions, or erase source provenance. Original state update,
calling convention and failure behavior remain unchanged.

### T483 S6 P21 owner-approved dialog lookup extraction

The owner approves retiring non-mvdm/windows/core/ntuser/client/wow.c and
retaining its sole selected _GetDlgItem function (original lines 251-265) in
src/compat/wow_dialog_lookup.c with provenance. Preserve its algorithm, ABI
and callers. This file-specific reclassification does not restore omitted
USER services or establish equivalence of all modern system metrics.

### T483 S6 P22 owner-approved input membership extraction

The owner approves retiring non-mvdm/windows/core/ntuser/kernel/input.c,
retaining AddAttachment and Recalc2 in src/wow32-dll/source/wow_input_membership.c with
provenance. Preserve both original algorithms and the existing explicit
current-thread argument. This scoped extraction does not admit the omitted
NT4 kernel input queues or change modern USER32 input ownership.

### T483 S6 P23 owner-approved object ownership extraction

The owner approves retiring non-mvdm/windows/core/ntuser/kernel/handtabl.c
and retaining its selected non-IME object-ownership table in
src/compat/wow_object_ownership.c with provenance. Preserve original values,
type/flag definitions and the cleanup consumer. Unused unexported residual
definitions are removed;this does not admit NT4 kernel handle allocation or
change the modern USER ownership boundary.

### T483 S6 P24 owner-approved USER client extraction

The owner approves retiring windows/core/ntuser/client/client.c and retaining
its eight selected functions in five units. WOW32 owns class registration,
dialog memory callbacks, control state, default window bits and client dispatch.
Preserve original bodies,ABI and existing binding contracts,including original
ntcftxt.h registration. This retires source-selection scaffolding,not original
algorithms;it does not establish minimality of the registration or wait adapters.

### T483 S6 P25 owner-approved unused RTL time retirement

Retire base/ntos/rtl/time.c only after current product links and archive-member
checks confirm it is unnecessary. Remove its local-body-only test;do not
replace it with autonomous code or change other RTL/Netlib mirror bodies.

### T483 S6 P26 owner-approved SoftPC global extraction

Retire softpc.new/base/support/xt.c and retain int verbose in compat storage
shared by the product and lifecycle fixtures. Preserve original startup initialization,
CCPU providers and source manifest bytes;filter the retired entry in the
current build generator. No other mirror change or CPU behavior modification.

### T483 S6 P27 owner-approved rectangle helper extraction

Retire the OpenNT ntuser/rtl/rect.c subset. Preserve the original
CopyInflateRect implementation in src/compat/wow_control_rect.c for WOW
controls. The product links no CopyOffsetRect. Public rectangle APIs remain
owned by USER32.

### Function extraction provenance

For each mirror function moved into compatibility code, record the pinned
original revision, relative path including the original filename, inclusive
original line range, destination, and signature. Preserve the symbol name,
parameter and return types, and calling convention. Record any proposed
exception for owner decision before extraction.

### T483 S6 P28 owner-approved dialog pointer extraction

Retire the OpenNT windows/core/ntuser/kernel/miscutil.c subset. Move
SetDialogPointer, lines 24–37, to src/wow32-dll/source/wow_dialog_pointer.c with
its original body, types and x86 calling convention. Keep the existing
window state and dialog layout bindings.

### T483 S6 P29 owner-approved button style table extraction

Retire the OpenNT windows/core/ntuser/kernel/inctlpan.c subset. Move
sysBmpStyles, lines 25–95, to src/compat/include/wow_button_style_table.h
with its original static linkage, dimensions, and initializer bytes
(normalizing only line endings). The WOW button resource carrier and
fixture include this table after the existing OBI declarations.

### T483 S6 P30 owner-approved full USER handle extraction

Retire the OpenNT windows/core/ntuser/client/handles.c subset. Move
GetFullUserHandle, lines 293–320, to src/compat/include/wow_full_user_handle.h
and use its original symbol and DWORD(WORD) signature with the existing x86
calling convention. Preserve the single selected-metadata accessor from
OPENNT-HOST-070 and the existing DDE short-handle fallback.

### T483 S6 P31 production-only brush and button resources

Choose extraction units from actual production callers and data consumers.
A compiled or test-only unit is not evidence of production use. Retire the
OpenNT windows/core/ntuser/kernel/random.c subset and preserve only the
original xxxGetControlBrush, lines 208–232, with its symbol, signature and
calling convention. The sysBmpStyles table in compat keeps the 16 production
rows from windows/core/ntuser/kernel/inctlpan.c:79–94 in original order.


### T483 S11 P7 — approved NT and XACTSRV declaration subsets

Both headers originate in OpenNT revision
`5c5b979ec08c17d3ca2eb70e8aad62d26515d01c`. The x86 and x64 host
compilers consume `src/non-mvdm/public/sdk/inc/nt.h` at the original SDK
path. The B-owned SDK type bindings and surrogate PEB/TEB remain in
`src/compat/include`. Historical process, registry and runtime declarations
are selected by the C header. Local RTL and native imports share the
original undecorated declaration context. The product header guard preserves
the existing value of the historical NT_INCLUDED build selector.

The seven selected XACTSRV sources consume the original spelling of
`ds/netapi/xactsrv/xactsrvp.h`. Its host subset excludes the retired server
and authentication header dependencies and preserves the release debug
contract. Owner-approved raw mirror differences are 53 lines for nt.h
and 24 for xactsrvp.h, offset by 14 restored lines in its seven callers.
The B exceptions are restricted to the original dialog child-list lookup
and the USER object ownership table in the x86 WOW32 link.

### Standing owner approval: XP original replacements

On 2026-11-26 the owner permanently approved all proposals to replace files
with original XP files for this project's XP baseline migration. Such
replacements do not require repeated owner approval. Record original input
identity and package changes, preserve unrelated files, and perform the
applicable delivery verification. This authorizes original-file replacement,
not modification or rebuilding of original guest binaries.

### Owner-directed KRNLEXEC addon (2026-12-02)

The owner explicitly authorized this side conversation to implement, build,
test and publish KRNLEXEC and the win30-setup, win31-setup and win95-launch
packages. This scope permits read-only inspection of local NTDOS/Windows
inputs and independent addon assembly. It removes the package's NE-header
rewrites and retires patch30/patch31; it does not authorize changes to the
NTDOS source mirrors or existing user installations. Isolated test copies
may reconstruct original bytes, verified against recorded retail identities.
The main active packet is unchanged. See
[delivery evidence](../../evidence/krnlexec-release.md).

### Owner-directed Win95 SoftPC sound import (2026-11-29)

The owner explicitly requests importing the working adjacent SoftPC sound fix
and validating it in this NTVDM project. The input is the local pinned SoftPC
revision 6d142b6a99132cb12d1f64e188ad334adcd54c6c. That original PCM/synchronization
import was superseded in T495 S17 P139 by the owner-approved SoftPC subset
at 68afe399227d6748114185318b360f0b5b576706. Types, Base, KVM Base, KVM
Window and the selected PCM stream share src/lib-nxvm/lib. The pinned
src/ntcon-exe/nxvm-import.json owns the source and test hashes. No adjacent
checkout is required. DSP/mixer derivation and the NTVDM PCM adapter
are registered in evidence/win95-softpc-sound-derivation.json.

This scope permits the existing DSP owner to replace its old host-thread
playback with the proven PCM and executor-event implementation. NTVDM keeps
its DMA, EOI, CPU-event and worker lifecycle owners. Standalone SoftPC snapshot
machinery is not imported. Original-relative XP differences remain measured
against the XP baseline; this attribution does not turn deleted original code
into byte-identical or automatically excluded content. Original Windows guest
binaries and installation media are not changed by this source import.

### Owner-directed original RMM support (2026-12-02)

The owner explicitly requested an external driver that permits original RMM
without offline or runtime instruction patches. This side scope admits
read-only inspection of the local original RMM and NTDOS ABI, independent
RMMCOMP VxD assembly, isolated guest tests and addon/launcher publication.
It does not modify Microsoft source mirrors or the user's O:\WINDOWS tree.
Original RMM identity and bounded results are recorded in
[evidence](../../evidence/rmm-original-driver.md). The main packet is unchanged.

### Owner-directed XP SETVER publication (2026-12-03)

The owner requests the unchanged XP original as assets/release/SETVER.EXE,
with per-installation version tables configured by SETVER itself for Win1.01,
Win2.03 and Win95. The input is the already admitted XP SP3
WINNT/SYSTEM32/SETVER.EXE in assets/winnt.zip, SHA256
3F31A33A1D3C77906E6FC509D7A1152F122892C02BBF060E541F34DD85258EAB.
The archive and Microsoft source mirrors remain unchanged. Private test
copies may receive version-table data through the original utility's CLI;
no SETVER instructions are patched. See the bounded
[verification](../../evidence/setver-xp-launch-profiles.md).

T490 S3 supersedes the Win95 launcher portion: owner-directed COMPAT95 version
table registration replaces its private SETVER copy. The original released
utility and guest archive remain unchanged for other consumers. This does not
authorize modification or rebuilding of original DOS/Windows files. See the
[S3 review](../../evidence/t490-s3/review.md).

### Owner-directed CurrentPDB external-adapter prototype (2026-12-03)

Following the seven-site VMM32 research, the owner requests implementing and
trying the independent PDBCMP95 VxD. This admits read-only original-code
analysis, independently authored cache-data and registered-callback adapters,
and isolated CCPU40 guest tests. It does not modify original instructions,
NTDOS/NTIO, O:/WINDOWS, or published launch packages. No backups are created.
The diagnostic prototype is not a release replacement; the main S27 packet
is unchanged. See the [research and experiment evidence](../../evidence/win95-currentpdb-external-study.md).

### Owner-directed CurrentPDB delivery (2026-12-03)

The owner extends the prototype authorization to complete, build and publish
PDBCMP95, remove all remaining forward VMM32 patches, update win95-launch,
and update O:/WINDOWS to the tested package for manual acceptance. This
supersedes the prototype-only deployment restriction above. Restore only
identity-verified original contents; original instructions remain unchanged
both on disk and at runtime. No backups are created. Preserve unrelated
main-session work and user-owned installation files. The main S27 packet
remains unchanged.

### Owner-directed offline patcher retirement (2026-12-03)

The owner explicitly retires the offline Win95 patch utility, its dedicated
sources, tests, build/publication entries and launcher references. The earlier
offline patching exceptions above are historical, not current admission.
win95-launch must not inspect, hash or validate any original Windows kernel
file. It must not rewrite VMM32, KRNL386 or RMM. Runtime external adapters
remain separately owned; their existing qualified service hooks are unchanged.
The obsolete private RMM provider with no current consumer is removed too.
See [retirement and PROMPT diagnosis](../../evidence/win95-patcher-retirement.md).

### Owner-directed Win95 Setup integration (2026-12-04)

T490 S8 imports the neighboring d89692b1f Win95 Setup scripts. The single
win95-setup package replaces win95-launch, including its installed-system
workflow. Owner authorization covers independent MOUSE.DRV replacement in
recoverable installation-media copies and matching CAB catalog metadata;
original media and other guest executable instructions remain unchanged.
Adjacent backups and hash-verified recovery are retained. See the
[bounded integration](../../evidence/t490-s8/review.md).

### Owner-directed Win95 LFN core import (2026-12-04)

T490 S17 admits the independently authored COMPAT95 SYS extension and
LFNCMP95 VxD/VDD from the local win95-lfn-adapter worktree. Preserve its source
identity snapshot and contract references. The three cooperating addons form
one delivery, reusing existing worker filesystem and DOS ownership APIs.
This does not authorize original guest modifications, a new mapping provider,
Setup/CAB/COMMAND changes, or addon publication into O:/WINNT or winnt.zip.
Main-tree verification supersedes historical candidate acceptance claims.
See the [S17 review](../../evidence/t490-s17/review.md).

### Owner-directed LFN deployment and original COMMAND (2026-12-04)

T490 S18 admits automatic deployment/removal of the S17 trio in win95-setup.
The owner additionally directs replacement of the media CAB COMMAND.COM by
the unchanged original XP COMMAND.COM in the current assets/winnt.zip.
The package carries that exact member; no recompilation or authored instruction
patch is authorized. Existing CAB-local replacement and adjacent-backup recovery
apply. This scope does not authorize other guest replacements or publication
of tools/addons into O:/WINNT.

### T521 S2 original DOS boot files

The VDMBOOT kit supersedes the T490 COMMAND.COM substitution. Keep the
original Windows media DOS components unchanged. The existing CAB-local
mouse replacement and VMD fallback carry over to win9x-setup.

### Owner-directed BIOS default DAC width repair (2026-12-06)

The owner admits a bounded host video correction in
`src/mvdm-host/softpc.new/base/video/vga_vide.c` at the start of
`init_vga_dac`. The XP SP1 mirror gains one point (+17/-0 against the
NTVDM64 input at `4b061574f`), with original logical line 150 restored
before the existing Macintosh exclusion. The six-bit default tables
and their three BIOS call sites keep their original data and selection rules.

The new sequence enters the existing Video Seven port dispatch, clears only
C1 bit 0 before loading any default table, and restores the Sequencer index
and extension enable. The C1 handler owns register, width and mask updates.
This keeps the correction at the BIOS transition rather than adjusting RGB
after guest programming. No original guest or firmware changes are admitted.

SoftPC revision `3c0737cb0289a424220e59abfb234b4af44e0608` at
`src/app-softpc/softpc.new/base/video/vga_vide.c` is a read-only design
reference. Its test evidence is not NTVDM64 qualification and its tree is
never a build or runtime dependency. The owner subsequently confirmed manual acceptance and authorized committing
and pushing both host video corrections. In the supported graphics branch,
`DoFullScreenResume` in `nt_fulsc.c` completes `graphicsResize` and
returns before the text-mode cursor, console window and regen-copy path. The
combined package was rebuilt and verified after dual publication. The
[delivery evidence](../../evidence/video-dac-fullscreen-20261206.json) records
runtime checks and package identity. This delivery is separate from T492.

### Native boot-artwork extraction — T495 S9

Owner2026-12-10 authorizes src/addon/tools-exe/winlogo and its released
assets/release/winlogo.exe. The native decoder ports the already admitted DS
algorithm from the c86e82fbf version of
test/integration/observation/extract-win95-logo.mjs, retaining
the MIT attribution/license in the component. Original user-provided Win95/
Win98 WINBOOT.SYS is read-only; decoded artwork exists only in user-selected
media/installation PATCH directories and isolated test evidence, never in
release assets. No original guest code is modified or rebuilt.

### Owner-directed full TSS ESP load — T495 S12

Owner2026-12-11 authorizes the single c_intr.c setter substitution after the
read-only comparison with SoftPC a79c6ccffda27646a63dc5a8d48444fd205a8d55.
The original XP interrupt implementation remains the owner; its ordinary
stack-width helper is inappropriate for loading the full TSS pointer. No
external source tree is a build/runtime dependency. Tests extend the existing
NTVDM64 stack fixture independently. Original guest bytes are unchanged.
See [audit and delivery](../../evidence/t495-s12-tss-interrupt.md).

### Owner-directed compressed exclusions — T495 S14

Owner2026-12-11 requests compression of already proved SoftPC mirror exclusions,
shared placeholder text and necessary XP diagnostic controls. The pinned XP
object and separately hashed adjacent SoftPC working state are read-only inputs.
No original guest bytes, selected algorithms, CPU/C-VID repairs or configuration
selection are changed. Existing selected-profile aliases remain explicitly counted.
The owner subsequently requires Full runtime/guest fixtures in O:/tmp short paths
and complete owned cleanup. See the [bounded audit](../../evidence/t495-s14-mirror-compression.md).

### Shared XP defect convergence — T495 S14 P2

Owner2026-12-11 extends S14 to eight named small-repair families after source,
macro, selection and behavior review. XP a2f6d7c93aa4f11efc51147566d5961c59a8ef89
Git blobs and the current separately identified SoftPC files are read-only
comparison inputs, never build/runtime dependencies. This supersedes P1's
no-algorithm-change limit only for confirmed bounded shared defects. Preserve
NT ownership, mapping, threading and ABI; no original guest changes.

Owner follow-up authorizes S14 to audit and withdraw all unsupported defensive
XP-relative mirror adaptations and their exclusive local helpers/tests. Fixed
XP blobs and SoftPC working source remain read-only comparison inputs. Normal
production contracts, not artificially invalid test inputs, decide necessity.
No permission to alter original guest images or another session's changes is
implied. Shared defect fixes remain separately evidenced.

## T508 physical RAM DWORD access

The owner approved matching the three same-page RAM hunks in SoftPC
5fd3cba7a63d1518b58b416fb7259f650793445a, src/app-softpc/softpc.new/base/ccpu386/ccpusas4.c,
in the corresponding C2 translation unit. Keep the existing XP origin,
fallback, wrap mask and NT memory provider. No build or test dependency
on a sibling checkout. No other external changes are authorized here.
