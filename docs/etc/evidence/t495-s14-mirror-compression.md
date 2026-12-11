# T495 S14: compressed SoftPC mirror exclusions

## Question and inputs

The owner requests compressed exclusions, replacing physical-line padding,
without changing selected code or importing SoftPC-specific configuration.
The task base is b54be4ae7. The preceding S13 compatibility edits are outside
this change. The pinned XP source is a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
The read-only SoftPC reference was d20d69d2 plus its separately hashed working
changes; that working state was not represented as a delivered implementation.
[Comparison identities and raw measurements](t495-s14-mirror-compression/comparison.json)
record both the captured reference and the later observed repository state.
Neither external tree is a build or runtime dependency.

[Admission candidates](t495-s14-mirror-compression/candidates.csv) enumerate168
host files,1973 already excluded bodies and152 numeric line controls. No guest
file was selected. The old57-file normalized comparison was not an admission
proof. Final edits affect166 files; ccpu386/mov.c and host/src/nt_sbmid.c need no
change. All168 XP Git originals have no native line directive. Native directives
in other original files are untouched.

## Transformation and boundaries

Each proved excluded body is exactly one #error. Its existing outer condition,
retained comments, formatting and code remain byte-for-byte. No configuration
was newly excluded. All1636 paired shared errors use the captured SoftPC text;
337 unpaired errors describe the local condition rather than copying a different
SoftPC branch. Project divergence IDs leave these shared messages; the existing
two main registers and their retained history remain the decision authority.

Necessary numeric #line directives resume XP locations at legal retained-code
boundaries. They never enter a continued macro or a comment. A trailing-comment
only reset in gdpvar.h was removed by manual review. There are1580 remaining
controls: net+1428, explicitly counted as non-error differences. No padding,
macro override, runtime switch, new ABI or production source converter is added.
The source transformation and compiler probes were temporary build-owned audit
programs, not product inputs.

[Preservation proof](t495-s14-mirror-compression/preservation.json) removes only
the exact previously proved bodies and numeric controls from each comparison.
The resulting retained byte streams match for all168 files. Every final error
is directly between its conditional boundaries, with no intervening padding,
comment or nested condition. Existing CPU correctness and C-VID storage changes
are therefore preserved, as are the existing sound and host integration repairs.

Four inherited profile aliases remain real XP differences, not exact original
guard text: three video.c conditions retain MVDM_STANDALONE_SAS_VIDEO, and
host_def.h retains the CPU_40_STYLE qualification of MONITOR. The actual worker
profile_6 defines MONITOR, X86GFX and MVDM_STANDALONE_SAS_VIDEO together with the
CCPU40 configuration. Copying SoftPC exclusions or dropping those qualifications
would change that selected path. Their original exclusion-span proof and changed
guards remain counted in the census; S14 changes none of their condition bytes.
NTVDM, MONITOR, CPU40, host ABI/layout and existing platform adapters are not
replaced by standalone SoftPC choices.

Three existing test projections ended at the obsolete literal '#line 1960'.
The command fixture, worker fixture declaration and fixture CMake declaration
now use the original CCPU closing conditional. The projected function bodies
are unchanged. This is a test-boundary repair, not a new production conversion.
Compat source changes:0. Guest source/binary changes:0.

## Compiler verification

[Preprocessing](t495-s14-mirror-compression/preprocessing.json) records190 real
translation-unit/configuration comparisons, including the C-VID rule with an
explicit generated-header dependency. Both SPC386 and SPC486 are represented.
188 comparisons are token-identical. The remaining two are nt_graph.c, once per
CPU profile: only the two DisplayErrorTerm __LINE__ arguments change, from3007
to2928 and3015 to2956. These are error-report locations in authored adapter
code after restoring adjacent XP anchors; no computation or selected path changes.
[Exact token exceptions](t495-s14-mirror-compression/safe-token-check.json)
retain their call contexts. Source code bytes remain unchanged at those calls.

[Diagnostic checks](t495-s14-mirror-compression/diagnostics.json) evaluate all1580
retained controls. 1579 are observed through real translation units or direct
header preprocessing. The remaining JAPAN table boundary is checked in its exact
retained conditional region. The whole JAPAN translation unit still rejects that
configuration; the regional diagnostic check is not a new supported-build claim.
No file/line mismatches remain.

The negative matrix distinguishes1959 satisfiable conditional assignments from14
constant/contradictory guards. The extracted-condition harnesses check rejection,
not runtime support. Six additional actual translation-unit negative controls
(SEGMENTATION, DONT_CLEAR_LDTR_ON_INVALID and NEC_98, each on both CPU profiles)
fail at C1189. [Actual source diagnostics](t495-s14-mirror-compression/actual-negative.json)
are separate from the extracted-condition evidence.

Two bounded development failures are retained as limitations of the audit tools,
not suppressed product failures. The local XP checkout used CRLF while the mirror
used LF; final anchoring therefore uses pinned Git blob bytes. A subsequent
candidate inserted resets inside two continued macros and failed actual compiler
checks. That candidate was never published. The corrected candidate passed190
comparisons and the final build. A preliminary valid package06C3AF27 passed866
units but is not used as final S14 acceptance.

## Scale and comparison

