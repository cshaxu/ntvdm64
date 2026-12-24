# Frontend instances

NTCON and each NTVDM VM embed one zero-initialized service. The host owns
the immutable callbacks, key, context and notification, broker,
state and input handles until a successful stop. A failed join retains them.
Worker-base is a peer, never a link dependency.

The control thread follows NTSRV decisions over RPC. A state change prompts
a retirement query. The level-triggered work event and reader exit prompt
request handling after that query. The broker refreshes the work event
when accepting a channel or acknowledging its release. One reader handles
the broker-granted I/O pipe. A zero pair orders detach. A transport fault
does not grant ownership. One host context spans open, dispatch and finish.
The reader finishes before pipe EOF, then the controller joins and
acknowledges. If attachment or reader creation fails after a successful
open, the controller performs that finish once before closing the pipe.

Envelope checks and reply identity belong to the reader. Adapters own
payload semantics, presentation, final acknowledgements and input. Include
both cancellation handles in blocking adapter waits. The VM also observes
invalidation and broker loss. The synchronous wait policy borrows the
service only during pending I/O. After a read or peek the provider queue
event determines channel readiness. EOF signals only the private channel
event, keeping the next connection independent.
