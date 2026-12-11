# T495 S13: guest-codepage command text

## Question and diagnosis

The owner reports DIR, VER and O:/WINNT/EDIT.EXE silently returning from the
MS-DOS prompt in O:/drivec95/WINDOWS; O:/w31 works. Main-tree repair is approved.
S11 is closed with866 units and Full36; S12 is separately closed under its
owner-selected Small scope. The owner explicitly selected sequential S13.

The diagnostic input was host package B19F8871 and an isolated copy of the
actual installation, with independent broker identity. In one VM, DOS6601
reported active936/system437. The real command54:08 path returned AL50 for
VER. DOS6602 selected437 successfully; the identical command returned AL0
and displayed the native Windows version. Restoring936 succeeded. This is
not a new package acceptance test. Both owned runtime directories were removed.
Raw source, output and binary receipts remain in build/w95-prompt-20261211;
[retained receipt](t495-s13-guest-codepage/diagnosis.json) preserves the results.

compat/mvdm_vm_text.c rejects CPINFO.MaxCharSize other than1 during snapshot
creation. compat/native_console_publication.c independently rejects the same
pages when publishing visible cells. Existing vm_text_test.c explicitly expects
932 rejection; that old limitation is not evidence that the behavior is correct.

## Implementation boundary

Determine character boundaries from the actual codepage and byte sequence,
using the host conversion APIs. MaxCharSize is an upper bound, not each
character's length. Distinguish encoded byte count from Console cell occupancy.
Keep original guest page and text ownership; do not hardcode936 or force437.
Reuse the existing Unicode/OEM cell transaction rather than duplicate converters
at both ends. Check lead/trail attributes, clipped regions, row boundaries,
unrepresentable input, partial failures and independent concurrent VM pages.

The expected production owners are compat's VM text and native publication
adapters. Inspect related input/fill routes before declaring the fix complete.
Mirror and original guest changes are not admitted; expected mirror delta0.

## Acceptance

Extend existing units for437/850 and932/936/949/950, with ASCII/mixed characters,
lead/trail cells and failure rollback. These are coverage inputs, not a whitelist.
Broader encodings must not be claimed from a MaxCharSize assumption.
Verify original-page DIR/VER/native EDIT startup and return in the copied Win95,
including windowed prompt output; regress copied Win31. Record actual Chinese
output and input behavior separately from ASCII startup success.

Owner explicitly selects Medium delivery on2026-12-11: build cached, dual publish,
run all maintained units including both CPU selections and targeted integrations,
without Full,
retain failures and retry only failed/unexecuted cases when source is unchanged,
then review, commit and push. Latest S12 package requires its own final-package
validation; older diagnosis and S11 Full are not substituted.

## Status

Implemented and verified on package5FBE4894-5958-43D8-8446-6F360DCEF901.
[Result](t495-s13-guest-codepage/result.json), [publication](t495-s13-guest-codepage/publication.json),
[complete units](t495-s13-guest-codepage/unit-checkpoint.json) and
[presentation checks](t495-s13-guest-codepage/presentation-checks.txt) retain final evidence.

## Final implementation and observations

Only two Compat production files change. VM snapshot conversion now permits
legacy SBCS/DBCS pages, identifies actual lead bytes with IsDBCSLeadByteEx,
and uses Windows conversion results rather than treating every character as
MaxCharSize bytes. Row reads retain the decoding position and preserve clipped
trail-cell identity without quadratic rescanning. Writes validate the complete
request before changing staged cells, and preserve separate byte attributes.
Native publication uses existing Unicode cells and lead/trail occupancy. No
new callback, queue, ABI, mirror or guest change is introduced.

The first candidate passed320 VM assertions and the complete866 units, but
actual EDIT exposed a projection mismatch: its UTF-8 Console uses one cell for
U+2502, whereas CP936 encodes it in two bytes. The first candidate wrongly
rejected that whole publication. Final code reuses the existing one-cell glyph
replacement policy; only actual two-cell Console characters take two guest
cells. The maintained presentation fixture adds CP936/U+2502 and passes656
assertions, including existing peer/geometry/lifetime cases. This is not a
claim that all Unicode glyphs can be drawn by a legacy guest font.

Final cached build exits0; coherent dual publication verifies26 hashes.
Final complete units pass866/866 across SPC386/SPC486.194 explicitly excluded
cases remain outside this unit selection, not additional passes. Medium adds
only related integration; Full was not run. The attempted build-fixtures target
native-worker-fixtures was not a valid selector; the existing native-family
ntvwm-presentation-test.exe target was then built and its real-private-Console
runner passed. Initial publication preflight rejected destination letter case;
using the actual system32 spelling completed the transaction without bypassing
its checks.

Win95 copied from O:/drivec95 retains its original NLS settings. Real native
VER prints the host Windows version; DIR lists the copied current directory;
EDIT runs in the same window, accepts S13-INPUT-OK, and returns to the prompt
after File/Exit and Don't Save. [Input](t495-s13-guest-codepage/win95-edit-input.png)
and [return](t495-s13-guest-codepage/win95-edit-return.png) are final-package
screens. A diagnostic DIR C:/WINDOWS/COMMAND.COM queried the host argument
path and returned File Not Found; it is not counted as a directory-list pass.
No automatic rewriting of native command arguments is added.

Win31 copied from O:/w31 also displays native VER, EDIT and DIR and returns to
its prompt. An initial burst of multiple commands crossed a handoff and left
an incomplete DIR spelling; only the later sequential DIR result is counted.
[EDIT](t495-s13-guest-codepage/win31-edit.png) and
[DIR/return](t495-s13-guest-codepage/win31-dir-return.png) retain the witnesses.
No original installation was modified. Owned instances were retired through
existing marker/image checks after collecting evidence; all three copies are
absent. Retirement is cleanup, not proof of a new Windows shutdown behavior.

Mirror delta is0 points/0 changed lines, with no guest bytes changed. This
packet does not rerun or replace the S12 whole-mirror census. Actual legacy
pages932/936/949/950 are unit inputs, not a codepage whitelist; existing437/850
coverage remains. Guest UTF-8 byte snapshots and complete IME/font behavior
are outside the BIOS-cell contract and are not claimed.
