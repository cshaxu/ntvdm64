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

Whole files completed111/1873, remaining1762. 108 unchanged and three repaired.
Prior35 bounded contract groups are not
added to this whole-file count. Mirror census remains1340/799/1067/273 files,
2250points/39345lines; ordered-audit cumulative delta0points/0lines.
Next ordered disposition is src/compat/mvdm_shadow_registry.c.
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

Confirmed defect: with a graphics context installed, MvdmCloseConsoleHandle delegated non-graphics handles to CloseHandle, then replaced a native failure error with its local ERROR_SUCCESS. NULL therefore produced FALSE with last-error zero. Fixed only the native fallback branch to capture GetLastError immediately on failure, before releasing the lock. No new provider or lifetime state. Existing console_graphics_publication_test now checks NULL returns ERROR_INVALID_HANDLE and an ordinary event closes successfully while the context exists. Parent reports targeted test passed. Build target: `tools/build-fixtures.cmd x86 console-graphics-publication`; existing runner: `test/observation/verify-console-graphics-publication.ps1` (Architecture parameter). Parent owns final package validation.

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

The existing debug_register_binding_test formerly ignored the access byte in its translation stub. It now models a supervisor-only data page and verifies CPL0 succeeds, CPL3 is rejected before copy, and CPL3 succeeds for user-accessible data. Existing overflow, descriptor, failed mapping, task and broadcast tests are retained. Worker target `dpmi-debug-tests` includes debug-register-binding-test.exe; existing runner `test/observation/verify-ccpu-debug-context.ps1 -WorkerBuild <worker output directory>` runs it and ccpu-halt-reset-test.exe. Parent must record execution against final source; this report does not claim new regression passed.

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

Verification required: rebuild existing `ccpu-monitor-boundary-test.exe`, run directly or `test/observation/verify-ccpu-monitor-boundary.ps1 -WorkerBuild <current-worker-build>`. The updated monitor_state_probe covers first/duplicate initialization, original pointers, mode ownership, buffered byte, close identity and thread binding. No tests executed by this agent. No mirror delta.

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
