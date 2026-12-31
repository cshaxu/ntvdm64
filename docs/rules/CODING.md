# Coding Rules

Project-owned non-mirror text uses LF in both the working tree and Git. Original
mirrors, pinned third-party inputs, immutable evidence and media retain their
original bytes; do not normalize their line endings.

## Explicit approval for protected source

T514 protects the four shared trees (src/lib, src/kvm, test/lib, test/kvm).
Import exact approved upstream trees only. Resolve defects upstream.
The shared trees and original mirror code are
read-only by default. Before any change, identify the exact scope, reason and
diff cost and obtain explicit owner approval. Earlier blanket approvals for
small mirror increments do not authorize new changes to these sources.
Read-only inspection and building unchanged sources remain allowed. Preserve
other sessions' changes; this rule does not authorize reverting their work.

Owner clarification for T485: the above per-change mirror read-only restriction
applies to S24 cleanup only, not S25 XP component/interface upgrades or S26
non-mvdm mirror minimization. Those admitted scopes may modify mirrors under
the ordinary original-first, evidence, diff accounting and delivery rules.
This does not authorize original guest binary modification/recompilation or
remove the separate shared-tree restriction.
Owner update 2026-12-02: for similar private-drive filesystem integration
changes, the owner grants standing approval when both the protected-source logical diff-point
count and total added plus deleted lines are single-digit (at most 9 each).
Measure the complete coupled change; do not split a larger change to qualify.
Record its scope, necessity and measured cost, then implement and verify without
asking again. The concrete COMMAND three-file +6/-3 patch is explicitly approved.
This does not authorize unrelated changes or waive validation/provenance rules.

## Tools CMD interpreter boundary

Except for the verification operations below, every CMD under tools, including APPLY/UNAPPLY/SETUP/
WIN/DRVCFG and build entrypoints, to avoid scripting-runtime dependencies.
Patch packages use CMD and existing native tools, without CMake. Build and
build-generated staging entrypoints may use CMD/CMake. Direct or
transitive Node.js calls are forbidden, including a CMake command that launches
JavaScript. Existing native file tools and compiler/linker toolchains retain
their roles. Do not replace Node with another scripting interpreter or an
agent-bundled runtime. Independent tests/audits invoked explicitly remain outside
this CMD invocation-chain rule. This supersedes the T492 allowance below for
these production entrypoints.

## Delivery and gate implementation

