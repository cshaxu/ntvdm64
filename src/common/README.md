# Common cross-component mechanisms

The worker and Compat own WOW bindings, thread startup and asynchronous
redirector state. Common exposes only the synchronous guest-memory copy
declarations for the redirector. See `src/compat/runtime/guest_threads.c` and
`src/compat/include/mvdm_redirector_async.h` for the adjacent contracts.

`native-hook/` owns the shared hook payload context and suspended-child
installation coordination. Hook-specific interception remains in NTHook;
the generic process injection mechanism remains in `lib-win32/process-hook`.

`guest-memory/` owns the copied-value access and redirector declarations used
across worker and DLL source boundaries. The existing worker session remains
the only guest-memory and lease-context authority; no state is allocated here.

`base-srv/` owns shared BaseSrv client, identity-scope and copied transport
mechanisms. The XP-shaped client uses local Compat scratch storage.
Only copied values enter the service protocol.
NTSRV retains server-side authorization, task and lifecycle
policy. `rpc/` remains a separate sibling for product-specific RPC calls. Generic
local RPC and I/O mechanics are owned by `src/lib-win32/rpc` and `src/lib-win32/pipe`.
Final native file-path resolution belongs to `src/lib-win32/file`.

The service IDL is the single method list. MIDL reads it twice. The normal
pass emits signatures. The two-line ACF selects async and context concurrency
from the same declarations. Preserve the ordering and types of existing calls.
JoinFrontend sends a root locator and optional execution locator in one call.
Only NTSRV resolves them. The client owns the returned root process handle.
The management query uses its own RPC interface UUID and separate contract.

Common owns the NTSRV RPC contracts and the process launch protocol.
`protocol/command_environment_interface.h` defines the one-hop stream mask and
working-directory names used by NTVDM, run16 and native launch.
The launcher does not need the Console pipe ABI to use them.
Worker-base can depend on common. Common has no dependency on either
role library or any executable-private implementation.

`codec/native_launch` validates counted UTF-16 fields, builds borrowed input
views and manages the lifetime of queued values. MIDL owns serialization. It does not create processes,
authenticate clients or duplicate capabilities. Those remain endpoint-owned.
common-codec.lib is its single selected provider; private archives do not
embed a second copy. Local target materialization is separately declared in
ntvwm-exe/native_process.h. The implementation is separately selected by NTVWM
and its fixtures, not Run16 or NTCON. It materializes copied arguments and
restricted inherited handles for CreateProcess; caller-owned admission,
target binding, execution and lifetime decisions remain outside common.
I/O-client instance state is declared in
compat/console/console_io_interface.h, not a wire protocol header.

`src/compat/console/transport.c` owns the shared NTCON named-pipe protocol client:
ordered requests/replies, frame chunks, title publication, input decoding and
atomic key-return encoding. It retains borrowed pipe/peer/cancel handles and
owns only its local operation event. Callers keep their locks across exchanges
and frame transactions. Activation is one attempt; backend retries, binding,
guest execution, renderer state and lifecycle decisions remain caller-owned.
Its low-level records live in compat/console/console_io_interface.h and its pipe
primitives in lib-win32. The common-console.lib archive packages this B
implementation. Both worker products use it.

`lib-win32/rpc/local_binding` owns the identical project-added BaseClient/NTMON
ncalrpc binding/auth-parameter/rollback mechanism. It takes explicit output
state, retains no global instance, returns precise RPC errors and releases
all partial bindings/strings on failure. A successful binding is caller-owned.
BaseSrv scope builds the endpoint once from Run16Id, Windows session and logon.
An inherited launcher context wins over --id=N, including when its ID is zero. Callers retain application checks, peer validation and loss policy. lib-rpc.lib is its sole provider.

The process core binds one authenticated peer. A Windows thread-pool wait
notifies the role of confirmed service loss. Disconnect unarms the wait and
drains callbacks before releasing handles. Execution clients install their
cleanup once when connecting. The frontend does not link the launch adapter.

- `base-srv/native_command.c` owns native command delivery and receipts.
  A failed transport invalidates partial results. A valid completion can
  carry an application error and a consumed target result at the same time.
- `base-srv/worker_control.c` owns worker control requests and blocking
  frontend acquisition. NTSRV decides handoff, release and retirement.
- `base-srv/frontend_client.c` owns frontend calls including launcher startup
  and restoration. Each call checks and releases its own reply attachments.
- `base-srv/base_rpc_client_launch.c` converts XP Check/Get requests and
  replies using typed MIDL parameters. The XP binding maps native fields
  to those types without serializing native pointers, stream handles or
  another message header. Update executes inside NTSRV and has no wire codec.

`rpc/call.h` confines RPC exception handling to the typed stub invocation.
An initialized asynchronous call must drain before its storage goes away.
Each operation releases partial attachments on error. Successful output
handles belong to its caller. Inputs and the connection view are borrowed.

`rpc/management` carries the existing project-added TaskSnapshot and
TerminateWorker client exchanges. Its explicit view borrows a binding and
process capability; these connectionless calls retain server authentication
and version checks without creating BaseClient registration. Partial failed
snapshot allocations are freed; successful copied records belong to the caller.
NTMON retains reconnect, selection, confirmation, UI and resource lifetime.
NTSRV remains snapshot and termination authority; common never enumerates tasks.

`lib-win32/process-observation/console_members` shares allocation, bounded capacity growth, current-Console
sampling and release only. The caller explicitly supplies its initial/maximum
capacity and API-read ceiling. A failure exposes neither partial data nor an
allocation. Growth retries are immediate size negotiation, not timer polling.
Root identity reporting retains two reads and 4096 PIDs; frontend anchor/join
checks retain 4096, native quiescence/launcher resume retain 65536. Authentication,
member liveness, join acceptance, resume and quiescence remain local policies.
Single-member launcher cleanup remains its local stack-buffer query.

`lib-win32/pipe/pipe_transfer` is project-added byte transport, not a third message
protocol. It is shared by the worker frontend client, frontend channel and
transport fixtures. The native command/startup control pipes and their reply
DTOs are removed; these operations use authenticated NTSRV RPC.

- Pipe, peer, cancellation event, operation event and buffer are borrowed.
  The caller serializes access and releases them after operations are drained.
- A stack operation is local state, never wire data. Begin reports immediate
  completion or pending; finish checks the actual transferred length. Cancel
  drains pending I/O before returning, including cancellation/completion races.
- Exact transfer loops over partial transfers with checked buffer capacity.
  Completion-first and peer-death-first are explicit policies. A frontend may
  use begin/finish/drain around its own input-ready wait without exporting that
  business state into common.
- No registry, scheduling, lifecycle decision, frame interpretation, rendering
  or reverse dependency on worker-base/EXE-private code belongs here.

Builds select neutral archives as explicit link inputs to their consumers,
never as objects embedded in EXE-private or worker-base archives. Common has
no dependency on worker-base or any executable-private implementation.
Objects, generated RPC files and fixtures remain under build/.
