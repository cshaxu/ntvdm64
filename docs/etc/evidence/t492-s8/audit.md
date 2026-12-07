# T492 S8 test audit and Full reuse

## Admission and counting

Baseline: ccb4047b4 and the S7 package EB51321D-A58B-4675-B206-18B687A93519.
The owner admits all-test review, not merely optimization of the Full runner.
The [ordered inventory](inventory.json) starts with 1,398 tracked files in
test, including 340 script files and 25 top-level directories. Scripts include
helpers and build entrypoints, not 340 independent tests. Root metadata files
are separate from the directory count. External runner candidates are also
listed for review. Initial static discovery does not mark a file audited.

For each family in directory/file order, resolve actual callers and selected
providers; list unique assertions and environment requirements; then decide
retain, remove, merge, split or relocate. Record explicit coverage replacements
before deleting a case. Textual references are candidate edges, not proof of
execution, duplication or absence of consumers.

## Timing baseline and first source findings

S7's 36 completed Full gates sum to 2,107.406 seconds (35m 7s), excluding
outer preparation and gate cleanup. This replaces the older S6 timing as the
performance comparison baseline; the original receipts remain unchanged.

The Full setup runner invokes separate desktop startup, Windows WAV and MIDI
runners. Its Win95 FATADD runner starts another guest with its own profile.
Thus shared Windows preparation/session reuse is a concrete opportunity,
but identical Windows versions do not prove compatible boot profiles.

| Candidate | Current gate time | Required investigation |
| --- | ---: | --- |
| Win95 desktop, WAV, MIDI | 445.344 s combined | Compare driver/profile state and combine compatible scenario controllers in one guest, retaining independent receipts and final exit. |
| Win31 enhanced, WAV, MIDI | 348.839 s combined | Check profiles and reset requirements; standard mode remains a distinct boot configuration. |
| FATADD | 203.178 s | Separate bounded provider assertions from guest scenarios; retain distinct missing/duplicate driver configurations. |
| guest-audio | 170.005 s | Separate native provider checks from actual guest output and multimedia-timer acceptance. |
| compat95-version | 158.042 s | Review its version/driver matrix before claiming any guest boot is redundant. |

Full also includes static export and bounded provider checks. Their placement
and frequency need review rather than deleting their unique assertions.
The test guide contained two stale PowerShell command examples; both now name
the existing JavaScript runners.

## Execution order

1. Directory-ordered test inventory and source review, starting with
   adapter-basesrv. Distinguish fixture sources from independent case entrypoints.
2. Apply clear removals and classification corrections with callers updated.
3. Implement reuse in existing runners, starting with compatible Windows audio
   and desktop scenarios; avoid a second framework or broad shared global state.
4. Validate affected cases, then final Full with coverage mapping and measured
   boot counts and stage timings. Use unchanged published product identity
   unless a separately justified product change is admitted.

No test removal, session-sharing implementation or claimed runtime improvement
has yet been delivered. The registry remains unreviewed until each source
family's assertions and callers have been checked.
