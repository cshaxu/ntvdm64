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

Whole files completed1873/1873. 1859 unchanged and 14 repaired during the ordered pass.
Prior35 bounded contract groups are not
added to this whole-file count. Mirror census remains1340/799/1067/273 files,
2250points/39345lines; ordered-audit cumulative delta0points/0lines.
All three resulting repair follow-ups were delivered in P25.
Owner-authorized parallel reviewers cover disjoint contiguous ranges14-28,
29-50 and51-65, each internally in DIR order. Results are reconciled here in
the frozen order; assignment is not completion. Build/publication and shared
ledger ownership remain with the coordinator, with no concurrent gate runs.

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

### 0011 src/common/base_srv/base_rpc_client.h

Covered all public declarations and the activation callback type against
base_rpc_client_core.c and base_rpc_client_launch.c providers. WINAPI is
preserved on the WOW callbacks; local HANDLE and pointer parameters do not
define the serialized protocol. This is project-owned client composition,
not a replacement declaration of the original CsrClientCallServer ABI.

WorkerControls lends the connection's cached handles; Disconnect stops/joins
the watcher before closing those handles. Separate shutdown, broker and console
context queries return owned handles. WowStartup checks the exact parent
handle/receipt pair, rejects malformed replies and closes failed outputs;
Run16 closes each returned event, including the second latched-result query.
Console activation is explicitly unbound before console_client frees its
state. AcquireConsoleContext's temporary retained handle is closed after the
consumer duplicates it. The watcher contract forbids self-disconnect and
requires joining before releasing callback state; its implementation provides
that join. These are modern connection/resource contracts, not unconverted
NT4 private layouts. No header change is necessary.

Reuse the unchanged P18 build and RPC/WOW/lifecycle gates; no new runtime
execution is claimed. This header disposition does not mark either provider
implementation as whole-file audited. Autonomous source; mirror delta0/0.

### 0012 src/common/base_srv/base_rpc_client_core.c

Covered the process-local connection record, WOW ticket list and its locked
insert/find/forget operations; connection views and cleanup registration;
observation delegation; broker watcher; interface classification/connect/failure;
console-members report; disconnect; and every worker/frontend/native/WOW request
wrapper through TakeFrontend/WaitFrontend. No original CSR message layout is
defined here. The modern local-RPC binding is the admitted boundary replacing
the unavailable original CSR port, not an NT4 algorithm awaiting XP import.

Connect checks protocol/application identity, nonzero context/generation and
live server before success; a rejected bootstrap drains and releases resources
without issuing a second cleanup RPC. Confirmed service death is latched
separately from ordinary RPC errors. Disconnect joins the watcher, completes
RPC cleanup before releasing binding storage, then releases the execution
extension and local WOW bindings. Actual worker-base consumers borrow controls;
NTVWM membership cleanup and NTVDM lifecycle cleanup stop the watcher before
releasing their state. Service-loss callbacks retain product termination policy
in the outer worker; transport does not infer a successful task completion.

Reviewed wrappers distinguish borrowed controls from duplicated wait handles,
clear failed attachment outputs, preserve request/generation and service-ticket
identity, and leave exit authorization to the service. WOW entries are allocated
before admission and freed on rejection; retirement removes the exact ticket.
I/O checkpoint errors retain WORKER_IO_KEEP. Frontend attachment cleanup also
covers a successful reply followed by confirmed service loss. No NT4-only ABI
or missing XP production-contract conversion was identified in these units.
Reuse P18 RPC, version, native/WOW and lifecycle gates for unchanged production;
this is source/contract review, not new execution or exhaustive race proof.
Keep unchanged; autonomous source, mirror delta0/0.

### 0013 src/common/base_srv/base_rpc_client_internal.h

Covered all three declarations and their local borrowing/cleanup contracts.
ExecutionConnection has one actual cleanup provider, reset_launch in the launch
translation unit; ControlConnection is consumed by frontend_client without
creating another connection. Both return the same borrowed connection view.
ForgetWowTask is the core-owned locked mapping removal used by launch ExitVDM
and disconnect. There is no copied wire object or second lifetime authority.
Signatures match0012; no private NT4 structure is introduced. Keep unchanged,
reuse0012 evidence; mirror delta0/0.

### 0014 src/common/base_srv/base_rpc_client_launch.c

SHA256 19597637d850ff6581d143ee8f8af08c9b8f6215961d0b72ff13abce765e8da4.
Conclusion: unchanged. Reuse P8/I016 synchronous capture/byte-copy/response
ownership evidence; its p8-result.json hash matches exactly. Covered the full
file: reset_launch, observation and activation accessors, receipt_seen,
revoke_streams, current_standard_console, rpc_failure, attach_standard_streams,
release_handle_array, eight original BASE operations, worker/WOW startup,
transport_status and NtvdmBaseConnectExecution.

The bound table matches compat/include/base_transport.h, including native LONG
status and original ULONG/BOOLEAN/handle projections. It borrows the sole core
connection and binds only after authentication. Check/Get/Update use owned
copied allocations until asynchronous RPC completion; consumed handles clear
their array slots before array cleanup. Stream aliases reuse receipts and
rollback revokes each distinct receipt. Console semantics use the existing
XP-mask provider and real current standard-console capability, not an arbitrary
pipe/file type guess. Get adopts authenticated attachments separately from
the payload. Parent completion is the recorded handle/receipt pair; exit-code
success retires that pair, and disconnect clears the extension. WOW startup
validates a nonnull returned event and Boolean result. No new NT4-layout defect
was found. P18 real RPC/WOW/stream gates may be reused while inputs remain
unchanged; this review did not execute those gates again.

### 0015 src/common/base_srv/base_rpc_client_launch.h

SHA256 6bc2860bae1da6be995335d6294e14860307ed6142497c3dc27f737330882c70.
Conclusion: unchanged. Entire file is an include guard and windows.h include;
there is no exported layout, constant, function or NT4 ABI to migrate. It is
not deleted merely because its declarations are currently empty. The actual
transport interface is base_transport.h and public client header, already
matched against0014.

### 0016 src/common/base_srv/base_startup.c

SHA256 1d9df8672d89586ef8c245393b01085daab1c6f198e0a706e9dade3ed66e2c21.
Conclusion: unchanged. Reuse I033/base-wire-review and its matching source
hash. Whole file has40-byte layout assertion plus encode/decode. Nine selected
XP vdm.c:2040-2053 scalars are retained. Decode rejects invalid presence,
out-of-range WORD show value and absent-yet-populated input before mutation;
valid absent input zeroes output, present input reconstructs native cb.
base_command.c reconstructs pointer presence separately; strings/standard
handles are deliberately separate fields. Lifecycle fixture975-989 has the
positive, absent and no-mutation negative assertions already executed in the
recorded24-group run; no new execution.

### 0017 src/common/base_srv/base_startup.h

SHA256 795cb553233f5f31f9a8ca57174f7144e3736abfae8a8f5d88dfd3b774357a87.
Conclusion: unchanged. Both declarations, Win32/protocol includes and absent/
invalid-output comments match0016 and base_command consumers. Native pointers
are local parameters; broker_vdm_startup carries only copied scalars.

### 0018 src/common/base_srv/base_values.c

SHA256 3e0b04998eb4cd45d5f5ccb04ae25d2d085edda1b2d82655499b2b46c18424b2.
Conclusion: unchanged. Reuse I033 with exact source hash. Covered three layout
assertions, CHECK/UPDATE/GET field groups and complete encode/decode switches.
The XP native ULONG/USHORT/WORD/BOOLEAN widths are preserved; narrow fields
and three-bit mask are checked before mutation. The mask is presence metadata,
never a serialized HANDLE; base_rpc_client_launch calls the separate attachment
adopter before exposing local streams. Unsupported operation/size returnsFALSE.
Existing lifecycle196-240 verifies scalar roundtrip, truncated sizes and invalid
narrowing without destination mutation. Reuse its recorded run, not a new pass.

### 0019 src/common/base_srv/base_values.h

SHA256 70b435da4e40670a075317a6f4f0f1a33a0b01015bb56472c2ccf006f8ec0ca8.
Conclusion: unchanged. Both function types match0018. It explicitly requires
BASE_API_MSG already declared and keeps native resource materialization outside
the scalar codec. Actual base_command/base_values units provide those types.

### 0020 src/common/base_srv/frontend_client.c

SHA256 66b3ed80cfadab02fedac0307bba79eb60eae6881e824c5c9b8bda2801616bc7.
Conclusion: unchanged. Covered all16 public control wrappers: I/O disconnect,
console restored, close-quiesced, startup, retirement, state-event, root/lease
registration, join query/decision, lease-ready, request/attachment, embedded
registration, close and unregister. They borrow the core connection, pass
explicit instance/generation keys and defer actual admission/lifecycle policy
to NTSRV main.c and frontend_registry.c. No frontend rendering implementation
or NT4 private USER/CSR structure is copied here.

Native returned state/worker/notification/retire handles are cleared before
calls and closed on failure; borrowed server handles are never closed here.
ntcon-exe/session_service.c keeps the key in its context, stops the service
borrowers before closing state_changed/broker and preserves state on failed
join. Root/embedded keys publish only after successful RPC; remote provider
owns identity validity. Reuse P18 frontend/lifecycle results, without asserting
new fault-injection execution or counting provider files as whole-file audited.

### 0021 src/common/base_srv/frontend_client.h

SHA256 32e03c80b1a931c2722ed19acb111e5b9449e98b2226fafd4a4f7118f9db7627.
Conclusion: unchanged. All16 signatures match0020 and current ntcon callers.
Explicit frontend key/location values and the comments on event ownership,
join-before-close and instance-versus-host retirement are consistent with the
actual provider. No native pointer enters these key records.

### 0022 src/common/base_srv/scope.c

SHA256 2af1f873e4b8cc1e9277822bbb87111ef9a3eef48a0041063aa95b922b728adb.
Conclusion: unchanged for XP production-contract migration. Covered package
resource identity, token scope and process capture. Resource identity is16
nonzero bytes from the module containing this code, formatted as32hex digits;
the named core component resources are read as datafiles and compared before
binding. Path bounds and each loaded image cleanup were inspected. Token
Statistics.AuthenticationId and TokenSessionId remain native Win32 contracts;
the process token is closed while preserving LastError. rpc_security.c uses
the token helper on the impersonated peer and performs its own privacy/auth
and session/logon check; package identity is not presented as user authentication.

The11-name connection list is not the13-image publication manifest: VCDEX/VJOY
are on-demand VDDs and package-manifest.c explicitly supports10/11/12/13 image
sets. Commit574d526e0 deliberately added NTVDMD to the connection list. No
current evidence requires rejecting an otherwise valid client connection for
absence of an optional VDD, so counting13 versus11 is not a demonstrated
production defect. This does not claim the two VDDs are checked by this loop.

Two related test entrypoints are demonstrably stale and were reported to the
parent for unified handling, not silently treated as passing: broker/
verify-package-identity.ps1 constructs only10 files and omits requiredNTVDMD;
build/Test-PackageIdentityTool.ps1 expects11 rows from the current13-row
release manifest. No tests were changed or run by this agent. P18 package
startup remains valid evidence for the unchanged positive production path,
not coverage of these stale negative entrypoints.

### 0023 src/common/base_srv/scope.h

SHA256 6af56e244714c33f88a9005562f1b7bb452d49e78c66613da4c3b3313c294622.
Conclusion: unchanged. Whole native-only record includes LUID, DWORD session,
BOOLvalid and33WCHAR identity. Endpoint format consumes those actual types;
the record is not serialized. Guard and C++ linkage match caller usage.

### 0024 src/common/base_srv/scope_internal.h

SHA256 b92d52de809dd07a96f1e1383700b48d1d94c607fe2a5147311ba4eeac131c36.
Conclusion: unchanged. Sole token-scope declaration matches0022. Caller passes
valid storage and native token; NTSRV's peer authorization is not relocated
into this data helper. No XP private structure is redefined.

### 0025 src/common/base_srv/vdm_message.c

SHA256 edca9aaaedc973813ee92efc8bdf3cc0de5b3167388ab08410dc79395523e67f.
Conclusion: unchanged.32-byte layout assertion and sole reader inspect a local
memcpy before publishing output. Require complete size, exact payload extent,
version, operation range, nonzero request, authenticated external generation,
direction and zero request status. base_command adds exact operation/body/
request correlation. This envelope replaces unavailable native CSR transport,
not XP task policy or replay authority. Reuse I033's wrong-generation/truncated
command assertions and P18 RPC gates; no new execution.

### 0026 src/common/base_srv/vdm_message.h

SHA256 3a4985f00df5e60ad926560dc6a2d06775899afa1eb4f34b6fa52539925493d9.
Conclusion: unchanged. Sole signature matches0025; comments correctly separate
generation authentication and operation validation from envelope parsing. Fixed
uint32_t fields are protocol widths, not accidental NT4 native pointer widths.

### 0027 src/common/base_srv/vdm_payload.c

SHA256 e3faae49facc2594de8c05b4126b4d9eaa6569abdc79aa1bde8c60d963076dea.
Conclusion: unchanged. Covered16-byte assertion, encode and validate. Encode
checks Boolean presence, nonnull data and uint32 overflow for all eight spans
before any destination write; query and short-buffer semantics are explicit.
Validate first guarantees128-byte header, then contiguous exact offsets,
bounded data sizes and zero offsets for empty spans; it rejects trailing data.
The offset accumulator stays<=bytes after each step, so bytes-offset cannot
underflow. Logical returned length intentionally differs from data_bytes for
original capacity/PIF-terminator semantics. base_payload validates text and
direction before materializing pointers. I033 lifecycle863-966 tests the real
codec via those consumers; reuse unchanged evidence, no new test execution.

### 0028 src/common/base_srv/vdm_payload.h

SHA256 ae3cc36d4e99e958410b07177b282ab9ebf670454485dc05426499d5b4b95002.
Conclusion: unchanged. Input descriptor carries a borrowed native pointer only
locally; it is not the wire span. Both declarations and disjoint-buffer, query,
no-partial-output and supplementary-validator contracts match0027 and current
base_payload callers. No NT4-only contract remains in this file.

### 0029 src/common/codec/native_launch.c

Covered pack/unpack. It owns the project packet, not XP BASE or STARTUPINFO
layout. Pack bounds application/command/directory at32767 WCHARs, scans the
environment within the remaining1MiB budget, synthesizes the second empty
environment NUL without reading beyond a single empty WCHAR, and allocates
once. At most three32767-WCHAR strings plus the64-byte header fit below1MiB,
so the remaining-budget subtraction cannot underflow. Unpack sums in64bits,
requires exact packet size, validates every string terminator and canonical
environment end before success. Views borrow payload storage.
Consumers: run16-exe/native_request_client.c packs; NTSRV native_commands.c
validates and rejects caller-provided capabilities; ntvwm-exe/execution.c
duplicates validated sender resources and repacks local handles before
common/native_process.c uses them. Numeric slots are not service authority.
The existing ntvwm_execution_lifetime_test.c:157-179 exercises exact1MiB,
over-budget, missing output and overflowing count inputs. No NT4 contract
replacement needed; retain unchanged.

### 0030 src/common/codec/native_launch.h

Covered operation enum,1MiB limit, local start descriptor and both declarations.
The local pointer/HANDLE descriptor is not serialized verbatim. Its packet
type is the shared frontend_protocol declaration; actual definitions/callers
agree on DWORD lengths and borrowed string views. Launch versus parent-resume
comes from the authenticated operation selector, not payload size. Unchanged.

### 0031 src/common/guest-memory/redirector.h

Both declarations match ntvdm-exe/redir/mvdm_redirector_worker_copy.c: segment
and offset are16bit, byte count32bit, caller buffer synchronous. The provider
uses the existing effective-address and guest-memory copy authority. These
are retained compatibility exports, not a new XP redirector ABI. Current
VDMREDIR uses the shared guest-memory interface instead; do not falsely claim
a current direct VDMREDIR call. Production worker units compile/link the
provider; private-exports.def and ntvdm-export-ordinals.csv preserve exports143
and144. redir/README.md explicitly documents this compatibility retention.
No XP contract defect; no removal justified by absent internal callers alone.

### 0032 src/common/native-hook/context.c

Covered both parser callbacks, context_read and context_paths. Stage/payload
mechanisms are A-layer providers; successful staged read restores stage state
before returning. The direct packet path supplies current process machine.
Context paths derive from the actual module directory with bounded output;
the context is cleared before either operation. Consumers are Run16 frontend
scope and nthook entry, with NTVWM/NTVDM using package paths for child setup.
Independent modern bootstrap mechanism; no XP-private layout. Unchanged.

### 0033 src/common/native-hook/context.h

Covered owned fixed path arrays, borrowed local handles and mode/creation flags,
three declarations and C linkage. Matches packet.c/context.c and installer
consumers; this local structure is not the cross-width packet. Unchanged.

### 0034 src/common/native-hook/installer.c

Covered abort_child, launcher_target, helper_apply and install. Installation
borrows a suspended child; file identity prevents hooking the actual launcher
as a descendant target. Helper verifies target machine, selected DLL path,
mode and lossless ANSI loader-path conversion before staging. Per-child event
attachments are duplicated and closed remotely on failure; successful child
owns attachments. Context-only launch and interception are explicit modes,
not executable-name substring guesses. Failed creator rollback preserves
startup LastError, confirms termination or reports the cleanup error, closes
owned handles and clears PROCESS_INFORMATION. Run16/nthook/NTVWM callers
either resume successful children or abort failed unpublished children.
test/integration/nthook_install_test.c has installation, target classification
and rollback consumers. No new run or universal rollback guarantee claimed.
No NT4 ABI migration required; unchanged.

### 0035 src/common/native-hook/installer.h

Four signatures match0034; C linkage and ownership comments distinguish borrowed
suspended child from abort_child's consuming cleanup. No XP native structure
copied or narrower handle carrier introduced. Unchanged.

### 0036 src/common/native-hook/packet.c

Covered path_read and context_parse. Validates exact total/version/mode/machine,
allowed per-launch flags, paired attachment presence, local pointer width,
reserved field, contiguous offsets, alignment, counted terminators and absolute
drive paths. Final context flags/handles are published only after path checks.
Local packet buffers are separately allocated/borrowed by existing A providers.
test/common/native-hook/packet_test.c covers valid flags and13 rejected
mutations; source assertions inspected, not newly executed. Unchanged.

### 0037 src/common/protocol/dos_observation.h

Covered three event values, direct-delivery tag and observation record. Fields
match service.idl DOS_OBSERVATION_FACT in order/width; common/rpc/dos_observation.c
and NTSRV main.c use copied records with compile-time size checks. Worker
observer queues copied facts for a separate thread; they do not execute/finish
requests. Existing identity limitations are not fixed by renumbering this
header. No private XP/NT4 layout or lifecycle authority here; unchanged.

### 0038 src/common/protocol/frontend_instance.h

Covered instance+generation key and payload/VM/incarnation location. Actual
frontend_client and NTSRV registry exchange scalar keys; service lookup also
requires the authenticated owning connection. These are product identifiers,
not guest pointers or XP window handles. Unchanged.

### 0039 src/common/protocol/frontend_lifecycle.h

Covered grace duration, participant/console exit scope, four retirement actions.
Consumers in common RPC, frontend-base and service registry retain separate
request and resource meanings. The5000ms constant is for bootstrap/empty-service/
console-close grace, not a general ordinary-RPC deadline. No NT4 migration.
Unchanged; do not convert these service instructions into a second local owner.

### 0040 src/common/protocol/frontend_protocol.h

Covered completion bit, I/O transition/checkpoint values and native packet.
Packet's four32bit lengths and console mask precede five64bit numeric resource
slots; both codec endpoints share this declaration. NTSRV authenticates and
NTVWM materializes allowed sender resources before use. The native process
STARTUPINFOEX implementation is separate. Unchanged.

### 0041 src/common/protocol/management.h

Covered projection kinds, categories, display states and close action bit.
Actual consumers are NTMON and NTSRV base_service/management; read-only native
task and VM projection categories do not gain close authority merely by being
displayed. This is product management vocabulary, not XP scheduler enums.
Unchanged.

### 0042 src/common/protocol/native_hook.h

Covered version5, allowed creation flags, modes,64KiB bound and exact64byte
header assertion. Counted paths and recipient-local duplicated attachments
match0034/0036. Flags0x800 and0x2000 retain CREATE_SEPARATE_WOW_VDM and
CREATE_FORCEDOS meanings, limited to launcher mode by both writer and reader.
No NT4-only pointer layout; unchanged.

### 0043 src/common/protocol/native_launch_type.h

Covered enum and all three inline helpers. SEC_IMAGE classification produces
only x86/x64 GUI/CUI values; unknown machine/subsystem yields0 and is rejected.
Run16 image_classification/main and service worker_registry/native_commands
use the same valid/text classification. It deliberately does not replace DOS/
Win16 BaseCheckVDM BinaryType. Unchanged.

### 0044 src/common/protocol/rpc_management.acf

Sole async modifier matches operation-zero client declaration. It changes
local generated invocation/completion shape, not remote operation order or
wire ABI. common/rpc/interface_query.c supplies RPC_ASYNC_STATE and drains
before freeing MIDL outputs. Unchanged.

### 0045 src/common/protocol/rpc_management.idl

Read fixed XP raw Git objects: a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
Source/XPSP1/NT/com/rpc/runtime/rtifs/mgmt.idl blob
d9b275a4c81aefdedb1e7eec9dbc5737a2945477 and sibling nbase.idl blob
dcb8756afafd64da59e4ca394e4efcc97631b335.
The retained UUID afa8bd80-7d8a-11c9-bef4-08002b102989/version1, UUID field
widths, interface version fields, Count/conformant pointer array and op0's
handle/inquiry-output/separate-status parameters match XP. Local symbols differ
and only op0 is selected; later management operations are not called. Therefore
the OpenNT provenance comment does not demonstrate a stale NT4 production
contract. common_rpc_classify_interface uses the modern RPC runtime provider,
separate status result and matching stub allocator. Retain unchanged; no source
import or algorithm duplication required for XP semantics.

### 0046 src/common/protocol/service.acf

Covered every ACF entry against IDL: all63 operations represented. Async
declarations match generated-client consumers; GetNextNativeCommand intentionally
remains synchronous. context_handle_noserialize permits same-context completion,
I/O and control calls while blocking receives are active; service locks and
RPC rundown remain owners. It does not introduce a second queue/state machine.
No NT4 interface copied; unchanged.

### 0047 src/common/protocol/service.idl

Covered all63 operations, context and four copied record definitions. Each
operation has a corresponding Server_ provider in ntsrv-exe/main.c. Protocol
major67 agrees with APP_PROTOCOL_VERSION and Client_vdm_service_v67_0 bindings.
Typed process/event/file/pipe attachments remain distinct from scalar receipts.
Check/Get/Update buffers match the already reviewed base-command/payload owners;
native launches use1MiB bounds, explicit operation and typed outputs. Task/trace
views have no command authority; observation and management entrypoints perform
version/peer checks. Worker/embedded frontend operations carry authenticated
connection and generation; context rundown delegates to service disconnect.
The structure definitions for copied observation/trace agree field-by-field
with0037/0048 and have production size assertions. This is an independent modern
standalone transport, not the original XP LPC port to reintroduce. Unchanged.
This review establishes declaration/provider and migration consistency; it
does not relabel every provider implementation as whole-file audited.

### 0048 src/common/protocol/task_trace.h

Covered all fact/relation/source/state flags,256-row cap and trace-node layout.
NTSRV task_observation/management produce the rows; NTSRV main asserts wire size
and copies to WORKER_TRACE_NODE. Fixed widths and WCHAR image match IDL. Nodes
are read-only facts, not Run16 completion authority. Unchanged.

### 0049 src/common/protocol/vdm_protocol.h

Covered Check/Update/Get numeric fragments, startup scalars, operation enum,
32byte envelope and payload-span definition. Reuse I033/base-wire evidence:
original capacities/required lengths remain distinct from actual data bytes;
zero-required-length PIF NUL behavior is preserved. Numeric stream values are
attachment receipts/presence, not native handles. No NT4-only field shape found.
Unchanged; existing original server is the semantic provider.

### 0050 src/common/protocol/version.h

Covered all three constants and actual Connect/management consumers.
APP_PROTOCOL_VERSION67 matches service.idl67.0 and both ends include this one
header. APP_VERSION remains0.0.483,32byte envelope, whereas CURRENT describes
0.0.485. Latest version change is69a6df684 (T483 S7 P1). EXECUTION/working plan
search did not establish a new runtime identity requirement; the header's
comment alone is not evidence of a functional contract defect. P18's unchanged
version-negatives gate passed. Do not change a shared runtime identity during
parallel read-only audit based solely on T numbering. No XP ABI debt found;
source unchanged. Parent should reconcile the prose/product-version discrepancy
separately without claiming a0.0.485 wire identity or rebuilding unnecessarily.

### 0051 src/common/rpc/connection.h

All fields and ownership comment reviewed. The structure is a local borrowed
view of RPC_BINDING_HANDLE, generated VDM_CONNECTION, native HANDLE and DWORD
generation. It is assembled by common/base_srv/base_rpc_client_core.c and used
by the RPC exchange families. It is never serialized as a raw native structure.
The core remains the single owner of disconnect and handle/binding release.
No copied NT4 CSR port layout, second connection registration, or private XP
structure requires migration here.

### 0052 src/common/rpc/dos_observation.c

Covered the sole observe function, local copy and compile-time size assertion.
Compare service.idl:281-286 with protocol/dos_observation.h:12-17: four 64-bit
fields, four 32-bit fields and 260 WCHARs have matching order and shape.
Actual consumer is base_rpc_client_core.c::OpenNtBaseClientObserveDosEvent;
Server_ObserveDosEventAsync authenticates the process/generation/version and
copies the same record before service observation. The stop handle is borrowed;
pre-signalled stop rejects issuance. common_rpc_end_async uses cancellation
followed by actual completion drain before returning, so the stack copy and
version bytes remain valid. This reports observation only, not task completion.
No XP interface adaptation is missing.

### 0053 src/common/rpc/dos_observation.h

Covered guard, two inner dependencies, declaration and synchronous-borrow
comment. Parameters match0052 and its actual consumer, including BOOL gap and
HANDLE stop; no additional owning state or ABI declaration exists.

### 0054 src/common/rpc/frontend_control.c

Covered all seven operations: retire_workerless_frontend, state_changed,
start_frontend, console_restored, startup_result, wait_console_restored and
io_disconnected. Consumers are base_srv/frontend_client.c and
base_rpc_client_core.c. Instance/generation keys are explicit and distinct
from process connection generation; IDL uses hyper plus unsigned long.
Native input capabilities remain borrowed and authenticated by server handlers.
Returned event/process attachments are released on rejected RPC completion;
successful attachments pass to the caller. Retirement's scalar intentionally
remains untouched on failure, matching frontend_control_test.c:174/186.
No registry, second state authority or XP-private window layout is introduced.
The seven actual service declarations and current facade calls match. Existing
frontend_control_test asserts invalid keys, issuer errors, cleanup and handle
balance; these assertions were read, not rerun.

### 0055 src/common/rpc/frontend_control.h

Covered all seven matching declarations, key dependency and ownership contract.
The include before its local guard is independently guarded by frontend_instance.h;
it does not expose an unguarded definition or require a migration change.
This header describes current native service composition, not an NT4 API.

### 0056 src/common/rpc/interface_query.c

Covered the complete classification/cleanup path. Called only when the core
gets RPC_S_UNKNOWN_IF; same binding and remaining caller deadline are used.
The management operation returns void with separate status output, so the code
correctly uses common_rpc_finish_async with NULL result then reads reply.
Unknown UUID/current version remains SERVER_UNAVAILABLE; matching UUID with
different version becomes REVISION_MISMATCH. This does not admit a connection.
Nested vector allocations use MIDL_user_free after completion/cancellation drain,
not RpcMgmtIfIdVectorFree on memory from a separately generated stub allocator.
Existing interface_query_test uses the actual host RPC management provider and
asserts major/minor/absent UUID, access failure, deadline budget, repeated handle
balance and allocation balance. No NT4 private API or obsolete XP signature.

### 0057 src/common/rpc/interface_query.h

Covered sole declaration, native RPC types and diagnostic-only/deadline comment.
It matches0056 and base_rpc_client_core.c::classify_missing_interface. No extra
timeout policy, registration state or private record is declared.

### 0058 src/common/rpc/management.c

Covered app_version and four functions. Snapshot and worker trace call the
current connectionless authenticated IDL operations; local native process handle
is borrowed, outputs are generated MIDL arrays. On failure partial arrays are
freed and no output ownership escapes. NTMON main.c:579/606 frees prior/new
snapshot and trace arrays on refresh/exit. Native creation is called by
nthook-dll/create_process.c::observe_created; its process/binding references
remain alive until call completion and are then closed. Returned node is an
observation ID, not a task completion receipt.

The historical suffix observe_native_creation_bounded does not imply a timeout:
actual wait is INFINITE. This was explicitly changed in0e1f3f501 (T448 S3 P16),
and design/ARCHITECTURE.md:88-95 records the owner-approved removal of blanket
ordinary-control deadlines. Preserve this behavior rather than infer an NT4
defect from naming or reintroduce a timeout. Existing management_test asserts
identity forwarding, empty results, allocation cleanup, and invalid state.
No XP production-contract repair needed.

### 0059 src/common/rpc/management.h

Covered the two-field borrowed view, four declarations and C++ linkage.
Allocation-transfer comments match0058 and NTMON cleanup; no native pointer
record is transmitted as this local context. Counts use generated ULONG shape.

### 0060 src/common/rpc/memory_crt.c

Covered both __RPC_USER MIDL allocator definitions. size_t width and RPC calling
convention match generated stubs. malloc/free are a paired per-image allocator,
selected in common-rpc.lib by tools/build/worker/units.cmake:393/396 and the
native-family client source lists. Results are freed via the same image's
MIDL_user_free. No guest/native address conversion or NT4 structure exists.

### 0061 src/common/rpc/memory_heap.c

Covered both allocator definitions and NULL-free behavior. This intentionally
uses the process heap for the Hook DLL. worker/units.cmake:394/547 passes the
heap object directly to nthook32 before common-rpc.lib; the CRT allocator member
is not needed to satisfy already-defined symbols. P18's unchanged product link
supports this selected ownership, not arbitrary linking of both object files.
Do not merge these by accidentally changing the Hook's allocator family.
No XP-contract change necessary.

### 0062 src/common/rpc/native_command.c

Covered connected and all five public operations. Actual consumers reside in
base_rpc_client_core.c. IDL declares typed system_handle attachments and bounds
copied buffers; GetNext additionally checks capacity before calling and is a
synchronous one-command acquisition by design. Failure closes all partial
attachments and resets output IDs. Submit accepts only launch/parent-resume.
Finish separates transport status from application reply: an application I/O
error may accompany a legitimately consumed exit result. Only failed transport
clears it, and target_completed must be0/1. This is essential to avoiding a
second completion consumption; native_command_test:141-165 asserts both cases.
No XP structure is recreated; it transports modern native request state while
original DOS/WOW task completion remains in its own provider.

### 0063 src/common/rpc/native_command.h

Covered all five prototypes and output-transfer comment against0062 and core.
DWORD buffer capacities/request generations and HANDLE outputs match generated
IDL width/attachment direction. The comment on failed call applies to acquired
attachments; Finish's scalar application-error behavior remains implemented and
tested as above. No migration edit required.

### 0064 src/common/rpc/worker_control.c

Covered two private RPC function-pointer shapes, worker_event/worker_handle,
eight public functions and Take/Wait branch. Their generated async declarations
match the shared binding/context/process/generation signatures. Optional worker
frontend may be NULL; required I/O release event cannot be NULL. Failed calls
close partial attachments. Checkpoint defaults to KEEP and only publishes
validated KEEP/RELEASE, leaving ownership decisions to NTSRV. Take/Wait is an
explicit existing choice, not a new queue or lifecycle. Consumers are core
wrappers, then worker-base and product workers; input capabilities are borrowed.
Existing worker_control_test asserts these invalid-state, partial-handle,
Take/Wait and handle-balance branches; no new execution claimed.

### 0065 src/common/rpc/worker_control.h

Covered all eight matching prototypes and owner description. State and input
handles borrowed, successful output handles owned, and worker wait/retirement
policy excluded: these agree with0064 and actual base_rpc_client_core consumers.
No XP-private type copied, old NT4 length/mask or calling-convention mismatch.

## P22 reconciliation and validation

The coordinator reviewed all three reports and rechecked all1873 input hashes.
Files14-65 are integrated above in frozen order, not treated as new runtime
passes. No production edit occurred. Checkpoints20/30/40/50/60 reuse the P18
33-gate evidence after checking26 published image hashes and every recorded
Full input hash; the unchanged-product no-repeat rule applies.

The two associated package tests were repaired before closing the findings:
verify-package-identity.ps1 now includes required NTVDMD; the manifest test
validates the full current set and each supported10/11/12 subset, and removes
required run16 for the missing-component negative case. The first manifest
attempt failed because the old Skip2 negative could remove optional images;
that failed evidence remains. Only the failed manifest gate was retried.
Both targeted gates now pass. Logs: build/t485-s25/ordered/p22/identity.log,
manifest.log and retry/manifest.log. Product source and published binaries were
unchanged; no rebuild or republication is claimed. CURRENT now distinguishes
task T485 from actual wire application version0.0.483; no new version policy
or runtime version change is inferred from an old comment.

## P23 contract reviews

### 0066 src/compat/base_capture_heap.c

SHA256 97ab8f7b59a780b7e065ad40c05f33cbecc3e63b234b2f21ad879a86ee87363e.
Unchanged. Covered CsrPortHeap plus begin/end. This is an explicit local-heap
provider for the XP CSR allocator, not an attempt to attach CSRSS shared memory.
Product entry paths in Run16,NTCON,NTVWM and mvdm_standalone_worker begin before
capture users; cleanup ends after those users retire. No concurrent lazy heap
creation or borrowed guest pointer is introduced. P8 already tests real x86/x64
capture allocations and heap teardown; native_capture_test.c:74-75 includes
successful end, cleared pointer and repeated end. The API is owner-paired;
this review does not assert that calling begin twice without end is supported.

Project-owned source, mirror delta0/0.

### 0067 src/compat/base_classifier_path.c

SHA256 6594a2c7a588577da170127b5ecf12cab7e8b15fca062bf8a9c037ebaa062bbe.
Unchanged. Covered three suffix descriptors, native relative carrier and wrapper.
Reuse P5/I008: pinned XP nturtl.h:455-458 has the same two selected fields;
modern native RTL's extra directory reference must not be written into that
original caller allocation. The wrapper requests full-path output with NULL
relative output and zeros the original carrier only on success, forcing the
existing vdm.c full-path branch. No second parser or leaked directory reference.
The old provenance comment is not evidence of an unconverted XP ABI.

Project-owned source, mirror delta0/0.

### 0068 src/compat/base_console_handle.c

SHA256 1c72c9c7857e6bcc2bac40616a4dc2b7edb57a8177afb00e5dbe3b71533ba824.
Unchanged. Reuse P2/I002's delivered XP signature/never-set mask fix0x10000003.
The native capability check preserves caller LastError. Additionally reviewed
the complete attachment adopter: validates disjoint three-bit masks, presence
and array counts before publication; sets inheritance on actual returned
handles, copies local stream values only after success, and clears consumed
array slots so launch cleanup cannot close transferred ownership. On failure
the caller retains arrays and releases them. No native HANDLE is inferred from
a wire number. This is the existing finite resource boundary, not an NT4 table.

Project-owned source, mirror delta0/0.

### 0069 src/compat/base_dispatch.c

SHA256 63279ded1ddc041afc8dee753d2fc6c8d6969fda48020799eb21b244d714c1ec.
Unchanged. Reuse P7/I013's actual C1 decode/command-state fixture140 assertions.
Whole file covered: table bind/unbind, activation binding, direct observation,
Get wait ownership and eight-operation dispatch. The immutable provider table
is registered after authenticated connection; unbind closes retained wait and
clears observation/activation. New duplicates of the original ConsoleRecord
event are closed, and original Exit's explicit release transfers its owner.
The C1 decoder uses current XP enum/sizeof rather than literal NT4 ordinals.
Provider callbacks are synchronous; no extra queue/state authority is added.

Project-owned source, mirror delta0/0.

### 0070 src/compat/base_interactive.c

SHA256 c1b49372c422ad8951a3ce75ac43f96d9a7391b37a58a0050bdd54066d5916e6.
Unchanged. Covered initialization, nested TLS bind and original-named predicate.
The missing native USER kernel windowstation-user lookup is replaced by a
trusted local process logon captured only on a visible process windowstation;
SYSTEM_LUID is rejected. Token handle closes with LastError preserved. NTSRV
service_core initializes this once, base_service binds/restores it around the
original operation. No caller-supplied wire LUID creates authority. Existing
original_server_lifecycle.c:1298-1353 verifies absent/wrong/SYSTEM and matching
shared-WOW admission plus undo, included in the previously recorded24-group
run. This host boundary intentionally does not recreate a CSRSS kernel global.

Project-owned source, mirror delta0/0.

### 0071 src/compat/base_process.c

SHA256 5036773516f949766aa547ca3e4b9af16c9f18cd22033f4df44126ccd0c68515.
Unchanged. Reuse I034/I035 and P8 capture validation; no repeat of their raw-XP
comparisons. Whole file additionally accounts for initialize/bind/register/
remove/empty/destroy/retain registry paths and all cleanup exits. Registered
process handles are duplicated, live PID checked, duplicate record/PID rejected,
sequence overflow rejected before publication. Lookup retains the registry lock
and pin until unlock; removal refuses pins, retain checks generation/liveness
and duplicates before unlocking and restoring previous TLS registry.

Actual C1 provider exposes original CSR fields; there is no copied private
CSR_PROCESS definition here. XP process.c:816-861 lock lifetime and987-1060
impersonation count remain the relevant contracts. Native process-token
impersonation replaces unavailable LPC client-thread ownership explicitly.
Message validation keeps original capture offset logic and the separately
bound synchronous server-local message boundary. Existing tests include nested
bindings, registry removal, process exit and actual thread-token nesting.
No claim of a new arbitrary-fault or all-concurrency proof is made.

Project-owned source, mirror delta0/0.

### 0072 src/compat/base_request.c

SHA256 6d8c6d816691fc6d2af6a568109f417a37ea5c4ab536c0bfaf1d722c4b566ac8.
Unchanged. Four access/bind functions and two TLS pointers reviewed. XP still
uses TEB.CsrClientThread (I034/I035 evidence); modern standalone service cannot
borrow host CSRSS's private field. Caller authenticates and binds its own
local thread/message records for synchronous dispatch, then restores previous
bindings. Thread identity and message validation scopes remain distinct. No
allocation, record copy, durable borrowed pointer or second request queue.

Project-owned source, mirror delta0/0.

### 0073 src/compat/base_resource.c

SHA256 ba2249c41cb99e70b2c04313b5908746b0f973c1ab78efec33771bbe6eece80c.
Unchanged. Covered native NtDuplicateObject declaration, TLS binding and two
operations. A bound provider owns resource policy; a missing operation returns
NOT_SUPPORTED rather than silently falling through. Unbound duplication only
allows native current-process-to-current-process operations; cross-process
access requires the authenticated bound provider. NtClose remains native only
when no binding exists. test/compat/base_resource.c has callback parameter/
status preservation, nested binding, independent thread and real local event
duplication assertions; inspected source, no new execution claimed. NTSRV
base_service pairs every normal bind with restoration after original dispatch.

Project-owned source, mirror delta0/0.

### 0074 src/compat/base_resource_scope.c

SHA256 1daacd4e0cdbd16519ba782b3e9d476a12cd9829bd0ee7f6155a1483776ba3db.
Unchanged. Covered initialize, scoped-wait delivery/revoke, stream route,
duplicate and close. Service supplies/pins request and reservation stores under
its dispatch lock; this helper does not discover a worker or authorize peers.
Wait receipt issuance preserves the original shared-Console comparison range.
The exact pseudo-self duplication shape resolves the issuer-retained worker;
stream operations use explicitly selected resident/reservation routes and their
locks. Original local event close remains distinct from receipt revoke.
service_resources_init/release in base_service supplies and releases the actual
worker handle. Existing original-server lifecycle stream/wait tests and P18
RPC paths exercise these owning services; this review adds no claimed tests.

Project-owned source, mirror delta0/0.

### 0075 src/compat/base_stream.c

SHA256 6a33a41bbebb86cb3d424f5bf9b4e3b774e1ba9a5c5175a8923b40f4e06347ff.
Unchanged. Sole duplicate/revoke function accepts only original selected
SAME_ACCESS+OBJ_INHERIT or CLOSE_SOURCE shapes with exact source/target
processes. Receipt generation and stream-family resolution precede delivery;
source carrier is never treated as native HANDLE. Original srvvdm ordered
dup/close loop retains stdout/stderr alias and partial-failure semantics.
Previously run lifecycle754-815 checks wrong generation/target, one-copy alias,
actual pipe data and partial rollback; no second cleanup algorithm is added.

Project-owned source, mirror delta0/0.

### 0076 src/compat/base_vdm_config.c

SHA256 1f3995dd3ecfd34332ef1475fd6625c88af81a0a589fc82fd0514a4cb6f598f4.
Unchanged. Reuse P7/I014 raw-XP selected32MiB reservation and256-byte capacity
evidence. Covered initialization, TLS binding, keyword provider and image-end
helper. Size sum bounded before copies, quotes/newlines rejected, keyword
pairs explicit, short capacity fails before output mutation. Caller-owned
immutable paths preserve isolated runtime selection rather than reverting to
machine-global WOW registry configuration. ImageEnd only returns within the
recognized configured prefix; original vdm.c still constructs arguments.

Project-owned source, mirror delta0/0.

### 0077 src/compat/base_wait.c

SHA256 816b40c4d24d99a402742f9cfa5f965b30a486a11b743c647533f6b933473f73.
Unchanged. Both functions inspected. Only original wait-copy/revoke shapes
are accepted; local_event is recorded before rejecting a target so original
NtClose failure cleanup can still identify its event. Successful native close
clears the binding. Existing lifecycle819-846/993-1002 uses original
BaseSrvCreate/ClosePairWaitHandles and real events to verify noninheritance,
signal visibility, failed delivery cleanup and missing/wrong provider. Preserve
that original owner order, rather than adding speculative automatic rollback.

Project-owned source, mirror delta0/0.

### 0078 src/compat/command_process.c

SHA256 b303e49c9126731a22e2d070799ffdc1b651d73dada42019994af0c3636f921f.
Unchanged. Sole CreateProcess-shaped adapter copies caller arguments into a
synchronous borrowed request; rejects absent startup, derives stream identities
on the bound original COMMAND thread and dispatches one callback. F's actual
ntvdm_command_start_original validates the session owner and selects product
launch; this B function does not implement another native process path.
The mirror cmdexec.c sets/restores standard handles and owns process/thread
wait/close. No guest pointer escapes, no queue or extra request lifecycle.

Project-owned source, mirror delta0/0.

### 0079 src/compat/command_services.c

SHA256 2220264d708179f5d90ad7e1835802457c4fe40a217217f604aed9de6015c63b.
Unchanged. Covered install/current, standard handle indexing/lazy TLS snapshot,
set/startup projection, start bind and invoke. Installation validates all15
services and allows only the same immutable table after first bind. Actual
mvdm_command_binding.c supplies original environment/directory/RTL providers
and checked guest-memory callbacks. Missing composition does not silently
launch a native child. Per-thread standard handles prevent COMMAND's old
SetStdHandle sequence from mutating unrelated host threads. F lifecycle binds
the synchronous start callback before execution and clears it on teardown.
Existing command_launch fixture97-107 asserts untouched startup, invalid slot,
overridden handle and restoration; P18 real native shell-out provides broader
unchanged integration evidence, not newly executed unit evidence.

Project-owned source, mirror delta0/0.

### 0080 src/compat/console_activation.c

SHA256 e216e35712f817e9e21709230482b9fba1aaa40aedd88e40bdef0cd0b2aedeb0.
Unchanged. Reuse S24 P5's five-operation synchronous callback repair and
console-client error-injection evidence. Whole activate/set-active functions
reviewed: endpoint lock serializes transitions; rejected release retains usable
transport, physically closed release disposes local state and unbinds input;
text conversion validates signed height and attempts release on failure.
Mouse reset occurs only after successful handoff, with original guest producers
quiesced. Actual console_client callback owns open/check/close/input actions;
normal cleanup revokes command/context entrypoints before freeing state. No
new NT4 interface mismatch or reason to reintroduce removed event rendezvous.

Project-owned source, mirror delta0/0.

### 0081 src/compat/console_bitmap.c

Reviewed complete bitmap create/destroy, mutex acquisition, RGB/PAL palette preparation, mutation and copy units. This is the heap/shared-mutex provider replacing XP Console server DIB mapping; it is consumed by console_graphics and its frame publisher, not a private NT4 struct passed to a modern server. BITMAPINFOHEADER and CHAR/RGB data retain explicit Windows types. Creation checks header size, planes, BI_RGB, positive bounded width, nonzero/non-LONG_MIN bounded height, 1/8 bpp, palette lengths and overflow in stride/storage. PAL indices are resolved before publication; missing palette returns NOT_READY. Pixel and descriptor snapshots are taken under the same mutex. Abandoned mutex marks storage unusable. The duplicated mutex returned to the consumer has separate ownership from the bitmap object's handle. No new XP-layout or lifetime defect found; existing console-bitmap and graphics-publication fixtures remain applicable.

Final SHA256 b223b379f9ec5bb59d97ec34ba47b3ded3f310bea08d3993c8c62bb38acd66cf. Project-owned source, mirror delta0/0.

### 0082 src/compat/console_compat.c

Reviewed ReadConsoleInputExW, scan decoding, RDP scanless-key conversion, OEM Alt+numpad sequence construction and bounded production PC-input batch reader. Actual production input uses ntvdm_console_read_pc_input in nt_event, with NOWAIT and tagged receipts, rather than the standalone NOREMOVE wrapper. Physical scan codes are retained; missing scans use layout-dependent MapVirtualKeyEx/VkKeyScanEx and original BIOS paste-style OEM fallback. Expansion is bounded and input receipt retained only when a source record maps to one emitted record; no hidden second queue.

The fixed XP `windows/core/ntcon/client/iostubs.c` ReadConsoleInputExW forwards caller length and flags to GetConsoleInput. Our NOREMOVE wrapper returns one available record even if capacity is larger. This alone does not violate an up-to-capacity read contract, and no production caller of that wrapper's NOREMOVE branch was found (definition/header and tests only). Therefore the existing test expecting one record is not labeled a production regression or rewritten to invent a new requirement. Current production batching is distinct and preserved. Existing console_input_batch tests cover count-zero, NOWAIT, scanless key expansion and registration; test inspection is not a claim that they ran here.

Final SHA256 b28f21c52e8eeeb70320fec8066a490095b8d788a0a51f189fead00d5694b6e6. Project-owned source, mirror delta0/0.

### 0083 src/compat/console_graphics.c

Reviewed create/activate/close, dirty/capture lifecycle, update nesting, invalidation, palette ownership, pointer-overlay restore, publisher attach and retirement. The bitmap is owned behind a stable event identity; snapshots are immutable and publisher retirement occurs outside the graphics SRW lock to permit final capture. Partial/no-body captures and palette-not-ready are explicitly deferred. Native non-graphics handles remain native handles, not graphics identities.

Confirmed defect: with a graphics context installed, MvdmCloseConsoleHandle delegated non-graphics handles to CloseHandle, then replaced a native failure error with its local ERROR_SUCCESS. NULL therefore produced FALSE with last-error zero. Fixed only the native fallback branch to capture GetLastError immediately on failure, before releasing the lock. No new provider or lifetime state. Existing console_graphics_publication_test now checks NULL returns ERROR_INVALID_HANDLE and an ordinary event closes successfully while the context exists. Parent reports targeted test passed. Build target: `tools/build-fixtures.cmd x86 console-graphics-publication`; existing runner: `test/integration/observation/verify-console-graphics-publication.ps1` (Architecture parameter). Parent owns final package validation.

Final SHA256 3d2a2ce694fc78beff34fca05c027d953a2e90f6ed675e0ce398c0b05272364a. Project-owned source, mirror delta0/0.

### 0084 src/compat/console_grid.c

Reviewed snapshot/resize/restoration and bounded native read/write helpers. This keeps XP fixed-cell row semantics over modern Console/ConPTY paragraph reflow. It reads current cells, requests native resize, checks actual resulting dimensions and transfers the relevant row grid; cursor-containing rows, attributes and cursor clamp remain explicit. Transfers reject partial rectangles; allocations are released with failure error preserved. No new XP contract mismatch found. Native provider remains SetConsoleScreenBufferSize and Read/WriteConsoleOutputW; this does not emulate a second screen-buffer authority.

Final SHA256 22bfe031ab93824aa0bf0a4f16a42571fa7bd853d4daa098860ea98efdef9dc4. Project-owned source, mirror delta0/0.

### 0085 src/compat/console_legacy.c

Reviewed text invalidation, graphics palette routing, legacy unsupported services, RegisterConsoleVDM, tagged input prepend and VDMConsoleOperation. RegisterConsoleVDM preserves the already-repaired XP fourth/fifth parameters HANDLE error_event and DWORD reserved; do not repeat that repair. The software video buffer is a host-owned view with explicit registration lifetime; this is not a claim to provide XP kernel fullscreen hardware-state mapping. Unsupported private menus/shortcut-state APIs fail explicitly. Input prepend preserves ordering and receipt semantics; VDMConsoleOperation maps only supported queries to the real frontend/public host provider. Existing P1 registration/ABI evidence and console-input-batch validation can be reused for unchanged source; no additional defect found.

Final SHA256 60b24621b82d6143ce31531314593009190a619ba28a5c74cf0ab7ce2ecc0cf7. Project-owned source, mirror delta0/0.

### 0086 src/compat/console_services.c

Reviewed all 873 lines: endpoint resolution, fault-dialog modal transaction, CP/title/layout, pointer/clip/window queries, CONIN/CONOUT ownership, bounded typed input, native Console wrappers, tiled cell transfer, tagged prepend, video send/publication and cursor visibility. Actual providers are the bound endpoint or public native Console APIs; packet layout is the project's bounded modern transport, not a copied XP CSR message. Endpoint input/output identity is checked by provider/object identity and capability. Borrowed endpoint handles are not closed as owned copies. Whole-cell requests are clipped once before tiling; reply bounds/byte counts are checked before buffer copies, preventing invented offscreen cells. Fully offscreen semantics come from the native provider. Configuration/retirement waits for existing publication before subsequent frames; frame snapshots are copied, not borrowed across asynchronous work. Modal fault choice controls resume/abort rather than unconditional success. No new contract repair identified. Existing console transport/cells and fault-dialog evidence remains relevant; no Full rerun requested merely for reading this file.

Final SHA256 3a61f3f153eed086a3c48d579834ee6f421d751c07a96ef2663b19c3a2fd9c84. Project-owned source, mirror delta0/0.

### 0087 src/compat/console_text.c

Reviewed palette/configuration refresh and text-frame producer. Original video callbacks supply rows, font and cursor metadata; host text cells are sampled with explicit four-byte registered stride, then emitted in the declared frame layout. Bounds are 160 columns/96 rows; all payload allocations are released. Initial NOT_READY palette/configuration is distinct from failed rendering. No route choice is changed by mere font/configuration publication. Current XP producer boundary remains explicit and no old private ABI is passed to the frontend. Existing console-text-producer coverage applies.

Final SHA256 3d96879c50b97939bcc24b2bb99dfcb95e6edd9037de27e947ebc74e61d0745f. Project-owned source, mirror delta0/0.

### 0088 src/compat/console_transport.c

Reviewed endpoint init/dispose, fail latch, exact transfer, request/reply validation, input receipt decode and multipart frame transaction. Pipe/peer/cancel handles are borrowed; overlapped event and reply storage are owned. Version, generation, sequence, result/error consistency, reserved fields, allowed payload shape and byte bounds are checked. Header/body transfer remains one serialized protocol transaction. Begin/data/final frame acknowledgements do not mark a partial frame complete. No XP wire contract is falsely reused: native Console services live in the endpoint provider. No production defect identified.

Final SHA256 f086207f0567e1ee519283d5ce58aebec587a46c8427549aaab2f423a8e16a49. Project-owned source, mirror delta0/0.

### 0089 src/compat/console_video_buffer.c

Reviewed begin/stage/validate/commit/abort/retire for DIB, text and text configuration. Pixel buffers have one pending and one published owner; stale serial/offset/length aborts incomplete staging. New allocation precedes replacement of old pending state. Format, stride/size, palette and text metadata are checked before commit; complete-only swap preserves existing published pixels on failure. This transaction serves cross-process frame delivery, not an unnecessary same-thread callback queue. No new XP-layout or ownership defect found. Existing console-video fixture applies.

Final SHA256 4166abe7144311d5a64f764b3cc2769daedb08f3c5d7230d5eb2774fc59c1724. Project-owned source, mirror delta0/0.

### 0090 src/compat/dbg_registers.c

Reviewed suspended CPU debug-context register/exchange/retire, six-DWORD broadcast, descriptor preflight and bounded debug-register read. Actual provider is `ntvdm-exe/softpc/mvdm_dpmi_binding.c`: c_getCPL, selector_outside_GDT_LDT, ccpu_read_descriptor_fields and xtrn2phy are registered directly; memory copy goes through the existing CCPU guest-memory provider. Registration captures bootstrap CPU state; exchange validates both tasks before mutation; retirement frees only its own saved record. The original DPMI six-DWORD DR0–3/6/7 shape is preserved.

Confirmed defect: data paging preflight used `privilege()!=3 ? MVDM_CPU_ACCESS_USER : 0`, reversing supervisor/user checks. The provider does not translate this flag: `c_tlb.h` defines PG_U=0x2/PG_S=0, and xtrn2phy documents access bit1 as U/S. Fixed XP object `a2f6d7c93aa4f11efc51147566d5961c59a8ef89:Source/XPSP1/NT/base/mvdm/softpc.new/base/ccpu386/c_page.c` lines172–175,203–206,240–243 each use CPL==3 for PG_U. Descriptor table access remains supervisory, as before. Changed only `!=` to `==`.

The existing debug_register_binding_test formerly ignored the access byte in its translation stub. It now models a supervisor-only data page and verifies CPL0 succeeds, CPL3 is rejected before copy, and CPL3 succeeds for user-accessible data. Existing overflow, descriptor, failed mapping, task and broadcast tests are retained. Worker target `dpmi-debug-tests` includes debug-register-binding-test.exe; existing runner `test/integration/observation/verify-ccpu-debug-context.ps1 -WorkerBuild <worker output directory>` runs it and ccpu-halt-reset-test.exe. Parent must record execution against final source; this report does not claim new regression passed.

Final SHA256 afeeef81296bb389b20c20d6ab90f27e588d8c042411d1eb0f262e8e94392f03. Project-owned source, mirror delta0/0.

### 0091 src/compat/dem_restart_hint.c

Reviewed complete capture/find units and actual demsrch.c consumers at restart capture and retry. Hint stores counted filename bytes plus FileIndex, rejects missing/odd/oversized filenames, and supplies a synchronous NtQueryDirectoryFile scan using the existing modern NT I/O facade. Comparison uses case-insensitive RtlCompareUnicodeString; returned entry pointer remains borrowed from the caller's buffer, with no retained asynchronous IO_STATUS_BLOCK. Current XP union/pointer-width IO_STATUS_BLOCK contract is already supplied by the repaired facade. No fresh NT4 structure mismatch found. Existing ntioapi_facade_test covers invalid handle, hint capture and output reset.

Final SHA256 215eb2a4bd8977741a0f86440f452e2307798a0d35617a9172ab587a280079f9. Project-owned source, mirror delta0/0.

### 0092 src/compat/dpmi_services.c

Reviewed complete one-time provider install and accessor. All four operations are required; same immutable table may be reinstalled, a different table fails ALREADY_INITIALIZED, and unbound access fails fast instead of silently skipping work. Actual provider mvdm_dpmi_binding supplies debug context read/write and WOW page-domain leave/reenter; original DPMI calls retain ownership. This is synchronous provider dispatch, no duplicate task state. No repair necessary.

Final SHA256 ff200b7a2256a6334ce46e9447429c474d1d1ab6074566f3f23293f34a5f5abe. Project-owned source, mirror delta0/0.

### 0093 src/compat/guest_environment.c

Reviewed counted MULTISZ copy, SYSTEMROOT replacement and initial WOW projection. Supplied environment must terminate within bounds with no hidden trailing records; old SYSTEMROOT names are matched case-insensitively and replaced once. Arithmetic and DOS-size limit are checked. Package short path supplies the root used by original guest concatenation; trailing separators are normalized without inventing host Windows directory semantics. Projection changes heap allocator ownership to the original caller's malloc/free contract only after successful allocation/copy, preserving the old environment on failure. Existing guest-environment-test covers this modern-host integration; no additional XP ABI repair found.

Final SHA256 850560bdd6093811c804723b88f1f4ed9c5174ed0d3d7ba7c26ce0d32381328f. Project-owned source, mirror delta0/0.

### 0094 src/compat/guest_location.c

Reviewed the entire pure 16:16 location constructor. It records segment/offset and explicit validity, does not translate using ambient CPU state, and rejects NULL destination. Actual address translation stays in the C provider acquiring the lease; no physical address is promoted to permanent identity. No change needed.

Final SHA256 cc26e195d3e25e128db407e6baad7d0d4bb943ddf71b80912ace80dfbe5808d7. Project-owned source, mirror delta0/0.

### 0095 src/compat/guest_memory_lease.c

Reviewed context begin/end, prepare/publish/validate/discard and shared-copy lifetime locking. CPU-thread slot operations are a documented synchronous pair, distinct from the shared copy lifetime lock. Epoch increments skip zero; pointer membership is checked before dereferencing a supplied lease; access/overflow/slot limits are checked before allocation. CCPU `ccpusas4.c` acquisition discards the unpublished allocation if initial copy fails, publishes only after success, validates on release and discards after copyback. Context retirement frees owned buffers under the exclusive lifetime lock while copies borrow it shared. This is necessary host/guest memory lifetime control, not XP kernel page-state replication. No additional defect found. Existing guest-memory fixture remains applicable.

Final SHA256 0fa8fb0649198677feda3fca0a156158f4fd28fff7cec9b26f41dfaf660d4eb5. Project-owned source, mirror delta0/0.

### 0096 src/compat/host_context.c

SHA256 c2b4e5292c5908a956b4bada786424827de12a8c435d377c75d07d7cdfa015de.
Covered all context validity/current/bind functions, owner/thread counting and hook registration, bind rollback and reverse unbind, finish recursion protection, escape arm/disarm/terminate, cleanup registration/release/disposal, text allocation/snapshot/description/clear.
Consumers: `src/ntvdm-exe/session/session.c` owns the context and cleanup; `softpc/mvdm_vm_executor.c` reads current binding. Context, hook lists and native text buffers are project-owned host state, not copied XP records. Thread binding increments ownership before hooks; partial binding reverses completed hooks; failed unbinding retains the ownership count rather than freeing a live owner's state. Session disposal requires workers gone, then releases resources and text. Escape buffer is thread-local and verifies the same current owner before longjmp. Text buffer lengths are bounded to UINT32 after 64-bit sizing and are not guest pointers. Conclusion: no NT4 production-contract debt found; retain. Existing host/session lifecycle tests are the relevant coverage; no new test run.

Final SHA256 c2b4e5292c5908a956b4bada786424827de12a8c435d377c75d07d7cdfa015de. Project-owned source, mirror delta0/0.

### 0097 src/compat/input_readiness.c

SHA256 9acc18aeb33dfed5849f06193f5196128ff890f82ffbfdf937eae13bdde0d5e4.
Whole unit: `compat_input_readiness_ack`. Consumers `console_services.c:354` and `worker-base/input_watch.c:116`. Actual event/lock owner is worker input_watch, which creates manual-reset wake and auto-reset rearm, owns source duplication, and joins its thread before destroying readiness. Ack takes the same lock as fail_watch/bind, preserves a latched failure and only clears wake/rearms on success. It is modern host synchronization, not an XP private structure facade. Conclusion unchanged; existing console/input-watch tests apply.

Final SHA256 9acc18aeb33dfed5849f06193f5196128ff890f82ffbfdf937eae13bdde0d5e4. Project-owned source, mirror delta0/0.

### 0098 src/compat/invalid_virtual_instance.c

SHA256 3fc7c8887c4a4fd3740ec349669d5af6b68f8a2b4c72c19d675a65a357273100.
Whole unit: `mvdm_softpc_invalid_virtual_instance`. Real caller `src/mvdm-host/softpc.new/base/bios/virtual.c:826` reports an invalid guest instance. It publishes a host EXCEPTION_RECORD with ULONG id widened into ULONG_PTR ExceptionInformation, calls RaiseFailFastException and has abort as a noreturn fallback. No pointer/handle transport and no NT4 structure replica. Conclusion unchanged; no new test required for XP migration.

Final SHA256 3fc7c8887c4a4fd3740ec349669d5af6b68f8a2b4c72c19d675a65a357273100. Project-owned source, mirror delta0/0.

### 0099 src/compat/mvdm_ccpu_activity_check.c

SHA256 6263bbffefe2102bba0e8ffa919fd12db4d674bf832e7fd26dc5c4945905eeec.
Whole unit: empty `ActivityCheckAfterTimeSlice`. Pinned XP Git grep across `Source/XPSP1/NT/base/mvdm` finds declarations/vector members in cpu4gen.h and calls in nt_eoi.c:118 and nt_unix.c:144/225/290, no implementation. Actual callers already perform their waits/delay handling before this notification. Reused ownership evidence `m0-t417-s1-private-component-ownership-freeze.md`, `m0-t417-s2-softpc-patch-boundary-recovery.md`, `m0-t440-s8-win31-xms-attribution.md`. Conclusion: the XP import did not introduce an omitted implementation to restore; do not invent scheduling policy in this missing-provider seam. Unchanged.

Final SHA256 6263bbffefe2102bba0e8ffa919fd12db4d674bf832e7fd26dc5c4945905eeec. Project-owned source, mirror delta0/0.

### 0100 src/compat/mvdm_ccpu_vector_defaults.c

SHA256 615074326e83e5a6cd7902e2a784e97dd3d697ac08ca98cff5b88b4b673f3215.
Covered EDL_fast_bop, c_VirtualiseInstruction and c_sas_touch and IU scalar definitions. Fixed XP Git grep finds EDL call in c_main.c:3344 and external/vector slots for the other two in sascdef.c:77/79/137/139, not function bodies. Scalar unsigned long/unsigned int remain 32-bit with MSVC for both host widths; touch returns a native pointer. Existing missing-provider fail-stop behavior remains explicit, rather than pretending an unsupported virtualization succeeds. Reuse `m0-t478-s6-sas-vector.md` and original source ownership evidence. No newly recoverable XP implementation; unchanged.

Final SHA256 615074326e83e5a6cd7902e2a784e97dd3d697ac08ca98cff5b88b4b673f3215. Project-owned source, mirror delta0/0.

### 0101 src/compat/mvdm_command_guest_state.c

SHA256 ebbdc83202ecde780a77a5ddc3611dda403e52f9024ba35679d344b6e160f9db.
Covered registration allocation/cleanup, clear, DOSWOW registration and directory instance lookup. Owner and memory epochs plus numeric segment/offset are saved under SRWLOCK; no persistent guest pointer. Actual service installed by `ntvdm-exe/command/source/mvdm_command_binding.c` is `dem_command_directory_instance`, so the C implementation remains authoritative for guest DOSWOW layout. Access snapshots location and epochs, rejects stale state, then acquires through the existing memory boundary. Conclusion: no duplicated old DOSWOW schema/width debt; unchanged. Existing t394_s4_command_scalar_state_fixture and command_capture tests cover this boundary.

Final SHA256 ebbdc83202ecde780a77a5ddc3611dda403e52f9024ba35679d344b6e160f9db. Project-owned source, mirror delta0/0.

### 0102 src/compat/mvdm_command_launch.c

SHA256 ddc7df5544d4115636bd6b65caf50b2622d163832d2dfcf5b632c2ff40516384.
Covered ANSI conversion, prepare_text and prepare_guest. OEM/Unicode counted strings use 16-bit lengths and native Buffer pointers; host conversion is RtlOemStringToUnicodeString then ANSI conversion with matching free. Original XP `cmdenv.c::cmdXformEnvironment` is the installed transform provider (binding file's static service table); this preserves original host COMSPEC, directory and environment semantics rather than recreating them. Guest standard handles remain ULONG-width serialized values, with UINT32_MAX default resolution before native duplication. Environment input and transformed output are checked for exact double-NUL termination within allocated length; all temporary buffers freed on both paths. Conclusion unchanged. Existing command_guest_launch.c is targeted verification.

Final SHA256 ddc7df5544d4115636bd6b65caf50b2622d163832d2dfcf5b632c2ff40516384. Project-owned source, mirror delta0/0.

### 0103 src/compat/mvdm_command_launch_request.c

SHA256 6854b5cc4246abe9ee4bc29dfac3203d3c041b8a0e72479c97c5467706c1d816.
Covered prepare and destroy and complete failure path. Internal host request owns copies of command/environment/absolute directory and three separately duplicated native stream handles. Stream directions are checked through current console_handle_kind; inheritance remains disabled at capture. Any later duplication failure destroys all earlier resources. Request publication happens only after preparation; executor/start product policy stays outside this file. No guest-layout or XP-private-request ABI copied. Conclusion unchanged; current command launch failure/standard-stream tests apply.

Final SHA256 6854b5cc4246abe9ee4bc29dfac3203d3c041b8a0e72479c97c5467706c1d816. Project-owned source, mirror delta0/0.

### 0104 src/compat/mvdm_command_native_child.c

SHA256 a19a1ce02d29e0b0e70e472936d648d00c3ea9612d7fe6df574a99b4842a3127.
Covered COMSPEC construction, owner state ensure/current/teardown, bytewise guest command/environment and standard-stream capture, capture_locations, host/guest capture entries, getters, replace/select service, finish/abort and independent capture create/read/destroy. Guest fields are explicit WORD segments/offsets and ULONG handles, read from numeric locations using leases; 0xFFFF offset and bounded command/environment checks stop wraparound. CR-to-NUL command mutation is committed through the guest lease; data ownership moves to host copies. Only fully acquired captures become active. Failure clears captured data; finish/destruction secure-zero owned storage. Independent capture views borrow until destroy; owner-bound views additionally require matching epoch. Conclusion unchanged; command_capture.c and command_guest_launch.c are relevant tests, not rerun here.

Final SHA256 a19a1ce02d29e0b0e70e472936d648d00c3ea9612d7fe6df574a99b4842a3127. Project-owned source, mirror delta0/0.

### 0105 src/compat/mvdm_cpu_access.c

SHA256 bfe8f3001c186f4f2932de3c4eac3dea5f26bf0611498965c7461146f921ecf6.
Covered complete provider validation, immutable interlocked install and fail-fast current accessor. Actual provider is static `cpu` in `ntvdm-exe/softpc/mvdm_dpmi_binding.c`, installed before use; it binds original CPU algorithms rather than reproducing their private structures in B. Repeated same-pointer install allowed, different/incomplete table rejected. Native callbacks do not expose host pointers as guest integers. Conclusion unchanged. `test/mvdm-host/debug_register_binding_test.c` includes NULL/incomplete/other/repeated binding cases; no execution claimed.

Final SHA256 bfe8f3001c186f4f2932de3c4eac3dea5f26bf0611498965c7461146f921ecf6. Project-owned source, mirror delta0/0.

### 0106 src/compat/mvdm_firmware.c

SHA256 26b1b3114e0bc2ffba861ecc706c9eb6c7f97ca719d57b7df4c88fdcefe83c19.
Whole embedded-ROM loader: recognized bios1/bios4/v7vga names map to module RCDATA, size checked against caller capacity, then copied; unsupported/missing/oversized return zero. Resource pointers remain owned by the live module, not guest addresses, and need no heap release. The file neither rewrites original firmware nor adds disk fallbacks. Actual firmware artifact provenance belongs to existing build/resource census; no evidence here of an NT4 schema or ABI. Conclusion unchanged.

Final SHA256 26b1b3114e0bc2ffba861ecc706c9eb6c7f97ca719d57b7df4c88fdcefe83c19. Project-owned source, mirror delta0/0.

### 0107 src/compat/mvdm_keyboard_history.c

SHA256 ebae69f60495cadfd08fbdec0e87bee08289dc7d8ee5ff30d663ff88587f8e2a.
Covered receipt issue/ring retention, staged batch consume, begin/end dispatch, selection/age/receipt, live-window reporting, pending device-prefix traversal and clearing. Project receipt tags are independent of original guest keyboard bytes; fixed ring capacity and issued bounds avoid interpreting stale receipts as current, and selected pending count validates device indexes and held counts. Existing event/device serialization owns this worker-local state; no extra XP input queue is synthesized. Consumers and fixtures keyboard_origin_test, keyboard_origin_device/return and console_input_batch exercise the provenance path. Conclusion unchanged; not claiming new runtime execution.

Final SHA256 ebae69f60495cadfd08fbdec0e87bee08289dc7d8ee5ff30d663ff88587f8e2a. Project-owned source, mirror delta0/0.

### 0108 src/compat/mvdm_keyboard_reset.c

SHA256 4dad5d294fa11269204663e3256b6751298efd98fdd1530762690e9ff9320092.
Whole reset helper: when pending, cancel delayed IRQ1 via existing delay service's cancellation value and cancel master IRQ1 through existing interrupt provider. It does not clear unrelated device responses or route a bit mask as an IRQ index. Existing C services retain actual ICA/delay ownership. This is the narrow host input-reset boundary, not an alternate keyboard engine. Conclusion unchanged; existing keyboard/reset coverage applies.

Final SHA256 4dad5d294fa11269204663e3256b6751298efd98fdd1530762690e9ff9320092. Project-owned source, mirror delta0/0.

### 0109 src/compat/mvdm_monitor_printer.c

Before SHA256 b1f2f50943de5e8e71521e075f2bade1538c6bd6191c171f58a70cfac805af8f.
After SHA256 4a2f78feac7c8f717cbd54dffa5ac5f9756279fb22cf955129dfeab7183426ef.
Covered all three Monitor printer functions. Fixed XP source `Source/XPSP1/NT/base/mvdm/v86/monitor/i386/monitor.c:1530–1660` initializes all three modes to SIMULATE on first registration (1558–1564); current adapter instead retained NT4 conditional initialization, preserving pre-set modes. Actual nt_lpt.c is compiled with profile_16 /DMONITOR (`source-groups.cmake:274`), and its setup entry calls this provider. This is not dismissed as dead code. The C `dpmiint.c` provider exposes original VDM_PRINTER_INFO arrays and original numeric constants through a bounded view. Source search found no production early VDD-mode assignment requiring the NT4 ordering; the old test alone pre-set VDD before initialization.

Fix: restore XP three-port initialization at the same stage (after clearing handles, before counts/pointers). Keep later VDD ownership rejection in MonitorEnablePrinterDirectAccess unchanged. Change the existing fixture to assert all initial modes become SIMULATE, then claim VDD and verify direct-access rejection. Existing close-handle match, original buffered-byte layout and counts unchanged. No new callback/queue/state. Parent informed before edit and approved the specific update.

Modern boundary retained: XP's NtVdmControl(VdmPrinterInitialize,NULL) cannot be restored as a successful initialization prerequisite: `compat/vdm_control.c` explicitly returns STATUS_NOT_IMPLEMENTED because the host lacks that kernel service. Existing B view + C original VDM_TIB storage provides the reached host state. This is separate from the now-restored initialization semantics.

Verification required: rebuild existing `ccpu-monitor-boundary-test.exe`, run directly or `test/integration/observation/verify-ccpu-monitor-boundary.ps1 -WorkerBuild <current-worker-build>`. The updated monitor_state_probe covers first/duplicate initialization, original pointers, mode ownership, buffered byte, close identity and thread binding. No tests executed by this agent. No mirror delta.

Final SHA256 4a2f78feac7c8f717cbd54dffa5ac5f9756279fb22cf955129dfeab7183426ef. Project-owned source, mirror delta0/0.

### 0110 src/compat/mvdm_redirector_async.c

SHA256 34b1696c2c31e1621f14bd54b02a953e85e82b725d43b8f25d65f52ab92a15cd.
Covered prepare, complete and release. Request's guest far pointers/WORD length are parsed explicitly from the existing 18/24-byte request layouts; host staging and owner+epoch remain private. Input guest data is copied under lease before async I/O; completion rejects wrong owner/stale epoch and read overrun, copies payload before publishing status/count. Actual `vdmredir/vrnmpipe.c` completion calls helper at2108; failure/no ANR dequeues, closes event, releases private state, then frees request (2128–2147). Other cancel/release branches likewise use the same private-state release. No host OVERLAPPED or native pointer is written as a guest far pointer. Conclusion unchanged. Existing redirector_async_contract_fixture/publication tests are the targeted evidence; no new execution.

Final SHA256 34b1696c2c31e1621f14bd54b02a953e85e82b725d43b8f25d65f52ab92a15cd. Project-owned source, mirror delta0/0.

### 0111 src/compat/mvdm_redirector_guest_copy.c

Reviewed all seven functions. transfer_guest resolves the numeric address
once, rejects range overflow and borrows/releases at most 4096 bytes per
iteration. The ANSI and read wrappers share that loop. A later lease failure
can leave the already committed prefix, as asserted by the existing
redirector_oem_capacity_test. The wide wrapper sizes the complete OEM result
including its terminator before writing, reports NERR_BufTooSmall before
acquiring a lease, and frees the temporary host buffer on every exit.
read_u16 and cd_name_target decode the three original far-pointer slots
without retaining a borrowed guest pointer or publishing a failed read.

Pinned XP vrnetapi.c:512-515 passes a native-mapped ES:DI pointer to an
OEM converter. In current production VrGetUserName passes ES:DI and getCX()
to the bounded equivalent in this file. The other vrnetapi callers use the
ANSI copy and the three far pointers. The original permanently mapped
pointer is unavailable at this host boundary. The existing OEM fixture
covers byte sizing, including DBCS, and partial commit. Reviewed its source
without rerunning it. Keep XP production contract unchanged.
Project-owned source, zero mirror delta. Await preceding file dispositions
before entering in the ordered ledger.

Final SHA256 a68b7735a07b6f7d899aef8f3731bbc788c5970962f5cac9c9cad9ed9bbe7b1a. Project-owned source, mirror delta0/0.

## P24 contract reviews

### 0112 src/compat/mvdm_shadow_registry.c

Final disposition: repaired in P24. Emit UTF-16 data for native enumeration while preserving the existing ANSI registry view. Correct counted names, path termination and persisted newline sizing.

Pre-repair audit evidence follows.

Conclusion: four distinct proven boundary defects; repair required, not approved
retention. Existing S24 P6 clone/rollback and P12 token validation evidence remains
applicable, but does not cover these native registry output cases.

1. Native string encoding: snapshot_host_values calls RegEnumValueA and stores
   ANSI name/data. native_host_value converts the name but copies data unchanged
   (560-585). Actual CpuEnvInit in mvdm-host/softpc.new/obj.vdm/ntvdm.c uses this
   NtEnumerateValueKey binding; AddToCpuEnvList lines175-189 interprets both name
   and data as counted UTF-16 before RtlUnicodeStringToAnsiString. Thus ASCII
   "value" is published as 6 bytes instead of UTF-16. The file-backed native
   enumeration already converts its REG_SZ values; host snapshots diverge.
   Minimal repair: convert string types at the native serialization boundary,
   keeping ANSI snapshots unchanged for Reg*A consumers; preserve binary/DWORD
   bytes. Use bounded data_size, not an unbounded -1 read. Count required UTF-16
   bytes before any output writes, reject short buffers without mutation.
2. Path terminator: section_from_nt_name passes capacity-19 bytes to conversion,
   then writes section[19+converted]. A counted suffix filling that entire range
   writes one byte past section. Reserve the final byte in the same call; reject
   odd UTF-16 byte lengths and retain counted-name processing. No new path API.
3. Counted value-name copy: native_host_value computes NameLength without NUL
   and aligns DataOffset, but converts with -1 and name_chars+1. For an even-name
   character count and zero-byte binary data the extra WCHAR exceeds the exact
   required buffer. Copy exactly the counted name length, not its terminator.
   This is separate from string data encoding and applies to binary values too.
4. Persisted separator allocation: shadow_build_persisted lines1213-1214 adds
   only one byte to total when the original base has no terminal LF; line1229
   appends two bytes CRLF. The final NUL is consequently one byte beyond the
   allocation (and the 65535-byte size guard is understated). Minimal repair is
   total+=2u for that exact existing branch. Test existing baseline without final
   newline, persistence/reopen, and serialized length limit. Current fixture
   baseline ends CRLF so its existing persistence success does not cover this.

Test scope: extend existing test/mvdm-host/t461_registry_overlay_fixture.c,
which includes the real provider and already checks native FullInformation
class1 offsets/short buffers (130-144). Add synthetic snapshotted host values via
the provider's existing static structs (no HKLM mutations): REG_SZ, EXPAND_SZ,
MULTI_SZ, empty string, binary/DWORD, exact/short/canary buffers, odd/even/empty
names; verify string byte lengths and UTF-16 data. Test counted NT path whose
converted suffix fills capacity-19, valid capacity-20, no source NUL and odd
byte length. Reuse existing overlay clone/persistence and embedding tests.
Actual product reproduction of a configured CpuEnv value is not yet executed;
the provider/consumer ABI mismatch is directly proven by their source contracts.

Reviewed preimage SHA256 09beda47c35c0e11eb5db8c31f9244e54c13e71f005691735a18076424c314a5. Current SHA256 3e8465a5c05b8b3ec8fa501c49cc4dfd7bb030dab03d467ef4ae6851a6d5d509.

### 0113 src/compat/mvdm_softpc_ccpu_wait.c

Unchanged. Covered auto-reset event create/idempotence, signal, wait and close.
Production mvdm_standalone_worker begins before original CPU/TimerInit and closes
after original host cleanup; c_main.c HLT waits and interrupt producers signal
the same event. No guest flag or NT4 host event ABI is copied. Evidence reuse:
test/mvdm-host/ccpu_halt_reset_test.c and ccpu_monitor_boundary_fixture.c; no new
run. Event end requires joined producers as already enforced by the caller,
not a separately thread-safe handle replacement API.

Reviewed preimage SHA256 9079644f878eb604cd61b3fab9b8d936a840a921768573faa120a4a95b59c5b0. Current SHA256 9079644f878eb604cd61b3fab9b8d936a840a921768573faa120a4a95b59c5b0.

### 0114 src/compat/mvdm_softpc_descriptor_fields.c

Unchanged. Covered sole retrieve_descr_fields: byte access, ULONG base/limit,
ULONG linear descriptor address. XP BIOS tape_io.c:95,272,275 now declares and
allocates sys_addr limit outputs. Actual mvdm_cpu_access descriptor_fields calls
C read_descriptor_linear, preserves full32-bit decoded limit and fault behavior;
does not recreate CPU30 state. debug_register_binding_test.c:245 checks narrow
access/full base/limit. Its separate current parent modifications are preserved.

Reviewed preimage SHA256 0ecf9384394a6e4d7ac70ca0ea4fa546e7bdfd0e10fe728e67bfa1429258d401. Current SHA256 0ecf9384394a6e4d7ac70ca0ea4fa546e7bdfd0e10fe728e67bfa1429258d401.

### 0115 src/compat/mvdm_softpc_effective_address.c

Unchanged. Covered protected descriptor lookup, address calculation, real/v86
selection and two historical aliases. selector_outside and descriptor_fields
are actual CCPU providers. Result is numeric guest-linear, never native pointer.
This translation does not claim access-size checking: SAS/consuming operation
owns bounds; adding segment-access emulation here would change original SIM32
semantics. No private NT4 selector-cache/descriptor structure leaks across ABI.
Reuse selected CPU access and descriptor fixtures rather than new decoder tests.

Reviewed preimage SHA256 5fc455e927cbdc21f6126b0961a49e63dcd8bc93bf9770677b4255acc228c65a. Current SHA256 5fc455e927cbdc21f6126b0961a49e63dcd8bc93bf9770677b4255acc228c65a.

### 0116 src/compat/mvdm_softpc_event_thread.c

Unchanged. Covered worker control callback, console one-shot result lock, startup
notification, elected cleanup thread, terminal polling with LastError restore,
duplicate-before-resume and alert/join retained handle lifecycle. Real provider
worker_lifecycle.c binds worker_control with live owner and publishes three
events before work, clears after stop; original nt_event.c:337 joins. Duplicate
failure does not resume, failed ResumeThread closes duplicate, successful join
closes only retained handle. Native NtAlertThread remains native NTDLL ABI, not
XP-internal thread layout. Reuse softpc_event_thread_shutdown_fixture.c and
event_thread_startup_failure.c. No new queue or ownership state proposed.

Reviewed preimage SHA256 99cd26fd50c83b56e769882d75d64bea21bc46da57fe2e518e5a756c772bf8b9. Current SHA256 99cd26fd50c83b56e769882d75d64bea21bc46da57fe2e518e5a756c772bf8b9.

### 0117 src/compat/mvdm_softpc_firmware.c

Unchanged. Covered package-root/system32 path constructors, SYSTEM.INI exception,
bounded output, physical existence checks and one owner-bound temporary profile.
host_context owns root and registered disposer. Temp copy is created exclusively
by GetTempFileName, retained with delete-on-close and disposed on registration
failure/host shutdown; too-small caller output does not release an object still
registered with owner. No search of arbitrary PATH/CWD and no XP guest mutation.
Modern host path adapter is distinct from original guest directory naming.

Reviewed preimage SHA256 31dfc8c4ec9103e81f4847dbbf9d168e7c7497ad34cbe48cc7b288245da811fe. Current SHA256 31dfc8c4ec9103e81f4847dbbf9d168e7c7497ad34cbe48cc7b288245da811fe.

### 0118 src/compat/mvdm_softpc_mouse_bridge.c

Unchanged. Covered capacity/reset under ICA lock; validated route transitions;
enqueue-before-producer-state commit; one-time rational scaling with carried
remainders and overflow rejection; short-delta fragmentation; leave/cancel.
Real services in ntvdm-exe/win32/console_client.c are ICA lock/unlock and mouse
interrupt. Producer input watch and original CPU consumer are different threads,
so this queue is an actual cross-thread handoff. nt_mouse.c:2750 performs scaling
after selecting original geometry, and releases cursor background on LEAVE.
Reuse softpc_relative_mouse_bridge_test.c overflow, geometry and route cases.

Reviewed preimage SHA256 d2b7e75c05b0f09d6bf2ac805f474a89f910840faddd0380d30d9109c80348ad. Current SHA256 d2b7e75c05b0f09d6bf2ac805f474a89f910840faddd0380d30d9109c80348ad.

### 0119 src/compat/mvdm_softpc_mouse_context.c

Unchanged. Sole lookup borrows endpoint-owned mouse from bound host_context;
returns NULL when unbound, owns no queue/handle. console_client binds pointer
for endpoint lifetime; terminal teardown joins original input/CPU users before
context retirement. No old OS structure or copied layout.

Reviewed preimage SHA256 b6c2831348b3c92a47cb7a7da5c7a136b0e8121ce8edf439030349890f3096e5. Current SHA256 b6c2831348b3c92a47cb7a7da5c7a136b0e8121ce8edf439030349890f3096e5.

### 0120 src/compat/mvdm_softpc_mouse_guest.c

Unchanged. Covered locked route-active query, coordinate delta clamp, validated
record bridge. nt_mouse.c invokes coordinate helper after mouse_next fragmented
the deltas into SHRT range, so addition is within int32; arbitrary INT32 inputs
are not production callers. Input record copies the private console mouse
record already validated by submit, not XP native mouse-event coordinates.
No second cursor owner. Existing relative queue/bridge tests cover consumer.

Reviewed preimage SHA256 ebcba2e708b486eea9271b8ecde848693bd56200d9948d6abed63217c73f1d3c. Current SHA256 ebcba2e708b486eea9271b8ecde848693bd56200d9948d6abed63217c73f1d3c.

### 0121 src/compat/mvdm_softpc_mouse_input.c

Unchanged. Covered bounded ring push, pressure>16 tail coalescing only equal
action/buttons/geometry, int64 sum bounds, fragment dequeue with button state
committed only on final fragment, and pending clear. Real original nt_event
pressure policy remains the semantic source; clear does not independently
reset delivered buttons because bridge reset/cancel owns route state. Reuse
softpc_relative_mouse_queue_test.c plus bridge tests; no new run claimed.

Reviewed preimage SHA256 4d4a8d203fd07a24728d2280146a8de1b66ab0213d89439436ddb9ad77605195. Current SHA256 4d4a8d203fd07a24728d2280146a8de1b66ab0213d89439436ddb9ad77605195.

### 0122 src/compat/mvdm_softpc_observation.c

Unchanged. Covered all3 optional reporting functions. Each preserves LastError,
checks path capacity, writes bounded stack-formatted scalars and closes file.
No caller reads diagnostic success as product completion; no pointer or guest
state is retained. Historical environment label S41 is not an XP ABI defect.
First report uses literal escaped CRLF, a formatting inconsistency only; it is
not a production XP migration contract and has not been silently "fixed" here.

Reviewed preimage SHA256 590c4b99d6e399174d68aba6af81fd2be5ab03dc8bd3ac14f0eb1b2bb0f9157e. Current SHA256 590c4b99d6e399174d68aba6af81fd2be5ab03dc8bd3ac14f0eb1b2bb0f9157e.

### 0123 src/compat/mvdm_softpc_termination.c

Unchanged. Covered immutable host-close binding and current host escape;
standalone worker binds original host_applClose before original entry. Cleanup
precedes longjmp instead of assuming ExitProcess will destroy host resources.
ClearInstanceDataMarking remains explicitly unsupported and terminates rather
than falsely succeeding. mvdm_vm_notification_test.c:1273 onward verifies
null/idempotent/conflicting binding; standalone_cleanup_test.c covers original
close. This is modern host lifecycle adaptation, not stale XP guest ABI.

Reviewed preimage SHA256 125247ca2c4b3e3a16e3daad1553153c00c5ae195409d76ded13ead9089fd764. Current SHA256 125247ca2c4b3e3a16e3daad1553153c00c5ae195409d76ded13ead9089fd764.

### 0124 src/compat/mvdm_softpc_text_video.c

Unchanged. Covered required six-function immutable provider validation and every
synchronous facade. mvdm_original_text_video_provider in original nt_graph.c
is installed by mvdm_standalone_worker before entry; no transient stack provider.
Calls preserve original video owner synchronization, flush callback remains
call-local; absence fails fast rather than creating a second rendering path.
Reuse softpc_text_video_test.c:55-61 and console_input_contract_fixture.c.

Reviewed preimage SHA256 7bddc22f552d3ef9c5e153aca0d0a1e126ebd046e796962a3dedbf9e88ba3411. Current SHA256 7bddc22f552d3ef9c5e153aca0d0a1e126ebd046e796962a3dedbf9e88ba3411.

### 0125 src/compat/mvdm_softpc_worker_exit.c

Unchanged. Covered elected cleanup owner/service loss/console grant, closed
ingress and rundown, followed by outer frontend closure. Shares 116's worker
callback and terminal events; callbacks are synchronous, producer join precedes
frontend release. Original-ready controls whether guest teardown is legal, not
an invented second task lifetime. Failures terminate instead of permitting
other threads to destroy original resources. Existing lifecycle/termination
evidence reused; no new test or result claim.

Reviewed preimage SHA256 6c7acec67d479355500908acd6fdd80a37ac2c5146f2cbd66a2562e54a18682d. Current SHA256 6c7acec67d479355500908acd6fdd80a37ac2c5146f2cbd66a2562e54a18682d.

### 0126 src/compat/mvdm_softpc_wow_page_domain.c

Read entire file by units: create/dispose and identity page table/clock/GDT;
client desktop/TEB/callback contexts; owned RAM accesses; WND prepare/commit;
MENU transactional publication/retirement; WND full-generation borrowing and
retirement; CLS allocation/reclaim; observation graph snapshot/commit and its
temporary indexes. Actual CPU/SAS/VDM functions come from immutable CPU access
provider. Host_context owns final disposal. Host pointers are not stored as
guest WND/CLS values; server/client delta is explicit and arithmetic checked.

Current WND/MENU/ITEM/CLS/WC shapes are XP, independently asserted in
compat/include/wow_user_client_view_layout.h (including XP spwndPrev gap and
WORD hTaskWow/flags). Callback cache pins exact backing generations; withdrawn
objects remain for readers, failed frees stay with existing ownership records.
MENU graph resolves all rows before publication, and public USER ownership is
not transferred to the copied view. Window graph observation validates complete
input then commits, retaining old backing for readers instead of replacing
identities by slot alone. Existing wow_page_domain_fixture.c and reclaim/fault
fixtures cover these production providers; reuse S24 closure/P18 Full evidence
for unchanged implementation rather than claiming a new execution.

Important evidence limitation, not a proven functional defect: SERVERINFO
metrics/colors/cursor constants (0x170/0x2a0,25 colors) retain a legacy projected
view. The current XP SP3 guest export evidence in n023-user-guest-exports.json
and n023-user.md explicitly invalidates the old NT4 hash6746088F PMODE32 proof
as proof of current guest use. Thus neither that old test nor copied constants
can justify changing this to31 colors. Actual host drawing uses the separate
P1 fixed31-color table, and original WU32GetSysColor/GetSystemMetrics/GetCursorPos
thunks query host USER. Guest source init.c passes NULL shared pointers without
PMODE32; usercli.asm selects ordinary thunks in that branch. Existing SP3
disassembly covered five object exports. This review additionally reused its
read-only NE extractor for actual deployed USER.EXE (same SHA256
f7323a28ea709ff05ea0f57268a4bc69400627a7912599fc4beb1ea3f67fcd06):
GetCursorPos ordinal17 jumps to0x4f53, GetSystemMetrics179 to0x4fef, GetSysColor180
to0x4fe2; each pushes its correct USER ordinal and calls imported KERNEL.506
(WOW16CALL), with additive KERNEL.572 (__MOD_USER) relocation.
Evidence: build/t485-s25/parallel-126-guest-exports/result.json and wrapper/target
disassemblies. These actual exports use host thunks, not legacy SERVERINFO reads.
This is byte/relocation evidence, not runtime testing.
No incorrect current runtime result is established for the legacy
projection, so this review does not manufacture a production fix or assert it
is current XP SERVERINFO. Parent should retain this precise coverage distinction
when integrating the file conclusion; optional removal of unused projection is
not a necessary XP ABI repair and would require a complete consumer closure.

Reviewed preimage SHA256 733718008e2f81b9a12518ece147b6b51df10a52991cb6ee60a6df0eebf2bcd3. Current SHA256 733718008e2f81b9a12518ece147b6b51df10a52991cb6ee60a6df0eebf2bcd3.

### 0127 src/compat/mvdm_vdm_tib.c

Complete provider binding, printer view/close, current-thread TIB binding and process state examined. Provider is installed before worker/NTIO entry by mvdm_standalone_worker_begin. Actual C provider is dpmi32/dpmiint.c::mvdm_original_monitor_provider, containing the original VdmTib address and original printer fields/constants. The opaque pointer is installed in the project's support TEB, not written at guessed offsets into a modern Windows TEB. Printer pointers borrow that process-lifetime original storage. The immutable provider is validated before worker execution; calls occur after initialization. No copied NT4 VDM_TIB layout in this file and no XP-layout omission found. Existing ccpu_monitor_boundary_fixture covers provider binding and original record access. Keep unchanged.

Reviewed preimage SHA256 123accc5c9a36422f01a88d8ee19ecb9781279e126d72b9fd00e3c261fb02960. Current SHA256 123accc5c9a36422f01a88d8ee19ecb9781279e126d72b9fd00e3c261fb02960.

### 0128 src/compat/mvdm_vm_application.c

Complete publish/commit/dispatch examined. Native executor waits for guest CPU application acknowledgement; cancellation handles are validated/deduplicated, checked before posting, and included with the ready event. Payload is copied by the continuation provider before caller storage is freed. Failure preserves the originating error while text transaction is aborted. Explicit and implicit publication use one existing text transaction; only complete video staging is committed. This queue/wait is a real executor-thread to CPU-thread transfer, not same-thread artificial decoupling. Provider is mvdm_vm_continuation plus ntvdm_vm_text; consumer is mvdm_vm_io. No missing XP contract found. Existing mvdm-vm-notification test exercises application ack/failure/cancellation. Keep unchanged.

Reviewed preimage SHA256 50b2bdbd76a19a11f257fccc317ffa921bda26b78e1746a8ceaa2c469f59b8dd. Current SHA256 50b2bdbd76a19a11f257fccc317ffa921bda26b78e1746a8ceaa2c469f59b8dd.

### 0129 src/compat/mvdm_vm_binding.c

Complete register adapter and BOP slot installation examined. It captures actual CCPU registers via the registered CPU provider, validates protected ring0 outside V86 before proprietary bridge operations, and writes returned status/token/serial plus carry before returning. A mismatched signature delegates to the original unhandled BOP. Slot installation accepts only the original unhandled slot or its own already-installed function. Production setup supplies BIOS[MVDM_VM_DEVICE_BOP]. No native pointer passed as guest layout and no XP/private API signature mismatch. Existing mvdm-vm-notification fixture includes the real binding source. Keep unchanged.

Reviewed preimage SHA256 4d552f0a22f769cf338a3888f6a6831ab3bbc5c20558eb6357904c8ad0f0e038. Current SHA256 4d552f0a22f769cf338a3888f6a6831ab3bbc5c20558eb6357904c8ad0f0e038.

### 0130 src/compat/mvdm_vm_bridge.c

All operations 0–19 and default examined, including synchronization and return register shapes. Notification, VM generation registration/retirement, command directory identity, command admission, completion, text application and input providers are explicit. Operation11 calls mvdm_vm_command_admit synchronously and returns its real status/token in this BOP; there is no pre-acknowledged asynchronous admission. Retire/reset hold recursive ICA and retire continuation identities with the matching VM generation. Non-ring0 attempts return denied without invoking providers. Token return is distinct from wake serial return. This is the product driver's bridge ABI, not an XP ordinal table to replace. Existing mvdm-vm-notification tests cover signature, privilege, VM identity, application and input descriptors. Keep unchanged.

Reviewed preimage SHA256 16829bcd7b99a588b02443cdaa13ca59d5179b37525316f00fc55ad3bdff30bb. Current SHA256 16829bcd7b99a588b02443cdaa13ca59d5179b37525316f00fc55ad3bdff30bb.

### 0131 src/compat/mvdm_vm_capture.c

Complete command service identification, capture and snapshot examined. The VMM Client_Reg_Struc prefix is explicitly fixed at72 bytes with32-bit slots, not cast from native registers. Descriptor extent is exactly20 bytes. CPU memory leases are released before subsequent calls; VM-real-mode instruction access uses its VM base through the command provider. Original COMMAND service8/10 and AH branch select execute/interactive behavior; no executable-name guess. Current directory's AH47-derived64-byte result and drive number are checked; original command capture supplies environment, standard streams and text. COMSPEC validation remains in the original service-specific order. Snapshot size is bounded before lease/allocation, and error destroys text/capture ownership appropriately. Original command entry consumer is softpc nt_bop.c; ntvdm-command-capture-test covers capture boundary and bad extents. No new mismatch found. Keep unchanged.

Reviewed preimage SHA256 9a6fd04d53c67ef01ec2bd76a29f5c1107292c84d8e0f3885e5dc8a5d3d2ad65. Current SHA256 9a6fd04d53c67ef01ec2bd76a29f5c1107292c84d8e0f3885e5dc8a5d3d2ad65.

### 0132 src/compat/mvdm_vm_command_entry.c

Complete guest callback registration/reset and command entry examined. Registration requires initialized rundown and open notification; ICA protects callback identity. Only original service8/10 in virtual mode diverts, otherwise original nt_bop.c dispatch continues. The CCPU CALLF provider owns selector, stack/paging checks and return-frame construction. Registered far callback is a guest16:16 value, not host code. Reset occurs during bridge shutdown and product teardown disables submission before executor destruction. Existing mvdm-vm-ingress fixture verifies registration and synchronous entry behavior. No further XP adaptation needed.

Reviewed preimage SHA256 fb1829e04161bbd30216a55c2507de68c57539a168a50c076c91d5173fa88cac. Current SHA256 fb1829e04161bbd30216a55c2507de68c57539a168a50c076c91d5173fa88cac.

### 0133 src/compat/mvdm_vm_continuation.c

Complete registry/refcount, begin/complete/consume/abandon/retire/reset, application post/read/ack/finish and rundown close examined. Registry and executor each own a reference. Tokens are monotonic with overflow rejection; matching VM is required for consume/read/ack. Generation is captured from wake registry, protecting recycled VM identity. Retirement wakes application waiters and releases registry reference while executor retains the object. Complete rejects duplicate completion and outstanding application I/O. A wake-publication failure is fatal at the real executor caller (mvdm_vm_executor.c:94–95), not silently retried against a falsely completed record. This is explicit existing failure semantics, so no speculative rollback state added. Per-application payload/event ownership is consumed exactly once. Rundown marks closing, cancels continuations and waits for active native executor threads. Existing notification fixture covers reverse completion, repeated consume, retirement and I/O. Keep unchanged.

Reviewed preimage SHA256 25f40d7ad3600f317fd3d8027d979143804a78ed5820aa349376db36bf1aa165. Current SHA256 25f40d7ad3600f317fd3d8027d979143804a78ed5820aa349376db36bf1aa165.

### 0134 src/compat/mvdm_vm_guest_io.c

Complete application BOP read/ack and unused BIOS key return examined. Seven-DWORD descriptor is copied rather than retained in guest memory; size is capped before heap allocation. Guest destination copy failure is returned without acknowledgement. Ticket/VM validation is provided by continuation store. BIOS return peeks before conversion and consumes only accepted or intentionally ignored noncharacter events. It retains repeat count, single-byte codepage checks, enhanced-key treatment and original nt_keycd mapping; F11/F12 use the original BIOS table rules absent from reverse mapping. Unrepresentable characters remain queued rather than invented. Producer is queued native input return, guest reads via bridge operation18. Existing notification fixture includes bad output buffer, wrong VM, BIOS modifiers/F11/F12 and unrepresentable characters. No new XP contract defect found.

Reviewed preimage SHA256 4274ad9ad1d4161dff4355e9889f3a17e187dab896d45bfb3bc4a9bf97f57380. Current SHA256 4274ad9ad1d4161dff4355e9889f3a17e187dab896d45bfb3bc4a9bf97f57380.

### 0135 src/compat/mvdm_vm_ingress.c

Complete callback bind and command admission examined. Product sets submit callback only after executor creation and unbinds before destruction. Admission does service read, snapshot, capture view and prepare_guest before synchronous submit; successful submit transfers launch/text ownership and supplies token. Every failure destroys owned prepared launch/text, always destroys capture. Actual callback is submit_vm_command in mvdm_standalone_worker; product execution/Run16 decisions remain outside this capture boundary. No callback carries the whole former low-level implementation back outward. Existing ingress test injects failures at each stage and checks cleanup/token. No new XP migration debt found.

Reviewed preimage SHA256 f14085b54292ec2a5580285287bb64698552a310b6eea2fedddcda0ff5bf3902. Current SHA256 f14085b54292ec2a5580285287bb64698552a310b6eea2fedddcda0ff5bf3902.

### 0136 src/compat/mvdm_vm_input.c

Complete owned input FIFO initialization, native/guest return, enqueue, pending/read/peek and atomic prepend examined. Queue exists across CPU input producer and native executor reader. Capacity, repeat counts and wire type widths are checked. Manual-reset readiness transitions occur under input lock; failed transition does not consume input. PREPEND validates whole batch before modifying FIFO and rejects borrowed native receipts because these events are copied guest-owned records. Wrapped FIFO order is retained when returning unused input. Caller joins callbacks and rejects producers before return/destroy; executor rundown locking provides lifetime. No XP private buffer layout is assumed. Existing mvdm-vm-notification/mvdm_vm_io_test coverage applies. Keep unchanged.

Reviewed preimage SHA256 fd49e6f8abb1a41351ea74b07d66e031037428de10a203563465db14b53b4e4e. Current SHA256 fd49e6f8abb1a41351ea74b07d66e031037428de10a203563465db14b53b4e4e.

### 0137 src/compat/mvdm_vm_input_bop.c

Complete native key, BIOS key and mouse BOP adapters examined. Descriptor extents and 16-bit/coordinate bounds checked before narrowing. Token+VM and finishing/closing state are checked under rundown lock. BIOS modifiers use copied guest BIOS flags and explicit AH4F pre-update edge projection, not host foreground state. Held physical key data permits correct keyup; Alt-numpad character reconstruction is accepted only when actual original mapping supplies a scan. Mouse button/flags are mapped from guest callback format without injecting a second mouse authority. Providers are original BiosKeyToInputRecord and owned input queue; actual consumers are the product driver BOPs16/17/19. Existing notification test has malformed descriptor and modifier/mouse cases. No new defect identified.

Reviewed preimage SHA256 9166ffeeefb4c7f7244d8f6d6f9bb07682add0890b637da37e5f850e6c6df0a3. Current SHA256 9166ffeeefb4c7f7244d8f6d6f9bb07682add0890b637da37e5f850e6c6df0a3.

### 0138 src/compat/mvdm_vm_io.c

Complete create/destroy, modal, title, mode, input and fallback application dispatch examined. Owns title storage and input-ready event; borrows continuation/text until executor joins I/O and destroys them in order. Full API title is separate from bounded handoff caption, avoiding API truncation. Modal holds are balanced by explicit finish and product callback. Unsupported cooked/VT output semantics fail explicitly rather than setting meaningless mode bits. Input is blocked while text application is uncommitted. Getter/setter title behavior is deliberately native-provider matched, not an XP layout migration. Existing mvdm_vm_io_test.c is linked into mvdm-vm-notification-test. No new repair needed.

Reviewed preimage SHA256 614ab2167bd21152b4dbca84e9a78aa9cba7063d4f936af21c4612dcd60dcb47. Current SHA256 614ab2167bd21152b4dbca84e9a78aa9cba7063d4f936af21c4612dcd60dcb47.

### 0139 src/compat/mvdm_vm_notification.c

Complete IRQ reservation, ready/post/snapshot/ack/EOI/close examined. Uses original VDD/ICA callback ABI installed through CPU provider; IRQ line is correctly split adapter/line for raise/cancel and passed as line to EOI registration. ICA recursively serializes device posts, EOI and release. Serial acknowledgement consumes work; physical EOI only releases assertion and re-arms pending work. Close disables ready before cancel callback so shutdown cannot rearm. Allocation/registration failures release reserved IRQ, and removal/release failure is explicitly reported. No new XP layout/interface mismatch. Existing notification fixture exercises reserve failures, EOI rearm, reset and stale acknowledgements. Keep unchanged.

Reviewed preimage SHA256 24e87c2af451183cd55ca7cfc5ff760d2a3e899a1fc9c1b9ccd53f97577afc9b. Current SHA256 24e87c2af451183cd55ca7cfc5ff760d2a3e899a1fc9c1b9ccd53f97577afc9b.

### 0140 src/compat/mvdm_vm_text.c

Complete text creation/destruction, candidate resize, cell conversion, dispatch, frame application serialization, commit/abort/disconnect examined. Guest text header is validated before multiplication/allocation; only single-byte guest codepages are accepted, with explicit DBCS unsupported boundary. Committed/staged ownership distinguishes snapshot, explicit batch and implicit mutation. Guest acknowledgement is required before swapping committed cells. Video frame geometry must match guest-owned dimensions; this cache cannot silently change guest graphics mode. Attribute/cursor state, partial frame validation, revision and channel serial lifetimes remain distinct but share the single existing transaction. Unrepresentable wide characters fail and implicit transaction aborts; original bytes are not guessed. Actual providers are guest bridge and console_video_buffer; existing mvdm-vm-text-test covers rollback, stale serial/revision, geometry, codepage and snapshot. No new XP production-contract omission found.

Reviewed preimage SHA256 df186bc7276d968fd648617d9f5b08fb43d39e9abc0269d6b4b9b1cd27a9acde. Current SHA256 df186bc7276d968fd648617d9f5b08fb43d39e9abc0269d6b4b9b1cd27a9acde.

### 0141 src/compat/mvdm_vm_wake.c

Complete VM registration/retirement, lookup, wake FIFO, returned-input FIFO/read and reset examined. VM+nonzero generation scopes wake and returned input. Retirement removes all matching pending wakes and recomputes tail; empty take restores tail anchor. Notification posts under ICA before linked wake becomes externally visible; guest cannot execute inside raise_interrupt, so linked payload is ready before dispatch. Input append checks both32-bit count and size_t allocation overflow; read retains order and frees empty storage. Cross-thread wake queue is needed, not a same-thread indirection. Existing notification fixture covers VM reuse, stale generation, ordered wakes and returned input. No repair proposed.

Reviewed preimage SHA256 e55fd2be8f13ec48ea6ebbe4d471a74f3f56681a738f1ef9fc262163f80ad473. Current SHA256 e55fd2be8f13ec48ea6ebbe4d471a74f3f56681a738f1ef9fc262163f80ad473.

### 0142 src/compat/native_console_diagnostics.c

SHA beaa8b6419b3e1f3925d8ed4aba16fa9e39cb38d06505c3a33598de806f853fc.
Entire ntvwm_trace_error covered. Actual callers: ntvwm-exe main.c and console_state.c plus native_console_publication.c. Optional environment-selected diagnostic output reads native console geometry, closes its CONOUT$ handle, appends a bounded formatted record, closes file. It does not select geometry, alter the guest or recover failed operations. All call-site stage names are fixed short literals; the 320-byte output is sufficient for those names and numeric fields. This is a modern native API diagnostic, with no XP private ABI. Retain unchanged.

Reviewed preimage SHA256 beaa8b6419b3e1f3925d8ed4aba16fa9e39cb38d06505c3a33598de806f853fc. Current SHA256 beaa8b6419b3e1f3925d8ed4aba16fa9e39cb38d06505c3a33598de806f853fc.

### 0143 src/compat/native_console_publication.c

SHA 290414fa1bf641b400503937d785bacd3c12f87cca6e06f9f8f7503b60258988.
Covered exchange/text validation, visible-cell publishing, published-cell ownership swap and the complete publish-copy transaction. Actual provider: ntcon_worker channel API; owner ntvwm-exe/presentation.c creates publisher with ntvwm_publish_copy and destroys publisher before client state. Immutable capture owns CHAR_INFO plus packed payload; length checks precede buffer use. Native-console resize grows before viewport movement and shrinks afterwards. Dirty-row filtering uses a success-only published copy. PUBLICATION_BEGIN is paired with END or ABORT; retained cells change only after successful delivery. Text-only VM path uses guest code page, bounds rows and single-byte glyph mapping, hides out-of-viewport cursor. These are project presentation semantics, not stale NT4 records. Retain. Existing native_vt_fidelity_test, frontend_frame_codepage_test and native join tests are relevant; read, not rerun.

Reviewed preimage SHA256 290414fa1bf641b400503937d785bacd3c12f87cca6e06f9f8f7503b60258988. Current SHA256 290414fa1bf641b400503937d785bacd3c12f87cca6e06f9f8f7503b60258988.

### 0144 src/compat/native_console_text_frame.c

SHA 27cf4a92bb22651f41e9be173e2e2511c9a405dfff8d98873b3e4f6f6a0f8ecc.
Covered pointer_bound, geometry, input record construction, mouse input/compose, glyph mapping and full frame pack. Native SMALL_RECT coordinates validated; pixel accumulation uses LONGLONG before clamping. A single mouse event produces at most move plus button records; leave releases held buttons. Cursor modifies only copied display attributes. Packer validates screen dimensions, viewport, cursor/font values and 160x96 receiver limits before bounded allocation. Unsupported grid attributes return explicit failure, with buffer released. Surrogate/trailing cells and underscore/reverse attributes retain established behavior. No raw guest pointer or native private USER state. Retain; existing ntvwm_text_frame_test.c and native_input_geometry_test.c provide relevant coverage.

Reviewed preimage SHA256 27cf4a92bb22651f41e9be173e2e2511c9a405dfff8d98873b3e4f6f6a0f8ecc. Current SHA256 27cf4a92bb22651f41e9be173e2e2511c9a405dfff8d98873b3e4f6f6a0f8ecc.

### 0145 src/compat/ntioapi_facade.c

SHA 48efbb33e80421f9d7d7a91eb99a1985e11f7fce7fdecdc4a53474c798113256.
Reuse delivered I003 / p3-result.json unchanged source identity; do not redo the resolved IO_STATUS_BLOCK migration. Whole-file coverage includes lookup and all ten Nt wrappers: query directory/volume/object/file information, open/create file, open/query symbolic link, FS and device control. NTAPI and parameter widths retained; native NTDLL export is real provider. Status record is forwarded directly, not through stack temporary, so asynchronous completion still belongs to the caller. Compile assertions cover Status/Pointer union and pointer-sized Information, native record size/offset. Missing export returns STATUS_NOT_IMPLEMENTED. p3 records 68 completion checks, zero failures; this pass did not rerun them. No remaining repair.

Reviewed preimage SHA256 48efbb33e80421f9d7d7a91eb99a1985e11f7fce7fdecdc4a53474c798113256. Current SHA256 48efbb33e80421f9d7d7a91eb99a1985e11f7fce7fdecdc4a53474c798113256.

### 0146 src/compat/ntuser_rtl_compat.c

SHA ae001c09bafef95375b5feccaf17ef1234fcb69ef4814f538486d394b46c2066.
Reuse I027 / p14-result.json. Covered OpenNtUserThreadCodePage plus LocalAlloc/LocalFree pair. Actual USER chartran caller's layout-file language requirement is fulfilled through GetKeyboardLayoutNameW KLID low-language digits plus TranslateCharsetInfo(TCI_SRCLOCALE); not LOWORD(HKL). LastError preserved, no cache survives layout change. Existing WOW LocalFree consumers match LMEM_FIXED allocation. No private CLIENTINFO offsets and no new NT4 contract debt. Retain.

Reviewed preimage SHA256 ae001c09bafef95375b5feccaf17ef1234fcb69ef4814f538486d394b46c2066. Current SHA256 ae001c09bafef95375b5feccaf17ef1234fcb69ef4814f538486d394b46c2066.

### 0147 src/compat/opennt_support_rtl.c

Final disposition: repaired in P24. Match XP NULL-source counted-string initialization and zero-length Unicode comparison.

Pre-repair audit evidence follows.

SHA 97988c8d82b127d8db5dfb69f01d76033b91cf8cbbfbb909626463b25acf0057.
Covered TLS thread state/cleanup, PEB lock, environment snapshot initialization/refresh, native error mapping, three crypt export forwarders, ANSI/OEM Unicode conversion helpers, TEB/PEB accessors, heap/string/path/current-directory/lock wrappers. Environment ownership follows Parameters.Environment even if original RTL replaces it; TLS detach releases final page-backed allocation. Existing rtl_counted_oem_test covers refresh rejection, replacement and 32 thread departures; S20 counted OEM evidence remains applicable. Crypt calls forward opaque structures to actual Advapi exports and return unavailable rather than manufacturing results. Modern code-page APIs and package-local TLS PEB remain deliberate host boundaries, not duplicate guest structs.

Confirmed source mismatch: RtlInitAnsiString(NULL) currently yields Length=0, MaximumLength=1, Buffer=NULL; RtlInitUnicodeString(NULL) yields MaximumLength=2. XP source string.c:142–151/188–196 requires both lengths zero. More importantly the actual XP x86 provider i386/stringsp.asm:93–110/151–170 first zeroes both fields and skips the scan on NULL, proving this is not evidence from an excluded branch only. Real consumer demlfn.c:1409 initializes NtPathName with NULL; opennt_support_thread initializes DesktopInfo from optional startup.lpDesktop. RtlInitString delegates to the same ANSI helper, so it shares the defect.

Minimal required repair after Full: make MaximumLength zero for NULL source in both helpers, preserve non-NULL empty string terminator capacity and normal byte-length semantics. Add assertions to existing test/compat/rtl_counted_oem_test.c for all three initializer entrypoints: NULL, non-NULL empty and ordinary text. Do not introduce another wrapper or test subsystem. This is a facade correction, not mirror edit; no evidence of a currently observed user crash is claimed.

Same empty-string boundary should be closed in RtlEqualUnicodeString: XP nls.c:1687–1715 returns true for equal zero lengths without reading buffers, while current code forwards NULL buffers to CompareStringOrdinal. Add zero-length NULL/non-NULL cross-pair coverage for both case modes and a zero-length short circuit before native comparison; retain native comparison for actual nonempty characters. CompareStringOrdinal requires string pointers; forwarding an empty descriptor's NULL buffer is not equivalent to the XP no-read path. Production callers include imported environ.c, vdm.c, demerror.c and oemuni/file.c. Do not classify this entire file unchanged until these bounded fixes/tests are delivered.

No request is made to recreate native NLS tables, oversize unsupported XP strings, kernel PEB or desktop state. XP x86 stringsp.asm explicitly assumes strings shorter than 64KiB; existing defensive overlength behavior is outside that supported input contract.

Reviewed preimage SHA256 97988c8d82b127d8db5dfb69f01d76033b91cf8cbbfbb909626463b25acf0057. Current SHA256 ce968982f7a9a23d19bb56e6a99bcf895f5c2a36c3272600d3d5ef57afc83c58.

### 0148 src/compat/physical_mapping.c

SHA 0a238e4a6958cf884af1c593572d0a36eb7b3a206113477ce3f8b4a8d3c64cd1.
Covered record/alias lookup/removal, page-span validation, owner cleanup, mapping initialize/release, map/unmap, translate/resolve/span checks and VdmSetPhysRecStructs. Actual nt_mem.c callers pass ULONG host/Intel addresses at977/1040; this selected x86 worker contract is not a 64-bit native pointer API to widen ad hoc. All setter slots preallocated before memory initialization succeeds, avoiding impossible error returns from original void setter. Normal-address removal restores implicit base mapping; owner cleanup removes both record kinds. Alias lookup bounds additions before publishing translated numeric address; host pointer materialization remains in resolve. Original SAS/CCPU consumes mapping, not a second memory engine. Retain. physical_mapping_test, original_external_memory_test and wow_page_domain_fixture are existing coverage. Empty no-op conditional at end is harmless style, not XP production debt.

Reviewed preimage SHA256 0a238e4a6958cf884af1c593572d0a36eb7b3a206113477ce3f8b4a8d3c64cd1. Current SHA256 0a238e4a6958cf884af1c593572d0a36eb7b3a206113477ce3f8b4a8d3c64cd1.

### 0149 src/compat/pif_path.c

SHA 239c065c42806a23aa121a211489cb99e7e19f3ef196dd9a2bbffc51df7d5d95.
Whole mvdm_softpc_config_path_to_ansi reviewed. Actual nt_pif.c:106 calls it after original OEM expansion, before ANSI config-file consumers. Capacity and terminator checked before OEM-to-wide-to-ANSI in-place conversion; local Unicode buffer bound matches MAX_PATH+12 producer contract. This necessary encoding boundary is not an alternate path expander. Retain; existing oemuni_config_path_fixture checks representative conversion, empty, too-small/unbounded and NULL cases.

Reviewed preimage SHA256 239c065c42806a23aa121a211489cb99e7e19f3ef196dd9a2bbffc51df7d5d95. Current SHA256 239c065c42806a23aa121a211489cb99e7e19f3ef196dd9a2bbffc51df7d5d95.

### 0150 src/compat/publication.c

SHA b1c588e51ce8a7d29876bb0507c10c20224ceb16d55ec35a05ce6b52db608f10.
Covered timer creation, frame ownership/free, deliver/error publication, publisher loop, capture registration, signal, create/offer/active/commit/destroy. This queue crosses a real native sender thread; it is not same-thread callback obfuscation. One pending immutable frame is replaced/coalesced, no backlog. Transport callback outside state lock; idle excludes final owner drain from in-flight sender. Retiring admission waits for idle/thread, drains final capture, latches failure; destroy signals stop and joins before freeing borrowed callback context. Actual users: ntvwm presentation.c and compat console_services.c. Modern timer fallback preserves older host capability without changing XP guest algorithms. Retain. native_join_test verifies join/free and failure paths; no runtime execution here.

Reviewed preimage SHA256 b1c588e51ce8a7d29876bb0507c10c20224ceb16d55ec35a05ce6b52db608f10. Current SHA256 b1c588e51ce8a7d29876bb0507c10c20224ceb16d55ec35a05ce6b52db608f10.

### 0151 src/compat/remote_browser.c

SHA ee952ad360b517a058c45653610b960846bc93bebd22d75a86e3c9d286e65b65.
Whole I_BrowserServerEnumForXactsrv boundary. Original apisrv.c:286 retains public NULL-transport NetServerEnum branch and reaches this import for private browser transport. Parameters preserve original native/client widths and converter output pointer; unsupported private transport returns ERROR_CALL_NOT_IMPLEMENTED without publishing fake counts. Retain explicit unsupported boundary, not a migration claim that Browser service was implemented. Existing redirector_remote_unavailable_test asserts negative result/output integrity.

Reviewed preimage SHA256 ee952ad360b517a058c45653610b960846bc93bebd22d75a86e3c9d286e65b65. Current SHA256 ee952ad360b517a058c45653610b960846bc93bebd22d75a86e3c9d286e65b65.

### 0152 src/compat/remote_rap.c

SHA 6f43f1f477e3378f76c690c30a61ee117eb7b33896c64aed7df56b215a295d61.
Covered RxpTransactSmb, RxNetUserPasswordSet and GetLanmanSessionKey. Actual vrremote.c/vrnetapi.c construct original packets and map returned error into DOS results. Private RAP/redirector FSCTL transport absent in modern standalone product; these narrow import boundaries return explicit unavailable, leaving output payload untouched. No fake SMB implementation or incorrect substitution with unrelated NetAPI. Retain established unsupported capability. Existing redirector_remote_unavailable_test provides assertions; no new run.

Reviewed preimage SHA256 6f43f1f477e3378f76c690c30a61ee117eb7b33896c64aed7df56b215a295d61. Current SHA256 6f43f1f477e3378f76c690c30a61ee117eb7b33896c64aed7df56b215a295d61.

### 0153 src/compat/sb_pcm.c

SHA 2d072b1ed026de4a5379282570ef85a15ac79956d98e7278ae81c956f710cb14.
Covered service dispatch, PCM notification, open/close, write/progress/gain/active/clear. Real nt_sbdsp.c owns DSP/DMA timing and invokes open/close; audio callback only raises CPU_SIGIO_EVENT for CPU-thread service, not direct guest access from audio thread. Mono unsigned8 samples convert boundedly to signed16, accepted count cleared before failures; notify removed before clear/destroy. Failed destroy retains resource pointer for teardown retry. Reuse delivered Win95 sound derivation/result and user acceptance rather than redo audio investigation. This intentional host output provider is not NT4 shadow DMA. Retain.

Reviewed preimage SHA256 2d072b1ed026de4a5379282570ef85a15ac79956d98e7278ae81c956f710cb14. Current SHA256 2d072b1ed026de4a5379282570ef85a15ac79956d98e7278ae81c956f710cb14.

### 0154 src/compat/sb_pcm.h

SHA aa684014860ef519d0475f41a278fef8cbca561efac865b0fa9e2b94a5a3a374.
Guard, A-layer PCM type import and all seven public operations match implementations and nt_sbdsp/nt_sbmxr consumers. Rate/frame counts fixed lib_u32, samples lib_u8, gain lib_u16, no guest addresses/interrupt state. Failed-close ownership documented and matches implementation. Retain, reuse153.

Reviewed preimage SHA256 aa684014860ef519d0475f41a278fef8cbca561efac865b0fa9e2b94a5a3a374. Current SHA256 aa684014860ef519d0475f41a278fef8cbca561efac865b0fa9e2b94a5a3a374.

### 0155 src/compat/softpc_xt_storage.c

SHA 634930045f8cec53de15b0e5704317d0ede9057d8612df0c047e4b979ec9260f.
Entire unit is int verbose. Original support/main.c:180 initializes it to FALSE. This is removed xt.c's needed scalar storage, not a private NT4 ABI or copied old algorithm. No cleanup/pointer/width transition. Retain; symbol link and existing worker startup cover it.

Reviewed preimage SHA256 634930045f8cec53de15b0e5704317d0ede9057d8612df0c047e4b979ec9260f. Current SHA256 634930045f8cec53de15b0e5704317d0ede9057d8612df0c047e4b979ec9260f.

### 0156 src/compat/system_root.c

SHA 56967b05cc4d5d89cd525d6672e7847ca6ead3f49d50b8a1d981deaf4377ce8b.
Covered image_directory, root/product path wide and ANSI helpers, relative validation, strict ANSI conversion, both directory adapters and wide forms. Real module path supplies isolated package root; no host-global Windows directory substitution. Root drive slash preserved, bounded allocations freed, traversal/absolute relative paths rejected; ANSI conversion rejects substitution instead of silently changing target. NtvdmGet* return lengths follow existing success/short-buffer shape and check system32 existence. Wide legacy adapters preserve existing ANSI-capable package boundary; this is not evidence to introduce unsupported-path semantics. Retain. system_root_test and OEM/PIF root fixture cover current package paths, short capacity and invalid arguments.

Reviewed preimage SHA256 56967b05cc4d5d89cd525d6672e7847ca6ead3f49d50b8a1d981deaf4377ce8b. Current SHA256 56967b05cc4d5d89cd525d6672e7847ca6ead3f49d50b8a1d981deaf4377ce8b.

### 0157 src/compat/thread_start.c

Reviewed initialization, explicit exit, owner entry/finish, create_bound and all four calling-convention wrappers. Original worker routines include cdecl, WINAPI, void and void(parameter); the wrapper validates exactly one variant and delegates to lib-win32/thread with correctly typed function fields rather than casting a void/cdecl routine to LPTHREAD_START_ROUTINE. Current host context is captured before thread launch; thread bind/finish owns the scoped original-worker attachment. Explicit ExitThread runs the same finish owner before native exit. Missing initialization and failed cleanup are explicit errors/failfast. No NT4 TEB layout assumption or XP signature gap found. Existing thread_start_session/module fixtures and ccpu_thread_lifecycle_test apply. Unchanged.

Reviewed preimage SHA256 b169583e83a92cf1228ef40033a8c496ec4078902e5e8b81ac6db20b8b3ac836. Current SHA256 b169583e83a92cf1228ef40033a8c496ec4078902e5e8b81ac6db20b8b3ac836.

### 0158 src/compat/v7_pointer.c

Reviewed surface bounds, restore and32x32 AND/XOR paint. This is optional modern reconstructed8-bit surface compositing, not an XP V7 register implementation replacement. Caller owns bitmap lifetime/lock; clear restores saved background, marks dirty and resets visible. Paint clears old overlay, clips32x32 bounds without unsigned overflow, saves exact background and unions dirty rectangles. Unsupported surface/short pattern is rejected before writes. Existing app/v7_pointer_test and v7_pointer_binding_test cover product linkage. No new XP contract debt. Unchanged.

Reviewed preimage SHA256 87089e326ccddf7ff5e5d1d5e8974fd641844c2ebda61db54306a73f2bfcd7f3. Current SHA256 87089e326ccddf7ff5e5d1d5e8974fd641844c2ebda61db54306a73f2bfcd7f3.

### 0159 src/compat/vdm_control.c

Entire service stub reviewed against current XP public/internal/base/inc/vdm.h declaration. The original declaration is cdecl NTSTATUS NtVdmControl(enum,PVOID), with no NTAPI annotation; this stub retains that ABI. The selected modern host has no kernel V86 VDM facility, so returns STATUS_NOT_IMPLEMENTED and never interprets unavailable kernel service structures. Actual DEM directory consumer demsrch.c calls VdmQueryDir and retains its fallback; printer direct-I/O remains unavailable rather than falsely successful. CCPU interrupt/CPU service paths are separate original user-mode providers. Historical OpenNT wording alone is not a migration defect. Unchanged.

Reviewed preimage SHA256 ad46444ab8cdd5e7eeadcc13a7aa293928a2c44b854bdda6d6536d0984169e03. Current SHA256 ad46444ab8cdd5e7eeadcc13a7aa293928a2c44b854bdda6d6536d0984169e03.

### 0160 src/compat/vdm_receipt.c

Reviewed initialize/accept/resolve/take/revoke/drain. This is the authenticated-generation broker ownership boundary for original BaseSrv standard/wait handles, not an XP handle value passed across processes. DuplicateHandle creates owned copies; stream handles inherit, waits do not. Wait IDs reserve low tag bit used by original GetVDMExitCode; overflow is checked before allocation. Resolve checks generation/role; stream roles intentionally share handle capability. Take transfers ownership and removes metadata; revoke closes once and is idempotent for issued IDs; drain revokes all. Actual callers are base_resource_scope/base_stream and serialized NTSRV connection/worker routes. No extra XP layout correction needed. Existing BaseClient/receipt contracts are reused.

Reviewed preimage SHA256 5690ebfb0bb2022057e86765d14bbfa8b07a33f7b82c9749281170fc170d2cb3. Current SHA256 5690ebfb0bb2022057e86765d14bbfa8b07a33f7b82c9749281170fc170d2cb3.

### 0161 src/compat/wow_bitmap_bindings.c

Reviewed one-time lock/provider bind, enter/leave, WOWLoadBitmap callout and shutdown. Actual provider WOWLoadBitmapA is bound before W32DllInitialize in tools/build/wow32/templates/wow32-dll-entry-bridge.c. Native DC/device capabilities replace unavailable server GDI state; original bitmap scaling algorithm remains provider-owned. Recursive critical section serializes original shared scratch while TLS scopes preserve nested calls. DC failure unwinds lock; __finally restores TLS and releases DC/lock. Shutdown occurs only on explicit DLL unload after use, not per Win16 task. Existing bitmap binding, failure, call and thunk integration fixtures cover these edges. Unchanged.

Reviewed preimage SHA256 eeeaaa23a551da6810541ba7cc82792f3048ce44bd46f3e0146bbff6db2e5a95. Current SHA256 eeeaaa23a551da6810541ba7cc82792f3048ce44bd46f3e0146bbff6db2e5a95.

### 0162 src/compat/wow_button_lifetime.c

Reviewed bind, scope stack, lazy resource access, draw wrappers, deferred free and invoke. Actual providers are original button data accessor and FreeLookasideEntry, registered by DLL initialization. Oldest active invocation for exact WND/data retains state until callbacks unwind; resource release is scope-owned and duplicate release fails explicitly. No extra HWND registry or replacement lookaside allocator. Windows state is borrowed by surrounding USER scope; context and LastError restored under __finally. Existing button_lifetime and button_dc fixtures cover reentrancy/retirement. Unchanged.

Reviewed preimage SHA256 204a96af58515dde24c9b4bff7e60c3e3a055e7e73fbb18e7f5432906f9c9817. Current SHA256 204a96af58515dde24c9b4bff7e60c3e3a055e7e73fbb18e7f5432906f9c9817.

### 0163 src/compat/wow_button_resources.c

Reviewed provider validation/atomic bind, metadata initialization, lazy DC/bitmap creation, release and bounds-checked blit. Provider is original button image geometry/rendering, not a duplicate atlas algorithm. Partial construction remains in local pending object; selected bitmap is restored before DC/object destruction. Publication occurs only after original render succeeds. Bounds and raster operation range are checked before BitBlt. Existing wow_button_resources_fixture covers failed/lazy creation and object cleanup. Unchanged.

Reviewed preimage SHA256 3b3d91da9197fbc2ad7fee965626ef62da180a65c9909355639b6c0c32fd338a. Current SHA256 3b3d91da9197fbc2ad7fee965626ef62da180a65c9909355639b6c0c32fd338a.

### 0164 src/compat/wow_callback_frame_lease.c

Reviewed CPU control capture/abnormal restoration, linear/protected VP leases and release. Actual wcall16.c captures control and restores only abnormal return while worker remains active. It restores mode/CPL and reloads CS/SS through actual CCPU selector validation; no CR3/cache/video state rollback. Memory bounce lease is bounded by existing guest-memory provider with explicit read/write access, allocator ownership and commit validation. Protected pointer lookup deliberately uses protected descriptor translation even if ambient mode changed; huge resource spans are existing supported semantics, not blindly narrowed to16-bit length. Only current production protected-vp consumer is wow_task_parent; existing protected_resource_lease, callback_abort and actual CCPU abort fixtures cover the boundary. No confirmed new XP mismatch. Unchanged.

Reviewed preimage SHA256 205ea9e69fd4cba269bfb9cccf60869e0148772eb6d136d3cceabe04b2785d91. Current SHA256 205ea9e69fd4cba269bfb9cccf60869e0148772eb6d136d3cceabe04b2785d91.

### 0165 src/compat/wow_class_client_bindings.c

Final disposition: repaired and verified in P25. Validate the complete optional trace filename and require a positive, bounded formatter result before writing.

Final SHA256 340eab4e58d215f18df2ab827f760a6725f901f2044f7ab9f836309d1fe5bfa5. See [P25 delivery evidence](p25-result.json).

Initial audit evidence follows.

Reviewed full register/unregister/query, native publication/rollback, callproc resolution, menu ownership and atom naming. Actual provider table in generated DLL entry binds original register/get/unregister, xxxRegisterClassEx, GetClassPtr/_InnerGetClassPtr, sizeof(CLS), identity/menu helpers. This avoids a guessed NT4 CLS size. TLS current/context and guest-registration flag restore on all exits; procedure-module callback drops and reacquires runtime lock around guest callout. Guest WNDPROC tags are preserved, not re-encoded. Native registration uses gateway with menu NULL because modern USER cannot load packed guest modules; retained original menu ownership is published only from completed original registration. Integer/name atom namespace uses USER/RTL semantics. Existing wow_class_client_fixture and address-owner/class-lifetime probes cover exact module, tags and rollback. No new contract defect identified. Unchanged.

Reviewed preimage SHA256 8a7212693ec0a9ee7dcd1c3a1f3ecb9c3504990b7f8f3a19fe1e30f52fb7c0fa. Current SHA256 8a7212693ec0a9ee7dcd1c3a1f3ecb9c3504990b7f8f3a19fe1e30f52fb7c0fa.

### 0166 src/compat/wow_class_words_binding.c

Final disposition: repaired and verified in P25. Validate optional class-comparison and retirement trace filenames and bound the class comparison message.

Final SHA256 2f664a579e04793b0eb1639a8def80fe246f76ede643cdd4f9b1df24100388f0. See [P25 delivery evidence](p25-result.json).

Initial audit evidence follows.

Reviewed all class metadata allocation/list/borrow/native import/guest projection/procedure exchange/query/removal units. sizeof(CLS) comes from original provider; words remain twoDWORDs. Original class list selection/lookup owns semantics; native USER supplies actual class atom and registration. Native standard registration is borrowed and never unregistered by metadata teardown. Storage references are distinct from live-window count; native removal precedes released guest-class page and list detach. CPD-like native tokens are validated via scoped native class registration/query then unregistered; no token kept beyond source lifetime. Guest/native callback identity is explicit. Selected WOW product is x86, so DWORD procedure values are intentional current ABI, not an unproven x64 truncation claim. Existing class_client, class_lifetime, procedure and creation-order fixtures apply. Unchanged.

Reviewed preimage SHA256 2560d16c1c576c26015af45124d366fc441d736251184872f664862f996a36d3. Current SHA256 2560d16c1c576c26015af45124d366fc441d736251184872f664862f996a36d3.

### 0167 src/compat/wow_cleanup_bindings.c

Reviewed provider bind, class/window procedure neutralization, projected parent tree and original cleanup transaction. Actual original cleanup/module-unload providers are registered at DLL startup. Before SetWindowLongA, native window process and exact retained storage are checked; this no-callout leaf does not send application messages. Parent hierarchy uses GA_PARENT rather than popup owner; only enrolled original objects are projected. entries has fixed65536 capacity (wow_user_object_bindings.h), so LOWORD(parent) indexing is not bounded by high-water last_handle and is valid. Original cleanup receives temporary tree, restored/cleared in __finally. Existing wow_cleanup_fixture and task lifecycle evidence apply. Unchanged.

Reviewed preimage SHA256 33ea930cdb0c44fce97842f1e51a88f2c0bceb15061da1a21aaa548e88e8cdcb. Current SHA256 33ea930cdb0c44fce97842f1e51a88f2c0bceb15061da1a21aaa548e88e8cdcb.

### 0168 src/compat/wow_client_dispatch.c

Reviewed complete extracted DispatchClientMessage. XP source identity is pinned in source comment to client.c/clmsg.c of fixed SP1 revision. It preserves the final WOW-tag versus native WNDPROC choice and full supplied parameters. Native USER has already handled timer route/activation/hook dispatch; repeating that outer machinery would be wrong. Caller retains WND and WOW words throughout synchronous call. No obsolete NT4 parameter shape found. Existing window-dispatch and class-procedure coverage applies. Unchanged.

Reviewed preimage SHA256 1e94eb394b4adce5448ea4bdd5f652110a89764b7d266313e51c77ae5e711c5f. Current SHA256 1e94eb394b4adce5448ea4bdd5f652110a89764b7d266313e51c77ae5e711c5f.

### 0169 src/compat/wow_clipboard_epoch.c

Reviewed entire atomic clipboard sequence/owner retire logic and wuclip.c consumer: called only after successful clipboard open. Current host Clipboard sequence is the native authority; unchanged serial skips retirement and same-process Win16 owners retain their handles. Foreign/no owner retires original WOW cache through W32EmptyClipboard. No fabricated clipboard content or unconditional lifetime clear. Existing wow_clipboard_epoch_fixture and native bridge tests apply; actual desktop access remains environmental and this read-only review does not claim a fresh transfer. Unchanged.

Reviewed preimage SHA256 19ff55dd7fdc40dd86a9e498a3bba823707b11dfa11c7547233da2a9b80f2142. Current SHA256 19ff55dd7fdc40dd86a9e498a3bba823707b11dfa11c7547233da2a9b80f2142.

### 0170 src/compat/wow_common_dialog_callback.c

Reviewed provider bind and all dialog callback wrappers. Actual original dialog, print setup and find/replace functions are registered in generated entry. Each callback enters task scope and exact USER borrow, refreshes current message state, and unwinds both under nested __finally. Persistent modeless find/replace resources bind owner before first hook reentry and receive resource-only WM_DESTROY even when dying app delivery is suppressed. This preserves guest GlobalFreeAll ordering, not a duplicate dialog lifecycle. Existing common_dialog_callback and task abort/cleanup fixtures cover this. Unchanged.

Reviewed preimage SHA256 59f82040128edccabb510ef353ddb675e65e2ec6ebd41b6b607e96e7f24dfbcc. Current SHA256 59f82040128edccabb510ef353ddb675e65e2ec6ebd41b6b607e96e7f24dfbcc.

### 0171 src/compat/wow_common_dialog_calls.c

Reviewed all macro-expanded public calls: color/font/open/save/find/replace/print. Original WOW owner supplies converted native structure; wrapper releases/reenters runtime around synchronous public API, preserving result/LastError through cleanup and exceptions. Modeless find/replace record returned HWND and omit unnecessary whole-graph publication; modal calls use normal native-call completion. No copied private COMMDLG layout in these leaves. Existing wow_common_dialog_calls_fixture and real dialog identity tests apply. Unchanged.

Reviewed preimage SHA256 5e257433e2bc445df889060e6fd73194858fd2206d0edbcfbbe9a1c620aa913e. Current SHA256 5e257433e2bc445df889060e6fd73194858fd2206d0edbcfbbe9a1c620aa913e.

### 0172 src/compat/wow_control_brush_bindings.c

Reviewed provider bind, retain, color callout and top-level brush invocation. Actual provider is original xxxGetControlBrush; native color service may reenter so exact WND allocations are retained beforehand. DC/message range follows XP NtUserGetControlBrush validation. Scope always releases after callback. HBRUSH is retained end-to-end; previously delivered I017 repair in outer original brush adapter is reused. No fresh signature discrepancy found. Existing wow_control_brush_fixture applies. Unchanged.

Reviewed preimage SHA256 d18a561d58584b30f7d09e292ca67c3a364350b07d443d57d7cf1384045ecbb0. Current SHA256 d18a561d58584b30f7d09e292ca67c3a364350b07d443d57d7cf1384045ecbb0.

### 0173 src/compat/wow_control_brushes.c

Reviewed full one-time borrowed system brush/owned gray pattern initialization. Prior S25 I001 has already changed WOW_EDIT_COLOR_COUNT to shared WOW_GDI_SYSTEM_COLOR_END+1; for XP this is COLOR_MENUBAR+1, covering31 colors rather than NT4's25. Arrays and init loop use that bound, and gray brush is separate. Borrowed GetSysColorBrush values are never deleted; sole owned gray brush has process lifetime so one task cannot invalidate another's DrawFrame. All initialization publishes after success. This is already repaired and verified work, not another open item. Unchanged.

Reviewed preimage SHA256 2ad62cc10bfa55ee37a8907320198c85765daef9a5f2ad7768e739f0fe39f023. Current SHA256 2ad62cc10bfa55ee37a8907320198c85765daef9a5f2ad7768e739f0fe39f023.

### 0174 src/compat/wow_control_draw_state.c

Reviewed provider bind, scratch creation/release, DrawState scope and bitmap selection ownership. Provider is original DrawStateW from generated entry; native DC/bitmap allocation replaces global scratch while original algorithm remains. TLS stack restores nested draw context. Exceptional callback restores viewport and frees only owned scratch; arbitrary callback selections stay borrowed. Original scratch-growth selection transfers the specific replacement bitmap ownership. Bitmap selection restored before deletion; shared gray brush is never deleted. Existing wow_control_draw_state_fixture covers resource/failure/reentrant cases. Unchanged.

Reviewed preimage SHA256 515f3fea6ccbeec3133e51e0210f95663796aca4dccd187815cc76d2bcf940b5. Current SHA256 515f3fea6ccbeec3133e51e0210f95663796aca4dccd187815cc76d2bcf940b5.

### 0175 src/compat/wow_control_rect.c

Complete CopyInflateRect compared to fixed XP Git object `a2f6d7c93aa4f11efc51147566d5961c59a8ef89:Source/XPSP1/NT/windows/core/ntuser/rtl/rect.c` lines52–62. Signature/body exactly match four coordinate assignments and TRUE return. Actual consumers are original combo.c, editsl.c and lboxrare.c. Historical OpenNT comment is not functional migration debt; no need replace identical algorithm or introduce checks absent from XP. Unchanged.

Reviewed preimage SHA256 1e25becfb243d7bcae9fc4b753951ea16a6f7535fd6b07c2e5e40f396f349ab6. Current SHA256 1e25becfb243d7bcae9fc4b753951ea16a6f7535fd6b07c2e5e40f396f349ab6.

### 0176 src/compat/wow_default_message_bindings.c

Reviewed provider bind/merge, INIT_ONCE initialization/failure reset and ready. Actual provider is InitMessageTables plus original merge/reset helpers bound in generated DLL entry. Original bitmap tables remain algorithm owner; native RegisterWindowMessageW("SHELLHOOK") supplies correct USER namespace without disturbing desktop taskman registration. Atom registration is last fallible step; failed initialization resets table and message, preserving error, and only NO_MEMORY is translated from exception. INIT_ONCE publishes complete immutable state before readers proceed. Existing default_messages and failure injection fixtures apply. Unchanged.

Reviewed preimage SHA256 1107785524ef2af5116abc8981091bf34e8479fab0974e63582b24b2c5fe87b0. Current SHA256 1107785524ef2af5116abc8981091bf34e8479fab0974e63582b24b2c5fe87b0.

### 0177 src/compat/wow_default_native_bindings.c

SHA3ecf23fc540e55e5dd972657b8cc69c0ab962cd50f7b4d5e86404e946948f776.
Covered find_nc_hit and CsSendMessage. Real original FindNCHit callers delegate native nonclient geometry to DefWindowProcW, not SendMessage into the same WNDPROC. Exact retained WND is borrowed before native call; native-call end executes in finally and restoration failure is not hidden. CsSendMessage admits only the original default-function ID with extra=0, then uses existing native DefWindowProc wrappers. Packed LONG hit-test coordinates and LONG result match selected x86 original call shape. No arbitrary FNID routing/private WND-as-HWND cast. Keep.

Reviewed preimage SHA256 3ecf23fc540e55e5dd972657b8cc69c0ab962cd50f7b4d5e86404e946948f776. Current SHA256 3ecf23fc540e55e5dd972657b8cc69c0ab962cd50f7b4d5e86404e946948f776.

### 0178 src/compat/wow_default_state_bindings.c

SHAec40dbe99b26966fd2f3eeeda14652a55e33bccce94906df06595878bd1bbda2.
Covered context capture and shell-message ensure. Captures only input fields needed by original branches: SPI_GETBORDER for nonclient geometry, system colors/gray brush for CTLCOLOR, device bit depth for scrollbar color policy. HDC released on all obtained paths. WOW_EDIT_COLOR_COUNT uses the already repaired XP color upper bound, not old25 entries. Shell initialization only accepts original NULL-window call and active scoped context; never registers a desktop-global task manager. Reentrant caller owns the snapshot. Keep.

Reviewed preimage SHA256 ec40dbe99b26966fd2f3eeeda14652a55e33bccce94906df06595878bd1bbda2. Current SHA256 ec40dbe99b26966fd2f3eeeda14652a55e33bccce94906df06595878bd1bbda2.

### 0179 src/compat/wow_default_window_bindings.c

SHA6921d4d51c7a57535095fc2ce1d74211f96a0dc719fae8bf814d3ad5eb3c49b5.
Covered immutable provider install, default control-color routing, invoke_default and whole default procedure scope. Registration binds original default-message body. Modern UI-state/IME messages go through native owner; retained WND is not misinterpreted as native IMEUI. WM_GETTEXT/LENGTH lock the exact borrowed name allocation, not a potentially reused HWND; unlock in finally. CTLCOLORSTATIC converts an original source WND into validated native handle only at native boundary. Stack context TLS restored on normal/exception return. No copied string conversion or new callback queue. Keep.

Reviewed preimage SHA256 6921d4d51c7a57535095fc2ce1d74211f96a0dc719fae8bf814d3ad5eb3c49b5. Current SHA256 6921d4d51c7a57535095fc2ce1d74211f96a0dc719fae8bf814d3ad5eb3c49b5.

### 0180 src/compat/wow_dialog_call_bindings.c

SHA6e981d76fb822e1fa563a7f9d45694fb74c46d7679bded11e5e64f73cfd7f007.
Covered pointer-word setter, system-menu call, thread-state operation, active/focus reset. UINT pointer-word is the selected x86 original PDLG carrier, forwarded only into retained client state. Menu/focus calls bracket native execution and restore in finally; no extra dialog notification is synthesized. Thread state operation has no application callout and keeps original flags/mask owner. Provider failure escalates rather than falsely acknowledging original VOID operations. Keep.

Reviewed preimage SHA256 6e981d76fb822e1fa563a7f9d45694fb74c46d7679bded11e5e64f73cfd7f007. Current SHA256 6e981d76fb822e1fa563a7f9d45694fb74c46d7679bded11e5e64f73cfd7f007.

### 0181 src/compat/wow_dialog_context_bindings.c

SHA773eb78728bac1ff33fdbf7aa981f24a58968187003d6bf0b63f09e1dd138cf6.
Covered capture/release, monitor lookup/cache and primary selection. Runtime/thread/process identity checked before snapshot. Class atoms copied from existing initialized task lifecycle; no second class registry. Native system preferences fill XP PUSIF_SNAPTO=2 and KEYBOARDCUES=0x20, confirmed against imported user.h:1229/1232; other UI flags come from edit capture. Optional font created only at final capture stage and deleted by release. Monitor nodes belong to current stack context and are freed together; returned MONITORINFO never survives it. Keep.

Reviewed preimage SHA256 773eb78728bac1ff33fdbf7aa981f24a58968187003d6bf0b63f09e1dd138cf6. Current SHA256 773eb78728bac1ff33fdbf7aa981f24a58968187003d6bf0b63f09e1dd138cf6.

### 0182 src/compat/wow_dialog_creation_binding.c

SHA9265aec93174b7445ad11ed4e2d93e00ad7363ffc781626e8398ea41de5263ec.
Covered install, call-scope enter/leave, server-create and modal wrapper. Actual create/modal providers are InternalCreateDialog and original DialogBoxIndirectParamAorW; original clres/dlgbegin retain parsing, sizing, children, WOWDlgInit and rollback. B only checks admitted flags and owns task/borrow/stack context. Failed enter unwinds already acquired scopes; successful call always restores previous dialog/default TLS and releases font/monitors/borrow/task. Cleanup task rejected from new creation. SCDLG mask values are shared declared flags, not guessed modern ABI. Keep.

Reviewed preimage SHA256 9265aec93174b7445ad11ed4e2d93e00ad7363ffc781626e8398ea41de5263ec. Current SHA256 9265aec93174b7445ad11ed4e2d93e00ad7363ffc781626e8398ea41de5263ec.

### 0183 src/compat/wow_dialog_finalization_binding.c

SHA41832d29a87b96ac5bcdd874bd731b004a1e17333711a6c9e33376fa0922d20f.
Covered immutable table, operation dispatch, dialog_entry, retained/native API selection, all directory/map wrappers, A/W WNDPROCs, default-message detection and EndDialog. Provider retains original DefDlgProcWorker/end/map/list/select/finalize/set-pointer bodies. Native unowned windows use real USER APIs; original client records are never cast into native dialog memory. Acquired binding provides full identity when HWND32 carrier is short; matching allocation retained across reentrant destruction. Cleanup allows only same-thread finalization, avoids initializing lookaside pool for failed creations, and does not query metrics for terminal paths. Finally restores context, releases words/borrow/task and retires native dialog procedure only on actual WM_NCDESTROY. Retained PDLG cleanup remains original worker responsibility. Existing scope-fault/lifecycle tests specifically cover this chain. Keep.

Reviewed preimage SHA256 41832d29a87b96ac5bcdd874bd731b004a1e17333711a6c9e33376fa0922d20f. Current SHA256 41832d29a87b96ac5bcdd874bd731b004a1e17333711a6c9e33376fa0922d20f.

### 0184 src/compat/wow_dialog_keyboard_binding.c

SHA29ea8afb581de0f2a23c7e23eb616d2fb49225516aef7d247cc44fdf1010b60a.
Covered install, common message scope and A/W entrypoints. Actual providers original IsDialogMessageA/W, not public API recursion. Task callback and retained borrow entered before context; failures undo earlier ownership. Original keyboard policy receives LPMSG synchronously; TLS/resources restored in finally. No key recording/replay implementation added; approved unsupported journal-hook boundary remains outside this file. Keep.

Reviewed preimage SHA256 29ea8afb581de0f2a23c7e23eb616d2fb49225516aef7d247cc44fdf1010b60a. Current SHA256 29ea8afb581de0f2a23c7e23eb616d2fb49225516aef7d247cc44fdf1010b60a.

### 0185 src/compat/wow_dialog_native_bindings.c

SHAe7b632792a04678e538f8fafa15a15468546839bd80486a008c5bcfdecc12eda.
Whole native_create_window boundary. Requires class atom and native readiness; resolves original short parent carrier through current-worker owned HWND identity before native creation. LARGE_STRING is converted through existing descriptor provider into a call-local native view, not cast as modern private USER layout. Returns original native creation result; no duplicate template parser/child creation. Keep.

Reviewed preimage SHA256 e7b632792a04678e538f8fafa15a15468546839bd80486a008c5bcfdecc12eda. Current SHA256 e7b632792a04678e538f8fafa15a15468546839bd80486a008c5bcfdecc12eda.

### 0186 src/compat/wow_dialog_procedure_bindings.c

SHAd95b5a1002dd6cd7533b0cea848e357b471f9c3800eee84c0701743ed14cbd7c.
Covered native_default, host initialize/call/notify/retire and terminal procedure. C_ASSERT LONG_PTR==LONG enforces selected32-bit slot shape. Initialization temporarily clears real DWL_DLGPROC so WM_NULL cannot generate extra application callback; saved opaque token restored even on unwind. Host call uses A/W procedure bridge, native notify substitutes for original application dispatch rather than duplicating it. Retirement clears procedure while HWND still valid; terminal WM_DESTROY consumes existing resource owner once, WM_NCDESTROY then permits native final cleanup. No second finalizer or retained native CPD ownership. Keep.

Reviewed preimage SHA256 d95b5a1002dd6cd7533b0cea848e357b471f9c3800eee84c0701743ed14cbd7c. Current SHA256 d95b5a1002dd6cd7533b0cea848e357b471f9c3800eee84c0701743ed14cbd7c.

### 0187 src/compat/wow_dialog_slots.c

SHAfe6e1a3d602ec4df0a216c4d29b6fb539746665b6cbc1646f07107b6189023fd.
Both get/set wrappers preserve native A/W slot semantics and original LONG ABI. Caller186 supplies selected x86 boundary and opaque token lifetime. No guest pointers, allocation or private native state. Keep.

Reviewed preimage SHA256 fe6e1a3d602ec4df0a216c4d29b6fb539746665b6cbc1646f07107b6189023fd. Current SHA256 fe6e1a3d602ec4df0a216c4d29b6fb539746665b6cbc1646f07107b6189023fd.

### 0188 src/compat/wow_dialog_state_bindings.c

SHAca666cfcfadf3d5748382c0916a3298bbb85e553cfbb2f896c5db0971a0da9e1.
Whole set_pointer. Validates retained original WND, then invokes actual C provider wow_original_dialog_set_pointer (dlgmgr.c:1542). That provider owns class extent/layout; B never passes PDLG to modern NtUserSetDialogPointer. Original ValidateDialogPwnd retains promotion/allocation decisions. LastError restored on success. Keep.

Reviewed preimage SHA256 ca666cfcfadf3d5748382c0916a3298bbb85e553cfbb2f896c5db0971a0da9e1. Current SHA256 ca666cfcfadf3d5748382c0916a3298bbb85e553cfbb2f896c5db0971a0da9e1.

### 0189 src/compat/wow_edit_call_bindings.c

SHA133a842158b098be20fffdc3ac40fc97976f5c0d53958738a3079f1a7677a1fd.
Covered state/FNID/extent provider installs and accessors; text set, double-click reset, private/native state change, style alter, client info, FillWindow and control-color calls. Actual tables use XP Set/ClearWindowState, WFWIN40COMPAT private state helper, FNID adapter and registered size; reuse I020/I022. Behavior-private compatibility bit stays in retained original WND; true native state/style setters refresh the same client state before original algorithm resumes. Client task flags derive from original task lifecycle rather than native TEB. Native text/paint/color calls use existing transition scopes, preserve failure/return semantics, do not create SendMessage alternatives. Caller-supplied native GDI handles remain native. Keep.

Reviewed preimage SHA256 133a842158b098be20fffdc3ac40fc97976f5c0d53958738a3079f1a7677a1fd. Current SHA256 133a842158b098be20fffdc3ac40fc97976f5c0d53958738a3079f1a7677a1fd.

### 0190 src/compat/wow_edit_conversion_bindings.c

SHA3d0b53ee41e5dafc414e61004db5b312b104dbdd2d280267d285222a52135c9b.
Covered conversion provider install and CsSendMessage. Table uses actual EditWndProcA/W, FNID_CALLWINDOWPROC and CPD_WND|encoding direction constants. Only exact opposite-encoding private operation is admitted; x86 C_ASSERT makes DWORD procedure width explicit. Native CPD token is class-owned, obtained through existing GetCPD provider then invoked via existing CallWindowProc bridge; do not free on HWND destruction or build another converter. Converted parameters are synchronous. Keep.

Reviewed preimage SHA256 3d0b53ee41e5dafc414e61004db5b312b104dbdd2d280267d285222a52135c9b. Current SHA256 3d0b53ee41e5dafc414e61004db5b312b104dbdd2d280267d285222a52135c9b.

### 0191 src/compat/wow_edit_entry_bindings.c

SHAdd867183dccbcd985d13c156593da8894b3ac0b4ac7343d9489dcff7caa4b63b.
Covered full capture, monitor helper, provider install/current, button wrappers, edit_entry and all canonical control routes, finalizer, caret callback/timer. Original display IC metrics, SYSTEM_FONT average dimensions and timer preferences are native input snapshots for original algorithms; DC/font selection restored and deleted. XP PUSIF flags match imported user.h:1230/1231/1234. Existing class atoms/registered indices used, not duplicated registration. Entry validates current WOW task and retained window owner, maps short HWND carrier to retained full identity, borrows graph and restores TLS in finally. Terminal paths avoid new metric/font acquisition; cleanup paths restrict ownership. Timer callback enters same scope and tests existing caret state before touching original list data. Actual provider table includes all original Edit/Combo/List/Button procedures and original caret readiness/finalize helpers; no old NT4 procedure-width or caller mismatch found. Keep.

Reviewed preimage SHA256 dd867183dccbcd985d13c156593da8894b3ac0b4ac7343d9489dcff7caa4b63b. Current SHA256 dd867183dccbcd985d13c156593da8894b3ac0b4ac7343d9489dcff7caa4b63b.

### 0192 src/compat/wow_edit_lookaside_bindings.c

Reviewed bind, ready and InitOnce callback. The actual provider is original gcsLookaside supplied by DLL process attach; original rtlinit/ntstubs retain allocation/free policy. Same-address repeat binding is accepted, different storage rejected, initialization failure propagates, success preserves LastError. Lock remains process-lifetime; no NT4 private queue/heap structure is substituted. No change required. Existing source checks: test/adapter-mvdm-host-out/wow/wow_edit_lookaside_fixture.c, including null, repeat and conflicting binding; original-control-globals target.

Reviewed preimage SHA256 7db36b4450f4d91c615f8b15dc68b7cfd45cd4f947824d8f1d4eb34926ee0f85. Current SHA256 7db36b4450f4d91c615f8b15dc68b7cfd45cd4f947824d8f1d4eb34926ee0f85.

### 0193 src/compat/wow_edit_native_bindings.c

Reviewed text capture, NtUserDefSetText and SyncSoftKbdState. DLL attach binds wow_original_text_capture: original LARGE_STRING remains interpreted by its original-layout provider, then converted into the independent descriptor used by the modern setter. The callback is initialized before guest entry and remains DLL-lifetime. Original imectl.c soft-keyboard conversion logic calls public IMM; no NT4 numeric syscall remains. No new defect identified; keep original SyncSoftKbdState behavior rather than speculatively changing its return contract. Coverage sources: wow_control_string_fixture.c and wow_dialog_native_creation_fixture.c exercise counted descriptors; wow_dialog_navigation_fixture.c covers native binding. No runtime rerun.

Reviewed preimage SHA256 7824eab683d63d680d3f44de1855c140de121cacb858e58aa69af6b48e4e6397. Current SHA256 7824eab683d63d680d3f44de1855c140de121cacb858e58aa69af6b48e4e6397.

### 0194 src/compat/wow_edit_state_bindings.c

Reviewed combo-info and finalize entry. cbSize validation, owned-state lookup and thread ownership precede original combo provider. Original provider is wow_original_combo_info in the registered control_entry_provider. Callback and borrow scopes are unwound by nested finally; acquired words are released before borrow retirement. Native GetComboBoxInfo fallback occurs only after scope release when original provider reports not-owned. Finalization delegates to registered original finalize, not a second state owner. No change required. Original control entry/drawing and dialog lifecycle fixture sources cover relevant providers; no new runtime claim.

Reviewed preimage SHA256 5a7ff1652dc38d5b416ce2bbf0c57a4d86038a7055b24b9945dc28b86f233169. Current SHA256 5a7ff1652dc38d5b416ce2bbf0c57a4d86038a7055b24b9945dc28b86f233169.

### 0195 src/compat/wow_edit_thread_bindings.c

Reviewed state-to-window-to-borrowed-thread lookup. Original control GETPTI is mapped to this numeric thread identity; it does not cast modern USER private storage to XP THREADINFO. It verifies borrowed state identity matches the caller's state and refuses missing thread, preserving LastError on success. Window-access implementation is supplied through DLL's original provider. No change required.

Reviewed preimage SHA256 6eeda7c99d98f18b919d37c2fc814ddc6d3339cd6473291cdac91253dc7aefba. Current SHA256 6eeda7c99d98f18b919d37c2fc814ddc6d3339cd6473291cdac91253dc7aefba.

### 0196 src/compat/wow_fonts.c

Reviewed GetHFONT, unrotated glyph temporary font selection/restoration, ETM result handling, full-path classification, add/remove/unload ownership. Reuse I028/P15 source and test evidence, including S24 allocation ownership repair. P15 records XP ntgdi/client/font.c remote-boot classification and checks native search, ETM and glyph boundaries; test fixture covers controlled failures and owner reference counts. No speculative NT4 debt remains in these reviewed units. Hash equality with P15 is checked below; runtime proof remains the existing receipt, not a rerun.

Reviewed preimage SHA256 da2e0f9c9f7f2b640d51a96787378e9800f9d8ec1e866ef9a37500d2225061dc. Current SHA256 da2e0f9c9f7f2b640d51a96787378e9800f9d8ec1e866ef9a37500d2225061dc.

### 0197 src/compat/wow_gdi_alias.c

Reviewed alias allocation, lookup, retirement and native deletion wrappers. Bounded 16-bit slot space reserves system-color pseudo handles and returns invalid native handle for an unknown nonzero slot rather than screen DC. Low two alias bits intentionally share original GDI mapping. Exclusive lock spans native deletion and only successful deletion retires aliases; LastError is preserved around unlock. Native CloseMetaFile result stays handle-shaped. No new XP ABI mismatch established. Relevant existing fixtures: test/compat/wow_gdi_alias_fixture.c and wow-dib-retirement target; worker and WOW consumers share the provider rather than host-pointer truncation.

Reviewed preimage SHA256 f4f86264d8f57a4e18425261e660cd86aac6087b84c4a647c4b6192fb7da447d. Current SHA256 f4f86264d8f57a4e18425261e660cd86aac6087b84c4a647c4b6192fb7da447d.

### 0198 src/compat/wow_hard_error.c

Reviewed bind and raise. Signature carries LONG status, ULONG count/mask/options and ULONG_PTR parameter elements, retaining pointer-width ABI. mvdm_standalone_worker binds ntvdm_present_hard_error before use; immutable callback lifetime is process-long. Missing provider returns STATUS_NOT_IMPLEMENTED, not a forged response. Native decoder/dialog own parameter interpretation. Existing wow-hard-error-decoder/request fixtures test actual downstream provider. No change required.

Reviewed preimage SHA256 21e47cf8f5bdb3b9b1d4cd20529db1e4c765f251cd55f208e22be8f311f6bb7e. Current SHA256 21e47cf8f5bdb3b9b1d4cd20529db1e4c765f251cd55f208e22be8f311f6bb7e.

### 0199 src/compat/wow_hook_callback.c

Reviewed provider registration, per-hook-type roots, WU32StdHookProc and all cleanup paths. Actual provider table binds original capture/restore/query and WowOriginalStdHookProc. CBT creation has veto default; creation enrollment is finished only after callback scope reconciliation, including failure; context is restored and borrow/task scopes released. Negative codes do not enroll callback roots. Root array bounds cover the enumerated HWND payload shapes. No new XP contract defect found. Journal record/replay is intentionally unsupported by user decision, not an incomplete item. Existing wow_hook_callback_fixture.c and task lifecycle fixtures cover boundary paths; no rerun.

Reviewed preimage SHA256 381d9e608f55d73193096cfce314e2157ab900a69857ce33d98fb8f57f5ef61d. Current SHA256 381d9e608f55d73193096cfce314e2157ab900a69857ce33d98fb8f57f5ef61d.

### 0200 src/compat/wow_hook_native_binding.c

Reviewed same-process hook module normalization and public SetWindowsHookExA call. Module is cleared only when callback and wrapper genuinely originate from the same loaded module and target thread is live in this process. Remote-thread, unknown module and all other cases retain native API validation. Opened thread handle is closed with LastError preserved; GetModuleHandleEx uses unchanged reference count and provider image lifetime already follows loaded DLL. No private kernel hook structure or obsolete service number. No change required.

Reviewed preimage SHA256 6d8ab3a6835e53ec868b46edc0bc18df16806b8a365c36a3b3db22d54403f43e. Current SHA256 6d8ab3a6835e53ec868b46edc0bc18df16806b8a365c36a3b3db22d54403f43e.

### 0201 src/compat/wow_icon_size.c

Reviewed GetIconInfo ownership, GetObject sizing, step/output validation and bitmap cleanup. The doubled color-bitmap height is intentional XP consumer ABI: btnctl.c:871–872 calls NtUserGetIconSize then divides height by two; mngrayc.c likewise expects mask-inclusive height. Mask-only icons already supply doubled bitmap height. Both allocated GetIconInfo bitmaps are deleted; overflow check precedes doubling. Existing wow_control_draw_state_fixture.c:130–143 checks this provider and invalid step/output. No change required; replacing return with display height would regress original caller.

Reviewed preimage SHA256 7e694ed17420361e9d0781873e9a1e8b81d17ea604c4c749f36597d21a153872. Current SHA256 7e694ed17420361e9d0781873e9a1e8b81d17ea604c4c749f36597d21a153872.

### 0202 src/compat/wow_idle_hook_binding.c

Reviewed immutable callback binding, direct TaskMan idle and installed native hook entry. Actual callbacks are original idle registration/separate-launch/foreground-idle implementations from DLL-entry bridge. Guest dispatch requires active runtime thread/task and registration; callback and borrow scopes unwind before native CallNextHookEx. Direct TaskMan invocation does not forward a native hook chain. No added queue, numeric syscall or journal emulation. Existing wow_idle_hook_fixture.c and task lifecycle tests cover entry ownership. No change required.

Reviewed preimage SHA256 b00173a29d4757bde81088ef915ba9b52ae41928344ebcbf8b03d4230faee3eb. Current SHA256 b00173a29d4757bde81088ef915ba9b52ae41928344ebcbf8b03d4230faee3eb.

### 0203 src/compat/wow_input_group_lifetime.c

Reviewed prepare/commit/release/retire and native-link lifecycle. Reuse P13 evidence: scratch labels represent original connectivity, modern USER32 owns actual queues. Prepare validates live same-process handles, distinct IDs and edge membership before original task commit; allocations are reserved before native attachment. Commit computes original fixed point, clears temporary pqAttach pointers, adds links before subtracting stale ones. Retire occurs in wow_user_task_lifecycle.c:1651 before native_thread handle close at1659, preventing recycled-TID detach. Failure is explicit fail-fast rather than reporting partial attachment success. No new defect confirmed. Existing wow_input_lifetime_fixture.c and P13 receipt remain applicable subject to recorded hash.

Reviewed preimage SHA256 95bd2427aded3c09dfe54dfce776dbc7ee841e0918a35afadff90645cc483602. Current SHA256 95bd2427aded3c09dfe54dfce776dbc7ee841e0918a35afadff90645cc483602.

### 0204 src/compat/wow_input_membership.c

Reuse I026/P13 checked XP extraction: zzzAddAttachment matches XP after newline normalization; zzzRecalc2 retains explicit current-thread argument and documented finite-provider exclusion of kernel notification/debug guards. Actual caller holds runtime lock; destroy_queue callback only decrements scratch reference count, cannot reenter or change list membership. Native attach runs after fixed-point traversal. Not a competing native queue implementation. No changes or repeated original-source audit needed; evidence/source hash checked below.

Reviewed preimage SHA256 a62f29ea477edeb807d51aefc863d4ee0125a3f97db69ec0cb4126b056c0fb76. Current SHA256 a62f29ea477edeb807d51aefc863d4ee0125a3f97db69ec0cb4126b056c0fb76.

### 0205 src/compat/wow_list_native_bindings.c

Reviewed named NtUserResetDblClk provider lookup. Original argument-free _ResetDblClk is bound to modern named BOOL syscall; no NT4 SFI number. INIT_ONCE publishes successful resolution, failures remain retryable with meaningful module/procedure errors. GetModuleHandle uses already-loaded win32u from USER runtime; no owned module handle to release. Actual lboxctl2 consumer and compat header binding preserve no-argument call. No change required; unsupported named provider returns failure instead of silently claiming reset.

Reviewed preimage SHA256 dd7ad8fa7c33a2e11e6b24dead0293cd9f2fa79be2501b1799283d7efbf9e396. Current SHA256 dd7ad8fa7c33a2e11e6b24dead0293cd9f2fa79be2501b1799283d7efbf9e396.

### 0206 src/compat/wow_menu_client_bindings.c

Reviewed full identity lookup, capture recursion, staged publication, created/borrowed ownership, destroyed-view retirement, refresh, native destroy and original cleanup callback. Tree capture bounds/count/overflow and cycle guard precede authoritative publication. New ownership records install only after page-domain publish succeeds; all staged allocations unwind on failure. Native DestroyMenu stays authoritative, RemoveMenu does not imply destruction; parent views are refreshed before dead child storage retirement. External borrowed trees retain last complete view on optional refresh failure; local/owned failures propagate. Shutdown checks all entries for live owners before releasing borrowed views. Production callers are wow_menu_native_bindings plus task lifecycle refresh/shutdown. Existing wow_page_domain_fixture.c covers whole-tree rollback, submenu publication before retirement, creation-failure cleanup and task-selected native destruction. No new XP production mismatch confirmed; no duplicated guest menu ownership introduced.

Reviewed preimage SHA256 2aabddae30090cd8138d94af82b1fb777452a2d29d3863edf1fa1bcf49b31293. Current SHA256 2aabddae30090cd8138d94af82b1fb777452a2d29d3863edf1fa1bcf49b31293.

### 0207 src/compat/wow_menu_native_bindings.c

Native creation/destruction/mutation, menu tree publication, GetMenu/SystemMenu, popup tracking, SetMenu and message refresh. Original WOW menu thunks use the binding; modern USER owns HMENU and calls out through the existing runtime scope.

Retain. Create failure destroys newly owned menu; mutation republishes native state; full handle resolution precedes native calls; runtime lock restoration is in finally. TrackPopupMenu preserves command-return numeric semantics. RtoL resolves the named win32u export rather than an XP syscall ordinal. Existing original-menu-thunk/resource, menu-index and edit-menu fixtures cover these related consumers. No speculative API replacement.

Reviewed preimage SHA256 332b8c737d8964c13b67126c7109124dd78942f13fb31091603ffb9267737843. Current SHA256 332b8c737d8964c13b67126c7109124dd78942f13fb31091603ffb9267737843.

### 0208 src/compat/wow_native_controls.c

Named modern win32u/gdi32/user32 operations used by retained USER control routines. InitOnce publishes a complete table; modern system timer has three native parameters, rejecting unsupported callback rather than casting the original four-parameter ABI.

Retain. x86 pointer assertion and exact native signatures are intentional current-host boundaries. GdiCleanCacheDC is not an omitted XP cache implementation: fixed XP windows/core/ntgdi/client/local.c:218 checks ALTDC then returns TRUE; actual wreldc.c release consumer uses the retained HDC path. Modern handle validation is not replaced with private XP tag decoding. Existing test/integration/fixtures/wow_native_controls.c and P14-result fixture evidence may be reused by owner.

Reviewed preimage SHA256 ffa03bab753354c418b48c97d2a30297e396ad50dfb5d9a5f1b742e458daba18. Current SHA256 ffa03bab753354c418b48c97d2a30297e396ad50dfb5d9a5f1b742e458daba18.

### 0209 src/compat/wow_native_dialog.c

Named modern 17-argument CreateWindowEx entry, focus/thread/window query and system-menu providers. Consumer wow_dialog_native_bindings.c checks wow_dialog_native_ready before calling create and captures the original LARGE_STRING explicitly.

Retain. Original 14-argument ABI is not cast to modern export. Native atom/title/version arguments remain separated; DS_CENTERMOUSE samples current cursor only at placement. Borrowed modules are not unloaded. Existing dialog-native creation/owner fixtures and guest dialog gates apply.

Reviewed preimage SHA256 6e6f4431d9a9b953908f11b0b5d28e6edb55d318f178e0e54fff28cb3db83855. Current SHA256 6e6f4431d9a9b953908f11b0b5d28e6edb55d318f178e0e54fff28cb3db83855.

### 0210 src/compat/wow_native_environment.c

IsGUIThread conversion/query and GetSystemInfo highest user address; used by current WOW native/control initialization.

Retain. No copied XP TEB offset or cached GUI flag. Conversion is followed by a real query so a nonzero numeric error is not treated as initialized. Incoming LastError preserved on success. No new XP gap.

Reviewed preimage SHA256 8d562eeb055143068d1cc58a0ae126fefb1c21a80d6c35b74e6462f07368896e. Current SHA256 8d562eeb055143068d1cc58a0ae126fefb1c21a80d6c35b74e6462f07368896e.

### 0211 src/compat/wow_ole_descriptor_binding.c

ACP lead-byte table plus immutable ConvertObjDescriptor provider. tools/build/wow32/templates/wow32-dll-entry-bridge.c:165 binds retained original conversion at process attach.

Retain. No duplicate OLE conversion engine or new memory ownership. Original conversion owns result allocation and failure semantics; provider registration rejects replacement. Modern ACP query supplies table data.

Reviewed preimage SHA256 1a769c97dd5286ac78bbdba61acb9365f3f83fb79b22ce025254b14a3b52dbd1. Current SHA256 1a769c97dd5286ac78bbdba61acb9365f3f83fb79b22ce025254b14a3b52dbd1.

### 0212 src/compat/wow_private_user_compat.c

Original default-message merge; resource icon/cursor creation via public USER; menu index search; immutable original CreateMenuFromResource provider.

Retain. WU32LoadMenu still performs Win16 template conversion; attach binds CreateMenuFromResource, preserving owner-draw packed guest values rather than parsing as native strings. Cursor/resource format uses fixed 0x30000, not expected application version. Menu validation precedes narrow-handle comparison. Existing wow_menu_index_fixture and original-menu-resource/thunk fixtures cover boundary behavior.

Reviewed preimage SHA256 cf1fc8efde82447b4cc26c483a442dc79ffaa126edfbd66cdcf0b44316e6e295. Current SHA256 cf1fc8efde82447b4cc26c483a442dc79ffaa126edfbd66cdcf0b44316e6e295.

### 0213 src/compat/wow_profile_native.c

Read-only registry provider for original profile consumers: section 10 Compatibility, 4 Desktop, 31 IME Compatibility. Rejects impersonated user, policy request and non-KEY_READ access.

Retain. Machine compatibility uses explicit native registry view; desktop remains current-user view. Original profile algorithm retained through callbacks (221); no synthetic compatibility defaults or new write policy. PMAP_DESKTOP in current bindings is 4. Existing task-profile fixture and user-profile observation cover actual supported consumers.

Reviewed preimage SHA256 f714406a395c304e94c0f5d7813bbef16c7c41b6985aa30faa444ccef45d630a. Current SHA256 f714406a395c304e94c0f5d7813bbef16c7c41b6985aa30faa444ccef45d630a.

### 0214 src/compat/wow_registry_binding.c

DWORD guest tokens to shadow-registry raw HKEY; serialized resolve/use, create/open publication, close, query/set/enumerate and shutdown.

Retain. Shared lock spans raw-key operation, so concurrent token close cannot retire parent in-flight. Publish failure closes newly created raw key; tokens are not reused on wrap. DLL bridge calls shutdown on explicit detach after W32DllInitialize. Actual WS32 registry interface retains shadow registry provider and root token convention. Existing registry-shutdown and embedding-root fixtures apply.

Reviewed preimage SHA256 b94913fb819a5b0a47c0ed8c78a94197b29cc0a70126bdcc9f45cac51dff15b2. Current SHA256 b94913fb819a5b0a47c0ed8c78a94197b29cc0a70126bdcc9f45cac51dff15b2.

### 0215 src/compat/wow_shared_clock.c

Allocate host clock page, publish ticks on dedicated thread, stop/join, then dispose; consumer mvdm_softpc_wow_page_domain.c allocates/maps/starts and stops before guest unmap and disposal.

Retain. Thread is actual concurrent timer publisher, not same-thread queue decoupling. stop keeps page alive through unmap; failed thread creation leaves stop handle owned for disposal. Existing wow_shared_clock_test.c explicitly covers stop, independent domains and failed-thread state.

Reviewed preimage SHA256 94a3e3757c496ba3526b7cfa0bccba2690eb8dfb0072e8cd109199181935adde. Current SHA256 94a3e3757c496ba3526b7cfa0bccba2690eb8dfb0072e8cd109199181935adde.

### 0216 src/compat/wow_shell_callback.c

Modern SHELL32 WOWShellExecute callback returns DWORD; original XP wshell callback returns WORD. TLS stack scope widens result and restores previous callback in finally.

Retain. Build wow32/CMakeLists applies WOWShellExecute binding to consumer; named host export owns execution. Nested and exceptional callbacks restore prior scope without independent scheduler. Existing shell callback probe and exception provider cover width/nesting/unwind.

Reviewed preimage SHA256 5db1de65fa20bb58b2c5196df8fa7584828411a21e82954a04093e733c01c195. Current SHA256 5db1de65fa20bb58b2c5196df8fa7584828411a21e82954a04093e733c01c195.

### 0217 src/compat/wow_standard_class_bindings.c

Original class classification/names/atoms supplied by immutable class_provider; native GetClassInfoEx verifies atom/name agree. Prepare imports borrowed native registrations, publish creates guest view, cleanup restores correct original procedures.

Retain. Attach provider uses retained GetStdClassNumber and original class helpers; original WALIAS-to-ICLS map includes XP dialog index17 and 23-atom view. Four native desktop classes deliberately excluded from process-control ownership. Prepare failure forgets imported borrowed records, does not unregister system classes. Existing lifecycle/class fixture coverage applies.

Reviewed preimage SHA256 e47935f3ab4be1e4e9554bac87d4e76b19c85f41ae83ea4005a5349fc79228fa. Current SHA256 e47935f3ab4be1e4e9554bac87d4e76b19c85f41ae83ea4005a5349fc79228fa.

### 0218 src/compat/wow_start_glass.c

ShowStartGlass named USER32 export; original client startup consumers.

Retain. Native USER owns foreground/startup state; no historical SFI ordinal, desktop polling or parallel state. Missing required provider is explicit integration failure. This is not evidence of a new XP contract mismatch.

Reviewed preimage SHA256 38315ab90b4134b5c8c86d9ac4d309f9fcc7e85f5df67629e67291430b1e3f8f. Current SHA256 38315ab90b4134b5c8c86d9ac4d309f9fcc7e85f5df67629e67291430b1e3f8f.

### 0219 src/compat/wow_task_cleanup_entry.c

Unadmitted current-task cleanup, async retirement, W32FreeTask boundary. DLL attach cleanup_provider binds wow_original_task_cleanup_uninitialized, wow_original_task_retire_async, WowOriginalFreeTask.

Retain. Original wkman cleanup remains actual owner; preparatory window retirement precedes original task resource free. Unsupported/unbound cleanup is not silently successful. ABI uses existing /Gz contract. Existing DLL-entry and task-lifecycle fixtures cover provider ordering.

Reviewed preimage SHA256 4a94c00bd6a8e9e2b4b3687bb223187659a96d562700165bdfa8e2afb55910f6. Current SHA256 4a94c00bd6a8e9e2b4b3687bb223187659a96d562700165bdfa8e2afb55910f6.

### 0220 src/compat/wow_task_event_binding.c

DuplicateHandle SAME_ACCESS plus NtQueryObject basic/type checks supplies retained native event instead of XP kernel object pointer. kernel/exitwin.c macro calls with a valid output address.

Retain. Required EVENT_ALL_ACCESS comes from actual original call in exitwin.c:79; no rights upgrade. Rejects non-event objects, closes failed duplicate, transfers successful reference to caller. Lack of public null-output tolerance is not a production defect because this internal consumer supplies storage.

Reviewed preimage SHA256 b711eef55c7323e687f1e5b69cedaaea968c4b464a68334c2e757d32fd519b54. Current SHA256 b711eef55c7323e687f1e5b69cedaaea968c4b464a68334c2e757d32fd519b54.

### 0221 src/compat/wow_task_profile_binding.c

Profile callbacks registered once at DLL attach; dispatch original string/int implementations, ignoring modern process parameter that is not original profile input.

Retain. provider binding precedes task execution in loader; two ordinary static slots are not modified concurrently after startup. Actual callbacks wow_original_task_profile/wow_original_profile_int retain original query algorithm. No duplicate registry/profile parser.

Reviewed preimage SHA256 9a9abbabf88ee98df7a8dde9c167fdb36936e49842574624d7d082d2ad5fa9c1. Current SHA256 9a9abbabf88ee98df7a8dde9c167fdb36936e49842574624d7d082d2ad5fa9c1.

### 0222 src/compat/wow_task_start_notification.c

Acquire lifecycle start attempt, synchronous supplied notification, complete in finally even on exception.

Retain. Consumer wow_user_registration_bridge supplies actual registration/lifecycle owner. Attempt completion retains error and one-attempt ownership; no queue or speculative successful admission. Existing lifecycle fixture lines1407–1433 covers failure/nesting/unwind.

Reviewed preimage SHA256 8d0a4eb70ccc280739b58b5ba7e94e2201583c7998d345ca0599c907902fe571. Current SHA256 8d0a4eb70ccc280739b58b5ba7e94e2201583c7998d345ca0599c907902fe571.

### 0223 src/compat/wow_user_borrow_scope.c

Final disposition: repaired in P24. Require a complete trace filename before attempting to open it.

Pre-repair audit evidence follows.

Scoped WND/CLS aliases, sampled exact-generation pins, callback save/restore, full-handle validation, graph transaction/publish and named-class getter; original dispatch/private getters consume it.

Core ownership retained: incoming pins consumed on every success/failure; graph refresh transfers exact-generation pins to outermost suspended scope before publication; callback restoration occurs before releasing aliases; unmatched required leave fails fast. Independent default-off trace path has a proven length-contract omission, below. Do not mark entire file delivered until corrected/validated or owner explicitly records scope.

Reviewed preimage SHA256 1d8b806646843f4e43f4ece478702d87563ac456e2d3f0771f82fde926398a26. Current SHA256 94fd6047783bf474b24c1db67b9ed6d5fa3f52b515f65934c348173c1f0bf561.

### 0224 src/compat/wow_user_discovery.c

Native USER discovery/enumeration and property callbacks publish full current handle identity before original WOW reads shared objects. Short handles resolved through existing published table.

Retain. Original callback and parameter survive synchronous native scope; no execution-owner inference from enumerated HWND. Failure stops enumeration with preserved error. EnumPropsEx adds only local callback context; original guest atom/string conversion remains upstream. Native non-handle LONG values are not transformed.

Reviewed preimage SHA256 92160a9e33fd3327ce85db94451f837fad5491d3201c3d24df47a29409499bc6. Current SHA256 92160a9e33fd3327ce85db94451f837fad5491d3201c3d24df47a29409499bc6.

### 0225 src/compat/wow_user_failure.c

Default-off retirement trace preserving LastError; fail-fast for irrecoverable native call/ownership restoration failure.

Retain. Existing required failure semantics prevent replay after native MSG consumption or USER mutation. Trace already checks nonzero length strictly below buffer capacity, providing the exact minimal model for 223. No new XP ABI gap.

Reviewed preimage SHA256 9fd254a5dc0cd5052fcc1baf81d769a75da7f06353019fa817421782eaae0787. Current SHA256 9fd254a5dc0cd5052fcc1baf81d769a75da7f06353019fa817421782eaae0787.

### 0226 src/compat/wow_user_message_bridge.c

Initialize real USER queue with non-removing PeekMessage; owner-thread check; receive only nonqueued sends; sync existing wake bit; wait uses NOYIELD; dispose bookkeeping.

Retain. Actual USER queue is used, not fabricated queue or second scheduler. Native-call scope releases/restores runtime lock around reentrant sends. Does not consume posted messages or WM_QUIT. Existing wow_user_message_bridge_fixture.c is the appropriate regression; not executed by this review.

Reviewed preimage SHA256 3d394b4559ccc488dcbd5d47bac229cb0f32250c5bf13d07cc95cb73a690b897. Current SHA256 3d394b4559ccc488dcbd5d47bac229cb0f32250c5bf13d07cc95cb73a690b897.

### 0227 src/compat/wow_user_native_extension.c

Provider is the static extension_provider in tools/build/wow32/templates/wow32-dll-entry-bridge.c: original kernel-resource classification, guarded callback, ICallProc32, multimedia CallProc32, yield and directed yield. Reviewed immutable binding, CallBack16 cleanup-resource admission, inline native-call macros and yields. Inline entry preserves inherited execution until arguments are copied; callbacks restore scopes in finally; actual guest algorithms remain original. No new XP contract mismatch established. Relevant fixtures: native execution/task lifecycle and original thunk boundaries.

Reviewed preimage SHA256 e71c3cc3277181dd8cb46ad4ae36bde46001b29fc7eb5da4f06a944df982a986. Current SHA256 e71c3cc3277181dd8cb46ad4ae36bde46001b29fc7eb5da4f06a944df982a986.

### 0228 src/compat/wow_user_object_bindings.c

Reviewed original GetFullUserHandle metadata bridge, narrow/full/public/owned HWND distinctions, graph-root collection, staged graph acquisition, one reacquisition on local sampling race, publication, cancel-adoption, retire, full and guest handle access. Original handle conversion obtains shared metadata rather than cleanup ownership; public reverse conversion requires exact published full generation. Root allocation bounded by handle-table extent; external observations cannot silently replace a still-live local generation. All fallible name/reference work precedes page-domain graph commit. Existing wow_page_domain_fixture covers publication rollback and generations; no new semantic repair required.

Reviewed preimage SHA256 3bfcee45a940fc0f608496c839a763987ff1bff92d6f5dc34b9d93ab691892cc. Current SHA256 3bfcee45a940fc0f608496c839a763987ff1bff92d6f5dc34b9d93ab691892cc.

### 0229 src/compat/wow_user_private_access.c

Reviewed get/set window/class procedures, native adoption, explicit guest/native tags, original extra-word access, class query/unregister. Opaque native CPDs remain native USER's property; only immutable owned entries decode to guest targets. Setting a native procedure never infers guest intent from address bits. WW/WC original storage is borrowed, not native private layout. Original setter failure cannot fall through to modern extra bytes. Class unregister retains runtime lock and original cleanup provider. No confirmed XP migration debt.

Reviewed preimage SHA256 215ad988de1006a7d6ade43d173c4a90676dd005efd11a539c72f717344a4454. Current SHA256 215ad988de1006a7d6ade43d173c4a90676dd005efd11a539c72f717344a4454.

### 0230 src/compat/wow_user_registration_bridge.c

Reviewed immutable provider validation, InitTask commit/retry and notification, registered input/output exchange. Actual original provider captures XP table; task_id low word is USER handle while full initialization_handle reaches original InitTask. Failed copied-view/notification retries do not initialize a second task. Shared page readiness precedes registration exchange. Four-argument cleanup remains the selected guest ABI, not a blind host-table rewrite. Existing init-notification fixture/P17 evidence covers retries/retirement; no new change required.

Reviewed preimage SHA256 840ddc67db214e8f1b92b1f88f6cdf1260e53279f0dbee3051ef1f32b134cfc1. Current SHA256 840ddc67db214e8f1b92b1f88f6cdf1260e53279f0dbee3051ef1f32b134cfc1.

### 0231 src/compat/wow_user_registration_state.c

Final disposition: repaired in P24. Validate trace path and formatter lengths, and bound the class-name diagnostic field.

Pre-repair audit evidence follows.

Reviewed all registration callbacks, lifecycle initialization, class registration, cleanup/module unload, full handles, yields/waits, startup window registration, A/W message wrappers and previous-procedure dispatch. Original registered provider remains authority; native/CPD versus tagged guest dispatch is explicit, borrow/execution scopes unwind and selected module cleanup does not retire THREADINFO.

Confirmed source-contract defect: all three trace helpers accept any nonzero GetEnvironmentVariableA return, including required length >= MAX_PATH. That outcome does not provide a usable terminated path; CreateFileA then consumes the invalid buffer. Minimal repair: capture length and reject zero or >= capacity before opening. Adjacent wow_user_thunk_scope.c already correctly does this.

Separate diagnostic bound: registration_trace_class formats arbitrary class-name text into line[192], casts sprintf_s negative result to DWORD, then if(bytes) passes it to WriteFile. A valid long class name can exceed that record capacity. Preserve signed formatting result, write only when positive; also inspect class-name atom handling at this helper's real registered_register_class call. Coordinated with /root/s25_order_029_050 to avoid duplicate fixes. Existing behavior when tracing disabled remains unaffected. No fix/test executed here; parent must integrate consolidated candidate and run its deterministic output-boundary test.

Reviewed preimage SHA256 b506df5f02ca3fee7f61c9612c163c946d947ed03b96e8950156e4cb56ae7db4. Current SHA256 679c85f62dce54f66347805653ce0ffba0269ed43e732bbdaa6fc766f06bd981.

### 0232 src/compat/wow_user_runtime.c

Reviewed InitOnce/SRW owner initialization, TLS binding/unbinding, enter/leave and callout restoration/context switch. Rejects duplicate/reentrant exclusive acquisition and wrong binding/thread; no scheduler/task policy introduced. Runtime pointer initialization and destruction are owned by session lifecycle. No new ABI mismatch.

Reviewed preimage SHA256 820bc8eb61d56e2ab7a8e41f82d519e947a0f3803dd14d1733f0244f54819539. Current SHA256 820bc8eb61d56e2ab7a8e41f82d519e947a0f3803dd14d1733f0244f54819539.

### 0233 src/compat/wow_user_session_binding.c

Reviewed host-context attach registration, per-thread binding/unbinding and explicit detach. Registration and current thread binding rollback together; terminal-exit flag scoped by finally. Detach first rejects other live producers, retains registration when lifecycle unbind/dispose fails, then unregisters. The owner must stop producers before detach; function does not invent a second join policy. No new fix required.

Reviewed preimage SHA256 efcccd61453ac9d230f47da7af3606cf43de819014dbc7dc18ce99b22476a476. Current SHA256 efcccd61453ac9d230f47da7af3606cf43de819014dbc7dc18ce99b22476a476.

### 0234 src/compat/wow_user_task_lifecycle.c

Final disposition: repaired in P24. Require a complete trace filename before attempting to open it.

Pre-repair audit evidence follows.

Read complete file: provider/static operations, original scheduler host ops, waits, client context/debug transfer, init/rollback, launch notification ownership, A/W queue retrieval, callback/native execution scopes, initial/native/scheduled publication, public USER wrappers, task/module cleanup, terminal window prepare/destroy and final dispose. Original taskman remains scheduling owner; runtime lock drops around native reentry, native waits retain only publication obligation, window generation is not inferred from sender identity. Original cleanup occurs before task carrier/native thread handle retirement. Journal hook recording/replay remains explicitly unsupported per user decision.

I032/P17 covers ShowStartGlass provider and lifecycle/notification fixture; reuse exact hash check below. P17 tests are not claimed to exhaust every function in this file. Remaining trace lifecycle_failure has the same oversized environment-path defect as231; included in coordinated diagnostic candidate, no speculative scheduler redesign. Existing lifecycle, input-group and page-domain fixtures cover these boundaries; no new runtime execution here.

Reviewed preimage SHA256 e9b7298428e1e390d00b68d57e28dd11c6f6264bfc2620a69dc6c3ec7fb3f16c. Current SHA256 e30cf8d20fba4ef588a776ec6becbb88457f1dd94997b042f1296bdb6a92e396.

### 0235 src/compat/wow_user_thunk_scope.c

Reviewed provider binding, native modal error call, exception delegation, bounded trace and original thunk invocation. Original dispatch owns exception policy; stack-local capture/restore retains nested modes and borrow finally. Trace count bounded2048, path rejects oversized result correctly, WriteFile checks positive signed size before converting; handle closes in outer finally with LastError restored. This is the reference for fixing adjacent diagnostic helpers, no change needed here.

Reviewed preimage SHA256 ed4b79a66e8feb69e0c92055c5df94e7dab219d88b6a5170f844e704688b3935. Current SHA256 ed4b79a66e8feb69e0c92055c5df94e7dab219d88b6a5170f844e704688b3935.

### 0236 src/compat/wow_window_capture.c

Reviewed native graph sampling, typed message/queue/return roots, bounded observation insertion and chain normalization. GetAncestor(GA_PARENT) correctly differs from GetParent owner fallback. Typed HWND payload roots exclude HMENU/HDROP/pseudo Z-order values. Local identity is rechecked by PID/TID, not claimed to lock the native desktop. Graph cycles caused by external observations cut only external links; local-only acquisition fails before commit and caller may reacquire once. No new XP contract defect found. Existing page-domain/native projection fixtures are relevant.

Reviewed preimage SHA256 50e6e9162d698eeb1e9670e7729d85a229984b54535fb614e336e9187be77c7d. Current SHA256 50e6e9162d698eeb1e9670e7729d85a229984b54535fb614e336e9187be77c7d.

### 0237 src/compat/wow_window_client_access_bindings.c

Reviewed original provider registration, style continuation, send-message bound borrow, original set/get extra-word paths and private-access failure classification. Real provider is original getset/layout functions bound by DLL-entry bridge. Only GWL_STYLE uses native style continuation; original ListBox guard remains before it. Callback-capable native send retains exact state allocation rather than reacquiring replacement HWND state. Failure to borrow owned private state is handled failure, not permission to write modern USER storage. No change required.

Reviewed preimage SHA256 a76f9d42e9d04433aa036014f0f001959610f8a7a4a76b8792364dba87dad343. Current SHA256 a76f9d42e9d04433aa036014f0f001959610f8a7a4a76b8792364dba87dad343.

### 0238 src/compat/wow_window_client_state_bindings.c

Reviewed bounded UTF16 title capture/growth, creation facts and allocation, enrollment-only promotion, validation/no-rip, context-help generation pinning, refresh and graph preparation. Original allocation receives declared class-extra extent with a safe minimum word; resource-only projections cannot acquire owned-control capability. Native title is captured without guest message callouts; failure does not publish partial state. Generation pins are released in finally, original invalid-handle NoRip preserves error only for that exact case. No confirmed migration bug.

Reviewed preimage SHA256 10cfe1107916b0ce82fb42645ddf7868b27b10862721196aa71e7de6c7343c21. Current SHA256 10cfe1107916b0ce82fb42645ddf7868b27b10862721196aa71e7de6c7343c21.

### 0239 src/compat/wow_window_creation_binding.c

Final disposition: repaired in P24. Require a complete trace filename before attempting to open it.

Pre-repair audit evidence follows.

Reviewed complete explicit/implicit CBT enrollment, native versus recovered control selection, reference transfer/rollback, observer/forwarding, class menu load timing, creation-scope matching, native A/W/counted-title creation, final cleanup and the three public creator shapes. Captured version/encoding/extra bytes precede first callback. Scope identity uses creator thread/module/class/application parameter; application parameter stays original. Downstream hook callouts drop runtime lock, hooks/TLS/references unwind even when finalizers raise. Original class-menu resource load tolerates original load failure but association failure cleans owned menu. No new creation algorithm issue confirmed. trace_creation has same oversized path guard defect as231; consolidated candidate required. Existing creation/dialog/menu rollback fixtures remain relevant.

Reviewed preimage SHA256 8928b794213d6acce9a48c1bee4362db5a3513bcdb50c71db16b3f81028d701b. Current SHA256 4fb15d82a8074ab8807a5f151fd26e47966d0262a8f6a7d1050a2b6c3f5b2bbf.

### 0240 src/compat/wow_window_graph.c

Reviewed finite copied-graph validator: unique low-word slots, exact full target identities, desktop restrictions and three functional graph cycle scans. Scratch array is temporary; caller supplies zeroed65536-entry index and complete link array. Does not impose parent/child symmetry that original creation/destruction legitimately violates. This validates copied representation, not native-desktop freshness. No change required.

Reviewed preimage SHA256 119231eda97d9483092273ae7b5d58577bc0276d6ede7d6e66ea6ca0580d98ba. Current SHA256 119231eda97d9483092273ae7b5d58577bc0276d6ede7d6e66ea6ca0580d98ba.

### 0241 src/compat/wow_window_procedure_entry.c

Reviewed x86-only immutable entry allocation, deduplicated target identity, code publication and reverse lookup. Native ABI entry inserts descriptor and tail-jumps to five-argument stdcall; saved return address is retained. Writable allocation becomes execute-read and instruction cache flushed before publication. Duplicate unpublished candidate frees its allocation. Published entries intentionally live for worker/provider lifetime because saved subclass predecessors remain callable; not a per-HWND registry. No new XP migration debt or additional state-machine proposal.

Reviewed preimage SHA256 5e805bb24609dd934597ef0c955a52607f8095aad66b8e12af780a0485e925c8. Current SHA256 5e805bb24609dd934597ef0c955a52607f8095aad66b8e12af780a0485e925c8.

### 0242 src/compat/wow_window_words_binding.c

Final disposition: repaired in P24. Require a complete trace filename before attempting to open it.

Pre-repair audit evidence follows.

Read complete1500-line ownership chain: resource callback consume, immutable creation facts/encoding, native property allocation, generation owner and reciprocal reference release, owned/resource-state promotion, current class/words access, staged scalar/graph publication, owner publish, final storage release, detach/terminal collection, terminal observer, cleanup procedure preparation, native/guest dispatch and native subclass adoption rollback. Provider supplies XP layout/algorithm details; property and generation refs preserve exact allocation through callback destruction/reuse. No fallible scalar refresh follows graph commit. Finalizers run outside publication lock; retired owners cannot clean a successor. Native adoption failure withdraws only adoption metadata, preserving preexisting observed generation. Existing page-domain, callback, class-address, dialog/control lifetime fixtures exercise these distinctions. window_trace repeats oversized environment path bug; consolidated candidate required, not yet repaired or tested here.

Reviewed preimage SHA256 7ee491b8a25902873df5314c222cc263f271fb80624927d24aa1cc1a52481396. Current SHA256 744076eaebabf75150e01a60ea85008ce034c02fc0156c1310375fafa4696428.

### 0243 src/compat/wow_worker_state.c

Single provider reads current compat_host_context state==ACTIVE. No F/session protocol knowledge or NT4 ABI; used by lifecycle wait failure boundary. No change.

Reviewed preimage SHA256 6f8a68bf81ca99c4feb3b864563417f11f4459093bdcc91a4370c9b6c412a8bf. Current SHA256 6f8a68bf81ca99c4feb3b864563417f11f4459093bdcc91a4370c9b6c412a8bf.

### 0244 src/compat/include/base_capture_heap.h

Declarations match current local heap owner CsrPortHeap and begin/end functions. Original allocator borrows heap; begin/end lifetime belongs to BaseClient connection and capture ownership. Reuse earlier66 base_capture_heap.c review; no new layout or policy. OpenNt spelling is not a reason to change ABI.

Reviewed preimage SHA256 0575e0f55493b6e11718fe99dce79406349f538271d2db53f197d75c4af51e8d. Current SHA256 0575e0f55493b6e11718fe99dce79406349f538271d2db53f197d75c4af51e8d.

### 0245 src/compat/include/base_classifier.h

Reviewed modern SDK includes, private symbol renaming, NT-path NtOpenFile boundary, image statuses including WIN32/WIN64, target platform constant, section information declarations and suffix globals. Original classifier remains policy owner; finite declarations do not implement a second PE parser. NtCreateSection and NtQuerySection use native pointer-sized HANDLE/object arguments; section layout separately declared. Reuse earlier classifier implementation review. Header origin comment mentions OpenNT but that alone is not production debt. No change.

Reviewed preimage SHA256 1387254b429d50d6bfb98b77173b53a55e86053eaa3012d6cc89b560a678fe08. Current SHA256 1387254b429d50d6bfb98b77173b53a55e86053eaa3012d6cc89b560a678fe08.

### 0246 src/compat/include/base_classifier_path.h

Declaration matches BOOLEAN NTAPI counted NT path converter with optional file-part and relative-name outputs; no structure copied here. Opaque _RTL_RELATIVE_NAME prevents obsolete size assumptions. Reuse reviewed provider/capture ownership, no change.

Reviewed preimage SHA256 b9b9f9ba31bf97d3081fa8e7b5be66ecad38ba132eab4ea61a05440a2cef1615. Current SHA256 b9b9f9ba31bf97d3081fa8e7b5be66ecad38ba132eab4ea61a05440a2cef1615.

### 0247 src/compat/include/base_client.h

SHA82ee4b167d999d73ebbbf262bf455d069b2f2e12cf18e29cc03ebab69ab19054.
Guard/includes, forward opaque CSR/BASE types, decode/state helpers, status constants, all CSR capture/call and BASE declarations, PPEB binding, Console handle and swprintf aliases covered. Reuse P7 exact XP parameter/convention proof. Actual CsrClientCallServer spelling maps explicitly to NtvdmBaseClientCallServer, preventing accidental host CSRSS transport. C1 vdm.c still interprets original message enum/sizes; B carries synchronous projection. PPEB maps to project-owned finite carrier, not native PEB cast. CONSOLE_HANDLE uses repaired modern/XP predicate; pre-ISO swprintf alias preserves original call ABI. Historical comments alone do not create debt. Keep.

Reviewed preimage SHA256 82ee4b167d999d73ebbbf262bf455d069b2f2e12cf18e29cc03ebab69ab19054. Current SHA256 82ee4b167d999d73ebbbf262bf455d069b2f2e12cf18e29cc03ebab69ab19054.

### 0248 src/compat/include/base_config.h

SHAd0a283c8582c5da4f9d35eafeabe03151dbda15ef28aa820218945b0d5112941.
Entire include/declaration closure. BaseGetVdmConfigInfo five arguments match XP vdm.c2404–2410 (P7). Caller-owned immutable config binding is imported; no registry replica or classifier introduced. Keep.

Reviewed preimage SHA256 d0a283c8582c5da4f9d35eafeabe03151dbda15ef28aa820218945b0d5112941. Current SHA256 d0a283c8582c5da4f9d35eafeabe03151dbda15ef28aa820218945b0d5112941.

### 0249 src/compat/include/base_console_handle.h

SHAbb3004d9c2f5b4449efcbcef5c4dff8c7aa3c39599d7d800a1354777776a6386.
Both declarations and attachment ownership contract reviewed. Predicate takes native HANDLE; adoption uses three native handles plus ULONG masks/counts and pointer arrays, never serializes pointers as tokens. Matches base_console_handle.c and actual BASE launch adoption. Failure leaves attachments for caller cleanup; no competing destructor declared. Reuse already repaired XP NEVERSET mask and handle adoption tests. Keep.

Reviewed preimage SHA256 bb3004d9c2f5b4449efcbcef5c4dff8c7aa3c39599d7d800a1354777776a6386. Current SHA256 bb3004d9c2f5b4449efcbcef5c4dff8c7aa3c39599d7d800a1354777776a6386.

### 0250 src/compat/include/base_interactive.h

SHAfd04604ec7bb20c3575b48d9fc00bd7d7eb9fd5d94ad5464298a097b25594712.
Local authentication scope, initialization/bind APIs and native token query declaration covered. LUID/BOOL records are trusted local process-state, not wire identity. NtUserTestForInteractiveUser default C convention matches selected B implementation and original winsrv exports caller; NtQueryInformationToken retains NTAPI/native ULONG lengths. Reuse ordered70 ownership and token validation. Keep.

Reviewed preimage SHA256 fd04604ec7bb20c3575b48d9fc00bd7d7eb9fd5d94ad5464298a097b25594712. Current SHA256 fd04604ec7bb20c3575b48d9fc00bd7d7eb9fd5d94ad5464298a097b25594712.

### 0251 src/compat/include/base_process.h

SHA36c41c85d6ec04d19c8d76b024bafd90f529d8a8c727eb6f2a11e4beb6341f1f.
Covered message/process views, original-record provider, registry and all registration/lookup/lifetime declarations. CSR records remain opaque; provider projects their actual fields, including ULONG_PTR capture offsets and HANDLEs. Registry lock/pins, caller serialization and borrowed original-record lifetime explicitly distinguished from owned duplicate process handle. RetainRegisteredProcess returns owned duplicate but does not promise registration stays live. Matches base_process.c and original record provider, reusing I034/I035/ordered71. Keep.

Reviewed preimage SHA256 36c41c85d6ec04d19c8d76b024bafd90f529d8a8c727eb6f2a11e4beb6341f1f. Current SHA256 36c41c85d6ec04d19c8d76b024bafd90f529d8a8c727eb6f2a11e4beb6341f1f.

### 0252 src/compat/include/base_request.h

SHAe13bdb7d522cc4510160f412290245025843fc27bbd7fb0ef511441dccdfe93c.
Four TLS request/message access and bind declarations. Opaque thread/message pointers are synchronous trusted local scope, restored by authenticated dispatcher; not wire identity. Matches base_request.c and base_service binding/unbinding. Keep.

Reviewed preimage SHA256 e13bdb7d522cc4510160f412290245025843fc27bbd7fb0ef511441dccdfe93c. Current SHA256 e13bdb7d522cc4510160f412290245025843fc27bbd7fb0ef511441dccdfe93c.

### 0253 src/compat/include/base_resource.h

SHA5ca369c37dfc00d97d3d0c5dfc993b6a5128b83e1fb6e56be98b8450269fca01.
Binding context plus Duplicate/Close callbacks and three public functions checked. Internal callbacks use their provider's C convention; original-facing wrappers preserve NTAPI. Native handle/pointer/ACCESS_MASK/ULONG shapes match implementation. Caller retains synchronous source-owned cleanup order and previous binding. Reuse ordered73 tests covering restoration and provider/native selection. Keep.

Reviewed preimage SHA256 5ca369c37dfc00d97d3d0c5dfc993b6a5128b83e1fb6e56be98b8450269fca01. Current SHA256 5ca369c37dfc00d97d3d0c5dfc993b6a5128b83e1fb6e56be98b8450269fca01.

### 0254 src/compat/include/base_resource_scope.h

SHA1e46d9974d5b75cb52fb57746d5aa48c9cc1e62824f8aeb380fd7e9bb8d594c9.
Receipt-route lock/table and complete resource scope layout, initializer and wait delivery declarations checked. Request/reservation/resident stores are borrowed under dispatch lock; worker is retained native handle. Receipt returned as uint32_t, not HANDLE or guest pointer. Native operation provider and queue ownership unchanged from base_resource_scope.c. Keep.

Reviewed preimage SHA256 1e46d9974d5b75cb52fb57746d5aa48c9cc1e62824f8aeb380fd7e9bb8d594c9. Current SHA256 1e46d9974d5b75cb52fb57746d5aa48c9cc1e62824f8aeb380fd7e9bb8d594c9.

### 0255 src/compat/include/base_server_native.h

SHA53010637a6ee1fffa8673c972c9a68955e73f5fce91fc9cb079f90bb53027145.
Covered CSR current-thread redirect, status constants, CsrValidateMessageBuffer, native event/token/duplicate/loader/SID declarations, equal-LUID/KdPrint macros and resource redirects. Selected original srvvdm sees authenticated bound request; CsrValidateMessageBuffer keeps capture offsets/layout in original provider. Native system interfaces retain NTAPI, pointer-sized HANDLE/PVOID/PHANDLE and ULONG byte counts. DbgPrint correctly variadic cdecl. OPENNT_BASE_NATIVE_RESOURCES distinguishes provider's true native calls from original client redirection, preventing recursion. No native private CSR transport is imported. Keep.

Reviewed preimage SHA256 53010637a6ee1fffa8673c972c9a68955e73f5fce91fc9cb079f90bb53027145. Current SHA256 53010637a6ee1fffa8673c972c9a68955e73f5fce91fc9cb079f90bb53027145.

### 0256 src/compat/include/base_stream.h

SHA39f9195960915302a8452d10bbd7bd75a36eb177f93e3c85614aa113aa3ec2fc.
Complete local stream binding and duplicate callback declaration checked. Original source/target native handles separate from generation-tagged receipt table; deliver returns uint32 receipt and revoke consumes it. Scope pins record stores, delivery journals before success. Wait events explicitly use separate owning binding. Matches base_stream.c callbacks and resource_scope initializer. Keep.

Reviewed preimage SHA256 39f9195960915302a8452d10bbd7bd75a36eb177f93e3c85614aa113aa3ec2fc. Current SHA256 39f9195960915302a8452d10bbd7bd75a36eb177f93e3c85614aa113aa3ec2fc.

### 0257 src/compat/include/base_transport.h

SHAdb3df572560d12442410a0ba6c5e95fdf6e5c801f696e3096994997b40aecac8.
Operation enum, synchronous request projection, command-state view, full11-function table and activation/observation declarations covered. Local enum is not an XP service ordinal; BaseDecodeVdmRequest checks actual original messages. Native status/wait/output pointers borrowed only for call, ULONGLONG DIRECT observation kept64-bit. Actual static transport in common/base_srv/base_rpc_client_launch.c589–596 binds after connection, reset unbinds. Reuse P7 all8-operation140-assertion source-identity evidence, not a new real RPC result. Keep.

Reviewed preimage SHA256 db3df572560d12442410a0ba6c5e95fdf6e5c801f696e3096994997b40aecac8. Current SHA256 db3df572560d12442410a0ba6c5e95fdf6e5c801f696e3096994997b40aecac8.

### 0258 src/compat/include/base_vdm_config.h

SHAba9e3a7e794a2a2378ae017d620f1cdec49fca9bf2b8687b06146a25d207b3d1.
256-byte config arrays, keyword macros, image length and four declarations covered. P7 confirms XP MAX_VDM_CFG_LINE and selected keyword semantics; these are immutable caller-owned package paths, not copied NT4 registry state. Original BaseGetVDMKeyword still owns selected32MiB setting in implementation. Keep.

Reviewed preimage SHA256 ba9e3a7e794a2a2378ae017d620f1cdec49fca9bf2b8687b06146a25d207b3d1. Current SHA256 ba9e3a7e794a2a2378ae017d620f1cdec49fca9bf2b8687b06146a25d207b3d1.

### 0259 src/compat/include/base_wait.h

SHA570edc9ebfcd40c1cf7e1851357b9ae2aad4cddb6da908982db7bfd623aa16ff.
Full wait binding and duplicate/close functions reviewed. Local event remains original record's owned HANDLE, remote uint32 receipt belongs to authenticated delivery provider. Callback signatures match base_wait.c and resource_scope dispatch. Later close must seed local_event from original record rather than manufacture another lifetime. Reuse ordered77. Keep.

Reviewed preimage SHA256 570edc9ebfcd40c1cf7e1851357b9ae2aad4cddb6da908982db7bfd623aa16ff. Current SHA256 570edc9ebfcd40c1cf7e1851357b9ae2aad4cddb6da908982db7bfd623aa16ff.

### 0260 src/compat/include/command_guest_directory.h

SHA81e420a7f75bcb72ed0caab9f24c7249c4ae6734579c713db7f47fb5d484f89a.
Two source-name redirects to registered clear/register_doswow services. Numeric segment/offset registration remains in B and original C directory layout consumer stays behind explicit provider, as checked101. Header defines no storage or alternate DOSWOW layout. Keep.

Reviewed preimage SHA256 81e420a7f75bcb72ed0caab9f24c7249c4ae6734579c713db7f47fb5d484f89a. Current SHA256 81e420a7f75bcb72ed0caab9f24c7249c4ae6734579c713db7f47fb5d484f89a.

### 0261 src/compat/include/command_native_child.h

SHAd4e5d2bf02f2713fd92c2ab737d718be6e0e9993bbac398fe69bafbb2b4b6f97.
All9 redirects covered: guest/host capture, handles, command/environment, replace/service-select, finish/abort. Actual implementation headers use underlying names, avoiding self-redirection. Abort intentionally shares finish cleanup; strings remain borrowed until that point. Reuse full104 capture/lifetime review, no separate launch engine. Keep.

Reviewed preimage SHA256 d4e5d2bf02f2713fd92c2ab737d718be6e0e9993bbac398fe69bafbb2b4b6f97. Current SHA256 d4e5d2bf02f2713fd92c2ab737d718be6e0e9993bbac398fe69bafbb2b4b6f97.

### 0262 src/compat/include/command_process.h

SHA36afb989d79e4b4a1123dec1a1c00f255725cb8525ddd9770c1986c16d86b239.
Entire child-request layout, synchronous start callback, binding/start and CreateProcess-shaped wrapper declarations covered. All native pointer-bearing security/startup/process/env/handle fields retain native widths; service enum is project metadata. Callback borrows request only on caller thread, product owns creation policy, success/error fields explicit. Matches actual command_process.c/command_services.c and F start provider. No asynchronous pointer escape or guest structure copy. Keep.

Reviewed preimage SHA256 36afb989d79e4b4a1123dec1a1c00f255725cb8525ddd9770c1986c16d86b239. Current SHA256 36afb989d79e4b4a1123dec1a1c00f255725cb8525ddd9770c1986c16d86b239.

### 0263 src/compat/include/command_process_binding.h

SHA157d34f88feaf9f26d0919e76c9e421780f04fb506a16a47ed6477eac582dc1c.
Both macro redirects and includes covered. Original cmdexec SetStdHandle/CreateProcess sequence remains intact while TLS child startup prevents process-global stream mutation. Existing wrapper declaration uses actual original cdecl binding rather than pretending to export Win32 stdcall CreateProcessA. Consumer imports matching redirected signature. Keep; ordered78/79 evidence applies.

Reviewed preimage SHA256 157d34f88feaf9f26d0919e76c9e421780f04fb506a16a47ed6477eac582dc1c. Current SHA256 157d34f88feaf9f26d0919e76c9e421780f04fb506a16a47ed6477eac582dc1c.

### 0264 src/compat/include/command_services.h

SHAef7ff202f72fbdb2c48b8305bf2d8e28d14f5164a99a43596720c3e1280d229b.
Service enum, complete15-function provider table, install/current and two stream helpers covered. Segment/offset uint16, physical/epoch/count uint32, guest standard streams ULONG3, ANSI counted _STRING output remain explicit. Original cmdXformEnvironment, dem_command_directory_instance and NTAPI RtlNtStatusToDosError registered in ntvdm-exe/command/source/mvdm_command_binding.c; CPU memory leases borrowed synchronously. The NTAPI RTL slot is correctly distinguished from internal C callbacks. Reuse full101–104 and ordered79. Keep.

Reviewed preimage SHA256 ef7ff202f72fbdb2c48b8305bf2d8e28d14f5164a99a43596720c3e1280d229b. Current SHA256 ef7ff202f72fbdb2c48b8305bf2d8e28d14f5164a99a43596720c3e1280d229b.

### 0265 src/compat/include/conapi.h

SHAc711378d6167dc42b7e64eebdf31a1083d4be730df62af67eeb0cad1a0b321fe.
Entire header covered, beyond I009's previously checked structs/registration: native CreateFile/type, backing-buffer creation/selection/close, pointer clipping/position/dialog, font/display, screen/input/text I/O, resize/viewport redirects; original selectors and legacy APIs. All declarations match compat console_services/console_compat/console_legacy/graphics implementations and pointer-bearing native SDK shapes. INT_PTR dialog abort/result parameter retains recent fault-dialog fix.

Additional pinned XP public/internal/windows/inc/conapi.h raw comparison: selectors1–7 match28–34; additional8+ are FE_SB-specific, not selected new operations to expose. InvalidateConsoleDIBits15–20, SetLastConsoleEventActive24–26, VDMConsoleOperation51–56, ShowConsoleCursor99–104, ConsoleMenuControl106–112, shortcuts358–365, ReadConsoleInputExW437–445/flags423–426 and WriteConsoleInputVDMW460–467 match current argument/result shapes. SetConsolePalette's UINT usage is ABI-equivalent32-bit DWORD here; current WINAPI matches actual modern provider/callers. Reuse I009 graphics/APPKEY/11-parameter RegisterConsoleVDM proof; fourth HANDLE/fifth reservedDWORD already repaired, not undone. Kernel hardware registration remains unsupported explicit boundary, not fabricated mapped hardware state. Keep.

Reviewed preimage SHA256 c711378d6167dc42b7e64eebdf31a1083d4be730df62af67eeb0cad1a0b321fe. Current SHA256 c711378d6167dc42b7e64eebdf31a1083d4be730df62af67eeb0cad1a0b321fe.

### 0266 src/compat/include/console_activation.h

SHA0ed67b781e4bb6d331f6a5c21a3a889596c8a1db29c08b28cec703ea3275c0e1.
Five-operation enum, endpoint/mouse/event/context/released-handle fields, invoke callback and two functions covered. Native resources borrowed under endpoint lock; synchronous provider bound for owning console-client lifetime. Released-pipe/peer state preserves failure cleanup ownership rather than extra activation queue. Matches console_activation.c and S24P5 already delivered synchronous handoff. Reuse ordered80 plus console client failure-injection evidence. Keep.

Reviewed preimage SHA256 0ed67b781e4bb6d331f6a5c21a3a889596c8a1db29c08b28cec703ea3275c0e1. Current SHA256 0ed67b781e4bb6d331f6a5c21a3a889596c8a1db29c08b28cec703ea3275c0e1.

### 0267 src/compat/include/console_bitmap.h

opaque owner and bounded description, top-down 32-bit DIB dimensions/stride/size and 256 palette entries. The map/mutex handles are duplicated for the consumer; producer mutation is synchronous under the painter mutex and cannot retain pointers or call IPC. Destroy requires stopped borrowers. `console_bitmap.c` and `test/app/console_bitmap_test.c` supply the corresponding owner/size contract. No NT4 private bitmap layout is exposed; retain unchanged.

Reviewed preimage SHA256 c7f11322c0e2aa19e368e1b81caac3bd7b4f4aac7da63c7d493c25a0cbfa4a9b. Current SHA256 c7f11322c0e2aa19e368e1b81caac3bd7b4f4aac7da63c7d493c25a0cbfa4a9b.

### 0268 src/compat/include/console_endpoint.h

local endpoint combines transport, one request lock, separate palette lock, staging tile and borrowed publisher/graphics/readiness/activation. Native pointers and CRITICAL_SECTION are strictly local, not transmitted in console_io. Producer request serialization and disposal ownership remain explicit. No XP ABI substitution or new repair needed.

Reviewed preimage SHA256 44710d23e620a6e2fafbf3cedbc19e768bb52a811e76c646f9069fbe9a6ba585. Current SHA256 44710d23e620a6e2fafbf3cedbc19e768bb52a811e76c646f9069fbe9a6ba585.

### 0269 src/compat/include/console_geometry.h

original calcScreenParams row selection uses midpoint thresholds for 22/25/28/43/50 rows. `console_activation.c` calls it for the return path; existing frontend geometry checks include 40→43. SHORT input and original threshold behavior match the selected path. No Windows-version special case or migration change needed.

Reviewed preimage SHA256 a4e57089408cfe33d0a6ba3ae49b00eee469ffafe82728e8fc36a9f0a3686c90. Current SHA256 a4e57089408cfe33d0a6ba3ae49b00eee469ffafe82728e8fc36a9f0a3686c90.

### 0270 src/compat/include/console_graphics.h

opaque graphics owner; publisher must attach before active use. Palette, cursor, update begin/end and asynchronous publication describe copied host presentation, not a guest GDI object. Actual implementation and `console_graphics_publication_test.c` cover this provider; no signature/lifetime discrepancy identified.

Reviewed preimage SHA256 a08124643d38441e8b0f8fe10f678dd7f04914cd73426183485f2621b58f224e. Current SHA256 a08124643d38441e8b0f8fe10f678dd7f04914cd73426183485f2621b58f224e.

### 0271 src/compat/include/console_grid.h

resize helper takes native HANDLE, COORD and SMALL_RECT, retaining selected row-preserving behavior. No truncated handle or NT4 private structure. Keep current provider contract; console client/frontend tests are relevant existing coverage.

Reviewed preimage SHA256 d6d2f662e15f1e35524b0168cbd45982c2a77ec81d27acc66a253fffc492cbd8. Current SHA256 d6d2f662e15f1e35524b0168cbd45982c2a77ec81d27acc66a253fffc492cbd8.

### 0272 src/compat/include/console_input.h

PC read expands five original records to up to forty scan transitions; tagged read carries explicit receipt counts/lists. DWORD count and INPUT_RECORD remain native Win32 shapes. Receipt identity is separate from guest input data. Existing console input batch/contract fixtures cover consumers. No new repair.

Reviewed preimage SHA256 fb3691d9733d6548d01fbd91c883bb70dcfafe546b3dbd63430c81825291c1d4. Current SHA256 fb3691d9733d6548d01fbd91c883bb70dcfafe546b3dbd63430c81825291c1d4.

### 0273 src/compat/include/console_io.h

version 32 wire protocol fixes request/reply prefix sizes at 112/120 and input record at 60 bytes with assertions. Local trailing data pointer is excluded from serialized headers. Explicit reserved/alignment fields keep x86/x64 compatible; 1 MiB message and 16 KiB tile limits are shared. `console_transport.c` sends only HEADER_BYTES, validates version/generation/size on replies; `frontend-base/channel.c` reads those same sizes and rejects reserved/oversized requests. Retired operation 38 is not reused. No native-pointer wire ABI defect identified.

Reviewed preimage SHA256 25f6c4860f8fbac2e12fba025a6c801036b8abe310f453b3cae4bda85a8703d8. Current SHA256 25f6c4860f8fbac2e12fba025a6c801036b8abe310f453b3cae4bda85a8703d8.

### 0274 src/compat/include/console_mouse.h

dedicated tag 0x8003 and 16-byte frame mouse record separate normalized frame input from INPUT_RECORD. Modifier validation rejects unknown bits then delegates geometry/action validation to the mouse-record provider. Existing relative-mouse and input fixtures exercise actual consumers. No change.

Reviewed preimage SHA256 e47fef4eda292da4c45e1265f594162ed6d2b1ea3eaaa87353ac5b736c4f9e14. Current SHA256 e47fef4eda292da4c45e1265f594162ed6d2b1ea3eaaa87353ac5b736c4f9e14.

### 0275 src/compat/include/console_services.h

selected waits, input codepage/layout/title, handle classification, palette and prepend-tagged-input declarations use native types and explicit tri-state window query. Receipt arrays do not become guest pointers. `console_services.c` and console input tests supply implementation evidence. No obsolete private XP syscall ABI is promised.

Reviewed preimage SHA256 5b94e65ad9e6ebb7f4bcb08971767806e6fbec440ba79c67f379fef8488b2edd. Current SHA256 5b94e65ad9e6ebb7f4bcb08971767806e6fbec440ba79c67f379fef8488b2edd.

### 0276 src/compat/include/console_text.h

original text producer exposes update/configuration functions, not frontend or guest storage. `console_text.c`, console_text_producer and softpc_text_video tests are existing provider evidence. No signature or ownership mismatch found.

Reviewed preimage SHA256 796cdb99f0421d177761370b9040302933ac64a3d563ce455404328fbf210039. Current SHA256 796cdb99f0421d177761370b9040302933ac64a3d563ce455404328fbf210039.

### 0277 src/compat/include/console_title.h

narrowly maps selected ANSI Get/SetConsoleTitle calls to local Mvdm wrappers with matching argument/return shape. ANSI remains intentional for those original call sites; this is not a Unicode native API façade. No change.

Reviewed preimage SHA256 2b001352d71b49a322ba12db8372932526bdf289e0f69661422f756c83634306. Current SHA256 2b001352d71b49a322ba12db8372932526bdf289e0f69661422f756c83634306.

### 0278 src/compat/include/console_transport.h

borrowed pipe/peer/cancel/failure handles distinguished from owned OVERLAPPED event and reply storage; dispose requires quiescence. Generation/sequence/failure/video serial are fixed-width DWORDs. Exchange allows server errors without poisoning transport; call supplies ordinary request/reply semantics. Actual source serializes only console_io prefixes and validates replies. Existing console_channel_lifetime and console_client fixtures are reusable. No NT4 handle-width or ownership discrepancy.

Reviewed preimage SHA256 6f18b20e57194d0fa418711fe9bc1f54cb6598f64ef7b93b4a008e88acbc2194. Current SHA256 6f18b20e57194d0fa418711fe9bc1f54cb6598f64ef7b93b4a008e88acbc2194.

### 0279 src/compat/include/console_video.h

copied top-down DIB description and text-frame format; text carries fixed font banks and explicit cursor metadata, not an original kernel screen-buffer pointer. Configuration changes palette/font without independently switching mode; frame serial is nonzero. Text/graphics producer tests and frontend video receiver are relevant. No new repair.

Reviewed preimage SHA256 6461df29dfb40080527d689553bc5f581ee5af6429e15e6d3530132c68032f5e. Current SHA256 6461df29dfb40080527d689553bc5f581ee5af6429e15e6d3530132c68032f5e.

### 0280 src/compat/include/console_video_buffer.h

pending versus committed frame storage supports receive validation before publication. Begin/stage/commit/abort and serialized-caller requirement retain failure rollback; disposal owns local allocations. This is an actual frame transaction, not a redundant task state machine. `frontend-base/video.c` and `test/frontend-base/video_test.c` are matching consumers/tests. No ABI change needed.

Reviewed preimage SHA256 a9970739f51cf310674042acf9ba8d14f63b253352b8807831cceee1d1cdc9e5. Current SHA256 a9970739f51cf310674042acf9ba8d14f63b253352b8807831cceee1d1cdc9e5.

### 0281 src/compat/include/dem_restart_hint.h

directory restart hint retains ULONG index/length and bounded WCHAR name; FILE_BOTH_DIR_INFORMATION remains the caller's original native declaration. `dem_restart_hint.c`, DEM search use at restart/store sites and ntioapi_facade_test demonstrate actual selected use. No pointer-width truncation or missing terminator contract found.

Reviewed preimage SHA256 8212ded52ea1b495279ca92e94724e649063683f50962e321459579ba50fdf6b. Current SHA256 8212ded52ea1b495279ca92e94724e649063683f50962e321459579ba50fdf6b.

### 0282 src/compat/include/dpmi_host.h

PROCESS_LDT_INFORMATION contains ULONG Start/Length and LDT_ENTRY[1], matching XP selected nti386 layout. Four debug/protected-mode mappings route through current service binding. No alternate LDT layout or NT4-only field retained.

Reviewed preimage SHA256 18bc4b9f2bf45ac3791ff1dff0d3640e4ecf381b2f5258eab364855bc6b75b00. Current SHA256 18bc4b9f2bf45ac3791ff1dff0d3640e4ecf381b2f5258eab364855bc6b75b00.

### 0283 src/compat/include/dpmi_services.h

four narrow callback signatures preserve debug context/read-debug-register and protected-mode return shapes. `dpmi_services.c` checks every function, publishes once with InterlockedCompareExchangePointer, accepts identical registration and rejects replacement. `ntvdm-exe/softpc/mvdm_dpmi_binding.c` installs static providers before use. debug_register_binding_test covers invalid/repeated/conflicting bindings. No callback lifetime issue identified.

Reviewed preimage SHA256 7478598ae29ba278be0a0e2e8d0c97877ac10507b875cd3ad071c51cda81ed64. Current SHA256 7478598ae29ba278be0a0e2e8d0c97877ac10507b875cd3ad071c51cda81ed64.

### 0284 src/compat/include/guest_environment.h

bounded ANSI MULTISZ contract deliberately matches guest environment, not native Unicode registry strings. Root projection returns process-heap storage with spare terminator and no host environment mutation; initial projection uses documented CRT ownership and preserves input on failure. `guest_environment.c`, guest_environment_test and softpc_wow_boot_environment_fixture provide selected consumer evidence. No new issue.

Reviewed preimage SHA256 0430abe52d94979274ded7e4589b303d70187b8168a08993c779ff731dd1515a. Current SHA256 0430abe52d94979274ded7e4589b303d70187b8168a08993c779ff731dd1515a.

### 0285 src/compat/include/guest_location.h

numeric segment/offset location and explicit validity; mapped bytes exist only in opaque lease lifetime. VM acquire accepts actual numeric CB_High_Linear, not a native pointer or guessed VM identity. `ccpusas4.c` owns acquire/release and DEM uses commit false/true explicitly. C++ linkage guard is present. No ownership or XP address-width discrepancy.

Reviewed preimage SHA256 271dc2828374365b9f636c92665663f15e314e8708d0b1fae2567c74c52c2eb4. Current SHA256 271dc2828374365b9f636c92665663f15e314e8708d0b1fae2567c74c52c2eb4.

### 0286 src/compat/include/guest_memory_access.h

explicit cdecl and conditional import annotations for byte-copy and lease services; 32-bit guest addresses/counts are deliberate independently of native pointer width. Chunk-copy partial-commit behavior is documented, so callers cannot assume full rollback after prior chunks. CCPU provider and redirector/WOW leases match these shapes. Existing guest memory coordination/redirector fixtures apply. No change.

Reviewed preimage SHA256 cacc14ac08ab6852d6dd98e37c5695f838148ee612f4e1abb0f08eba34556658. Current SHA256 cacc14ac08ab6852d6dd98e37c5695f838148ee612f4e1abb0f08eba34556658.

### 0287 src/compat/include/guest_memory_address.h

selected effective-address API uses uint16 selector, uint32 offset/result and cdecl. Actual C consumers match provider width; USHORT/ULONG spelling in the original-facing declaration has equivalent MSVC Windows ABI. Absence of an extern-C wrapper is not a defect in these actual C consumers. No speculative C++ expansion or duplicate algorithm introduced.

Reviewed preimage SHA256 bb4386a5017bdf0fc3c1c42de02634d510802a9fae41f288d18adf2e16904076. Current SHA256 bb4386a5017bdf0fc3c1c42de02634d510802a9fae41f288d18adf2e16904076.

### 0288 src/compat/include/guest_memory_lease.h

eight local slots, explicit epoch/active fields, bounce ownership and an SRW-sized local lock. CPU thread owns slot operations; shared copy lifetime excludes retirement. prepare/publish is synchronous and discard handles unpublished allocation rollback. `ccpu_guest_memory_copy` owns actual SAS access. Existing guest_memory_lease_boundary and session lease fixtures cover selected lifetime; no guest layout copied into a native pointer field.

Reviewed preimage SHA256 8e75984ad6f0818ec27dd41ce2c352966d9721576117a0003472d0311d1841a9. Current SHA256 8e75984ad6f0818ec27dd41ce2c352966d9721576117a0003472d0311d1841a9.

### 0289 src/compat/include/guest_memory_types.h

opaque lease and READ/WRITE flags only. It does not define hidden NT4 memory-manager structures. Provider validation recognizes these flags; keep unchanged.

Reviewed preimage SHA256 53e2e511d48505cefba97e8b8b730e6de73549812a5b95b729fc52f7ccbb2509. Current SHA256 53e2e511d48505cefba97e8b8b730e6de73549812a5b95b729fc52f7ccbb2509.

### 0290 src/compat/include/host_context.h

local context, not wire/guest memory. Product owner controls state/epoch; cleanup resources are distinct from borrowed endpoint, memory and mouse. Thread hooks have bounded registration and detach-before-dispose; escape borrows initiating stack/result only until disarm. Text snapshots copy out storage. host_context.c and session/standalone cleanup fixtures are existing implementation evidence. No request completion identity is reintroduced here and no new XP ABI defect found.

Reviewed preimage SHA256 e19ea03a96335e6179e11054a04e26f502199efc2fc44d1cb53f0ad252134eb3. Current SHA256 e19ea03a96335e6179e11054a04e26f502199efc2fc44d1cb53f0ad252134eb3.

### 0291 src/compat/include/input_readiness.h

readiness lock and event handles are initialized/owned by worker input watch. `worker-base/input_watch.c` creates auto-reset rearm/manual-reset wake, duplicates source under the lock, joins thread before closing events/deleting lock; compat acknowledgement serializes ResetEvent/SetEvent and returns real failures. `console_services.c` also calls this acknowledgement. Borrow lifetime and signatures agree. No new repair.

Reviewed preimage SHA256 27077c185de84ce3e1642e83ea011e0b9b7a95da91330ee79b246e5435367c50. Current SHA256 27077c185de84ce3e1642e83ea011e0b9b7a95da91330ee79b246e5435367c50.

### 0292 src/compat/include/invalid_virtual_instance.h

Unsigned-long NIDDB identity, noreturn failure. base/bios/virtual.c:826 calls compat invalid_virtual_instance.c; implementation raises noncontinuable fail-fast and aborts.

Retain. This is a modern broken-owner boundary, not an XP public API to rename. Declaration and definition match; stale ID cannot continue to select a device.

Reviewed preimage SHA256 b0372575ac5f416762a077fd76c084cae6b113eb5817959aa9252cf38db2685b. Current SHA256 b0372575ac5f416762a077fd76c084cae6b113eb5817959aa9252cf38db2685b.

### 0293 src/compat/include/monitor_context.h

Opaque original TIB plus synchronous printer view. mvdm_vdm_tib.c stores immutable provider; dpmiint.c supplies mvdm_original_monitor_provider; standalone worker binds before execution.

Retain. No duplicated XP TIB layout in this header; native HANDLE and pointers remain host-local. pNtVDMState intentionally binds current user-mode state storage, not an NT4 hardcoded address. Printer close remains original provider.

Reviewed preimage SHA256 0a0634d74dd468facecffd0dc03a7a9eb0487d42f0e1fda18f5677ea266a4c80. Current SHA256 0a0634d74dd468facecffd0dc03a7a9eb0487d42f0e1fda18f5677ea266a4c80.

### 0294 src/compat/include/mvdm_command_guest_directory.h

Register/clear DOSWOW guest location and query directory instance as numeric linear address/byte count. mvdm_command_guest_state.c implements; COMMAND services binding and demgset.c register; mvdm_vm_bridge queries.

Retain. Segment/offset remain 16-bit, resolved linear/count 32-bit; no guest address converted to host pointer at this interface. Lifecycle belongs to retained command state.

Reviewed preimage SHA256 9b4c63f231b9086a707c01139c9163deb39895e975b19ea5b294368cf7e33d91. Current SHA256 9b4c63f231b9086a707c01139c9163deb39895e975b19ea5b294368cf7e33d91.

### 0295 src/compat/include/mvdm_command_launch.h

Owned prepared command request; host and guest conversion entries. mvdm_command_launch_request.c and mvdm_command_launch.c implement; VM ingress supplies captured current VM and default local handles.

Retain. Double-NUL environment capacity is explicit; prepare copies borrowed text and duplicates streams before return. Start policy intentionally absent; no old XP API falsely represented by this project-owned request.

Reviewed preimage SHA256 5cf4306c3d775ccecc533cdefbdf2429a8a4abbdb61dcdedb26ffc4be96e911f. Current SHA256 5cf4306c3d775ccecc533cdefbdf2429a8a4abbdb61dcdedb26ffc4be96e911f.

### 0296 src/compat/include/mvdm_command_launch_request.h

Private request storage of copied command/environment/directory, three native handles, selected service and one-shot started flag.

Retain. F command_process_compat.c claims start via InterlockedExchange at line243; B prepare/destroy owns allocations/handles. Does not turn inner EXEC observation into completion authority. Same header used by both producer/consumer.

Reviewed preimage SHA256 0ab3c2426c1bf5b6edca2031ce880ff3bc474a5bc019b14fa305a61dd0f6ee92. Current SHA256 0ab3c2426c1bf5b6edca2031ce880ff3bc474a5bc019b14fa305a61dd0f6ee92.

### 0297 src/compat/include/mvdm_command_native_child.h

Original command snapshot seam: guest segments, host alternate command, original ULONG standard tokens, synchronous VM capture, borrowed view and destruction.

Retain. Existing COMMAND worker still owns process/wait sequence. View distinguishes 32-bit guest tokens from native HANDLEs; explicit branch service avoids parsing program name. Mutable source is captured before detached use. Historical OpenNT wording is not itself an XP debt.

Reviewed preimage SHA256 2f4425c5cec386bef8ce704a733762cd72fd50a098fde873eb596acdbe577975. Current SHA256 2f4425c5cec386bef8ce704a733762cd72fd50a098fde873eb596acdbe577975.

### 0298 src/compat/include/mvdm_command_text.h

ANSI_STRING conversion result and explicit RtlFreeAnsiString ownership. Actual implementation is mvdm_command_launch.c:37, not a guessed same-named source file.

Retain. Original environment conversion is reused, NULL inheritance preserved, outputs cleared on failure. No process creation or execution-owner transfer in this text API.

Reviewed preimage SHA256 41a5df0243031ebb218cbe0d51318842f1d861e35f4aa910da0cd7929c42037b. Current SHA256 41a5df0243031ebb218cbe0d51318842f1d861e35f4aa910da0cd7929c42037b.

### 0299 src/compat/include/mvdm_cpu_access.h

Immutable CCPU/SAS/debug/register/ICA and guest lease operations. ntvdm-exe/softpc/mvdm_dpmi_binding.c explicitly initializes table with c_get*, xtrn2phy, c_sas*, host_DelayHwInterrupt, VDD/EOI and guest-location functions.

Retain. Read actual positional initializer against field order and widths; cdecl original callbacks remain explicit. MVDM_CPU_ACCESS_USER=2 maps existing PG_U contract; CPL3-only use already fixed in P23. Raw pointer views are synchronous CPU-owner borrows; no copied descriptor engine.

Reviewed preimage SHA256 cb3588b1426834227b1f876e4f40f9c1f50b19ab532cf870e303cecd0437d355. Current SHA256 cb3588b1426834227b1f876e4f40f9c1f50b19ab532cf870e303cecd0437d355.

### 0300 src/compat/include/mvdm_cvidc_vector_binding.h

Two void binding entries for selected original generated C-VID vectors; ev_glue.c defines and invokes mvdm_cvidc_bind_vectors.

Retain. Private paired video composition, not external XP API or new table algorithm. No data layout crosses header.

Reviewed preimage SHA256 3efd20a777331338a0657a81a7ded9deac0efa9b7bcc71e55d959611d2d2ae7c. Current SHA256 3efd20a777331338a0657a81a7ded9deac0efa9b7bcc71e55d959611d2d2ae7c.

### 0301 src/compat/include/mvdm_firmware.h

C/C++ callable bounded ROM resource copy returning byte count. mvdm_firmware.c supports bios1/bios4/v7vga fixed identities; original nt_rez.c guards positive maxsize before invoking.

Retain. Caller buffer capacity checked before memcpy; GetModuleHandle/FindResource supply immutable embedded data. No speculative file-search fallback or guest firmware modification. long remains Windows 32-bit as provider.

Reviewed preimage SHA256 c07a4b3e9c95306292d5b94a01477ad8a3d8b38db69753bae4a17d0f0f360808. Current SHA256 c07a4b3e9c95306292d5b94a01477ad8a3d8b38db69753bae4a17d0f0f360808.

### 0302 src/compat/include/mvdm_keyboard_history.h

Receipt metadata alongside original key ring, exact event origin and bounded pending selection. nt_event.c/keyba.c use tags; console_compat/legacy expose receipts.

Retain. uint64 origins are project transport metadata, not XP KEY_EVENT_RECORD replacement. Ring capacities and batching are explicit; console_compat has live-capacity compile assertion. Original keyboard lock remains required; no parallel key-event store. Reuse earlier keyboard implementation evidence.

Reviewed preimage SHA256 47d5e4a09b6c8c1a682c695799bd4a008e17effc7efe4d10937a65f403a2c555. Current SHA256 47d5e4a09b6c8c1a682c695799bd4a008e17effc7efe4d10937a65f403a2c555.

### 0303 src/compat/include/mvdm_mouse_record.h

16-byte device-local relative packet, distinct from outer transport. Inline validates left/right buttons, ENTER zero delta, LEAVE completely empty, nonzero MOVE extent.

Retain. Compile-time size check and fixed integer widths agree with consumer; private 0x8001 event does not pretend to be XP MOUSE_EVENT. Leave/reset semantics intentionally explicit.

Reviewed preimage SHA256 3a7223b23eb0e89a91f616d4ab28efed7f1142054c33c1ba449d398f31f30c5d. Current SHA256 3a7223b23eb0e89a91f616d4ab28efed7f1142054c33c1ba449d398f31f30c5d.

### 0304 src/compat/include/mvdm_redirector_async.h

Worker-exported opaque staging lifecycle for original redirector asynchronous request. compat source defines export switch; vrnmpipe.c prepares at1516, completes2108 and releases failure/normal paths1605/1711/2146; worker .def exports it.

Retain. DLL import/export boundary is intentional; buffers/pinned request storage are not raw guest aliases crossing async lifetime. WORD guest lengths and DWORD status/count agree at consumers.

Reviewed preimage SHA256 2e18e7249ae554c7756fb0b9517d817917ed851cf5a5c95551868ba2fd14089d. Current SHA256 2e18e7249ae554c7756fb0b9517d817917ed851cf5a5c95551868ba2fd14089d.

### 0305 src/compat/include/mvdm_redirector_guest_copy.h

Exact real-mode ANSI copy, OEM byte-capacity wide conversion, packed I_CDNames target lookup. vrnetapi.c calls on original result-write paths; worker copy/provider owns address resolution.

Retain. Capacity explicitly means OEM bytes including terminator; packed structure address is preserved across 16-bit offset boundary. No invented alternate redirector API. Existing corresponding guest-copy implementation evidence applies.

Reviewed preimage SHA256 2efa694f5d8910c0bca0e3ef3f64e5255f5821ec35d65e6ea95fedce82d65b9d. Current SHA256 2efa694f5d8910c0bca0e3ef3f64e5255f5821ec35d65e6ea95fedce82d65b9d.

### 0306 src/compat/include/mvdm_shadow_registry.h

Native-shaped read facade and product overlay operations. mvdm_shadow_registry.c owns backing; WOW registry binding and selected static readers consume it; standalone worker controls init/shutdown.

Retain. NTAPI/WINAPI and ULONG buffer sizes remain original-shaped. Only selected translation units remap NtOpenKey/query/enumerate/close; no native registry HKEY exposed as guest token. WOW token ownership is separately reviewed at214.

Reviewed preimage SHA256 1a4b93500763d15c6c79069dac51549432235260dfb4014538e57f85ee9bce27. Current SHA256 1a4b93500763d15c6c79069dac51549432235260dfb4014538e57f85ee9bce27.

### 0307 src/compat/include/mvdm_softpc_ccpu_wait.h

Begin/end/signal/wait for one native auto-reset event. standalone worker initializes before CPU/timers and ends after original cleanup; c_main.c HLT waits4080, pending interrupt signal4822.

Retain. Original interrupt map remains pending-work authority; event is a true cross-thread wake carrier, not a second scheduler. No kernel V86 wait ABI claimed.

Reviewed preimage SHA256 4724a8ef9fe15eaf600dd2c0948f913ff2a03ae3485c1e48e25fb2bf875e763e. Current SHA256 4724a8ef9fe15eaf600dd2c0948f913ff2a03ae3485c1e48e25fb2bf875e763e.

### 0308 src/compat/include/mvdm_softpc_effective_address.h

Numeric guest selector/offset APIs, checked validity separated from valid address zero; cdecl checked forms for /Gz WOW. compat implementation uses current CCPU selector/descriptor providers.

Retain. Protected-address path deliberately independent of CPU PE/VM for SIM32. No native pointer result. It computes address rather than promising a complete memory-access permission check; do not add speculative segment fault semantics to this header. Original consumers and redirector worker use existing mapping provider.

Reviewed preimage SHA256 9d3d400b47c90c93c6df11feccdfea5d68f03676e1e3fdf6dfd12ae553522e30. Current SHA256 9d3d400b47c90c93c6df11feccdfea5d68f03676e1e3fdf6dfd12ae553522e30.

### 0309 src/compat/include/mvdm_softpc_event_thread.h

Borrowed terminal events, synchronous worker control callback, exit permission and original event-thread resume/join.

Retain. worker_lifecycle.c binds before entry200 and clears148 after callers stop; nt_event.c consumes terminal/join, nt_fulsc.c resumes. One actual native thread lifetime, no duplicate same-thread dispatch queue. Enums are project lifecycle vocabulary, not NT4 constants pending migration.

Reviewed preimage SHA256 d3dec3725cb89164d9837b92b894d1c496d2a094aa10d7bc2e7e344cb62efd3f. Current SHA256 d3dec3725cb89164d9837b92b894d1c496d2a094aa10d7bc2e7e344cb62efd3f.

### 0310 src/compat/include/mvdm_softpc_firmware.h

File/root/system32 location and selected SYSTEM.INI temporary shadow. compat implementation uses selected immutable package root, not host system directory; host context owns shadow cleanup.

Retain. C++ linkage and cdecl explicit. Consumer-owned capacity and immutable-media semantics match implementation. Profile shadow exists for modern INI mapping behavior, not to alter guest configuration or silently find another package.

Reviewed preimage SHA256 d1f1c7c86b6a0b58226be333b46c7b1029e27f151372fa1b43785368efc0155e. Current SHA256 d1f1c7c86b6a0b58226be333b46c7b1029e27f151372fa1b43785368efc0155e.

### 0311 src/compat/include/mvdm_softpc_mouse_bridge.h

Original-ICA-locked producer/consumer bridge; borrowed immutable lock/unlock/interrupt provider and wake handle. console_client.c supplies provider; reset retains those borrowed references; console_activation and bridge call at quiesced transitions.

Retain. Existing queue carries real input-thread to CPU-thread traffic. State reset cannot close owner's wake or replace services. CPU route snapshot owns display delivery, avoiding reads of UI state.

Reviewed preimage SHA256 3f8fe030d167762ca78b7c2bd6ebf15a3bb1b2253dbfcc663db97d8a54187096. Current SHA256 3f8fe030d167762ca78b7c2bd6ebf15a3bb1b2253dbfcc663db97d8a54187096.

### 0312 src/compat/include/mvdm_softpc_mouse_guest.h

Coordinate delta and INPUT_RECORD receive boundary. nt_event.c:471 dispatches to receive; guest-side bridge converts valid private relative records.

Retain. INPUT_RECORD is current Windows host carrier; int16 coordinate and int32 delta reflect original guest arithmetic, not an unchecked pointer/ABI cast.

Reviewed preimage SHA256 0f11abeb685bce1bcaf620a36bc4ff5b2dd9f7f64287f175b0def2a225d85a93. Current SHA256 0f11abeb685bce1bcaf620a36bc4ff5b2dd9f7f64287f175b0def2a225d85a93.

### 0313 src/compat/include/mvdm_softpc_mouse_input.h

Bounded relative samples with button/action and source dimensions; mvdm_softpc_mouse_input.c handles queue and split motion; original nt_mouse consumes under ICA lock.

Retain. Button transitions occur on final split piece and not across ENTER/LEAVE; overflow rejected before mutation. This necessary cross-thread carrier is not prohibited same-thread queue decoupling. No XP layout is copied into wire data.

Reviewed preimage SHA256 659388b6336c49d14141222e67a66fb5016894a577bc422827a58faa18b2159c. Current SHA256 659388b6336c49d14141222e67a66fb5016894a577bc422827a58faa18b2159c.

### 0314 src/compat/include/mvdm_softpc_observation.h

Default-off diagnostic values for WOW callback CPU binding, DPMI state and descriptor publication. mvdm_softpc_observation.c supplies bounded output helpers; selected CPU/WOW callers provide values.

Retain. Numeric width matches Windows C providers; no pointer lifetime or guest memory mutation. Already bounded diagnostic path reads verified during directly related trace review; no new fix.

Reviewed preimage SHA256 4546d36d8bce309e30be3273dc4b78f0ba31502a9d86e8d4d6a796e8ceb439fd. Current SHA256 4546d36d8bce309e30be3273dc4b78f0ba31502a9d86e8d4d6a796e8ceb439fd.

### 0315 src/compat/include/mvdm_softpc_termination.h

Immutable original host-close callback and completion-code termination; standalone worker binds host_applClose before host entry; compat implementation closes before existing host-stack escape.

Retain. Cleanup cannot be skipped by longjmp; completion code uint32 matches caller contract. vdm_for_wow retained ABI does not imply separate cleanup engine. Historical ExitProcess contrast is explanatory, not a request to resurrect kernel behavior.

Reviewed preimage SHA256 9fe95a85331af9f6e6bbeb82e7e690fe0725e344b49cf211d161ee629ffb137e. Current SHA256 9fe95a85331af9f6e6bbeb82e7e690fe0725e344b49cf211d161ee629ffb137e.

### 0316 src/compat/include/mvdm_softpc_text_video.h

Copied two-bank fonts/geometry/cursor state and immutable copy/palette/route/local/flush/pause provider. nt_graph.c:3125 supplies original-owner implementation; standalone worker binds before input/presentation.

Retain. No VGA plane pointer escapes to presentation thread. Function field order and signatures agree with provider; copied state supports both cursor parts and attribute font select. No current full-frame correctness result inferred merely from declaration review.

Reviewed preimage SHA256 17e894bec7947f2579492e67ab39b8567c258176b7ba09671e0069cd67e4ee07. Current SHA256 17e894bec7947f2579492e67ab39b8567c258176b7ba09671e0069cd67e4ee07.

### 0317 src/compat/include/mvdm_softpc_worker_exit.h

Borrowed rundown and authorize-exit declaration. Provider mvdm_softpc_worker_exit.c; mvdm_standalone_worker publishes after executor creation, worker_lifecycle clears before release. Original nt_reset/terminat invoke authorize_exit, which closes admission and joins producers before frontend cleanup. No XP structure copy or signature drift; retain.

Reviewed preimage SHA256 89ba45289d2245612c15ee39ea1a08390e2f76a3e48ead747e54debd021b694c. Current SHA256 89ba45289d2245612c15ee39ea1a08390e2f76a3e48ead747e54debd021b694c.

### 0318 src/compat/include/mvdm_softpc_wow_page_domain.h

All protected-mode/domain, desktop, observed-window, links, menu and reclamation APIs. Provider same-named C file; actual users WOW object/menu/task bindings and DPMI. Guest values are unsigned long (Windows DWORD), host buffer parameters are pointers; explicit consumed-reference and failed-free rules agree with implementation. Reuse order126's XP layout proof and its stated PMODE32 evidence limitation, not a claim all projected SERVERINFO behavior was dynamically proved. No header change required.

Reviewed preimage SHA256 5e19effdcd016a9ea27bd60b78d6e39aaeaaaa5b6019e4b31fb4cdc657204f63. Current SHA256 5e19effdcd016a9ea27bd60b78d6e39aaeaaaa5b6019e4b31fb4cdc657204f63.

### 0319 src/compat/include/mvdm_vm_application.h

Publish/commit/dispatch and four borrowed cancellation handles. Provider mvdm_vm_application.c, consumer mvdm_vm_io.c. Executor reference pins ready event; copied payload and CPU application acknowledgment precede commit. Genuine executor-to-CPU wait, not same-thread queue. Retain.

Reviewed preimage SHA256 398e99df5ebeef40d6da79f401ad93a8730e71746e146ad98293bd9c19e47538. Current SHA256 398e99df5ebeef40d6da79f401ad93a8730e71746e146ad98293bd9c19e47538.

### 0320 src/compat/include/mvdm_vm_bridge.h

Signature, result DWORD fields, BOP slot initialization and dispatcher. mvdm_vm_binding.c maps CCPU registers; mvdm_standalone_worker supplies BIOS[B1]. Ring checks precede providers. Operation11 synchronously returns actual admission/token. Project extension ABI rather than missing XP ordinal; retain.

Reviewed preimage SHA256 afda9bf2b7e8e930e9ec13395284f7699fb9b435932ee7b8f62c518dcbce5c51. Current SHA256 afda9bf2b7e8e930e9ec13395284f7699fb9b435932ee7b8f62c518dcbce5c51.

### 0321 src/compat/include/mvdm_vm_capture.h

Capture/service/snapshot APIs. Provider mvdm_vm_capture.c copies bounded VMM descriptor, text and original COMMAND data; ingress owns returned capture/text. No retained guest pointer; both outputs cleared on failure. Actual XP COMMAND service8/10 access remains in providers. Retain.

Reviewed preimage SHA256 3863247fde0e79d1dab58f1b28500ad5a4d82b576e178073d70a50ffd3cf7b2d. Current SHA256 3863247fde0e79d1dab58f1b28500ad5a4d82b576e178073d70a50ffd3cf7b2d.

### 0322 src/compat/include/mvdm_vm_command_entry.h

Registration/reset and enter declarations. Actual provider uses ICA lock and active rundown, accepts virtual-mode service8/10 then CCPU far-call provider. Registered callback is guest16:16, not host function pointer. Shutdown clears it before executor disposal. Retain.

Reviewed preimage SHA256 89eb7c89f2fccd874baf2b9be06f0db3a9db24be3d2d4b171f074a34270ebb7b. Current SHA256 89eb7c89f2fccd874baf2b9be06f0db3a9db24be3d2d4b171f074a34270ebb7b.

### 0323 src/compat/include/mvdm_vm_continuation_store.h

All completion/reference/consume/retire/reset APIs, application job APIs, rundown structure. Provider mvdm_vm_continuation.c; executor and bridge hold matching references/VM identity. 64-bit token/generation distinguish reuse; reset invalidates without freeing executor-owned references. Acknowledgment is distinct from host completion. Existing notification tests cover out-of-order consumption. Retain.

Reviewed preimage SHA256 dc606353b22997a0e41c1f4cfa679a34286f7fd50b0d12e02355609c28761636. Current SHA256 dc606353b22997a0e41c1f4cfa679a34286f7fd50b0d12e02355609c28761636.

### 0324 src/compat/include/mvdm_vm_guest_io.h

Application BOP and BIOS returned-key declarations; mvdm_vm_guest_io.c validates/copies descriptor, continuation ticket and VM. Failed guest copy does not acknowledge or consume. CPU-only DWORD addresses not native pointers. Retain.

Reviewed preimage SHA256 612b445f0cd5d2949fbfb9f2b8ea5718bc4717fff268b011bcd10d3bfa75fe19. Current SHA256 612b445f0cd5d2949fbfb9f2b8ea5718bc4717fff268b011bcd10d3bfa75fe19.

### 0325 src/compat/include/mvdm_vm_ingress.h

Submit callback, bind and admit. Actual callback submit_vm_command in mvdm_standalone_worker.c transfers both prepared objects only on success. Bind precedes CPU entry, unbind precedes executor destruction. Ingress destroys both objects on failure and always frees capture; real token returned in current BOP. No asynchronous pre-success. Retain.

Reviewed preimage SHA256 9963cd010cd32dc7999d6963152887e0c84268ca04f3be660f7a8db0a287fa1d. Current SHA256 9963cd010cd32dc7999d6963152887e0c84268ca04f3be660f7a8db0a287fa1d.

### 0326 src/compat/include/mvdm_vm_input.h

FIFO and job/held-key structures, full input/return/BOP declarations. Provider mvdm_vm_input.c plus input_bop; consumers executor/bridge. Host INPUT_RECORD fields remain native; wire token/extent DWORD widths explicit. Rundown lock guards lifetime and held-key pairing; producer/callback join precedes return/destruction. Cross-thread FIFO is justified. Retain.

Reviewed preimage SHA256 6b050ded32b91309b7d4804bf6797c89f8fcec103961b0d2d6909347cfcf6612. Current SHA256 6b050ded32b91309b7d4804bf6797c89f8fcec103961b0d2d6909347cfcf6612.

### 0327 src/compat/include/mvdm_vm_io.h

Opaque I/O, modal binding, create/ready/input/destroy/dispatch/finish. Provider mvdm_vm_io.c; outer VM I/O owner retains borrowed text/continuation until callback retirement. Title copied, unsupported operations fail, modal finish balances callback. No independent XP layout to replace. Retain.

Reviewed preimage SHA256 a461bfcfaa5d12d845e98c6607d81f840152225f67482324be3494dfb04475f8. Current SHA256 a461bfcfaa5d12d845e98c6607d81f840152225f67482324be3494dfb04475f8.

### 0328 src/compat/include/mvdm_vm_notification.h

Open/ready/post/snapshot/ack/close. Provider uses original ICA/VDD callbacks through CPU provider. IRQ number separate from publication serial; EOI differs from work acknowledgment. Producers join before close/reopen; no serial rewind. Retain.

Reviewed preimage SHA256 f8133c22360cda027836af535bca57a4a52f1f8271918d2038d047d012a20531. Current SHA256 f8133c22360cda027836af535bca57a4a52f1f8271918d2038d047d012a20531.

### 0329 src/compat/include/mvdm_vm_text.h

BIOS header, text transactions, borrowed candidate and copied video trailer; explicit wire layout assertions 16420/1056. Provider mvdm_vm_text.c; application/guest-I/O own final delivery. Fonts/palette travel with video, candidate does not commit until guest ack. No host pointer in serialized header. Retain.

Reviewed preimage SHA256 9817f5f04ffcee62f434e1b7957c1bbea74058d01dfc905695ead6a3148ed2d0. Current SHA256 9817f5f04ffcee62f434e1b7957c1bbea74058d01dfc905695ead6a3148ed2d0.

### 0330 src/compat/include/mvdm_vm_wake.h

VM/generation, register/lookup/retire/publish/take, returned input, reset. Provider mvdm_vm_wake.c; bridge and executor consumers. ICA serializes queue/doorbell and registration lifetime; returned input cannot outlive matching VM generation. Retain.

Reviewed preimage SHA256 e31e58bae36fea8af0930a4dcdf81fffd896a6a206c72b403699401b29c21735. Current SHA256 e31e58bae36fea8af0930a4dcdf81fffd896a6a206c72b403699401b29c21735.

### 0331 src/compat/include/native_console_diagnostics.h

Single DWORD error logger declaration. Provider native_console_diagnostics.c, native capture/publication consumers; fixed stage literals and owned diagnostic handle. No private XP API. Retain.

Reviewed preimage SHA256 c7610eaf265efc2dd14f9724743de66b7f31f19966375bf34a8b73487a0d68d9. Current SHA256 c7610eaf265efc2dd14f9724743de66b7f31f19966375bf34a8b73487a0d68d9.

### 0332 src/compat/include/native_console_publication.h

Complete native_publication and presentation carriers plus exchange/copy/set-cells/text APIs. Provider native_console_publication.c and ntvwm presentation. Host pointers remain process-local, immutable copy lifetime owned by publisher; cached cells updated only after acknowledged publication. Critical section serializes requests; teardown joins publisher before channel destruction. Retain.

Reviewed preimage SHA256 4245175ac52272132a3b0c07404f98128458cbfc79618dc2b91e981b38b1377b. Current SHA256 4245175ac52272132a3b0c07404f98128458cbfc79618dc2b91e981b38b1377b.

### 0333 src/compat/include/native_console_text_frame.h

Mouse carrier/geometry/input/compose and glyph/frame pack. Provider same-named C file, native presentation consumer. At most two INPUT_RECORDs, bounded numeric geometry, HeapFree ownership of returned frame. Reuse142–144 source review and existing frame/input tests. Retain.

Reviewed preimage SHA256 2466d2d9083d963b0dbe0a47bca6db658384cc362e977b996449a4b30f121967. Current SHA256 2466d2d9083d963b0dbe0a47bca6db658384cc362e977b996449a4b30f121967.

### 0334 src/compat/include/nt_event_declarations.h

Two event enums, basic-information structure and NTAPI NtQueryEvent. XP ntexapi.h296–307 confirms EventBasicInformation0 and enum+LONG layout; native NTDLL provider, base_client/base_server/service consumers. Pointer/handle retain native widths, no event-policy implementation. Retain.

Reviewed preimage SHA256 64fb37ea89bf8a2c8c266605dea25291fe222ff752cbac58e8002c6da2e4867a. Current SHA256 64fb37ea89bf8a2c8c266605dea25291fe222ff752cbac58e8002c6da2e4867a.

### 0335 src/compat/include/ntioapi.h

Complete declarations, record fields, class selectors, constants, SDK carrier binding, ten facade remaps. XP ntioapi.h453–460 confirms IO_STATUS_BLOCK union and ULONG_PTR;617–632 BOTH_DIR,778–786 NETWORK_OPEN,1034–1039 FS_ATTRIBUTE match. Native alias already fixes I003; no NT4-only Status/ULONG carrier remains. Actual DEM calls use ntioapi_facade.c, whose asynchronous record is caller-owned rather than a temporary copy. Reuse I003/P3 and order145 fixture evidence. Retain.

Reviewed preimage SHA256 c3ff39e306e759bc066753697ce926bfae689e14ca50998d4759968ea85cb0a6. Current SHA256 c3ff39e306e759bc066753697ce926bfae689e14ca50998d4759968ea85cb0a6.

### 0336 src/compat/include/ntpsapi_wow32.h

Only ThreadBasicInformation0 supplement. XP ntpsapi.h476–478 confirms first ordinal. Actual wkman.c1790 and wole2.c99 query native thread basic information via original declarations; no replacement structure. Retain.

Reviewed preimage SHA256 9e850d764dd61129ef11743ee6427791ddb967e832527e2cc90e5b6edf6f7642. Current SHA256 9e850d764dd61129ef11743ee6427791ddb967e832527e2cc90e5b6edf6f7642.

### 0337 src/compat/include/ntrtlp.h

nt.h include, private PPEB/PTEB aliases, STATUS_NOT_FOUND. Original environ.c/error.c are consumers; opennt_support_rtl supplies finite private process/TLS carriers. Alias deliberately does not cast modern host TEB/PEB. Original environment/error algorithms remain original. Retain; separate147 NULL initializer correction is not solved or duplicated by this declaration.

Reviewed preimage SHA256 6350b1347fc0f77173ce54ef47dce5cb40a6a7f8e02dba0b99b6c675857b8646. Current SHA256 6350b1347fc0f77173ce54ef47dce5cb40a6a7f8e02dba0b99b6c675857b8646.

### 0338 src/compat/include/opennt_support_thread.h

CURDIR/process parameters/private PEB/TEB and accessor declarations. Native handles/pointers remain pointer width, NTSTATUS LastStatusValue and ULONG LastErrorValue, explicit thread-local WOW/VDM slots. Actual original BaseClient/RTL/DPMI/WOW source resolves through private accessor; no claim of binary host PEB layout. Provider audit147 and monitor127 apply. Retain.

Reviewed preimage SHA256 2c378ede898483b92c5df89900a2fef8e631335fe7bc888b37e6a998e57bcd84. Current SHA256 2c378ede898483b92c5df89900a2fef8e631335fe7bc888b37e6a998e57bcd84.

### 0339 src/compat/include/opennt_support_types.h

Entire finite declaration surface: SDK prerequisites, XP enums/constants, opaque kernel pointer tags, W32 prefixes, STRING32/64, waits/NTSTATUS/SEH/CRT aliases and private TEB routing. Consumers original USER/RTL/SoftPC through nt.h. Guest32 string addresses ULONG vs native pointer fields remain distinct. Kernel tags are declaration prerequisites, not live kernel-object access. Existing native wait ABI uses ULONG selector with unchanged WaitAll0/WaitAny1 and NTAPI; no speculative replacement by Win32 wait (would consume STATUS_ALERTED). No new proven XP contract debt. Retain.

Reviewed preimage SHA256 97a6fe606ba964ebef60958228658ecedc1b7a64d3e9cafe1c198abb2dda5cf3. Current SHA256 97a6fe606ba964ebef60958228658ecedc1b7a64d3e9cafe1c198abb2dda5cf3.

### 0340 src/compat/include/opennt_user_multipass.h

Whole file: winuserp/kbd, push/undef/include/pop _USER_. Original USER header intentionally re-entered for selected layout pass. Actual default-window/control drawing and chartran/random compilation consume it (wow-controls/units.cmake33–34 and wow32/units.cmake138–139). Restores caller macro afterwards; no copied USER layout or runtime lifetime. Retain.

Reviewed preimage SHA256 8887363153f919d21f76e923c8707cefc0ad527bd5cad247d95c0de7c3f25599. Current SHA256 8887363153f919d21f76e923c8707cefc0ad527bd5cad247d95c0de7c3f25599.

### 0341 src/compat/include/opennt_usercli_multipass.h

Whole file: push/undef/include/pop _USERCLI_. Consumers WOW extent/edit bindings and control-client precomp. Original usercli declarations supplied directly under selected pass rather than duplicated. No executable policy or old private host ABI introduced. Retain.

Reviewed preimage SHA256 cd4f0102b8c36016acd099a825f2e7fda32944e6346da364bb900f5fc0fb23d8. Current SHA256 cd4f0102b8c36016acd099a825f2e7fda32944e6346da364bb900f5fc0fb23d8.

### 0342 src/compat/include/physical_mapping_host.h

Retain. physical_mapping.c implements guest 4KiB alias map; original nt_emm.c calls VdmMapDosMemory with ULONG page numbers and NTSTATUS result, nt_mem.c calls VdmSetPhysRecStructs with three ULONGs. uint32/int32 declarations preserve x86 numeric ABI; original host address is a selected x86 process alias, not a cross-process handle. Span-is-aliased explicitly gates native fast path. Historical NT4 wording does not demand new kernel monitor.

Reviewed preimage SHA256 796917006afa8c2a006d22089868cb896c954847be6772df43f278a7d09accc8. Current SHA256 796917006afa8c2a006d22089868cb896c954847be6772df43f278a7d09accc8.

### 0343 src/compat/include/pif_path.h

Retain. pif_path.c implements bounded in-place OEM-to-ANSI conversion for selected config file consumers; C/C++ linkage and uint32 capacity match. No media open/lookup or encoding ownership change is hidden in declaration.

Reviewed preimage SHA256 e01ad4ec2a3f9fad116d3f7834dd9c3c73ff71e843efd7840db32c256c04a23b. Current SHA256 e01ad4ec2a3f9fad116d3f7834dd9c3c73ff71e843efd7840db32c256c04a23b.

### 0344 src/compat/include/publication.h

Retain. compat/publication.c implements a real background frame sender. ntvdm console_client and ntvwm presentation instantiate it; console_graphics sets deferred capture. Heap-owned immutable capture frames and borrowed shutdown/transport context are explicit. Commit requires inactive/quiesced state; callback transport must be cancelled before destroy. Historical worker_base naming does not prove layer or XP API debt.

Reviewed preimage SHA256 53da47104626d0e94749fa5154005ea1a9a2cbafad1757092221508e2cc4588c. Current SHA256 53da47104626d0e94749fa5154005ea1a9a2cbafad1757092221508e2cc4588c.

### 0345 src/compat/include/receipt_roles.h

Retain. Five product protocol roles consumed by common/base_rpc_client_launch, base_resource_scope and vdm_receipt. Values agree with shared enum; streams and waits have distinct resolution rules. Not an XP handle type or native value sent across process boundary.

Reviewed preimage SHA256 f006e1d17c09cbcca9cc1dbc668ef57795de347734a0d36e6271e17d813cd14e. Current SHA256 f006e1d17c09cbcca9cc1dbc668ef57795de347734a0d36e6271e17d813cd14e.

### 0346 src/compat/include/remote_browser.h

Retain explicit unsupported boundary. remote_browser.c returns ERROR_CALL_NOT_IMPLEMENTED for private transport import; original XACTSRV apisrv.c retains normal NULL-transport public branch. WORD result and cdecl/WORD byte-count signature match caller; do not claim full Browser service implementation or substitute a fake success. This is already defined host boundary, not new regression.

Reviewed preimage SHA256 177694ae124a6439687b601d242fc0c91d018acb0d43d86d799e2b45cf642aa6. Current SHA256 177694ae124a6439687b601d242fc0c91d018acb0d43d86d799e2b45cf642aa6.

### 0347 src/compat/include/section_image_information.h

Retain. Compared every field directly with fixed XP ntmmapi.h:185–206: identical declarations including SIZE_T stack sizes, version union, DllCharacteristics, Spare1 and Reserved[2]. Used by base_classifier.h/opennt_support_types.h. Existing original_classifier.c expects x86 size48. No stale NT4 structure; no fresh runtime test executed.

Reviewed preimage SHA256 c8863df4664c646926e0ce1499c2312763e0ac022f05d0ff7aee3c4d3c76272b. Current SHA256 c8863df4664c646926e0ce1499c2312763e0ac022f05d0ff7aee3c4d3c76272b.

### 0348 src/compat/include/system_root.h

Retain. system_root implementation uses actual loaded package path; API distinguishes status-returning functions from directory APIs' copied length/required-capacity semantics. A/W capacities are characters including NUL on shortage, not bytes reinterpreted as WCHAR count. Modern package root is intentional boundary; no host Windows-directory fallback.

Reviewed preimage SHA256 8c2fd2203048417050206bb2e4295d3499df70875c343618cb4a8d5e27ca4b1b. Current SHA256 8c2fd2203048417050206bb2e4295d3499df70875c343618cb4a8d5e27ca4b1b.

### 0349 src/compat/include/thread_lifecycle.h

Retain. thread_start.c initializes owner-aware thread bridge before standalone guest entry. BOOL zero-arg declaration matches provider; thread creation checks initialization. Name alone is not an XP migration defect.

Reviewed preimage SHA256 9c7fffe86ca418a7849250ed5a3d7d7a8fdd2e6c6152bdb8d3bdc053e27a517a. Current SHA256 9c7fffe86ca418a7849250ed5a3d7d7a8fdd2e6c6152bdb8d3bdc053e27a517a.

### 0350 src/compat/include/thread_start_compat.h

Retain. thread_start.c constructs exactly one typed lib-win32 thread entry, passes owner enter/finish hooks; original explicit ExitThread releases binding first. cdecl DWORD, WINAPI DWORD, void and void-with-parameter entries remain distinct, not function-pointer casts replacing a real ABI conversion. Translation-unit selection macro preserves actual original callback form.

Reviewed preimage SHA256 d4cdfebf095bc36dd888c9e7bb44ef0ca407f89869938926b7300613586455a0. Current SHA256 d4cdfebf095bc36dd888c9e7bb44ef0ca407f89869938926b7300613586455a0.

### 0351 src/compat/include/v7_pointer.h

Retain. v7_pointer.c owns one 32x32 background snapshot; console_graphics.c invokes paint/clear on synchronized copied surface. Coordinates/geometry are numeric; no native surface pointer retained by the state. Surface replacement requires zeroed state; caller supplies actual body and bounds.

Reviewed preimage SHA256 9a306e5da74107a6ca8fcd9e348bcfa44183224f0603e35bcf3a3004cdeae00f. Current SHA256 9a306e5da74107a6ca8fcd9e348bcfa44183224f0603e35bcf3a3004cdeae00f.

### 0352 src/compat/include/vdm_receipt.h

Retain. vdm_receipt.c and base_stream/base_resource_scope implement receiver-local generation/id references. resolve borrows, take transfers exactly once after validated response, revoke/drain close owned references. Header explicitly assigns synchronization/authentication to owner, so lack of a private lock or peer authentication here is not missing XP behavior.

Reviewed preimage SHA256 f2662e707edaef176ead2546f0b9425cc5bec724e7aca354dbdbdbe6e127cbf3. Current SHA256 f2662e707edaef176ead2546f0b9425cc5bec724e7aca354dbdbdbe6e127cbf3.

### 0353 src/compat/include/winbasep.h

Retain include carrier. DEM demsrch/demlfn and selected Base header include spelling persists, while concrete production definitions come from admitted headers. Empty facade does not claim full private Base implementation. No new missing declaration evidenced; existing production build inputs and prior body audit supply actual compile evidence.

Reviewed preimage SHA256 780220360bb29733ef353d05126ec8f0889c3bdce39f374737c0092e5c55e1f1. Current SHA256 780220360bb29733ef353d05126ec8f0889c3bdce39f374737c0092e5c55e1f1.

### 0354 src/compat/include/winconp.h

Retain. conapi.h and original cmdkeyb.c route GetConsoleCP to MvdmGetConsoleCP and generic keyboard-layout query to A spelling via console_services. Actual modern console provider supplies the data. No private XP Console server layout copied; interfaces match current declarations.

Reviewed preimage SHA256 9605b71ca934848827ff4857ce7f9686fd1668db240ed08bd398389194cae800. Current SHA256 9605b71ca934848827ff4857ce7f9686fd1668db240ed08bd398389194cae800.

### 0355 src/compat/include/winuserp.h

Retain current selected private declaration facade. Actual consumers include original WOW32, nt_event, userk and multipass kernel slices. Version predicates, USER private flags, color ceiling, original w32gdip/w32wow64 declarations, typed kernel-view enums/pointer tags and TL are explicitly scoped. COLOR_MAX follows shared XP system-color end (prior capacity correction), no separate25-entry range. Pointer-only kernel owners are not instantiated host layouts. Top comment saying only nt_event uses declarations is stale description, not evidence of an unimplemented provider or reason to change functional code. Journal recording/replay remains explicitly unsupported by user decision.

Reviewed preimage SHA256 aab473dbdf530219452f75aef5faf19fa7e88bf9d9f98936971c105213655f7e. Current SHA256 aab473dbdf530219452f75aef5faf19fa7e88bf9d9f98936971c105213655f7e.

### 0356 src/compat/include/wow_bitmap_bindings.h

Retain. Selected original clres bitmap path uses TLS bitmap context/GDI lock and original conversion algorithm; DLL attach binds WOWLoadBitmapA. LoadBmp reduction is verified at both retained clres.c:1833/1838 calls, each supplies zero dimensions/flags, so LoadBitmapW preserves that actual consumer contract. No resource parser copied here. Terminal shutdown after conversions protects scoped DC storage.

Reviewed preimage SHA256 c35447d125de0247f000a797d9c474eef7b71a145c10bf894665a08a09a2c90b. Current SHA256 c35447d125de0247f000a797d9c474eef7b71a145c10bf894665a08a09a2c90b.

### 0357 src/compat/include/wow_bitmap_native.h

Retain. Public allocation/free, RGB channel conversion, aligned scanline calculation and selected exception filter supply leaves for retained original algorithm. No kernel bitmap struct reinterpreted as public object. Retail/debug assertion behavior is not an XP service replacement.

Reviewed preimage SHA256 9837dcca56feeb02f4c715557d306ffd2ae9d4dc6939f27b8fcb5be1e5b28272. Current SHA256 9837dcca56feeb02f4c715557d306ffd2ae9d4dc6939f27b8fcb5be1e5b28272.

### 0358 src/compat/include/wow_button_lifetime.h

Retain. Actual DLL attach binds original button data and FreeLookasideEntry. Stack scopes preserve exact borrowed WND and delay BUTN reuse across callouts; resources released on leave. No additional scheduler or global button cache. Reuses implementation/lifetime review at earlier ordered source entry.

Reviewed preimage SHA256 d48d9c898d89e2977ae17616ff3f28ae4f35e29858e750993a2ba701d1a14fa4. Current SHA256 d48d9c898d89e2977ae17616ff3f28ae4f35e29858e750993a2ba701d1a14fa4.

### 0359 src/compat/include/wow_button_resources.h

Retain. Original btnctl.c supplies immutable geometry and render function; compat owns scoped GDI DC/bitmap/previous selection and releases them. OEMBITMAPINFO stays opaque here. initialize/ready/release contract requires zeroed then released scope, matching provider lifecycle.

Reviewed preimage SHA256 8abfee9264519ee857aff3f31f9a090e66240df1e0cbcd178119b5f1dc872e77. Current SHA256 8abfee9264519ee857aff3f31f9a090e66240df1e0cbcd178119b5f1dc872e77.

### 0360 src/compat/include/wow_button_style_table.h

Retain values. Although provenance comment names OpenNT, fixed XP inctlpan.c:105–120 contains the same16 DFC/DFCS pairs. Original btnctl.c consumes exactly OBI_RADIOMASK…OBI_3STATE_CDI and indexes by subtraction, so array origin/count matches; later XP caption/popup entries are not missing button inputs. No functional migration debt; optional provenance wording can reference verified XP without changing table.

Reviewed preimage SHA256 428eb9cd92e1d495901eceee265fdb843a37ba6b43ec9db4d071222f811fd681. Current SHA256 428eb9cd92e1d495901eceee265fdb843a37ba6b43ec9db4d071222f811fd681.

### 0361 src/compat/include/wow_callback_frame_lease.h

Retain. Matches reviewed bounded resource/task-parent lease implementation and original control continuation capture/restore. CallBack16 uses original protected resolver, not this resource SAS helper; full resource sizes may cross16-bit offsets by existing resource contract. Explicit uint16 CS/IP and int32 mode state are numeric continuation data, not full CPU snapshot. Terminal restore failure forbids old TD access.

Reviewed preimage SHA256 2c408cf1530045acebe8e971806f9dccbd5027192b068160d05b4136d7baf069. Current SHA256 2c408cf1530045acebe8e971806f9dccbd5027192b068160d05b4136d7baf069.

### 0362 src/compat/include/wow_char_conversion_abi.h

Retain. rtl/chartran.c and control/text precomp use ntuser_rtl_compat.c providers for thread codepage and heap, preserving original conversion bodies. XP counted string constants -1/-2 exposed; modern DBCS capability uses GetSystemMetrics. Historical OpenNt prefix is not stale behavior.

Reviewed preimage SHA256 c8b37a5ba6d19e02393cb8ad7fc7a4c312f381dcdec5888ca448cd350342b9ee. Current SHA256 c8b37a5ba6d19e02393cb8ad7fc7a4c312f381dcdec5888ca448cd350342b9ee.

### 0363 src/compat/include/wow_class_client_bindings.h

Retain. Generated DLL attach class_client_provider binds retained original register/unregister/get/get-pointer functions plus sizeof(CLS) and identity/menu functions. Task version and module-version callback are separate; guest procedure origin preserved. No private CLS layout embedded in compat API. Provider registration/lifetime already source-audited.

Reviewed preimage SHA256 9ab1bc5b15a4e7e9ccf3ca36f664b7169af222eebef6d00d377acac92709d1e0. Current SHA256 9ab1bc5b15a4e7e9ccf3ca36f664b7169af222eebef6d00d377acac92709d1e0.

### 0364 src/compat/include/wow_class_lookup_bindings.h

Retain. Original class.c lookup operates on explicit finite view (list link first, native atom/module key, flags); macro binding restricted to WOW_ORIGINAL_CLASS_LOOKUP. guest_server is numeric original projection, not host pointer. Registration owns lists and synchronization, not a second global class resolver. Existing original-class-lookup fixture exercises consumer.

Reviewed preimage SHA256 4c7c41de7c51e92cde907337f581ec60f9cb39964295b510dfcb220dd79cba40. Current SHA256 4c7c41de7c51e92cde907337f581ec60f9cb39964295b510dfcb220dd79cba40.

### 0365 src/compat/include/wow_class_query_bindings.h

Retain. Selected original classc GetClassWOWWords uses only GCLP_WOWWORDS=-27; borrowed scoped two-word view maps this exact operation, not arbitrary _GetClassData queries. Modern capture and existing named class lookup preserve pointer lifetime. Real-source wow_original_class_query_fixture exists; not executed here.

Reviewed preimage SHA256 463e3daf5ea0d7df6095bd94d610acca3da500b11428f277f6a811e64ddb8585. Current SHA256 463e3daf5ea0d7df6095bd94d610acca3da500b11428f277f6a811e64ddb8585.

### 0366 src/compat/include/wow_class_register_bindings.h

Retain. Original class.c compiled with WOW_ORIGINAL_CLASS_REGISTRATION in tools/build/wow32/units.cmake:68. Context supplies actual native registration and validated CPD resolution; struct return and DWORD WOW words match retained original callable. Unknown CPD preserves original input, no name-based or pointer-guessing provider. Original registration remains algorithm owner.

Reviewed preimage SHA256 88f822be1c0a6413c66b452ef9bf26faa6aa04425029a843765e13bcf5dc0fa5. Current SHA256 88f822be1c0a6413c66b452ef9bf26faa6aa04425029a843765e13bcf5dc0fa5.

### 0367 src/compat/include/wow_class_remove_bindings.h

Finite process/list/name context, native destroy callback and original UnregisterClass mapping. Menu output availability is explicit; native failure must preserve class link/menu ownership. Original macro scope is guarded and no modern private CLS is accessed. Provider audit166/167 covers destruction. Keep.

Reviewed preimage SHA256 de6e42e5c322919b9a2b039f43e62ff466baabb82c7ddd222d565770a326efa3. Current SHA256 de6e42e5c322919b9a2b039f43e62ff466baabb82c7ddd222d565770a326efa3.

### 0368 src/compat/include/wow_class_words_binding.h

Reviewed registration/import, immutable guest projection, procedure resolution/exchange, class cleanup, acquire/release and window association contracts. Captured UNICODE_STRING is call-local, client menu pointers transfer only on success; native standard-class import cannot recreate registration. Borrowed class identity is original-layout owned projection, not modern CLS. Existing166 audit and P17 lifecycle preserve finalization distinctions. Keep.

Reviewed preimage SHA256 11596f33fde4673ed2ea9e1a74d2bad798c517f2c9c8a11b087ab7bea96334e0. Current SHA256 11596f33fde4673ed2ea9e1a74d2bad798c517f2c9c8a11b087ab7bea96334e0.

### 0369 src/compat/include/wow_cleanup_bindings.h

Live serialized task/handle/class views and one-slot-minimum table; BYTE object types and 23-entry original class/procedure tables are local projections, not kernel overlays. Provider chooses targets while leaves own release and failure. Native no-pump release constraint is explicit. Original callbacks in entry template and167 audit agree. Keep.

Reviewed preimage SHA256 b13ed675ebd991bb60e42ad1e5eb3fb2493ab5687238ae12da34acb0e4b5bffc. Current SHA256 b13ed675ebd991bb60e42ad1e5eb3fb2493ab5687238ae12da34acb0e4b5bffc.

### 0370 src/compat/include/wow_clipboard_epoch.h

Retirement callback is borrowed for one synchronous call after successful OpenClipboard, while native clipboard lock held. Original serial/owner checks and W32EmptyClipboard ownership stay in provider. Reuse169 audit and clipboard fixture, not a claim that desktop access succeeded anew. Keep.

Reviewed preimage SHA256 7e500f68b05a318773da28a749226a312683334f01d09b61ae6f43464148144a. Current SHA256 7e500f68b05a318773da28a749226a312683334f01d09b61ae6f43464148144a.

### 0371 src/compat/include/wow_common_dialog_callback.h

Three UINT/WINAPI original callbacks preserve x86 dialog/print/find signatures. Static same-image provider bound before original DLL attach and remains valid through detach. Implementation wraps task/borrow scopes in finally and preserves resource-only WM_DESTROY. Keep.

Reviewed preimage SHA256 d3d4d01c5d974af42e0c40a4552a9e97c70ff1c7afb5f72549ff42754cc6a545. Current SHA256 d3d4d01c5d974af42e0c40a4552a9e97c70ff1c7afb5f72549ff42754cc6a545.

### 0372 src/compat/include/wow_common_dialog_calls.h

Seven public ANSI COMMDLG leaves accept SDK native structures; original conversion and COMMDLGTD remain original-owned. Macro override is restricted to original wcommdlg after SDK declarations. Public HWND/BOOL returns match provider;171 audit covers callback release/reentry. Keep.

Reviewed preimage SHA256 36b08b11ae21953a23ee7a8cf41984d8129d8a905816a5d38b8eb7637aa2eb40. Current SHA256 36b08b11ae21953a23ee7a8cf41984d8129d8a905816a5d38b8eb7637aa2eb40.

### 0373 src/compat/include/wow_control_brush_bindings.h

HBRUSH remains pointer-sized native handle end-to-end, original PWND borrowed via outer exception-safe scope. ThreadLock retains actual allocation; paired ThreadUnlock defers release to finally rather than dropping it before reentrant color callback. Original xxxGetControlBrush provider is registered. Reuse172 and delivered I017/P9; keep.

Reviewed preimage SHA256 0ed94f972e86cdd01fb434d1e719e2e266cd1bd28b106dad669f74620dc42a9e. Current SHA256 0ed94f972e86cdd01fb434d1e719e2e266cd1bd28b106dad669f74620dc42a9e.

### 0374 src/compat/include/wow_control_brushes.h

Shared XP color upper bound WOW_GDI_SYSTEM_COLOR_END+1 drives brush capacity. Current file hash exactly matches P1/I001 delivered receipt; old 25-entry NT4 capacity is absent. Original draw compile assertions and gray brush distinction already verified. Reuse, do not reintroduce old count.

Reviewed preimage SHA256 d2868c0ce61800c28da4140bdf7205f5a331a8a1d961a5e66bbb411d33f5fee9. Current SHA256 d2868c0ce61800c28da4140bdf7205f5a331a8a1d961a5e66bbb411d33f5fee9.

### 0375 src/compat/include/wow_control_draw_state.h

TLS per-invocation scratch DC/bitmap ownership plus borrowed OEM table/BitCount/gray brush. Callback signature matches original DrawStateW; original effects algorithm retained. Nested scope restores prior TLS and releases owned bitmap/DC only (174 audit). No new private-server layout. Keep.

Reviewed preimage SHA256 d3354422e28d7fa07d0281c460347bd384e2cd8af3269b11e9a66a609dc75602. Current SHA256 d3354422e28d7fa07d0281c460347bd384e2cd8af3269b11e9a66a609dc75602.

### 0376 src/compat/include/wow_control_extent_bindings.h

WORD FNID to DWORD canonical original extent including WND, explicitly not modern class-extra bytes. Unknown/server FNIDs leave output unchanged. Generated bind selects original provider and I020-family extent evidence applies. No NT4 numeric table is substituted. Keep.

Reviewed preimage SHA256 da42c7155086d8adf1261aeb43b768af225b020ca6ca9642efb165f4b0e86a51. Current SHA256 da42c7155086d8adf1261aeb43b768af225b020ca6ca9642efb165f4b0e86a51.

### 0377 src/compat/include/wow_control_fnid_provider.h

BOOL(HWND,WORD) narrow provider, bound to wow_edit_set_window_fnid at process attach. Current original FNID policy stays with provider, not duplicated in header. Reuse original-control provider evidence; keep.

Reviewed preimage SHA256 6adf47ff38876b131a166ec7b29e61a40c744f3ff860fa070695023edce28036. Current SHA256 6adf47ff38876b131a166ec7b29e61a40c744f3ff860fa070695023edce28036.

### 0378 src/compat/include/wow_control_message_abi.h

Checked selected XP message constants, including MSGFLAG_SPECIAL_THUNK at fixed XP user.h:2517. CBEC values166/167 correspond to selected XP CB_MSGMAX165 plus1/+2, not obsolete NT4 CB_MSGMAX. Listbox/caret/private-drag messages remain message IDs, not native syscall numbers. No new discrepancy.

Reviewed preimage SHA256 e35a82f0d160f94a0cca4a02942c7f7807ce87958b373f1b44226bad4cf980d7. Current SHA256 e35a82f0d160f94a0cca4a02942c7f7807ce87958b373f1b44226bad4cf980d7.

### 0379 src/compat/include/wow_control_resource_abi.h

Read entire RC and C branches. RC IDs reference existing exact n022-res-identities source evidence; C declarations provide private style/draw/cache constants and pack2 DLGTEMPLATE2/DLGITEMTEMPLATE2 resource bytes, with poppack restoring caller layout. No pointer in binary template structure. Conversion functions preserve explicit sizes and allocation flag. Existing N022 identities and dialog template fixtures reused; no modern USER object overlay. Keep.

Reviewed preimage SHA256 bf52cd19d1d29b26701f6213d30eebf217a2542861399bed0529fd1bbcef5e9f. Current SHA256 bf52cd19d1d29b26701f6213d30eebf217a2542861399bed0529fd1bbcef5e9f.

### 0380 src/compat/include/wow_control_state_provider.h

set/clear plus provider-supplied private_flag/change_private allow original current XP WFWIN40COMPAT, rather than hardcoded NT4 bit positions. Static table in production initializer uses SetWindowState/ClearWindowState/original compatibility helper. Reuse I022/P10. Keep.

Reviewed preimage SHA256 3e936f76e682b4bea1958a1eca2436ab49851be286262405935f1391c8717ee4. Current SHA256 3e936f76e682b4bea1958a1eca2436ab49851be286262405935f1391c8717ee4.

### 0381 src/compat/include/wow_dde_data_bindings.h

DDE_DATA WORD status/format plus native PVOID matches selected XP ddetrack.w declaration; only local data view, not serialized guest structure. Global/Local allocation macros retain matching free/lock APIs; Copy/FreeDDEData signatures preserve original ownership flags. No DDE ownership rewrite. Keep.

Reviewed preimage SHA256 20fe21e51348753c06b429255374f2eec430773f8c77ba95f506c8517d89e1f4. Current SHA256 20fe21e51348753c06b429255374f2eec430773f8c77ba95f506c8517d89e1f4.

### 0382 src/compat/include/wow_default_message_bindings.h

Read complete public/private messages and original-table-only macros. Table storage is opaque until original provider interprets SHAREDINFO; initialize/merge/reset bound together. XP added UAH and menu activation/drag entries retained. Allocation uses zeroed process heap for original local tables; no kernel shared-pointer claim. Reuse176 and delivered I021/P10. Keep.

Reviewed preimage SHA256 52a19383d530a0578a81a4a818af2d6cf189c0a9e07280a726a45ba7a44d05c2. Current SHA256 52a19383d530a0578a81a4a818af2d6cf189c0a9e07280a726a45ba7a44d05c2.

### 0383 src/compat/include/wow_default_window_bindings.h

Finite context shares corrected XP color count. Retained original PWND passed through explicit default/control-color APIs; special CTLCOLOR source PWND not confused with ordinary HWND. Native nonclient service remains public boundary. DEBUG unsupported branch errors rather than executing message-pumping fallback under name lock. Reuse179 original default-window review. Keep.

Reviewed preimage SHA256 3a31f6395e4c5dec5bef6335b926321779a7fddd97997fec2a866a6aaf563468. Current SHA256 3a31f6395e4c5dec5bef6335b926321779a7fddd97997fec2a866a6aaf563468.

### 0384 src/compat/include/wow_default_window_provider.h

LONG/WINAPI callback with original WND, message/wparam/lparam/functionid agrees with selected x86 DefWindowProcWorker. Original provider bound before entry. No newly stale function signature. Keep.

Reviewed preimage SHA256 ed09608ff675e9b6850bea9d9e79e1b127a3f32619708ff4bb43c7bc2ac49646. Current SHA256 ed09608ff675e9b6850bea9d9e79e1b127a3f32619708ff4bb43c7bc2ac49646.

### 0385 src/compat/include/wow_dialog_api_bindings.h

All nine original ANSI/Unicode map/list/select APIs use BOOL/int, explicit int capacities and correct LPSTR/LPWSTR; exposed WOW adapters are intended ANSI selected leaves. No wchar/byte-count conversion implied by header. Original providers wired through finalization table and180/183 audits. Keep.

Reviewed preimage SHA256 76c23486ff419c90585cbeef9fdbb18b61183eb977804798f83b2e33be18eb81. Current SHA256 76c23486ff419c90585cbeef9fdbb18b61183eb977804798f83b2e33be18eb81.

### 0386 src/compat/include/wow_dialog_context_bindings.h

Owns captured font/monitor list per invocation, borrowed original geometry/editor inputs. Native HMONITOR selects immutable snapshots retained through one entry; nesting has separate list/context. Implementation initializes temp value and transfers font only on success, frees monitor snapshots/font on release. Reuse181, confirms no global last-monitor identity. Keep.

Reviewed preimage SHA256 0060db2fe1cc06742eda45b3b0fac6d08cb71658765659591b30c0ac12f0131f. Current SHA256 0060db2fe1cc06742eda45b3b0fac6d08cb71658765659591b30c0ac12f0131f.

### 0387 src/compat/include/wow_dialog_creation_binding.h

Modeless original InternalCreateDialog uses LONG parameter while modal entry uses LPARAM, matching actual x86 provider definitions. Both use same enrollment/borrow/context scope; clres retains sizing/modal loop. ANSI/Unicode IsDialogMessage enter same owned dialog logic. No extra callback scheduler/parser. Reuse182. Keep.

Reviewed preimage SHA256 f6116695a66c416e483ed53b399cfea27a07a75d4fcc1b427cd401d1f5ee9247. Current SHA256 f6116695a66c416e483ed53b399cfea27a07a75d4fcc1b427cd401d1f5ee9247.

### 0388 src/compat/include/wow_dialog_finalization_provider.h

Ten scoped operations cover worker/end/map/list/select/owns/finalize/set_pointer. End uses INT_PTR result; original opaque WND/DLG pointers are only understood by original providers. Production initializer contains all ten matching functions; no owner callbacks outlive DLL. Reuse183 scope-fault coverage. Keep.

Reviewed preimage SHA256 564453b443845481b01af4e63caa72e082e921af85460d4bf820340daff0abdf. Current SHA256 564453b443845481b01af4e63caa72e082e921af85460d4bf820340daff0abdf.

### 0389 src/compat/include/wow_dialog_flags.h

Comment says OpenNT, but values are also exact XP: winuserp.h1495–1498 defines CLIENT1/ANSI2/NOREVALIDATE4/16BIT8. DDL_VALID composes public directory-list bits, not a native ABI table. Naming/comment alone is not debt. Keep.

Reviewed preimage SHA256 d4ee7d8f4e64bbb2d8e6531d148decea3ac5ed721b00319fc6a65adedfbf5921. Current SHA256 d4ee7d8f4e64bbb2d8e6531d148decea3ac5ed721b00319fc6a65adedfbf5921.

### 0390 src/compat/include/wow_dialog_keyboard_provider.h

Separate BOOL(HWND,LPMSG) ANSI/Unicode callbacks bound to original IsDialogMessageA/W at attach; original keyboard/navigation algorithm remains shared scoped entry. Reuse184. No copied native queue layout or guessed bit flags. Keep.

Reviewed preimage SHA256 49c26ee3dd8a7e22b0a9c1330d5ffe60f6a960ee75dcfe5ae3e21a764b5ff0ea. Current SHA256 49c26ee3dd8a7e22b0a9c1330d5ffe60f6a960ee75dcfe5ae3e21a764b5ff0ea.

### 0391 src/compat/include/wow_dialog_native_bindings.h

Native create accepts retained native class atom, counted original LARGE_STRING, full captured version and separate flags. Host create ABI adaptation belongs to wow_native_dialog, not directly casting original syscall. EndDialog focus/thread-service helpers restore native scope even on unwind and fail explicitly if unavailable. Reuse185/209 evidence. Keep.

Reviewed preimage SHA256 248556dde8a4f4e35c2807168bf89d26b9b23a7b0c470688ee2235172133b5b8. Current SHA256 248556dde8a4f4e35c2807168bf89d26b9b23a7b0c470688ee2235172133b5b8.

### 0392 src/compat/include/wow_dialog_procedure_bindings.h

Initialize/call/notify/retire/terminal declarations match same-named provider186; finalization calls while native HWND and task remain retained. Native opaque procedure token never treated as original CPD layout; terminal cleanup consumes original resources once. Retain.

Reviewed preimage SHA256 ef65321ce45c175fa92f07bd6623836359f327063ea5fa5891a71c6d2d21927f. Current SHA256 ef65321ce45c175fa92f07bd6623836359f327063ea5fa5891a71c6d2d21927f.

### 0393 src/compat/include/wow_dialog_slots.h

Two LONG WINAPI get/set wrappers. Provider187 uses native A/W slots; caller186 asserts LONG_PTR==LONG for selected x86 product. No allocation or guest-pointer ownership. Retain.

Reviewed preimage SHA256 6cc146f10a5c3541b104d6d41511e1582efb7e2aebf317cdfb2e0e77a4575fbd. Current SHA256 6cc146f10a5c3541b104d6d41511e1582efb7e2aebf317cdfb2e0e77a4575fbd.

### 0394 src/compat/include/wow_dialog_state_bindings.h

Original PDLG setter, pointer-word, finalization/window procedures/default message. Providers188/183/180; real C wow_original_dialog_set_pointer owns class extent/layout. Canonical finalization precedes identity withdrawal; handled zero cannot fall into unrelated native PDLG. Retain.

Reviewed preimage SHA256 c90d8a94fc94f320211be343e60c7a0cd7311640abdc15b3de75bc880c0b971e. Current SHA256 c90d8a94fc94f320211be343e60c7a0cd7311640abdc15b3de75bc880c0b971e.

### 0395 src/compat/include/wow_edit_call_bindings.h

Read all service aliases, provider queries, selected-client includes and symbolic dispatch macros. Original EDIT/Combo/List/control sources consume this under explicit build profiles. Native mutable/reentrant operations route existing scoped native wrappers; pure GetDC/clipboard queries keep native API; SFI tokens are compile-time function identities, never old numeric syscall ordinals. I020/I022 already align FNID/state. Original combo collaboration remains direct and jointly selected. Retain.

Reviewed preimage SHA256 9153d0b7ec7070b4fad0d1f8f3f8dce37f9dd0c5faa341e3d3bc794ff5e0580e. Current SHA256 9153d0b7ec7070b4fad0d1f8f3f8dce37f9dd0c5faa341e3d3bc794ff5e0580e.

### 0396 src/compat/include/wow_edit_conversion_bindings.h

Original-proc type, conversion table and CsSendMessage. Actual static table uses EditWndProcA/W, FNID_CALLWINDOWPROC, CPD_WND plus direction flags. Provider190 checks exact operation and selected x86 pointer width, converts synchronously through class-owned CPD. No duplicated conversion algorithm or ownership. Retain.

Reviewed preimage SHA256 8c6d72260ea3211bba505e98f06d7a66d518b63eed80207edba2ac0937d494f5. Current SHA256 8c6d72260ea3211bba505e98f06d7a66d518b63eed80207edba2ac0937d494f5.

### 0397 src/compat/include/wow_edit_drawing_bindings.h

Full TabTextOut signature and brush include. Actual original drawtext.c218 provides function, lboxctl2.c317 and text wrappers consume it; usercli.h943 same argument shape, /Gz matches WINAPI. Captured caller context supplies original drawing fields. Retain.

Reviewed preimage SHA256 52c9ae9c656265d7cf3bd74d07e7d3f83ab71b3dcbf7e633c9a94779bffa0259. Current SHA256 52c9ae9c656265d7cf3bd74d07e7d3f83ab71b3dcbf7e633c9a94779bffa0259.

### 0398 src/compat/include/wow_edit_entry_bindings.h

Full original control table, per-call wow_edit_context, TLS declarations, canonical A/W entry/finalization/timer/combo helpers. Provider191 snapshots native metrics/monitor values, restores TLS on unwind, uses retained current-task WND, process-owned gcWheelDelta survives calls. Callback table uses original class indices/FNIDs not native opaque structures. No missing XP input found. Retain.

Reviewed preimage SHA256 b2e8c57e0ac1d83b1620965d8b0b34f4e7ebf277b7ecbc9a7cf0830d80a16269. Current SHA256 b2e8c57e0ac1d83b1620965d8b0b34f4e7ebf277b7ecbc9a7cf0830d80a16269.

### 0399 src/compat/include/wow_edit_lookaside_bindings.h

ZONE declarations, original USER/usercli multipass selection, process lock/heap aliases. Original rtlinit/ntstubs own allocation algorithm; gcsLookaside supplied before controls. Native pointers remain pointer width, segment/block sizes ULONG, no guest-zone claim. Multipass confines original declarations. Retain.

Reviewed preimage SHA256 810e85481ad0065ae727057e851e01395c5d53ba0cf4f772e70406d5b3fa8f28. Current SHA256 810e85481ad0065ae727057e851e01395c5d53ba0cf4f772e70406d5b3fa8f28.

### 0400 src/compat/include/wow_edit_lookaside_provider.h

Bind/ready declaration pair. Provider192 validates same-address rebinding and InitOnce; static original process lock outlives controls. Existing lookaside fixture covers null/conflicting bind. Retain.

Reviewed preimage SHA256 63fce9925c3994212de8b773b7a3e770843d52b8b8356edfa1079bc034aaff60. Current SHA256 63fce9925c3994212de8b773b7a3e770843d52b8b8356edfa1079bc034aaff60.

### 0401 src/compat/include/wow_edit_memory_bindings.h

All original callback-variable aliases, retail non-evaluating UserAssert, Get/ReleaseEditDS and TellWOWThehDlg. Uses single existing registered W32 table; original dlgmgr.c1461/1477/1494 supplies DS/dialog functions, dlgbegin consumes. Allocation/free/word-break policy stays original, no parallel heap owner. Retain.

Reviewed preimage SHA256 5efa93ad8899856f3fa706d24920125fc133854372b941142d7d0e288b7e6ba3. Current SHA256 5efa93ad8899856f3fa706d24920125fc133854372b941142d7d0e288b7e6ba3.

### 0402 src/compat/include/wow_edit_menu_bindings.h

WOW module handle and selected-client menu/native-focus/message aliases. Original DllInitialize owns loaded module; resources belong WOW32 rather than modern USER32. Menu wrappers reconcile guest views around native calls; no additional menu lifecycle. Retain.

Reviewed preimage SHA256 310eb61388791e600ca72c97a37fd271109cd66712a23dc903c90cacec226b18. Current SHA256 310eb61388791e600ca72c97a37fd271109cd66712a23dc903c90cacec226b18.

### 0403 src/compat/include/wow_edit_native_bindings.h

Native-thread/control includes plus counted LARGE_STRING setter declaration. Provider193 binds actual original text capture to native setter without assuming modern private layout; callback has DLL lifetime. Retain.

Reviewed preimage SHA256 3abf263c752837c412d4f371cc526c8c10a5a70a7d778b0b07ae6c2817690d37. Current SHA256 3abf263c752837c412d4f371cc526c8c10a5a70a7d778b0b07ae6c2817690d37.

### 0404 src/compat/include/wow_edit_state_bindings.h

Required original lookaside/memory/state includes and finalize/FNID helpers. Provider194 and189 operate only inside retained task/borrow scope; canonical original finalize, no application-subclass replay. Retain.

Reviewed preimage SHA256 36f668c18f041545ef91030c760bdf23bcbd9e2089b860148b831e2f43c3594f. Current SHA256 36f668c18f041545ef91030c760bdf23bcbd9e2089b860148b831e2f43c3594f.

### 0405 src/compat/include/wow_full_user_handle.h

Complete GetFullUserHandle body. I018/P9 explicitly already verified selected XP recovery algorithm; old attribution is not evidence of NT4 debt. Actual sole inclusion wow_user_object_bindings.c24 supplies bounded shared handle metadata; returns full window uniqueness or original short fallback for dead DDE peers. Does not create ownership or guess native HWND pointer. Retain, reuse I018.

Reviewed preimage SHA256 1ddb8a1dbb3394c43341c364012016e71eedd77d33628737eff24524993bbae3. Current SHA256 1ddb8a1dbb3394c43341c364012016e71eedd77d33628737eff24524993bbae3.

### 0406 src/compat/include/wow_gdi_alias.h

XP system-color upper bound and all alias/delete/close declarations. WINVER>=0501 selects COLOR_MENUBAR, shared with fixed brush capacity. Provider197 supplies finite14-bit index aliases, native USER/GDI remain validity authority. DWORD native handles never truncated into guest slot identity. Retain.

Reviewed preimage SHA256 5152c09ec81e52c37dc03c5a6c314fbd6effcfcd087cd1194d647d26d61a8df3. Current SHA256 5152c09ec81e52c37dc03c5a6c314fbd6effcfcd087cd1194d647d26d61a8df3.

### 0407 src/compat/include/wow_gdi_lifetime.h

Three destruction aliases only. Provider197 retires alias only after successful native DeleteObject/DeleteDC; CloseMetaFile returns newly created metafile. Shared original thunk callers retain normal result semantics. Retain.

Reviewed preimage SHA256 570a0815ba2d46814a148e311fbbcd0af108b7b88c8a6e7be28d31c1326109a0. Current SHA256 570a0815ba2d46814a148e311fbbcd0af108b7b88c8a6e7be28d31c1326109a0.

### 0408 src/compat/include/wow_hard_error.h

LONG WINAPI function type, bind and function declaration. ULONG_PTR parameter array retains native pointer width; original status/options scalars remain32-bit. Provider198 delegates real decoder/dialog, process-static callback bound before use; missing provider returns STATUS_NOT_IMPLEMENTED rather than fake response. Retain.

Reviewed preimage SHA256 6336ed2c0df70aecc42fa07676c576eb8739949f50717a3acf55ce8267b516e7. Current SHA256 6336ed2c0df70aecc42fa07676c576eb8739949f50717a3acf55ce8267b516e7.

### 0409 src/compat/include/wow_hook_callback.h

Context fields and four callback operations plus bind. Actual original capture/restore/type/invoke callbacks bound by DLL template; scoped hook provider199 retains task/window roots and restores nested context. LONG payload is selected x86 original hook shape. User-approved unsupported journal record/replay stays unsupported, not new debt. Retain.

Reviewed preimage SHA256 be156ccee16fc9956ee0231219d74aa115ac116b4694e9adf6bf2d2177d1f652. Current SHA256 be156ccee16fc9956ee0231219d74aa115ac116b4694e9adf6bf2d2177d1f652.

### 0410 src/compat/include/wow_hook_native_binding.h

One public-shaped SetWindowsHookExA wrapper declaration. Provider200 only normalizes same-module/same-process live-thread case, otherwise lets native validation decide. OpenThread temporary closed; borrowed module lifetime follows DLL. Retain.

Reviewed preimage SHA256 f9fdfb2100557f146938e117a40e1e8da2a995f2e8d3530d847e98aa2cacb88b. Current SHA256 f9fdfb2100557f146938e117a40e1e8da2a995f2e8d3530d847e98aa2cacb88b.

### 0411 src/compat/include/wow_icon_size.h

HICON/step/int-output declaration. Provider201 releases GetIconInfo bitmaps, validates overflow. Height intentionally mask-inclusive: original btnctl.c871–872 halves it. Do not change to simple public display height. Retain.

Reviewed preimage SHA256 19a3fc43126b802c82f852eb5eca44d2341970ae6cfb7298964236fc3f8fadfd. Current SHA256 19a3fc43126b802c82f852eb5eca44d2341970ae6cfb7298964236fc3f8fadfd.

### 0412 src/compat/include/wow_idle_hook_binding.h

Task-state callbacks and dispatch/hook/current observer APIs. Provider202 borrows original TD registration and current native-thread identity; callback scope unwinds before native next-hook. Direct TaskMan dispatch distinct from hook-chain forwarding. Immutable process table, no new registry. Retain.

Reviewed preimage SHA256 f7962876cbf538762f1a0a60abff986757644d59d5c36829e2c45a78c18bfb5c. Current SHA256 f7962876cbf538762f1a0a60abff986757644d59d5c36829e2c45a78c18bfb5c.

### 0413 src/compat/include/wow_input_group_bindings.h

Finite original desktop membership/attachment structures, AddAttachment/Recalc2 and selected symbolic aliases. I026/P13 original connectivity algorithm uses caller-held runtime lock; destroy_queue callback updates scratch labels, not native kernel queues. Modern AttachThreadInput policy remains in lifecycle provider. Retain.

Reviewed preimage SHA256 f522c6ef0bfedc1c5b60d3b9cc97ff00eb3e83966768f6a6ec060b330380ff39. Current SHA256 f522c6ef0bfedc1c5b60d3b9cc97ff00eb3e83966768f6a6ec060b330380ff39.

### 0414 src/compat/include/wow_input_group_lifetime.h

Owner/opaque plan and initialize/prepare/commit/release/retire. Provider203, real task_lifecycle prepare566/commit351/retire1651. Plan allocated before task commit; native links own only successful increments. Retire precedes closing native thread handle1659, avoiding reused TID detach. Retain, reuse P13.

Reviewed preimage SHA256 570cd98210fd0edeefa1b0ad3e721073156c4050fab3334d2e4a73660ee2c226. Current SHA256 570cd98210fd0edeefa1b0ad3e721073156c4050fab3334d2e4a73660ee2c226.

### 0415 src/compat/include/wow_list_native_bindings.h

Single BOOL no-argument reset declaration. Provider205 resolves named modern NtUserResetDblClk, actual lboxctl2 original SFI__RESETDBLCLK maps symbolically through395. Failure explicit/retryable, no obsolete NT4 syscall number or tracking-state duplicate. Retain.

Reviewed preimage SHA256 e639bf6d634bd7bdc3f4df3ef2b5bc2c76307b666f5006f17fcd83f43360a095. Current SHA256 e639bf6d634bd7bdc3f4df3ef2b5bc2c76307b666f5006f17fcd83f43360a095.

### 0416 src/compat/include/wow_menu_client_bindings.h

All created/observed/local tree, refresh/retire/forget/destroy/full-handle/cleanup declarations. Provider206 stages complete original query graph before publication; only allocation registers creator, borrowed observations do not acquire native ownership. task lifecycle/native menu wrappers serialize guest entry; native DestroyMenu remains authoritative. Retain.

Reviewed preimage SHA256 3a2175e9e9ef9cbcab7dc86a219092e6a7b986f8ab399bb9d6c45f529083a97b. Current SHA256 3a2175e9e9ef9cbcab7dc86a219092e6a7b986f8ab399bb9d6c45f529083a97b.

### 0417 src/compat/include/wow_menu_native_bindings.h

Retain. Declarations match reviewed wow_menu_native_bindings.c; redirects only enabled in original thunk/menu client compile, not implementation. Native menu IDs use UINT_PTR where public API requires; TrackPopup results preserve command-return bits. No recursive macro provider or fake menu object.

Reviewed preimage SHA256 8584fc4521737beefae3bdb79ae83b5dcadc77d9480ae902c9346cacb57a2e64. Current SHA256 8584fc4521737beefae3bdb79ae83b5dcadc77d9480ae902c9346cacb57a2e64.

### 0418 src/compat/include/wow_menu_parser_bindings.h

Retain. Original clmenu retains parser and uses bound task CLIENTINFO. Checked all reached thunked-item calls at clmenu.c147/288/442: insertion TRUE, with original position argument retained. Redirect to InsertMenuItemW does not discard a reached modification operation. Native providers own menus and original parser owns template interpretation/failure destroy. Selected-only declarations do not invent general private USER API coverage.

Reviewed preimage SHA256 cc57fc1ff51e31e97137f0c63144e21027a141aaf54a88778b8a734d01258002. Current SHA256 cc57fc1ff51e31e97137f0c63144e21027a141aaf54a88778b8a734d01258002.

### 0419 src/compat/include/wow_menu_resource_bindings.h

Retain. Registered original PFNWOWHANDLERSIN resource callbacks remain authority after registration; before registration native resource functions supply original initial behavior. Parameter order explicitly converts macro module/name/type to callback module/type/name. Unlock/lock preserve module argument for guest callback; no second registration table.

Reviewed preimage SHA256 97a61ab949f715339fe35369f53596c5b657d269ca8a835c4b4c1d9278c11719. Current SHA256 97a61ab949f715339fe35369f53596c5b657d269ca8a835c4b4c1d9278c11719.

### 0420 src/compat/include/wow_message_lifetime.h

Retain. Existing call scratch tracks completed acquisitions; actual consumers wcommdlg/wmdisp32/wowhooks invoke finish32. finally always restores stack even if unwind fails. Task pointer and cursor belong to active original continuation, not independent allocation registry. C definitions remain original resource cleanup owner; no new XP mismatch.

Reviewed preimage SHA256 1430ef2d0cdc335b1be30850565f753dac7693d5cc1f7d5b171140ef70887fca. Current SHA256 1430ef2d0cdc335b1be30850565f753dac7693d5cc1f7d5b171140ef70887fca.

### 0421 src/compat/include/wow_message_progress.h

Retain. Bits used symmetrically in wmsg16.c and wmdisp32.c acquisition/unwind (header/data and node flags), marking success not attempts. Project call-local progress is not an XP shared structure to replace. No added queue/state owner.

Reviewed preimage SHA256 3a285f40d3b49ae88b9e9d2c22d8463224f9b47050f9eec91a7d65f085d38e7c. Current SHA256 3a285f40d3b49ae88b9e9d2c22d8463224f9b47050f9eec91a7d65f085d38e7c.

### 0422 src/compat/include/wow_multibyte.h

Retain. Original chartran MBToWCSEx callable shape and CP0 default macro; consumers already supply Windows scalar types. No independent encoding implementation or modern WCHAR count mismatch introduced in header.

Reviewed preimage SHA256 904ce5abe9f469cad620f922706d47b2622a1b2521a1b9fa0e16fa736816e2ff. Current SHA256 904ce5abe9f469cad620f922706d47b2622a1b2521a1b9fa0e16fa736816e2ff.

### 0423 src/compat/include/wow_native_controls.h

Retain. Reviewed modern x86 exported-leaf provider has exact explicit16-byte counted descriptor with buffer at8/high at12 and pointer-size assertions. This is intentionally not XP LARGE_STRING; conversion is separate at429. Existing SetSystemTimer wrapper keeps source fourth parameter while validated selected calls passNULL; native provider uses3 slots. No ABI copied from comment alone.

Reviewed preimage SHA256 cccc376206d8baf9ede99792f2480465d12923627a53fe1a6b0da8e97d5af798. Current SHA256 cccc376206d8baf9ede99792f2480465d12923627a53fe1a6b0da8e97d5af798.

### 0424 src/compat/include/wow_native_dialog.h

Retain. Native create boundary accepts resolved atom, full parent and descriptor; real caller wow_dialog_native_bindings verifies ready first. Provider handles modern17-slot service; header does not assert XP syscall equivalence. Named services/lifetime already checked209.

Reviewed preimage SHA256 bdc298825772f9bc9233fcb62e7c2a6aa22ac3ad5fececa7d0b00de34c0e8c47. Current SHA256 bdc298825772f9bc9233fcb62e7c2a6aa22ac3ad5fececa7d0b00de34c0e8c47.

### 0425 src/compat/include/wow_native_environment.h

Retain. Implementations use IsGUIThread/GetSystemInfo/named ShowStartGlass. GUI state conversion/query is shared rather than TEB-offset replica; no unsupported host operation silently succeeds.

Reviewed preimage SHA256 f7338ab4ff58712f44f14a76c45343ff244bf79ad3eff71e957b991396c12f92. Current SHA256 f7338ab4ff58712f44f14a76c45343ff244bf79ad3eff71e957b991396c12f92.

### 0426 src/compat/include/wow_native_extension_provider.h

Retain. DLL entry extension_provider binds original kernel-resource return, guarded callback, WK32ICallProc32, WMM32CallProc32, WOWYield16 and directed yield. Opaque guest frames never dereferenced by compat interface. Actual profiles.cmake original and adapter units use/Gz, matching WINAPI callback ABI.

Reviewed preimage SHA256 3f74ccc0d851214ce5e074850f5ee4c4db1c15f3fb586be6703aaf0f6f20154b. Current SHA256 3f74ccc0d851214ce5e074850f5ee4c4db1c15f3fb586be6703aaf0f6f20154b.

### 0427 src/compat/include/wow_native_gui_thread.h

Retain. Inclusion-only narrow reuse of425, no second implementation or task-local GUI status. Historical ConnectIfNecessary label is not an actual missing XP service.

Reviewed preimage SHA256 1185abe4e1a832c2bfffed53620d7d1544ab0140160c7c2b8702b0110de7f4a7. Current SHA256 1185abe4e1a832c2bfffed53620d7d1544ab0140160c7c2b8702b0110de7f4a7.

### 0428 src/compat/include/wow_native_process.h

Retain. Force include selected WOW units by tools/build/wow32/CMakeLists:59. Existing scheduler-aware MsgWait boundary and W32FreeTask opaque/Gz interposition preserve source callers; modern USER cannot directly update original worker scheduler. No autonomous dispatch queue inserted.

Reviewed preimage SHA256 4fc13dcd6c09cf809041836697e89833f8594ecf0d3a9d8732c6c72e61af6a45. Current SHA256 4fc13dcd6c09cf809041836697e89833f8594ecf0d3a9d8732c6c72e61af6a45.

### 0429 src/compat/include/wow_native_text_descriptor.h

Retain. Original LARGE_STRING stays C-owned. DLL attach binds wow_original_text_capture; wow_edit_native_bindings dispatches same synchronous copy. Borrowed buffer duration ends with native call, upper pointer word explicitly represented in423.

Reviewed preimage SHA256 417711039b8bdb70e74f9f45383f2ee4a4d6a4e11c158647ff07d763772c7bc1. Current SHA256 417711039b8bdb70e74f9f45383f2ee4a4d6a4e11c158647ff07d763772c7bc1.

### 0430 src/compat/include/wow_ole_descriptor_private.h

Retain. Actual consumer thoputil.cxx uses original descriptor conversion. Fixed XP thop.hxx:101–127 checked: STACK16INFO, STACK32INFO and every THUNKINFO field match; size56 and scResult28 assertions remain. SDK OBJECTDESCRIPTOR complete layout explicitly asserted. Public WOWGetVDMPointer/global-lock imports preserve original C1/C2 connection, not a new callback redesign. Historical provenance comment alone is not a discrepancy.

Reviewed preimage SHA256 2d8653c58bf2903ff0aacd13f2df87f4433a3c3b97a90ddbd32766925612522f. Current SHA256 2d8653c58bf2903ff0aacd13f2df87f4433a3c3b97a90ddbd32766925612522f.

### 0431 src/compat/include/wow_ole_descriptor_provider.h

Retain. HGLOBAL WINAPI(HANDLE,UINT) matches retained ConvertObjDescriptor and actual DLL attach binding. Immutable borrowed function used by compat dispatcher reviewed211. No conversion allocation ownership moves into header.

Reviewed preimage SHA256 c1ba59eee9391834fb5b2b5568a767ae41472a1873a5f31a7cfea7ae894316f3. Current SHA256 c1ba59eee9391834fb5b2b5568a767ae41472a1873a5f31a7cfea7ae894316f3.

### 0432 src/compat/include/wow_page_domain.h

Retain. Complete header read including callback pair and class/menu operations. Definitions in compat page-domain implementation; actual window borrow/creation/menu owners use exact-generation pins and copied numeric records. Guest SHAREDINFO differs explicitly from native gpsi; retirement cannot destroy retained alias/backing early. Host storage callback cannot enter guest or retain backing cycle. Original layout is supplied by actual projection provider, not declared by this header. No new pointer-width or signature mismatch found; reuse full implementation evidence, not assume declaration proves runtime correctness.

Reviewed preimage SHA256 b354b8bf3798ef897a61e46c94bb4768594d6e645fb1f8ba6fbb9e3404dc1332. Current SHA256 b354b8bf3798ef897a61e46c94bb4768594d6e645fb1f8ba6fbb9e3404dc1332.

### 0433 src/compat/include/wow_paths.h

Retain. Narrow declarations match mvdm_softpc_firmware.h/system_root.h providers already reviewed310/348; explicit cdecl and uint32 sizes. SYSTEM.INI shadow is worker-owned modern profile workaround, no second media source.

Reviewed preimage SHA256 825c47227327c51c053e4b047c5e1dde61f225b6755effe7e02457374ec0ce80. Current SHA256 825c47227327c51c053e4b047c5e1dde61f225b6755effe7e02457374ec0ce80.

### 0434 src/compat/include/wow_private_user_compat.h

Retain. Exact prototypes match reviewed resource/menu/default-bits implementations212. Output registration slots keep WORD/DWORD/HANDLE and WINAPI shapes. Does not redefine full original private USER structure; preserves native/guest resource ownership separation.

Reviewed preimage SHA256 9f92adab92c8f99bd3fb9ac776269582dcedfb142c075a583c580c5e26dbd59e. Current SHA256 9f92adab92c8f99bd3fb9ac776269582dcedfb142c075a583c580c5e26dbd59e.

### 0435 src/compat/include/wow_profile_native.h

Retain. Explicit native registry opening boundary retains PUNICODE_STRING, section UINT, ACCESS_MASK and policy DWORD pointer. Actual implementation213 accepts only admitted original sections/read access, no impersonated registry writes.

Reviewed preimage SHA256 13ed4b52fde6105efcd81d6673abd2bfb77b076de3fa6d5e90a7a0226e4a2bd2. Current SHA256 13ed4b52fde6105efcd81d6673abd2bfb77b076de3fa6d5e90a7a0226e4a2bd2.

### 0436 src/compat/include/wow_registration_provider.h

Retain completed S25 correction. WOW_USER_BUILD_INFO uses XP product free profile0x0501<<16 independent of modern SDK WINVER. clglobal.c actual output assignment consumes it; generated entry binds original callback exchange/lifecycle providers. Do not reclassify already fixed I005 as debt or infer build info from guest DBG.

Reviewed preimage SHA256 37787fcfb62674651b778d88a7a0e7fbeb6f5f115ab88a59f0d5442b94362542. Current SHA256 37787fcfb62674651b778d88a7a0e7fbeb6f5f115ab88a59f0d5442b94362542.

### 0437 src/compat/include/wow_registry.h

Retain. Scoped selected-original-reader aliases resolve shadow registry operations; Windows A-shaped lengths/types match provider. Distinct from guest DWORD token wrapper438. Does not expose native Windows registry handles to guest or promise writes through read facade.

Reviewed preimage SHA256 7361a514e495aba9e625c2467e72393780920fec192162d4ddcabc6e9978dabf. Current SHA256 7361a514e495aba9e625c2467e72393780920fec192162d4ddcabc6e9978dabf.

### 0438 src/compat/include/wow_registry_binding.h

Retain. Force included selected original wshell/wkernel in build CMakeLists:80 after windows.h. Reviewed implementation214 owns tokens, locks actual key usage and shutdown. Reg aliases preserve original conversion/deletion algorithms and API width; no direct host pointer stored in guest DWORD.

Reviewed preimage SHA256 c71619558787aa991ec41d33bff6b58978a7a57aca4dc996265f604b40e0c743. Current SHA256 c71619558787aa991ec41d33bff6b58978a7a57aca4dc996265f604b40e0c743.

### 0439 src/compat/include/wow_shared_clock.h

Retain.4096-byte host page and volatile32-bit tick fields; void* event/thread are host-only storage. Allocate/map/start/stop/unmap/dispose ordering matches source215 and actual page-domain lifecycle. Genuine publishing thread, not redundant same-thread queue. Existing clock test evidence reusable.

Reviewed preimage SHA256 2ec3cb1eab991dc24719e9616735ed57cdc260b61f0d722f16a643af1c100665. Current SHA256 2ec3cb1eab991dc24719e9616735ed57cdc260b61f0d722f16a643af1c100665.

### 0440 src/compat/include/wow_shared_user_abi.h

Retain. Single include owner for actual mirrored wowuserp.h, not duplicated callback table. FASTCALL override is pushed/popped only over table declaration, because selected non-i386 CCPU original producer and adapter compile/Gz. Native x86 SDK fastcall register ABI would be wrong for those producer callbacks; other internal FASTCALL definitions preserved. No unsupported branch restoration proposed.

Reviewed preimage SHA256 20a787f2951645e5feebf1f9ed1f6281afebea0c0e1c8def97336920810060bf. Current SHA256 20a787f2951645e5feebf1f9ed1f6281afebea0c0e1c8def97336920810060bf.

### 0441 src/compat/include/wow_standard_class_bindings.h

Retain. Original walias provider owns class classification; scoped native view includes ATOM/FNID/WNDCLASSEXA. Prepare/publish/cleanup phases and ownership match reviewed implementation217. Callback/runtime lock required before guest publication; no lazy replacement of removed registrations.23-atom XP output conversion is explicit, not silent legacy fixed-size copy.

Reviewed preimage SHA256 f3b9c2272fa6b45b99454eb0dcc2b0317fdce900cd9ce695054d60829c5aa47e. Current SHA256 f3b9c2272fa6b45b99454eb0dcc2b0317fdce900cd9ce695054d60829c5aa47e.

### 0442 src/compat/include/wow_standard_class_provider.h

Classify/name/atom/capture-name callbacks plus15 WALIAS-ordered FNIDs. Generated static provider supplies original identities, caller retains USER class lock, names borrowed. No new atom allocator or guessed modern private class order. Keep.

Reviewed preimage SHA256 a82a7dee2bae414efc42f44c960f0743128fdeec1bc10856995ac1fd19d2ea0d. Current SHA256 a82a7dee2bae414efc42f44c960f0743128fdeec1bc10856995ac1fd19d2ea0d.

### 0443 src/compat/include/wow_startup_exit.h

NOOP exit2 and local ConsoleHandle sentinel-2 are paired: wkman ExitVDM passes2; C BaseClient maps local sentinel into notify_started boolean before RPC. Not a real kernel console handle or cross-bitness pointer wire value. Existing startup/no-op evidence applies; keep.

Reviewed preimage SHA256 8adcc13e4f7000b1a7f1438ee3f4b6053c74d2b5e217527038f71b5e79e08ae6. Current SHA256 8adcc13e4f7000b1a7f1438ee3f4b6053c74d2b5e217527038f71b5e79e08ae6.

### 0444 src/compat/include/wow_startup_report.h

ULONG request/USHORT guest task/BOOL bind match actual mvdm_softpc_event_thread provider and registration bridge. Bind notification follows exact accepted startup receipt, not unconditional registration success; same separate-launch query used by caller. Keep.

Reviewed preimage SHA256 fd8d6b6abb8cfa9dba407d7c352ec603f1f5de94b45315710fa6c8c64e0e4b29. Current SHA256 fd8d6b6abb8cfa9dba407d7c352ec603f1f5de94b45315710fa6c8c64e0e4b29.

### 0445 src/compat/include/wow_task_cleanup_entry.h

Three static callbacks: uninitialized-task cleanup, async resource retirement, original free-task. Guest GlobalFreeAll boundary remains distinct from carrier/session/CPU unbinding. Generated original provider and P17 lifecycle keep exact TD until proper retirement. Keep.

Reviewed preimage SHA256 78f8f2d7a0b92eb673f8ea90dcd4ab9a46999f7c739cde36511849fac013af0c. Current SHA256 78f8f2d7a0b92eb673f8ea90dcd4ab9a46999f7c739cde36511849fac013af0c.

### 0446 src/compat/include/wow_task_event_binding.h

HANDLE→duplicated HANDLE, no kernel event pointer. Actual sole original exitwin caller supplies valid output storage. Provider duplicates same access, verifies EVENT_ALL_ACCESS and Event object kind, releases temporary on failure; caller owns successful duplicate. No NT4 layout dependency. Keep.

Reviewed preimage SHA256 5c8135110685d9888ef83c1d9b7cf6f19b385f76edbb7d924d84301f2ba1e3bc. Current SHA256 5c8135110685d9888ef83c1d9b7cf6f19b385f76edbb7d924d84301f2ba1e3bc.

### 0447 src/compat/include/wow_task_init_bindings.h

Read entire finite client-info/initops and original-only macro closure. Guest callback pair is inactive scalar projection, not lifetime owner. XP GACF2 mask includes FORCEFUSION; TIF_MEOW agrees fixed XP user.h3198. W32PF_WOW64 replaces obsolete flag (I010/P6). Journal callback fixedFALSE is user-approved unsupported boundary, not new blocker. Profile/start-cursor providers explicit. Keep.

Reviewed preimage SHA256 8afaad993d92d3669ea8a0c42c337e63f0dab4426a8333b960928bba0eebe06a. Current SHA256 8afaad993d92d3669ea8a0c42c337e63f0dab4426a8333b960928bba0eebe06a.

### 0448 src/compat/include/wow_task_lifecycle_provider.h

Six original scheduler/lifecycle operations use matching stdcall,12-parameter InitTask and explicit process/thread views. Native event/sleep ownership retained; generated static table binds actual original scheduler functions. Reuse234/P17 rather than claim scheduler reimplementation. Keep.

Reviewed preimage SHA256 8fe5df6427ef287bb9d9e6b5f0e4c23932e577cde604d083ad6d696393846cab. Current SHA256 8fe5df6427ef287bb9d9e6b5f0e4c23932e577cde604d083ad6d696393846cab.

### 0449 src/compat/include/wow_task_order_bindings.h

Full TDB/process/shared/thread/queue views, host-ops, scoped callback/execution and original macro mappings read. They are local explicit projections, not XP kernel binary overlays. Handles are owned duplicates; DestroyTask frees task/waiter but leaves thread/process. Lock release/wait/reacquire remains existing scheduler; host receives only sent messages, not parallel queue. QS_INPUT includes XP RAWINPUT (I007/P5). Retail assertions do not substitute actual runtime serialization. Keep.

Reviewed preimage SHA256 694c013b667a016f6e761072c24b39448d7dcb61b9186e38f61960e3d7392cc6. Current SHA256 694c013b667a016f6e761072c24b39448d7dcb61b9186e38f61960e3d7392cc6.

### 0450 src/compat/include/wow_task_profile_bindings.h

Original string/int/dword signatures, counted Unicode descriptor and explicit buffer capacities remain intact. PMAP boundary and process-heap allocation/native registry mapping are modern host boundary; profile provider binds original algorithm rather than duplicate parser. gdwPolicyFlags0 expresses no extra standalone policy owner. Existing221 audit applies; keep.

Reviewed preimage SHA256 5de10e57f583838433f25f2c17c66ae6c05572fe38ad7bf527774fd29eaea504. Current SHA256 5de10e57f583838433f25f2c17c66ae6c05572fe38ad7bf527774fd29eaea504.

### 0451 src/compat/include/wow_task_start_notification.h

Synchronous notification callback accepts ULONG with DWORD result; lifecycle controls one attempt and finalizes on exception. Product orchestration remains outside USER. Existing222/P17 covers failure/reentry/unwind, header adds no async ownership. Keep.

Reviewed preimage SHA256 d8bcb8edfee9bf516c8d49a13a8361b54ac955081aaed722e4362c8121b3219d. Current SHA256 d8bcb8edfee9bf516c8d49a13a8361b54ac955081aaed722e4362c8121b3219d.

### 0452 src/compat/include/wow_thunk_provider.h

Opaque original TD/VDMFRAME pointers only handed to original provider; capture/restore mode and fixed guest task/AX/argument/call/return fields preserve widths. Generated static exception/frame callbacks supply actual original behavior. No native structure copied into guest packet. Keep.

Reviewed preimage SHA256 bcc03a2d0698a389c5417d8dbf999ec6d24ad18b9b4b24b3bc94419cd0e24176. Current SHA256 bcc03a2d0698a389c5417d8dbf999ec6d24ad18b9b4b24b3bc94419cd0e24176.

### 0453 src/compat/include/wow_user_borrow_scope.h

Entire nested borrow, callback pair, exact-generation window/class graph and required-leave API read. Same-thread LIFO scopes reflect synchronous borrowing, not task completion order. Callback restored before retained storage release; failed leave consumed scope cannot be retried. Identity authority is existing page-domain/committed generations. Existing223 trace-path defect is separately tracked; this header does not introduce another issue. Keep.

Reviewed preimage SHA256 3b2b97d12548d321a72854921032b82cc9889aab19546e10b56352919d14235e. Current SHA256 3b2b97d12548d321a72854921032b82cc9889aab19546e10b56352919d14235e.

### 0454 src/compat/include/wow_user_capture_bindings.h

Original ANSI/LARGE capture signatures,261-WCHAR scratch descriptor, pointer/resource IS_PTR via ULONG_PTR, fixed x86 K-pointer aliases and heap macro shapes reviewed. Scratch belongs support TEB projection, not real modern TEB. Signed count representation warning does not change runtime width. No new ANSI/Unicode length mismatch identified. Keep.

Reviewed preimage SHA256 4072e7160303d4f6946a2499d00f1c516aefe9007564803d66b2562ee2ee1153. Current SHA256 4072e7160303d4f6946a2499d00f1c516aefe9007564803d66b2562ee2ee1153.

### 0455 src/compat/include/wow_user_client_view_layout.h

Full header and all compile assertions read: original structures imported from mirror, not recopied; public COM CLIPDATA collision scoped with push/pop; private type remaps restored. x86 pointer assertion plus MENU/ITEM/WND/CLS/WW offsets and WORD class task/flag widths enforce selected XP client ABI. These are owned projected objects, never modern USER internals. Keep.

Reviewed preimage SHA256 2107f10faef34f68a5af23bcae8e0c7be26e8c88cd1ab5f7dbfeaa66f5c5b187. Current SHA256 2107f10faef34f68a5af23bcae8e0c7be26e8c88cd1ab5f7dbfeaa66f5c5b187.

### 0456 src/compat/include/wow_user_declarations.h

PFNW32ET stdcall, WCB16_CDECL1, WOWGetVDMPointer DWORD/DWORD/BOOL and private scroll flags are narrow original declarations. Old attribution name alone is not a discrepancy. Actual original wcall16 uses admitted declarations after modern header guard conflict. No implemented behavior to relocate. Keep.

Reviewed preimage SHA256 f9f83c10e911a2648747b43a41dee9c3b4fe00fc38d90bdc0c84c4d13799a4db. Current SHA256 f9f83c10e911a2648747b43a41dee9c3b4fe00fc38d90bdc0c84c4d13799a4db.

### 0457 src/compat/include/wow_user_exception_filter.h

Confirmed fixed XP w32err.h772–773 retail FALSE branch returns EXCEPTION_EXECUTE_HANDLER without touching LastError. Macro rejects TRUE consumer at compile time rather than pretending to implement _W32ExceptionHandler. Matches current selected contract, no new fault swallowing policy. Keep.

Reviewed preimage SHA256 fd6f3eec7366cc4e76d94741e5b2d70a2e97019e08bdd49a4c0fbac5ccfd3829. Current SHA256 fd6f3eec7366cc4e76d94741e5b2d70a2e97019e08bdd49a4c0fbac5ccfd3829.

### 0458 src/compat/include/wow_user_failure.h

DWORD diagnostic fields and noreturn terminal invariant function have native stdcall and no scheduler authority. Existing223/231/etc trace-helper length defects are independently tracked; no reason to alter this declaration. Keep.

Reviewed preimage SHA256 2a79b888c7b69da5fd5487b8f219f74b944216eaa6876f56fda05d61175f8aa2. Current SHA256 2a79b888c7b69da5fd5487b8f219f74b944216eaa6876f56fda05d61175f8aa2.

### 0459 src/compat/include/wow_user_globals_binding.h

Complete opaque SERVERINFO/APIHOOK/ACCELCACHE declarations; CFNSCSENDMESSAGE uses ULONG_PTR correctly; ALWAYSZERO union retains XP fields. Resource lock/free and LPK default-provider prototypes remain original. No storage allocation or imported modern-private object layout. Keep.

Reviewed preimage SHA256 d14aca5a456db2b9145d0f3488070945dfed1bc40248ebfe006e8d1cf2e5beb9. Current SHA256 d14aca5a456db2b9145d0f3488070945dfed1bc40248ebfe006e8d1cf2e5beb9.

### 0460 src/compat/include/wow_user_message_bridge.h

Owner thread id and initialized state describe the actual public USER queue; sent-only nonremoving peek does not consume posted/WM_QUIT. Receive-wait restores existing native call scope. Existing226 provider review verifies no synthetic SMS list/second queue. Keep.

Reviewed preimage SHA256 f59052e610aafa839613792dc1ef7aade03ac915ab03a3f678aa6eeb32829ea4. Current SHA256 f59052e610aafa839613792dc1ef7aade03ac915ab03a3f678aa6eeb32829ea4.

### 0461 src/compat/include/wow_user_native_call.h

Borrowed execution/call edge and returned window/menu/payload identities, four bounded payload slots. Inline, ordinary and wait returns distinguish execution ownership; no pending-message association or asynchronous captured pointer. Existing226/227 onward providers and lifecycle tests apply. Keep.

Reviewed preimage SHA256 849c5fa603c9cbe977af9db3dadb08a96fc2d5343497d13b8f091a5b4575b5c1. Current SHA256 849c5fa603c9cbe977af9db3dadb08a96fc2d5343497d13b8f091a5b4575b5c1.

### 0462 src/compat/include/wow_user_native_extension.h

LoadLibraryExA/FreeLibrary/GetProcAddress preserve public shape; WOWCallback16/Ex and yield declarations match selected original x86 export shapes. Macros scoped to original thunk body, never provider, so no recursive redirection. Original conversion/x87 lifetime remains original. Existing227 covers full provider. Keep.

Reviewed preimage SHA256 5ae3d36993ceeeb64436f9c99cff1b103d306c4aebd5fde8fed28949f41e11b2. Current SHA256 5ae3d36993ceeeb64436f9c99cff1b103d306c4aebd5fde8fed28949f41e11b2.

### 0463 src/compat/include/wow_user_object_bindings.h

All publication/retirement/native/public/guest handle and relation refresh APIs read.65536 entries indexed by actual low word and separate native identities preserve generation; exact owned/public distinctions prevent unrelated HWND truncation. Expected allocation retained during retire; original-layout guest objects separate from native pointers. Existing228 provider review applies. Keep.

Reviewed preimage SHA256 c53170be1f2e8e77f233b07e48110619a24a1f7d4535f6aee5e78612b4aa3a75. Current SHA256 c53170be1f2e8e77f233b07e48110619a24a1f7d4535f6aee5e78612b4aa3a75.

### 0464 src/compat/include/wow_user_private_access.h

Entire declarations and original-only redirection block read. A/W message/text APIs remain distinct; HWND/HDC/HMENU/HHOOK/HDWP handles native; DWORD/LONG class/procedure words target fixed x86 product. INT_PTR EndDialog and PDWORD_PTR SendMessageTimeout preserve native widths. Macros do not apply to provider compilation. Original procedure origin distinguishes CPD/guest despite FFFF collisions. Existing230/236 native leaves audits apply; no newly divergent signature. Keep.

Reviewed preimage SHA256 cfee5f554a055b9abe25aafa9071aef8043851b6f4af4c3c9324b4a3d94cd2fb. Current SHA256 cfee5f554a055b9abe25aafa9071aef8043851b6f4af4c3c9324b4a3d94cd2fb.

### 0465 src/compat/include/wow_user_probe_bindings.h

SIZE_T range/ULONG alignment/ULONG_PTR ceiling and native RtlRaiseStatus preserve XP ProbeForRead policy with current process address ceiling. PAGE_SIZE4096 explicitly fixed selected x86 owner; not a generic host-page assumption. Retail PAGED_CODE/assert mappings have no functional side effects. Existing original probe fixture applies. Keep.

Reviewed preimage SHA256 16e4aa01ba4ba72ed2b6ab593d6565c44e2e4ce986e6acbe024e0f70b4f53461. Current SHA256 16e4aa01ba4ba72ed2b6ab593d6565c44e2e4ce986e6acbe024e0f70b4f53461.

### 0466 src/compat/include/wow_user_registered_callbacks.h

Opaque borrowed APFNWOWHANDLERSIN from the one existing registration, no copied second provider. Actual wow_user_registration_state accessor and readiness check gate EDIT entry; menu/resource macros consume same table inside established execution. Existing231 audit (trace defect separate) applies. Keep.

Reviewed preimage SHA256 dddba110a0fdd3797b08ddb11dc2b6c6d1ff3f93af5bee944631492f12aabfac. Current SHA256 dddba110a0fdd3797b08ddb11dc2b6c6d1ff3f93af5bee944631492f12aabfac.

### 0467 src/compat/include/wow_user_registration_state.h

All registered creation/init/class/hung/cleanup/module/handle/yield/wait/fill declarations. Actual provider registration_state.c, installed through registration_bridge and original clglobal table. XP creator has13 arguments rather than legacy WOW words; task cleanup/module unload distinguished. Original callback ABI remains explicit. Header unchanged; existing diagnostic-path repair belongs231.

Reviewed preimage SHA256 f7854de410745f713e95b8c01785a129ca87a1ea81414aade92fd045480472b1. Current SHA256 f7854de410745f713e95b8c01785a129ca87a1ea81414aade92fd045480472b1.

### 0468 src/compat/include/wow_user_runtime.h

Complete domain/thread structs, initializer, bind/unbind/enter/leave/callout/context APIs. Provider runtime.c uses INIT_ONCE/SRW and TLS, session binding owns storage. No actual XP PROCESSINFO/THREADINFO cast. Callout drops lock while caller retains borrow; reenter restores same domain. Retain.

Reviewed preimage SHA256 0548584b9bf09b96cda4cc6d84727983cf20845e5c460f77f2a0e0025b3e66ba. Current SHA256 0548584b9bf09b96cda4cc6d84727983cf20845e5c460f77f2a0e0025b3e66ba.

### 0469 src/compat/include/wow_user_session_binding.h

Host/runtime borrowed carrier and attach/detach. Provider session_binding.c registers thread hooks, rolls back initial binding, retains registration on failed release. Worker stops producers before detach; no session creation or second scheduler. Parent query uses narrow worker-state API. Retain.

Reviewed preimage SHA256 4f775ecdf38776e10a5b150f573c54d48a117e38f561fc3952bd655d6969051b. Current SHA256 4f775ecdf38776e10a5b150f573c54d48a117e38f561fc3952bd655d6969051b.

### 0470 src/compat/include/wow_user_task_lifecycle.h

Complete callbacks and carrier, init/register/publish/start acquire-complete/yield/wait/message/exit/dispose/unbind. Provider lifecycle.c composes original taskman/queue/exitwin and modern queue ownership. Comment correctly preserves xxxSleepTask normal FALSE result, not a generic success bool. Task/window resources retire before native-thread identity; module cleanup does not destroy thread carrier. Existing234 trace repair separate, no header defect.

Reviewed preimage SHA256 7c08bc3f2f126b9da0040f3ec3c54c19ccbfcfe4ac6b8d6f6dca7fb5d3050c97. Current SHA256 7c08bc3f2f126b9da0040f3ec3c54c19ccbfcfe4ac6b8d6f6dca7fb5d3050c97.

### 0471 src/compat/include/wow_user_thunk_scope.h

Invoke/exception/error-box APIs. Selected x86 original /Gz thunk WINAPI and __cdecl error-box shape explicit; provider thunk_scope.c binds real original thunk/exception functions. Borrow and execution scopes unwind, worker owns presentation. Opaque pointers prevent copied VDMFRAME/TD layout. Retain.

Reviewed preimage SHA256 b69b731ab991ca84a022efb597900b76aca45d2625e46e0f0f3999616c9db617. Current SHA256 b69b731ab991ca84a022efb597900b76aca45d2625e46e0f0f3999616c9db617.

### 0472 src/compat/include/wow_window_access_provider.h

Read complete provider table, layout query and creation input. DLL-entry bridge31/183 registers real original getset/layout operations; C provides private WND/WW/CLS knowledge, B retains scopes and storage. Call-local name transfers only on successful attachment; SIZE_T extent versus DWORD scalar widths appropriate. No arbitrary native USER private cast. Retain.

Reviewed preimage SHA256 208720df3121ae6a47ed834ce522d7a6a91b4d067aa9fc7142d3fa66f0e4e829. Current SHA256 208720df3121ae6a47ed834ce522d7a6a91b4d067aa9fc7142d3fa66f0e4e829.

### 0473 src/compat/include/wow_window_capture.h

Relationship sample, typed message roots and observation scratch functions. Provider capture.c uses native HWND queries/copy only, consumer object-bindings stages original graph. HWND remains native until publication, no hidden guest pointer or native ownership acquisition. Four-slot root capacity matches complete implementation review236. Retain.

Reviewed preimage SHA256 7db785eee758713bccbb9cdfdcdc608bcbda44e646222a055c9f9507108d5104. Current SHA256 7db785eee758713bccbb9cdfdcdc608bcbda44e646222a055c9f9507108d5104.

### 0474 src/compat/include/wow_window_client_state_bindings.h

Original x86 pointer setter alias/readers plus full owned-state/resource-state/name/graph/send API. Provider state/access files237–238 use retained exact generation and real original getset. Owned behavior state is distinct from borrowed observation, name buffer process-heap ownership explicit, native callout snapshots HWND and pins allocation. Retain.

Reviewed preimage SHA256 20b70d71801c432bfd94e6083a352a5ca87043399d99cd907cc95ee203d09240. Current SHA256 20b70d71801c432bfd94e6083a352a5ca87043399d99cd907cc95ee203d09240.

### 0475 src/compat/include/wow_window_creation_binding.h

A/W/XP/control creators, class-menu state, enrollment, observer and forwarding. Provider239 uses complete WW not original12-byte input, captures version/encoding before callbacks, releases GUI lock over native reentry. CBT transaction retires only its own borrow; unknown classes stay outside. Existing239 diagnostic repair not duplicated. Retain.

Reviewed preimage SHA256 a117c4890d34efdec8e9affd188ed89c7f8ffa1abc250c28800e7c2a0b8c8c84. Current SHA256 a117c4890d34efdec8e9affd188ed89c7f8ffa1abc250c28800e7c2a0b8c8c84.

### 0476 src/compat/include/wow_window_dispatch_bindings.h

Exact PFNWOWWNDPROCEX, target, XP two-high-bit procedure tag, cleanup and synchronous dispatch views. Existing class/window owners keep authority; typed wow_encoded distinguishes guest selector from native CPD. Actual DispatchClientMessage uses synchronous view, not a persistent duplicate WND. Retain.

Reviewed preimage SHA256 7c2a2e141158d95dc2e3c24c8e8260e364712c7ddb436cf7d33aa15dc9cf187b. Current SHA256 7c2a2e141158d95dc2e3c24c8e8260e364712c7ddb436cf7d33aa15dc9cf187b.

### 0477 src/compat/include/wow_window_graph.h

Complete numeric links/class descriptor/observation and validator. Provider graph.c validates full-generation identities and bounded65536-slot scratch; page-domain owner serializes and publishes. No native pointers encoded in observation. Graph validator explicitly does not promise native freshness. Retain.

Reviewed preimage SHA256 e11d06cb5b263b4269a89aa1fadc6bfea9ba49e01146abe621a7d508d596639d. Current SHA256 e11d06cb5b263b4269a89aa1fadc6bfea9ba49e01146abe621a7d508d596639d.

### 0478 src/compat/include/wow_window_procedure_entry.h

Immutable entry factory/reverse lookup/class carrier. Provider241 publishes x86 executable entry before native registration; worker lifetime intentionally preserves saved subclass predecessor after HWND destruction. Only owned entries decode; native CPD opaque. Retain.

Reviewed preimage SHA256 e92197a7b6b7e13b264d92991049459eddae29f3e5273661a3e820f66c0aebfd. Current SHA256 e92197a7b6b7e13b264d92991049459eddae29f3e5273661a3e820f66c0aebfd.

### 0479 src/compat/include/wow_window_words_binding.h

All resource-destroy, allocation/generation, attach/class/target, immutable dispatch/adoption, terminal, facts/state/graph/name/refresh/owner/refcount APIs read. Provider242 owns exact property/generation references, canonical original control cleanup precedes last release, rollback only its own property. No extra native window owner. Header consistent; trace buffer repair remains242.

Reviewed preimage SHA256 966b045f36effe3dc755b120674d80ef4dec1ea36992114a3e811bb15932be59. Current SHA256 966b045f36effe3dc755b120674d80ef4dec1ea36992114a3e811bb15932be59.

### 0480 src/compat/include/wow_worker_state.h

Single WINAPI active query; provider243 reads current compat_host_context, consumer lifecycle wait failure. No outer protocol or NT4 private layout. Retain.

Reviewed preimage SHA256 25faf85c1532fe11fd94c26f72225e266d60e105772461ea478f58de33c1dc34. Current SHA256 25faf85c1532fe11fd94c26f72225e266d60e105772461ea478f58de33c1dc34.

### 0481 src/compat/include/wow32_provider_private.h

Private USER word indices, flags, HLP/DROPFILESTRUCT, dialog/font/GDI declarations. Actual WOW32 original precomp consumes finite declarations, real word bindings provide storage rather than writing modern USER private slots. Native font/dialog providers are existing reviewed implementations; public system-color bound shared with fixed XP brush capacity. No new migration defect. Retain.

Reviewed preimage SHA256 9947f19624130e8e4a30bfc10842d6c2656ca10ffc02a2daaef664d1c063af4b. Current SHA256 9947f19624130e8e4a30bfc10842d6c2656ca10ffc02a2daaef664d1c063af4b.

### 0482 src/compat/include/zwapi.h

Complete Nt/Zw allocate/free/query declarations, MemoryBasicInformation. Actual original environ.c calls Zw at54/109/133/163/706/736/844/885; BaseClient uses Nt names. SIZE_T/ULONG_PTR native-size parameters and NTAPI preserve x64 boundary, x86 equivalent to XP. Caller owns region/base/output variables, NTDLL supplies implementation. Retain.

Reviewed preimage SHA256 dc08be2eb2500885220901864cd422dc6343308fa50c0d29a006d050a83e5f9f. Current SHA256 dc08be2eb2500885220901864cd422dc6343308fa50c0d29a006d050a83e5f9f.

### 0483 src/compat/include/button-drawing/precomp.h

All macros/includes: original resource selection, button-current context and atlas leaves. Existing Button invocation owns atlas, nested DrawState uses separate scope. Original drawing algorithm remains mngrayc/draw; no host global atlas race. Retain.

Reviewed preimage SHA256 4aff95d816260886e86e1ea8a94587a87e74bc40f82223cd274ab36eb981d3b2. Current SHA256 4aff95d816260886e86e1ea8a94587a87e74bc40f82223cd274ab36eb981d3b2.

### 0484 src/compat/include/control-client/default-precomp.h

Original default-window declarations/constants, original USER multipass and private helper prototypes. Uses default-message context, not EDIT metrics or native private USER state; WEFLAYOUTRTL matches XP field flag. Actual clmsg binding already reviewed177–179. Retain.

Reviewed preimage SHA256 207122b61c22d7450bb711d60c6b32d361a191f3a9054915da508273cf4b6b45. Current SHA256 207122b61c22d7450bb711d60c6b32d361a191f3a9054915da508273cf4b6b45.

### 0485 src/compat/include/control-client/precomp.h

Full selected-control/dialog composition reviewed: Release guards, original layout passes,2-byte dialog resource asserts, explicit native/current-state aliases, original getset policy, geometry/color/codepage/IME leaves, UI-state native query, diagnostic retail macros and private-name original dialog bodies. Original14-argument creator routes adapter rather than modern17-argument syscall. IMM functions are public synchronous operations; recovered original algorithms remain selected. No new confirmed wrong XP signature found. Retain.

Reviewed preimage SHA256 9726ca90c153630073bfd496ab25d6368b2dfcf3768f6563dbf9aef8968f46f2. Current SHA256 9726ca90c153630073bfd496ab25d6368b2dfcf3768f6563dbf9aef8968f46f2.

### 0486 src/compat/include/control-draw-state/precomp.h

Complete scratch/atlas/GDI/metric aliases. Native resources now call-local including nested invocation, so original global scratch lock becomes no-op only for this selected draw-state unit; not general synchronization removal. LocalFree matches existing MBToWCSEx allocation. Provider draw-state scope restores/destroys resources. Retain.

Reviewed preimage SHA256 992dc7748d0be09990215eff86f06dc6439c0dc20eae1fe04297900dffee0293. Current SHA256 992dc7748d0be09990215eff86f06dc6439c0dc20eae1fe04297900dffee0293.

### 0487 src/compat/include/control-drawing/precomp.h

All original drawing/text bindings, color-capacity compile assertion, GDI native leaves, source-private entry names and caller-version/codepage. Original DrawFrame/TabTextOut/DrawText algorithms retained; COLOR_MAX matches shared31-color capacity. Heap and GDI cleanup use same allocator/provider. Retain.

Reviewed preimage SHA256 c6e45750b47d95294501c3c10a568500a8b6abce2667bed065eb5bcd7061e2cc. Current SHA256 c6e45750b47d95294501c3c10a568500a8b6abce2667bed065eb5bcd7061e2cc.

### 0488 src/compat/include/control-geometry/precomp.h

Complete finite include-only wrapper. Original GetWindowBorders uses existing default-window context; no extra algorithm or private native geometry struct. Retain.

Reviewed preimage SHA256 65c28ced536af80e4fe7b6f3d3096b78efe48087e61843dbc0aa5d3087bf4619. Current SHA256 65c28ced536af80e4fe7b6f3d3096b78efe48087e61843dbc0aa5d3087bf4619.

### 0489 src/compat/include/generated/x86/prod/gdpvar.h

Whole-file comparison to fixed XP cvidc/gdpvar.h shows only trailing CurrentUniverse DWORD addition, TraceVector offset/size+4, GDP_PTR alias/blank. All other generated offsets match. Actual fixed XP host/nt_cpu.c291 requires GLOBAL_CurrentUniverse; blindly using smaller cvidc header fails that selected producer. Reuse S23 layout evidence: selected x86 GDP offsets563/3099 used by real CPU publication. Keep selected layout, not claim byte-equal XP.

Reviewed preimage SHA256 7b942fbf7d32c8f4f274f5cadf8612c15a67c3235488b4476e5a00970c058bb0. Current SHA256 7b942fbf7d32c8f4f274f5cadf8612c15a67c3235488b4476e5a00970c058bb0.

### 0490 src/compat/include/generated/x86/prod/PigReg_c.h

Full CpuRegsREC/NpxRegsREC/CpuStateREC declarations read:32-bit register values,16-bit selectors,FPSTACKENTRY array, IUH synch index. Fixed XP ccpu386/sascdef.c10 includes missing-generated PigReg_c.h; actual cvidc/pigger_c.h carries corresponding records. Selected production CCPU has no PIG execution branch; declaration is build prerequisite, not new guest ABI. No runtime provider to invent. Retain.

Reviewed preimage SHA256 fac49a3797900896f2c84a9c7484cb456312511482d80edf08305b5f034ec784. Current SHA256 fac49a3797900896f2c84a9c7484cb456312511482d80edf08305b5f034ec784.

### 0491 src/compat/include/generated/x86/prod/sas4gen.h

Whole-file comparison to fixed XP cvidc/sas4gen.h:44 added lines solely Sas_touch/VirtualiseInstruction/IsPageInstanceData typedef/vector/accessors; rest matches. Fixed XP selected ccpu386/sascdef.c77/79/137/139 itself requires first two expanded slots. Existing CCPU provider c_sas_touch/c_VirtualiseInstruction unsupported boundary and unused nonCCPU IsPageInstanceData are documented by SAS-vector audit; don't silently swap shorter video header or revive unsupported profile. CCPU maps selected calls directly to original c_sas/phy functions. Retain.

Reviewed preimage SHA256 7f4520389338f9d265ce4d4a3e72980356687aebc9ed836b4707d5a250519afa. Current SHA256 7f4520389338f9d265ce4d4a3e72980356687aebc9ed836b4707d5a250519afa.

### 0492 src/compat/include/text-measure/precomp.h

compat/include/text-measure/precomp.h: allocation, extent, prefix declarations

The client branch of C RTL text.c uses UserLocalAlloc with flags 0 for its temporary UTF-16 buffer; HeapAlloc/HeapFree therefore preserve that actual call's allocation/free contract. Native GetTextExtentPointW provides measurement; original prefix algorithm remains C. WINAPI declarations match the supported build convention. Retain; no need to invent XP kernel allocation support.

Reviewed preimage SHA256 cf5f830cad6c4c957323e0a17de56b8d475f7caaf0e2adf449325bfe087b97d4. Current SHA256 cf5f830cad6c4c957323e0a17de56b8d475f7caaf0e2adf449325bfe087b97d4.

### 0493 src/compat/include/wow-vdd/nt_vdd.h

compat/include/wow-vdd/nt_vdd.h: three VDD handle interfaces

Fixed XP public/sdk/inc/nt_vdd.h declares matching SHORT VDDAllocateDosHandle(ULONG,PVOID*,PVOID*), VOID VDDAssociateNtHandle(PVOID,HANDLE,WORD), HANDLE VDDRetrieveNtHandle(ULONG,SHORT,PVOID*,PVOID*). Explicit cdecl preserves the actual DLL boundary in /Gz consumers. Retain the production import subset.

Reviewed preimage SHA256 33e412a2e0ee6ab878d1ab795d9ca34fa148c7f8526d351fcad272db18c8f0e2. Current SHA256 33e412a2e0ee6ab878d1ab795d9ca34fa148c7f8526d351fcad272db18c8f0e2.

### 0494 src/frontend-base/channel.c

frontend-base/channel.c: transfer, serving loop, start/stop and accessors

NTCON console_channel.c supplies callbacks. Channel owns worker duplicate, pipe, overlapped event and thread; input readiness/context are borrowed. Partial transfers loop, cancellation drains before releasing buffers, thread finish precedes readiness notification, stop joins before release and retains storage on join failure. Bind/start failure is handled by the caller's frontend_io_channel_stop, which forgets session ownership and releases streams/video. Retain modern transport, not an XP CSR replacement ABI.

Reviewed preimage SHA256 f123bebaa9b31a78ecdf3ac9feb77d404f4226deabb14d5a6d107ebda0fbba98. Current SHA256 f123bebaa9b31a78ecdf3ac9feb77d404f4226deabb14d5a6d107ebda0fbba98.

### 0495 src/frontend-base/channel.h

frontend-base/channel.h: callback and lifetime contracts

Matches 494 and NTCON provider: consumed worker reference on failure/success, borrowed context until stop, serving-thread finish, blocking callback includes stop/worker. Retain.

Reviewed preimage SHA256 266f1e850b7e6bd326f18f066e5f63234fcdcd8e29c9c97e32ce887a08665a9a. Current SHA256 266f1e850b7e6bd326f18f066e5f63234fcdcd8e29c9c97e32ce887a08665a9a.

### 0496 src/frontend-base/service.c

frontend-base/service.c: start, servicing, retirement, failure and stop

NTCON session_service.c supplies broker/channel providers. Broker remains retirement authority; EOF is not retirement permission. Retirement checks precede processing/join, channel stops before disconnected acknowledgement. Failed control falls back to broker lifetime rather than releasing an active owner. Retain genuine cross-thread/process service.

Reviewed preimage SHA256 47dfe711abcb31daaf93f704c5e386a694946f9c2ed8de39ea506e543031fa89. Current SHA256 47dfe711abcb31daaf93f704c5e386a694946f9c2ed8de39ea506e543031fa89.

### 0497 src/frontend-base/service.h

frontend-base/service.h: service callbacks/state surface

Borrowed broker/context and owned service thread obligations match 496 and actual NTCON startup. Retain; no XP structure/layout claim.

Reviewed preimage SHA256 2c400da88ea93275ba245fabe24a18e21f1c83053bc57593f8d7eae45f6584dc. Current SHA256 2c400da88ea93275ba245fabe24a18e21f1c83053bc57593f8d7eae45f6584dc.

### 0498 src/lib-nxvm/lib/base/input.c

lib-nxvm/lib/base/input.c: decoder/reset/text transitions

Backend-neutral decoder emits mapped physical keys first; UTF-16 surrogate state belongs to each native source, matching repeat count before forming a scalar. Invalid/unmatched low surrogate rejected; resets discard pending state on source handoff. Retain independent modern mechanism.

Reviewed preimage SHA256 84106834cc2c09baed5c076956559f469d45a33aa5b0b0cc2245f0e2f25585bf. Current SHA256 84106834cc2c09baed5c076956559f469d45a33aa5b0b0cc2245f0e2f25585bf.

### 0499 src/lib-nxvm/lib/base/input.h

lib-nxvm/lib/base/input.h: internal platform declarations

Two platform functions are supplied by Win32 input.c, not guest/XP private ABI. Retain.

Reviewed preimage SHA256 b9c6216148c60b677bba5b84dc257636af4e081cbbcb246709a15bbd177c2cbd. Current SHA256 b9c6216148c60b677bba5b84dc257636af4e081cbbcb246709a15bbd177c2cbd.

### 0500 src/lib-nxvm/lib/base/input_adapter_interface.h

lib-nxvm/lib/base/input_adapter_interface.h: decoder API and state

State is caller-owned per source; accepted input can legitimately emit zero events while buffering a prefix or suppressing a transition. Matches decoder and platform adapters. Retain.

Reviewed preimage SHA256 f0b092ce078e27b5d0913505796c1e59f50ade9e316176acc52ea6a8b790802f. Current SHA256 f0b092ce078e27b5d0913505796c1e59f50ade9e316176acc52ea6a8b790802f.

### 0501 src/lib-nxvm/lib/base/input_interface.h

lib-nxvm/lib/base/input_interface.h: keys/events/modifiers

Neutral logical and physical identities, repeat and Unicode scalar representation consumed by KVM input routing. Not binary-compatible VK or XP input records by design. Retain.

Reviewed preimage SHA256 eb018c8a63f96f1bb58aa86912e68e201a7ae3488b671f0531ac9b53f1542e41. Current SHA256 eb018c8a63f96f1bb58aa86912e68e201a7ae3488b671f0531ac9b53f1542e41.

### 0502 src/lib-nxvm/lib/base/sync.c

lib-nxvm/lib/base/sync.c: events, waits, tasks, locks

Wait cap leaves the cancellation slot within native 64-object limit, cancellation has priority, statuses distinguish failure. Task failure releases partially acquired objects; destruction retains ownership if join fails. Retain shared modern synchronization.

Reviewed preimage SHA256 1f4b176855a47f46f4850faae2fb4bb75367c210a7a1bcccee7571d9ff7170c6. Current SHA256 1f4b176855a47f46f4850faae2fb4bb75367c210a7a1bcccee7571d9ff7170c6.

### 0503 src/lib-nxvm/lib/base/sync.h

lib-nxvm/lib/base/sync.h: internal provider layout

Embedded task base and platform entry points match Win32 task allocation; one allocation and corresponding destructor. Retain.

Reviewed preimage SHA256 6bd490041eed0a423d9a0835bfe4b89847de0cf14ecfe73735a7cd715e54b4c8. Current SHA256 6bd490041eed0a423d9a0835bfe4b89847de0cf14ecfe73735a7cd715e54b4c8.

### 0504 src/lib-nxvm/lib/base/sync_interface.h

lib-nxvm/lib/base/sync_interface.h: public synchronization contracts

Event/reset modes, borrowed handles and task lifecycle align with provider. Nonrecursive use policy does not require the Win32 recursive CS implementation to reject recursive callers. Retain.

Reviewed preimage SHA256 c867b4e6ae002570773d08f1fec9a9c30cc46c5f5863bd7e7f06501f01653d37. Current SHA256 c867b4e6ae002570773d08f1fec9a9c30cc46c5f5863bd7e7f06501f01653d37.

### 0505 src/lib-nxvm/lib/base/text.c

lib-nxvm/lib/base/text.c: bounded/unbounded UTF-8 validators

Checks continuation length, overlong encoding, surrogate interval and Unicode maximum; bounded span permits embedded NUL while C-string entry stops at NUL. Zero-length nullable span is intentional. Retain.

Reviewed preimage SHA256 a16acd788196566d200067612006b834345905a129b22116a72c9f1655780b77. Current SHA256 a16acd788196566d200067612006b834345905a129b22116a72c9f1655780b77.

### 0506 src/lib-nxvm/lib/base/text_interface.h

lib-nxvm/lib/base/text_interface.h: text declarations

Consumer-visible bounded/string contracts match 505; no XP encoding ABI emulation. Retain.

Reviewed preimage SHA256 14eabe0722606c91b2d2a0c9900ade4156224aa4989aafa9eabb55657da05cad. Current SHA256 14eabe0722606c91b2d2a0c9900ade4156224aa4989aafa9eabb55657da05cad.

### 0507 src/lib-nxvm/lib/base/win32/input.c

lib-nxvm/lib/base/win32/input.c: key/scan conversion

Native wrapper supplies key scan and VK translation; unsupported non-BMP scan mapping returns failure, Unicode path is separate. Logical neutral identity and physical scan identity remain distinct. Retain.

Reviewed preimage SHA256 eda85b96e13736df68a7d418100632ba35c107e26029a54fe4047d55e30f79c3. Current SHA256 eda85b96e13736df68a7d418100632ba35c107e26029a54fe4047d55e30f79c3.

### 0508 src/lib-nxvm/lib/base/win32/sync.c

lib-nxvm/lib/base/win32/sync.c: Win32 event/task/lock implementation

Native handle waits and task thunk use explicit Win32 calling convention; embedded base layout matches 503. Validates native wait count and maps failures without claiming guest kernel wait semantics. Retain.

Reviewed preimage SHA256 da9c7497de92ef08610980d4f2d4d6a827070d0c26e601a5a560b7e4c8497d18. Current SHA256 da9c7497de92ef08610980d4f2d4d6a827070d0c26e601a5a560b7e4c8497d18.

### 0509 src/lib-nxvm/lib/kvm-base/component.c

lib-nxvm/lib/kvm-base/component.c: identity, controls, failure, retirement, destroy

Production kvm-window/window.c binds join/dispose. Win32 worker join at component.c:1100 requires actual thread exit, otherwise lib_process_exit_immediate; only after confirmed exit may it return cleanup error. Thus base destroy's subsequent dispose does not free a live worker on a normal return. Source IDs do not wrap/reuse; accepted enqueue followed by failed wake remains an asynchronous fault, not duplicate caller ownership. Retain.

Reviewed preimage SHA256 1cc7f7bcf2c54097efcfb4e55651b02e7599339fb4ad488e049349391ab4812b. Current SHA256 1cc7f7bcf2c54097efcfb4e55651b02e7599339fb4ad488e049349391ab4812b.

### 0510 src/lib-nxvm/lib/kvm-base/component_interface.h

lib-nxvm/lib/kvm-base/component_interface.h: component contracts

Matches actual worker join requirement; callback context/source borrowing extends through retirement and self-destroy is forbidden. Retain.

Reviewed preimage SHA256 89ab9619582f5ffa365dadeceb2e89ece94a4e064fa783ab5313a5d9845af473. Current SHA256 89ab9619582f5ffa365dadeceb2e89ece94a4e064fa783ab5313a5d9845af473.

### 0511 src/lib-nxvm/lib/kvm-base/event_interface.h

lib-nxvm/lib/kvm-base/event_interface.h: event/source descriptors

Stable source identity accompanies borrowed pointer, reset and retired events define release boundary. No XP message binary layout assumed. Retain.

Reviewed preimage SHA256 eaefa7f83572cd8e6836ee6f71b9d7853b207966f8f72858871e4c84bf98683f. Current SHA256 eaefa7f83572cd8e6836ee6f71b9d7853b207966f8f72858871e4c84bf98683f.

### 0512 src/lib-nxvm/lib/kvm-base/frame_exchange.c

lib-nxvm/lib/kvm-base/frame_exchange.c: four-slot frame lifecycle

Writer/pending/processing/displayed/latest ownership protects active readers; producer writes only its exclusive slot. Failed processing requeues only if still newest; redraw preserves current/latest; detach requires producer/consumer quiescence. Callback retirement happens only for unheld slots. Retain actual cross-thread frame exchange.

Reviewed preimage SHA256 369bf435d33789c2c1111eb8677b1f430c42d1543091c5c26168634d0ea8d6be. Current SHA256 369bf435d33789c2c1111eb8677b1f430c42d1543091c5c26168634d0ea8d6be.

### 0513 src/lib-nxvm/lib/kvm-base/frame_exchange_interface.h

lib-nxvm/lib/kvm-base/frame_exchange_interface.h: ownership contracts

Quiescence, retire callback non-reentrancy and immutable published frame obligations match 512 and KVM consumers. Retain.

Reviewed preimage SHA256 a6bf67af86a8572c7edf24af1256847fed6b87ce0df422ebde7783564da8ac04. Current SHA256 a6bf67af86a8572c7edf24af1256847fed6b87ce0df422ebde7783564da8ac04.

### 0514 src/lib-nxvm/lib/kvm-base/frame_interface.h

lib-nxvm/lib/kvm-base/frame_interface.h: cell/frame validation and cursor helpers

Five-byte cell layout asserted; stride/capacity use cells, palette bounds and row multiplication checked. Cursor spans clip/merge and per-cell attributes validate against declared banks. Independent host frame interface, not a copied XP VGA structure. Retain.

Reviewed preimage SHA256 e5b194122d8e85683cfb8f5af502c8aab34156d6d12d103960d2595df632f349. Current SHA256 e5b194122d8e85683cfb8f5af502c8aab34156d6d12d103960d2595df632f349.

### 0515 src/lib-nxvm/lib/kvm-base/hotkey.c

lib-nxvm/lib/kvm-base/hotkey.c: capture, held ledger, dispatch and failure

Held state keyed by scan/E0 maintains identity through layout changes; pending modifiers become consumed or delivered consistently, make/break balance retained. Allocation overflow checked; terminal sink failure requires discard. Genuine input policy, not journal record/playback implementation. Retain.

Reviewed preimage SHA256 0b92d5caaa394eb73674a539e856e70f9b2ed48f79506b645fbd22306092ae28. Current SHA256 0b92d5caaa394eb73674a539e856e70f9b2ed48f79506b645fbd22306092ae28.

### 0516 src/lib-nxvm/lib/kvm-base/hotkey_interface.h

lib-nxvm/lib/kvm-base/hotkey_interface.h: hotkey API/lifetime

Bounded definitions, duplicate-chord rejection and borrowed held snapshot lifetime match implementation. Retain.

Reviewed preimage SHA256 5ec0b9d94a3f3b115e710c2b3ab2a2f2d44997248d4d19d559813ecdb87cf71f. Current SHA256 5ec0b9d94a3f3b115e710c2b3ab2a2f2d44997248d4d19d559813ecdb87cf71f.

### 0517 src/lib-nxvm/lib/kvm-base/input.c

Emit physical record; scalar validation rejects surrogate/out-of-range; mapping fallback emits text; synthetic chord snapshots same matcher ledger, releases only keys it owns, repeat/decode dispatch preserves accepted/unmapped distinction. Sink rejection propagates. Product window sink routes through component failure/held-input lifecycle; no separate held-key state or second WM_CHAR delivery. No new confirmed defect.

Reviewed preimage SHA256 ef2139f462e06fc40942733c4c6ba4654a35793eef6419ea862311f176181710. Current SHA256 ef2139f462e06fc40942733c4c6ba4654a35793eef6419ea862311f176181710.

### 0518 src/lib-nxvm/lib/kvm-base/input_interface.h

Explicit borrowed held matcher and synchronous sink/context; decoded records use one Base decoder. Consumer component.c invokes same matcher as downstream delivery. Keep.

Reviewed preimage SHA256 427b94b8092fa4a2c4ce085e769c7416227401bc4f2e2e053c48dff3126bdcf0. Current SHA256 427b94b8092fa4a2c4ce085e769c7416227401bc4f2e2e053c48dff3126bdcf0.

### 0519 src/lib-nxvm/lib/kvm-base/mailbox.c

Complete create/destroy, startup notify selection, frame bind/redraw/take/finish, FIFO enqueue/take/close. STOP has reserved33rd slot, idempotent terminal close; full regular queue32 rejects unchanged. Frame→control lock order consistent on terminal writes; readers hold corresponding lock. Notification failure happens after enqueue, cannot replay. Destruction after worker join. No new issue.

Reviewed preimage SHA256 ce247af572e2f1700dfa2cef9ec2d111e5808224d6c89b4aa2526e25b964b611. Current SHA256 ce247af572e2f1700dfa2cef9ec2d111e5808224d6c89b4aa2526e25b964b611.

### 0520 src/lib-nxvm/lib/kvm-base/mailbox_interface.h

Copied128-byte controls and borrowed producer-owned latest-frame exchange; separate locks, single wake provider and selected-once lifetime. No payload pointers stored by controls; exchange outlives join/destroy. Real cross-thread contract justifies queue. Keep.

Reviewed preimage SHA256 081c4e9eac81f98534b8f0563be87ae5989362cfdd468237f23db6b83c4b062e. Current SHA256 081c4e9eac81f98534b8f0563be87ae5989362cfdd468237f23db6b83c4b062e.

### 0521 src/lib-nxvm/lib/kvm-base/worker_interface.h

Input/failure callbacks borrowed until joined worker/caller quiescence; atomic terminal/failure, same hotkey matcher, once-only failure report then retirement. No native HANDLE in neutral ABI or competing state owner. Actual window create/join/dispose providers follow required order. Keep.

Reviewed preimage SHA256 e33095c2d18957bcbce9518fc1b7ae2a333d5fc5e500fa39d9af6b188787288b. Current SHA256 e33095c2d18957bcbce9518fc1b7ae2a333d5fc5e500fa39d9af6b188787288b.

### 0522 src/lib-nxvm/lib/kvm-window/frame_interface.h

All inline prepare/release/retire/copy/validate/commit reviewed. Variant allocation owns descriptor+cells/pixels together; checked extent and overflow; exactly one payload; graphics high byte rejected; fixed256x32 font banks with supported height check. Invalid commit preserves old publication; unheld writer allocation failure may empty writer. Private renderer receives validated immutable frame. Keep.

Reviewed preimage SHA256 52516f8ad8d4b301c0855c3c1a94184c685c9ea4295b597aa8e951567cb4d4e0. Current SHA256 52516f8ad8d4b301c0855c3c1a94184c685c9ea4295b597aa8e951567cb4d4e0.

### 0523 src/lib-nxvm/lib/kvm-window/geometry.c

All dirty mapping, fit/client sizing/aspect, split cursor rectangles and constrain-sizing functions reviewed.64-bit products avoid normal dimension overflow; cursor shape validated by caller; upward fitting preserves limiting axis and split spans merge only overlapping output pixels. Actual inputs are native rectangles and validated image dimensions; no XP structure-size inference. Existing geometry/cursor fixtures relevant. No production-reachable migration defect identified.

Reviewed preimage SHA256 a6055c9dbfd5ed1b91bcf3a826944c16f265d2a504fd954ac5ffb5ccd04b0e00. Current SHA256 a6055c9dbfd5ed1b91bcf3a826944c16f265d2a504fd954ac5ffb5ccd04b0e00.

### 0524 src/lib-nxvm/lib/kvm-window/geometry.h

Neutral rectangles/edge enums, valid-frame precondition and cursor bounding rectangle explicitly not paint shape. Win32 marshaller calls same arithmetic. Keep.

Reviewed preimage SHA256 99b2ca148e6dd5bedd3cf292b993d3af4368808245f4b2b0eb0f8828bfeafdd0. Current SHA256 99b2ca148e6dd5bedd3cf292b993d3af4368808245f4b2b0eb0f8828bfeafdd0.

### 0525 src/lib-nxvm/lib/kvm-window/motion.c

Absolute baseline then relative scaling with signed64 remainders; dimension changes reset relevant remainder; scaled output range checked before int32. Absolute production input mapped from validated0..65535 and native desktop dimensions; relative raw input goes directly to scale. No pointer/native-layout dependency. No new confirmed fault.

Reviewed preimage SHA256 273d61b00ffbb59fc06f65ff37e0c9321646be18364d3558ff2822348b51e480. Current SHA256 273d61b00ffbb59fc06f65ff37e0c9321646be18364d3558ff2822348b51e480.

### 0526 src/lib-nxvm/lib/kvm-window/motion.h

Private per-capture baseline/remainders/dimension state, caller owns device/buttons. Matching provider widths. Keep.

Reviewed preimage SHA256 975b3102c90892f7d7044163fa648fbbed1ce7fedce9fec2bcb68f0591606b82. Current SHA256 975b3102c90892f7d7044163fa648fbbed1ce7fedce9fec2bcb68f0591606b82.

### 0527 src/lib-nxvm/lib/kvm-window/render.c

Frame size validation protects pixel allocation; text raster uses validated glyph/palette indices and fixed bank slots, underline row and active height. Compare resolvedRGB against existing surface catches palette changes and skipped frames; damage only updated on actual pixel changes. No charset/guest memory mapping in renderer. Keep.

Reviewed preimage SHA256 52f013855a711b1b494bd753d75d8fb49a7725f200d19d60bf681135b2e84217. Current SHA256 52f013855a711b1b494bd753d75d8fb49a7725f200d19d60bf681135b2e84217.

### 0528 src/lib-nxvm/lib/kvm-window/render.h

Requires validated immutable publication and matching allocated surface. False means unchanged or rejected; reader must not infer failure from no damage. Actual component handles this correctly. Keep.

Reviewed preimage SHA256 294268c44fc1293fd56fce32e5dd655643620acd80056081937289f9c21135c3. Current SHA256 294268c44fc1293fd56fce32e5dd655643620acd80056081937289f9c21135c3.

### 0529 src/lib-nxvm/lib/kvm-window/window.c

Create validates bounded UTF8 title and both sinks; copies title, initializescomponent then worker, failure disposes only after worker-start cleanup; publish/destroy/control helpers use one component owner. Title payload size compile assertion. Freeze/unfreeze/release are copied cross-thread controls. Keep.

Reviewed preimage SHA256 e5d7e3f7bb8706718b93fb1878b94b9d138761956e5aa7240e22592cf6f06804. Current SHA256 e5d7e3f7bb8706718b93fb1878b94b9d138761956e5aa7240e22592cf6f06804.

### 0530 src/lib-nxvm/lib/kvm-window/window.h

Private control enum plus embedded component/private worker pointer;title<=128-payload assertion. No product-specific guest or task identity in A. Keep.

Reviewed preimage SHA256 0a0c6faa150ba9ffd0125161cc8aa9d7d7afda9ef38d67791fa2896faa6a473b. Current SHA256 0a0c6faa150ba9ffd0125161cc8aa9d7d7afda9ef38d67791fa2896faa6a473b.

### 0531 src/lib-nxvm/lib/kvm-window/window_interface.h

Explicit UTF8 byte capacity, capture policy, frame immutability/exchange lifetime and destruction quiescence. Sync set_frozen forbids input/failure sink context and requires caller control serialization. Actual window_controller uses this contract. Keep.

Reviewed preimage SHA256 395a80c5cafb2dee8ad361f56227cd41edce2e78266fe8d4bed90082daae6986. Current SHA256 395a80c5cafb2dee8ad361f56227cd41edce2e78266fe8d4bed90082daae6986.

### 0532 src/lib-nxvm/lib/kvm-window/win32/component.c

Complete title conversion, transparent RDP cursor, initialbounds, GDI surface create/delete, aspect/scale tracking, split cursor paint/timer, key decode, coalesced raw mouse, capture/release/reset, frame transaction, mailbox reentrancy, all WndProc cases, startup handshake andjoin reviewed. Surface uses top-down32-bit DIB with pointer-sized native window storage. Commit keeps previous frame held until finish; failure restores previous before release. Native WM_INPUT always DefWindowProc-cleans; legacy motion is not second stream; captureclick is host-only. Worker owns HWND, join precedes context release, failed join terminates rather than free live context. Syncfreeze acknowledges applied state. No confirmed XP ABI regression. See coverage pointers below; no fresh desktop test claimed.

Reviewed preimage SHA256 4b8cd946a9c3d8a1b38a23b7339dd17d980dd64f5f77176ba6b2facf1293196e. Current SHA256 4b8cd946a9c3d8a1b38a23b7339dd17d980dd64f5f77176ba6b2facf1293196e.

### 0533 src/lib-nxvm/lib/kvm-window/win32/geometry.c

Native rectangle/decorations, monitor fit/maximize, optional IsWindowArranged resolution, scoped aspect correction and native sizing enum. Missing optional API leaves unsnapped semantics; original frame aspect remains neutral algorithm. Bounds checked at actual caller before unsigned→signed dimensions. No private XP USER calls. Keep.

Reviewed preimage SHA256 2cf84d9f903fa7e8b079e62bc91255bb0b2089a3f128941ca3de42f6d487208b. Current SHA256 2cf84d9f903fa7e8b079e62bc91255bb0b2089a3f128941ca3de42f6d487208b.

### 0534 src/lib-nxvm/lib/kvm-window/win32/geometry.h

Four-field marshalling preserves native signed coordinates; sizebasis/snap enums local. Same provider/caller shapes. Keep.

Reviewed preimage SHA256 f096524bb57b0ab6de551e86c6115f5c07f2a0aa586fe9b2919eb87d7f49f0b3. Current SHA256 f096524bb57b0ab6de551e86c6115f5c07f2a0aa586fe9b2919eb87d7f49f0b3.

### 0535 src/lib-nxvm/lib/kvm-window/win32/input.c

Samples GetKeyState highbit only forShift/Ctrl/Alt; LPARAM extended flag24; Base owns semantic interpretation/matching. No NT4 keyboard structure assumption. Keep.

Reviewed preimage SHA256 5f50b5ee924dbc418cea6c9ac2ede248d7d835353893fa460ad5645c95e45674. Current SHA256 5f50b5ee924dbc418cea6c9ac2ede248d7d835353893fa460ad5645c95e45674.

### 0536 src/lib-nxvm/lib/kvm-window/win32/input.h

Documents per-thread Window state sampling vs per-record console modifiers. No second matcher interface. Keep.

Reviewed preimage SHA256 44a2daedb409c21740d558cd319618702e53420286fbb16db2f116ecad950e65. Current SHA256 44a2daedb409c21740d558cd319618702e53420286fbb16db2f116ecad950e65.

### 0537 src/lib-nxvm/lib/kvm-window/win32/mouse.c

Complete raw-device enumeration and processwide registration serialization; refuses existing mouse consumer; releases only matching registration/clipping/capture. Clear captured before synchronous ReleaseCapture reentry. Bounds refreshed through native screen/client transforms; rawabsolute0..65535 validated, device/space/dimension switch resetsbaseline; relative path separate. WM_INPUT buffer uses exact native wrapper types. No guestVM/driver special cases. Keep.

Reviewed preimage SHA256 476c0a45ff89cf6c66347e7ae08d4cbf3621677de5de132bbaa607af5e5fb0ff. Current SHA256 476c0a45ff89cf6c66347e7ae08d4cbf3621677de5de132bbaa607af5e5fb0ff.

### 0538 src/lib-nxvm/lib/kvm-window/win32/mouse.h

Host-onlycapture state; native HWND/device retained only capture lifetime; separate motion state. Button/task lifecycle belongs caller. Matching provider. Keep.

Reviewed preimage SHA256 1c4bbde9fe60f9de2dbf43b12f6eb509c18a3c9f38ef526d1e1deb477b68b4b9. Current SHA256 1c4bbde9fe60f9de2dbf43b12f6eb509c18a3c9f38ef526d1e1deb477b68b4b9.

### 0539 src/lib-nxvm/lib/types/atomic.h

All MSVC intrinsic and C11 mappings read. MSVC uses interlocked operations stronger than requested order; compare-exchange updates expected on failure; pointer-sized branch preserves native width. Initialization occurs before publication. No emulated atomic via plain volatile runtime access. Actual decrements are bounded reference/state counters, no newly proven caller misuse. Keep.

Reviewed preimage SHA256 616285a73f5dde8b8792ea345ac996a7f877d8549b3b618c527d4aeff4975a2f. Current SHA256 616285a73f5dde8b8792ea345ac996a7f877d8549b3b618c527d4aeff4975a2f.

### 0540 src/lib-nxvm/lib/types/types_interface.h

Fixed-width integer/scalar/status definitions; uintptr size assertion and casts preserve pointerbits; allocator/memory/string wrappers retain CRT semantics. Include recursion guarded. No NT4 word-size mapping or public platform atomics. Keep.

Reviewed preimage SHA256 b4f0f0f9438823cd978ed5ae173cce8f52759e8ef1ea9f4a41e668cae8318616. Current SHA256 b4f0f0f9438823cd978ed5ae173cce8f52759e8ef1ea9f4a41e668cae8318616.

### 0541 src/lib-nxvm/lib/types/win32/input.h

Exact public SDK aliases for GetKeyState/MapVirtualKeyA/VkKeyScanW and VK values; VkKeyScan modifierhighbits1/2/4 separate from neutral modifier bit order in decoder. Uses SDK rather than copied XP ABI. Keep.

Reviewed preimage SHA256 32f572c570c497c34bd69fa6430c475e2f94372bec2b60c8ac3486190321bea2. Current SHA256 32f572c570c497c34bd69fa6430c475e2f94372bec2b60c8ac3486190321bea2.

### 0542 src/lib-nxvm/lib/types/win32/scalar.h

lib-nxvm/lib/types/win32/scalar.h

All native scalar/handle/pointer aliases. SDK HANDLE, SIZE_T, DWORD_PTR and LONG_PTR preserve native width; no private XP structure clone. No change.

Reviewed preimage SHA256 28e8fcb83d1b853efa591b02e07db747637789b20032ea86266eb744ce109e87. Current SHA256 28e8fcb83d1b853efa591b02e07db747637789b20032ea86266eb744ce109e87.

### 0543 src/lib-nxvm/lib/types/win32/sync.h

lib-nxvm/lib/types/win32/sync.h

All event/thread/critical-section/SRW/wait aliases. Native SDK ownership remains with caller; no XP-only ABI. No change.

Reviewed preimage SHA256 b700c04df5576d805baf08a023202b24f3acc850b776ae7e4c04e0e698498a1a. Current SHA256 b700c04df5576d805baf08a023202b24f3acc850b776ae7e4c04e0e698498a1a.

### 0544 src/lib-nxvm/lib/types/win32/text.h

lib-nxvm/lib/types/win32/text.h

Entire UTF conversion facade, native explicit counts and strict UTF8 flags. No replacement XP algorithm. No change.

Reviewed preimage SHA256 81c49970596780598c239f0eee36d39a1a6b6cc57ddd578e25a45f3c53e6a745. Current SHA256 81c49970596780598c239f0eee36d39a1a6b6cc57ddd578e25a45f3c53e6a745.

### 0545 src/lib-nxvm/lib/types/win32/window.h

lib-nxvm/lib/types/win32/window.h

All USER/GDI/raw-input types, constants and bindings. Pointer window slots use Get/SetWindowLongPtr; optional IsWindowArranged callback keeps WINAPI BOOL(HWND). No change.

Reviewed preimage SHA256 043655f14a37ff2643e8953ca190a1144f92a3d2eb7d541ed97a7b5f1cb63ebe. Current SHA256 043655f14a37ff2643e8953ca190a1144f92a3d2eb7d541ed97a7b5f1cb63ebe.

### 0546 src/lib-softpc/lib/audio/pcm/stream.c

lib-softpc/lib/audio/pcm/stream.c

Entire create/worker/startup, FIFO enqueue, progress, gain, clear, active, flush, notify/cancel/destroy implementation. Real worker crossing requires queue; epoch rejects stale completion after clear; accepted/submitted/consumed are distinct. Join precedes platform/storage release. Production consumer compat/sb_pcm.c handles accepted prefixes and installs a CPU SIGIO notification, not an XP guest pointer. No change.

Reviewed preimage SHA256 11e8b1a6ca80c94879ecf3c7e2732c4e8e0824d659ac9eb7596902f27a3ebf5b. Current SHA256 11e8b1a6ca80c94879ecf3c7e2732c4e8e0824d659ac9eb7596902f27a3ebf5b.

### 0547 src/lib-softpc/lib/audio/pcm/stream.h

lib-softpc/lib/audio/pcm/stream.h

All internal fields, control enum and platform methods. Destroy's consumed-storage failure contract matches stream.c and backend. No change.

Reviewed preimage SHA256 a257ab65bc8e35cb8f5d345d8e1be58ff6fe22f0d92c26427bc92999b55f46aa. Current SHA256 a257ab65bc8e35cb8f5d345d8e1be58ff6fe22f0d92c26427bc92999b55f46aa.

### 0548 src/lib-softpc/lib/audio/pcm/stream_interface.h

lib-softpc/lib/audio/pcm/stream_interface.h

All public options, status and lifetime contracts. Operations explicitly serialized except cancel; notify cannot reenter; flush means submission, not audible completion. No change.

Reviewed preimage SHA256 d5dcfc4a76515f543b3a47b684e3a63e947b9086483fcdbefb072be487757cc0. Current SHA256 d5dcfc4a76515f543b3a47b684e3a63e947b9086483fcdbefb072be487757cc0.

### 0549 src/lib-softpc/lib/audio/pcm/win32/stream.c

lib-softpc/lib/audio/pcm/win32/stream.c

All COM attach/detach, endpoint setup, queue/progress, clear/gain/cancel/destroy. COM lives on worker, native padding excludes priming silence, partial writes report acceptance. Stop/reset/release and CoUninitialize unwind on owning worker. Modern WASAPI boundary, not an unported XP ABI. No change.

Reviewed preimage SHA256 263b2d3f0eb28f41871d0b9d120c111c408ab0b8d70dcfd4ab891e5adcd73281. Current SHA256 263b2d3f0eb28f41871d0b9d120c111c408ab0b8d70dcfd4ab891e5adcd73281.

### 0550 src/lib-softpc/lib/base/sync.c

lib-softpc/lib/base/sync.c

All mutex/event/task/wait helpers. Max63 user events plus cancellation; cancellation is first wait slot; task storage survives join. No change.

Reviewed preimage SHA256 1f4b176855a47f46f4850faae2fb4bb75367c210a7a1bcccee7571d9ff7170c6. Current SHA256 1f4b176855a47f46f4850faae2fb4bb75367c210a7a1bcccee7571d9ff7170c6.

### 0551 src/lib-softpc/lib/base/sync.h

lib-softpc/lib/base/sync.h

Complete internal native task/event/mutex shapes. No borrowed XP data. No change.

Reviewed preimage SHA256 6bd490041eed0a423d9a0835bfe4b89847de0cf14ecfe73735a7cd715e54b4c8. Current SHA256 6bd490041eed0a423d9a0835bfe4b89847de0cf14ecfe73735a7cd715e54b4c8.

### 0552 src/lib-softpc/lib/base/sync_interface.h

lib-softpc/lib/base/sync_interface.h

Complete opaque API and ownership; task context borrowed until join; cancellation ordering documented. No change.

Reviewed preimage SHA256 c867b4e6ae002570773d08f1fec9a9c30cc46c5f5863bd7e7f06501f01653d37. Current SHA256 c867b4e6ae002570773d08f1fec9a9c30cc46c5f5863bd7e7f06501f01653d37.

### 0553 src/lib-softpc/lib/base/win32/sync.c

lib-softpc/lib/base/win32/sync.c

All native CreateThread/event/critical-section/wait/join providers and unwind. Thread handle and storage freed after successful join. No change.

Reviewed preimage SHA256 da9c7497de92ef08610980d4f2d4d6a827070d0c26e601a5a560b7e4c8497d18. Current SHA256 da9c7497de92ef08610980d4f2d4d6a827070d0c26e601a5a560b7e4c8497d18.

### 0554 src/lib-softpc/lib/types/atomic.h

lib-softpc/lib/types/atomic.h

Entire MSVC Interlocked and C11 branches. Native pointer widths selected explicitly; Interlocked gives stronger ordering than weak requests. Actual PCM cancellation uses i32. No concrete XP contract defect established in production uses; unused arithmetic helpers are not an XP migration deletion rationale. No change.

Reviewed preimage SHA256 616285a73f5dde8b8792ea345ac996a7f877d8549b3b618c527d4aeff4975a2f. Current SHA256 616285a73f5dde8b8792ea345ac996a7f877d8549b3b618c527d4aeff4975a2f.

### 0555 src/lib-softpc/lib/types/types_interface.h

lib-softpc/lib/types/types_interface.h

Complete scalar/pointer assertions, status and memory/CRT facade. Native types rather than old IO structure definitions. No change.

Reviewed preimage SHA256 b4f0f0f9438823cd978ed5ae173cce8f52759e8ef1ea9f4a41e668cae8318616. Current SHA256 b4f0f0f9438823cd978ed5ae173cce8f52759e8ef1ea9f4a41e668cae8318616.

### 0556 src/lib-softpc/lib/types/win32/audio.h

lib-softpc/lib/types/win32/audio.h

All SDK WASAPI/COM/audio/MIDI aliases. Native API ABI and handles preserved. No change.

Reviewed preimage SHA256 24cfa2585beb4218239489937a5f58060968fa7843f794add8fbce793ddee2e7. Current SHA256 24cfa2585beb4218239489937a5f58060968fa7843f794add8fbce793ddee2e7.

### 0557 src/lib-softpc/lib/types/win32/scalar.h

lib-softpc/lib/types/win32/scalar.h

Complete file is byte-identical to542; same native-width conclusion, independently hash checked. No change.

Reviewed preimage SHA256 28e8fcb83d1b853efa591b02e07db747637789b20032ea86266eb744ce109e87. Current SHA256 28e8fcb83d1b853efa591b02e07db747637789b20032ea86266eb744ce109e87.

### 0558 src/lib-softpc/lib/types/win32/sync.h

lib-softpc/lib/types/win32/sync.h

Complete file is byte-identical to543; same native-sync conclusion, independently hash checked. No change.

Reviewed preimage SHA256 b700c04df5576d805baf08a023202b24f3acc850b776ae7e4c04e0e698498a1a. Current SHA256 b700c04df5576d805baf08a023202b24f3acc850b776ae7e4c04e0e698498a1a.

### 0559 src/lib-win32/crt-compat/crt_compat.c

Final disposition: repaired in P24. Use the native formatter option that preserves XP wide %s semantics for the BaseClient hotkey string.

Pre-repair audit evidence follows.

lib-win32/crt-compat/crt_compat.c

All sprintf/sscanf/_swprintf providers reviewed. Unbounded cdecl shape preserved, but wide formatter passes options0 and loses legacy %s WCHAR semantics. Confirmed repair required below.

Reviewed preimage SHA256 c0f07b9ec29e9bf95032c59b94a08f437e144a70f43e72eb3cb740dfa74b4d5d. Current SHA256 47b76dbf6f0e1442aa81e260f4ddedf3d1e6f515397f9929954b4636467bb7c0.

### 0560 src/lib-win32/file/identity.c

lib-win32/file/identity.c

Complete two-open identity comparison. Native-hook installer consumer; compares volume/index, initializes FALSE, captures failure before closing both handles. No change.

Reviewed preimage SHA256 69f6cc49da69919409b098a832ccbd9454457f44b35e238773b02af97c727dcc. Current SHA256 69f6cc49da69919409b098a832ccbd9454457f44b35e238773b02af97c727dcc.

### 0561 src/lib-win32/file/identity.h

lib-win32/file/identity.h

Whole borrowed-path/output contract matches560, DWORD result not implicit LastError. No change.

Reviewed preimage SHA256 2ef85eb205659294495f3f2d38e4217cc5cef56923c00d8e11505a0996b5e750. Current SHA256 2ef85eb205659294495f3f2d38e4217cc5cef56923c00d8e11505a0996b5e750.

### 0562 src/lib-win32/file/native_path.c

lib-win32/file/native_path.c

Complete final DOS/UNC path resolution, capacity and prefix handling. run16_native_request_submit packs copied result before stack path expires. Original command text unchanged; handle closed on both result paths. No change.

Reviewed preimage SHA256 ee0abc65fb60b94bc6753a7c47e43a06c7fc72983ecad2bc279e85b98baa477c. Current SHA256 ee0abc65fb60b94bc6753a7c47e43a06c7fc72983ecad2bc279e85b98baa477c.

### 0563 src/lib-win32/file/native_path.h

lib-win32/file/native_path.h

Whole native path API; count in WCHAR, DWORD error, caller storage. No change.

Reviewed preimage SHA256 6146edd97ddeb7194009cca3dddb2b87ba4f4a7f18061f339f518294bafbb701. Current SHA256 6146edd97ddeb7194009cca3dddb2b87ba4f4a7f18061f339f518294bafbb701.

### 0564 src/lib-win32/handle/duplicate.c

lib-win32/handle/duplicate.c

All comparison-provider lookup, duplication and remote close. Native-hook installer/ntsrv use process-owned handle values; rollback closes remote with DUPLICATE_CLOSE_SOURCE and closes local duplicate. Optional modern CompareObjectHandles failure policy retained by callers. No change.

Reviewed preimage SHA256 7036b95282ffa11d76305094c8efc076cf0a6a864ea3fd508c993e3ce3090596. Current SHA256 7036b95282ffa11d76305094c8efc076cf0a6a864ea3fd508c993e3ce3090596.

### 0565 src/lib-win32/handle/duplicate.h

lib-win32/handle/duplicate.h

All ownership and WINAPI comparison ABI. Outputs belong to target process, source/process handles borrowed. No change.

Reviewed preimage SHA256 f39b055b6678a24d8c69e97496adaf46bc6b16322859e7a88f899a84aefbfd26. Current SHA256 f39b055b6678a24d8c69e97496adaf46bc6b16322859e7a88f899a84aefbfd26.

### 0566 src/lib-win32/pipe/pipe_pair.c

lib-win32/pipe/pipe_pair.c

Complete named pair create/connect/error unwind. frontend-base/channel.c consumes it. Connected-before-ConnectNamedPipe accepts ERROR_PIPE_CONNECTED; unexpected pending operation is cancelled and drained before stack OVERLAPPED disappears. Local-only/first-instance, same-output rejection preserved. No change.

Reviewed preimage SHA256 8408a85d76d5e7c20fe33f66266ce31fbb27c230fb3005a30f00647b06d3e0a4. Current SHA256 8408a85d76d5e7c20fe33f66266ce31fbb27c230fb3005a30f00647b06d3e0a4.

### 0567 src/lib-win32/pipe/pipe_pair.h

pipe/pipe_pair.h

Contract borrows the event and returns owned local byte-mode overlapped pipe endpoints; failed creation leaves invalid outputs and drains pending connect. Reuses preceding provider review. No private guest/NT4 ABI.

Reviewed preimage SHA256 7ed9c97a1f41f289847c3b23b49880814554188f8abfacb9d8f3d4dce5c89d87. Current SHA256 7ed9c97a1f41f289847c3b23b49880814554188f8abfacb9d8f3d4dce5c89d87.

### 0568 src/lib-win32/pipe/pipe_transfer.c

pipe/pipe_transfer.c

Checked begin/finish/cancel/drain and partial-transfer loop. Event, pipe and caller buffer are borrowed; pending ERROR_IO_INCOMPLETE retains operation, terminal completion clears it. Cancellation waits before releasing OVERLAPPED storage. Explicit peer/completion priority controls waits. Zero or oversized transfer becomes BROKEN_PIPE. No new defect.

Reviewed preimage SHA256 e08b204a3ba57b7e6530eb7ee2e236c57404b53d3f5b1889f0a6a5e5984279df. Current SHA256 e08b204a3ba57b7e6530eb7ee2e236c57404b53d3f5b1889f0a6a5e5984279df.

### 0569 src/lib-win32/pipe/pipe_transfer.h

pipe/pipe_transfer.h

Native OVERLAPPED operation layout, buffer capacity, pending and wait-priority contracts match implementation; no copied XP kernel structure or guest pointer widening.

Reviewed preimage SHA256 3c2f1e3479d52ba720e00a5405b9be0a32bf877d48db97955cc39703713a46c2. Current SHA256 3c2f1e3479d52ba720e00a5405b9be0a32bf877d48db97955cc39703713a46c2.

### 0570 src/lib-win32/process-hook/helper.c

process-hook/helper.c

Startup cross-width helper uses fixed 40-byte packet, bounded payload and DLL name, child PID plus creation-time check, low remote allocation and exact reads. Helper receives only the fresh suspended child authorized by common installer. Owned helper is terminated/joined before remote memory release; failed join deliberately retains memory until caller aborts child. Parsed command has exact quoting and no trailing tokens. No new defect.

Reviewed preimage SHA256 7ced9af82c88a4bd9e48b3fdd9d7b25735c2bd8dc12ec6a7bea609fd253ed02a. Current SHA256 7ced9af82c88a4bd9e48b3fdd9d7b25735c2bd8dc12ec6a7bea609fd253ed02a.

### 0571 src/lib-win32/process-hook/helper.h

process-hook/helper.h

Borrowed child and synchronous apply callback match helper implementation; parent owns abort of uncommitted child. No process-wide queue or undocumented XP ABI.

Reviewed preimage SHA256 746ad04512cb83ed4494d4090824ab13fbf68db505beee6c2552159e92a1b64f. Current SHA256 746ad04512cb83ed4494d4090824ab13fbf68db505beee6c2552159e92a1b64f.

### 0572 src/lib-win32/process-hook/payload.c

process-hook/payload.c

40-byte bounded private allocation header, commit magic written after payload; scan only eligible private regions. Take copies and validates before consumer, frees remote payload only after success; failure retains it. Consumer in native-hook/context.c validates actual packet. Magic is identity, not authentication. No concurrent take/write promised.

Reviewed preimage SHA256 37360c011349e3e6aed1b276fdfc45f30e579d3e8bbd75460eb2260b541cade4. Current SHA256 37360c011349e3e6aed1b276fdfc45f30e579d3e8bbd75460eb2260b541cade4.

### 0573 src/lib-win32/process-hook/payload.h

process-hook/payload.h

Write/take ownership and callback lifetime consistent with fresh-child installation and startup context parse; fixed-width payload separate from native pointers.

Reviewed preimage SHA256 5dc1e08b15c8b4608307f3588b5ee9466179229026d4edab357b208b85b94a6c. Current SHA256 5dc1e08b15c8b4608307f3588b5ee9466179229026d4edab357b208b85b94a6c.

### 0574 src/lib-win32/process-hook/staging.c

process-hook/staging.c

Reviewed PE header, existing stage, import/IAT bounds, 32-bit RVA allocation reach, payload alignment, supersession and restore. Existing import tables may reside outside image but remote reads are bounded. Header-protection failure retains possibly referenced allocation for child-abort cleanup; old stage freed only after replacement publication. Restore frees payload-only stage but retains loader-referenced DLL imports. No new defect.

Reviewed preimage SHA256 5bb5c83fad1abedc5e9d96573e16d47306654b856eba1b54cbcc3717ae198dcd. Current SHA256 5bb5c83fad1abedc5e9d96573e16d47306654b856eba1b54cbcc3717ae198dcd.

### 0575 src/lib-win32/process-hook/staging.h

process-hook/staging.h

Explicit process/read/restore API agrees with common/native-hook installer and context startup consumers; borrowed handles and synchronous parsing.

Reviewed preimage SHA256 910166162612075fc4916b0d4cdcd05dcdc29f191e5b6ffd963681f3c35b8514. Current SHA256 910166162612075fc4916b0d4cdcd05dcdc29f191e5b6ffd963681f3c35b8514.

### 0576 src/lib-win32/process-hook/startup_hooks.c

process-hook/startup_hooks.c

88-slot startup-only hook lifecycle, executable-target validation, original/trampoline publication before patch, reverse abort and owned buffer cleanup. Failed rollback terminates the uncommitted process rather than leaving partially installed hooks. Commit does not introduce late-attach thread suspension. nthook-dll/create_process.c is real consumer.

Reviewed preimage SHA256 bc1b0cafdf1d2c932ea729bd2588b6570d2e3291d65aba7245794a75c93ef999. Current SHA256 bc1b0cafdf1d2c932ea729bd2588b6570d2e3291d65aba7245794a75c93ef999.

### 0577 src/lib-win32/process-hook/startup_hooks.h

process-hook/startup_hooks.h

Begin/attach/commit/abort ABI and initial-loader-thread restriction match implementation and caller; retained process lifetime after commit.

Reviewed preimage SHA256 7c7c7b8007199447567895982b9e65805be36165d2e7a4783a573559d4d0a89d. Current SHA256 7c7c7b8007199447567895982b9e65805be36165d2e7a4783a573559d4d0a89d.

### 0578 src/lib-win32/process-hook/minhook/src/buffer.c

process-hook/minhook/src/buffer.c

Pinned admitted import hash verified. Native near allocation, 4096-byte blocks, architecture slot widths, free-list/used-count and empty-block release examined. Startup serialized consumer does not require independent locking. Not reclassified as XP source.

Reviewed preimage SHA256 53228de3f2a14a390f6d97538d702c20a4388eea42e53b5b999532bab018287b. Current SHA256 53228de3f2a14a390f6d97538d702c20a4388eea42e53b5b999532bab018287b.

### 0579 src/lib-win32/process-hook/minhook/src/buffer.h

process-hook/minhook/src/buffer.h

Pinned import verified; executable buffer allocator interface matches trampoline and startup hook callers.

Reviewed preimage SHA256 9769702bd625249e59a19ede05c84365fcc7707e1fa0e5df08df42227cee13e3. Current SHA256 9769702bd625249e59a19ede05c84365fcc7707e1fa0e5df08df42227cee13e3.

### 0580 src/lib-win32/process-hook/minhook/src/trampoline.c

process-hook/minhook/src/trampoline.c

Pinned import verified. Architecture decoder selection, relative CALL/JMP/Jcc and RIP-relative rewrite, internal branch constraints, unsupported external LOOP rejection, eight-IP bound, padding/hotpatch checks and x64 relay inspected. Unsupported prologue propagates installation failure. No assertion of universal ISA support.

Reviewed preimage SHA256 f13a169f803ff5a8e45c58ce668b4377a9878c0fc4452369b8a1325065186b2b. Current SHA256 f13a169f803ff5a8e45c58ce668b4377a9878c0fc4452369b8a1325065186b2b.

### 0581 src/lib-win32/process-hook/minhook/src/trampoline.h

process-hook/minhook/src/trampoline.h

Pinned import verified; packed relative/absolute instruction encodings and bounded trampoline bookkeeping match implementation on x86/x64.

Reviewed preimage SHA256 53ed9934492320617a27bfd952ffe7f5b7a4a1d09963d4512447082fe7b727b4. Current SHA256 53ed9934492320617a27bfd952ffe7f5b7a4a1d09963d4512447082fe7b727b4.

### 0582 src/lib-win32/process-hook/minhook/src/hde/hde32.c

process-hook/minhook/src/hde/hde32.c

Pinned import verified. Prefix/ModRM/SIB/immediate/displacement decode and operand/lock/error flags, fifteen-byte instruction limit checked. Selected under x86 build guard.

Reviewed preimage SHA256 5da4941e9044f7b325c7f952b5840089e365f374740b7fe7318805d08c0d6c32. Current SHA256 5da4941e9044f7b325c7f952b5840089e365f374740b7fe7318805d08c0d6c32.

### 0583 src/lib-win32/process-hook/minhook/src/hde/hde32.h

process-hook/minhook/src/hde/hde32.h

Pinned import verified; packed decoder result and fixed-width fields match x86 decoder and trampoline consumer; pack scope restored.

Reviewed preimage SHA256 5132de5be8ac7a9d054420f5caef0fb01437faa892f03b3cdc77f795973bf15a. Current SHA256 5132de5be8ac7a9d054420f5caef0fb01437faa892f03b3cdc77f795973bf15a.

### 0584 src/lib-win32/process-hook/minhook/src/hde/hde64.c

process-hook/minhook/src/hde/hde64.c

Pinned import verified. x64 prefix/REX and RIP-relative metadata path matches trampoline use; build's legacy object label does not change selected hde64 source.

Reviewed preimage SHA256 824eafa315322e6da105a7ce4ec1fc0e0adeee0106d32152fbb0b59e709bd15c. Current SHA256 824eafa315322e6da105a7ce4ec1fc0e0adeee0106d32152fbb0b59e709bd15c.

### 0585 src/lib-win32/process-hook/minhook/src/hde/hde64.h

process-hook/minhook/src/hde/hde64.h

Pinned import verified; result layout, flags and C linkage match x64 provider.

Reviewed preimage SHA256 e99aa4997bda14b534c614c3d8cb78a72c4aca91a1212c8b03ec605d1d75e36e. Current SHA256 e99aa4997bda14b534c614c3d8cb78a72c4aca91a1212c8b03ec605d1d75e36e.

### 0586 src/lib-win32/process-hook/minhook/src/hde/pstdint.h

process-hook/minhook/src/hde/pstdint.h

Pinned import verified; Windows INT/UINT8/16/32/64 mappings represent encoded instruction fields, not pointer-sized values. No XP pointer truncation adaptation required.

Reviewed preimage SHA256 604d1cdf45c5a95bc9cf1bbf39ca05ef83013541101d34971c5cd7577e3d5247. Current SHA256 604d1cdf45c5a95bc9cf1bbf39ca05ef83013541101d34971c5cd7577e3d5247.

### 0587 src/lib-win32/process-hook/minhook/src/hde/table32.h

process-hook/minhook/src/hde/table32.h

Pinned import verified; decoder opcode/prefix/group offsets and static byte table consumed only by hde32. No replacement/re-derivation of vendor codec data.

Reviewed preimage SHA256 43bf687a9fff071b5f46070db4d36c846f8e069cdc57485ee897c499aacdde23. Current SHA256 43bf687a9fff071b5f46070db4d36c846f8e069cdc57485ee897c499aacdde23.

### 0588 src/lib-win32/process-hook/minhook/src/hde/table64.h

process-hook/minhook/src/hde/table64.h

Pinned import verified; x64-specific offsets and static table paired with hde64. No XP baseline transplant appropriate.

Reviewed preimage SHA256 b774446d2f110ce954fb0a710f4693c5562ddbd8d56fe84106f2ee80db8b50a2. Current SHA256 b774446d2f110ce954fb0a710f4693c5562ddbd8d56fe84106f2ee80db8b50a2.

### 0589 src/lib-win32/process-image/image.c

process-image/image.c

Read image-machine and validation paths. IsWow64Process2 permits actual supported AMD64/I386 combinations; bounded MZ/PE offsets, executable/DLL distinction, optional header magic and GUI/CUI subsystem checks use current SDK. is_legacy deliberately classifies MZ/non-PE rather than claiming complete NE validation. Failure preserves outputs and closes owned file.

Reviewed preimage SHA256 c9bb55054465aaba97259bc778feef444943022796231ca0b46fa10c0011b210. Current SHA256 c9bb55054465aaba97259bc778feef444943022796231ca0b46fa10c0011b210.

### 0590 src/lib-win32/process-image/image.h

process-image/image.h

Native process capability/machine and image format APIs match implementation; no guest-private structure or ownership leakage.

Reviewed preimage SHA256 1f267696c2e4cca4177a3592779f74284f0ba2f6ea3b2b325cbab295c271c0e7. Current SHA256 1f267696c2e4cca4177a3592779f74284f0ba2f6ea3b2b325cbab295c271c0e7.

### 0591 src/lib-win32/process-launch/attributes.c

process-launch/attributes.c

Zero-initialized attribute state, size query, allocation/initialization, optional update and destroy lifecycle examined. Failure leaves allocated state for common/native_process.c single cleanup path; Delete only after initialization, HeapFree then clear. No new leak or ABI defect.

Reviewed preimage SHA256 5bb012796b56d581a93b95b012d5a5fc60b86f1ee2a30e97bf911f36ae562cc6. Current SHA256 5bb012796b56d581a93b95b012d5a5fc60b86f1ee2a30e97bf911f36ae562cc6.

### 0592 src/lib-win32/process-launch/attributes.h

lib-win32/process-launch/attributes.h

Zeroed state and borrowed attribute value agree with provider reviewed at 591. Every attempted initialization requires destroy; common/native_process.c follows this cleanup contract. No private NT ABI.

Reviewed preimage SHA256 dc527f1c3fafd49dfe3aac5c9c5f98418f8423bbb742f69e6adb9a2affc1ced8. Current SHA256 dc527f1c3fafd49dfe3aac5c9c5f98418f8423bbb742f69e6adb9a2affc1ced8.

### 0593 src/lib-win32/process-launch/command_line.c

lib-win32/process-launch/command_line.c

Raw next-argument cursor preserves original command bytes, handles slash parity before quotes and whitespace only outside quoting. Non-NULL input contract. Current source search finds no production call, only the dedicated library test; no deletion/rewriting justified by non-use.

Reviewed preimage SHA256 2e091f08db0ffaba49f6cb426d4358d13fe74b9765cb549154eadf4e3a35c7cb. Current SHA256 2e091f08db0ffaba49f6cb426d4358d13fe74b9765cb549154eadf4e3a35c7cb.

### 0594 src/lib-win32/process-launch/command_line.h

lib-win32/process-launch/command_line.h

Borrowed pointer and non-NULL input declaration agrees with implementation; no allocation or guest encoding conversion.

Reviewed preimage SHA256 f210c0f3478c6f56c9b51878a9dd3bce9d25937ded30cdd564e0f0ce24a4b7a9. Current SHA256 f210c0f3478c6f56c9b51878a9dd3bce9d25937ded30cdd564e0f0ce24a4b7a9.

### 0595 src/lib-win32/process-launch/process.c

lib-win32/process-launch/process.c

Exact CreateProcessW forwarding, including caller flags, attributes and mutable command buffer. No task admission or implicit resume added.

Reviewed preimage SHA256 42c9800e39b7ca622def80b4274fa54875c3d9361c7333b83955a29261e8524d. Current SHA256 42c9800e39b7ca622def80b4274fa54875c3d9361c7333b83955a29261e8524d.

### 0596 src/lib-win32/process-launch/process.h

lib-win32/process-launch/process.h

Returned process/thread handles, rollback and resume explicitly caller-owned, matching common/native_process.c launch orchestration.

Reviewed preimage SHA256 378677ef568ad2b14992dfa7ca9ce62de12054f79a9b3f3b8fa8e1230ab052da. Current SHA256 378677ef568ad2b14992dfa7ca9ce62de12054f79a9b3f3b8fa8e1230ab052da.

### 0597 src/lib-win32/process-observation/console_members.c

lib-win32/process-observation/console_members.c

Bounded on-demand GetConsoleProcessList snapshot; integer allocation bound, capacity growth, retry/limit policy and every failure free checked. Success transfers process-heap allocation; failure leaves NULL/zero outputs.

Reviewed preimage SHA256 f51cf64fe17b454eac80d4c0e7f65541c76ebe3bbcd6fcae6e25643743568a66. Current SHA256 f51cf64fe17b454eac80d4c0e7f65541c76ebe3bbcd6fcae6e25643743568a66.

### 0598 src/lib-win32/process-observation/console_members.h

lib-win32/process-observation/console_members.h

Snapshot is not identity/authentication/lifetime authority. The common BaseClient registration consumer uses it as attachment facts, then frees it. No timer or queue.

Reviewed preimage SHA256 4fd23f49f955a7a72765179fad17fce10c7f0e80c1cf35a97fd209f76082ea25. Current SHA256 4fd23f49f955a7a72765179fad17fce10c7f0e80c1cf35a97fd209f76082ea25.

### 0599 src/lib-win32/process-observation/observation.c

lib-win32/process-observation/observation.c

Native-width ProcessBasicInformation layout uses pointer-sized PID/parent and padding naturally supplied by native struct ABI. NtQueryInformationProcess is resolved from host NTDLL, not XP guest. Retain limits rights; one-shot wait requires drain before releasing process/context. Actual service observer callback only signals an event and does not take service lock, allowing synchronous drain.

Reviewed preimage SHA256 5049c5878e25dd34d1c0485108a632782f87eb689a08f3681e13c1fe0970269f. Current SHA256 5049c5878e25dd34d1c0485108a632782f87eb689a08f3681e13c1fe0970269f.

### 0600 src/lib-win32/process-observation/observation.h

lib-win32/process-observation/observation.h

Borrowed input handles/context, retained owned handle and potentially blocking drain explicitly documented. Parent identity is a fact, not authorization. Callers preserve this distinction.

Reviewed preimage SHA256 ad09ed96c7d3b5a3d0e620eeb5b1c33bb624031f786603c87024fad61ee159bf. Current SHA256 ad09ed96c7d3b5a3d0e620eeb5b1c33bb624031f786603c87024fad61ee159bf.

### 0601 src/lib-win32/rpc/async_call.h

lib-win32/rpc/async_call.h

Real cross-process RPC lifetime. Absolute deadline remainder, stop-first wait, CancelCall followed by completion drain, CompleteCall then exactly one event close checked. A failed cancellation does not release pending stack marshalling buffers. Common BaseClient/frontend/worker RPC callers pair initialization and exception-aware end; this is not an unnecessary same-thread queue.

Reviewed preimage SHA256 732ef033e8bcc50721bde82bfa4fc7e20fb06345391d02c44f9258e86b7ac29b. Current SHA256 732ef033e8bcc50721bde82bfa4fc7e20fb06345391d02c44f9258e86b7ac29b.

### 0602 src/lib-win32/rpc/local_binding.c

lib-win32/rpc/local_binding.c

ncalrpc compose/create/authenticate, packet privacy, and failure cleanup checked. Successful binding transfers ownership; no global cache or product endpoint policy.

Reviewed preimage SHA256 ee039c510392b4ef6e35de0aa801248f67c6f51e75ee6b8626422ce591121858. Current SHA256 ee039c510392b4ef6e35de0aa801248f67c6f51e75ee6b8626422ce591121858.

### 0603 src/lib-win32/rpc/local_binding.h

lib-win32/rpc/local_binding.h

Caller owns endpoint choice, application authorization and RpcBindingFree. Common BaseClient and monitor binding consumers remain the policy owners.

Reviewed preimage SHA256 08c7753fe8f90955b39020eaeadee404bd49b9209cc92c7e485f9b75fd0bc2b2. Current SHA256 08c7753fe8f90955b39020eaeadee404bd49b9209cc92c7e485f9b75fd0bc2b2.

### 0604 src/lib-win32/rpc/peer.c

lib-win32/rpc/peer.c

Host RPC_CALL_ATTRIBUTES_V2_W obtains actual local caller PID; matches borrowed live process handle and rejects nonlocal/dead/different process. This supplements, not replaces, server authentication. Actual consumer ntsrv transport/rpc_security.c.

Reviewed preimage SHA256 e7f33de5ec5ad493182dbe8762c9b373bd17c2c09be544fd9be18c18cc92dabc. Current SHA256 e7f33de5ec5ad493182dbe8762c9b373bd17c2c09be544fd9be18c18cc92dabc.

### 0605 src/lib-win32/rpc/peer.h

lib-win32/rpc/peer.h

Explicit borrowed binding/process and pre-authenticated caller contract; no guest ABI leakage.

Reviewed preimage SHA256 c31dfbcd1a9a1503227ca9f204e4eee14da29d1642adbe40d7138f8a74ffef88. Current SHA256 c31dfbcd1a9a1503227ca9f204e4eee14da29d1642adbe40d7138f8a74ffef88.

### 0606 src/lib-win32/thread/thread.c

lib-win32/thread/thread.c

Exactly one of four typed calling conventions required. Heap context copied/freed by thunk; CreateThread failure frees it. Optional owner enter precedes body; successful bind always finishes through finally on normal/exception unwind. Existing explicit ExitThread wrapper has separate owner finish because ExitThread does not unwind normally. No cast of cdecl callback to WINAPI.

Reviewed preimage SHA256 0add0b0b7a480902c1ae7f3863799363d0cc2c5cf03db57820c4597f6844960c. Current SHA256 0add0b0b7a480902c1ae7f3863799363d0cc2c5cf03db57820c4597f6844960c.

### 0607 src/lib-win32/thread/thread.h

lib-win32/thread/thread.h

Four distinct typed entries and borrowed owner hook contract match compat/thread_start.c creation paths; callbacks execute on the newly created thread, lifetime remains caller/owner controlled.

Reviewed preimage SHA256 ff6cf69e81983f9916d68f328a1593b15e20568c0808a68c94111b414d2b49bd. Current SHA256 ff6cf69e81983f9916d68f328a1593b15e20568c0808a68c94111b414d2b49bd.

### 0608 src/mvdm-guest/softpc.new/roms/bios1.rom

mvdm-guest/softpc.new/roms/bios1.rom

Raw Git-object comparison equals pinned XP SP1 bytes. Existing generated.cmake packages ROM material. No guest rebuild or edit.

Reviewed preimage SHA256 1ce33544249fef59865b91308faf60f354563cf854f80eb196d47c968899a574. Current SHA256 1ce33544249fef59865b91308faf60f354563cf854f80eb196d47c968899a574.

### 0609 src/mvdm-guest/softpc.new/roms/bios4.rom

mvdm-guest/softpc.new/roms/bios4.rom

Raw Git-object comparison equals pinned XP SP1 bytes; original BIOS source/firmware input preserved.

Reviewed preimage SHA256 b09fdff1a500971d54233378ce9c36f1b6a58bf577e4a544da03a0d78d7e0d6f. Current SHA256 b09fdff1a500971d54233378ce9c36f1b6a58bf577e4a544da03a0d78d7e0d6f.

### 0610 src/mvdm-guest/softpc.new/roms/v7vga.rom

mvdm-guest/softpc.new/roms/v7vga.rom

Raw Git-object comparison equals pinned XP SP1 bytes. Actual build generated.cmake feeds font/ROM consumers; retain identity rather than reinterpret array contents.

Reviewed preimage SHA256 970f105cd9e42ee56f07aae695bac89786d3455ab9d4c1ea9a1d1643b1e8f6f0. Current SHA256 970f105cd9e42ee56f07aae695bac89786d3455ab9d4c1ea9a1d1643b1e8f6f0.

### 0611 src/mvdm-host/dbg/dbg.c

mvdm-host/dbg/dbg.c

Byte-identical XP. DLL load and GetProcAddress dispatch, optional debug callbacks and initial VDM-state handoff reviewed. Actual NTVDMD build is x86, so XP ULONG/pointer event widths correspond to product; no x64 guest pointer widening required. DLL remains process resident.

Reviewed preimage SHA256 9c292cbe7392f18a4243f5020235ae5eb8f2f04b7fd2ac08482052895ef87c69. Current SHA256 9c292cbe7392f18a4243f5020235ae5eb8f2f04b7fd2ac08482052895ef87c69.

### 0612 src/mvdm-host/dbgdll/brkpt.c

mvdm-host/dbgdll/brkpt.c

Byte-identical XP. Breakpoint CC insertion/restoration, temporary vs persistent flags, pending trace reinsertion and Sim32FlushVDMPointer paths reviewed. Live mapped guest addresses are used by debugger-selected flow; no new NT4 API substitution.

Reviewed preimage SHA256 df0830ac23f1c6332126a1840275e81831f5e2b6d92ffed778627c86833a4b26. Current SHA256 df0830ac23f1c6332126a1840275e81831f5e2b6d92ffed778627c86833a4b26.

### 0613 src/mvdm-host/dbgdll/data.c

mvdm-host/dbgdll/data.c

Byte-identical XP. Debug context, event parameters and IntelMemoryBase are process-local x86 DLL data. DWORD event payload is correct for that actual target.

Reviewed preimage SHA256 e9e700097a4187e22378c8b1d77388dabacce8457f3e10486f31a9f4a07730be. Current SHA256 e9e700097a4187e22378c8b1d77388dabacce8457f3e10486f31a9f4a07730be.

### 0614 src/mvdm-host/dbgdll/dbgdll.c

mvdm-host/dbgdll/dbgdll.c

Only three already approved WINAPI annotations differ from XP. Reviewed attach, context/event handling, BOP dispatch and trace ring. Reuse s23-dbgdll-abi.md actual /Gz failed-link experiment: restoring global stdcall breaks CCPU cdecl imports; three explicit exported/entry ABIs are smaller. No new omission or migration defect.

Reviewed preimage SHA256 057c24011cf361cdf936d5f6f7410db17a8ff5bbee6d59866ae57660a6d5f50f. Current SHA256 057c24011cf361cdf936d5f6f7410db17a8ff5bbee6d59866ae57660a6d5f50f.

### 0615 src/mvdm-host/dbgdll/dbgdll.h

mvdm-host/dbgdll/dbgdll.h

Byte-identical XP. Guest WORD/DWORD trap/new-task/stop-task/DLL frames retain original packing and x86 exported ExpLdt binding; pack(2) restored to default after packed frames. Retain original frame consumers.

Reviewed preimage SHA256 ef8d0a1c131cea1e0f2569101b530cc08bed9fff475457cc633f67957b13dc0b. Current SHA256 ef8d0a1c131cea1e0f2569101b530cc08bed9fff475457cc633f67957b13dc0b.

### 0616 src/mvdm-host/dbgdll/excptn.c

mvdm-host/dbgdll/excptn.c

Remaining adaptations are CCPU live register getters/setters plus xxxDbgFault WINAPI. Reuse s23-excptn-review.md: actual non-MONITOR getIntelRegistersPointer returns NULL, so raw px86 field recovery cannot supply live state. FS/GS setters also implement segment semantics. High-word preservation and guest low-word frame writes retain XP intent; no second CPU context. No new required change.

Reviewed preimage SHA256 d16f40925c205ac054abf82ff211ba39295432b7a2f8bce8ccdc8d50518e698a. Current SHA256 d16f40925c205ac054abf82ff211ba39295432b7a2f8bce8ccdc8d50518e698a.

### 0617 src/mvdm-host/dbgdll/module.c

dbgdll/module.c

DOS application start, DLL/task start and task stop notifications retain XP algorithms and event payloads. Only xxxDbgNotifyNewTask has explicit WINAPI: dbg/dbg.c resolves a VOID(WINAPI*)(LPVOID,UINT), while this DLL uses /Gd because CCPU imports are cdecl. S23's failed global /Gz experiment remains relevant; retain the one annotation, no new adapter. Stack IMAGE_NOTE remains valid for synchronous SendVDMEvent, not an asynchronous stored payload.

Reviewed preimage SHA256 10ce44567f8532b4f246ffdea2751855e4fb0fcc3ff849700ae04014d6e6996f. Current SHA256 10ce44567f8532b4f246ffdea2751855e4fb0fcc3ff849700ae04014d6e6996f.

### 0618 src/mvdm-host/dbgdll/ntvdmd.def

dbgdll/ntvdmd.def

Original export list, including xxxDbgNotifyNewTask and xxxDbgSegmentNotice, unchanged. Actual consumers resolve these names through GetProcAddress in dbg.c. Retain.

Reviewed preimage SHA256 5f08592df4fcae684e9065bdfd2d6756fb1bf65ad4ff84eaecc0975c916d72c9. Current SHA256 5f08592df4fcae684e9065bdfd2d6756fb1bf65ad4ff84eaecc0975c916d72c9.

### 0619 src/mvdm-host/dbgdll/ntvdmd.rc

dbgdll/ntvdmd.rc

Original resource and EOF bytes restored in S23; no executable interface. Retain exact XP resource.

Reviewed preimage SHA256 9c9b6ca8e4fb4bc8403e2b8178a5cc7554e5e544deede30c9370a449a3aaf297. Current SHA256 9c9b6ca8e4fb4bc8403e2b8178a5cc7554e5e544deede30c9370a449a3aaf297.

### 0620 src/mvdm-host/dbgdll/precomp.h

dbgdll/precomp.h

Original include closure for debugger frames, CPU accessors and VDD/debug APIs. Public ABI is not redefined here; prior audited host providers supply the selected declarations. Retain original.

Reviewed preimage SHA256 839dd3ea7500ee5e2e863755a2ca7145f13e56c626d814155319977fbaa15564. Current SHA256 839dd3ea7500ee5e2e863755a2ca7145f13e56c626d814155319977fbaa15564.

### 0621 src/mvdm-host/dbgdll/segment.c

dbgdll/segment.c

Segment load/move/free and module load/move/free emit original SEGMENT_NOTE; bounded strings use zeroed storage. xxxDbgSegmentNotice explicit WINAPI matches actual seven-argument dynamic caller. No other executable deviation. Retain.

Reviewed preimage SHA256 90dbb013d4a4465770db248ec6e7b35dd4e8c556b90e49fba45e4442aed45db1. Current SHA256 90dbb013d4a4465770db248ec6e7b35dd4e8c556b90e49fba45e4442aed45db1.

### 0622 src/mvdm-host/dos/command/cmd.c

dos/command/cmd.c

Original CMDInit only takes the host system drive letter for cmdHomeDirectory; cmdmisc uses it as fallback current directory, not to find guest COMMAND. Thus this is distinct from the package-root binding in cmdconf, not a missed migration merely because it still calls GetSystemDirectory. Retain XP.

Reviewed preimage SHA256 52473d7e7fbe7e96816b8cda5437ed864a6a9c4d554854991d47d43155ad053c. Current SHA256 52473d7e7fbe7e96816b8cda5437ed864a6a9c4d554854991d47d43155ad053c.

### 0623 src/mvdm-host/dos/command/cmd.h

dos/command/cmd.h

Original retained command structures, globals and declarations; only previously excluded host-profile branches differ. No NT4 replacement structure introduced. Retain existing selected branch and #error exclusions.

Reviewed preimage SHA256 238ca2edcafffb93fde4ddb2ba3a23456c1d547355fc95e27c88d6db18905fe8. Current SHA256 238ca2edcafffb93fde4ddb2ba3a23456c1d547355fc95e27c88d6db18905fe8.

### 0624 src/mvdm-host/dos/command/cmdconf.c

dos/command/cmdconf.c

Config/autoexec generation, command recognition, expansion and cleanup remain XP. Added system_root declaration and package-directory query bind guest COMMAND/COUNTRY paths to shipped media instead of modern Windows. Length/failure handling stays original. S23 source and provider evidence reused; retain boundary.

Reviewed preimage SHA256 20df50994c912dc69bf50e4cf76d2e04cd5e1140090f64dbef3f2838551b03cc. Current SHA256 20df50994c912dc69bf50e4cf76d2e04cd5e1140090f64dbef3f2838551b03cc.

### 0625 src/mvdm-host/dos/command/cmddata.c

dos/command/cmddata.c

Original command, environment, redirection, reentry and startup globals with XP types. These are shared by the command SVC implementation, not a new XP task ABI. Retain.

Reviewed preimage SHA256 97fe2b0b9c1eb2671007b8ca32c8b9a646457e1b405890eb1ca451ac03e75774. Current SHA256 97fe2b0b9c1eb2671007b8ca32c8b9a646457e1b405890eb1ca451ac03e75774.

### 0626 src/mvdm-host/dos/command/cmddisp.c

dos/command/cmddisp.c

Original SVC ordering, handlers and illegal-function behavior preserved, including DBCS/NEC mappings. Existing DBG-only exclusion does not change selected dispatch. Actual original COMMAND SVC consumer remains unchanged. Retain.

Reviewed preimage SHA256 276996dc59e611546143dd7d39f831aa64075f4f76dc95cf1cd0c1b79bf41158. Current SHA256 276996dc59e611546143dd7d39f831aa64075f4f76dc95cf1cd0c1b79bf41158.

### 0627 src/mvdm-host/dos/command/cmdenv.c

dos/command/cmdenv.c

Original environment transformation/sorting, COMSPEC/drive handling, temp lookup, short-value conversion and variable operations retained. WOW initial SYSTEMROOT projection applies only after building guest environment; provider returns malloc-compatible replacement and caller enforces guest-size limit before WORD narrowing. Modern USERENV name lookup avoids XP ordinal 125 resolving an unrelated function. Preserve these evidenced boundaries; no duplicate environment algorithm.

Reviewed preimage SHA256 adaa00db401c4542bd83e937a0cb967283b763132202ef1752431cbce43a8ead. Current SHA256 adaa00db401c4542bd83e937a0cb967283b763132202ef1752431cbce43a8ead.

### 0628 src/mvdm-host/dos/command/cmdexec.c

dos/command/cmdexec.c

Original binary classification, native process launch, reentry and return-code sequence retained. Owned command/environment/three-handle snapshots replace guest pointers escaping into a host thread. Child-local standard handles and registered launch provider retain original CreateProcess flow. Capture aborts on creation/COMSPEC errors; finish occurs after process creation consumed inputs, before child resume. Strict >= capacity check includes NUL. Reused S23 full-call-chain and earlier S25 provider reviews; no newly discovered XP mismatch.

Reviewed preimage SHA256 5339e87e2a9a4d0017b4b09ea5d042ada68856f668c537d83f110da8d66aed87. Current SHA256 5339e87e2a9a4d0017b4b09ea5d042ada68856f668c537d83f110da8d66aed87.

### 0629 src/mvdm-host/dos/command/cmdexit.c

dos/command/cmdexit.c

Original cmdExitVDM delegates TerminateVDM; host lifecycle provider already owns cleanup. No duplicate completion or direct exit API added. Retain.

Reviewed preimage SHA256 9e1c314bcea88cbba87783bc188f87c3408a74b226805f2ced23c52b862cf393. Current SHA256 9e1c314bcea88cbba87783bc188f87c3408a74b226805f2ced23c52b862cf393.

### 0630 src/mvdm-host/dos/command/cmdkeyb.c

dos/command/cmdkeyb.c

Original keyboard layout/KDF lookup retained; package system directory supplies KB16/KEYBOARD.SYS, registry binding preserves package overlay precedence plus admitted native fallback. Actual providers in compat, S23 configured/missing/malformed evidence reused. Retain.

Reviewed preimage SHA256 80ef34736d842ea160b6c91a3042eca0baf53fe183cbdb5112eba6cd5a13120a. Current SHA256 80ef34736d842ea160b6c91a3042eca0baf53fe183cbdb5112eba6cd5a13120a.

### 0631 src/mvdm-host/dos/command/cmdkeyb.h

dos/command/cmdkeyb.h

Original packed keyboard file/header descriptions and code-page/layout constants; no local ABI replacement. Consumed by cmdkeyb and its existing fixture. Retain.

Reviewed preimage SHA256 590aa526b93c9d5366e7d9bc5dbbd7f210a968bf1ff42ccf85d831d6140aa48b. Current SHA256 590aa526b93c9d5366e7d9bc5dbbd7f210a968bf1ff42ccf85d831d6140aa48b.

### 0632 src/mvdm-host/dos/command/cmdmisc.c

dos/command/cmdmisc.c

Original command retrieval/WOW commandline, startup, directory and console logic retained. Enlarged current-directory host buffer matches capacity advertised to GetNextVDMCommand; bounded SAS copy writes guest current directory without assuming contiguous translated pages. Duplicate WOW environment reconstruction was already removed in S23 in favor of cmdenv projection. Retain necessary boundary only.

Reviewed preimage SHA256 4a56c81cf3287ac1f28fc770bcdde8eb620492600631b29c97e0758eee0d9625. Current SHA256 4a56c81cf3287ac1f28fc770bcdde8eb620492600631b29c97e0758eee0d9625.

### 0633 src/mvdm-host/dos/command/cmdpif.c

dos/command/cmdpif.c

Byte-original XP PIF command selection and startdir/title/cmdline expansion. Actual GetPIFData supplies pfdata; OEM helpers preserve OEM policy; cleanup frees each optional PIF allocation and nulls pointer. PIF shared-layout providers were reviewed earlier in frozen order. No new migration delta.

Reviewed preimage SHA256 9ee68f5e25ad856b2d4b63be85028cb9e70f113005b26afa0c1e507ec24df6b8. Current SHA256 9ee68f5e25ad856b2d4b63be85028cb9e70f113005b26afa0c1e507ec24df6b8.

### 0634 src/mvdm-host/dos/command/cmdredir.c

dos/command/cmdredir.c

Byte-original XP temp-file-backed pipe redirection, separate input/output worker lifetime and EOF detection. Actual command consumers and observation-tests.cmake still link real cmdredir.obj. Legacy thread callbacks terminate with ExitThread, avoiding a normal cdecl return into LPTHREAD_START_ROUTINE. No newly introduced host/guest ABI; preserve original rather than modernizing its full algorithm during migration. Historical fixture coverage is evidence, not a new execution result.

Reviewed preimage SHA256 a17c7c224283514190744e1263fcfe580eb205702f95fdf978aad7a599304815. Current SHA256 a17c7c224283514190744e1263fcfe580eb205702f95fdf978aad7a599304815.

### 0635 src/mvdm-host/dos/dem/dem.c

dos/dem/dem.c

DemInit preserves error mode, LFN initialization and selected original startup path. Default DOS directory uses existing package provider because guest support files live outside host System32. Only this directory binding and excluded DBG bodies differ. Retain.

Reviewed preimage SHA256 0b2d52a29b49003b4430002ff046770e28f69883b39ec61c837720b02d94f71d. Current SHA256 0b2d52a29b49003b4430002ff046770e28f69883b39ec61c837720b02d94f71d.

### 0636 src/mvdm-host/dos/dem/dem.h

dos/dem/dem.h

XP declarations and selected WIN_32/FLAT profile retained; unsupported DOS/OS2/Win16/debug variants remain explicit errors. No unaccounted NT4 IO_STATUS_BLOCK definition here; actual shared ABI provider was corrected earlier in S25. Retain.

Reviewed preimage SHA256 05c08848423eda0a822c8ed1a5033b31f9c0704401afc54d22af50535245d251. Current SHA256 05c08848423eda0a822c8ed1a5033b31f9c0704401afc54d22af50535245d251.

### 0637 src/mvdm-host/dos/dem/demdasd.c

dos/dem/demdasd.c

XP absolute read/write, BDS/BPB discovery, format/verify, BIOS fallback and error mapping remain identical outside DBG exclusions. nt_fdisk and nt_rflop providers match DWORD size/returned-byte interfaces; guest register/sector structures remain XP. No claimed replacement raw-disk capability or new 64-bit ABI. Retain selected implementation.

Reviewed preimage SHA256 d995ef03dc40651aff987b47a9901bcbbfeebda15a833858dfee51aa534aef07. Current SHA256 d995ef03dc40651aff987b47a9901bcbbfeebda15a833858dfee51aa534aef07.

### 0638 src/mvdm-host/dos/dem/demdasd.h

dos/dem/demdasd.h

Byte-original packed disk request/BPB/DPB/BDS layouts and floppy/fdisk declarations. Production host mirror is x86, retaining original pointer fields; no assumption these structures are native x64 transport. Provider signatures match demdasd and nt_fdisk/nt_rflop. Retain.

Reviewed preimage SHA256 91e16993046434d4ae8d1e135915c12aba7ac45c6f0d5013d33cd85495f38370. Current SHA256 91e16993046434d4ae8d1e135915c12aba7ac45c6f0d5013d33cd85495f38370.

### 0639 src/mvdm-host/dos/dem/demdata.c

dos/dem/demdata.c

Original DTA/current PSP/SFT/extended-error pointers, initialized and consumed by DEM guest services. No new per-request identity or task-tracking claims. Retain.

Reviewed preimage SHA256 7f206f2c2d6ca5f3cbcb7315ab2966a3bb5d429eddcbd2115c428fbed3775ecb. Current SHA256 7f206f2c2d6ca5f3cbcb7315ab2966a3bb5d429eddcbd2115c428fbed3775ecb.

### 0640 src/mvdm-host/dos/dem/demdir.c

dos/dem/demdir.c

Original create/delete/query/set directory services, CDS updates, OEM path operations and demSetCurrentDirectoryLCDS coupling retained. Actual host providers are OEM file wrappers and DEM LFN support. No independent NT4-era interface replacement. Retain.

Reviewed preimage SHA256 7b63a7b1dcf38e73112159990558cd45716d1d33fb0cea799d5a79620b4e57c5. Current SHA256 7b63a7b1dcf38e73112159990558cd45716d1d33fb0cea799d5a79620b4e57c5.

### 0641 src/mvdm-host/dos/dem/demdisp.c

dos/dem/demdisp.c

Original table, SVC bound check and per-service dispatch preserved; only debug names/logging excluded. Continues calling XP DEM functions, including LFN entry and DOS variable location service. Retain.

Reviewed preimage SHA256 815d54634b30db9b18c84b380899c05f0201b61bde86b3d814f6bdec11451c03. Current SHA256 815d54634b30db9b18c84b380899c05f0201b61bde86b3d814f6bdec11451c03.

### 0642 src/mvdm-host/dos/dem/demerror.c

dos/dem/demerror.c

Hard-error setup/retry/client-error, drive lookup/substitution and save/restore. Current full difference is DBG exclusion only. Native query APIs receive current XP-compatible IO_STATUS_BLOCK from compat/include/ntioapi.h, not the superseded NT4 local structure; allocated ANSI/object name buffers follow original frees. No new repair.

Reviewed preimage SHA256 805d2fee87aaa97f1761eafead9f7ee380875939423f27397edcac37d0a0dbef. Current SHA256 805d2fee87aaa97f1761eafead9f7ee380875939423f27397edcac37d0a0dbef.

### 0643 src/mvdm-host/dos/dem/demfcb.c

dos/dem/demfcb.c

FCB delete/rename/close/create/date/I/O/fileinfo/open/common/misc helpers are unchanged XP executable source. Original DOS register widths and DWORD file size remain selected x86 worker ABI; Win32 handle provider is native. No migration debt inferred from 1991 comments.

Reviewed preimage SHA256 673545c325ccfc0805288889fe00652a3f8da52bd5d2e24256ad2900ab4702a3. Current SHA256 673545c325ccfc0805288889fe00652a3f8da52bd5d2e24256ad2900ab4702a3.

### 0644 src/mvdm-host/dos/dem/demfile.c

dos/dem/demfile.c

Named pipe identification/open/create/delete/attributes/rename/checkpath, SFT allocation and VDD handle association/retrieval/release. Full difference only DBG exclusions. File disposition uses repaired native IO_STATUS_BLOCK. SFT native-handle split/assembly is the original 32-bit worker contract, not x64 truncation in an x64 compiled worker. No change.

Reviewed preimage SHA256 d768d3d531c2ffa73693934207ac9fcd3418229a388e2c628717661850b3ab53. Current SHA256 d768d3d531c2ffa73693934207ac9fcd3418229a388e2c628717661850b3ab53.

### 0645 src/mvdm-host/dos/dem/demgset.c

dos/dem/demgset.c

Drive/date/time/DTA/media/DPB/name/space/list plus directory-instance bridge. Four retained groups match S23 P8 evidence: package boot registry binding, numeric DOSWOW registration, filesystem-padding correction, SAS CDS resolution. Registered far address is resolved each query with epoch; no retained translated pointer. Original NUL padding bug fix affects FileSystemType rather than VolumeID. No new repair.

Reviewed preimage SHA256 5775227472f35e4384afde9cf4281a70081317a0abcfa6988d6db5b605c6baf5. Current SHA256 5775227472f35e4384afde9cf4281a70081317a0abcfa6988d6db5b605c6baf5.

### 0646 src/mvdm-host/dos/dem/demhndl.c

dos/dem/demhndl.c

Close/read/write/seek/time/commit/pipe EOF. Current non-DBG difference is the single SAS-backed buffer lease, reviewed against current ccpusas4.c:2197–2223: acquire zeros output even before failure, release clears it after consumption. Thus failure labels do not release uninitialized allocation; read commit and write/truncate/error exits preserve ownership. S23 P9 actual discontiguous low-page counterexample remains applicable. No speculative reversion to direct pointer.

Reviewed preimage SHA256 0421194b7ea8c9c44a6a28831685f61ac88bf31e5ad43d6fb40cdd0e8565b63c. Current SHA256 0421194b7ea8c9c44a6a28831685f61ac88bf31e5ad43d6fb40cdd0e8565b63c.

### 0647 src/mvdm-host/dos/dem/demioctl.c

dos/dem/demioctl.c

All dispatch/changeability/generic disk/query/invalid handlers. Only DBG exclusion differs. Original DOS register/result and volume/geometry providers retained; no new private ABI clone. No change.

Reviewed preimage SHA256 daea82d4ea7606078ee3a003b0ec015edf481fd709989b065b07dcacd35e41e1. Current SHA256 daea82d4ea7606078ee3a003b0ec015edf481fd709989b065b07dcacd35e41e1.

### 0648 src/mvdm-host/dos/dem/demlabel.c

dos/dem/demlabel.c

Both volume label functions remain XP source using native SetVolumeLabelA and OEM conversion. No migration change established; not a general rewrite of inherited label parser.

Reviewed preimage SHA256 51a079e3a48523bedf993c0eb21f86682502d8740d27c3729f4db81bb3cb6a87. Current SHA256 51a079e3a48523bedf993c0eb21f86682502d8740d27c3729f4db81bb3cb6a87.

### 0649 src/mvdm-host/dos/dem/demlfn.c

dos/dem/demlfn.c

Whole-file comparison covers OEM/Unicode conversion, find handles, current-directory CDS/TDB/Win32 paths, rename/volume/time/attributes/open/delete/info/shortname, dispatch, WOW initialization/search handles and clipboard entries. Sole source difference is three function-pointer declarations now using existing PDOSWOW types. doswow.h:99–101 specifies WINAPI; wkman.c:4529–4531 supplies actual wdos.c providers compiled in WOW stdcall context. This retains registration ABI instead of local default-cdecl pointers. No new correction.

Reviewed preimage SHA256 b1dd2babde9bba729c7653482a22c25e9dd00d22df366decff44667f3db1398b. Current SHA256 b1dd2babde9bba729c7653482a22c25e9dd00d22df366decff44667f3db1398b.

### 0650 src/mvdm-host/dos/dem/demlfn.h

dos/dem/demlfn.h

Entire LFN structures/macros/prototypes/conversion pointer groups. Single NTAPI source-conversion pointer change matches actual RtlAnsiStringToUnicodeString/RtlOemStringToUnicodeString; local destination conversion remains cdecl. S23 P10 object symbol evidence still applicable. No change.

Reviewed preimage SHA256 c76518c83f6d0b9d97d4c6e4808c08cdfd1a0e1660b185576bb6d302abdf78ee. Current SHA256 c76518c83f6d0b9d97d4c6e4808c08cdfd1a0e1660b185576bb6d302abdf78ee.

### 0651 src/mvdm-host/dos/dem/demlock.c

dos/dem/demlock.c

Complete lock/unlock function is XP source. BX:BP reconstructs selected32 native handle; CX:DX and SI:DI form DWORD offset/length; failure translates through demClientError. No change.

Reviewed preimage SHA256 0555541a04a44af24dcd316988f63aa841327843c982116859a0020d09fe0842. Current SHA256 0555541a04a44af24dcd316988f63aa841327843c982116859a0020d09fe0842.

### 0652 src/mvdm-host/dos/dem/demmisc.c

dos/dem/demmisc.c

Whole-file comparison of DOS load/init/process/segment/debug service units: only DBG exclusion differs. Existing dem.c package directory provider feeds demLoadDos, not obsolete System32 discovery. VDD create notification keeps original PSP parameter. No task-identity redesign in this audit.

Reviewed preimage SHA256 4804643f51f8e09d4fd42db97ca08859b9ce2ce137fc04d677caea42636c3e2d. Current SHA256 4804643f51f8e09d4fd42db97ca08859b9ce2ce137fc04d677caea42636c3e2d.

### 0653 src/mvdm-host/dos/dem/demmsg.c

dos/dem/demmsg.c

Entire message table/demPrintMsg is under original DBG guard, replaced with existing #error; selected product has no executable unit. No invented new exclusion or removal.

Reviewed preimage SHA256 bfbabe8f5881886ffa0de8542c40a99d03a6ee692890f7242fbbbd1eec2e1695. Current SHA256 bfbabe8f5881886ffa0de8542c40a99d03a6ee692890f7242fbbbd1eec2e1695.

### 0654 src/mvdm-host/dos/dem/demmsg.h

dos/dem/demmsg.h

Complete original message index constants retained. No ABI or lifecycle.

Reviewed preimage SHA256 05233aa69beefb51c17cbe60c6c321251ffa332c792034c6ac14b72773399aa7. Current SHA256 05233aa69beefb51c17cbe60c6c321251ffa332c792034c6ac14b72773399aa7.

### 0655 src/mvdm-host/dos/dem/demsrch.c

dos/dem/demsrch.c

Search DTA/FCB dispatch, filefind list/open/close/reset/last/next, conversions and PSP termination. Retained bounded restart hint is private host state, not guest DTA enlargement. Current close captures unconsumed successor before freeing; retry limited to original terminal not-found statuses. compat/dem_restart_hint already audited; original NtQueryDirectoryFile caller completion record uses repaired XP structure. Existing115-assertion directory-reset evidence covers deleted previous item and double close. No new repair.

Reviewed preimage SHA256 619c152ef2e6094f6c4e646128d729b804dae654d78dd7fafc3113a7e3fee480. Current SHA256 619c152ef2e6094f6c4e646128d729b804dae654d78dd7fafc3113a7e3fee480.

### 0656 src/mvdm-host/dos/dem/dosdef.h

dos/dem/dosdef.h

All original flags and pack1 SRCHDTA/DIRENT/SRCHBUF/VOLINFO declarations retained. PVOID fields are original x86 DEM bookkeeping in 32-bit worker, not transmitted x64 pointers. Pack restored after each group. No change.

Reviewed preimage SHA256 f57e5c0d0bf7971e80b7b8fcb5619c28ac838ad0397b4df14031e2f0f9870023. Current SHA256 f57e5c0d0bf7971e80b7b8fcb5619c28ac838ad0397b4df14031e2f0f9870023.

### 0657 src/mvdm-host/dpmi32/buffer.c

dpmi32/buffer.c

All map/copy/unmap, FCB/string-length and small/large translation buffer allocation/free/reset are unchanged XP source. Uses selected guest selector mapping and original synchronous translation lifetimes. No fresh modern-ABI mismatch; existing algorithm is not replaced merely for using ULONG in x86 emulator.

Reviewed preimage SHA256 c33499312d40822004264d4f52d4eb58a203a2730d014e67160df94e6c5137a8. Current SHA256 c33499312d40822004264d4f52d4eb58a203a2730d014e67160df94e6c5137a8.

### 0658 src/mvdm-host/dpmi32/data.c

dpmi32/data.c

All original globals retained apart from DBG table exclusion; added GDT/LDT numeric ownership and final DOSX IDT query match S23 P11. modesw.c consumes helper; selector88 is used specifically for DOSX descriptor query, not universal ownership. Original DOSX moves descriptor storage, explaining final descriptor lookup. No change.

Reviewed preimage SHA256 6999fc9ca1783d8cc7f7a2cf524fbd115a092afcbf8ecb70c2da4fd58a8a2f07. Current SHA256 6999fc9ca1783d8cc7f7a2cf524fbd115a092afcbf8ecb70c2da4fd58a8a2f07.

### 0659 src/mvdm-host/dpmi32/dosmem.c

dpmi32/dosmem.c

Allocate/free/resize DOS paragraphs, selector ownership and WOW callbacks remain XP source. Current DOSX stack services and register-save/restore consumers retained; no reimplementation or new transfer ABI. No migration repair identified.

Reviewed preimage SHA256 94966f31bc29e2aae7569910435f6beee2909b14d276aed3670871e4f0ae1e80. Current SHA256 94966f31bc29e2aae7569910435f6beee2909b14d276aed3670871e4f0ae1e80.

### 0660 src/mvdm-host/dpmi32/dpmi32.c

dpmi32/dpmi32.c

Dispatch table, DOSX RM/PM init, application init/terminate, hook setup and stack switches. Selects original emulator globals for CCPU, keeps IntelBase plus three hooks, substitutes emulator fast-BOP provider and binds descriptor shadows. Ownership is tested at dispatch, not by registration timing. Source matches S23 P11 retained mechanism; no regression to kernel NtCurrentTeb VDM state.

Reviewed preimage SHA256 1f4a6831e530a8621b01311b8f1889a959cd1d98b8ffd7384d4d3cc898ede2a9. Current SHA256 1f4a6831e530a8621b01311b8f1889a959cd1d98b8ffd7384d4d3cc898ede2a9.

### 0661 src/mvdm-host/dpmi32/dpmi32.h

dpmi32/dpmi32.h

All descriptor/frame/state/handler/memory/register declarations. CCPU selects emulator globals/cache/selector algorithms, native SDK supplies LDT_ENTRY on x86, one explicit-width frame API matches stack.c. Existing32-bit guest descriptor versus native pointer distinctions retained. S23 P12 covers all eight adaptation groups. No change.

Reviewed preimage SHA256 d7838caa642482033a411b0871af86b9026cd63380d64ce0f19da5d12ead242b. Current SHA256 d7838caa642482033a411b0871af86b9026cd63380d64ce0f19da5d12ead242b.

### 0662 src/mvdm-host/dpmi32/dpmiint.c

dpmi32/dpmiint.c

All registration/reflection/locked-stack/return/three-dispatch entries and instruction decoder. Current single DpmiOwnsContext tests initialized LDT/IDT and active GDT/LDT ownership; rejected dispatch does not mutate flags/stack. Original host hook callbacks return FALSE to guest dispatch. Successful scalar CLI/STI/I/O path preserves FLAGS and actual width/fetch length; incomplete decode has no port side effect. Retained register/frame fixes and shared VDM_TIB printer view match S23 P12 cases181–187. No second ownership path or new NT4 debt.

Reviewed preimage SHA256 ee544b47a359ed0ec4171a71b842cf08cafb8c306062304774dbbd3d42dcb4f8. Current SHA256 ee544b47a359ed0ec4171a71b842cf08cafb8c306062304774dbbd3d42dcb4f8.

### 0663 src/mvdm-host/dpmi32/dpmiint.h

dpmi32/dpmiint.h

Complete register-index tables use CCPU arm and correct index3 EBX, rather than XP typo ECX. Consumer DpmiOp0f uses ModRM encoding; S23 P13 evidence remains valid. No change.

Reviewed preimage SHA256 f14452e77c840364afacb1b4cf4a6eb87f291ab2a0e1adf3a0f889999f0e3ce4. Current SHA256 f14452e77c840364afacb1b4cf4a6eb87f291ab2a0e1adf3a0f889999f0e3ce4.

### 0664 src/mvdm-host/dpmi32/dpmimemr.c

dpmi32/dpmimemr.c

Allocate/free/reallocate/query consistently use original ExtMemSA fallback domain. S23 P13 checked XMS reservation means generic Vdm APIs would return NO_MEMORY rather than original NOT_IMPLEMENTED fallback trigger; changing one operation breaks domain ownership. Current four paths still coherent. No new allocator or migration gap.

Reviewed preimage SHA256 0387b17dcdc5785cefc3fd24c6b1bdf8370bce6463e71fd8863a0efa669f6202. Current SHA256 0387b17dcdc5785cefc3fd24c6b1bdf8370bce6463e71fd8863a0efa669f6202.

### 0665 src/mvdm-host/dpmi32/dpmimscr.c

dpmi32/dpmimscr.c

Whole fast-BOP entry function selects original zero BX/DX/ES emulator behavior for CCPU; no kernel fast-entry exists in this host. No change.

Reviewed preimage SHA256 3b08968f43235b1a3291a309e39cb4520c920f8dbbf9b93a48a25a2d0901b117. Current SHA256 3b08968f43235b1a3291a309e39cb4520c920f8dbbf9b93a48a25a2d0901b117.

### 0666 src/mvdm-host/dpmi32/dpmiselr.c

dpmi32/dpmiselr.c

Descriptor creation/base/shadow/cache, mapping add/remove/query, LDT size and shadow binding. Original cache algorithms selected for CCPU; shadow GDT preserves BIOS selector0040 and separate process LDT excludes free-list metadata. Both DOSX init and resize bind it. Actual provider definitions and declarations agree; S23 P13 descriptor-domain evidence applies. No change.

Reviewed preimage SHA256 2df014fc78864f6ff229b76bb593488fd61a9bf1f5ca922373fe9ca81cb3ca7a. Current SHA256 2df014fc78864f6ff229b76bb593488fd61a9bf1f5ca922373fe9ca81cb3ca7a.

### 0667 src/mvdm-host/dpmi32/int21map.c

dpmi32/int21map.c

Complete INT21 dispatch/translation surface and all current differences matched to S23 P15 evidence. Retained retail/non-DBCS branch uses ReturnDSSI for AX6300, AH59 ES:DI, AH06/0C06 ZF, restored hidden DS/ES attributes, load-only EXEC copyback and DOS IOCTL length/offset fixes. Existing DPMI translation fixtures establish real register and bounce-buffer contracts. No fresh interface migration required.

Reviewed preimage SHA256 acbd6410ce71bd9983ea9d3103df07855ccf7a449c7985acb684f7a72d2d8af2. Current SHA256 acbd6410ce71bd9983ea9d3103df07855ccf7a449c7985acb684f7a72d2d8af2.

### 0668 src/mvdm-host/dpmi32/int21map.h

dpmi32/int21map.h

XP byte-identical translator declarations match table bodies and DPMI entry consumers; void/register ABI retained, not native pointer outputs.

Reviewed preimage SHA256 c9c18cdd6acf9b4922d7871c10098aa7d05ef3054085c55481e2dfb9fbf177eb. Current SHA256 c9c18cdd6acf9b4922d7871c10098aa7d05ef3054085c55481e2dfb9fbf177eb.

### 0669 src/mvdm-host/dpmi32/int2f.c

dpmi32/int2f.c

XP byte-identical. DispatchPMInt calls PMInt2fHandler for MSCDEX, WIN386/DOSX, XMS and critical-section services. VCDEX load preserves registers/CF across real-mode dispatch and caches process-lifetime function pointer. No new migrated ABI mismatch. Original duplicate DISPCRIT_ENTER comparison remains original behavior, not evidence of an NT4 baseline omission.

Reviewed preimage SHA256 5c47ae69cd261b0cdcbdbc939951fe761ef1b685bc35e3258d065f622683ad8a. Current SHA256 5c47ae69cd261b0cdcbdbc939951fe761ef1b685bc35e3258d065f622683ad8a.

### 0670 src/mvdm-host/dpmi32/int31.c

dpmi32/int31.c

Original selector, DOS/extended memory, interrupt, callback and virtual-interrupt dispatch retain the DOSX and CCPU bindings. P45 found that the selected x86 0B00h branch installed the debug register and returned the input BX unchanged. The original DOSX client then sent that value to 0B01h, which rejected it. The host now writes the selected slot to BX after the existing register update succeeds. Actual WATCH and both LIFE cases pass.

Reviewed preimage SHA256 13d69fb9932c212af05fa01cb61b581b4f08eb9f7196880f8ad76bcccf9a4c2b. Current SHA256 f7b438000dd00633602035d3d4fcbb4485a9d40a83f7c34349cd7a9ba5f3d6d1.

### 0671 src/mvdm-host/dpmi32/modesw.c

dpmi32/modesw.c

Selected CCPU software branches, not native kernel V86 monitor. Existing page-domain leave/reenter callbacks are registered in mvdm_dpmi_binding.c to compat's implementation; GDT/IDT shadows, pseudo-descriptor reset, CPL and PE-before-selector ordering retain the verified emulator boundary. S23 P15 concrete PM-entry/descriptor evidence reused. See caller-result qualification below.

Reviewed preimage SHA256 54a5c77f24ea07cb038e0827dec9530d727bdcbd1faea049ba9396e652ca61cd. Current SHA256 54a5c77f24ea07cb038e0827dec9530d727bdcbd1faea049ba9396e652ca61cd.

### 0672 src/mvdm-host/dpmi32/precomp.h

dpmi32/precomp.h

Actual CCPU mode uses PE AND NOT VM; original PE-only getMODE misidentifies VM86. Empty local-context macro avoids native TEB/V86 monitor assumption. DOSX descriptor declarations name existing data/selector providers; no copied kernel structures or second state machine. S23 P16 evidence reused.

Reviewed preimage SHA256 69bc6deeb79757cf2e27d864acc65db9157ee95ab6c848d9db2a1cdaf055b7b3. Current SHA256 69bc6deeb79757cf2e27d864acc65db9157ee95ab6c848d9db2a1cdaf055b7b3.

### 0673 src/mvdm-host/dpmi32/register.c

dpmi32/register.c

XP byte-identical. Per-application register accessor selection retains zero-extended 16-bit wrappers, 32-bit CPU getters and SS default-width-based SP. Casting 16-bit setter shape belongs to actual x86 calling ABI, not arbitrary native x64. Consumers are INT21/31 and callbacks.

Reviewed preimage SHA256 dc678dd464910dd342364d16db45ba2333a1bf0aea053493149e8adf6a8118d6. Current SHA256 dc678dd464910dd342364d16db45ba2333a1bf0aea053493149e8adf6a8118d6.

### 0674 src/mvdm-host/dpmi32/savestat.c

dpmi32/savestat.c

Original save/restore implementation preserved; only original literal #if0 diagnostic body replaced by approved error exclusion. Caller supplies storage; state stack links and restores segment/stack data without allocating a duplicate register owner.

Reviewed preimage SHA256 2524eedb217b6ca899cb536e120cf38f638a123990b8163acbd9665ef9663014. Current SHA256 2524eedb217b6ca899cb536e120cf38f638a123990b8163acbd9665ef9663014.

### 0675 src/mvdm-host/dpmi32/stack.c

dpmi32/stack.c

Original stack algorithm shared by legacy wrapper and explicit frame-width entry. Application width, handler width and SS width are independent; actual software-interrupt caller passes handler width. NULL map reports failure. Mixed-width dispatcher fixture and failure rollback evidence reused only for checked dispatcher callers, not all historical callers.

Reviewed preimage SHA256 36b0ea69497406b8373be9754785b41aa682f2c6d88cb6c82badbd332774dc4b. Current SHA256 36b0ea69497406b8373be9754785b41aa682f2c6d88cb6c82badbd332774dc4b.

### 0676 src/mvdm-host/dpmi32/vxd.c

dpmi32/vxd.c

XP byte-identical. VCD device API returns original DOSX far entry; port array uses host Reg*A SERIALCOMM provider and numeric conversion, then nine-port mask; BOP22 is actual dispatch consumer. No new private registry ABI.

Reviewed preimage SHA256 535f220f6c73032122468a26515a879195d7fac2aaf794193b6d735cb093280f. Current SHA256 535f220f6c73032122468a26515a879195d7fac2aaf794193b6d735cb093280f.

### 0677 src/mvdm-host/dpmi32/xlathlp.h

dpmi32/xlathlp.h

XP byte-identical. DPMI_EXEC_INT switches to owned real-mode stack around host_simulate; segmented conversion subtracts IntelBase before paragraph encoding. Actual translator buffer ownership keeps this a guest-address operation.

Reviewed preimage SHA256 dcd0efa2595b55038fa9b1e292f4d6b4275c536ed5b4bd2b7f8cd2afda683dc1. Current SHA256 dcd0efa2595b55038fa9b1e292f4d6b4275c536ed5b4bd2b7f8cd2afda683dc1.

### 0678 src/mvdm-host/dpmi32/xmem.c

dpmi32/xmem.c

All selected source matches XP; only five DBG diagnostics excluded. Original allocation/reallocation/owner-list cleanup uses existing Dpmi*VirtualMemory provider and actual x86 address width. Failed allocation frees acquired VM; failed native release keeps list entry. No replacement memory manager.

Reviewed preimage SHA256 fa6a18fc2d63128dbd304b5f4e28a69a9431f1173e1988a4ef69b663da409fcf. Current SHA256 fa6a18fc2d63128dbd304b5f4e28a69a9431f1173e1988a4ef69b663da409fcf.

### 0679 src/mvdm-host/dpmi32/i386/dpmi386.c

dpmi32/i386/dpmi386.c

S23 P14 evidence reused: original DpmiSetX86Descriptor retained despite unselected native caller; unavailable diagnostic bound to DbgPrint. Three native identity-address pointer functions omitted because selected sim32.c already provides same symbols over CCPU address domains. Debug getter uses registered CCPU capture with six-DWORD ordering, not monitor context. No added shim.

Reviewed preimage SHA256 6180584be6c11b9ef86b30402c4bd4604f8d1946be571b42cc6074b557c81304. Current SHA256 6180584be6c11b9ef86b30402c4bd4604f8d1946be571b42cc6074b557c81304.

### 0680 src/mvdm-host/inc/apistruc.h

inc/apistruc.h

XP byte-identical. Redirector vrnetapi includes within packon/packoff; vrmslot consumes DosWriteMailslotStruct. FAR/16-bit-length packet declarations retain original selected x86 layout, not service-native x64 wire records.

Reviewed preimage SHA256 ed415f77cb12e658707dc38aaee6fb5b09085403a9fc37572ab46fb2247907f9. Current SHA256 ed415f77cb12e658707dc38aaee6fb5b09085403a9fc37572ab46fb2247907f9.

### 0681 src/mvdm-host/inc/bop.h

inc/bop.h

XP byte-identical BOP numbers and three-byte encoding. Used by host dispatcher and original guest bindings; no renumbering or added BOP translation.

Reviewed preimage SHA256 a1926ed2af9198fc9b9315de3d6cfb2a695cc2e4c2a0c42025a75ef40100271c. Current SHA256 a1926ed2af9198fc9b9315de3d6cfb2a695cc2e4c2a0c42025a75ef40100271c.

### 0682 src/mvdm-host/inc/cmdsvc.h

inc/cmdsvc.h

XP byte-identical service indices, SAVEWORLD and pack(2) CMDINFO with pack reset. Current COMMAND BOP dispatch consumes guest segment/offset/size fields; fixed guest widths are intentional.

Reviewed preimage SHA256 86926ab034d922cb7f3388738782218dc6e169658f96544e81750b5d245ced83. Current SHA256 86926ab034d922cb7f3388738782218dc6e169658f96544e81750b5d245ced83.

### 0683 src/mvdm-host/inc/curdir.h

inc/curdir.h

XP byte-identical packed CDS/CDS_JPN and flags. Actual DEM dosdef and WOW wdos consumers retain original DOS layout and locale split. No host path pointer substituted into guest record.

Reviewed preimage SHA256 ce2de8a0acd957e5317499800f20da932d5f3e0fd662661bafcab67c0a1d37b2. Current SHA256 ce2de8a0acd957e5317499800f20da932d5f3e0fd662661bafcab67c0a1d37b2.

### 0684 src/mvdm-host/inc/dbgexp.h

inc/dbgexp.h

Three cdecl annotations match dbg.c worker symbols; WOW consumers compile /Gz. Existing S23 actual symbol/compile evidence proves raw declarations change cleanup, not merely naming. No new callbacks or wrappers.

Reviewed preimage SHA256 dc3d1a67832acdcb17672e1534023a43ac93b86cdbfca4bf0b10222f64aff9a2. Current SHA256 dc3d1a67832acdcb17672e1534023a43ac93b86cdbfca4bf0b10222f64aff9a2.

### 0685 src/mvdm-host/inc/dbginfo.h

inc/dbginfo.h

XP byte-identical debugger info/breakpoint/event layout. Actual NTVDMD worker target is x86, making original DWORD/pointer widths correct. Debugger ABI not widened speculatively.

Reviewed preimage SHA256 af1c6ac5d68bc12aa9aabd2dbf7adb7c3639ee5a6c761cbac4a644cbefe17502. Current SHA256 af1c6ac5d68bc12aa9aabd2dbf7adb7c3639ee5a6c761cbac4a644cbefe17502.

### 0686 src/mvdm-host/inc/dbgsvc.h

inc/dbgsvc.h

XP byte-identical debug service numbers, function contracts and DBG-selected trace macro. Retail disables trace macro as original; no missing production service declaration identified.

Reviewed preimage SHA256 34d86c66e43f79d2a451d027d352f58539acf99d7a8d7a63cfca9ead24011e6d. Current SHA256 34d86c66e43f79d2a451d027d352f58539acf99d7a8d7a63cfca9ead24011e6d.

### 0687 src/mvdm-host/inc/demexp.h

inc/demexp.h

Original NTIO names made visible for selected non-FE_SB demLoadDos sizeof expressions; five DEM exports explicitly cdecl for WOW /Gz consumers. S23 P17 evidence includes real consumers/link ABI. No new locale policy or DLL provider.

Reviewed preimage SHA256 81334ff0fe5aa501d29e88463f2291123f34a79d6d80ce6f00d3450f49d41c5e. Current SHA256 81334ff0fe5aa501d29e88463f2291123f34a79d6d80ce6f00d3450f49d41c5e.

### 0688 src/mvdm-host/inc/dossvc.h

inc/dossvc.h

XP byte-identical packed DEMEXTERR/SYSDEV, imported device-chain declaration and DOS service numbers through LFN/setvar. DEM guest-error writer and dispatch match original x86 packet shape. No residual NT4 numbering.

Reviewed preimage SHA256 e50f081d6052485c3e05be81599e5ba23fe7d3e2e6a90f33b00d5191b26a31e4. Current SHA256 e50f081d6052485c3e05be81599e5ba23fe7d3e2e6a90f33b00d5191b26a31e4.

### 0689 src/mvdm-host/inc/doswow.h

inc/doswow.h

Guest DOSWOWDATA/PDB/SFT/EXEC layouts unchanged. Three callback types explicitly WINAPI match original WOW providers and shared DEM storage types; S23 P17 restored provider definitions and validated link decoration. This is the actual cross-DLL calling convention, not new asynchronous ownership.

Reviewed preimage SHA256 66153abc079f6b455bd89296f16fd2d1600a3acbdb8028daa118135a014af240. Current SHA256 66153abc079f6b455bd89296f16fd2d1600a3acbdb8028daa118135a014af240.

### 0690 src/mvdm-host/inc/dpmi.h

inc/dpmi.h

XP byte-identical DOSX BOP0–28 table, callback record and x86 memory-list record. dpmi32.c dispatch order and xmem/modesw consumers retain same service shapes.

Reviewed preimage SHA256 2a3b89a7374678f76b70d5e78e8d09012e1c26da24680610dbbf074b56ad0dba. Current SHA256 2a3b89a7374678f76b70d5e78e8d09012e1c26da24680610dbbf074b56ad0dba.

### 0691 src/mvdm-host/inc/exterr.h

inc/exterr.h

XP byte-identical DOS extended-error/action/class/locus constants used by demhndl and redirector named pipes. These values are guest protocol constants, not host Windows version markers.

Reviewed preimage SHA256 fff619ee99bc3cd302756f5bb3085222f8a80d8b2cb7033dad3cd2a95e738a9b. Current SHA256 fff619ee99bc3cd302756f5bb3085222f8a80d8b2cb7033dad3cd2a95e738a9b.

### 0692 src/mvdm-host/inc/intapi.h

intapi.h

All3 interrupt registration declarations unchanged XP. dpmi32.c installs handlers implemented through nt_inthk.c; registration returns NTSTATUS, callbacks retain existing CPU dispatch signature. No new interface defect.

Reviewed preimage SHA256 d2f8442f99b50e8594ca8f6640bfe2b6ef95cf1a1676d6aeba95a4286e0539bc. Current SHA256 d2f8442f99b50e8594ca8f6640bfe2b6ef95cf1a1676d6aeba95a4286e0539bc.

### 0693 src/mvdm-host/inc/memapi.h

memapi.h

All allocate/free/commit/decommit/query/reallocate/add/remove/map declarations checked. Five explicit cdecl declarations cross WOW /Gz to real nt_mem/dpmiselr cdecl exports; S23 P18 final-map evidence applies. Remaining native internal functions preserve original compilation convention. No return/width/ownership change needed.

Reviewed preimage SHA256 26515fc97789f77e6e1632d3d3c19e810ade63539650de1b7dcbf6056688d546. Current SHA256 26515fc97789f77e6e1632d3d3c19e810ade63539650de1b7dcbf6056688d546.

### 0694 src/mvdm-host/inc/monregs.h

monregs.h

Complete byte/word/dword register get/set declarations remain XP. Internal emulator declarations are not interchangeable with softpc public exported WINAPI setter facade. No broad convention rewrite based on header name.

Reviewed preimage SHA256 298a398fe1fcc5291cab63372936b2a657e8d66922e87259d2a4d1d4c0154497. Current SHA256 298a398fe1fcc5291cab63372936b2a657e8d66922e87259d2a4d1d4c0154497.

### 0695 src/mvdm-host/inc/mvdm.h

mvdm.h

Complete integer/far pointer macros and structures retain XP source outside existing H2INC/missing-MAKEWORD exclusions. Modern SDK owns MAKEWORD; no active replacement or stale interface.

Reviewed preimage SHA256 71126a0627aa8f3ddebc7cdcd0fd845c225f678f4f914319e488a69ab1eafa7c. Current SHA256 71126a0627aa8f3ddebc7cdcd0fd845c225f678f4f914319e488a69ab1eafa7c.

### 0696 src/mvdm-host/inc/netb.h

netb.h

Complete packed NCBW and Netbios entry prototypes. vrnetb/vrdisp/vrinit consume the host workspace; ncb_es/bx describe guest location while native pointer/event/IO_STATUS_BLOCK remain host fields. Current facade supplies corrected XP native status layout. No guest ABI expansion.

Reviewed preimage SHA256 b0cb85fb2445f007c94f21930d4aac56038be2a4d9f43c6ad671a6f7352669e6. Current SHA256 b0cb85fb2445f007c94f21930d4aac56038be2a4d9f43c6ad671a6f7352669e6.

### 0697 src/mvdm-host/inc/oemuni.h

oemuni.h

All OEM Win32 thunk prototypes preserve WINAPI/APIENTRY and original parameter direction/counts. Corresponding original oemuni provider and DEM consumers retain caller-owned output buffers/native handles. No narrow/wide signature mismatch found.

Reviewed preimage SHA256 73b72ced4b39fafce5cd1c24ee05c4725ff7e27095a98eace083d6449207294b. Current SHA256 73b72ced4b39fafce5cd1c24ee05c4725ff7e27095a98eace083d6449207294b.

### 0698 src/mvdm-host/inc/pif.h

pif.h

All original packed PIF blocks, extension headers, property structures and flags. cmdpif.c and nt_pif.c consume them; pack scopes restore defaults. XP source unchanged, no obsolete NT4 replacement structure.

Reviewed preimage SHA256 bb71390dff5d5102d0aa8a8db976c8c8a4205dee6c16a6e57b218f1f09dd7311. Current SHA256 bb71390dff5d5102d0aa8a8db976c8c8a4205dee6c16a6e57b218f1f09dd7311.

### 0699 src/mvdm-host/inc/rdrexp.h

rdrexp.h

Entire VrDispatch ULONG→BOOL declaration matches vrdisp dispatcher. No new ownership.

Reviewed preimage SHA256 ff34a46507eec8295bef438c888f73dd95522facabc5d80da3e9f3f6f3c869dc. Current SHA256 ff34a46507eec8295bef438c888f73dd95522facabc5d80da3e9f3f6f3c869dc.

### 0700 src/mvdm-host/inc/rdrsvc.h

rdrsvc.h

Entire contiguous BOP code set0..31h and MAX_REDIR_SVC retained XP. Shared original guest/redir dispatch identity, not host enum renumbering.

Reviewed preimage SHA256 9b2c649bdc248661554b67efbe5d5de24c9c6f1a25cdb4ecd809d463930681a6. Current SHA256 9b2c649bdc248661554b67efbe5d5de24c9c6f1a25cdb4ecd809d463930681a6.

### 0701 src/mvdm-host/inc/sharewow.h

sharewow.h

Complete shared process/task objects, mutex/map globals, security descriptor helper and mapping lifetime implementation remain XP. wow32.c defines SHAREWOW_MAIN once; wkman.c consumes declarations. Shared list links are offsets; thread entry is native32 for selected WOW build. No XP migration omission established; this is not a new all-concurrency correctness certification.

Reviewed preimage SHA256 020bbe6bd325ae6b0d3cf7f8588bc823cd9527bc2fc347de4611bd7541b325f0. Current SHA256 020bbe6bd325ae6b0d3cf7f8588bc823cd9527bc2fc347de4611bd7541b325f0.

### 0702 src/mvdm-host/inc/softpc.h

softpc.h

Complete original declarations/macros compared; all retained ABI changes match actual export/import distinction. S23 P18 real NTVDMD failed-link experiment proves i386 declaration arm also has product consumers. Current VDMREDIR profile10 explicitly sets NTVDM_EXPORTED_SETTER=__stdcall; internal CCPU defaults cdecl; WOW target also imports public stdcall setters. Memory/thread/timer/error helpers have cdecl providers. PVDM_TIB opaque declaration preserves original pointer shape without kernel layout. No extra wrappers or source changes.

Reviewed preimage SHA256 af4376b5b1c59a3a71b446731a69e3abdede1dfe4d7a51d07ad77e506c3e8530. Current SHA256 af4376b5b1c59a3a71b446731a69e3abdede1dfe4d7a51d07ad77e506c3e8530.

### 0703 src/mvdm-host/inc/suballoc.h

suballoc.h

All callback shapes and allocator prototypes original. _M_IX86 chooses4096 commit granularity because modern x86 compiler omits historical i386; actual XMS reserve can end on4KB but not64KB boundary. S23 P19 source proof1028KB PIF→964KB pool remains applicable. Existing error exclusion retained, no new allocator.

Reviewed preimage SHA256 4ec14f3877b649a94386ec8887e14413f579b5007ea11fd0c5613a63b59972ff. Current SHA256 4ec14f3877b649a94386ec8887e14413f579b5007ea11fd0c5613a63b59972ff.

### 0704 src/mvdm-host/inc/tdb16.h

tdb16.h

Complete original pack2 TDB/task offsets and fields retained; WOW task/directory code consumes16-bit guest structure, not host pointers. Packing restored. No migration repair.

Reviewed preimage SHA256 8fad471235e219a01583ec38c2a72cb0b0e9149246b5c3144385ade98f1f91f3. Current SHA256 8fad471235e219a01583ec38c2a72cb0b0e9149246b5c3144385ade98f1f91f3.

### 0705 src/mvdm-host/inc/v86def.h

v86def.h

Whole CONTEXT→X86CONTEXT typedef retains XP contract for actual x86 NTVDMD target. No x64 debugger-context substitution inferred or needed in selected build.

Reviewed preimage SHA256 37cf936558c2f094d804a6d4024403a4d51235120e727e7d589799c54bc35a5d. Current SHA256 37cf936558c2f094d804a6d4024403a4d51235120e727e7d589799c54bc35a5d.

### 0706 src/mvdm-host/inc/vdmredir.h

vdmredir.h

All original host types/macros/dispatch/async declarations compared. Only active functional difference is NETWORK_LINE3 for original SP3 REDIR INT73h; vrinit uses existing PIC provider. H032 real async callback evidence and S23 P19 exact guest hash establish mismatch with SP1 INT72 expectation. Other differences are existing unsupported original branches. No new change.

Reviewed preimage SHA256 3f3b422372567084bb077e1d9b092a295045f13f4342fd42d3fc6a4fd6f82e74. Current SHA256 3f3b422372567084bb077e1d9b092a295045f13f4342fd42d3fc6a4fd6f82e74.

### 0707 src/mvdm-host/inc/vint.h

vint.h

All fixed virtual interrupt bits/addresses and documented guest assembly macros unchanged XP. dpmiint uses same named definitions with CCPU physical memory, not direct host address dereference. No competing state layout.

Reviewed preimage SHA256 b830a754e2403131ea7c58d3f981011b88c0501e0620a054010824d8273a9f70. Current SHA256 b830a754e2403131ea7c58d3f981011b88c0501e0620a054010824d8273a9f70.

### 0708 src/mvdm-host/inc/vrdefld.h

vrdefld.h

Complete packed DWORD DlcWindowAddr plus BYTE initialized deferred-load data unchanged XP. vrinit/vrdlc5c consumers preserve guest offset shape.

Reviewed preimage SHA256 9d393413a102c20a467eb773105017bed5f82cad2958f23a73fab56fca2d85ba. Current SHA256 9d393413a102c20a467eb773105017bed5f82cad2958f23a73fab56fca2d85ba.

### 0709 src/mvdm-host/inc/vrdlctab.h

vrdlctab.h

Complete packed status/adapter unions/DOS window layout unchanged XP. Actual consumers vrremote/vrputil/vrnmpipe/vrnetb/vrnetapi/vrmslot/vrdisp/vrinit and DLC units. Guest fixed-size fields retained; packing restored. No migration mismatch.

Reviewed preimage SHA256 e470f504c39b6761c2f7866edd0367ea869b12b2e8e6c7f5d247c69147f48ab9. Current SHA256 e470f504c39b6761c2f7866edd0367ea869b12b2e8e6c7f5d247c69147f48ab9.

### 0710 src/mvdm-host/inc/vrinit.h

vrinit.h

All initialization/teardown/IRQ/completion routine prototypes unchanged XP. Completion callback is original same-module routine; worker completion→guest IRQ is genuine asynchronous transfer, not a new coupling workaround.

Reviewed preimage SHA256 a92e3fe6d28685d17930011e23047dd1cb074dc253755d7fadef4284547ed8ba. Current SHA256 a92e3fe6d28685d17930011e23047dd1cb074dc253755d7fadef4284547ed8ba.

### 0711 src/mvdm-host/inc/vrmisc.h

vrmisc.h

Both DOS termination and unsupported-operation prototypes unchanged XP; provided by vrmisc.c. No lifecycle expansion.

Reviewed preimage SHA256 7fe62530497bd116fea990eba64ab8caf160f523f8255f6fe0f26df63b178be9. Current SHA256 7fe62530497bd116fea990eba64ab8caf160f523f8255f6fe0f26df63b178be9.

### 0712 src/mvdm-host/inc/vrmslot.h

vrmslot.h

All mailslot entrypoints, ADDRESS16 and host VR_MAILSLOT_INFO unchanged XP. Native handle distinct from16-bit guest handle; guest buffer selector/offset preserved; dynamic Name tail and list owned by original mailslot module.

Reviewed preimage SHA256 f6a457feec718e8dfee8adc5b246c10b30064c01525ff496662c8dd6f5147547. Current SHA256 f6a457feec718e8dfee8adc5b246c10b30064c01525ff496662c8dd6f5147547.

### 0713 src/mvdm-host/inc/vrnetapi.h

vrnetapi.h

All network service dispatch prototypes and null-session flag retained XP; vrnetapi implementations consume original register-level service contract. Native service availability is not inferred from declaration presence.

Reviewed preimage SHA256 4c39b46b4bb8af2b5c0a402c126da74c1ce9e4db5fed8ffd0034b85d3a52c43b. Current SHA256 4c39b46b4bb8af2b5c0a402c126da74c1ce9e4db5fed8ffd0034b85d3a52c43b.

### 0714 src/mvdm-host/inc/vrnmpipe.h

vrnmpipe.h

Complete named-pipe structures/prototypes plus host-only PrivateAsyncState attachment. vrnmpipe.c prepares at1516, completes at2108, releases at1605/1711/2146. Existing compat async owner stages data across I/O and rejects stale epochs; request remains allocated until completion cleanup. Added pointer is not sent to guest; no second queue/state introduced.

Reviewed preimage SHA256 29c7d39dd5ada63c85beb5bb5cc04183beeb4da611faea90ea78de8e9bb0e3e1. Current SHA256 29c7d39dd5ada63c85beb5bb5cc04183beeb4da611faea90ea78de8e9bb0e3e1.

### 0715 src/mvdm-host/inc/vrremote.h

vrremote.h

Complete transaction, remote API and structure-buffer packing/conversion prototypes unchanged XP. vrremote.c implements; vrnetapi calls. Input/output DWORD byte counts and explicit guest selector/offset conversion remain separate from native buffers. No private ABI change.

Reviewed preimage SHA256 d86b52f49ddda61b366e83ab5468692a03188d0c3b0ae60be69f29d5476893ed. Current SHA256 d86b52f49ddda61b366e83ab5468692a03188d0c3b0ae60be69f29d5476893ed.

### 0716 src/mvdm-host/inc/wow.h

wow.h

All original WOW types, constants, thunk/resource/message structures compared, with only already recorded original DEBUG/i386/NOLOG/missing-SDK/WIN31 exclusions. Selected WOW CCPU path and WIN31 definitions remain XP. No active NT4 declaration replacement found.

Reviewed preimage SHA256 5ea4899f9c264514236e86c848e80b34c476bdf8fb3b96c1789a1cc25e808356. Current SHA256 5ea4899f9c264514236e86c848e80b34c476bdf8fb3b96c1789a1cc25e808356.

### 0717 src/mvdm-host/inc/wowclip.h

inc/wowclip.h

Original pack(2) METAFILEPICT16, four 16-bit fields, used through WOW wdde.h and clipboard conversion. No layout replacement or pointer widening. Retain XP.

Reviewed preimage SHA256 e1ade39fd2fb085264ba6f3ca6cc44fb3cc6f384aa1b5509903e4cd86f7d08f6. Current SHA256 e1ade39fd2fb085264ba6f3ca6cc44fb3cc6f384aa1b5509903e4cd86f7d08f6.

### 0718 src/mvdm-host/inc/wowcmdlg.h

inc/wowcmdlg.h

Original pack(2) dialog payloads and API argument frames, including OPENFILENAME/FINDREPLACE/PRINTDLG. WOW precomp and common-dialog thunk consumers use these guest layouts; native dialog structures are separate. Retain XP.

Reviewed preimage SHA256 fa3f6519d37f2f1fb5266068fb6b99f670ad1e6ceb52e0604a0573442b3c617b. Current SHA256 fa3f6519d37f2f1fb5266068fb6b99f670ad1e6ceb52e0604a0573442b3c617b.

### 0719 src/mvdm-host/inc/wowcmpat.h

inc/wowcmpat.h

Original compatibility flag definitions, consumed by wow32.h and command cmdexec.c, with guest help-call use as supporting correspondence. No local numeric replacement. Retain XP.

Reviewed preimage SHA256 9bba4d5ba1c66106dba87d12e93175a1e6110bb7f725e72e4a1b058d23a464a5. Current SHA256 9bba4d5ba1c66106dba87d12e93175a1e6110bb7f725e72e4a1b058d23a464a5.

### 0720 src/mvdm-host/inc/wowcomm.h

inc/wowcomm.h

Original pack(1) COMDEB16 communication contract consumed by wucomm.h and guest wowcomm counterpart. Only absent-UNALIGNED alternative is already excluded; selected field bytes unchanged. Retain.

Reviewed preimage SHA256 5da920aee15bd03eb802d44cd81f4cfd9e7e0a38d2917f5ad90cef124e22ef2c. Current SHA256 5da920aee15bd03eb802d44cd81f4cfd9e7e0a38d2917f5ad90cef124e22ef2c.

### 0721 src/mvdm-host/inc/wowfax.h

inc/wowfax.h

Original WOWFAXINFO16/GDIINFO16 guest layout and host WOWFAXINFO retained. Actual consumers wow32fax.c/wkman.c supply _DEF_WOW32_ path. Existing DEBUG/WOWFAX16/alternate POINT branches are excluded, not silently substituted. No new layout or version debt.

Reviewed preimage SHA256 6d3342bfea24d494c523568af4c0941d610fa1fe5b4621527b8d3f51ce85d57b. Current SHA256 6d3342bfea24d494c523568af4c0941d610fa1fe5b4621527b8d3f51ce85d57b.

### 0722 src/mvdm-host/inc/wowgdi.h

inc/wowgdi.h

Original pack(2) complete GDI argument frames and ordinals used by WOW precomp/GDI thunk family. Shared guest/native handles remain distinct typed conversions in consumer; header has no new adaptation. Retain XP.

Reviewed preimage SHA256 bab6fba3fd0540331cfeb0f20c12ee5d4b3d69eb060df63b58424008226195b8. Current SHA256 bab6fba3fd0540331cfeb0f20c12ee5d4b3d69eb060df63b58424008226195b8.

### 0723 src/mvdm-host/inc/wowinfo.h

inc/wowinfo.h

Original pack(2) WOWINFO startup record, counted sizes, drive and WOWEXEC message IDs. Production WOW precomp supplies UNALIGNED. Host pointers in this record remain x86 host-facing, not widened transport fields. Retain original selected declarations.

Reviewed preimage SHA256 bfe1f2b7c266a336675b392c821d569fa1ae8eea16a8749647b33b061dcabe58. Current SHA256 bfe1f2b7c266a336675b392c821d569fa1ae8eea16a8749647b33b061dcabe58.

### 0724 src/mvdm-host/inc/wowkbd.h

inc/wowkbd.h

Original pack(2) keyboard translation and mapping frames. Only NULLSTRUCT empty argument alternative excluded; real arguments remain unchanged. WOW keyboard thunk consumes these through precomp. Retain.

Reviewed preimage SHA256 43341b91ae2536b21a6f099f87fbc1c9db051b4e203bf466cdbbdb79c8ab3361. Current SHA256 43341b91ae2536b21a6f099f87fbc1c9db051b4e203bf466cdbbdb79c8ab3361.

### 0725 src/mvdm-host/inc/wowkrn.h

inc/wowkrn.h

Original kernel argument frames/ordinals retained, including file/profile/task and Win32 bridge operations. All observed changes are previously excluded NULLSTRUCT bodies, not changed active ABI. Actual kernel thunk family includes through precomp. Retain.

Reviewed preimage SHA256 c9216f032b3814837e0165636f301761740ef07769bb30db4a0354a25b1cbc37. Current SHA256 c9216f032b3814837e0165636f301761740ef07769bb30db4a0354a25b1cbc37.

### 0726 src/mvdm-host/inc/wowmmcb.h

inc/wowmmcb.h

Original callback argument/data records, ring count and multimedia IRQ identifiers. Guest mmsystem/thunks.h and host precomp share this contract; callback address stays DWORD16:16. Missing-UNALIGNED branch alone excluded. No new delivery/lifetime policy inserted here. Retain.

Reviewed preimage SHA256 3830c1c7e289f302237b4aa58af130fdd690067c6a02c82a3501b4f71ec4aef5. Current SHA256 3830c1c7e289f302237b4aa58af130fdd690067c6a02c82a3501b4f71ec4aef5.

### 0727 src/mvdm-host/inc/wowmmed.h

inc/wowmmed.h

Original packed MCI/wave/MIDI/MMIO payloads and argument frames. Actual WOW precomp includes MMSYSTEM first; fallback FOURCC/LPARAM and NULLSTRUCT alternatives are excluded. Guest payload is not a modern host pointer structure. Retain selected XP layout.

Reviewed preimage SHA256 b1dfa29bcf7d98c437574bced8def61c7311cc2d390761fe54dd686982cf05a0. Current SHA256 b1dfa29bcf7d98c437574bced8def61c7311cc2d390761fe54dd686982cf05a0.

### 0728 src/mvdm-host/inc/wowshell.h

inc/wowshell.h

Original pack(2) registry/shell/drag/drop/drive API frames including XP shell expansion. Actual shell thunk family consumes through precomp. No stale NT4 subset or parameter substitution found. Retain XP.

Reviewed preimage SHA256 268597ace089feab76800031029f9f0b8a291d1326f8183bd77fc9c2fa8f1256. Current SHA256 268597ace089feab76800031029f9f0b8a291d1326f8183bd77fc9c2fa8f1256.

### 0729 src/mvdm-host/inc/wowsnd.h

inc/wowsnd.h

Original legacy sound argument frames and IDs retained, NULLSTRUCT alternatives excluded. This header does not implement modern waveform transport; it remains the existing sound thunk's guest ABI. Retain.

Reviewed preimage SHA256 ec2692b99c88cc8b688859533a439328540b84bd7b8e904f50a2a9a5378d76aa. Current SHA256 ec2692b99c88cc8b688859533a439328540b84bd7b8e904f50a2a9a5378d76aa.

### 0730 src/mvdm-host/inc/wowth.h

inc/wowth.h

Original pack(2) CLASSFIRST16/CLASSNEXT16 VPVOID frames and ordinals used by ToolHelp thunk through precomp. No pointer-width conversion in header. Retain XP.

Reviewed preimage SHA256 2649f28266a5a77ce863e0e1b5bb106f51399057811273ddcd32a6254ec72d6f. Current SHA256 2649f28266a5a77ce863e0e1b5bb106f51399057811273ddcd32a6254ec72d6f.

### 0731 src/mvdm-host/inc/wowusr.h

inc/wowusr.h

Original complete USER argument family, pack(2), IDs and selected field declarations preserved. Existing NULLSTRUCT exclusions do not change active USER frame layouts. Actual USER thunk consumers use precomp. Journal record/replay support is a separately approved unsupported implementation boundary, not justification to remove these original declarations. Retain.

Reviewed preimage SHA256 baf91004340ac74b9ac606bcd4e4ecc2804b2367b1ad1896c0b912d8e2add9fd. Current SHA256 baf91004340ac74b9ac606bcd4e4ecc2804b2367b1ad1896c0b912d8e2add9fd.

### 0732 src/mvdm-host/inc/wowwife.h

inc/wowwife.h

Original EUDC/miscellaneous identifiers and packed MISCGETEUDCLEADBYTERANGE16 used directly by wwmman.c/wowtbl.c. No new private replacement structure. Retain XP.

Reviewed preimage SHA256 109460935615eaa0028aa4ca1cc5b604625ff2cb9b2be7ac3cabb1098cd22f24. Current SHA256 109460935615eaa0028aa4ca1cc5b604625ff2cb9b2be7ac3cabb1098cd22f24.

### 0733 src/mvdm-host/inc/wowwsock.h

inc/wowwsock.h

Original pack(1) socket data and argument structures consumed by winsockp.h. Guest socket/VP fields remain original 16/32-bit representations; native Winsock conversions reside in consumer. Retain XP.

Reviewed preimage SHA256 0089e537b33edd547dc70f6be1cceb5513c5f78f4b6d140e8ab4105d2332c313. Current SHA256 0089e537b33edd547dc70f6be1cceb5513c5f78f4b6d140e8ab4105d2332c313.

### 0734 src/mvdm-host/inc/xmsexp.h

inc/xmsexp.h

Original XMSInit/XMSDispatch declarations and ExtMemSA shared allocation-domain handle. Actual consumers xms.486, dpmimemr.c and nt_bop.c agree. Retain XP.

Reviewed preimage SHA256 35430928b1adb30a8061bf754d38249633b94b858717b59f92f360e2494f0289. Current SHA256 35430928b1adb30a8061bf754d38249633b94b858717b59f92f360e2494f0289.

### 0735 src/mvdm-host/inc/xmssvc.h

inc/xmssvc.h

Original XMS service numbers 00–0B and LASTSVC0C, consumed by xmsdisp/xmsa20/xmsblock/xmsmisc and original HIMEM contract. No additional service renumbering or duplicate dispatch. Retain XP.

Reviewed preimage SHA256 da6334e9a31f5d929d9405523a529632e9bcf6022bca4257774fd64cb765fca5. Current SHA256 da6334e9a31f5d929d9405523a529632e9bcf6022bca4257774fd64cb765fca5.

### 0736 src/mvdm-host/oemuni/file.c

oemuni/file.c

Original file/volume/current-directory/computer-name OEM wrappers plus established DBCS repairs. Actual DEM/COMMAND/WOW consumers require OEM byte capacities/results, not WCHAR counts. Current corrections retain native/RTL conversion providers, validate output capacity and propagate conversion failure; S23 real-original-versus-current fixture evidence remains applicable. No new migration defect found.

Reviewed preimage SHA256 19e783db935a604901cc070db6f87636204c2b46f723b2059c682dd8af65aa88. Current SHA256 19e783db935a604901cc070db6f87636204c2b46f723b2059c682dd8af65aa88.

### 0737 src/mvdm-host/oemuni/oem.h

oemuni/oem.h

Original InitOemString and BaseSetLastNTError macros bind RTL string initialization and status conversion; used by both OEM translation units. Retain exact XP.

Reviewed preimage SHA256 e08155e3afde8fde6b8af8f499476846ba7104e16d95c8e3e0b69aa81101e4f2. Current SHA256 e08155e3afde8fde6b8af8f499476846ba7104e16d95c8e3e0b69aa81101e4f2.

### 0738 src/mvdm-host/oemuni/process.c

oemuni/process.c

Original process/path/environment wrapper family plus established SearchPath/GetShortPath/GetEnvironment/ExpandEnvironment OEM byte and ownership corrections. Rechecked queried Unicode capacity before allocation, growth failure, required OEM size, optional filename offset, finally cleanup and borrowed Value.Buffer reset. Original CreateProcessOem excluded branch stays governed by its existing scope; not a newly invented exclusion. Actual COMMAND/PIF/DEM/WOW consumers preserve OEM policy. Retain documented corrections, no new patch.

Reviewed preimage SHA256 d244b7d086c35c5d48877d3540aea540ce413d408cd646d133626857b72d5c9d. Current SHA256 d244b7d086c35c5d48877d3540aea540ce413d408cd646d133626857b72d5c9d.

### 0739 src/mvdm-host/softpc.new/base/bios/bios.c

softpc.new/base/bios/bios.c

Original BIOS BOP table and selected NTVDM/CPU40/provider entries preserved. Diff consists of established unsupported original conditions replaced by errors with original line extents; no active BOP IDs moved or substituted. Actual CCPU dispatch continues through table to original device/host providers. Retain selected XP code.

Reviewed preimage SHA256 4a4a192a5264c0278d99aa208fe403de8ada0487504e08f76f85565dc1f4c6b5. Current SHA256 4a4a192a5264c0278d99aa208fe403de8ada0487504e08f76f85565dc1f4c6b5.

### 0740 src/mvdm-host/softpc.new/base/bios/build_id.c

softpc.new/base/bios/build_id.c

Original Get_build_id writes Base$ through existing write_intel_byte_string, supplies BUILD_ID_CODE and AX result. This is guest-visible SoftPC module information, not the product release manifest; no renaming/version change warranted. Retain XP.

Reviewed preimage SHA256 b1baf16037375ad8618e91e354b5136c85cca46b457179bbbd03557b129fa341. Current SHA256 b1baf16037375ad8618e91e354b5136c85cca46b457179bbbd03557b129fa341.

### 0741 src/mvdm-host/softpc.new/base/bios/cmos_bis.c

softpc.new/base/bios/cmos_bis.c

Original selected NTVDM contents; only SEGMENTATION and non-NTVDM set_tod are explicitly excluded. NTVDM time provider remains in existing RTC/host path; not a missing function to emulate separately. Retain.

Reviewed preimage SHA256 3452ee1e7e43ef2716986e5d216ed42115d00daae05a156dec62b43ed42ac8cc. Current SHA256 3452ee1e7e43ef2716986e5d216ed42115d00daae05a156dec62b43ed42ac8cc.

### 0742 src/mvdm-host/softpc.new/base/bios/cntlbop.c

bios/cntlbop.c

All selected source equals XP after existing exclusions. control_bop checks AH host type, walks sentinel-terminated table and returns ERR_NO_FUNCTION/ERR_WRONG_HOST rather than arbitrary index dispatch. bios.c BOP FF calls it; nt_bop.c owns host table. SECURE/RUNUX/terminal/non-NTVDM branches remain unselected.

Reviewed preimage SHA256 0eff8401e4337d7bd653de29c564997110010f1aab886382688b6cff736c16ea. Current SHA256 0eff8401e4337d7bd653de29c564997110010f1aab886382688b6cff736c16ea.

### 0743 src/mvdm-host/softpc.new/base/bios/emm_fncs.c

bios/emm_fncs.c

Complete selected EMS implementation is XP after exclusions, matching S23 final hash. BIOS BOP67 owns register-dispatched services, NTVDM map-register behavior and EMS allocation/map/restore/transfer operations. Reuse S23 complete-file review rather than re-deriving 60KB unchanged algorithms. SUN/NEC/A2CPU/debug/non-NTVDM arms remain excluded. No native SDK structure migration hidden in selected code.

Reviewed preimage SHA256 de81527d8d1314a1917cbfa4fafe88df132f93996fd275cbcc5ca6b4d8b4684a. Current SHA256 de81527d8d1314a1917cbfa4fafe88df132f93996fd275cbcc5ca6b4d8b4684a.

### 0744 src/mvdm-host/softpc.new/base/bios/equipmnt.c

bios/equipmnt.c

Selected XP body reads equipment word through SAS and returns AX; BIOS BOP11 actual consumer. Only unsupported Mac segmentation include excluded.

Reviewed preimage SHA256 8c176a62fcbb3d500067ee8c9883dca7a7a68319a4486a70f39444d4050b9a10. Current SHA256 8c176a62fcbb3d500067ee8c9883dca7a7a68319a4486a70f39444d4050b9a10.

### 0745 src/mvdm-host/softpc.new/base/bios/ill_bop.c

bios/ill_bop.c

Selected retail illegal_bop body intentionally empty as XP; debug/monitor branches are excluded. No invented host exception or altered unsupported-BOP policy.

Reviewed preimage SHA256 56effcaf29baaab5423f5654a65cf29af850dd8c5bb2ccb763eac22809b0b1e8. Current SHA256 56effcaf29baaab5423f5654a65cf29af850dd8c5bb2ccb763eac22809b0b1e8.

### 0746 src/mvdm-host/softpc.new/base/bios/mem_size.c

bios/mem_size.c

Selected XP SAS MEMORY_VAR word load to AX; BIOS BOP12. Guest word width retained, not native system memory query.

Reviewed preimage SHA256 d498fee0e5045ad07813556a3afa5e920e8568307c3de4525c7540b1592f364e. Current SHA256 d498fee0e5045ad07813556a3afa5e920e8568307c3de4525c7540b1592f364e.

### 0747 src/mvdm-host/softpc.new/base/bios/reset.c

bios/reset.c

Only two selected residual guard extensions for CPU40 prevent applying HOST_BOP_IP_FUDGE to BIOS shutdown09/0A continuation targets. Original guest BIOS_DATA contract and CCPU pre-advanced BOP IP prove target-2 is wrong; S23 complete reset-file review reused. No guest rebuild or alternate reset state machine.

Reviewed preimage SHA256 fead79f5340dabaaafb96eaa240b7a3bde6e5f2bce76d9ab0ab312540921f976. Current SHA256 fead79f5340dabaaafb96eaa240b7a3bde6e5f2bce76d9ab0ab312540921f976.

### 0748 src/mvdm-host/softpc.new/base/bios/rom_basc.c

bios/rom_basc.c

Selected XP rom_basic calls existing host_error for unavailable ROM BASIC; BIOS BOP18. No Microsoft runtime interface replacement.

Reviewed preimage SHA256 5b03ffa5ba2ecb77f60c7f01d61a6ca96029c838d2b92ffcfba5cf00ee098c87. Current SHA256 5b03ffa5ba2ecb77f60c7f01d61a6ca96029c838d2b92ffcfba5cf00ee098c87.

### 0749 src/mvdm-host/softpc.new/base/bios/rtc_bios.c

bios/rtc_bios.c

Selected NTVDM/non-MONITOR RTC handler unchanged: CMOS C/B read, periodic countdown and alarm reentry preserve CS/IP, slave then master EOI uses command ports. BIOS BOP70 actual consumer. No new callback lifetime.

Reviewed preimage SHA256 d49e41d96a20186acda4b96307171e66c52d8deb0827cd98e8be6c7c2ae21ffe. Current SHA256 d49e41d96a20186acda4b96307171e66c52d8deb0827cd98e8be6c7c2ae21ffe.

### 0750 src/mvdm-host/softpc.new/base/bios/slave_bs.c

bios/slave_bs.c

D11/re_direct/int_287 read PIC status, mask offending line and EOI. Retained D11 correction sends slave EOI to A0 command, not A1 mask. Original ICA provider proves differing semantics; existing actual-object baseline failed15/fixed74 witness reused. BIOS BOP72–74/76–77 call D11.

Reviewed preimage SHA256 19480040a8069405bbae1da75f74aa34d09513f592b5379d26fc3f25dbaa2da7. Current SHA256 19480040a8069405bbae1da75f74aa34d09513f592b5379d26fc3f25dbaa2da7.

### 0751 src/mvdm-host/softpc.new/base/bios/tape_io.c

bios/tape_io.c

INT15 selected PM/CPU40 handler retains original CMOS memory query, move-block, A20 handling, PIC setup and configuration response. Only descriptor-limit output declaration changed to sys_addr*, matching full-width actual provider and local storage. Legacy CPU30/Japan/monitor variants excluded. No truncating 16-bit descriptor substitute.

Reviewed preimage SHA256 ebc807aa2aafdc6ca2ef8b52eb133d8d4152d1a63f34f5d0eeed8f6ce537e737. Current SHA256 ebc807aa2aafdc6ca2ef8b52eb133d8d4152d1a63f34f5d0eeed8f6ce537e737.

### 0752 src/mvdm-host/softpc.new/base/bios/virtual.c

bios/virtual.c

Existing NIDDB create/delete/swap lifecycle reviewed against approved S23 proof: free pointer table on child allocation rollback; validate ID/table before same-ID early return; fail via existing noreturn broken-owner boundary. Actual swap_NIDDB dereferences table, delete frees/clears it. No fallback VM or extra state owner.

Reviewed preimage SHA256 de13df314c11892996f3103cf70c75ad4edb6564a4ad345a3aa413a698d0a2aa. Current SHA256 de13df314c11892996f3103cf70c75ad4edb6564a4ad345a3aa413a698d0a2aa.

### 0753 src/mvdm-host/softpc.new/base/ccpu386/aaa.c

ccpu386/aaa.c

XP byte-identical decimal adjust: AL low nibble/AF condition, AX/AH correction, CF/AF and AL mask; only original optional undefined-flag block. c_main dispatch calls AAA.

Reviewed preimage SHA256 beaa8a8d2254d416ddad0745c24a92719854f5cd81946ff59f5123584ef4ea80. Current SHA256 beaa8a8d2254d416ddad0745c24a92719854f5cd81946ff59f5123584ef4ea80.

### 0754 src/mvdm-host/softpc.new/base/ccpu386/aaa.h

ccpu386/aaa.h

XP byte-identical no-argument IMPORT prototype matches body and CPU dispatch.

Reviewed preimage SHA256 8ea0998de6fb2c1f4f029715bac3531053149b252f673e527055446fd613dca9. Current SHA256 8ea0998de6fb2c1f4f029715bac3531053149b252f673e527055446fd613dca9.

### 0755 src/mvdm-host/softpc.new/base/ccpu386/aad.c

ccpu386/aad.c

XP byte-identical immediate-radix combine AH*operand+AL with byte truncation, AH clear, ZF/SF/PF update. c_main selects original function pointer. No host ABI.

Reviewed preimage SHA256 416dc004e0ee4fa4062b2024e834a57af6276c991711f05b98fc5c99413e87e6. Current SHA256 416dc004e0ee4fa4062b2024e834a57af6276c991711f05b98fc5c99413e87e6.

### 0756 src/mvdm-host/softpc.new/base/ccpu386/aad.h

ccpu386/aad.h

XP byte-identical IU32 immediate parameter agrees with decoder operand representation and body.

Reviewed preimage SHA256 2dc9fad56d289d034a72d467e71026f3afd2a2edc51f30b95ba04f8d33a48171. Current SHA256 2dc9fad56d289d034a72d467e71026f3afd2a2edc51f30b95ba04f8d33a48171.

### 0757 src/mvdm-host/softpc.new/base/ccpu386/aam.c

ccpu386/aam.c

XP byte-identical immediate-radix quotient/remainder. Zero divisor goes to original Int0 CPU exception provider before division; existing exception dispatch determines nonlocal flow, not a host divide workaround.

Reviewed preimage SHA256 541458f143ac6f1a147a53280568f119afdee72f0267928e3329524dbbf6f88d. Current SHA256 541458f143ac6f1a147a53280568f119afdee72f0267928e3329524dbbf6f88d.

### 0758 src/mvdm-host/softpc.new/base/ccpu386/aam.h

ccpu386/aam.h

XP byte-identical one-IU32 operand declaration matches decoder and implementation.

Reviewed preimage SHA256 cc280da89241cf91ab0ae6c4335cb76efa53f6ae75e96aa21315a94f6f932562. Current SHA256 cc280da89241cf91ab0ae6c4335cb76efa53f6ae75e96aa21315a94f6f932562.

### 0759 src/mvdm-host/softpc.new/base/ccpu386/aas.c

ccpu386/aas.c

XP byte-identical decimal subtraction adjustment and original defined/undefined FLAGS treatment; direct c_main AAS consumer.

Reviewed preimage SHA256 aaa811b7a27567c8f19ab3d35a502e788723d388c26af8778e0377e46be424c4. Current SHA256 aaa811b7a27567c8f19ab3d35a502e788723d388c26af8778e0377e46be424c4.

### 0760 src/mvdm-host/softpc.new/base/ccpu386/aas.h

ccpu386/aas.h

XP byte-identical no-argument prototype, no calling-convention seam.

Reviewed preimage SHA256 f92e89d56702837c64a4633a4c0578cc51c33378030ee274664302a745cf04e4. Current SHA256 f92e89d56702837c64a4633a4c0578cc51c33378030ee274664302a745cf04e4.

### 0761 src/mvdm-host/softpc.new/base/ccpu386/adc.c

ccpu386/adc.c

XP byte-identical generic 8/16/32 arithmetic over IU32 operands, carry-in and result mask, OF/CF/PF/ZF/SF/AF calculation; decoder supplies operand size. No native pointer-as-register ambiguity.

Reviewed preimage SHA256 18292188f126e1122262543f186bd2c19b8e4078733a87298d27ea13b7f7b5a0. Current SHA256 18292188f126e1122262543f186bd2c19b8e4078733a87298d27ea13b7f7b5a0.

### 0762 src/mvdm-host/softpc.new/base/ccpu386/adc.h

ccpu386/adc.h

XP byte-identical IU32* result plus IU32 operand and IUM8 width contract matches c_main instp32328 and body.

Reviewed preimage SHA256 a9fa46887b2cd22dd99af4b67ff76c02473afeca861ac172211f26414dc72f2b. Current SHA256 a9fa46887b2cd22dd99af4b67ff76c02473afeca861ac172211f26414dc72f2b.

### 0763 src/mvdm-host/softpc.new/base/ccpu386/add.c

ccpu386/add.c

XP byte-identical width-masked sum and original carry/overflow/auxiliary/parity flags. Real c_main opcode cases select ADD; no modern-system adaptation needed.

Reviewed preimage SHA256 03805cd9b1ab9e55618cdaecd09f63d63ce0d8c217c00e44d72375cf2eebd576. Current SHA256 03805cd9b1ab9e55618cdaecd09f63d63ce0d8c217c00e44d72375cf2eebd576.

### 0764 src/mvdm-host/softpc.new/base/ccpu386/add.h

ccpu386/add.h

XP byte-identical three-parameter declaration matches function-pointer dispatch.

Reviewed preimage SHA256 064cb3d3c190949fb0823151a1548d478f6ca26c8735307caa00381448b49add. Current SHA256 064cb3d3c190949fb0823151a1548d478f6ca26c8735307caa00381448b49add.

### 0765 src/mvdm-host/softpc.new/base/ccpu386/and.c

ccpu386/and.c

XP byte-identical logical result and CF/OF/AF clear, parity/zero/sign update; selected decoder already loads width-bounded operands. No extra masking or host-specific variant introduced.

Reviewed preimage SHA256 2ee7ccd0381840886a16b939965da42482a081bce097a8888a5833738501515e. Current SHA256 2ee7ccd0381840886a16b939965da42482a081bce097a8888a5833738501515e.

### 0766 src/mvdm-host/softpc.new/base/ccpu386/and.h

ccpu386/and.h

XP byte-identical result/operand/width prototype; same native compiler ABI as original CCPU implementation.

Reviewed preimage SHA256 66beab5349153831a0796330e8d15405a5b447f1fe4e536476ca49063c4bce3e. Current SHA256 66beab5349153831a0796330e8d15405a5b447f1fe4e536476ca49063c4bce3e.

### 0767 src/mvdm-host/softpc.new/base/ccpu386/arpl.c

arpl.c

Original ARPL compares selector RPLs, updates destination and ZF. c_main dispatch supplies decoded operands; no host API/ABI replacement. Retain XP.

Reviewed preimage SHA256 34da8b307913bbc70eb9191351948960012bd98529fcdf7ae1b10479a5fdc5f8. Current SHA256 34da8b307913bbc70eb9191351948960012bd98529fcdf7ae1b10479a5fdc5f8.

### 0768 src/mvdm-host/softpc.new/base/ccpu386/arpl.h

arpl.h

Original two-operand pointer/value declaration matches definition and c_main caller. Retain XP.

Reviewed preimage SHA256 e3c811a9e3a515618f534c778486b3c9c10c3a3e2b374dec5e220266651c27e4. Current SHA256 e3c811a9e3a515618f534c778486b3c9c10c3a3e2b374dec5e220266651c27e4.

### 0769 src/mvdm-host/softpc.new/base/ccpu386/bound.c

bound.c

Original selected ANSI BOUND sign-extends16-bit bounds and raises Int5 on outside range; c_main passes16/32 widths. Only obsolete non-ANSI declaration branch excluded. Retain selected XP.

Reviewed preimage SHA256 06f43d6d1a874a048b1ec8520a214e4302bdb8d65cc59cc814442d6964dfa046. Current SHA256 06f43d6d1a874a048b1ec8520a214e4302bdb8d65cc59cc814442d6964dfa046.

### 0770 src/mvdm-host/softpc.new/base/ccpu386/bound.h

bound.h

Original bound array/value/width declaration matches ANSI function and decoder. Retain XP.

Reviewed preimage SHA256 3265a278bf7c0a6372f94e7a7bf0391e14b41ea940765fce311e61399994b3f2. Current SHA256 3265a278bf7c0a6372f94e7a7bf0391e14b41ea940765fce311e61399994b3f2.

### 0771 src/mvdm-host/softpc.new/base/ccpu386/bsf.c

bsf.c

Original forward bit scan leaves destination untouched for zero with ZF set, otherwise supplies first-bit index. c_main supplies bounded decoded operand. Retain XP.

Reviewed preimage SHA256 47d26b22620dfe41980a07ba577e3eb42b0e163bffb5b5a7e85a15265a81c735. Current SHA256 47d26b22620dfe41980a07ba577e3eb42b0e163bffb5b5a7e85a15265a81c735.

### 0772 src/mvdm-host/softpc.new/base/ccpu386/bsf.h

bsf.h

Original output-pointer/input signature consistent with decoder. Retain XP.

Reviewed preimage SHA256 55b6220eeb7e9cd2d64c79465671f766460f2f44e63a35e091bfd02c65350e69. Current SHA256 55b6220eeb7e9cd2d64c79465671f766460f2f44e63a35e091bfd02c65350e69.

### 0773 src/mvdm-host/softpc.new/base/ccpu386/bsr.c

bsr.c

Original reverse bit scan consumes operand width, sets ZF for zero and scans from width's top bit. Retain XP interpreter helper.

Reviewed preimage SHA256 752953dac1f4600838f7a7817cdb59b8cb12a6bfd60dd27b755830fef4c83946. Current SHA256 752953dac1f4600838f7a7817cdb59b8cb12a6bfd60dd27b755830fef4c83946.

### 0774 src/mvdm-host/softpc.new/base/ccpu386/bsr.h

bsr.h

Original three-argument declaration matches reverse scan implementation and interpreter operation dispatch. Retain XP.

Reviewed preimage SHA256 f0c66d74b63d6935242be96f7d20ef8f9eff01aae839de95dad663dbe2cab6bb. Current SHA256 f0c66d74b63d6935242be96f7d20ef8f9eff01aae839de95dad663dbe2cab6bb.

### 0775 src/mvdm-host/softpc.new/base/ccpu386/bswap.c

bswap.c

SPC486-only implementation is excluded under the retained SPC386 product profile; no selected function was removed. Current generated production flags explicitly select SPC386/CPU_40_STYLE/CCPU, not SPC486. Do not introduce a486 feature under this migration review. Retain scope.

Reviewed preimage SHA256 a20bbc555a7d6b6e96ef0944303a5ab5bad11bede83a5659ac422a380dbade84. Current SHA256 a20bbc555a7d6b6e96ef0944303a5ab5bad11bede83a5659ac422a380dbade84.

### 0776 src/mvdm-host/softpc.new/base/ccpu386/bswap.h

bswap.h

Original declaration preserved despite unsupported implementation branch; declarations alone do not force feature enablement or justify deletion. Retain XP.

Reviewed preimage SHA256 4a1bb3a76f038b8f0d3c42eea1094da2479069cf85920c164e25b4142e1e62be. Current SHA256 4a1bb3a76f038b8f0d3c42eea1094da2479069cf85920c164e25b4142e1e62be.

### 0777 src/mvdm-host/softpc.new/base/ccpu386/bt.c

bt.c

Original modulo-width bit mask and CF output. Decoded memory addressing handled by caller; helper receives selected operand. Retain XP.

Reviewed preimage SHA256 e767bfa446dd7ae8a16a5e15e903ca76f5d2b292e6e64962255b9264b2299d36. Current SHA256 e767bfa446dd7ae8a16a5e15e903ca76f5d2b292e6e64962255b9264b2299d36.

### 0778 src/mvdm-host/softpc.new/base/ccpu386/bt.h

bt.h

Original value/value/width declaration matches bit test helper. Retain XP.

Reviewed preimage SHA256 568780d16bf957b78c9a4944b50bf33c07dd0ab67edc32a8ad05bb0332d3405a. Current SHA256 568780d16bf957b78c9a4944b50bf33c07dd0ab67edc32a8ad05bb0332d3405a.

### 0779 src/mvdm-host/softpc.new/base/ccpu386/btc.c

btc.c

Original CF from prior bit then toggle destination, modulo width. Retain XP.

Reviewed preimage SHA256 25d93cb660a3179dd81449b9abbc90a09438443c2a26e068c433313a04ba52bb. Current SHA256 25d93cb660a3179dd81449b9abbc90a09438443c2a26e068c433313a04ba52bb.

### 0780 src/mvdm-host/softpc.new/base/ccpu386/btc.h

btc.h

Original pointer/value/width declaration matches definition and operation dispatch. Retain XP.

Reviewed preimage SHA256 415e7da2bb2878c2eb83fd782015da3c9584a952f25ba95f5ff7857423914562. Current SHA256 415e7da2bb2878c2eb83fd782015da3c9584a952f25ba95f5ff7857423914562.

### 0781 src/mvdm-host/softpc.new/base/ccpu386/btr.c

btr.c

Original CF from prior bit then reset destination. Retain XP.

Reviewed preimage SHA256 3a55db91b101e9551becbafb771fecf1a69ae98eecbfb5d2a6900f7a2b4cec9d. Current SHA256 3a55db91b101e9551becbafb771fecf1a69ae98eecbfb5d2a6900f7a2b4cec9d.

### 0782 src/mvdm-host/softpc.new/base/ccpu386/btr.h

btr.h

Original pointer/value/width declaration matches bit reset definition. Retain XP.

Reviewed preimage SHA256 06956a95ffb32254a5b94475bf169dc2c0867940769be750ac348281d46bc782. Current SHA256 06956a95ffb32254a5b94475bf169dc2c0867940769be750ac348281d46bc782.

### 0783 src/mvdm-host/softpc.new/base/ccpu386/bts.c

bts.c

Original CF from prior bit then set destination. Retain XP.

Reviewed preimage SHA256 fffe71a551f9c01a609d3014b3c76dac14d23b48e21f9c1d3b06e50afb575083. Current SHA256 fffe71a551f9c01a609d3014b3c76dac14d23b48e21f9c1d3b06e50afb575083.

### 0784 src/mvdm-host/softpc.new/base/ccpu386/bts.h

bts.h

Original pointer/value/width declaration matches bit set definition. Retain XP.

Reviewed preimage SHA256 95a3e1e9e2f8ba873cafb98a94bb23961d8d3436f2a2d1e58119dd6626eeb028. Current SHA256 95a3e1e9e2f8ba873cafb98a94bb23961d8d3436f2a2d1e58119dd6626eeb028.

### 0785 src/mvdm-host/softpc.new/base/ccpu386/c_addr.c

c_addr.c

Original addressing tables, address_add, d_mem ModRM/SIB/displacement/default-segment decoding and limit_check retained. Actual interpreter passes decoded memory operands; segment faults use existing SF/GP providers. Real/v86 limit behavior remains controlled by original TAKE_REAL_MODE_LIMIT_FAULT condition, not a new modern-host policy. Retain XP.

Reviewed preimage SHA256 a27e379750ac865bde13594bc7465b8020c656dddff278d938bfe919999b243d. Current SHA256 a27e379750ac865bde13594bc7465b8020c656dddff278d938bfe919999b243d.

### 0786 src/mvdm-host/softpc.new/base/ccpu386/c_addr.h

c_addr.h

Original address_add/d_mem/limit_check signatures agree with implementation and internal CCPU consumers. Retain XP.

Reviewed preimage SHA256 fa410d8325caef67f20fbe09e38fcb848db56472e483b6574cbdf66771637cb7. Current SHA256 fa410d8325caef67f20fbe09e38fcb848db56472e483b6574cbdf66771637cb7.

### 0787 src/mvdm-host/softpc.new/base/ccpu386/c_bsic.c

c_bsic.c

Original descriptor class, shift OF, FLAGS/EFLAGS, descriptor read and selector bounds algorithms remain. Necessary ccpu_read_descriptor_fields calls original fault-aware read_descriptor_linear once and projects base/limit/access to scalar ABI. Actual mvdm_dpmi_binding registers it for compat CPU access; no descriptor algorithm copied. Preserve existing architecture boundary and excluded profiles.

Reviewed preimage SHA256 1bd17ed11bc57427da03aa43cdbee5c8d84265ff7b0bd0bb39b4e1816ff9d0a2. Current SHA256 1bd17ed11bc57427da03aa43cdbee5c8d84265ff7b0bd0bb39b4e1816ff9d0a2.

### 0788 src/mvdm-host/softpc.new/base/ccpu386/c_bsic.h

c_bsic.h

Original descriptors/selectors/FLAGS declarations plus exact IU32 c_getEFLAGS prototype. Actual internal pushf/c_intr/c_tsksw callers do not receive cpu4gen.h's external declaration. S23 actual original-header compilation produced C4013; current prototype fixes concrete declaration contract. Retain existing minimal declaration.

Reviewed preimage SHA256 c5ad4c2635548c1ec3440618f53f9827fdce257a901ed216dbeda3f7bfffce15. Current SHA256 c5ad4c2635548c1ec3440618f53f9827fdce257a901ed216dbeda3f7bfffce15.

### 0789 src/mvdm-host/softpc.new/base/ccpu386/c_debug.c

c_debug.c

Original breakpoint setup, address overlap and DR6 status algorithms plus pending-event latch set only at actual enabled data/instruction matches. Real c_main consumers deliver new events independently of sticky DR6, clear on continuation/reset and cancel faulted instruction matches. Original-status-only repeated-trap defect and actual-object tests are recorded by S23; retain latch, no second dispatcher.

Reviewed preimage SHA256 cf9871f6164616c27edf882ace815673b944633a5d8b4b4e857efe3918a211dd. Current SHA256 cf9871f6164616c27edf882ace815673b944633a5d8b4b4e857efe3918a211dd.

### 0790 src/mvdm-host/softpc.new/base/ccpu386/c_debug.h

c_debug.h

Original debug constants and functions plus declaration of that single latch. Matches c_debug definition and c_main/c_tsksw consumers. Retain required declaration; #line is bookkeeping, not independent necessity.

Reviewed preimage SHA256 4403cf357ff796b913158b5c0cad4b531e5df9e067102a924ebc5b382cfda52e. Current SHA256 4403cf357ff796b913158b5c0cad4b531e5df9e067102a924ebc5b382cfda52e.

### 0791 src/mvdm-host/softpc.new/base/ccpu386/c_div64.c

c_div64.c

Original signed/unsigned64-by32 software division, quotient/remainder storage and neg64 reuse. Actual idiv.c:151 and div.c:150 call these helpers after their instruction-level validation. No native Win32 long-width or runtime ABI substituted. Retain XP.

Reviewed preimage SHA256 d30048e16462a7e44a6546d2ec8c8eb8280baf77353ad62b0f863f3573cbd8ba. Current SHA256 d30048e16462a7e44a6546d2ec8c8eb8280baf77353ad62b0f863f3573cbd8ba.

### 0792 src/mvdm-host/softpc.new/base/ccpu386/c_div64.h

c_div64.h

Both signed/unsigned divide high/low/rem pointer declarations match XP and c_div64 providers. IU32/IS32 selected CPU widths, no native64 pointer conflation. No change.

Reviewed preimage SHA256 250951ec4e7ca61eaffe85a6286fd650a15ae40a75279278d8d36a0304c746ea. Current SHA256 250951ec4e7ca61eaffe85a6286fd650a15ae40a75279278d8d36a0304c746ea.

### 0793 src/mvdm-host/softpc.new/base/ccpu386/c_getset.c

c_getset.c

Entire PIG state/NPX comparison unit remains under original excluded PIG arm. No selected product implementation lost; no new exclusion.

Reviewed preimage SHA256 c85f95bb6ced42904cdb92c22ec45c1e366826d49e29874f37de3809bcebf338. Current SHA256 c85f95bb6ced42904cdb92c22ec45c1e366826d49e29874f37de3809bcebf338.

### 0794 src/mvdm-host/softpc.new/base/ccpu386/c_intr.c

c_intr.c

Complete interrupt/gate/frame dispatch retained XP outside existing PIG/timer/real-mode-limit exclusions. DPMI refusal enters this original guest owner, rather than bypassing guest IDT. S23 P25 evidence retained. No new repair.

Reviewed preimage SHA256 34518007a37825b6675611cedc7b765ff393138f7d3abdac44fc0d54876960ac. Current SHA256 34518007a37825b6675611cedc7b765ff393138f7d3abdac44fc0d54876960ac.

### 0795 src/mvdm-host/softpc.new/base/ccpu386/c_intr.h

c_intr.h

Complete interrupt constants/types and dispatch prototypes match XP. Called by CPU, exception and task-switch units with original guest widths.

Reviewed preimage SHA256 a33703b859e11615d9644d9f80bf46ef6bc30e90098dcb85a6b93058f9952ed4. Current SHA256 a33703b859e11615d9644d9f80bf46ef6bc30e90098dcb85a6b93058f9952ed4.

### 0796 src/mvdm-host/softpc.new/base/ccpu386/c_main.c

c_main.c

Entire decode/dispatch/event/reset/simulate loop compared, retained boundaries checked separately below. Existing signed PIC acknowledge, DPMI completion, debug resume, host unwind, atomic event bitmap, native wait, conditional transfer and SIGIO bridge have actual providers and evidence. No newly identified incomplete XP interface.

Reviewed preimage SHA256 97df65027ecf66ffc4a286244e8ddbb7fb82df7e4cad96a284b78428fae815c0. Current SHA256 97df65027ecf66ffc4a286244e8ddbb7fb82df7e4cad96a284b78428fae815c0.

### 0797 src/mvdm-host/softpc.new/base/ccpu386/c_main.h

c_main.h

All original CPU globals and entry declarations retained outside existing exclusions. S23 P26 removed metadata-only fragments; current contract has no extra API copy.

Reviewed preimage SHA256 594991af946bf4db0755856b414dd89ab18b20b89abf7c8d3be2dcc172fa6f18. Current SHA256 594991af946bf4db0755856b414dd89ab18b20b89abf7c8d3be2dcc172fa6f18.

### 0798 src/mvdm-host/softpc.new/base/ccpu386/c_mem.h

c_mem.h

Complete instruction-byte/host-IP memory macros retained outside PIG/BACK_M exclusions. Selected mapping and bounds are original; no alternate guest memory state.

Reviewed preimage SHA256 47987077546ebb3c174fc9274f6f41d5e93891e342b9cf0a3bfb0f6422ab6a9a. Current SHA256 47987077546ebb3c174fc9274f6f41d5e93891e342b9cf0a3bfb0f6422ab6a9a.

### 0799 src/mvdm-host/softpc.new/base/ccpu386/c_mul64.c

c_mul64.c

Complete signed/unsigned32x32→64 algorithm unchanged XP; caller-owned high/low output halves and original negation helper. No imported NT4 CRT dependency or new host ABI.

Reviewed preimage SHA256 71bf6464a3c6d2e19a9cd99e120f97a6851678ca8aa6d7a33a279f00a06ccd66. Current SHA256 71bf6464a3c6d2e19a9cd99e120f97a6851678ca8aa6d7a33a279f00a06ccd66.

### 0800 src/mvdm-host/softpc.new/base/ccpu386/c_mul64.h

c_mul64.h

Both complete multiply signatures match799 and instruction consumers. No change.

Reviewed preimage SHA256 21382d6662688e92298215868c21bb1807439e0be73ccf41a88b8aa528b4d80a. Current SHA256 21382d6662688e92298215868c21bb1807439e0be73ccf41a88b8aa528b4d80a.

### 0801 src/mvdm-host/softpc.new/base/ccpu386/c_neg64.c

c_neg64.c

Complete two-half two's-complement negation unchanged XP, same output pointers used by multiply/divide. No migration mismatch.

Reviewed preimage SHA256 56cc2befdfe1fa1d5ec7ef9c3852a2fe9d3e7ceae6c3a4dc956a119e649717af. Current SHA256 56cc2befdfe1fa1d5ec7ef9c3852a2fe9d3e7ceae6c3a4dc956a119e649717af.

### 0802 src/mvdm-host/softpc.new/base/ccpu386/c_neg64.h

c_neg64.h

Complete neg64 declaration matches801. No change.

Reviewed preimage SHA256 8448aa179e9f07e6dba5637f252162db45ac0387ad1d0028bfa597146156d8d6. Current SHA256 8448aa179e9f07e6dba5637f252162db45ac0387ad1d0028bfa597146156d8d6.

### 0803 src/mvdm-host/softpc.new/base/ccpu386/c_oprnd.h

c_oprnd.h

All decode/fetch/store macros compared. Remaining active changes are evidenced NPX full-span/page-right preflight and signed bit-string displacement. Actual F/P transfer sizes108/94 match corrected D_E5e; crosspage paths use existing virtual memory transfer rather than contiguous physical shortcut. S23 P26 actual selected-CPU matrix applies. No new implementation.

Reviewed preimage SHA256 5c75d5cb305a250796f8dac684367001ded6bfc237c91315f3fdff1982085d4f. Current SHA256 5c75d5cb305a250796f8dac684367001ded6bfc237c91315f3fdff1982085d4f.

### 0804 src/mvdm-host/softpc.new/base/ccpu386/c_page.c

c_page.c

Complete virtual read/write scalar/block and access functions remain XP outside PIG exclusion. Supplied physical mapping vs NO_PHYSICAL_MAPPING retains original semantics; NPX adaptation correctly stays in caller decode. No change.

Reviewed preimage SHA256 f0dfa76e0e6e0d25fd864a93291097865ab541fe7f358bcde7dddc113c8bbabc. Current SHA256 f0dfa76e0e6e0d25fd864a93291097865ab541fe7f358bcde7dddc113c8bbabc.

### 0805 src/mvdm-host/softpc.new/base/ccpu386/c_page.h

c_page.h

All page transfer/check interfaces retained XP outside PIG-only prototypes. Fixed guest linear/physical arguments remain distinct from host byte pointers. No change.

Reviewed preimage SHA256 472fb769599709ab989fb9ea0902c866edc0e7a98de6ae992a7b85383afb8c3b. Current SHA256 472fb769599709ab989fb9ea0902c866edc0e7a98de6ae992a7b85383afb8c3b.

### 0806 src/mvdm-host/softpc.new/base/ccpu386/c_prot.c

c_prot.c

Whole protection/type/access algorithms unchanged XP. Called by descriptor/interrupt/segment/task checking; no modern-host API or superseded private ABI identified.

Reviewed preimage SHA256 bb31bdda1f73911f23339050bbcddfd6c7f2e5651666a8c4a92e6ede124417a0. Current SHA256 bb31bdda1f73911f23339050bbcddfd6c7f2e5651666a8c4a92e6ede124417a0.

### 0807 src/mvdm-host/softpc.new/base/ccpu386/c_prot.h

c_prot.h

Complete protection constants/descriptor validation declarations match806 and consumers. No change.

Reviewed preimage SHA256 ab0e89cf4a41d382068995a0e6c053d26df9c1bea9682f8a9785ef0f3351aa3d. Current SHA256 ab0e89cf4a41d382068995a0e6c053d26df9c1bea9682f8a9785ef0f3351aa3d.

### 0808 src/mvdm-host/softpc.new/base/ccpu386/c_reg.c

c_reg.c

All selected architectural register/flag/table getters/setters remain original; only PIG/SPC486 bodies excluded. Actual public calling-convention exports are handled by reviewed boundary declarations, not by rewriting these internal routines.

Reviewed preimage SHA256 0bc701c1d6948eaaee00c2f67b61acfd8eb3551caf65c207a5eec077620fd680. Current SHA256 0bc701c1d6948eaaee00c2f67b61acfd8eb3551caf65c207a5eec077620fd680.

### 0809 src/mvdm-host/softpc.new/base/ccpu386/c_reg.h

c_reg.h

Complete CPU state layout/access macros unchanged outside SFELLOW exclusion. Single original CPU register owner retained.

Reviewed preimage SHA256 4932bdf7adcd149973113858404ac37cbd7a78b07539c106a506f069e50b2a34. Current SHA256 4932bdf7adcd149973113858404ac37cbd7a78b07539c106a506f069e50b2a34.

### 0810 src/mvdm-host/softpc.new/base/ccpu386/c_seg.c

c_seg.c

Complete segment/cache/accessed-bit handling matches XP outside three SPC486 condition bodies. S23 P27 restored all nonexcluded differences; no stale independent adapter.

Reviewed preimage SHA256 079fe74babfb747335996888d718a92b26df8ea35fd6802f2280837df6a2748d. Current SHA256 079fe74babfb747335996888d718a92b26df8ea35fd6802f2280837df6a2748d.

### 0811 src/mvdm-host/softpc.new/base/ccpu386/c_seg.h

c_seg.h

All descriptor/cache/segment declarations unchanged XP; consumers c_main, DPMI descriptors and task switching. No change.

Reviewed preimage SHA256 a727b893c33d74d237860f73ce7b8968d73fa21faeea2abc33869a5f560c7076. Current SHA256 a727b893c33d74d237860f73ce7b8968d73fa21faeea2abc33869a5f560c7076.

### 0812 src/mvdm-host/softpc.new/base/ccpu386/c_stack.c

c_stack.c

Complete stack access, span/privilege checks and push/pop helpers remain XP outside PIG/SPC486. Original operand/stack width distinction retained. No new repair.

Reviewed preimage SHA256 31d583a5dfd47ab1d93f0f3e1a887c99c24b1f782f97f271c34bebe2e98296d2. Current SHA256 31d583a5dfd47ab1d93f0f3e1a887c99c24b1f782f97f271c34bebe2e98296d2.

### 0813 src/mvdm-host/softpc.new/base/ccpu386/c_stack.h

c_stack.h

Complete stack helper signatures retained outside PIG flag-write declarations. No change.

Reviewed preimage SHA256 5ab15af01143cbfc5ee8f90de06e6707f7a0c5e651fab55dc3384daa003390fb. Current SHA256 5ab15af01143cbfc5ee8f90de06e6707f7a0c5e651fab55dc3384daa003390fb.

### 0814 src/mvdm-host/softpc.new/base/ccpu386/c_tlb.c

c_tlb.c

Complete selected TLB lookup/flush/permissions/linear-physical translation unchanged XP outside PIG/SPC486 bodies. xtrn2phy remains selected external translation provider used by SAS/DPMI; no unrelated modern state substituted.

Reviewed preimage SHA256 91bae3ffe5436a33e142b36c71b96a6fe4a2c54706ecca9b5e5133fba64a5c47. Current SHA256 91bae3ffe5436a33e142b36c71b96a6fe4a2c54706ecca9b5e5133fba64a5c47.

### 0815 src/mvdm-host/softpc.new/base/ccpu386/c_tlb.h

c_tlb.h

Complete original TLB interface unchanged, including explicit guest access mode and translation output. No change.

Reviewed preimage SHA256 dddc04d664a5feff62fb24db3d5ddf1b41e8aecd3bea899d88e72fa5d6c7853b. Current SHA256 dddc04d664a5feff62fb24db3d5ddf1b41e8aecd3bea899d88e72fa5d6c7853b.

### 0816 src/mvdm-host/softpc.new/base/ccpu386/c_tsksw.c

c_tsksw.c

Complete original task-switch algorithm plus c_debug include and new-event latch at original TSS T-bit publication. Sticky DR6.BT cannot identify fresh event, so existing debug_exception_pending assignment is necessary. Actual far-JMP/TSS/IDT case in S23 P27 proves single pre-instruction delivery. No new scheduler or migration fix.

Reviewed preimage SHA256 e7e1b826fce7851aa68140abd8fa0b24cff2d8e7041e643c502ae195618d66d2. Current SHA256 e7e1b826fce7851aa68140abd8fa0b24cff2d8e7041e643c502ae195618d66d2.

### 0817 src/mvdm-host/softpc.new/base/ccpu386/c_tsksw.h

`src/mvdm-host/softpc.new/base/ccpu386/c_tsksw.h`

True

True

0/0

Task-switch nesting/return constants and selector/descriptor/IP signature match XP; c_tsksw.c owns the synchronous transition; no host-sized guest pointer introduced. No new S25 repair required.

Reviewed preimage SHA256 da6074ee26896114befe570285895c2f7c602cf1225ee959798a43c5c4808e09. Current SHA256 da6074ee26896114befe570285895c2f7c602cf1225ee959798a43c5c4808e09.

### 0818 src/mvdm-host/softpc.new/base/ccpu386/c_xcptn.c

`src/mvdm-host/softpc.new/base/ccpu386/c_xcptn.c`

True

False

11/22

Exception entry and contributory/double-fault dispatch: retain trace_file guard and five host-hook braces. A declined host hook must continue guest exception dispatch rather than unconditionally c_cpu_continue. S23 P28 actual-source negative controls establish necessity; original selected remainder retained. No new S25 repair required.

Reviewed preimage SHA256 25c51230a53b34c6278abc37611ad9978951e53e5cec8a0fad15e9e940ef74a6. Current SHA256 25c51230a53b34c6278abc37611ad9978951e53e5cec8a0fad15e9e940ef74a6.

### 0819 src/mvdm-host/softpc.new/base/ccpu386/c_xcptn.h

`src/mvdm-host/softpc.new/base/ccpu386/c_xcptn.h`

True

True

0/0

Exception globals, saved EIP, EXT and GP/PF/TS/NP/SF signatures consumed by CCPU opcode, segment and address validators retain XP widths and return shape. No new S25 repair required.

Reviewed preimage SHA256 da8da98bdd6d3fbb56d9b96007f0fba93c588b466681e1af0348934c66df2c99. Current SHA256 da8da98bdd6d3fbb56d9b96007f0fba93c588b466681e1af0348934c66df2c99.

### 0820 src/mvdm-host/softpc.new/base/ccpu386/c_xfer.c

`src/mvdm-host/softpc.new/base/ccpu386/c_xfer.c`

True

False

0/0

Far transfer, gate and task destination validation remains XP selected implementation; call.c and jmp.c call validate_far_dest; c_intr.c calls gate/task validators. No host product dispatch or additional ownership state. No new S25 repair required.

Reviewed preimage SHA256 dae54eda65c049e985d52521d07a3e6d162e24ba5851d61997efb7902211e892. Current SHA256 dae54eda65c049e985d52521d07a3e6d162e24ba5851d61997efb7902211e892.

### 0821 src/mvdm-host/softpc.new/base/ccpu386/c_xfer.h

`src/mvdm-host/softpc.new/base/ccpu386/c_xfer.h`

True

True

0/0

CALL/JMP/INT IDs, privilege destination classes and selector/offset output pointer signatures match definitions and callers in call/jmp/c_intr. No new S25 repair required.

Reviewed preimage SHA256 0db3b774cbeeddb6b4f8abfde69e56b294a4c828534dbb943f584925f9ccc729. Current SHA256 0db3b774cbeeddb6b4f8abfde69e56b294a4c828534dbb943f584925f9ccc729.

### 0822 src/mvdm-host/softpc.new/base/ccpu386/c_xtrn.c

`src/mvdm-host/softpc.new/base/ccpu386/c_xtrn.c`

True

False

0/0

Synchronous call_cpu_function wrapper captures guest exceptions with interface_active/setjmp, resets active on return. c_reg.c selector setters call matching TYPE_I_W or TYPE_W signatures. XP contract unchanged; not asynchronous task tracking. No new S25 repair required.

Reviewed preimage SHA256 7ee0fc2d11970b7ed88e9db33c91b39b61dc139f3ab36e90dfa1fb1725c5a586. Current SHA256 7ee0fc2d11970b7ed88e9db33c91b39b61dc139f3ab36e90dfa1fb1725c5a586.

### 0823 src/mvdm-host/softpc.new/base/ccpu386/c_xtrn.h

`src/mvdm-host/softpc.new/base/ccpu386/c_xtrn.h`

True

True

0/0

CALL_CPU typed one/two argument declarations and TYPE_I_W/TYPE_W tags match c_xtrn and c_reg consumers; unchanged XP native function ABI. No new S25 repair required.

Reviewed preimage SHA256 047c3061505cede83e74ea607310adc8aec1c5fb3fb5a81c65353d3b1c2ae50a. Current SHA256 047c3061505cede83e74ea607310adc8aec1c5fb3fb5a81c65353d3b1c2ae50a.

### 0824 src/mvdm-host/softpc.new/base/ccpu386/call.c

`src/mvdm-host/softpc.new/base/ccpu386/call.c`

True

False

1/2

CALLF/CALLN/CALLR retained; one necessary CALLF adaptation uses destination SS address width after load_SS_cache instead of call gate operand width. P28 mixed-width stack fixture is reusable at identical source hash. No new S25 repair required.

Reviewed preimage SHA256 e10c981a2b473915901908c951f7d49603c0e0ed7dab99adfb8ac47b3f6803a0. Current SHA256 e10c981a2b473915901908c951f7d49603c0e0ed7dab99adfb8ac47b3f6803a0.

### 0825 src/mvdm-host/softpc.new/base/ccpu386/call.h

`src/mvdm-host/softpc.new/base/ccpu386/call.h`

True

True

0/0

Array-of-two IU32 far target and near/relative IU32 signatures match decoder dispatch and implementation. No new S25 repair required.

Reviewed preimage SHA256 1e8f05f954cdd1e3b1dfdd3838ebf673b10f4f0c15f3acf5732338a3ce24b6c7. Current SHA256 1e8f05f954cdd1e3b1dfdd3838ebf673b10f4f0c15f3acf5732338a3ce24b6c7.

### 0826 src/mvdm-host/softpc.new/base/ccpu386/cbw.c

`src/mvdm-host/softpc.new/base/ccpu386/cbw.c`

True

True

0/0

Sign extends AL into AX. Original XP opcode implementation consumed by c_main decoder; fixed guest operand widths, no new host API binding. No new S25 repair required.

Reviewed preimage SHA256 b8cb499e7b2f8f0c95a10004be92ee89413f2441f19390204c5892bf43bc4074. Current SHA256 b8cb499e7b2f8f0c95a10004be92ee89413f2441f19390204c5892bf43bc4074.

### 0827 src/mvdm-host/softpc.new/base/ccpu386/cbw.h

`src/mvdm-host/softpc.new/base/ccpu386/cbw.h`

True

True

0/0

Original CBW prototype(s), matched to cbw.c and c_main decoder; no changed calling convention, object ownership or guest width. No new S25 repair required.

Reviewed preimage SHA256 061afcd2836cf2e4904ffa989f46e043938cb905cf36c5f16ab0ff4dc02e7b02. Current SHA256 061afcd2836cf2e4904ffa989f46e043938cb905cf36c5f16ab0ff4dc02e7b02.

### 0828 src/mvdm-host/softpc.new/base/ccpu386/ccpupig.c

`src/mvdm-host/softpc.new/base/ccpu386/ccpupig.c`

True

False

0/0

PIG comparison implementation excluded under original PIG conditional, not selected product implementation; no new CPU migration debt. No new S25 repair required.

Reviewed preimage SHA256 085490dffeb485c904444ea7ecb2955d2c498ea25891b8eab5040da2697c744a. Current SHA256 085490dffeb485c904444ea7ecb2955d2c498ea25891b8eab5040da2697c744a.

### 0829 src/mvdm-host/softpc.new/base/ccpu386/ccpupig.h

`src/mvdm-host/softpc.new/base/ccpu386/ccpupig.h`

True

False

0/0

PIG-only comparison declarations excluded under original conditional, no selected ABI omission. No new S25 repair required.

Reviewed preimage SHA256 2d046f950cb5bda86b23fc1bd5e846d3bacb046fc76abb20aeb759dbd9893478. Current SHA256 2d046f950cb5bda86b23fc1bd5e846d3bacb046fc76abb20aeb759dbd9893478.

### 0830 src/mvdm-host/softpc.new/base/ccpu386/ccpusas4.c

`src/mvdm-host/softpc.new/base/ccpu386/ccpusas4.c`

True

False

14/288

SAS selected CCPU engine and native backing adapter. Retain host/EMS/DIB mapping; six CPL3 PG_U corrections; four BIOS result width corrections; bounded range/read/write and page/lease/location operations. B owns epoch/slot storage, C owns SAS translation/copy. S23 P29 identifies every adapter, negative controls and lifecycle; no second memory engine added. No new S25 repair required.

Reviewed preimage SHA256 710c3b2dfffcaaf7b8d8b21f11e3d27ca8e878187704363a5bcc82f6b193ec70. Current SHA256 710c3b2dfffcaaf7b8d8b21f11e3d27ca8e878187704363a5bcc82f6b193ec70.

### 0831 src/mvdm-host/softpc.new/base/ccpu386/ccpusas4.h

`src/mvdm-host/softpc.new/base/ccpu386/ccpusas4.h`

True

False

0/0

Native physical access declarations/SasWrapMask match SAS; selected pointer increment semantics preserved. BACK_M original alternative excluded; no pointer-width simplification. No new S25 repair required.

Reviewed preimage SHA256 c37f5d8628578ce7136d62fbaa373127bdb5dbdea72cbab917bd52dd46ffc922. Current SHA256 c37f5d8628578ce7136d62fbaa373127bdb5dbdea72cbab917bd52dd46ffc922.

### 0832 src/mvdm-host/softpc.new/base/ccpu386/cdq.c

`src/mvdm-host/softpc.new/base/ccpu386/cdq.c`

True

True

0/0

Sign extends EAX into EDX:EAX. Original XP opcode implementation consumed by c_main decoder; fixed guest operand widths, no new host API binding. No new S25 repair required.

Reviewed preimage SHA256 8fe8ccd28bdaea96a19e1f36fbba6718cf10faffe39767fd42dc633dfa0f6093. Current SHA256 8fe8ccd28bdaea96a19e1f36fbba6718cf10faffe39767fd42dc633dfa0f6093.

### 0833 src/mvdm-host/softpc.new/base/ccpu386/cdq.h

`src/mvdm-host/softpc.new/base/ccpu386/cdq.h`

True

True

0/0

Original CDQ prototype(s), matched to cdq.c and c_main decoder; no changed calling convention, object ownership or guest width. No new S25 repair required.

Reviewed preimage SHA256 6bd2803fdf274eb19b4c7ffa9ba4a460707b523a05845ee270fffad8c816e7ae. Current SHA256 6bd2803fdf274eb19b4c7ffa9ba4a460707b523a05845ee270fffad8c816e7ae.

### 0834 src/mvdm-host/softpc.new/base/ccpu386/clc.c

`src/mvdm-host/softpc.new/base/ccpu386/clc.c`

True

True

0/0

Clears CF. Original XP opcode implementation consumed by c_main decoder; fixed guest operand widths, no new host API binding. No new S25 repair required.

Reviewed preimage SHA256 edc3ab62c3de0540020ae58f7bacb2c751eb4560e6e7f9d16aa7fbbbba2e247d. Current SHA256 edc3ab62c3de0540020ae58f7bacb2c751eb4560e6e7f9d16aa7fbbbba2e247d.

### 0835 src/mvdm-host/softpc.new/base/ccpu386/clc.h

`src/mvdm-host/softpc.new/base/ccpu386/clc.h`

True

True

0/0

Original CLC prototype(s), matched to clc.c and c_main decoder; no changed calling convention, object ownership or guest width. No new S25 repair required.

Reviewed preimage SHA256 6602cfaa5e8963bca054b8cfcea771f3cc108ebd373907c73da0447161f22b58. Current SHA256 6602cfaa5e8963bca054b8cfcea771f3cc108ebd373907c73da0447161f22b58.

### 0836 src/mvdm-host/softpc.new/base/ccpu386/cld.c

`src/mvdm-host/softpc.new/base/ccpu386/cld.c`

True

True

0/0

Clears DF. Original XP opcode implementation consumed by c_main decoder; fixed guest operand widths, no new host API binding. No new S25 repair required.

Reviewed preimage SHA256 f94995a333e74f7b0e0edf4dbf80d2ec47be3240efe9c9a6250eb61bbaaeacec. Current SHA256 f94995a333e74f7b0e0edf4dbf80d2ec47be3240efe9c9a6250eb61bbaaeacec.

### 0837 src/mvdm-host/softpc.new/base/ccpu386/cld.h

`src/mvdm-host/softpc.new/base/ccpu386/cld.h`

True

True

0/0

Original CLD prototype(s), matched to cld.c and c_main decoder; no changed calling convention, object ownership or guest width. No new S25 repair required.

Reviewed preimage SHA256 2740556413b3b5414d89fab8b8687494e36cc0ef7fe4f9542fdacc2fc746a0f7. Current SHA256 2740556413b3b5414d89fab8b8687494e36cc0ef7fe4f9542fdacc2fc746a0f7.

### 0838 src/mvdm-host/softpc.new/base/ccpu386/cli.c

`src/mvdm-host/softpc.new/base/ccpu386/cli.c`

True

True

0/0

Clears IF; privilege guard is in c_main before CLI, not missing here. Original XP opcode implementation consumed by c_main decoder; fixed guest operand widths, no new host API binding. No new S25 repair required.

Reviewed preimage SHA256 d45a528c552a858e08504145fdee54d5335a0e3cd7d3578cf90ce86e985d7005. Current SHA256 d45a528c552a858e08504145fdee54d5335a0e3cd7d3578cf90ce86e985d7005.

### 0839 src/mvdm-host/softpc.new/base/ccpu386/cli.h

`src/mvdm-host/softpc.new/base/ccpu386/cli.h`

True

True

0/0

Original CLI prototype(s), matched to cli.c and c_main decoder; no changed calling convention, object ownership or guest width. No new S25 repair required.

Reviewed preimage SHA256 564919d92f9c88eea65bcc3e4d83ddc70f9ea180d67ffa508c92572474b22b29. Current SHA256 564919d92f9c88eea65bcc3e4d83ddc70f9ea180d67ffa508c92572474b22b29.

### 0840 src/mvdm-host/softpc.new/base/ccpu386/clts.c

`src/mvdm-host/softpc.new/base/ccpu386/clts.c`

True

True

0/0

Clears TS; c_main rejects CPL!=0 before CLTS. Original XP opcode implementation consumed by c_main decoder; fixed guest operand widths, no new host API binding. No new S25 repair required.

Reviewed preimage SHA256 3971b1e4ac67040395773986f8e22d16bd859283681374326a6eb303876f0fa7. Current SHA256 3971b1e4ac67040395773986f8e22d16bd859283681374326a6eb303876f0fa7.

### 0841 src/mvdm-host/softpc.new/base/ccpu386/clts.h

`src/mvdm-host/softpc.new/base/ccpu386/clts.h`

True

True

0/0

Original CLTS prototype(s), matched to clts.c and c_main decoder; no changed calling convention, object ownership or guest width. No new S25 repair required.

Reviewed preimage SHA256 a41d712727dc341a2347c3ed81ac58873a5be1da886904c26ade9c85735d6cdc. Current SHA256 a41d712727dc341a2347c3ed81ac58873a5be1da886904c26ade9c85735d6cdc.

### 0842 src/mvdm-host/softpc.new/base/ccpu386/cmc.c

`src/mvdm-host/softpc.new/base/ccpu386/cmc.c`

True

True

0/0

Complements CF. Original XP opcode implementation consumed by c_main decoder; fixed guest operand widths, no new host API binding. No new S25 repair required.

Reviewed preimage SHA256 89e7e30d7b04f161056ac0221cf4c31ac20effc3f53d2e66c5053a59c8119aa7. Current SHA256 89e7e30d7b04f161056ac0221cf4c31ac20effc3f53d2e66c5053a59c8119aa7.

### 0843 src/mvdm-host/softpc.new/base/ccpu386/cmc.h

`src/mvdm-host/softpc.new/base/ccpu386/cmc.h`

True

True

0/0

Original CMC prototype(s), matched to cmc.c and c_main decoder; no changed calling convention, object ownership or guest width. No new S25 repair required.

Reviewed preimage SHA256 c3b93294602a32227eee45a10791610312b35b0069855cf3e17e6be9c4398f63. Current SHA256 c3b93294602a32227eee45a10791610312b35b0069855cf3e17e6be9c4398f63.

### 0844 src/mvdm-host/softpc.new/base/ccpu386/cmp.c

`src/mvdm-host/softpc.new/base/ccpu386/cmp.c`

True

True

0/0

Width-masked subtraction sets arithmetic flags without destination store. Original XP opcode implementation consumed by c_main decoder; fixed guest operand widths, no new host API binding. No new S25 repair required.

Reviewed preimage SHA256 319c807286e90dabf6fb57690d64f8d2ac9320bfc730ce1f20cf77baf448ca6f. Current SHA256 319c807286e90dabf6fb57690d64f8d2ac9320bfc730ce1f20cf77baf448ca6f.

### 0845 src/mvdm-host/softpc.new/base/ccpu386/cmp.h

`src/mvdm-host/softpc.new/base/ccpu386/cmp.h`

True

True

0/0

Original CMP prototype(s), matched to cmp.c and c_main decoder; no changed calling convention, object ownership or guest width. No new S25 repair required.

Reviewed preimage SHA256 9fa8693e2307874ba1401c7ff91d932a514e7fb06dce6f8e1afc88ac23f50317. Current SHA256 9fa8693e2307874ba1401c7ff91d932a514e7fb06dce6f8e1afc88ac23f50317.

### 0846 src/mvdm-host/softpc.new/base/ccpu386/cmpxchg.c

`src/mvdm-host/softpc.new/base/ccpu386/cmpxchg.c`

True

False

0/0

SPC486-only implementation excluded in fixed SPC386 profile; no active function partially replaced. No new S25 repair required.

Reviewed preimage SHA256 2c59afd1672e53a47e51edf83423884e4c1ba45a05cf5af7dad54d3f7872dc47. Current SHA256 2c59afd1672e53a47e51edf83423884e4c1ba45a05cf5af7dad54d3f7872dc47.

### 0847 src/mvdm-host/softpc.new/base/ccpu386/cmpxchg.h

`src/mvdm-host/softpc.new/base/ccpu386/cmpxchg.h`

True

True

0/0

Three original width declarations retained even though SPC486 body is not selected; no unnecessary deletion. No new S25 repair required.

Reviewed preimage SHA256 90d3ce15b1abd7e218e0c0c7bfae1339e72369f43430eb0f67403a006fc99d32. Current SHA256 90d3ce15b1abd7e218e0c0c7bfae1339e72369f43430eb0f67403a006fc99d32.

### 0848 src/mvdm-host/softpc.new/base/ccpu386/cpu4gen.h

`src/mvdm-host/softpc.new/base/ccpu386/cpu4gen.h`

True

False

0/0

Original generated CCPU layout/operation declarations retained in selected profile; original optional exclusions only. S23 P30 restored 215 line fragments. Consumers use original-ccpu386 ABI and Video vector; no inferred deletion from absence of callers. No new S25 repair required.

Reviewed preimage SHA256 e9141372213a429ff7853465c437618dccd3554443bb26b6830216c784494895. Current SHA256 e9141372213a429ff7853465c437618dccd3554443bb26b6830216c784494895.

### 0849 src/mvdm-host/softpc.new/base/ccpu386/cpuint_c.h

`src/mvdm-host/softpc.new/base/ccpu386/cpuint_c.h`

True

True

0/0

Original event/interrupt IDs, IUH timing and activity bit declarations retained; c_main/CPU interface consumers. No Win32 HANDLE or host pointer substituted for guest field. No new S25 repair required.

Reviewed preimage SHA256 25addbb388de3f89c7277a832933192de53c2d2199dfc379d67ed86f3aaf25e4. Current SHA256 25addbb388de3f89c7277a832933192de53c2d2199dfc379d67ed86f3aaf25e4.

### 0850 src/mvdm-host/softpc.new/base/ccpu386/cwd.c

`src/mvdm-host/softpc.new/base/ccpu386/cwd.c`

True

True

0/0

Sign extends AX into DX:AX. Original XP opcode implementation consumed by c_main decoder; fixed guest operand widths, no new host API binding. No new S25 repair required.

Reviewed preimage SHA256 b0931dfa8de33c44ac6cce3976e9a11375b3300318fb51fca37e5116f7f6c7eb. Current SHA256 b0931dfa8de33c44ac6cce3976e9a11375b3300318fb51fca37e5116f7f6c7eb.

### 0851 src/mvdm-host/softpc.new/base/ccpu386/cwd.h

`src/mvdm-host/softpc.new/base/ccpu386/cwd.h`

True

True

0/0

Original CWD prototype(s), matched to cwd.c and c_main decoder; no changed calling convention, object ownership or guest width. No new S25 repair required.

Reviewed preimage SHA256 e67b4f13b2133bafef49ca4d64bc309b836e291a2881c9ead0fb56dac3348d7f. Current SHA256 e67b4f13b2133bafef49ca4d64bc309b836e291a2881c9ead0fb56dac3348d7f.

### 0852 src/mvdm-host/softpc.new/base/ccpu386/cwde.c

`src/mvdm-host/softpc.new/base/ccpu386/cwde.c`

True

True

0/0

Sign extends AX into EAX. Original XP opcode implementation consumed by c_main decoder; fixed guest operand widths, no new host API binding. No new S25 repair required.

Reviewed preimage SHA256 88d8888ec2904af037eb519c425497cdcfacb186ede22a9cd9f17b405a139e73. Current SHA256 88d8888ec2904af037eb519c425497cdcfacb186ede22a9cd9f17b405a139e73.

### 0853 src/mvdm-host/softpc.new/base/ccpu386/cwde.h

`src/mvdm-host/softpc.new/base/ccpu386/cwde.h`

True

True

0/0

Original CWDE prototype(s), matched to cwde.c and c_main decoder; no changed calling convention, object ownership or guest width. No new S25 repair required.

Reviewed preimage SHA256 30810d016ca065d9bd3f9af7058b989e75ad312f32a2d699e3205d92bd109362. Current SHA256 30810d016ca065d9bd3f9af7058b989e75ad312f32a2d699e3205d92bd109362.

### 0854 src/mvdm-host/softpc.new/base/ccpu386/daa.c

`src/mvdm-host/softpc.new/base/ccpu386/daa.c`

True

True

0/0

Decimal-adjusts AL with AF/CF and Z/S/P updates. Original XP opcode implementation consumed by c_main decoder; fixed guest operand widths, no new host API binding. No new S25 repair required.

Reviewed preimage SHA256 f991e39bc0aa9e1e4ae5d0be2ec4fd53ab5bb5ed2206dee4db23525b30e39112. Current SHA256 f991e39bc0aa9e1e4ae5d0be2ec4fd53ab5bb5ed2206dee4db23525b30e39112.

### 0855 src/mvdm-host/softpc.new/base/ccpu386/daa.h

`src/mvdm-host/softpc.new/base/ccpu386/daa.h`

True

True

0/0

Original DAA prototype(s), matched to daa.c and c_main decoder; no changed calling convention, object ownership or guest width. No new S25 repair required.

Reviewed preimage SHA256 a5e91df89bbee01b844276a6bb31f46968009773b6a96c3217cbfbeef2de9943. Current SHA256 a5e91df89bbee01b844276a6bb31f46968009773b6a96c3217cbfbeef2de9943.

### 0856 src/mvdm-host/softpc.new/base/ccpu386/das.c

`src/mvdm-host/softpc.new/base/ccpu386/das.c`

True

True

0/0

Decimal subtraction adjustment retains borrow and AF/CF semantics. Original XP opcode implementation consumed by c_main decoder; fixed guest operand widths, no new host API binding. No new S25 repair required.

Reviewed preimage SHA256 6c8af64a0edf18134ba6eb4fa827f7c6a76b31a145ece21c0b1f05e5f1b8aaef. Current SHA256 6c8af64a0edf18134ba6eb4fa827f7c6a76b31a145ece21c0b1f05e5f1b8aaef.

### 0857 src/mvdm-host/softpc.new/base/ccpu386/das.h

`src/mvdm-host/softpc.new/base/ccpu386/das.h`

True

True

0/0

Original DAS prototype(s), matched to das.c and c_main decoder; no changed calling convention, object ownership or guest width. No new S25 repair required.

Reviewed preimage SHA256 b417e489789e04646a2e1605ef126b6dad58ed5507f98406e99a11b7ce720596. Current SHA256 b417e489789e04646a2e1605ef126b6dad58ed5507f98406e99a11b7ce720596.

### 0858 src/mvdm-host/softpc.new/base/ccpu386/dec.c

`src/mvdm-host/softpc.new/base/ccpu386/dec.c`

True

True

0/0

Width-masked decrement updates arithmetic flags but preserves CF. Original XP opcode implementation consumed by c_main decoder; fixed guest operand widths, no new host API binding. No new S25 repair required.

Reviewed preimage SHA256 f0b26d7c6eae51fa2e0c4b57934498fbb6dd6006a7dc11adc0504015090b2ec0. Current SHA256 f0b26d7c6eae51fa2e0c4b57934498fbb6dd6006a7dc11adc0504015090b2ec0.

### 0859 src/mvdm-host/softpc.new/base/ccpu386/dec.h

`src/mvdm-host/softpc.new/base/ccpu386/dec.h`

True

True

0/0

Original DEC prototype(s), matched to dec.c and c_main decoder; no changed calling convention, object ownership or guest width. No new S25 repair required.

Reviewed preimage SHA256 a34ffb5913746b333dbc04166dc7cf7c38e7e6726e2a4c2842dd074e8ea5a7f2. Current SHA256 a34ffb5913746b333dbc04166dc7cf7c38e7e6726e2a4c2842dd074e8ea5a7f2.

### 0860 src/mvdm-host/softpc.new/base/ccpu386/div.c

`src/mvdm-host/softpc.new/base/ccpu386/div.c`

True

True

0/0

8/16/32-bit unsigned division validates zero/quotient overflow through Int0 before destination commit. Original XP opcode implementation consumed by c_main decoder; fixed guest operand widths, no new host API binding. No new S25 repair required.

Reviewed preimage SHA256 9d321fd56c435786d33aeebab00d9a59bd3e8a09358c24a8473cc69919255069. Current SHA256 9d321fd56c435786d33aeebab00d9a59bd3e8a09358c24a8473cc69919255069.

### 0861 src/mvdm-host/softpc.new/base/ccpu386/div.h

`src/mvdm-host/softpc.new/base/ccpu386/div.h`

True

True

0/0

Original DIV prototype(s), matched to div.c and c_main decoder; no changed calling convention, object ownership or guest width. No new S25 repair required.

Reviewed preimage SHA256 2a60d43e9a48bd8a1143664b5ad4552db9cd010e71127c280c2d33f87a324211. Current SHA256 2a60d43e9a48bd8a1143664b5ad4552db9cd010e71127c280c2d33f87a324211.

### 0862 src/mvdm-host/softpc.new/base/ccpu386/enter.c

`src/mvdm-host/softpc.new/base/ccpu386/enter.c`

True

True

0/0

16/32-bit frame entry masks nesting to 5 bits, uses SS stack/address checks and guest virtual reads. Original XP opcode implementation consumed by c_main decoder; fixed guest operand widths, no new host API binding. No new S25 repair required.

Reviewed preimage SHA256 97567b10c98ce137af8afe9ac7d7447d5d7ad25fdaae4389efa4b37f9c6fc0d7. Current SHA256 97567b10c98ce137af8afe9ac7d7447d5d7ad25fdaae4389efa4b37f9c6fc0d7.

### 0863 src/mvdm-host/softpc.new/base/ccpu386/enter.h

`src/mvdm-host/softpc.new/base/ccpu386/enter.h`

True

True

0/0

Original ENTER prototype(s), matched to enter.c and c_main decoder; no changed calling convention, object ownership or guest width. No new S25 repair required.

Reviewed preimage SHA256 765b28431040833005d15efa472d91f01bcd13afa5cf11041a86bd1bd121f130. Current SHA256 765b28431040833005d15efa472d91f01bcd13afa5cf11041a86bd1bd121f130.

### 0864 src/mvdm-host/softpc.new/base/ccpu386/evidgen.h

`src/mvdm-host/softpc.new/base/ccpu386/evidgen.h`

True

True

0/0

Original five-operation VideoVector (latches/read/write/mark) retained; cpu4gen holds pointer and localfm.c provides Video. Function signatures unchanged, no new ownership/lifetime layer. No new S25 repair required.

Reviewed preimage SHA256 05737651808fa634f26fa4dd5c3c11b14b066acb7d8c01dd88ce79c0e2ed29b6. Current SHA256 05737651808fa634f26fa4dd5c3c11b14b066acb7d8c01dd88ce79c0e2ed29b6.

### 0865 src/mvdm-host/softpc.new/base/ccpu386/fault.h

`src/mvdm-host/softpc.new/base/ccpu386/fault.h`

True

True

0/0

Original per-call-site diagnostic fault IDs retained; decoder/segment/address validators pass these into GP/PF/SF helpers. Pure numeric IDs, no external ABI upgrade needed. No new S25 repair required.

Reviewed preimage SHA256 ea199c0cb1cb99540af3408a29ca6d5c32a0eded3f0a84f2d98d6bf92b61c911. Current SHA256 ea199c0cb1cb99540af3408a29ca6d5c32a0eded3f0a84f2d98d6bf92b61c911.

### 0866 src/mvdm-host/softpc.new/base/ccpu386/fpu.c

`src/mvdm-host/softpc.new/base/ccpu386/fpu.c`

True

False

1/4

Original selected x87 software arithmetic preserved. Only FIST64 rounds to local FPRes before CVTFPHI64 to match integer conversion semantics. S23 P30 actual CCPU fixture covers four rounding modes and integer indefinite; no full x87 conformance claim. SUN4/BIGEND/SFELLOW and alternate exponent branches remain explicitly excluded. No new S25 repair required.

Reviewed preimage SHA256 055734e1e5b7c9de0ba2ef33117e554222a837f9cd4c0ce73f22c04311d1d5b9. Current SHA256 055734e1e5b7c9de0ba2ef33117e554222a837f9cd4c0ce73f22c04311d1d5b9.

### 0867 src/mvdm-host/softpc.new/base/ccpu386/fpu_c.h

fpu_c.h

FPU tags, rounding masks, stack-entry and real/integer formats used by fpu.c

Retain XP definitions; no migration gap.

Reviewed preimage SHA256 7cd1dea7c33b06379b7d4881a69bd870db0f2e90841521d1005027d12cb21f99. Current SHA256 7cd1dea7c33b06379b7d4881a69bd870db0f2e90841521d1005027d12cb21f99.

### 0868 src/mvdm-host/softpc.new/base/ccpu386/gdpvar.h

gdpvar.h

Unsupported generated EDL GDP layout, original guard excluded; actual CVID GDP is separate supported input

Retain established exclusion; no production layout omitted by this selection.

Reviewed preimage SHA256 383fefc184b72bd4851e30de240903f9a43278d896d286fb953ff6d97348c7c9. Current SHA256 383fefc184b72bd4851e30de240903f9a43278d896d286fb953ff6d97348c7c9.

### 0869 src/mvdm-host/softpc.new/base/ccpu386/idiv.c

idiv.c

IDIV8/16/32, Int0 overflow/divide boundary, div64 helper, register results

Retain XP arithmetic; no newly introduced interface mismatch. Not an exhaustive arithmetic conformance result.

Reviewed preimage SHA256 654856645a37c6151041b11f6536cc059b567779f770d1dc0a5da9ec1dc4d084. Current SHA256 654856645a37c6151041b11f6536cc059b567779f770d1dc0a5da9ec1dc4d084.

### 0870 src/mvdm-host/softpc.new/base/ccpu386/idiv.h

idiv.h

Three IU32 divisor declarations consumed by dispatcher and implementation

Retain original ABI.

Reviewed preimage SHA256 69da89069b5ff2aeadedcad5ba517bd8a9d0976a24ce4b13f754edc66c1ef5b7. Current SHA256 69da89069b5ff2aeadedcad5ba517bd8a9d0976a24ce4b13f754edc66c1ef5b7.

### 0871 src/mvdm-host/softpc.new/base/ccpu386/imul.c

imul.c

IMUL8/16/16T/32/32T, mul64 and OF/CF result handling

Retain original implementation and flag semantics.

Reviewed preimage SHA256 e6a1426d65bd02933d4408ddaf75c93e8604ce59e91006730ed580e81f092c28. Current SHA256 e6a1426d65bd02933d4408ddaf75c93e8604ce59e91006730ed580e81f092c28.

### 0872 src/mvdm-host/softpc.new/base/ccpu386/imul.h

imul.h

All five matching multiply signatures

Retain original ABI.

Reviewed preimage SHA256 fcc307b992e8bed9895959570b678f1dfb343c2e88595a63900f5e2b5b8927d3. Current SHA256 fcc307b992e8bed9895959570b678f1dfb343c2e88595a63900f5e2b5b8927d3.

### 0873 src/mvdm-host/softpc.new/base/ccpu386/in.c

in.c

IN8/16 adapter calls and paired IN16 implementation of IN32

Selected code is XP; only SFELLOW alternative excluded. No host port passthrough added.

Reviewed preimage SHA256 4a4fbef74b5b0549ba01d90c452d38f8bb61285846ec9a1b557f02861e598fe5. Current SHA256 4a4fbef74b5b0549ba01d90c452d38f8bb61285846ec9a1b557f02861e598fe5.

### 0874 src/mvdm-host/softpc.new/base/ccpu386/in.h

in.h

Three pointer-result/port signatures

Retain original ABI.

Reviewed preimage SHA256 9711806e704626e254583685a3436c4e89aae2251463ec7f6807b7cf44f71bd0. Current SHA256 9711806e704626e254583685a3436c4e89aae2251463ec7f6807b7cf44f71bd0.

### 0875 src/mvdm-host/softpc.new/base/ccpu386/inc.c

inc.c

INC with operand-size masks and preserved CF

Retain original CPU-local implementation.

Reviewed preimage SHA256 163bd7267d7542aecebc53144438f7ac5d34c8389bc0c6578d13fb990f0f2020. Current SHA256 163bd7267d7542aecebc53144438f7ac5d34c8389bc0c6578d13fb990f0f2020.

### 0876 src/mvdm-host/softpc.new/base/ccpu386/inc.h

inc.h

INC IU32 pointer and IUM8 size declaration

Retain original ABI.

Reviewed preimage SHA256 a6aa0b1d82a1a3810220f62341e6fc98474b9ebb3407591c4bf63a3265003138. Current SHA256 a6aa0b1d82a1a3810220f62341e6fc98474b9ebb3407591c4bf63a3265003138.

### 0877 src/mvdm-host/softpc.new/base/ccpu386/into.c

into.c

OF check, NTVDM software-hook offer, do_intrupt fallback

Original hook/fallback contract retained; no new ownership bypass.

Reviewed preimage SHA256 8f71c9edb289113a01d2c3cbe3bd7df5227b2b75090026ed4e0e1af3339e2be6. Current SHA256 8f71c9edb289113a01d2c3cbe3bd7df5227b2b75090026ed4e0e1af3339e2be6.

### 0878 src/mvdm-host/softpc.new/base/ccpu386/into.h

into.h

INTO declaration

Retain original ABI.

Reviewed preimage SHA256 77f559cf2f10711072ae008deeae3883295a1e141067b66af4d717476843bb13. Current SHA256 77f559cf2f10711072ae008deeae3883295a1e141067b66af4d717476843bb13.

### 0879 src/mvdm-host/softpc.new/base/ccpu386/intx.c

intx.c

Protected-mode host_swint_hook offer, INTERNAL guest dispatch fallback

Original provider sequence retained. DPMI ownership decisions belong to existing hook provider, not this helper.

Reviewed preimage SHA256 fd4c562ad4ec1540b602e58bd1f6356f75d34455ddc27a01709bb430b83974b4. Current SHA256 fd4c562ad4ec1540b602e58bd1f6356f75d34455ddc27a01709bb430b83974b4.

### 0880 src/mvdm-host/softpc.new/base/ccpu386/intx.h

intx.h

INTx vector argument

Retain original ABI.

Reviewed preimage SHA256 6bdd214fdb6dc4cf24e106463c2cf9312984a817efa957134e937d1199ebf515. Current SHA256 6bdd214fdb6dc4cf24e106463c2cf9312984a817efa957134e937d1199ebf515.

### 0881 src/mvdm-host/softpc.new/base/ccpu386/invd.c

invd.c

SPC486-only instruction body

Retain excluded branch; current SPC386 profile does not select it.

Reviewed preimage SHA256 d4ec207562ee6f3333ae1389702698c7a99422ae94e8c8417cfe441c79c7fcb5. Current SHA256 d4ec207562ee6f3333ae1389702698c7a99422ae94e8c8417cfe441c79c7fcb5.

### 0882 src/mvdm-host/softpc.new/base/ccpu386/invd.h

invd.h

INVD declaration

Retain original unused declaration; no need to delete.

Reviewed preimage SHA256 c7bd611be451ab41e25818eeaa56a7cf7f009aad715f1c67903f2f361e705dd3. Current SHA256 c7bd611be451ab41e25818eeaa56a7cf7f009aad715f1c67903f2f361e705dd3.

### 0883 src/mvdm-host/softpc.new/base/ccpu386/invlpg.c

invlpg.c

SPC486-only invalidation body

Retain excluded branch, not an unimplemented selected helper.

Reviewed preimage SHA256 ed86c1b492bf04477f7e778a0edb13b2ab18ede7a92307279a21c28968b8c053. Current SHA256 ed86c1b492bf04477f7e778a0edb13b2ab18ede7a92307279a21c28968b8c053.

### 0884 src/mvdm-host/softpc.new/base/ccpu386/invlpg.h

invlpg.h

INVLPG declaration

Retain original declaration.

Reviewed preimage SHA256 c64104ceafa167663898bdcbcd408e4cc4a1cfb7b9fb47357e14cdbcf1db6ea2. Current SHA256 c64104ceafa167663898bdcbcd408e4cc4a1cfb7b9fb47357e14cdbcf1db6ea2.

### 0885 src/mvdm-host/softpc.new/base/ccpu386/iret.c

iret.c

Real/V86, nested-task, same-level and outer-level interrupt return; SS cache and flags restoration

Retain existing scoped SS.B stack-pointer correction; see detailed evidence below. No new gap.

Reviewed preimage SHA256 90eddd6944d48798fc61723f68d845aa68eb9ff84c2188c3eb10576b61735c90. Current SHA256 90eddd6944d48798fc61723f68d845aa68eb9ff84c2188c3eb10576b61735c90.

### 0886 src/mvdm-host/softpc.new/base/ccpu386/iret.h

iret.h

IRET declaration

Retain original ABI.

Reviewed preimage SHA256 f42e29352d0d455320a6bb251981e9e1ad03812797c2d5bbc390bb87eab28a85. Current SHA256 f42e29352d0d455320a6bb251981e9e1ad03812797c2d5bbc390bb87eab28a85.

### 0887 src/mvdm-host/softpc.new/base/ccpu386/jcxz.c

jcxz.c

JCXZ/JECXZ select CX/ECX then update_relative_ip

Retain original selected behavior.

Reviewed preimage SHA256 b6e19055754a8a9532c1b0b5fa3553e012fe7573f246bfa48b127e3b9846d1ab. Current SHA256 b6e19055754a8a9532c1b0b5fa3553e012fe7573f246bfa48b127e3b9846d1ab.

### 0888 src/mvdm-host/softpc.new/base/ccpu386/jcxz.h

jcxz.h

Both counter-jump declarations

Retain original ABI.

Reviewed preimage SHA256 903d900d9de1767ba0e3b9bf871160ab54c7cce5671f296e3f5ad5b4f0693a73. Current SHA256 903d900d9de1767ba0e3b9bf871160ab54c7cce5671f296e3f5ad5b4f0693a73.

### 0889 src/mvdm-host/softpc.new/base/ccpu386/jmp.c

jmp.c

JMPF task/same-level validation, JMPN limit, JMPR relative update

Selected XP algorithm retained; non-ANSI and disabled real-mode-limit branches excluded under original conditions.

Reviewed preimage SHA256 84be73d58cce92facf0326448378b12002b5ca80eef61ad80e7375ad3537fe8b. Current SHA256 84be73d58cce92facf0326448378b12002b5ca80eef61ad80e7375ad3537fe8b.

### 0890 src/mvdm-host/softpc.new/base/ccpu386/jmp.h

jmp.h

Far pair, near offset and relative signatures

Retain original ABI.

Reviewed preimage SHA256 9becf2641afa260b98c6067e21e8312244396ccc324e61810a9be76a4b5dc7b7. Current SHA256 9becf2641afa260b98c6067e21e8312244396ccc324e61810a9be76a4b5dc7b7.

### 0891 src/mvdm-host/softpc.new/base/ccpu386/jxx.c

jxx.c

All 16 condition predicates to shared relative-IP helper

Retain original complete group.

Reviewed preimage SHA256 87d024e64aaa4b6f30839b18fd5bd2dec9b7b0f7111b0f3b678a8df9f24a96d3. Current SHA256 87d024e64aaa4b6f30839b18fd5bd2dec9b7b0f7111b0f3b678a8df9f24a96d3.

### 0892 src/mvdm-host/softpc.new/base/ccpu386/jxx.h

jxx.h

All 16 matching jump declarations

Retain original complete group.

Reviewed preimage SHA256 a4d6d07102a48392fc0f77bed3f59273203743008780532860b65461a3dd4de5. Current SHA256 a4d6d07102a48392fc0f77bed3f59273203743008780532860b65461a3dd4de5.

### 0893 src/mvdm-host/softpc.new/base/ccpu386/lahf.c

lahf.c

Flags to architectural AH bit layout

Retain original implementation.

Reviewed preimage SHA256 73c712b0aa56e9071e5140ceeba137e3a668e74abc9fe5a3368c9b9dfbd2c1a0. Current SHA256 73c712b0aa56e9071e5140ceeba137e3a668e74abc9fe5a3368c9b9dfbd2c1a0.

### 0894 src/mvdm-host/softpc.new/base/ccpu386/lahf.h

lahf.h

LAHF declaration

Retain original ABI.

Reviewed preimage SHA256 e053ff802e737747a81ffa28c082434e78a3c61a6ed580788f986e5071b8dd5d. Current SHA256 e053ff802e737747a81ffa28c082434e78a3c61a6ed580788f986e5071b8dd5d.

### 0895 src/mvdm-host/softpc.new/base/ccpu386/lar.c

lar.c

Descriptor validation, privilege/type filtering, access-right result/ZF

Retain original selector/CPU_DESCR path.

Reviewed preimage SHA256 909ec13eff2ef855cd04068b273738fcc1abfc8d8ed8755a53b0b2f57cac3bb3. Current SHA256 909ec13eff2ef855cd04068b273738fcc1abfc8d8ed8755a53b0b2f57cac3bb3.

### 0896 src/mvdm-host/softpc.new/base/ccpu386/lar.h

lar.h

LAR result pointer and selector

Retain original ABI.

Reviewed preimage SHA256 1ed78dc5542135fd14032edab9a182d612deecfc3abc57a8dc8ce79d9c8415fe. Current SHA256 1ed78dc5542135fd14032edab9a182d612deecfc3abc57a8dc8ce79d9c8415fe.

### 0897 src/mvdm-host/softpc.new/base/ccpu386/lea.c

lea.c

Decoded effective address returned to destination

Retain original helper; address decoding stays in dispatcher.

Reviewed preimage SHA256 a08e863075eb772938f04b0ba0ff96fa88442657233ee94276068020103b18c9. Current SHA256 a08e863075eb772938f04b0ba0ff96fa88442657233ee94276068020103b18c9.

### 0898 src/mvdm-host/softpc.new/base/ccpu386/lea.h

lea.h

LEA result and address shape

Retain original ABI.

Reviewed preimage SHA256 1a55f0df697cf96c1c43f700747c86168ccf12dd933239ed9de857aa5a92fa0f. Current SHA256 1a55f0df697cf96c1c43f700747c86168ccf12dd933239ed9de857aa5a92fa0f.

### 0899 src/mvdm-host/softpc.new/base/ccpu386/leave.c

leave.c

LEAVE16/32 validate stack, set SP then pop frame pointer

Retain original fault-before-update sequence.

Reviewed preimage SHA256 937d3dbec0cc052a8da1b1f835a476c61d5bea1aa018e7339904c410b2d61a9b. Current SHA256 937d3dbec0cc052a8da1b1f835a476c61d5bea1aa018e7339904c410b2d61a9b.

### 0900 src/mvdm-host/softpc.new/base/ccpu386/leave.h

leave.h

Both leave declarations

Retain original ABI.

Reviewed preimage SHA256 d638740a2bd5540a32e02d9fe9653e84e068c9ee1eaa72c9fd69030bdde446b1. Current SHA256 d638740a2bd5540a32e02d9fe9653e84e068c9ee1eaa72c9fd69030bdde446b1.

### 0901 src/mvdm-host/softpc.new/base/ccpu386/lgdt.c

lgdt.c

LGDT16/32 update descriptor table limit/base, 24-bit masking for 16-bit form

Selected original retained; non-ANSI and DOUBLE_CPU alternatives excluded.

Reviewed preimage SHA256 9b524b4abdf40b5484a97e24dda67c8982d42723bbfc6a3e4edf5212767d9bb3. Current SHA256 9b524b4abdf40b5484a97e24dda67c8982d42723bbfc6a3e4edf5212767d9bb3.

### 0902 src/mvdm-host/softpc.new/base/ccpu386/lgdt.h

lgdt.h

Both two-element operand signatures

Retain original ABI.

Reviewed preimage SHA256 c1321ee7a9883f046e971efd258b1ed014db1b96783e495163a9bea38840537e. Current SHA256 c1321ee7a9883f046e971efd258b1ed014db1b96783e495163a9bea38840537e.

### 0903 src/mvdm-host/softpc.new/base/ccpu386/lidt.c

lidt.c

LIDT16/32 table update and width behavior

Selected original retained; only non-ANSI branches excluded.

Reviewed preimage SHA256 b58db9147437a461725a13ecbcf616bdeed82b3ee0869abad000705e468f4036. Current SHA256 b58db9147437a461725a13ecbcf616bdeed82b3ee0869abad000705e468f4036.

### 0904 src/mvdm-host/softpc.new/base/ccpu386/lidt.h

lidt.h

Matching table operand declarations

Retain original ABI.

Reviewed preimage SHA256 27f43d11a4e0e5fa1e899ca9d1a49f7fde9ddf4f9f97debc23aa693bb27890c6. Current SHA256 27f43d11a4e0e5fa1e899ca9d1a49f7fde9ddf4f9f97debc23aa693bb27890c6.

### 0905 src/mvdm-host/softpc.new/base/ccpu386/lldt.c

lldt.c

Null-selector reset; GDT/type/present validation before load

Retain original selected reset behavior; DONT_CLEAR_LDTR_ON_INVALID alternative excluded.

Reviewed preimage SHA256 5ecdbae7743218d491454286151def13de8c689e017f7ecfd40013d03b5de786. Current SHA256 5ecdbae7743218d491454286151def13de8c689e017f7ecfd40013d03b5de786.

### 0906 src/mvdm-host/softpc.new/base/ccpu386/lldt.h

lldt.h

LLDT selector argument

Retain original ABI.

Reviewed preimage SHA256 7dede51d3d2a929fb5629e83153551e2bf5327d2427967b397ce02731f4a9bb2. Current SHA256 7dede51d3d2a929fb5629e83153551e2bf5327d2427967b397ce02731f4a9bb2.

### 0907 src/mvdm-host/softpc.new/base/ccpu386/lmsw.c

lmsw.c

Preserve CR0 upper bits and prohibit clearing PE; update allowed low bits

Retain original implementation.

Reviewed preimage SHA256 62955c426e1f4be72ec6303d19213cf6b87dc537c1bebc9876e206351221d8c2. Current SHA256 62955c426e1f4be72ec6303d19213cf6b87dc537c1bebc9876e206351221d8c2.

### 0908 src/mvdm-host/softpc.new/base/ccpu386/lmsw.h

lmsw.h

LMSW operand declaration

Retain original ABI.

Reviewed preimage SHA256 ebdc4701fc2792b88d94c81779c677a36243af73631328007d5326e32799e9da. Current SHA256 ebdc4701fc2792b88d94c81779c677a36243af73631328007d5326e32799e9da.

### 0909 src/mvdm-host/softpc.new/base/ccpu386/localfm.c

localfm.c

Gdp and Cpu/Sas/Video vector definitions

Retain two concrete layout imports and line mapping; compiler evidence justifies headers, not line-offset concerns.

Reviewed preimage SHA256 3d572057f37ab640cda3d921b9231471801e21d0deb39dd672e442ed8027529a. Current SHA256 3d572057f37ab640cda3d921b9231471801e21d0deb39dd672e442ed8027529a.

### 0910 src/mvdm-host/softpc.new/base/ccpu386/loopxx.c

loopxx.c

Six CX/ECX decrement/condition operations using shared IP update

Retain original complete group.

Reviewed preimage SHA256 c42e16f41733b7bdc51530c0f69e605f15351d4aef193bd0fb58ccf526188220. Current SHA256 c42e16f41733b7bdc51530c0f69e605f15351d4aef193bd0fb58ccf526188220.

### 0911 src/mvdm-host/softpc.new/base/ccpu386/loopxx.h

loopxx.h

All six matching declarations

Retain original ABI.

Reviewed preimage SHA256 b030baaefab15e3defcae5eaa8d65e250be18cfd2efaa30a903a2d695f184bc7. Current SHA256 b030baaefab15e3defcae5eaa8d65e250be18cfd2efaa30a903a2d695f184bc7.

### 0912 src/mvdm-host/softpc.new/base/ccpu386/lsl.c

lsl.c

Descriptor kind/privilege validation, limit and ZF

Retain original descriptor provider and output semantics.

Reviewed preimage SHA256 0068a3727dd852dc5ff534d2c6252d0da702e9330f2c9dd4573975d94656ac0b. Current SHA256 0068a3727dd852dc5ff534d2c6252d0da702e9330f2c9dd4573975d94656ac0b.

### 0913 src/mvdm-host/softpc.new/base/ccpu386/lsl.h

lsl.h

LSL result/selector declaration

Retain original ABI.

Reviewed preimage SHA256 b2ddbe27f0be219a3bed98223ef20567fef40434acea0e35a00f3a0b994bef81. Current SHA256 b2ddbe27f0be219a3bed98223ef20567fef40434acea0e35a00f3a0b994bef81.

### 0914 src/mvdm-host/softpc.new/base/ccpu386/ltr.c

ltr.c

Validate TSS, mark descriptor busy, install task register cache

Retain original mapped descriptor write and cache ordering.

Reviewed preimage SHA256 f049e08405e4a88068665d347751afab1f11073847e1e371dbabb1de5934b5da. Current SHA256 f049e08405e4a88068665d347751afab1f11073847e1e371dbabb1de5934b5da.

### 0915 src/mvdm-host/softpc.new/base/ccpu386/ltr.h

ltr.h

LTR selector declaration

Retain original ABI.

Reviewed preimage SHA256 abc669c297df9a5aaecee85cb253fb4b76f4d2c4fbc298b7a19b0a73af8f1305. Current SHA256 abc669c297df9a5aaecee85cb253fb4b76f4d2c4fbc298b7a19b0a73af8f1305.

### 0916 src/mvdm-host/softpc.new/base/ccpu386/lxs.c

lxs.c

LDS/LES/LFS/LGS/LSS call MOV_SR before committing general-register offset

Selected original complete function group retained; only old non-ANSI branches excluded.

Reviewed preimage SHA256 89351699faaa58a99975e29456fbde3a49ba456e57f8c9676e0cb853a440760e. Current SHA256 89351699faaa58a99975e29456fbde3a49ba456e57f8c9676e0cb853a440760e.

### 0917 src/mvdm-host/softpc.new/base/ccpu386/lxs.h

lxs.h

Original LXS segment/offset pointer interface, paired with lxs.c and decoder segment loads. No selected interface difference.

Reviewed preimage SHA256 45b7b93b805e681a405086426a6655f9e377aa4d9860acf77391f5a34beaf171. Current SHA256 45b7b93b805e681a405086426a6655f9e377aa4d9860acf77391f5a34beaf171.

### 0918 src/mvdm-host/softpc.new/base/ccpu386/mov.c

mov.c

Whole CR/DR move implementation, masks and validation. Only original SPC486 arm is error-excluded; SPC386 code is XP. c_main1352/1362/reset4884 and debug-state restoration581 use these providers. No change.

Reviewed preimage SHA256 e23fe46baeb72051b7d661ce3a002eb037d751de29fdd6726e67dbfab22dcb24. Current SHA256 e23fe46baeb72051b7d661ce3a002eb037d751de29fdd6726e67dbfab22dcb24.

### 0919 src/mvdm-host/softpc.new/base/ccpu386/mov.h

mov.h

Original control/debug register move declarations match918. No change.

Reviewed preimage SHA256 cfe4d0513b0674e0bac553ffa7e0fd9dae8a5a7e869014164578e00f66d1b7b4. Current SHA256 cfe4d0513b0674e0bac553ffa7e0fd9dae8a5a7e869014164578e00f66d1b7b4.

### 0920 src/mvdm-host/softpc.new/base/ccpu386/movsx.c

movsx.c

Whole sign-extension implementation, caller-owned destination and source-width operand; decoder1746/1754/1764. XP unchanged.

Reviewed preimage SHA256 148642378432b6317f714ef7bbaee0096326b4729220b294c07f4825cb0970ee. Current SHA256 148642378432b6317f714ef7bbaee0096326b4729220b294c07f4825cb0970ee.

### 0921 src/mvdm-host/softpc.new/base/ccpu386/movsx.h

movsx.h

MOVSX pointer/scalar signature matches920. XP unchanged.

Reviewed preimage SHA256 2edbce182a068662fe003d92c58420accc9567a9f2e74f1d4062fb34330102e4. Current SHA256 2edbce182a068662fe003d92c58420accc9567a9f2e74f1d4062fb34330102e4.

### 0922 src/mvdm-host/softpc.new/base/ccpu386/mul.c

mul.c

Whole unsigned multiplication implementations and CPU flags/register outputs; original high/low arithmetic helpers retained. XP unchanged.

Reviewed preimage SHA256 dc89c0c235dd2081bf9ac9faab160de07fffedc8a0517310b19353dac461d46e. Current SHA256 dc89c0c235dd2081bf9ac9faab160de07fffedc8a0517310b19353dac461d46e.

### 0923 src/mvdm-host/softpc.new/base/ccpu386/mul.h

mul.h

All multiply-width declarations match922 and decoder arithmetic dispatch. XP unchanged.

Reviewed preimage SHA256 83ced53a2ba55ec022123648661bc065c6318ab0e9c21fa14367bb23eacbec82. Current SHA256 83ced53a2ba55ec022123648661bc065c6318ab0e9c21fa14367bb23eacbec82.

### 0924 src/mvdm-host/softpc.new/base/ccpu386/neg.c

neg.c

Whole operand-size negation and flag update, borrowed result pointer. XP unchanged.

Reviewed preimage SHA256 940311ad6bfc1d7f5767d8e20d6345f4f1e05f0c6fe79cb0baf84ea804fbdf7b. Current SHA256 940311ad6bfc1d7f5767d8e20d6345f4f1e05f0c6fe79cb0baf84ea804fbdf7b.

### 0925 src/mvdm-host/softpc.new/base/ccpu386/neg.h

neg.h

Complete NEG signature matches924. XP unchanged.

Reviewed preimage SHA256 6c8a312e8416a1be0ede225d3f32afbf405517ae6553427b05353a0a76f35602. Current SHA256 6c8a312e8416a1be0ede225d3f32afbf405517ae6553427b05353a0a76f35602.

### 0926 src/mvdm-host/softpc.new/base/ccpu386/newnpx.h

newnpx.h

Complete NPX declarations, save-instruction/data-pointer macros, operand-type enum and FPtype. Original selector/EIP/EA fields retained, no native pointer substituted. XP unchanged.

Reviewed preimage SHA256 d49c9130d4a8a47c030ea9b25f2e3a813f536d50bf6e83a29a1ad81977ecd61f. Current SHA256 d49c9130d4a8a47c030ea9b25f2e3a813f536d50bf6e83a29a1ad81977ecd61f.

### 0927 src/mvdm-host/softpc.new/base/ccpu386/nop.c

nop.c

Whole no-op CPU provider, no side-effect/lifetime contract added. XP unchanged.

Reviewed preimage SHA256 4ff3ae48d31f6b5c02c5d17c6744efbf2e47ef90fe4e0fe8400bbd3e7fcd4056. Current SHA256 4ff3ae48d31f6b5c02c5d17c6744efbf2e47ef90fe4e0fe8400bbd3e7fcd4056.

### 0928 src/mvdm-host/softpc.new/base/ccpu386/nop.h

nop.h

Complete NOP declaration. XP unchanged.

Reviewed preimage SHA256 8678ec755be015f11e54830b155d667164612f91728ec3332eb1ee9ac0ef059c. Current SHA256 8678ec755be015f11e54830b155d667164612f91728ec3332eb1ee9ac0ef059c.

### 0929 src/mvdm-host/softpc.new/base/ccpu386/not.c

not.c

Whole complement provider writes borrowed operand only; actual decoder4105/4159/4166. XP unchanged.

Reviewed preimage SHA256 17474d229eccda6743c80e5f9cf4b8697c1a923c6b9a315f7bd7a486edf48df2. Current SHA256 17474d229eccda6743c80e5f9cf4b8697c1a923c6b9a315f7bd7a486edf48df2.

### 0930 src/mvdm-host/softpc.new/base/ccpu386/not.h

not.h

Complete NOT signature matches929. XP unchanged.

Reviewed preimage SHA256 d80f9bbe4cf01100f5ec6c9e773c5b41fcae2ec0ad515b7a8b56113eab048388. Current SHA256 d80f9bbe4cf01100f5ec6c9e773c5b41fcae2ec0ad515b7a8b56113eab048388.

### 0931 src/mvdm-host/softpc.new/base/ccpu386/ntthread.c

ntthread.c

Whole TLS admission, nested simulation/exception buffers, thread lifecycle and normal longjmp path; retained native-unwind and completed-instruction adaptations reviewed below. No newly incomplete XP contract.

Reviewed preimage SHA256 fac5ab74e54b1ac3fb71b27b7b12ba888d197c56d909816d6051237f10f054c5. Current SHA256 fac5ab74e54b1ac3fb71b27b7b12ba888d197c56d909816d6051237f10f054c5.

### 0932 src/mvdm-host/softpc.new/base/ccpu386/ntthread.h

ntthread.h

All original declarations plus exact-frame abandon, completion marker and shared return constant. Real providers931 and consumers c_main/DPMI match. No change.

Reviewed preimage SHA256 e9801f25759a41d1bc0fbdf47aa4dd5bc080d508fbd8a969d11fd9de04cf7639. Current SHA256 e9801f25759a41d1bc0fbdf47aa4dd5bc080d508fbd8a969d11fd9de04cf7639.

### 0933 src/mvdm-host/softpc.new/base/ccpu386/or.c

or.c

Whole operand OR and CPU flags, destination borrowed. XP unchanged.

Reviewed preimage SHA256 4fd060dfc6d94702abd39644106ec8194e097df1ae24092b08c22821d4782bcf. Current SHA256 4fd060dfc6d94702abd39644106ec8194e097df1ae24092b08c22821d4782bcf.

### 0934 src/mvdm-host/softpc.new/base/ccpu386/or.h

or.h

Complete OR signature matches933. XP unchanged.

Reviewed preimage SHA256 4c69f88044b378f4e768244d75c96f6f9d3a6269bdb7c6015d523b75a4525468. Current SHA256 4c69f88044b378f4e768244d75c96f6f9d3a6269bdb7c6015d523b75a4525468.

### 0935 src/mvdm-host/softpc.new/base/ccpu386/out.c

out.c

All8/16/32-bit port operations. Selected !PIG/non-SFELLOW path invokes original adapter arrays directly;32-bit output uses two16-bit writes. Only original SFELLOW branch is error-excluded. No extra port mechanism.

Reviewed preimage SHA256 609d1ed1423065476207125a7bf4de41b8a1bc74f07b221d973e1b25f36f369b. Current SHA256 609d1ed1423065476207125a7bf4de41b8a1bc74f07b221d973e1b25f36f369b.

### 0936 src/mvdm-host/softpc.new/base/ccpu386/out.h

out.h

Three original port/data signatures match935 and c_main2323/2348/2363,3858–4011. No change.

Reviewed preimage SHA256 cf2836e5f63a2fb7320d56787acb85d11fcf4577bd3e67c693244759c790b859. Current SHA256 cf2836e5f63a2fb7320d56787acb85d11fcf4577bd3e67c693244759c790b859.

### 0937 src/mvdm-host/softpc.new/base/ccpu386/pigger_c.h

pigger_c.h

Original guarded Pig constant preserved. Header availability does not enable PIG execution; product profile does not define PIG. No invented migration obligation.

Reviewed preimage SHA256 60084b4d3e48f9dd335af1f26426ea5446a8ae6838387f5cddf28bc3d3a8aa21. Current SHA256 60084b4d3e48f9dd335af1f26426ea5446a8ae6838387f5cddf28bc3d3a8aa21.

### 0938 src/mvdm-host/softpc.new/base/ccpu386/pop.c

pop.c

Whole stack-pop and segment-pop handling uses original stack validation/access and segment cache operations. XP unchanged.

Reviewed preimage SHA256 e399d1abdb6336cef5de1fbbd6eb8df68f9e1019f482224254f1821759ff8c05. Current SHA256 e399d1abdb6336cef5de1fbbd6eb8df68f9e1019f482224254f1821759ff8c05.

### 0939 src/mvdm-host/softpc.new/base/ccpu386/pop.h

pop.h

All pop declarations match938 and decoder. XP unchanged.

Reviewed preimage SHA256 168a56d728924f2ab95e18e3c157bd63d0dacf71c22504f2b09b9f5e1e6a5fe6. Current SHA256 168a56d728924f2ab95e18e3c157bd63d0dacf71c22504f2b09b9f5e1e6a5fe6.

### 0940 src/mvdm-host/softpc.new/base/ccpu386/popa.c

popa.c

Whole POPA/POPAD register restore and skipped saved stack slot. Decoder2103/2107. XP unchanged.

Reviewed preimage SHA256 a09e6e6a405f9e962f8fef34831e9a148585407e8b4c8fef90f5ec56cf30eb94. Current SHA256 a09e6e6a405f9e962f8fef34831e9a148585407e8b4c8fef90f5ec56cf30eb94.

### 0941 src/mvdm-host/softpc.new/base/ccpu386/popa.h

popa.h

Both declarations match940. XP unchanged.

Reviewed preimage SHA256 91152c494fce46388917e6cadba5d4dea9d5eb9c56c6c83228baacd530ba1cc7. Current SHA256 91152c494fce46388917e6cadba5d4dea9d5eb9c56c6c83228baacd530ba1cc7.

### 0942 src/mvdm-host/softpc.new/base/ccpu386/popf.c

popf.c

Whole POPF/POPFD: validates stack, uses setFLAGS/c_setEFLAGS, preserves VM/RF on POPFD, retains original newer-bit diagnostic. Decoder2890/2894. XP unchanged.

Reviewed preimage SHA256 bba8f8762295d9800ac68969ca8bd63eeaab305212e3844dd4419526d2156aae. Current SHA256 bba8f8762295d9800ac68969ca8bd63eeaab305212e3844dd4419526d2156aae.

### 0943 src/mvdm-host/softpc.new/base/ccpu386/popf.h

popf.h

Both flags-pop declarations match942. XP unchanged.

Reviewed preimage SHA256 cc254e5ee9f87ca7531f8e042de2d1f53ed3739a6d02063843225791d5ab954f. Current SHA256 cc254e5ee9f87ca7531f8e042de2d1f53ed3739a6d02063843225791d5ab954f.

### 0944 src/mvdm-host/softpc.new/base/ccpu386/push.c

push.c

Whole push provider, original stack width and validation. XP unchanged.

Reviewed preimage SHA256 bd08be8ce1b5e11c1f717bd78aa3a5919826218272e057738afc75ac0f6f8d2c. Current SHA256 bd08be8ce1b5e11c1f717bd78aa3a5919826218272e057738afc75ac0f6f8d2c.

### 0945 src/mvdm-host/softpc.new/base/ccpu386/push.h

push.h

Complete push signature matches944. XP unchanged.

Reviewed preimage SHA256 6a69390b6ca862a1ef2f699fd648241b3cd3cd9944ea0d8da4765462b1ed0f88. Current SHA256 6a69390b6ca862a1ef2f699fd648241b3cd3cd9944ea0d8da4765462b1ed0f88.

### 0946 src/mvdm-host/softpc.new/base/ccpu386/pusha.c

pusha.c

Whole register push and saved original stack value sequence; decoder2097. XP unchanged.

Reviewed preimage SHA256 c56589f1699312d88d0d2f474716f3fc4b6429c8cd5ab953c6f0a879b1a4760e. Current SHA256 c56589f1699312d88d0d2f474716f3fc4b6429c8cd5ab953c6f0a879b1a4760e.

### 0947 src/mvdm-host/softpc.new/base/ccpu386/pusha.h

pusha.h

All register-push declarations match946. XP unchanged.

Reviewed preimage SHA256 2e0c9d5409bfdf77de2850a281e23dfaa862988bb04718b892f619f8788d2c54. Current SHA256 2e0c9d5409bfdf77de2850a281e23dfaa862988bb04718b892f619f8788d2c54.

### 0948 src/mvdm-host/softpc.new/base/ccpu386/pushf.c

pushf.c

Whole PUSHF validates space, reads CPU flags and clears VM/RF only in saved image; decoder2876. XP unchanged.

Reviewed preimage SHA256 76ae8a06876445922ff0c38072384b426616393145a2e1c1c05143a16069d0a2. Current SHA256 76ae8a06876445922ff0c38072384b426616393145a2e1c1c05143a16069d0a2.

### 0949 src/mvdm-host/softpc.new/base/ccpu386/pushf.h

pushf.h

Complete PUSHF declaration matches948. XP unchanged.

Reviewed preimage SHA256 f9b5a23537c770732fedbd5d0465d3383497a5c773c97fe7a35f572ecda9b9fc. Current SHA256 f9b5a23537c770732fedbd5d0465d3383497a5c773c97fe7a35f572ecda9b9fc.

### 0950 src/mvdm-host/softpc.new/base/ccpu386/rcl.c

rcl.c

Whole through-carry left rotation, width/count handling and original flags. XP unchanged.

Reviewed preimage SHA256 1be9419c7b73dd263b415d0f52d1c6320c3c905229fff38d2e821917d59b1e3e. Current SHA256 1be9419c7b73dd263b415d0f52d1c6320c3c905229fff38d2e821917d59b1e3e.

### 0951 src/mvdm-host/softpc.new/base/ccpu386/rcl.h

rcl.h

Complete width-specific declarations match950 and decoder rotate table. XP unchanged.

Reviewed preimage SHA256 8ff2f77b3219404f54f9fecc548c489088690bd3f603e2a46f3a32c3640283b4. Current SHA256 8ff2f77b3219404f54f9fecc548c489088690bd3f603e2a46f3a32c3640283b4.

### 0952 src/mvdm-host/softpc.new/base/ccpu386/rcr.c

rcr.c

Whole through-carry right rotation and flag handling. XP unchanged.

Reviewed preimage SHA256 5b4b200e535531787b0c5582ab24c94b491a9175e380d0eca58d4acc8e1357d0. Current SHA256 5b4b200e535531787b0c5582ab24c94b491a9175e380d0eca58d4acc8e1357d0.

### 0953 src/mvdm-host/softpc.new/base/ccpu386/rcr.h

rcr.h

Complete declarations match952. XP unchanged.

Reviewed preimage SHA256 d0ccc90a5c279af3ecd7b057642f036bd77aa863ba4484305ffa65606a6426a9. Current SHA256 d0ccc90a5c279af3ecd7b057642f036bd77aa863ba4484305ffa65606a6426a9.

### 0954 src/mvdm-host/softpc.new/base/ccpu386/ret.c

ret.c

Whole near/far return including real/protected privilege checks and destination stack restore. Original TAKE_REAL_MODE_LIMIT_FAULT arm excluded; existing one-predicate SS width repair retained with prior negative-control evidence below. No new repair.

Reviewed preimage SHA256 6d3e32a277b742683235393cd32c60dd740bcd2dc71017df006f2aeebe9ab305. Current SHA256 6d3e32a277b742683235393cd32c60dd740bcd2dc71017df006f2aeebe9ab305.

### 0955 src/mvdm-host/softpc.new/base/ccpu386/ret.h

ret.h

Complete return declarations match954 and CA/CB decoder handlers. XP unchanged.

Reviewed preimage SHA256 ebc8dc1ed086e4147938447c7be2c0d77c9d4507793f7b2783346917908ba641. Current SHA256 ebc8dc1ed086e4147938447c7be2c0d77c9d4507793f7b2783346917908ba641.

### 0956 src/mvdm-host/softpc.new/base/ccpu386/rol.c

rol.c

Whole rotate-left implementations and original flags/count rules. XP unchanged.

Reviewed preimage SHA256 06f2024dd247c9514224ddfa71836047f4978a03afb5467c1bd3e971433209dd. Current SHA256 06f2024dd247c9514224ddfa71836047f4978a03afb5467c1bd3e971433209dd.

### 0957 src/mvdm-host/softpc.new/base/ccpu386/rol.h

rol.h

Complete declarations match956. XP unchanged.

Reviewed preimage SHA256 bab717e793cfbf532d987ddb651ab344b59019cc2157ea58db305dcbe84b557f. Current SHA256 bab717e793cfbf532d987ddb651ab344b59019cc2157ea58db305dcbe84b557f.

### 0958 src/mvdm-host/softpc.new/base/ccpu386/ror.c

ror.c

Whole rotate-right implementations and original flags/count rules. XP unchanged.

Reviewed preimage SHA256 26b745a76e5c4996aaa3e6d4b504892380cdf2793eb6d22e471640158f05c23e. Current SHA256 26b745a76e5c4996aaa3e6d4b504892380cdf2793eb6d22e471640158f05c23e.

### 0959 src/mvdm-host/softpc.new/base/ccpu386/ror.h

ror.h

Complete declarations match958. XP unchanged.

Reviewed preimage SHA256 c53afc3131e88bdcd90239dd29a2a0632d64659e209c54cbfdeaf48afe28c5bc. Current SHA256 c53afc3131e88bdcd90239dd29a2a0632d64659e209c54cbfdeaf48afe28c5bc.

### 0960 src/mvdm-host/softpc.new/base/ccpu386/rsrvd.c

rsrvd.c

Whole invalid/reserved opcode handler, original exception owner. Decoder1268/1282. XP unchanged.

Reviewed preimage SHA256 2a0a8f02ac80c40d671f0b9867e9c54f6f5c4569c6cd0a0c5b2e4a7fe7380697. Current SHA256 2a0a8f02ac80c40d671f0b9867e9c54f6f5c4569c6cd0a0c5b2e4a7fe7380697.

### 0961 src/mvdm-host/softpc.new/base/ccpu386/rsrvd.h

rsrvd.h

Complete reserved-op declaration matches960. XP unchanged.

Reviewed preimage SHA256 29dcf14210c17989daa620d3bf9e4777cad4a8cef36d7c0963f550f4f49679ed. Current SHA256 29dcf14210c17989daa620d3bf9e4777cad4a8cef36d7c0963f550f4f49679ed.

### 0962 src/mvdm-host/softpc.new/base/ccpu386/sahf.c

sahf.c

Whole AH-to-flags transfer, original selected low flags. Decoder2918. XP unchanged.

Reviewed preimage SHA256 b4a0524429b073b8232a463316d8fe7e62d2197e862fcd9188d4161f72825994. Current SHA256 b4a0524429b073b8232a463316d8fe7e62d2197e862fcd9188d4161f72825994.

### 0963 src/mvdm-host/softpc.new/base/ccpu386/sahf.h

sahf.h

Complete SAHF declaration matches962. XP unchanged.

Reviewed preimage SHA256 1d25551d91093e28035213c7c7d350bf117dccedb8e593a173e5a9d339514f29. Current SHA256 1d25551d91093e28035213c7c7d350bf117dccedb8e593a173e5a9d339514f29.

### 0964 src/mvdm-host/softpc.new/base/ccpu386/sar.c

sar.c

Whole arithmetic-right-shift width/count/flag implementation. XP unchanged.

Reviewed preimage SHA256 3510841fdc9bfb73a1960a0201888a08d49ae6a89f83c93a6fa1cc823292c81a. Current SHA256 3510841fdc9bfb73a1960a0201888a08d49ae6a89f83c93a6fa1cc823292c81a.

### 0965 src/mvdm-host/softpc.new/base/ccpu386/sar.h

sar.h

Complete declarations match964 and decoder shift dispatch. XP unchanged.

Reviewed preimage SHA256 7a7973d2385afb3b9b4dd7adf9c10a1f397638214dbdc4328fa2040672e4a51b. Current SHA256 7a7973d2385afb3b9b4dd7adf9c10a1f397638214dbdc4328fa2040672e4a51b.

### 0966 src/mvdm-host/softpc.new/base/ccpu386/sascdef.c

sascdef.c

Whole generated original SAS vector declarations and initializer. Exact XP selected vector order preserved; actual ccpusas4 registration369 and providers208/1538 match. Optional unsupported fallback slots are not falsely claimed as implemented; details below.

Reviewed preimage SHA256 a3594100247b6c44eb0679b81e9fed5abf800fafdb57116a8b1c1ab73f4a680e. Current SHA256 a3594100247b6c44eb0679b81e9fed5abf800fafdb57116a8b1c1ab73f4a680e.

### 0967 src/mvdm-host/softpc.new/base/ccpu386/sbb.c

`src/mvdm-host/softpc.new/base/ccpu386/sbb.c`

True

0/0

SBB uses existing CF in width-masked subtraction, then computes OF/CF/PF/ZF/SF/AF and stores result. Decoder c_main:1860–1865 and grouped immediate forms supply operand widths. No new migration repair.

Reviewed preimage SHA256 7aa758508ce4154e2116abadadec9a65855a5e1102b9369264a0b6955ae2dfb3. Current SHA256 7aa758508ce4154e2116abadadec9a65855a5e1102b9369264a0b6955ae2dfb3.

### 0968 src/mvdm-host/softpc.new/base/ccpu386/sbb.h

`src/mvdm-host/softpc.new/base/ccpu386/sbb.h`

True

0/0

Original SBB declaration(s), parameter widths and output pointer shapes match sbb.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 76e0601d35b198f1db092dcc142e57fb733bae0c5e29ef6f9d8f3a9860f6a3da. Current SHA256 76e0601d35b198f1db092dcc142e57fb733bae0c5e29ef6f9d8f3a9860f6a3da.

### 0969 src/mvdm-host/softpc.new/base/ccpu386/setxx.c

`src/mvdm-host/softpc.new/base/ccpu386/setxx.c`

True

0/0

All 16 SETcc predicates read CPU flags, produce 0/1 via IU32 output slot; c_main:1436 onward selects byte operand writeback. Does not write host memory or change flags. No new migration repair.

Reviewed preimage SHA256 b1612d26f1eba7d35b4b03aee42a8bbc4b7747b08becb545e578a59d89641279. Current SHA256 b1612d26f1eba7d35b4b03aee42a8bbc4b7747b08becb545e578a59d89641279.

### 0970 src/mvdm-host/softpc.new/base/ccpu386/setxx.h

`src/mvdm-host/softpc.new/base/ccpu386/setxx.h`

True

0/0

Original SETXX declaration(s), parameter widths and output pointer shapes match setxx.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 a6013ad373467d6015b6ee5801c2a8edb31bf5366136ad7594a0911d13e04281. Current SHA256 a6013ad373467d6015b6ee5801c2a8edb31bf5366136ad7594a0911d13e04281.

### 0971 src/mvdm-host/softpc.new/base/ccpu386/sgdt.c

`src/mvdm-host/softpc.new/base/ccpu386/sgdt.c`

False

0/0

SGDT16/32 return GDT limit/base pair from CPU shadow; decoder :1094–1095 chooses operand size and guest store. ANSI signatures retained; only original K&R alternative excluded. No new migration repair.

Reviewed preimage SHA256 7a45e7fc7a0f0f47456793181325c21ccf1ae04a6cfd15e6649d546cc686ca03. Current SHA256 7a45e7fc7a0f0f47456793181325c21ccf1ae04a6cfd15e6649d546cc686ca03.

### 0972 src/mvdm-host/softpc.new/base/ccpu386/sgdt.h

`src/mvdm-host/softpc.new/base/ccpu386/sgdt.h`

True

0/0

Original SGDT declaration(s), parameter widths and output pointer shapes match sgdt.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 7beaa55daff9b46c627acf4532f88eed40f698723b4e79095269f5e783feb607. Current SHA256 7beaa55daff9b46c627acf4532f88eed40f698723b4e79095269f5e783feb607.

### 0973 src/mvdm-host/softpc.new/base/ccpu386/shl.c

`src/mvdm-host/softpc.new/base/ccpu386/shl.c`

True

0/0

SHL masks count to five bits, returns before mutation for zero, computes carry from penultimate shift, handles one/multiple OF and updates width-masked result. No new migration repair.

Reviewed preimage SHA256 cb9bdcd0efd86f065e3219d9bc726b4b0782219fcbc37ed64d0dda9f16011ac9. Current SHA256 cb9bdcd0efd86f065e3219d9bc726b4b0782219fcbc37ed64d0dda9f16011ac9.

### 0974 src/mvdm-host/softpc.new/base/ccpu386/shl.h

`src/mvdm-host/softpc.new/base/ccpu386/shl.h`

True

0/0

Original SHL declaration(s), parameter widths and output pointer shapes match shl.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 b14f3f0e1bdbabf233e03ab7e2a553350336cb50cd90ee8866a2a413297c64be. Current SHA256 b14f3f0e1bdbabf233e03ab7e2a553350336cb50cd90ee8866a2a413297c64be.

### 0975 src/mvdm-host/softpc.new/base/ccpu386/shld.c

`src/mvdm-host/softpc.new/base/ccpu386/shld.c`

False

0/0

SHLD masks count, replicates 16-bit source, handles count-one without shifting by 32, preserves selected undefined-overflow policy. c_main.h:31 defines SET_UNDEFINED_SHxD_FLAG; only original alternative excluded. Decoder :1484–1512 supplies immediate/CL count. No new migration repair.

Reviewed preimage SHA256 df185717cc0a34a5ae4096850b453bfb95d20cd959f96021bfbd6996b427ceab. Current SHA256 df185717cc0a34a5ae4096850b453bfb95d20cd959f96021bfbd6996b427ceab.

### 0976 src/mvdm-host/softpc.new/base/ccpu386/shld.h

`src/mvdm-host/softpc.new/base/ccpu386/shld.h`

True

0/0

Original SHLD declaration(s), parameter widths and output pointer shapes match shld.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 eb20d3f81372834dbedc7a7a2fd554be416f37a71409b998b01e8f824a55efd5. Current SHA256 eb20d3f81372834dbedc7a7a2fd554be416f37a71409b998b01e8f824a55efd5.

### 0977 src/mvdm-host/softpc.new/base/ccpu386/shr.c

`src/mvdm-host/softpc.new/base/ccpu386/shr.c`

True

0/0

SHR uses unsigned IU32 operand, masked count, zero no-op, penultimate carry and sign-clear result; same decoder width convention as SHL. No new migration repair.

Reviewed preimage SHA256 57e14bd7d49f06f11087ade046607f850c4ba06b6fa4189abdb1d2339c04a791. Current SHA256 57e14bd7d49f06f11087ade046607f850c4ba06b6fa4189abdb1d2339c04a791.

### 0978 src/mvdm-host/softpc.new/base/ccpu386/shr.h

`src/mvdm-host/softpc.new/base/ccpu386/shr.h`

True

0/0

Original SHR declaration(s), parameter widths and output pointer shapes match shr.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 a341602dacacfcfe3b883ce6a9d5f40feb18bac09568ce1ceb51543b61d13c96. Current SHA256 a341602dacacfcfe3b883ce6a9d5f40feb18bac09568ce1ceb51543b61d13c96.

### 0979 src/mvdm-host/softpc.new/base/ccpu386/shrd.c

`src/mvdm-host/softpc.new/base/ccpu386/shrd.c`

False

0/0

SHRD count/16-bit concatenation/result-mask semantics retained; selected undefined-overflow path defined by c_main.h:31. Alternate original path excluded. Decoder :1559–1564 supplies count. No new migration repair.

Reviewed preimage SHA256 55b1443df12f9bfa16a093f1b490fc1441d462c2600d092594dfbd5fef2e2c20. Current SHA256 55b1443df12f9bfa16a093f1b490fc1441d462c2600d092594dfbd5fef2e2c20.

### 0980 src/mvdm-host/softpc.new/base/ccpu386/shrd.h

`src/mvdm-host/softpc.new/base/ccpu386/shrd.h`

True

0/0

Original SHRD declaration(s), parameter widths and output pointer shapes match shrd.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 4ea492a4e768689cac02d8012b40088274717b41bb3ba1de4187bd3d8484b79b. Current SHA256 4ea492a4e768689cac02d8012b40088274717b41bb3ba1de4187bd3d8484b79b.

### 0981 src/mvdm-host/softpc.new/base/ccpu386/sidt.c

`src/mvdm-host/softpc.new/base/ccpu386/sidt.c`

False

0/0

SIDT16/32 return IDT limit/base pair; selected ANSI function signatures and decoder selection intact. Only K&R declaration branch excluded. No new migration repair.

Reviewed preimage SHA256 0476b4263c1d31c39bb2d29b625fb7c7babfb7bbda16a5511f12479193819fbc. Current SHA256 0476b4263c1d31c39bb2d29b625fb7c7babfb7bbda16a5511f12479193819fbc.

### 0982 src/mvdm-host/softpc.new/base/ccpu386/sidt.h

`src/mvdm-host/softpc.new/base/ccpu386/sidt.h`

True

0/0

Original SIDT declaration(s), parameter widths and output pointer shapes match sidt.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 c89cc5c6c19770507d5ebdb28eca390daf7c91d10612c00a964e3e93e4738394. Current SHA256 c89cc5c6c19770507d5ebdb28eca390daf7c91d10612c00a964e3e93e4738394.

### 0983 src/mvdm-host/softpc.new/base/ccpu386/sldt.c

`src/mvdm-host/softpc.new/base/ccpu386/sldt.c`

True

0/0

SLDT returns CPU LDT selector through operand slot; c_main:1051–1052 owns instruction dispatch and guest writeback. No new migration repair.

Reviewed preimage SHA256 9d890dfa20c914307f1d0032de6310987bb31ca4088d2c6a3160c73248a1e0fb. Current SHA256 9d890dfa20c914307f1d0032de6310987bb31ca4088d2c6a3160c73248a1e0fb.

### 0984 src/mvdm-host/softpc.new/base/ccpu386/sldt.h

`src/mvdm-host/softpc.new/base/ccpu386/sldt.h`

True

0/0

Original SLDT declaration(s), parameter widths and output pointer shapes match sldt.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 1260fded5200ae2de0c1e0d22c470bcc7ddcd66036cdab096de51f2bc60a2fd3. Current SHA256 1260fded5200ae2de0c1e0d22c470bcc7ddcd66036cdab096de51f2bc60a2fd3.

### 0985 src/mvdm-host/softpc.new/base/ccpu386/smsw.c

`src/mvdm-host/softpc.new/base/ccpu386/smsw.c`

True

0/0

SMSW returns guest machine-status word through IU32 slot; c_main:1146–1147 owns operand/writeback. No new migration repair.

Reviewed preimage SHA256 3fe2a5f4856050f7628bcc05630b964fc9130393d35b8f5cfa05f1dba2a7d48f. Current SHA256 3fe2a5f4856050f7628bcc05630b964fc9130393d35b8f5cfa05f1dba2a7d48f.

### 0986 src/mvdm-host/softpc.new/base/ccpu386/smsw.h

`src/mvdm-host/softpc.new/base/ccpu386/smsw.h`

True

0/0

Original SMSW declaration(s), parameter widths and output pointer shapes match smsw.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 ba001bc0ca42aa5c073559a55b3974d0ca4f934088519e01141716a0df188f26. Current SHA256 ba001bc0ca42aa5c073559a55b3974d0ca4f934088519e01141716a0df188f26.

### 0987 src/mvdm-host/softpc.new/base/ccpu386/stc.c

`src/mvdm-host/softpc.new/base/ccpu386/stc.c`

True

0/0

STC sets CPU carry to one; direct c_main:4249–4250 call. No external native carry state. No new migration repair.

Reviewed preimage SHA256 379d7064e0cf7ab3f1e845308d4b6cee9b15a9b4bf7996cbd688f3e005f1e242. Current SHA256 379d7064e0cf7ab3f1e845308d4b6cee9b15a9b4bf7996cbd688f3e005f1e242.

### 0988 src/mvdm-host/softpc.new/base/ccpu386/stc.h

`src/mvdm-host/softpc.new/base/ccpu386/stc.h`

True

0/0

Original STC declaration(s), parameter widths and output pointer shapes match stc.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 178b1a8d44e309267cdfe83afe8607ff0c4eecde15aa3cbe5688026df34fc86c. Current SHA256 178b1a8d44e309267cdfe83afe8607ff0c4eecde15aa3cbe5688026df34fc86c.

### 0989 src/mvdm-host/softpc.new/base/ccpu386/std.c

`src/mvdm-host/softpc.new/base/ccpu386/std.c`

True

0/0

STD sets CPU direction flag to one; direct c_main:4280–4281 call. No new migration repair.

Reviewed preimage SHA256 0eca32fa5d865dedc2dc361530619d045d28df21b87d7a3cf7d67d0f34eb3897. Current SHA256 0eca32fa5d865dedc2dc361530619d045d28df21b87d7a3cf7d67d0f34eb3897.

### 0990 src/mvdm-host/softpc.new/base/ccpu386/std.h

`src/mvdm-host/softpc.new/base/ccpu386/std.h`

True

0/0

Original STD declaration(s), parameter widths and output pointer shapes match std.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 283f67e1847a1b4175f32b2e736fbcb23bc91da24beba9e4b8a08de17a4758f0. Current SHA256 283f67e1847a1b4175f32b2e736fbcb23bc91da24beba9e4b8a08de17a4758f0.

### 0991 src/mvdm-host/softpc.new/base/ccpu386/sti.c

`src/mvdm-host/softpc.new/base/ccpu386/sti.c`

True

0/0

STI sets CPU IF. Privilege check is correctly in c_main:4259–4261; instruction advancement and goto NEXT_INST preserve delayed interrupt boundary at :4264–4274. Not a missing check in sti.c. No new migration repair.

Reviewed preimage SHA256 46626f9daa2429f927ea9fb3de79e2d424080661d853e18d199dea8ea5eb4de3. Current SHA256 46626f9daa2429f927ea9fb3de79e2d424080661d853e18d199dea8ea5eb4de3.

### 0992 src/mvdm-host/softpc.new/base/ccpu386/sti.h

`src/mvdm-host/softpc.new/base/ccpu386/sti.h`

True

0/0

Original STI declaration(s), parameter widths and output pointer shapes match sti.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 28d3209c84583ce16bf4671556d599bfed40af55308def2dbc4e8593c16ddc1c. Current SHA256 28d3209c84583ce16bf4671556d599bfed40af55308def2dbc4e8593c16ddc1c.

### 0993 src/mvdm-host/softpc.new/base/ccpu386/str.c

`src/mvdm-host/softpc.new/base/ccpu386/str.c`

True

0/0

STR returns task register selector; decoder :1060 consumes operand slot. No host task/request identity semantics. No new migration repair.

Reviewed preimage SHA256 8fd9eb1da6c624483048745cba5c74178625edd3296dc6b7af854461fe21d772. Current SHA256 8fd9eb1da6c624483048745cba5c74178625edd3296dc6b7af854461fe21d772.

### 0994 src/mvdm-host/softpc.new/base/ccpu386/str.h

`src/mvdm-host/softpc.new/base/ccpu386/str.h`

True

0/0

Original STR declaration(s), parameter widths and output pointer shapes match str.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 ab98976246f1a0f30d8af61b384844ce572772d1fecab065e725bfe9fe9db73c. Current SHA256 ab98976246f1a0f30d8af61b384844ce572772d1fecab065e725bfe9fe9db73c.

### 0995 src/mvdm-host/softpc.new/base/ccpu386/stubs.c

`src/mvdm-host/softpc.new/base/ccpu386/stubs.c`

True

0/0

Original empty check_I/check_D/force_yoda plus do_condition_checks=FALSE retained byte-for-byte. c_main:598–599/861–863 and c_page check_D sites are diagnostic consumers; this file is not host/src/stubs.c. No missing host integration inferred from empty XP implementations. No new migration repair.

Reviewed preimage SHA256 e7490d8ae9a55d9be022e90031679b1101ae8c5c4e002a83507113e460d77a36. Current SHA256 e7490d8ae9a55d9be022e90031679b1101ae8c5c4e002a83507113e460d77a36.

### 0996 src/mvdm-host/softpc.new/base/ccpu386/sub.c

`src/mvdm-host/softpc.new/base/ccpu386/sub.c`

True

0/0

SUB width-masks difference and updates arithmetic flags before operand commit; c_main:1883–1888 and immediate groups supply sized operands. No new migration repair.

Reviewed preimage SHA256 6a7281bd316b7c5db13e1986c1ea315ab0881cc87115c7d75f27bc425327611f. Current SHA256 6a7281bd316b7c5db13e1986c1ea315ab0881cc87115c7d75f27bc425327611f.

### 0997 src/mvdm-host/softpc.new/base/ccpu386/sub.h

`src/mvdm-host/softpc.new/base/ccpu386/sub.h`

True

0/0

Original SUB declaration(s), parameter widths and output pointer shapes match sub.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 35b8329baf8e429ebb734e8a7961e824d1487ab4b564b883f6e7d9491c1da7b4. Current SHA256 35b8329baf8e429ebb734e8a7961e824d1487ab4b564b883f6e7d9491c1da7b4.

### 0998 src/mvdm-host/softpc.new/base/ccpu386/test.c

`src/mvdm-host/softpc.new/base/ccpu386/test.c`

True

0/0

TEST performs AND for flags without storing destination; CF/OF cleared, width determines SF. c_main:2612–2613 and immediate forms read operands then call. No new migration repair.

Reviewed preimage SHA256 762a8f9f9020fe0fec5925fbe3269a32902fcbf7d62cf7b3c69383226e09018c. Current SHA256 762a8f9f9020fe0fec5925fbe3269a32902fcbf7d62cf7b3c69383226e09018c.

### 0999 src/mvdm-host/softpc.new/base/ccpu386/test.h

`src/mvdm-host/softpc.new/base/ccpu386/test.h`

True

0/0

Original TEST declaration(s), parameter widths and output pointer shapes match test.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 067ba449e6b1c918addcabfa4a483e76281c16c223fd36e46320e9df2267c1e2. Current SHA256 067ba449e6b1c918addcabfa4a483e76281c16c223fd36e46320e9df2267c1e2.

### 1000 src/mvdm-host/softpc.new/base/ccpu386/univer_c.h

`src/mvdm-host/softpc.new/base/ccpu386/univer_c.h`

True

0/0

Original guarded ImpossibleConstraint=-1 constant; no resource ownership or Windows ABI. No deletion merely because no live direct consumer was found in selected CCPU sources. No new migration repair.

Reviewed preimage SHA256 be241ef045b48ab5744e5ff2c71e129e655e2acc4d0178e292afd7bc346a83fa. Current SHA256 be241ef045b48ab5744e5ff2c71e129e655e2acc4d0178e292afd7bc346a83fa.

### 1001 src/mvdm-host/softpc.new/base/ccpu386/verr.c

`src/mvdm-host/softpc.new/base/ccpu386/verr.c`

True

0/0

VERR validates GDT/LDT range, reads descriptor through supervisor page path, checks readable type and DPL/CPL/RPL, returns verdict in ZF; c_main:1079 consumes selector. No new migration repair.

Reviewed preimage SHA256 cbb859e52cda17d8f13d54e7b32943f02fffb4484167caf24e0929712c0a46bb. Current SHA256 cbb859e52cda17d8f13d54e7b32943f02fffb4484167caf24e0929712c0a46bb.

### 1002 src/mvdm-host/softpc.new/base/ccpu386/verr.h

`src/mvdm-host/softpc.new/base/ccpu386/verr.h`

True

0/0

Original VERR declaration(s), parameter widths and output pointer shapes match verr.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 e01b72592ae92582c9103798c6c00d3ab38626d12bb19b293f88ae7323a4f290. Current SHA256 e01b72592ae92582c9103798c6c00d3ab38626d12bb19b293f88ae7323a4f290.

### 1003 src/mvdm-host/softpc.new/base/ccpu386/verw.c

`src/mvdm-host/softpc.new/base/ccpu386/verw.c`

True

0/0

VERW validates descriptor and writable data type, DPL/CPL/RPL, then sets ZF; c_main:1080 consumes selector. Does not acquire new host object/lifetime. No new migration repair.

Reviewed preimage SHA256 77683adb3c25c808c70e23ff7745ed01251739ab3e50c281d39e8636b0a5926d. Current SHA256 77683adb3c25c808c70e23ff7745ed01251739ab3e50c281d39e8636b0a5926d.

### 1004 src/mvdm-host/softpc.new/base/ccpu386/verw.h

`src/mvdm-host/softpc.new/base/ccpu386/verw.h`

True

0/0

Original VERW declaration(s), parameter widths and output pointer shapes match verw.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 605ce0a5c003c33dea9046b26d435066f00ce4144a974f828353b99782bb9be6. Current SHA256 605ce0a5c003c33dea9046b26d435066f00ce4144a974f828353b99782bb9be6.

### 1005 src/mvdm-host/softpc.new/base/ccpu386/wait.c

`src/mvdm-host/softpc.new/base/ccpu386/wait.c`

True

0/0

WAIT body is the original no-op for this CPU engine; c_main:2867–2870 checks MP&&TS and raises Int7 first. No absent wait queue inferred from name. No new migration repair.

Reviewed preimage SHA256 d352dd44efb4482886e686c2c0b5ccedf9a40f55c98ac0dc27a56f5b4d44dc6c. Current SHA256 d352dd44efb4482886e686c2c0b5ccedf9a40f55c98ac0dc27a56f5b4d44dc6c.

### 1006 src/mvdm-host/softpc.new/base/ccpu386/wait.h

`src/mvdm-host/softpc.new/base/ccpu386/wait.h`

True

0/0

Original WAIT declaration(s), parameter widths and output pointer shapes match wait.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 c8ed7694a1a00ce2cf3948efa8bd704a130474fa693358050779254df7ab1e9e. Current SHA256 c8ed7694a1a00ce2cf3948efa8bd704a130474fa693358050779254df7ab1e9e.

### 1007 src/mvdm-host/softpc.new/base/ccpu386/wbinvd.c

`src/mvdm-host/softpc.new/base/ccpu386/wbinvd.c`

False

0/0

SPC486-only implementation excluded under original conditional. Decoder case at c_main:1299 has the same SPC486 split; no selected body omitted. No new migration repair.

Reviewed preimage SHA256 616312bdca374da6c763069c1a2ec6619e8972cf0a1b5a29a6acf947c63fc452. Current SHA256 616312bdca374da6c763069c1a2ec6619e8972cf0a1b5a29a6acf947c63fc452.

### 1008 src/mvdm-host/softpc.new/base/ccpu386/wbinvd.h

`src/mvdm-host/softpc.new/base/ccpu386/wbinvd.h`

True

0/0

Original WBINVD declaration(s), parameter widths and output pointer shapes match wbinvd.c and decoder signatures. SPC486 declarations retained despite excluded implementation; no deletion required. No new migration repair.

Reviewed preimage SHA256 14cd2df3d8c94243423e4ca25d031ce0e327076394c2fdb3abc9630c4544a807. Current SHA256 14cd2df3d8c94243423e4ca25d031ce0e327076394c2fdb3abc9630c4544a807.

### 1009 src/mvdm-host/softpc.new/base/ccpu386/xadd.c

`src/mvdm-host/softpc.new/base/ccpu386/xadd.c`

False

0/0

SPC486-only implementation excluded; c_main:1768–1783 selects Int6 in SPC386 profile. Header retained, no unsupported selected link expected. No new migration repair.

Reviewed preimage SHA256 5a375290a73d624ff8bf942e3c2d2daa5471cbe1a562463702660efd8c8a15a2. Current SHA256 5a375290a73d624ff8bf942e3c2d2daa5471cbe1a562463702660efd8c8a15a2.

### 1010 src/mvdm-host/softpc.new/base/ccpu386/xadd.h

`src/mvdm-host/softpc.new/base/ccpu386/xadd.h`

True

0/0

Original XADD declaration(s), parameter widths and output pointer shapes match xadd.c and decoder signatures. SPC486 declarations retained despite excluded implementation; no deletion required. No new migration repair.

Reviewed preimage SHA256 2f1d0fdd6e3e83ccaa6146b7897c17831b7a80bbd6de856f3bcc13a004a8de41. Current SHA256 2f1d0fdd6e3e83ccaa6146b7897c17831b7a80bbd6de856f3bcc13a004a8de41.

### 1011 src/mvdm-host/softpc.new/base/ccpu386/xchg.c

`src/mvdm-host/softpc.new/base/ccpu386/xchg.c`

True

0/0

XCHG exchanges two already-decoded IU32 operand slots without flag modification; c_main:2615 onward supplies guest operands/writeback and instruction framing. No new migration repair.

Reviewed preimage SHA256 dc09f676d5b3246f9243458c9284ff8d39f5651dea9a2956b179cd9158c291a8. Current SHA256 dc09f676d5b3246f9243458c9284ff8d39f5651dea9a2956b179cd9158c291a8.

### 1012 src/mvdm-host/softpc.new/base/ccpu386/xchg.h

`src/mvdm-host/softpc.new/base/ccpu386/xchg.h`

True

0/0

Original XCHG declaration(s), parameter widths and output pointer shapes match xchg.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 1bdf810e84a35c2e47496120f35cba384c7522e99a03fefb533e3ff628b93f54. Current SHA256 1bdf810e84a35c2e47496120f35cba384c7522e99a03fefb533e3ff628b93f54.

### 1013 src/mvdm-host/softpc.new/base/ccpu386/xlat.c

`src/mvdm-host/softpc.new/base/ccpu386/xlat.c`

True

0/0

XLAT commits supplied byte to AL; c_main:3716–3719 performs D_Z/F_Z guest memory access first, so the body intentionally has no independent address translation. No new migration repair.

Reviewed preimage SHA256 99328c616aa48f90ce2458c30e991045e4ffc842dcdea4c16c42ba462ac21a39. Current SHA256 99328c616aa48f90ce2458c30e991045e4ffc842dcdea4c16c42ba462ac21a39.

### 1014 src/mvdm-host/softpc.new/base/ccpu386/xlat.h

`src/mvdm-host/softpc.new/base/ccpu386/xlat.h`

True

0/0

Original XLAT declaration(s), parameter widths and output pointer shapes match xlat.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 188a7c610a4874f2d9c01d71579f75742bcf694bca055f7ed95cb1e0e1b64b5e. Current SHA256 188a7c610a4874f2d9c01d71579f75742bcf694bca055f7ed95cb1e0e1b64b5e.

### 1015 src/mvdm-host/softpc.new/base/ccpu386/xor.c

`src/mvdm-host/softpc.new/base/ccpu386/xor.c`

True

0/0

XOR combines already-sized operands, clears CF/OF and updates Z/S/P/AF plus destination. c_main:1899–1904 and immediate groups supply matching widths. No new migration repair.

Reviewed preimage SHA256 180d3f21396d075a1fbf7cee17b6ff34fa9d088c0c368ee44da218bc1f479ef7. Current SHA256 180d3f21396d075a1fbf7cee17b6ff34fa9d088c0c368ee44da218bc1f479ef7.

### 1016 src/mvdm-host/softpc.new/base/ccpu386/xor.h

`src/mvdm-host/softpc.new/base/ccpu386/xor.h`

True

0/0

Original XOR declaration(s), parameter widths and output pointer shapes match xor.c and decoder signatures. No host-facing ABI or lifecycle adaptation needed. No new migration repair.

Reviewed preimage SHA256 8fa02bb15dd79469b32e7724293a9a76bceb546a6b3ed0b2aaffc8006836cc8e. Current SHA256 8fa02bb15dd79469b32e7724293a9a76bceb546a6b3ed0b2aaffc8006836cc8e.

### 1017 src/mvdm-host/softpc.new/base/ccpu386/zfrsrvd.c

ccpu386/zfrsrvd.c

Original FPU reserved-operation dispatch and exception bridge; only SFELLOW/SPC486 alternatives excluded. Selected IRQ13 path retained; no XP migration gap.

Reviewed preimage SHA256 3a486eec2b74748178fe55378b3c7d3a2451f37d80b07af45338ca6931d992d0. Current SHA256 3a486eec2b74748178fe55378b3c7d3a2451f37d80b07af45338ca6931d992d0.

### 1018 src/mvdm-host/softpc.new/base/ccpu386/zfrsrvd.h

ccpu386/zfrsrvd.h

Original reserved FPU declaration consumed by CPU/FPU dispatch; retain ABI.

Reviewed preimage SHA256 56b49b2240619903366ac8ef5ed51a57904413d19ed34f6a97e306d49522f0eb. Current SHA256 56b49b2240619903366ac8ef5ed51a57904413d19ed34f6a97e306d49522f0eb.

### 1019 src/mvdm-host/softpc.new/base/comms/com.c

comms/com.c

Original UART registers, RX/TX, modem/loopback, init/reset/close and host callbacks; selected NTVDM source retained, platform alternatives excluded. No new provider/ABI gap.

Reviewed preimage SHA256 3ea3bc5f0732766a56c31f0095a2859c7128261151cdf72c231a16214e3f9ed1. Current SHA256 3ea3bc5f0732766a56c31f0095a2859c7128261151cdf72c231a16214e3f9ed1.

### 1020 src/mvdm-host/softpc.new/base/comms/printer.c

comms/printer.c

Original parallel-port register/state, timers and host LPT bridge; existing selected profile retained. No new migration issue.

Reviewed preimage SHA256 06d0ef79916f2579abf899869755511f44e46eb47d4030040892e9ff63f5f0b0. Current SHA256 06d0ef79916f2579abf899869755511f44e46eb47d4030040892e9ff63f5f0b0.

### 1021 src/mvdm-host/softpc.new/base/comms/printer_.c

comms/printer_.c

BIOS printer service and DOS-open/close bridge; retain actual host_lpt providers. Empty NEC-arm mapping residual described above.

Reviewed preimage SHA256 943ea45f0011967e054abf62d9fe8f7fc0aaac45f88c54ab2741d4d63b440da6. Current SHA256 943ea45f0011967e054abf62d9fe8f7fc0aaac45f88c54ab2741d4d63b440da6.

### 1022 src/mvdm-host/softpc.new/base/comms/prt_scrn.c

comms/prt_scrn.c

Original stub documents functionality moved to Intel bios4.rom; retain original file, not a missing host print-screen implementation.

Reviewed preimage SHA256 28917a6f56a29f1ad72bbac59a27cf2ad012e001746df74d96934522e86841d1. Current SHA256 28917a6f56a29f1ad72bbac59a27cf2ad012e001746df74d96934522e86841d1.

### 1023 src/mvdm-host/softpc.new/base/comms/rs232_io.c

comms/rs232_io.c

BIOS serial initialization, transmit/receive and status via original UART port interface; selected original retained.

Reviewed preimage SHA256 93ad09049f5405ec72ef1e384c74303ac63efead19c2e64874560daf9c22c51b. Current SHA256 93ad09049f5405ec72ef1e384c74303ac63efead19c2e64874560daf9c22c51b.

### 1024 src/mvdm-host/softpc.new/base/cpu/src/evid/vglob.c

cpu/src/evid/vglob.c

Original direct VGA field getter/setter provider, used by egacpu interface; retain original state owner.

Reviewed preimage SHA256 3aed97d21cd1e0f7eaf6f94a54b7a2724b500e2b74d771f475f127cbbca1fa66. Current SHA256 3aed97d21cd1e0f7eaf6f94a54b7a2724b500e2b74d771f475f127cbbca1fa66.

### 1025 src/mvdm-host/softpc.new/base/cvidc/accessfn.c

cvidc/accessfn.c

Original Cpu/Sas/Video accessor dispatch; actual initialized vectors supplied by ev_glue. No copied ABI or new migration gap.

Reviewed preimage SHA256 1e3e5e520c3f20df5f5039d0711a66f6acad04510c48af04a8a7a9cf4cf19ed1. Current SHA256 1e3e5e520c3f20df5f5039d0711a66f6acad04510c48af04a8a7a9cf4cf19ed1.

### 1026 src/mvdm-host/softpc.new/base/cvidc/cpu_c.h

cvidc/cpu_c.h

Original generated CPU constraints, target metadata and pointer macros; retain original declarations, do not infer selected x86 behavior merely from unused target constants.

Reviewed preimage SHA256 b8053aab0869cae44ec197df7937876f03858d7a50da834cc8d3199d7dc91a31. Current SHA256 b8053aab0869cae44ec197df7937876f03858d7a50da834cc8d3199d7dc91a31.

### 1027 src/mvdm-host/softpc.new/base/cvidc/cpu4gen.h

cvidc/cpu4gen.h

Original CPU vector slots and supported macros retained; unsupported alternatives explicitly excluded. Consumed by binding generator and cpu4.h.

Reviewed preimage SHA256 dc9153ef3d0ab7fda132ecba83f4b7555b555ecc9e63ffdd5ac75d372f617867. Current SHA256 dc9153ef3d0ab7fda132ecba83f4b7555b555ecc9e63ffdd5ac75d372f617867.

### 1028 src/mvdm-host/softpc.new/base/cvidc/cpuint_c.h

cvidc/cpuint_c.h

Original interrupt and ticker record layouts; retain original consumer-visible shapes.

Reviewed preimage SHA256 6d5a28e8e3922b63814ebeaeafce0c0176c69cb1d7ec2f900fe16d0eab9e195b. Current SHA256 6d5a28e8e3922b63814ebeaeafce0c0176c69cb1d7ec2f900fe16d0eab9e195b.

### 1029 src/mvdm-host/softpc.new/base/cvidc/ev_glue.c

cvidc/ev_glue.c

Generated VGA entry/table selection plus necessary selected-CCPU provider binding and CHAIN2 span adapter; retain bounded proven differences above.

Reviewed preimage SHA256 6e90af8b8a0ee9be242ff3895cabbd95b7d70452128f6d3a6d0a39bfd1276058. Current SHA256 6e90af8b8a0ee9be242ff3895cabbd95b7d70452128f6d3a6d0a39bfd1276058.

### 1030 src/mvdm-host/softpc.new/base/cvidc/evid_c.h

cvidc/evid_c.h

Original VGA state enums/layout, including scalar rotate/compare/care fields; retained producer/consumer representation.

Reviewed preimage SHA256 d9cafb094b5230db7f6be626f53d7b15048eb39ca30faace383cdd8bb8d5f21b. Current SHA256 d9cafb094b5230db7f6be626f53d7b15048eb39ca30faace383cdd8bb8d5f21b.

### 1031 src/mvdm-host/softpc.new/base/cvidc/evidfunc.c

cvidc/evidfunc.c

Original generated read/write/mark function tables; retained real table provider, no replacement algorithm.

Reviewed preimage SHA256 8fff7bbc6e43755371d22edc5c4d1d8e5ab793501019bbe74b738e43f006eda6. Current SHA256 8fff7bbc6e43755371d22edc5c4d1d8e5ab793501019bbe74b738e43f006eda6.

### 1032 src/mvdm-host/softpc.new/base/cvidc/evidfunc.h

cvidc/evidfunc.h

Original generated procedure declarations and table shapes matching implementation; retain ABI.

Reviewed preimage SHA256 31efdd4784c2b796f14965e4a7177595aec0924b8bf0a7950e6b6197c3f394d3. Current SHA256 31efdd4784c2b796f14965e4a7177595aec0924b8bf0a7950e6b6197c3f394d3.

### 1033 src/mvdm-host/softpc.new/base/cvidc/evidgen.h

cvidc/evidgen.h

Original video vector and macros with scoped direct-accessor selection; actual scratch-clobber evidence above, no new issue.

Reviewed preimage SHA256 265d76076d417af3aed328bb7cdc33bbdb60cebc78994c8401be0a43cda10830. Current SHA256 265d76076d417af3aed328bb7cdc33bbdb60cebc78994c8401be0a43cda10830.

### 1034 src/mvdm-host/softpc.new/base/cvidc/fpu_c.h

cvidc/fpu_c.h

Original generated FPU tags/stack/formats; retain full declaration set.

Reviewed preimage SHA256 bc4960c41d182fc7da103a32f1229b5e5f725fee14808988129ca0763bb4892a. Current SHA256 bc4960c41d182fc7da103a32f1229b5e5f725fee14808988129ca0763bb4892a.

### 1035 src/mvdm-host/softpc.new/base/cvidc/gdpvar.h

cvidc/gdpvar.h

Supported original generated CVID GDP offsets and access macros; actual ev_glue input. Retain exact original layout.

Reviewed preimage SHA256 d88750cd024f1ac99e06560593e07cf4712a8aec043cb052b738739f9fc4dad7. Current SHA256 d88750cd024f1ac99e06560593e07cf4712a8aec043cb052b738739f9fc4dad7.

### 1036 src/mvdm-host/softpc.new/base/cvidc/j_c_lang.c

cvidc/j_c_lang.c

Original generated register globals and mask/rotate helpers; retained original ABI and semantics, no new migration mismatch. Not exhaustive rotate conformance.

Reviewed preimage SHA256 f8e31bc5d63f810f73da165084a5a498a8261e48ff20daf7efdc1393216f2f48. Current SHA256 f8e31bc5d63f810f73da165084a5a498a8261e48ff20daf7efdc1393216f2f48.

### 1037 src/mvdm-host/softpc.new/base/cvidc/j_c_lang.h

cvidc/j_c_lang.h

Original generated register offsets/declarations with only BIGEND exclusion; selected little-endian ABI retained.

Reviewed preimage SHA256 b9572f46a8732e7f76feb1fa05137887d0888fcb3c1e01b0f5895d06d5e1057d. Current SHA256 b9572f46a8732e7f76feb1fa05137887d0888fcb3c1e01b0f5895d06d5e1057d.

### 1038 src/mvdm-host/softpc.new/base/cvidc/pigger_c.h

cvidc/pigger_c.h

Original generated comparison/instrumentation definitions; preserve even where unused. No selected runtime gap inferred from names.

Reviewed preimage SHA256 da8c15abd4725222119197bdbfe4c9abcfd89dd1f281f0573b573a196a2ab180. Current SHA256 da8c15abd4725222119197bdbfe4c9abcfd89dd1f281f0573b573a196a2ab180.

### 1039 src/mvdm-host/softpc.new/base/cvidc/sevid000.c

cvidc/sevid000.c

Generated forward read, latch, CHAIN2/4 routines; retain scoped scalar geometry/offset/activation fixes with individual controls.

Reviewed preimage SHA256 9d6bf16cdd4b5475a42662fc676d696810c5f0b318d584e3bc85c26da32dc731. Current SHA256 9d6bf16cdd4b5475a42662fc676d696810c5f0b318d584e3bc85c26da32dc731.

### 1040 src/mvdm-host/softpc.new/base/cvidc/sevid001.c

cvidc/sevid001.c

Generated backward read and simple move/mark routines; retain 25 bounded one-expression read corrections, original other units unchanged.

Reviewed preimage SHA256 8b602625cd26cb1e694d9252529a7d85dfb38af10b85b92977433bdb6479e1ee. Current SHA256 8b602625cd26cb1e694d9252529a7d85dfb38af10b85b92977433bdb6479e1ee.

### 1041 src/mvdm-host/softpc.new/base/cvidc/sevid002.c

cvidc/sevid002.c

Original simple backward and unchained byte/word write/fill/move rule group; retained XP bytes, original table ABI.

Reviewed preimage SHA256 ef40c8e164ed34f03cfcd0b91c5bed3d548761eecb16865b6960d04a30bbc648. Current SHA256 ef40c8e164ed34f03cfcd0b91c5bed3d548761eecb16865b6960d04a30bbc648.

### 1042 src/mvdm-host/softpc.new/base/cvidc/sevid003.c

cvidc/sevid003.c

Original unchained word/dword and backward-copy group; retained XP bytes.

Reviewed preimage SHA256 19f87d7cdd00a65c725dea946a413238d30e1328d3d78e648f8830b958c602a5. Current SHA256 19f87d7cdd00a65c725dea946a413238d30e1328d3d78e648f8830b958c602a5.

### 1043 src/mvdm-host/softpc.new/base/cvidc/sevid004.c

cvidc/sevid004.c

Original unchained/generic write group with three necessary rotate-field offsets; retain all other original units.

Reviewed preimage SHA256 bcbbdec8d1154a3696d174c7fcd9f0b955522ad8b56f6ac3f4bf263e79ea106d. Current SHA256 bcbbdec8d1154a3696d174c7fcd9f0b955522ad8b56f6ac3f4bf263e79ea106d.

### 1044 src/mvdm-host/softpc.new/base/cvidc/sevid005.c

cvidc/sevid005.c

Original generic forward/backward move and unchained write group; retained XP bytes.

Reviewed preimage SHA256 8afc078a1048d820dde939729c6c79fc61550a5e947e14d1c9aec87ecea8e87d. Current SHA256 8afc078a1048d820dde939729c6c79fc61550a5e947e14d1c9aec87ecea8e87d.

### 1045 src/mvdm-host/softpc.new/base/cvidc/sevid006.c

cvidc/sevid006.c

Original unchained plane-copy/word-write group; retained XP bytes.

Reviewed preimage SHA256 067262f7ca9ebbb4577264d2872db835b6e6ec45c3f55db777140471b636ee64. Current SHA256 067262f7ca9ebbb4577264d2872db835b6e6ec45c3f55db777140471b636ee64.

### 1046 src/mvdm-host/softpc.new/base/cvidc/sevid007.c

cvidc/sevid007.c

Original unchained word write/fill/move rules; retained XP bytes.

Reviewed preimage SHA256 a0d23a551a0a1d70d0df184bb86fab7f870d6d155ac6a9dc5936716c448e06c7. Current SHA256 a0d23a551a0a1d70d0df184bb86fab7f870d6d155ac6a9dc5936716c448e06c7.

### 1047 src/mvdm-host/softpc.new/base/cvidc/sevid008.c

cvidc/sevid008.c

Original unchained word move and dword fill group; retained XP bytes.

Reviewed preimage SHA256 011fc67217c7a176da5ef1555db4416f343f53df2c6af059d5a51c3421712ff3. Current SHA256 011fc67217c7a176da5ef1555db4416f343f53df2c6af059d5a51c3421712ff3.

### 1048 src/mvdm-host/softpc.new/base/cvidc/sevid009.c

cvidc/sevid009.c

Original unchained dword fill/move families; retained XP bytes.

Reviewed preimage SHA256 1aeffcd2a58d19189c680ef1b36016c97fc27f3ada9d1545122ea603e50030ee. Current SHA256 1aeffcd2a58d19189c680ef1b36016c97fc27f3ada9d1545122ea603e50030ee.

### 1049 src/mvdm-host/softpc.new/base/cvidc/sevid010.c

cvidc/sevid010.c

Original unchained mode2 byte/word write/move group; retained XP bytes.

Reviewed preimage SHA256 777f007854e409742de11bd83d4e4b7bc6df0fbde8729d88d8706e9f83dc91cf. Current SHA256 777f007854e409742de11bd83d4e4b7bc6df0fbde8729d88d8706e9f83dc91cf.

### 1050 src/mvdm-host/softpc.new/base/cvidc/sevid011.c

cvidc/sevid011.c

Original unchained mode2/3 word/dword and byte move group; retained XP bytes.

Reviewed preimage SHA256 c6ebbf396d1e7a642d3b0fb032929023356aa5a3590f36cb708094b79433ec8f. Current SHA256 c6ebbf396d1e7a642d3b0fb032929023356aa5a3590f36cb708094b79433ec8f.

### 1051 src/mvdm-host/softpc.new/base/cvidc/sevid012.c

cvidc/sevid012.c

Original unchained mode3 word and backward-copy rules; retained XP bytes.

Reviewed preimage SHA256 ba9e4272cc22e491cac6362596c5bcecb5629309f1b90a1d986844bbfdfc1c10. Current SHA256 ba9e4272cc22e491cac6362596c5bcecb5629309f1b90a1d986844bbfdfc1c10.

### 1052 src/mvdm-host/softpc.new/base/cvidc/sevid013.c

cvidc/sevid013.c

Original unchained backward byte/word-copy families; retained XP bytes.

Reviewed preimage SHA256 b6c22a09b7cb906143dac06d291bad67fed63044c54a31914bf0dc7c52102c09. Current SHA256 b6c22a09b7cb906143dac06d291bad67fed63044c54a31914bf0dc7c52102c09.

### 1053 src/mvdm-host/softpc.new/base/cvidc/sevid014.c

cvidc/sevid014.c

Original unchained backward word/dword move families; retained XP bytes.

Reviewed preimage SHA256 ae9fb6f14e10f79e859ab8777348f9cfa87451c87047e9f2e26ee0bc7ee896b1. Current SHA256 ae9fb6f14e10f79e859ab8777348f9cfa87451c87047e9f2e26ee0bc7ee896b1.

### 1054 src/mvdm-host/softpc.new/base/cvidc/sevid015.c

cvidc/sevid015.c

Original unchained backward dword/mode2 families; retained XP bytes.

Reviewed preimage SHA256 761881d731c670ab688a5e3391f3162b78fd7518634a59595cce70169a0960d8. Current SHA256 761881d731c670ab688a5e3391f3162b78fd7518634a59595cce70169a0960d8.

### 1055 src/mvdm-host/softpc.new/base/cvidc/sevid016.c

cvidc/sevid016.c

Original unchained/CHAIN2 group, three scalar addressing/activation corrections retained; bulk correction already restored.

Reviewed preimage SHA256 ccf2d683bde3b45441fa598ae98cf72b20de397cf75174274c703666df25e66a. Current SHA256 ccf2d683bde3b45441fa598ae98cf72b20de397cf75174274c703666df25e66a.

### 1056 src/mvdm-host/softpc.new/base/cvidc/sevid017.c

cvidc/sevid017.c

CHAIN2 word/mode1/2 group, eight current scalar corrections retained; three bulk-only fixes already restored.

Reviewed preimage SHA256 8a5f2d3b43fe8bbc29fc9e51c2faeffe5162fc75c2758f4e512ba806d908f0d9. Current SHA256 8a5f2d3b43fe8bbc29fc9e51c2faeffe5162fc75c2758f4e512ba806d908f0d9.

### 1057 src/mvdm-host/softpc.new/base/cvidc/sevid018.c

cvidc/sevid018.c

CHAIN2 mode2/3 group, five current scalar corrections retained; four bulk-only fixes already restored.

Reviewed preimage SHA256 74696db0641d8dbc2fa2aab01193f88fc294ba02bcc323a8e912488707aa05ed. Current SHA256 74696db0641d8dbc2fa2aab01193f88fc294ba02bcc323a8e912488707aa05ed.

### 1058 src/mvdm-host/softpc.new/base/cvidc/sevid019.c

cvidc/sevid019.c

CHAIN2 copy/backward families, three scalar lane/stride corrections retained; original unused bulk routines preserved.

Reviewed preimage SHA256 c763b216c1caef24611efb43faa133423d47a193bf700a870e99ec0c2c125f6c. Current SHA256 c763b216c1caef24611efb43faa133423d47a193bf700a870e99ec0c2c125f6c.

### 1059 src/mvdm-host/softpc.new/base/cvidc/sevid020.c

cvidc/sevid020.c

Original CHAIN2 backward and CHAIN4 mode0 entry families; retained XP bytes.

Reviewed preimage SHA256 54c1f06723e0811f896e57bb414836d4f98446292cbf86f546c11e105260c3b3. Current SHA256 54c1f06723e0811f896e57bb414836d4f98446292cbf86f546c11e105260c3b3.

### 1060 src/mvdm-host/softpc.new/base/cvidc/sevid021.c

cvidc/sevid021.c

Original CHAIN4 byte move/word write families; retained XP bytes.

Reviewed preimage SHA256 917f64327eea95efb569e49593a1da98ecb4b1545b080ae6ab1694a4675f82f2. Current SHA256 917f64327eea95efb569e49593a1da98ecb4b1545b080ae6ab1694a4675f82f2.

### 1061 src/mvdm-host/softpc.new/base/cvidc/sevid022.c

cvidc/sevid022.c

Original CHAIN4 word write/fill/move families; retained XP bytes.

Reviewed preimage SHA256 ecc808082f04de5f18e5846674f22fb42d038fc063b2281aba0a3746dcec1db8. Current SHA256 ecc808082f04de5f18e5846674f22fb42d038fc063b2281aba0a3746dcec1db8.

### 1062 src/mvdm-host/softpc.new/base/cvidc/sevid023.c

cvidc/sevid023.c

Original CHAIN4 word move/dword fill families; retained XP bytes.

Reviewed preimage SHA256 7318f49bc3671057483f33b9750ecc72ebe5b562a2f8e2f05718a94a72e06ff1. Current SHA256 7318f49bc3671057483f33b9750ecc72ebe5b562a2f8e2f05718a94a72e06ff1.

### 1063 src/mvdm-host/softpc.new/base/cvidc/sevid024.c

cvidc/sevid024.c

Original CHAIN4 dword fill/move and mode2 byte families; retained XP bytes.

Reviewed preimage SHA256 024368d8145f1420c43cbd6237c50b6505f730ae4275723e5991c08ce924d9cb. Current SHA256 024368d8145f1420c43cbd6237c50b6505f730ae4275723e5991c08ce924d9cb.

### 1064 src/mvdm-host/softpc.new/base/cvidc/sevid025.c

cvidc/sevid025.c

Original CHAIN4 mode2 byte/word copy and write families; retained XP bytes.

Reviewed preimage SHA256 8ebbd199180394dca0252f83df6813583fc1bf4a5040572a9ff4e13d7779d2a4. Current SHA256 8ebbd199180394dca0252f83df6813583fc1bf4a5040572a9ff4e13d7779d2a4.

### 1065 src/mvdm-host/softpc.new/base/cvidc/sevid026.c

cvidc/sevid026.c

Original CHAIN4 mode2/3 dword/word move families; retained XP bytes.

Reviewed preimage SHA256 ea77886c01c66fe91c2021b870a1f0f100735decfdc3d88be4f2ebb893cc2fa2. Current SHA256 ea77886c01c66fe91c2021b870a1f0f100735decfdc3d88be4f2ebb893cc2fa2.

### 1066 src/mvdm-host/softpc.new/base/cvidc/sevid027.c

cvidc/sevid027.c

Original CHAIN4 mode3 word/dword and backward byte families; retained XP bytes.

Reviewed preimage SHA256 2ba72a0b38f90c4371e02a2ead62b0ba338d061ea63f114adb3b18fb6d4d52b1. Current SHA256 2ba72a0b38f90c4371e02a2ead62b0ba338d061ea63f114adb3b18fb6d4d52b1.

### 1067 src/mvdm-host/softpc.new/base/cvidc/sevid028.c

src/mvdm-host/softpc.new/base/cvidc/sevid028.c

5dcaf32b871e4d86717642fc17962a3d54092206ea293f1df521c28a674adb61

2e090c8bb59adcbafa3d385fe1ea917f504c8de9

Whole generated Chain4 byte/word/dword move rules, shared GDP/register ABI and function slots; selected C_VID, identical XP text. No new repair.

Reviewed preimage SHA256 5dcaf32b871e4d86717642fc17962a3d54092206ea293f1df521c28a674adb61. Current SHA256 5dcaf32b871e4d86717642fc17962a3d54092206ea293f1df521c28a674adb61.

### 1068 src/mvdm-host/softpc.new/base/cvidc/sevid029.c

src/mvdm-host/softpc.new/base/cvidc/sevid029.c

0b7477892fb8e55fddd49bdf7712ca0e61d86a40b09879e026e6fb5684d85428

5ecedd49c5797f75967b199603f62ba08699d932

Whole generated Chain4 dword/copy rules and rule dispatcher; same selected C_VID scalar/address convention, identical XP text. No new repair.

Reviewed preimage SHA256 0b7477892fb8e55fddd49bdf7712ca0e61d86a40b09879e026e6fb5684d85428. Current SHA256 0b7477892fb8e55fddd49bdf7712ca0e61d86a40b09879e026e6fb5684d85428.

### 1069 src/mvdm-host/softpc.new/base/cvidc/sevid030.c

src/mvdm-host/softpc.new/base/cvidc/sevid030.c

2b5337bc2a577e43d54e060d901c775af8e9b1e91918e0913c79d50a9cbd54dd

c41864061a67c7e68a27fe21ec5fe9ad8976413c

Whole generated final Chain4 rules and dispatcher; unchanged XP code, no new host API or object lifetime. No new repair.

Reviewed preimage SHA256 2b5337bc2a577e43d54e060d901c775af8e9b1e91918e0913c79d50a9cbd54dd. Current SHA256 2b5337bc2a577e43d54e060d901c775af8e9b1e91918e0913c79d50a9cbd54dd.

### 1070 src/mvdm-host/softpc.new/base/cvidc/sinit011.c

src/mvdm-host/softpc.new/base/cvidc/sinit011.c

57ebd03b4e94c8ef89556cfd8d19d5963d5680f66757635fc0b8cfed24847771

aca1803c430f83ac6475c588d41cfc67105dc430

Whole generated CiGetVideo getters and initial setter dispatch, actual C_Video slots in vglfunc.c; unchanged XP. No new repair.

Reviewed preimage SHA256 57ebd03b4e94c8ef89556cfd8d19d5963d5680f66757635fc0b8cfed24847771. Current SHA256 57ebd03b4e94c8ef89556cfd8d19d5963d5680f66757635fc0b8cfed24847771.

### 1071 src/mvdm-host/softpc.new/base/cvidc/sinit012.c

src/mvdm-host/softpc.new/base/cvidc/sinit012.c

6f0868fde324613c1d55c0bece49d42978ee2e9b37c30ca3d48a5e3a025009ef

1e39674a1d4f9380c3b98a492c9eece61d4f15d5

Whole generated remaining getters/setters for latch, plane, mask and video metadata; actual C_Video slots, unchanged XP. No new repair.

Reviewed preimage SHA256 6f0868fde324613c1d55c0bece49d42978ee2e9b37c30ca3d48a5e3a025009ef. Current SHA256 6f0868fde324613c1d55c0bece49d42978ee2e9b37c30ca3d48a5e3a025009ef.

### 1072 src/mvdm-host/softpc.new/base/cvidc/sinit013.c

src/mvdm-host/softpc.new/base/cvidc/sinit013.c

384a566f06caa49330ad57b385fcc8dfe489efefb319e4673e30d7a95831ada4

f66779e05b01e8ccd798b56fd25c46f8dae8637c

Whole generated tail setters, original GDP offsets and IHPE/value contract; C_Video consumer, unchanged XP. No new repair.

Reviewed preimage SHA256 384a566f06caa49330ad57b385fcc8dfe489efefb319e4673e30d7a95831ada4. Current SHA256 384a566f06caa49330ad57b385fcc8dfe489efefb319e4673e30d7a95831ada4.

### 1073 src/mvdm-host/softpc.new/base/cvidc/univer_c.h

src/mvdm-host/softpc.new/base/cvidc/univer_c.h

6aa718d4f8fcd4e0774c21eef3516b6fa37c1c2d1fecc1433c739cedef9a3c1d

ee67087218cbbe1bec0aee84aaadd11d2e8c8b9c

All universe cache constants, structs and pointer fields; selected generated CCPU/CVID headers, unchanged XP. No new repair.

Reviewed preimage SHA256 6aa718d4f8fcd4e0774c21eef3516b6fa37c1c2d1fecc1433c739cedef9a3c1d. Current SHA256 6aa718d4f8fcd4e0774c21eef3516b6fa37c1c2d1fecc1433c739cedef9a3c1d.

### 1074 src/mvdm-host/softpc.new/base/cvidc/vglfunc.c

src/mvdm-host/softpc.new/base/cvidc/vglfunc.c

d1adc782d8a812db646ccf71abc9e59a394086ae2bbba236bbb407e7c80de36b

ef7880f0a7a47863f4022507f5951a1bed548fb2

Whole VideoVector declarations and C_Video initialization; getters/setters supplied by sinit011–013. Original selected generated ABI retained; no new wrapper. No new repair.

Reviewed preimage SHA256 d1adc782d8a812db646ccf71abc9e59a394086ae2bbba236bbb407e7c80de36b. Current SHA256 d1adc782d8a812db646ccf71abc9e59a394086ae2bbba236bbb407e7c80de36b.

### 1075 src/mvdm-host/softpc.new/base/debug/btrace.c

src/mvdm-host/softpc.new/base/debug/btrace.c

e462e9741b431b21b48d7363794e05260cc7efffd66f4fff22a75111bfb98953

9e24cd02b5a92867f11f2236c4db03d461a04d36

Whole file: optional trace data/body remains under original non-PROD exclusion; production includes retained, no active API missing. No new repair.

Reviewed preimage SHA256 e462e9741b431b21b48d7363794e05260cc7efffd66f4fff22a75111bfb98953. Current SHA256 e462e9741b431b21b48d7363794e05260cc7efffd66f4fff22a75111bfb98953.

### 1076 src/mvdm-host/softpc.new/base/debug/dasm.c

src/mvdm-host/softpc.new/base/debug/dasm.c

388a940ab92ad7e1d96b871bf6f55d1b75533f088e7a63f400db9ed4aec2660b

dfd95711ddcdb2bf15b634f8fabf8a3d25da883e

Whole disassembler under original non-PROD exclusion; product PROD does not select decoder debug service. No migration change. No new repair.

Reviewed preimage SHA256 388a940ab92ad7e1d96b871bf6f55d1b75533f088e7a63f400db9ed4aec2660b. Current SHA256 388a940ab92ad7e1d96b871bf6f55d1b75533f088e7a63f400db9ed4aec2660b.

### 1077 src/mvdm-host/softpc.new/base/debug/debuggng.c

src/mvdm-host/softpc.new/base/debug/debuggng.c

2a2983a3d57703776b4dcb86160b729bb91c2f14e1ef95642e860a9dcf13a18c

4611161d8e6d891e848ca0b7fc83316fa08ce9c3

Whole original debugging body non-PROD excluded; no admitted product entry to upgrade. No new repair.

Reviewed preimage SHA256 2a2983a3d57703776b4dcb86160b729bb91c2f14e1ef95642e860a9dcf13a18c. Current SHA256 2a2983a3d57703776b4dcb86160b729bb91c2f14e1ef95642e860a9dcf13a18c.

### 1078 src/mvdm-host/softpc.new/base/debug/ega_dump.c

src/mvdm-host/softpc.new/base/debug/ega_dump.c

5bfc73d89186e00787847df26055f538679528786a67cfaed981555682dc92df

82780aad98c4e8eb7f2c63098557ce2eef6456e8

Whole EGG/non-PROD dump body remains excluded by original condition; no enabled framebuffer contract changed. No new repair.

Reviewed preimage SHA256 5bfc73d89186e00787847df26055f538679528786a67cfaed981555682dc92df. Current SHA256 5bfc73d89186e00787847df26055f538679528786a67cfaed981555682dc92df.

### 1079 src/mvdm-host/softpc.new/base/debug/pigyoda.c

src/mvdm-host/softpc.new/base/debug/pigyoda.c

90d432fc889a8daf32c0cee8287766f2a5611b623765006602d29c6064106e9c

a3991eb082b2fae7d79f4269c6fa9fd70ec239f7

Whole original PIG body excluded; PIG is not selected CCPU profile. No admitted interface missing. No new repair.

Reviewed preimage SHA256 90d432fc889a8daf32c0cee8287766f2a5611b623765006602d29c6064106e9c. Current SHA256 90d432fc889a8daf32c0cee8287766f2a5611b623765006602d29c6064106e9c.

### 1080 src/mvdm-host/softpc.new/base/debug/profile.c

src/mvdm-host/softpc.new/base/debug/profile.c

bd290f844200f681648285fe3130f25f1eb9b89171033648a669cf63a51ea766

9229eafe96f54d9142608fff3eef3bed9d2d8969

Whole PROFILE arm excluded; original else providers EnableAllEOIs/DisableAllEOIs/ProcessProfBuffer remain no-ops. No fabricated profiler implementation. No new repair.

Reviewed preimage SHA256 bd290f844200f681648285fe3130f25f1eb9b89171033648a669cf63a51ea766. Current SHA256 bd290f844200f681648285fe3130f25f1eb9b89171033648a669cf63a51ea766.

### 1081 src/mvdm-host/softpc.new/base/debug/trace.c

src/mvdm-host/softpc.new/base/debug/trace.c

1530de39e36e124c800c4eba9f5426f12e92b753507ae8b34a01bcc08a3d8124

2d2d1be95f3cb0a19371379729443ca664b5bb42

Whole selected trace globals/io_verbose/sub_io_verbose and PROD trace fallback retained, original diagnostic branches excluded. No new logging API. No new repair.

Reviewed preimage SHA256 1530de39e36e124c800c4eba9f5426f12e92b753507ae8b34a01bcc08a3d8124. Current SHA256 1530de39e36e124c800c4eba9f5426f12e92b753507ae8b34a01bcc08a3d8124.

### 1082 src/mvdm-host/softpc.new/base/debug/yoda.c

src/mvdm-host/softpc.new/base/debug/yoda.c

9452c73f5c8d750f4627157593a2aa584060d9683e2babf07ff88d3aa0f08e6c

157b65bce452b1df5b687a0c38e241b58eef1d46

Whole original PROD vader/force_yoda fallback retained; original YODA/NONPROD_CPU branches excluded. Does not claim debugger supported. No new repair.

Reviewed preimage SHA256 9452c73f5c8d750f4627157593a2aa584060d9683e2babf07ff88d3aa0f08e6c. Current SHA256 9452c73f5c8d750f4627157593a2aa584060d9683e2babf07ff88d3aa0f08e6c.

### 1083 src/mvdm-host/softpc.new/base/disks/diskbios.c

src/mvdm-host/softpc.new/base/disks/diskbios.c

b65642d2fc5ee8876335ff2d2c974552bffe00da7bb319bb2a21adbb089ab4e9

05e7caacf50b37a28fda01affebef3708b2b7865

Whole selected BIOS disk command table, status/geometry/read/write dispatch and original guest register/SAS contracts. Only existing excluded profiles differ, P43 proof reused. No new repair.

Reviewed preimage SHA256 b65642d2fc5ee8876335ff2d2c974552bffe00da7bb319bb2a21adbb089ab4e9. Current SHA256 b65642d2fc5ee8876335ff2d2c974552bffe00da7bb319bb2a21adbb089ab4e9.

### 1084 src/mvdm-host/softpc.new/base/disks/fdisk.c

src/mvdm-host/softpc.new/base/disks/fdisk.c

bfa56e69e345d79bd344bed75cc886f31d2f8fcc3c18590d8d55cdf8bc92116a

1622d215d5cfc9188c083f6f649e0f7c0bf39376

Whole selected fixed disk controller state/taskfile/port operations and original disk backing interface. Only existing exclusions, P43. No new repair.

Reviewed preimage SHA256 bfa56e69e345d79bd344bed75cc886f31d2f8fcc3c18590d8d55cdf8bc92116a. Current SHA256 bfa56e69e345d79bd344bed75cc886f31d2f8fcc3c18590d8d55cdf8bc92116a.

### 1085 src/mvdm-host/softpc.new/base/disks/fla.c

src/mvdm-host/softpc.new/base/disks/fla.c

04ce06da847163b285348adc499af331816f1c91fbacb6c5baeadbf04c8fdfe3

955fc3c916ac2732c4f825b1d9b540de5b2f453a

Whole selected floppy adapter, FDC interrupt and DMA/non-DMA transfer contracts. Original buffered command/result ownership and wait boundary, P43. No new repair.

Reviewed preimage SHA256 04ce06da847163b285348adc499af331816f1c91fbacb6c5baeadbf04c8fdfe3. Current SHA256 04ce06da847163b285348adc499af331816f1c91fbacb6c5baeadbf04c8fdfe3.

### 1086 src/mvdm-host/softpc.new/base/disks/floppy.c

src/mvdm-host/softpc.new/base/disks/floppy.c

481e7cdd1f96c592a723c58bb23af403645f69082d7155975ce670094a210fbc

e05a2eddebacd0bd2582b9d4e9453e92fc72c4f4

Whole selected floppy BIOS operations and SAS BIOS-status block; existing original waits and error returns preserved, P43. No new repair.

Reviewed preimage SHA256 481e7cdd1f96c592a723c58bb23af403645f69082d7155975ce670094a210fbc. Current SHA256 481e7cdd1f96c592a723c58bb23af403645f69082d7155975ce670094a210fbc.

### 1087 src/mvdm-host/softpc.new/base/disks/floppy_i.c

src/mvdm-host/softpc.new/base/disks/floppy_i.c

7dc8379c34573c08b367da455d12ac789e5c43ba74128827356e380deaec8adf

64937afffcc6dfb2bd2dd58a9d72ca4aa406e670

Whole selected floppy initialization/capability/parameter setup. No raw host pointer installed in guest data; P43 original selected byte proof. No new repair.

Reviewed preimage SHA256 7dc8379c34573c08b367da455d12ac789e5c43ba74128827356e380deaec8adf. Current SHA256 7dc8379c34573c08b367da455d12ac789e5c43ba74128827356e380deaec8adf.

### 1088 src/mvdm-host/softpc.new/base/disks/gfi.c

src/mvdm-host/softpc.new/base/disks/gfi.c

2d3e98f3e43f8f7aa0d8e6bad998bffa17333d6f1c6c56ff5c7af71c91bcde92

2d1e1447c076c85a9e9586d5e9cdd3c90c38b495

Whole GFI command-description table and provider dispatch; gfi_function_table borrowed command/result buffers, host provider nt_rflop.c378. P43. No new repair.

Reviewed preimage SHA256 2d3e98f3e43f8f7aa0d8e6bad998bffa17333d6f1c6c56ff5c7af71c91bcde92. Current SHA256 2d3e98f3e43f8f7aa0d8e6bad998bffa17333d6f1c6c56ff5c7af71c91bcde92.

### 1089 src/mvdm-host/softpc.new/base/disks/gfi_ibm.c

src/mvdm-host/softpc.new/base/disks/gfi_ibm.c

b1e6eda36deaab29c14cde07e17cda084e6016492ffd4408957d35cfa93a393c

696d42e626b399bee70700feed3d41fdee70fb03

Original SLAVEPC implementation wholly excluded; selected local-disk product does not invoke remote IBM floppy adapter. No new repair.

Reviewed preimage SHA256 b1e6eda36deaab29c14cde07e17cda084e6016492ffd4408957d35cfa93a393c. Current SHA256 b1e6eda36deaab29c14cde07e17cda084e6016492ffd4408957d35cfa93a393c.

### 1090 src/mvdm-host/softpc.new/base/disks/gfi_mpty.c

src/mvdm-host/softpc.new/base/disks/gfi_mpty.c

5982c36e1b22063f6fd5b5ad279ad923206239e44918de54e629d375001aaee0

6767698205cce6da3a586b2283283c417bf7093a

Whole missing-drive provider, gfi_empty_init126–132 installs original callbacks, gfi_empty_command fills caller result synchronously. XP behavior retained, P44. No new repair.

Reviewed preimage SHA256 5982c36e1b22063f6fd5b5ad279ad923206239e44918de54e629d375001aaee0. Current SHA256 5982c36e1b22063f6fd5b5ad279ad923206239e44918de54e629d375001aaee0.

### 1091 src/mvdm-host/softpc.new/base/disks/gfi_sflp.c

src/mvdm-host/softpc.new/base/disks/gfi_sflp.c

b632b8b5ef86aecd21c55c92f9f261afa899c02106e4074f858c212f801ea671

d90e23be6f4788907a2bcd14e68a06e3b15642c9

Original SLAVEPC floppy implementation wholly excluded; no production external server ABI introduced. No new repair.

Reviewed preimage SHA256 b632b8b5ef86aecd21c55c92f9f261afa899c02106e4074f858c212f801ea671. Current SHA256 b632b8b5ef86aecd21c55c92f9f261afa899c02106e4074f858c212f801ea671.

### 1092 src/mvdm-host/softpc.new/base/disks/gfi_test.c

src/mvdm-host/softpc.new/base/disks/gfi_test.c

88fcd2165419104c745fb683c870c7ae07f9ddc20702d6c4f19e960d23ec17cb

71cfec0c499ffe87bc28ad1d6f22598de7c102d1

Original non-PROD test utility bodies excluded. Frozen source inclusion is not claimed as running product test logic. No new repair.

Reviewed preimage SHA256 88fcd2165419104c745fb683c870c7ae07f9ddc20702d6c4f19e960d23ec17cb. Current SHA256 88fcd2165419104c745fb683c870c7ae07f9ddc20702d6c4f19e960d23ec17cb.

### 1093 src/mvdm-host/softpc.new/base/dos/emm_mngr.c

src/mvdm-host/softpc.new/base/dos/emm_mngr.c

d26e185386a1c23a17d611ba4b7e4ac005814cdb424743817e235d630cf5c8d6

06cbc774f095bfe6fe5d860e4db288efc11ba69c

Whole EMS handle/page/map/alternate-register lifecycle and host storage calls. Sole retained selected-source guard admits XP LIM writeback for actual CCPU consumers, detailed below. No new repair.

Reviewed preimage SHA256 d26e185386a1c23a17d611ba4b7e4ac005814cdb424743817e235d630cf5c8d6. Current SHA256 d26e185386a1c23a17d611ba4b7e4ac005814cdb424743817e235d630cf5c8d6.

### 1094 src/mvdm-host/softpc.new/base/inc/base_def.h

src/mvdm-host/softpc.new/base/inc/base_def.h

f0bb8843342d6da62d0e3a2dfdbe83d864308826626c5d66f30d4b4e4eadd757

1ed67155f143ac24398a1d7ed00639658a379faf

Whole base types, storage/ANSI macros; existing lint/missing TRUE/FALSE exclusions only. Actual selected host_def/base providers, P45. No new repair.

Reviewed preimage SHA256 f0bb8843342d6da62d0e3a2dfdbe83d864308826626c5d66f30d4b4e4eadd757. Current SHA256 f0bb8843342d6da62d0e3a2dfdbe83d864308826626c5d66f30d4b4e4eadd757.

### 1095 src/mvdm-host/softpc.new/base/inc/bios.h

src/mvdm-host/softpc.new/base/inc/bios.h

80b688c31acf06ae71c98290327f432b47a92d83914cb0ec09f3361902c3040a

1f75429bc8c68afd98ba83ab32687fa48fb87a5b

Whole BIOS service/BOP declarations and constants, selected NTVDM PC/CPU40 graph. Original alternate platforms excluded; P45. No new repair.

Reviewed preimage SHA256 80b688c31acf06ae71c98290327f432b47a92d83914cb0ec09f3361902c3040a. Current SHA256 80b688c31acf06ae71c98290327f432b47a92d83914cb0ec09f3361902c3040a.

### 1096 src/mvdm-host/softpc.new/base/inc/build_id.h

src/mvdm-host/softpc.new/base/inc/build_id.h

6b140e5550335468ba615ea7f911da2b425bc2c7a1b467ea9260c5920ca8e970

d178b27d3f268953cab6ef6ff0324b7ddde73751

Whole original build identifier macros and packed 16-bit code. Old source date is fixed XP content, not proof of NT4 interface debt. No new repair.

Reviewed preimage SHA256 6b140e5550335468ba615ea7f911da2b425bc2c7a1b467ea9260c5920ca8e970. Current SHA256 6b140e5550335468ba615ea7f911da2b425bc2c7a1b467ea9260c5920ca8e970.

### 1097 src/mvdm-host/softpc.new/base/inc/cga.h

src/mvdm-host/softpc.new/base/inc/cga.h

ff1ee8a6222021d73dc88bbe7e2349d35d042108de6444fbec153035ea2c46c9

50a2511c501b646b6c2550863691d6342a7b763a

Whole selected CGA structures/macros/declarations, BIT_ORDER2 host layout; original HUNTER/alternate bit-order exclusions only, P45. No new repair.

Reviewed preimage SHA256 ff1ee8a6222021d73dc88bbe7e2349d35d042108de6444fbec153035ea2c46c9. Current SHA256 ff1ee8a6222021d73dc88bbe7e2349d35d042108de6444fbec153035ea2c46c9.

### 1098 src/mvdm-host/softpc.new/base/inc/chkmallc.h

src/mvdm-host/softpc.new/base/inc/chkmallc.h

7a260e4ffcc83b12ca51a92c5581c0e56566fcfcdab3f41a3857187d728df049

d13f58942ff75ebfb721938f20c02f8ab2a6c975

Whole allocation retry macro using original host_malloc/host_error; caller retains returned buffer. Exact XP text. No new repair.

Reviewed preimage SHA256 7a260e4ffcc83b12ca51a92c5581c0e56566fcfcdab3f41a3857187d728df049. Current SHA256 7a260e4ffcc83b12ca51a92c5581c0e56566fcfcdab3f41a3857187d728df049.

### 1099 src/mvdm-host/softpc.new/base/inc/ckmalloc.h

src/mvdm-host/softpc.new/base/inc/ckmalloc.h

9f05409d3a7414620614b1b4c0f050b0ec2a81dfb792a0f3ced264a684804f3f

e050d04e98d3e063bd0b00d0ab6052a9399fbbc9

Whole malloc/calloc/realloc retry macros and MemoryH import; old allocation retained on realloc failure. Exact XP text. No new repair.

Reviewed preimage SHA256 9f05409d3a7414620614b1b4c0f050b0ec2a81dfb792a0f3ced264a684804f3f. Current SHA256 9f05409d3a7414620614b1b4c0f050b0ec2a81dfb792a0f3ced264a684804f3f.

### 1100 src/mvdm-host/softpc.new/base/inc/cmos.h

src/mvdm-host/softpc.new/base/inc/cmos.h

ed45d50c623bbb896bf3c9f00b494663730f1b4829514d75657bfcc2ba6fce35

22ca51055141cf45999d0b8c64194dc39be334d6

Whole CMOS ports/register/bit definitions and device declarations; system CMOS and BIOS consumers, exact XP text. No new repair.

Reviewed preimage SHA256 ed45d50c623bbb896bf3c9f00b494663730f1b4829514d75657bfcc2ba6fce35. Current SHA256 ed45d50c623bbb896bf3c9f00b494663730f1b4829514d75657bfcc2ba6fce35.

### 1101 src/mvdm-host/softpc.new/base/inc/cmosbios.h

src/mvdm-host/softpc.new/base/inc/cmosbios.h

d2f031fec3938ebda4c42c2a372579b3448383ee76af71a1e20ee563af5cd3f4

9a8917b2c2225f5ce3dc3a562770a66299e4fabc

Whole CMOS BIOS declarations/constants, original guest-facing numeric layout; exact XP text. No new repair.

Reviewed preimage SHA256 d2f031fec3938ebda4c42c2a372579b3448383ee76af71a1e20ee563af5cd3f4. Current SHA256 d2f031fec3938ebda4c42c2a372579b3448383ee76af71a1e20ee563af5cd3f4.

### 1102 src/mvdm-host/softpc.new/base/inc/cntlbop.h

src/mvdm-host/softpc.new/base/inc/cntlbop.h

ce94e3ffc6a4ddd5fb3ae116f835c7d27e5a5c8b37d9765cd0207112007f0794

494eff46a2e70a2cb400e2995cdc55935b4b6b01

Whole control-BOP constants/declarations; existing known base values supplied by selected headers. Original alternate assumptions excluded, P45. No new repair.

Reviewed preimage SHA256 ce94e3ffc6a4ddd5fb3ae116f835c7d27e5a5c8b37d9765cd0207112007f0794. Current SHA256 ce94e3ffc6a4ddd5fb3ae116f835c7d27e5a5c8b37d9765cd0207112007f0794.

### 1103 src/mvdm-host/softpc.new/base/inc/config.h

src/mvdm-host/softpc.new/base/inc/config.h

ea3743b294f01bba00420c0a12f89f2e522743eeef6545314daea7f5c56ae870

e205efa03753343fd4fe97af6c5f1d6c532c3660

Whole configuration structures/enums/host callbacks, same local config and GFI consumers; only existing unsupported host/NPX branches excluded, P45. No new repair.

Reviewed preimage SHA256 ea3743b294f01bba00420c0a12f89f2e522743eeef6545314daea7f5c56ae870. Current SHA256 ea3743b294f01bba00420c0a12f89f2e522743eeef6545314daea7f5c56ae870.

### 1104 src/mvdm-host/softpc.new/base/inc/cpu_vid.h

src/mvdm-host/softpc.new/base/inc/cpu_vid.h

bafb69cd2c531a161dcdf59e5ef51f78df61a1f078edcf963c4c6fc094490f99

2550a5fd1a207d167f7d98a87505c668a94badf1

Whole CPU40 video read/write interface, selected CCPU/CVID provider; original non-CPU40 branch excluded. P46. No new repair.

Reviewed preimage SHA256 bafb69cd2c531a161dcdf59e5ef51f78df61a1f078edcf963c4c6fc094490f99. Current SHA256 bafb69cd2c531a161dcdf59e5ef51f78df61a1f078edcf963c4c6fc094490f99.

### 1105 src/mvdm-host/softpc.new/base/inc/cpu4.h

src/mvdm-host/softpc.new/base/inc/cpu4.h

601d4c22479b38b537862e10aa1b29dcc058cc99dda72481dfa0689f73dfb806

6633bccce071e0005205aeaeab60c54f4b6638bb

Whole CPU register/interrupt interface and original CPU40 dispatch contracts; only original IRET_HOOKS/GISP/PIG branches excluded, P45. No new repair.

Reviewed preimage SHA256 601d4c22479b38b537862e10aa1b29dcc058cc99dda72481dfa0689f73dfb806. Current SHA256 601d4c22479b38b537862e10aa1b29dcc058cc99dda72481dfa0689f73dfb806.

### 1106 src/mvdm-host/softpc.new/base/inc/debug.h

src/mvdm-host/softpc.new/base/inc/debug.h

9abe3e9f562fd29f470f249945c69e3d271c0b177e5e56ba62568723be555618

12e89d088ec85fc1fd3d7a3e261cbefac4c8f26d

Whole PROD diagnostic macros and retained declarations; source-debug providers correspond to PROD trace/yoda fallback. P46. No new repair.

Reviewed preimage SHA256 9abe3e9f562fd29f470f249945c69e3d271c0b177e5e56ba62568723be555618. Current SHA256 9abe3e9f562fd29f470f249945c69e3d271c0b177e5e56ba62568723be555618.

### 1107 src/mvdm-host/softpc.new/base/inc/dma.h

src/mvdm-host/softpc.new/base/inc/dma.h

b59eb0e529c8002caa5afb1506124ae4ef8cb47bbb8ec5e94a6d21b9ea20ae54

89cf6b26b1ec45501358af53e4404d309bebde43

Whole selected DMA controller/channel layouts, page/address computation and request/enquire interfaces; audio uses original dma_system_address, detail below. P46. No new repair.

Reviewed preimage SHA256 b59eb0e529c8002caa5afb1506124ae4ef8cb47bbb8ec5e94a6d21b9ea20ae54. Current SHA256 b59eb0e529c8002caa5afb1506124ae4ef8cb47bbb8ec5e94a6d21b9ea20ae54.

### 1108 src/mvdm-host/softpc.new/base/inc/dsktrace.h

src/mvdm-host/softpc.new/base/inc/dsktrace.h

faa861fbaadce42b46b70a8d20e7c689642c3adb2d415d8b3185d86628057f07

85d32f994c2d2941cb071c1e598658ee4baed9cd

Whole PROD disk-trace macros; original non-PROD debug interface excluded. P46. No new repair.

Reviewed preimage SHA256 faa861fbaadce42b46b70a8d20e7c689642c3adb2d415d8b3185d86628057f07. Current SHA256 faa861fbaadce42b46b70a8d20e7c689642c3adb2d415d8b3185d86628057f07.

### 1109 src/mvdm-host/softpc.new/base/inc/dterm.h

src/mvdm-host/softpc.new/base/inc/dterm.h

69dc2b3032bab6ac9037ea1c18ebf2e31e23fc899873f3ec6574375a4a856e73

450efc92444afad42194e47877d348181478d85a

Whole terminal display dimensions, dirty state, enums and interfaces. Exact XP text; retained declaration does not claim alternate terminal backend active. No new repair.

Reviewed preimage SHA256 69dc2b3032bab6ac9037ea1c18ebf2e31e23fc899873f3ec6574375a4a856e73. Current SHA256 69dc2b3032bab6ac9037ea1c18ebf2e31e23fc899873f3ec6574375a4a856e73.

### 1110 src/mvdm-host/softpc.new/base/inc/egacpu.h

src/mvdm-host/softpc.new/base/inc/egacpu.h

16c314195600d49cda0eed5e926fbe834e20e2326470165d3f6f447f6c49f710

08f975774f0426f8581106ac393100250fac1ec2

Whole selected EGA CPU data structures/access macros and CPU40 bindings, original unsupported NEC/bit-order profiles excluded. P46. No new repair.

Reviewed preimage SHA256 16c314195600d49cda0eed5e926fbe834e20e2326470165d3f6f447f6c49f710. Current SHA256 16c314195600d49cda0eed5e926fbe834e20e2326470165d3f6f447f6c49f710.

### 1111 src/mvdm-host/softpc.new/base/inc/egagraph.h

src/mvdm-host/softpc.new/base/inc/egagraph.h

9144f39bd60fe0669f3f21a1d2eb6a55412afab80fd199ed24d0d290ecccabb0

bf868d396648c18a338208e8d7f8901864ae03c8

Whole selected VGA graphics register/layout/mask definitions and declarations; original V7VGA endian contract preserved. P46. No new repair.

Reviewed preimage SHA256 9144f39bd60fe0669f3f21a1d2eb6a55412afab80fd199ed24d0d290ecccabb0. Current SHA256 9144f39bd60fe0669f3f21a1d2eb6a55412afab80fd199ed24d0d290ecccabb0.

### 1112 src/mvdm-host/softpc.new/base/inc/egamode.h

src/mvdm-host/softpc.new/base/inc/egamode.h

0e4e418856b919e2b06abe94ea404430ac7dd151ff0032f1cac8e90e83869f9d

f3b27d39c87daf0a9f500f547e39dacaa2c07705

Whole selected EGA mode definitions, PC/AT rather than NEC98; no added mode state. P46. No new repair.

Reviewed preimage SHA256 0e4e418856b919e2b06abe94ea404430ac7dd151ff0032f1cac8e90e83869f9d. Current SHA256 0e4e418856b919e2b06abe94ea404430ac7dd151ff0032f1cac8e90e83869f9d.

### 1113 src/mvdm-host/softpc.new/base/inc/egaports.h

src/mvdm-host/softpc.new/base/inc/egaports.h

e2e367eb1351e378ee5f4f9a796eabd65b20b831ab94e0e485fc1942a968039b

ba598e4507963ae026fa9a72849441b2fb206cb2

Whole selected V7VGA ports and I/O declarations; original HUNTER/alternate-host/non-V7 paths excluded. P46. No new repair.

Reviewed preimage SHA256 e2e367eb1351e378ee5f4f9a796eabd65b20b831ab94e0e485fc1942a968039b. Current SHA256 e2e367eb1351e378ee5f4f9a796eabd65b20b831ab94e0e485fc1942a968039b.

### 1114 src/mvdm-host/softpc.new/base/inc/egaread.h

src/mvdm-host/softpc.new/base/inc/egaread.h

26426c3a19c2fd54a8d1dd9a4e6dd0b8cb0e6c7967f1bce4202f173a142dc5a8

46509f6e378ebedadea8a7bb22b49d8fb842cb43

Whole selected EGA read helpers and declarations matching generated C-VID/CPU read side; existing original exclusion only. P46. No new repair.

Reviewed preimage SHA256 26426c3a19c2fd54a8d1dd9a4e6dd0b8cb0e6c7967f1bce4202f173a142dc5a8. Current SHA256 26426c3a19c2fd54a8d1dd9a4e6dd0b8cb0e6c7967f1bce4202f173a142dc5a8.

### 1115 src/mvdm-host/softpc.new/base/inc/egavideo.h

src/mvdm-host/softpc.new/base/inc/egavideo.h

027f281bc69fa7095b72b5ccc9cb8ce3b89dd9fc94fa5b80fd67befd68c77075

aa483e4eec09ea554c913c6025a8ca141166a019

Whole selected EGA video structures/state declarations; original literal-if0 and unselected profiles excluded. P46. No new repair.

Reviewed preimage SHA256 027f281bc69fa7095b72b5ccc9cb8ce3b89dd9fc94fa5b80fd67befd68c77075. Current SHA256 027f281bc69fa7095b72b5ccc9cb8ce3b89dd9fc94fa5b80fd67befd68c77075.

### 1116 src/mvdm-host/softpc.new/base/inc/emm.h

src/mvdm-host/softpc.new/base/inc/emm.h

58711d5301c30f75d91938b0ede14b1a2e24f03831a4b98b92df0f6564662f3e

70eec2e61fc906319e2886fdcba9581cfa0ae818

Whole NTVDM EMS handle/page/map declarations and macros; matches emm_mngr and host_emm providers; existing unsupported profiles excluded. No new repair.

Reviewed preimage SHA256 58711d5301c30f75d91938b0ede14b1a2e24f03831a4b98b92df0f6564662f3e. Current SHA256 58711d5301c30f75d91938b0ede14b1a2e24f03831a4b98b92df0f6564662f3e.

### 1117 src/mvdm-host/softpc.new/base/inc/equip.h

Original LITTLEND/BIT_ORDER2 equipment-word storage retained. host_def.h sets LITTLEND and BIT_ORDER2. equipmnt.c and floppy.c consume the original fields. BIGEND and BIT_ORDER1 body exclusions account for the difference.

Current SHA256 8f266d49e3721c71699ad71f4e176406ca8a548310d8a8f66317fb55030e7f9f. Raw XP SHA256 8121528b389fa0ce6653bda8ccb6a042282d6c018cd7badf8bc72deb1b0c364e. Raw-byte match: False. Current and S23 final hashes match. Selected-source delta: zero. No new runtime verification.

Reviewed preimage SHA256 8f266d49e3721c71699ad71f4e176406ca8a548310d8a8f66317fb55030e7f9f. Current SHA256 8f266d49e3721c71699ad71f4e176406ca8a548310d8a8f66317fb55030e7f9f.

### 1118 src/mvdm-host/softpc.new/base/inc/error.h

Original NTVDM branch includes host/inc/error.h. Product profiles select NTVDM. The alternate non-NTVDM host-error tables and dispatch API are the only excluded region, and restoring them would not affect the selected path.

Current SHA256 6716d30d33f25ae8b0e626cd08ed05fd59bec4dad796dbeb6c7ecae157b937c6. Raw XP SHA256 a262dcddcb4059e50a24c7795e09f493c9ba6e576ca0e7d904c3e60e6da08e51. Raw-byte match: False. Current and S23 final hashes match. Selected-source delta: zero. No new runtime verification.

Reviewed preimage SHA256 6716d30d33f25ae8b0e626cd08ed05fd59bec4dad796dbeb6c7ecae157b937c6. Current SHA256 6716d30d33f25ae8b0e626cd08ed05fd59bec4dad796dbeb6c7ecae157b937c6.

### 1119 src/mvdm-host/softpc.new/base/inc/fdisk.h

Original fixed-disk declarations and constants. diskbios.c and fla.c use the fdisk provider; no changed parameter width or result encoding.

Current SHA256 7bb7f6bcad81fe7bc980e61689cb29d069abc0eeea1337a0e81b0c918c69a044. Raw XP SHA256 7bb7f6bcad81fe7bc980e61689cb29d069abc0eeea1337a0e81b0c918c69a044. Raw-byte match: True. Current and S23 final hashes match. Selected-source delta: zero. No new runtime verification.

Reviewed preimage SHA256 7bb7f6bcad81fe7bc980e61689cb29d069abc0eeea1337a0e81b0c918c69a044. Current SHA256 7bb7f6bcad81fe7bc980e61689cb29d069abc0eeea1337a0e81b0c918c69a044.

### 1120 src/mvdm-host/softpc.new/base/inc/fla.h

Original floppy abstraction declarations. gfi.c, floppy.c and the NT raw-floppy provider include the header. Media and transfer contracts remain in the original storage interfaces.

Current SHA256 2343c83bb8ff48b88b30bb9ed003bf4f922546971bd178b378a389b3abd34b80. Raw XP SHA256 2343c83bb8ff48b88b30bb9ed003bf4f922546971bd178b378a389b3abd34b80. Raw-byte match: True. Current and S23 final hashes match. Selected-source delta: zero. No new runtime verification.

Reviewed preimage SHA256 2343c83bb8ff48b88b30bb9ed003bf4f922546971bd178b378a389b3abd34b80. Current SHA256 2343c83bb8ff48b88b30bb9ed003bf4f922546971bd178b378a389b3abd34b80.

### 1121 src/mvdm-host/softpc.new/base/inc/floppy.h

Original selected floppy rate, drive count and ANSI prototypes. config.c and floppy.c use the retained declarations. Six exclusions remove alternate rate, NEC-98 and old non-ANSI declarations only.

Current SHA256 e30cb9dae71f0652eeb881e597fb2566d18060bb9b27a02f85207b330801306d. Raw XP SHA256 e12f73f715763b9a860e9e2b6128b8e08ab930aacb8917bfd7951334c9f803ed. Raw-byte match: False. Current and S23 final hashes match. Selected-source delta: zero. No new runtime verification.

Reviewed preimage SHA256 e30cb9dae71f0652eeb881e597fb2566d18060bb9b27a02f85207b330801306d. Current SHA256 e30cb9dae71f0652eeb881e597fb2566d18060bb9b27a02f85207b330801306d.

### 1122 src/mvdm-host/softpc.new/base/inc/ga_defs.h

Original scalar declarations and adapter offsets. gfx_updt.c, video.c and the original EGA read/port providers consume them without a layout mapping change.

Current SHA256 e8c8d47ff6f355dfc2ca34055ee428718d67afb5951b25e23a5d7050d4cc9f10. Raw XP SHA256 e8c8d47ff6f355dfc2ca34055ee428718d67afb5951b25e23a5d7050d4cc9f10. Raw-byte match: True. Current and S23 final hashes match. Selected-source delta: zero. No new runtime verification.

Reviewed preimage SHA256 e8c8d47ff6f355dfc2ca34055ee428718d67afb5951b25e23a5d7050d4cc9f10. Current SHA256 e8c8d47ff6f355dfc2ca34055ee428718d67afb5951b25e23a5d7050d4cc9f10.

### 1123 src/mvdm-host/softpc.new/base/inc/ga_mark.h

Original dirty-mark declarations and tables. ev_glue.c, evidfunc.c and gfx_updt.c use the IU32 offsets and counts for video updates; no standalone host handle or selector was substituted.

Current SHA256 9f510835e14e6d1293512b3e2cf8358270fb58f36cef08d87fbc5d3627f11489. Raw XP SHA256 9f510835e14e6d1293512b3e2cf8358270fb58f36cef08d87fbc5d3627f11489. Raw-byte match: True. Current and S23 final hashes match. Selected-source delta: zero. No new runtime verification.

Reviewed preimage SHA256 9f510835e14e6d1293512b3e2cf8358270fb58f36cef08d87fbc5d3627f11489. Current SHA256 9f510835e14e6d1293512b3e2cf8358270fb58f36cef08d87fbc5d3627f11489.

### 1124 src/mvdm-host/softpc.new/base/inc/gendrvr.h

Two obsolete generic driver declarations are excluded under GEN_DRVR or CDROM. Neither configuration is selected in the current worker build; the actual MSCDEX provider is the separate VCD path. No consumer of the excluded declarations in the selected tree.

Current SHA256 81670d5b0cb1f05a364e0ea4435cea42b8f51cc7c61810429f08eaaea5baa30f. Raw XP SHA256 013b5d77b7d28a921f52eecdd2d00ae687576d3419e007901050d37bd7b5e599. Raw-byte match: False. Current and S23 final hashes match. Selected-source delta: zero. No new runtime verification.

Reviewed preimage SHA256 81670d5b0cb1f05a364e0ea4435cea42b8f51cc7c61810429f08eaaea5baa30f. Current SHA256 81670d5b0cb1f05a364e0ea4435cea42b8f51cc7c61810429f08eaaea5baa30f.

### 1125 src/mvdm-host/softpc.new/base/inc/get_env.h

Original typed environment lookups match get_env.c implementations, including defaults and the selected native environment source; no header ABI migration needed.

Current SHA256 74339ea7423bcae0ebfb5a4247d9f07e68bc7045c2b2a6acfcf733f090a66ee3. Raw XP SHA256 74339ea7423bcae0ebfb5a4247d9f07e68bc7045c2b2a6acfcf733f090a66ee3. Raw-byte match: True. Current and S23 final hashes match. Selected-source delta: zero. No new runtime verification.

Reviewed preimage SHA256 74339ea7423bcae0ebfb5a4247d9f07e68bc7045c2b2a6acfcf733f090a66ee3. Current SHA256 74339ea7423bcae0ebfb5a4247d9f07e68bc7045c2b2a6acfcf733f090a66ee3.

### 1126 src/mvdm-host/softpc.new/base/inc/gfi.h

`src/mvdm-host/softpc.new/base/inc/gfi.h`

True

0/0

Original floppy command/result byte accessors, bounded protocol sizes 9/7, FDC metadata and callback signatures. Native gfi table uses the original command/result byte shapes; no NT4 replacement needed. Include evidence: `src/mvdm-host/softpc.new/host/src/config.c`; `src/mvdm-host/softpc.new/host/src/nt_lpt.c`. No additional S25 repair.

Reviewed preimage SHA256 407735b7f27f596377711cd1976b60d252b83abe75ce956a1103c042e25320ea. Current SHA256 407735b7f27f596377711cd1976b60d252b83abe75ce956a1103c042e25320ea.

### 1127 src/mvdm-host/softpc.new/base/inc/gfitest.h

`src/mvdm-host/softpc.new/base/inc/gfitest.h`

True

0/0

Original optional test-backend declarations retained. Include in gfi.c is not evidence of production test backend selection; no deletion or new provider inferred. Include evidence: `src/mvdm-host/softpc.new/base/disks/gfi.c`. No additional S25 repair.

Reviewed preimage SHA256 f831f93a2ac5fab542c5300e41194662482fd9302fe5a69472ee477c08477c9d. Current SHA256 f831f93a2ac5fab542c5300e41194662482fd9302fe5a69472ee477c08477c9d.

### 1128 src/mvdm-host/softpc.new/base/inc/gfx_upd.h

`src/mvdm-host/softpc.new/base/inc/gfx_upd.h`

False

0/0

Original palette, UPDATE_ALG mark/scroll callback signatures and dirty-region shapes preserved; NT display painters consume shared geometry. NEC/alternate profile bodies remain excluded only under original conditions. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_cga.c`; `src/mvdm-host/softpc.new/host/src/nt_det.c`. No additional S25 repair.

Reviewed preimage SHA256 f19c041ea7001209de009a5376190cc1ff8b01be79bc4798c1bf0329b76052bd. Current SHA256 f19c041ea7001209de009a5376190cc1ff8b01be79bc4798c1bf0329b76052bd.

### 1129 src/mvdm-host/softpc.new/base/inc/gisp_sas.h

`src/mvdm-host/softpc.new/base/inc/gisp_sas.h`

False

0/0

GISP-specific interface excluded under original GISP profile; no selected CCPU SAS replacement hidden here. Include evidence: `src/mvdm-host/softpc.new/base/bios/emm_fncs.c`. No additional S25 repair.

Reviewed preimage SHA256 f9d031292418a7c895bf5cbddf89598878bba266d2fbbab9c46d4b0cf70ccf84. Current SHA256 f9d031292418a7c895bf5cbddf89598878bba266d2fbbab9c46d4b0cf70ccf84.

### 1130 src/mvdm-host/softpc.new/base/inc/gispsvga.h

`src/mvdm-host/softpc.new/base/inc/gispsvga.h`

False

0/0

Original GISP_SVGA feature branch excluded; selected BIOS/ROM consumers use their original non-GISP route. Include evidence: `src/mvdm-host/softpc.new/base/bios/bios.c`; `src/mvdm-host/softpc.new/base/system/rom.c`. No additional S25 repair.

Reviewed preimage SHA256 2327f7b8523f88d268c05fa8ccf874c9b360f54d0fe7b1f5667e5ab5fa4bbb40. Current SHA256 2327f7b8523f88d268c05fa8ccf874c9b360f54d0fe7b1f5667e5ab5fa4bbb40.

### 1131 src/mvdm-host/softpc.new/base/inc/gmi.h

`src/mvdm-host/softpc.new/base/inc/gmi.h`

False

0/0

Selected generic memory/video geometry interface unchanged; original alternate configuration exclusions only. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_cga.c`; `src/mvdm-host/softpc.new/host/src/nt_det.c`. No additional S25 repair.

Reviewed preimage SHA256 412ea3f649a4aae45dfeaf82d088cc78a1e029ec85c94a357d0ad1980ca9796f. Current SHA256 412ea3f649a4aae45dfeaf82d088cc78a1e029ec85c94a357d0ad1980ca9796f.

### 1132 src/mvdm-host/softpc.new/base/inc/gvi.h

`src/mvdm-host/softpc.new/base/inc/gvi.h`

False

1/2

One shared CHAIN2 screen pointer conversion adapts original C-VID plane backing to text/scroll/cursor readers. S23 P47 independent original rule writes prove guest cell displacement differs from flat offset; no duplicated paint engine. Current nt_cga/gfx_updt readers retain this accessor. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_cga.c`; `src/mvdm-host/softpc.new/host/src/nt_det.c`. No additional S25 repair.

Reviewed preimage SHA256 36b4198772d6f6cc5e826deba7c2105dd4b5b948a576d4d38598cd7213c4fcd7. Current SHA256 36b4198772d6f6cc5e826deba7c2105dd4b5b948a576d4d38598cd7213c4fcd7.

### 1133 src/mvdm-host/softpc.new/base/inc/hfx.h

`src/mvdm-host/softpc.new/base/inc/hfx.h`

False

0/0

HFX-only branch excluded; selected BIOS include does not activate another host file system. No unconditional selected declarations removed. Include evidence: `src/mvdm-host/softpc.new/base/bios/bios.c`. No additional S25 repair.

Reviewed preimage SHA256 bf96f87abf8da1fc6ff4c9140db1d20af6fbcd5aa460a3ca0ecb2630d39e5358. Current SHA256 bf96f87abf8da1fc6ff4c9140db1d20af6fbcd5aa460a3ca0ecb2630d39e5358.

### 1134 src/mvdm-host/softpc.new/base/inc/host.h

`src/mvdm-host/softpc.new/base/inc/host.h`

False

0/0

Original selected host file/floppy/memory helpers and types preserved. PC_CONFIG, SUSPEND and SETUID_ROOT alternatives remain original-condition exclusions; no extra product ABI invented. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_event.c`; `src/mvdm-host/softpc.new/host/src/nt_graph.c`. No additional S25 repair.

Reviewed preimage SHA256 67d210c5d1957575d51d6734f63dbcc4e8ffba3f92f8b6d14e519f1458affbfa. Current SHA256 67d210c5d1957575d51d6734f63dbcc4e8ffba3f92f8b6d14e519f1458affbfa.

### 1135 src/mvdm-host/softpc.new/base/inc/host_cfg.h

`src/mvdm-host/softpc.new/base/inc/host_cfg.h`

True

0/0

Original empty host configuration include guard retained; config.h includes it. No missing implementation inferred from empty original file. Include evidence: `src/mvdm-host/softpc.new/base/inc/config.h`. No additional S25 repair.

Reviewed preimage SHA256 cc396afb209e97d88fd9ef66a180bbecc442f56562de6cb24b6971a172e45a07. Current SHA256 cc396afb209e97d88fd9ef66a180bbecc442f56562de6cb24b6971a172e45a07.

### 1136 src/mvdm-host/softpc.new/base/inc/host_com.h

`src/mvdm-host/softpc.new/base/inc/host_com.h`

False

0/0

Original COM lifecycle, IOCTL/error/modem/baud constants and NTVDM locking signatures retained; nt_com/nt_wcom/com providers use them. FIFO_ON/PS_FLUSHING alternative declarations excluded. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_com.c`; `src/mvdm-host/softpc.new/host/src/nt_wcom.c`. No additional S25 repair.

Reviewed preimage SHA256 00a1f4d8e937dc3a913d4448365ac60771500ccbf26d9a8b008fe05e33e999c7. Current SHA256 00a1f4d8e937dc3a913d4448365ac60771500ccbf26d9a8b008fe05e33e999c7.

### 1137 src/mvdm-host/softpc.new/base/inc/host_gwi.h

`src/mvdm-host/softpc.new/base/inc/host_gwi.h`

True

0/0

Original empty host graphics/window interface file retained; gfx_upd/keyboard include it. No deletion based on lack of declarations. Include evidence: `src/mvdm-host/softpc.new/base/inc/gfx_upd.h`; `src/mvdm-host/softpc.new/base/inc/keyboard.h`. No additional S25 repair.

Reviewed preimage SHA256 7f5fd9d64ecf10f700c774e367740d8c761a6345e73ed1352288a39b33a73526. Current SHA256 7f5fd9d64ecf10f700c774e367740d8c761a6345e73ed1352288a39b33a73526.

### 1138 src/mvdm-host/softpc.new/base/inc/host_lpt.h

`src/mvdm-host/softpc.new/base/inc/host_lpt.h`

False

0/0

PRINTER/NTVDM print-byte/document/status and port signatures retain original ownership convention; nt_lpt provider. NEC and PS_FLUSHING alternatives excluded. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_lpt.c`; `src/mvdm-host/softpc.new/base/bios/reset.c`. No additional S25 repair.

Reviewed preimage SHA256 33414da6ca20536820c0421788515f0469c4b08de9b110c340448961667b18d0. Current SHA256 33414da6ca20536820c0421788515f0469c4b08de9b110c340448961667b18d0.

### 1139 src/mvdm-host/softpc.new/base/inc/host_nls.h

`src/mvdm-host/softpc.new/base/inc/host_nls.h`

False

0/0

Original message IDs and bounded host_nls_get_msg declaration, NTVDM alias retained; nt_error message consumer. No string encoding ABI changed. Include evidence: `src/mvdm-host/softpc.new/obj.vdm/ntvdm.c`; `src/mvdm-host/softpc.new/host/src/nt_error.c`. No additional S25 repair.

Reviewed preimage SHA256 8957854d6be862154883f55a5031e3948f267ba8936de8300afc2b19c61660f0. Current SHA256 8957854d6be862154883f55a5031e3948f267ba8936de8300afc2b19c61660f0.

### 1140 src/mvdm-host/softpc.new/base/inc/host_sas.h

`src/mvdm-host/softpc.new/base/inc/host_sas.h`

False

0/0

Original HOST_SAS alternatives excluded; selected CCPU memory interface comes through sas.h/c_sas.h, not a second host SAS provider. Include evidence: `src/mvdm-host/softpc.new/base/inc/sas.h`. No additional S25 repair.

Reviewed preimage SHA256 d0e5ad18f095e34f3236d353dfd8c4da2b3b32b74c8c2ed807a4adb90df00a74. Current SHA256 d0e5ad18f095e34f3236d353dfd8c4da2b3b32b74c8c2ed807a4adb90df00a74.

### 1141 src/mvdm-host/softpc.new/base/inc/hunter.h

`src/mvdm-host/softpc.new/base/inc/hunter.h`

False

0/0

Original HUNTER-only diagnostic interface excluded; no selected runtime obligation. Include evidence: `src/mvdm-host/softpc.new/base/bios/reset.c`. No additional S25 repair.

Reviewed preimage SHA256 5f11ef1cd214253448365c74ee22d8bde80c773e73d56f500da361df6c06704f. Current SHA256 5f11ef1cd214253448365c74ee22d8bde80c773e73d56f500da361df6c06704f.

### 1142 src/mvdm-host/softpc.new/base/inc/ica.h

`src/mvdm-host/softpc.new/base/inc/ica.h`

False

1/2

Preserve CCPU exclusion from legacy CPU_HW_INT=0 macro: cpuint_c.h declares reset=0/hardware=2 and c_main switches both. P48 real-product compile control vs original guard proves duplicate-case failure. Other PIC declarations and mask-valued ica_RestartInterrupts preserved. Include evidence: `src/mvdm-host/vdmredir/vrdlcpst.c`; `src/mvdm-host/vdmredir/vrinit.c`. No additional S25 repair.

Reviewed preimage SHA256 cd4a8cc73a818daf08d3accedd9ce6d355df97000916b71aa72998d06c808f72. Current SHA256 cd4a8cc73a818daf08d3accedd9ce6d355df97000916b71aa72998d06c808f72.

### 1143 src/mvdm-host/softpc.new/base/inc/idetect.h

`src/mvdm-host/softpc.new/base/inc/idetect.h`

False

0/0

Original NTVDM HostIdleNoActivity and idle control macros retained; nt_idle provider and device callers. No extra scheduling queue introduced. Include evidence: `src/mvdm-host/vdmredir/vrnmpipe.c`; `src/mvdm-host/softpc.new/host/src/nt_bop.c`. No additional S25 repair.

Reviewed preimage SHA256 f41a2fe2d937d26fb8ccfa9a571dead02cb9f395def7176a943b1997eed631cd. Current SHA256 f41a2fe2d937d26fb8ccfa9a571dead02cb9f395def7176a943b1997eed631cd.

### 1144 src/mvdm-host/softpc.new/base/inc/ios.h

`src/mvdm-host/softpc.new/base/inc/ios.h`

False

0/0

Original NTVDM 64KiB port space, adapter numbers, byte/word/dword callbacks and connect/disconnect declarations match ios device dispatcher. Selected widths remain guest widths; excluded alternate machines not reintroduced. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_com.c`; `src/mvdm-host/softpc.new/host/src/nt_cpu.c`. No additional S25 repair.

Reviewed preimage SHA256 a2542ad22ba83e79c45ec1f67947b9354b3831902ef68f5e2d60bedf19fcd692. Current SHA256 a2542ad22ba83e79c45ec1f67947b9354b3831902ef68f5e2d60bedf19fcd692.

### 1145 src/mvdm-host/softpc.new/base/inc/keyba.h

`src/mvdm-host/softpc.new/base/inc/keyba.h`

False

0/0

Original controller input/output callback and init/post declarations match keyba provider and native input consumers; no typeahead queue introduced by this header. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_event.c`; `src/mvdm-host/softpc.new/host/src/nt_input.c`. No additional S25 repair.

Reviewed preimage SHA256 90a69cc9116b9c1c3ddbf7ea305f2af45a5825035fc405a63c195316afad35f5. Current SHA256 90a69cc9116b9c1c3ddbf7ea305f2af45a5825035fc405a63c195316afad35f5.

### 1146 src/mvdm-host/softpc.new/base/inc/keyboard.h

`src/mvdm-host/softpc.new/base/inc/keyboard.h`

True

0/0

Original BIOS keyboard flags, scan constants and buffer state retained byte-identically; keybd_io and nt_input readers retain guest offsets. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_event.c`; `src/mvdm-host/softpc.new/host/src/nt_input.c`. No additional S25 repair.

Reviewed preimage SHA256 dc63ed1ca7c58c80f0869427a09df6799e96ae4191413a7eecfe9ab751700fa6. Current SHA256 dc63ed1ca7c58c80f0869427a09df6799e96ae4191413a7eecfe9ab751700fa6.

### 1147 src/mvdm-host/softpc.new/base/inc/lock.h

`src/mvdm-host/softpc.new/base/inc/lock.h`

False

0/0

Original selected lock contract retained; host floppy includes it; alternate platform branch excluded. No new lock object ownership. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_rflop.c`. No additional S25 repair.

Reviewed preimage SHA256 3314e603e35b938e06ba4509d53e67ee320f7118e720a6e4038a3fa8daf9bd28. Current SHA256 3314e603e35b938e06ba4509d53e67ee320f7118e720a6e4038a3fa8daf9bd28.

### 1148 src/mvdm-host/softpc.new/base/inc/mouse.h

`src/mvdm-host/softpc.new/base/inc/mouse.h`

False

0/0

Original selected mouse hardware/init API retained; mouse.c and reset callers agree; original nonselected branch excluded. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_event.c`; `src/mvdm-host/softpc.new/base/bios/reset.c`. No additional S25 repair.

Reviewed preimage SHA256 717da003e34dd1f20662434e54dee44184cde364bdaf4479f9e88409fa56f5b6. Current SHA256 717da003e34dd1f20662434e54dee44184cde364bdaf4479f9e88409fa56f5b6.

### 1149 src/mvdm-host/softpc.new/base/inc/mouse_io.h

`src/mvdm-host/softpc.new/base/inc/mouse_io.h`

False

2/6

Two existing instance facts, saved_text_address and saved_cursor_kind, identify the actual overwritten background across page/mode transition. mouse_io.c:5535/5654–5683 uses them for one matching erase. P49 original-body negative control demonstrates wrong page restoration without them; no new registry/state machine. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_event.c`; `src/mvdm-host/softpc.new/host/src/nt_mouse.c`. No additional S25 repair.

Reviewed preimage SHA256 67d6f42ef9add2a4e7a2699c7ebab43e758791a2ef7dd15b528f1bf6a274b2e2. Current SHA256 67d6f42ef9add2a4e7a2699c7ebab43e758791a2ef7dd15b528f1bf6a274b2e2.

### 1150 src/mvdm-host/softpc.new/base/inc/ppi.h

`src/mvdm-host/softpc.new/base/inc/ppi.h`

False

0/0

Original ANSI PPI init/read/write interface consumed by reset/keyboard; non-ANSI declarations excluded. Include evidence: `src/mvdm-host/softpc.new/base/bios/reset.c`; `src/mvdm-host/softpc.new/base/keymouse/keyba.c`. No additional S25 repair.

Reviewed preimage SHA256 61a23ee09e4a26770741a7f182f894b147e3136890a858133c9c1606573a2f7d. Current SHA256 61a23ee09e4a26770741a7f182f894b147e3136890a858133c9c1606573a2f7d.

### 1151 src/mvdm-host/softpc.new/base/inc/printer.h

`src/mvdm-host/softpc.new/base/inc/printer.h`

False

0/0

Original printer lifecycle/status callbacks and BIOS port/timeout offsets retained; original NEC/non-ANSI/PS_FLUSHING alternatives excluded. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_lpt.c`; `src/mvdm-host/softpc.new/base/bios/reset.c`. No additional S25 repair.

Reviewed preimage SHA256 3d3e2e26587b5a23349cd923ca8f4685f8dc4723889caac4c762fe4697da51ff. Current SHA256 3d3e2e26587b5a23349cd923ca8f4685f8dc4723889caac4c762fe4697da51ff.

### 1152 src/mvdm-host/softpc.new/base/inc/profile.h

`src/mvdm-host/softpc.new/base/inc/profile.h`

False

0/0

Original profiling timestamp/list/callback structures retained; NTVDM critical-section declarations selected. Optional profile source include alone does not prove product profiling execution. Include evidence: `src/mvdm-host/softpc.new/base/debug/profile.c`. No additional S25 repair.

Reviewed preimage SHA256 daf03e8a3b50314048e0a0813a07428299c99a140fed2fddd685b40cfedfaafa. Current SHA256 daf03e8a3b50314048e0a0813a07428299c99a140fed2fddd685b40cfedfaafa.

### 1153 src/mvdm-host/softpc.new/base/inc/quick_ev.h

`src/mvdm-host/softpc.new/base/inc/quick_ev.h`

False

0/0

Original long-parameter callback and event-handle add/delete/dispatch contract with CPU40 conversion aliases retained; nt_eoi, nt_sbdsp and nt_timer actual consumers. Native worker uses Win32 long contract, no pointer widened/narrowed by this header. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_eoi.c`; `src/mvdm-host/softpc.new/host/src/nt_sbdsp.c`. No additional S25 repair.

Reviewed preimage SHA256 fae74e10e564b1755b5c755991d9b8bfc78ddc21c807482d4726cf35fd2f6a18. Current SHA256 fae74e10e564b1755b5c755991d9b8bfc78ddc21c807482d4726cf35fd2f6a18.

### 1154 src/mvdm-host/softpc.new/base/inc/rom.h

`src/mvdm-host/softpc.new/base/inc/rom.h`

True

0/0

Original ROM image extern arrays and copy/checksum/read interface retained; reset, rom.c and CCPU SAS use it. Include evidence: `src/mvdm-host/softpc.new/host/src/config.c`; `src/mvdm-host/softpc.new/base/bios/reset.c`. No additional S25 repair.

Reviewed preimage SHA256 8beb30e866d660cb7c7d02b6364ea092f8e8974dfaef6e19c3f9a7c5de17d1ec. Current SHA256 8beb30e866d660cb7c7d02b6364ea092f8e8974dfaef6e19c3f9a7c5de17d1ec.

### 1155 src/mvdm-host/softpc.new/base/inc/rs232.h

`src/mvdm-host/softpc.new/base/inc/rs232.h`

False

0/0

Original little-endian BIT_ORDER2 UART register unions, port/baud/interrupt constants and COM signatures preserved; nt_com/com match. BIGEND/NEC/FIFO_ON/IRET variants stay excluded. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_com.c`; `src/mvdm-host/softpc.new/host/src/nt_wcom.c`. No additional S25 repair.

Reviewed preimage SHA256 38fdc89f4e31141099de99736cad5a8bee34f345ed7bdba28c4875d996b9d850. Current SHA256 38fdc89f4e31141099de99736cad5a8bee34f345ed7bdba28c4875d996b9d850.

### 1156 src/mvdm-host/softpc.new/base/inc/rtc_bios.h

`src/mvdm-host/softpc.new/base/inc/rtc_bios.h`

True

0/0

Original BIOS RTC guest offsets, TIME_DEC and union retained byte-identically; rtc_bios/cmos/tape consumers, no host pointer ABI. Include evidence: `src/mvdm-host/softpc.new/base/bios/cmos_bis.c`; `src/mvdm-host/softpc.new/base/bios/rtc_bios.c`. No additional S25 repair.

Reviewed preimage SHA256 5351e07637a4925311775332104c0617411780a7a7977eea3daa8c2162a80bf5. Current SHA256 5351e07637a4925311775332104c0617411780a7a7977eea3daa8c2162a80bf5.

### 1157 src/mvdm-host/softpc.new/base/inc/sas.h

`src/mvdm-host/softpc.new/base/inc/sas.h`

False

1/2

One EGA_ROM_END correction C5000→C8000 matches original read_video_rom 32KiB reservation. P90 Win30 ROM checksum/UMB allocation/physical-font mapping evidence proves overwritten ROM tail without correction. Reuse final S23 1/2 count, not earlier P49 0/0; CCPU SAS interface/other original branches unchanged. Include evidence: `src/mvdm-host/softpc.new/host/src/config.c`; `src/mvdm-host/softpc.new/host/src/nt_bop.c`. No additional S25 repair.

Reviewed preimage SHA256 290177544981941afd0c8a65901f9b565f1674d39b662203f450b84fc8f0f944. Current SHA256 290177544981941afd0c8a65901f9b565f1674d39b662203f450b84fc8f0f944.

### 1158 src/mvdm-host/softpc.new/base/inc/sasp.h

`src/mvdm-host/softpc.new/base/inc/sasp.h`

True

0/0

Original SasSetPointers(struct SasVector*) declaration retained; ccpusas4 include, no duplicate callback vector ABI. Include evidence: `src/mvdm-host/softpc.new/base/ccpu386/ccpusas4.c`. No additional S25 repair.

Reviewed preimage SHA256 861eb41563531cab6d3b0011161188ff1dbeefa985af1074afaa2ff436a7d696. Current SHA256 861eb41563531cab6d3b0011161188ff1dbeefa985af1074afaa2ff436a7d696.

### 1159 src/mvdm-host/softpc.new/base/inc/sndblst.h

`src/mvdm-host/softpc.new/base/inc/sndblst.h`

False

1/1

Existing MIDI UART command 0x36 definition consumed by nt_sbdsp.c:1099. S23 XMS review reconciles delivered sound evidence X08289; does not introduce another MIDI engine. Other DSP/IRQ/DMA contracts original. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_msscs.c`; `src/mvdm-host/softpc.new/host/src/nt_sb.c`. No additional S25 repair.

Reviewed preimage SHA256 5637a6693811c0f524432c153ef759a481f0274c7bbe19a3770688046233287e. Current SHA256 5637a6693811c0f524432c153ef759a481f0274c7bbe19a3770688046233287e.

### 1160 src/mvdm-host/softpc.new/base/inc/spcfile.h

`src/mvdm-host/softpc.new/base/inc/spcfile.h`

True

0/0

Original file policy constants and host_find_file declaration retained; config/native input file consumers, no private replacement object. Include evidence: `src/mvdm-host/softpc.new/host/src/config.c`; `src/mvdm-host/softpc.new/host/src/nt_event.c`. No additional S25 repair.

Reviewed preimage SHA256 231bd47a01f69ea8cb30203be63045871e5f88d5686cbac7b680892b170e6bcc. Current SHA256 231bd47a01f69ea8cb30203be63045871e5f88d5686cbac7b680892b170e6bcc.

### 1161 src/mvdm-host/softpc.new/base/inc/suplib.h

`src/mvdm-host/softpc.new/base/inc/suplib.h`

False

0/0

Original NTVDM path separator and path/file callback declarations retained, including unused originals; host_inc consumer. No current ABI divergence. Include evidence: `src/mvdm-host/softpc.new/host/inc/host_inc.h`. No additional S25 repair.

Reviewed preimage SHA256 c331f573bbfe1b2156b1f355ce2fdbd5d6161bc3ef355f50d29b548b86614c9b. Current SHA256 c331f573bbfe1b2156b1f355ce2fdbd5d6161bc3ef355f50d29b548b86614c9b.

### 1162 src/mvdm-host/softpc.new/base/inc/tape_io.h

`src/mvdm-host/softpc.new/base/inc/tape_io.h`

True

0/0

Original INT15 function codes and cassette entry retained byte-identically; tape BIOS/floppy consumers, no changed guest API. Include evidence: `src/mvdm-host/softpc.new/base/bios/tape_io.c`; `src/mvdm-host/softpc.new/base/disks/floppy.c`. No additional S25 repair.

Reviewed preimage SHA256 5dc7f546ac3e60e55e947c3314ccb5f60215cebd06d16ff69c96af6a3bb501d6. Current SHA256 5dc7f546ac3e60e55e947c3314ccb5f60215cebd06d16ff69c96af6a3bb501d6.

### 1163 src/mvdm-host/softpc.new/base/inc/timer.h

`src/mvdm-host/softpc.new/base/inc/timer.h`

False

0/0

Original tick constants, Timedelta and timer function-pointer signatures retained; nt_timer/system timer providers keep lifecycle. Alternate platform branches excluded without changing selected timing contract. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_lpt.c`; `src/mvdm-host/softpc.new/host/src/nt_reset.c`. No additional S25 repair.

Reviewed preimage SHA256 79659c7434f7f91aa72ca191f2fd59c68163e77e9a8660cfeb48b37af3673495. Current SHA256 79659c7434f7f91aa72ca191f2fd59c68163e77e9a8660cfeb48b37af3673495.

### 1164 src/mvdm-host/softpc.new/base/inc/timestmp.h

`src/mvdm-host/softpc.new/base/inc/timestmp.h`

True

0/0

Original two-IUH QTIMESTAMP and host timestamp API retained; qevnt/nt_timer use same native shape. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_timer.c`; `src/mvdm-host/softpc.new/base/system/qevnt.c`. No additional S25 repair.

Reviewed preimage SHA256 8ddc2b6b7823ad249acb359dbf4bfcd77333c2cd13b5ce75f7f20d6ac231b4c0. Current SHA256 8ddc2b6b7823ad249acb359dbf4bfcd77333c2cd13b5ce75f7f20d6ac231b4c0.

### 1165 src/mvdm-host/softpc.new/base/inc/timeval.h

`src/mvdm-host/softpc.new/base/inc/timeval.h`

False

1/2

Keep long host_time(long*) matching untouched XP nt_unix.c:348 provider; modern CRT time_t is 64-bit while Win32 long is 32-bit. P50 actual compiler substitution proves incompatible original declaration. No global CRT profile change; timeval guest/host fields otherwise original. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_emm.c`; `src/mvdm-host/softpc.new/host/src/nt_timer.c`. No additional S25 repair.

Reviewed preimage SHA256 cf66700e95057c96250be97ea9568e8107dcfcfa71689c6a3c66948a1e9f786c. Current SHA256 cf66700e95057c96250be97ea9568e8107dcfcfa71689c6a3c66948a1e9f786c.

### 1166 src/mvdm-host/softpc.new/base/inc/tmstrobe.h

`src/mvdm-host/softpc.new/base/inc/tmstrobe.h`

True

0/0

Original time_strobe/callback declarations retained; timestrb/cmosnt/nt_timer consumers. No asynchronous request state added. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_timer.c`; `src/mvdm-host/softpc.new/base/system/cmosnt.c`. No additional S25 repair.

Reviewed preimage SHA256 59ae1702556022757b133c494b2dcfb140b55efbed72daa5c70a8e939e368d3a. Current SHA256 59ae1702556022757b133c494b2dcfb140b55efbed72daa5c70a8e939e368d3a.

### 1167 src/mvdm-host/softpc.new/base/inc/trace.h

`src/mvdm-host/softpc.new/base/inc/trace.h`

False

0/0

Original selected PROD trace macros/interfaces retained; non-PROD/alternate layouts excluded under original conditions. No logging-state fix needed in this header. Include evidence: `src/mvdm-host/softpc.new/host/src/config.c`; `src/mvdm-host/softpc.new/host/src/nt_cga.c`. No additional S25 repair.

Reviewed preimage SHA256 d0e1b2ca0adaa10e6eb568b2cf7cb3edb461c56800955567a48a0229ae29302e. Current SHA256 d0e1b2ca0adaa10e6eb568b2cf7cb3edb461c56800955567a48a0229ae29302e.

### 1168 src/mvdm-host/softpc.new/base/inc/umb.h

`src/mvdm-host/softpc.new/base/inc/umb.h`

True

0/0

Original UMB types and mapping/allocation APIs retained; xmsumb and nt_umb providers, no new mirror debt. Include evidence: `src/mvdm-host/xms.486/xms.c`; `src/mvdm-host/xms.486/xmsumb.c`. No additional S25 repair.

Reviewed preimage SHA256 c59d1f35512a9e58009abf5bf398903eec16a04d3ce646bccf89d113e629484d. Current SHA256 c59d1f35512a9e58009abf5bf398903eec16a04d3ce646bccf89d113e629484d.

### 1169 src/mvdm-host/softpc.new/base/inc/vga_dac.h

`src/mvdm-host/softpc.new/base/inc/vga_dac.h`

True

0/0

Original DAC port/color declarations and constants retained; vga_vide direct consumer. Include evidence: `src/mvdm-host/softpc.new/base/video/vga_vide.c`. No additional S25 repair.

Reviewed preimage SHA256 d10f721bd10a3844c94398a51dc3587cfbcd97caf4023f35c95ec79ae6b9adad. Current SHA256 d10f721bd10a3844c94398a51dc3587cfbcd97caf4023f35c95ec79ae6b9adad.

### 1170 src/mvdm-host/softpc.new/base/inc/vgaports.h

`src/mvdm-host/softpc.new/base/inc/vgaports.h`

False

0/0

Original selected VGA register port layouts and constants retained; mouse_io/ega_mode/ega_vide consume same selected bit ordering. Unsupported alternatives excluded. Include evidence: `src/mvdm-host/softpc.new/base/keymouse/mouse_io.c`; `src/mvdm-host/softpc.new/base/video/ega_mode.c`. No additional S25 repair.

Reviewed preimage SHA256 2729c28d2174a0cc2a438cf70a8abb73ccbc24be23a5d1194e6dbb58ed881444. Current SHA256 2729c28d2174a0cc2a438cf70a8abb73ccbc24be23a5d1194e6dbb58ed881444.

### 1171 src/mvdm-host/softpc.new/base/inc/video.h

`src/mvdm-host/softpc.new/base/inc/video.h`

False

0/0

Original BIOS video offsets/modes and selected display API retained; nt_cga/nt_det/nt_event consume them. No new host font/cursor path. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_cga.c`; `src/mvdm-host/softpc.new/host/src/nt_det.c`. No additional S25 repair.

Reviewed preimage SHA256 0e3b0445b63f242076babe4c27bad0f7cb6b9ae0984645d5515a5b13b8a88eab. Current SHA256 0e3b0445b63f242076babe4c27bad0f7cb6b9ae0984645d5515a5b13b8a88eab.

### 1172 src/mvdm-host/softpc.new/base/inc/virtual.h

`src/mvdm-host/softpc.new/base/inc/virtual.h`

True

0/0

Original virtual BIOS function interface retained byte-identically; virtual.c/bios/reset callers. Include evidence: `src/mvdm-host/softpc.new/base/bios/bios.c`; `src/mvdm-host/softpc.new/base/bios/reset.c`. No additional S25 repair.

Reviewed preimage SHA256 57ae800ca06293867949f1e7bc6130ba8a93f226c95a111956933bdeff19a21e. Current SHA256 57ae800ca06293867949f1e7bc6130ba8a93f226c95a111956933bdeff19a21e.

### 1173 src/mvdm-host/softpc.new/base/inc/xt.h

`src/mvdm-host/softpc.new/base/inc/xt.h`

False

0/0

Original selected base machine/BIOS constants retained; core device consumers; original alternate-machine condition bodies only excluded. Include evidence: `src/mvdm-host/vdmredir/vrdlcpst.c`; `src/mvdm-host/vdmredir/vrinit.c`. No additional S25 repair.

Reviewed preimage SHA256 7aadd00a96bd35bec42605aed6603de929bff0505b126f0e85eaac723a6477fd. Current SHA256 7aadd00a96bd35bec42605aed6603de929bff0505b126f0e85eaac723a6477fd.

### 1174 src/mvdm-host/softpc.new/base/inc/yoda.h

`src/mvdm-host/softpc.new/base/inc/yoda.h`

False

0/0

Original selected PROD diagnostics disable macros retained; non-PROD diagnostic branch excluded. No missing debugger implementation inferred from disabled macros. Include evidence: `src/mvdm-host/softpc.new/host/src/nt_bop.c`; `src/mvdm-host/softpc.new/host/src/nt_cpu.c`. No additional S25 repair.

Reviewed preimage SHA256 3f09b9f2efb97f04717970a430e81dd7ea08b4ddfae17729c4d7e5ba4bdde9f6. Current SHA256 3f09b9f2efb97f04717970a430e81dd7ea08b4ddfae17729c4d7e5ba4bdde9f6.

### 1175 src/mvdm-host/softpc.new/base/keymouse/keyba.c

`src/mvdm-host/softpc.new/base/keymouse/keyba.c`

False

24/81

24 retained functional groups: raw-origin metadata stays on existing 6805/held/prefix/output slots; data-read and EOI facts retire one slot only after both; reset cancels only user-origin pending IRQ; reply latch/C0 values update NT-visible state; CPU reset uses existing public provider. nt_event:2358 queries PendingKeyboardHistory before reset/return; mouse-independent keyboard history owned by B. Reuse S23 P50 full-file disposition and actual controller/PIC90 plus original negative alternatives; hash unchanged. No new queue or migration fault found. No additional S25 repair.

Reviewed preimage SHA256 03e00c8aa7daa166acb8d63708bf9b2e7ac0593dce2fcf5b708a0406231816d5. Current SHA256 03e00c8aa7daa166acb8d63708bf9b2e7ac0593dce2fcf5b708a0406231816d5.

### 1176 src/mvdm-host/softpc.new/base/keymouse/keybd_io.c

base/keymouse/keybd_io.c

Keyboard BIOS interrupt/table setup and stream pointers; retain three established guest/native address-domain corrections, original other selected units.

Reviewed preimage SHA256 6ef873c75aab17c930d9c9c33eb71a49ed998ec3ccceb5a4f20bb1bf12fb8bfa. Current SHA256 6ef873c75aab17c930d9c9c33eb71a49ed998ec3ccceb5a4f20bb1bf12fb8bfa.

### 1177 src/mvdm-host/softpc.new/base/keymouse/mouse.c

base/keymouse/mouse.c

Original platform mouse dispatch retained outside existing exclusions; no nonexcluded functional gap.

Reviewed preimage SHA256 af2a7b4d7d9da0badaf45b392ce632425a4d85ceb44602d48c4e0f96b3af9772. Current SHA256 af2a7b4d7d9da0badaf45b392ce632425a4d85ceb44602d48c4e0f96b3af9772.

### 1178 src/mvdm-host/softpc.new/base/keymouse/mouse_io.c

base/keymouse/mouse_io.c

INT33 state, cursor drawing/erase, INT10 interaction, callbacks and virtual-instance handoff; retain bounded functional adaptations above, no new gap.

Reviewed preimage SHA256 74fa374d1ffa5535dc638c15debc6159f419636006a187fdeecbdba52c5bfe27. Current SHA256 74fa374d1ffa5535dc638c15debc6159f419636006a187fdeecbdba52c5bfe27.

### 1179 src/mvdm-host/softpc.new/base/keymouse/ppi.c

base/keymouse/ppi.c

Original PPI port behavior, selected source retained.

Reviewed preimage SHA256 64d0a732205ba3ab3176bc0c8b1f15a124fb6fea4bb309590fc4161f8b83bc10. Current SHA256 64d0a732205ba3ab3176bc0c8b1f15a124fb6fea4bb309590fc4161f8b83bc10.

### 1180 src/mvdm-host/softpc.new/base/support/get_env.c

base/support/get_env.c

Original host environment selection/lookup, only established platform exclusions.

Reviewed preimage SHA256 0edab9f26ab0a5fae8db1659ae020c28f6dc1287e5ff2bb679703ef43a9407d2. Current SHA256 0edab9f26ab0a5fae8db1659ae020c28f6dc1287e5ff2bb679703ef43a9407d2.

### 1181 src/mvdm-host/softpc.new/base/support/ios.c

base/support/ios.c

Original adapter tables and byte/word fallback I/O, matching host overlay; no new interface gap.

Reviewed preimage SHA256 117a8e012483ffc0cfab907faaa41c93d583360310f7fd43ee58ba93cbb49daf. Current SHA256 117a8e012483ffc0cfab907faaa41c93d583360310f7fd43ee58ba93cbb49daf.

### 1182 src/mvdm-host/softpc.new/base/support/main.c

base/support/main.c

Original initialization and CPU tail with required prepare/run lifecycle split; current by-value argc matches actual caller.

Reviewed preimage SHA256 8c783a3b9dbc43b9cbd32e418755f39a32518091a3b26cb1d5b9a55e60e5d64a. Current SHA256 8c783a3b9dbc43b9cbd32e418755f39a32518091a3b26cb1d5b9a55e60e5d64a.

### 1183 src/mvdm-host/softpc.new/base/support/terminat.c

base/support/terminat.c

Original device teardown preceded by existing producer retirement authority; retain minimal lifetime boundary.

Reviewed preimage SHA256 66d7b5c68499026fcfa044f9488ccac419eb48e008983a438770e0ddf6abc23e. Current SHA256 66d7b5c68499026fcfa044f9488ccac419eb48e008983a438770e0ddf6abc23e.

### 1184 src/mvdm-host/softpc.new/base/support/time_day.c

base/support/time_day.c

Original BIOS/host time-of-day provider, retained selected source.

Reviewed preimage SHA256 b450638f732b9d5765d54f87fb180d494747cc1d113f6fda75b2991057edaa93. Current SHA256 b450638f732b9d5765d54f87fb180d494747cc1d113f6fda75b2991057edaa93.

### 1185 src/mvdm-host/softpc.new/base/system/at_dma.c

base/system/at_dma.c

Original DMA address/count/mode/transfer routines, including direction/wrap contract; no new changed DMA algorithm.

Reviewed preimage SHA256 cd724bf89d2efd5a49ba2897a595b95e3df4e7cba3227c33162e0d7528bd5389. Current SHA256 cd724bf89d2efd5a49ba2897a595b95e3df4e7cba3227c33162e0d7528bd5389.

### 1186 src/mvdm-host/softpc.new/base/system/cmosnt.c

base/system/cmosnt.c

Original CMOS/RTC state and operations retained outside exclusions.

Reviewed preimage SHA256 f0dec821ddd6100c75243c1064b2ccb19f4d220a112766b25521db99fd24f1e6. Current SHA256 f0dec821ddd6100c75243c1064b2ccb19f4d220a112766b25521db99fd24f1e6.

### 1187 src/mvdm-host/softpc.new/base/system/dummy_nt.c

base/system/dummy_nt.c

Original NT placeholder boundary retained; not evidence of a missing migrated provider.

Reviewed preimage SHA256 ee773fb807240be4573520fe85b51c83de3843e2661f6c186b75cf918339f4d1. Current SHA256 ee773fb807240be4573520fe85b51c83de3843e2661f6c186b75cf918339f4d1.

### 1188 src/mvdm-host/softpc.new/base/system/ica.c

base/system/ica.c

Original PIC arbitration, EOI and masks plus necessary reset cancellation and stdcall export wrapper; actual owners checked.

Reviewed preimage SHA256 0c45f564efd323256eb72261180f520726c732d3bb53762b87e8d479715ae3e7. Current SHA256 0c45f564efd323256eb72261180f520726c732d3bb53762b87e8d479715ae3e7.

### 1189 src/mvdm-host/softpc.new/base/system/idetect.c

base/system/idetect.c

Original idle detection/provider interface retained; no new migration gap.

Reviewed preimage SHA256 5872f751ac86b3fb830e3b98fccb45bfe1abf7dd43e1b1a90c58c57efe1ba91e. Current SHA256 5872f751ac86b3fb830e3b98fccb45bfe1abf7dd43e1b1a90c58c57efe1ba91e.

### 1190 src/mvdm-host/softpc.new/base/system/illegalp.c

base/system/illegalp.c

Original illegal-port handlers retained in selected profile.

Reviewed preimage SHA256 07bfd65c3a9d05f1f2129d77fb9eda07cdcac923b46c1a83f2d17662f3ddb1c5. Current SHA256 07bfd65c3a9d05f1f2129d77fb9eda07cdcac923b46c1a83f2d17662f3ddb1c5.

### 1191 src/mvdm-host/softpc.new/base/system/qevnt.c

base/system/qevnt.c

Original quick-event scheduling/calibration behavior retained, including zero-calibration semantics consumed by current binding.

Reviewed preimage SHA256 f921c4e12387d40c756430cb50765bfbb6574558b38e83c0cb9d4501dd67a00c. Current SHA256 f921c4e12387d40c756430cb50765bfbb6574558b38e83c0cb9d4501dd67a00c.

### 1192 src/mvdm-host/softpc.new/base/system/rom.c

base/system/rom.c

Original ROM initialization/loading/checksum logic retained; Win30 overlap repair belongs to already-audited SAS extent.

Reviewed preimage SHA256 cc902fe4795d011a98325f384b161057418b9967239d08e7708b5d51bf366325. Current SHA256 cc902fe4795d011a98325f384b161057418b9967239d08e7708b5d51bf366325.

### 1193 src/mvdm-host/softpc.new/base/system/timer.c

base/system/timer.c

Original PIT timing/IRQ behavior retained outside proved alternatives. No newly introduced scheduling state.

Reviewed preimage SHA256 8fefb7a79de957c570eb09c4208cb7212010b0353b957e4cf5ddfd42a02f9ae7. Current SHA256 8fefb7a79de957c570eb09c4208cb7212010b0353b957e4cf5ddfd42a02f9ae7.

### 1194 src/mvdm-host/softpc.new/base/system/timestrb.c

base/system/timestrb.c

Original timestamp helper/provider selection retained.

Reviewed preimage SHA256 2ada8b999af755b9dde4f2c722c26681d5e921a3322c468b9287d6cc5f5ebfa8. Current SHA256 2ada8b999af755b9dde4f2c722c26681d5e921a3322c468b9287d6cc5f5ebfa8.

### 1195 src/mvdm-host/softpc.new/base/system/unexp_nt.c

base/system/unexp_nt.c

Original unexpected-interrupt handler retained outside exclusions.

Reviewed preimage SHA256 dd59f0404f6d58b08505cf11c854e07812148bbe9325e4d2d25edeb27f061a44. Current SHA256 dd59f0404f6d58b08505cf11c854e07812148bbe9325e4d2d25edeb27f061a44.

### 1196 src/mvdm-host/softpc.new/base/video/cga.c

base/video/cga.c

Original CGA emulation with matching explicit direct read/write-selector declarations; actual providers return void.

Reviewed preimage SHA256 df06f4cfe7a8ccdc039c52924039151705588079d2b34505740ba3788dd12835. Current SHA256 df06f4cfe7a8ccdc039c52924039151705588079d2b34505740ba3788dd12835.

### 1197 src/mvdm-host/softpc.new/base/video/ega_dmmy.c

base/video/ega_dmmy.c

Original selected EGA dummy boundary retained.

Reviewed preimage SHA256 029ca4bcd1ac7b614830b667561f39c69e98b3d4ab62bffbda775b8d9ce05c82. Current SHA256 029ca4bcd1ac7b614830b667561f39c69e98b3d4ab62bffbda775b8d9ce05c82.

### 1198 src/mvdm-host/softpc.new/base/video/ega_mode.c

base/video/ega_mode.c

Original EGA mode/scanout calculations retained.

Reviewed preimage SHA256 f7ced3d634c83e550afcc0a4dfc1fbb2e3d38b0e9b7ed0578ba2d070baa480b3. Current SHA256 f7ced3d634c83e550afcc0a4dfc1fbb2e3d38b0e9b7ed0578ba2d070baa480b3.

### 1199 src/mvdm-host/softpc.new/base/video/ega_prts.c

base/video/ega_prts.c

Original EGA port handlers plus explicit void setMarkPointers(IUH) declaration matching selected macro/provider.

Reviewed preimage SHA256 ab322aad82d69e544bc516d036eba71ac2a0cf8be33026bf1197833deb3dd291. Current SHA256 ab322aad82d69e544bc516d036eba71ac2a0cf8be33026bf1197833deb3dd291.

### 1200 src/mvdm-host/softpc.new/base/video/ega_read.c

base/video/ega_read.c

Original read-mode selection plus exact IU32/IU32/void C_Evid read and direct-setter types; retain ABI corrections.

Reviewed preimage SHA256 89b611f0144768a4d11234fd2a66d9604896e0073b513f4620ac4a73b6702691. Current SHA256 89b611f0144768a4d11234fd2a66d9604896e0073b513f4620ac4a73b6702691.

### 1201 src/mvdm-host/softpc.new/base/video/ega_trcr.c

base/video/ega_trcr.c

Original trace/source structure retained; EGA_DUMP remains excluded.

Reviewed preimage SHA256 04698b5af0fe4fb4c9703730fbbe1be6bead8bc391ef4484ae56e4f2a836ad84. Current SHA256 04698b5af0fe4fb4c9703730fbbe1be6bead8bc391ef4484ae56e4f2a836ad84.

### 1202 src/mvdm-host/softpc.new/base/video/ega_vide.c

base/video/ega_vide.c

Original BIOS mode/font services, current VM CRTC height adaptation; load_font API remains original, no second source path.

Reviewed preimage SHA256 6b82190ebdaec66fbea807e0475d0841b14d0aada82a35bcc551cf08aec11cd9. Current SHA256 6b82190ebdaec66fbea807e0475d0841b14d0aada82a35bcc551cf08aec11cd9.

### 1203 src/mvdm-host/softpc.new/base/video/ega_writ.c

base/video/ega_writ.c

Original write-mode table/provider selection; IU16 word-fill and void setter declarations match actual CVID implementation.

Reviewed preimage SHA256 00cbc489b87b4402642fb62f11bdd233793cf9ed2eca141155b15d5a8af91273. Current SHA256 00cbc489b87b4402642fb62f11bdd233793cf9ed2eca141155b15d5a8af91273.

### 1204 src/mvdm-host/softpc.new/base/video/egawrtm0.c

base/video/egawrtm0.c

Original mode0 BIOS writers with minimal shared-plane CHAIN2 address corrections.

Reviewed preimage SHA256 1b3bae981cd3a6fe7d9f9041867f30298069459b8c03a62a6496ad07581e022c. Current SHA256 1b3bae981cd3a6fe7d9f9041867f30298069459b8c03a62a6496ad07581e022c.

### 1205 src/mvdm-host/softpc.new/base/video/egwrtm12.c

base/video/egwrtm12.c

Original mode1/2 BIOS writers with corresponding even/odd-word plane corrections.

Reviewed preimage SHA256 954a907993c44e75e1589a5fd6fc6497dc22325d758cfc8c2ced258b7af84cb3. Current SHA256 954a907993c44e75e1589a5fd6fc6497dc22325d758cfc8c2ced258b7af84cb3.

### 1206 src/mvdm-host/softpc.new/base/video/gfx_updt.c

base/video/gfx_updt.c

Original text/graphics dirty refresh, cursor and scroll units; keep coherent shared-plane arithmetic and actual CHAIN2 marker selection.

Reviewed preimage SHA256 7c3c92c0fcc01472f812c6fd12fdc09966e97a5e7131e7faad438cebbcca0c59. Current SHA256 7c3c92c0fcc01472f812c6fd12fdc09966e97a5e7131e7faad438cebbcca0c59.

### 1207 src/mvdm-host/softpc.new/base/video/gvi.c

base/video/gvi.c

Original display geometry state/calculation retained outside exclusions.

Reviewed preimage SHA256 91c5ed55effd73af69e191100ad1986f644037f9a60f258b158c83071d2b275f. Current SHA256 91c5ed55effd73af69e191100ad1986f644037f9a60f258b158c83071d2b275f.

### 1208 src/mvdm-host/softpc.new/base/video/v7_ports.c

base/video/v7_ports.c

Original V7 port and hardware-pointer logic with scanout-vs-aperture predicate correction; bounded historical negative control.

Reviewed preimage SHA256 b65977a40aa87e44ab0ae1fd01961e954c299ac0ee9312534d672b6a2395e8b1. Current SHA256 b65977a40aa87e44ab0ae1fd01961e954c299ac0ee9312534d672b6a2395e8b1.

### 1209 src/mvdm-host/softpc.new/base/video/v7_video.c

base/video/v7_video.c

Original V7 BIOS mode operations; retain preserve-bit mode validation and required mouse completion notification.

Reviewed preimage SHA256 0d629a3557d65eeebaa52042763955888b87142b263d43ab6232a217c932f910. Current SHA256 0d629a3557d65eeebaa52042763955888b87142b263d43ab6232a217c932f910.

### 1210 src/mvdm-host/softpc.new/base/video/vga_mode.c

base/video/vga_mode.c

Original VGA stride/wrap calculations with three scanout predicate corrections; no alternative mode table.

Reviewed preimage SHA256 0cb8a9a7bb56cbf747a7507b13234cb9f374dbeb3dac9b2cc2fbe38bd27e6bed. Current SHA256 0cb8a9a7bb56cbf747a7507b13234cb9f374dbeb3dac9b2cc2fbe38bd27e6bed.

### 1211 src/mvdm-host/softpc.new/base/video/vga_prts.c

base/video/vga_prts.c

Original VGA port/CRTC state; retained full control-byte hide-bit recognition and final cursor visibility condition.

Reviewed preimage SHA256 0b026809b28354e7db64c654f48870a0d63993c60745212d51002da3c22ce2f7. Current SHA256 0b026809b28354e7db64c654f48870a0d63993c60745212d51002da3c22ce2f7.

### 1212 src/mvdm-host/softpc.new/base/video/vga_vide.c

base/video/vga_vide.c

Original selected VGA BIOS services retained; no new interface gap.

Reviewed preimage SHA256 606ee993d36bc6b91fdd9d0c53c951f2fd80e4266e3b81a9300d77eea055a3cf. Current SHA256 606ee993d36bc6b91fdd9d0c53c951f2fd80e4266e3b81a9300d77eea055a3cf.

### 1213 src/mvdm-host/softpc.new/base/video/video.c

base/video/video.c

Original BIOS text dispatch/scroll with caller-BDA aperture selection, definite initialization and existing standalone SAS guard bindings.

Reviewed preimage SHA256 4c7c264471e6b71ce2177137f3019c6ca28ec848fee0c9570e528ce46a82cb1e. Current SHA256 4c7c264471e6b71ce2177137f3019c6ca28ec848fee0c9570e528ce46a82cb1e.

### 1214 src/mvdm-host/softpc.new/base/video/video_io.c

base/video/video_io.c

Original video BIOS I/O dispatch retained outside original platform exclusions.

Reviewed preimage SHA256 ddda572c727e8e1f4434f216b364ff17b926207bf24e604ab314483ab44d2a0b. Current SHA256 ddda572c727e8e1f4434f216b364ff17b926207bf24e604ab314483ab44d2a0b.

### 1215 src/mvdm-host/softpc.new/host/inc/cfpu_def.h

host/inc/cfpu_def.h

FPU host layouts and exception macros; retain evidenced little-endian and CRT boundary corrections.

Reviewed preimage SHA256 f336486eb1ce98b76b8bb4b812b8faa1bdee1386403ac3d5ba24dd3732ab1253. Current SHA256 f336486eb1ce98b76b8bb4b812b8faa1bdee1386403ac3d5ba24dd3732ab1253.

### 1216 src/mvdm-host/softpc.new/host/inc/error.h

host/inc/error.h

Original selected host error definitions retained.

Reviewed preimage SHA256 6197b28a36480d8a57f09e9b3406828239849426acb5bb1cf9f000d26abc1391. Current SHA256 6197b28a36480d8a57f09e9b3406828239849426acb5bb1cf9f000d26abc1391.

### 1217 src/mvdm-host/softpc.new/host/inc/host_bop.h

host/inc/host_bop.h

Original BOP declarations/constants retained with matching consumer shape.

Reviewed preimage SHA256 a54ad9b2556db13851990bc955e965143f55ea7078f98c4dfec04a6dc2e89cf1. Current SHA256 a54ad9b2556db13851990bc955e965143f55ea7078f98c4dfec04a6dc2e89cf1.

### 1218 src/mvdm-host/softpc.new/host/inc/host_cpu.h

host/inc/host_cpu.h

Original host CPU declarations, corrected byte overlay and omitted conflicting host_simulate macro; real ios/nt_cpu consumers checked.

Reviewed preimage SHA256 45250242a8bbe5ca1cebb6c9f4e5ba119278d30efce5990ea24d7880bf996cd0. Current SHA256 45250242a8bbe5ca1cebb6c9f4e5ba119278d30efce5990ea24d7880bf996cd0.

### 1219 src/mvdm-host/softpc.new/host/inc/host_def.h

host/inc/host_def.h

Host platform definitions with required CPU40 interface choice and no global CPU30 activation.

Reviewed preimage SHA256 380b1b67686a77aa864e97664aaa839c4806efb57fd27118611e43ce05c61990. Current SHA256 380b1b67686a77aa864e97664aaa839c4806efb57fd27118611e43ce05c61990.

### 1220 src/mvdm-host/softpc.new/host/inc/host_emm.h

host/inc/host_emm.h

Original expanded-memory host API declarations retained.

Reviewed preimage SHA256 5687b39c06b2b6b88987d1bb5e5dcc7b790b27a4d57781e281f9ab2eb757e6d0. Current SHA256 5687b39c06b2b6b88987d1bb5e5dcc7b790b27a4d57781e281f9ab2eb757e6d0.

### 1221 src/mvdm-host/softpc.new/host/inc/host_gen.h

host/inc/host_gen.h

Original general host declarations retained.

Reviewed preimage SHA256 9205e86dd8709b64a4ef3200e0008f83905c621b76e176293a5ceae003063759. Current SHA256 9205e86dd8709b64a4ef3200e0008f83905c621b76e176293a5ceae003063759.

### 1222 src/mvdm-host/softpc.new/host/inc/host_gfx.h

host/inc/host_gfx.h

Original graphics host declarations retained.

Reviewed preimage SHA256 a3343f1d4c4f53c0b579a3c6fff0a8ae7e8ab7f76f8e2721d9964fac36d9da66. Current SHA256 a3343f1d4c4f53c0b579a3c6fff0a8ae7e8ab7f76f8e2721d9964fac36d9da66.

### 1223 src/mvdm-host/softpc.new/host/inc/host_hfx.h

host/inc/host_hfx.h

Original conditional scaffolding with established excluded HFX bodies; no selected missing implementation inferred.

Reviewed preimage SHA256 09878e85086d16fc9deda851d4847e85b3b8d3b13cdb3557e023020ae427d622. Current SHA256 09878e85086d16fc9deda851d4847e85b3b8d3b13cdb3557e023020ae427d622.

### 1224 src/mvdm-host/softpc.new/host/inc/host_inc.h

host/inc/host_inc.h

Original selected CRT/Windows includes/type aliases retained; non-NT platform include excluded.

Reviewed preimage SHA256 ccae1665921d7313b6a5f830687fff94d977264f4075dbefc7150585e808f683. Current SHA256 ccae1665921d7313b6a5f830687fff94d977264f4075dbefc7150585e808f683.

### 1225 src/mvdm-host/softpc.new/host/inc/host_qev.h

host/inc/host_qev.h

Original header retained, not replaced with invented queue interface.

Reviewed preimage SHA256 75412a3456ce5b2f766b989355d2774b09ce5802b4773f9044d7b7b38beb731a. Current SHA256 75412a3456ce5b2f766b989355d2774b09ce5802b4773f9044d7b7b38beb731a.

### 1226 src/mvdm-host/softpc.new/host/inc/host_rrr.h

src/mvdm-host/softpc.new/host/inc/host_rrr.h

7ac56b4580a3adc67aefdb56cf26be89ae59ae5f94dac1c4c6dfb1d6818059a2

39b34e5f6dba7b6cabc79294ce5f5ba64406b4dd

Whole host error-code/menu declarations; only existing original exclusion. P57 selected original bytes retained. No new repair.

Reviewed preimage SHA256 7ac56b4580a3adc67aefdb56cf26be89ae59ae5f94dac1c4c6dfb1d6818059a2. Current SHA256 7ac56b4580a3adc67aefdb56cf26be89ae59ae5f94dac1c4c6dfb1d6818059a2.

### 1227 src/mvdm-host/softpc.new/host/inc/host_trc.h

src/mvdm-host/softpc.new/host/inc/host_trc.h

88e86923698a2cd60bf3aa598811082ac2f6d6e87acd05cfa68323c61380c762

a259b76e8ae9063a33427ada5ef64ee76b765d7f

Whole trace-mask constants consumed by host trace/serial/pipe diagnostics. XP text unchanged. No new repair.

Reviewed preimage SHA256 88e86923698a2cd60bf3aa598811082ac2f6d6e87acd05cfa68323c61380c762. Current SHA256 88e86923698a2cd60bf3aa598811082ac2f6d6e87acd05cfa68323c61380c762.

### 1228 src/mvdm-host/softpc.new/host/inc/hostsync.h

src/mvdm-host/softpc.new/host/inc/hostsync.h

39846709627573705459c3f0d3ba2d9c0aa5a406aedc4f2fd8c4d8335c73054e

aceb6bb3469080cce61864f01ab36bf2c48e4edd

Whole asynchronous host error/status constants; no alternate scheduler or completion owner added. XP unchanged. No new repair.

Reviewed preimage SHA256 39846709627573705459c3f0d3ba2d9c0aa5a406aedc4f2fd8c4d8335c73054e. Current SHA256 39846709627573705459c3f0d3ba2d9c0aa5a406aedc4f2fd8c4d8335c73054e.

### 1229 src/mvdm-host/softpc.new/host/inc/insignia.h

src/mvdm-host/softpc.new/host/inc/insignia.h

561acb2cc2010293a6b47231f4079e00e5ef95695a9a3070713681a769d7373d

7cb62fc4914d2399bb5f7f9adec7b1836cae3400

Whole selected integer/pointer/ANSI declaration ABI, same x86 CCPU/CVID compile profile; original unsupported configurations excluded. P57. No new repair.

Reviewed preimage SHA256 561acb2cc2010293a6b47231f4079e00e5ef95695a9a3070713681a769d7373d. Current SHA256 561acb2cc2010293a6b47231f4079e00e5ef95695a9a3070713681a769d7373d.

### 1230 src/mvdm-host/softpc.new/host/inc/nt_cga.h

src/mvdm-host/softpc.new/host/inc/nt_cga.h

ccc0b4da58f324ce62f90eca2cc5135cc213932eda4b04bc9c2d3997ada244ad

6361100da8f487530ca3de298e7d8f11fc30b738

Whole CGA dimensions/constants and painter declarations; corresponding nt_cga provider. P57. No new repair.

Reviewed preimage SHA256 ccc0b4da58f324ce62f90eca2cc5135cc213932eda4b04bc9c2d3997ada244ad. Current SHA256 ccc0b4da58f324ce62f90eca2cc5135cc213932eda4b04bc9c2d3997ada244ad.

### 1231 src/mvdm-host/softpc.new/host/inc/nt_cgalt.h

src/mvdm-host/softpc.new/host/inc/nt_cgalt.h

af4f0a1c5806c8f653cf31b57d20904f145c772e7dc5f7977c9b1ae56614b187

424d8c486fb71df0fd738a8f54260ab73e495576

Whole large-text CGA painter declarations matching selected painter family. XP unchanged. No new repair.

Reviewed preimage SHA256 af4f0a1c5806c8f653cf31b57d20904f145c772e7dc5f7977c9b1ae56614b187. Current SHA256 af4f0a1c5806c8f653cf31b57d20904f145c772e7dc5f7977c9b1ae56614b187.

### 1232 src/mvdm-host/softpc.new/host/inc/nt_com.h

src/mvdm-host/softpc.new/host/inc/nt_com.h

772b66e8a279eea916d1a91769b5017020e0d4c4d0b5eec4ca8371036d4a2cc1

ce92dc0b81bc33d5d65caed415a1c43025e9d360

Whole serial port handle/state/event declarations; nt_com owns handles and overlapped records. XP unchanged. No new repair.

Reviewed preimage SHA256 772b66e8a279eea916d1a91769b5017020e0d4c4d0b5eec4ca8371036d4a2cc1. Current SHA256 772b66e8a279eea916d1a91769b5017020e0d4c4d0b5eec4ca8371036d4a2cc1.

### 1233 src/mvdm-host/softpc.new/host/inc/nt_det.h

src/mvdm-host/softpc.new/host/inc/nt_det.h

06f2e58d129de66771e2256af934cec7c7440082298fe7e637497717e80ef463

56a02aece32df26bf3673431dbac219cd6ccf4ae

Whole instruction-detection declarations/records; nt_det provider retained. XP unchanged. No new repair.

Reviewed preimage SHA256 06f2e58d129de66771e2256af934cec7c7440082298fe7e637497717e80ef463. Current SHA256 06f2e58d129de66771e2256af934cec7c7440082298fe7e637497717e80ef463.

### 1234 src/mvdm-host/softpc.new/host/inc/nt_ega.h

src/mvdm-host/softpc.new/host/inc/nt_ega.h

5681131039a17c68b93adcd73e61e4092166581ab3846c7772d6b63254c36cdb

9ba65da85d2cab45e783f0c4a622ea8d48271143

Whole EGA painter declarations matching nt_ega. XP unchanged. No new repair.

Reviewed preimage SHA256 5681131039a17c68b93adcd73e61e4092166581ab3846c7772d6b63254c36cdb. Current SHA256 5681131039a17c68b93adcd73e61e4092166581ab3846c7772d6b63254c36cdb.

### 1235 src/mvdm-host/softpc.new/host/inc/nt_egalt.h

src/mvdm-host/softpc.new/host/inc/nt_egalt.h

8c21868a5bf708c885193be91e2a12528df63e0f2ce09825ded09d98453bc57b

a49b149a82b6429f2a71c1c4edfbcfa204e7171b

Whole scaled EGA painter declarations and widths, paired provider. XP unchanged. No new repair.

Reviewed preimage SHA256 8c21868a5bf708c885193be91e2a12528df63e0f2ce09825ded09d98453bc57b. Current SHA256 8c21868a5bf708c885193be91e2a12528df63e0f2ce09825ded09d98453bc57b.

### 1236 src/mvdm-host/softpc.new/host/inc/nt_eoi.h

src/mvdm-host/softpc.new/host/inc/nt_eoi.h

8478e4e8b02db7842034e38e4e1456ee9347588526d6082036c60570b9d69791

0da2d9ece2e7b349bd89ef9817560aa19fee5b20

Whole PIC/EOI declarations and constants; nt_eoi retains ULONG mask contract. P57. No new repair.

Reviewed preimage SHA256 8478e4e8b02db7842034e38e4e1456ee9347588526d6082036c60570b9d69791. Current SHA256 8478e4e8b02db7842034e38e4e1456ee9347588526d6082036c60570b9d69791.

### 1237 src/mvdm-host/softpc.new/host/inc/nt_event.h

src/mvdm-host/softpc.new/host/inc/nt_event.h

5e500af4eef9c345686c777dc5fff30580501981f9df978b15de844dc8714de4

dac4142a34be4042b21e1747b820bdaee86109fe

Whole event/input and mouse declarations matching nt_event; original excluded debug/profile bodies only. P57. No new repair.

Reviewed preimage SHA256 5e500af4eef9c345686c777dc5fff30580501981f9df978b15de844dc8714de4. Current SHA256 5e500af4eef9c345686c777dc5fff30580501981f9df978b15de844dc8714de4.

### 1238 src/mvdm-host/softpc.new/host/inc/nt_extra.h

src/mvdm-host/softpc.new/host/inc/nt_extra.h

8660e7b1ae9b31dd4f85b717a7e40194fdbf159a4c5533a03653488940796daf

daa17897ae4144dad4662a750b42618868bd6af8

Whole original CRT/platform alias surface, selected modern Windows-compatible _stricmp/_mkdir etc.; no new provider. No new repair.

Reviewed preimage SHA256 8660e7b1ae9b31dd4f85b717a7e40194fdbf159a4c5533a03653488940796daf. Current SHA256 8660e7b1ae9b31dd4f85b717a7e40194fdbf159a4c5533a03653488940796daf.

### 1239 src/mvdm-host/softpc.new/host/inc/nt_fdisk.h

src/mvdm-host/softpc.new/host/inc/nt_fdisk.h

c9c492c55852e570516593661ba7c862f20440b86f35b99b99b4d8c3f1c5fa37

31012744fa4c272cc24a5e0182f1d87173949293

Whole fixed-disk host declarations paired with nt_fdisk. XP unchanged. No new repair.

Reviewed preimage SHA256 c9c492c55852e570516593661ba7c862f20440b86f35b99b99b4d8c3f1c5fa37. Current SHA256 c9c492c55852e570516593661ba7c862f20440b86f35b99b99b4d8c3f1c5fa37.

### 1240 src/mvdm-host/softpc.new/host/inc/nt_fulsc.h

src/mvdm-host/softpc.new/host/inc/nt_fulsc.h

fbdfde8747f52a871ea932ff502293a156a8834f05e024e09f222cd06bedcb58

3f6557d2985e6d8b2dd211044624e8a1bf43737b

Whole video-state offsets/structures/constants and selected fullscreen interfaces; software frontend adaptations are in source, not duplicated header layouts. P57. No new repair.

Reviewed preimage SHA256 fbdfde8747f52a871ea932ff502293a156a8834f05e024e09f222cd06bedcb58. Current SHA256 fbdfde8747f52a871ea932ff502293a156a8834f05e024e09f222cd06bedcb58.

### 1241 src/mvdm-host/softpc.new/host/inc/nt_graph.h

src/mvdm-host/softpc.new/host/inc/nt_graph.h

c6a3506bbdb8d5ca073cfa55c6f8d6e970853e82efbb1594d938a23cb9dea14f

92198e1fe89fba937cef0b5eada3ba5eb50604ef

Whole SCREEN_DESCRIPTION/PAINTFUNCS/INITFUNCS and graphics interfaces matching nt_graph; existing original exclusions only. P58. No new repair.

Reviewed preimage SHA256 c6a3506bbdb8d5ca073cfa55c6f8d6e970853e82efbb1594d938a23cb9dea14f. Current SHA256 c6a3506bbdb8d5ca073cfa55c6f8d6e970853e82efbb1594d938a23cb9dea14f.

### 1242 src/mvdm-host/softpc.new/host/inc/nt_inthk.h

src/mvdm-host/softpc.new/host/inc/nt_inthk.h

ebf69d1090d5be6f4a82f2435978823b2b66f2d24cc0ac5afb4afdef00b11699

aa6600453002b29bc6e072251e131d7380e86db0

Whole interrupt-hook registration/function-pointer interface; corresponding original nt_inthk callback dispatch. XP unchanged. No new repair.

Reviewed preimage SHA256 ebf69d1090d5be6f4a82f2435978823b2b66f2d24cc0ac5afb4afdef00b11699. Current SHA256 ebf69d1090d5be6f4a82f2435978823b2b66f2d24cc0ac5afb4afdef00b11699.

### 1243 src/mvdm-host/softpc.new/host/inc/nt_mem.h

src/mvdm-host/softpc.new/host/inc/nt_mem.h

9d6a89e9e140ceb8a62d7dad93388bdd3540911c24838d795ad6c66294b71540

9a9ac014f770a2f806a285662434f8e0c9510418

Whole Intel memory and VdmAllocate/Commit/DeCommit declarations; guest address ULONG remains distinct from native returned pointer. XP unchanged. No new repair.

Reviewed preimage SHA256 9d6a89e9e140ceb8a62d7dad93388bdd3540911c24838d795ad6c66294b71540. Current SHA256 9d6a89e9e140ceb8a62d7dad93388bdd3540911c24838d795ad6c66294b71540.

### 1244 src/mvdm-host/softpc.new/host/inc/nt_mouse.h

src/mvdm-host/softpc.new/host/inc/nt_mouse.h

12424b51bffd9bf47973e39afb7a83994f0597042bd64138fd4f5e42323ef772

406fb5b8f219b573d723d88382854ecb7ff9e841

Whole mouse host declaration surface matching nt_mouse/nt_event and existing bridge. XP unchanged. No new repair.

Reviewed preimage SHA256 12424b51bffd9bf47973e39afb7a83994f0597042bd64138fd4f5e42323ef772. Current SHA256 12424b51bffd9bf47973e39afb7a83994f0597042bd64138fd4f5e42323ef772.

### 1245 src/mvdm-host/softpc.new/host/inc/nt_pif.h

src/mvdm-host/softpc.new/host/inc/nt_pif.h

f7a662664f2a0044eba6e14188e7cda1fef87d46fa3e15d5e033fd4b902544c5

3887a74f2547a365b5764bff51488f75bdd0a725

Whole PIF_DATA/defaults/load interfaces, selected original layout preserved. P58. No new repair.

Reviewed preimage SHA256 f7a662664f2a0044eba6e14188e7cda1fef87d46fa3e15d5e033fd4b902544c5. Current SHA256 f7a662664f2a0044eba6e14188e7cda1fef87d46fa3e15d5e033fd4b902544c5.

### 1246 src/mvdm-host/softpc.new/host/inc/nt_reset.h

src/mvdm-host/softpc.new/host/inc/nt_reset.h

bfe86d7de0327f95471de8da6e3048dcffa0e868b1a712ea213111764243d52b

fff8b9beb338eca326a6969f3106c88bf9cd38e2

Whole reset/session termination declarations, original excluded branch only. P58. No new repair.

Reviewed preimage SHA256 bfe86d7de0327f95471de8da6e3048dcffa0e868b1a712ea213111764243d52b. Current SHA256 bfe86d7de0327f95471de8da6e3048dcffa0e868b1a712ea213111764243d52b.

### 1247 src/mvdm-host/softpc.new/host/inc/nt_sb.h

src/mvdm-host/softpc.new/host/inc/nt_sb.h

26a63ce8697be087328796afd16e55b7a66f6bb862e8d93a14daefe880214156

8da47b0b061cce84d6ad8fb23c5710e673ad716d

Whole Sound Blaster host contract and constants, matching current device provider; no header downgrade. XP unchanged. No new repair.

Reviewed preimage SHA256 26a63ce8697be087328796afd16e55b7a66f6bb862e8d93a14daefe880214156. Current SHA256 26a63ce8697be087328796afd16e55b7a66f6bb862e8d93a14daefe880214156.

### 1248 src/mvdm-host/softpc.new/host/inc/nt_thred.h

src/mvdm-host/softpc.new/host/inc/nt_thred.h

74b6f2c378d5a3535c138c28653d7c3c8fb66a94d9d228452f9e5621b63e722a

1c4b4a5f88efd8418d92d2df3bf1bcda396ffda2

Whole THREAD_DATA and ThreadInfo declarations, original handle fields preserved; added retained native reference belongs to existing B owner, not altered XP struct. No new repair.

Reviewed preimage SHA256 74b6f2c378d5a3535c138c28653d7c3c8fb66a94d9d228452f9e5621b63e722a. Current SHA256 74b6f2c378d5a3535c138c28653d7c3c8fb66a94d9d228452f9e5621b63e722a.

### 1249 src/mvdm-host/softpc.new/host/inc/nt_timer.h

src/mvdm-host/softpc.new/host/inc/nt_timer.h

250e9c4b30679bcecae490395097b9649b006f33e3babe1b0e8beade0d9bb8aa

3858d81b01c37c11ae8d7f22b025fac563cdd0d8

Whole timer host declarations/constants, original selected contract. XP unchanged. No new repair.

Reviewed preimage SHA256 250e9c4b30679bcecae490395097b9649b006f33e3babe1b0e8beade0d9bb8aa. Current SHA256 250e9c4b30679bcecae490395097b9649b006f33e3babe1b0e8beade0d9bb8aa.

### 1250 src/mvdm-host/softpc.new/host/inc/nt_uis.h

src/mvdm-host/softpc.new/host/inc/nt_uis.h

2e766aed26843dd76c1eb34cb752cfeaca73f55ac1314f6f6a5b8c5d1389ca2a

c61c431dae92b74db3d1a110e3de2378f682f256

Whole user-interface system declarations and constants; no new cross-process handle ownership implied. XP unchanged. No new repair.

Reviewed preimage SHA256 2e766aed26843dd76c1eb34cb752cfeaca73f55ac1314f6f6a5b8c5d1389ca2a. Current SHA256 2e766aed26843dd76c1eb34cb752cfeaca73f55ac1314f6f6a5b8c5d1389ca2a.

### 1251 src/mvdm-host/softpc.new/host/inc/nt_vddp.h

src/mvdm-host/softpc.new/host/inc/nt_vddp.h

c3aabe93271b3cc9846eba60d4ada3e366efc8759afa8d147e3a212f93fa4669

6f6792473932b0683598c0a188b33eb9bd9c005d

Whole VDD process/memory/I/O hook records and dispatch declarations, original selected widths and callbacks. XP unchanged. No new repair.

Reviewed preimage SHA256 c3aabe93271b3cc9846eba60d4ada3e366efc8759afa8d147e3a212f93fa4669. Current SHA256 c3aabe93271b3cc9846eba60d4ada3e366efc8759afa8d147e3a212f93fa4669.

### 1252 src/mvdm-host/softpc.new/host/inc/ntcheese.h

src/mvdm-host/softpc.new/host/inc/ntcheese.h

80575edceb22f7daf924bb605d2dfb7d3a081352018677986679f8b7f1d9df84

9729c4fbd8451c848309f1120a3261a01933c48e

Whole original UI resource/command constants. Retained declarations are not claimed as an active alternate frontend. XP unchanged. No new repair.

Reviewed preimage SHA256 80575edceb22f7daf924bb605d2dfb7d3a081352018677986679f8b7f1d9df84. Current SHA256 80575edceb22f7daf924bb605d2dfb7d3a081352018677986679f8b7f1d9df84.

### 1253 src/mvdm-host/softpc.new/host/inc/sim32.h

src/mvdm-host/softpc.new/host/inc/sim32.h

57ddb339e68750d4143db45ada1066399094e77c9eb566309b7dfc8ff50f7243

41edf81a40eeaf76726c4e732439575515b76dca

Whole IMEMBLOCK/REG/VDMREG and Sim32/SAS interface; original V86 versus protected-mode mapping shape retained, P58. No new repair.

Reviewed preimage SHA256 57ddb339e68750d4143db45ada1066399094e77c9eb566309b7dfc8ff50f7243. Current SHA256 57ddb339e68750d4143db45ada1066399094e77c9eb566309b7dfc8ff50f7243.

### 1254 src/mvdm-host/softpc.new/host/src/config.c

src/mvdm-host/softpc.new/host/src/config.c

c33540019a54b4a0e43824e78c8afeb2a157ae4242beff8f266dbef872e41478

bdbea36390eae9f33be151a518c1dcebd7046cb3

Whole configuration/PIF and memory sizing lifecycle; sole selected binding to package registry overlay, original algorithms remain. P58. No new repair.

Reviewed preimage SHA256 c33540019a54b4a0e43824e78c8afeb2a157ae4242beff8f266dbef872e41478. Current SHA256 c33540019a54b4a0e43824e78c8afeb2a157ae4242beff8f266dbef872e41478.

### 1255 src/mvdm-host/softpc.new/host/src/copy_fnc.c

src/mvdm-host/softpc.new/host/src/copy_fnc.c

02bb1a82b4382c8a11a7e1a6d73e514b297acb0fecde38d76f5ed24f75b45529

a7e4382df393cfb1dc607074646bcf4a49ec5cb9

Whole directional copy/fill family; retained byte-count correction for RtlFillMemoryUlong prevents short fill. P58 concrete negative control. No new repair.

Reviewed preimage SHA256 02bb1a82b4382c8a11a7e1a6d73e514b297acb0fecde38d76f5ed24f75b45529. Current SHA256 02bb1a82b4382c8a11a7e1a6d73e514b297acb0fecde38d76f5ed24f75b45529.

### 1256 src/mvdm-host/softpc.new/host/src/cpucstbs.c

src/mvdm-host/softpc.new/host/src/cpucstbs.c

f94d07ff8d40aa9210f8690bee665d16fa337dfba28e7d7fa28f047c2230bbcc

b70c14339937f86b89e1a31ccc24ec019178ee48

Whole original conditional CPU stubs; A3CPU path remains excluded. No admitted alternate CPU interface. P58. No new repair.

Reviewed preimage SHA256 f94d07ff8d40aa9210f8690bee665d16fa337dfba28e7d7fa28f047c2230bbcc. Current SHA256 f94d07ff8d40aa9210f8690bee665d16fa337dfba28e7d7fa28f047c2230bbcc.

### 1257 src/mvdm-host/softpc.new/host/src/fprt.c

src/mvdm-host/softpc.new/host/src/fprt.c

de9044cd1d27f040b806ab52b9944144603a51e8bce929a2bdd4f7b6a41775ad

b0a4472bbf6a9069e7b6728745d2b9ff5fb5d357

Whole selected stdio/debug-output wrappers and original error branches; not a floating-point formatter. P58. No new repair.

Reviewed preimage SHA256 de9044cd1d27f040b806ab52b9944144603a51e8bce929a2bdd4f7b6a41775ad. Current SHA256 de9044cd1d27f040b806ab52b9944144603a51e8bce929a2bdd4f7b6a41775ad.

### 1258 src/mvdm-host/softpc.new/host/src/nt_bop.c

src/mvdm-host/softpc.new/host/src/nt_bop.c

b1b78c3132b901d8d7931f051e5700b33641d9bc9fd3b2b5449e30bc5e1ddd42

032f570d1358f43bd5be1c041a73a244a29227c6

Whole WOW/redirector/COMMAND/ISV BOP dispatch, loader refs and guest mappings. Existing WINAPI W32Init shape, page-domain and mode binding retained; original fetch restored in P58. No new repair.

Reviewed preimage SHA256 b1b78c3132b901d8d7931f051e5700b33641d9bc9fd3b2b5449e30bc5e1ddd42. Current SHA256 b1b78c3132b901d8d7931f051e5700b33641d9bc9fd3b2b5449e30bc5e1ddd42.

### 1259 src/mvdm-host/softpc.new/host/src/nt_cga.c

src/mvdm-host/softpc.new/host/src/nt_cga.c

be797a69061946572382946749c034b24382f801a46f53a35decdf4b658bc9e7

760859e5773c729db81ef64a2ffffed5dfd8f34f

Whole selected CGA painters; existing CCPU CHAIN2 cell/row stride conversion retained for actual plane backing. P59. No new repair.

Reviewed preimage SHA256 be797a69061946572382946749c034b24382f801a46f53a35decdf4b658bc9e7. Current SHA256 be797a69061946572382946749c034b24382f801a46f53a35decdf4b658bc9e7.

### 1260 src/mvdm-host/softpc.new/host/src/nt_com.c

src/mvdm-host/softpc.new/host/src/nt_com.c

a750937cbe533fa2d54c87f49b960cb0b1d2ba7703ef4e5449bdab79894c1241

353f7cf871869544bb8f448c33db76c21efa5806

Whole serial open/configuration/read/write/event/error handling and overlapped lifecycle; selected original XP source outside exclusions. P61. No new repair.

Reviewed preimage SHA256 a750937cbe533fa2d54c87f49b960cb0b1d2ba7703ef4e5449bdab79894c1241. Current SHA256 a750937cbe533fa2d54c87f49b960cb0b1d2ba7703ef4e5449bdab79894c1241.

### 1261 src/mvdm-host/softpc.new/host/src/nt_cpu.c

src/mvdm-host/softpc.new/host/src/nt_cpu.c

fedf6c3180ca4272fe1a76d9d49b8ce8ee5a087db134f89ef8474be991de58f1

7720c9ee623972a66580e1916df4fb118928d7fc

Whole CPU host simulation/debug-view publication; two symbolic GDP addresses replace stale hardcoded offsets. P62. No new repair.

Reviewed preimage SHA256 fedf6c3180ca4272fe1a76d9d49b8ce8ee5a087db134f89ef8474be991de58f1. Current SHA256 fedf6c3180ca4272fe1a76d9d49b8ce8ee5a087db134f89ef8474be991de58f1.

### 1262 src/mvdm-host/softpc.new/host/src/nt_det.c

src/mvdm-host/softpc.new/host/src/nt_det.c

94f1345493ba6c378d9dd9b992007a28e27940d8d74e0260f94365a3ad814300

9a3ef328d9f17361467a607c5f7831c9b19b1934

Whole selected instruction detection/provider bodies; original unsupported branches excluded, no active adaptation. P62. No new repair.

Reviewed preimage SHA256 94f1345493ba6c378d9dd9b992007a28e27940d8d74e0260f94365a3ad814300. Current SHA256 94f1345493ba6c378d9dd9b992007a28e27940d8d74e0260f94365a3ad814300.

### 1263 src/mvdm-host/softpc.new/host/src/nt_ega.c

src/mvdm-host/softpc.new/host/src/nt_ega.c

0eec85cafca2f2d569fd784dd6407def01dc19451e9a122c2e65fe70420a6677

a140c8869f3716b46213ed622ed442f577960d8a

Whole selected EGA painters, original private frame/palette layout retained outside exclusions. P62. No new repair.

Reviewed preimage SHA256 0eec85cafca2f2d569fd784dd6407def01dc19451e9a122c2e65fe70420a6677. Current SHA256 0eec85cafca2f2d569fd784dd6407def01dc19451e9a122c2e65fe70420a6677.

### 1264 src/mvdm-host/softpc.new/host/src/nt_emm.c

src/mvdm-host/softpc.new/host/src/nt_emm.c

5a91b26ffdc6ed8aa271f615781ee6c267bcb0547eac0e46584bfdb55cab2e8a

0c127c8e074f40e6f1c2842f4078df9354a705a7

Whole EMS host allocation/mapping/copy/move/reallocation lifecycle; bounded alias-aware copy preserves noncontiguous SAS mappings and failure cleanup. P62. No new repair.

Reviewed preimage SHA256 5a91b26ffdc6ed8aa271f615781ee6c267bcb0547eac0e46584bfdb55cab2e8a. Current SHA256 5a91b26ffdc6ed8aa271f615781ee6c267bcb0547eac0e46584bfdb55cab2e8a.

### 1265 src/mvdm-host/softpc.new/host/src/nt_eoi.c

src/mvdm-host/softpc.new/host/src/nt_eoi.c

afb27b6c0e46c577fa67bc7006aa94ce9306f01cf5c428ec777d1e458ef53cf8

9f4e9dae836b054e3b43a179923cc0da20fb2ab1

Whole EOI/delayed IRQ paths; original direct ica_eoi ABI retained, approved mask-to-PIC correction handles master/slave/mixed masks. P62/P1. No new repair.

Reviewed preimage SHA256 afb27b6c0e46c577fa67bc7006aa94ce9306f01cf5c428ec777d1e458ef53cf8. Current SHA256 afb27b6c0e46c577fa67bc7006aa94ce9306f01cf5c428ec777d1e458ef53cf8.

### 1266 src/mvdm-host/softpc.new/host/src/nt_error.c

src/mvdm-host/softpc.new/host/src/nt_error.c

650235ffb81936ee56f8eb05967ee81b3e9b98515b79e9a7184f4176372f5c8b

03401b1a7138401fc55f790dba59510b1fe3369f

Whole modal error text/buttons/thread entry and DOS/WOW dispatch. Existing exact private hard-error boundary and ordinary DOS provider preserved. P63. No new repair.

Reviewed preimage SHA256 650235ffb81936ee56f8eb05967ee81b3e9b98515b79e9a7184f4176372f5c8b. Current SHA256 650235ffb81936ee56f8eb05967ee81b3e9b98515b79e9a7184f4176372f5c8b.

### 1267 src/mvdm-host/softpc.new/host/src/nt_event.c

src/mvdm-host/softpc.new/host/src/nt_event.c

b1d54768579bee4f93f55b2dd9756e2a9460be5ac0e133a0fce5e288a758b0b2

5a6edc2531892467b556b26027128a4b45b7bb2f

Whole native input loop, keyboard normalization/replay, mouse transfer and shutdown. Existing B resume-owned handle/join and authoritative input receipt ownership retained. P64. No new repair.

Reviewed preimage SHA256 b1d54768579bee4f93f55b2dd9756e2a9460be5ac0e133a0fce5e288a758b0b2. Current SHA256 b1d54768579bee4f93f55b2dd9756e2a9460be5ac0e133a0fce5e288a758b0b2.

### 1268 src/mvdm-host/softpc.new/host/src/nt_fdisk.c

src/mvdm-host/softpc.new/host/src/nt_fdisk.c

a092114a51d0477014e2f06ff78807368033e5d9b126b10aa36306c640809173

c97ca957724745fc3ea3fc177fdf41326e2ab94f

Whole fixed-disk host open/read/write/geometry/error behavior, original selected code outside exclusions. P65. No new repair.

Reviewed preimage SHA256 a092114a51d0477014e2f06ff78807368033e5d9b126b10aa36306c640809173. Current SHA256 a092114a51d0477014e2f06ff78807368033e5d9b126b10aa36306c640809173.

### 1269 src/mvdm-host/softpc.new/host/src/nt_fulsc.c

src/mvdm-host/softpc.new/host/src/nt_fulsc.c

14229cdeecaa4e1271cce7a358bafadebed2cc699507d7de9ec78fb723fa105b

f5841ae4619b212e1fa95cdb6f6f410ce40973b6

Whole console/software fullscreen transitions, native event startup, video/font geometry and text snapshot. Existing software route and retained-thread ownership boundaries, P64. No new repair.

Reviewed preimage SHA256 14229cdeecaa4e1271cce7a358bafadebed2cc699507d7de9ec78fb723fa105b. Current SHA256 14229cdeecaa4e1271cce7a358bafadebed2cc699507d7de9ec78fb723fa105b.

### 1270 src/mvdm-host/softpc.new/host/src/nt_graph.c

src/mvdm-host/softpc.new/host/src/nt_graph.c

1e55acd5714c011a6965c7959a345ade140e595cc95fc206210af52a9db5294d

c23e8c4069f3fce478dfa6cf0b77f9fc1061a6a9

Whole copied text/graphics publication, original repaint and palette/geometry functions. Existing single copied-frame provider and correct DAC/packed scanout bindings retained. P66. No new repair.

Reviewed preimage SHA256 1e55acd5714c011a6965c7959a345ade140e595cc95fc206210af52a9db5294d. Current SHA256 1e55acd5714c011a6965c7959a345ade140e595cc95fc206210af52a9db5294d.

### 1271 src/mvdm-host/softpc.new/host/src/nt_hosts.c

src/mvdm-host/softpc.new/host/src/nt_hosts.c

a2e93fef4f7da681df4d157c63304143cd5807059a3117332821ce1fa010b8b4

0d2e925b16808f014e2fcb40fb4b66b5909a241f

Whole host Console setup/restore/stream paths; single native QuickEdit disable remains necessary to prevent input interception. P67. No new repair.

Reviewed preimage SHA256 a2e93fef4f7da681df4d157c63304143cd5807059a3117332821ce1fa010b8b4. Current SHA256 a2e93fef4f7da681df4d157c63304143cd5807059a3117332821ce1fa010b8b4.

### 1272 src/mvdm-host/softpc.new/host/src/nt_input.c

src/mvdm-host/softpc.new/host/src/nt_input.c

c5735c1353ce37e26a2d1e51102e6ac3c88fcbc57e61e230d4270fa6042d78b6

3b89d83d340abf0a0604343de75732a35bf091db

Whole original selected host input glue; excluded branch only. P67. No new repair.

Reviewed preimage SHA256 c5735c1353ce37e26a2d1e51102e6ac3c88fcbc57e61e230d4270fa6042d78b6. Current SHA256 c5735c1353ce37e26a2d1e51102e6ac3c88fcbc57e61e230d4270fa6042d78b6.

### 1273 src/mvdm-host/softpc.new/host/src/nt_inthk.c

src/mvdm-host/softpc.new/host/src/nt_inthk.c

feb85b006de02f9c81c9bd2c8f6ec448ae084dbd9c4df9b27b9f5bf38a5ed61a

a6e723212bc12cc2d5a2009a42c2db37cb59b571

Whole hardware/software/exception hook registration and delegation; original callbacks retain FALSE refusal to CCPU guest owner. P67. No new repair.

Reviewed preimage SHA256 feb85b006de02f9c81c9bd2c8f6ec448ae084dbd9c4df9b27b9f5bf38a5ed61a. Current SHA256 feb85b006de02f9c81c9bd2c8f6ec448ae084dbd9c4df9b27b9f5bf38a5ed61a.

### 1274 src/mvdm-host/softpc.new/host/src/nt_keycd.c

src/mvdm-host/softpc.new/host/src/nt_keycd.c

f375048dc526524ee11cc89bc3b22c36455dc307760817ecba2676894b990bff

c5746f9577c06e75b4f7bdf6f332801509bd6b90

Whole key mapping tables/conversion, original tables preserved; two strict >= array bounds reject one-past-end scan codes. P67. No new repair.

Reviewed preimage SHA256 f375048dc526524ee11cc89bc3b22c36455dc307760817ecba2676894b990bff. Current SHA256 f375048dc526524ee11cc89bc3b22c36455dc307760817ecba2676894b990bff.

### 1275 src/mvdm-host/softpc.new/host/src/nt_lpt.c

src/mvdm-host/softpc.new/host/src/nt_lpt.c

f3babfad7e3883c8e4ceb75dccc5b1ede1f820a6b4657dc23980e412f21b8569

13bba695fd6318acc1bc45c46dd601824c36c5c0

Whole printer host lifecycle, I/O buffering/control/error paths; selected original XP behavior outside exclusions. P67. No new repair.

Reviewed preimage SHA256 f3babfad7e3883c8e4ceb75dccc5b1ede1f820a6b4657dc23980e412f21b8569. Current SHA256 f3babfad7e3883c8e4ceb75dccc5b1ede1f820a6b4657dc23980e412f21b8569.

### 1276 src/mvdm-host/softpc.new/host/src/nt_mem.c

`src/mvdm-host/softpc.new/host/src/nt_mem.c`

False

3/9

Selected Intel allocation/commit/free remains original; B physical mapping initialization must precede void VdmSetPhysRecStructs, and FreeIntelMemory removes old allocation aliases before resize. Current physical_mapping.c:91/116 providers and config resize chain agree. Reuse S23 memory/mouse complete-file evidence. No additional confirmed S25 repair.

Reviewed preimage SHA256 9e7d5ac0599b2e60b4d1d0a13f2d4d60244be569233d03121991452ff5633089. Current SHA256 9e7d5ac0599b2e60b4d1d0a13f2d4d60244be569233d03121991452ff5633089.

### 1277 src/mvdm-host/softpc.new/host/src/nt_mouse.c

`src/mvdm-host/softpc.new/host/src/nt_mouse.c`

False

7/61

Original INT33 geometry owns route transform. B supplies relative samples; C applies reset/F4 guest position, bounded deltas and enter/leave, then publishes WOW cursor. Existing absolute Console path remains fallback only. Seven boundaries retain actual provider/geometry/lifecycle; no extra queue. Reuse S23 memory/mouse and cursor evidence. No additional confirmed S25 repair.

Reviewed preimage SHA256 fcc52639cfdba97916d9e3d32e29a6536856b8d859f889f197a76fbef563339a. Current SHA256 fcc52639cfdba97916d9e3d32e29a6536856b8d859f889f197a76fbef563339a.

### 1278 src/mvdm-host/softpc.new/host/src/nt_msscs.c

`src/mvdm-host/softpc.new/host/src/nt_msscs.c`

False

5/83

Package NTIO loader and VDD registry overlay preserve original load/query/close. AddSystemFiles empty entry avoids original unconditional host C:/IO.SYS/MSDOS.SYS writes; missing optional key distinguished from other open errors. This explicit boundary does not certify all snapshot errors; current registry provider belongs to separately repaired P24 scope. No additional confirmed S25 repair.

Reviewed preimage SHA256 bbf5176bd3fb637a8a3689e14e57df5519b4d1591c4e4c017698845122b42119. Current SHA256 bbf5176bd3fb637a8a3689e14e57df5519b4d1591c4e4c017698845122b42119.

### 1279 src/mvdm-host/softpc.new/host/src/nt_munge.c

`src/mvdm-host/softpc.new/host/src/nt_munge.c`

True

0/0

Three EGA planar-to-color mungers (normal/big/huge) are raw XP bytes; nt_ega paint consumer retains byte-plane input/native DIB output. No changed ABI or missing migration. No additional confirmed S25 repair.

Reviewed preimage SHA256 69fdeee61a9090f7aad0697aa39d482b2b9377d439e3715428b417f1c3066363. Current SHA256 69fdeee61a9090f7aad0697aa39d482b2b9377d439e3715428b417f1c3066363.

### 1280 src/mvdm-host/softpc.new/host/src/nt_nls.c

`src/mvdm-host/softpc.new/host/src/nt_nls.c`

False

0/0

Original selected host_nls_get_msg message formatting and resource lookup; nonselected branches only differ. No current-source adaptation. No additional confirmed S25 repair.

Reviewed preimage SHA256 7a157c4cbea1eebdf55385f80130a458fbcb51a911baf670a02336ce918d3278. Current SHA256 7a157c4cbea1eebdf55385f80130a458fbcb51a911baf670a02336ce918d3278.

### 1281 src/mvdm-host/softpc.new/host/src/nt_ntfun.c

`src/mvdm-host/softpc.new/host/src/nt_ntfun.c`

False

0/0

Original selected NT CPU/system helper bodies; original unsupported profile branches only excluded. No NT4 interface debt established; S23 full-file restoration hash unchanged. No additional confirmed S25 repair.

Reviewed preimage SHA256 bab8a6dbc462aaed422866ec1a80a282ffc9d77de66322420b3cb32c7f96aca2. Current SHA256 bab8a6dbc462aaed422866ec1a80a282ffc9d77de66322420b3cb32c7f96aca2.

### 1282 src/mvdm-host/softpc.new/host/src/nt_pif.c

`src/mvdm-host/softpc.new/host/src/nt_pif.c`

False

5/17

Original parser/default PIF discovery and one-shot path consumption retained. Package root zero guard, OEM→ACP boundary, root fallback and two duplicate-WNT replacement frees are necessary, actual PIF/OEM fixtures documented at S23 P70. No repeated-read semantics restored. No additional confirmed S25 repair.

Reviewed preimage SHA256 2e0ee78b85472051f5075931caffa295ab9a708547dc4d275fdf8307806a8546. Current SHA256 2e0ee78b85472051f5075931caffa295ab9a708547dc4d275fdf8307806a8546.

### 1283 src/mvdm-host/softpc.new/host/src/nt_reset.c

`src/mvdm-host/softpc.new/host/src/nt_reset.c`

False

2/4

Original cleanup body restored, no redundant HostApplicationActive state. One declaration/call authorizes worker cleanup before original device teardown; B worker-exit implementation owns protocol. Reuse S23 P71 normal/console retirement evidence. No additional confirmed S25 repair.

Reviewed preimage SHA256 1d7e67513b2f92b0d96ca38d696feab07b55ebd53768452ab6976ace7bf73a52. Current SHA256 1d7e67513b2f92b0d96ca38d696feab07b55ebd53768452ab6976ace7bf73a52.

### 1284 src/mvdm-host/softpc.new/host/src/nt_rez.c

`src/mvdm-host/softpc.new/host/src/nt_rez.c`

False

1/4

ROMS_REZ_ID loads embedded original ROM resource through B firmware; file-only original lookup cannot read RCDATA and would require new deployment. Signed nonpositive size rejected before unsigned provider conversion. Other file paths original. No additional confirmed S25 repair.

Reviewed preimage SHA256 f8c0bb29502cee780b3e22973c8dc3ede2f4b879fa1db6755421414854f2d8c9. Current SHA256 f8c0bb29502cee780b3e22973c8dc3ede2f4b879fa1db6755421414854f2d8c9.

### 1285 src/mvdm-host/softpc.new/host/src/nt_rflop.c

`src/mvdm-host/softpc.new/host/src/nt_rflop.c`

False

3/6

Original FDC worker body remains void cdecl(parameter), unlike native DWORD WINAPI thread entry. Two launches use existing typed B/A trampoline with host-context entry/finally cleanup. S23 P72 verifies ABI; not a new physical-floppy test. No additional confirmed S25 repair.

Reviewed preimage SHA256 84aa75a0d8ca397532e74553b92e3d7a3c3d26bb29f80ed62100980096c11af6. Current SHA256 84aa75a0d8ca397532e74553b92e3d7a3c3d26bb29f80ed62100980096c11af6.

### 1286 src/mvdm-host/softpc.new/host/src/nt_sas.c

`src/mvdm-host/softpc.new/host/src/nt_sas.c`

False

0/0

Original selected SAS host body, no non-error difference. CPU40 ownership remains in CCPU SAS; original alternative branches excluded. No additional confirmed S25 repair.

Reviewed preimage SHA256 a4a8712913c89c8a9cc34674d90c989447ea0ec0afa875b34cd23cfb76fb6c17. Current SHA256 a4a8712913c89c8a9cc34674d90c989447ea0ec0afa875b34cd23cfb76fb6c17.

### 1287 src/mvdm-host/softpc.new/host/src/nt_sb.c

`src/mvdm-host/softpc.new/host/src/nt_sb.c`

True

0/0

Raw XP device attach/init/close, WinMM loading and port dispatch remain; VsbByteOut calls current DSP/MIDI/mixer providers. No source replacement needed; actual original lifecycle must not be inferred from retired DSP thread names. No additional confirmed S25 repair.

Reviewed preimage SHA256 0d534bed6dcf94441d10f5913036e2ec76b756f11a74820bf97c3a9c7ee2878f. Current SHA256 0d534bed6dcf94441d10f5913036e2ec76b756f11a74820bf97c3a9c7ee2878f.

### 1288 src/mvdm-host/softpc.new/host/src/nt_sbdsp.c

`src/mvdm-host/softpc.new/host/src/nt_sbdsp.c`

False

37/529

Reuse S23 P73 complete current 37-point review: one active executor-owned B PCM path; physical DMA SAS with decrement/wrap; partial submission and epoch; quick-event IRQ completion, reset/pause cancellation, EOI ownership, MIDI command/data distinction. Original unused WaveOut functions retained but command sites use StartDspTransfer. Current B sb_pcm service calls DspServiceTransfer; no second active backend. S23 real DSP/CCPU and final audio evidence match source. No additional confirmed S25 repair.

Reviewed preimage SHA256 3547c7183b153b19e27ccc9f53145c06c2389b289c4eb76cbd7bde4dbe464b96. Current SHA256 3547c7183b153b19e27ccc9f53145c06c2389b289c4eb76cbd7bde4dbe464b96.

### 1289 src/mvdm-host/softpc.new/host/src/nt_sbfm.c

`src/mvdm-host/softpc.new/host/src/nt_sbfm.c`

False

3/6

Native VdmAdlibEmulation may return STATUS_NOT_IMPLEMENTED; FMActive must reflect NT_SUCCESS rather than unconditional true. Keep three minimal corrections, original timer/close intact. S23 actual-object provider failures/timer checks reusable. No additional confirmed S25 repair.

Reviewed preimage SHA256 995bc2f2567dc9d3b37695f8d204a36b8d581aed32694ace02eeb136de9f727c. Current SHA256 995bc2f2567dc9d3b37695f8d204a36b8d581aed32694ace02eeb136de9f727c.

### 1290 src/mvdm-host/softpc.new/host/src/nt_sbmid.c

`src/mvdm-host/softpc.new/host/src/nt_sbmid.c`

False

1/4

Completed MIDI record advances LastCommand then aligns/wraps before sender comparison, preventing final complete message retention. Existing ring ownership retained, no new queue; S23 actual assembler negative control and ring tests. No additional confirmed S25 repair.

Reviewed preimage SHA256 123e99a2e3f12ebe60c3a0e4231787ddb3a8f21276cc50ef8272be72242c8e90. Current SHA256 123e99a2e3f12ebe60c3a0e4231787ddb3a8f21276cc50ef8272be72242c8e90.

### 1291 src/mvdm-host/softpc.new/host/src/nt_sbmxr.c

`src/mvdm-host/softpc.new/host/src/nt_sbmxr.c`

False

4/14

Master/voice setters notify the active PCM provider; getter uses existing byte-level volume policy with unsigned arithmetic. Original HWaveOut alone is not active output. S23 all65536 pair equivalence and notification evidence; no new policy. No additional confirmed S25 repair.

Reviewed preimage SHA256 c844534205d06bfb7bee3c0ae2f981b0aaa784dd56fa3cdf9c1d772dcf464cda. Current SHA256 c844534205d06bfb7bee3c0ae2f981b0aaa784dd56fa3cdf9c1d772dcf464cda.

### 1292 src/mvdm-host/softpc.new/host/src/nt_sec.c

`src/mvdm-host/softpc.new/host/src/nt_sec.c`

False

0/0

Original selected security helper and standard handle access bodies unchanged; only original exclusion layout differs. No additional ABI change. No additional confirmed S25 repair.

Reviewed preimage SHA256 ef778a218ac5b6d79da8ff2817c947662f92e406b7cb6ebc028b2adb2546219e. Current SHA256 ef778a218ac5b6d79da8ff2817c947662f92e406b7cb6ebc028b2adb2546219e.

### 1293 src/mvdm-host/softpc.new/host/src/nt_sound.c

`src/mvdm-host/softpc.new/host/src/nt_sound.c`

False

0/0

Original selected speaker/beep implementation retained; native event/bell path, not a second DSP PCM backend. No non-error difference. No additional confirmed S25 repair.

Reviewed preimage SHA256 595f5ee3bbc1863adcd18fb5bf5e4c460f97035c0978bbdedeb0977e7a537f13. Current SHA256 595f5ee3bbc1863adcd18fb5bf5e4c460f97035c0978bbdedeb0977e7a537f13.

### 1294 src/mvdm-host/softpc.new/host/src/nt_thred.c

`src/mvdm-host/softpc.new/host/src/nt_thred.c`

False

0/0

Original host_CreateThread/host_ExitThread retained in selected profile; thread host context is external binding already audited. Original branch exclusions only; no new per-file lifecycle state. No additional confirmed S25 repair.

Reviewed preimage SHA256 39a987a8a7562fdd0f6896197e0696ec106876c0a950c7fe655b895ba8879477. Current SHA256 39a987a8a7562fdd0f6896197e0696ec106876c0a950c7fe655b895ba8879477.

### 1295 src/mvdm-host/softpc.new/host/src/nt_timer.c

`src/mvdm-host/softpc.new/host/src/nt_timer.c`

False

0/0

Original NT timer scheduling/lifecycle remains selected; fourteen original branches excluded. S23 P77 layout-only proof and final object identity reusable. No additional confirmed S25 repair.

Reviewed preimage SHA256 6f36507f85ee462fd940bd3e735c32e4d4d4323dacb707c4f2730ea41887a23c. Current SHA256 6f36507f85ee462fd940bd3e735c32e4d4d4323dacb707c4f2730ea41887a23c.

### 1296 src/mvdm-host/softpc.new/host/src/nt_umb.c

`src/mvdm-host/softpc.new/host/src/nt_umb.c`

False

0/0

Original reservation/commit/decommit/list merge remains; current sas.h ROM-end correction supplies correct boundary. No code diff here. S23 allocation/ROM evidence remains relevant, no duplicate UMB allocator. No additional confirmed S25 repair.

Reviewed preimage SHA256 d2f52e791fdf1588614825045c17fa684a5f0733a3a15007533765be3f1f177f. Current SHA256 d2f52e791fdf1588614825045c17fa684a5f0733a3a15007533765be3f1f177f.

### 1297 src/mvdm-host/softpc.new/host/src/nt_unix.c

`src/mvdm-host/softpc.new/host/src/nt_unix.c`

False

1/2

Only redundant original _sys_errlist extern omitted because UCRT macro expands it to invalid function-returning-array declaration; exact product compile C2090/control from S23 P77. Original host_strerror and long host_time provider retained. No additional confirmed S25 repair.

Reviewed preimage SHA256 8a5456d98810a9fe78ef96a61162795fd6a254872cc8f1bc3bc6b3d1d8745233. Current SHA256 8a5456d98810a9fe78ef96a61162795fd6a254872cc8f1bc3bc6b3d1d8745233.

### 1298 src/mvdm-host/softpc.new/host/src/nt_vdd.c

`src/mvdm-host/softpc.new/host/src/nt_vdd.c`

False

0/0

Original hook registration/removal and undefined-port handling retained. Existing VDD API providers/lifecycle, only original excluded profile bodies differ; no new API conversion. No additional confirmed S25 repair.

Reviewed preimage SHA256 73d422299014231d4cb81464027406e79de1ad241c4f8d77f11c0dcd1d15a4df. Current SHA256 73d422299014231d4cb81464027406e79de1ad241c4f8d77f11c0dcd1d15a4df.

### 1299 src/mvdm-host/softpc.new/host/src/nt_vdm.c

`src/mvdm-host/softpc.new/host/src/nt_vdm.c`

True

0/0

Raw XP VdmParametersInfo/get-error and timer parameter interface retained; guest parameter switch uses existing CPU/BIOS providers, no copied NT4 schema. No additional confirmed S25 repair.

Reviewed preimage SHA256 37ace0be6fd4d84f16abe3ea8fd7582410ad0755202d78c97717e63ea005937d. Current SHA256 37ace0be6fd4d84f16abe3ea8fd7582410ad0755202d78c97717e63ea005937d.

### 1300 src/mvdm-host/softpc.new/host/src/nt_vga.c

`src/mvdm-host/softpc.new/host/src/nt_vga.c`

False

2/11

Two checks retain valid 640x480 and clip split/wrap rectangles against destination and source plane. nt_graph/gfx_updt actual callers can supply zero/overflow rectangles; actual-painter guard tests prove boundary, original copy/mutex/dirty path intact. No additional confirmed S25 repair.

Reviewed preimage SHA256 04e3acf69db051898b17ce60ea016a86c4d9ee7a40cbae34b15f915728a5d92c. Current SHA256 04e3acf69db051898b17ce60ea016a86c4d9ee7a40cbae34b15f915728a5d92c.

### 1301 src/mvdm-host/softpc.new/host/src/nt_wcom.c

`src/mvdm-host/softpc.new/host/src/nt_wcom.c`

False

0/0

Selected WOW serial operations remain original; nt_com/COM consumers and original branch exclusions; no new lifecycle/interface difference. No additional confirmed S25 repair.

Reviewed preimage SHA256 3dddba718a850d180bd117a5d219de7b95fe13ad3461891f337f04d580728967. Current SHA256 3dddba718a850d180bd117a5d219de7b95fe13ad3461891f337f04d580728967.

### 1302 src/mvdm-host/softpc.new/host/src/nt_yoda.c

`src/mvdm-host/softpc.new/host/src/nt_yoda.c`

False

0/0

Original selected debug stub unchanged; optional debugger body excluded. Empty selected original is not presumed missing functionality. No additional confirmed S25 repair.

Reviewed preimage SHA256 0de7c91f7ffb7bb7fd9cbd2505cd5ea181cb1e8712cada2c632fa3d9873d2d49. Current SHA256 0de7c91f7ffb7bb7fd9cbd2505cd5ea181cb1e8712cada2c632fa3d9873d2d49.

### 1303 src/mvdm-host/softpc.new/host/src/sim32.c

`src/mvdm-host/softpc.new/host/src/sim32.c`

False

13/38

Selected CPU40 descriptor/paging headers/types; checked WINAPI VdmMapFlat; optional pre-video overwrite slot; allocation failure terminates through armed session cleanup. VdmFlushCache original body restored; current dpmiselr.c:264 supplies8 bytes. Reuse actual CCPU BIOS125/high-linear/NESticle evidence, not a missing whole flush claim. No additional confirmed S25 repair.

Reviewed preimage SHA256 97bab26362cc814ed310d7198f33cfe6ed65dd7dd1dc4358818a4b2e6e6f4304. Current SHA256 97bab26362cc814ed310d7198f33cfe6ed65dd7dd1dc4358818a4b2e6e6f4304.

### 1304 src/mvdm-host/softpc.new/host/src/stubs.c

`src/mvdm-host/softpc.new/host/src/stubs.c`

False

3/6

vdm.h supplies actual PVDM_TIB ABI; host_sigio_event forwards active PCM work on CPU executor. B wake→CPU event→normal/HLT consumer→DspServiceTransfer; no background device lock inversion. Other original stubs retained, not deleted as unused. No additional confirmed S25 repair.

Reviewed preimage SHA256 7796351b7b390d6d9e88df46ce5c741c64e7d4d06bf115a13479e14f4b395834. Current SHA256 7796351b7b390d6d9e88df46ce5c741c64e7d4d06bf115a13479e14f4b395834.

### 1305 src/mvdm-host/softpc.new/obj.vdm/ntvdm.c

`src/mvdm-host/softpc.new/obj.vdm/ntvdm.c`

False

4/8

Original CpuEnvInit algorithm bound to B shadow registry, original startup exposed as prepare to F-owned lifecycle, NTAPI DbgBreakPoint, packed TEB->Vdm overwrite omitted because field holds live VDM_TIB. Current standalone_worker:241 calls prepare. Registry payload conversion is P24 provider repair, not extra change in this unchanged consumer. No additional confirmed S25 repair.

Reviewed preimage SHA256 98b9eb3cd72c95484e21b94fe7c3805e98fc66585849a0a6deb5b845256dd85c. Current SHA256 98b9eb3cd72c95484e21b94fe7c3805e98fc66585849a0a6deb5b845256dd85c.

### 1306 src/mvdm-host/suballoc/suballcp.h

`src/mvdm-host/suballoc/suballcp.h`

False

0/0

Original suballocator private structures/callback declarations retained; unsupported profile declarations only excluded. Public allocation granularity is separate inc/suballoc.h contract. No additional confirmed S25 repair.

Reviewed preimage SHA256 859caf6ee4049cc41f25da53dffeaa48ef467614c0e847ddd087eb8dd91da309. Current SHA256 859caf6ee4049cc41f25da53dffeaa48ef467614c0e847ddd087eb8dd91da309.

### 1307 src/mvdm-host/suballoc/suballoc.c

`src/mvdm-host/suballoc/suballoc.c`

False

0/0

Original reserve/commit/free/reallocate chunk algorithms retained, calls supplied allocation callbacks. S23 complete-file identity and XMS provider proof; no second allocation engine. No additional confirmed S25 repair.

Reviewed preimage SHA256 648de01a2206f6683249220b5f6e866616e87fa2be5d17d12b1437522b7127cd. Current SHA256 648de01a2206f6683249220b5f6e866616e87fa2be5d17d12b1437522b7127cd.

### 1308 src/mvdm-host/vdd/mscdex/vdd/mscdex.h

`src/mvdm-host/vdd/mscdex/vdd/mscdex.h`

True

0/0

Raw XP MSCDEX request/command and guest structure definitions retained; vcdex request parser consumes them without new host-width layout. No additional confirmed S25 repair.

Reviewed preimage SHA256 939ca30b09c5e6a378486058cb49d665fb758c9f207588583372ec1c7699ec40. Current SHA256 939ca30b09c5e6a378486058cb49d665fb758c9f207588583372ec1c7699ec40.

### 1309 src/mvdm-host/vdd/mscdex/vdd/vcdex.c

`src/mvdm-host/vdd/mscdex/vdd/vcdex.c`

False

1/2

Only WINAPI on VDDInitialize matches x86 DLL loader three-argument callee cleanup. S23 P80 symbol/disassembly proves ret0Ch vs original ret. Original registration/dispatch/CD IOCTL and user block/terminate hooks retained. No additional confirmed S25 repair.

Reviewed preimage SHA256 4517c915b541d28b2f380f074cd9bfb9181a3556ae5284120df0fa57ce4d57bc. Current SHA256 4517c915b541d28b2f380f074cd9bfb9181a3556ae5284120df0fa57ce4d57bc.

### 1310 src/mvdm-host/vdd/mscdex/vdd/vcdex.def

`src/mvdm-host/vdd/mscdex/vdd/vcdex.def`

True

0/0

Raw XP exports VDDInitialize/RegisterInit/Dispatch; worker units uses VDDInitialize@12 entry and def file. No ordinal/name migration. No additional confirmed S25 repair.

Reviewed preimage SHA256 a1094c38b04a7e5976952fb0a38fec0d03c57b5290cd9977e9caa78b0a81f699. Current SHA256 a1094c38b04a7e5976952fb0a38fec0d03c57b5290cd9977e9caa78b0a81f699.

### 1311 src/mvdm-host/vdd/mscdex/vdd/vcdex.h

`src/mvdm-host/vdd/mscdex/vdd/vcdex.h`

False

0/0

Original CD helper/types retain selected layout, original nonselected branch only excluded; implementation signatures agree. No additional confirmed S25 repair.

Reviewed preimage SHA256 5dbb6d6a13eaa0a6aee699c482bd043ae3981ad1c76367beb0e122a6e1feea40. Current SHA256 5dbb6d6a13eaa0a6aee699c482bd043ae3981ad1c76367beb0e122a6e1feea40.

### 1312 src/mvdm-host/vdd/mscdex/vdd/vcdex.rc

`src/mvdm-host/vdd/mscdex/vdd/vcdex.rc`

True

0/0

Raw XP VCDEX DLL version resource includes ntverp/common.ver; actual worker_resource input. No behavior ABI. No additional confirmed S25 repair.

Reviewed preimage SHA256 1a7839e3e23c512e9fa56c5619dae8c96154a28eaec7228ccffb1c7b59c6070a. Current SHA256 1a7839e3e23c512e9fa56c5619dae8c96154a28eaec7228ccffb1c7b59c6070a.

### 1313 src/mvdm-host/vdd/vjoy/vjoy.c

`src/mvdm-host/vdd/vjoy/vjoy.c`

True

0/0

Raw XP DllEntryPoint already BOOL WINAPI and JoystickPollThread DWORD WINAPI, so unlike VCDEX no calling-convention correction needed. Original joystick port/native multimedia polling remains; no physical joystick acceptance claimed. No additional confirmed S25 repair.

Reviewed preimage SHA256 43d5d2153f1cc639bd9c1ca4a8a17ae8bb97b5fb6e45b00f6b9ca514de594809. Current SHA256 43d5d2153f1cc639bd9c1ca4a8a17ae8bb97b5fb6e45b00f6b9ca514de594809.

### 1314 src/mvdm-host/vdd/vjoy/vjoy.def

`src/mvdm-host/vdd/vjoy/vjoy.def`

True

0/0

Raw XP DllEntryPoint export retains original name; no new product main binding. No additional confirmed S25 repair.

Reviewed preimage SHA256 92b38d8f1f05404dd475af0e497df673fd1626bafab520dce1240929a1970ed9. Current SHA256 92b38d8f1f05404dd475af0e497df673fd1626bafab520dce1240929a1970ed9.

### 1315 src/mvdm-host/vdd/vjoy/vjoy.h

`src/mvdm-host/vdd/vjoy/vjoy.h`

True

0/0

Raw XP joystick port/init/poll prototypes match implementation, poll thread retains DWORD WINAPI. No additional confirmed S25 repair.

Reviewed preimage SHA256 69501254ffa56986773a772a4610a8cc6b8041639a1489a256c839aedbb4cff7. Current SHA256 69501254ffa56986773a772a4610a8cc6b8041639a1489a256c839aedbb4cff7.

### 1316 src/mvdm-host/vdd/vjoy/vjoy.rc

`src/mvdm-host/vdd/vjoy/vjoy.rc`

True

0/0

Raw XP VJOY version resource retains original DLL metadata/common.ver binding. No additional confirmed S25 repair.

Reviewed preimage SHA256 f71f1bbdcde1182e8d248eae8723eff7e7567878de994c51c31e0393f36f806e. Current SHA256 f71f1bbdcde1182e8d248eae8723eff7e7567878de994c51c31e0393f36f806e.

### 1317 src/mvdm-host/vdmredir/dlstruct.h

`src/mvdm-host/vdmredir/dlstruct.h`

True

0/0

Raw XP DLC guest descriptor structures retained; vrdlc command/buffer adapters consume original field layout. No additional confirmed S25 repair.

Reviewed preimage SHA256 290c532de962e95ac0f6aac308942459bf79395acbf05ee844ed1cf9993a63cf. Current SHA256 290c532de962e95ac0f6aac308942459bf79395acbf05ee844ed1cf9993a63cf.

### 1318 src/mvdm-host/vdmredir/vdmredir.rc

`src/mvdm-host/vdmredir/vdmredir.rc`

True

0/0

Raw XP redirector resource version/strings retained; no changed guest transport ABI. No additional confirmed S25 repair.

Reviewed preimage SHA256 1f8809530293c24277274d4f8cb0e66bb66b7cd1594cbf0a11393c50e8e491e9. Current SHA256 1f8809530293c24277274d4f8cb0e66bb66b7cd1594cbf0a11393c50e8e491e9.

### 1319 src/mvdm-host/vdmredir/vrdebug.h

`src/mvdm-host/vdmredir/vrdebug.h`

False

0/0

Original selected debug macros/prototypes retained; PROD excludes diagnostic implementation, not product DLC dispatch. No additional confirmed S25 repair.

Reviewed preimage SHA256 d4e662e354ed750613d40692d1204d12bdad14576e23243bcfb3dc0ff814a582. Current SHA256 d4e662e354ed750613d40692d1204d12bdad14576e23243bcfb3dc0ff814a582.

### 1320 src/mvdm-host/vdmredir/vrdisp.c

`src/mvdm-host/vdmredir/vrdisp.c`

False

0/0

Original dispatch table and service selection retained; no non-error adaptation. Redirector build uses original sources.inc/profile10. No additional confirmed S25 repair.

Reviewed preimage SHA256 9d015890c97b2cb6e2ff1112ed4adb4d707eb414f889726f3bf1d03b22edd919. Current SHA256 9d015890c97b2cb6e2ff1112ed4adb4d707eb414f889726f3bf1d03b22edd919.

### 1321 src/mvdm-host/vdmredir/vrdlc.h

`src/mvdm-host/vdmredir/vrdlc.h`

False

0/0

Original DLC command, pool, event and completion declarations retain ABI consumed by vrdlc5c/buf/pst. Original debug alternative excluded. No additional confirmed S25 repair.

Reviewed preimage SHA256 4be97d0ff70196fa52552743969539bb1d38b3204fe907c92479faa7b87a7414. Current SHA256 4be97d0ff70196fa52552743969539bb1d38b3204fe907c92479faa7b87a7414.

### 1322 src/mvdm-host/vdmredir/vrdlc5c.c

`src/mvdm-host/vdmredir/vrdlc5c.c`

False

0/0

Original DOS→native command mapping, validation, worker setup/call and adapter lifecycle retained; S23 complete-file hash unchanged, five original exclusions only. No new transport worker/state machine. No additional confirmed S25 repair.

Reviewed preimage SHA256 8738e40fac2510aac7c6d00ee902e14ace5ff9ae2e4f9ff08aeb9b070a0d288d. Current SHA256 8738e40fac2510aac7c6d00ee902e14ace5ff9ae2e4f9ff08aeb9b070a0d288d.

### 1323 src/mvdm-host/vdmredir/vrdlcbuf.c

`src/mvdm-host/vdmredir/vrdlcbuf.c`

False

0/0

Original buffer pools/allocation/free/frame copying retained with existing guest addresses and native descriptor ownership; S23 selected code byte proof unchanged. No additional confirmed S25 repair.

Reviewed preimage SHA256 45cba2a73c816987ff061d0320232b1c5e936e6fcb89d0e9337fe13c5f4fd8c4. Current SHA256 45cba2a73c816987ff061d0320232b1c5e936e6fcb89d0e9337fe13c5f4fd8c4.

### 1324 src/mvdm-host/vdmredir/vrdlcdbg.h

`src/mvdm-host/vdmredir/vrdlcdbg.h`

False

0/0

Original DLC diagnostics declarations retained; production build explicitly excludes vrdebug.c/vrdlcdbg.c, but unused declarations are not deleted. No additional confirmed S25 repair.

Reviewed preimage SHA256 6b477e257587f558e4018d4689094f4a8e9a086a5bd0eb5e7d4ebb7cc4d51b15. Current SHA256 6b477e257587f558e4018d4689094f4a8e9a086a5bd0eb5e7d4ebb7cc4d51b15.

### 1325 src/mvdm-host/vdmredir/vrdlcpst.c

`src/mvdm-host/vdmredir/vrdlcpst.c`

False

0/0

Original completion/event handling, receive resource release and IRQ acknowledge/cancel path retained; cross-thread event queue remains actual event-handler handoff, not newly added same-thread decoupling. No additional confirmed S25 repair.

Reviewed preimage SHA256 1df5a907bfde5261afd832581c15e65c53ba3913cc54f9e449cb1f261f1bf609. Current SHA256 1df5a907bfde5261afd832581c15e65c53ba3913cc54f9e449cb1f261f1bf609.

### 1326 src/mvdm-host/vdmredir/vrdll.c

vdmredir/vrdll.c

Original redirector DLL initialization/termination selected units retained; no new migration gap.

Reviewed preimage SHA256 aec4ebb98037986b8ccf48e524404709d213b392011e4f6f7e9832b2259de7ea. Current SHA256 aec4ebb98037986b8ccf48e524404709d213b392011e4f6f7e9832b2259de7ea.

### 1327 src/mvdm-host/vdmredir/vrica.h

vdmredir/vrica.h

Retain explicit void/stdcall declaration matching real worker export and caller stack cleanup.

Reviewed preimage SHA256 60bd0afff609a12a71b7b3d185f308bc13df4496fc436f183957285112461369. Current SHA256 60bd0afff609a12a71b7b3d185f308bc13df4496fc436f183957285112461369.

### 1328 src/mvdm-host/vdmredir/vrinit.c

vdmredir/vrinit.c

Original redirector initialization, interrupt and completion admission; uses actual public ICA ABI.

Reviewed preimage SHA256 89064968c4b9340199a0692f2577cc6e23e4f09d1a83004e1bc24b4fb55ca756. Current SHA256 89064968c4b9340199a0692f2577cc6e23e4f09d1a83004e1bc24b4fb55ca756.

### 1329 src/mvdm-host/vdmredir/vrmisc.c

vdmredir/vrmisc.c

Original selected redirector support services retained.

Reviewed preimage SHA256 397bb419f758245e3df921c65b12a006615df5079ed0d4d6a4e013b7670687dc. Current SHA256 397bb419f758245e3df921c65b12a006615df5079ed0d4d6a4e013b7670687dc.

### 1330 src/mvdm-host/vdmredir/vrmslot.c

vdmredir/vrmslot.c

Original mailslot operations and resource cleanup retained outside original exclusions; no new migration mismatch.

Reviewed preimage SHA256 7651247defb84b9e46e46854ced3be4f5f3ba48a2f04cc61e88726b5a01c9c97. Current SHA256 7651247defb84b9e46e46854ced3be4f5f3ba48a2f04cc61e88726b5a01c9c97.

### 1331 src/mvdm-host/vdmredir/vrnetapi.c

vdmredir/vrnetapi.c

Original NetAPI methods with bounded guest output and encoded capacity corrections; retain sequential aliased-field handling.

Reviewed preimage SHA256 01f8b6e352b9314b555894983bb887c906166510495e030ee785a8156ef05800. Current SHA256 01f8b6e352b9314b555894983bb887c906166510495e030ee785a8156ef05800.

### 1332 src/mvdm-host/vdmredir/vrnetb.c

vdmredir/vrnetb.c

Original selected NetBIOS services retained.

Reviewed preimage SHA256 82da6b5c003eac8c68273ec7ea7b210e45ccb95f481ac2c64b8a063df12dd53c. Current SHA256 82da6b5c003eac8c68273ec7ea7b210e45ccb95f481ac2c64b8a063df12dd53c.

### 1333 src/mvdm-host/vdmredir/vrnmpipe.c

vdmredir/vrnmpipe.c

Original pipe operations/scheduler with necessary wait-result and async buffer-owner corrections; one request identity.

Reviewed preimage SHA256 23183dc7c99f46d7fb5a0dcb77d41671ae4e713930b12aee1d36920ecda9ce9b. Current SHA256 23183dc7c99f46d7fb5a0dcb77d41671ae4e713930b12aee1d36920ecda9ce9b.

### 1334 src/mvdm-host/vdmredir/vrputil.c

vdmredir/vrputil.c

Original redirector utility routines retained.

Reviewed preimage SHA256 3ebd44eff66148e7ff96377b9f2094285609dc518a40f417057fbbb2e7ef461c. Current SHA256 3ebd44eff66148e7ff96377b9f2094285609dc518a40f417057fbbb2e7ef461c.

### 1335 src/mvdm-host/vdmredir/vrputil.h

vdmredir/vrputil.h

Original utility declarations retained with same shapes.

Reviewed preimage SHA256 ce53ae4ba2e3bce85f8e7709e9bb8156201f41ab9ee05767d6a87f1874b0c598. Current SHA256 ce53ae4ba2e3bce85f8e7709e9bb8156201f41ab9ee05767d6a87f1874b0c598.

### 1336 src/mvdm-host/vdmredir/vrremote.c

vdmredir/vrremote.c

Original remote API packing plus real Unicode→ACP computer-name boundary and failure cleanup.

Reviewed preimage SHA256 b41a6fce8f0f2701034e9994540453fe1d9978a9edc3317aa4fe5440bce7a23c. Current SHA256 b41a6fce8f0f2701034e9994540453fe1d9978a9edc3317aa4fe5440bce7a23c.

### 1337 src/mvdm-host/wow32/fastwow.h

wow32/fastwow.h

Original supported architecture declarations retained; native FASTWOW branches remain excluded.

Reviewed preimage SHA256 98d9985d3a956db547149e6db91875741781c400f3982f7aad060f282a625d79. Current SHA256 98d9985d3a956db547149e6db91875741781c400f3982f7aad060f282a625d79.

### 1338 src/mvdm-host/wow32/genwowit.c

wow32/genwowit.c

Original WOW interrupt-table generation code retained; no alternative XP table invented.

Reviewed preimage SHA256 b38ac1262078da45110b6ee5e4c243f464cb9e3182f74a91e566c8ad9da5fe96. Current SHA256 b38ac1262078da45110b6ee5e4c243f464cb9e3182f74a91e566c8ad9da5fe96.

### 1339 src/mvdm-host/wow32/intthunk.c

wow32/intthunk.c

Original interrupt thunk code retained with matching declarations.

Reviewed preimage SHA256 7cb1a569ee902c332a044903efff22e4d9597a5c32755ed58c474392cb4389fd. Current SHA256 7cb1a569ee902c332a044903efff22e4d9597a5c32755ed58c474392cb4389fd.

### 1340 src/mvdm-host/wow32/intthunk.h

wow32/intthunk.h

Original interrupt-thunk ABI retained.

Reviewed preimage SHA256 252df14e7c077f658e33371d49f378c04d4ada264c9c27316dddb5dd6d2aad63. Current SHA256 252df14e7c077f658e33371d49f378c04d4ada264c9c27316dddb5dd6d2aad63.

### 1341 src/mvdm-host/wow32/isvwow.h

wow32/isvwow.h

Original ISV WOW declarations retained; no new runtime feature inferred from header inclusion.

Reviewed preimage SHA256 f15af27b3bb14f229506e079de18ba7d4e8fb8c61a57e40ffd614f976be5fd6c. Current SHA256 f15af27b3bb14f229506e079de18ba7d4e8fb8c61a57e40ffd614f976be5fd6c.

### 1342 src/mvdm-host/wow32/isz.h

wow32/isz.h

Original index/string declarations retained.

Reviewed preimage SHA256 4863e475bd75a71d163e49a90e47ea7d2bf3b11456692613b8a997c32bcc4f94. Current SHA256 4863e475bd75a71d163e49a90e47ea7d2bf3b11456692613b8a997c32bcc4f94.

### 1343 src/mvdm-host/wow32/mapembed.c

wow32/mapembed.c

Original embedded mapping routines retained outside one established excluded branch.

Reviewed preimage SHA256 a0ed9aa886a00351f56bff56d53724785c46ceae8a4d30a499f5925a57c6b2fa. Current SHA256 a0ed9aa886a00351f56bff56d53724785c46ceae8a4d30a499f5925a57c6b2fa.

### 1344 src/mvdm-host/wow32/mapembed.h

wow32/mapembed.h

Original mapping interface retained.

Reviewed preimage SHA256 c25fe58512cd255ccf272ce6c769cca6ad63f1f6beebbd8e3839942ff79e0924. Current SHA256 c25fe58512cd255ccf272ce6c769cca6ad63f1f6beebbd8e3839942ff79e0924.

### 1345 src/mvdm-host/wow32/precomp.h

wow32/precomp.h

Retain narrow modern SDK/private-provider declarations, software-CPU branch selection and original menu-parser binding; actual compile negatives documented.

Reviewed preimage SHA256 9f4df8c1a123a71bdd24c4d3cb683dfa7205620d654192804c458855d5ec9ef6. Current SHA256 9f4df8c1a123a71bdd24c4d3cb683dfa7205620d654192804c458855d5ec9ef6.

### 1346 src/mvdm-host/wow32/waccel.c

wow32/waccel.c

Original accelerator conversion/provider code retained outside DBG exclusions.

Reviewed preimage SHA256 cdabd75e9b3fc9fcfa67fbd30f843c3db2727295b586c65f05aadd0112de547e. Current SHA256 cdabd75e9b3fc9fcfa67fbd30f843c3db2727295b586c65f05aadd0112de547e.

### 1347 src/mvdm-host/wow32/waccel.h

wow32/waccel.h

Original accelerator declarations retained.

Reviewed preimage SHA256 3b526391bdcbd64d278a0de7470d4dcf0153cc8d715f1fbc6dc6033e6edd08d7. Current SHA256 3b526391bdcbd64d278a0de7470d4dcf0153cc8d715f1fbc6dc6033e6edd08d7.

### 1348 src/mvdm-host/wow32/walias.c

wow32/walias.c

Original aliases/classes and restored GetIClass; minimal reverse class-name/atom providers retain the original table owner.

Reviewed preimage SHA256 88ab58190cb8e5c214cfcc96b8726e7070254565e9861decedd7012f14148c74. Current SHA256 88ab58190cb8e5c214cfcc96b8726e7070254565e9861decedd7012f14148c74.

### 1349 src/mvdm-host/wow32/walias.h

wow32/walias.h

Modern GDI alias binding and call-owned message scratch/success/post ownership fields; preserve original preceding layout.

Reviewed preimage SHA256 6f374e197288d63f029dfc07afe77a0051a9749d41eaee7c4cce0fd122dc4a32. Current SHA256 6f374e197288d63f029dfc07afe77a0051a9749d41eaee7c4cce0fd122dc4a32.

### 1350 src/mvdm-host/wow32/walloc16.c

wow32/walloc16.c

Original 16-bit allocation bridge retained; resource wrappers do not replace its allocator.

Reviewed preimage SHA256 1525801e86e49b3f47e3151c24a69d794f34557c3e3cee9a2c6aa68ce68a10f5. Current SHA256 1525801e86e49b3f47e3151c24a69d794f34557c3e3cee9a2c6aa68ce68a10f5.

### 1351 src/mvdm-host/wow32/wcall16.c

wow32/wcall16.c

Original callback frame algorithm plus rejected-admission status and exception continuation guard; keep existing resource-cleanup admission distinction.

Reviewed preimage SHA256 6a78916aac93cbe1d5da9d1f4d5474b0e3277f3a3a1fa6f11f65461f0c820bf7. Current SHA256 6a78916aac93cbe1d5da9d1f4d5474b0e3277f3a3a1fa6f11f65461f0c820bf7.

### 1352 src/mvdm-host/wow32/wcall16.h

wow32/wcall16.h

Original callback declarations retained.

Reviewed preimage SHA256 df09ba697b8c52ef9f544886744eb1bc4f9fef1271cb2d4c0707ef98ec947794. Current SHA256 df09ba697b8c52ef9f544886744eb1bc4f9fef1271cb2d4c0707ef98ec947794.

### 1353 src/mvdm-host/wow32/wcall32.c

wow32/wcall32.c

Original 32-bit call dispatch retained.

Reviewed preimage SHA256 844c3ca6c802c7c510c6e41dba8bfd2e8cb5bb57c3cc46119296ea22d83c5a0f. Current SHA256 844c3ca6c802c7c510c6e41dba8bfd2e8cb5bb57c3cc46119296ea22d83c5a0f.

### 1354 src/mvdm-host/wow32/wcall32.h

wow32/wcall32.h

Original call-dispatch declarations retained.

Reviewed preimage SHA256 35774e2709e303a489ec72b8d8543e23f1a72318e4fabcaef4ac24af4752c5e4. Current SHA256 35774e2709e303a489ec72b8d8543e23f1a72318e4fabcaef4ac24af4752c5e4.

### 1355 src/mvdm-host/wow32/wcmdgtbl.h

wow32/wcmdgtbl.h

Original common-dialog thunk table declaration retained.

Reviewed preimage SHA256 36ea1057b8b65195bc7a9e02a0f13d8791f7506fe83cced418a58451e597993b. Current SHA256 36ea1057b8b65195bc7a9e02a0f13d8791f7506fe83cced418a58451e597993b.

### 1356 src/mvdm-host/wow32/wcntl32.c

wow32/wcntl32.c

Fourteen original control converters with exact allocation ownership and borrowed CBDir distinction; retain fail/exception cleanup.

Reviewed preimage SHA256 1bec32bc9a08f08aa0ed58ead814b91fc694b417e7a065b2aeb28add7d58e2d6. Current SHA256 1bec32bc9a08f08aa0ed58ead814b91fc694b417e7a065b2aeb28add7d58e2d6.

### 1357 src/mvdm-host/wow32/wcntl32.h

wow32/wcntl32.h

Original converter declarations retained.

Reviewed preimage SHA256 d7dc50d81c0abbbf047e78e9a46c1c07e79f2a206a11955af66a53ba807aadf3. Current SHA256 d7dc50d81c0abbbf047e78e9a46c1c07e79f2a206a11955af66a53ba807aadf3.

### 1358 src/mvdm-host/wow32/wcommdlg.c

wow32/wcommdlg.c

Original common-dialog conversion and hook bodies with task/window scope and exception-safe stack/resource cleanup.

Reviewed preimage SHA256 2f3df689382d6dd964422cb1e9509f75548b2d4d27ddac79873a100286409c61. Current SHA256 2f3df689382d6dd964422cb1e9509f75548b2d4d27ddac79873a100286409c61.

### 1359 src/mvdm-host/wow32/wcommdlg.h

wow32/wcommdlg.h

Original dialog API declarations retained.

Reviewed preimage SHA256 4de880a5002d56b4d877b3f227eed07693000668b341748f8eff2778aba28081. Current SHA256 4de880a5002d56b4d877b3f227eed07693000668b341748f8eff2778aba28081.

### 1360 src/mvdm-host/wow32/wcuricon.c

wow32/wcuricon.c

Original cursor/icon conversions and methods retained; no new migration gap.

Reviewed preimage SHA256 9abc2c92f02b41bebe539efb870afb8921728804a546edaa6c570c45344bdb63. Current SHA256 9abc2c92f02b41bebe539efb870afb8921728804a546edaa6c570c45344bdb63.

### 1361 src/mvdm-host/wow32/wcuricon.h

wow32/wcuricon.h

Original cursor/icon layouts and declarations retained.

Reviewed preimage SHA256 12cbff10345269959e1c98e7d12f119d88163fc4e2f85921e281c1762fd26c91. Current SHA256 12cbff10345269959e1c98e7d12f119d88163fc4e2f85921e281c1762fd26c91.

### 1362 src/mvdm-host/wow32/wdde.c

wow32/wdde.c

Original DDE alias authority plus exact partial-acquisition rollback, mark admission and COPYDATA header discriminator.

Reviewed preimage SHA256 84d730b426d08a3643e051a3566fd3e1a9d625798ced32b332a980e66a1183d8. Current SHA256 84d730b426d08a3643e051a3566fd3e1a9d625798ced32b332a980e66a1183d8.

### 1363 src/mvdm-host/wow32/wdde.h

wow32/wdde.h

Owner-local conversion receipt and BOOL acquisition declarations match actual consumers; no second alias registry.

Reviewed preimage SHA256 85114841b76f1bbac0776b80376ee06b8b3a70b04d5730db33ea0ee67193df9c. Current SHA256 85114841b76f1bbac0776b80376ee06b8b3a70b04d5730db33ea0ee67193df9c.

### 1364 src/mvdm-host/wow32/wdib.c

wow32/wdib.c

Original DIB mapping and cleanup with correct DeleteObject(bitmap) failure release; native direct-pointer alternative remains excluded.

Reviewed preimage SHA256 b0ec201e050c2c437c1f48487312d92f81232d60d2011a01c5ebf828f07c7381. Current SHA256 b0ec201e050c2c437c1f48487312d92f81232d60d2011a01c5ebf828f07c7381.

### 1365 src/mvdm-host/wow32/wdib.h

wow32/wdib.h

Original DIB declarations retained.

Reviewed preimage SHA256 8cbfbbafcc0ce51306cb7c25b976121846b9e6a3c7615e8ea81edd78101fa299. Current SHA256 8cbfbbafcc0ce51306cb7c25b976121846b9e6a3c7615e8ea81edd78101fa299.

### 1366 src/mvdm-host/wow32/wdos.c

wow32/wdos.c

Original DOS/WOW methods; shared demexp and explicit cdecl directory function preserve actual DEM import ABI under WOW /Gz.

Reviewed preimage SHA256 cda779b0d128004849fe1595e89af8410a74e4e9227a338e643d4e79893f1e76. Current SHA256 cda779b0d128004849fe1595e89af8410a74e4e9227a338e643d4e79893f1e76.

### 1367 src/mvdm-host/wow32/wdos.h

wow32/wdos.h

Original DOS boundary declarations retained.

Reviewed preimage SHA256 b817db84e63e0a5c64b93a41ee07f4d289c51f4450b5fb9f99a21e790d703ea7. Current SHA256 b817db84e63e0a5c64b93a41ee07f4d289c51f4450b5fb9f99a21e790d703ea7.

### 1368 src/mvdm-host/wow32/wgdi.c

wow32/wgdi.c

Original GDI conversions/methods retained outside existing literal-if-zero exclusions.

Reviewed preimage SHA256 5cf2b9e7c3770ba3c380aa74bd9c78d122e25d760128e05f97c3775e4feb5684. Current SHA256 5cf2b9e7c3770ba3c380aa74bd9c78d122e25d760128e05f97c3775e4feb5684.

### 1369 src/mvdm-host/wow32/wgdi.h

wow32/wgdi.h

Original GDI thunk declarations retained.

Reviewed preimage SHA256 88765c95e90fba2f7c941b78f715381454ce81aa25e8666f70f9a4a66eca0e27. Current SHA256 88765c95e90fba2f7c941b78f715381454ce81aa25e8666f70f9a4a66eca0e27.

### 1370 src/mvdm-host/wow32/wgdi31.c

wow32/wgdi31.c

Original GDI3.1 methods with actual-count/nonzero kerning copyback guard; no overwrite of unused guest tail.

Reviewed preimage SHA256 5d6ad909b4843b540c3e561d632e5e6a243a23297a66fde2ba70d451e5dd2fb1. Current SHA256 5d6ad909b4843b540c3e561d632e5e6a243a23297a66fde2ba70d451e5dd2fb1.

### 1371 src/mvdm-host/wow32/wgdi31.h

wow32/wgdi31.h

Original GDI3.1 declarations retained.

Reviewed preimage SHA256 413555eb0200f124ff2b13f497006867be064d754c03d20acae6bc028b5b767a. Current SHA256 413555eb0200f124ff2b13f497006867be064d754c03d20acae6bc028b5b767a.

### 1372 src/mvdm-host/wow32/wgfont.c

wow32/wgfont.c

Original font methods retained; existing native provider declaration remains original.

Reviewed preimage SHA256 d0854fd2da7a00f495fb3d0ed4130a658afcd75651b436329428d6b3f84f3f53. Current SHA256 d0854fd2da7a00f495fb3d0ed4130a658afcd75651b436329428d6b3f84f3f53.

### 1373 src/mvdm-host/wow32/wgfont.h

wow32/wgfont.h

Original font thunk declarations retained.

Reviewed preimage SHA256 88905ff6ae3c7828f33a18df139de94ed45874651934d9ee36200016d5a18249. Current SHA256 88905ff6ae3c7828f33a18df139de94ed45874651934d9ee36200016d5a18249.

### 1374 src/mvdm-host/wow32/wgman.c

wow32/wgman.c

Original small GDI manager unit retained; no removal merely for small/unused scope.

Reviewed preimage SHA256 28010df45c7e3ce5f4f017f268071a768b0f565d50b7c2f6af357b093eeeeb41. Current SHA256 28010df45c7e3ce5f4f017f268071a768b0f565d50b7c2f6af357b093eeeeb41.

### 1375 src/mvdm-host/wow32/wgman.h

wow32/wgman.h

Original GDI manager declaration retained.

Reviewed preimage SHA256 12e236858c729ffef91d5fecbb3da108eb8c587ef307c2e0064a4ab8492e860a. Current SHA256 12e236858c729ffef91d5fecbb3da108eb8c587ef307c2e0064a4ab8492e860a.

### 1376 src/mvdm-host/wow32/wgmeta.c

Original metafile create/copy/open/play/enumerate/deletion thunks and callback conversion remain in the selected product. The GDI table supplies original frame widths; only existing excluded alternate bodies differ.

Current SHA256 6c6cbe7c12af7b85e4577b8dfdfcd62600cd89fec162241bd5d908132ea24c5c; pinned XP blob a9d2af3340ee0650a446e8064e61d6bd2feb47ad; raw-byte identity False. Existing non-error mirror residual 0 points / 0 lines. No new delta or runtime run.

Reviewed preimage SHA256 6c6cbe7c12af7b85e4577b8dfdfcd62600cd89fec162241bd5d908132ea24c5c. Current SHA256 6c6cbe7c12af7b85e4577b8dfdfcd62600cd89fec162241bd5d908132ea24c5c.

### 1377 src/mvdm-host/wow32/wgmeta.h

Original FASTCALL metafile prototypes match definitions in wgmeta.c and the dispatch entries in wgtbl2.h. No alias or argument width migration needed.

Current SHA256 4ec06b5f4d5d3a99213247b5ee5d4ad4b2d8180b996c41615139453f60871979; pinned XP blob b0f01e234e86c3ac6668022cb3a430445ad70e59; raw-byte identity True. Existing non-error mirror residual 0 points / 0 lines. No new delta or runtime run.

Reviewed preimage SHA256 4ec06b5f4d5d3a99213247b5ee5d4ad4b2d8180b996c41615139453f60871979. Current SHA256 4ec06b5f4d5d3a99213247b5ee5d4ad4b2d8180b996c41615139453f60871979.

### 1378 src/mvdm-host/wow32/wgpal.c

Original palette thunk preserves the guest range and palette-entry transfer contract. The wgtbl2 entry uses the original GETSYSTEMPALETTEENTRIES16 size.

Current SHA256 cfdbb34f37121ff7d8615fbad545c9d8bab9baad56b0a394881d775b5407286b; pinned XP blob ebb28d1b151e5b5a3901022b3dcea0247d6331f4; raw-byte identity True. Existing non-error mirror residual 0 points / 0 lines. No new delta or runtime run.

Reviewed preimage SHA256 cfdbb34f37121ff7d8615fbad545c9d8bab9baad56b0a394881d775b5407286b. Current SHA256 cfdbb34f37121ff7d8615fbad545c9d8bab9baad56b0a394881d775b5407286b.

### 1379 src/mvdm-host/wow32/wgpal.h

Original palette declaration matches wgpal.c and the GDI thunk table.

Current SHA256 2cafecb0a3cad4849c3d5ff77a6e64a533039d48f44e5c399bb7c46a0e9e7171; pinned XP blob fe0e7d6193f3312db7688b1c57a354bf52014182; raw-byte identity True. Existing non-error mirror residual 0 points / 0 lines. No new delta or runtime run.

Reviewed preimage SHA256 2cafecb0a3cad4849c3d5ff77a6e64a533039d48f44e5c399bb7c46a0e9e7171. Current SHA256 2cafecb0a3cad4849c3d5ff77a6e64a533039d48f44e5c399bb7c46a0e9e7171.

### 1380 src/mvdm-host/wow32/wgprnset.c

Original printer settings/DeviceCapabilities and spool-device conversions remain. The excluded historical i386 branch is unchanged and independent of the selected provider.

Current SHA256 e8b3dd0988e9749a6a80b19c0ee985fc3f37cd0bff14b9f1a51ae960b5987b86; pinned XP blob 42cb4ca24ad6218eea386b7c27862982202130f9; raw-byte identity False. Existing non-error mirror residual 0 points / 0 lines. No new delta or runtime run.

Reviewed preimage SHA256 e8b3dd0988e9749a6a80b19c0ee985fc3f37cd0bff14b9f1a51ae960b5987b86. Current SHA256 e8b3dd0988e9749a6a80b19c0ee985fc3f37cd0bff14b9f1a51ae960b5987b86.

### 1381 src/mvdm-host/wow32/wgprnset.h

Original printer settings prototypes retain FASTCALL and the PVDMFRAME input. Actual providers are wgprnset.c and the GDI declarations/table.

Current SHA256 176131189b86ed228b3833b5b5a59d799ce52483c43207be553b5d03adb61288; pinned XP blob 73d7dfa4e8602e4071ddb464c42a27adad2dc11e; raw-byte identity True. Existing non-error mirror residual 0 points / 0 lines. No new delta or runtime run.

Reviewed preimage SHA256 176131189b86ed228b3833b5b5a59d799ce52483c43207be553b5d03adb61288. Current SHA256 176131189b86ed228b3833b5b5a59d799ce52483c43207be553b5d03adb61288.

### 1382 src/mvdm-host/wow32/wgtbl.h

Original selected WOW thunk table/export declarations retained. Only the unused profiling declaration arm is excluded; no ordinal or table-layout substitution.

Current SHA256 ab1275723ae504a98f55fab7291dc4f459281f84db9535f16ce40d05886213ae; pinned XP blob 1e4db113547d18f23028676421289127d57e3476; raw-byte identity False. Existing non-error mirror residual 0 points / 0 lines. No new delta or runtime run.

Reviewed preimage SHA256 ab1275723ae504a98f55fab7291dc4f459281f84db9535f16ce40d05886213ae. Current SHA256 ab1275723ae504a98f55fab7291dc4f459281f84db9535f16ce40d05886213ae.

### 1383 src/mvdm-host/wow32/wgtbl2.h

Original GDI dispatch entries, each function and guest record size selected by wowtbl.c. Preserves entry indices and frame interpretation.

Current SHA256 d44ee6540b98ccba847c25e03b4fa10f05a80addaf131315f549222453b9212c; pinned XP blob 0349f72f857306eab53beb02d7ef02cb7a339534; raw-byte identity True. Existing non-error mirror residual 0 points / 0 lines. No new delta or runtime run.

Reviewed preimage SHA256 d44ee6540b98ccba847c25e03b4fa10f05a80addaf131315f549222453b9212c. Current SHA256 d44ee6540b98ccba847c25e03b4fa10f05a80addaf131315f549222453b9212c.

### 1384 src/mvdm-host/wow32/wgtext.c

Original text output, extent and text metric thunks retained. In particular wgtbl2 ExtTextOut supplies the unchanged EXTTEXTOUT16 guest record.

Current SHA256 3ef81c091b8dd6df9952908ee9a8cc58862b2fd793463487ddf61c62977be3e2; pinned XP blob 707c982ba3d121207c0772660dd503b2439396e9; raw-byte identity True. Existing non-error mirror residual 0 points / 0 lines. No new delta or runtime run.

Reviewed preimage SHA256 3ef81c091b8dd6df9952908ee9a8cc58862b2fd793463487ddf61c62977be3e2. Current SHA256 3ef81c091b8dd6df9952908ee9a8cc58862b2fd793463487ddf61c62977be3e2.

### 1385 src/mvdm-host/wow32/wgtext.h

Original GDI text declarations match selected wgtext.c and dispatch; no producer mismatch.

Current SHA256 0a7fe5de7359b4f4099fc4ad701887f0483357bc97c915de3924f82eb5892b7f; pinned XP blob ec66ac6e2a6b544dd6d170758ebca4a602c3ad3f; raw-byte identity True. Existing non-error mirror residual 0 points / 0 lines. No new delta or runtime run.

Reviewed preimage SHA256 0a7fe5de7359b4f4099fc4ad701887f0483357bc97c915de3924f82eb5892b7f. Current SHA256 0a7fe5de7359b4f4099fc4ad701887f0483357bc97c915de3924f82eb5892b7f.

### 1386 src/mvdm-host/wow32/wheap.c

Original WOW heap lifecycle delegates to the native heap provider. S23 P86 already reduced the DEBUG-only difference; all selected code is XP original.

Current SHA256 4efe2351829709fef1014f7e1d8f775543bb8fd46dbbc6ecce71f86b11dea2a9; pinned XP blob b424e475e059358775b07b0704f31b1bf0127157; raw-byte identity False. Existing non-error mirror residual 0 points / 0 lines. No new delta or runtime run.

Reviewed preimage SHA256 4efe2351829709fef1014f7e1d8f775543bb8fd46dbbc6ecce71f86b11dea2a9. Current SHA256 4efe2351829709fef1014f7e1d8f775543bb8fd46dbbc6ecce71f86b11dea2a9.

### 1387 src/mvdm-host/wow32/wheap.h

Original heap declarations match wheap.c and WOW lifecycle uses; no task or handle ownership change.

Current SHA256 2e5969a1d958b4727076d0f1df64e35dd858b481cdd210dfe7a947bc7a29598e; pinned XP blob 6dd29b1a141d576f67dab57af4ccd64dfdcb006b; raw-byte identity True. Existing non-error mirror residual 0 points / 0 lines. No new delta or runtime run.

Reviewed preimage SHA256 2e5969a1d958b4727076d0f1df64e35dd858b481cdd210dfe7a947bc7a29598e. Current SHA256 2e5969a1d958b4727076d0f1df64e35dd858b481cdd210dfe7a947bc7a29598e.

### 1388 src/mvdm-host/wow32/win95.c

Original Window tile/cascade and drawing thunks retained. wutbl2 binds DrawEdge and other helpers with their original guest frame layouts.

Current SHA256 83114a4bfb86c60cb65ab8954c8c3ed4d980ded940f5efd532cf1491034b12fa; pinned XP blob 45d27a78db2ebfae0f61b65c7a68975acee6b32e; raw-byte identity True. Existing non-error mirror residual 0 points / 0 lines. No new delta or runtime run.

Reviewed preimage SHA256 83114a4bfb86c60cb65ab8954c8c3ed4d980ded940f5efd532cf1491034b12fa. Current SHA256 83114a4bfb86c60cb65ab8954c8c3ed4d980ded940f5efd532cf1491034b12fa.

### 1389 src/mvdm-host/wow32/win95.h

Original corresponding FASTCALL thunk declarations match win95.c and entries in the USER table.

Current SHA256 71d8a77b9f8084012055aa27bc2611e34cda34db0ced590c8a6e94fc18fc4335; pinned XP blob 0219378cfca846fc1732d795946e9c5177412e1a; raw-byte identity True. Existing non-error mirror residual 0 points / 0 lines. No new delta or runtime run.

Reviewed preimage SHA256 71d8a77b9f8084012055aa27bc2611e34cda34db0ced590c8a6e94fc18fc4335. Current SHA256 71d8a77b9f8084012055aa27bc2611e34cda34db0ced590c8a6e94fc18fc4335.

### 1390 src/mvdm-host/wow32/winsockp.h

S23 P86 retained request owner/alias and rundown fields plus cancel declarations for the existing async Winsock request list. Pinned XP cancellation otherwise returns unconditional failure. Actual wsdata provider and wsext/wkman retirement consumers still use the bounded state; S23 evidence is valid at the identical source hash. No further XP API migration issue proved.

Current SHA256 4abfea1b9561f0700338f6000ac526d2e49c47bcf29ca8e0c297a19141943fe7; pinned XP blob 187a7c78f458cfaa69481a523644de69153051e9; raw-byte identity False. Existing non-error mirror residual 3 points / 20 lines. No new delta or runtime run.

Reviewed preimage SHA256 4abfea1b9561f0700338f6000ac526d2e49c47bcf29ca8e0c297a19141943fe7. Current SHA256 4abfea1b9561f0700338f6000ac526d2e49c47bcf29ca8e0c297a19141943fe7.

### 1391 src/mvdm-host/wow32/wkbdtbl2.h

wkbdtbl2.h

Original keyboard ordinal/argument table consumed by wowtbl.c; unchanged contracts.

Reviewed preimage SHA256 b1b94a1c00f7f34d968b00eea4aa0387dbb0220d906cb9748ea3f3ba42b97e8d. Current SHA256 b1b94a1c00f7f34d968b00eea4aa0387dbb0220d906cb9748ea3f3ba42b97e8d.

### 1392 src/mvdm-host/wow32/wkbman.c

wkbman.c

Original keyboard thunk argument conversion and native keyboard provider calls; no new gap.

Reviewed preimage SHA256 b55e90f1bd3d3fca120d6976881e33b79c7a64cf3ff4de8f81b3ea3b77afe8ec. Current SHA256 b55e90f1bd3d3fca120d6976881e33b79c7a64cf3ff4de8f81b3ea3b77afe8ec.

### 1393 src/mvdm-host/wow32/wkbman.h

wkbman.h

Matching keyboard thunk declarations; original.

Reviewed preimage SHA256 f5dbb94044da0501ed0bf6a391f4b47f15ed36ed81a2969d04de2854d40b7f4c. Current SHA256 f5dbb94044da0501ed0bf6a391f4b47f15ed36ed81a2969d04de2854d40b7f4c.

### 1394 src/mvdm-host/wow32/wkbtbl.h

wkbtbl.h

Keyboard table declaration used by wow32.c; only unsupported profiling declaration excluded.

Reviewed preimage SHA256 f1c5779ec4cd863888907295d64c0356ff3cc44082e02c7338e84d6ea4f3a259. Current SHA256 f1c5779ec4cd863888907295d64c0356ff3cc44082e02c7338e84d6ea4f3a259.

### 1395 src/mvdm-host/wow32/wkernel.c

wkernel.c

Private-profile, module-name and Windows-directory thunks; package SYSTEM.INI/root selection and bounded guest module-name output are established host boundaries/fixes. See E1.

Reviewed preimage SHA256 c38dda55bd04edefa30bddfafa66aac806b295f269e171b249dcf0ea67d53e90. Current SHA256 c38dda55bd04edefa30bddfafa66aac806b295f269e171b249dcf0ea67d53e90.

### 1396 src/mvdm-host/wow32/wkernel.h

wkernel.h

Original argument-facing declarations matching wkernel.c.

Reviewed preimage SHA256 8f645b6cee179126beb7d45828b1a26afc2c6fc5af4edde8eaab343e88c3689e. Current SHA256 8f645b6cee179126beb7d45828b1a26afc2c6fc5af4edde8eaab343e88c3689e.

### 1397 src/mvdm-host/wow32/wkfileio.c

wkfileio.c

Original DOS/native file thunks; mapped-cache iteration repair and five explicit DEM cdecl contracts retained. See E2.

Reviewed preimage SHA256 3d4fa436d65bbe2ed39cb6ee0b8c5741bd01490b4cd5e01c63d1068ca1691cde. Current SHA256 3d4fa436d65bbe2ed39cb6ee0b8c5741bd01490b4cd5e01c63d1068ca1691cde.

### 1398 src/mvdm-host/wow32/wkfileio.h

wkfileio.h

Original file thunk declaration surface.

Reviewed preimage SHA256 e34a5eb13c04d3e58f0acbe73d42a119bea3a556822a19399b4742af30d223ff. Current SHA256 e34a5eb13c04d3e58f0acbe73d42a119bea3a556822a19399b4742af30d223ff.

### 1399 src/mvdm-host/wow32/wkgthunk.c

wkgthunk.c

Generic native call thunk uses original x86 callpr32.asm for software CPU, not RISC fixed-argument fallback; original argument conversion retained. E2.

Reviewed preimage SHA256 c299bccacde4bac0d5eaed5c37733614989fe5547c12c6175fea63500ea8f058. Current SHA256 c299bccacde4bac0d5eaed5c37733614989fe5547c12c6175fea63500ea8f058.

### 1400 src/mvdm-host/wow32/wkgthunk.h

wkgthunk.h

Original thunk declarations and argument shapes.

Reviewed preimage SHA256 75b115f1c97f5af2d173e0be4316ac5ff171a9aff77c14f874e4f1469b0d9d56. Current SHA256 75b115f1c97f5af2d173e0be4316ac5ff171a9aff77c14f874e4f1469b0d9d56.

### 1401 src/mvdm-host/wow32/wklocal.h

wklocal.h

Original local-memory thunk declarations.

Reviewed preimage SHA256 178b25b01beab8bf2083ecaa7a667c1e90b846a08b44f5be99c3c2944e54b6ad. Current SHA256 178b25b01beab8bf2083ecaa7a667c1e90b846a08b44f5be99c3c2944e54b6ad.

### 1402 src/mvdm-host/wow32/wkman.c

wkman.c

Task startup/retirement, idle and DEM interoperation; current providers preserve startup no-op versus retirement, worker exit authorization, hook borrowing and guest-resource-before-task cleanup. E3.

Reviewed preimage SHA256 3a1e2e998906daf123ccd0a26b8059b9e86861505e71a48e745c8697199c3f05. Current SHA256 3a1e2e998906daf123ccd0a26b8059b9e86861505e71a48e745c8697199c3f05.

### 1403 src/mvdm-host/wow32/wkman.h

wkman.h

Explicit cdecl for RegisterWOWIdle/BlockWOWIdle matches actual nt_eoi provider against WOW /Gz compilation. E4.

Reviewed preimage SHA256 9d09d40022a03fd2ae4f597ae010a36412e4414507e548b2d17c83a8792d98b3. Current SHA256 9d09d40022a03fd2ae4f597ae010a36412e4414507e548b2d17c83a8792d98b3.

### 1404 src/mvdm-host/wow32/wkmem.c

wkmem.c

Selected original memory thunk implementation restored; native i386/literal disabled branches remain explicit exclusions. E4.

Reviewed preimage SHA256 7f61902731d647617ffaa3ac65026c3ec855d40d8e504110616026a50deb5a9e. Current SHA256 7f61902731d647617ffaa3ac65026c3ec855d40d8e504110616026a50deb5a9e.

### 1405 src/mvdm-host/wow32/wkmem.h

wkmem.h

Original selected memory declarations with unsupported i386 branch excluded. E4.

Reviewed preimage SHA256 f933c2ca05cacc6a1040fe84618f9f9fca14774f3d3ad141f4657ab9d13239dd. Current SHA256 f933c2ca05cacc6a1040fe84618f9f9fca14774f3d3ad141f4657ab9d13239dd.

### 1406 src/mvdm-host/wow32/wktbl.h

wktbl.h

Kernel table declaration, profiling-only exclusion; wow32.c consumer.

Reviewed preimage SHA256 9ff65d009815c7f64074958ee5a090724c201f0efe635da8ecf3c683336271cd. Current SHA256 9ff65d009815c7f64074958ee5a090724c201f0efe635da8ecf3c683336271cd.

### 1407 src/mvdm-host/wow32/wktbl2.h

wktbl2.h

Original kernel ordinal thunk table; no altered XP ordinal/argument contract.

Reviewed preimage SHA256 5a2184ddad8f1a147c624c91f8f342b7f7d3177286bf3f8d5b04a733c131ec4d. Current SHA256 5a2184ddad8f1a147c624c91f8f342b7f7d3177286bf3f8d5b04a733c131ec4d.

### 1408 src/mvdm-host/wow32/wmdisp32.c

wmdisp32.c

Original message conversion algorithms plus acquired-key cleanup for partial CREATE/MDI/COPYDATA/DDE/WinHelp and exception unwind. TLS DDE mode and caller save/restore have distinct thread/nesting duties. E5.

Reviewed preimage SHA256 14b52b94bb28763e8a25c70910a9a7780093e268e8d2c461bb70f35e7df879f7. Current SHA256 14b52b94bb28763e8a25c70910a9a7780093e268e8d2c461bb70f35e7df879f7.

### 1409 src/mvdm-host/wow32/wmdisp32.h

wmdisp32.h

Host-only scratch expanded to four slots for nested MDI ownership; matching TLS declaration. Guest message layout unchanged. E5.

Reviewed preimage SHA256 611a72c0606601ffc4bd7282a54d4fbe6c0707f86d40300aea29da40a77283cb. Current SHA256 611a72c0606601ffc4bd7282a54d4fbe6c0707f86d40300aea29da40a77283cb.

### 1410 src/mvdm-host/wow32/wmmalias.c

wmmalias.c

Selected original multimedia alias operations; unsupported architecture/debug branches excluded. E6.

Reviewed preimage SHA256 ef62614ecfffcd64c84097d4f1d184f4512c9e03a10d44281b73d32a9796af04. Current SHA256 ef62614ecfffcd64c84097d4f1d184f4512c9e03a10d44281b73d32a9796af04.

### 1411 src/mvdm-host/wow32/wmmalias.h

wmmalias.h

Selected alias declarations match implementation; exclusions only. E6.

Reviewed preimage SHA256 39bff81a0d5a1f70ea5962f7f6dc3c5fbc10099b9c9dc854ad5e5bbc1452d8ac. Current SHA256 39bff81a0d5a1f70ea5962f7f6dc3c5fbc10099b9c9dc854ad5e5bbc1452d8ac.

### 1412 src/mvdm-host/wow32/wmmedia.c

wmmedia.c

Original multimedia thunk implementation. E6.

Reviewed preimage SHA256 4cab91b025b61bb1bcaf5814f89b5aa9ded5db16218b9ab9152b2806254d45c0. Current SHA256 4cab91b025b61bb1bcaf5814f89b5aa9ded5db16218b9ab9152b2806254d45c0.

### 1413 src/mvdm-host/wow32/wmmedia.h

wmmedia.h

Original multimedia declarations; unsupported configurations excluded. E6.

Reviewed preimage SHA256 d030f9eccce1327c1b95cf68be6e420b7466a52c3ff735480a991a3d403d2fb1. Current SHA256 d030f9eccce1327c1b95cf68be6e420b7466a52c3ff735480a991a3d403d2fb1.

### 1414 src/mvdm-host/wow32/wmmedia1.c

wmmedia1.c

Original native multimedia entry/conversion implementation. E6.

Reviewed preimage SHA256 cea78423a1a9d0c77c48511201a79ef6d137904336bc112c36fcb265048eab48. Current SHA256 cea78423a1a9d0c77c48511201a79ef6d137904336bc112c36fcb265048eab48.

### 1415 src/mvdm-host/wow32/wmmedia2.c

wmmedia2.c

Original wave/MIDI/multimedia thunk implementation; underlying modern output adaptation belongs to providers, no local migration omission. E6.

Reviewed preimage SHA256 7241b536fe7230764b4004f3e05646d9eededd6c83aea8724a932c9071cc7443. Current SHA256 7241b536fe7230764b4004f3e05646d9eededd6c83aea8724a932c9071cc7443.

### 1416 src/mvdm-host/wow32/wmmstru1.c

wmmstru1.c

Original multimedia structure conversion code. E6.

Reviewed preimage SHA256 d2ca490eea2a5fe46806a1a079e3da93dfa61b00cbe615173d478fd9b792212f. Current SHA256 d2ca490eea2a5fe46806a1a079e3da93dfa61b00cbe615173d478fd9b792212f.

### 1417 src/mvdm-host/wow32/wmmstru2.c

wmmstru2.c

Original multimedia structure conversion code. E6.

Reviewed preimage SHA256 fb647aa2cf3c881c6bbf47e449c5944435da46b39c99d4efc5080888eaa44cc4. Current SHA256 fb647aa2cf3c881c6bbf47e449c5944435da46b39c99d4efc5080888eaa44cc4.

### 1418 src/mvdm-host/wow32/wmmstruc.c

wmmstruc.c

Original multimedia structure conversion and callback marshalling. E6.

Reviewed preimage SHA256 7d636a1dca27ac98e27a2cc419fa3253ccc0c1371c735b0df00347915b292ecf. Current SHA256 7d636a1dca27ac98e27a2cc419fa3253ccc0c1371c735b0df00347915b292ecf.

### 1419 src/mvdm-host/wow32/wmmstruc.h

wmmstruc.h

Matching conversion structures/declarations; unsupported configuration exclusions. E6.

Reviewed preimage SHA256 9ffb0e8890522dd9fbb59429028f73df17557481abc56cbdf16ff8180cc2bab6. Current SHA256 9ffb0e8890522dd9fbb59429028f73df17557481abc56cbdf16ff8180cc2bab6.

### 1420 src/mvdm-host/wow32/wmmtbl.h

wmmtbl.h

Multimedia thunk table declarations consumed by wow32.c; profiling exclusion only.

Reviewed preimage SHA256 cf1a6e3f1dfaa14e545c67fb4a215b0dd8a26cf0dbb700ce6787cd10beec7f85. Current SHA256 cf1a6e3f1dfaa14e545c67fb4a215b0dd8a26cf0dbb700ce6787cd10beec7f85.

### 1421 src/mvdm-host/wow32/wmmtbl2.h

wmmtbl2.h

Original multimedia thunk table entries.

Reviewed preimage SHA256 d5596d128a52c6a3b0b795c8cccf662f5a620645e19cdbdc003383eb35795054. Current SHA256 d5596d128a52c6a3b0b795c8cccf662f5a620645e19cdbdc003383eb35795054.

### 1422 src/mvdm-host/wow32/wmsg16.c

wmsg16.c

16-to-32 message conversion: explicit success independent of HWND0, captured mapping keys, DDE rollback/pack result, acquired-only unlock, COPYDATA cleanup. Actual send/post/hooks consume these results. E7.

Reviewed preimage SHA256 91fcab821636e00474b52f8af38f22afd4c3856cc15dec3d8df9e755403c989f. Current SHA256 91fcab821636e00474b52f8af38f22afd4c3856cc15dec3d8df9e755403c989f.

### 1423 src/mvdm-host/wow32/wmsg16.h

wmsg16.h

Selected original converter declarations, exclusion-only differences. E7.

Reviewed preimage SHA256 357626f07227f989539e28f8b069ceb6aaaaffe82839369292d0d9dcdc26d0f9. Current SHA256 357626f07227f989539e28f8b069ceb6aaaaffe82839369292d0d9dcdc26d0f9.

### 1424 src/mvdm-host/wow32/wmsgbm.c

wmsgbm.c

Selected original button-message converters; DEBUG-only exclusion. E8.

Reviewed preimage SHA256 1fddedd8d7c17d8ae0ee7b615647117931cf9cc57a58db4e13ef4567a2fa71fe. Current SHA256 1fddedd8d7c17d8ae0ee7b615647117931cf9cc57a58db4e13ef4567a2fa71fe.

### 1425 src/mvdm-host/wow32/wmsgbm.h

wmsgbm.h

Selected original button declarations; DEBUG exclusion. E8.

Reviewed preimage SHA256 68a56be86cf351d08b82b1058f7bf92d9f73f69ef931b35f22b6e1dc9ea09d45. Current SHA256 68a56be86cf351d08b82b1058f7bf92d9f73f69ef931b35f22b6e1dc9ea09d45.

### 1426 src/mvdm-host/wow32/wmsgcb.c

wmsgcb.c

Combo DIR borrows recorded before potentially throwing map operation; immutable original message/key releases only acquired mapping. No second map. E8.

Reviewed preimage SHA256 4aceaa22268890a762699b09f7cfac6d39da246350be79fecf51884f2b19449b. Current SHA256 4aceaa22268890a762699b09f7cfac6d39da246350be79fecf51884f2b19449b.

### 1427 src/mvdm-host/wow32/wmsgcb.h

wmsgcb.h

Original combo conversion declaration.

Reviewed preimage SHA256 3702fd9d3a8f7f74bc34eef715c8c046ef64396306b6f977dfb61d48cf690a38. Current SHA256 3702fd9d3a8f7f74bc34eef715c8c046ef64396306b6f977dfb61d48cf690a38.

### 1428 src/mvdm-host/wow32/wmsgem.c

wmsgem.c

Edit converters reject allocation failure and cleanup uses same signed16 count predicate as allocation; existing original failure hazards, not new XP omission. E8.

Reviewed preimage SHA256 feba1f643f9e79b015611a92e2cc8e59c7b2585b414ed9038179b8363c2d8339. Current SHA256 feba1f643f9e79b015611a92e2cc8e59c7b2585b414ed9038179b8363c2d8339.

### 1429 src/mvdm-host/wow32/wmsgem.h

wmsgem.h

Original edit converter declaration.

Reviewed preimage SHA256 d3b89febb5335614fd7a860ed2d7692d8b4947d166ed12ec6980d2c3e1b93dc7. Current SHA256 d3b89febb5335614fd7a860ed2d7692d8b4947d166ed12ec6980d2c3e1b93dc7.

### 1430 src/mvdm-host/wow32/wmsglb.c

wmsglb.c

Listbox output/tab-stop allocation failure propagation and matching signed allocation/free predicate; original successful conversion remains. E8.

Reviewed preimage SHA256 0b3474b06e53f3895e0419a08c5e70857553abe64b996debae8e5428dfd6c625. Current SHA256 0b3474b06e53f3895e0419a08c5e70857553abe64b996debae8e5428dfd6c625.

### 1431 src/mvdm-host/wow32/wmsglb.h

wmsglb.h

Original listbox converter declaration.

Reviewed preimage SHA256 c92ec457de0a0fd557473c0d0c7bfa371000287a385d0c52d0ec685e047e07d5. Current SHA256 c92ec457de0a0fd557473c0d0c7bfa371000287a385d0c52d0ec685e047e07d5.

### 1432 src/mvdm-host/wow32/wmsgsbm.c

wmsgsbm.c

Selected original scrollbar converter; DEBUG exclusion only. E8.

Reviewed preimage SHA256 c826742905ef83d8aa7b46447a6ff6865234eaeea3dc65910c5cda3a00bed203. Current SHA256 c826742905ef83d8aa7b46447a6ff6865234eaeea3dc65910c5cda3a00bed203.

### 1433 src/mvdm-host/wow32/wmsgsbm.h

wmsgsbm.h

Original scrollbar converter declaration.

Reviewed preimage SHA256 3f45545d929fa495cd42bcd75f1aeca41878e643db8d10128024c2a8ef4d0c7a. Current SHA256 3f45545d929fa495cd42bcd75f1aeca41878e643db8d10128024c2a8ef4d0c7a.

### 1434 src/mvdm-host/wow32/wmtbl32.c

wmtbl32.c

Original message-to-converter table used by both message directions; only profiling exports excluded. E8.

Reviewed preimage SHA256 863f0a67bf9b7f9f2bd7e432bb431aad25b5a142b0d2d6e33936b0c5411aaf64. Current SHA256 863f0a67bf9b7f9f2bd7e432bb431aad25b5a142b0d2d6e33936b0c5411aaf64.

### 1435 src/mvdm-host/wow32/wmtbl32.h

wmtbl32.h

Original release dispatch declaration/macro; debug/profile excluded. E8.

Reviewed preimage SHA256 5f91f7490797346b1079792f6c82ff437284a849e6374cd38643b00d00d8c71d. Current SHA256 5f91f7490797346b1079792f6c82ff437284a849e6374cd38643b00d00d8c71d.

### 1436 src/mvdm-host/wow32/wnman.c

wnman.c

Original NLS/IME thunks; task-exit consumer in wuser.c retained. No new migration gap.

Reviewed preimage SHA256 da81b91aa3593ab6cdcfa9427b2017dd02b71909d6f615f5782aa8f10199c21c. Current SHA256 da81b91aa3593ab6cdcfa9427b2017dd02b71909d6f615f5782aa8f10199c21c.

### 1437 src/mvdm-host/wow32/wole2.c

wole2.c

Original task/process aliases and process-name lookup; counted Unicode bytes converted via RtlUnicodeToMultiByteN, reserved terminator and common VirtualFree fix existing original bugs. Zero capacity rejected before subtraction. E8.

Reviewed preimage SHA256 846274f6ef01a7bfcf6bcd6fc2862bb94dc760a3b9d3449164b9c43b6fdc7072. Current SHA256 846274f6ef01a7bfcf6bcd6fc2862bb94dc760a3b9d3449164b9c43b6fdc7072.

### 1438 src/mvdm-host/wow32/wole2.h

wole2.h

Original alias lookup declarations match current consumer wkernel.c.

Reviewed preimage SHA256 8d3b364aa6b16f3fa981b6e32112590e03ff7af3fb44c3b30cc66f71c17327a0. Current SHA256 8d3b364aa6b16f3fa981b6e32112590e03ff7af3fb44c3b30cc66f71c17327a0.

### 1439 src/mvdm-host/wow32/wow.it

wow.it

Original genwowit input, not hand-written replacement ABI; genwowit.c consumes this grammar for generated wowit.c/h.

Reviewed preimage SHA256 4e740123672db0426f4bb5f4930e63f20b2465c9cf28a9ea23c22eb0c493d588. Current SHA256 4e740123672db0426f4bb5f4930e63f20b2465c9cf28a9ea23c22eb0c493d588.

### 1440 src/mvdm-host/wow32/wow32.c

wow32.c

Initialization, dispatch/exception and exit preserve original policy with package identity, registry projection, modern USER borrow lifetime and first-pass exception frame ownership. GdiQueryTable private XP table is not bound to undocumented modern native layout. E8/E9.

Reviewed preimage SHA256 e53dde2ee39d94f9bfee518ad55cb3b52c57e7958f15cd6a10a603cd985af07e. Current SHA256 e53dde2ee39d94f9bfee518ad55cb3b52c57e7958f15cd6a10a603cd985af07e.

### 1441 src/mvdm-host/wow32/wow32.h

src/mvdm-host/wow32/wow32.h

3cff538d04eb48dc756d7ded3ab1cb2476be261884a971014061a1cedf01677f

95b32ea1881a30498fc45472e26434622f3b2c05

Complete WOW umbrella header, selected thunk types/macros/prototypes; WOW32 consumers retain XP shapes. Differences are admitted/excluded original conditional branches and line mapping; no new interface correction.

Reviewed preimage SHA256 3cff538d04eb48dc756d7ded3ab1cb2476be261884a971014061a1cedf01677f. Current SHA256 3cff538d04eb48dc756d7ded3ab1cb2476be261884a971014061a1cedf01677f.

### 1442 src/mvdm-host/wow32/wow32.rc

src/mvdm-host/wow32/wow32.rc

127ff8b17547bc939627322332e48ba1b5bd1d34a210cac0fc3ad70ce531cc0c

f64deb41fe4a71d957bf679674a964e6e192ae7b

Complete resources and version/menu/string declarations; XP text retained. Resource compiler/WOW32 consumer; no new contract debt.

Reviewed preimage SHA256 127ff8b17547bc939627322332e48ba1b5bd1d34a210cac0fc3ad70ce531cc0c. Current SHA256 127ff8b17547bc939627322332e48ba1b5bd1d34a210cac0fc3ad70ce531cc0c.

### 1443 src/mvdm-host/wow32/wow32fax.c

src/mvdm-host/wow32/wow32fax.c

3351d4e637e218d87fbe7ba48686c845701f8d785158e83692f24caf995db8bb

9b6f7e6fc56b2145f7af889bbeefc9572bc7c27e

Complete fax setup/enumeration/worker lifecycle. Existing P89 five repairs preserve allocation/MULTI_SZ ownership, ClosePrinter HANDLE lifetime, worker-local LastError, and rollback; wow_fax_failure_test evidence reused.

Reviewed preimage SHA256 3351d4e637e218d87fbe7ba48686c845701f8d785158e83692f24caf995db8bb. Current SHA256 3351d4e637e218d87fbe7ba48686c845701f8d785158e83692f24caf995db8bb.

### 1444 src/mvdm-host/wow32/wowhooks.c

src/mvdm-host/wow32/wowhooks.c

b3bd2d9e024c95e598bc58a97151589bb6d30e857a35fe802d580b3b76efe608

4fa4a3f5c00e158cf835cb8209c47cfb7a32c72e

Complete hook dispatch, nested callback and cleanup. Existing P89 TLS nesting, captured ownership keys, synchronous native callback bridge and finally cleanup retained. Accepted journal recording/playback unsupported boundary unchanged.

Reviewed preimage SHA256 b3bd2d9e024c95e598bc58a97151589bb6d30e857a35fe802d580b3b76efe608. Current SHA256 b3bd2d9e024c95e598bc58a97151589bb6d30e857a35fe802d580b3b76efe608.

### 1445 src/mvdm-host/wow32/wowhooks.h

src/mvdm-host/wow32/wowhooks.h

b377c978e75e62e5701a8914c03de40eebc917ee54fa47fdaef0a638fbe6452f

d36a4a8bf167bae87710eedd2253ed94c3666e33

Complete hook declarations/layout and original table contracts; WOW hook dispatcher consumers. XP selected declarations retained.

Reviewed preimage SHA256 b377c978e75e62e5701a8914c03de40eebc917ee54fa47fdaef0a638fbe6452f. Current SHA256 b377c978e75e62e5701a8914c03de40eebc917ee54fa47fdaef0a638fbe6452f.

### 1446 src/mvdm-host/wow32/wowtbl.c

src/mvdm-host/wow32/wowtbl.c

13cb79e15205807a9dc773a1e9ccf1d314f2d26314975ff50cd9bb8dcd5bb595

00ac0282e23bd38c53808bd3e0bf3cde64376047

Complete thunk tables and module dispatch setup; guest ordinals/argument sizes remain XP. Only original excluded branches/line mapping differ.

Reviewed preimage SHA256 13cb79e15205807a9dc773a1e9ccf1d314f2d26314975ff50cd9bb8dcd5bb595. Current SHA256 13cb79e15205807a9dc773a1e9ccf1d314f2d26314975ff50cd9bb8dcd5bb595.

### 1447 src/mvdm-host/wow32/wowtbl.h

src/mvdm-host/wow32/wowtbl.h

306ec9b405e98ff9e0c5d3bf51d16a1c64aca9726a033711e6211f21855f9997

7f70a9ae794cd95a982cf2f34015f617cfb664f3

Complete thunk-table declarations/macros; wowtbl.c consumer and original ordinal widths retained.

Reviewed preimage SHA256 306ec9b405e98ff9e0c5d3bf51d16a1c64aca9726a033711e6211f21855f9997. Current SHA256 306ec9b405e98ff9e0c5d3bf51d16a1c64aca9726a033711e6211f21855f9997.

### 1448 src/mvdm-host/wow32/wparam.c

src/mvdm-host/wow32/wparam.c

82d807748f0d8ba33cf8a5b6eb870d0dc9693b4f20842f9dc91e1a989dc5e019

19f17d2fa9517dbce84b69ea368e0aafbafc5112

Complete parameter-map create/find/refresh/delete. P89 pin-before-reentrant-refresh and failure rollback retain earlier valid aliases; fixture proves false/exception/nested refresh cases.

Reviewed preimage SHA256 82d807748f0d8ba33cf8a5b6eb870d0dc9693b4f20842f9dc91e1a989dc5e019. Current SHA256 82d807748f0d8ba33cf8a5b6eb870d0dc9693b4f20842f9dc91e1a989dc5e019.

### 1449 src/mvdm-host/wow32/wparam.h

src/mvdm-host/wow32/wparam.h

499937fb6c7eb4d4e45a7cbc0f0d8e2e3a3c198dd16f6bea6854f8a8c94505a7

17668365721cc4314aab4ac18fc998e378e76631

Complete parameter-map structure/prototypes; corresponding wparam.c and message conversion consumers retain XP shapes.

Reviewed preimage SHA256 499937fb6c7eb4d4e45a7cbc0f0d8e2e3a3c198dd16f6bea6854f8a8c94505a7. Current SHA256 499937fb6c7eb4d4e45a7cbc0f0d8e2e3a3c198dd16f6bea6854f8a8c94505a7.

### 1450 src/mvdm-host/wow32/wreldc.c

src/mvdm-host/wow32/wreldc.c

4826fda3de93e9e06fa2f2fa2b5fc5b1c055541003abe4611cf82411581c9a37

13e3001f55ae9ee0ec4c6ae1f60892f61a005612

Complete ReleaseCachedDCs/Free/Store/CacheReleasedDC path. XP body preserved; task/window/DC16 association and one cache owner unchanged.

Reviewed preimage SHA256 4826fda3de93e9e06fa2f2fa2b5fc5b1c055541003abe4611cf82411581c9a37. Current SHA256 4826fda3de93e9e06fa2f2fa2b5fc5b1c055541003abe4611cf82411581c9a37.

### 1451 src/mvdm-host/wow32/wreldc.h

src/mvdm-host/wow32/wreldc.h

d337a8acf661ba056c28556c78b05ebce70c22ba077cd78b01f11c8785ed3388

1d03457f54ad699ddac6c145507b853d4a05b9d0

Complete DC-cache declarations/layout; wreldc.c and WOW USER drawing consumers. XP selected text unchanged.

Reviewed preimage SHA256 d337a8acf661ba056c28556c78b05ebce70c22ba077cd78b01f11c8785ed3388. Current SHA256 d337a8acf661ba056c28556c78b05ebce70c22ba077cd78b01f11c8785ed3388.

### 1452 src/mvdm-host/wow32/wres16.c

src/mvdm-host/wow32/wres16.c

c895774373dc2408b5c172338f2b63a5c7d629f9c16451267516eadbb2dda2e0

ff2b952bf8abbf1a773fba1b4073b30e5f8efeaf

Complete 16-bit resource helpers and guest/module/resource conversion. XP admitted code retained; original excluded branch/line layout only.

Reviewed preimage SHA256 c895774373dc2408b5c172338f2b63a5c7d629f9c16451267516eadbb2dda2e0. Current SHA256 c895774373dc2408b5c172338f2b63a5c7d629f9c16451267516eadbb2dda2e0.

### 1453 src/mvdm-host/wow32/wres16.h

src/mvdm-host/wow32/wres16.h

9d66142d4a52406918cc94e2ca54914bde145f87fc73093c7e0bc87379eea235

82a2feee5ad89808b1b29a33199bd4a9a6fc84ef

Complete resource16 interface definitions; wres16.c consumers; XP text retained.

Reviewed preimage SHA256 9d66142d4a52406918cc94e2ca54914bde145f87fc73093c7e0bc87379eea235. Current SHA256 9d66142d4a52406918cc94e2ca54914bde145f87fc73093c7e0bc87379eea235.

### 1454 src/mvdm-host/wow32/wres32.c

src/mvdm-host/wow32/wres32.c

d45a23d87288953ac705b45329458b04cdac5db7faa8419054115574096dd20d

3f3e1b26814a8d48c6a3ca8ed88adb1278c6edeb

Complete Find/Load/Free/Unlock 32-bit resource thunks. Native module/resource ownership remains original APIENTRY contract; XP text unchanged.

Reviewed preimage SHA256 d45a23d87288953ac705b45329458b04cdac5db7faa8419054115574096dd20d. Current SHA256 d45a23d87288953ac705b45329458b04cdac5db7faa8419054115574096dd20d.

### 1455 src/mvdm-host/wow32/wres32.h

src/mvdm-host/wow32/wres32.h

72722f0de65fd551a35500e187d8166738279902fb4d0ceef5a62bc36a30f93f

50776a73ece541b7297dce65f1a887480d5bd67e

Complete resource32 prototypes; wres32.c consumer; XP text unchanged.

Reviewed preimage SHA256 72722f0de65fd551a35500e187d8166738279902fb4d0ceef5a62bc36a30f93f. Current SHA256 72722f0de65fd551a35500e187d8166738279902fb4d0ceef5a62bc36a30f93f.

### 1456 src/mvdm-host/wow32/wsdata.c

src/mvdm-host/wow32/wsdata.c

35bf3a9784b25ce6d9a8ca51f5a118931c745c67876ae69784ca52759f8dd061

df261b04df40de43605eb2479ad45bb5a18cab44

Complete winsock shared/async context implementation. Existing task serial/rundown, original critical-section and one original context list; six allocation failures and delayed/duplicate completion rollback covered by existing rundown fixture.

Reviewed preimage SHA256 35bf3a9784b25ce6d9a8ca51f5a118931c745c67876ae69784ca52759f8dd061. Current SHA256 35bf3a9784b25ce6d9a8ca51f5a118931c745c67876ae69784ca52759f8dd061.

### 1457 src/mvdm-host/wow32/wsdynmc.h

src/mvdm-host/wow32/wsdynmc.h

0f396c2569cc9c03187e39ca0d7d7dcae4bd0d69695dffe5f3f9c527457b5e9f

416613255bc5d281aef43c6bad628fc094c04e8c

Complete dynamic winsock provider typedefs/table. Actual WSACancelAsyncRequest ordinal37/signature and wsdata/wsext consumers match XP; no pointer-width conversion introduced.

Reviewed preimage SHA256 0f396c2569cc9c03187e39ca0d7d7dcae4bd0d69695dffe5f3f9c527457b5e9f. Current SHA256 0f396c2569cc9c03187e39ca0d7d7dcae4bd0d69695dffe5f3f9c527457b5e9f.

### 1458 src/mvdm-host/wow32/wsext.c

src/mvdm-host/wow32/wsext.c

316df4f902fa9357f99470c93d802321caeb60de3d24de5b509a1cea47a4cc8e

7d35fd95a3dad7c372362402a8fa11aa1ace0d80

Complete winsock task attach/detach and completion dispatch. Retire/cancel before TLS destruction; hold original context lock through conversion with finally release. Existing genuine cross-thread lifecycle evidence reused.

Reviewed preimage SHA256 316df4f902fa9357f99470c93d802321caeb60de3d24de5b509a1cea47a4cc8e. Current SHA256 316df4f902fa9357f99470c93d802321caeb60de3d24de5b509a1cea47a4cc8e.

### 1459 src/mvdm-host/wow32/wshell.c

src/mvdm-host/wow32/wshell.c

b9cea5c6df29f9d599818673781cc0f6b689ef6b7ca1a2819230f07f0e61718a

b4b322ec0b29f65fc9a1610aaa93bc470723cd39

Complete shell thunks. Two existing __cdecl DEM declarations match actual demlfn.c providers and x86 symbol evidence (P91), avoiding /Gz versus /Gd mismatch. Guest shell argument shapes retained.

Reviewed preimage SHA256 b9cea5c6df29f9d599818673781cc0f6b689ef6b7ca1a2819230f07f0e61718a. Current SHA256 b9cea5c6df29f9d599818673781cc0f6b689ef6b7ca1a2819230f07f0e61718a.

### 1460 src/mvdm-host/wow32/wshell.h

src/mvdm-host/wow32/wshell.h

0b088bb9933edca65b75c0bc9127d5baa2677a3ce47cc85b8cf6bb27d5860574

f6686808bde5611da87f54d9e1cff9dd4ed74e73

Complete shell thunk declarations and argument structures; wshell.c and wshtbl consumers retain original XP layouts.

Reviewed preimage SHA256 0b088bb9933edca65b75c0bc9127d5baa2677a3ce47cc85b8cf6bb27d5860574. Current SHA256 0b088bb9933edca65b75c0bc9127d5baa2677a3ce47cc85b8cf6bb27d5860574.

### 1461 src/mvdm-host/wow32/wshimdb.c

src/mvdm-host/wow32/wshimdb.c

65f105339c799a83bf03e046a23499dc208b8f73575955699707d7938256314e

504b8627248efc55352253c71ad8f99d35ef5a48

Complete shim database lookup/environment construction. P91 modern eight-argument APPHELP ABI, matching HeapAlloc/RtlDestroyEnvironment ownership, NT_SUCCESS guard and full-width conversion length retained; no new divergence.

Reviewed preimage SHA256 65f105339c799a83bf03e046a23499dc208b8f73575955699707d7938256314e. Current SHA256 65f105339c799a83bf03e046a23499dc208b8f73575955699707d7938256314e.

### 1462 src/mvdm-host/wow32/wshimdb.h

src/mvdm-host/wow32/wshimdb.h

4b536bd039067d92a191dd75a013d46bc622a709fdbd342fb3b5680bc62ef8b9

95aefb80068b6dfbd760d0c5bf7e5310a1d452b3

Complete shim database declarations; wshimdb.c/WOW task setup consumer; XP text unchanged.

Reviewed preimage SHA256 4b536bd039067d92a191dd75a013d46bc622a709fdbd342fb3b5680bc62ef8b9. Current SHA256 4b536bd039067d92a191dd75a013d46bc622a709fdbd342fb3b5680bc62ef8b9.

### 1463 src/mvdm-host/wow32/wshltbl.h

src/mvdm-host/wow32/wshltbl.h

befd173bf35c786b210924de13a262ba86de2c6226463c32b17da030e29099ab

9b38c4e9e22ec3bdcc9fd068bc9624c0fefac9d3

Complete shell ordinal table declaration form; selected release table bindings unchanged, original excluded debug-name form only.

Reviewed preimage SHA256 befd173bf35c786b210924de13a262ba86de2c6226463c32b17da030e29099ab. Current SHA256 befd173bf35c786b210924de13a262ba86de2c6226463c32b17da030e29099ab.

### 1464 src/mvdm-host/wow32/wshtbl2.h

src/mvdm-host/wow32/wshtbl2.h

4944e71d2b393cd388bf6538d1e92f35be1734d925e173adbecd7ac6b662fbc0

19d22de7a2efd84ae98553c2254f33f1b3c8fdb6

Complete shell ordinal/argument table; WS32Reg*, shell execution and icon consumers remain at original XP ordinals. Existing unimplemented entries are original, not new migration debt.

Reviewed preimage SHA256 4944e71d2b393cd388bf6538d1e92f35be1734d925e173adbecd7ac6b662fbc0. Current SHA256 4944e71d2b393cd388bf6538d1e92f35be1734d925e173adbecd7ac6b662fbc0.

### 1465 src/mvdm-host/wow32/wsman.c

src/mvdm-host/wow32/wsman.c

7f918f0c015380fe8404083498e00839744abfbe9386d215a634ec79b6005d94

b54fcf99eaa504bff8d5cbf9fcd6de64bf29d704

Complete sound manual thunk WS32DoBeep; native Beep provider and original shape retained.

Reviewed preimage SHA256 7f918f0c015380fe8404083498e00839744abfbe9386d215a634ec79b6005d94. Current SHA256 7f918f0c015380fe8404083498e00839744abfbe9386d215a634ec79b6005d94.

### 1466 src/mvdm-host/wow32/wsman.h

src/mvdm-host/wow32/wsman.h

bd5c676b2b3c7c44682be655d84af3ea52fcf7de76321a9174efa5a284779607

ac75608ab0eea3b71db1fbebd988bdea5d48bba5

Complete sound thunk declarations; wsman.c/wstbl consumer, XP unchanged.

Reviewed preimage SHA256 bd5c676b2b3c7c44682be655d84af3ea52fcf7de76321a9174efa5a284779607. Current SHA256 bd5c676b2b3c7c44682be655d84af3ea52fcf7de76321a9174efa5a284779607.

### 1467 src/mvdm-host/wow32/wsocktbl.h

src/mvdm-host/wow32/wsocktbl.h

e4eb4402016f3820b0bba355cf95bb85b4e24f92f1e000dae98089ec7647be9f

183ea8d80a5dae740240ee34f73fd571787a6b2f

Complete socket ordinal table; original FASTCALL bindings and guest argument byte sizes retained; selected release table unchanged.

Reviewed preimage SHA256 e4eb4402016f3820b0bba355cf95bb85b4e24f92f1e000dae98089ec7647be9f. Current SHA256 e4eb4402016f3820b0bba355cf95bb85b4e24f92f1e000dae98089ec7647be9f.

### 1468 src/mvdm-host/wow32/wspool.c

src/mvdm-host/wow32/wspool.c

3b2e2d476eca1c729b19696930dbad547238f8956fb2d3e417ca16346d9ed222

b1fe86fffaa8c60a42b547c48a8b2a8fe4b51c1e

Complete spool/job lifecycle. Existing P92 ClosePrinter on StartDoc and LocalAlloc16 failure retains LastError and avoids leaking a HANDLE unavailable to CloseJob. Existing 72-assertion fixture reused; no physical-printer claim.

Reviewed preimage SHA256 3b2e2d476eca1c729b19696930dbad547238f8956fb2d3e417ca16346d9ed222. Current SHA256 3b2e2d476eca1c729b19696930dbad547238f8956fb2d3e417ca16346d9ed222.

### 1469 src/mvdm-host/wow32/wspool.h

src/mvdm-host/wow32/wspool.h

61d9a75ec75c4e934c2e52c219c5d384335faa8f5f26282d4e7077489563cafa

d99beda2da5b14699b3a49665778235f6e3ec0cb

Complete spool definitions/prototypes; matching spool/job thunks and original guest carrier layout retained.

Reviewed preimage SHA256 61d9a75ec75c4e934c2e52c219c5d384335faa8f5f26282d4e7077489563cafa. Current SHA256 61d9a75ec75c4e934c2e52c219c5d384335faa8f5f26282d4e7077489563cafa.

### 1470 src/mvdm-host/wow32/wsraw.c

src/mvdm-host/wow32/wsraw.c

0d511f187bb4f46e20289073d9a17b5dc713fec609d9d9e6202637d3db73e22b

d59f227fd14c4dc71916091f6a4967da84e1bbd8

Complete raw socket conversion and alias helpers. Original WORD alias counter/wrap flag, sockaddr and receive thunk/unthunk lifecycle retained; XP text unchanged.

Reviewed preimage SHA256 0d511f187bb4f46e20289073d9a17b5dc713fec609d9d9e6202637d3db73e22b. Current SHA256 0d511f187bb4f46e20289073d9a17b5dc713fec609d9d9e6202637d3db73e22b.

### 1471 src/mvdm-host/wow32/wstbl.h

src/mvdm-host/wow32/wstbl.h

46bff14a04cb668a3cdebbd2c960a725677a60d051f4734243f2c976a75a2cc7

937cd0eeaaf472f4b1436192e5b8bdc111a7c5ca

Complete sound thunk table declaration form; release dispatch uses original WS32DoBeep; excluded debug form and mapping only.

Reviewed preimage SHA256 46bff14a04cb668a3cdebbd2c960a725677a60d051f4734243f2c976a75a2cc7. Current SHA256 46bff14a04cb668a3cdebbd2c960a725677a60d051f4734243f2c976a75a2cc7.

### 1472 src/mvdm-host/wow32/wstbl2.h

src/mvdm-host/wow32/wstbl2.h

ebe1da4d5a74c53e9bee5216374ad398c1b2a16b0442251e76b2eeaa93033de7

7cbde9a050652d129cf1e40fc6bf8d89185dd5ac

Complete original sound ordinal table. UNIMPLEMENTEDAPI entries and DoBeep entry are XP baseline, not newly omitted APIs.

Reviewed preimage SHA256 ebe1da4d5a74c53e9bee5216374ad398c1b2a16b0442251e76b2eeaa93033de7. Current SHA256 ebe1da4d5a74c53e9bee5216374ad398c1b2a16b0442251e76b2eeaa93033de7.

### 1473 src/mvdm-host/wow32/wstruc.c

src/mvdm-host/wow32/wstruc.c

fa45888b87be750fcb09a4b92d7087829e49b09a5be539801d2352f398c97080

50ef7f8ae8602aa1144ae837be9e0b24e6186db2

Complete structure/message conversion set. Existing P92 WM_COPYDATA routing, invocation-owned DDE rollback and successful plain/thread-message status retained; original LF_FACESIZE invariant preserved.

Reviewed preimage SHA256 fa45888b87be750fcb09a4b92d7087829e49b09a5be539801d2352f398c97080. Current SHA256 fa45888b87be750fcb09a4b92d7087829e49b09a5be539801d2352f398c97080.

### 1474 src/mvdm-host/wow32/wstruc.h

src/mvdm-host/wow32/wstruc.h

9cad399af2249457a570192bb3238701d6ada42b4d362436333bb9f8577cbe91

4d5cba151cbd9ef5d84176e43b835d92f36453ca

Complete structure conversion prototypes/macros/layout; consumers in message, class, clipboard and USER thunks retain original guest/native shape; excluded original branch only.

Reviewed preimage SHA256 9cad399af2249457a570192bb3238701d6ada42b4d362436333bb9f8577cbe91. Current SHA256 9cad399af2249457a570192bb3238701d6ada42b4d362436333bb9f8577cbe91.

### 1475 src/mvdm-host/wow32/wsubcls.c

src/mvdm-host/wow32/wsubcls.c

71e2b124537c479abf0cece5bddba8fde2c296c06dd326272bbf09ded50a7b2b

6b8da87fc07de8af729e4a11ed764d43b1920246

Complete subclass callback and WNDPROC conversion flow. Existing synchronous bridge and guest/native identity boundary checked with adjacent class/message evidence; no new required repair.

Reviewed preimage SHA256 71e2b124537c479abf0cece5bddba8fde2c296c06dd326272bbf09ded50a7b2b. Current SHA256 71e2b124537c479abf0cece5bddba8fde2c296c06dd326272bbf09ded50a7b2b.

### 1476 src/mvdm-host/wow32/wsubcls.h

src/mvdm-host/wow32/wsubcls.h

c3abf8365eadafd4ba2a46f7d227607a62412065904dc3ce77c5b935a47d6adb

cbbe82f57615388ce60ddad177b29b03997cfb80

Complete subclass declarations; wsubcls.c and class registration consumers, XP text unchanged.

Reviewed preimage SHA256 c3abf8365eadafd4ba2a46f7d227607a62412065904dc3ce77c5b935a47d6adb. Current SHA256 c3abf8365eadafd4ba2a46f7d227607a62412065904dc3ce77c5b935a47d6adb.

### 1477 src/mvdm-host/wow32/wthman.c

src/mvdm-host/wow32/wthman.c

109470b426c74865dc6fff04f8113c35a9be1716ad12937cf801b0b158af002f

5bd489e723c431296934955ca14184a9c553ce57

Complete manual toolhelp translation unit; original small unit retained, no invented host interface.

Reviewed preimage SHA256 109470b426c74865dc6fff04f8113c35a9be1716ad12937cf801b0b158af002f. Current SHA256 109470b426c74865dc6fff04f8113c35a9be1716ad12937cf801b0b158af002f.

### 1478 src/mvdm-host/wow32/wthman.h

src/mvdm-host/wow32/wthman.h

a0521703f726ff7c1d059a6378866395e9700cc9ddd1d842867d8da86f2f7f51

a9aa10bdd4907b23cfb666cd2113ebd4f7212cd8

Complete manual toolhelp declarations; original toolhelp table consumers; XP text unchanged.

Reviewed preimage SHA256 a0521703f726ff7c1d059a6378866395e9700cc9ddd1d842867d8da86f2f7f51. Current SHA256 a0521703f726ff7c1d059a6378866395e9700cc9ddd1d842867d8da86f2f7f51.

### 1479 src/mvdm-host/wow32/wthtbl.h

src/mvdm-host/wow32/wthtbl.h

ebadbe26b3b558d7289eb5e53f2e3c0dee1b4cafabb1f6618c84553b43472057

8ed69201d95bf0c5294f8008a5c623b230037a68

Complete toolhelp table declaration form; selected release dispatch unchanged; original excluded debug form and line mapping only.

Reviewed preimage SHA256 ebadbe26b3b558d7289eb5e53f2e3c0dee1b4cafabb1f6618c84553b43472057. Current SHA256 ebadbe26b3b558d7289eb5e53f2e3c0dee1b4cafabb1f6618c84553b43472057.

### 1480 src/mvdm-host/wow32/wthtbl2.h

src/mvdm-host/wow32/wthtbl2.h

96f031abaf4e136abe150e0e257e0c57e3291ec45f681ec27e2671456f8cce32

9201e6979d01c2c24ad3e99ba9099bb707770cca

Complete original toolhelp ordinal table. CLASSFIRST/CLASSNEXT unimplemented markers are original XP entries; no new callback/provider omission.

Reviewed preimage SHA256 96f031abaf4e136abe150e0e257e0c57e3291ec45f681ec27e2671456f8cce32. Current SHA256 96f031abaf4e136abe150e0e257e0c57e3291ec45f681ec27e2671456f8cce32.

### 1481 src/mvdm-host/wow32/wucaret.c

src/mvdm-host/wow32/wucaret.c

f0f238e0e8c6848b2fccb69b4d67cb738eddac07be38678a84d22e3a1b3f4cb1

694fca8a57d5063c6e711c864c6c19d7f21e5927

Complete caret Create/Destroy/GetBlink/GetPos/Hide/SetBlink/SetPos/Show FASTCALL thunks. Public native USER providers and guest coordinates remain XP; no new private state.

Reviewed preimage SHA256 f0f238e0e8c6848b2fccb69b4d67cb738eddac07be38678a84d22e3a1b3f4cb1. Current SHA256 f0f238e0e8c6848b2fccb69b4d67cb738eddac07be38678a84d22e3a1b3f4cb1.

### 1482 src/mvdm-host/wow32/wucaret.h

src/mvdm-host/wow32/wucaret.h

61b284fbcd2b3221e1f4083f77976d3ae6215e05cfc6e8dc9d2858dfc7a697d4

e2ccf8b24226a8bd5e4420377e9c9cd11fe934b6

Complete caret declarations and guest argument structures; wucaret.c and USER table consumers, XP unchanged.

Reviewed preimage SHA256 61b284fbcd2b3221e1f4083f77976d3ae6215e05cfc6e8dc9d2858dfc7a697d4. Current SHA256 61b284fbcd2b3221e1f4083f77976d3ae6215e05cfc6e8dc9d2858dfc7a697d4.

### 1483 src/mvdm-host/wow32/wuclass.c

src/mvdm-host/wow32/wuclass.c

3122206fe941729cbbf4f6809684fb0bc71ffc317fd0a4ea5a0197ee92c5ebdc

c88df15036340e81c74717c44d8a0f17d001a4ab

Complete class registration/get/set/enumeration. P93 guest/native procedure provenance maintained through B get/set API and original USER class slots; foreign native class replacement not inferred from high-word sentinel.

Reviewed preimage SHA256 3122206fe941729cbbf4f6809684fb0bc71ffc317fd0a4ea5a0197ee92c5ebdc. Current SHA256 3122206fe941729cbbf4f6809684fb0bc71ffc317fd0a4ea5a0197ee92c5ebdc.

### 1484 src/mvdm-host/wow32/wuclass.h

src/mvdm-host/wow32/wuclass.h

41c59ea708c4c23d24e31f61fa13261d50ecd5ae88c120b14c0abdeea23dc729

b87a1e2aa9a0d06f9cd6dbc4746becef25cc9412

Complete class thunk declarations/layout; wuclass.c and USER ordinal consumers, XP unchanged.

Reviewed preimage SHA256 41c59ea708c4c23d24e31f61fa13261d50ecd5ae88c120b14c0abdeea23dc729. Current SHA256 41c59ea708c4c23d24e31f61fa13261d50ecd5ae88c120b14c0abdeea23dc729.

### 1485 src/mvdm-host/wow32/wuclip.c

src/mvdm-host/wow32/wuclip.c

6395415f9d8a4856e8d6a854047bceabd340afb3da2ed9b6b690fdeec133bf76

2659506ee7be917625f0c5fd42a1441757f1b671

Complete clipboard open/close/conversion/publication. P94 HWND identity, successful-open epoch, delayed-render versus failure distinction, native acceptance ownership and original OLE descriptor conversion binding retained.

Reviewed preimage SHA256 6395415f9d8a4856e8d6a854047bceabd340afb3da2ed9b6b690fdeec133bf76. Current SHA256 6395415f9d8a4856e8d6a854047bceabd340afb3da2ed9b6b690fdeec133bf76.

### 1486 src/mvdm-host/wow32/wuclip.h

src/mvdm-host/wow32/wuclip.h

c8bf949357218dc61eeb543a495a55930e4fbc3d093caee16d1e7da82cb19ec7

2ae084a6d1c8cc03d44bc49906dd7a7b65a25cfd

Complete clipboard thunk declarations; wuclip.c and original USER dispatch consumers retain XP signatures/layout.

Reviewed preimage SHA256 c8bf949357218dc61eeb543a495a55930e4fbc3d093caee16d1e7da82cb19ec7. Current SHA256 c8bf949357218dc61eeb543a495a55930e4fbc3d093caee16d1e7da82cb19ec7.

### 1487 src/mvdm-host/wow32/wucomm.c

src/mvdm-host/wow32/wucomm.c

f1826cd4dd164182bb276a84d2a77f9d4374b808e7cb2162b3bd725a112aba95

8991b59ec06dcdb19ce08adcd32ba5199f8d4f97

Complete communication thunks, serial/event/timeout and buffer lifetimes. P95 restored selected XP body; only proved original DEBUG exclusions remain, no new runtime correction.

Reviewed preimage SHA256 f1826cd4dd164182bb276a84d2a77f9d4374b808e7cb2162b3bd725a112aba95. Current SHA256 f1826cd4dd164182bb276a84d2a77f9d4374b808e7cb2162b3bd725a112aba95.

### 1488 src/mvdm-host/wow32/wucomm.h

src/mvdm-host/wow32/wucomm.h

77a4550617c533558d5f05e68f4ef1a1cdb227f34c2c524dbbac3b57866d581f

f6b77b3671897057d4e2942c0eb53448582ccd87

Complete communication structure/prototypes/packing. P95 restored selected XP declarations and diagnostic layout; serial consumers retain original widths.

Reviewed preimage SHA256 77a4550617c533558d5f05e68f4ef1a1cdb227f34c2c524dbbac3b57866d581f. Current SHA256 77a4550617c533558d5f05e68f4ef1a1cdb227f34c2c524dbbac3b57866d581f.

### 1489 src/mvdm-host/wow32/wucursor.c

src/mvdm-host/wow32/wucursor.c

bf03facbb3174582bccabb98eeff6c637f5a660a1a4cdc1ba28790f6810cefa0

18227a24898962a7afb5dda3fffe9a90da45d118

Complete Clip/Create/Destroy/Set/Pos/Show/Load cursor FASTCALL paths. Public USER providers, guest bitmap conversion and native handle mapping unchanged from XP.

Reviewed preimage SHA256 bf03facbb3174582bccabb98eeff6c637f5a660a1a4cdc1ba28790f6810cefa0. Current SHA256 bf03facbb3174582bccabb98eeff6c637f5a660a1a4cdc1ba28790f6810cefa0.

### 1490 src/mvdm-host/wow32/wucursor.h

src/mvdm-host/wow32/wucursor.h

2ce6fe855d95119271ca7f0dee6d6c27e66706e0b046e0d9f45c75ca3369c4a6

9571e01f47952de73446133ce752d1f8b4fe3334

Complete cursor prototypes/argument layouts; wucursor.c and USER dispatch consumers, XP unchanged.

Reviewed preimage SHA256 2ce6fe855d95119271ca7f0dee6d6c27e66706e0b046e0d9f45c75ca3369c4a6. Current SHA256 2ce6fe855d95119271ca7f0dee6d6c27e66706e0b046e0d9f45c75ca3369c4a6.

### 1491 src/mvdm-host/wow32/wudlg.c

`src/mvdm-host/wow32/wudlg.c`

False

5/23

DialogBox native executable entrance encodes guest procedure through immutable B target copy; IsDialogMessage call-owned conversion has rejection and exception cleanup. Reuse S23 P95 exact-body controls and SOL Options. Unchanged; no new repair.

Reviewed preimage SHA256 e3e790745a50b3bfd2e8a72dad7b2c0752161038f8ecbf154ad784f354035cd3. Current SHA256 e3e790745a50b3bfd2e8a72dad7b2c0752161038f8ecbf154ad784f354035cd3.

### 1492 src/mvdm-host/wow32/wudlg.h

`src/mvdm-host/wow32/wudlg.h`

True

0/0

Exact XP dialog thunk declarations; consumed by precomp and original USER thunk table, matching PVDMFRAME/FASTCALL bodies. Unchanged; no new repair.

Reviewed preimage SHA256 d7b47f2b14a0fde451da8358ec931995ee3331c3f071b6d82bbdd9b10fc8fa5b. Current SHA256 d7b47f2b14a0fde451da8358ec931995ee3331c3f071b6d82bbdd9b10fc8fa5b.

### 1493 src/mvdm-host/wow32/wuhook.c

`src/mvdm-host/wow32/wuhook.c`

True

0/0

Exact XP hook installation, call-next, filtering and cleanup bodies. Native provider boundary remains in B; journal recording/playback is the explicitly approved unsupported boundary, not a missing migration repair. Unchanged; no new repair.

Reviewed preimage SHA256 3b7072d6376d762c46fb65e872d08936595390f2d42fbf5cf922c820e404a599. Current SHA256 3b7072d6376d762c46fb65e872d08936595390f2d42fbf5cf922c820e404a599.

### 1494 src/mvdm-host/wow32/wuhook.h

`src/mvdm-host/wow32/wuhook.h`

True

0/0

Exact XP hook structures and thunk declarations used by wuhook and USER table; no NT4 declaration substitution. Unchanged; no new repair.

Reviewed preimage SHA256 99ef9b4b77f9e504e7d23084af6c6c368842b2f24a9a6da19723beb81f5010d8. Current SHA256 99ef9b4b77f9e504e7d23084af6c6c368842b2f24a9a6da19723beb81f5010d8.

### 1495 src/mvdm-host/wow32/wulang.c

`src/mvdm-host/wow32/wulang.c`

True

0/0

Exact XP ANSI lower/upper, buffer, next/previous and character classification thunks; guest mapping flush/release and FE_SB branches retained. Unchanged; no new repair.

Reviewed preimage SHA256 3d464d907425520594e6d702bf323d70da5fd509679d3b1b639118b33093c7c4. Current SHA256 3d464d907425520594e6d702bf323d70da5fd509679d3b1b639118b33093c7c4.

### 1496 src/mvdm-host/wow32/wulang.h

`src/mvdm-host/wow32/wulang.h`

True

0/0

Exact XP language thunk declarations consumed by precomp and wutbl2 entries. Unchanged; no new repair.

Reviewed preimage SHA256 337139359245a70a9372472e4a9619239093bbec2daac7422daa75f998be6f34. Current SHA256 337139359245a70a9372472e4a9619239093bbec2daac7422daa75f998be6f34.

### 1497 src/mvdm-host/wow32/wuman.c

`src/mvdm-host/wow32/wuman.c`

False

5/22

NotifyWow publishes guest-visible shared-info/CSR-flag addresses rather than native pointers; public GetSystemInfo supplies application ceiling. Reuse P96 compile controls and actual CCPU page-domain evidence; do not treat diagnostic mapping as necessity. Unchanged; no new repair.

Reviewed preimage SHA256 f3abb6f1ae503c6153fe805d0bcd91b70e36f0fbe54abab8969e45858f7bdff5. Current SHA256 f3abb6f1ae503c6153fe805d0bcd91b70e36f0fbe54abab8969e45858f7bdff5.

### 1498 src/mvdm-host/wow32/wuman.h

`src/mvdm-host/wow32/wuman.h`

True

0/0

Exact XP USER initialization argument declarations paired with NotifyWow original guest protocol. Unchanged; no new repair.

Reviewed preimage SHA256 671bcc9f96f71f37e6c622573ce619e94457e766b5048d36c082fda1294c29e8. Current SHA256 671bcc9f96f71f37e6c622573ce619e94457e766b5048d36c082fda1294c29e8.

### 1499 src/mvdm-host/wow32/wumenu.c

`src/mvdm-host/wow32/wumenu.c`

True

0/0

Exact XP menu conversion/load/get/set/delete algorithms; WU32LoadMenu/Indirect actual production body also feeds existing lifecycle fixture, not a test-only replacement. Unchanged; no new repair.

Reviewed preimage SHA256 2d5fef4bde8b5050bd1749485343d2219e4f61ddce5baa934efe72992ba2f9a7. Current SHA256 2d5fef4bde8b5050bd1749485343d2219e4f61ddce5baa934efe72992ba2f9a7.

### 1500 src/mvdm-host/wow32/wumenu.h

`src/mvdm-host/wow32/wumenu.h`

True

0/0

Exact XP menu thunk declarations, table argument sizes and production implementations agree. Unchanged; no new repair.

Reviewed preimage SHA256 db01becd011168b3ccf6900c0fd67ec22c6a72b2be697457993641d60ab82e3c. Current SHA256 db01becd011168b3ccf6900c0fd67ec22c6a72b2be697457993641d60ab82e3c.

### 1501 src/mvdm-host/wow32/wumsg.c

`src/mvdm-host/wow32/wumsg.c`

False

32/138

Original message conversion retained; thread-local fWhoCalled, input-only finally cleanup, explicit success, Get/Peek DDE nesting and post acceptance ownership remain. Reuse P97 complete-file ownership/failure evidence, current wow32 capture/restore lines2968/2972. Unchanged; no new repair.

Reviewed preimage SHA256 8cd3603ab355463ded12196a95adfca807fa40c093846538589a5b4233d4452f. Current SHA256 8cd3603ab355463ded12196a95adfca807fa40c093846538589a5b4233d4452f.

### 1502 src/mvdm-host/wow32/wumsg.h

`src/mvdm-host/wow32/wumsg.h`

False

1/2

TLS declaration agrees with single actual fWhoCalled definition and nested thunk capture/restore; no additional state owner. Unchanged; no new repair.

Reviewed preimage SHA256 782c2f32cf45e7ce97d00672337633b5afa894c55de246681221d0cb6f607d07. Current SHA256 782c2f32cf45e7ce97d00672337633b5afa894c55de246681221d0cb6f607d07.

### 1503 src/mvdm-host/wow32/wuser.c

`src/mvdm-host/wow32/wuser.c`

False

2/11

Original USER operations including restored GetDC retained. Successful native SetSysColors publishes into separate guest SERVERINFO mapping; actual publisher bounds index and owns existing page domain. Reuse P98; its historical index25 test is historical and not the current XP colour capacity proof (S25 P1 owns that correction). Unchanged; no new repair.

Reviewed preimage SHA256 568ebb8689a33b0c858156c016c99b5c642a7800b4ed89e4e0bdd1a102348349. Current SHA256 568ebb8689a33b0c858156c016c99b5c642a7800b4ed89e4e0bdd1a102348349.

### 1504 src/mvdm-host/wow32/wuser.h

`src/mvdm-host/wow32/wuser.h`

True

0/0

Exact XP USER thunk declarations including SetSysColors used by wutbl2 ordinal entry232; no stale private brush layout here. Unchanged; no new repair.

Reviewed preimage SHA256 730c7ea5ece5da61f633a414e9dbf3048baf07b9429ccbc6ff52514c12b212bd. Current SHA256 730c7ea5ece5da61f633a414e9dbf3048baf07b9429ccbc6ff52514c12b212bd.

### 1505 src/mvdm-host/wow32/wuser31.c

`src/mvdm-host/wow32/wuser31.c`

False

0/0

Original selected SystemParametersInfo pre/post message conversion and Win31 USER thunks; only DEBUG exclusions differ. Reuse S23 user31 review. Unchanged; no new repair.

Reviewed preimage SHA256 2043293a6dff07c2d94b656f891df2fcc7d1c99bd2460d32bfbdb953bc503f3c. Current SHA256 2043293a6dff07c2d94b656f891df2fcc7d1c99bd2460d32bfbdb953bc503f3c.

### 1506 src/mvdm-host/wow32/wuser31.h

`src/mvdm-host/wow32/wuser31.h`

True

0/0

Exact XP Win31 argument/declaration surface paired with wuser31 and USER table. Unchanged; no new repair.

Reviewed preimage SHA256 30d421b9a19ac1663c94f2bd7a43f6e639eca1441238ad6c15dd9be6249f092a. Current SHA256 30d421b9a19ac1663c94f2bd7a43f6e639eca1441238ad6c15dd9be6249f092a.

### 1507 src/mvdm-host/wow32/wusercli.c

`src/mvdm-host/wow32/wusercli.c`

False

0/0

Original selected input state/client routines, including HACK32 selected GetKeyboardState path; only unsupported alternative exclusion differs. Reuse P100. Unchanged; no new repair.

Reviewed preimage SHA256 265b776dedce44f22f12031d3b666ccdc09667fa1b2f9301b1211b627cbbad88. Current SHA256 265b776dedce44f22f12031d3b666ccdc09667fa1b2f9301b1211b627cbbad88.

### 1508 src/mvdm-host/wow32/wusercli.h

`src/mvdm-host/wow32/wusercli.h`

True

0/0

Exact XP USER-client declaration surface consumed through precomp. Unchanged; no new repair.

Reviewed preimage SHA256 c063a4d51cd62dfcb7347f7b84b23f1e07b12b9e95a95f8f6086c703b1e0d6f5. Current SHA256 c063a4d51cd62dfcb7347f7b84b23f1e07b12b9e95a95f8f6086c703b1e0d6f5.

### 1509 src/mvdm-host/wow32/wutbl.h

`src/mvdm-host/wow32/wutbl.h`

False

0/0

Original USER thunk-table declarations selected; unsupported DEBUG_OR_WOWPROFILE declaration is excluded, no selected semantic diff. Unchanged; no new repair.

Reviewed preimage SHA256 a459ddf2fff86f1821873624253a473898b31f96956e6f1a64b873b573caea82. Current SHA256 a459ddf2fff86f1821873624253a473898b31f96956e6f1a64b873b573caea82.

### 1510 src/mvdm-host/wow32/wutbl2.h

`src/mvdm-host/wow32/wutbl2.h`

True

0/0

Exact XP USER ordinal table W32FUN records/argument sizes; actual bindings include SetTimer, hook setters and SetSysColors. Names do not imply separate implementation. Unchanged; no new repair.

Reviewed preimage SHA256 88ac7e266b9e381a72b8c419f9d07b9d642e0dc665061885901cd4d19aaca1c9. Current SHA256 88ac7e266b9e381a72b8c419f9d07b9d642e0dc665061885901cd4d19aaca1c9.

### 1511 src/mvdm-host/wow32/wutext.c

`src/mvdm-host/wow32/wutext.c`

True

0/0

Exact XP GetTabbedTextExtent/TabbedTextOut signed extent conversion and mapped tab array lifetime retained. Unchanged; no new repair.

Reviewed preimage SHA256 76329a0baa94e38959ac5d1277633248845d60a2d208e3a1bb09f7f36ee12af7. Current SHA256 76329a0baa94e38959ac5d1277633248845d60a2d208e3a1bb09f7f36ee12af7.

### 1512 src/mvdm-host/wow32/wutext.h

`src/mvdm-host/wow32/wutext.h`

True

0/0

Exact XP tabbed text declarations match original FASTCALL providers. Unchanged; no new repair.

Reviewed preimage SHA256 dceff97cbb1e97dcd620a8a6c9755458730c583e28c092eb14d8b2c1f76b1e1d. Current SHA256 dceff97cbb1e97dcd620a8a6c9755458730c583e28c092eb14d8b2c1f76b1e1d.

### 1513 src/mvdm-host/wow32/wutmr.c

`src/mvdm-host/wow32/wutmr.c`

True

0/0

Exact XP timer allocator/list/cancel/callback machinery. Common CallBack16 already acquires guest/runtime ownership; P100 removed unnecessary extra timer wrapper and verified ordinary/modal callbacks and nested fonts. Unchanged; no new repair.

Reviewed preimage SHA256 8cae5383bdea1b8590ba136759790b1f4279e522d8a2ab4bc13c87c8365cac4b. Current SHA256 8cae5383bdea1b8590ba136759790b1f4279e522d8a2ab4bc13c87c8365cac4b.

### 1514 src/mvdm-host/wow32/wutmr.h

`src/mvdm-host/wow32/wutmr.h`

True

0/0

Exact XP timer structures/prototypes used by original timer implementation; native callback helpers preserve original signatures. Unchanged; no new repair.

Reviewed preimage SHA256 0c63c8dc514769a26b2eda5ab24de3b53bcc3fee022e856c6fe970dfa51394e3. Current SHA256 0c63c8dc514769a26b2eda5ab24de3b53bcc3fee022e856c6fe970dfa51394e3.

### 1515 src/mvdm-host/wow32/wuwind.c

`src/mvdm-host/wow32/wuwind.c`

False

12/70

Window procedure identity carriers and SetWindowText acquisition/stable guest-key cleanup preserved. P101 full original control crashes typed-procedure cohort; original text control fails 3/55. Original GetWindowDC restored. No further S25 stale ABI found. Unchanged; no new repair.

Reviewed preimage SHA256 9cc2905cbcb3414da623f85796bc6312ee610b881ebea7f9e3bd09e13c403a2c. Current SHA256 9cc2905cbcb3414da623f85796bc6312ee610b881ebea7f9e3bd09e13c403a2c.

### 1516 src/mvdm-host/wow32/wuwind.h

`src/mvdm-host/wow32/wuwind.h`

True

0/0

Exact XP window thunk declarations paired with typed native/guest conversion implementations. Unchanged; no new repair.

Reviewed preimage SHA256 5f31260d267aa54c7ce506e4cbca7153a8ccfb3a8db9049bf87c9ff72a362b84. Current SHA256 5f31260d267aa54c7ce506e4cbca7153a8ccfb3a8db9049bf87c9ff72a362b84.

### 1517 src/mvdm-host/wow32/wwmman.c

`src/mvdm-host/wow32/wwmman.c`

True

0/0

Exact XP wifeman EUDC lead-byte-range implementation under FE_SB; this is not wave/MIDI playback merely because filename is wwmman. Preserve its original feature guard. Unchanged; no new repair.

Reviewed preimage SHA256 762c052dbe5d3ef660f8eed994a409aa444e09e55e9890ad7d896b0c9ed2de33. Current SHA256 762c052dbe5d3ef660f8eed994a409aa444e09e55e9890ad7d896b0c9ed2de33.

### 1518 src/mvdm-host/wow32/wwmman.h

`src/mvdm-host/wow32/wwmman.h`

True

0/0

Exact XP wifeman EUDC prototype under same feature selection. Unchanged; no new repair.

Reviewed preimage SHA256 45b430cc662e4d75f89341e75fa2ce3bdc8f642f09741a21db3249a0b2d4b339. Current SHA256 45b430cc662e4d75f89341e75fa2ce3bdc8f642f09741a21db3249a0b2d4b339.

### 1519 src/mvdm-host/wow32/wwmtbl2.h

`src/mvdm-host/wow32/wwmtbl2.h`

True

0/0

Exact XP WIFEMAN table under FE_SB, including ordinal66 EUDC and reserved slots; no independent multimedia scheduler. Unchanged; no new repair.

Reviewed preimage SHA256 abdaecfeb81e9226b5d74ae3a08f7d81d116e1f707b0fe87c853d7d3dd5735e1. Current SHA256 abdaecfeb81e9226b5d74ae3a08f7d81d116e1f707b0fe87c853d7d3dd5735e1.

### 1520 src/mvdm-host/wow32/wwstbl2.h

`src/mvdm-host/wow32/wwstbl2.h`

True

0/0

Exact XP Winsock ordinal table, socket/async/cancel/startup/cleanup argument sizes. Original providers are WWS32 functions, not this table; table introduces no ownership. Unchanged; no new repair.

Reviewed preimage SHA256 a9d444c88db8e8935a7e1fc57ad4ea2b52b5a8f471a896e82a65efb9aa47fddf. Current SHA256 a9d444c88db8e8935a7e1fc57ad4ea2b52b5a8f471a896e82a65efb9aa47fddf.

### 1521 src/mvdm-host/wow32/i386/callpr32.asm

`src/mvdm-host/wow32/i386/callpr32.asm`

True

0/0

Exact XP x86 WK32ICallProc32MakeCall assembly: copy DWORD argument bytes, call target and restore ESP even for mismatched calling convention. Product wow32 units.cmake selects DBG=0 and original callconv.inc; x86 only. Unchanged; no new repair.

Reviewed preimage SHA256 8c062eadb348d0fb4d2def85cefd2028282629ed6b8cb1901d056aaa09f69ba9. Current SHA256 8c062eadb348d0fb4d2def85cefd2028282629ed6b8cb1901d056aaa09f69ba9.

### 1522 src/mvdm-host/xms.486/xms.c

`src/mvdm-host/xms.486/xms.c`

True

0/0

Exact XP XMS initialization and suballocator callbacks. xmsMoveMemory is allocation relocation (physical extended storage), distinct from guest linear xmsMoveBlock; not a reason to duplicate the latter fix. Unchanged; no new repair.

Reviewed preimage SHA256 e58271ba9c36daae6600c923606b1b564bc8521b17c6418d1b1141269ef02663. Current SHA256 e58271ba9c36daae6600c923606b1b564bc8521b17c6418d1b1141269ef02663.

### 1523 src/mvdm-host/xms.486/xms.h

`src/mvdm-host/xms.486/xms.h`

False

0/0

Original selected XMS structures/operations; seven unsupported original alternatives excluded. Selected header is XP exact after exclusion (P102). Unchanged; no new repair.

Reviewed preimage SHA256 d84a57328255d6473a6524494c43b9edc23ef8efc97db67cdef9c913676d9aa1. Current SHA256 d84a57328255d6473a6524494c43b9edc23ef8efc97db67cdef9c913676d9aa1.

### 1524 src/mvdm-host/xms.486/xmsa20.c

`src/mvdm-host/xms.486/xmsa20.c`

False

0/0

Original selected SAS A20 enable/disable/query behavior; unsupported profiles excluded. P102 confirms selected-token identity. Unchanged; no new repair.

Reviewed preimage SHA256 12b58735f1344fed9966fbdc4e709c866e586a7aeb96bceec58c0cf79f64224f. Current SHA256 12b58735f1344fed9966fbdc4e709c866e586a7aeb96bceec58c0cf79f64224f.

### 1525 src/mvdm-host/xms.486/xmsblock.c

`src/mvdm-host/xms.486/xmsblock.c`

False

6/38

Zero allocation anchor matches immutable HIMEM AEMGotHandle; 12-byte descriptor read and data spans use checked SAS guest mapping, failure terminates with INVALID_ADDRESS. Original direction semantics and zero-count behavior retained. P102/S9 P11 actual allocation138/move8 and SAS evidence reused. Unchanged; no new repair.

Reviewed preimage SHA256 ccdad7b5731950d0f7792cb729b62bb3fc04f7c28adf0bfbf90bf7da1fb0d57a. Current SHA256 ccdad7b5731950d0f7792cb729b62bb3fc04f7c28adf0bfbf90bf7da1fb0d57a.

### 1526 src/mvdm-host/xms.486/xmsdisp.c

`src/mvdm-host/xms.486/xmsdisp.c`

False

0/0

Original XMS BOP dispatch table and function selection; only original DBG exclusions. No new BOP/signature. Unchanged; no new repair.

Reviewed preimage SHA256 813057499a6e2d67dfc8cb95aad952ef2e2b3eaeba72138e772baa6da3e54b13. Current SHA256 813057499a6e2d67dfc8cb95aad952ef2e2b3eaeba72138e772baa6da3e54b13.

### 1527 src/mvdm-host/xms.486/xmsmemr.c

`src/mvdm-host/xms.486/xmsmemr.c`

True

0/0

Exact XP SAS commit/decommit plus physical-storage relocation callback; xms.c installs callback into SAInitialize. It is not the guest linear descriptor path handled in xmsblock. Unchanged; no new repair.

Reviewed preimage SHA256 fdf8f92c698e1844737c8bef25e1c0ccfeac0b4be960754884932cce01e417f2. Current SHA256 fdf8f92c698e1844737c8bef25e1c0ccfeac0b4be960754884932cce01e417f2.

### 1528 src/mvdm-host/xms.486/xmsmisc.c

`src/mvdm-host/xms.486/xmsmisc.c`

True

0/0

Exact XP page-size, free extended memory and INT15 hook notification; CPU register output and SAS provider shapes unchanged. Unchanged; no new repair.

Reviewed preimage SHA256 b9f9bfba77ca86189a2248e07cd3172d2fb9a318de32d45c5fcf203412aa2763. Current SHA256 b9f9bfba77ca86189a2248e07cd3172d2fb9a318de32d45c5fcf203412aa2763.

### 1529 src/mvdm-host/xms.486/xmsumb.c

`src/mvdm-host/xms.486/xmsumb.c`

True

0/0

Exact XP UMB list insertion/request/release and notification callbacks. Original allocation owner remains suballocator, no native pointer width migration into a guest field introduced. Unchanged; no new repair.

Reviewed preimage SHA256 943acaebaa7e85870b94963ff51e7ef91722f958a562122d3d6875db493efbbd. Current SHA256 943acaebaa7e85870b94963ff51e7ef91722f958a562122d3d6875db493efbbd.

### 1530 src/non-mvdm/base/ntdll/csrutil.c

`src/non-mvdm/base/ntdll/csrutil.c`

False

5/240

XP capture allocator/capture strings/probe/timeouts retained. Pointer-sized alignment and local capture heap/public address ceiling are host boundary. Private CSR transport/process-ID bodies omitted; actual call uses B synchronous transport. Reuse S25 P8 x86/x64 3475 checks each and exact source; S26 minimizes omissions, not this S25 source review. Unchanged; no new repair.

Reviewed preimage SHA256 500341ae7191e537587f47fc4936b03cd2c7893767174a39aadcdbc3d2deb56a. Current SHA256 500341ae7191e537587f47fc4936b03cd2c7893767174a39aadcdbc3d2deb56a.

### 1531 src/non-mvdm/base/ntos/ex/probe.c

`src/non-mvdm/base/ntos/ex/probe.c`

False

2/5

XP ProbeForRead/Write selected body and _WIN64 branch retained; actual wow32 build is x86. B binding supplies current process ceiling, exceptions and 4KiB page size; kernel allocation pragma excluded. No incorrect 64-bit provider use inferred from unselected branch. Unchanged; no new repair.

Reviewed preimage SHA256 1105fc4a5baed4adb3d51a744b5ce53ee2cbc049d3e40672bbda94b7a9c1b41c. Current SHA256 1105fc4a5baed4adb3d51a744b5ce53ee2cbc049d3e40672bbda94b7a9c1b41c.

### 1532 src/non-mvdm/base/ntos/rtl/environ.c

`src/non-mvdm/base/ntos/rtl/environ.c`

False

1/1

XP Rtl environment algorithms retained; only kernel allocation pragma exclusion and line mapping. Callers use original virtual allocation/destruction and native process environment locking, not heap-free substitution. Unchanged; no new repair.

Reviewed preimage SHA256 ead01fedcf4869522d3e8337c9d410d762f14b132ac401546b1bff5bb3005be9. Current SHA256 ead01fedcf4869522d3e8337c9d410d762f14b132ac401546b1bff5bb3005be9.

### 1533 src/non-mvdm/base/ntos/rtl/error.c

`src/non-mvdm/base/ntos/rtl/error.c`

False

1/1

XP NTSTATUS/Win32-error mapping and last-error/last-status routines retained; only allocation pragma exclusion and mapping. Generated error.h chain retained; no custom translation table. Unchanged; no new repair.

Reviewed preimage SHA256 8b6ecce1e6dea7917dd483ff6ca5561c75c5a6fa2582e0f4b5502ed0b20bb7bd. Current SHA256 8b6ecce1e6dea7917dd483ff6ca5561c75c5a6fa2582e0f4b5502ed0b20bb7bd.

### 1534 src/non-mvdm/base/ntos/rtl/i386/largeint.asm

`src/non-mvdm/base/ntos/rtl/i386/largeint.asm`

True

0/0

Exact XP x86 large integer assembly; native x64 consumers use their selected alternative and do not execute x86 body. Unchanged; no new repair.

Reviewed preimage SHA256 11f53e6d4f6d23122674c1fcea3afeb3b718499f5c37d1280ed8932707156266. Current SHA256 11f53e6d4f6d23122674c1fcea3afeb3b718499f5c37d1280ed8932707156266.

### 1535 src/non-mvdm/base/ntos/rtl/i386/movemem.asm

`src/non-mvdm/base/ntos/rtl/i386/movemem.asm`

False

1/1

XP memory move/fill algorithms retained; MASM nokeyword sfence permits original macro definition under modern assembler. Original opcodes/algorithm retained; no altered public buffer contract. Unchanged; no new repair.

Reviewed preimage SHA256 2285b072e0e3e141c759e6a39b94a5edbb0a9bfd842052d4449f6e8eaa5faa94. Current SHA256 2285b072e0e3e141c759e6a39b94a5edbb0a9bfd842052d4449f6e8eaa5faa94.

### 1536 src/non-mvdm/base/win32/client/vdm.c

`src/non-mvdm/base/win32/client/vdm.c`

False

16/234

XP classifier, commands and environment profiles actually built separately; native x64 type acceptance already N004 repaired externally. Eight requests decode by XP symbolic ordinal and exact payload length; sync capture borrow/reply ownership checked P8/base-wire. Config package path and modern process parameters are explicit boundaries, not NT4 fields. Unchanged; no new repair.

Reviewed preimage SHA256 0b97c74e47758a475908a6f2a51c0f93a9a7dce234b188ce7a0f2b255f484104. Current SHA256 0b97c74e47758a475908a6f2a51c0f93a9a7dce234b188ce7a0f2b255f484104.

### 1537 src/non-mvdm/base/win32/client/vdm.h

`src/non-mvdm/base/win32/client/vdm.h`

True

0/0

Exact XP client declarations paired with vdm.c original configuration/classifier signatures. Unchanged; no new repair.

Reviewed preimage SHA256 ae6fbba6cc8a5f8e1932588d4fb69d765145bb1fc8d3c1d0dc2eba0cc927f411. Current SHA256 ae6fbba6cc8a5f8e1932588d4fb69d765145bb1fc8d3c1d0dc2eba0cc927f411.

### 1538 src/non-mvdm/base/win32/inc/base.h

`src/non-mvdm/base/win32/inc/base.h`

False

0/0

Exact selected XP BASE common declarations, DBG-only body excluded. No shadow old enum in this header. Unchanged; no new repair.

Reviewed preimage SHA256 55064aefd4d60ceabf3636ca5946504df05d0b36ff0d70a22c6d846022ab59da. Current SHA256 55064aefd4d60ceabf3636ca5946504df05d0b36ff0d70a22c6d846022ab59da.

### 1539 src/non-mvdm/base/win32/inc/basemsg.h

`src/non-mvdm/base/win32/inc/basemsg.h`

True

0/0

Exact XP BASE message enum/layout including ConsoleHandle, ULONG_PTR capacity through original CSR prefix and eight variable spans. N005 and S25 base-wire evidence cover actual projection rather than raw struct wire serialization. Unchanged; no new repair.

Reviewed preimage SHA256 b0975f20076cd944af8a79b9797592b7f627574881d320a098c7fbd822df0b46. Current SHA256 b0975f20076cd944af8a79b9797592b7f627574881d320a098c7fbd822df0b46.

### 1540 src/non-mvdm/base/win32/inc/basevdm.h

`src/non-mvdm/base/win32/inc/basevdm.h`

True

0/0

Exact XP VDM request flags, VDMINFO/startup and command limits; actual client/server/broker providers use symbolic values and preserve USHORT versus ULONG capacities (N005/base-wire). Unchanged; no new repair.

Reviewed preimage SHA256 011c2018e135bf533513c29acd5cab00956583f8d89710fce462707b638eac8b. Current SHA256 011c2018e135bf533513c29acd5cab00956583f8d89710fce462707b638eac8b.

### 1541 src/non-mvdm/base/win32/server/basesrv.h

N006 retained the XP BaseSrv declarations. The selected LPC ABI include and native binding replace the unavailable kernel aggregate; actual NTSRV/base_service uses the current layouts and bindings. No NT4 singleton layout remains.

Current SHA256 4f3be7647e029db4054744495a653dd0c429a18d255fbfc12116ee1ed35f80af; pinned XP blob 3026b6f8ea3b1ff542bae79250fd21c6402d9d52; byte match False. Existing non-error mirror residual: 2 points / 4 lines.

Reviewed preimage SHA256 4f3be7647e029db4054744495a653dd0c429a18d255fbfc12116ee1ed35f80af. Current SHA256 4f3be7647e029db4054744495a653dd0c429a18d255fbfc12116ee1ed35f80af.

### 1542 src/non-mvdm/base/win32/server/srvvdm.c

N006 and S25 base-wire review establish the XP SHAREDWOWRECORD sequence/desktop lookup, authenticated process binding and copied BASE transport. Current Get checks and clears ReenterCompletionPending and the native completion producer sets it; current management and base_service consume the C-owned sequence lookup. Keep the actual early-completion and standalone resource/impersonation boundaries. No new XP contract repair supported.

Current SHA256 a0755654cf76a21a577b7a75dc1695b6d2c53000f2a7f9fb861cb2cff80941f4; pinned XP blob c9ade98c7d96bee55bf094ee4fd116844e918893; byte match False. Existing non-error mirror residual: 13 points / 87 lines.

Reviewed preimage SHA256 a0755654cf76a21a577b7a75dc1695b6d2c53000f2a7f9fb861cb2cff80941f4. Current SHA256 a0755654cf76a21a577b7a75dc1695b6d2c53000f2a7f9fb861cb2cff80941f4.

### 1543 src/non-mvdm/base/win32/server/srvvdm.h

Consistent with srvvdm.c: the added pending bit is read and cleared by Get, initialized by zeroed original allocation and set by the completion producer; lookup declaration returns the XP shared WOW record, not a duplicate layout.

Current SHA256 7f8f02dc03dd08357477125c5242c439a2851cecbe27b2e875b5852f4fed4683; pinned XP blob f9e38f674a58fe2725d4febb2427ee40f2b47fd2; byte match False. Existing non-error mirror residual: 2 points / 4 lines.

Reviewed preimage SHA256 7f8f02dc03dd08357477125c5242c439a2851cecbe27b2e875b5852f4fed4683. Current SHA256 7f8f02dc03dd08357477125c5242c439a2851cecbe27b2e875b5852f4fed4683.

### 1544 src/non-mvdm/com/ole32/olethunk/olethk32/thoputil.cxx

N008 verified the six selected OLE functions, including XP ConvertObjDesc1632 clearing the output before attempting the 16-bit lock, and forward/reverse runtime descriptor roundtrip. Current provider and caller both use native THUNKINFO plus synchronous WOW access. The 22/3936 residual includes omitted unselected full OLE machinery and C compile boundaries. Preserve this result for S25 interface closure and leave mirror minimization to S26.

Current SHA256 dd5fee43e727cbc0bd2cdac4691e11ea25b5ddd9408e59a5e6edb7ed37d03205; pinned XP blob 685af99f8b30bdfb9c440e72aca4cf8b271e2e5e; byte match False. Existing non-error mirror residual: 22 points / 3936 lines.

Reviewed preimage SHA256 dd5fee43e727cbc0bd2cdac4691e11ea25b5ddd9408e59a5e6edb7ed37d03205. Current SHA256 dd5fee43e727cbc0bd2cdac4691e11ea25b5ddd9408e59a5e6edb7ed37d03205.

### 1545 src/non-mvdm/ds/inc/prefix.h

Original subsystem diagnostic prefixes consumed by Netlib and XACTSRV; no declaration or behavior mapping change.

Current SHA256 ae15c1fe09e6bb0d40540cfeb727ba65905c0f9b5bc0407b616f23158b837b4c; pinned XP blob 8753124cd9ebbf5f803e4a538aa9f9e64c119195; byte match True. Existing non-error mirror residual: 0 points / 0 lines.

Reviewed preimage SHA256 ae15c1fe09e6bb0d40540cfeb727ba65905c0f9b5bc0407b616f23158b837b4c. Current SHA256 ae15c1fe09e6bb0d40540cfeb727ba65905c0f9b5bc0407b616f23158b837b4c.

### 1546 src/non-mvdm/ds/netapi/inc/debuglib.h

Only the DBG branch is excluded. Retail IF_DEBUG is unchanged; remaining nonerror count is diagnostic-line directives, not a differing production API.

Current SHA256 6e1d821b304ac121f20d0b45a120c4458217a0f9d9dae0647a05a90bc92268ac; pinned XP blob d761ca152529b0e834db6be049acc7b311e6973b; byte match False. Existing non-error mirror residual: 2 points / 2 lines.

Reviewed preimage SHA256 6e1d821b304ac121f20d0b45a120c4458217a0f9d9dae0647a05a90bc92268ac. Current SHA256 6e1d821b304ac121f20d0b45a120c4458217a0f9d9dae0647a05a90bc92268ac.

### 1547 src/non-mvdm/ds/netapi/inc/rapdebug.h

Only the DBG branch is excluded; selected RAP DEBUG and IF_DEBUG macros preserve original retail behavior. Residual line mapping has no XP interface effect.

Current SHA256 ca24f7bbd5ece97e60140339ac953b380d65ad6c5a108694d60bb7e221d8e419; pinned XP blob 3c612a201e743ab11cc302518300ee31a61faa10; byte match False. Existing non-error mirror residual: 1 points / 1 lines.

Reviewed preimage SHA256 ca24f7bbd5ece97e60140339ac953b380d65ad6c5a108694d60bb7e221d8e419. Current SHA256 ca24f7bbd5ece97e60140339ac953b380d65ad6c5a108694d60bb7e221d8e419.

### 1548 src/non-mvdm/ds/netapi/inc/rapgtpt.h

XP RAP get/put helpers and descriptor access layouts are intact; consumed by the original RAP conversion sources. No pointer-layout substitution.

Current SHA256 229ab2614a48da0ea844b5caac869a19307bcc56e8e8374ee0052c6b8a9be114; pinned XP blob 4738616776dd870b745f2b4971bc814bc09e280e; byte match True. Existing non-error mirror residual: 0 points / 0 lines.

Reviewed preimage SHA256 229ab2614a48da0ea844b5caac869a19307bcc56e8e8374ee0052c6b8a9be114. Current SHA256 229ab2614a48da0ea844b5caac869a19307bcc56e8e8374ee0052c6b8a9be114.

### 1549 src/non-mvdm/ds/netapi/inc/strucinf.h

Original RAP structure and conversion declarations remain byte-exact and are consumed through original RAP headers and conversion functions.

Current SHA256 ab99d67d2aa38178838c6d793187668f89ae9ce43e5a5f4815487a7a59bb5534; pinned XP blob 49acb0601d3c98edc706cd98535237de0177155d; byte match True. Existing non-error mirror residual: 0 points / 0 lines.

Reviewed preimage SHA256 ab99d67d2aa38178838c6d793187668f89ae9ce43e5a5f4815487a7a59bb5534. Current SHA256 ab99d67d2aa38178838c6d793187668f89ae9ce43e5a5f4815487a7a59bb5534.

### 1550 src/non-mvdm/ds/netapi/inc/timelib.h

XP time_now DWORD return matches the selected Netlib time.c. The unused NT_INCLUDED kernel include arm is excluded; no stale time_t call contract.

Current SHA256 354fb29044c249d31c9712df3e848cdb904192e9e847806969a2ea99f6b5b295; pinned XP blob 9fe861b1ea0b76a876c659db86a9c307e94f811b; byte match False. Existing non-error mirror residual: 0 points / 0 lines.

Reviewed preimage SHA256 354fb29044c249d31c9712df3e848cdb904192e9e847806969a2ea99f6b5b295. Current SHA256 354fb29044c249d31c9712df3e848cdb904192e9e847806969a2ea99f6b5b295.

### 1551 src/non-mvdm/ds/netapi/netlib/allocstr.c

XP allocation and ANSI/Unicode conversion entries remain original. Verified N009 provider/import boundary; no obsolete allocation-wrapper consumer was present in the accepted closure.

Current SHA256 11d85eee506dd9a82667bc3a2caf677ce3d54aa7debaa9b69b4daa2bfa7684c5; pinned XP blob 5ec1b29a397782d52a7b34754a59d73bd08a2003; byte match True. Existing non-error mirror residual: 0 points / 0 lines.

Reviewed preimage SHA256 11d85eee506dd9a82667bc3a2caf677ce3d54aa7debaa9b69b4daa2bfa7684c5. Current SHA256 11d85eee506dd9a82667bc3a2caf677ce3d54aa7debaa9b69b4daa2bfa7684c5.

### 1552 src/non-mvdm/ds/netapi/netlib/copystr.c

XP string copies and OEM conversions remain original and use the selected NLS bindings. N009 distinguishes removed unused wrappers from supported conversion inputs.

Current SHA256 fe654406b1a0babee2ac96091d4c564fa5cdd605457a531d1c8bd03653593132; pinned XP blob 98110fa236ab22c77633e6517fe6beb7282964e7; byte match True. Existing non-error mirror residual: 0 points / 0 lines.

Reviewed preimage SHA256 fe654406b1a0babee2ac96091d4c564fa5cdd605457a531d1c8bd03653593132. Current SHA256 fe654406b1a0babee2ac96091d4c564fa5cdd605457a531d1c8bd03653593132.

### 1553 src/non-mvdm/ds/netapi/netlib/initoem.c

XP OEM initialization remains original; selected Netlib source provides its NLS table setup to the original conversion paths.

Current SHA256 b158a597512ce6210d7ba4df6e321625323db4bf35bac4f5fba37981e34bd102; pinned XP blob e65a0ec8aff26c1dc1fa4841f39ede678912117c; byte match True. Existing non-error mirror residual: 0 points / 0 lines.

Reviewed preimage SHA256 b158a597512ce6210d7ba4df6e321625323db4bf35bac4f5fba37981e34bd102. Current SHA256 b158a597512ce6210d7ba4df6e321625323db4bf35bac4f5fba37981e34bd102.

### 1554 src/non-mvdm/ds/netapi/netlib/memalloc.c

N009 kept the XP WIN32 allocation/free/reallocation path used by original RAP and XACTSRV. Raw diff shows original unselected CRT/debug and non-WIN32 branches substituted with exclusions and line mapping; no changed selected allocator API or duplicate provider.

Current SHA256 95fc0653b6eee31375f51acb7f9f3ff7d4da770d00d6d9b24ff93a8db8276778; pinned XP blob bbcc7aa896278aa000c78c3718f8c0793c2ab0ed; byte match False. Existing non-error mirror residual: 15 points / 19 lines.

Reviewed preimage SHA256 95fc0653b6eee31375f51acb7f9f3ff7d4da770d00d6d9b24ff93a8db8276778. Current SHA256 95fc0653b6eee31375f51acb7f9f3ff7d4da770d00d6d9b24ff93a8db8276778.

### 1555 src/non-mvdm/ds/netapi/netlib/midluser.c

Byte-exact XP MIDL allocation/free pair linked by the Netlib closure for retained enumeration routines, verified in N009. This is the original local provider, distinct from D-layer server RPC allocation.

Current SHA256 6e1d2bb8435b2e5f7eaf8befe0787047164aba6fa2cfe2d7fc914eda773b4d9c; pinned XP blob 1572edd3601e118226951ce7282bbecf407d66c5; byte match True. Existing non-error mirror residual: 0 points / 0 lines.

Reviewed preimage SHA256 6e1d2bb8435b2e5f7eaf8befe0787047164aba6fa2cfe2d7fc914eda773b4d9c. Current SHA256 6e1d2bb8435b2e5f7eaf8befe0787047164aba6fa2cfe2d7fc914eda773b4d9c.

### 1556 src/non-mvdm/ds/netapi/netlib/ntstatus.c

ds/netapi/netlib/ntstatus.c

NetpNtStatusToApiStatus, actual vrnetapi consumer; XP selected mapping unchanged, DBG print excluded.

Reviewed preimage SHA256 73cbb55e5a125ec1ef726fa704269508b47898e028e9d3dce4089bbd8aff090b. Current SHA256 73cbb55e5a125ec1ef726fa704269508b47898e028e9d3dce4089bbd8aff090b.

### 1557 src/non-mvdm/ds/netapi/netlib/packstr.c

ds/netapi/netlib/packstr.c

Original Netp string/data packing primitives used by network conversions; N009 exact-body packstr acceptance reused.

Reviewed preimage SHA256 714b9a6fbd56bb6492ce0b1baf170de14cf6586ef9ca845cfac7285b13962d5d. Current SHA256 714b9a6fbd56bb6492ce0b1baf170de14cf6586ef9ca845cfac7285b13962d5d.

### 1558 src/non-mvdm/ds/netapi/netlib/svcinfo.c

ds/netapi/netlib/svcinfo.c

Original NetpServiceStructureInfo descriptor/fixed/variable size outputs consumed by service conversion.

Reviewed preimage SHA256 a442514c2ffce9d2f6c46ea8af6817a376a703434d209d01778b364cdda70014. Current SHA256 a442514c2ffce9d2f6c46ea8af6817a376a703434d209d01778b364cdda70014.

### 1559 src/non-mvdm/ds/netapi/netlib/time.c

ds/netapi/netlib/time.c

Original network GMT/local/system time and format conversion; provider timezone.c unchanged.

Reviewed preimage SHA256 9df6c7c7d832e0b589e05aca97b33f49aed36af6691286c4332b0dc00361581c. Current SHA256 9df6c7c7d832e0b589e05aca97b33f49aed36af6691286c4332b0dc00361581c.

### 1560 src/non-mvdm/ds/netapi/netlib/timezone.c

ds/netapi/netlib/timezone.c

Original NetpLocalTimeZoneOffset using RtlQueryTimeZoneInformation; no altered units/sign ABI.

Reviewed preimage SHA256 7ae51fdb00dcfbbfa8334bd2a7830cde309e6d5c6259451c1eb3e303bde249e2. Current SHA256 7ae51fdb00dcfbbfa8334bd2a7830cde309e6d5c6259451c1eb3e303bde249e2.

### 1561 src/non-mvdm/ds/netapi/netlib/xlatesvc.c

ds/netapi/netlib/xlatesvc.c

Original service-name/array conversion and allocation ownership; service structure helper retained.

Reviewed preimage SHA256 ffea5c6a324ce7c067a94b653e409468c1cd89d6f352a3fd28be1c68cf9e701e. Current SHA256 ffea5c6a324ce7c067a94b653e409468c1cd89d6f352a3fd28be1c68cf9e701e.

### 1562 src/non-mvdm/ds/netapi/rap/ascii.c

ds/netapi/rap/ascii.c

Original RapAsciiToDecimal descriptor parsing.

Reviewed preimage SHA256 637c5acf3e90a5a42baee61f50f9e1c5fb342dff1e3fb785c06246810fb4119b. Current SHA256 637c5acf3e90a5a42baee61f50f9e1c5fb342dff1e3fb785c06246810fb4119b.

### 1563 src/non-mvdm/ds/netapi/rap/auxdata.c

ds/netapi/rap/auxdata.c

Original RapAuxDataCountOffset/RapAuxDataCount used by RAP conversion.

Reviewed preimage SHA256 22cfc6d1104dc7300737b220ffdb3cd62d94b473b293f9fe1286a756dadbf25a. Current SHA256 22cfc6d1104dc7300737b220ffdb3cd62d94b473b293f9fe1286a756dadbf25a.

### 1564 src/non-mvdm/ds/netapi/rap/convert.c

ds/netapi/rap/convert.c

Original RapConvertSingleEntryEx and wrapper; descriptor counts, pointer offsets and buffers retain XP implementation.

Reviewed preimage SHA256 814bac7a170291ed9a98084ec47eff29c97fe30227378e830fc3ed233595a790. Current SHA256 814bac7a170291ed9a98084ec47eff29c97fe30227378e830fc3ed233595a790.

### 1565 src/non-mvdm/ds/netapi/rap/examine.c

ds/netapi/rap/examine.c

Original RapExamineDescriptor computes selected structure/field sizing for XACTSRV.

Reviewed preimage SHA256 532c17d8c1ed871150b9e00dd596da56732e1a10d6b4c39f93d034117f7e8d07. Current SHA256 532c17d8c1ed871150b9e00dd596da56732e1a10d6b4c39f93d034117f7e8d07.

### 1566 src/non-mvdm/ds/netapi/rap/parmnum.c

ds/netapi/rap/parmnum.c

Original RapParmNumDescriptor; no ported NT4 replacement.

Reviewed preimage SHA256 459fb297d42338168e6d9c318e8514be97074890ec42384af125cacc42a61234. Current SHA256 459fb297d42338168e6d9c318e8514be97074890ec42384af125cacc42a61234.

### 1567 src/non-mvdm/ds/netapi/rap/pointer.c

ds/netapi/rap/pointer.c

Original RapLastPointerOffset, conversion helper.

Reviewed preimage SHA256 35182db56f90692a940e74e01acd959ebde755967c01e2685bd8389eff6cbee8. Current SHA256 35182db56f90692a940e74e01acd959ebde755967c01e2685bd8389eff6cbee8.

### 1568 src/non-mvdm/ds/netapi/rap/strucsiz.c

ds/netapi/rap/strucsiz.c

Original RapStructureSize. Shared RAP descriptors remain authoritative.

Reviewed preimage SHA256 31c6dd72fdbf152c906115ac6ce91253f0a24d7b5d96d43a92fe058addd8c5dd. Current SHA256 31c6dd72fdbf152c906115ac6ce91253f0a24d7b5d96d43a92fe058addd8c5dd.

### 1569 src/non-mvdm/ds/netapi/xactsrv/apimsg.c

ds/netapi/xactsrv/apimsg.c

Original selected Unicode message conversion and NetMessageBufferSend; vrnetapi calls with null client transport. ANSI alternative explicitly excluded.

Reviewed preimage SHA256 e8abb70ccfba196ec6989a7774895e0a7d27e350b7aa3fb7384200990c0d21a4. Current SHA256 e8abb70ccfba196ec6989a7774895e0a7d27e350b7aa3fb7384200990c0d21a4.

### 1570 src/non-mvdm/ds/netapi/xactsrv/apisrv.c

ds/netapi/xactsrv/apisrv.c

Original Enum2/native NetServerEnum and conversion/SEH cleanup. Private browser import is explicit unsupported adapter; missing NetServerEnumEx@36 is evidenced for omitted Enum3. See E2.

Reviewed preimage SHA256 8b7bc5b9d16ecdbf83b0487391988e395353fa654bc1fc334b0568eaa9b978ed. Current SHA256 8b7bc5b9d16ecdbf83b0487391988e395353fa654bc1fc334b0568eaa9b978ed.

### 1571 src/non-mvdm/ds/netapi/xactsrv/apisvc.c

ds/netapi/xactsrv/apisvc.c

Original Unicode service translation/control; vrnetapi calls XsNetServiceControl. ANSI alternative excluded.

Reviewed preimage SHA256 3bc1aaed88b275290513db5137f96c944ffa08503340cd311091a784083a3923. Current SHA256 3bc1aaed88b275290513db5137f96c944ffa08503340cd311091a784083a3923.

### 1572 src/non-mvdm/ds/netapi/xactsrv/apiuse.c

ds/netapi/xactsrv/apiuse.c

Original use add/delete/enum/get conversion, native buffers and cleanup; actual vrnetapi consumers.

Reviewed preimage SHA256 20a08931f23cdcd5bfd2c024b0b0a15656487c2ed6197cb7a39a43369930bb46. Current SHA256 20a08931f23cdcd5bfd2c024b0b0a15656487c2ed6197cb7a39a43369930bb46.

### 1573 src/non-mvdm/ds/netapi/xactsrv/apiwksta.c

ds/netapi/xactsrv/apiwksta.c

Original workstation information conversion; vrnetapi guest output consumes its converted descriptor.

Reviewed preimage SHA256 1bb55b4d1eefdd7d8ce53114f03d6c472901a66a9a08970a6ca46f3b388289e5. Current SHA256 1bb55b4d1eefdd7d8ce53114f03d6c472901a66a9a08970a6ca46f3b388289e5.

### 1574 src/non-mvdm/ds/netapi/xactsrv/wkstadef.h

ds/netapi/xactsrv/wkstadef.h

Original workstation defaults used by apiwksta, unchanged.

Reviewed preimage SHA256 04eb54dd5d23b96880d5e5f3e5bc5898a76e60bf041a3f6c7e33148e2f1029c1. Current SHA256 04eb54dd5d23b96880d5e5f3e5bc5898a76e60bf041a3f6c7e33148e2f1029c1.

### 1575 src/non-mvdm/ds/netapi/xactsrv/xactsrvp.h

ds/netapi/xactsrv/xactsrvp.h

Selected private precompiled closure; omission of smb.h/smbtrans.h/srvfsctl.h/ntmsv1_0.h/XactSrv2.h is not an observed selected ABI failure. Individual include restorability must be handled in S26, not blanket approved here.

Reviewed preimage SHA256 a9b65419ce1aef68b0c2f6870053a5b506b9a91f7606a71f4cadc19205a55aa2. Current SHA256 a9b65419ce1aef68b0c2f6870053a5b506b9a91f7606a71f4cadc19205a55aa2.

### 1576 src/non-mvdm/ds/netapi/xactsrv/xsconst.h

ds/netapi/xactsrv/xsconst.h

Original conversion constants.

Reviewed preimage SHA256 b98c5562ededc08481b1501862841cfd88fb5b20a03dbb73f56d57eefd8cb643. Current SHA256 b98c5562ededc08481b1501862841cfd88fb5b20a03dbb73f56d57eefd8cb643.

### 1577 src/non-mvdm/ds/netapi/xactsrv/xsdebug.h

ds/netapi/xactsrv/xsdebug.h

Original debug macros/declarations; release profile active.

Reviewed preimage SHA256 b36ffb05dd4cd48b11ede8746a37def3803c1212a840ea8025a0abe5561c2f53. Current SHA256 b36ffb05dd4cd48b11ede8746a37def3803c1212a840ea8025a0abe5561c2f53.

### 1578 src/non-mvdm/ds/netapi/xactsrv/xsdef16.h

ds/netapi/xactsrv/xsdef16.h

Original wire/16-bit definitions consumed through XactSrvP.

Reviewed preimage SHA256 fd086b2485101c04626219f950afd37b008abf612723bba6b8254c1eb302b6ca. Current SHA256 fd086b2485101c04626219f950afd37b008abf612723bba6b8254c1eb302b6ca.

### 1579 src/non-mvdm/ds/netapi/xactsrv/xsparm16.h

ds/netapi/xactsrv/xsparm16.h

Original 16-bit API parameter shapes shared by redirector/converters.

Reviewed preimage SHA256 540b16227373fd6771a0bdab32f91527d681f338e808d61df95aeaabb83b4817. Current SHA256 540b16227373fd6771a0bdab32f91527d681f338e808d61df95aeaabb83b4817.

### 1580 src/non-mvdm/ds/netapi/xactsrv/xsprocsp.h

ds/netapi/xactsrv/xsprocsp.h

Original private conversion declarations; matches implementation.

Reviewed preimage SHA256 28b2395f9dfdfb9876a154bb7df14a233348e679e60c7ec37befa4a453ba8f92. Current SHA256 28b2395f9dfdfb9876a154bb7df14a233348e679e60c7ec37befa4a453ba8f92.

### 1581 src/non-mvdm/ds/netapi/xactsrv/xssubs.c

ds/netapi/xactsrv/xssubs.c

Original XACTSRV sizing/packing/common conversion helpers; no hand-copied competing algorithms.

Reviewed preimage SHA256 10462916f2525371efbf2a4807a28bd4555625734f9692bb0e6ce6dc5bcf1fa8. Current SHA256 10462916f2525371efbf2a4807a28bd4555625734f9692bb0e6ce6dc5bcf1fa8.

### 1582 src/non-mvdm/ds/netapi/xactsrv/xsunicod.c

ds/netapi/xactsrv/xsunicod.c

Original Unicode/string allocation conversion; matching NetpMemoryFree ownership.

Reviewed preimage SHA256 b060b00f2559331a1cc735d7a13e3b83543352705da9225e062efcc6657c67d0. Current SHA256 b060b00f2559331a1cc735d7a13e3b83543352705da9225e062efcc6657c67d0.

### 1583 src/non-mvdm/ds/netapi/xactsrv/xsunicod.h

ds/netapi/xactsrv/xsunicod.h

Selected Unicode macros/prototypes match implementation; ANSI alternative excluded.

Reviewed preimage SHA256 6153effe116ea4aaaa014ed85536d0dcd2b94593c6084c52b99f2f58dc10881c. Current SHA256 6153effe116ea4aaaa014ed85536d0dcd2b94593c6084c52b99f2f58dc10881c.

### 1584 src/non-mvdm/public/ddk/inc/ntddbeep.h

public/ddk/inc/ntddbeep.h

Original C IOCTL beep contract, nt_sound consumer. C++ linkage branch excluded.

Reviewed preimage SHA256 cf11d25081d3291fc742d36d99ca65636a70828ca761f4a5c7d38115df4476b5. Current SHA256 cf11d25081d3291fc742d36d99ca65636a70828ca761f4a5c7d38115df4476b5.

### 1585 src/non-mvdm/public/ddk/inc/ntddkbd.h

public/ddk/inc/ntddkbd.h

Original C keyboard structures/IOCTLs consumed by nt_input/nt_event and USER kernel headers; C++/missing-FAR branches excluded.

Reviewed preimage SHA256 f0b26fff6c55fe19ef672b9e4d8313c9f95b3c2363e865a2a44a3c6651036128. Current SHA256 f0b26fff6c55fe19ef672b9e4d8313c9f95b3c2363e865a2a44a3c6651036128.

### 1586 src/non-mvdm/public/ddk/inc/ntddser.h

public/ddk/inc/ntddser.h

Original selected serial IOCTL/layout contracts for nt_com/nt_ntfun/wucomm; C++ and alternate FAR branches excluded.

Reviewed preimage SHA256 50af5d35b157f91d2d9ee6ce357515e479b276a904fa3928e890ab08568a331b. Current SHA256 50af5d35b157f91d2d9ee6ce357515e479b276a904fa3928e890ab08568a331b.

### 1587 src/non-mvdm/public/ddk/inc/ntddvdeo.h

public/ddk/inc/ntddvdeo.h

Original selected video/device layouts used by config/nt_event/nt_mouse/nt_det; existing wincon provides COORD/CHAR_INFO, alternate declaration branch excluded.

Reviewed preimage SHA256 60b874fd59de468e51ab2ce862ef0b74fa6d2d57dd2b3d3863425574190698af. Current SHA256 60b874fd59de468e51ab2ce862ef0b74fa6d2d57dd2b3d3863425574190698af.

### 1588 src/non-mvdm/public/internal/base/inc/ntddvdm.h

public/internal/base/inc/ntddvdm.h

Original VDM printer IOCTL definitions consumed by nt_lpt.

Reviewed preimage SHA256 80632e1f59e55d749fd7ed17f32632835364937cee329b792bb85e154e67eba3. Current SHA256 80632e1f59e55d749fd7ed17f32632835364937cee329b792bb85e154e67eba3.

### 1589 src/non-mvdm/public/internal/base/inc/pmvdm.h

public/internal/base/inc/pmvdm.h

Original configuration mapping declaration/constants, config.c consumer.

Reviewed preimage SHA256 6116e216def2a5692c54fff133a5aae727acfc4bca22fbbb235ff6e7c4350e89. Current SHA256 6116e216def2a5692c54fff133a5aae727acfc4bca22fbbb235ff6e7c4350e89.

### 1590 src/non-mvdm/public/internal/base/inc/smbgtpt.h

public/internal/base/inc/smbgtpt.h

Selected XP unaligned read/write/date/time macros unchanged; alternate bytewise/debug profiles excluded. Actual XACTSRV consumers retain widths.

Reviewed preimage SHA256 77eb087103b111350efac2120eba7eacff78c5e724cbfda2a8ea25a886d0f156. Current SHA256 77eb087103b111350efac2120eba7eacff78c5e724cbfda2a8ea25a886d0f156.

### 1591 src/non-mvdm/public/internal/base/inc/smbmacro.h

public/internal/base/inc/smbmacro.h

Selected original SMB layout/alignment macros; unused architecture branch excluded.

Reviewed preimage SHA256 41d653e9d58ad1990e7f5bd12358c36b3de5fbbecac796f489a0a5a0f973278a. Current SHA256 41d653e9d58ad1990e7f5bd12358c36b3de5fbbecac796f489a0a5a0f973278a.

### 1592 src/non-mvdm/public/internal/base/inc/smbtypes.h

public/internal/base/inc/smbtypes.h

Original selected SMB unaligned scalar/date/time definitions; debug/alternate alignment branches excluded.

Reviewed preimage SHA256 7fdde5cc51a714fc87dff91e1bf1328d49265586276d6cb77287253187867654. Current SHA256 7fdde5cc51a714fc87dff91e1bf1328d49265586276d6cb77287253187867654.

### 1593 src/non-mvdm/public/internal/base/inc/status.h

public/internal/base/inc/status.h

Original internal status macros used by XACTSRV/native header closure; no new contract difference.

Reviewed preimage SHA256 af4af274f3b7d981bc21741ed8942ffcab6b28e3f65a2b686158cad3a4baf151. Current SHA256 af4af274f3b7d981bc21741ed8942ffcab6b28e3f65a2b686158cad3a4baf151.

### 1594 src/non-mvdm/public/internal/base/inc/sxsapi.h

public/internal/base/inc/sxsapi.h

Complete original XP SxS declarations; no reason to delete uncalled declarations. Actual implementation is not claimed by header presence.

Reviewed preimage SHA256 a904d2c261ffb84360810a0bd6ddc09e5deb9547eda0f24fb272be2a8c3dbc0c. Current SHA256 a904d2c261ffb84360810a0bd6ddc09e5deb9547eda0f24fb272be2a8c3dbc0c.

### 1595 src/non-mvdm/public/internal/base/inc/sxsapi_guids.h

public/internal/base/inc/sxsapi_guids.h

Original GUID definitions included by sxsapi.h.

Reviewed preimage SHA256 871ea02532f5043247781edae96875df738535d80d741be1d239fcf6e0180d82. Current SHA256 871ea02532f5043247781edae96875df738535d80d741be1d239fcf6e0180d82.

### 1596 src/non-mvdm/public/internal/base/inc/vdm.h

public/internal/base/inc/vdm.h

Original selected service enum/state layouts; local NtVdmControl declaration has no DLL-import binding and _X86_ guards select private architecture definitions. Actual software CPU providers override fixed-memory pointer appropriately. E3.

Reviewed preimage SHA256 df37dbf68c6cc2cb564d0187a7d1a009933de71213a68149f816efdddf6f139e. Current SHA256 df37dbf68c6cc2cb564d0187a7d1a009933de71213a68149f816efdddf6f139e.

### 1597 src/non-mvdm/public/internal/base/inc/vdmapi.h

public/internal/base/inc/vdmapi.h

Original XP BASE/VDM entry declarations shared by Run16/common/ntsrv/COMMAND/worker; no NT4 signature drift found.

Reviewed preimage SHA256 392703523d32ef405bdf938d2f7e92b26b737284409bfa42065820b2b27645b5. Current SHA256 392703523d32ef405bdf938d2f7e92b26b737284409bfa42065820b2b27645b5.

### 1598 src/non-mvdm/public/internal/base/inc/winnlsp.h

public/internal/base/inc/winnlsp.h

Original private NLS declarations included by basesrv.h.

Reviewed preimage SHA256 1aac1da124c3092c6f91927a8afdf65360d4b210c1cf10c2fff7d9f85f571f3e. Current SHA256 1aac1da124c3092c6f91927a8afdf65360d4b210c1cf10c2fff7d9f85f571f3e.

### 1599 src/non-mvdm/public/internal/base/inc/wowcmndg.h

public/internal/base/inc/wowcmndg.h

Original XP common-dialog WOW flags/structure operation tags; wcommdlg consumer.

Reviewed preimage SHA256 e51b3356ef48bbee96f0c0de4849a3ec24d5839f52b228c1d333f8704814f10a. Current SHA256 e51b3356ef48bbee96f0c0de4849a3ec24d5839f52b228c1d333f8704814f10a.

### 1600 src/non-mvdm/public/internal/base/inc/wowshlp.h

public/internal/base/inc/wowshlp.h

XP three-argument shell callback plus original explicitly named NT4 type retained; current wshell/wstruc consumer and N019 actual callback evidence. Not legacy debt just because NT4 type exists.

Reviewed preimage SHA256 301f09d44d550f9b36315e67915a8d465c16bd820a20c77539120f601467f633. Current SHA256 301f09d44d550f9b36315e67915a8d465c16bd820a20c77539120f601467f633.

### 1601 src/non-mvdm/public/internal/ds/inc/crypt.h

public/internal/ds/inc/crypt.h

Original LANMAN cryptographic declarations used by vrnetapi password-set boundary; unchanged interface.

Reviewed preimage SHA256 55606d1166d1416bc1ca178cd722e26dd57d32357d13c431fb8fac55038903cc. Current SHA256 55606d1166d1416bc1ca178cd722e26dd57d32357d13c431fb8fac55038903cc.

### 1602 src/non-mvdm/public/internal/ds/inc/netdebug.h

public/internal/ds/inc/netdebug.h

Original selected release no-op diagnostics retained; debug/CDEBUG/C++ alternatives excluded. S26 owns line/format residual minimization.

Reviewed preimage SHA256 85e474b4cb7ed39ff2e9f0765390d66249001e4229a7a655f576febf50b84dfa. Current SHA256 85e474b4cb7ed39ff2e9f0765390d66249001e4229a7a655f576febf50b84dfa.

### 1603 src/non-mvdm/public/internal/ds/inc/netlib.h

public/internal/ds/inc/netlib.h

Original selected memory/string/service helpers and declarations, matching Netlib implementations; debug/lint/C++ alternatives excluded.

Reviewed preimage SHA256 19cdbc81385a1f045c42b65eb7ae34d8c350dd6ae56378538d9828a55a72e9cc. Current SHA256 19cdbc81385a1f045c42b65eb7ae34d8c350dd6ae56378538d9828a55a72e9cc.

### 1604 src/non-mvdm/public/internal/ds/inc/netlibnt.h

public/internal/ds/inc/netlibnt.h

Original C native status/string allocation declarations match ntstatus/allocstr and vrnetapi consumers.

Reviewed preimage SHA256 1ea277193d335ae10bc817a94f9d17594d101c842413927dc9552f45611f11b0. Current SHA256 1ea277193d335ae10bc817a94f9d17594d101c842413927dc9552f45611f11b0.

### 1605 src/non-mvdm/public/internal/ds/inc/userenvp.h

public/internal/ds/inc/userenvp.h

Full XP environment/profile declarations; cmdenv.c consumer retains original environment transformation. No missing selected parameter/layout identified.

Reviewed preimage SHA256 a8f329aa025ed55265a70099b49e174d9b2dbfa5f69707d93ed84be02aa22350. Current SHA256 a8f329aa025ed55265a70099b49e174d9b2dbfa5f69707d93ed84be02aa22350.

### 1606 src/non-mvdm/public/internal/net/inc/apinums.h

src/non-mvdm/public/internal/net/inc/apinums.h

1c8148b6b4becde82dba2604c9a34e7d09b8a3c2ac9e59981183fae270b368f7

bcafa1d2b3c1265157ae02c92e64f26e70351048

Full API-number constants; vrnetapi/vrremote consume original remotable ordinals; XP text unchanged.

Reviewed preimage SHA256 1c8148b6b4becde82dba2604c9a34e7d09b8a3c2ac9e59981183fae270b368f7. Current SHA256 1c8148b6b4becde82dba2604c9a34e7d09b8a3c2ac9e59981183fae270b368f7.

### 1607 src/non-mvdm/public/internal/net/inc/apiparam.h

src/non-mvdm/public/internal/net/inc/apiparam.h

99540755983fedf7057b43ead34f005423b5a9b46a4c1eb56ee56e7d0d900eb9

66c4dd874f030c13dee851e2d9f03efaefbc21a5

Full XS API parameter carriers; vrnetapi and xactsrvp consume original guest transaction layouts; XP unchanged.

Reviewed preimage SHA256 99540755983fedf7057b43ead34f005423b5a9b46a4c1eb56ee56e7d0d900eb9. Current SHA256 99540755983fedf7057b43ead34f005423b5a9b46a4c1eb56ee56e7d0d900eb9.

### 1608 src/non-mvdm/public/internal/net/inc/apiworke.h

src/non-mvdm/public/internal/net/inc/apiworke.h

d00f1ef07909f75400e09fe52dad8ea6667c6d4f17b91d4c08a7e324532c5174

f5c85d24d3ee2a40783ab0f08c23cb095950d5c8

Full API worker bounds/constants; vrremote uses REM_MAX_PARMS; XP unchanged.

Reviewed preimage SHA256 d00f1ef07909f75400e09fe52dad8ea6667c6d4f17b91d4c08a7e324532c5174. Current SHA256 d00f1ef07909f75400e09fe52dad8ea6667c6d4f17b91d4c08a7e324532c5174.

### 1609 src/non-mvdm/public/internal/net/inc/dlcio.h

src/non-mvdm/public/internal/net/inc/dlcio.h

db2387c109de7ccdd31b914a3fffdebc0746e7a51a6ea4ef1d387756d94e14f2

79a709ca33bc6ecbf3b862b311b57032c3d86707

Full DLC IOCTL carriers; vrnetb/vrdlcbuf/vrdlc5c/vrdlcpst/vrdisp consumers retain original pointer/scalar shapes. Only missing-SDK-MAX_PATH and optional buffer-size table branches excluded.

Reviewed preimage SHA256 db2387c109de7ccdd31b914a3fffdebc0746e7a51a6ea4ef1d387756d94e14f2. Current SHA256 db2387c109de7ccdd31b914a3fffdebc0746e7a51a6ea4ef1d387756d94e14f2.

### 1610 src/non-mvdm/public/internal/net/inc/rap.h

src/non-mvdm/public/internal/net/inc/rap.h

eee2adfa9da5fab4090cc6037c24798e6d52232eeacaf26cf699579c6713a18f

95ca4f05be643f5301ac997a4bf3675e77d5557a

Full RAP conversion declarations/macros; rap/*.c plus rxp/xactsrv consume ASCII descriptor contract. Alternate original Unicode descriptor branch excluded, selected ASCII original.

Reviewed preimage SHA256 eee2adfa9da5fab4090cc6037c24798e6d52232eeacaf26cf699579c6713a18f. Current SHA256 eee2adfa9da5fab4090cc6037c24798e6d52232eeacaf26cf699579c6713a18f.

### 1611 src/non-mvdm/public/internal/net/inc/remdef.h

src/non-mvdm/public/internal/net/inc/remdef.h

ca8e43d928b6e67c939db8d71281a117a80e7986ff8eabc101cb23c3d0dc6aeb

c432007013918bf34f4689e0cdaf5c20589a25ad

Full REM16/REM32/SMB descriptors; vrnetapi/xactsrv/netlib svcinfo use original constants and field encoding; XP unchanged.

Reviewed preimage SHA256 ca8e43d928b6e67c939db8d71281a117a80e7986ff8eabc101cb23c3d0dc6aeb. Current SHA256 ca8e43d928b6e67c939db8d71281a117a80e7986ff8eabc101cb23c3d0dc6aeb.

### 1612 src/non-mvdm/public/internal/net/inc/remtypes.h

src/non-mvdm/public/internal/net/inc/remtypes.h

adca0b697bcd143e0d118bf5f2fd8113d2d6ddc5a79beb503114950cccf52163

cc02d6d53fa9d73d677ff7da01ba101456129943

Full remote descriptor character/type definitions; RAP conversion/parmnum and vrremote consumers; XP unchanged.

Reviewed preimage SHA256 adca0b697bcd143e0d118bf5f2fd8113d2d6ddc5a79beb503114950cccf52163. Current SHA256 adca0b697bcd143e0d118bf5f2fd8113d2d6ddc5a79beb503114950cccf52163.

### 1613 src/non-mvdm/public/internal/net/inc/rpcutil.h

src/non-mvdm/public/internal/net/inc/rpcutil.h

1498fc5e8728e08acb893242378ad7e1593b7226cddca113ed794bfcdbcd5706

0f896fdff10b3111ac0ea1af0d76895fc4d57bb7

Full RPC allocation declarations; netlib midluser provides MIDL_user_allocate/free and packstr consumes them. XP signatures/allocator ownership unchanged.

Reviewed preimage SHA256 1498fc5e8728e08acb893242378ad7e1593b7226cddca113ed794bfcdbcd5706. Current SHA256 1498fc5e8728e08acb893242378ad7e1593b7226cddca113ed794bfcdbcd5706.

### 1614 src/non-mvdm/public/internal/net/inc/rxp.h

src/non-mvdm/public/internal/net/inc/rxp.h

c310c1fb2e074414822cc19b9a96e01c43c6670a29eeafd3c1d2a792ba929907

4acc8fe30c965ae3e2eac6f3ad290138e87a4917

Full remote transaction helpers/prototypes; vrremote/vrnetapi use RxpTransactSmb and descriptor types from rap.h. XP unchanged.

Reviewed preimage SHA256 c310c1fb2e074414822cc19b9a96e01c43c6670a29eeafd3c1d2a792ba929907. Current SHA256 c310c1fb2e074414822cc19b9a96e01c43c6670a29eeafd3c1d2a792ba929907.

### 1615 src/non-mvdm/public/internal/net/inc/rxuser.h

src/non-mvdm/public/internal/net/inc/rxuser.h

7928a5d50bf9bda6c2c94180282dd364662089963247e6724f2b60c00abf2a05

ab78ac89a344efd0dc400e4b416efb294d1583e9

Full remote user API declarations; vrnetapi consumes RxNetUser operations with original buffer and level shapes; XP unchanged.

Reviewed preimage SHA256 7928a5d50bf9bda6c2c94180282dd364662089963247e6724f2b60c00abf2a05. Current SHA256 7928a5d50bf9bda6c2c94180282dd364662089963247e6724f2b60c00abf2a05.

### 1616 src/non-mvdm/public/internal/net/inc/tstring.h

src/non-mvdm/public/internal/net/inc/tstring.h

b174f8d4977ac2ebcd585bd1b35dd3f019f16a23ead5d7e2910d0e42d6262382

76771d9a036fa85c458389da63cec09020d21d66

Full string conversion/copy macros/prototypes; netlib allocstr/copystr/initoem/packstr and RAP converters retain original string ownership; XP unchanged.

Reviewed preimage SHA256 b174f8d4977ac2ebcd585bd1b35dd3f019f16a23ead5d7e2910d0e42d6262382. Current SHA256 b174f8d4977ac2ebcd585bd1b35dd3f019f16a23ead5d7e2910d0e42d6262382.

### 1617 src/non-mvdm/public/internal/net/inc/xsprocs.h

src/non-mvdm/public/internal/net/inc/xsprocs.h

c19759b3af651d6fbd174e7abae665143c799697b754055b3fb4fa781625f0c3

60f3e7b16ad1844eba8310d2d50fd7cd9156ba4b

Full XS operation declarations; vrnetapi uses XsNetUseAdd etc through original xactsrv providers; XP unchanged.

Reviewed preimage SHA256 c19759b3af651d6fbd174e7abae665143c799697b754055b3fb4fa781625f0c3. Current SHA256 c19759b3af651d6fbd174e7abae665143c799697b754055b3fb4fa781625f0c3.

### 1618 src/non-mvdm/public/internal/net/inc/xstypes.h

src/non-mvdm/public/internal/net/inc/xstypes.h

2f8fe72055f0ed40045a02a94d848b98fe6a623727a5ca0820dd9884b3f87029

3edf02a58fe8a513c99e796993ec7e9939f8bb0a

Full transaction/XS_PARAMETER_HEADER layouts; vrnetapi/xactsrv consumers. Only original SRVDBG2 reference history excluded; selected layout retains XP fields.

Reviewed preimage SHA256 2f8fe72055f0ed40045a02a94d848b98fe6a623727a5ca0820dd9884b3f87029. Current SHA256 2f8fe72055f0ed40045a02a94d848b98fe6a623727a5ca0820dd9884b3f87029.

### 1619 src/non-mvdm/public/internal/shell/inc/prshtp.h

src/non-mvdm/public/internal/shell/inc/prshtp.h

e6d253c11874715f90dcc38f5727a03833f88441cb1a41628d8f86ba8d154211

e29782a32b0bae394d988319f5ff87aaf3d6c468

Full private property-sheet constants/messages; wmdisp32 consumer uses original thunk message values; XP unchanged.

Reviewed preimage SHA256 e6d253c11874715f90dcc38f5727a03833f88441cb1a41628d8f86ba8d154211. Current SHA256 e6d253c11874715f90dcc38f5727a03833f88441cb1a41628d8f86ba8d154211.

### 1620 src/non-mvdm/public/internal/termsrv/inc/tsappcmp.h

src/non-mvdm/public/internal/termsrv/inc/tsappcmp.h

c695e2dedef8e13147a3f15943bd5873862f84f473d630795ca7addbcda57cc8

ef284569faa75ed30b2c5cbc19abd30ec4589e41

Full terminal-service compatibility declarations. IsTerminalServer uses native VerifyVersionInfoW with VER_SUITENAME/VER_SUITE_TERMINAL/VER_AND instead of reading historical shared-data address. wow32 attach and wkman consume Boolean; no new status/lifetime mismatch.

Reviewed preimage SHA256 c695e2dedef8e13147a3f15943bd5873862f84f473d630795ca7addbcda57cc8. Current SHA256 c695e2dedef8e13147a3f15943bd5873862f84f473d630795ca7addbcda57cc8.

### 1621 src/non-mvdm/public/internal/windows/inc/conroute.h

src/non-mvdm/public/internal/windows/inc/conroute.h

9a74ad58bc39808509399727c821340495b7fd97e08b98ac05d8f63c14fe5ea2

b30e840c8579051c54291f6eef7b6febc974a417

Full console routing contract; XP CONSOLE_HANDLE_MASK includes NEVERSET. Current B base_console_handle.c already has mask0x10000003 and preserves LastError around native capability fallback (delivered P2/I002); not a fresh defect.

Reviewed preimage SHA256 9a74ad58bc39808509399727c821340495b7fd97e08b98ac05d8f63c14fe5ea2. Current SHA256 9a74ad58bc39808509399727c821340495b7fd97e08b98ac05d8f63c14fe5ea2.

### 1622 src/non-mvdm/public/internal/windows/inc/shimdb.h

src/non-mvdm/public/internal/windows/inc/shimdb.h

c5f5d6bf7efd40d3a6166a2aee8095af7fa1c08923a5c4ece31d67e8b9b8e3b2

44f9c33dee0f78ae5a732a9c6b626c8a05aa4ecd

Full shim database declarations. Modern APPHELP appends bMSI and two output args; current wshimdb call supplies NULL,NULL as native ABI requires. Reuse P91 native disassembly/compile control; original algorithm remains in caller.

Reviewed preimage SHA256 c5f5d6bf7efd40d3a6166a2aee8095af7fa1c08923a5c4ece31d67e8b9b8e3b2. Current SHA256 c5f5d6bf7efd40d3a6166a2aee8095af7fa1c08923a5c4ece31d67e8b9b8e3b2.

### 1623 src/non-mvdm/public/internal/windows/inc/w32w64.h

src/non-mvdm/public/internal/windows/inc/w32w64.h

84155af1c1d571ec90b46f57c4ada56e6e9360adf05c968ed1439cab2a1b5f50

8809419a40306d3183bf5559596f85cd4b4ecd8b

Full 32/64 pointer/layout macros; wowuserp, USER hdata, w32wow64/w32w64a and B client view consumers retain original definition; XP unchanged.

Reviewed preimage SHA256 84155af1c1d571ec90b46f57c4ada56e6e9360adf05c968ed1439cab2a1b5f50. Current SHA256 84155af1c1d571ec90b46f57c4ada56e6e9360adf05c968ed1439cab2a1b5f50.

### 1624 src/non-mvdm/public/internal/windows/inc/wingdip.h

src/non-mvdm/public/internal/windows/inc/wingdip.h

94bf28dfc5c692b2c80a93fa1e0a7f513f43ba37dcb79da2d615cb953ae6c71a

e757151f39218cb0191a55b9ae6dbd6883e3e052

Full private GDI declarations/constants; wgfont/wgdi/wkman, USER and B control precomp consumers retain selected C ABI. Original C++ wrapper branches excluded in this admitted profile; no signature change.

Reviewed preimage SHA256 94bf28dfc5c692b2c80a93fa1e0a7f513f43ba37dcb79da2d615cb953ae6c71a. Current SHA256 94bf28dfc5c692b2c80a93fa1e0a7f513f43ba37dcb79da2d615cb953ae6c71a.

### 1625 src/non-mvdm/public/internal/windows/inc/wowgdip.h

src/non-mvdm/public/internal/windows/inc/wowgdip.h

ea012932a929142701b828acb95334e6cd548609a8db5a1c176ed8fdc127ba0a

15c02b0baadaa7e327cdbf8dba1a2ad625063ac3

Full WOW GDI private declarations; wgdi/wdib/wgdi31/fax consumers retain original calling conventions and handle shapes; XP unchanged.

Reviewed preimage SHA256 ea012932a929142701b828acb95334e6cd548609a8db5a1c176ed8fdc127ba0a. Current SHA256 ea012932a929142701b828acb95334e6cd548609a8db5a1c176ed8fdc127ba0a.

### 1626 src/non-mvdm/public/internal/windows/inc/wowuserp.h

src/non-mvdm/public/internal/windows/inc/wowuserp.h

71e30a04e4db07f0db4163854b188782e530dbfde7ed481c4575af960c2b399a

5be3126f26e295b939694fed1db0383bc106009a

Full WOW USER callback table/window-class carriers. Two callback typedefs and procedure-tag/extra-word constants are existing adapter declarations; actual class/message/word bindings keep original register table and window ownership. No new table-slot reorder or width correction.

Reviewed preimage SHA256 71e30a04e4db07f0db4163854b188782e530dbfde7ed481c4575af960c2b399a. Current SHA256 71e30a04e4db07f0db4163854b188782e530dbfde7ed481c4575af960c2b399a.

### 1627 src/non-mvdm/public/oak/inc/kbd.h

src/non-mvdm/public/oak/inc/kbd.h

b17564a6f3aa109c9b2d2e1f300bdee5ecbdb62d014eebd6780d6823a548029d

b17161c566b9aeea85e5e6d7aa89f04d4c71f8bc

Full keyboard scan/VK structures/macros; existing USER multipass precomp consumer; XP unchanged.

Reviewed preimage SHA256 b17564a6f3aa109c9b2d2e1f300bdee5ecbdb62d014eebd6780d6823a548029d. Current SHA256 b17564a6f3aa109c9b2d2e1f300bdee5ecbdb62d014eebd6780d6823a548029d.

### 1628 src/non-mvdm/public/oak/inc/winddi.h

src/non-mvdm/public/oak/inc/winddi.h

ed4c374eb0b9a5fcf7ae9c288755a3a3311abfda7b1d073d1b242967bb9e7566

57a6fd53a537421addbf507c98ce2940d3a61f84

Full graphics DDI declarations; wow_fonts and fax consumers use USERMODE_DRIVER float shape. Original kernel x86 FLOATOBJ helper branch excluded; selected declarations unchanged.

Reviewed preimage SHA256 ed4c374eb0b9a5fcf7ae9c288755a3a3311abfda7b1d073d1b242967bb9e7566. Current SHA256 ed4c374eb0b9a5fcf7ae9c288755a3a3311abfda7b1d073d1b242967bb9e7566.

### 1629 src/non-mvdm/public/sdk/inc/align.h

src/non-mvdm/public/sdk/inc/align.h

ffab4d76f625e5df622fe3e5f062e4a58c3cfd223c7ec15927a652a12101ca7b

fbf5e6dafd205c6977ca2883e6d98dd87ad1f499

Full network alignment definitions; VDMREDIR x86 profile uses original selected alignment. AMD64 branch exclusion not admitted by this product; no guest pointer-width change.

Reviewed preimage SHA256 ffab4d76f625e5df622fe3e5f062e4a58c3cfd223c7ec15927a652a12101ca7b. Current SHA256 ffab4d76f625e5df622fe3e5f062e4a58c3cfd223c7ec15927a652a12101ca7b.

### 1630 src/non-mvdm/public/sdk/inc/callconv.inc

src/non-mvdm/public/sdk/inc/callconv.inc

dbe89c1091a5fac0f048efb3118caffb35775be7ec2e716597f54b71b9bab43f

86ca9c6292bb594597c4819f2f1ff7a3498af732

Full original assembly calling-convention macros; WOW assembly input; XP text unchanged, no symbol decoration delta.

Reviewed preimage SHA256 dbe89c1091a5fac0f048efb3118caffb35775be7ec2e716597f54b71b9bab43f. Current SHA256 dbe89c1091a5fac0f048efb3118caffb35775be7ec2e716597f54b71b9bab43f.

### 1631 src/non-mvdm/public/sdk/inc/common.ver

src/non-mvdm/public/sdk/inc/common.ver

684b7947dfa2417819b9833615b218cbf175d893fd9ff6163ae7dcc7f04bb1bd

37f82993d93f6e9675761f3957084d019fc20a0b

Full original resource version macros; NTVDMD/VJOY resource inputs; XP unchanged, not a host execution ABI.

Reviewed preimage SHA256 684b7947dfa2417819b9833615b218cbf175d893fd9ff6163ae7dcc7f04bb1bd. Current SHA256 684b7947dfa2417819b9833615b218cbf175d893fd9ff6163ae7dcc7f04bb1bd.

### 1632 src/non-mvdm/public/sdk/inc/debugfmt.h

src/non-mvdm/public/sdk/inc/debugfmt.h

8f29d7d97b269232a88a4fa9ddaf3a4949e3910632576a2c61657f73b619687d

07a84a64d5fda7892307a2f713e1b3da8ee43e7d

Full debug symbol record declarations; VDMREDIR include context; XP unchanged.

Reviewed preimage SHA256 8f29d7d97b269232a88a4fa9ddaf3a4949e3910632576a2c61657f73b619687d. Current SHA256 8f29d7d97b269232a88a4fa9ddaf3a4949e3910632576a2c61657f73b619687d.

### 1633 src/non-mvdm/public/sdk/inc/devioctl.h

src/non-mvdm/public/sdk/inc/devioctl.h

2d43923c3fb84d7a188420aa88da5d8b48a0fd6e8b94d6551ca693b0cd6f3d85

d357c7c2389af1086ee890c100e14597721b3820

Full device/control-code definitions; native IOCTL callers retain XP encoding; XP unchanged.

Reviewed preimage SHA256 2d43923c3fb84d7a188420aa88da5d8b48a0fd6e8b94d6551ca693b0cd6f3d85. Current SHA256 2d43923c3fb84d7a188420aa88da5d8b48a0fd6e8b94d6551ca693b0cd6f3d85.

### 1634 src/non-mvdm/public/sdk/inc/dlcapi.h

src/non-mvdm/public/sdk/inc/dlcapi.h

845f7cf7275a1369f140cd753b12839c5fa5e641ec795a3ded0718201007c120

923a1401a3a8b8df86153636d3ffbd6d2d478ec9

Full DLC public carriers/prototypes; VDMREDIR networking consumes original C ABI; only original C++ wrappers excluded, selected packing unchanged.

Reviewed preimage SHA256 845f7cf7275a1369f140cd753b12839c5fa5e641ec795a3ded0718201007c120. Current SHA256 845f7cf7275a1369f140cd753b12839c5fa5e641ec795a3ded0718201007c120.

### 1635 src/non-mvdm/public/sdk/inc/mce.h

src/non-mvdm/public/sdk/inc/mce.h

6f7849c15de680dce60dc57eb21d903537a462340ae8abf37540bd5f4c037f98

d15a16ea5ce8781a9667d8421d4c174b34454d01

Full machine-check definitions; nt.h prerequisite across products, XP unchanged. Declarations do not imply execution of kernel machine-check handling.

Reviewed preimage SHA256 6f7849c15de680dce60dc57eb21d903537a462340ae8abf37540bd5f4c037f98. Current SHA256 6f7849c15de680dce60dc57eb21d903537a462340ae8abf37540bd5f4c037f98.

### 1636 src/non-mvdm/public/sdk/inc/nettypes.h

src/non-mvdm/public/sdk/inc/nettypes.h

e66a9269a574aa99f5c79602c4d707c41577f9bfa694e5a7589eeb41393df914

66640b5a9e76677cc5ddaf89679b3fcc6623245e

Full network scalar/type declarations; VDMREDIR original protocol/provider contracts retain widths; XP unchanged.

Reviewed preimage SHA256 e66a9269a574aa99f5c79602c4d707c41577f9bfa694e5a7589eeb41393df914. Current SHA256 e66a9269a574aa99f5c79602c4d707c41577f9bfa694e5a7589eeb41393df914.

### 1637 src/non-mvdm/public/sdk/inc/nt.h

src/non-mvdm/public/sdk/inc/nt.h

5012e22d0de17cb2a32613b6685272544e3a8cedd71cd16df1abc70fdc1accf7

44268dc13f0d6a201611989fd0d662a685e8314c

Full NT umbrella; native SDK provides foundational types via B, while original selected executive/LPC/RTL APIs are restored. Guard avoids SoftPC NT_INCLUDED selector; local RTL import attribute scope preserves linked providers. Reuse concrete N021 compiler evidence; current ntexapi/ntlpc includes already restored.

Reviewed preimage SHA256 5012e22d0de17cb2a32613b6685272544e3a8cedd71cd16df1abc70fdc1accf7. Current SHA256 5012e22d0de17cb2a32613b6685272544e3a8cedd71cd16df1abc70fdc1accf7.

### 1638 src/non-mvdm/public/sdk/inc/nt_vdd.h

src/non-mvdm/public/sdk/inc/nt_vdd.h

6d0ab4c8f546c7351ed74ed50f454e0b06059616c8cd6e47af373191fe7d642a

00821b561abf0edfba44701440eef70848ed8a89

Full VDD declarations. WINAPI VdmMapFlat matches actual sim32 stdcall export; x86 CCPU selects real Unmap/Flush functions instead of native-monitor no-op macros. DPMI/DEM/NTVDMD consumers and N021 VDD ABI evidence reused.

Reviewed preimage SHA256 6d0ab4c8f546c7351ed74ed50f454e0b06059616c8cd6e47af373191fe7d642a. Current SHA256 6d0ab4c8f546c7351ed74ed50f454e0b06059616c8cd6e47af373191fe7d642a.

### 1639 src/non-mvdm/public/sdk/inc/ntcsrdll.h

src/non-mvdm/public/sdk/inc/ntcsrdll.h

430918d11ac891864f8e5cfdc491a21f32b130c77c1b9781ac7b992b6887ebba

963582def0cc3c79fa49134af218fca5b4a09f5a

Full XP CSR client declarations restored unchanged; wow32 and local capture consumers. Existing native x86/x64 capture ABI evidence; no old callback layout remains.

Reviewed preimage SHA256 430918d11ac891864f8e5cfdc491a21f32b130c77c1b9781ac7b992b6887ebba. Current SHA256 430918d11ac891864f8e5cfdc491a21f32b130c77c1b9781ac7b992b6887ebba.

### 1640 src/non-mvdm/public/sdk/inc/ntcsrmsg.h

src/non-mvdm/public/sdk/inc/ntcsrmsg.h

0fd969e6e2b545e02e7255f97a8bbbfc8961020938298746d7af5723df980d43

9bd7d892d373020948a3f58c64004fc0ba8ace65

Full XP CSR message carriers unchanged; BASE/CSR production consumers retain pointer-size/native layouts distinct from project wire packets.

Reviewed preimage SHA256 0fd969e6e2b545e02e7255f97a8bbbfc8961020938298746d7af5723df980d43. Current SHA256 0fd969e6e2b545e02e7255f97a8bbbfc8961020938298746d7af5723df980d43.

### 1641 src/non-mvdm/public/sdk/inc/ntcsrsrv.h

src/non-mvdm/public/sdk/inc/ntcsrsrv.h

79a3df4c4eefd50e68ee0230c7b730f902f63250b8b837f5e49f5ca3fda88580

4ea8fe3479c4e64a36434249a2bdd8a324f5411d

Full XP CSR server layouts/prototypes unchanged; BaseSrv/NTSRV own local CSR_THREAD/CSR_PROCESS. Native layout and provider lifecycle evidence from N021 CSR; no raw LPC transport inferred.

Reviewed preimage SHA256 79a3df4c4eefd50e68ee0230c7b730f902f63250b8b837f5e49f5ca3fda88580. Current SHA256 79a3df4c4eefd50e68ee0230c7b730f902f63250b8b837f5e49f5ca3fda88580.

### 1642 src/non-mvdm/public/sdk/inc/ntdddlc.h

src/non-mvdm/public/sdk/inc/ntdddlc.h

f340dcb862476af6135882df419d847ebcbdcc55a0d70fc09f7d7033294e220f

ec2c32128137561c1b8f2e3c69523a3bb47f3eff

Full DLC IOCTL definitions; vrnetb/vrdlcbuf/vrdlc5c/vrdlcpst/vrdisp use unchanged original codes.

Reviewed preimage SHA256 f340dcb862476af6135882df419d847ebcbdcc55a0d70fc09f7d7033294e220f. Current SHA256 f340dcb862476af6135882df419d847ebcbdcc55a0d70fc09f7d7033294e220f.

### 1643 src/non-mvdm/public/sdk/inc/ntddjoy.h

src/non-mvdm/public/sdk/inc/ntddjoy.h

b8f56fe47db2c8a16554008514e0537f0802f44532e700a16095acb79597020b

906420eb730fb9a3e1079021ff2317d9026975be

Full joystick IOCTL/data declarations; VJOY actual vjoy.c consumer; XP unchanged.

Reviewed preimage SHA256 b8f56fe47db2c8a16554008514e0537f0802f44532e700a16095acb79597020b. Current SHA256 b8f56fe47db2c8a16554008514e0537f0802f44532e700a16095acb79597020b.

### 1644 src/non-mvdm/public/sdk/inc/ntdef.h

src/non-mvdm/public/sdk/inc/ntdef.h

17f4feb7b46d022f7cecd0128ce522b3abac51dca96bb265c3e66a1b0e77890e

72df27639a888072d7bec818aafc3b942fefef4d

Full original foundational type declarations; nt.h include gate already satisfied by modern SDK binding as documented N021. Raw original retained, not a second active type universe.

Reviewed preimage SHA256 17f4feb7b46d022f7cecd0128ce522b3abac51dca96bb265c3e66a1b0e77890e. Current SHA256 17f4feb7b46d022f7cecd0128ce522b3abac51dca96bb265c3e66a1b0e77890e.

### 1645 src/non-mvdm/public/sdk/inc/ntexapi.h

src/non-mvdm/public/sdk/inc/ntexapi.h

6c1274def9212cf1db13f0a62c316e008c69b09711c18e05fe04f61a42de0db6

b9bfabc459a343f84701fc619118f2e0a7940f95

Full executive declarations; original DEVL retained. Selected SDK duplicate SYSTEM/event types and three imported prototypes omitted with recorded real x86/x64 conflicts; native NtQueryEvent binding retained. Unused original APIs retained, kernel shared-tick branch excluded.

Reviewed preimage SHA256 6c1274def9212cf1db13f0a62c316e008c69b09711c18e05fe04f61a42de0db6. Current SHA256 6c1274def9212cf1db13f0a62c316e008c69b09711c18e05fe04f61a42de0db6.

### 1646 src/non-mvdm/public/sdk/inc/ntiolog.h

src/non-mvdm/public/sdk/inc/ntiolog.h

81e52a6a98f9da7838bfde7a978d53fa76c2188e9b9bfeba3eb5f2cbc210d492

388251e0edf0d6db57af5b84bb4d030d36fc5cd5

Full I/O error logging declarations; nt.h prerequisite, XP unchanged; no claim that product invokes kernel logging.

Reviewed preimage SHA256 81e52a6a98f9da7838bfde7a978d53fa76c2188e9b9bfeba3eb5f2cbc210d492. Current SHA256 81e52a6a98f9da7838bfde7a978d53fa76c2188e9b9bfeba3eb5f2cbc210d492.

### 1647 src/non-mvdm/public/sdk/inc/ntlpcapi.h

src/non-mvdm/public/sdk/inc/ntlpcapi.h

cd6684fb8f227da233934d38c70178d1ff026a6607163fdadd3133de2b75750c

e635d79201f00fe706d78f232d15180a94791f3b

Full native PORT_MESSAGE and LPC declarations; CSR/hard-error consumers use original native pointer-size form. USE_LPC6432 cross-width branch excluded; no new transport.

Reviewed preimage SHA256 cd6684fb8f227da233934d38c70178d1ff026a6607163fdadd3133de2b75750c. Current SHA256 cd6684fb8f227da233934d38c70178d1ff026a6607163fdadd3133de2b75750c.

### 1648 src/non-mvdm/public/sdk/inc/ntnls.h

src/non-mvdm/public/sdk/inc/ntnls.h

d3ac01715c3421c7a21c041794ac51a37e70cb200a51fdd66c3327ad5f98e56a

fb54f8f004d6f9d195c5731d709e6354616e6018

Full NLS declarations/constants; native and locally linked RTL consumers through nt.h, XP unchanged.

Reviewed preimage SHA256 d3ac01715c3421c7a21c041794ac51a37e70cb200a51fdd66c3327ad5f98e56a. Current SHA256 d3ac01715c3421c7a21c041794ac51a37e70cb200a51fdd66c3327ad5f98e56a.

### 1649 src/non-mvdm/public/sdk/inc/ntpnpapi.h

src/non-mvdm/public/sdk/inc/ntpnpapi.h

9eb3f8796888009d36246d9ac76a1285d4a0e37128080b59ba8b34b53ca1289d

e2115eff2568375e926f9b25adb6008431404891

Full PnP declarations; nt.h prerequisite and existing opaque CM_RESOURCE_LIST pointer supplied by B; original prototypes unchanged.

Reviewed preimage SHA256 9eb3f8796888009d36246d9ac76a1285d4a0e37128080b59ba8b34b53ca1289d. Current SHA256 9eb3f8796888009d36246d9ac76a1285d4a0e37128080b59ba8b34b53ca1289d.

### 1650 src/non-mvdm/public/sdk/inc/ntpsapi.h

src/non-mvdm/public/sdk/inc/ntpsapi.h

f5bd64dd7899b6bea121101c0d61e0fe6ca9ab537485d03b5ad51a1adf124089

3bf8c5fb976bba9e331743966b9d75c68cafad3e

Full process/thread/job framework; selected SDK supplies duplicate TIB/PEB/process/job types. Existing B current-PEB carrier refreshes standard streams/current directory; original raw TEB macro cannot replace it. N021 actual compile failures establish scope; no new NT4 layout debt.

Reviewed preimage SHA256 f5bd64dd7899b6bea121101c0d61e0fe6ca9ab537485d03b5ad51a1adf124089. Current SHA256 f5bd64dd7899b6bea121101c0d61e0fe6ca9ab537485d03b5ad51a1adf124089.

### 1651 src/non-mvdm/public/sdk/inc/ntregapi.h

src/non-mvdm/public/sdk/inc/ntregapi.h

64066ac8c83eab0783f3362c29e4a53a7739ad7ee6a98b761ea1c3ea29969458

77f3cae0ad7cc82aaa4dc65e5f3ed11d11602a6d

Full registry classes/prototypes; only two SDK duplicate type units and four import attributes differ. All original parameter shapes/NTAPI retained; native provider ownership unchanged, N021 x86/x64 diagnostics reused.

Reviewed preimage SHA256 64066ac8c83eab0783f3362c29e4a53a7739ad7ee6a98b761ea1c3ea29969458. Current SHA256 64066ac8c83eab0783f3362c29e4a53a7739ad7ee6a98b761ea1c3ea29969458.

### 1652 src/non-mvdm/public/sdk/inc/ntrtl.h

src/non-mvdm/public/sdk/inc/ntrtl.h

a62b91e9c93285e66c60a859506974e7a7025703ff2393bc37c4dd493b7c0dce

81d18c586d38412ec8351fdecd31cfe2170e2703

Full RTL declarations; original RtlFirstEntrySList gets NTAPI matching SDK DLL. SDK duplicate types/memory macros omitted; local RTL NTSYSAPI scope retained. Actual N021 compiler and native capture evidence; caller fixes in parent P24 not altered.

Reviewed preimage SHA256 a62b91e9c93285e66c60a859506974e7a7025703ff2393bc37c4dd493b7c0dce. Current SHA256 a62b91e9c93285e66c60a859506974e7a7025703ff2393bc37c4dd493b7c0dce.

### 1653 src/non-mvdm/public/sdk/inc/ntrtlpath.h

src/non-mvdm/public/sdk/inc/ntrtlpath.h

355f69c9617cd41d479fae5b2512590758a797c0df92d41fe8ea4006dd2d0b2e

7ce21c1036f8af52fd5bed3d2fa86589e878fc45

Full original RTL path declarations; native/local path consumers via ntrtl include, XP unchanged.

Reviewed preimage SHA256 355f69c9617cd41d479fae5b2512590758a797c0df92d41fe8ea4006dd2d0b2e. Current SHA256 355f69c9617cd41d479fae5b2512590758a797c0df92d41fe8ea4006dd2d0b2e.

### 1654 src/non-mvdm/public/sdk/inc/ntrtlstringandbuffer.h

src/non-mvdm/public/sdk/inc/ntrtlstringandbuffer.h

fb640c9399f28e432a99242df7d39ab70de9cc2b6783ea5f15d7cc5c0f178aaa

720711d8ea7e802ad6ff479be40733fecaf32168

Full original counted-string/buffer helper declarations; direct ntrtl prerequisite retained byte source, XP unchanged. No copied second parser/provider.

Reviewed preimage SHA256 fb640c9399f28e432a99242df7d39ab70de9cc2b6783ea5f15d7cc5c0f178aaa. Current SHA256 fb640c9399f28e432a99242df7d39ab70de9cc2b6783ea5f15d7cc5c0f178aaa.

### 1655 src/non-mvdm/public/sdk/inc/nturtl.h

src/non-mvdm/public/sdk/inc/nturtl.h

1c094e636f3b9a65165ef6b2b4ac5cee45fdd0b60d1351b2f264dd2d799a91fd

978808f498bcfc4924079ec737192ef740c79a43

Full user RTL heap/lock/threadpool/activation declarations; SDK supplies eight duplicate whole type units, surrounding XP aliases/prototypes preserved. Existing PTEB_ACTIVE_FRAME opaque pointer only, no historical TEB dereference introduced.

Reviewed preimage SHA256 1c094e636f3b9a65165ef6b2b4ac5cee45fdd0b60d1351b2f264dd2d799a91fd. Current SHA256 1c094e636f3b9a65165ef6b2b4ac5cee45fdd0b60d1351b2f264dd2d799a91fd.

### 1656 src/non-mvdm/public/sdk/inc/ntverp.h

`src/non-mvdm/public/sdk/inc/ntverp.h`

True

0/0

XP version/build constants exact, used by native resources; host SDK WINVER is not the selected WOW registration identity (separately repaired S25 P4).

Reviewed preimage SHA256 5835165a88f525a41a4b33ac63e20d0ee8a5081fca86881fc650d196d6475e98. Current SHA256 5835165a88f525a41a4b33ac63e20d0ee8a5081fca86881fc650d196d6475e98.

### 1657 src/non-mvdm/public/sdk/inc/nxi386.h

`src/non-mvdm/public/sdk/inc/nxi386.h`

True

0/0

XP native x86 definitions exact; actual selected x86 CPU/public-header paths, not a 64-bit emulated CPU context.

Reviewed preimage SHA256 00fb772eab9257cd3e96aa7d8d58379b0379bda6c30e9679d8afbfb4293d0eb7. Current SHA256 00fb772eab9257cd3e96aa7d8d58379b0379bda6c30e9679d8afbfb4293d0eb7.

### 1658 src/non-mvdm/public/sdk/inc/packoff.h

`src/non-mvdm/public/sdk/inc/packoff.h`

True

0/0

XP packing-pop header exact; pairs original packon in VDD/VDM guest structures.

Reviewed preimage SHA256 dbc08b74dccbadd340074396e6e3945c0f37f6a9d9b6550e290a73d4b978327e. Current SHA256 dbc08b74dccbadd340074396e6e3945c0f37f6a9d9b6550e290a73d4b978327e.

### 1659 src/non-mvdm/public/sdk/inc/packon.h

`src/non-mvdm/public/sdk/inc/packon.h`

True

0/0

XP packing-push header exact; preserving original scope avoids public ABI padding drift.

Reviewed preimage SHA256 7da0a9d127623cf592a26d7e820aab131313f7a2e73183281312ac8d43690674. Current SHA256 7da0a9d127623cf592a26d7e820aab131313f7a2e73183281312ac8d43690674.

### 1660 src/non-mvdm/public/sdk/inc/ptypes32.h

`src/non-mvdm/public/sdk/inc/ptypes32.h`

True

0/0

XP 32-bit fixed pointer/type spellings exact; original public headers consume guest/native32 forms without replacing them with host pointer size.

Reviewed preimage SHA256 34d53183853c001e82a510a679ad2aa17fddb47e1c0f572bae579c4ea7e11a3b. Current SHA256 34d53183853c001e82a510a679ad2aa17fddb47e1c0f572bae579c4ea7e11a3b.

### 1661 src/non-mvdm/public/sdk/inc/sxs.h

`src/non-mvdm/public/sdk/inc/sxs.h`

True

0/0

XP SXS declarations exact; class version resolver uses real activation-context provider through nturtl/native imports.

Reviewed preimage SHA256 bfcf860a1171795fa964eefc285eb0116c8ea256e2f47bba26489f2175548739. Current SHA256 bfcf860a1171795fa964eefc285eb0116c8ea256e2f47bba26489f2175548739.

### 1662 src/non-mvdm/public/sdk/inc/sxstypes.h

`src/non-mvdm/public/sdk/inc/sxstypes.h`

True

0/0

XP activation-context string section layout exact; ClassNameToVersion actual consumer, N023 real activated-manifest control reused.

Reviewed preimage SHA256 d29efe80e14e48a50fb8bc4bd0ba34d64dec96b796c0aa537e7931c1f3155667. Current SHA256 d29efe80e14e48a50fb8bc4bd0ba34d64dec96b796c0aa537e7931c1f3155667.

### 1663 src/non-mvdm/public/sdk/inc/tstr.h

`src/non-mvdm/public/sdk/inc/tstr.h`

False

0/0

Selected XP string type/macros exact; only existing unsupported original arms excluded. ANSI and Unicode capture providers retain original lengths.

Reviewed preimage SHA256 5ac5c0f458638409935927a57bb24c78de1718425061933991b7c43dd5bdc6ca. Current SHA256 5ac5c0f458638409935927a57bb24c78de1718425061933991b7c43dd5bdc6ca.

### 1664 src/non-mvdm/public/sdk/inc/vddsvc.h

`src/non-mvdm/public/sdk/inc/vddsvc.h`

False

16/28

VDD get/set/register declarations retain CPU40 implementation widths and stdcall exported wrappers; unsupported alternatives excluded. Raw difference is 11 setters changed from return values to VOID plus line maps, not new storage. Actual CCPU setters have VOID contract; VDD export ABI remains fixed.

Reviewed preimage SHA256 5caab37c35a6c075dac2524383a5450cdb797ef45b955dacd4a961f05e9b241d. Current SHA256 5caab37c35a6c075dac2524383a5450cdb797ef45b955dacd4a961f05e9b241d.

### 1665 src/non-mvdm/public/sdk/inc/vdmdbg.h

`src/non-mvdm/public/sdk/inc/vdmdbg.h`

False

2/2

Debugger selected context/layout exact; unsupported original branch excluded and line maps remain. Paired actual NTVDMD event ABI already reviewed in earlier range; no stale NT4 event field in retained branch.

Reviewed preimage SHA256 ab2d9808b783fc8dcf6f5ac45817ac5b8787ae40648a0ba63784f399c244cde9. Current SHA256 ab2d9808b783fc8dcf6f5ac45817ac5b8787ae40648a0ba63784f399c244cde9.

### 1666 src/non-mvdm/sdktools/listmung/listmung.c

`src/non-mvdm/sdktools/listmung/listmung.c`

True

0/0

Exact XP listmung generator; build-time msgdef list/template input produces original message metadata, consumed by clmsg/EDIT. It is not a runtime USER API.

Reviewed preimage SHA256 bf1bb5604d201bbfce7f6becfd833440fe256fc7378f447fdf69a19cdee70343. Current SHA256 bf1bb5604d201bbfce7f6becfd833440fe256fc7378f447fdf69a19cdee70343.

### 1667 src/non-mvdm/windows/core/ntuser/client/btnctl.c

`src/non-mvdm/windows/core/ntuser/client/btnctl.c`

False

15/73

Original button state/drawing retained, appended C-layout resource projection and per-call button scope preserve destruction/reentry ownership. Native drawing callbacks can destroy state; scope retains until original return. Style flags use S25 P9 XP final16 entries. N022 button evidence reused; no duplicate atlas algorithm.

Reviewed preimage SHA256 d5db91399463ee4744a35103c29e51576df025ca348ef529d572d880fb7db491. Current SHA256 d5db91399463ee4744a35103c29e51576df025ca348ef529d572d880fb7db491.

### 1668 src/non-mvdm/windows/core/ntuser/client/classc.c

`src/non-mvdm/windows/core/ntuser/client/classc.c`

False

1/333

Complete XP ClassNameToVersion retained with real activation context lookup and returned-name lifetime. Earlier class readers omitted because local projection is not native trailing CLS storage; S26 reviews those omissions individually. N023 class ABI and S25 P11 consumer checked.

Reviewed preimage SHA256 bb1e5a2a32b5a626b1f4904dbc3e30e1b3c3ce6a3f967c0c962c203aa1c651e6. Current SHA256 bb1e5a2a32b5a626b1f4904dbc3e30e1b3c3ce6a3f967c0c962c203aa1c651e6.

### 1669 src/non-mvdm/windows/core/ntuser/client/cldib.c

`src/non-mvdm/windows/core/ntuser/client/cldib.c`

False

1/2

XP ScaleDIB byte-exact except host include; public GDI/heap provider plus original exception-filter(FALSE) contract. N022 bitmap real-object fault/LastError and palette tests reused.

Reviewed preimage SHA256 4038cdfc91878a8c973bbcfb953b4c4bd21655910044f5a06f56997c592b3e78. Current SHA256 4038cdfc91878a8c973bbcfb953b4c4bd21655910044f5a06f56997c592b3e78.

### 1670 src/non-mvdm/windows/core/ntuser/client/clglobal.c

`src/non-mvdm/windows/core/ntuser/client/clglobal.c`

False

8/170

Original globals plus retained callback registration. Current WOW_USER_BUILD_INFO is XP free05010000 (S25 P4). LPK pointers now restored; old N022 note that drawtext providers were absent is obsolete, not a current debt. Shared guest gpsi and native USER data remain distinct owners.

Reviewed preimage SHA256 daba31cfb52188debf9201015974668d7e99ac79153e6fbac528fa72d1fd6a0f. Current SHA256 daba31cfb52188debf9201015974668d7e99ac79153e6fbac528fa72d1fd6a0f.

### 1671 src/non-mvdm/windows/core/ntuser/client/clmenu.c

`src/non-mvdm/windows/core/ntuser/client/clmenu.c`

False

3/49

Original menu parser/resource loader uses explicit native-menu binding; obsolete server GetMenuIndex source body omitted in favor of public/native provider. Original ownership/free paths and modern module boundary retained; N022 menu evidence.

Reviewed preimage SHA256 1768e1430b9ea2c1f5e38387b2e41d79906d22255666401bd375c1097ed61697. Current SHA256 1768e1430b9ea2c1f5e38387b2e41d79906d22255666401bd375c1097ed61697.

### 1672 src/non-mvdm/windows/core/ntuser/client/clmsg.c

`src/non-mvdm/windows/core/ntuser/client/clmsg.c`

False

15/1997

XP selected default window worker, mouse-key helper, CPD getter; explicit WOW_ORIGINAL_DEFAULT_WINDOW/CLIENT_CPD products. Destroyed-after-WM_MOVE guard and native query-drag icon boundary retained. Omitted private queue/theme/IMM units remain S26 nonerror review, not hidden exclusions or claimed full USER import.

Reviewed preimage SHA256 ecfaa7e4587548225eaa40179032402444b0fe11be27e84bdd22aff892b353ea. Current SHA256 ecfaa7e4587548225eaa40179032402444b0fe11be27e84bdd22aff892b353ea.

### 1673 src/non-mvdm/windows/core/ntuser/client/clres.c

`src/non-mvdm/windows/core/ntuser/client/clres.c`

False

25/3061

XP retained template parser/bitmap conversion/menu and resource algorithms built in two selected object profiles. Native image/resource owners carry omitted syscall sections; no original field contract change found in selected parts. S26 whole omitted-unit minimization remains separate; N022 resources evidence.

Reviewed preimage SHA256 927041f57e8d36b70c25d08bc7451153ce10b70436cf88c307364881de22e80d. Current SHA256 927041f57e8d36b70c25d08bc7451153ce10b70436cf88c307364881de22e80d.

### 1674 src/non-mvdm/windows/core/ntuser/client/combo.c

`src/non-mvdm/windows/core/ntuser/client/combo.c`

False

6/6

Selected complete XP ComboBox algorithm; only existing original feature exclusions and maps. CBOX layout/CB_GETCOMBOBOXINFO reflect XP, actual info provider is appended comboini block.

Reviewed preimage SHA256 73b4708b3e41092fa83cc638d5c8115b1549dbb5fe023f89439707b8a8c8d787. Current SHA256 73b4708b3e41092fa83cc638d5c8115b1549dbb5fe023f89439707b8a8c8d787.

### 1675 src/non-mvdm/windows/core/ntuser/client/combodir.c

`src/non-mvdm/windows/core/ntuser/client/combodir.c`

True

0/0

Exact XP ComboBox directory APIs, private child resolution through _GetDlgItem and original listbox behavior. No stale NT4 argument shape.

Reviewed preimage SHA256 2ba5ddae1b9f63e4525f18a0f8a0d01a592aadf7155b2a3ce90f8ba1168bda43. Current SHA256 2ba5ddae1b9f63e4525f18a0f8a0d01a592aadf7155b2a3ce90f8ba1168bda43.

### 1676 src/non-mvdm/windows/core/ntuser/client/comboini.c

`src/non-mvdm/windows/core/ntuser/client/comboini.c`

False

1/29

Exact original XP prefix plus borrowed CBOX info provider; public native GetComboBoxInfo cannot read owned CBOX. fInDestroy and absent-edit protections preserved. N022 comboini evidence.

Reviewed preimage SHA256 3e7381ef299d9e4cf856bf29328f1d03afa072d63d60c1d4e8957a62ae602c9d. Current SHA256 3e7381ef299d9e4cf856bf29328f1d03afa072d63d60c1d4e8957a62ae602c9d.

### 1677 src/non-mvdm/windows/core/ntuser/client/dlgbegin.c

`src/non-mvdm/windows/core/ntuser/client/dlgbegin.c`

False

16/52

XP InternalCreateDialog retained with native procedure slots and explicit reentrant-destruction checks after callback edges. Font/menu/DS handle rollback and shared PDLG lifetime remain single-owner. Modern USER owns executable DLGPROC; S23 P95 actual dialog caller also reused.

Reviewed preimage SHA256 fbe9a13c1eafaaf396dc59fe5ef5fc4f0c17eaee7c956bfefb3e7c4067d2c69c. Current SHA256 fbe9a13c1eafaaf396dc59fe5ef5fc4f0c17eaee7c956bfefb3e7c4067d2c69c.

### 1678 src/non-mvdm/windows/core/ntuser/client/dlgend.c

`src/non-mvdm/windows/core/ntuser/client/dlgend.c`

False

7/9

XP EndDialog selected path plus post-callback destroyed-state check; modal result/activation wake remains original, SYSMODALWINDOWS excluded. Native wrapper retains window scope until return.

Reviewed preimage SHA256 27abdf62af6b3fd0d6e03efd39ac6770c45f60e29e986c5a424fe257864047f9. Current SHA256 27abdf62af6b3fd0d6e03efd39ac6770c45f60e29e986c5a424fe257864047f9.

### 1679 src/non-mvdm/windows/core/ntuser/client/dlgmgr.c

Final disposition: repaired and verified in P25. Use the XP dialog pointer width and control-ID conversion. Reject server-side procedures at the same existing boundary as insufficient dialog extra bytes. Existing owner validation remains authoritative.

Final SHA256 3762434e371bce7d4a9316497379c1c320a9824b9fb22e9f2a512f92ae5f9a97. See [P25 delivery evidence](p25-result.json).

Initial audit evidence follows.

`src/non-mvdm/windows/core/ntuser/client/dlgmgr.c`

False

10/180

Confirmed stale extracted NT4 contract: SetDialogPointer LONG and no XP guards in worker, _GetDlgItem int-cast. Existing outer owner already rejects foreign process and undersized windows; no demonstrated exploit/crash claimed. See separate candidate/plan for minimal selected XP width and three-predicate projection, not applied. All other dialog host-slot/cleanup scopes and XP transplanted callbacks retained.

Reviewed preimage SHA256 3baaf8d158656d9695452ca8c6561ff90f407376f1e6cf7e47b87000923da05b. Current SHA256 3baaf8d158656d9695452ca8c6561ff90f407376f1e6cf7e47b87000923da05b.

### 1680 src/non-mvdm/windows/core/ntuser/client/dlgmgr2.c

`src/non-mvdm/windows/core/ntuser/client/dlgmgr2.c`

False

10/25

XP dialog keyboard traversal/conversion with callback-destroyed test and scoped button retention around focus; finally clears temporary DONTCLICK state before releasing scope. Original FE_SB/FE_IME excluded profiles retained. No extra queue.

Reviewed preimage SHA256 0633b7d65b86e3b378c49ca5f157a87f07373255463294237cbacaeb4d9ddbab. Current SHA256 0633b7d65b86e3b378c49ca5f157a87f07373255463294237cbacaeb4d9ddbab.

### 1681 src/non-mvdm/windows/core/ntuser/client/dlgmgrc.c

`src/non-mvdm/windows/core/ntuser/client/dlgmgrc.c`

False

6/6

XP selected child/sibling/tab ordering bodies exact apart from DBG exclusion/maps. Current original WND graph provider owns rebasing; no new HWND tree.

Reviewed preimage SHA256 8510ce04202fe72b1ed3671662976a1174231a0599e132f48cf11906767c970a. Current SHA256 8510ce04202fe72b1ed3671662976a1174231a0599e132f48cf11906767c970a.

### 1682 src/non-mvdm/windows/core/ntuser/client/dmmnem.c

`src/non-mvdm/windows/core/ntuser/client/dmmnem.c`

False

7/22

XP mnemonic handling plus focus-callback button borrow/finally and destroyed return. Original disabled NT4/LATER arms stay excluded. State scope prevents pbutn release during callback, not new scheduling.

Reviewed preimage SHA256 e01fb9733536a077b419eda2ccec58f48371e21633b690283047892d730cd3b0. Current SHA256 e01fb9733536a077b419eda2ccec58f48371e21633b690283047892d730cd3b0.

### 1683 src/non-mvdm/windows/core/ntuser/client/draw.c

`src/non-mvdm/windows/core/ntuser/client/draw.c`

True

0/0

Exact XP client drawing source; actual control DRAW bindings provide native GDI, not copied kernel drawing. Distinct from rtl/draw.c brush-capacity consumer fixed S25 P1.

Reviewed preimage SHA256 7c47ca36766f7ef99e402dfd242e3521d330dc70f888e0204805e596a932ce97. Current SHA256 7c47ca36766f7ef99e402dfd242e3521d330dc70f888e0204805e596a932ce97.

### 1684 src/non-mvdm/windows/core/ntuser/client/drawtext.c

`src/non-mvdm/windows/core/ntuser/client/drawtext.c`

True

0/0

Exact XP client text drawing/LPK providers; clglobal now refers to UserLpkTabbedTextOut/PSMTextOut. N022 and current links resolve previously deferred LPK dependency.

Reviewed preimage SHA256 c8cdb2610f66f81e85fe0578cab307cc17a5da3a3b8bf8e2c69e619689f58b79. Current SHA256 c8cdb2610f66f81e85fe0578cab307cc17a5da3a3b8bf8e2c69e619689f58b79.

### 1685 src/non-mvdm/windows/core/ntuser/client/edecrare.c

`src/non-mvdm/windows/core/ntuser/client/edecrare.c`

False

10/10

XP EDIT rare common operations retained, feature/debug/CUAS exclusions only with maps; original clipboard/formatting/text contracts selected.

Reviewed preimage SHA256 b14eb278b53db50d36a28aa82ce32f9dc6c8a4d21b33279556cec9707d552b4f. Current SHA256 b14eb278b53db50d36a28aa82ce32f9dc6c8a4d21b33279556cec9707d552b4f.

### 1686 src/non-mvdm/windows/core/ntuser/client/editec.c

`src/non-mvdm/windows/core/ntuser/client/editec.c`

False

13/81

XP EDIT common text/DBCS/undo/menu operations plus existing canonical control-finalizer. Private extended INPUTCONTEXT fields not written into modern public IMM prefix; public IMM retained. ECInsertText pointer-count ABI paired to both actual callers. N022 editec evidence.

Reviewed preimage SHA256 3804ed5b8e812a658b82df8d8a15e8e812e72ee39cc8f7829a264759592a852b. Current SHA256 3804ed5b8e812a658b82df8d8a15e8e812e72ee39cc8f7829a264759592a852b.

### 1687 src/non-mvdm/windows/core/ntuser/client/editml.c

`src/non-mvdm/windows/core/ntuser/client/editml.c`

False

6/6

XP multiline edit algorithms selected, only feature/debug exclusions/maps. Actual ECInsertText pointer-count caller matches restored XP signature.

Reviewed preimage SHA256 3e09f7585ad4c073b93e373f8bb20ae7f2fccc43e3b7c632f4b5f083a5e99cec. Current SHA256 3e09f7585ad4c073b93e373f8bb20ae7f2fccc43e3b7c632f4b5f083a5e99cec.

### 1688 src/non-mvdm/windows/core/ntuser/client/editsl.c

`src/non-mvdm/windows/core/ntuser/client/editsl.c`

False

3/3

XP single-line edit algorithms selected, only feature/debug exclusions/maps. Unicode/ANSI boundary remains actual edit conversion provider; no fabricated result.

Reviewed preimage SHA256 4cd7f2c35306ca0af5576aa72c37c9b2b40ebb67fb810d1c6c66577c4a90a597. Current SHA256 4cd7f2c35306ca0af5576aa72c37c9b2b40ebb67fb810d1c6c66577c4a90a597.

### 1689 src/non-mvdm/windows/core/ntuser/client/edmlonce.c

`src/non-mvdm/windows/core/ntuser/client/edmlonce.c`

True

0/0

Exact XP multiline setup/allocation algorithm; original PED and lookaside provider lifetime retained.

Reviewed preimage SHA256 3d8f4c698ead0f755a28da5c14288f0df82d98707096e3124e93d62cf516b85e. Current SHA256 3d8f4c698ead0f755a28da5c14288f0df82d98707096e3124e93d62cf516b85e.

### 1690 src/non-mvdm/windows/core/ntuser/client/edmlrare.c

`src/non-mvdm/windows/core/ntuser/client/edmlrare.c`

False

5/5

XP multiline rare operations selected, only FE_SB/KOREA exclusions and mapping. No selected source ABI diff.

Reviewed preimage SHA256 a5db2379e473f4e25da89898c333f1b0f8a29e6a84b48e7c81a8219948196a94. Current SHA256 a5db2379e473f4e25da89898c333f1b0f8a29e6a84b48e7c81a8219948196a94.

### 1691 src/non-mvdm/windows/core/ntuser/client/edslrare.c

`src/non-mvdm/windows/core/ntuser/client/edslrare.c`

False

2/2

XP single-line rare selected body, original NEVER branch excluded and two mappings. No semantic adaptation.

Reviewed preimage SHA256 cd1ede59fe5c4e5d282c424395c42b695b1f271bdf9ff44c2f56c9ab61c27e50. Current SHA256 cd1ede59fe5c4e5d282c424395c42b695b1f271bdf9ff44c2f56c9ab61c27e50.

### 1692 src/non-mvdm/windows/core/ntuser/client/getsetc.c

`src/non-mvdm/windows/core/ntuser/client/getsetc.c`

False

9/170

XP selected getters with native HWND-owned dialog procedure/CPD seam and private extra-word binding. Public USER DWL slots are not local WND allocation. _WIN64/GENERIC_INPUT excluded; omitted setter belongs different owner. Actual precomp selects WOW_NATIVE_DIALOG_PROCEDURE_OWNER and TestWindowProcess local ownership.

Reviewed preimage SHA256 7b37cc00511f97ca37814a0ca81819a913ee86e70ee998b4b1ccfddec5cad4cf. Current SHA256 7b37cc00511f97ca37814a0ca81819a913ee86e70ee998b4b1ccfddec5cad4cf.

### 1693 src/non-mvdm/windows/core/ntuser/client/globals.h

`src/non-mvdm/windows/core/ntuser/client/globals.h`

False

2/2

XP globals declarations selected; retail/debug exclusions/maps only. Definition owner clglobal and current resource callbacks remain consistent.

Reviewed preimage SHA256 168448480688a0695ce5702872f38cb2e25d0ea95d2b25106da7633926d95a4b. Current SHA256 168448480688a0695ce5702872f38cb2e25d0ea95d2b25106da7633926d95a4b.

### 1694 src/non-mvdm/windows/core/ntuser/client/hdata.c

`src/non-mvdm/windows/core/ntuser/client/hdata.c`

False

2/465

Complete XP FreeDDEData/CopyBitmap/CopyPalette/CopyDDEData retained with native bindings. DDEML HDDEDATA manager omitted; not interchangeable with raw HGLOBAL callback. N022 hdata full-original compile fails missing instance/handle owners; S26 can revisit individual units, no new S25 stale contract.

Reviewed preimage SHA256 4417b5ec13f74ebad4d412645d009cea645512a535c57af9c0b06889af06336a. Current SHA256 4417b5ec13f74ebad4d412645d009cea645512a535c57af9c0b06889af06336a.

### 1695 src/non-mvdm/windows/core/ntuser/client/lb1.c

`src/non-mvdm/windows/core/ntuser/client/lb1.c`

False

1/15

XP ListBox worker and two original-layout observation seams. NtUserGetListBoxInfo reads borrowed LBIV using XP cMac/itemsPerColumn; cannot call native service recursively for this owned control. N022 lb1.

Reviewed preimage SHA256 6d118264e2691055bd0e39d6d25b5f7cb0b93ca14410a7e033f205bcd44c1e73. Current SHA256 6d118264e2691055bd0e39d6d25b5f7cb0b93ca14410a7e033f205bcd44c1e73.

### 1696 src/non-mvdm/windows/core/ntuser/client/lboxctl1.c

`src/non-mvdm/windows/core/ntuser/client/lboxctl1.c`

False

2/2

XP list insert/storage algorithm and pointer-sized item data selected; FE_SB exclusion/maps only. GrowMem/xxxLBInitStorage numItems input preserved.

Reviewed preimage SHA256 37a0c4ad45465fb0db112e94c1c08cc968a21051ad67d22e56b6cc9ee7359b66. Current SHA256 37a0c4ad45465fb0db112e94c1c08cc968a21051ad67d22e56b6cc9ee7359b66.

### 1697 src/non-mvdm/windows/core/ntuser/client/lboxctl2.c

`src/non-mvdm/windows/core/ntuser/client/lboxctl2.c`

False

1/18

XP complete interaction except owner-approved RIT same-position filter omission. Native TIMERPROC caret contract paired with B; no invented last-keyboard input state. N022 lboxctl2 explicit boundary approved.

Reviewed preimage SHA256 8c61fd18399fa6ee138bf432c5e8bce9fc9f8165cc7e66dd4400524be91a7f89. Current SHA256 8c61fd18399fa6ee138bf432c5e8bce9fc9f8165cc7e66dd4400524be91a7f89.

### 1698 src/non-mvdm/windows/core/ntuser/client/lboxctl3.c

`src/non-mvdm/windows/core/ntuser/client/lboxctl3.c`

False

6/6

XP list directory/string cases selected, original WASWIN31/non-Unicode branches excluded with maps. Actual _GetDlgItem coupling checked under1679.

Reviewed preimage SHA256 573490fc8118a3de17b0337075e10316e4ea838ba6710c1db44db9ab7c72fde8. Current SHA256 573490fc8118a3de17b0337075e10316e4ea838ba6710c1db44db9ab7c72fde8.

### 1699 src/non-mvdm/windows/core/ntuser/client/lboxmult.c

`src/non-mvdm/windows/core/ntuser/client/lboxmult.c`

True

0/0

Exact XP multiple-select list behavior, selection array and keyboard policies; uses same current LBIV/layout owner.

Reviewed preimage SHA256 37cd058cbf1b3acc595af7a09f341826348588e886defd9c91ac09f1f4b9da90. Current SHA256 37cd058cbf1b3acc595af7a09f341826348588e886defd9c91ac09f1f4b9da90.

### 1700 src/non-mvdm/windows/core/ntuser/client/lboxrare.c

`src/non-mvdm/windows/core/ntuser/client/lboxrare.c`

True

0/0

Exact XP rare list operations including accessibility LBEvent; native event provider preserves original callback shape.

Reviewed preimage SHA256 6c1361e1ad475afb640bdb65c81e210c53a5bed3d91b525a970f15f5fd3006e3. Current SHA256 6c1361e1ad475afb640bdb65c81e210c53a5bed3d91b525a970f15f5fd3006e3.

### 1701 src/non-mvdm/windows/core/ntuser/client/lboxvar.c

`src/non-mvdm/windows/core/ntuser/client/lboxvar.c`

True

0/0

Exact XP list variable storage declarations; no duplicate native list state introduced.

Reviewed preimage SHA256 5cfc37ae00f9ece8c39d96075e04f9eb41b91a281d3f1f573a227aa5d85ec85a. Current SHA256 5cfc37ae00f9ece8c39d96075e04f9eb41b91a281d3f1f573a227aa5d85ec85a.

### 1702 src/non-mvdm/windows/core/ntuser/client/mngrayc.c

`src/non-mvdm/windows/core/ntuser/client/mngrayc.c`

False

9/20

XP DrawStateW/A/BltColor selected object bodies; SetLayoutWidth native API rather than non-equivalent SetLayout. Existing finally lock release/failed-select bitmap cleanup retained. N022 real callback viewport/result controls reused.

Reviewed preimage SHA256 82726e790933d19644c7a5032f0f2494c021685443359fdf89ce2fbbc08a944f. Current SHA256 82726e790933d19644c7a5032f0f2494c021685443359fdf89ce2fbbc08a944f.

### 1703 src/non-mvdm/windows/core/ntuser/client/ntcftxt.h

`src/non-mvdm/windows/core/ntuser/client/ntcftxt.h`

False

14/1338

XP class query/register/unregister and display compatibility wrappers retained; actual wow_class_client imports this header. S25 P11 fixed producer CS_VALID40/COLOR_MAX and aligned copy, not obsolete prototype. Both original/versioned names and capture rollback maintained; S26 owns omitted syscall groups.

Reviewed preimage SHA256 0d746c19c1f10bdc6e96f61247601e9d8887033db57462f2b6e9ecb29a2776f2. Current SHA256 0d746c19c1f10bdc6e96f61247601e9d8887033db57462f2b6e9ecb29a2776f2.

### 1704 src/non-mvdm/windows/core/ntuser/client/ntstubs.c

`src/non-mvdm/windows/core/ntuser/client/ntstubs.c`

False

30/2236

Client ntstubs, not retired kernel ntstubs. Selected XP GetClassWOWWords/_SetWindowLongPtr/_DefSetText/three character-position helpers; native service macros and dialog HWND slot boundary paired. Unconditional private syscall omissions remain visible for S26. N022 ntstubs whole-source review and actual control suite reused.

Reviewed preimage SHA256 656f5572353bc91cf166e25c1dd56d1e2a97ea4532bb1774b2a0698e0f7f92eb. Current SHA256 656f5572353bc91cf166e25c1dd56d1e2a97ea4532bb1774b2a0698e0f7f92eb.

### 1705 src/non-mvdm/windows/core/ntuser/client/res.rc

`src/non-mvdm/windows/core/ntuser/client/res.rc`

False

4/89

XP EDIT menu/IME strings/system/help/MDI resources and strid message-table generator retained. WOW32 VERSIONINFO and RT_STRING collisions prevent duplicate original USER carrier; native system images stay provided by installed USER. N022 resource identity proof reused, no guest binary changed.

Reviewed preimage SHA256 c8ea014b70c4c9bff29449ee2d441b8491f4a23affa71fa20af02c91cfcdd2f9. Current SHA256 c8ea014b70c4c9bff29449ee2d441b8491f4a23affa71fa20af02c91cfcdd2f9.

### 1706 src/non-mvdm/windows/core/ntuser/client/rtlinit.c

ntuser/client/rtlinit.c

Original RtlCaptureAnsiString/LargeAnsiString and lookaside allocator algorithms; native user-heap/TEB capture and edit lookaside bindings supply existing providers. No new XP signature mismatch.

Reviewed preimage SHA256 97936859b491a47c9b1894993972cb6923c337db1f930ed1c09d0f9ebce63e42. Current SHA256 97936859b491a47c9b1894993972cb6923c337db1f930ed1c09d0f9ebce63e42.

### 1707 src/non-mvdm/windows/core/ntuser/client/strid.mc

ntuser/client/strid.mc

Original message-resource source retained; source presence is not a claim of a new implemented USER server.

Reviewed preimage SHA256 8b92db5d50d71a667d3266b13d995f4720bc99dbcab8a53eb2522a4166f6762b. Current SHA256 8b92db5d50d71a667d3266b13d995f4720bc99dbcab8a53eb2522a4166f6762b.

### 1708 src/non-mvdm/windows/core/ntuser/client/usercli.h

ntuser/client/usercli.h

XP declarations selected in multipass original edit/dialog/private-word consumers; current subset guards permit incompatible declaration contexts without a copied second layout. S26 evaluates guard/include minimization.

Reviewed preimage SHA256 baf35b470f073c1e04756441390a5700d6e678c8fc55fad4d12fa15e86e16c0f. Current SHA256 baf35b470f073c1e04756441390a5700d6e678c8fc55fad4d12fa15e86e16c0f.

### 1709 src/non-mvdm/windows/core/ntuser/client/winmgrc.c

ntuser/client/winmgrc.c

Selected FChildVisible, compatibility flags, RealAdjustWindowRectEx and snapshot/helper units use retained views/native GDI. Win40 metric boundary preserves original geometry; broader native window APIs omitted, counted for S26.

Reviewed preimage SHA256 a7cc1cc9a0982b869c9a5809931822bbfa02604361f37b3152195d2adbc1095f. Current SHA256 a7cc1cc9a0982b869c9a5809931822bbfa02604361f37b3152195d2adbc1095f.

### 1710 src/non-mvdm/windows/core/ntuser/inc/csrmsg.h

ntuser/inc/csrmsg.h

Original XP USER CSR message declarations, unchanged.

Reviewed preimage SHA256 fa0a423d9e27e686bc24c29f0e0ff700a3801c3345c05e31debd70960a65976b. Current SHA256 fa0a423d9e27e686bc24c29f0e0ff700a3801c3345c05e31debd70960a65976b.

### 1711 src/non-mvdm/windows/core/ntuser/inc/messages.h

ntuser/inc/messages.h

Original generated message constants, unchanged.

Reviewed preimage SHA256 132844b787d041506aec175455cefb11dfe29a51e1ccfbf054ae436eb3cba967. Current SHA256 132844b787d041506aec175455cefb11dfe29a51e1ccfbf054ae436eb3cba967.

### 1712 src/non-mvdm/windows/core/ntuser/inc/msgdef.lst

ntuser/inc/msgdef.lst

Original message-definition input, unchanged.

Reviewed preimage SHA256 cd749a820a0b379492eef3191088444fe93930afcdc2d9e6de9615718347d2e5. Current SHA256 cd749a820a0b379492eef3191088444fe93930afcdc2d9e6de9615718347d2e5.

### 1713 src/non-mvdm/windows/core/ntuser/inc/msgdef.tpl

ntuser/inc/msgdef.tpl

Original generation template, unchanged.

Reviewed preimage SHA256 1c1a2b6e1a81fcc83244a38509e2a73ecd92f766663a82b308560e5216b76157. Current SHA256 1c1a2b6e1a81fcc83244a38509e2a73ecd92f766663a82b308560e5216b76157.

### 1714 src/non-mvdm/windows/core/ntuser/inc/ntsend.h

ntuser/inc/ntsend.h

Original XP message send macros/header, matching actual USER original client consumers. N023 evidence retained.

Reviewed preimage SHA256 82763b12f881a80a2bf47dc091cf94e70b5beb7b8872a2a1f54a048b3a81d770. Current SHA256 82763b12f881a80a2bf47dc091cf94e70b5beb7b8872a2a1f54a048b3a81d770.

### 1715 src/non-mvdm/windows/core/ntuser/inc/user.h

ntuser/inc/user.h

Actual XP WND/WW/CLS/MENU/ITEM layouts preserved in selected views; multipass guards are current integration. N023 actual guest exports and layout producers were paired, not NT4 binary assumptions. E1.

Reviewed preimage SHA256 38c1e0f7aa2ee7da6102df038d5234ebd09049e4a0d53dc63a26c2c756fc6ee1. Current SHA256 38c1e0f7aa2ee7da6102df038d5234ebd09049e4a0d53dc63a26c2c756fc6ee1.

### 1716 src/non-mvdm/windows/core/ntuser/inc/wow.h

ntuser/inc/wow.h

Original XP split USER handle macros; raw upstream counterpart retained.

Reviewed preimage SHA256 a905f9bab855400b48954bea0c3d504663ada7520dc271f5f35ba626ccc0d7fb. Current SHA256 a905f9bab855400b48954bea0c3d504663ada7520dc271f5f35ba626ccc0d7fb.

### 1717 src/non-mvdm/windows/core/ntuser/kernel/class.c

ntuser/kernel/class.c

XP registration/lookup/removal selected with explicit synchronous contexts; native RegisterClassEx/UnregisterClass own real objects and failure. Nonversioned atom/WC rules migrated. E2.

Reviewed preimage SHA256 5b7c897720f12065e3fcba83f0fea0508e062dd8490b5d4f89d0d7a1a2988f93. Current SHA256 5b7c897720f12065e3fcba83f0fea0508e062dd8490b5d4f89d0d7a1a2988f93.

### 1718 src/non-mvdm/windows/core/ntuser/kernel/cleanup.c

ntuser/kernel/cleanup.c

Separate XP module-unload and two-argument task cleanup, committed hMod16, native destruction refusal and process-owned object projection. Does not restore old selector scan. E2.

Reviewed preimage SHA256 79764586336aa3c35c3abea15e8bce06876ff03fb08502b920ffd7f16f1c81ad. Current SHA256 79764586336aa3c35c3abea15e8bce06876ff03fb08502b920ffd7f16f1c81ad.

### 1719 src/non-mvdm/windows/core/ntuser/kernel/exitwin.c

ntuser/kernel/exitwin.c

Selected WowExitTask/shared-WOW owner paths use explicit currentProcess and duplicated event lifetime; kernel logoff/shutdown ownership not imported. E2.

Reviewed preimage SHA256 a9b9dc1d5ccf711d90a39d21f4c8161377a7324866142a56e5edaf7f247d633a. Current SHA256 a9b9dc1d5ccf711d90a39d21f4c8161377a7324866142a56e5edaf7f247d633a.

### 1720 src/non-mvdm/windows/core/ntuser/kernel/getset.c

ntuser/kernel/getset.c

Original selected window-word getter/setter plus C-owned original-layout projections; native dialog procedure setter stays with real host owner. hMod16 survives refresh/copy. E2.

Reviewed preimage SHA256 9e5df066a7e072c7d21877f4b6e208babd97ed1e77df195b578bf3d1f4055f65. Current SHA256 9e5df066a7e072c7d21877f4b6e208babd97ed1e77df195b578bf3d1f4055f65.

### 1721 src/non-mvdm/windows/core/ntuser/kernel/profile.c

ntuser/kernel/profile.c

Selected XP FastGetProfile readers/writer retained; checked wrapper and actual read-only HKCU provider use paired XP section IDs10/4/31. No synthetic write/policy success. E2.

Reviewed preimage SHA256 735790e6d677c6c3b3f473fda0f0f228507791bf6f0ca63b13569cb54fc3a2e4. Current SHA256 735790e6d677c6c3b3f473fda0f0f228507791bf6f0ca63b13569cb54fc3a2e4.

### 1722 src/non-mvdm/windows/core/ntuser/kernel/ptag.bat

ntuser/kernel/ptag.bat

Original pool-tag generation script input, unchanged; not a new product build path.

Reviewed preimage SHA256 4c517b31b6eb24cf51380f28f22df1b7e553c876af87b0f5c88374d361d91e66. Current SHA256 4c517b31b6eb24cf51380f28f22df1b7e553c876af87b0f5c88374d361d91e66.

### 1723 src/non-mvdm/windows/core/ntuser/kernel/ptag.lst

ntuser/kernel/ptag.lst

Original allocation-tag list, unchanged.

Reviewed preimage SHA256 0c0d1451f91c536cbb3c04faa9f64e3ed94e149d3a98241bcc419b43f8de504a. Current SHA256 0c0d1451f91c536cbb3c04faa9f64e3ed94e149d3a98241bcc419b43f8de504a.

### 1724 src/non-mvdm/windows/core/ntuser/kernel/ptag.tpl

ntuser/kernel/ptag.tpl

Original allocation-tag template, unchanged.

Reviewed preimage SHA256 d70b6ce4a3f697e21382b07c40761dec05a230b8acf1fef5adec95a16bba2da9. Current SHA256 d70b6ce4a3f697e21382b07c40761dec05a230b8acf1fef5adec95a16bba2da9.

### 1725 src/non-mvdm/windows/core/ntuser/kernel/queue.c

ntuser/kernel/queue.c

XP task initialization receives both counted names and flagged hTaskWow, preserves masks/terminators and original selected parser; host input attachment provider owns lifecycle. Journal playback/record unsupported by explicit user decision. E2.

Reviewed preimage SHA256 8a904e9525ec055fe031a74bec94001014420014b9f84272c326f318ba2190c4. Current SHA256 8a904e9525ec055fe031a74bec94001014420014b9f84272c326f318ba2190c4.

### 1726 src/non-mvdm/windows/core/ntuser/kernel/server.c

ntuser/kernel/server.c

XP default message/control tables and initialization use existing once publication/reset on allocation failure. Kernel CSR/startup ownership remains omitted; S26 scope. E2.

Reviewed preimage SHA256 7cf5f99415a6cb7c380742b1e3b8f8c68a33ffac0ebc081e1cd8db3e058ade5b. Current SHA256 7cf5f99415a6cb7c380742b1e3b8f8c68a33ffac0ebc081e1cd8db3e058ade5b.

### 1727 src/non-mvdm/windows/core/ntuser/kernel/taskman.c

ntuser/kernel/taskman.c

Original priority scheduling/destruction/waits use explicit host contexts and execution readiness; DestroyTask clears/frees TDB. Original MEOW callback and native setup-notification provider retained. E2.

Reviewed preimage SHA256 581b65a8474ff2ce197c1b19d226e0e4f29574562b9345444893befd9fa9cc8c. Current SHA256 581b65a8474ff2ce197c1b19d226e0e4f29574562b9345444893befd9fa9cc8c.

### 1728 src/non-mvdm/windows/core/ntuser/kernel/userk.h

ntuser/kernel/userk.h

XP declarations/flags used by cleanup, task-init/task-order; native context-switch hook adapts execution ownership. Original externs remain declarations, not fake kernel objects. E2.

Reviewed preimage SHA256 4d35ca808709a4c748eb85e4fd8bb7bf29afcf64e0e6334e0e91b17ea7a9e285. Current SHA256 4d35ca808709a4c748eb85e4fd8bb7bf29afcf64e0e6334e0e91b17ea7a9e285.

### 1729 src/non-mvdm/windows/core/ntuser/rtl/chartran.c

ntuser/rtl/chartran.c

Original counted ANSI/Unicode conversion; scalar capture projection asserts original12-byte LARGE_STRING layout and avoids transporting native pointer-width assumptions. E3.

Reviewed preimage SHA256 393b2a4390c6a2b8d5714cb8bcde902441364155db702ede6bcad7f2923cf72c. Current SHA256 393b2a4390c6a2b8d5714cb8bcde902441364155db702ede6bcad7f2923cf72c.

### 1730 src/non-mvdm/windows/core/ntuser/rtl/draw.c

ntuser/rtl/draw.c

Selected original frame/brush algorithms with existing native GDI gray-brush binding; S25 already fixed shared XP color capacity. No duplicate new brush repair. E3.

Reviewed preimage SHA256 d8b0b49c274dfb1809eafc9f14307bdee7a397b6b2df77a667ab7048217fdb41. Current SHA256 d8b0b49c274dfb1809eafc9f14307bdee7a397b6b2df77a667ab7048217fdb41.

### 1731 src/non-mvdm/windows/core/ntuser/rtl/drawtext.c

ntuser/rtl/drawtext.c

Original text layout/drawing with captured SYSTEM_FONT charset and modern metric provider; no stale NT4 width/type found. E3.

Reviewed preimage SHA256 305a45687f7dd3c55f170db4f37dc2cb3f5e15b32a175b427c07de9bcf432d03. Current SHA256 305a45687f7dd3c55f170db4f37dc2cb3f5e15b32a175b427c07de9bcf432d03.

### 1732 src/non-mvdm/windows/core/ntuser/rtl/help.c

ntuser/rtl/help.c

Original parent-chain context-help search, context value supplied by actual native client-state owner. E3.

Reviewed preimage SHA256 26ba02853609277ffedc81166a4cdfb1f6bc8619da4feb02e953f82dbc0b1369. Current SHA256 26ba02853609277ffedc81166a4cdfb1f6bc8619da4feb02e953f82dbc0b1369.

### 1733 src/non-mvdm/windows/core/ntuser/rtl/random.c

ntuser/rtl/random.c

Original XP arithmetic/random RTL source unchanged.

Reviewed preimage SHA256 28e10b1a9e293f073800e7b3393ebc82ba221c96d07188492ab36147d3f5cbbd. Current SHA256 28e10b1a9e293f073800e7b3393ebc82ba221c96d07188492ab36147d3f5cbbd.

### 1734 src/non-mvdm/windows/core/ntuser/rtl/text.c

ntuser/rtl/text.c

Selected original text routines; build precomp supplies product/native boundary. E3.

Reviewed preimage SHA256 1caaeb500e703877e9917dfa242569c569385fd1936fbe88f1b82975b5b75e89. Current SHA256 1caaeb500e703877e9917dfa242569c569385fd1936fbe88f1b82975b5b75e89.

### 1735 src/non-mvdm/windows/core/ntuser/rtl/userrtl.h

ntuser/rtl/userrtl.h

Original selected RTL declarations; REBASE macros use already-owned local views rather than pretending native shared heap addresses. E3.

Reviewed preimage SHA256 3e0237b2f6083d889060bd2f1f26cb7b6b6cc1e2ac1e7f9f6bc5a064fc72b6c3. Current SHA256 3e0237b2f6083d889060bd2f1f26cb7b6b6cc1e2ac1e7f9f6bc5a064fc72b6c3.

### 1736 src/non-mvdm/windows/core/ntuser/rtl/winmgr.c

ntuser/rtl/winmgr.c

Original selected navigation/geometry routines use scoped original server metrics; geometry projection chosen by existing build unit. E3.

Reviewed preimage SHA256 e3ce5a2e9fa2ff3f676980cb714d24bd88d679a5f1151b0a09674710a05c4b2f. Current SHA256 e3ce5a2e9fa2ff3f676980cb714d24bd88d679a5f1151b0a09674710a05c4b2f.

### 1737 src/non-mvdm/windows/core/ntuser/rtl/wow.c

ntuser/rtl/wow.c

XP menu/window/sibling/coordinate algorithms; GW_ENABLEDPOPUP delegated to native USER then retained resolver, not HWND-to-PWND cast. Private native hook/handle-manager internals omitted. E3.

Reviewed preimage SHA256 92fe609cd6cc05ad599f860ff3d2962f46754614d7940101ec84c63d52405e90. Current SHA256 92fe609cd6cc05ad599f860ff3d2962f46754614d7940101ec84c63d52405e90.

### 1738 src/non-mvdm/windows/core/ntuser/server/exports.c

ntuser/server/exports.c

Original _UserTestTokenForInteractive retains native token/allocation ABI; scoped authentication-LUID boundary. SoundSentry kernel service not falsely implemented. E4.

Reviewed preimage SHA256 2a632d96204201cba5812469f94cf09267897b4a44fdf0b8d8199931be4e1ecb. Current SHA256 2a632d96204201cba5812469f94cf09267897b4a44fdf0b8d8199931be4e1ecb.

### 1739 src/non-mvdm/windows/core/w32inc/heap.h

w32inc/heap.h

Complete original heap declarations/macros retained.

Reviewed preimage SHA256 d5a248c0d6f7488fb2df3a2edd900a9074399c37d228375f40039b022822f270. Current SHA256 d5a248c0d6f7488fb2df3a2edd900a9074399c37d228375f40039b022822f270.

### 1740 src/non-mvdm/windows/core/w32inc/newres.h

w32inc/newres.h

Complete original resource-layout declarations retained.

Reviewed preimage SHA256 2aceadb2c4e6046d969801bbed6802898441cfdf2a544fbb6a6ee082a47a92c1. Current SHA256 2aceadb2c4e6046d969801bbed6802898441cfdf2a544fbb6a6ee082a47a92c1.

### 1741 src/non-mvdm/windows/core/w32inc/w32gdip.h

w32inc/w32gdip.h

Complete original shared GDI pointer spellings retained.

Reviewed preimage SHA256 dacafeefd54e3cee0de50132bae6ddf869378aef989280ed5b85b6a8b48e0e0a. Current SHA256 dacafeefd54e3cee0de50132bae6ddf869378aef989280ed5b85b6a8b48e0e0a.

### 1742 src/non-mvdm/windows/core/w32inc/w32w64a.h

w32inc/w32w64a.h

Original architecture pointer/layout conversion header retained; no new x64 execution claim.

Reviewed preimage SHA256 bb0e495ff3b236d6412fb8d10b5b894a28a7cb69b295741ba904ddc4d8ee6105. Current SHA256 bb0e495ff3b236d6412fb8d10b5b894a28a7cb69b295741ba904ddc4d8ee6105.

### 1743 src/non-mvdm/windows/core/w32inc/w32wow64.h

w32inc/w32wow64.h

Original XP shared layout definitions imported for user.h; dormant definitions preserved. E1.

Reviewed preimage SHA256 da6e58a25e141239c1c6db1f2a0c18813659f19148d9952b3e4d86ebcd134c91. Current SHA256 da6e58a25e141239c1c6db1f2a0c18813659f19148d9952b3e4d86ebcd134c91.

### 1744 src/ntcon-exe/console_channel.c

src/ntcon-exe/console_channel.c

Autonomous authenticated channel adapter; explicit worker HANDLE transfer, begin/abort/commit frame ownership, snapshot lock and stop-before-free. No XP source-equivalence requirement. E5.

Reviewed preimage SHA256 4bc39777f2de4959287b8e1484c272ff60a8c2c74abbe56881395378e4ed80a4. Current SHA256 4bc39777f2de4959287b8e1484c272ff60a8c2c74abbe56881395378e4ed80a4.

### 1745 src/ntcon-exe/console_channel.h

src/ntcon-exe/console_channel.h

Declares worker reference consumed on every outcome and stop/join failure retention; matches implementation.

Reviewed preimage SHA256 cf7be590bb4f078ca80eded0e50bd150c399993d7fc0f165d864f6eea7a66269. Current SHA256 cf7be590bb4f078ca80eded0e50bd150c399993d7fc0f165d864f6eea7a66269.

### 1746 src/ntcon-exe/console_frontend.c

src/ntcon-exe/console_frontend.c

Autonomous scalar console wire dispatch; version/generation/sequence/count validation before operations, native Console statuses and logical viewport separated from visible terminal. E5.

Reviewed preimage SHA256 068f8b1dde7edfbbebf91a9bbbbdc602b56f6c40862c1083b9b8cd88bbfbbf2f. Current SHA256 068f8b1dde7edfbbebf91a9bbbbdc602b56f6c40862c1083b9b8cd88bbfbbf2f.

### 1747 src/ntcon-exe/console_frontend.h

src/ntcon-exe/console_frontend.h

Local callback/handle/scratch owner; no native pointers transmitted on IPC. Signatures match channel consumers.

Reviewed preimage SHA256 ce3146c7916d02840cdedc12c1d573cf47f6388bfce7f8a2ee49bb2053865e75. Current SHA256 ce3146c7916d02840cdedc12c1d573cf47f6388bfce7f8a2ee49bb2053865e75.

### 1748 src/ntcon-exe/frontend_session.c

src/ntcon-exe/frontend_session.c

Autonomous logical surface, window presentation, input receipt and frame-commit frontier; explicit channel ownership, thread-stop/join and native Console restoration. E5.

Reviewed preimage SHA256 afe16f9401e6879b495da05b06ba5f6063f923f29c8ec1721a0a194f683bc87c. Current SHA256 afe16f9401e6879b495da05b06ba5f6063f923f29c8ec1721a0a194f683bc87c.

### 1749 src/ntcon-exe/frontend_session.h

src/ntcon-exe/frontend_session.h

Borrow/consume/lock contracts match channel/service/presentation callers. Cross-thread waits are actual handoff, not new synchronous callback queues.

Reviewed preimage SHA256 a0c09d14903321cf7660146336763466a57a08018ef5659d2086e0cc0d29aa90. Current SHA256 a0c09d14903321cf7660146336763466a57a08018ef5659d2086e0cc0d29aa90.

### 1750 src/ntcon-exe/main.c

src/ntcon-exe/main.c

Modern frontend bootstrap attaches real caller Console, NTSRV authorizes registration, result acknowledged after startup/restoration; inherited numeric handles are not authority alone. E5.

Reviewed preimage SHA256 2d36b477eaddccfc28e7f6b17a274275c86c8a2eb621fe16d5aafed7f9e5059a. Current SHA256 2d36b477eaddccfc28e7f6b17a274275c86c8a2eb621fe16d5aafed7f9e5059a.

### 1751 src/ntcon-exe/session_arguments.c

src/ntcon-exe/session_arguments.c

Width-bounded hex resource/window parser; nonzero resource versus optional zero HWND metadata distinguished. Original XP has no standalone NTCON bootstrap counterpart.

Reviewed preimage SHA256 cf1ad62301d4389d3b512aa03ca3cc6b54bfa29e59c75ee15dc849b66a8882e4. Current SHA256 cf1ad62301d4389d3b512aa03ca3cc6b54bfa29e59c75ee15dc849b66a8882e4.

### 1752 src/ntcon-exe/session_arguments.h

src/ntcon-exe/session_arguments.h

Parser ABI uses UINT_PTR for actual inherited resources and uint64_t wire metadata; matches main.

Reviewed preimage SHA256 43857b924d9a3dc31efdc50ced8924bce3f25d9c36d02ac5803c1d4fd3c1eb07. Current SHA256 43857b924d9a3dc31efdc50ced8924bce3f25d9c36d02ac5803c1d4fd3c1eb07.

### 1753 src/ntcon-exe/session_service.c

src/ntcon-exe/session_service.c

Existing frontend-base service callbacks preserve broker admission/retirement policy; local root borrowed until channels joined, restoration failure prevents acknowledgment. E5.

Reviewed preimage SHA256 9e3c33f5db6cdcb7db66f5522b7e98e6819409af7a0c3d4c5dc91d0e352e5ec3. Current SHA256 9e3c33f5db6cdcb7db66f5522b7e98e6819409af7a0c3d4c5dc91d0e352e5ec3.

### 1754 src/ntcon-exe/session_service.h

src/ntcon-exe/session_service.h

Borrowed notification and creator/retire handles documented, thread and close contracts match implementation.

Reviewed preimage SHA256 b656ed4bf69cff504a371f9827815ae3c5dbc36f69d56079de801b216df2c867. Current SHA256 b656ed4bf69cff504a371f9827815ae3c5dbc36f69d56079de801b216df2c867.

### 1755 src/ntcon-exe/window_controller.c

src/ntcon-exe/window_controller.c

Library-backed presentation leaf; explicit CAF Window survives temporary mode/frame gap, epoch filters old close/release input; kvm thread joined before owner released. E5.

Reviewed preimage SHA256 802245803e79a60ef58fdff05a540d2628847b4325be75f5343a2ec8c35f1835. Current SHA256 802245803e79a60ef58fdff05a540d2628847b4325be75f5343a2ec8c35f1835.

### 1756 src/ntcon-exe/window_controller.h

src/ntcon-exe/window_controller.h

9e7aa157083db09d09481a556ae6e662ee8c5641352fa318d263e079a1a6929d

Controller callback/API contract: I/O owner serialization, borrowed writer until present, display policy separate from execution. Consumer window_controller/frontend session; no XP private ABI copied.

Reviewed preimage SHA256 9e7aa157083db09d09481a556ae6e662ee8c5641352fa318d263e079a1a6929d. Current SHA256 9e7aa157083db09d09481a556ae6e662ee8c5641352fa318d263e079a1a6929d.

### 1757 src/ntcon-exe/window_frame.c

src/ntcon-exe/window_frame.c

22b5776b2ade7e7f2552a86826ec6659ad95f8c2ad471111f24d6fca8ba33ad0

Text/DIB decoder bounds and palette/font/cursor transfer; uint64 stride and complete payload check before writer allocation. Consumer controller; wire types project-owned, not versioned XP VIDEO struct.

Reviewed preimage SHA256 22b5776b2ade7e7f2552a86826ec6659ad95f8c2ad471111f24d6fca8ba33ad0. Current SHA256 22b5776b2ade7e7f2552a86826ec6659ad95f8c2ad471111f24d6fca8ba33ad0.

### 1758 src/ntcon-exe/window_frame.h

src/ntcon-exe/window_frame.h

93b9aa35a419fa9422a7bd7ca8ebe20e5f2939a99d7cd5f8e401475364028f5e

Frame decoder interface exposes copied frontend_video and library writer; no guest pointer lifetime crosses boundary.

Reviewed preimage SHA256 93b9aa35a419fa9422a7bd7ca8ebe20e5f2939a99d7cd5f8e401475364028f5e. Current SHA256 93b9aa35a419fa9422a7bd7ca8ebe20e5f2939a99d7cd5f8e401475364028f5e.

### 1759 src/ntcon-exe/window_input_queue.c

src/ntcon-exe/window_input_queue.c

6fc64b6df237b981b5d391f0f7a47df9e1cc7509616c38efb38f3a67569f9a34

UI-thread keyboard snapshot copied into bounded SRW-locked FIFO, source handle nulled. Actual UI-to-I/O-thread handoff, not same-thread artificial queue.

Reviewed preimage SHA256 6fc64b6df237b981b5d391f0f7a47df9e1cc7509616c38efb38f3a67569f9a34. Current SHA256 6fc64b6df237b981b5d391f0f7a47df9e1cc7509616c38efb38f3a67569f9a34.

### 1760 src/ntcon-exe/window_input_queue.h

src/ntcon-exe/window_input_queue.h

409b0b31d256d6fc3b1cbf37c4e2e12a26da8c9e567363c7a441d3b9c2f6c54c

FIFO record contains event identity/control/HKL/UI-thread ID; bounded count and native SRWLOCK are SDK contracts, not XP guest layout.

Reviewed preimage SHA256 409b0b31d256d6fc3b1cbf37c4e2e12a26da8c9e567363c7a441d3b9c2f6c54c. Current SHA256 409b0b31d256d6fc3b1cbf37c4e2e12a26da8c9e567363c7a441d3b9c2f6c54c.

### 1761 src/ntcon-exe/window_keyboard.c

src/ntcon-exe/window_keyboard.c

c1d37c9f52453cdf4df9ea3345f574c1c5132466c32c802c81f0cbbb4f6aa760

KEY_EVENT_RECORD conversion, held-key identity, dead-key owner/layout reset, surrogate VK_PACKET and release-on-retirement. Sink completion commits physical state; no hardcoded NT4 input type layout.

Reviewed preimage SHA256 c1d37c9f52453cdf4df9ea3345f574c1c5132466c32c802c81f0cbbb4f6aa760. Current SHA256 c1d37c9f52453cdf4df9ea3345f574c1c5132466c32c802c81f0cbbb4f6aa760.

### 1762 src/ntcon-exe/window_keyboard.h

src/ntcon-exe/window_keyboard.h

09054a5a5d1ff56134c81640d6ffd8592ae13ce824fedd5118d93b4150f8c26f

Keyboard state/sink/prototypes use native INPUT_RECORD and fixed project capacities; consumer window_keyboard/controller.

Reviewed preimage SHA256 09054a5a5d1ff56134c81640d6ffd8592ae13ce824fedd5118d93b4150f8c26f. Current SHA256 09054a5a5d1ff56134c81640d6ffd8592ae13ce824fedd5118d93b4150f8c26f.

### 1763 src/ntcon-exe/window_mouse.c

src/ntcon-exe/window_mouse.c

0a0932e9cbff1a45418b486f73ff0194fc0e2e2a7647039fd698deba9688c8c8

Relative mouse frame payload, geometry bound UINT16, ENTER+sample atomic sink batch, RESET/LEAVE ownership and failed-sink state preservation. No system-version special case.

Reviewed preimage SHA256 0a0932e9cbff1a45418b486f73ff0194fc0e2e2a7647039fd698deba9688c8c8. Current SHA256 0a0932e9cbff1a45418b486f73ff0194fc0e2e2a7647039fd698deba9688c8c8.

### 1764 src/ntcon-exe/window_mouse.h

src/ntcon-exe/window_mouse.h

17e319d50b730f16a1e342bf2833d5cb8516ed1c59793b45f1cf0a9ad34147ab

Mouse state/sink API uses project console_frame_mouse_input; worker owns scaling/guest drawing.

Reviewed preimage SHA256 17e319d50b730f16a1e342bf2833d5cb8516ed1c59793b45f1cf0a9ad34147ab. Current SHA256 17e319d50b730f16a1e342bf2833d5cb8516ed1c59793b45f1cf0a9ad34147ab.

### 1765 src/nthook-dll/create_process.c

src/nthook-dll/create_process.c

f7ca6645aed53fa692412385fa44c1940ecb08e23d6aee71536193ca4f2c4de0

CreateProcess A/W interception exact native prototypes; original fields preserved except affirmative legacy redirect. Owned redirected command freed, child suspended until admitted, rollback only newly-created process, LastError restored. Classifier uses current XP original provider.

Reviewed preimage SHA256 f7ca6645aed53fa692412385fa44c1940ecb08e23d6aee71536193ca4f2c4de0. Current SHA256 f7ca6645aed53fa692412385fa44c1940ecb08e23d6aee71536193ca4f2c4de0.

### 1766 src/nthook-dll/entry.c

src/nthook-dll/entry.c

5c1d5f66e55b3e5e9f7e85311508fbfd72eaa1c53450145f22969a2ce7b5e59b

DllMain only validates context/attaches hooks; explicit rundll32 helper path shape; exports WINAPI/CALLBACK. No copied XP loader-internal layout.

Reviewed preimage SHA256 5c1d5f66e55b3e5e9f7e85311508fbfd72eaa1c53450145f22969a2ce7b5e59b. Current SHA256 5c1d5f66e55b3e5e9f7e85311508fbfd72eaa1c53450145f22969a2ce7b5e59b.

### 1767 src/nthook-dll/hook.h

src/nthook-dll/hook.h

44776a457739dcf6f010545e9a4e1189f6adb797492bf8b6d09f26da2db43751

Classification prototypes and installer include match implementations; caller passes flags to original classifier.

Reviewed preimage SHA256 44776a457739dcf6f010545e9a4e1189f6adb797492bf8b6d09f26da2db43751. Current SHA256 44776a457739dcf6f010545e9a4e1189f6adb797492bf8b6d09f26da2db43751.

### 1768 src/nthook-dll/hook_classification.c

src/nthook-dll/hook_classification.c

c0c9dfd71fdae6e0ece52ea34bddcf255f939808167d49eb575d0786165c766e

OpenNtBaseGetBinaryTypeW provider classifies DOS/WOW/PIF/OS2 via symbolic SCS constants; native subsystem queried through existing common provider. No suffix-only NT4 classifier.

Reviewed preimage SHA256 c0c9dfd71fdae6e0ece52ea34bddcf255f939808167d49eb575d0786165c766e. Current SHA256 c0c9dfd71fdae6e0ece52ea34bddcf255f939808167d49eb575d0786165c766e.

### 1769 src/nthook-dll/intercept.h

src/nthook-dll/intercept.h

e8534a3bd551bb83ca6031afe793455fc2af5d7af63e18f380cc2bbc5c5d37e2

Internal context/attach declaration, no independent imported ABI.

Reviewed preimage SHA256 e8534a3bd551bb83ca6031afe793455fc2af5d7af63e18f380cc2bbc5c5d37e2. Current SHA256 e8534a3bd551bb83ca6031afe793455fc2af5d7af63e18f380cc2bbc5c5d37e2.

### 1770 src/nthook-dll/nthook32.def

src/nthook-dll/nthook32.def

2f37ebe36f1427620d0a034521f491570bc235913338b8b414b39e66e204bec6

x86 export definition preserves helper ordinal1 and named Anchor/ContextFlags. Runtime binary architecture separate from component source name.

Reviewed preimage SHA256 2f37ebe36f1427620d0a034521f491570bc235913338b8b414b39e66e204bec6. Current SHA256 2f37ebe36f1427620d0a034521f491570bc235913338b8b414b39e66e204bec6.

### 1771 src/nthook-dll/nthook64.def

src/nthook-dll/nthook64.def

b0a49360d7aad4fb4fea2ce87541cbd95670b404b83c0006c7309311bce03e5f

x64 export definition preserves same public export surface; not an XP upstream artifact.

Reviewed preimage SHA256 b0a49360d7aad4fb4fea2ce87541cbd95670b404b83c0006c7309311bce03e5f. Current SHA256 b0a49360d7aad4fb4fea2ce87541cbd95670b404b83c0006c7309311bce03e5f.

### 1772 src/ntmon-exe/main.c

src/ntmon-exe/main.c

722613c1226139ebffbc73b8a8943908bc2de5b1f77a2da21aa4ddf368ca74a4

NTMON UI management/trace display consumes versioned project snapshots and authenticated management keys; no task completion inferred from GUI row order.

Reviewed preimage SHA256 722613c1226139ebffbc73b8a8943908bc2de5b1f77a2da21aa4ddf368ca74a4. Current SHA256 722613c1226139ebffbc73b8a8943908bc2de5b1f77a2da21aa4ddf368ca74a4.

### 1773 src/ntmon-exe/trace_view.c

src/ntmon-exe/trace_view.c

90fe571d989e428f196951bc1327e2f56fbabee36b9db816b9176305246ab797

Trace view orders only confirmed entered_order, leaves unknown stable, formats elapsed FILETIME and DIRECT/OBSERVED. View never deletes execution records.

Reviewed preimage SHA256 90fe571d989e428f196951bc1327e2f56fbabee36b9db816b9176305246ab797. Current SHA256 90fe571d989e428f196951bc1327e2f56fbabee36b9db816b9176305246ab797.

### 1774 src/ntmon-exe/trace_view.h

src/ntmon-exe/trace_view.h

e0649ff0519b746861ea8328d11d8aa54cc620b82277a4537ff2a9d4d1393a29

Trace view row/prototypes consume common_task_trace_node, no native pointer serialized.

Reviewed preimage SHA256 e0649ff0519b746861ea8328d11d8aa54cc620b82277a4537ff2a9d4d1393a29. Current SHA256 e0649ff0519b746861ea8328d11d8aa54cc620b82277a4537ff2a9d4d1393a29.

### 1775 src/ntsrv-exe/idle_policy.h

src/ntsrv-exe/idle_policy.h

97641c469ea3b365fe447903407d44ffcb571cb9dadf4fb5e89afda32c35d3eb

Idle grace policy monotonic deadline/pending connects/stopping under owner lock; service lifecycle project-owned, not XP server field layout.

Reviewed preimage SHA256 97641c469ea3b365fe447903407d44ffcb571cb9dadf4fb5e89afda32c35d3eb. Current SHA256 97641c469ea3b365fe447903407d44ffcb571cb9dadf4fb5e89afda32c35d3eb.

### 1776 src/ntsrv-exe/main.c

src/ntsrv-exe/main.c

3fd9b261af754e3eedaadd273713d06f49550b74231818b05eec2c4d2133e261

NTSRV RPC entrypoints validate scoped peer and version; typed handles exported as duplicates and failure-close paths; Server_Get distinct consumed source handles freed once. Generated service.h derives project IDL, not copied XP CSR wire struct.

Reviewed preimage SHA256 3fd9b261af754e3eedaadd273713d06f49550b74231818b05eec2c4d2133e261. Current SHA256 3fd9b261af754e3eedaadd273713d06f49550b74231818b05eec2c4d2133e261.

### 1777 src/ntsrv-exe/opennt/include/base_dispatch.h

src/ntsrv-exe/opennt/include/base_dispatch.h

63b602e5f781093ab53778b18fd32d185a49987cdfb8dc54c1b08af599e5d323

Local BASE dispatch requires authenticated materialized CSR request; explicit API/operation mapping declarations, no raw wire pointers.

Reviewed preimage SHA256 63b602e5f781093ab53778b18fd32d185a49987cdfb8dc54c1b08af599e5d323. Current SHA256 63b602e5f781093ab53778b18fd32d185a49987cdfb8dc54c1b08af599e5d323.

### 1778 src/ntsrv-exe/opennt/include/base_reservation.h

src/ntsrv-exe/opennt/include/base_reservation.h

8efd751aea3e75f7106cf79cd193a96fb4a94e6baada2e198b44fd4220e32764

Finite worker reservation API ties IDs to authenticated PID/generation and retained process object; typed stream receipts remain separate native handles.

Reviewed preimage SHA256 8efd751aea3e75f7106cf79cd193a96fb4a94e6baada2e198b44fd4220e32764. Current SHA256 8efd751aea3e75f7106cf79cd193a96fb4a94e6baada2e198b44fd4220e32764.

### 1779 src/ntsrv-exe/opennt/include/base_server.h

src/ntsrv-exe/opennt/include/base_server.h

961356ef74042a69ea591832798aaddd16b1d5770fc5df13ee2ad1651b51cb6e

Server header imports current XP ntcsrsrv/ntlpc/nt.h plus B native binding; obsolete OpenNT comment not ABI evidence. Actual local CSR_THREAD fields match current XP header.

Reviewed preimage SHA256 961356ef74042a69ea591832798aaddd16b1d5770fc5df13ee2ad1651b51cb6e. Current SHA256 961356ef74042a69ea591832798aaddd16b1d5770fc5df13ee2ad1651b51cb6e.

### 1780 src/ntsrv-exe/opennt/include/base_service.h

src/ntsrv-exe/opennt/include/base_service.h

cd78fe18c8fcee41159a95df72ededdc88528f2ffa6a2923e12392b77f1e2dbb

Complete service public declarations match NTSRV definitions; DWORD generations and uint64 management/incarnation IDs project-local, no 16-bit guest HANDLE widening assumed.

Reviewed preimage SHA256 cd78fe18c8fcee41159a95df72ededdc88528f2ffa6a2923e12392b77f1e2dbb. Current SHA256 cd78fe18c8fcee41159a95df72ededdc88528f2ffa6a2923e12392b77f1e2dbb.

### 1781 src/ntsrv-exe/opennt/include/service_internal.h

src/ntsrv-exe/opennt/include/service_internal.h

41151962f94c6a8f68cc77b7a291f94153a3ba898d8df10d38d218a3619cc8be

Service-private ownership structures, lists/watches/reservations and provider types. Original CSR structures embedded locally, not transported. Project state kept distinct from retained DOS/WOW record owners.

Reviewed preimage SHA256 41151962f94c6a8f68cc77b7a291f94153a3ba898d8df10d38d218a3619cc8be. Current SHA256 41151962f94c6a8f68cc77b7a291f94153a3ba898d8df10d38d218a3619cc8be.

### 1782 src/ntsrv-exe/opennt/source/base_dispatch.c

src/ntsrv-exe/opennt/source/base_dispatch.c

e51091d650f3cf071c10dc97bb6ed79c19a1927721d24d40a551b2ac8f682fb3

All eleven routing entries use Basep* symbols, CSR_MAKE_API_NUMBER and sizeof corresponding BASE_*_MSG. Calls actual BaseSrv* prototypes, binds current request message then restores it.

Reviewed preimage SHA256 e51091d650f3cf071c10dc97bb6ed79c19a1927721d24d40a551b2ac8f682fb3. Current SHA256 e51091d650f3cf071c10dc97bb6ed79c19a1927721d24d40a551b2ac8f682fb3.

### 1783 src/ntsrv-exe/opennt/source/base_reservation.c

src/ntsrv-exe/opennt/source/base_reservation.c

e7d444faf572243c577d21e1228b004c88b63e6e7316e4845fa9ebea4804626e

Reservation lifecycle create/prepare/claim/retain/release/abandon uses same-access duplicated process handles and role-specific receipts; worker must be observed pre-registered object, not guessed PID.

Reviewed preimage SHA256 e7d444faf572243c577d21e1228b004c88b63e6e7316e4845fa9ebea4804626e. Current SHA256 e7d444faf572243c577d21e1228b004c88b63e6e7316e4845fa9ebea4804626e.

### 1784 src/ntsrv-exe/opennt/source/base_service.c

src/ntsrv-exe/opennt/source/base_service.c

0de1bb29b21e353cc5a2800c4ee23534c86caae36b338f70579703ff30de6fa6

Check/Update/Get/Exit/ExitCode/Reenter bind CSR thread/resources around current XP owners. WOW PIF/delivery state chosen by XP VDMState, wait/standard streams are typed receipt capabilities, reply capacity validated before stateful Check.

Reviewed preimage SHA256 0de1bb29b21e353cc5a2800c4ee23534c86caae36b338f70579703ff30de6fa6. Current SHA256 0de1bb29b21e353cc5a2800c4ee23534c86caae36b338f70579703ff30de6fa6.

### 1785 src/ntsrv-exe/opennt/source/frontend_registry.c

src/ntsrv-exe/opennt/source/frontend_registry.c

b14bc241140870287485358c5aa66f69a3c0cdd605570dc13bd52fdd8b7154b6

Frontend capability/route registry owns acknowledged I/O handoff, instance close and release. Condition waits re-resolve under existing service lock; terminal joins outside callback lifetime; project messages not versioned XP private API.

Reviewed preimage SHA256 b14bc241140870287485358c5aa66f69a3c0cdd605570dc13bd52fdd8b7154b6. Current SHA256 b14bc241140870287485358c5aa66f69a3c0cdd605570dc13bd52fdd8b7154b6.

### 1786 src/ntsrv-exe/opennt/source/lifecycle.c

src/ntsrv-exe/opennt/source/lifecycle.c

ef07b6ae9a14f580dcafb6382c12fd6d06226761286f39495a42bc81edaa5192

Service lifecycle/management close projects original task ownership; worker process watch performs original cleanup, authenticated WOW task close separate. Event notifications do not fabricate completed original records.

Reviewed preimage SHA256 ef07b6ae9a14f580dcafb6382c12fd6d06226761286f39495a42bc81edaa5192. Current SHA256 ef07b6ae9a14f580dcafb6382c12fd6d06226761286f39495a42bc81edaa5192.

### 1787 src/ntsrv-exe/opennt/source/management.c

src/ntsrv-exe/opennt/source/management.c

ac4da626f2e8db03ca1dc3a28cdd9ea76fd88b001c9c47c7385985d471ca8960

Management snapshots read retained BaseSrv DOS/WOW records and native records under owners; labels/trace source remain diagnostic. No renumbering to fix identity or changing original completion authority.

Reviewed preimage SHA256 ac4da626f2e8db03ca1dc3a28cdd9ea76fd88b001c9c47c7385985d471ca8960. Current SHA256 ac4da626f2e8db03ca1dc3a28cdd9ea76fd88b001c9c47c7385985d471ca8960.

### 1788 src/ntsrv-exe/opennt/source/native_commands.c

src/ntsrv-exe/opennt/source/native_commands.c

db1c6110ce148854eaf07dcf0c394d9f745214c83edde8887977988ec09d849f

Native requests hold process/result/receipt and frontend admission until actual completion; worker/caller generation validated and typed duplicates transferred. Native request chain intentionally separate from DOS original task records.

Reviewed preimage SHA256 db1c6110ce148854eaf07dcf0c394d9f745214c83edde8887977988ec09d849f. Current SHA256 db1c6110ce148854eaf07dcf0c394d9f745214c83edde8887977988ec09d849f.

### 1789 src/ntsrv-exe/opennt/source/service_core.c

src/ntsrv-exe/opennt/source/service_core.c

905579c1a80ce6beeef3d0dcc85331ce4a37fc0920cf243506743cbaf3bf489a

Service bootstrap/Connect binds authenticated process to original BaseSrv sequence, installs process watch and resources, Disconnect does not kill resident COMMAND merely because RPC closes. Original CSR_THREAD/PROCESS shapes from current headers.

Reviewed preimage SHA256 905579c1a80ce6beeef3d0dcc85331ce4a37fc0920cf243506743cbaf3bf489a. Current SHA256 905579c1a80ce6beeef3d0dcc85331ce4a37fc0920cf243506743cbaf3bf489a.

### 1790 src/ntsrv-exe/opennt/source/task_observation.c

src/ntsrv-exe/opennt/source/task_observation.c

ad3af787ef14f984987a6880e55294d7e51537f6264dc7175c8a062020a6274c

Observations keyed occurrence/direct/generation; native process waits only update presentation and drain before release. DOS ENTER/EXIT do not complete host requests. Existing limitations of producer identity not silently claimed solved by XP audit.

Reviewed preimage SHA256 ad3af787ef14f984987a6880e55294d7e51537f6264dc7175c8a062020a6274c. Current SHA256 ad3af787ef14f984987a6880e55294d7e51537f6264dc7175c8a062020a6274c.

### 1791 src/ntsrv-exe/opennt/source/worker_registry.c

src/ntsrv-exe/opennt/source/worker_registry.c

34f79beade01bdfc6ca571f92246c17a2333b7b8aaeaaafadf67a38408e02b0b

Worker registry binds retained process watches and reservation to original UPDATE_VDM_PROCESS_HANDLE/UNDO_CREATION before resume; kind separates DOS/WOW/native. Native close and original cleanup not conflated.

Reviewed preimage SHA256 34f79beade01bdfc6ca571f92246c17a2333b7b8aaeaaafadf67a38408e02b0b. Current SHA256 34f79beade01bdfc6ca571f92246c17a2333b7b8aaeaaafadf67a38408e02b0b.

### 1792 src/ntsrv-exe/transport/frontend_admission.h

src/ntsrv-exe/transport/frontend_admission.h

7a821ad14d2399db526e1c66cfb0bdb0c2c3016a0d1462a6569dae6bfa8ea927

Private frontend launch admission prototype; trusted service-owned context and same-thread callback, no copied remote function address.

Reviewed preimage SHA256 7a821ad14d2399db526e1c66cfb0bdb0c2c3016a0d1462a6569dae6bfa8ea927. Current SHA256 7a821ad14d2399db526e1c66cfb0bdb0c2c3016a0d1462a6569dae6bfa8ea927.

### 1793 src/ntsrv-exe/transport/rpc_security.c

src/ntsrv-exe/transport/rpc_security.c

e0cc21f424a0504ae6acec7956b4bf9b2e1ebbde579afb0d20ee1f20d93ade87

RPC peer authorization native packet privacy/session/logon scope; impersonation always reverted or failfast. Handle verified by existing local-peer provider.

Reviewed preimage SHA256 e0cc21f424a0504ae6acec7956b4bf9b2e1ebbde579afb0d20ee1f20d93ade87. Current SHA256 e0cc21f424a0504ae6acec7956b4bf9b2e1ebbde579afb0d20ee1f20d93ade87.

### 1794 src/ntsrv-exe/transport/rpc_security.h

src/ntsrv-exe/transport/rpc_security.h

ed17a1a7424ddd43a3b50d46a2146f0cd3fae8bfc9eae1b8f8579d11b4b3030a

RPC security declaration matches native RPC_STATUS/API types; no versioned guest structures.

Reviewed preimage SHA256 ed17a1a7424ddd43a3b50d46a2146f0cd3fae8bfc9eae1b8f8579d11b4b3030a. Current SHA256 ed17a1a7424ddd43a3b50d46a2146f0cd3fae8bfc9eae1b8f8579d11b4b3030a.

### 1795 src/ntsrv-exe/transport/worker_spawn.c

src/ntsrv-exe/transport/worker_spawn.c

65d8a927d6f3536583c2526838be3d7950ac33594225d068a82d5910645ab3ab

Suspended worker startup transient job owns failure rollback only; original Update/frontend admission and handle export finish before Resume, success removes kill-on-close ownership.

Reviewed preimage SHA256 65d8a927d6f3536583c2526838be3d7950ac33594225d068a82d5910645ab3ab. Current SHA256 65d8a927d6f3536583c2526838be3d7950ac33594225d068a82d5910645ab3ab.

### 1796 src/ntsrv-exe/transport/worker_spawn.h

src/ntsrv-exe/transport/worker_spawn.h

c67932c8505ef3f128312c16d9144af0546d6e56189b260ffb59c071fb485be2

Worker spawn/admit signatures match service callers; callback is trusted local same-thread admission, not queue.

Reviewed preimage SHA256 c67932c8505ef3f128312c16d9144af0546d6e56189b260ffb59c071fb485be2. Current SHA256 c67932c8505ef3f128312c16d9144af0546d6e56189b260ffb59c071fb485be2.

### 1797 src/ntvdm-exe/package_layout.c

src/ntvdm-exe/package_layout.c

695f0504c0ebc391235dd73414ab0f880b3d09ff7e259c1aa6504f2ba57a1af4

Package paths use executable-relative media and original COMMAND shell buffer bounds (64 bytes) and original MAX_PATH+12 filename shape; guest remains unmodified.

Reviewed preimage SHA256 695f0504c0ebc391235dd73414ab0f880b3d09ff7e259c1aa6504f2ba57a1af4. Current SHA256 695f0504c0ebc391235dd73414ab0f880b3d09ff7e259c1aa6504f2ba57a1af4.

### 1798 src/ntvdm-exe/package_layout.h

src/ntvdm-exe/package_layout.h

c82409aa51af3dc0e684a244a5fe8fdaa6a73afd3d931c114e69bb3a2159e18b

Package API documents original shell bounds, immutable root and PIF override; declarations match implementations.

Reviewed preimage SHA256 c82409aa51af3dc0e684a244a5fe8fdaa6a73afd3d931c114e69bb3a2159e18b. Current SHA256 c82409aa51af3dc0e684a244a5fe8fdaa6a73afd3d931c114e69bb3a2159e18b.

### 1799 src/ntvdm-exe/command/include/command_launch.h

src/ntvdm-exe/command/include/command_launch.h

d72507d85abfc2e2d6982f27d97db706c2037ad2107aa6d087f0a298589edbb6

Launch-start single-use object, borrowed frontend/execution capabilities during call, caller owns returned PROCESS_INFORMATION. Preparation remains B, actual product launch F.

Reviewed preimage SHA256 d72507d85abfc2e2d6982f27d97db706c2037ad2107aa6d087f0a298589edbb6. Current SHA256 d72507d85abfc2e2d6982f27d97db706c2037ad2107aa6d087f0a298589edbb6.

### 1800 src/ntvdm-exe/command/source/mvdm_command_binding.c

src/ntvdm-exe/command/source/mvdm_command_binding.c

77768cdf5c39269ec1f3bea24788dc107d6d624976903d1eac7a1acbd2c01b63

COMMAND service table binds actual cmdXformEnvironment, DEM location and B capture/finish providers. Existing OEM/native environment semantics reused rather than duplicated.

Reviewed preimage SHA256 77768cdf5c39269ec1f3bea24788dc107d6d624976903d1eac7a1acbd2c01b63. Current SHA256 77768cdf5c39269ec1f3bea24788dc107d6d624976903d1eac7a1acbd2c01b63.

### 1801 src/ntvdm-exe/debugger/register_exports.c

src/ntvdm-exe/debugger/register_exports.c

05ed62c9bee149eaf16322f120c4f7b1573f137a25cd086d416ccba3005cecb0

Public debugger setters WINAPI adapters call internal __cdecl CCPU accessors; scalar widths USHORT/ULONG. Exact x86 callee-pop export boundary for XP NTVDMD.

Reviewed preimage SHA256 05ed62c9bee149eaf16322f120c4f7b1573f137a25cd086d416ccba3005cecb0. Current SHA256 05ed62c9bee149eaf16322f120c4f7b1573f137a25cd086d416ccba3005cecb0.

### 1802 src/ntvdm-exe/frontend/vm_frontend.c

src/ntvdm-exe/frontend/vm_frontend.c

422bc72c8b2add8909af5eb48f5e0013c73044812ba58df0cedf02685d5096ef

Per-VM frontend registry uses payload/VM/incarnation, generation/sequence validation and joined I/O service lifetime; callback dispatch does not own tasks.

Reviewed preimage SHA256 422bc72c8b2add8909af5eb48f5e0013c73044812ba58df0cedf02685d5096ef. Current SHA256 422bc72c8b2add8909af5eb48f5e0013c73044812ba58df0cedf02685d5096ef.

### 1803 src/ntvdm-exe/frontend/vm_frontend.h

src/ntvdm-exe/frontend/vm_frontend.h

474c15fc4d73e41bd819a7112b94bcc5892dd245c34cd2f6236cd58535af663c

VM frontend API declarations preserve owner/callback separation and returned capability ownership.

Reviewed preimage SHA256 474c15fc4d73e41bd819a7112b94bcc5892dd245c34cd2f6236cd58535af663c. Current SHA256 474c15fc4d73e41bd819a7112b94bcc5892dd245c34cd2f6236cd58535af663c.

### 1804 src/ntvdm-exe/frontend/vm_host.c

src/ntvdm-exe/frontend/vm_host.c

dbbb225225c45b8c4cb656681118a20583d4cb92b01529195a0782c1bf523e3f

VM payload pins guard lifetime; close rejects new acquire, waits users, then destroys callbacks. No lock spans RPC/joins. Two capabilities returned or both closed on failure.

Reviewed preimage SHA256 dbbb225225c45b8c4cb656681118a20583d4cb92b01529195a0782c1bf523e3f. Current SHA256 dbbb225225c45b8c4cb656681118a20583d4cb92b01529195a0782c1bf523e3f.

### 1805 src/ntvdm-exe/frontend/vm_host.h

src/ntvdm-exe/frontend/vm_host.h

d5cd2f91e645b8516062ed942397be987fe70a93c3ed90d72943e56061aa0951

VM host API explicitly off CPU/I/O callback threads; borrowed registry lifetime until callers stop, owned returned capabilities.

Reviewed preimage SHA256 d5cd2f91e645b8516062ed942397be987fe70a93c3ed90d72943e56061aa0951. Current SHA256 d5cd2f91e645b8516062ed942397be987fe70a93c3ed90d72943e56061aa0951.

### 1806 src/ntvdm-exe/redir/mvdm_redirector_worker_copy.c

src/ntvdm-exe/redir/mvdm_redirector_worker_copy.c

e6eb5a992bcea533f75c0500f0c2a6adbac5d31f4aef50041cd51395b523fbc5

Redirector copies obtain effective guest address then checked machine memory copy; no raw selector-as-host-pointer or modern native IO_STATUS_BLOCK duplication.

Reviewed preimage SHA256 e6eb5a992bcea533f75c0500f0c2a6adbac5d31f4aef50041cd51395b523fbc5. Current SHA256 e6eb5a992bcea533f75c0500f0c2a6adbac5d31f4aef50041cd51395b523fbc5.

### 1807 src/ntvdm-exe/session/session.c

src/ntvdm-exe/session/session.c

f020f2432dc2b0535359d7a8edf8cdea35fe261f00fb987fa2b7fdceb9bdd2e3

Session validates version/size/state, thread ownership and leases; resource cleanup precedes console close then machine lease end. Existing B host context owns lower mechanisms.

Reviewed preimage SHA256 f020f2432dc2b0535359d7a8edf8cdea35fe261f00fb987fa2b7fdceb9bdd2e3. Current SHA256 f020f2432dc2b0535359d7a8edf8cdea35fe261f00fb987fa2b7fdceb9bdd2e3.

### 1808 src/ntvdm-exe/session/session.h

src/ntvdm-exe/session/session.h

38888f2ef1e3fef6af145a01c68ba79bbe89a8872dc3c0545a5f74d13516a398

Session carrier is project-local ABI16, never guest structure. __cdecl session_thread_current explicit for /Gz WOW provider caller; not XP TEB substitute.

Reviewed preimage SHA256 38888f2ef1e3fef6af145a01c68ba79bbe89a8872dc3c0545a5f74d13516a398. Current SHA256 38888f2ef1e3fef6af145a01c68ba79bbe89a8872dc3c0545a5f74d13516a398.

### 1809 src/ntvdm-exe/softpc/mvdm_a20.c

src/ntvdm-exe/softpc/mvdm_a20.c

330de42e6a15205de915883ed038ee398c6430c5fb02385113aef54c0d27db79

A20 facade delegates enable/disable/query to single actual CCPU SAS wrapping provider, no second mask.

Reviewed preimage SHA256 330de42e6a15205de915883ed038ee398c6430c5fb02385113aef54c0d27db79. Current SHA256 330de42e6a15205de915883ed038ee398c6430c5fb02385113aef54c0d27db79.

### 1810 src/ntvdm-exe/softpc/mvdm_dpmi_binding.c

src/ntvdm-exe/softpc/mvdm_dpmi_binding.c

1663530ba3d35ffa72cbfc6dbe59ec5c17fc834b5781760f47901072c6aabd1b

Complete CPU/DPMI immutable provider tables use explicit __cdecl CCPU functions, original register/descriptor/SAS/ICA and delayed IRQ operations, signed NTSTATUS virtual memory returns. B callback consumer contracts checked against providers.

Reviewed preimage SHA256 1663530ba3d35ffa72cbfc6dbe59ec5c17fc834b5781760f47901072c6aabd1b. Current SHA256 1663530ba3d35ffa72cbfc6dbe59ec5c17fc834b5781760f47901072c6aabd1b.

### 1811 src/ntvdm-exe/softpc/mvdm_softpc_guest_memory.c

src/ntvdm-exe/softpc/mvdm_softpc_guest_memory.c

ae6483ecf1411ce02aabc41ae8b554f75b1f55f7f4fedd3d8f872e084738e667

Guest-memory begin/end scoped to active session lease; CCPU acquire/release retains current B lease object, no unconditional host pointer cache.

Reviewed preimage SHA256 ae6483ecf1411ce02aabc41ae8b554f75b1f55f7f4fedd3d8f872e084738e667. Current SHA256 ae6483ecf1411ce02aabc41ae8b554f75b1f55f7f4fedd3d8f872e084738e667.

### 1812 src/ntvdm-exe/softpc/mvdm_standalone_worker.c

src/ntvdm-exe/softpc/mvdm_standalone_worker.c

979a3c681812ebb766fa17188ad3e4c868ff645a5af675fa14a36fe0c5dd5dbf

Standalone startup composes providers before guest entry, authenticates worker, selects character IO then session/WOW/memory. Cleanup stops observer/lifecycle, joins VM frontends, retains state on busy cleanup; original host timer/event producers stop first.

Reviewed preimage SHA256 979a3c681812ebb766fa17188ad3e4c868ff645a5af675fa14a36fe0c5dd5dbf. Current SHA256 979a3c681812ebb766fa17188ad3e4c868ff645a5af675fa14a36fe0c5dd5dbf.

### 1813 src/ntvdm-exe/softpc/mvdm_vm_execute.c

src/ntvdm-exe/softpc/mvdm_vm_execute.c

bf24d9d0d02f5c28cf10ae16ee2517507cc5889ee7b130ab07dce558a499a1f0

VM execute borrows launch context then closes both, waits child or invalidation. GetExitCodeProcess read after signaled object accepts259 as terminal; cancellation retires authenticated frontend without fabricated completion.

Reviewed preimage SHA256 bf24d9d0d02f5c28cf10ae16ee2517507cc5889ee7b130ab07dce558a499a1f0. Current SHA256 bf24d9d0d02f5c28cf10ae16ee2517507cc5889ee7b130ab07dce558a499a1f0.

### 1814 src/ntvdm-exe/softpc/mvdm_vm_executor.c

src/ntvdm-exe/softpc/mvdm_vm_executor.c

826fe5dc55fc9f307e97484153b1dba81676d1923bafcbaa946b2bae6ea03584

Executor actual threadpool work: continuation token admitted synchronously, per-VM incarnation serialization off CPU, no executor lock across ICA; joins I/O before free/completion. Explicit failure rollback keeps launch ownership with caller.

Reviewed preimage SHA256 826fe5dc55fc9f307e97484153b1dba81676d1923bafcbaa946b2bae6ea03584. Current SHA256 826fe5dc55fc9f307e97484153b1dba81676d1923bafcbaa946b2bae6ea03584.

### 1815 src/ntvdm-exe/softpc/mvdm_vm_io.c

src/ntvdm-exe/softpc/mvdm_vm_io.c

4af68cbf8b3ca456868632fb3439fec15d2b7e56386373e955b695bdb3c8d261

VM IO callback table dispatches through existing B provider with four cancellation handles; wire/frontend result separate from guest state.

Reviewed preimage SHA256 4af68cbf8b3ca456868632fb3439fec15d2b7e56386373e955b695bdb3c8d261. Current SHA256 4af68cbf8b3ca456868632fb3439fec15d2b7e56386373e955b695bdb3c8d261.

### 1816 src/ntvdm-exe/softpc/ntvdm_dos_observer.c

`src/ntvdm-exe/softpc/ntvdm_dos_observer.c`

`3f7f5b3a5733b361e0eb3a4ccad22eae6f96e6ff5d4473445bf398b5cb5cf54d`

`3f7f5b3a5733b361e0eb3a4ccad22eae6f96e6ff5d4473445bf398b5cb5cf54d`

VDDInstallUserHook create/terminate -> worker_task_observer -> common BaseClient observation; active_psp is worker-global PSP, so known duplicate-PSP identity defect remains; not a new XP migration finding or proof of correct out-of-order completion.

Reviewed preimage SHA256 3f7f5b3a5733b361e0eb3a4ccad22eae6f96e6ff5d4473445bf398b5cb5cf54d. Current SHA256 3f7f5b3a5733b361e0eb3a4ccad22eae6f96e6ff5d4473445bf398b5cb5cf54d.

### 1817 src/ntvdm-exe/softpc/v7_pointer_binding.c

`src/ntvdm-exe/softpc/v7_pointer_binding.c`

`d8fd62322f37f8b42ee9d672660926f835af3a28091ca7be3c17c5a3800d6893`

`d8fd62322f37f8b42ee9d672660926f835af3a28091ca7be3c17c5a3800d6893`

Original EGA_planes/paint_v7ptr/clear_v7ptr -> compat graphics V7 pointer; validates pattern offset before borrowing original planes, no duplicate VGA state.

Reviewed preimage SHA256 d8fd62322f37f8b42ee9d672660926f835af3a28091ca7be3c17c5a3800d6893. Current SHA256 d8fd62322f37f8b42ee9d672660926f835af3a28091ca7be3c17c5a3800d6893.

### 1818 src/ntvdm-exe/softpc/include/mvdm_a20.h

`src/ntvdm-exe/softpc/include/mvdm_a20.h`

`820597d78b71e38d449e6dfe52421ccfc7716f4e76b716974effe1aa68ce74bb`

`820597d78b71e38d449e6dfe52421ccfc7716f4e76b716974effe1aa68ce74bb`

Original SAS A20 declarations, actual C implementations; no autonomous replacement algorithm.

Reviewed preimage SHA256 820597d78b71e38d449e6dfe52421ccfc7716f4e76b716974effe1aa68ce74bb. Current SHA256 820597d78b71e38d449e6dfe52421ccfc7716f4e76b716974effe1aa68ce74bb.

### 1819 src/ntvdm-exe/softpc/include/mvdm_dpmi_binding.h

`src/ntvdm-exe/softpc/include/mvdm_dpmi_binding.h`

`48433dcbfce36d94dda4ccfcd46f477061cdfcc73d47d243e99e81c85f24bb2e`

`48433dcbfce36d94dda4ccfcd46f477061cdfcc73d47d243e99e81c85f24bb2e`

ntvdm_dpmi_initialize declaration consumed by worker assembly; provider binding, not private XP selector identity.

Reviewed preimage SHA256 48433dcbfce36d94dda4ccfcd46f477061cdfcc73d47d243e99e81c85f24bb2e. Current SHA256 48433dcbfce36d94dda4ccfcd46f477061cdfcc73d47d243e99e81c85f24bb2e.

### 1820 src/ntvdm-exe/softpc/include/mvdm_softpc_guest_memory.h

`src/ntvdm-exe/softpc/include/mvdm_softpc_guest_memory.h`

`d195a9719f670ffb21d7aaa21cdd00ca848c35dfd6135243dd09e53225b547f9`

`d195a9719f670ffb21d7aaa21cdd00ca848c35dfd6135243dd09e53225b547f9`

CCPU guest-memory acquire/release provider declarations and worker session scope; access and lease retain exact existing C owner.

Reviewed preimage SHA256 d195a9719f670ffb21d7aaa21cdd00ca848c35dfd6135243dd09e53225b547f9. Current SHA256 d195a9719f670ffb21d7aaa21cdd00ca848c35dfd6135243dd09e53225b547f9.

### 1821 src/ntvdm-exe/softpc/include/mvdm_standalone_worker.h

`src/ntvdm-exe/softpc/include/mvdm_standalone_worker.h`

`9fb5d59c573c33ba673df7d06eeb298f4bf03b01caf55db4398d863fb06a3a6c`

`9fb5d59c573c33ba673df7d06eeb298f4bf03b01caf55db4398d863fb06a3a6c`

Standalone worker composition accessors; session owns frontend/executor until rundown, no newly invented XP ABI.

Reviewed preimage SHA256 9fb5d59c573c33ba673df7d06eeb298f4bf03b01caf55db4398d863fb06a3a6c. Current SHA256 9fb5d59c573c33ba673df7d06eeb298f4bf03b01caf55db4398d863fb06a3a6c.

### 1822 src/ntvdm-exe/softpc/include/mvdm_vm_execute.h

`src/ntvdm-exe/softpc/include/mvdm_vm_execute.h`

`bdd1a12f78291931b7af0708b332d575757299caca1c8cfdd1882b4d4a8af04a`

`bdd1a12f78291931b7af0708b332d575757299caca1c8cfdd1882b4d4a8af04a`

Off-CPU command execution entry; prepared request is borrowed, NTSRV remains completion authority.

Reviewed preimage SHA256 bdd1a12f78291931b7af0708b332d575757299caca1c8cfdd1882b4d4a8af04a. Current SHA256 bdd1a12f78291931b7af0708b332d575757299caca1c8cfdd1882b4d4a8af04a.

### 1823 src/ntvdm-exe/softpc/include/mvdm_vm_executor.h

`src/ntvdm-exe/softpc/include/mvdm_vm_executor.h`

`0a845891a502588c52a6127638a956e4ffda4cf254179701f7b8ad7f6df19cca`

`0a845891a502588c52a6127638a956e4ffda4cf254179701f7b8ad7f6df19cca`

VM executor create/submit/rundown lifecycle; ownership transfers on successful submit only, actual cross-thread worker dispatch.

Reviewed preimage SHA256 0a845891a502588c52a6127638a956e4ffda4cf254179701f7b8ad7f6df19cca. Current SHA256 0a845891a502588c52a6127638a956e4ffda4cf254179701f7b8ad7f6df19cca.

### 1824 src/ntvdm-exe/softpc/include/mvdm_vm_io.h

`src/ntvdm-exe/softpc/include/mvdm_vm_io.h`

`8fc38e0353b27584edb27cf20fb56a54a03b6b942f01d93dc4f1beb25f6b06f4`

`8fc38e0353b27584edb27cf20fb56a54a03b6b942f01d93dc4f1beb25f6b06f4`

VM I/O provider declarations use compat vm_io and worker composition, no separate guest memory layout.

Reviewed preimage SHA256 8fc38e0353b27584edb27cf20fb56a54a03b6b942f01d93dc4f1beb25f6b06f4. Current SHA256 8fc38e0353b27584edb27cf20fb56a54a03b6b942f01d93dc4f1beb25f6b06f4.

### 1825 src/ntvdm-exe/softpc/include/ntvdm_dos_observer.h

`src/ntvdm-exe/softpc/include/ntvdm_dos_observer.h`

`7f48520b996f5912b4df26171478896f43160f368b617f3651242c7247aea2c2`

`7f48520b996f5912b4df26171478896f43160f368b617f3651242c7247aea2c2`

Observer slots and producer lifecycle contract; same known worker-global PSP limitation as1816, not fixed by occurrence IDs.

Reviewed preimage SHA256 7f48520b996f5912b4df26171478896f43160f368b617f3651242c7247aea2c2. Current SHA256 7f48520b996f5912b4df26171478896f43160f368b617f3651242c7247aea2c2.

### 1826 src/ntvdm-exe/win32/command_process_compat.c

`src/ntvdm-exe/win32/command_process_compat.c`

`9a8de5359153184c432fc1c1410113afe5c409288b408b57f78dbb6bad0c6979`

`9a8de5359153184c432fc1c1410113afe5c409288b408b57f78dbb6bad0c6979`

ntvdm_command_launch_start -> suspended CreateProcessA -> nthook_install -> ResumeThread; startup rollback aborts only unhanded child, copied capabilities/standard handles released; once-only launch interlock.

Reviewed preimage SHA256 9a8de5359153184c432fc1c1410113afe5c409288b408b57f78dbb6bad0c6979. Current SHA256 9a8de5359153184c432fc1c1410113afe5c409288b408b57f78dbb6bad0c6979.

### 1827 src/ntvdm-exe/win32/console_client.c

`src/ntvdm-exe/win32/console_client.c`

`878dd23c80e6f73ec8bc5c8e1c87938c977339a44c21992c8d21f581af269422`

`878dd23c80e6f73ec8bc5c8e1c87938c977339a44c21992c8d21f581af269422`

Session console endpoint -> worker_base_io_* and compat activation; C ICA lock/unlock/DoMouseInterrupt bound directly at composition; stop/drain publisher/input before freeing endpoint.

Reviewed preimage SHA256 878dd23c80e6f73ec8bc5c8e1c87938c977339a44c21992c8d21f581af269422. Current SHA256 878dd23c80e6f73ec8bc5c8e1c87938c977339a44c21992c8d21f581af269422.

### 1828 src/ntvdm-exe/win32/console_client.h

`src/ntvdm-exe/win32/console_client.h`

`3bfa9c55dd9aaeb45a8841402bcf3817eb193a28a49d409f471633f249c17af4`

`3bfa9c55dd9aaeb45a8841402bcf3817eb193a28a49d409f471633f249c17af4`

Console client public declarations preserve WINAPI and host handle widths; consumers standalone worker, COMMAND launch and original host bindings.

Reviewed preimage SHA256 3bfa9c55dd9aaeb45a8841402bcf3817eb193a28a49d409f471633f249c17af4. Current SHA256 3bfa9c55dd9aaeb45a8841402bcf3817eb193a28a49d409f471633f249c17af4.

### 1829 src/ntvdm-exe/win32/worker_lifecycle.c

`src/ntvdm-exe/win32/worker_lifecycle.c`

`9609994422e54086d5b5212e3ac518eca1b556180b5062987d8f1635b15ee321`

`9609994422e54086d5b5212e3ac518eca1b556180b5062987d8f1635b15ee321`

Worker lifecycle -> authenticated broker controls and original TerminateVDM/CntrlHandler; WOW ticket resolves W32TerminateTaskTicket; CAS winner and threadpool completion protect cleanup context.

Reviewed preimage SHA256 9609994422e54086d5b5212e3ac518eca1b556180b5062987d8f1635b15ee321. Current SHA256 9609994422e54086d5b5212e3ac518eca1b556180b5062987d8f1635b15ee321.

### 1830 src/ntvdm-exe/win32/worker_lifecycle.h

`src/ntvdm-exe/win32/worker_lifecycle.h`

`6baabfed4e44eeead67388736a312f84d4f3ee5735c877b5958c78ef4c262bf3`

`6baabfed4e44eeead67388736a312f84d4f3ee5735c877b5958c78ef4c262bf3`

Worker lifecycle API shares session and fault event contract with console_client; no XP replacement struct.

Reviewed preimage SHA256 6baabfed4e44eeead67388736a312f84d4f3ee5735c877b5958c78ef4c262bf3. Current SHA256 6baabfed4e44eeead67388736a312f84d4f3ee5735c877b5958c78ef4c262bf3.

### 1831 src/ntvdm-exe/win32/wow_hard_error_decoder.c

`src/ntvdm-exe/win32/wow_hard_error_decoder.c`

`ac0fbcf046ae5c0d4408606b4032890fc3fad5ca4d336d3324399d2f56059be7`

`ac0fbcf046ae5c0d4408606b4032890fc3fad5ca4d336d3324399d2f56059be7`

WOW descriptor decoder preserves source slot identity, compacts valid controls, default and Cancel semantics; original server behavior reused, not displayed-index return.

Reviewed preimage SHA256 ac0fbcf046ae5c0d4408606b4032890fc3fad5ca4d336d3324399d2f56059be7. Current SHA256 ac0fbcf046ae5c0d4408606b4032890fc3fad5ca4d336d3324399d2f56059be7.

### 1832 src/ntvdm-exe/win32/wow_hard_error_dialog.c

`src/ntvdm-exe/win32/wow_hard_error_dialog.c`

`90842c2347c982fafdfa6512df786f7f78e9f9305dd77ecde255d49c534fa31a`

`90842c2347c982fafdfa6512df786f7f78e9f9305dd77ecde255d49c534fa31a`

WOW STATUS_VDM_HARD_ERROR decoder validates exact packed shape and Unicode lengths; public DialogBoxIndirectParamW retains modal result, copies/frees text, rejects unsupported forms.

Reviewed preimage SHA256 90842c2347c982fafdfa6512df786f7f78e9f9305dd77ecde255d49c534fa31a. Current SHA256 90842c2347c982fafdfa6512df786f7f78e9f9305dd77ecde255d49c534fa31a.

### 1833 src/ntvdm-exe/win32/wow_hard_error_dialog.h

`src/ntvdm-exe/win32/wow_hard_error_dialog.h`

`9fb3b6949f8c7e91ee93a1ab9406ba4ee43e8396133bcc22072a68fe415c825d`

`9fb3b6949f8c7e91ee93a1ab9406ba4ee43e8396133bcc22072a68fe415c825d`

Single hard-error function signature plus source-slot decoder shape, consumed by standalone worker registration and private error boundary.

Reviewed preimage SHA256 9fb3b6949f8c7e91ee93a1ab9406ba4ee43e8396133bcc22072a68fe415c825d. Current SHA256 9fb3b6949f8c7e91ee93a1ab9406ba4ee43e8396133bcc22072a68fe415c825d.

### 1834 src/ntvdm-exe/win32/wow_private_unavailable.c

`src/ntvdm-exe/win32/wow_private_unavailable.c`

`cfbf965246cb85ce373323db81a96e59176a8200f87b1a0b55c4619f692b48b3`

`cfbf965246cb85ce373323db81a96e59176a8200f87b1a0b55c4619f692b48b3`

ntvdm_present_hard_error -> local modal provider; unsupported private request remains explicit ERROR_CALL_NOT_IMPLEMENTED session termination rather than fabricated success.

Reviewed preimage SHA256 cfbf965246cb85ce373323db81a96e59176a8200f87b1a0b55c4619f692b48b3. Current SHA256 cfbf965246cb85ce373323db81a96e59176a8200f87b1a0b55c4619f692b48b3.

### 1835 src/ntvwm-exe/console_state.c

`src/ntvwm-exe/console_state.c`

`50c0d84a9ff2a047122265b9eb3bd84bc3a68bd865088be4557633764a353ec8`

`50c0d84a9ff2a047122265b9eb3bd84bc3a68bd865088be4557633764a353ec8`

Native console capture/input/hidden-window guard -> public Win32 Console/USER; geometry and input translation use actual active buffer; guard joins before free, process membership only boundary fact.

Reviewed preimage SHA256 50c0d84a9ff2a047122265b9eb3bd84bc3a68bd865088be4557633764a353ec8. Current SHA256 50c0d84a9ff2a047122265b9eb3bd84bc3a68bd865088be4557633764a353ec8.

### 1836 src/ntvwm-exe/console_state.h

`src/ntvwm-exe/console_state.h`

`c6bb9876247cf8183479d71980702899b3c833845ca1b1e38ec03f914172a8cc`

`c6bb9876247cf8183479d71980702899b3c833845ca1b1e38ec03f914172a8cc`

Native console state header defines carrier/capture/mouse helpers, consumed only NTVWM presentation/execution; not guest VGA ownership.

Reviewed preimage SHA256 c6bb9876247cf8183479d71980702899b3c833845ca1b1e38ec03f914172a8cc. Current SHA256 c6bb9876247cf8183479d71980702899b3c833845ca1b1e38ec03f914172a8cc.

### 1837 src/ntvwm-exe/execution.c

`src/ntvwm-exe/execution.c`

`29e543a3faede0a81694d0b3264d6d0699892520f57caef2c166a376b577e22e`

`29e543a3faede0a81694d0b3264d6d0699892520f57caef2c166a376b577e22e`

Native target -> launch packet validation/duplicated standard handles -> suspended target/nthook/broker BindNativeTarget -> resume; exact request receipt and real exit, stop drains threads without tree kill.

Reviewed preimage SHA256 29e543a3faede0a81694d0b3264d6d0699892520f57caef2c166a376b577e22e. Current SHA256 29e543a3faede0a81694d0b3264d6d0699892520f57caef2c166a376b577e22e.

### 1838 src/ntvwm-exe/execution.h

`src/ntvwm-exe/execution.h`

`ce04f686624588789771d39ebdde446d47617faffae9cfc4f2349a07a6991e9d`

`ce04f686624588789771d39ebdde446d47617faffae9cfc4f2349a07a6991e9d`

Execution owner/callback contract configures before admission and joins on close; real serving-thread handoff, no XP ABI substitute.

Reviewed preimage SHA256 ce04f686624588789771d39ebdde446d47617faffae9cfc4f2349a07a6991e9d. Current SHA256 ce04f686624588789771d39ebdde446d47617faffae9cfc4f2349a07a6991e9d.

### 1839 src/ntvwm-exe/main.c

`src/ntvwm-exe/main.c`

`69cd309eac05bf48b4623d9005673c61f8f4f234e899102b8fbf0ec7ba20ef0a`

`69cd309eac05bf48b4623d9005673c61f8f4f234e899102b8fbf0ec7ba20ef0a`

NTVWM composition -> worker-base/common broker plus native execution/presentation; GUI one-shot avoids character carrier; CUI receipt/I/O checkpoint retains NTSRV authority and joined cleanup.

Reviewed preimage SHA256 69cd309eac05bf48b4623d9005673c61f8f4f234e899102b8fbf0ec7ba20ef0a. Current SHA256 69cd309eac05bf48b4623d9005673c61f8f4f234e899102b8fbf0ec7ba20ef0a.

### 1840 src/ntvwm-exe/next_command.c

`src/ntvwm-exe/next_command.c`

`6136185c146b24f9ed9495d9fe07cd0082c111753ddcdeca2607d405ff02e77d`

`6136185c146b24f9ed9495d9fe07cd0082c111753ddcdeca2607d405ff02e77d`

GetNextNativeCommand owns packet and attached sender/execution/frontend handles; complete APIs keep exact request; dispose zeroes and releases only owned attachments.

Reviewed preimage SHA256 6136185c146b24f9ed9495d9fe07cd0082c111753ddcdeca2607d405ff02e77d. Current SHA256 6136185c146b24f9ed9495d9fe07cd0082c111753ddcdeca2607d405ff02e77d.

### 1841 src/ntvwm-exe/next_command.h

`src/ntvwm-exe/next_command.h`

`c3925fe7c06150775250189886d492376bc748fdc8cc5b30f38b192657e66aaf`

`c3925fe7c06150775250189886d492376bc748fdc8cc5b30f38b192657e66aaf`

Next-command attachment declaration matches unpack/complete/dispose consumer; no local target-exit authority.

Reviewed preimage SHA256 c3925fe7c06150775250189886d492376bc748fdc8cc5b30f38b192657e66aaf. Current SHA256 c3925fe7c06150775250189886d492376bc748fdc8cc5b30f38b192657e66aaf.

### 1842 src/ntvwm-exe/presentation.c

`src/ntvwm-exe/presentation.c`

`74ddc25d98502275a685f83d04d9db61d2182746822dfb7e6916919538ecc05e`

`74ddc25d98502275a685f83d04d9db61d2182746822dfb7e6916919538ecc05e`

Native presentation -> frontend channel and compat publication; validates cell geometry/configuration, final capture and exact presentation barrier, unused-key FIFO return; drains outside callback transport lock.

Reviewed preimage SHA256 74ddc25d98502275a685f83d04d9db61d2182746822dfb7e6916919538ecc05e. Current SHA256 74ddc25d98502275a685f83d04d9db61d2182746822dfb7e6916919538ecc05e.

### 1843 src/ntvwm-exe/presentation.h

`src/ntvwm-exe/presentation.h`

`c40422a1889e4a63d41754077da2c133dcb46baa66b406bdd6926f7a1ca4e3d6`

`c40422a1889e4a63d41754077da2c133dcb46baa66b406bdd6926f7a1ca4e3d6`

Presentation header documents borrowed authenticated endpoints and explicit begin/end, no implicit activation from frames; current implementation conforms.

Reviewed preimage SHA256 c40422a1889e4a63d41754077da2c133dcb46baa66b406bdd6926f7a1ca4e3d6. Current SHA256 c40422a1889e4a63d41754077da2c133dcb46baa66b406bdd6926f7a1ca4e3d6.

### 1844 src/run16-exe/bootstrap_client.c

`src/run16-exe/bootstrap_client.c`

`07fdc093fa8d189b20b6497e1d5e9261be9135bd849d5a22ec35284e83d7a33f`

`07fdc093fa8d189b20b6497e1d5e9261be9135bd849d5a22ec35284e83d7a33f`

Bootstrap release closes only local broker-issued references, no child termination or restoration fabrication.

Reviewed preimage SHA256 07fdc093fa8d189b20b6497e1d5e9261be9135bd849d5a22ec35284e83d7a33f. Current SHA256 07fdc093fa8d189b20b6497e1d5e9261be9135bd849d5a22ec35284e83d7a33f.

### 1845 src/run16-exe/frontend_bootstrap.h

`src/run16-exe/frontend_bootstrap.h`

`a0f3b5f6af93a113f69255c03fca7454e8820999909581440125a99b457ca58d`

`a0f3b5f6af93a113f69255c03fca7454e8820999909581440125a99b457ca58d`

Frontend connection struct represents local HANDLEs; NTSRV StartFrontend provides identity and lifetime.

Reviewed preimage SHA256 a0f3b5f6af93a113f69255c03fca7454e8820999909581440125a99b457ca58d. Current SHA256 a0f3b5f6af93a113f69255c03fca7454e8820999909581440125a99b457ca58d.

### 1846 src/run16-exe/frontend_scope.c

`src/run16-exe/frontend_scope.c`

`f9c4f5508fbfb339cf71e6fcaf72931e7b8a570407b2bae1eb9abadd6a6828c6`

`f9c4f5508fbfb339cf71e6fcaf72931e7b8a570407b2bae1eb9abadd6a6828c6`

Frontend scope -> authenticated BindConsoleContext/RetainFrontendRoot/StartFrontend; one-hop seed and stream mask consumed, duplicate handles owned locally, exact receipt wait then broker restoration.

Reviewed preimage SHA256 f9c4f5508fbfb339cf71e6fcaf72931e7b8a570407b2bae1eb9abadd6a6828c6. Current SHA256 f9c4f5508fbfb339cf71e6fcaf72931e7b8a570407b2bae1eb9abadd6a6828c6.

### 1847 src/run16-exe/frontend_scope.h

`src/run16-exe/frontend_scope.h`

`fc2e04ff93d7dc4df12ad1eb487f9d3fe8e93c1518aa3f79d1cfce5056116a74`

`fc2e04ff93d7dc4df12ad1eb487f9d3fe8e93c1518aa3f79d1cfce5056116a74`

Scope declarations document seed borrowing and finish-before-disconnect, matched by main and native request client.

Reviewed preimage SHA256 fc2e04ff93d7dc4df12ad1eb487f9d3fe8e93c1518aa3f79d1cfce5056116a74. Current SHA256 fc2e04ff93d7dc4df12ad1eb487f9d3fe8e93c1518aa3f79d1cfce5056116a74.

### 1848 src/run16-exe/image_classification.c

`src/run16-exe/image_classification.c`

`785bf1185188d39debbe3359fb138d90e501eb7d41d0b58e640d1910f897625b`

`785bf1185188d39debbe3359fb138d90e501eb7d41d0b58e640d1910f897625b`

Native classification delegates common_native_image SEC_IMAGE metadata then machine/subsystem mapping; no guessed PE parser or NT4 structure dependency.

Reviewed preimage SHA256 785bf1185188d39debbe3359fb138d90e501eb7d41d0b58e640d1910f897625b. Current SHA256 785bf1185188d39debbe3359fb138d90e501eb7d41d0b58e640d1910f897625b.

### 1849 src/run16-exe/image_classification.h

`src/run16-exe/image_classification.h`

`ab0b7b3082611aed155b1f6208c8d9a732e089c9948c392c7c6b5925ca21682c`

`ab0b7b3082611aed155b1f6208c8d9a732e089c9948c392c7c6b5925ca21682c`

Classification header retains full native launch type output, same producer/consumer contract.

Reviewed preimage SHA256 ab0b7b3082611aed155b1f6208c8d9a732e089c9948c392c7c6b5925ca21682c. Current SHA256 ab0b7b3082611aed155b1f6208c8d9a732e089c9948c392c7c6b5925ca21682c.

### 1850 src/run16-exe/launch_options.c

`src/run16-exe/launch_options.c`

`2f3dd4fe3d0f2f892e351a73ee25297bd3ddd56f851e0dc05eb812a0bcfecfd8`

`2f3dd4fe3d0f2f892e351a73ee25297bd3ddd56f851e0dc05eb812a0bcfecfd8`

Launch prefix parser only accepts one --wait and preserves command slice; rejects retired style flags, no guest command rewrite.

Reviewed preimage SHA256 2f3dd4fe3d0f2f892e351a73ee25297bd3ddd56f851e0dc05eb812a0bcfecfd8. Current SHA256 2f3dd4fe3d0f2f892e351a73ee25297bd3ddd56f851e0dc05eb812a0bcfecfd8.

### 1851 src/run16-exe/launch_options.h

`src/run16-exe/launch_options.h`

`8a08f894f22a0e7a85c667eec2ce28e0d12a162ea5791bfb89663ea1509c9fa2`

`8a08f894f22a0e7a85c667eec2ce28e0d12a162ea5791bfb89663ea1509c9fa2`

Options header owns no storage, main keeps original command buffer alive through launch.

Reviewed preimage SHA256 8a08f894f22a0e7a85c667eec2ce28e0d12a162ea5791bfb89663ea1509c9fa2. Current SHA256 8a08f894f22a0e7a85c667eec2ce28e0d12a162ea5791bfb89663ea1509c9fa2.

### 1852 src/run16-exe/main.c

`src/run16-exe/main.c`

`e4ae3440fea72ab1aebfe16de6a9172f6dc0c138095bbdd798bb9b2fed2a1280`

`e4ae3440fea72ab1aebfe16de6a9172f6dc0c138095bbdd798bb9b2fed2a1280`

Run16 -> original BaseCreateVDMEnvironment/BaseCheckVDM/BaseCheckForVDM plus broker worker reservation; explicit stream triple and package WIN16DIR, PIF new-console subtype preserved; native path uses exact broker receipt.

Reviewed preimage SHA256 e4ae3440fea72ab1aebfe16de6a9172f6dc0c138095bbdd798bb9b2fed2a1280. Current SHA256 e4ae3440fea72ab1aebfe16de6a9172f6dc0c138095bbdd798bb9b2fed2a1280.

### 1853 src/run16-exe/native_request_client.c

`src/run16-exe/native_request_client.c`

`ce83bfdded8a9abaac1d59662faf164333a891b666d5b6d80d5c319a19cc1258`

`ce83bfdded8a9abaac1d59662faf164333a891b666d5b6d80d5c319a19cc1258`

Native request serialization uses common_native_application_path and native_launch pack, strips wire capability values, submits once via broker and frees payload; finish validates request/output pointers.

Reviewed preimage SHA256 ce83bfdded8a9abaac1d59662faf164333a891b666d5b6d80d5c319a19cc1258. Current SHA256 ce83bfdded8a9abaac1d59662faf164333a891b666d5b6d80d5c319a19cc1258.

### 1854 src/run16-exe/native_request_client.h

`src/run16-exe/native_request_client.h`

`1bdca2c00607dd98a8f0c671a5227612137f55e71cd6791fa45d63987872b102`

`1bdca2c00607dd98a8f0c671a5227612137f55e71cd6791fa45d63987872b102`

Native request header separates diagnostic target handle from authenticated completion; consumed by scope only.

Reviewed preimage SHA256 1bdca2c00607dd98a8f0c671a5227612137f55e71cd6791fa45d63987872b102. Current SHA256 1bdca2c00607dd98a8f0c671a5227612137f55e71cd6791fa45d63987872b102.

### 1855 src/vdmredir-dll/source/mvdm_redirector_dll_entry.c

`src/vdmredir-dll/source/mvdm_redirector_dll_entry.c`

`f065929487accaa65e3dc1e75d2719913ab2fba9337e6943814d3db5e473da50`

`f065929487accaa65e3dc1e75d2719913ab2fba9337e6943814d3db5e473da50`

VDMREDIR loader WINAPI wrapper -> original VrDllInitialize; units.cmake uses /entry:mvdm_vdmredir_dll_entry@12 and original vdmredir.def. Comment says NT4 but selected provider is migrated C source, no ABI gap proved.

Reviewed preimage SHA256 f065929487accaa65e3dc1e75d2719913ab2fba9337e6943814d3db5e473da50. Current SHA256 f065929487accaa65e3dc1e75d2719913ab2fba9337e6943814d3db5e473da50.

### 1856 src/worker-base/connection.c

`src/worker-base/connection.c`

`9b88445427acf5ec599fe07743fc3806839c69c2ec43e119c7f83ecbf324e810`

`9b88445427acf5ec599fe07743fc3806839c69c2ec43e119c7f83ecbf324e810`

Worker connection thin common BaseClient facade; controls borrowed until disconnect, IO close reports RELEASE_BEGIN then closes endpoints before RELEASED, no private service duplicate.

Reviewed preimage SHA256 9b88445427acf5ec599fe07743fc3806839c69c2ec43e119c7f83ecbf324e810. Current SHA256 9b88445427acf5ec599fe07743fc3806839c69c2ec43e119c7f83ecbf324e810.

### 1857 src/worker-base/connection.h

`src/worker-base/connection.h`

`07a9aa207dee1dce9a1c676a050d7d33188e13aa1baa26fe2fb68d5451fe4889`

`07a9aa207dee1dce9a1c676a050d7d33188e13aa1baa26fe2fb68d5451fe4889`

Connection header states owned versus borrowed events and shutdown authority; NTVDM/NTVWM callers follow separate cancel/control semantics.

Reviewed preimage SHA256 07a9aa207dee1dce9a1c676a050d7d33188e13aa1baa26fe2fb68d5451fe4889. Current SHA256 07a9aa207dee1dce9a1c676a050d7d33188e13aa1baa26fe2fb68d5451fe4889.

### 1858 src/worker-base/input_watch.c

`src/worker-base/input_watch.c`

`60f8aba6d4c9bad84514d334b7f54e96f8762b8e83c0dd9b8da53d08bd0e95dd`

`60f8aba6d4c9bad84514d334b7f54e96f8762b8e83c0dd9b8da53d08bd0e95dd`

Input watcher -> compat readiness and owner callbacks on real watcher thread; duplicates wait-only source, priority recheck, ack/rearm, stop join before context free.

Reviewed preimage SHA256 60f8aba6d4c9bad84514d334b7f54e96f8762b8e83c0dd9b8da53d08bd0e95dd. Current SHA256 60f8aba6d4c9bad84514d334b7f54e96f8762b8e83c0dd9b8da53d08bd0e95dd.

### 1859 src/worker-base/input_watch.h

`src/worker-base/input_watch.h`

`0f65be985e6bbdfe42a892293cb0655791c8d6b2426d44ea4c118455697f145f`

`0f65be985e6bbdfe42a892293cb0655791c8d6b2426d44ea4c118455697f145f`

Watcher header matches callbacks/readiness ownership and requires transport cancellation before destroy; no same-thread queue pretending to isolate policy.

Reviewed preimage SHA256 0f65be985e6bbdfe42a892293cb0655791c8d6b2426d44ea4c118455697f145f. Current SHA256 0f65be985e6bbdfe42a892293cb0655791c8d6b2426d44ea4c118455697f145f.

### 1860 src/worker-base/shutdown_close.c

`src/worker-base/shutdown_close.c`

`e69607df1b3f7cb846024383631e47c519dd29e3785518c28c96686e6692e2d4`

`e69607df1b3f7cb846024383631e47c519dd29e3785518c28c96686e6692e2d4`

Shutdown close runs owner inline or grace thread then terminates own carrier; reports actual close result when acknowledgement requested, never process tree.

Reviewed preimage SHA256 e69607df1b3f7cb846024383631e47c519dd29e3785518c28c96686e6692e2d4. Current SHA256 e69607df1b3f7cb846024383631e47c519dd29e3785518c28c96686e6692e2d4.

### 1861 src/worker-base/task_observation.c

`src/worker-base/task_observation.c`

`4c6e02334c1de05506ea4ba1ffa85bf54c9dabda642970afe6938c4d3e0f469a`

`4c6e02334c1de05506ea4ba1ffa85bf54c9dabda642970afe6938c4d3e0f469a`

Observation FIFO transports distinct CPU facts to RPC thread; bounded offer records GAP on loss, drains then cancellation joins; it does not repair upstream PSP ambiguity or become lifecycle authority.

Reviewed preimage SHA256 4c6e02334c1de05506ea4ba1ffa85bf54c9dabda642970afe6938c4d3e0f469a. Current SHA256 4c6e02334c1de05506ea4ba1ffa85bf54c9dabda642970afe6938c4d3e0f469a.

### 1862 src/worker-base/task_observation.h

`src/worker-base/task_observation.h`

`113e7e4a5e91756de15c22f3f0e945f4cf20ac3eb236c25e6736c96c0e296616`

`113e7e4a5e91756de15c22f3f0e945f4cf20ac3eb236c25e6736c96c0e296616`

Observation header separates loss from execution failure and documents producer quiescence before drain/stop; actual queue is cross-thread and needed for nonblocking producer.

Reviewed preimage SHA256 113e7e4a5e91756de15c22f3f0e945f4cf20ac3eb236c25e6736c96c0e296616. Current SHA256 113e7e4a5e91756de15c22f3f0e945f4cf20ac3eb236c25e6736c96c0e296616.

### 1863 src/wow32-dll/include/wow_original_class_client_bindings.h

`src/wow32-dll/include/wow_original_class_client_bindings.h`

`b803f0de6ac2d1763980d4077c0c4385659bc992a46c891d7a7f1777ef631950`

`b803f0de6ac2d1763980d4077c0c4385659bc992a46c891d7a7f1777ef631950`

WOW class bindings map original classc/ntcftxt to compat class capture/publish/remove/query; real HWND/class client contexts not native USER private structs; N023/N024 migration and earlier class audit reused.

Reviewed preimage SHA256 b803f0de6ac2d1763980d4077c0c4385659bc992a46c891d7a7f1777ef631950. Current SHA256 b803f0de6ac2d1763980d4077c0c4385659bc992a46c891d7a7f1777ef631950.

### 1864 src/wow32-dll/include/wow_task_parent.h

`src/wow32-dll/include/wow_task_parent.h`

`0fbdd11eb0c4d82be6f81ce62943f64ddc731b9bcd6fadddff2008c672e88a2f`

`0fbdd11eb0c4d82be6f81ce62943f64ddc731b9bcd6fadddff2008c672e88a2f`

Parent query API returns copied WORD only, caller never retains a mapped guest pointer.

Reviewed preimage SHA256 0fbdd11eb0c4d82be6f81ce62943f64ddc731b9bcd6fadddff2008c672e88a2f. Current SHA256 0fbdd11eb0c4d82be6f81ce62943f64ddc731b9bcd6fadddff2008c672e88a2f.

### 1865 src/wow32-dll/include/wow_task_termination.h

`src/wow32-dll/include/wow_task_termination.h`

`7f1f1b4f54b8ee4d8c0bf749d211a646c733ae271ff300f3e80640318cd0d44e`

`7f1f1b4f54b8ee4d8c0bf749d211a646c733ae271ff300f3e80640318cd0d44e`

Termination ticket API uint64 identity -> DLL export; worker lifecycle GetProcAddress uses this exact signature.

Reviewed preimage SHA256 7f1f1b4f54b8ee4d8c0bf749d211a646c733ae271ff300f3e80640318cd0d44e. Current SHA256 7f1f1b4f54b8ee4d8c0bf749d211a646c733ae271ff300f3e80640318cd0d44e.

### 1866 src/wow32-dll/source/wow_class_client.c

`src/wow32-dll/source/wow_class_client.c`

`0c2d2dbb174e5f12cb70ae2478e895ff77a8af5b36cfe07edbda4c1be9e03221`

`0c2d2dbb174e5f12cb70ae2478e895ff77a8af5b36cfe07edbda4c1be9e03221`

RegisterClassWOWA uses XP aligned WNDCLASSA copy and RegisterClassExWOWA four-argument entry; original classc/ntcftxt retained through bound consumers; captured Unicode ownership transfers to caller.

Reviewed preimage SHA256 0c2d2dbb174e5f12cb70ae2478e895ff77a8af5b36cfe07edbda4c1be9e03221. Current SHA256 0c2d2dbb174e5f12cb70ae2478e895ff77a8af5b36cfe07edbda4c1be9e03221.

### 1867 src/wow32-dll/source/wow_control_brush.c

`src/wow32-dll/source/wow_control_brush.c`

`d8fa316ea727c6169f94dd8eff278af0e0e8b5cc5ea552806c98da8ebf581702`

`d8fa316ea727c6169f94dd8eff278af0e0e8b5cc5ea552806c98da8ebf581702`

xxxGetControlBrush XP body now uses HBRUSH and local enrolled WND owner/parent; I017/P9 repair reused, no NT4 DWORD truncation.

Reviewed preimage SHA256 d8fa316ea727c6169f94dd8eff278af0e0e8b5cc5ea552806c98da8ebf581702. Current SHA256 d8fa316ea727c6169f94dd8eff278af0e0e8b5cc5ea552806c98da8ebf581702.

### 1868 src/wow32-dll/source/wow_control_extent_bindings.c

`src/wow32-dll/source/wow_control_extent_bindings.c`

`d06f9e2f65b11bd7cbe6631227b04e87511ea544fd83bb0850e05568baf696fc`

`d06f9e2f65b11bd7cbe6631227b04e87511ea544fd83bb0850e05568baf696fc`

Registered control extents use sizeof actual retained XP WND/control structs with C_ASSERT CBOX/offsets; known FNIDs only, native global class replacement intentionally not performed.

Reviewed preimage SHA256 d06f9e2f65b11bd7cbe6631227b04e87511ea544fd83bb0850e05568baf696fc. Current SHA256 d06f9e2f65b11bd7cbe6631227b04e87511ea544fd83bb0850e05568baf696fc.

### 1869 src/wow32-dll/source/wow_control_fnid.c

`src/wow32-dll/source/wow_control_fnid.c`

`1e1a3f0651fa7a0b5529b6bf105368665ba06aa111c3daf31c30f47d4e3f11d4`

`1e1a3f0651fa7a0b5529b6bf105368665ba06aa111c3daf31c30f47d4e3f11d4`

FNID setter uses XP range check and CLEANEDUP exception with enrolled HWND provider; I/P10 delivered validation reused, no new change needed.

Reviewed preimage SHA256 1e1a3f0651fa7a0b5529b6bf105368665ba06aa111c3daf31c30f47d4e3f11d4. Current SHA256 1e1a3f0651fa7a0b5529b6bf105368665ba06aa111c3daf31c30f47d4e3f11d4.

### 1870 src/wow32-dll/source/wow_control_state.c

`src/wow32-dll/source/wow_control_state.c`

`c46ff1b43886074e3169eac5e56aa2c1231bcd5c4d2c7bfd4b6e4c350066fdbc`

`c46ff1b43886074e3169eac5e56aa2c1231bcd5c4d2c7bfd4b6e4c350066fdbc`

SetWindowState/ClearWindowState bodies verified XP in I022/P10; symbolic NtUserCallHwndParam binding not obsolete syscall numbering; old comment is not functional mismatch.

Reviewed preimage SHA256 c46ff1b43886074e3169eac5e56aa2c1231bcd5c4d2c7bfd4b6e4c350066fdbc. Current SHA256 c46ff1b43886074e3169eac5e56aa2c1231bcd5c4d2c7bfd4b6e4c350066fdbc.

### 1871 src/wow32-dll/source/wow_default_window_bits.c

`src/wow32-dll/source/wow_default_window_bits.c`

`5d7dd998ea36dd67b7ac1ac454e9bb143d72027c59fa2c0b3f764ff59dbe3847`

`5d7dd998ea36dd67b7ac1ac454e9bb143d72027c59fa2c0b3f764ff59dbe3847`

Default-message original XP merge with KPBYTE plus checked zeroing wrapper; P10 evidence reused, dynamic table sizes bounded before guest copy.

Reviewed preimage SHA256 5d7dd998ea36dd67b7ac1ac454e9bb143d72027c59fa2c0b3f764ff59dbe3847. Current SHA256 5d7dd998ea36dd67b7ac1ac454e9bb143d72027c59fa2c0b3f764ff59dbe3847.

### 1872 src/wow32-dll/source/wow_task_parent.c

`src/wow32-dll/source/wow_task_parent.c`

`23a06c0bd92fe87db959b4f406b526c9942a89f17a7dadf334034598029da2a4`

`23a06c0bd92fe87db959b4f406b526c9942a89f17a7dadf334034598029da2a4`

Task parent reads original TDB offsets/signature through protected guest lease, validates selector and self-parent, copies before release; actual caller lifecycle bindings.

Reviewed preimage SHA256 23a06c0bd92fe87db959b4f406b526c9942a89f17a7dadf334034598029da2a4. Current SHA256 23a06c0bd92fe87db959b4f406b526c9942a89f17a7dadf334034598029da2a4.

### 1873 src/wow32-dll/source/wow_task_termination.c

`src/wow32-dll/source/wow_task_termination.c`

`28b5bbe74f0825462a801597df0cdc29d0e60405913216d11b6b20088ffa4555`

`28b5bbe74f0825462a801597df0cdc29d0e60405913216d11b6b20088ffa4555`

W32TerminateTaskTicket authenticates broker ticket -> original W32HungAppNotifyThread on fresh thread; serial gate preserves original global completion slot, threadpool wait owns handler cleanup and reports failure without claiming successful close.

Reviewed preimage SHA256 28b5bbe74f0825462a801597df0cdc29d0e60405913216d11b6b20088ffa4555. Current SHA256 28b5bbe74f0825462a801597df0cdc29d0e60405913216d11b6b20088ffa4555.
