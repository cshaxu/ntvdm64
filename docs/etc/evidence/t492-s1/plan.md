# T492 script audit and execution plan

## Current route

Owner2026-12-05 supersedes the initial two-stage plan. S1 audits all current
scripts; S2 deletes unnecessary scripts; S3 converts remaining necessary PS;
S4 converts remaining necessary PY. S1 is closed; S2 is planned but not yet admitted. CMD/CMake are preferred;
JavaScript is the approved fallback when they cannot cleanly provide the behavior.
No new native rewrite is required just to avoid JavaScript. Reuse existing tools.

## Baseline and actual progress

Baseline HEAD10371f9f9b051abd2ec8e2298f3bf45b02c24014. The authoritative
[all-language ledger](all-scripts.json) contains895 scripts /57964 source lines,
ordered by case-insensitive repository-relative path with stable S identifiers.
All 895 rows received the requested rapid static review and a proposed disposition. Caller and necessity evidence is incomplete for part of the inventory; a disposition is not proof of runtime usage or complete coverage. Audited rows
include74 protected original build scripts; these are retained, not migrated.
No production scripts have been deleted or migrated. Proposed dispositions are
future work, not completed cleanup.

The original [PS/PY census](scripts.csv) remains a532-file subset with stable A
identifiers:446 PowerShell /32239 lines and86 Python /6856 lines. Its
[AST records](powershell-structure.csv) and preliminary family assignments are
structural evidence. The all-language ledger is the current per-file register; its semantic dispositions remain provisional where caller or necessity evidence is incomplete. Literal references are leads, not proof of execution;
known manual entrypoints and discovered dynamic paths are recorded where identified; unknown callers remain unproven. Embedded, generated and CI invocations have been sampled statically; exhaustive runtime resolution is not claimed.
Owner clarification: S1 is a rapid static audit. Batch common patterns, record each
file disposition, and do not execute scripts, builds or migration experiments.
Validation requirements below belong to implementation stages, not S1 execution.

Static interpreter sweep: CI invokes pwsh in governance.yml. A broader
process/dynamic-execution search identified 295 PS/PY files with relevant syntax;
this is a review lead, not a count of interpreter dependencies or proof of
complete dynamic-call resolution. S2 must recheck deletion candidates and S3/S4
must replace actual callers, generated commands and CI before retiring an entry.

Static disposition totals (895 tracked scripts): PS 446 = 9 S2 + 437 S3;
PY 86 = 7 S2 + 79 S4; other 363 = 3 S2 + 34 S3 support + 326 retain.
These are proposed dispositions, not changes already delivered. The 74 protected
original build scripts are included in the retained total.

Generated-entry sweep: current CMake configure_file inputs include the tracked
CMD templates under tools/build/native, hook, worker, wow32 and addon, plus
tracked DOS BAT fixtures. These source templates are in all-scripts.json; generated
build copies are outputs, not separate source inventory entries. The sweep does
not claim arbitrary runtime-generated commands are fully resolved.

Caller-evidence limitation: 532 ledger rows have no indexed literal references;
a manual-entry label on such a row is an available invocation form, not proof
of actual use. Dynamic or undocumented callers cannot be excluded by a literal
search. Reconfirm concrete callers before S2 removal and preserve uncertain
coverage in S3/S4; do not interpret an empty reference list as proof of disuse.

## Stage acceptance

| Stage | Required work | Exit evidence |
| --- | --- | --- |
| S1 | Inventory all current scripts in path order; trace actual/manual/dynamic callers; identify obsolete/duplicate mechanisms and smallest necessary owner. | Every current file has a justified disposition, stage, replacement choice and validation contract; Unresolved caller identities explicitly recorded and rechecked before the relevant S2-S4 change. |
| S2 | Execute evidenced deletions across script languages; update current callers/docs; preserve meaningful equivalent checks. | Deletion scope exhausted, no dangling operational callers, affected checks pass. |
| S3 | Convert remaining necessary PS to CMD/CMake, or JavaScript when justified; consolidate shared logic first. | Zero project-owned PS execution dependency, including embedded commands and generated scripts; final replacement behavior tested. |
| S4 | Convert remaining necessary PY using the same rule. | Zero project-owned PY execution dependency; required complete workflows work without PS/PY. |

