# T412 S3 entry integration

## Current S3 three-program integration — 2026-09-14

This section supersedes the earlier checkpoint language below.  The formal x86
composition now produces three separate product executables:

- `run16.exe`: the CLI CreateProcess boundary; it selects the original
  classifier, performs original `BaseCheckVDM`/`BaseGetVdmConfigInfo`, starts
  a broker candidate, creates a suspended worker, prepares the authenticated
  reservation, and performs the original `BaseUpdateVDMEntry` parent-side
  registration before resuming the worker.
- `basesrv.exe`: the single RPC endpoint owner.  Its original `srvvdm.c`
  dispatch remains the owner of command records, standard-handle duplication,
  paired parent waits, and exit-code lookup.
- `ntvdm.exe`: the pure worker.  It connects as the prepared OS process and
  retains its original machine-shell command execution shape; it does not
  classify a program or select a task.

The unavailable CSR handle-transfer mechanism is narrowed to authenticated,
generation-scoped local receipts.  Parent/worker wait receipts are always even:
original `BaseSrvGetVDMExitCode` masks bit zero of its HANDLE-shaped parent
identifier, so issuing receipt `1` would silently turn the first wait lookup
into zero.  This is a source-proven adapter requirement, not new task policy.

Focused product evidence passed with a temporary owned `basesrv.exe`:

```text
launcher: Check -> Reserve -> Prepare -> BaseUpdateVDMEntry -> Resume
worker:   Connect -> original BasepGetNextVDMCommand -> follow-up completion
parent:   paired wait signalled -> original BaseCheckForVDM returns 7
```

The test rejects an unreserved process registration, rather than permitting a
fixture to fabricate the former CSR-local process carrier.  It uses the
selected product `opennt-base-client.lib`, `opennt-base-server.lib`, bindings,
transport and generated RPC stub, and map checks reject host CSR transport.

A real staged three-program `MEM.EXE` run (with its observation retained under
`O:\ntvdm64\logs`) then recorded:

```text
BASESRV-S3 phase=connect/check/reserve/prepare   (launcher)
NTVDM-S3 phase=connect                           (worker)
BASESRV-S3 phase=get                             (worker, three calls)
BASESRV-S3 phase=exit-code/disconnect            (launcher)
```

The three current x86 artifacts were rebuilt and copied as `run16.exe`,
`basesrv.exe`, and `ntvdm.exe` in the approved runtime package; `ntvdm32.exe` was not
changed.  Test-owned resident worker/broker PIDs were explicitly stopped after
each observation.  The stage trace is default-off and only activates when
`MVDM_BASESRV_TRACE_PATH` is supplied; it records worker phase/status without
command text or handles.

Concurrent staging evidence also started two `run16.exe MEM.EXE` launchers at
once.  Both independently completed `Check -> Reserve -> Prepare`, each
authenticated a distinct worker and reached repeated original GetNext calls.
Only one `basesrv.exe` endpoint was present; both launcher PIDs exited.  The
two workers are deliberately not selected for cross-launch reuse in S3: that
requires the source-proven readiness/Console eligibility work assigned to S5.
The broker and remaining worker were test-owned and stopped after observation.

## Product BaseClient first-VDM transport checkpoint

The independent x86 `ntvdm.exe` now links the original BaseClient archive with
an explicit replacement for its unavailable NT4 CSR transport.  The original
callers still name `CsrClientCallServer` in source; the admitted private header
maps that declaration to `OpenNtBaseClientCallServer`, preventing the modern
`ntdll` export from satisfying the dependency accidentally.  The new client
binding performs an authenticated local RPC `Connect`, then forwards the
source-shaped `BasepIsFirstVDM` message to the existing real BaseSrv
`BaseSrvIsFirstVDM` owner.  It creates only the original per-process capture
heap; no command, worker, Console, or queue policy was added to the client.

`Verify-BasesrvProduct.mjs` builds a second x86 test client from the product
transport source and generated RPC client stub, starts an owned temporary
`basesrv.exe`, and proves `Connect -> BasepIsFirstVDM -> Disconnect`.  Its map
requires `_OpenNtBaseClientCallServer@16` from `rpc-client.obj` and rejects a
host `_CsrClientCallServer@16`.  The same test requests `BasepGetNextVDMCommand`
and requires `STATUS_UNSUCCESSFUL`: no unimplemented CSR operation may report
success or escape to host CSR.  The complete verifier also retains the original
first-state, typed stream, identity/generation and RPC-rundown cases.

On 2026-09-14 the following passed against a temporary test-owned broker:

```text
cmd /d /c build\M0-T412\S3\product\run-ninja-parallel.cmd run16.exe basesrv.exe ntvdm.exe
node test/tools/audit/Verify-BasesrvProduct.mjs
node test/tools/audit/Verify-Run16Entry.mjs
```

The three EXEs are build artifacts only.  This checkpoint does **not** deliver
DOS command submission, integrated launch reservation/Console membership,
worker creation/registration, `BasepGetNextVDMCommand`, completion, or publication.
Those are still mandatory S3 work; the explicit rejection is a guard against
misrepresenting this link/transport result as guest execution.

## Launcher-owned worker reservation binding

`base_reservation.c` provides the finite native state needed between an
original `CheckVDM` no-worker result and a future worker registration.  It
does not select a task, queue a command, or expose a command wire record.
The broker creates a monotonically unique reservation only for an authenticated
launcher PID/generation, original task ID and service-local Console surrogate.
That numeric ID is correlation only, never worker authority.

Before resuming a newly created worker, the authenticated launcher must submit
its live OS process reference.  The binding duplicates that reference locally,
rejects an exited process, and records its PID.  A connecting worker cannot
nominate an ID: its authenticated PID must match a pre-registered live process;
the binding then records the worker connection generation exactly once.  Wrong
launcher identity, duplicate prepare/claim, changed worker generation and
wrong-owner release are rejected.  Release closes the retained worker reference.

`basesrv-reservation-test.exe` is built from the product
`opennt-base-bindings.lib` and passed on 2026-09-14.  It covers ordered IDs,
wrong-launcher refusal, one worker prepare, authenticated claim, replay refusal,
wrong-owner release and clean destruction.  This is deliberately a binding test,
not an assertion that `run16` has yet created/resumed/registerd a worker or that
the original rollback branch has been called.

The service now owns this table for its lifetime.  On a successful authenticated
worker `Connect`, it attempts a PID/generation claim; a missing reservation
remains an ordinary client connection, while a stale/duplicate prepared worker
fails connection rather than becoming an unbound worker.  The product-linked
`basesrv-service-reservation-test.exe` passed on 2026-09-14: an owned launcher
connection creates a reservation, registers a suspended owned child process,
then the child connection claims that exact task/Console surrogate.  The test
links the real `srvvdm.obj`, BaseSrv bindings, transport archive and process
support provider; it is not a mock server.  Original `CheckVDM` and the RPC
endpoints that create/prepare these records remain the next integration step.

## Launcher process-support dependency

S2's classifier test supplied its own NtCurrentPeb, current TEB and process-heap
functions. That proved the original classification algorithm but left a real
run16 composition dependency unverified. The S3 test removes those definitions
and links the selected adapter-mvdm-host-out/win32/source/opennt_support_rtl.c.
No new process-support implementation is introduced.

The test checks that the provider initializes ImageBaseAddress from the actual
module. Native classification/path services remain selected through the formal
opennt-base-client and opennt-base-bindings archives. Link-map checks require
NtCurrentPeb, opennt_support_current_teb and RtlProcessHeap from support.obj,
not fixture.obj. The support TU is compiled with /Gy so unused unrelated
helpers are not pulled into this focused link. This is not yet the complete
run16 product link or an audit of every helper in that translation unit.

Verify-BrokerOriginalClassifier.mjs now writes under
build/M0-T412/S3/original-classifier and records the process-support selection.
With OPENNT_BROKER_OWNER_BUILD pointing to S2/formal-owners, the actual original
classifier plus real support pass MEM/COMMAND/EDIT DOS, WRITE Win16, absolute
and relative PE, DLL rejection, extension handling and missing-file error tests.
No guest program is executed or modified.

The three BaseInit suffix strings remain fixture-owned initialization, retaining
the original baseinit.c values from lines 270 onward and basedll.h declarations.
Run16 must compose that initialization rather than import the entire Base DLL
initialization shell. Other pending product dependencies include command-tail
handling, actual broker discovery, original launch calls and error propagation.
Removing test-owned process providers is not three-program acceptance and does
not permit deleting the old product entry before its replacement is verified.

## Actual launcher entry checkpoint

The subsequent `src/app/run16_entry.c` composition now supplies those three
suffix values and calls the same original classifier archive. It does not
implement a second image parser. Classification belongs to run16; BaseSrv
receives the classified request, and ntvdm remains the original-shaped worker.
Original BaseClient launch-update calls belong on the launcher side, with
original BaseSrv state updates on the service side, not a worker CLI policy.

The formal generator's explicit x86 `run16.exe` target links the original
classifier and finite path binding, actual process support and original RTL.
Its Console-subsystem CRT wWinMain entry supplies the unmodified command tail.
CommandLineToArgvW decodes the target only; CreateProcess receives a mutable
copy of the original tail. The full historical CreateProcess/CSR product shell
is an excluded dependency; this app-owned native launch uses the public API
under the approved CLI exception, not a copied replacement kernel algorithm.

Commands, from the repository root:

```text
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build/New-T310OriginalSoftpcNinja.ps1 -Architecture x86 -BuildRoot O:/repos.hobby/ntvdm64/build/M0-T412/S3/product -NodeExecutable O:/.nvm/versions/node/v22.22.1/bin/node.exe -ParallelJobs 4
cmd /d /c build\M0-T412\S3\product\run-ninja-parallel.cmd run16.exe
node test/tools/audit/Verify-Run16Entry.mjs
```

