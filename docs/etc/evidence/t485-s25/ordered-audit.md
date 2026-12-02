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

Whole files completed65/1873, remaining1808. Sixty-five unchanged-source conclusions;
no new repairs or pending decisions. Prior35 bounded contract groups are not
added to this whole-file count. Mirror census remains1340/799/1067/273 files,
2250points/39345lines; ordered-audit cumulative delta0points/0lines.
Next ordered disposition is src/compat/base_capture_heap.c.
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