The [per-file PS assignments](powershell-plan.csv) retain implementation-family
B1-B5 ordering as subdivisions, not S stages or delivered P commits. Retirement
rows belong to S2; necessary PS migrations belong to S3. All rows are audited in
S1 first. Python migration is S4, not an exception-based retention exercise.
During S1, existing PS/PY can be used for audit controls; this is not a final
runtime dependency waiver. Historical inert text is not an active script.

## Replacement design

Per-row JS choices are provisional for nontrivial parsing or orchestration;
S3/S4 must first check whether an existing CMD/CMake or native tool already
handles the job cleanly. Do not create JS wrappers merely to replace PS/PY,
and record the runtime and dependencies for any JavaScript replacement.



Use CMD for thin orchestration and existing tool invocation. Use CMake for build
selection, dependency graphs and suitable generation/checks. Use JavaScript for
structured data, nontrivial report validation, coordination and file processing
when CMD/CMake would be brittle or excessively complex. Explicitly record the JS
runtime, supported invocation and bootstrap; do not hide PS/PY behind JS or CMD.
Existing native observer/Win32 mechanisms remain reusable; do not reimplement the
product in JS or push test-only mechanisms into production compat/common.

For each retained behavior preserve inputs/outputs, exit codes, timeout, process
and file ownership, cleanup, negative assertions and package/media identity.
Consolidate shared setup once. Keep Full gate meaning and explicit environment
blocked results; missing fixtures/unexecuted gates never count as passes.
Update current rules requiring a pwsh parent together with a proven replacement.
No mirror/lib-nxvm or guest changes are authorized by this script route.

## Delivery and cleanup

Audit-only S1 updates require governance, links, complete ledger review and the
applicable commit/push procedure; no product rebuild/publication is claimed from
a document change. Implementation batches use relevant targeted verification;
closures follow applicable execution rules with final workflow acceptance.

[Build cleanup](build-cleanup.json) records the completed owner-directed cleanup.
Raw initial scans and ignored-path lists under build/t492-s1 were deleted; their
prior4668 PS/4387 PY counts describe historical outputs, not current scripts to
migrate. The remaining build roots are stable .ninja/.ccache and the live
.tools/openwatcom dependency. Closed-task raw output must be removed at closure.
T487's unique source bundle is preserved in indexed evidence, not in build.

## Focused caller cross-check

Static search on 2026-12-05 confirmed the worker migration test imports the native-family migration helper, and the old BOP regression invokes its inventory exporter. These are paired S2 candidates, not independently removable. The private-drives README describes build-management.cmd; update that documentation if its wrapper is removed. Production FATADD CMake calls tools/build/addon/fatadd/build.cmd, a different retained file from the src/addon/fatadd wrapper. Dynamic Win31/Win95 probe-copy names are used by the desktop, audio and editor tests; preserve and rewire both in S3. An extensionless tracked-file shebang scan found no additional scripts. These static results do not prove undocumented manual callers absent.

The tracked-extension inventory cross-check covered 833 PS/PY/CMD/BAT/CMake/JS/TS/shell entries and found none absent from the 895-row ledger; the remaining ledger entries include other build formats. The extensionless shebang check also found no additional entries. Eleven records previously stated an unproven exclusion from Full; they now correctly mark indirect Full membership as unconfirmed.

Caller-index qualification: the ledger now separately exposes 1,398 path or unique-basename reference leads and flags 40 ambiguous raw matches rather than presenting them as proof of a caller. A path reference can still be a manifest or documentation mention, so it is not by itself evidence of execution.

A static missing-path sweep found three historical source-witness fixtures (S0461-S0463) with stale standalone paths. Their current manual runner S0538 deliberately rewrites those paths, hashes and assertions before execution. They are therefore not classified as deletable solely because the frozen standalone paths are missing; S4 can consolidate the group while preserving the witness.

S0678 is a stale standalone JS checker: its adapter source path no longer exists and its graph assumptions predate the current build. A live console-input fixture retains the four-byte capacity assertion, but the remaining painter/graph checks require comparison before the checker can be retired or repaired. S2 should delete this obsolete checker after consolidating any unique assertions into an existing current test.

The missing-path sweep also reviewed S0659, S0673, S0677, S0681 and S0686: their apparently absent paths are explicit synthetic forbidden dependencies or retired wrappers in negative assertions. They are not broken source inputs and are not deletion evidence.

