# Architecture Rules

## Build, test and delivery ownership

All sessions must preserve these boundaries for the
[host delivery contract](EXECUTION.md#mandatory-host-delivery-entry).

- The owning entry and its shared runners must provide all programmable
  setup and teardown. Keep environment selection in the runner and
  platform-specific execution in the fixture or observer. Reuse existing
  configuration contracts across standalone and delivery runs.
- `tools/build.cmd` owns the release build from `src/`, including both host
  architectures and addons. It must work without running the test suite.
- `tools/test.cmd` owns compilation and execution of unit and integration
  tests, fixture and observer selection, and the nested Small, Medium and
  Large gate sets. Integration uses the matching published package.
  Test-only executables stay out of the release.
- `tools/delivery.cmd` orchestrates those two entries and owns staging,
  backup, publication, package verification, evidence, scoped commit and push.
  Keep one implementation of each gate in the existing test runners.
  Product components must have no dependency on the delivery machinery.

- [Layer selection](EXECUTION.md#layer-selection) is common to all three
  entries. The plan follows source ownership. Test an outer caller with
  the inner binaries it needs without running the provider's own tests.
  The production build and staging path stays CMD/CMake only.

## Test coverage ownership

L0 is the inner unit hierarchy. Within L0, follow the
[production component layers](#production-component-dependency-layers)
and the [unit-test hierarchy](#unit-test-hierarchy). Assign each decision,
error, state transition and lifetime rule to the innermost component
that owns it. Exercise that component with controlled collaborators.
Outer units cover their own use of the contract.

L1 through L5 form the outer integration tiers. Preserve the smallest
real user journey that detects a distinct failure in composition, routing,
timing or observable results. Each tier runs independently. Coverage
ownership creates no dependency on another tier's execution or output.

When an outer test exposes a defect in inner logic, record a coverage
gap at the inner owner. Trace the failing input and first incorrect
decision. Add or repair the owner's regression, show it fails on the
fault and passes on the fix, then verify the outer observation. Apply
this rule inside L0 as well as across tiers. For a composition-only
failure, identify the interaction that controlled unit inputs cannot
reproduce and retain its integration witness. Cover each separable
decision at its owner. Before removing a duplicate, record the same
fault, inputs, variants and verdict at the surviving assertion.

## Test foundation and tiers

The test foundation prepares the required environment and checks the
project's own test infrastructure. Keep its receipts and time separate
from component coverage. Use external tools as supplied. Do not add
version probes, executable scans or behavior tests for third-party tools.
Exercise our own command construction and observe failures of real work.
Package acquisition and isolation remain separate responsibilities.

L0 combines the tests supplied by src/lib, test/lib, src/kvm and test/kvm
with local A–F and addon units. Each group must be executable by itself
from the full build's inputs. A selects lib-win32, public selects lib and
kvm, and addon has its own selection. C1 and C2 retain separate ownership.
Exact selections cannot certify a full delivery. Keep downstream impact
selection for changes distinct from exact owner selection.

Assign each integration scenario by the product capability it proves.
The owning tier determines the [writable test root](EXECUTION.md#test-io-by-tier)
independently of which other tiers run in the same batch.
The A–F component layers determine product build scope and L0 unit scope.
L0 contains unit tests only. Use memory inputs, in-process doubles for
external dependencies and pipe results. Pure cases and their runner must
not create scratch files or directories, including transient writes.
Read-only code, immutable fixtures and validated build inputs are allowed.
Physical checks of basic tools, including publication, staging and
cleanup, belong to L1. Compiler input generation belongs to the build.
Report build costs and results separately. A build receipt cannot substitute for a product unit assertion.
Keep L1–L5 focused on observable user workflows. Do not move a test there
solely because its old fixture used files.
Do not launch a product chain to check a basic function. Require an
independent fault and an observable assertion before adding execution.

L1–L5 have the same membership at every component layer, including
the cases inside mixed fixture catalogs. The four imported SoftPC trees supply
unit and build contracts only. Exercise product behavior through NTVDM64
consumers. The five integration tiers have the following boundaries.

| Tier | Capability under test | Required execution path |
| --- | --- | --- |
| L1 | Basic DOS, text Win32 and basic tools | Report DOS, Win32 and real tool workflows separately. L1 exclusively owns real NTVWM carrier, terminal, GUI and return checks. |
| L2 | NTVDM provides Windows on Windows (WOW) | Run Win16 applications through WOW, including mixed launches that exercise WOW. Observe only the peer effects needed for WOW isolation, handoff or recovery. |
| L3 | NTDOS supports early Windows | Run Windows 1.01 and 2.03 on NTDOS. |
| L4 | VDMBOOT supports standalone DOS and Windows 3.x | Launch VDMBOOT.COM by name through the staged SYSTEM32 on PATH from a directory without local boot files. Boot original MS-DOS 3.30, 5.0, 6.22, 7.0, 7.1 and 8.0 as standalone systems. Run Windows 3.0, 3.1 and Chinese 3.2 on MS-DOS 6.22. Include VDMBOOT coexistence scenarios here. |
| L5 | VDMBOOT and the Windows 9x add-on drivers support Windows 9x | Run Windows 95, 98 and Me with the respective DOS boot system and required W9X drivers. |

Host code must never special-case the VDMBOOT name or path. Resolve
DOS companions by application name in the application directory, then
by Win32 search. Keep profile discovery separate from console ownership.

Windows 95 RTM cold Setup consumes one L4 output. Select the Windows 3.1
test even for a targeted cold run and wait for its successful completion
before copying its WINDOWS directory to the 95 disk for upgrade qualification.
No tier-wide barrier applies. Hot runs, Windows 98 and Me have no such edge.

A standalone MS-DOS 7.x or 8.0 boot counts toward L4. L5 requires running
Windows 9x itself. A Win16 executable running inside a booted Windows system
exercises that system's tier. L2 specifically exercises NTVDM's WOW path.

Reuse an existing guest journey when it detects the same integration fault.
Record genuinely distinct transport, process death and desktop effects
with their consuming tier, outside the count of guest programs. A native
probe alone cannot qualify as NTDOS coverage.
Check artifact integrity once at the applicable
build or delivery boundary. Remove duplicate execution after documenting
equivalent fault detection. When a gate combines independent host
checks and guest scenarios, separate their ownership and timing. Shared
preparation need only run once. Count each scenario once and retain the
same assertions in independent and aggregate runs.

L0 product units target src components. Report test infrastructure self-checks
as foundation work within the common slot budget. They cannot witness a
production component or replace its assertions. Keep installation script contracts
with the consuming integration tier, including failure and recovery.
For L3, run the installed PATCH\WIN.CMD on NTDOS for both normal and
DOSONLY boots. Do not bypass the launcher by opening its PIF directly.

The common entry loads only selected tier registrations with outstanding
gates. Share test infrastructure without importing another tier's private
scenarios. L4 and L5 share the enhanced-mode editor interaction protocol
while each owns startup, system configuration, and exit verification.

Each tier owns its payloads, prerequisites, resource requests, cleanup
and verdicts. Use the same implementation alone and in a combined suite.
Do not depend on another tier's private gates, order or mutable state.
The shared executor composes selected work and owns common preparation,
the slot budget, exclusive resource leases and reporting. It schedules
ready tasks from declared costs and resources without naming individual
guest programs or inferring tier dependencies. A waiting parent does not
reserve execution slots. Release each reservation after its own cleanup.

Small runs L0. Medium adds L1–L4. Large adds L5. Account for preparation
separately. L0 through L5 exhaust the registry. See the
[execution rules](EXECUTION.md#mandatory-host-delivery-entry).

## Addon driver boundary

Addon drivers must use existing interfaces and call paths. Do not add
host interfaces, private selectors, sentinel contracts or callbacks for
an addon. Moving a private contract to compat does not satisfy this rule.
Remove mirror differences introduced for addon drivers. The only retained
exceptions are the established BOP B2 and MLTITASK contracts. Neither
exception authorizes extensions or new private interfaces. A general
host repair must have a demonstrated need independent of the addon.

## Production component dependency layers

The table lists the host production components under `src/`, from innermost
to outermost. A component may depend on components in any strictly inner
layer, subject to their ownership restrictions. An inner component must never
depend on an outer component. Distinct components in the same layer must
remain independent. C is ordered as C1 `non-mvdm` inside C2 `mvdm-host`;
C1/C2 connections must use the original OpenNT architecture: original direct
calls, public DLL APIs and registration callbacks are approved exceptions.
Restore non-original connections instead of inventing new decoupling tables.

| Layer | Components |
| --- | --- |
| A | `lib`, `kvm`, `lib-win32` |
| B | `compat` |
| C1 | `non-mvdm` |
| C2 | `mvdm-host` |
| D | `common` |
| E | `frontend-base`, `worker-base` |
| F | `ntcon-exe`, `nthook-dll`, `ntmon-exe`, `ntsrv-exe`, `ntvdm-exe`, `ntvwm-exe`, `run16-exe`, `vdmredir-dll`, `wow32-dll` |

NTVDMD, VCDEX and VJOY
are unmodified guest binaries from WINNT.zip. NTVDM owns the x86 callback and register-context boundaries.

Apply the rule to each source unit under its owning component, including
when another product compiles it. Check direct, transitive and forced
headers, generated build prerequisites, and the providers of linked symbols.
The dual-architecture product build runs the
[library boundary check](../../tools/audit/verify-library-build-boundary.mjs). It
verifies production compile commands, compiler-recorded headers and build
prerequisites. Platform SDK and runtime libraries are outside this table.

Owner revision on 2026-11-20 (S18-S20) requires restoring original C1/C2
connections and decoupling B-to-C2/C1 through B-owned typed synchronous
callback contracts supplied by the respective mirror. Original public DLL API
calls are not converted to callbacks merely to make a dependency counter zero.
Record their API, actual provider and named-image requirements separately.

### Minimum Windows host

The minimum runtime target for the released host package is Windows 10
22H2 x64 (build 19045), including its WOW64 environment for x86 components.
Continue building with the Windows 11 SDK. The build SDK does not set the
runtime minimum. Guest OS versions and build-machine requirements remain
separate.

Every required host service must work on this baseline. Prefer a single
provider available across supported hosts. A newer optional API may be
used only if its absence preserves the required behavior on the minimum
host. Raising the minimum requires explicit owner approval.

### Modern Windows host services

XP defines the observable contract at the MVDM caller. Apply the
[minimum host requirement](#minimum-windows-host) to every substitution.
Select the provider
for each host operation in this order, including previously admitted C1
services and WOW controls.

1. Use modern Windows directly when Win32, NTDLL or SDK facilities satisfy
   the contract. Remove the displaced local provider and redundant wrappers.
2. When conventions differ, use `src/compat` (B) to translate between that
   contract and modern Windows. Windows still performs the service. A
   signature or representation mismatch alone cannot justify retaining C1.
3. Retain only the reachable XP subset in `src/non-mvdm` (C1) for required
   behavior that neither route supplies. Identify the missing operation and
   its production consumer. Apply the [coding review](CODING.md#host-service-selection)
   before accepting a cost exception.

This order governs host provider selection ahead of older recovery rules.
It preserves guest and C2 ownership, including WOW execution and callbacks.
Select one production path per operation. Never move a second implementation
into Compat, a library or a product to reduce mirror counts.

### Retained service boundaries

T501 S3 owner clarification. Where B contains displaced retained C1 service logic,
return that logic to its original C1 owner and call the C1 implementation
directly there. Delete the corresponding B callback, table, registration
and special interface together when they only served this split. Preserve
real external callbacks, reentrancy, lifetime and ABI boundaries. Do not
introduce B-to-C1 imports or move unrelated adapters into the mirror.

The historical B-to-C private-layout/direct-link exceptions (including
_GetDlgItem, gabObjectCreateFlags, CCPU/SAS and USER adapters) were transitional
cleanup obligations. S19/S20 remove them from production compile/link checking;
the library gate has no original-layout exception list. B translation units
may use only A/B headers and search roots plus platform SDK/runtime inputs.
C-source assembly headers are classified by their actual consuming source
unit; their residence under compat does not authorize B to consume C layouts.
Historical ownership and approval details remain in the
[S19](../etc/evidence/m0-t483-s19-closure.md) and
[S20](../etc/evidence/m0-t483-s20-closure.md) evidence. Legal callback runtime
relationships remain explicit and must not be reported as absent.

Migrating only declarations, or calling an F provider behind a B ABI, does
not remove an outward dependency.

Record dependencies on named product images at launch, dynamic load, PE
import or package validation separately from source dependencies. A shared
protocol can connect two products without either importing the other's
private implementation. Requiring a specific peer image still creates a
runtime dependency even when its name never appears in a source include.

### Unit-test hierarchy

The unit-test component tree mirrors the production component tree. Place
each unit under `test/<component>/` with the same component name as
`src/<component>/`, and follow the production subsystem path where one
exists. Classify by the owner of the behavior under assertion. Shared unit
fixtures live under test/support. All integration tests and their setup,
guest stimuli, observers, and cleanup live under test/integration. Tool
unit tests mirror the tools tree under test/tools. Tool integration tests
live under test/integration/tools.

1. Each layer owns unit coverage of its component contracts, including
   relevant normal behavior, boundaries, failures and resource lifetime.
2. An outer unit asserts its own decisions, handoff, state transitions,
   rollback and result propagation. It may use permitted inner dependencies,
   with the inner component's own tests covering that provider's behavior.
3. A unit must never test or require a production implementation in an
   outer layer. Follow the production component boundaries for same-layer
   dependencies as well. A test double may supply a boundary input without
   linking or running the outer provider. Test a real cross-component
   composition as integration.
4. Check the actual provider of the asserted behavior, the source and
   headers used to build the unit, and the production symbols it exercises.
   An archive name, a fixture's directory or a passing runner alone cannot
   establish ownership or coverage. Record the owning assertion before
   removing a duplicate from an outer unit.
5. Match subcomponent and platform as well as component. A shared binary
   or a generated fixture grants no extra access to another owner's private
   state. Keep portable assertions with portable policy and native observations
   with the binding. Put checks requiring real product peers in integration.
   Follow [L0 correspondence](CODING.md#l0-unit-correspondence).

### Cross-image ABI and implementation ownership

A product image may publish an interface implemented by another component.
A consumer may use that interface through a documented cross-image ABI
when the actual provider, required state and required implementation
callbacks are all within the source dependencies permitted to the consumer.
This is compliant even when an outer product image publishes the interface.
The image owns export composition. Implementation and state retain their
source owners.

Record any named-image requirement as a binary load or runtime dependency.
Check implementation dependencies separately by following imported symbols
and indirect calls to the actual providers. An outer-layer body, required
private state, or required implementation callback remains an outward
dependency even when reached through an export or function pointer.
Changes to the ABI surface follow the existing admission rules.

OpenNT's VDMREDIR and VCDEX imports from ntvdm.exe (C0134) are an example.
The executable publishes inward-owned operations for the modules in its
process. Keep the ABI record and the verified import-to-provider mapping.
Reuse that evidence while the relevant ABI and provider ownership remain
unchanged. Recheck only the bindings affected by a change.

The x86 worker exposes XP stdcall services to retail VDDs and dispatches
their callbacks with the same convention. The CCPU keeps its internal ABI.
NTVDMD and VJOY also import the worker ABI. For example, the worker publishes
C2's `VdmMapFlat` for `dbgdll` and C2's `VDDInstallIOHook` for VJOY. Resolve the
remaining imports by their source providers when changing those interfaces.

### Shared ownership restrictions

For the owner-approved T483 implementation migration, a B contract forwarding
to an outer implementation does not satisfy inward implementation ownership.
Move reusable compatibility bodies, their necessary state and cleanup together;
the product may compose those B-owned objects and select lifecycle timing.
Do not move the whole product session, introduce duplicate binding/state
machines, or conceal an outer session accessor behind an opaque callback.
Original algorithms and canonical private layouts remain C-owned. B adapters
use the reviewed B-owned synchronous callback contracts, without including C
private layouts or directly linking private C implementation. Product request and
completion authority remains product-owned. Record source dependencies,
implementation ownership and runtime protocols separately. Existing service
tables remain transitional until their complete chains have been migrated and
verified, not evidence that their implementations already reside in B.

Owner clarification permits a minimal B-owned core session when retained
MVDM operations require instance-scoped compatibility state. Reuse the
existing compat host context and its binding/resource mechanism rather than
introducing a parallel session or TLS registry. Keep stateless compatibility
operations independent of that context. F composes the B context and retains
product task identity, scheduling, cancellation/completion policy and worker
start/stop authority. This is not permission to move the entire product
session into B or restore the retired private B-to-C exceptions. Audit actual callback
targets, including memory providers and cleanup functions; source-independent
headers and a B-owned registry alone do not prove inward implementation.

For each proposed B function, apply the owner's responsibility test: after
removing knowledge of Run16, NTSRV, NTCON and the concrete task chain, can
the function still completely explain its behavior? Saving input, reading
it within its lifetime and releasing it normally passes. Creating a VM
frontend for a request, choosing Run16 or reporting task completion does not.
Original CPU/subsystem algorithms and canonical private C representations
remain C responsibilities; their reviewed adaptation may reside in B using the typed provider boundary,
without inventing a second algorithm or layout.
Split mixed responsibilities; callbacks must not conceal the product knowledge.

Product components select shared source from common, lib, kvm, lib-win32, mvdm-host and
non-mvdm, not another product component's private implementation. NTVDM and
NTVWM may share worker-base; no other component may depend on it, and
worker-base may depend only on those shared owners. Generic library code must not
depend on product common, executable-private code or worker-base. Explicit runtime protocols and
NTVDM-provided module ABIs remain separate from source ownership. Shared
BaseSrv client and transport mechanisms belong to common/base-srv; service
authorization, task and lifecycle decisions remain NTSRV-owned.
A single consumer may select a complete BaseSrv client transaction.
Group it by protocol responsibility alongside its peers. Keep command
policy in the caller and link only selected objects.

## Owner-approved synchronous callback composition - T483 S14

Inner components may define typed callback interfaces for outer-owned product
operations. The outer component registers its implementation; the inner body
must own its actual preparation, validation, mechanism state and rollback,
not forward the complete implementation back outward. Record actual callback
targets, calling thread, borrowed-state lifetime and unregister/join ordering.
Such reviewed dependency inversion is permitted; it is not a private outer
header or link dependency and must not be reported as having no runtime peer.
This clarification supersedes the earlier blanket prohibition on required
outer implementation callbacks for this bounded composition pattern.

Do not introduce queues to decouple same-thread logic. Move the implementation
inward or use the inner-owned callback interface. Queues are only appropriate
for a demonstrated cross-thread or cross-process handoff; reuse the existing
handoff instead of adding a second queue, scheduler or lifecycle authority.
For VM command admission, retain the existing threadpool submission and its
success/failure contract. The proposed P158 ready-queue replacement is rejected.

## Queue and state-machine admission

These requirements apply to new design and maintenance, not only to a cleanup
pass. Same-thread logical decoupling must use inward code placement or an
inner-owned synchronous callback. Do not substitute queues, event pumps,
polling or extra threads merely to avoid a source-layer dependency.

Before adding or retaining a handoff queue, identify the actual producer and
consumer threads/processes, the required buffering/ordering/lifetime, and why
the existing scheduler or transport cannot own it. A real cross-thread/process
boundary is necessary but does not justify a duplicate queue. Preserve required
thread affinity and reentry behavior; do not replace asynchronous work with a
blocking callback when that would deadlock or stall guest execution.

Each responsibility has one authoritative state machine and resource owner.
Additional state must represent a distinct required fact or a documented derived
view with explicit invalidation; it must not compete for admission, cancellation,
completion or cleanup. Prefer direct error propagation and existing terminal
handling over speculative retry/fallback states. A retained queue or state
machine requires concrete behavioral evidence, not a component name or presumed
future need. Review registration, ownership transfer, ordering, failure, reentry
and shutdown in the complete producer/consumer chain before accepting a change.

## Original behavior and modern host responsibility — T447

This owner-approved rule applies retrospectively to all T447 implementations,
including existing code. Apply modern Windows host selection per control.
Prove Win16 behavior before retiring a selected control algorithm. A
complete NT4 USER port remains outside this boundary.

- Original code owns the explicitly retained WOW conversion, scheduling and
  selected control, menu and dialog algorithms. Calling native drawing,
  timers, window or message services does not itself replace those algorithms.
- Modern Windows owns real HWNDs, actual object existence, host geometry,
  message facilities and desktop resources. Never interpret an opaque native
  token/pointer as an NT4 private object or infer private flags from an
  approximate public observation.
- The adapter owns necessary identity/representation/encoding conversion,
  references and invalidation, rollback, callback nesting and execution
  restoration, and result/error/state transfer. It is not a third control
  engine. Each state has one authoritative owner; derived projections require
  explicit publication/invalidation rules and cannot override native reality.
  Original behavior-private state may remain in original structures.
- Window appearance is owned by modern Windows in this repository. Any
  separately developed styling layer is outside its protocols, builds and
  lifecycle contracts.

For every functional chain, first attempt direct original reuse, then bounded
service/data adaptation. Identify the precise unavailable private mechanism
and dependency closure before considering a smaller public-host or authored
replacement. Record preserved and changed observable semantics and evidence.
Neither original provenance nor native availability alone proves suitability.
Do not recursively import the kernel/USER server for an auxiliary function,
or bypass an original behavior merely to simplify its adapter. Existing
approval covers registered corrections, not additional semantic concessions
outside the bounded exception below.

Owner subsequently approves the S3 observed-recipient default-color boundary
and applying the same principle to equivalent cases: when required native
private state has no reliable supported producer, delegate only the smallest
dependent default operation to its modern host owner. Retain the original
algorithm, application-callback selection and owned behavior state. Record
the unavailable input, exact substituted operation, observable difference and
positive/negative/lifecycle verification before delivery; do not invent an
NT4 flag from approximate observations. This is not permission to replace
whole controls, alter message/callback ordering, or broaden guest access.
The admitted color instance is WM_CTLCOLORSTATIC default handling for the
different-thread recipient lacking recovered creation facts; recipients with
those facts and other messages retain original processing. Equivalent narrow
host-default cases need no repeated approval; materially different behavior
changes still require a separate decision.

Audit existing historical compatibility code, imports, replacements and host
delegations by functional entry/call chain. Each row records original owner
and dependencies, actual owner of every key state, identity/lifetime/nesting/
destroy/failure rules, retain/remove/merge/restructure disposition, test
evidence and unproved boundaries, and mirror diff/exception accounting.
Use a finite remediation list within existing S boundaries. Foundation defects
remain foundation obligations even when discovered in a control; do not move
them to a later feature merely to close the current S. Guest modification or
recompilation remains prohibited. Grouped background verification and coherent
publication gates remain unchanged.

Native callback exceptions follow that same ownership boundary: modern USER
defines the handling of an exception not caught inside a native WNDPROC.
WOW64 does not guarantee that an application's outer SendMessage exception
handler executes. Do not change process exception policy to force that
fast-path-dependent result. Exceptions actually propagated to the project
native-service boundary must still run its complete original cleanup and
restore execution, errors and object state. Preserve original WOW guest
exception handling; this clarification never authorizes swallowing adapter
failures, removing exception assertions or treating process exit as recovery.
Test supported native callback-local handling and separately inject a
propagating service exception to prove the actual boundary's unwind.

## Owner-approved T447 dialog procedure boundary

For recovered dialogs, the actual HWND's modern USER dialog-procedure slot
and message-result slot are authoritative. Use supported A/W procedure
save/restore and invocation, and native WM_NOTIFYFORMAT dispatch/default
handling. Exact NT4 procedure-token representation and old notification
default details are not guaranteed. This narrowly approved boundary does not
delegate original creation, modal loops, focus, default-button/navigation,
controls or original resource cleanup to the host.

Do not create helper windows, decode private host layouts or retain competing
procedure/result storage. Initialize and retire native storage on the actual
dialog; task teardown must not call guest callbacks. Prove exactly-once
callbacks, A/W restore, nested destruction, creation rollback, normal/task
cleanup and handle reuse before delivery. Guest changes remain prohibited.

## Owner-approved T447 external observation semantics

Owner additionally approves the S3 style-mutation service boundary: modern
USER performs the real window style mutation and may send WM_STYLECHANGING
and WM_STYLECHANGED even for pre-4.0 windows. The NT4 version-gated absence
of these notifications is not promised. Retain original client validation
(including initialized ListBox guards), private-word policy, and the existing
execution/lifetime/result/publication boundary. Do not filter these messages,
add helper windows, mutate guest state or maintain a second authoritative
style. This approval does not waive unrelated original behavior or authorize
opaque CPD decoding through a helper window.

Route E expressly permits boundary-updated external USER object observations
under the [copied-view contract](../design/ARCHITECTURE.md#wow-copied-user-observation-boundary-t447).
Do not claim native live-heap equivalence, use external freshness as a global
callback admission gate, or extend this exception to stale required local
mutations. It does not authorize guest changes, a second object authority,
private USER-server reconstruction or a new scheduler.

No runtime component, thread, polling loop, IPC or mirror relocation is admitted.
This bounded source-root approval supersedes the root restriction only for
this owner; Current Work still controls implementation-stage admission.

Owner's revised sequence first admits an isolated library/UI experiment with
an authored standalone Win32 GUI test fixture. It links only the style library
and ordinary host APIs, not other product components. The test executable stays
under build and is not shipped as an eleventh runtime image. No product consumer,
protocol or deployed release changes in that stage; subsequent integration waits
for owner-confirmed experiment stability and separate stage admission.

## Owner-approved selective native component migration

Owner admits x64-only run16/NTCON/NTMON migration and subsequently adds
the single NTVWM's native x64 audit/design after the delivered
single-worker/dual-Hook baseline; initially only audit/design is active.
This narrowly supersedes old x64 build exclusions for those consumers and
their separately compiled native dependencies. S6 adds the audited NTSRV AMD64 port; NTVDM/WOW32/
VDMREDIR stay x86. No new worker, helper, source root, guest port or original
algorithm rewrite is authorized. Native process-local ABI and fixed-width
wire ABI remain distinct; source-first mirror and resource rules still apply.
The active packet governs implementation admission, not this exception alone.

## Owner-approved T431 S2 native hook boundary

T431 S2 originally admitted one x86 DLL with Detours. Current builds use
the shared MinHook implementation under lib-win32/process-hook. Preserve
license notices. T513 S7 retires the source hash pin. NTVWM and controlled CUI/GUI
callers use the same suspended-child installation mechanism. Run16 consumes
context only, never intercepts itself. No worker policy/rendering moves into
the hook. GUI propagation grants no character frontend ownership. T431 S2
excluded helpers, global hooks, Registry/host mutation, mirror changes and
x64/private WOW64 work. For current widths see the [component](../../src/nthook-dll/README.md).
This finite root admission supersedes the root restriction only for this owner.

## Owner-approved T424 S7 library reorganization

The owner explicitly plans src/common as the successor to src/interface after
S6 naming delivery. Until that implementation, the existing interface layout remains
current. In S7, keep protocol declarations/version identity/service IDL in a
declaration-only submodule; separately select audited project-added shared
transport, codec, authenticated-client and Console-snapshot implementations.
This bounded approval supersedes the generic-common prohibition below only
for these cross-component mechanisms. It creates no executable/helper or
generic compatibility framework. Common cannot depend on EXE-private code or
worker-base; worker-base remains worker-only and may use neutral common modules.
Resource ownership, authentication policy, service records/retirement and
frontend rendering remain with their existing owners.

Final S7 owner clarification places both protocol families and suitable shared
client/transport mechanisms in common: NTSRV control uses RPC, direct
NTCON-worker I/O uses named pipes. Common is their source/library carrier,
not a service relay or a shared scheduling authority. Worker-base may depend
on common, never the reverse. Do not migrate worker I/O to RPC.

S7 also provenance-classifies and splits project-added NTSRV base_service.c
implementation into bounded service-private modules. Original OpenNT/MVDM
source stays in its upstream-relative mirror; preserve original algorithms,
ordering and minimal registered hooks, with pinned-source diff accounting.
Do not extract original execution/completion into common/worker-base.
See the [S7 checklist](../etc/operations/t424-worker-frontend-renaming-plan.md#s7-common-library-and-service-source-separation).

Owner's subsequent closure direction transfers the complete service block
ledger and physical split to the next S8. S7 retains common and the two
protocol families; all ownership and mirror restrictions still apply to S8.

T514 supersedes the original shared byte-pair requirement. Guest VGA
pairs and optional style triples retain their glyphs. Native Unicode
transactions must not send a second OEM frame to the desktop frontend.
One KVM session and publisher serve both formats. Only the shared Broker
reads physical Console input. Its Raw lease survives worker changes.
The four frozen trees may not acquire local patches.

Owner admits src/interface as the single owner of cross-component protocol
declarations: worker/frontend frames and input events, service registration,
submission/completion, management/control, version identity and RPC IDL.
It contains no transport, authentication, scheduling or lifecycle implementation.
Generated RPC files remain under build/. This replaces product-abi and the
service-owned IDL placement; implementations remain with their executable owner.

Latest NTVWM backend selection: an ordinary hidden Console, owned and attached
by NTVWM itself. All private helper/bootstrap processes are prohibited. NTSRV
may not own Console/ConPTY resources; NTCON is presentation-only. This overrides
ConPTY ownership references below without changing independent worker identity,
original DOS/WOW ownership, text-frame ABI or verification requirements.

Owner admits src/worker-base for project-added worker mechanisms reused by
ntvdm-exe and ntvwm-exe. run16-exe, ntsrv-exe, ntcon-exe and ntmon-exe retain
their own worker-handling code, with one common path and explicit kind branches
where necessary. They do not link worker-base as a generic shared library.
It owns no scheduler, original DOS/WOW policy or frontend presentation. Shared
worker clients, transport, validation, cancellation, frame/input codecs and
handoff/completion mechanisms belong here when their full contracts agree.
Audit provenance, including project additions inside mirror files. Original
execution, completion, blocking/resume and cleanup stay in their original owners.

For these rules, `mvdm-host` names the host root of the selected OpenNT
`base/mvdm` tree; `mvdm-guest` contains the owner-selected guest subtrees.
Both preserve their original relative paths and provenance.

1. The production source owners include `mvdm-host` and `mvdm-guest` (with
   manifest-declared host, guest, tool and firmware slices), `non-mvdm`,
   `compat`, declaration-only `interface`, `worker-base`, and the
   executable-owned `run16`, `basesrv`, `ntvdm`, `monitor` and admitted
   `ntcon-exe` and `ntvwm-exe` roots. NTVWM owns its admitted native Console
   backend, using its own ordinary hidden Console, not ConPTY or DOS/WOW policy. NTCON
   owns visible Console/Window, the logical page and input/frame routing.
   NTVWM publishes text only. NTCON must not implement a backend-specific
   terminal renderer. The frontend owns character-session presentation. Run16
   retains only launcher/direct-target completion duties. T418 has retired
   generic `app`, `session`, `broker` and `adapter-*` production roots;
   retained README-only directories are historical move markers. No generic
   general-purpose `common`, `compat` or `win32api` component may be introduced; the admitted `compat` root is restricted to the historical ABI boundary described below.
2. `mvdm` is the sole complete selected OpenNT `base/mvdm` physical mirror;
   its manifest-selected executable slice is the MVDM host-runtime mirror.
   `non-mvdm` is the sole original non-MVDM OpenNT host-service mirror and
   location for separately admitted load-only OpenNT inputs. It contains every
   separately accepted original owner package, not only the
   first Base VDM slice, and accepts only a required original slice after host-service selection and a complete
   package-boundary audit prove a
   direct selected-MVDM caller; a retained original algorithm/state-machine
   benefit; a finite outgoing closure through public modern APIs, existing
   bounded adapters or a specifically admitted small adapter; and no need to
   import an NT4 system/product shell. CSR/CSRSS, NTDLL CSR transport, the
   full BaseClient/Kernel32 product, Win32k and USER/GDI server are stopping
   boundaries, not recursive import candidates. Kernel VDM may enter only as
   an individually admitted `non-mvdm` semantic carrier when its original
   owner is outside MVDM; original MVDM owners stay in `mvdm-host`. For a
   direct MVDM consumer: it preserves original shape and has a finite
   standalone ABI, while an adapter owns only that ABI binding. Kernel
   scheduling, trap/fault installation, ring-0 V86 switching, private CSR
   transport and `CPU_30_STYLE` remain stopping boundaries. Every accepted and
   rejected candidate has a complete source/ABI/final-disposition record in
   the shared host tracker. Original MVDM support carriers/libraries remain in
   their original-relative `mvdm-host` paths; independent historical tools
   belong to `mvdm-tools`. A tool is never a host
   runtime dependency merely because it is independently buildable.
   `mvdm-softpc-firmware` owns only selected original immutable firmware/ROM/
   data inputs; it is neither a host-runtime library nor a machine executor.
   `ntvdm` stages an admitted immutable input through the selected backend
   binding. Executable `softpc.new/base/*` packages belong to `mvdm-host`.
   The `compat` layer owns named host ABI bindings and conversions to
   modern Windows. It owns no product policy or MVDM state.
   For source-function BFS, zero-degree is all original definitions in
   `mvdm-host` plus their transitive resolved call closure while each physical
   original definition remains selected OpenNT `mvdm` source already mirrored
   under a `mvdm-*` component. Existing but unreachable support, tool, firmware
   and guest definitions are not zero-degree. The rule creates no runtime link
   edge and matches source identity rather than function spelling.
3. The selected executable `mvdm/softpc.new` source composition is the sole
   production machine implementation and owns its original CPU, memory,
   firmware and PC-device semantics. `ntvdm` owns only the reached
   same-shaped SoftPC/CCPU, monitor, Win32, Redirector, WOW, VDD and debugger
   bindings. They preserve original name, ABI, ordering and failure shape, do
   not become an alternate provider, and never include Bochs or CPU30.
4. `compat` owns the unavailable `NtVdmControl` ABI; original DEM owns its
   directory-enumeration fallback. No production callback provider is installed.
   `compat` owns the process-local `VDM_TIB` storage, its thread binding and
   the selected printer operations on that layout. `ntvdm` invokes the binding
   at worker startup. Original DPMI code retains interrupt/fault semantics.
5. `ntvdm` owns one active imported MVDM host context per worker process:
   its local session, leases, resources, completions/events and teardown. No
   raw local pointer enters guest state or a cross-executable ABI. Multiple
   worker processes are permitted; multiple imported MVDM contexts in one
   worker require a separate reentrancy/global-state audit.
6. `run16` owns CLI admission/parent behavior. `monitor` owns only native
   Console management presentation and client selection state. `basesrv` owns the versioned
   IPC endpoint, cooperative registration, identities, command queue and
   original BaseSrv-record assembly, including copied task snapshot and
   broker-authorized registered-task termination; it cannot acquire
   machine/BOP/guest semantics or recreate CSRSS. `monitor` never enumerates
   or controls unrelated Windows processes.
7. DOS child programs, COMMAND re-entry and multiple WOW16 tasks inside one
   machine are intra-session guest/task lifecycles, not separate VDM sessions.
8. `basesrv` is the per-user process boundary for cooperative VDM
    registration, stable identity, command queues, notifications, leases and
    cleanup. It may recover source-proven observable BaseSrv coordination
    contracts but must not recreate CSRSS, scan or control unrelated processes,
    or acquire machine/BOP/guest semantics.
9. Broker command records are versioned and fixed-width. They contain stable
    broker IDs, never native pointers, sender-local HANDLE values, local mapping
    tokens, guest pointers, CRT objects or cross-process callbacks. The
    owner-approved resource-transfer exception permits a separate authenticated
    OS-managed capability attachment for required file, pipe, event and process
    resources. Only the recipient's valid local reference may be materialized;
    it is not a cross-process identity. Preserve rights, aliasing, file position,
    lifetime and rollback. Console handles require a separate local binding.
10. Guest width and host width are orthogonal. Imported MVDM code observes
    original 16/32-bit ABI values; directly composable native x86 resources
    retain their original process-local carrier.
11. A fixed-width original ABI that cannot carry a native value may own the
    smallest source-shaped table required by that ABI. It must not become a
    shared session mapping/token service.
12. A native resource never enters guest state or broker command records.
    Broker resource attachments are limited to the rule 9 exception. Native
    x64 is not a product, build, runtime or acceptance target.
13. Numeric data is not an opaque identity. Lengths, offsets, times, flags,
    errors, registers and guest addresses retain original semantics and must
    receive explicit range and overflow validation.
14. Historical guest-pointer calls may expose a native pointer only through
    the `ntvdm/softpc` family with a checked synchronous mapping lease with address, span,
    access and epoch. No such pointer crosses an ABI or reaches asynchronous
    work.
15. `mvdm/dos/v86`, `mvdm/bin86` and `mvdm/wow16` are complete load-only
    mirrors. Their source, objects, libraries and products never satisfy
    a host symbol. ntvdm loads manifest-selected immutable bytes through
    the selected backend binding.
16. The selected OpenNT tree is one package-scope union of the pinned OpenNT
    and OpenNT-4.5 MVDM baselines. Every target path has one selection;
    conflicts are decided at complete-package scope with provenance. Parallel
    edition roots and undocumented file-level hybrids are forbidden.
17. For MVDM and retained original services, audit current or quarantined
    project-owned candidates first. Then use directly composable original
    source, the smallest same-shaped adapter/build seam, or a registered
    external-code intrusion, in that order. Author new behavior only when
    no usable source remains. A candidate may be selectively copied only after
    per-file provenance, owner, dependency, behavior and test review; no whole
    component tree may be revived by default. Convenience and trace order do
    not justify skipping a rung.
18. Every mirror file is exact upstream, a registered true subset, or a
    registered same-shaped minimal modification. Every changed imported
    expression carries `DIVERGENCE:` and a component README register entry.
19. A material added body belongs in the named adapter/ABI family that owns
    its unavailable modern boundary. A new mirror path is permitted only for
    an actual original OpenNT file, at its original relative path, after the
    required provenance and package-boundary admission. It may be byte-exact,
    a registered true subset, or a registered minimal same-shaped adaptation.
    Project-invented files may not enter `mvdm` or `non-mvdm`. A mirror
    change must belong to that file's original owner.
20. Do not introduce general-purpose `compat`, `common`, `adapter-host` or
    `adapter-common` roots. A new specialist adapter requires a complete
    original owner-package and ABI audit plus explicit admission.
21. Modern host integration may use public Win32 filesystem, device, process,
    console and IPC APIs under ordinary permissions. The product may take a
    **read-only** Windows Registry baseline for explicitly admitted original
    Registry roots. `NTVDM.REG` beside `ntvdm.exe` is the product-owned
    persistent overlay: its values, key deletions and value-deletion
    tombstones take precedence; a value absent from that overlay is then read
    from the admitted system key. A missing value in both reaches the unchanged
    original caller, which alone chooses its original default/failure branch.
    All original creates, sets and deletes update the in-memory overlay and
    atomically write only `NTVDM.REG`; concurrent workers serialize commits.
    The product must never write, create or delete data in the Windows system
    Registry, and it must not modify/rebuild Windows system components or
    require installation mutations to start or sustain itself.
22. The current host build profile is MSVC Win32/x86 `/MT`, with the original
    SoftPC CCPU40 executor selected by `CPU_40_STYLE`. Native x64 is not a
    current compilation, linking, runtime or acceptance profile; x64-only
    issues do not authorize a diff unless they demonstrate an
    architecture-neutral mapping-manager correctness defect. `CPU_30_STYLE` is the
    retired NT4 kernel-VDM V86-monitor contract and must not enter any
    project-owned compilation, linking, runtime, fixture or acceptance input.
    Any later cross-process interaction uses only an
    admitted fixed wire ABI.
23. Original SoftPC CCPU40 is the sole session machine backend. A session has
    no fallback or simultaneous executor. Every functional test records its
    x86 CCPU40 row. Pure source/build-audit work may state why it has no
    machine row; selected translation units compile and link on that profile.
24. `src.old/` and comparison repositories are evidence only and must not
    enter source, build, link, runtime or acceptance manifests.
25. The `mvdm-host` support paths may be linked only after the package/symbol
    tracker records their original consumer, exact interface shape, binding
    owner and x86/x64 disposition. `mvdm-tools` may never be linked into `ntvdm` or
    an MVDM host runtime. `mvdm-softpc-firmware` may not be compiled or linked
    as a host provider; `ntvdm` may stage its immutable inputs only through the
    selected machine backend. Executable `softpc.new/base/*` source packages
    belong to `mvdm-host`, not the firmware component.
26. Mirror similarity is a release property.  An original package may not be
    relocated into an adapter or replaced by autonomous code merely to reach a
    build.  Retain upstream path/name/control structure in the mirror; use a
    registered local `DIVERGENCE:` hook only for a minimal binding. A material
    added mechanism belongs in a named adapter/ABI family, never a mirror
    overlay.
27. NTVDMx64-derived declarations or missing-provider fallbacks must have a
    register row identifying their caller/interface shape, provenance, reason,
    x86/x64 disposition, mapping-manager use and removal condition. They live
    in the named adapter/ABI family, never as a mirror component or a new file
    below `mvdm` or `non-mvdm`.

### Runtime service scope

Common owns the local SessionId, authentication LUID and decimal Run16Id
endpoint. An instance number is a selector only. Keep RPC authentication,
process validation, both version checks and NTSRV lifetime authority.
Use the owning service installation for its workers and providers. Permit
same-version clients from another installation. Retain the fixed module
paths and compare static versions before using a project peer. Delivery
owns file hashes. Never stamp a build identifier to route a running process.
