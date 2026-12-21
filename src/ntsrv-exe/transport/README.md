# broker

Current protocol 3 adds BrokerProcess: only a matching authenticated context
can obtain a SYNCHRONIZE-only server-process attachment. It grants no process
termination or duplication rights, is not inherited, and is closed on client
disconnect. The client waits for that exact process, so a replacement broker
cannot silently take over a running command. Protocol 1/2 peers are rejected.

T412 S9 adds a strict Connect handshake: RPC interface 2.0 plus copied protocol
number and fixed 32-byte application-version fields in both directions.
All three products share `app/version.h` metadata. The server authenticates
the peer and rejects mismatches before registering a context; the client also
validates the response and releases any rejected context. Legacy RPC 1.0 is
incompatible and cannot decode the new signature. This does not change the
existing command-envelope format version 1 or original BaseSrv policy.

Versioned, fixed-width cross-process coordination contract. The legacy wire/
registry modules below remain in-process contract fixtures. S3's rpc_security
module supplies the reusable native authentication boundary, selected by the
build-only basesrv entry and real RPC fixtures. Three-program delivery is pending.

`service.idl` defines the formal service connection interface with RPC-owned
opaque context handles and typed process attachments. Context handles are
transport capabilities, not serialized native command fields. App authenticates
every connect/query/disconnect and the original binding validates PID/generation;
rundown drops registration after outstanding calls. Its `Check` endpoint carries
only the existing bounded copied `BasepCheckVDM` request and fixed forty-byte
reply; it delegates to the original service binding. `GetNextVDMCommand` now
has the same copied ready-command route and a bounded zero-or-one `sh_event`
output attachment for the original wait event. `Update` now restores the
original worker process-handle registration and the parent-event attachment.
`Reserve`/`Prepare`/`Release` bind the existing launch-reservation owner over
authenticated typed worker-process attachments; a real child worker has
claimed a reservation and received an original command. Separate public
launcher/worker composition and completion remain pending. Generated stubs
stay under build.

`rpc_security.c/.h` is new finite modern transport glue, not original BaseSrv
policy. NT4 CSR port/process authentication cannot be reused without the
excluded CSR runtime. The admitted local RPC route instead requires WINNT
packet privacy and matching OS token logon LUID/session. Scope is captured from
the owning process, never copied from a command. Native state in this private
header is not wire data. Every impersonated path reverts; failed RPC reversion
denies access and falls back to public RevertToSelf, with fail-fast if neither
can restore the thread. That exceptional failure branch remains unexercised.

The same module validates a process attachment at request entry by repeating
authorization, querying the runtime's local client PID and comparing it with
GetProcessId on the attached live process. A valid handle to a different
same-user process is not caller identity. The input remains RPC-owned; a future
registry must retain its own reference before return and assign a generation,
not keep a borrowed handle or use PID alone. This is peer identity, not authority
to register an arbitrary worker on behalf of that peer.

`vdm_receipt.c/.h` supplies the admitted receiver-local stream/wait retention
mechanic. The original CSR target-local HANDLE delivery cannot cross the
fixed-width standalone protocol; source policy remains in BaseSrv. Authenticated
typed file/event endpoints may retain a same-access reference and issue a
generation-scoped numeric receipt. Failed acquisition publishes no ID; IDs do
not wrap or get reused within a generation; revocation is repeat-safe and drain
releases outstanding references. Console objects are excluded from this path.
Each entry retains its accepted role. Resolve requires the decoder's expected
role, rejecting stream/event confusion and parent/worker-wait substitution.
The three stream roles share one family to preserve source stream aliases;
this neither widens retained access rights nor validates the kernel object
type (the authenticated typed attachment endpoint must do that first).
The receipt take operation removes an entry without duplicating or closing its
native reference, transferring ownership to the validated consumer. Wait retries
continue to borrow the same handle; final original ExitVDM close must receive
ownership once. Stream aliases must be grouped by receipt before take so they
keep one handle identity. Take is not an acknowledgement/replay mechanism and
must not precede validation or leave pending acquisition rollback behind.
After transfer, revoke/drain cannot close the new owner's handle. Real event and
pipe tests verify identity, inheritability, alias grouping and final EOF; actual
source-site handoff integration is still required.

The owner must serialize receipt operations and resource use/revocation; a
resolved HANDLE is borrowed until revocation, never serialized. Initialization
requires fresh/drained storage and a fresh trusted generation. This is not a
generic remote handle service, task policy, or authentication layer.
The real RPC fixture exercises retention/use/drain, but final wire receipt
acknowledgement, source-shaped duplication binding, alias/reply-loss handling
and concurrent endpoint integration remain unfinished. It is not yet selected
by a published product executable. Details are in the
[S3 entry evidence](../../docs/etc/evidence/m0-t412-s3-entry-integration.md).

The former pending-acquisition journal had only test callers and was never
integrated into production delivery. It has been removed. Actual production
receipt ownership, export failure cleanup and connection rundown remain with
their existing providers. The original lifecycle fixture directly revokes its
one accepted test receipt after a deliberately failed second delivery; this
does not claim that the original stream-copy function performs rollback itself.

The formal x86 `opennt-broker-owners` target also builds `broker-transport.lib`
from rpc_security and vdm_receipt using native SDK declarations
and /MT. Its manifest records source hashes and object membership. Resource
and original-lifecycle tests link this archive and check map providers,
rather than privately recompiling those production units. This is a shared
build input for the pending product links, not a completed broker executable.

The v71 RPC interface carries typed native, Check and Get arguments from
`common/protocol/vdm_protocol.h`. Method selection, call association,
authenticated generation and direction belong to the RPC boundary.
Check borrows eight bounded input buffers. Get captures caller capacities
and presence separately, then reserves the output buffers before dispatch.
Required lengths can exceed available capacity or be zero when PIF
writes a terminating NUL. The client validates all fields before copying.
Console identity stays with the service and process, file, pipe and event
attachments retain their own RPC handle types. Update stays inside NTSRV.

The detached `run16 --internal-console-probe` membership helper has been
removed. The launcher reports the member PID snapshot of its own attached
Console through its existing authenticated RPC connection. BaseSrv compares
that bounded snapshot only with registered process identities to select an
original ConsoleRecord; the report supplies no Console HANDLE, worker claim or
task selection authority.

The formal service.idl now has separate sh_file and sh_pipe input endpoints
for standard-stream receipts, plus revocation. Both use authenticated connection
generation checks and the same existing receipt lifecycle. Wait roles are not
admitted on these operations; Console remains outside file/pipe attachment.
Product tests prove actual file/pipe transfer and pipe closure on revoke or
disconnect. These incoming receipts are not yet consumed by original commands
or delivered to workers; ambiguous replies still require journal integration.

Project-owned per-user cross-process coordination component. Command records
contain only versioned copied values. Required native resources use only the
separate authenticated OS-managed attachment exception, never command fields.