Build artifact: build/M0-T412/S3/product/run16.exe, 157,184 bytes,
SHA-256 `7becc9c20ebeb1d6122393e5bee4c6ce579ff3af5741c3b5a5dc71c1232f1d52`.
The fixture builds its own native child beneath S3/entry-tests. Absolute and
relative quoted paths both preserve the exact UTF-16 command tail, including
spaces, empty arguments and backslashes; the child checks inherited directory
and environment, relays stdin to stderr and returns 23. Empty invocation returns
87, and a missing file returns 2. The map selects the original classifier and
excludes the old local VDM provider/machine shell. No CPU is executed in these
native-entry tests; this is not a CCPU or guest regression result.

MEM returns 50 with an explicit unfinished-dispatch diagnostic. This is a
temporary S3 implementation gap, not accepted DOS behavior or the final product
contract. Broker discovery/dispatch, worker creation/registration, DOS/WOW
delivery and original completion/rollback remain required. No staged or runtime
EXE was replaced, and neither S3 nor T412 is closed by this checkpoint.

## Server request-context binding

S3 removes the lifecycle fixture's constant OpenNtBaseServerRequestThread
provider. Original OpenNT public/sdk/inc/ntcsrsrv.h lines 175--176 define
CSR_SERVER_QUERYCLIENTTHREAD as a lookup of NT4's private TEB CsrClientThread
field. That field is not a usable standalone binding on modern Windows;
recreating the CSR thread runtime is excluded. The smallest retained-interface
binding is base_request.c in adapter-opennt-host/basesrv: a borrowed thread-local
original CSR_THREAD pointer and explicit bind/restore. srvvdm.c is unchanged.

This is a dispatch mechanic, not authentication or a replacement registry.
RPC dispatch must authenticate and obtain a registered live context before
binding, then restore it on every exit before freeing that context. No native
pointer enters wire records. Unbound lookup returns NULL, never a manufactured
default caller; original service entry must not run in that state.

`node test/tools/audit/Verify-BrokerOriginalLifecycle.mjs` passes with outputs under
S3/original-lifecycle, preserving S2 evidence. The map selects request.obj;
tests check empty initial TLS, nested restoration, independent enqueue-thread
binding and explicit teardown, together with all original lifecycle checks.
Process records and dispatch remain fixture-owned: this is not actual broker
command delivery or worker-death registration. Formal owner composition now
also includes this binding, without changing the deployed executable.
The formal `opennt-broker-owners` target in S3/product builds successfully;
rerunning the verifier with OPENNT_BROKER_OWNER_BUILD set to that directory
also passes and selects opennt-base-bindings:request.obj. Existing original
source compiler warnings remain; this is not a warning-free build claim.

## Remaining fixture-to-product dependencies

The actual lifecycle link map still used fixture-provided NtCurrentPeb,
current TEB and RtlProcessHeap. Those three definitions and their private
records are now removed. The test links existing opennt_support_rtl.c with
/Gy, checks real module/PID/heap values and asserts the three map owners.
With OPENNT_BROKER_OWNER_BUILD=S3/product, all original lifecycle tests pass,
including asynchronous retry and generation cleanup. No original service
algorithm or production support function was changed to obtain this result.

Console association remains explicitly fixture-local (value 1). Existing
process support initially uses stdout as ConsoleHandle; stdout can be a pipe
and is not cross-process Console identity. The test overrides that local field,
not a real Console registration. Product membership must use the admitted
Console query/association design. The result records this limitation and the
selected process-support source hash.

Remaining fixture providers are CsrClientCallServer and
CsrLockProcessByClientId/CsrUnlockProcess. Product counterparts require real
authenticated transport and registered-process lookup with pinned lifetime.
Original base/subsys/csr/server/process.c lines 943 onward acquires the process
lock and references the match; unlock dereferences and releases the lock.
A PID lookup returning an unpinned pointer cannot preserve that contract.
The full CSR runtime remains excluded. The nullable UserNotifyProcessCreate
symbol retains the already approved absent-hook disposition, not emulated
success. These tests do not yet establish a production broker or S3 closure.

## Registered-process lookup integration

S3 replaces the fixture's two Csr process lookup/unlock functions with
base_process.c in adapter-opennt-host/basesrv. The preceding map description
is the pre-integration checkpoint. Original srvvdm.c is unchanged. Existing
broker.c's test-only fixed-size array lacks process-object lifetime and the
original lock contract; it is not reused as a product provider.

Recovery ladder: original CSR process.c lookup/unlock were inspected, but the
TU requires excluded CSR root/thread/reference/deletion machinery. The finite
same-shaped binding retains lock-held service use over caller-owned original
CSR_PROCESS records. Its modern mechanics are a critical section, ListLink,
owned process references, monotonic sequence assignment and pins preventing
reentrant removal. It is not imported original code, an overlay, or task policy.
No CSR shell is recreated. Balanced lookup/unlock and quiescent destruction
are internal preconditions; the caller unbinds before releasing registry state.

Trusted registration duplicates a supplied process reference with local
query/duplication/synchronize rights and derives PID from GetProcessId. It
rejects duplicate records/PIDs and exhausted sequences; removal closes its
owned reference. Authentication and worker-role authorization must precede
this API. It is not a remote duplication service or launch reservation, and
does not enumerate unrelated processes or trust wire PID values.

The actual map requires the Csr functions from registry.obj. The formal
S3/product opennt-broker-owners target builds successfully. The lifecycle test
uses the real binding and covers original DOS/WOW operations, unknown PID,
duplicate registration, pinned removal, nonempty destruction, missing record,
invalid process reference, re-registration and sequence exhaustion. Run with
OPENNT_BROKER_OWNER_BUILD pointing to S3/product. Real cross-process removal
races, death-watch cleanup, authenticated worker registration and resource
receipts remain open integration gates. This local test cannot prove them.

## RPC attachment registration and rights correction

The first registry version requested query/duplicate/synchronize rights while
RPC peer fixtures supply only query-limited/synchronize. The local full-access
process fixture had hidden that mismatch. Registration now duplicates with
DUPLICATE_SAME_ACCESS and never widens permissions. A local test closes the
limited input, verifies the retained reference supports query/wait, and checks
that using it as a DuplicateHandle source process fails with ACCESS_DENIED.
Original remote resource duplication still requires the admitted receipt
binding, not implicit permission acquisition by this registration mechanic.

resource_registration.c is a test-only bridge that connects the actual RPC
receiver to the formal registry library. Registration follows real peer
authentication. After RpcServerUnregisterIf waits for pending calls, the test
queries the retained process object, removes the record and destroys the empty
registry. The incoming RPC attachment has ended but the owned reference remains.
Map assertions require opennt-base-bindings:registry.obj, not a test provider.

The nine existing resource cases pass with this integration: accepted calls
record registration and retained-after-call drain, while wrong scope/session/
peer cases do not register. Original local lifecycle tests also pass. The
scope/session negatives remain controlled expectations rather than genuine
other-user runs. This test does not authorize launcher registration of another
worker, implement launch reservations or deliver VDM commands. Those product
integration and death-race gates remain open; no deployment changed.

## Registry concurrent removal and real process exit

With the formal S3/product libraries, the lifecycle fixture now starts a
removal thread while the main thread holds CsrLockProcessByClientId. An event
establishes the remover has started; its completion must remain unsignaled
during the held-lock interval, while the pinned process reference remains
queryable. After CsrUnlockProcess, removal completes and clears the owned handle.
This tests the cross-thread lock lifetime, not just same-thread pin rejection.

The fixture also launches its own build-local executable in a hidden suspended
child mode, registers the actual process, resumes it, and verifies normal exit
zero. After closing the creator's handles, the registry still identifies and
waits on the exited process object. Explicit removal then makes lookup fail.
Only that owned child is involved; no deployed product or guest runs. Both new
checks and the existing full original lifecycle test pass. They prove local
registry lifetime across thread contention and real process exit, not an
implemented broker death watcher or automatic BaseSrv cleanup dispatch.

Original srvvdm.c resource review reconfirms the next integration constraint:
BaseSrvCreatePairWaitHandles and BaseSrvDupStandardHandles must receive their
resource-delivery result synchronously at the original NtDuplicateObject call.
Deferring acquisition to GetNextVDMCommand would move failure after original
record publication. The admitted recipient receipt/revocation binding remains
required; this registry verification does not replace that remaining work.

## Receiver-local stream and wait receipts

The S3 resource binding now has vdm_receipt.c/.h in broker. Original BaseSrv
retains task policy; unavailable CSR target-local HANDLE delivery is replaced
only by same-access local retention and numeric generation-scoped IDs. The
existing broker record fixtures do not provide resource ownership and are not
reused as a task provider. No original mirror or overlay was changed.

Authentication and typed OS file/event attachments precede receipt acceptance.
The caller owns serialization and prevents revoke during borrowed-reference use.
Console handles are excluded. IDs are issued only after duplication succeeds,
never wrap, and are not reused in the same generation. Repeat revocation is
harmless; drain closes remaining owned handles. Fresh generation assignment,
role authorization and synchronization belong to the surrounding endpoint,
not this storage routine. Initialization requires fresh or drained storage.

Verify-BrokerResourceAttachment.mjs compiles the production receipt TU with
MSVC x86 /MT. Its nine real-process cases now perform I/O through retained file
and event receipts, preserving file position and read-only access. They check
wrong-generation refusal, revoke/resolve failure, repeat revoke and final drain.
Startup checks reject invalid input and ID exhaustion without publishing an ID.
No guest/CCPU execution is involved. Receipt retention is not final wire
acknowledgement: product receipt IDs, aliases, lost-response rollback, concurrent
receiver serialization and original NtDuplicateObject/NtClose binding are still
required before command dispatch and three-program acceptance.

## Real receipt acknowledgement and remote revocation

The resource fixture now returns two fixed-width receipt IDs alongside its
existing OS attachment. A separate Revoke RPC checks packet privacy, actual
peer-process identity, the accepted peer and generation before invoking the
production receipt store. No sender-local HANDLE number is used as authority.
The receiver stays listening after Transfer and stops only after successful
revocation empties its receipts. The relay follows the same protocol downstream.

