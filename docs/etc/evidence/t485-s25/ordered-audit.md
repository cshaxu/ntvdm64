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

Whole files completed10/1873, remaining1863. Ten unchanged-source conclusions;
no new repairs or pending decisions. Prior35 bounded contract groups are not
added to this whole-file count. Mirror census remains1340/799/1067/273 files,
2250points/39345lines; ordered-audit cumulative delta0points/0lines.
Next file is src/common/base_srv/base_rpc_client.h. Review of unrelated files has not begun.

## Continued file dispositions

### 0005 src/common/native_process.c

Covered environment_copy, native_launch_start and both public wrappers.
The caller ntvwm-exe/execution.c materializes authenticated local handles,
packs a bounded local request, starts suspended, binds the direct target and
then resumes it. The common provider does not own admission or task completion.
The codec verifies the four text lengths, total packet bound and environment
double-NUL before environment_copy walks them. Capability variables replace
stale inherited values, console command-stream metadata is removed, and no
raw guest pointer is introduced. Duplicate handle aliases share one temporary
copy and one close; a single cleanup path frees the environment and attribute
list, including partial initialization failure. STARTUPINFOEX and the explicit
inherited-handle list are modern native process integration, not NT4 contracts
to reproduce. Process API implementation is the existing A-layer CreateProcessW
provider; no outward implementation call or added state machine exists.

P18 Console17/Window17 native-stream and native-command results cover the
unchanged published path. Existing frontend_request_client_test.c and
native_vt_fidelity_test.c assert actual native creation and redirected output;
their source was read, not newly executed. Keep unchanged; mirror delta0/0.

### 0006 src/common/native_process.h

Covered both declarations, codec type dependency and ownership comments.
BYTE payload/DWORD length/PROCESS_INFORMATION output and default C convention
match both implementations and the C consumers. Suspended start remains an
explicit caller choice. No copied NT4 record, guest state or new ABI shim.
Reuse0005, no source edit; mirror delta0/0.

### 0007 src/common/base_srv/base_command.c

Reuse I033 and base-wire-result.json after checking its source hash; do not
repeat the already completed XP field-direction/layout analysis. Whole-file
coverage additionally accounts for Check/Update reply encode/apply, Update
request encode/decode, Check request encode/decode, Get encode/prepare/finish/
apply, observation extraction and release, plus all four private wire records.
Wire sizes are compile-time asserted. Generation/request/op validation and
temporary decode precede publication. Get reserves payload and reply storage
before original server dispatch and cleans both on allocation failure.
Release is repeat-safe after zero initialization and resets the entire state.

base_service.c authenticates before decode/prepare, binds original service
resources before dispatch and releases the prepared Get command at done.
base_rpc_client_launch.c applies the validated reply before reading observation
and adopts separately delivered standard handles. Observation is metadata,
not completion authority. These project envelopes are not stale native CSR
structures; the existing OpenNt spelling alone does not warrant a rewrite.
Reuse the24-group native lifecycle fixture and P18 real RPC/command gates.
No new fixture run claimed; no production edit; mirror delta0/0.

### 0008 src/common/base_srv/base_command.h

Covered three Console semantic sentinels, every matching function declaration,
OPENNT_BASE_GET_COMMAND local-owner record and borrow/lifetime documentation.
The service-local sentinels are resolved by the actual service binding;
the pointer-bearing owner record is not serialized. Its reply/payload buffers
are owned, startup/message payload pointers are synchronous borrows, and
authenticated handles remain separate from the byte codec. All declared
operations have their corresponding0007 implementation. No XP-private ABI is
redefined as a project wire record. Keep unchanged; reuse0007; mirror delta0/0.

### 0009 src/common/base_srv/base_payload.c

Covered CHECK_FIELDS and all seven encode/decode/apply/prepare/finish/release
functions. Reuse I033's XP basemsg.h:222-293 field comparison and the unchanged
six-source identity receipt. The first four lengths remain USHORT, the other
four ULONG. Actual pointer/capacity ownership stays in vdm.c/srvvdm.c; this
file binds copied buffers at the standalone transport boundary.

The subordinate span validator bounds the full header and each contiguous
data range before field access. Check validates all text/environment endings
and narrow widths before publishing pointers. Get validates all capacities
before copying, reserves zeroed reply memory before original consumption,
checks total-size overflow, and releases/reset state on the caller's cleanup
path. Finish retains returned required lengths separately from allocated data
capacity; these cannot be merged without breaking the original zero-length
PIF terminator behavior. Existing lifecycle assertions at864-966 cover these
cases, including unchanged destination on rejection and repeat release.
Their successful24-group run and P18 RPC/command results are reused; no new
test execution is claimed. No NT4-only field shape or algorithm needs repair.
Keep unchanged; autonomous file, mirror delta0/0.

### 0010 src/common/base_srv/base_payload.h

Covered seven declarations, prerequisite BASE message-type contract and the
OPENNT_BASE_GET_PAYLOAD owner record. Only base_payload.c and base_command.c/.h
include this header in src; native definitions precede it in their compiled
translation units. Pointer storage and span snapshots are local allocations,
never transmitted as this structure. Comments correctly require synchronous
borrows, disjoint copy buffers, original capacities and pointer retirement
before release. Declarations match0009 and its direct callers. Keep unchanged;
reuse0009 evidence; mirror delta0/0.

### Ten-file unchanged-source checkpoint

No src/test/tools implementation or runtime payload changed since P18.
The owner's no-repeat rule takes precedence over rerunning identical Full:
verify all1873 production hashes,3086 mirror hashes,26 published images and
P18 Full input hashes, and reuse the33 passing gates. This is identity-bound
reuse, not a new build/publication/test execution. The checkpoint receipt is
[ordered-checkpoint-010-result.json](ordered-checkpoint-010-result.json).
