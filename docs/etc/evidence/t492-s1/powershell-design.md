# PowerShell removal design and audit

## Scope and evidence

This is T492 S1 planning, not script migration or runtime acceptance. The owner
revised the route: S1 audits all scripts, S2 retires unnecessary scripts, S3 converts necessary PowerShell, S4 converts necessary Python. CMD/CMake first; JavaScript is the approved fallback.
No mirror, lib-nxvm, original guest, product ABI or release payload changes.

The tracked inventory remains 446 PS scripts / 32239 lines. Every current SHA256
matches scripts.csv. powershell-structure.csv records a PowerShell AST inspection
of all 446 files: zero parse errors, 941 dynamic command expressions in332 files,
171 files using Start-Process,181 dot-sourcing files,42 CIM/WMI users,292 JSON
users,57 Remove-Item users and5 Add-Type users. These are overlapping features,
not disjoint work counts. A dynamic command can be an EXE or scriptblock;
941 is NOT a count of hidden PowerShell dependencies or defects.

powershell-plan.csv covers all446 files with stable inventory IDs, batch,
proposed treatment and review depth. Fifteen bodies have bounded source conclusions below. The all-language ledger records the subsequent fast per-file static review; the remaining files do not all have equivalent deep call-chain evidence. None is
implemented, runtime-validated or delivered as a removal. The old literal graph
is useful evidence but not a complete invocation graph.

## Source conclusions

| IDs | Source evidence | Design disposition |
| --- | --- | --- |
| A0318-A0322 | Historical extractors pin NT4 hashes and slice historical source; each directs current testing to verify-wow-selected-fixtures.ps1. That current runner selects present lifecycle/bitmap/input tests. Current test/integration/setup/build source scan finds no caller of the old extractor names. | Retire the five historical executable extractors, not port their obsolete pinned fragments. Keep historical conclusions in Git/evidence and current XP fixture owners. |
| A0323 | Historical USER profile hardcodes the old guest hash, offsets and PMODE32 mapping count. No current executable caller was found. | Retire this obsolete profile checker. Do not transplant its old ABI constants into a new tool or remove current guest manifest/ABI coverage. |
| A0531 | Historical archive-presence report takes MinNTArchive/OldSourceArchive and an outside-project build root; no current build/test caller found. | Retire the old workflow checker; it does not own current source policy. |
| A0331 | Nine-line adapter converts hashtable arguments, calls stage-system32.cmd and propagates its output/error. | The four live PS callers require this adapter today; convert the caller group to the existing CMD provider and remove the adapter together in S3. Test quoting and nonzero exit propagation. |
| A0055, A0332 | Both already build via build-fixtures.cmd; they also own bounded waiting, process/exit receipts and file selection. A0332 checks PE machine and Windows version fields. | Share bounded launch mechanics; preserve the individual timeout and output/PE contracts. Do not replace with unbounded CALL or lose PE version checks. |
| A0317 | Validates ZIP hash, member declaration, destination boundary, member size/hash; additionally maps known COMMAND hashes to banner expectations. | Preserve verified input supply. Reuse existing immutable media supply/hash tools; add only missing member checks to their owner, no alternate guest source or second ZIP parser. |
| A0333 | Stage creation already uses generated stage-runtime.cmd; package identity already uses ntvdm-package-id. Remaining owner checks include exact image paths, pinned process handles/start identity, prior-user rejection and guest-copy cleanup. | Move missing host mechanics once into test/tool code, reuse staging and identity. Preserve process ownership and cleanup ordering; do not add a broker/service or production session state. |
| A0508 | Full owns package verification, named gates, environment classification, scoped retry receipts, final identity and cleanup. It explicitly resolves Python/Node and invokes existing Python/JS checks. | Keep the gate contracts. Replace PS orchestration after leaf dependencies; keep existing Python dependencies visible until S4; JavaScript is an authorized replacement when CMD/CMake is unsuitable. |
| A0530 | Separate Markdown path checker overlaps the governance gate's document checks. | Consolidate one link-check implementation and call it from the governance entrypoint; retain standalone invocation if useful. Do not discard path/anchor/encoding failures. |
| A0003 | Classifier wrapper stages four original guest inputs, writes suffix fixtures, runs a native fixture with a15s bound and reports its exit. | Thin CMD case plus shared verified-media/process mechanics; keep classifier assertions in the native fixture, not recreate them in a scripting framework. |

Retirement findings are source-level decisions for the S2 retirement
batch. Before deleting, refresh literal/dynamic/manual callers and update current
references. Historical factual reports may still name retired scripts; label them
historical instead of rewriting past results. No zero-caller count alone proves
retirement, and no obsolete script deserves migration merely because it exists.

## Revised target design

The owner-approved [four-stage plan](plan.md) supersedes the previous native-only
replacement proposal. These source findings remain evidence, not permission to
implement during S1. Historical retirements go to S2; necessary PS replacements
go to S3. Python replacements belong to S4 and no longer allow indefinite
necessary-Python retention.

Use existing CMD staging/build entrypoints and CMake graphs wherever suitable.
For structured data, reports, complex file handling or orchestration that would
be fragile in CMD/CMake, use JavaScript with a declared runtime and dependencies.
Reuse existing native observers and Win32 helpers for their actual native work;
do not create new C/C++ utilities merely to avoid JS. Do not wrap PS/PY in JS.

Preserve verified guest-media supply, package identity, owned process handles,
creation identity, deadlines, natural exit versus forced cleanup, private desktop
and environment checks. Preserve Full gate names, required fixture checks,
OnlyGates coverage and failed/environment-blocked/cleanup-failed distinctions.
JS may coordinate these providers without adding a queue or second state machine.

powershell-plan.csv assigns each of446 scripts to audit S1 and a proposed later
stage. B1-B5 remain implementation families only, not five additional S tasks.
Retire obsolete/redundant behavior before migrating the necessary remainder.
All fifteen bounded source conclusions still need applicable final caller and
replacement validation; none has been delivered as a removal or migration.

EXECUTION's modern-pwsh parent requirement must be updated when the final native/
CMD/JS entrypoint preserves the required token, desktop, error and cleanup
behavior. A script extension change is not proof of that contract. Current docs,
CI, generated launchers and dynamic process commands are part of final checks.

Current scope accounting:446 PS structural inspections,15 bounded body reviews,
0 retired,0 migrated. The all-language inventory is now recorded in all-scripts.json; the original 532-file PS/PY census remains a subset.