All nine existing cases pass: direct/relay success and read-only failure,
unavailable downstream, and identity negatives. For accepted callers the
transcript records wrong-generation rejection, two successful revocations of
the same file receipt and revocation of the event receipt. Existing file data,
position, rights and returned-object lifetime checks remain enabled. Thus the
test no longer relies only on process-exit drain to release delivered resources.
The original BaseSrvCloseStandardHandles may close stdout/stderr aliases twice;
this supports the required idempotent remote-revoke contract without editing
that original function.

This IDL is still a fixture protocol, not the final three-program command ABI.
Response loss before receipt IDs arrive, abrupt peer death, product concurrency
and source-shaped duplicate/close call-site integration are not proved here.
No VDM task was dispatched and no deployed executable changed. The complete
S3 product gate remains open despite successful resource-protocol evidence.

## Original resource-call binding and synchronous rollback

The formal BaseSrv library now binds NtDuplicateObject/NtClose via its private
base_server.h declarations to base_resource.c. srvvdm.c remains unchanged.
The wrapper preserves original arguments, synchronous status and cleanup calls.
A trusted thread-bound resource implementation receives both operations. A
missing bound operation fails; absent transport permits only current-process
native duplication and local close. Remote native duplication is refused,
not silently used as an alternative to authenticated attachment delivery.

This is the smallest same-shaped binding below original algorithms, not a
replacement resource/task policy or a CSR import. The binding TU alone defines
OPENNT_BASE_NATIVE_RESOURCES to call native APIs without remap recursion.
Dispatch must authenticate before binding, keep the local context alive, and
restore it on every exit. Native pointers remain process-local. The final
callback must distinguish admitted receipts from local token/event handles;
it cannot serialize or trust arbitrary source HANDLE values.

The formal S3/product owner build succeeds. The lifecycle map selects both
resource wrappers from resources.obj. A test invokes the original
BaseSrvCreatePairWaitHandles with delivery returning ACCESS_DENIED: it observes
one duplicate attempt followed by the original close callback, verifies the
event is no longer valid, and receives the original failure. The rest of the
original lifecycle suite passes unbound through the local-only native route.
A foreign process-handle test requires NOT_SUPPORTED rather than native fallback.
This verifies the source call site and failure ordering, not successful remote
delivery through a finished product callback. Connecting authenticated receipts,
partial-stream rollback and lost-reply cleanup remain required S3 work.

## Partial standard-stream delivery constraint

The actual original BaseSrvDupStandardHandles is now tested with a controlled
first-duplicate success and second-duplicate ACCESS_DENIED. It calls duplication
twice, performs no close, and leaves StdIn in destination form while StdOut and
StdErr retain source form. The fixture uses distinct numeric markers only;
it creates no remote resources and does not claim a measured OS handle leak.
The original source is unchanged and the formal lifecycle suite passes.

Caller review confirms BaseSrvCheckDOS's ready branch immediately leaves on
duplication failure; its busy branch closes the wait pair and frees the record.
BaseSrvUpdateDOSEntry likewise closes the recorded wait pair on stream failure.
These calls cannot be assumed to revoke every already acknowledged stream.
This is a transport-integration constraint, not a license to rewrite original
service policy or interpret every field as a destination receipt after failure.

The pending resource binding must track the exact successful acquisitions of
the current request independently of those mixed fields, revoke only those
pending receipts on failure, and commit their ownership only at the original
successful publication boundary. Original explicit closes still revoke their
identified receipts idempotently. The production transaction/receipt wiring
has not been implemented or accepted by this test; it is the next required
integration step before the current callback can safely deliver real streams.

## Original successful stream identity and close sequence

The formal lifecycle test now also executes original BaseSrvDupStandardHandles
and BaseSrvCloseStandardHandles for distinct streams and shared stdout/stderr.
Its callback assigns distinct test-only destination markers, with no OS handles
or autonomous implementation of the original helper. Distinct streams cause
three duplication calls. Shared stdout/stderr causes two and preserves the
same destination marker for both output fields. Every duplicate uses the
original OBJ_INHERIT / DUPLICATE_SAME_ACCESS shape.

Original cleanup issues three DUPLICATE_CLOSE_SOURCE calls even for shared
stdout/stderr, then zeroes all fields; repeating cleanup issues no further
calls. The test checks argument shape, exact marker sequence and field clearing.
It passes with the same formal original-owner libraries and complete lifecycle
suite. Together with the preceding partial-failure test this fixes the required
receipt identity/cleanup contract: preserve output alias identity, tolerate its
repeated revocation, and separately journal only completed acquisitions on
failure. It does not prove remote standard-stream dispatch or handle leak
freedom, and does not change the original source or deployed executable.

## Pending acquisition journal

vdm_delivery.c/.h implements only the cleanup bookkeeping required by the
source-proven mixed-field failure. Original CSR native-handle ownership cannot
serve as cross-process receipt bookkeeping; original BaseSrv remains the
algorithm owner. Existing receipt storage owns received resources, not sender
acquisitions. The journal therefore reserves memory before delivery, stores
validated generation/receipt acknowledgements, and permits ownership commit
only when every tracked acquisition is known. No original mirror is modified.

Rollback visits the known acquisitions and retains failed revoke attempts;
unknown replies stay pending rather than being treated as no delivery. Explicit
forget is allowed only after definitive non-delivery or confirmed recipient
rundown. All local recipient contexts must outlive pending work; the owner
serializes operations, and callbacks must not reenter the journal. Commit only
releases bookkeeping and adds no fallible remote operation after publication.

`node test/tools/audit/Verify-VdmDeliveryJournal.mjs` builds x86 /MT below
build/M0-T412/S3/delivery-journal and passes partial-acquisition rollback,
unknown-reply retention, revoke failure/retry, successful commit and sender
event survival. It uses production receipt storage and real local event
references; the failed revoke result is controlled, not a real broken RPC.
This is not final sender dispatch wiring, loss reconciliation or rundown proof.
Those remain mandatory before the source callback can publish real commands.

## Original partial delivery with actual received file ownership

The formal lifecycle fixture connects original BaseSrvDupStandardHandles through
base_resource to production receipt storage and the delivery journal. It reserves
bookkeeping, retains a real build-local file, and acknowledges that receipt;
the second acquisition is explicitly rejected before delivery. After the original
function returns ACCESS_DENIED, journal rollback removes the received reference
without using mixed stream fields. The sender file remains writable. Only the
fixture's temporary file is closed/deleted afterward. Original source is unchanged.

This exposed a receipt attribute mismatch: original standard-stream duplication
requests OBJ_INHERIT, but waiting-event duplication requests no inheritance.
Same-access retention now follows these admitted roles instead of always FALSE.
Actual handle flags verify inheritable streams and non-inheritable wait events.
The formal original lifecycle and local journal tests pass; the existing nine
RPC scenarios are the cross-process regression for this change.

This is concrete local source-to-receipt rollback, not merely numeric markers.
The callback still uses an in-process receiver and controlled second failure;
real RPC source dispatch, reply-loss recovery, commit placement and three-program
execution remain required. No deployed executable changed and S3 stays open.

## Formal transport archive integration

The x86 formal generator now builds `broker-transport.lib` alongside the
original Base owner archives. It contains the existing rpc_security,
vdm_receipt and vdm_delivery production units, using native SDK declarations
and /MT rather than the imported OpenNT forced-header island. Source hashes,
object membership and pending-product disposition are in the graph manifest.
There is no new runtime policy or mirror change in this build integration.

Regenerated build/M0-T412/S3/product with New-T310OriginalSoftpcNinja.ps1,
Architecture x86, Node v22.22.1 and ParallelJobs 4; built the explicit
opennt-broker-owners target. The initial sandbox Ninja invocation produced no
compiler progress and was stopped by its verified process identity; its handle
then reported exit 1. The elevated retry completed all four compile/archive
steps with exit zero. Archive SHA-256:
`3e381499094c55b24ea0d7b38daced83494ec8d610b41325174df1cd16e69530`.

Verify-VdmDeliveryJournal.mjs, Verify-BrokerOriginalLifecycle.mjs (formal
OPENNT_BROKER_OWNER_BUILD), and Verify-BrokerResourceAttachment.mjs all pass
after linking this archive instead of compiling private copies of those
production units. Each checks the linked map for its actual archive providers.
The lifecycle run preserves original command/capture/wait/rollback checks; all
nine RPC cases retain their previous limits, including controlled scope
negatives and integrity upgraded by the runtime to packet privacy. Outputs
remain in the corresponding S3 build test roots. No guest run or deployment
was performed. Product command dispatch and the three executable links remain
incomplete; this archive is not evidence of their acceptance.

## Original-service dispatch binding

Inspection of the existing base_vdm_record confirmed that its fixed sixteen
slots and DOS-only subset omit StartupInfo/Desktop/Title/Reserved fields of
the restored Base messages. It is not selected as the new command transport.
The eleven recovered APIs now have one finite local OpenNtBaseDispatch entry
in adapter-opennt-host; the lifecycle fixture's duplicate handler switch is
removed. No original service body or queue/capacity policy changed.

Recovery ladder: the mapping owner is pinned OpenNT
base/win32/server/srvinit.c, BaseServerApiDispatchTable (file SHA-256
`f53d4ca6f7d3eee8945d94fc237f73b892fb0f509da8a47256043180b48bfc70`).
Its full initializer and CSR dispatcher require the excluded CSR runtime and
unrelated Base services. The selected smaller binding preserves those eleven
API/handler pairs and the original basemsg.h native structure sizes. There is
no mirror intrusion or invented replacement service algorithm. New boundary
checks reject unbound callers, unknown operations and incorrect native lengths;
the trusted local thread supplies ClientId. Wire decoding, payload/resource
validation, serialization and authenticated context lifetime remain mandatory
caller responsibilities, not functions of this native-pointer API.

Regenerated S3/product and built opennt-broker-owners: x86 dispatch object and
formal binding archive link pass. Verify-BrokerOriginalLifecycle.mjs with the
formal owner build passes all existing original lifecycle checks and verifies
the dispatch map provider. New negatives prove unbound, short, long and
unadmitted requests do not consume original first-VDM state; the next valid
request succeeds and replaces a forged message ClientId with the bound local
identity. This is local dispatch acceptance, not authenticated RPC command
delivery, a complete basesrv executable or guest execution. S3 remains open.