Use the [three entrypoints](ARCHITECTURE.md#build-test-and-delivery-ownership)
and the [execution levels](EXECUTION.md#mandatory-host-delivery-entry).
Implement reproducible build and test fixes in the shared scripts.
Do not require per-session preparation, local patches or edits to generated
files. A test that requires an isolated environment must verify that the
requested isolation took effect and fail if unavailable.
Only test execution through `test.cmd`, documentation governance and reviewed
evidence inventory/cleanup through `delivery.cmd` may invoke the existing
Node.js verification tools transitively. Keep release compilation, staging,
publication and guest package commands free of that dependency.

Use CMake and CTest from the configured tool path. Derive fixture paths from the
configured layout and build dependencies before running gates. WOW requires
`worker-window-snapshot.exe`. Never substitute `window-inspector.exe`.
Resolve [layer scope](EXECUTION.md#layer-selection) before selecting
fixture targets, including individual cases of mixed-owner groups.

Share a test image only with compatible objects, ordered providers, ABI,
compiler options and initialization. Require an explicit case selector and
reject missing or unexpected arguments. Start a fresh process per logical
case and preserve its name, assertions, map checks and CPU classification.
Deduplicate immutable publication inputs within one phase. Keep independent
destination checks. Rollback must distinguish unchanged rows from moved files.
Integration filters must leave the in-scope unit checkpoint intact. Propagate
nonzero exits, reject missing prerequisites, isolate run outputs and verify
receipts against the selected package. Treat review lists as literal data.
Never stage by wildcard or directory. Use the existing reviewed cleanup tool.

## T492 owner-approved script replacement

Owner2026-12-05 authorizes CMD/CMake first and JavaScript where they are unsuitable
for necessary PS/PY replacements. This supersedes the earlier CMD-only prohibition
for work admitted under T492, including its tool/build workflows. Reuse current
native tools; do not introduce PS/PY wrappers, duplicate engines or a new native
program merely to avoid JavaScript. Document the JS runtime and dependencies.

## Production build scripting

Use CMD and the approved CMake build scripts for product build, generation,
packaging and publication. Do not add Python, PowerShell or JavaScript
dependencies to those operations, including through wrappers.
Native compiler/assembler/linker/resource/IDL and build tools remain allowed;
do not conceal general-purpose orchestration in another script mode.
Independent test/audit runners are outside automatic conversion, but must not
remain required interpreters in the resulting build/publication chain.

### Windows Setup media backups

Win101, Win203, Win3x and Win9x Setup patch packages preserve each replaced
media file by renaming it in its original directory to `<original-name>.BAK`.
Do not store permanent original, adapted or backup copies in PATCH. Temporary
staging is removed before return. UNAPPLY restores the adjacent backups and
removes them after successful restoration. Existing backups must never be
silently overwritten. Keep the no-argument interactive APPLY/UNAPPLY workflow.
Assume matching current APPLY/UNAPPLY versions. Do not add legacy-layout
migration or obsolete-copy cleanup paths to these production scripts.

Unit tests follow the tested component and subcomponent under `test/`, e.g.
`test/common/rpc` and `test/lib-win32/pipe`. A unit may use its target's inner
dependencies, never reverse-depend on outer product components. Tests of actual
integrated product execution belong under `test/integration`; dependency count
alone does not determine the test type. Test-only compiler seams are local to
the owning test, while production integration and policy remain outside generic
library units.

Repository test sources have one root: `test/`. Do not recreate `tests/`.
Compiler objects and diagnostic logs belong under their owned `build/` directory,
not the repository root; specify compiler output paths explicitly. Installed
runtime fixture directories such as `O:/winnt/tests` are a separate contract.

## Component symmetry

E peers use flat frontend-base and worker-base owners. Pair channel.c
with channel_test.c on each side and qualify channel_open and
channel_close by owner. The frontend service owns its reader through
channel_internal.h. Only the service interface is public. Workers expose
their channel and input watch separately. Neither peer includes or links
the other. NTVDM composes both roles. NTCON consumes only the frontend
role and NTVWM only the worker role. Prefix helpers with the owner and
insert test_ for test code. Keep production signatures on test doubles.

Use responsibility names in owned paths, source, build targets and tests.
Reject OpenNT as a prefix or embedded token regardless of case. Preserve
authentic provenance and negative tests. The [S8 inventory](../etc/evidence/t516-s8.md)
documents the fixed mirror spellings. T518 S1 P2 retires private slots
15, 17 and 18. Keep 16, 261, 262, 276 and 324 ordinal-only.

F image owners use the same role stem under src and test. Keep related
headers and implementations together. Use lower_snake_case stems and
prefix file-scope C symbols with the image name including exe or dll,
then test_ for fixture helpers. Use upper case for macros and enum
constants. Register exact external names and their consumers in
tools/audit/host-bindings.csv. Keep ABI spellings for CRT entries,
generated RPC methods, loader exports, assembly and mirror bindings.
Check cross-owner fixture imports against tools/audit/host-test-imports.csv.
Do not make one image a library for another. Place multi-owner tests in
integration and keep their build registrations in sync with moves.

For lib-win32, pair src and test by lower-case hyphenated module.
Use lower_snake_case stems and expose only role_interface.h contracts
across module boundaries. An interface must not import private headers.
Tests may inspect their own provider. Production cannot import tests.
Qualify C file-scope names with lib_win32_module_ (hyphens become
underscores), test helpers with lib_win32_module_test_, macros and enum
constants in upper case. Name output pointers out_role and keep existing
ABI argument order. Record fixed bindings by file, name, consumer and
reason in the gate. Preserve third-party internals.

Use lib-win32-module-role targets and lib-win32.module.role CTest names.
Update consumers, fixture selectors and registrations together. Extend
tools/audit/verify-component-symmetry.mjs and its test/tools/audit
counterpart for each admitted layer, retaining previous checks and
incoming edges. See the [host record](../history/m0-t516-closure.md).

Apply the same ownership rules to compat with compat_module_ and
compat_module_test_ prefixes and compat.module.role CTest identities.
Use base, server, command, console, guest-fs, guest-memory, worker,
vm, wow, redirector and runtime for implementation roles. Keep XP SDK
and ABI declarations in xp-abi. Preserve include paths required by
unchanged mirror callers. Register each fixed header with its module
and actual consumer in tools/audit/compat-interfaces.csv. Record
binding names by exact file, consumer and reason in compat-bindings.csv
and compat-test-bindings.csv alongside that inventory. No directory-wide
exemptions or forwarding headers. Reconcile the native fixture graph
as well as CTest. Keep cross-component scenarios in integration.

For test/non-mvdm and test/mvdm-host, preserve the subsystem hierarchy
with normalized directory segments such as softpc-new and xms-486.
Use non_mvdm_owner_test_ and mvdm_host_owner_test_ for local helpers
and upper case for macros and enumerators. The host implementation
and include fixtures share the host role. WOW32 owns its i386 tests.
Keep XP source paths literal when reading the mirror. Bind fixed
declarations, doubles and symbols used by projected source in
tools/audit/mirror-test-bindings.csv with file, name, consumer and
reason. Do not rename a mirrored symbol to accommodate a test.
Use mvdm-host.owner.role for CTest, and retain externally selected
native runner identities and negative checks.

## T474 BaseSrv source boundary

Shared BaseSrv clients, scope and copied transport live in common/base-srv;
service-private authorization and state remain in NTSRV. Product-specific common/rpc is a sibling, not a parent. Owner admits
independent generic RPC and I/O mechanisms under src/lib-win32/rpc and src/lib-win32/pipe;
lib must not depend on product common or executable-owned code. This owner direction supersedes older NTSRV-client ownership
statements below without altering protocol or execution behavior.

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

S7 also provenance-classifies and splits project-added NTSRV base_service.c
implementation into bounded service-private modules. Original OpenNT/MVDM
source stays in its upstream-relative mirror; preserve original algorithms,
ordering and minimal registered hooks, with pinned-source diff accounting.
Do not extract original execution/completion into common/worker-base.
See the [S7 checklist](../etc/operations/t424-worker-frontend-renaming-plan.md#s7-common-library-and-service-source-separation).

Owner's subsequent closure direction transfers the complete service block
ledger and physical split to the next S8. S7 retains common and the two
protocol families; all ownership and mirror restrictions still apply to S8.

`mvdm-host` is the physical host source root; guest-executed source and
firmware live under `src/mvdm-guest/`. The extracted printer carrier is named
monitor-adapter material.

## Host service selection

Apply the [architecture order](ARCHITECTURE.md#modern-windows-host-services)
to each production call chain before recovering original host code.

- Check availability on the [minimum Windows host](ARCHITECTURE.md#minimum-windows-host)
  before introducing imports, SDK declarations or new API behavior.
  Check both native and WOW64 consumers where applicable. Resolve optional
  newer entry points at runtime and handle absence before calling them.
  Header visibility and `_WIN32_WINNT=0x0A00` alone cannot establish availability.
- Trace the real consumer through build selection, generated bindings,
  exports, callbacks and teardown. Test-only calls cannot justify production
  code. Remove obsolete projections and body checks with the unused provider.
  Keep behavioral coverage at the surviving boundary.
- Prefer a direct import. For a mismatch, put the smallest translation in
  `src/compat`. Preserve applicable widths, encodings, handle identity,
  buffer layout, ownership, callback reentry, failure order and last error.
  Verify the observable differences, including failure and cleanup. Keep B
  independent of private C1/C2 headers and symbols.
- Under T501, compare production adapter lines including required declarations,
  setup and cleanup with the displaced local implementation of the same
  service. Count shared costs once and exclude unrelated code and tests.
  Up to 500 adapter lines inclusive, the limit is 100% of displaced lines.
  Above 500 it is 50%. Ask the owner before exceeding the limit or proceeding
  with an unknown denominator. Do not split a service to change the limit.
- Report XP change points and changed lines separately from actual files,
  lines and bytes before and after. Show Compat cost separately. A smaller
  mirror alone cannot establish a smaller implementation.

## Source-first implementation

- For MVDM and retained original services, recover directly composable original
  source first, then the smallest same-shaped adapter/build shim, then a
  registered adopted-code intrusion. Author new behavior only as a last resort.
- Audit same-owner current and quarantined project code before authoring a new
  mechanic. Selectively reuse/copy only a per-file reviewed candidate that
  satisfies final component ownership, dependency direction and mirror rules;
  never bulk-copy an old component or revive a rejected semantic path.
- Preserve original names, parameters, calling convention, structures, control
  order and failure semantics for the selected original owner. Reassess each
  external host dependency under host service selection.
- Recover package edges before individual symbols. An external OpenNT package
  is not imported merely because a header or unresolved symbol mentions it:
  first audit its complete source/build boundary, select only its necessary
  original file/interface slice, record all outbound interfaces, the
  finite adapter/public-API closure, final file disposition, and any current
  project-owned implementation that it would supersede. Do not recurse into
  CSR/CSRSS, NTDLL CSR transport, full BaseClient/Kernel32, Win32k, or
  USER/GDI server merely to satisfy an import. A Kernel VDM function may be
  admitted only under the source policy's semantic-carrier rule: retain its
  original source under `non-mvdm/<original-relative-path>`, document its
  direct MVDM consumer and every excluded kernel dependency, and confine any
  adapter to the finite unavailable-kernel ABI rather than its state machine.
  A non-original extraction from an MVDM-owned monitor file, such as the
  printer carrier, belongs in the named monitor adapter and is never
  represented as a Kernel VDM import.
- Every project-defined replacement interface records the unavailable
  dependency, rejected earlier rungs, smallest new ABI, failure contract,
  focused test and disposition.

## L0 unit correspondence

Treat the unit corpus as the complete set of in-scope contracts. Apply the
[unit hierarchy](ARCHITECTURE.md#unit-test-hierarchy) and check these properties
when adding, moving or reviewing a case.

1. Match the production owner, subsystem and platform in the test path,
   target and registration. Multiple cases may exercise one implementation.
2. Resolve direct and transitive includes and sources. Only same-owner
   white-box tests may exercise private implementation details.
3. Identify the decision or state transition being asserted, including
   failure and cleanup. Provider assertions belong with the provider.
4. Keep platform types, OS calls and fault injection at the native boundary.
5. Apply the same limits to generated sources, fixtures and doubles.
6. Check compiled objects, link dependencies and options. Share identical
   inputs without rebuilding or widening a test's access.
7. Check real composition separately. Record CPU, ABI and resource needs.
   Count a case once per required variant regardless of scheduling lane.
   CTest names start with the registering component followed by a dot.
8. Move tests, fixtures, registrations and negative checks with the behavior.
   Reconcile before and after selections by identity, documenting renames.

For L0, report the architecture review below as three separate findings on
dependency direction, responsibility and lifetime, and duplication. Together
with the other five areas this gives eight findings. Report unverified
requirements explicitly. A successful checkpoint alone proves execution
of the selected cases, not complete architectural conformance.

## Six areas of code review

Apply these checks to production code, tools and tests during design,
implementation and final review. For refactoring and optimization, identify
the baseline and affected callers before editing. Review each batch and
reconcile the results by component at delivery. Use the existing review
record. Separate production, tool and test changes. For each area record
the change, evidence and remaining risks. Distinguish zero change, missing
measurements and inapplicable checks. Explain omissions. Keep the review
proportionate to the change and report the six areas separately.

1. **Architecture.** Trace real callers, dependency direction, coupling,
   shared state and lifetime ownership. Identify responsibilities moved,
   dependency edges added or removed and changes in actual call depth.
   Remove duplicate abstractions and pass-through layers. Retain boundaries
   that own conversion, synchronization, failure handling or cleanup.
2. **Complexity.** Compare function length, maximum nesting, repeated
   decisions and cyclomatic complexity in the affected paths. Include
   extracted helpers in both the peak and total. For C, start at one per
   function. Add one for each if, loop, non-default case, conditional
   operator and logical AND or OR operator. Count a do-while loop once.
   State configuration and macro treatment. For assembly and other
   languages document the counting method separately.
3. **Defensive code.** Apply [invariant ownership](#check-each-invariant-at-its-owner).
   Identify removed checks and redundant state, justify retained guards and
   verify failure recovery, partial initialization and resource release.
   Check that normal and failure assertions still cover the same contracts.
4. **File organization.** Review file ownership, cohesion, names and directory
   structure. Account for splits, merges, moves and retirements. Explain new
   files and interfaces. Verify affected build inputs, callers, tests, package
   lists and documentation, including stale references to retired names.
5. **Code size.** Report added, deleted and net source lines, separating
   mechanical moves from logic changes. Compare relevant image, code and
   data section sizes and resident memory in the same build configuration.
   Account for code moved into helpers, generated files and test fixtures.
6. **Measured performance.** Follow [optimization evidence](#optimization-evidence).
   Choose workloads for the changed paths, such as startup, file and disk
   operations, timer overhead or DOS window creation and exit. Verify output
   and completion first. For speed comparisons alternate baseline and
   candidate runs with matched inputs, build flags and host conditions.
   Record image and fixture identities, sample count, median, variation
   and tail latency when supported by the sample. Report regressions and
   unmeasured effects. A smaller image alone establishes no speedup.

## Check each invariant at its owner

This rule applies project-wide to production code, tools and tests. During
each review, trace defensive branches to an actual input, caller, lifetime
or failure contract. Remove redundant checks, fallback paths, defensive
copies, resets and state flags when the owner already guarantees the
invariant. Prefer one direct call and one cleanup owner. Do not move the
same complexity into wrappers, macros or test helpers.

Validate external data before use. Keep checks for real failures such as
allocation, arithmetic overflow, partial I/O and ownership transfer. Repeat
a check only when its premise can change, for example after an asynchronous
handoff or mutation. Document the changing premise in the review. Preserve
public failure semantics and test both the rejection and the normal path.
A test calling a private helper outside its contract does not justify extra
production branches. Exercise the responsible boundary instead. Respect
mirror and shared-component ownership rules throughout.

## Optimization evidence

Preserve behavior, correctness and lifetime rules. Evaluate code size,
elapsed time and memory separately; reducing code without reducing elapsed
time is a valid optimization. Owner clarification dated 2026-10-29 requires
reverting an optimization that adds code without demonstrated time reduction.
Do not retain speculative complexity on an expected future benefit. Record
the measured inputs, comparison and tradeoffs. Correctness repairs are reviewed
against their defect contract, not presented as performance optimizations.

## Placement and dependencies

- Place each production file in one of the architecture roots declared by the
  architecture rules. `mvdm` and `non-mvdm` preserve selected MVDM runtime
  (including its original support paths) and accepted non-MVDM OpenNT host
  package topology respectively; package libraries do not create ad-hoc new
  source owners.
- Individually provenance-registered NTVDMx64-derived declarations or missing
  providers belong to the named adapter/ABI family. They must not create a
  file below `mvdm` or `non-mvdm`; an existing mirror file may change only
  when it is the original owner of the logic.
- A newly accepted non-MVDM OpenNT package keeps its original relative path
  below `non-mvdm`. Its private historical boundary, if one is needed,
  uses a named conversion in `src/compat`.
  Neither root may be used as a generic helper collection.
- `mvdm-platform-abi` contains exact original declarations only.
- `session` contains neutral per-instance mechanisms. `broker` contains only
  cross-process registration/queue/notification mechanics. `app` alone wires
  instances and product policy.
- During T418, migrate those responsibilities into their executable owner:
  `run16` owns the parent-side CLI path, `basesrv` owns service transport and
  `ntvdm` owns worker-local session state. Do not add a generic shared Win32
  helper. Process-local Win32 bindings stay with that executable or with its
  named historical adapter. Cross-component copied records, version identity
  and service IDL belong to declaration-only `interface`; broker transport
  and validation implementations remain NTSRV-owned. The admitted
  `worker-base` library contains shared project-added worker mechanisms used
  by NTVDM/NTVWM, including their common protocol client, not their consumers'
  worker-management, frontend server or rendering. Preserve original mirror
  execution and cleanup in place; shared mechanisms use explicit instance
  state, owned/borrowed resource contracts and caller-owned lock boundaries.
- Do not add a generic compatibility/common component. Use the declared owner
  or obtain explicit architecture admission for a source-proven specialist
  interface family.
- Import directly composable MVDM translation units before changing their
  reached function bodies. Every missing external function/interface records
  the original caller and declaration, ABI/layout and failure contract, its
  single adapter owner, the binding change, and current x86 evidence. x64
  compatibility debt is recorded but does not block the recovery path. A missing
  boundary never justifies cropping or rewriting the original algorithm.
- In MVDM source-function BFS, include every original `mvdm-host` definition
  at zero-degree, then retain its transitive resolved call closure while each
  callee's physical original definition remains in selected OpenNT `mvdm`
  source and already has a project `mvdm-*` mirror. Do not classify unreachable
  local MVDM definitions as zero, and never infer membership from a bare symbol
  spelling.

## Original mirrors

For C-VID sevid000..030 and sinit011..013, count mirror differences once
between src/mvdm-templates/original and src/mvdm-templates/new, including
all fragments and rule bodies. Compare with zero context, without whitespace
filters or rename detection. Generated C files stay under build/ and add no
points. Keep historical physical counts as provenance. This requires
byte-exact reconstruction of the pinned XP blobs and the validated worker
inputs. The common renderer cannot carry variant-specific edits. See
tools/mvdm-templates/README.md for the verification steps.

Owner clarification: diagnostic line-number drift is not an independent
reason to retain a mirror difference. Retention requires a functional repair
or a demonstrated boundary needed to integrate original MVDM with the modern
host. Re-audit already reviewed files under that rule. Preserve correct
diagnostic locations while recovering original code. Owner2026-12-11 supersedes
the physical-line-padding approach: a proved excluded branch body contains
exactly one explicit #error, without padding, comments or nested conditions.
Preserve its XP outer boundaries; restore necessary diagnostic file/line
locations using verified #line directives at retained-code boundaries. Retain
needed XP-native directives and remove compensation only after path-sensitive
verification. Never mechanically delete all #line directives. For the same
shared exclusion use SoftPC's explicit configuration text; local IDs and
history belong in the existing external ledgers. Configuration differences
remain selected according to this project's production and test profiles.
Bookkeeping alone is not evidence that a difference must be retained.
The existing main register and pending list form one system: pending records
all actual residual differences, not just unapproved ones. Approved retention
remains recorded; partial reduction updates its scope; only actual complete
removal takes a difference out. Record unresolved investigation honestly,
without treating its inclusion as a retention justification. Do not create
a third list. Already authorized, evidenced bug fixes need no repeated
approval; materially unauthorized changes still follow the existing approval
rules and unchanged mirror-increment thresholds.

Apply the [addon driver boundary](ARCHITECTURE.md#addon-driver-boundary)
before considering mirror size allowances. Report the per-round mirror
delta, including zero, and the cumulative change against the task baseline.

Owner standing approval (2026-11-21) permits a necessary mirror adaptation
whose non-`#error` diff increment is exactly one point and fewer than 100 lines,
without another per-item approval. Measure against the current approved
baseline, record necessity and actual point/line changes, and preserve original
conditional and diagnostic structure. This does not permit unsupported behavior
changes or waive verification and delivery. Larger increments still require
approval; do not split one logical change to evade the threshold.

### Mirror difference register migration

The owner directs a single successor mirror-difference register to replace
the existing exception lists. Follow the [migration record](../etc/operations/m0-t483-mirror-register.md).
Review files in frozen `dir /s /b /a-d /o:n` order and non-excluded code
differences within each file in ascending current-line order, retaining the
original ranges too. Pure `#error` exclusions and their `#line` scaffolding
are classified separately. For C2 retain the raw complete-file XP diff,
the result after proved arm removal, the coordinate-only edits and the
final charged alignment. Report points and lines at each alignment.
Count a verified compensation directive and the blank gap it replaces
separately from adaptations. Recompute the alignment after each step.
Never subtract a prior delta or ignore whitespace or line controls globally.
Require pinned source identities, retained boundaries and compiler evidence
for both supported profiles. An earlier checked numeric reset may be reused
at the same unique, unchanged local boundary and conditional context.
Preserve XP-native directives, real edits and unproved differences in the
comparison. Do not reuse an XP arm for a second local guard. Keep historical
classifications in the main register and only current charges in pending.
The C1 ordered-subsequence policy is unchanged.

Initial analysis and counter-review are separate
fields even when one agent performs both roles. Historical approvals are
evidence, not automatic findings of necessity. During migration old entries
remain traceability inputs; do not delete them before coverage reconciliation.
After reconciliation the successor is the sole current registration authority;
old lists become historical evidence, not parallel editable registers.
Pure formatting differences (line endings, layout and non-semantic comments)
are restored to the pinned original and do not receive diff-register entries.
Confirm preprocessing, macro continuations, token boundaries and diagnostic
line requirements before treating a difference as formatting-only. Record
restoration scope in delivery evidence, not as a retained mirror exception.


- Excluding a source file from every supported build does not by itself make
  independently useful assets disposable. Preserve executable tools, DLLs,
  fonts, and other independently useful runtime or user-facing resources;
  preserve guest binaries and media unchanged. Pure build intermediates may be
  removed after their consumers and ownership are verified. Record any retained
  prebuilt binary's provenance and distinguish preservation from functional
  validation.

- An imported mirror file has exactly one classification: byte-exact original;
  true original subset; or same-shaped minimal original/subset modification.
- Every S closure must compare every selected mirror file against its pinned
  upstream counterpart both bytewise and after newline normalization.  When
  the normalized content is identical, restore the upstream file's exact line
  ending, final-newline and whitespace formatting before closure; do not leave
  a format-only difference as a mirror diff.  The evidence records the sweep
  and every intentionally retained non-format difference.
- **T501 S3 owner exception for src/non-mvdm only.** Keep the connected
  ordered XP subset. Once all supported consumers are accounted for,
  remove unused units, inactive arms and redundant condition wrappers
  directly. Strip compensation `#line` and unsupported-arm placeholders.
  Apply this instead of restoring unused units or maintaining diagnostic
  padding, placeholder rejection or old line coordinates. Preserve meaningful
  configuration choices, guards, real errors and any observable dependence
  on line values. Record omissions and provenance separately. Deletion alone
  does not authorize a behavior change. Actual XP-owned logic displaced
  into compat may return to its original C1 owner. Count any locally authored
  edits there. Do not move real service logic out solely for line or ratio
  targets. Keep genuine host adaptations in their owning layer.
  For each C1 source file, require twice the counted local difference
  lines to be at most the retained matching XP lines. Use the
  [XP subset accounting](EXECUTION.md#xp-subset-accounting) alignment.
  Omitted XP lines supply no credit. Never pool files or retain unused
  text to increase the denominator. Prefer a pure subset when feasible.
- For deleted branch bodies in other mirrors, including mvdm-host,
  retain the original conditional boundary and replace its body solely
  with `#error`. The directive identifies the unsupported configuration.
  Conditional depth is local to each file: its outermost group is depth 1,
  regardless of which file includes it. Includes provide compilation context,
  not an additional level of conditional nesting.
  Process from the outside inward: remove conditions nested inside a wholly
  excluded body. Preserve selected alternatives and add `#line` where needed to
  retain original diagnostic line numbers. Do not add a divergence comment to
  the deleted body; record its provenance and exception in the external mirror
  ledger. Do not modify or rebuild guest to apply this rule.
- Classify an exclusion against the pinned original, its full effective
  condition, all supported production and test configurations, and the local
  patch ledger. A false single condition, or a false required conjunct, proves
  exclusion only where established in every applicable supported configuration;
  an unknown operand or one false operand of an OR does not. Unreached nested
  conditions are unknown, not automatically false. Deliberate negative tests
  of unsupported configurations are not supported configurations themselves.
  Exclude an established unreachable body even if it contains a local patch,
  subject to immutable-guest and other applicable source boundaries. Remove
  registrations only for patches actually removed; preserve selected
  bodies, shared declarations and their remaining registrations.
- Verify affected supported x86/x64 build and test selections and behavior;
  deliberately selecting an excluded configuration must fail at its `#error`.
  Verify diagnostic file/line mappings where `#line` changes, including
  sibling and enclosing alternatives. Record original, subset and local-diff
  identities separately. Do not generate transformed mirror source as a build
  input to implement this conditional cleanup. Ordinary comments, include
  guards and wholly excluded files are not excluded branch bodies.
- Each changed expression still has a local `DIVERGENCE:` explanation and
  README row identifying original purpose, reason and implementation. Deletions
  outside a conditional are not replaced by an unconditional `#error`.
- Outside the C1 ownership exception above, if more than 50 percent of
  retained source/preprocessor/data lines differ, the implementation is
  not a mirror file. Place it in the named adapter/ABI
  family and retain only the smallest registered owner-local boundary.
- If added semantics require more than three executable lines at an imported
  insertion point, place the body in the named adapter/ABI family.
- A mirror cannot acquire a private overlay or a project-invented file.
  Original OpenNT files not yet mirrored may be imported at their original
  relative paths after provenance and package-boundary admission, including
  registered true subsets and minimal same-shaped adaptations. Preserve the
  smallest possible `DIVERGENCE:` hook in its original owner; the mirror
  README registers the hook and its adapter boundary.
- Keep upstream names and paths after re-rooting. Reference/example/test code
  stays outside production roots.

## Width and mapping

- Use `uint16_t`, `uint32_t` and `uint64_t` for fixed ABI fields. Use
  `uintptr_t`, `size_t`, `HANDLE` and platform-native structures only inside
  process-local implementation.
- In the sole Win32/x86 product, retain a directly composable original native
  pointer or HANDLE carrier at its original 32-bit process-local boundary.
  Never move that value across broker IPC or retain it in guest memory.
- When a fixed-width original ABI cannot carry a pointer, use the smallest
  source-shaped table owned by that ABI; do not create a generic mapping or
  token service.
- Validate numeric sizes, offsets and address arithmetic in a wider temporary
  type before narrowing; reproduce original overflow and failure behavior.
- A guest-memory native pointer exists only under a synchronous checked lease.
  It cannot be serialized, stored in a durable record, passed to broker IPC or
  retained by a worker.
- Translate pointer/HANDLE-bearing OpenNT structures to native process-local forms
  inside the owning adapter, call the public/native API, then translate results
  back.

## Session, threading and broker

- Project-owned stateful APIs take an explicit session or use a bounded
  thread binding established at entry. Do not create a process-global current
  machine, current session or generic resource registry.
- Every worker that calls imported MVDM code binds the owning monitor/session
  context and unbinds it on exit. An asynchronous record contains stable
  session-owned IDs, not a stack/guest/native pointer.
- Imported MVDM process globals may remain for the admitted one-session-per-
  process profile. Do not rewrite them for speculative reentrancy. A future
  in-process multi-session change first inventories and classifies every
  reached global and asynchronous owner.
- Broker IPC uses copied versioned records, explicit sizes, per-user access
  control, stable broker IDs, leases and deterministic disconnect cleanup.
  Never enumerate/control unrelated processes as a discovery mechanism.
- Native pointers and source-shaped narrow handle IDs never appear in broker
  command records. Required native resources may cross only through the
  architecture's authenticated OS-managed attachment exception, not as trusted
  sender-local numbers. Record object type, rights, recipient ownership,
  aliasing and every failure/cleanup transition. Never expose a generic remote
  duplication service or apply the file/pipe route to Console handles.

## Guest inputs

- Guest source, resources, build files, `.obj`, `.lib`, `.exe`, `.com`, `.sys`,
  `.bin`, `.dll`, `.fon`, `.sym` and related products remain in their selected
  guest mirror paths and manifests.
- Guest objects and libraries never enter a host compile/link graph. App loads
  only manifest-selected immutable bytes.
- Original guest media must never be rebuilt for replacement, binary-patched
  or runtime-hot-patched. Follow the permanent guest-media immutability rule
  in [source policy](../etc/operations/policy/source-policy.md).

## Naming

- Production names describe current semantics. Do not use obsolete project or
  component names, `v1`, `v2`, task-part labels or `legacy` for a current ABI.
- Preserve an upstream spelling when it is part of imported source identity;
  register any unavoidable conflict. `legacy` is acceptable only for archived
  evidence, an immutable external name or prose describing a historical API.

## Build and evidence hygiene
- The current recovery build and product acceptance have one MSVC `/MT`
  Win32/x86 row, producing `run16.exe`, `ntsrv.exe` and `ntvdm.exe` with
  the selected original `CPU_40_STYLE` / CCPU40 worker. Native x64 compilation and linking are
  not a closure criterion: do not repair, preserve, or create an x64-only
  difference unless it is a demonstrated architecture-neutral
  mapping-manager correctness defect. `CPU_30_STYLE` is an
  NT4 kernel-VDM V86-monitor contract, not a CCPU execution profile; it is
  retired and prohibited from every project-owned production or fixture
  compilation, linking, runtime and acceptance input. Its remaining
  upstream-mirror conditionals and historical evidence never authorize a CPU30
  build row. Do not link objects of different architecture or CRT into one
  process.
- For a functional fixture that reaches machine execution, guest state or an
  imported MVDM-host behavior, record the selected SoftPC CCPU40 row.
  An unavailable result is passing only when the fixture asserts that exact
  source-shaped unavailable outcome; it may not be silently omitted.
- Generate the Ninja graph from audited owner/package manifests and dependency
  files. A configuration hash change invalidates the relevant graph/objects.
- Follow the [build cache and lifetime policy](EXECUTION.md#build-cache-and-disposable-lifetime)
  for stable Ninja trees, optional compiler caches and disposable task output.
  Do not emit build products into source/tool directories or the runtime root.
- A real-package run may place only original guest media/configuration, the
  selected three runtime executables, and their two selected runtime DLLs at
  the `O:\winnt` package root. Every harness, guest probe, test-only binary,
  test manifest and test build result belongs below `O:\winnt\tests\`; every
  observation, diagnostic and runtime log, including stdout/stderr captures,
  belongs below `O:\winnt\logs\`. No test/tools/build product or log belongs beside
  package-root executables or guest media. `O:\winnt\builds\` is reserved
  only for deliberately retained versioned runtime-package history.
- Put concise tracked evidence, inventories and manifests in `docs/etc/`.
  Integrate owner-requested reports into `books/`; publish manifested runtime
  deliverables through `assets/release/`.
- Every source/import change records provenance, exact owner, build-selection
  state, focused positive/negative verification and unsupported behavior.
- Preserve unrelated worktree changes. Use `git mv` for an admitted pure move
  and never treat `src.old/` as an implementation input.

## Test scope and footprint

Follow [test scope and dependencies](../../test/README.md). Real runtime/guest
acceptance belongs in test/integration; bounded unit tests may use inner
components with explicit dependencies. Shared libraries must not depend on
outer application fixtures. Share repeated setup at its narrow common owner,
retain basic behavior and meaningful failure/lifecycle coverage, and retire
obsolete implementation contracts rather than adding overlapping test layers.

Apply the [unit-test hierarchy](ARCHITECTURE.md#unit-test-hierarchy) to
unit-test placement, dependencies and assertion ownership.

### Instance selection

Parse --id=N with the common unsigned decimal DWORD parser. In run16 retain
the original target tail and consume only launcher options. A copied launch
context, including ID zero, takes precedence over a valid option. Otherwise
use the option or zero. Pass selection through internal startup fields only.
Never use environment variables, guest arguments, mirrored code or a
capability value to store or infer it. Keep the v7 child packet reserved
field zero and its layout identical at both pointer widths.