Ten additional apparent missing tools were traced to generated build/.ninja producers or fixture inputs (S0121, S0130, S0218, S0230, S0241, S0312, S0370, S0480, S0530, S0580); their missing source-tree suffix is not evidence of obsolete scripts. Producer and identity contracts are recorded in the individual ledger rows.

Each of the 821 non-protected rows now carries one or two indexed source lines as a review aid; the other 74 rows are protected original scripts. File hashes and excerpt locations were checked against all 895 files. An excerpt shows source content, not proof that a test is currently invoked or necessary; fallback lines explicitly require context review.

The 35-row simple missing-path lead sweep was resolved statically: besides the stale S0678 checker, the other leads are generated tools, paths relative to a component root, explicit negative inputs, or the historical witnesses reconstructed by S0538. Per-row caveats retain the concrete distinction. The sweep is not an exhaustive runtime path guarantee.

Twelve BAT fixtures were checked as a group against the actual dynamic selections and CMake configure_file entries; the precise source locations are recorded in S0453-S0460, S0486-S0490 and S0655. These are test inputs, not unsupported standalone scripts. The only ignored top-level directory reported by Git is build/.

S0670-S0671 are T476-only planners/stagers pinned to 1,018 historical compilation contexts, old file hashes and build/t476-s1. No current operational caller was found. They are S2 deletion candidates, not generic tools to port; historical evidence and the current protected-mirror rule remain.

Four T475-named PS tests (S0531, S0535, S0550, S0567) use that name as a parameterized output default, rather than as a frozen input. Their output location should be normalized when S3 consolidates shared setup; the old name by itself is not deletion evidence.

Existing runtime evidence: all 26 host image hashes in the T491 closure record still match the two published locations. T491 records Full36/36 on the accepted package; this identity check is not a new build or a new Full run. Any reuse at S1 closure is subject to the repository unchanged-code and test-input rules.

Byte-identical duplicate scan: no duplicate SHA-256 groups among the 821 non-protected tracked scripts. This does not rule out duplicated behavior or different wrappers.

All 895 entries now separately record the declared entrypoint/input form, with source declaration line when statically located. Protected originals remain identified separately; a script having an entrypoint does not prove it was invoked. Where no declaration was found, the line is explicitly null, not a claimed caller.

A second static caller sweep checked 742 unique script basenames against 1,651 tracked operational/test/governance/source files. It found three additional input references in an existing WOW performance runner, recorded on their rows; no previously unreferenced row acquired a static reference. Duplicate basenames, assembled names, external/manual calls and files outside the scanned scope still require their own evidence.

The unique-basename caller sweep additionally checked all 22 tracked CMakeLists.txt files, including the root; it found no new references beyond those already indexed. This does not resolve dynamically assembled names or undocumented manual invocation.

The historical-input preflight S0844 is an S2 deletion candidate (archived manual documentation is historical). The System32 PS adapter S0478 remains needed by four current PS callers; replace the whole group against the existing CMD provider in S3, preserving error output.

The Full/product runner contains 32 directly invoked or dot-sourced script references across 28 ledger entries; precise line numbers are recorded as confirmed static callers. These invocations are conditional and do not imply a gate was run or passed. The count excludes transitive, dynamic and Process -File invocations.

A repository-script text sweep resolved 539 possible direct or dot-source call sites to 67 destination scripts and verified each recorded source line. These are useful migration dependencies; quoting, conditions, dynamic execution and actual invocation are not established by the sweep.

Following only these recorded static direct edges from the product-verification entry reaches 51 scripts, with no S2 deletion candidate in that subset. This partial graph excludes dynamic names, helper imports and non-script programs; it cannot establish full Full coverage or justify deletion by itself.

The 571 recorded direct-call leads are also indexed from the caller side on 267 scripts, so S2-S4 can identify the target scripts that must be handled together. They remain a partial static graph, not runtime proof.

132 S3/S4 rows list existing CMD/BAT/CMake providers already visible in their static direct-call dependencies as concrete reuse candidates. A listed candidate does not prove it covers the complete replacement contract; implementation must preserve the other behavior on the row.

## S2 execution groups