## Copied command buffer spans

Original basemsg.h CheckVDM/GetNextVDMCommand and srvvdm.c capacity/copy
paths carry eight variable buffers, plus separate STARTUPINFO and native
resources. A present output buffer with capacity is not an incoming byte
string; a required-length response does not prove that many bytes were copied.
The vdm_payload fragment preserves presence, original length and copied byte
count independently for command/application/PIF/directory/environment/desktop/
title/reserved fields.

Recovery disposition: original client/server copying and capacity policy stay
unchanged. CSR capture pointers require the excluded shared CSR address
translation and cannot be sent to another process. This is the admitted finite
copied-byte binding, not a replacement queue/provider or original algorithm.
Fixed-width little-endian fields on the selected x86 graph contain no native
pointer or resource. Presence does not authorize memory access: the eventual
operation decoder must validate semantic lengths and materialize local buffers.

Regenerated S3/product and built opennt-broker-owners with the vdm_payload
member in broker-transport.lib. Verify-VdmPayload.mjs passes with map-provider
and PE/x86 checks, all eight copied fields, present/empty distinctions,
short-output nonmutation, every truncated size, overlap/noncanonical offsets
and overflow rejection. Outputs are below build/M0-T412/S3/payload.
StartupInfo, resource IDs, protocol envelope, native-message translation and
actual RPC command integration remain missing; this fragment is not a complete
command protocol and its test is not three-program or guest acceptance.

## Startup numeric binding

Original client vdm.c BaseCheckVDM's Copy startupinfo block copies only
dwX/dwY/dwXSize/dwYSize/dwXCountChars/dwYCountChars/dwFillAttribute/dwFlags/
wShowWindow and constructs cb. Strings and standard streams are separate Base
message fields. GetNextVDMCommand subsequently rebinds string pointers to its
caller's buffers. No native STARTUPINFO pointer, reserved pointer or HANDLE
belongs in this fragment.

The original capture algorithm is retained. Reusing its native structure as
wire bytes requires the excluded CSR address/handle environment. The finite
base_startup adapter selects exactly the nine original scalars plus presence
in forty fixed-width bytes. Decode constructs local cb and zeroes unselected
members; invalid presence, show-width overflow and nonempty absent forms fail
without modifying output. NULL StartupInfo remains absent. This is transport
binding, not a new startup policy or imported original algorithm.

Regenerated S3/product and built opennt-broker-owners. The formal lifecycle
test now encodes/decodes actual BaseCheckVDM startup captures before original
server dispatch and restores the captured pointer before original cleanup.
Verify-BrokerOriginalLifecycle.mjs passes with formal map-provider checks,
all nine scalar values, absence, poisoned native members and malformed-form
negatives, plus the original lifecycle/capture/rollback suite. This is local
marshalling evidence, not RPC command delivery or three-program acceptance.
Full envelope, resource identities and endpoint composition remain open;
no runtime executable was deployed.

## Receipt role validation before native materialization

Reviewing the pending command-resource decoder found that receipt entries
retained a native reference but discarded the accepted stream/wait role.
Generation/ID lookup alone could therefore materialize an event for a stream
field. The finite receipt binding now retains that role and requires the
operation decoder's expected role at lookup. Wrong families, and distinct
parent/worker wait roles, fail with ACCESS_DENIED and a NULL output. Invalid
expected roles fail INVALID_PARAMETER. The three standard streams share one
family, preserving original BaseSrvDupStandardHandles stdout/stderr aliases
without widening retained access rights. The expected role is not taken from
an untrusted receipt claim. Kernel object-type validation remains the typed
authenticated attachment endpoint's prerequisite.

This corrects the modern unavailable-CSR resource binding, not original BaseSrv
policy. Regenerated S3/product and rebuilt the formal transport archive.
Verify-VdmDeliveryJournal.mjs and formal Verify-BrokerOriginalLifecycle.mjs
pass. Verify-BrokerResourceAttachment.mjs passes all nine real-process cases;
each positive receiver transcript must prove event-as-stream and
stream-as-event rejection plus stdout receipt resolution as stderr. Existing
shared position, read-only denial, remote revoke and ownership checks remain.
The journal fixture also checks parent/worker role mismatch and invalid role.
All outputs remain under the existing S3 build roots. Actual command RPC
decoding, resource callback integration and three-program execution are still
open; no deployment or guest acceptance is claimed.

## CheckVDM native payload binding

base_payload now maps all eight BASE_CHECKVDM_MSG variable fields to the
existing pointer-free payload fragment and back. Original basemsg.h supplies
the field identities and USHORT/ULONG widths; original BaseCheckVDM and
BaseSrv command copying retain ownership and policy. The excluded CSR shared
address translation is replaced only by borrowed pointers into checked copied
bytes. No mirror change, new queue, capture allocator or service policy is
introduced. The decoder checks all spans and native widths before mutation;
CheckVDM input requires copied bytes, not GetNext's capacity-only form.
Operation-specific string validation and authentication still precede service
dispatch in the eventual endpoint. This helper is not a full hostile-input
RPC decoder.

Formal S3/product owner build passes. Verify-BrokerOriginalLifecycle.mjs now
copies real BaseCheckVDM captures through the native payload and startup
bindings before dispatching original BaseSrv, then restores original capture
pointers before cleanup. The formal payload object is verified in the map.
All original lifecycle/capture/failure tests pass, plus explicit rejection of
a 65,536-byte command length and a capacity-only CheckVDM input with unchanged
destination fields. Test-owned payload storage is released after synchronous
dispatch; only original server-owned command copies survive. Outputs remain
under S3/original-lifecycle. Full command envelope, receive/reply translation,
resource identities and actual RPC service integration remain unfinished.
No three-program acceptance or deployment is claimed.

## PIF reply lengths are not write counts

Return-path review found a wrong codec assumption: copied bytes were required
not to exceed original length. Original BaseSrvFillPifInfo first writes NUL
to requested PIF/title/current-directory buffers, then reports source lengths
which may be zero. Even its error path can clear strings before returning.
Generic success-only or returned-length-only copying would lose writes.
The original function is unchanged. The codec now separates copied bytes from
returned lengths; canonical spans, overflow and presence checks remain.
Native CheckVDM input still enforces exact byte/length equality and widths.
Future reply decoding must validate bytes against independently retained
destination capacities, never against returned required length alone.

Formal owners/transport rebuilt under S3/product. Verify-VdmPayload and formal
Verify-BrokerOriginalLifecycle pass. The latter calls original BaseSrvFillPifInfo
with empty source info and sentinel-filled PIF/title/directory buffers: returned
lengths are zero, first bytes become NUL, second bytes are unchanged. The codec
now carries these three single-byte writes with zero reported lengths. Existing
CheckVDM negatives and lifecycle tests pass. Full GetNext request/reply binding
remains incomplete; this is a source-proven transport correction, not real RPC
command execution or three-program deployment.

## GetNext response buffer application

OpenNtBaseApplyGetPayload now binds a validated copied reply to the original
client's saved native pointers/capacities. It checks all eight spans, matching
presence, actual copied-byte capacity and USHORT length widths before writing
any destination. Only copied buffers and returned length fields change; no
status, resource, startup or wait/consumption policy is introduced. Native
storage and nonoverlapping payload remain caller-owned for this synchronous
operation. This finite binding replaces only unavailable CSR response-address
translation; original GetNextVDMCommand remains responsible for its subsequent
source-defined user-buffer copy, error and retry behavior.

Formal S3/product owner build and Verify-BrokerOriginalLifecycle pass with the
new provider in the map. The original PIF output fixture now applies its encoded
three terminator writes to separate destination buffers: zero required lengths
are preserved, first bytes change and trailing sentinels do not. A zero-capacity
late title field rejects the whole application without changing earlier PIF/
directory bytes or message fields. Existing source and lifecycle tests pass.
This proves local reply application, not full reply construction, RPC exchange,
worker command execution or deployment. Those S3 requirements remain open.

## Complete local GetNext buffer roundtrip

The finite native payload binding now encodes GetNext pointer presence and
capacities without reading uninitialized capture buffers. Preparation checks
all spans and width/sum overflow, then allocates a single zeroed block for
native output buffers and the eventual reply header/data. All required storage
is acquired before original command consumption; finishing writes only the
returned length metadata, without an additional allocation. Reply data covers
the saved initialized capacities independently of returned lengths, preserving
partial/PIF writes without exposing server heap contents. Original capture,
selection, status and retry algorithms remain unchanged. This is an explicit
finite replacement for unavailable CSR shared capture-address translation,
not a new command provider or generic capture runtime.

Formal S3/product owners build passes. The lifecycle fixture now routes every
original BaseClient GetNext call through prepare, original BaseSrv dispatch,
finish, restored client capture pointers/capacities, apply and release. Startup
and native resource exchange are not thereby transported. Formal map checks
select all four new functions from the same binding archive. All original
lifecycle tests pass, including capacity failure and wait/retry; focused checks
prove overflowing aggregate capacity is rejected before mutation, initial
buffer bytes are zero, required length can exceed copied capacity in the reply,
live context reuse is rejected and release is repeat-safe. Heap-allocation
failure is returned explicitly but was not fault-injected in this step.
Outputs remain in S3/original-lifecycle. Full operation envelope, authenticated
RPC command exchange, resource callbacks and three-program execution remain
required; no deployment or guest acceptance is claimed.

## CheckVDM text termination boundary

Before admitting network data to original string consumers, the native
CheckVDM payload decoder now requires a command and NUL termination of every
present input field. Present zero-length buffers are rejected instead of being
materialized as aliases to unrelated payload data. Environment input accepts
one NUL for the empty environment; otherwise its final two bytes must be NUL.
This follows original OpenNT base/win32/client/vdm.c BaseCreateVDMEnvironment:
pDst starts at pNewEnv, the entry loop is skipped for empty input and the final
single UNICODE_NULL is included in the converted length (external source lines
3089-3181). BaseCheckVDM explicitly terminates the other captured strings.
No text conversion, shell parsing or program-selection policy is added, and
no mirror code changes. This is validation at the unavailable CSR boundary,
not permission to trust a complete unauthenticated message.

