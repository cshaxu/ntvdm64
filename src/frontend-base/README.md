# Frontend instances

NTCON and each NTVDM VM embed one zero-initialized service. The host owns
the immutable callbacks, key, context and notification, retirement, broker,
state and input handles until a successful stop. A failed join retains them.
Worker-base is a peer, never a link dependency.

The control thread follows NTSRV decisions over RPC. One reader handles
the broker-granted I/O pipe. A zero pair orders detach. A transport fault
does not grant ownership. Host open either supplies a bound context or
undoes its own partial setup. The reader finishes before pipe EOF, then
the controller joins, disposes and acknowledges. A failed attachment with
no reader still disposes a successfully opened adapter.

Envelope checks and reply identity belong to the reader. Adapters own
payload semantics, presentation, final acknowledgements and input. Include
both cancellation handles in blocking adapter waits. The VM also observes
invalidation and broker loss. Keep the read-side input event in the
overlapped wait and rearm after resetting readiness before a peek.
