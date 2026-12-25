# M0 T516 Component ownership closure

The owner closed S8 and T516 at 4b345dfb20. Host layers A through F
and the cross-layer naming review are complete within the exclusions
below. The planned addon phase was never admitted. Its full scope moved
to a [separate queue candidate](../proposals/proposal-addon-symmetry-001.md).
This closure makes no claim of addon naming coverage.

## S8 Closure Record

[S8](../etc/evidence/t516-s8.md) 4b345dfb20, t516s8a Large 52/52,
1044 unit runs. Both destinations matched 13 entries. Version 0.0.516,
protocol 83. The eight PE names and ordinals and three frozen client
identifiers remain bound. See the evidence for exact exceptions.

## S7 Closure Record

[S7](../etc/evidence/t516-s7.md) bf42bb1a5f, t516s7e Large 52/52, 1043 units.

## S6 Closure Record

[S6](../etc/evidence/t516-s6.md) 212a1bed05, t516s6a Large 52/52, 1042 units.

## S5 Closure Record

[S5](../etc/evidence/t516-s5.md) fb81a21bc5, t516s5b Large 52/52, 1040 units.

## S4 Closure Record

[S4](../etc/evidence/t516-s4.md) ec64706608, t516s4b Large 52/52, 1038 units.

## S3 Closure Record

[S3](../etc/evidence/t516-s3.md) 852dccfa2e, t516s3b Large 52/52, 1036 units.

## S2 Closure Record

[S2](../etc/evidence/t516-s2.md) 6cd3ae5d32, t516s2d Large 52/52, 1034 units.

## S1 Closure Record

[S1](../etc/evidence/t516-s1.md) 942017fd64, 2054 paths and 617 include pairs.

## Approved scope and acceptance criteria at admission

Direct owner admission on 7910d6e556. See [current](../states/CURRENT.md)
and [S1 inventory](../etc/evidence/t516-s1.md). The VDMBOOT proposal
remains queued. This task governs names and ownership without changing
runtime behavior, public command names, wire layouts or binary exports.

## Standard

Use SoftPC 6bfbb8ddca2a26374e08850029d3fcbda798322b as a read-only
reference. See its docs/rules/ARCHITECTURE.md (Shared packages and Peer
ownership), docs/rules/CODING.md (Contract regularity and Direct project
includes), docs/design/CODING.md and tools/checks. No sibling checkout
is required by our gate. Apply our [layer rules](../rules/ARCHITECTURE.md)
and [execution rules](../rules/EXECUTION.md).

Exclude exactly src/lib, test/lib, src/kvm, test/kvm, src/mvdm-guest,
src/mvdm-host, src/mvdm-templates and src/non-mvdm, including their
build files and identifiers. Treat their references as fixed constraints.
Do not match by string prefix. lib-win32 and the tests of the mirrors are
in scope. Inventory third-party inputs, verify provenance and keep their
internal spelling intact. Govern our bindings and their callers.

- Give each real responsibility one owner. Use lower-case hyphenated
  directory segments and lower_snake_case implementation stems. Pair
  source and unit-test paths by owner and role. Preserve the reviewed
  distinction between platform providers, interfaces and application
  policy. No empty counterparts, repeated owner directories or shims.
- Prefer a contract at the root of its owning module named
  role_interface.h. Rename pure contracts in place, extract only public
  declarations from mixed headers. Permit a direct cross-owner edge
  only through an authorized interface in the permitted direction.
  Resolve quoted, angled, relative and macro includes in each actual
  build context. Check interfaces themselves. Preserve required names
  consumed by excluded files. Do not add a forwarding header.
- Derive project identifiers from the canonical owner path, with
  separators converted to underscores. Add test before the role for
  test-owned helpers. Use upper snake case for macros and enumerators.
  Keep the same declared names for implementations and doubles. Review
  receiver first, inputs then out_role, callback then context, and
  consistent ownership verbs. Preserve calling conventions, entry points,
  resources, loader names, ordinals, COM/guest ABIs and MIDL identities.
  Record the exact binding and consumer before exempting an identifier.
- Use owner-qualified lower-case hyphenated targets and stable,
  owner-qualified test identities. Reconcile configured targets,
  registrations, scripts, generated inputs, manifests, current docs and
  fixture selectors together. Preserve a before/after case map, both
  profiles, all assertions, deadlines and negative paths. Historical
  evidence retains the original paths. Use tracked moves, including a
  temporary intermediate name for case-only moves on Windows.

## Execution sequence

| S | Owner | Required work |
| --- | --- | --- |
| S1 | All eligible paths | Baseline paths, symbols, includes, counterexamples, gate plan and exceptions. Documentation only. |
| S2 | A, lib-win32 | Establish the common check and its negative tests. Align all ten module pairs, verify vendor boundary, resolve the pipe and process white-box tests. Align APP_VERSION to 0.0.516 before the first host build, leave protocol independent. |
| S3 | B, compat | Group flat include/private files by actual consumer and XP binding. Separate guest filesystem, console, WOW, worker and server roles. Pair tests and relocate private probes. Review every mirror-facing name against its unchanged caller. |
| S4 | C, tests only | Audit test/non-mvdm and test/mvdm-host together, including historical fixtures and test-only adapters. Preserve the four source mirrors and their filenames. Verify fixture object selection and both CPU configurations. |
| S5 | D, common | Align base_srv on both sides and its consumers, reconcile codec/protocol/rpc and native-hook ownership, synchronize IDL/ACF paths, build generation and client/server declarations. No wire change. |
| S6 | E, frontend-base and worker-base | Pair channel, connection, input and service contracts by role. Preserve distinct control and I/O lifetimes and never introduce a same-layer edge. |
| S7 | F, all eleven host image owners | Audit all EXE/DLL modules in the layer table, assembly-only targets included. Resolve opennt/include versus source, embedded .inc files, observer placement, test names and registration. Reconcile remaining host integration/support and gate coverage. |
| S8 | Cross-layer naming | Remove inherited OpenNT names from project paths, build products, code and tests. Preserve fixed PE names, ordinals, frozen clients, provenance and negative assertions. Extend the shared checks. |

S7 covered the host integration fixtures. The independent addon candidate
inherits cross-cutting addon fixtures, including those outside test/addon.

## Acceptance for each layer

1. Produce old-to-new paths and symbol bindings before edits. Identify
   external consumers, generated outputs, reserved names, macros and
   ABI obligations. Reconcile all incoming and outgoing dependencies.
2. Move, rename and update callers in one coherent delivery. Remove old
   paths, duplicate registrations, stale checks and aliases. Verify no
   casing collisions, orphan tests, private imports or silent case loss.
3. Extend the single gate using existing library boundary checks, layer
   selection and unit execution. Enforce all completed layers, including
   their inbound edges. The S1 CSV is evidence, never an allowlist.
   Positive probes cover public inward usage, same-owner private tests,
   declared bindings and genuine ABI exceptions. Negative probes cover
   wrong owner, filename, prefix or case, misplaced tests, hidden private
   imports, outward edges, deleted registrations and stale exceptions.
   Require reason, exact scope and consumer for each exception.
4. Report files and symbols moved, remaining exceptions, production
   and test deltas, pre/post test identity and immutable-tree checks.
   Use the prescribed scoped delivery and publication when production
   changes. Apply addon-only rules only when applicable. Review, commit,
   push and verify origin/main. Do not defer unfinished layer work.