Formal S3/product build and original lifecycle suite pass. Focused checks
accept single-NUL empty environment and reject unterminated command text,
nonempty environment lacking its double terminator, present zero-byte command
and absent command. Malformed-text checks preserve the destination message.
Each negative is isolated from other malformed fields. Original BaseCheckVDM
captures and complete local GetNext buffer roundtrips still pass. Evidence
remains local/native; operation/resource authentication and actual RPC command
dispatch are pending. No deployment changed and S3 remains active.

## Versioned envelope and original API mapping

The S1 version/operation/request/generation contract now has a 32-byte fixed-
width envelope in broker/vdm_message: exact lengths, eleven operations,
nonzero request ID, generation, direction and reply status. Validation uses
a separately trusted generation and expected direction, leaving output
unchanged on failure. This replaces unavailable CSR metadata only. It does
not authenticate peers, validate operation bodies, correlate a reply to a
saved request or authorize replay. No native resource or claimed sender
identity is transported. Original service policy remains unchanged; the old
wire/user-key and fixed-slot DOS record providers are not selected.

The native binding maps standalone operations to the eleven original Base API
numbers. Original BaseClient lifecycle calls now use this mapping before
source dispatch; CSR numeric APIs are not the wire namespace. Formal S3/product
owners/transport build passes. Verify-VdmPayload passes all eleven envelope
operations and version/length/direction/generation/request-ID/status negatives.
Formal Verify-BrokerOriginalLifecycle passes with map-provider checks. Empty
test bodies prove header validation only, not semantic validity of a command.
Body bindings, actual RPC exchange, resource callbacks and three product entry
points remain unfinished; no deployment changed.

## Original service reached through authenticated RPC

Verify-BrokerResourceAttachment now links the formal original server archive,
dispatch/registry bindings and process support into its test server. Link-map
checks require BaseSrvIsFirstVDM from srvvdm.obj and the production operation
dispatcher, rather than a test implementation of service policy. The RPC
attachment is checked against the authenticated runtime caller PID and retained
registered process before dispatch. This operation needs no remote thread ID;
the bridge does not invent one from the server RPC thread.

The nine-case suite passes. Each positive server receives an invalid generation
request first (rejected without source dispatch), followed by two valid queries
that return the original first-VDM flag as 1 then 0. Both relay and downstream
servers are checked independently. Existing receipt revocation, read-only
rights, scope/session mismatch and wrong-peer checks continue to pass. Generated
logs and maps are in build/M0-T412/S3/rpc-resource.

This proves actual RPC reaches an original service with authenticated registered
context. The endpoint and serialization lock remain fixture composition, not
the final basesrv executable. Full command/resource exchange and three-product
DOS execution are still pending. No deployed executable changed.

## Launch/update/command scalar fragments

The formal binding archive now includes base_values.c. Its operation-selected
24/16/28-byte fragments carry all non-buffer numeric CheckVDM, UpdateVDMEntry
and GetNextVDMCommand fields from original basemsg.h. They deliberately exclude
Console, process, stream and wait HANDLEs and StartupInfo pointers. No original
service body is changed. Validation checks the exact fragment size and every
USHORT/WORD/BOOLEAN width before changing any native field; original service
policy remains responsible for interpreting state, flags and task IDs.

The formal owner build and original lifecycle suite pass. Distinct numeric
values verify field order independently of the encoder/decoder roundtrip.
Every truncated size and each narrowing overflow are rejected without native
message mutation. Actual original client requests and service responses also
roundtrip these scalars while whole-message comparison protects unrelated
pointer/resource fields. Map checks require the formal values.obj provider.
Only inherited private-header anonymous-union warnings remain for the new unit.

These are still fragments, not a complete authenticated command exchange.
Envelope/body combination, native attachment resolution, product entry points
and real DOS execution remain S3 obligations. No deployed executable changed.
## Composed CheckVDM copied request

base_command now combines the versioned envelope, CheckVDM scalar fragment,
startup fragment and eight copied buffers. The 96-byte fixed prefix is followed
by the canonical buffer payload. It contains no process, Console, stream or
wait HANDLE. The decoder validates the entire request before publishing native
scalar/pointer fields, startup storage and request ID; locally bound resource
fields remain unchanged. Borrowed storage lasts through synchronous dispatch.

The formal owner build and original lifecycle suite pass using this composition
for actual original BaseCheckVDM requests, replacing fixture-only assembly of
the separate fragments. Every truncated request, a wrong registered generation
and invalid startup presence fail without changing any native output. Existing
source-owned DOS/WOW admission, command ownership, resource rollback and waits
remain passing. Maps select the formal command.obj provider. This is copied
request integration, not authenticated resource delivery or DOS execution.
Full RPC transaction and three-product entry/deployment gates remain open.

## First DOS admission and original abort over RPC

The authenticated resource RPC suite now submits a copied CheckVDM request
through the production command decoder and dispatcher to original srvvdm.c.
Its bounded no-Console/no-worker case returns the original nonzero DosSesId and
VDM_NOT_PRESENT without a parent wait handle. The fixture verifies the original
record's command survives erasing the decoded request buffer, then calls
original UpdateVDMEntry/UPDATE_VDM_UNDO_CREATION with VDM_PARTIALLY_CREATED and
checks that the record is gone. No test-owned task table or cleanup algorithm
substitutes for those original paths.

All nine RPC cases pass, including independent relay/downstream positive
instances. This advances real transport evidence from first-VDM flag queries
to actual command ownership and partial-launch rollback. The generated logs
contain ORIGINAL-CHECK copied=1 no-worker=1 abort=0. The fixture deliberately
uses no guest, no worker and no standard streams for this admission; its
immediate abort is a test, not the product launch flow. Existing authenticated
file/event attachment tests remain separate from source-site resource delivery.

Original BaseSrvCheckDOS allocates/copies on the absent-record path. The parent
event and standard-stream delivery belong to later update/reuse paths, not
this first admission. Actual run16 worker creation/registration, resource
callbacks, full command return and three executable deployment are not complete.

## Formal basesrv executable connection composition

The formal graph now builds basesrv.exe from app/basesrv_entry.c, native MIDL
service stubs, original BaseSrv and finite service/registry/request bindings.
Its manifest records entry/IDL hashes and selected libraries. The product map
selects original BaseSrvIsFirstVDM and service.obj; no fixture implementation
is linked. This is an explicit build-only target, not a publication migration.

Verify-BasesrvProduct passes against that actual x86 executable: authenticated
connection, duplicate PID registration refusal, wrong-generation query and
disconnect refusal, first-VDM 1 then 0, explicit disconnect and reconnect with
a newer generation while preserving the service-global flag. A second owned
basesrv returns RPC_S_DUPLICATE_ENDPOINT (1740), leaving the first responsive.
All outputs are under build/M0-T412/S3/basesrv-product. Readiness is established
by successful RPC, not the diagnostic listening line.

The native connection holds an original registry record and restores bounded
request/registry thread bindings around source dispatch. RPC context rundown
owns dropped registrations; abnormal-loss/concurrent-rundown tests remain open.
No commands/resources are yet admitted by this product interface, so registration
teardown is not presented as task cleanup. First-VDM uses original policy and
the service lock required by S1, not a replacement flag. The existing original
BaseClient/BaseSrv lifecycle suite also passes with the updated formal archive.

The verifier terminates only its owned server after explicit client disconnect.
Idle/empty shutdown, all source command/resource paths, launcher integration,
worker composition and three-program DOS execution remain unfinished. The
deployed ntvdm32.exe is unchanged; basesrv.exe is not ready for user deployment.

## Independent worker composition audit

At e33bad7e7 the existing product still selects app/entry.c and
launch_declaration.c. The original worker entry is present:
mvdm-host/softpc.new/obj.vdm/ntvdm.c runs TimerInit, CpuEnvInit, nls_init and
host_main. The formal graph renames only its main symbol to
mvdm_softpc_original_entry, which machine_shell invokes through
adapter-mvdm-host-out/softpc/mvdm_softpc_execution.c. A renamed ntvdm32 binary
would therefore retain the unwanted outer launcher/local-service composition;
it would not create the independent worker.

The required cuts are source-specific, not a whole adapter-directory deletion:

| Current owner/call | Independent-worker disposition |
| --- | --- |
| app/entry.c: consume_options, resolve_requested_command, requested_image and native/shell launch | Exclude from worker entry. run16 owns target classification and launch through original BaseClient. |
| launch_declaration.c: prepare_softpc_arguments | Remove private argv injection from worker. run16 supplies the original BaseGetVdmConfigInfo command line to CreateProcess; OS command line and CRT argv then describe the same invocation. |
| entry.c: mvdm_base_vdm_environment_prepare/restore | Do not project and restore environment inside worker. Original parent-side BaseCreateVDMEnvironment supplies the child environment at process creation. |
| entry.c: app_launch_declaration_bind/publish | Exclude local command publication and command-exhaustion policy. Worker binds authenticated original BaseClient transport before entering the original worker. |
| selected base_vdm_client/local/broker.c | Exclude these three local provider units from final worker link; select original client vdm.c and real CsrClientCallServer transport instead. |
| machine_shell and mvdm_softpc_execution | Retain required session activation, thread binding, guest-memory lease and original entry/cleanup ordering. No evidence here authorizes removing these mechanics or changing CCPU. |

The same BaseSrv adapter source list also contains mvdm_command_guest_state,
mvdm_command_native_child and image-classification bindings. Their BOP/reentry
consumers prevent indiscriminate removal with the three obsolete local service
units; their final call selection remains the S4 source-route gate.

The immediate dependency is a complete original BaseClient transport, including
GetNextVDMCommand's buffers, returned resources and wait/retry result. The formal
basesrv endpoint currently supplies only registration/first-VDM. Creating an
ntvdm link against local fallback or success stubs would hide this dependency
and violate S3. This audit changes no worker behavior or published artifact and
does not establish worker build, DOS execution or task closure.

## Composed GetNext request and reply

