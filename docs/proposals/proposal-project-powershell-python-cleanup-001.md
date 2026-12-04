# Proposal — Project-wide PowerShell and Python script cleanup

## Status and objective

Owner request dated 2026-12-03: append this candidate to the end of the
[Queue](../states/QUEUE.md). This is planning only, not task admission.
Remove the project's operational dependency on PowerShell and Python scripts.
The earlier [CMD build migration](../history/m0-td-retired-proposal-unified-build-cmd-release-001.md)
covered build/publication; this candidate also covers active tests, probes,
audit/governance, preparation, maintenance and other project-owned workflows.

## Scope and approach

1. Inventory project-owned scripts and their direct/transitive callers in DIR
   order. Include embedded interpreter invocations, CI, documentation commands
   and operational scripts outside tools. Distinguish active workflows, obsolete
   artifacts, original mirror material and retained historical evidence.
2. Delete unused, obsolete and redundant scripts and repair their callers and
   documentation. Do not migrate obsolete mechanisms merely to preserve them.
3. Consolidate required behavior into existing CMD/BAT entrypoints and suitable
   existing native tools. Extend existing tools instead of creating duplicate
   utilities. Keep necessary native build engines and declarative build graphs.
4. Remove direct and transitive PowerShell/Python invocation from required
   workflows. A CMD wrapper around either interpreter is not completion; do not
   transfer the same dependency to JavaScript, TypeScript, Bash or another
   general-purpose scripting runtime.
5. Preserve meaningful test coverage, failure status, process ownership,
   deadlines, cleanup, paths and publication semantics. Reduce redundant tests
   rather than retaining a second implementation or parallel execution path.

Original guest files are not modified or rebuilt. Original mirror material,
lib-nxvm and historical evidence must not be deleted merely by extension;
changes to protected code require the applicable explicit approval. Establish
which retained files are inert provenance rather than executable dependencies.

## Acceptance and delivery

- Every inventoried active script has a disposition and verified replacement
  or demonstrated retirement; callers and documented commands are updated.
- Active build, publication, tests, governance and maintenance workflows no
  longer require PowerShell or Python, directly or transitively. Verify clean
  preparation as well as cached execution; existing caches cannot hide a
  dependency. Enumerate any inert original or historical script files retained.
- Validate affected positive and failure paths with the final implementation,
  then deliver under the current build/publication/test/commit/push rules.
- Keep a single implementation for each shared capability. Do not introduce
  unnecessary queues, state machines or duplicate preparation tools.

Only [Current](../states/CURRENT.md) may admit and number this work. Existing
queue order and the active task remain unchanged by this proposal.
