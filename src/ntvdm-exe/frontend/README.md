# NTVDM embedded VM frontend

A DOS VM command owns one frontend-base service during off-CPU execution.
The continuation token identifies that use of the VM handle. The executor
serializes handle reuse and rejects duplicate work for the same generation.
NTSRV owns registration, association and retirement. Its frontend key and
the child launch context remain separate from the worker's upstream context.

The channel borrows the input event and provider until retirement joins the
reader. A nonzero registration result identity requires cleanup even when
pump startup fails. The job first stops admission and cancels outstanding
guest acknowledgement waits, then requests closure and waits for NTSRV.
Rundown joins all jobs before the worker releases its host resources.

The frontend test uses real service and I/O threads with a control fixture.
The executor test covers admission and rundown. Broker bootstrap checks
registration, independent contexts and handle reuse over RPC.
