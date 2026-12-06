# Proposal — Project-wide script audit and cleanup

## Status and objective

Owner2026-12-05 admitted T492 and revised its route into four stages.
[Current](../states/CURRENT.md) owns admission. This is its scope reference,
not an additional queued candidate. Remove unnecessary scripts, then eliminate
project-owned PowerShell and Python execution dependencies while preserving
necessary behavior. Python is no longer a best-effort minimization objective.

## Owner-directed stages

| Stage | Responsibility | Completion boundary |
| --- | --- | --- |
| S1 | Audit all current scripts, including PS/PY/CMD/BAT/CMake/JavaScript and other discovered active script types; trace callers, shared logic and actual use. | Complete evidenced dispositions and S2-S4 implementation/validation plan; no migration required in this stage. |
| S2 | Delete all unnecessary scripts and repair current callers/documentation. | No obsolete or redundant script left from the audited deletion scope; do not port retired mechanisms. |
| S3 | Convert all remaining necessary PowerShell scripts. | Required behavior and callers run without PowerShell, including generated and transitive commands. |
| S4 | Convert all remaining necessary Python scripts. | Required behavior and callers run without Python, including generated and transitive commands. |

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

S1 and S2 are closed. S3 is active under the owner instruction to execute S2 through S4. Apply each stage's actual delivery rules: audit-only changes
need documentation/ledger checks; replacement batches need the affected final
workflow checks, including failure and clean/cached paths. Final verification
must exercise required entrypoints without PS/PY. At task closure clean temporary
build output, preserving stable caches, live toolchain inputs and compact evidence.
