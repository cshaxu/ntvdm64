# Proposal — Project-wide script audit and cleanup

## Status and objective

The owner admitted T492 on 2026-12-05 and added runtime optimization on 2026-12-06.
[Current](../states/CURRENT.md) owns admission. This is its scope reference,
not an additional queued candidate. Remove unnecessary scripts, then eliminate
project-owned PowerShell and Python execution dependencies while preserving
necessary behavior. Python is no longer a best-effort minimization objective.

## Owner-directed stages

| Stage | Responsibility | Completion boundary |
| --- | --- | --- |
| S1 | Audit all current scripts, including PS/PY/CMD/BAT/CMake/JavaScript and other discovered active script types; trace callers, shared logic and actual use. | Complete evidenced dispositions and script cleanup implementation and validation plan; no migration required in this stage. |
| S2 | Delete all unnecessary scripts and repair current callers/documentation. | No obsolete or redundant script left from the audited deletion scope; do not port retired mechanisms. |
| S3 | Convert all remaining necessary PowerShell scripts. | Required behavior and callers run without PowerShell, including generated and transitive commands. |
| S4 | Optimize runtime overhead in migrated tests. | Record before/after timings and pass affected checks with preserved coverage and isolation. |
| S5 | Convert all remaining necessary Python scripts. | Required behavior and callers run without Python, including generated and transitive commands. |

## S4 runtime optimization

Start after S3 closes. Compare the same release package and cases before and after. Record preparation, execution and cleanup durations, stage counts, and per-case results. Preserve coverage, isolation, test assertions and ownership.

1. Reuse a stage across serial redirector modes after proving per-mode reset and process retirement.
2. Replace fixed Console input waits with readiness-gated line submission where the test does not check per-key behavior.
3. Consolidate redundant process scans and hash checks during teardown. Preserve identity checks before termination and the final active-process check.
4. Build the VT verifier and its actual dependencies through CMD/CMake. Reuse matching build inputs and verify both x86 and x64 producers.

Run affected targeted tests in S4. Final Full verification follows S5.

## Replacement order

Prefer existing CMD/BAT entrypoints and CMake for straightforward orchestration,
build graphs, generation and simple checks. Where CMD/CMake cannot express the
required behavior cleanly and reliably, use JavaScript. Reuse existing JS/native
tools before introducing another utility. This owner direction supersedes the earlier script-language prohibition and Python-retention plan for T492. Use JavaScript only when CMD/CMake cannot provide the required behavior cleanly.
Do not build giant CMD parsers or a collection of new C/C++ programs solely to
avoid JS. Existing native providers still own required Win32 operations; JS may
orchestrate them but must not launch PS/PY behind a renamed wrapper. Record the
JavaScript runtime and its actual dependency/setup requirements.

## Invariants and delivery

Audit in directory/path order, preserving stable IDs for already inventoried
files and adding other script types without conflating them with the532 PS/PY
baseline. Every script needs a purpose, actual callers, necessity evidence,
disposition, target owner and relevant verification. Zero literal callers alone
is not deletion evidence. Consolidate shared setup instead of translating files
one-for-one. Preserve failure propagation, deadlines, ownership, cleanup, paths,
package identity and meaningful tests. No second state machine or queue.

Original mirrors, lib-nxvm and original guest remain protected. Separate inert
historical provenance from executable workflows; do not delete protected files
merely by extension. No original guest modification/rebuild.

S1, S2 and the S3 script migration are closed. S4 is active under the owner instruction to execute the revised cleanup route through S5. Apply each stage's actual delivery rules: audit-only changes
need documentation/ledger checks; replacement batches need the affected final
workflow checks, including failure and clean/cached paths. Final verification
must exercise required entrypoints without PS/PY. At task closure clean temporary
build output, preserving stable caches, live toolchain inputs and compact evidence.