base_command now composes both sides of GetNextVDMCommand. Source inspection of
client/vdm.c shows StartupInfo is allocated as an output capture; CodePage,
creation flags, drive and BAT state are output fields, and iTask is input only
for ASKING_FOR_PIF. The request encoder therefore reads state/exit code, the
conditional PIF task, buffer capacities and startup presence only. It does not
serialize output scratch bytes. Server decode rejects noncanonical output-only
values and materializes cleared native output storage.

Prepare reserves the copied payload and complete reply allocation before
original dispatch. Finish copies into this reserved reply without allocating
after source command consumption. Apply validates generation, request ID,
direction, widths, startup and all saved capacities before writes. Original
NTSTATUS is retained in the response, including short-buffer failure; original
BaseClient still owns the subsequent copy/error/wait/retry behavior. Resource
fields are neither serialized nor replaced by this codec.

Formal build and original lifecycle tests pass with actual original client
GetNext calls through the composed path, including PIF, environment/capacity,
startup, waits and retry-cleared exit code. Focused tests encode a deliberately
unreadable output StartupInfo pointer without dereferencing it, suppress poisoned
output-only scalars, preserve short encode output, reject every truncated
request and wrong generation, and verify repeat-safe release. Reply generation
and request-ID mismatches are rejected in the actual lifecycle path. Maps select
the formal command.obj functions. Real RPC GetNext resource transfer and the
independent worker remain pending; deployment is unchanged.

## Check/Update input direction review

Original BaseCheckVDM initializes VDMState to FALSE and receives iTask from the
server. Its request encoder now sends neither caller scratch value; decoder
requires both canonical zero values before original dispatch. This corrects
the earlier direction-neutral scalar-fragment composition without changing
original source. Valid input code page, drive, binary type and flags remain.

The 48-byte UpdateVDMEntry request now combines envelope and original scalar
inputs. Task ID remains input to the original record lookup for every entry;
creation state is input only for UPDATE_VDM_UNDO_CREATION. Process/wait/Console
handles stay in the separate authenticated binding. The three original entry
indexes are validated before dispatch; no replacement update/undo policy is
introduced. An explicit original task input is required, including direct
hooked-CtrlC messages; no uninitialized task value is invented or normalized.

Formal compilation, nine-case RPC regression and original lifecycle pass. Actual original
BaseUpdateVDMEntry calls now use the composed request. Focused tests verify
poisoned Check output fields are omitted, Update entry-specific field values,
every truncated Update length, request-ID publication and unchanged native
resource fields. Existing command/capacity/startup/wait/cleanup cases remain
passing. Source resource callbacks and complete product command admission are
still unfinished; this is not three-program acceptance.

## Receiver ownership publication

Original client GetNext waits on WaitObjectForVDM without closing it between
retries; original ExitVDM finally closes the returned wait handle. Standard
streams likewise become original consumer-owned handles after command delivery.
Receipt resolve alone cannot implement that handoff: a later drain would close
a handle already owned/closed by the original consumer. Duplicating on every
lookup would also break stable wait identity and leak references.

broker_vdm_receipt_take now removes the validated generation/role receipt
without closing or duplicating its native reference. Resolve remains borrowed;
take explicitly transfers ownership. Aliases must be grouped before taking one
ID once, and the caller must finish validation/publication and serialize access.
This does not change original service policy or authorize indeterminate replay.

The formal transport archive and Verify-VdmDeliveryJournal pass. Real event
tests reject wrong role/generation, preserve the same handle on take, reject
repeat take and retain validity after revoke/drain. Real pipe tests preserve
stdout/stderr alias identity and inheritance; after sender and receipt references
are gone the taken writer still works, and only its final close produces
ERROR_BROKEN_PIPE on the reader. Existing partial/unknown/retry/commit tests pass.
This is native ownership evidence, not a guest run or completed source callback.
Integration into authenticated recipient endpoints and original close paths
remains required before enabling product command delivery.

## Formal connection loss rundown

Verify-BasesrvProduct now runs an owned client that registers and exits without
Disconnect. The formal basesrv RPC context rundown successfully removes its
original registered-process binding, emits a completion observation, and a
subsequent client repeats registration/query/disconnect against the same live
service with the original first-VDM flag still clear. The rebuilt x86 product
and this extended suite pass, including duplicate endpoint and generation
negatives. Logs remain under build/M0-T412/S3/basesrv-product; no user process
is terminated and no package executable is overwritten.

This proves process-exit cleanup for a registration-only connection. The
current endpoint admits no tasks/resources, so it does not prove pending
launch/resource rollback, concurrent disconnect during command consumption,
worker death or idle shutdown. The test still terminates its owned service
after verification; automatic broker retirement remains unfinished. The new
rundown observation changes no cleanup or original service policy.

## Formal Console membership mechanism

The S1 Console feasibility observation now selects console_membership.obj from
the formal broker-transport.lib, verified by its link map. The x86 build and
Verify-BrokerConsoleMembership pass using hidden owned children: two share a
Console and the third has a separate Console. The component returns only the
requested candidate membership, refuses an already-attached controller without
altering output, leaves the querying controller detached on success, and
rejects an invalid caller without publishing output. All children exit normally.
Build, map and result are under build/M0-T412/S3/console-membership.

This is a reusable mechanism, not a stable Console identity or authenticated
transaction. run16's internal helper entry and broker-owned launch/channel,
pinned process-generation revalidation, snapshot races and helper-failure
integration remain open. Neither the persistent broker nor a user process is
detached by this component. No original BaseSrv selection policy is replaced,
and this verification does not execute a guest or complete S3.

The subsequent formal run16 composition now includes console_probe.c and
links the membership component. Its private inherited-pipe request/reply
header is registered in broker/console_probe.h; no native handles or pointers
are serialized. The real hidden run16 helper test uses an explicit two-handle
inheritance allowlist, DETACHED_PROCESS, a live owned Console caller and
bounded owned-process wait. The returned three-candidate membership matches
the formal query; an invalid version returns ERROR_INVALID_DATA with no
membership bytes. Both helpers exit normally. The native run16 entry suite
also passes after this link change (original classification, untouched command
tail, directory/environment/streams and exit status).

These results discharge the helper-entry portion only. The production broker
parent transaction, deadline/disconnect integration and pinned generation
revalidation are not yet implemented. The reserved internal switch is not an
authentication mechanism, and the public program-launch syntax is unchanged.
No DOS command is dispatched by this test and no deployment was performed.

The helper suite additionally passes zero and 4096 candidates through the real
run16 executable. The maximum response is 4112 bytes, so a parent must drain
the response while the helper runs instead of waiting for process exit first:
pipe backpressure can otherwise prevent the child from exiting. The fixture
now peeks/drains the pipe with a five-second observation deadline, rejects
oversized/trailing output and requires exact reply length and normal exit.
Production parent implementation must bound both request transmission and
response reception; the fixture's synchronous request write is not a model
for an authenticated service's disconnect/deadline handling. This result
proves the valid maximum payload path, not arbitrary stalled-child recovery.

## Console helper parent composition

The formal obj/basesrv/console_query.obj now implements app-side creation,
bounded pipe request/reply, cancellation and owned-child/writer cleanup.
Verify-BrokerConsoleMembership links that object and calls it against the
real run16 helper with three live owned process handles. The query returns
the expected separate-Console membership. A pre-signaled cancellation returns
ERROR_CANCELLED without changing output; the implementation joins its owned
writer and reaps its helper before returning. The x86 object builds without
new warnings and the extended suite passes. No process is opened by PID.

This object is not yet called by the BaseSrv RPC entry. The caller must pin
authenticated records and revalidate generations; process liveness alone is
not registration validity. Stalled/malformed helper injection, timeout and
disconnect races remain unverified. The request writer is asynchronous so
pipe backpressure cannot block the parent's deadline loop; cleanup waits for
the owned helper and writer before freeing state. No guest ran and the
three-program DOS gate remains open.

The next parent fault tests pass using a fixture-only helper executable:
one never reads its request, while the parent sends 4096 candidates. A 200ms
deadline returns ERROR_TIMEOUT with total test-observed completion below five
seconds, all output bytes unchanged and identical parent process handle count
before/after. This verifies stalled-helper cleanup in that case, not a hard
200ms bound on process termination or arbitrary OS failure. Another helper
returns a correctly sized successful reply containing membership byte 2.
The parent now rejects any membership value outside 0/1 with
ERROR_INVALID_DATA and unchanged output. The fault environment is read only
by the fixture executable, never by run16 or the production parent. Real
run16 positive and cancellation cases also continue to pass. Authenticated
RPC registration-generation and disconnect integration remain outstanding.

## Registered-process retention for external observation

The existing process binding now offers OpenNtBaseRetainRegisteredProcess.
It temporarily binds the requested registry, uses its existing Csr lookup /
unlock lifetime, checks the expected generation and live process, duplicates
the handle with the same rights and no inheritance, and restores the previous
thread binding. It does not hold the registry lock during external I/O or
introduce another process table. Only trusted service composition may call it.

The rebuilt formal owner archives and Verify-BrokerOriginalLifecycle pass.
Added assertions reject wrong and previous registration generations, confirm
no outstanding registry pin, remove a record while its retained handle stays
live, and reject subsequent lookup of the removed generation. A retained
kernel handle is therefore deliberately not evidence of active registration.
The service must still revalidate the generation at result consumption; this
test does not complete authenticated RPC/helper composition or the DOS gate.

The formal BaseSrv connection binding now exposes RetainPeer and selects it
for existing First/Disconnect peer checks. It matches the authenticated
connection PID/generation under the service lock and delegates to the existing
registered-process retention binding; ordinary peer checks close the temporary
handle immediately. No registry, authentication mechanism or service policy
is duplicated. The retained handle does not keep the RPC context alive.

The rebuilt basesrv.exe map proves service.obj and registry.obj provide these
calls. Verify-BasesrvProduct passes real registration, duplicate/generation
rejection, original first-VDM, reconnect and process-exit rundown against the
same owned service. The test still terminates its own server because idle
shutdown is unfinished. Console helper result consumption, worker selection,
command delivery and the three-program DOS gate remain open.

