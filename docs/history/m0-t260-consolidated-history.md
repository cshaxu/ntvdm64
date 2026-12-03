# m0-t260 historical record

Consolidated task record. Raw contemporaneous records are retained in the external documentation archive.

## m0-t260-closure-20260823.md

# M0 T260 closure — eight-component production layout

## Outcome

T260 closes the non-behavioural eight-component source-layout migration.  The
live `src/` tree has exactly these production components:

`bx-core`, `bx-mantle`, `opennt-guest`, `non-mvdm`, `opennt-bop`,
`adapter-win32`, `adapter-softpc`, and `app`.

`opennt-guest` remains the artifact-only eighth component.  The other seven
are the formal static-library inputs.  No legacy `src/opennt`, `src/bx-vdm`,
or `src/cli` root remains.

## Production-tree result

- Compiled OpenNT BOP and host bodies now sit in their original owner-family
  groups, rather than generic `original`, `mirror`, `overlay` or `capability`
  staging trees.
- Reference-only originals, obsolete overlays, uncompiled fragments and
  architecture-excluded headers now reside under `docs/etc/legacy_code/`;
  fixtures reside under `tests/`.
- Every retained nonzero adapted production expression is source marked and
  registered: 31 `BOP-DIV`, 11 `HOST-DIV`, two `SOFTPC-DIV`, and two
  `WIN32-DIV` entries.  The adopted-Bochs exception register remains the
  separate authority for `bx-core` changes; `opennt-guest` has no source edit.

## Evidence and verification

- [S8 build/layout evidence](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t260-s8-component-layout-build-closure-001.md.txt)
  records the exact owner disposition and r018 closure.
- `Test-T260S8ComponentManifest.ps1`: passed, 291 sources, 78 fixtures, one
  native target.
- `Test-T260S8ProductionTree.ps1`: passed, enforcing all eight roots, no
  reference/example/test staging tree under `src`, no legacy build input, and
  one-to-one source-comment/README divergence registration.
- Formal Ninja r018 actual build and final dry run: passed; both final
  incremental commands reported `no work to do`.
- `git diff --check` and documentation governance verification: passed.

## Boundary

T260 changes ownership, paths, build inputs and evidence only.  It neither
enables a new BOP/provider nor changes Bochs, guest or host capability
semantics.  The next product packet requires explicit owner admission from
the ordered candidate queue.