[Per-file changes](t495-s14-mirror-compression/files.csv) report Git additions,
deletions, net lines and raw reference differences. Mirror Git numstat is
+10937/-43860, net-32923 lines across166 files. Deterministic LF-line comparison
uses different repeated-blank matching (+3444/-36367) but the same net change.
Neither measure ignores line endings, EOF or numeric controls.

| Full non-guest mirror population | Before | Final | Delta |
| --- | ---: | ---: | ---: |
| Files |1418|1418|0|
| Byte-identical |857|857|0|
| Identical after proved error bodies |1149|1054|-95|
| Different after those exclusions |269|364|+95|
| Remaining diff points |3936|5371|+1435|
| Remaining changed lines |35927|37355|+1428|

The non-error growth is the measured cost of line restoration after compression,
not concealed by normalization. All1746 guest files remain byte-identical. Both
censuses have zero unresolved exclusion mappings. The before census was taken at
21c171e43; S13 changes no mirror bytes, so it also describes this task's base.

For the168-file comparison population, raw XP differences fall from4751 points/
68680 changed lines to3760 points/41641 lines. Against the captured SoftPC working
bytes, raw differences remain169 points and fall from257358 to224435 changed
lines. All SoftPC working files in this population use CRLF while this mirror
retains its original LF representation; therefore zero complete files are raw
byte-identical. This is not reported as zero diff.

Separately normalizing only CRLF yields eight exact matches: c_reg.h, ccpupig.h,
j_c_lang.h, dsktrace.h, gispsvga.h, hunter.h, keyba.h and host/inc/nt_cga.h.
Their full paths are in files.csv. Ignoring comments, whitespace and diagnostic
markers yields60 candidates, which remain a lexical lead, not proof of semantic
equality. Other differences retain NTVDM-selected conditions and previously
approved interfaces/repairs. No unrelated function difference was imported merely
to make the two projects look alike.

[Register reconciliation](t495-s14-mirror-compression/ledger-update.json) updates
349 existing entries, adds X10553-X11989 and retires the redundant X08393 line
reset. Its P8 CPU behavior remains registered and byte-preserved. One pre-existing
17-line BIOS DAC repair lacked a main-register row and is now accounted for,
explicitly as baseline content, not S14 functional growth. An existing audio hunk
splits at a diagnostic boundary and carries the X08245 decision. Existing duplicate
IDs in unrelated paths are preserved by using ID+path keys; this task does not
renumber those records or overwrite their decisions.

## Delivery and remaining verification

Final package DC2EB394-1435-4E0E-A231-40982E745D13 was built with the full cached
entrypoint and dual published. [Publication](t495-s14-mirror-compression/publication.json)
records26 matching component hashes. [Final unit checkpoint](t495-s14-mirror-compression/unit-checkpoint.json)
passes866 executions, including every maintained CPU unit under both profiles.
The repository's three test projection fixes are covered by that checkpoint.

[Consolidated Full receipt](t495-s14-mirror-compression/full-summary.json) passes
36/36 on the final package through recorded serial continuations. Initial failures
remain visible. Win31 preparation met a shared addon-cache race and WOW launch
met an occupied broker; both passed serially. The first Win30 startup failed and
passed unchanged on retry; its initial cause is not established.

MIDI failures were investigated independently: the native MIDI control passed;
the preceding S13 package also failed the Win95 MIDI-only check. Read-only source
inspection found the Mapper had reverted to the unsupported FM route. A disposable
copy configured with the prior accepted MPU scheme passed; that copy was removed.
The owner then corrected O:/drivec95. Final acceptance uses fresh copies of that
owner-corrected source, with no test override of the MIDI port or Mapper. Both
Win31 and Win95 complete WAV/MIDI, fullscreen roundtrip, driver witnesses where
applicable and their normal/registered exits. Diagnostic attempts overlapping a
manual guest or the other SoftPC audio session, or using the experiment-only
Mapper copy, are not acceptance rows. The owner explicitly paused the other
project audio before the final quiet-* retries.
No audio implementation or original installation was changed by S14.

The failed request to stop a shared manual guest was rejected by automatic review;
no stop was performed. Subsequent checks found it had exited. Acceptance reruns
started with no other NTVDM guest and the other project audio paused. The observer captures the whole endpoint, not a
process-exclusive stream; no broader isolation claim is made.

All Full runtime/guest fixtures use O:/tmp short paths through existing shared
staging helpers. This policy is explicit in EXECUTION.md, the proposal and test
README. Original O:/W30, O:/W31 and O:/drivec95/WINDOWS inputs remain read-only to
this task. Win95 uses the explicit alternate because O:/drivec/WINDOWS is absent.
[Cleanup](t495-s14-mirror-compression/tmp-cleanup.json) confirms no owned short-path
copy remains. Necessary hashes/results are retained here; temporary audit output
is removed after validation. Persistent build caches remain.

[Final negative tests](t495-s14-mirror-compression/negative-final.json) rerun all
1959 satisfiable extracted conditions against the final source. They supplement,
not replace, the six actual translation-unit negative controls. The final mirror
census is rebound to the updated ledger, with zero unresolved mappings. All1786
active register rows for the166 changed files exactly match the final census.
No Compat, guest or algorithm changes are included; outside the mirror the only
build-code changes are three projection end anchors, one line each. Documentation,
registrations and the thirteen rebuilt publication components form the remainder.