## Check command reply boundary

The formal command binding now includes a forty-byte Check reply (envelope,
iTask, VDMState), not merely request encoding. Original BaseCheckVDM checks
NT_SUCCESS before consuming iTask; failure encoding does not read undefined
output scalars. Native wait handles never enter this record. Applying a valid
reply modifies only the source output scalars/status and preserves locally
bound resources and input pointers. Every reached Check response in the
original lifecycle fixture now traverses this boundary; all truncated sizes,
wrong request ID and wrong generation are rejected without mutation. The
formal owner build and full original lifecycle suite pass. This is still a
transport composition prerequisite, not a real RPC command-delivery result.
## Update command reply boundary

Original BaseUpdateVDMEntry checks returned NTSTATUS and, for process-handle
registration, consumes WaitObjectForParent. There is no other scalar output.
The formal command binding therefore adds only a thirty-two-byte Update status
reply, leaving the authenticated wait-resource attachment separate. Application
changes ReturnValue only. The original lifecycle fixture now roundtrips every
reached Update reply, rejects all shorter lengths and wrong request/generation,
and compares the full native message to prove the resource fields unchanged.
Formal owner compilation and the complete original lifecycle suite pass.
Actual RPC resource delivery and three-program DOS execution remain open.
## Formal incoming stream resources

The formal basesrv RPC interface now appends AttachFile, AttachPipe and
RevokeStream to the existing operations. Authenticated connection generations
own the already-tested receipt container; only stdin/stdout/stderr roles are
accepted. Disconnect/rundown drains retained input references. No task or
worker dispatch is added and no native handle appears in copied records.