- S0002, S0129, S0133, S0134, S0664, S0670, S0671: seven historical Python audit/build-migration tools. S0133 imports S0129, so handle them together; preserve historical receipts.
- S0465–S0470 and S0844: seven legacy PowerShell extraction/profile or historical-input checks; retain the current XP-oriented fixtures and historical factual records.
- S0148 and S0842: the obsolete OpenNT BOP regression and its exporter; delete as a pair after checking current call sites.
- S0003: duplicate addon build wrapper; keep the distinct production FATADD build entry. S0187: test-only management wrapper; update its README and use the existing canonical build target.
- S0678: obsolete JavaScript source checker; first carry any unique stride/profile assertion into an existing current fixture, then retire it.

These are 19 candidates, not completed deletions. Review current callers immediately before each S2 group; update tests/docs and validate affected behavior. S3 and S4 handle the remaining required PS and PY respectively, with common setup consolidated once.

## S3/S4 dependency-first order

The direct-call index is incomplete, so these counts are lower-bound static caller counts, not execution or necessity counts. Keep S3 before S4; while S3 migrates PowerShell callers, existing Python helpers remain explicit until S4. Migrate a shared helper and its consumers together where an incompatible boundary would otherwise break them.

| Priority | Script / ID | Distinct recorded direct callers | Migration requirement |
| --- | --- | ---: | --- |
| S3 shared | test/integration/observation/isolated_package_cleanup.ps1 / S0480 | 156 | One test-only shared owner/cleanup implementation; preserve identity and ownership checks, physical O:/tmp boundary, process cleanup, manifest checks and failure propagation. No second cleanup state machine. |
| S3 shared | test/integration/observation/logon-environment.ps1 / S0481 | 20 | Reuse existing native environment provider; preserve its inputs and result contract without exposing values in audit output. |
| S3 shared | test/integration/win31_runtime_matrix_test.ps1 / S0384 | 11 | Preserve all matrix cases and their conditional semantics; reuse one common runner rather than duplicating setups. |
| S3 shared | test/integration/ntvdm64-386/New-Win31ProbeCopy.ps1 / S0171; New-Win95ProbeCopy.ps1 / S0172 | 9 / 8 | Preserve isolated guest copy and ownership/identity checks; share underlying staging and INI tools. Keep dynamically constructed callers. |
| S3 shared | test/integration/observation/guest_archive.ps1 / S0464; test/integration/Invoke-Win16ProbeBuild.ps1 / S0150 | 8 / 8 | Keep immutable guest-member validation and existing fixture build provider; do not rebuild original guest. |
| S3 shared | tools/audit/native-source-graph.ps1 / S0669 | 6 | Centralize graph/dependency parsing and retain failure/negative checks; no new parallel parser. |
| S3 integrated | tools/audit/Invoke-ProductVerification.ps1 / S0667 | orchestrator | Move Full orchestration after shared contracts exist; preserve every gate, environment classification, timeouts, cleanup and package identity. |
| S4 | Remaining Python rows | per-file ledger | Delete S2 history first; reuse existing CMD/CMake and shared JS where appropriate. Preserve each required input, output and negative assertion. |

These are execution priorities, not proof the listed scripts were run. Counts are derived from the per-file direct-reference index and can increase when dynamic/manual calls are resolved.

S0664 is the old T476 COFF comparison utility, referenced only by historical evidence and not by current workflows; it is a candidate for removal without disturbing current object checks. S0498, a Win1.01 guarded installation preparer, has no discovered automatic caller but is not equivalent to the payload-only check, so it is kept provisionally pending consolidation of its actual setup coverage.

[Static verification](static-verification.json) checks the 895 script hashes and order, stage totals and the 26 unchanged published-image hashes against the existing Full36 receipt. It is not an S1 closure or a new runtime test; 532 rows have no indexed literal reference, and undocumented manual or dynamic usage remains unknown.

The 821 non-protected entries now index 3,605 exact source locations for observable contract leads (assertions, process execution, inputs, identities, cleanup, output, environment, timeout and generation); all recorded excerpts and line numbers were checked against the source. Twenty of those entries are generic source anchors that require full context; all are text-level leads, not proof that any path ran or that every occurrence is semantically relevant. They support per-file S2-S4 preservation and consolidation decisions.

S1 is closed as a rapid static audit; see [closure receipt](closure.json). Unknown manual/dynamic callers and unproven necessity remain explicit. S2-S4 must recheck affected behavior before implementing changes.
