# S25 ordered production-contract audit

## Scope and reuse

Owner direction after P18 requires a complete, finite DIR-ordered audit with
no repeated review of covered units. The existing
[production input register](production-inputs.csv) is the sole file ledger;
new audit columns preserve its original path, products, roles and source hash.
Order is the actual `dir /s /b /a-d /o:n src` enumeration filtered to the1873
production inputs frozen at388c52b26. Raw enumeration and scope receipt are
under build/t485-s25/ordered. No second file inventory is introduced.

Thirty-three file rows link prior bounded findings from [contracts](contracts.csv).
Those links identify evidence to reuse, not whole-file completion. Each file
review covers all code units; prior covered units are checked for unchanged
identity and reused, while uncovered units receive the remaining analysis.
Byte identity alone never proves semantic coverage. Actual current consumers,
declarations, provider ownership and selected XP contracts determine disposition.
Project-owned modern mechanisms do not require invented XP counterparts.
S26 remains the separate whole non-mvdm mirror-diff minimization stage.

## Completed file dispositions

### 0001 src/common/application_search.c

Covered all units: has_extension, search_directory, common_resolve_application.
Consumer: run16-exe/main.c::resolve_image_path; both selected launcher build
rows include the same source. The current production search policy is CWD,
then PATH entries, with COM/EXE/BAT/PIF precedence within each directory and
explicit/drive-relative paths constrained to that path. It is independently
owned Run16 discovery, not an NT4 private ABI or an XP kernel algorithm.

The provider uses native GetFullPathNameW/GetFileAttributesW/environment/heap
APIs. Output is cleared before failure, bounded before copying, PATH changes
between size/read are rejected, and every allocated PATH buffer reaches free.
There is no request, guest pointer, asynchronous state or external component
callback. Run16 maps the returned DWORD error into LastError on failure.
No production changes are necessary for XP contract migration.

Existing test/common/application_search_test.c covers suffix ordering,
directory ordering, explicit and drive-relative paths, absent/empty/quoted
PATH, Unicode and output capacity. This review reads those assertions; it does
not claim a new execution of that fixture. Final-package P18 strict-dir passed
and is reused as integration evidence. Source hash matches the input register.
Autonomous file: mirror diff not applicable; edit delta0points/0lines.

### 0002 src/common/application_search.h

Covered include guard, native Win32 types, C/C++ linkage and sole declaration.
DWORD common_resolve_application(PCWSTR,PWSTR,DWORD) matches the implementation
and direct Run16 caller, including WCHAR capacity and error-code return shape.
No copied private NT4 layout, imported structure or new calling-convention
adapter exists. The explicit-path and cleared-output contract agrees with
0001. Reuse the same unchanged product build and strict-dir evidence; no new
test or source edit. Autonomous file: mirror delta0points/0lines.

### 0003 src/common/native_image.c

Covered common_native_image, common_native_process_path and
common_native_process_image. Reuse P7/I011's verified XP ntmmapi.h:185-206
SECTION_IMAGE_INFORMATION layout; current header hash is unchanged. Native
NtCreateSection/NtQuerySection declarations retain NTAPI and the selected
parameter shapes. All selected source calls were traced: Run16 classification,
NTSRV native commands/task observation, native-hook installer and nthook DLL.

The file is a native metadata boundary, not a copied NT4 PE parser. It creates
SEC_IMAGE for SECTION_QUERY, closes the input file, queries, then closes the
section. Negative status returns translated error before publishing outputs;
DLL/non-x86-family/non-GUI-or-CUI results are explicitly rejected by current
product admission. Process handles are borrowed. PROCESS_NAME_NATIVE plus
GLOBALROOT prevents caller WOW64 path redirection; insufficient path capacity
fails explicitly rather than publishing truncated metadata. No frontend,
request or guest lifecycle state is introduced. No XP migration edit needed.
Existing run16_image_classification_test.c asserts negative/positive metadata,
native path roundtrip, short buffer and repeated handle balance. This pass
reads the test but does not claim a new execution. P18 published native-gui and
version-negatives integration results are reused, not proof of every possible
native-path edge case. Autonomous file; mirror delta0points/0lines.

### 0004 src/common/native_image.h

Covered guard, Win32 type dependency, C/C++ linkage, all three declarations
and process-handle borrowing/output comments. Parameter and return types match
0003 and the actual callers; no XP-private structure is duplicated here.
The public boundary deliberately carries DWORD metadata rather than exposing
SECTION_IMAGE_INFORMATION to callers. No extra calling convention or outer
provider dependency is introduced. Keep unchanged; reuse0003 evidence.
Autonomous file; mirror delta0points/0lines.

## Progress at this delivery

Whole files completed4/1873, remaining1869. Four unchanged-source conclusions;
no new repairs or pending decisions. Prior35 bounded contract groups are not
added to this whole-file count. Mirror census remains1340/799/1067/273 files,
2250points/39345lines; ordered-audit cumulative delta0points/0lines.
Next file is src/common/native_process.c. Review of unrelated files has not begun.