Initial anonymous-pipe transfer through sh_file failed with 1764. The SDK
defines this as RPC_S_CANNOT_SUPPORT (not context mismatch). Microsoft's
[system_handle documentation](https://learn.microsoft.com/en-us/windows/win32/midl/system-handle)
requires the distinct sh_pipe type for named/anonymous pipes. Separate typed
entrypoints now share one native receipt implementation, preserving same-access
rights. A real file and pipe both transfer successfully in Verify-BasesrvProduct.
The sender closes its pipe writer; the pipe remains open until receipt revoke
or disconnect, when the reader observes ERROR_BROKEN_PIPE. Wrong generations
and wait roles are rejected, repeat revoke succeeds, and existing registration,
first-VDM, reconnect and process-exit rundown cases still pass.

The owned test server is terminated after verification; idle shutdown is not
proved. Ambiguous-reply recovery, direct resource use by Check/Update/Get,
worker delivery and three-program DOS execution remain open. Files and logs
for this test stay under build/M0-T412/S3/basesrv-product; deployment unchanged.

## Source stream-owner binding checkpoint

Before wiring the new incoming receipts into Check, the selected unchanged
srvvdm.c was rechecked at the reached owners. Command construction (around
1432) copies StdIn/StdOut/StdErr only for DOS; the WOW case does not use that
DOS standard-stream carrier. BaseSrvDupStandardHandles (1868) takes the source
process from the current CSR request thread, replaces fields in order and
uses StdOutTemp equality to preserve a stdout/stderr alias. Consequently a
broker-local HANDLE cannot be placed into those fields while leaving the
source process equal to the registered client. The resource callback must
interpret the authenticated process/generation and receipt identity together;
it must never pass the receipt number directly to native NtDuplicateObject.

The existing OpenNtBaseBindResources boundary is the selected seam: retain
the original duplication/cleanup algorithms, translate their finite resource
operations, and preserve shared receipt identity for stdout/stderr. A partial
copy leaves mixed source/destination fields; do not substitute an all-at-once
replacement algorithm. BaseSrvCloseStandardHandles (2465) performs three
CLOSE_SOURCE calls and then zeros the fields, so alias revocation must remain
repeat-safe. Receiver receipt publication and rollback belong to the already
present delivery journal, not a new shadow resource table.

Update's branch around 1612 creates wait handles and duplicates DOS standard
streams only when DosSesId is zero. A nonzero DosSesId skips both operations.
Forcing a new-console/DosSesId route to bypass this unfinished binding would
therefore change source behavior and is not a valid three-program shortcut.
This checkpoint is source evidence for the next binding change, not a claim
that command dispatch or worker receipt delivery has been implemented.

The formal base_stream.c callback now implements this stream-only translation
slice. It requires the trusted source/target process pair and source receipt
generation, resolves the source into a borrowed native reference and delegates
target publication/revocation. Original BaseSrv remains the copy/alias/cleanup
owner. Unsupported native operations do not fall back to remote duplication.
The lifecycle suite links streams.obj from the formal bindings archive and
drives the original functions: a shared stdout/stderr source is delivered
once, becomes a distinct target receipt, transfers an actual pipe byte, and
is revoked twice by the unchanged original close loop. Wrong generation and
target are rejected before any delivery or field change. The formal archive
build and extended original lifecycle suite pass; the map confirms the owner.
The test target is an in-process receiver, not the product worker RPC endpoint.
Journal/ack and full resource-operation composition are still required before
selecting this callback for product command dispatch.

The same formal source translator is now exercised with the existing journal
target fixture: first stream delivery succeeds, second definitively fails.
Original BaseSrv leaves the first field as the target receipt and the second
as its source receipt. Journal rollback removes the acquired target receipt;
the source receipt remains resolvable and successfully writes another byte
through the real pipe. No original stream-loop code or replacement rollback
table was added. The formal original-lifecycle suite passes this case together
with the successful alias and negative identity cases. This proves the local
translator/journal composition, not remote ambiguous-reply recovery or worker
RPC delivery.

## Original stream loops to real broker RPC

Verify-BasesrvProduct also links a fixture-only private source bridge with the
original server and formal stream binding libraries. Map checks require the
original duplication/close functions from srvvdm.obj and the callback from
streams.obj. The driver supplies its exact owned receiver PID, with no
unrelated process discovery. The original source loop resolves a source
receipt and invokes AttachPipe on formal basesrv. Shared stdout/stderr produces
one RPC delivery; the original close loop produces two successful revokes.
Closing the sender's remaining handle leaves the pipe broken, proving no
receiver writer remains. Existing formal broker tests pass as well.

This is a real cross-process original-loop/resource-boundary test, but the
receiver is basesrv, not an independent ntvdm worker. It does not implement
worker registration, Check/Get dispatch or ambiguous-reply journal recovery.
The source bridge is test-only and excluded from the product broker link.
No guest program ran and the deployed package remains unchanged.
## Original wait-pair resource callback

The formal wait binding now delegates delivery/revocation without replacing
BaseSrvCreatePairWaitHandles or BaseSrvClosePairWaitHandles. The original
notification event remains native and source-owned; its target carrier is a
receipt ID. A per-pair trusted scope records the local event so original
failure cleanup calls actual NtClose on that event. Later record cleanup must
restore the original record's local event into its scope.

The formal archive builds and original lifecycle suite passes: target receipt
is non-inheritable, initially unsignaled and observes SetEvent on the original
server handle. Original close clears both record fields and closes the local
event. Forced delivery failure also causes the original code to close its
new event synchronously. This is a local target test, not event RPC delivery
to launcher/worker, and not proof of the complete three-program chain.

Review found that rejecting the target before recording the newly created
event prevented the scoped Close callback from honoring original failure
cleanup. The adapter now records that local event before target/callback
validation. The original lifecycle suite passes additional missing-deliver
and wrong-target cases: STATUS_NOT_SUPPORTED is preserved and the just-created
event is no longer a valid handle afterward. Original source is unchanged.
## Worker composition archive split

The generator now emits two explicit worker-only composition archives.
worker-shell.lib contains exactly machine_shell.obj and package_layout.obj;
worker-command-bindings.lib contains exactly mvdm_image_classification.obj,
mvdm_command_guest_state.obj and mvdm_command_native_child.obj. The x86 build
passes and librarian /list confirms those members. No source body was copied
or rewritten. The old combined archives and deployed product are unchanged.

This excludes public entry/launch_declaration and the three legacy local
BaseVDM policy objects from these new archive inputs. It does not prove they
cannot enter a future link via another library: final link-map checks remain
mandatory. The COMMAND image helper remains for reached child-launch consumers,
not as ntvdm's public image classifier; S4 still owns its run16 migration.
Independent worker entry, original BaseClient transport selection and the
actual ntvdm.exe link are still pending. These archives are not three-program
execution evidence or evidence of removed mirror diff/overlay lines.
## Compile-only pure-worker entry

The new app/worker_entry.c extracts only process/session/media/shell assembly
from the existing app entry. It does not construct a launch declaration,
classify a target image, run native programs, rewrite the process environment,
construct private argv or publish a local command. It passes the actual CRT
argc/argv to the existing shell's original-entry execution wrapper and uses
the same session disposal mechanism. The explicit worker_entry.obj x86 build
passes. COFF symbols show only session initialize/activate/dispose, shell
initialize/select/open/run, the two media-root operations and CRT cookies.

No ntvdm.exe link or runtime acceptance is claimed. The independent link must
select the project BaseClient transport, not an accidental system CSR import
or the legacy local provider. Broker registration and authenticated command
retrieval remain to be composed. Deployment and the existing app entry are
unchanged; this source is not selected by the old product target.

## Strict worker link and explicit transport selection

At 47fc91445, built original-softpc-candidate (447 edges) plus the original
environment archive, VDD bindings and embedded resource in the S3 product root.
A strict diagnostic link reused the process target inputs, substituting
worker_entry.obj, worker-shell.lib and worker-command-bindings.lib plus the
formal BaseClient/bindings/transport archives. No /force option was used.
It failed on three old local-service symbols in COMMAND, __swprintf and
CsrPortHeap. This is not an executable or runtime pass.

SDK 10.0.22621.0 x86 ntdll.lib /linkermember:1 exposes
_CsrClientCallServer@16. Its absence from the failure list therefore did not
prove project IPC. The private base_client.h now maps the unchanged original
call spelling/signature to OpenNtBaseClientCallServer. This is the smallest
link-name binding behind the already admitted unavailable CSR boundary, not a
new provider or mirror change. The original lifecycle suite passes with its
explicit fixture implementation and assertions excluding system CSR. The
strict worker link now reports the missing project transport explicitly.

Adding legacy_stdio_definitions.lib resolves __swprintf but conflicts with
the original host fprt.obj printf definition; that broad CRT addition is not
selected as a fix. Worker CRT composition still needs a narrow binding.
cmddisp.c's local-state dependency is diagnostic-only; cmdexec.c's begin/cancel
calls maintain the old local record's launch-pending flag and event. Original
OpenNT cmdExec32 lacks those calls and uses GetNextVDMCommand reentry instead.
They cannot simply be removed from the still-deployed local-provider build
before the real original service path is selected. Capture heap initialization,
transport implementation and COMMAND migration remain open. No deployed file
was changed and no DOS execution is claimed.

The original client has one reached historical `swprintf(buffer, format, ...)`
call, for its private STARTF_USEHOTKEY reserved string. Restoring UCRT stdio
inlines only for this translation unit made `_sprintf` collide with the
existing selected SoftPC CRT compatibility body. The selected fix leaves the
global original compile policy intact and adds the same-signature `_swprintf`
binding beside existing `sprintf`/`sscanf` bindings; it delegates to UCRT's
`__stdio_common_vswprintf` with the original unbounded count. The S3 formal
x86 archives and the complete original lifecycle suite pass. The strict worker
link consequently reports only the three old local COMMAND hooks, explicit
project transport and CsrPortHeap initialization; it does not create a worker
EXE or claim command delivery.

## Worker-private capture heap and diagnostic removal

The independent worker entry now owns the one process-local `CsrPortHeap`
required by original BaseClient capture routines: it creates the heap before
any session/media/shell action, and destroys it after session disposal. It is
not placed in a command record, broker connection or session table. Rebuilding
worker_entry.obj succeeds, and the strict worker link no longer reports that
symbol.

`cmddisp.c` also contained MVDM-HOST-DIV-191, a default-off diagnostic wrapper
around original `SVC_CMDGETNEXTCMD`. Its sole extra dependency was a locked
read of the old local BaseVDM record. The original dispatch/table call itself
did not need it. The wrapper, declaration/body and unselected fixture were
removed; the mirror README register row was removed at the same time. Rebuilt
original COMMAND and SoftPC binding archives pass. The strict link now has
three intentional blockers only: the two legacy `cmdExec32` local launch-pending
hooks, and `OpenNtBaseClientCallServer`. The former must migrate with the real
broker reentry protocol; the latter must become authenticated IPC. No old local
service object was reintroduced merely to obtain a link.

`cmdExec32` still had two MVDM-HOST-DIV-197 calls into the old local service:
one set its private launch-pending state before the original CreateThread and
one cleared it on CreateThread failure. The selected OpenNT `cmdExec32` body
has neither call; it uses its existing increment/decrement GetNextVDMCommand
sequence. Both hooks and their mirror register row were removed. Rebuilding
the original COMMAND archive and the complete current x86 process target
passes. A fresh independent strict link now has exactly one unresolved symbol,
`OpenNtBaseClientCallServer@16`. This is the intended hard boundary: no legacy
local policy, system CSR import or `force` linker option can now conceal it.

## Product CheckVDM RPC composition

Question: can the real x86 BaseClient `BasepCheckVDM` call reach the retained
original BaseSrv owner without a local fallback, a second pipe protocol, or a
native pointer/HANDLE in a command record?

Inputs: the existing versioned copied Check command/reply binding
(`base_command.c`), authenticated `ncalrpc` connection/context and process-peer
checks, and the already-proven MIDL bounded-byte transport used by the resource
fixture. The prior named-pipe experiment was removed before this composition:
it could not open on this host (`ERROR_ACCESS_DENIED`) and was not retained as
product code.

The formal `vdm_service` now exposes one narrow `Check` RPC call: authenticated
context, authenticated `sh_process`, generation, `request_bytes` plus copied
bytes, and a fixed 40-byte Check reply. The server validates the live peer then
calls the existing `OpenNtBaseServiceCheck`; that binding decodes the existing
record, binds the original request/registry context, dispatches unchanged
`BaseSrvCheckVDM`, and encodes the existing reply. The client keeps the original
`CsrClientCallServer` call shape, encodes the existing record, calls generated
`Client_Check`, and applies the existing reply. No selector, task, queue,
Console HANDLE, stream HANDLE, pointer, or new policy crosses RPC.

Manual exact x86 MIDL/CL/LINK rebuild was required because the host's Ninja
process remained idle without child compiler processes. The generated maps show
`_Server_Check` from `entry.obj`, `_OpenNtBaseServiceCheck` from
`opennt-base-bindings:service.obj`, and `_Client_Check` from the generated
worker stub. A controlled owned-process run at
`build/M0-T412/S3/basesrv-product/check-live` passed:

```text
ready=True timed_out=False client_exit=0
PASS: product BaseClient RPC first-VDM and copied original CheckVDM route
```

An initial test failure returned `ERROR_INSUFFICIENT_BUFFER` because C array
parameter decay made `sizeof(reply)` four bytes in the server handler. Replacing
it with the explicit IDL-defined 40-byte reply constant fixed that integration
bug; no original owner or command format changed. This proves only first-VDM
and a no-worker DOS CheckVDM admission/response. Worker creation/registration,
resource handoff, GetNextVDMCommand, completion, idle cleanup and a DOS guest
run remain S3 obligations; it is not three-program acceptance or publication.

## Product GetNextVDMCommand ready-command RPC composition

The next retained original owner is `BaseSrvGetNextVDMCommand` in `srvvdm.c`.
Its Console record key remains broker-local: `CheckVDM` materializes it on the
authenticated connection, and `OpenNtBaseServiceGet` supplies it only after
peer/generation validation. The wire request remains the existing bounded
Get-command payload; no Console or wait HANDLE is serialized.

The real x86 BaseClient test now performs `IsFirstVDM`, `CheckVDM(MEM)`, then
`GetNextVDMCommand(ASKING_FOR_FIRST_COMMAND)` against an owned `basesrv.exe`.
It receives the original `MEM` command through `Client_Get`, with map owners
`_Client_Get` (generated worker stub), `_Server_Get` (basesrv entry) and
`_OpenNtBaseServiceGet` (original-binding archive). The controlled result is:

```text
PASS: product BaseClient RPC first-VDM, CheckVDM and GetNext ready-command route
```

The original no-command branch creates a worker wait event only after
`BasepUpdateVDMEntry` has registered the worker process. That requirement was
the next product endpoint and is now covered below; it does not require a
transport substitute. The formal Get RPC carries a bounded zero-or-one typed
`sh_event` attachment. This remains service composition, not separate
three-program execution or publication.

## Product UpdateVDMEntry and original wait-pair composition

`BaseSrvUpdateDOSEntry` is retained unchanged. Its original process-handle
path duplicates the caller's `NtCurrentProcess()` pseudo-handle into BaseSrv,
then creates the parent wait pair. The initial product RPC process attachment
requested only query/synchronize rights. Once the existing resource binding
was in place, the reached original duplication required `PROCESS_DUP_HANDLE`.
The client now asks for that one additional right, solely for that original
`NtDuplicateObject` call.

The existing `base_resource` guard correctly rejects unbound cross-process
duplication. Product dispatch now binds the existing `base_wait` adapter only
for the duration of original Update/Get calls. The adapter preserves original
create/signal/close order, retains a local event under the existing typed
parent- or worker-wait receipt role, and exposes a duplicate only through a
bounded `sh_event` RPC output. No HANDLE, receipt, Console value, or process
pointer enters the copied command record.

An owned x86 broker/client process test now proves this exact sequence:

```text
CheckVDM(MEM)
  -> UpdateVDMEntry(PROCESS_HANDLE)
  -> GetNextVDMCommand(FIRST) returns MEM
  -> GetNextVDMCommand(exit=7) returns worker wait
```

The parent wait is initially unsignaled and is signaled by the final Get; the
worker wait remains unsignaled. The passing result is:

```text
PASS: product BaseClient RPC Check, Update and GetNext wait-event route
```

Maps select `_Client_Update` in the generated worker stub, `_Server_Update`
in the basesrv entry, and `_OpenNtBaseServiceUpdate` in the original-binding
archive. This proves authenticated service composition, not yet separate
`run16.exe` creation/registration of an `ntvdm.exe` worker, completion/cleanup,
or deployment.

## Product launcher reservation and registered worker route

The finite `base_reservation` binding already held the required launch
ownership: a launcher creates a correlation-only reservation from the original
`CheckVDM` task result, registers the suspended worker process, and the
authenticated worker `Connect` claims only the pre-registered live process.
The missing product boundary was three authenticated RPC calls. `Reserve`,
`Prepare`, and `Release` now expose only the reservation number and typed
`sh_process` attachment. Console identity remains in the broker's existing
connection-local `CheckVDM` record; it is not serialized or re-created by the
launcher.

An owned x86 three-process test proves the complete finite transition:

```text
launcher Connect + original CheckVDM(MEM)
  -> Reserve(task)
  -> CreateProcess(CREATE_SUSPENDED, reservation-child)
  -> Prepare(reservation, typed worker process)
  -> ResumeThread
  -> worker Connect claims reservation
  -> original UpdateVDMEntry(PROCESS_HANDLE)
  -> original GetNextVDMCommand(FIRST) returns MEM\r\n
  -> launcher Release(reservation)
```

The result was:

```text
PASS: reserved worker claimed, registered and received original command
PASS: launcher reserved and registered a real worker process
```

The formal maps select `_Server_Reserve`, `_Server_Prepare`, and
`_Server_Release` from the broker entry and the existing
`OpenNtBaseService*Reservation` owner from the original-binding archive.
This is the verified IPC substrate for `run16`; it is not yet proof that the
public `run16.exe` entry constructs the original `CheckVDM` request, starts a
broker, or launches `ntvdm.exe` itself. Those app-composition steps remain
open, as do task completion, reuse/idle policy and publication.
