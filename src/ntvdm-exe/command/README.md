# COMMAND bindings

Startup binds the XP environment converter and guest memory lease services.
The compatibility provider captures COMMAND state and prepares independent
requests before the CPU yields. Both the synchronous COMMAND callback and
the asynchronous VM executor use the worker's native launch implementation
in win32/command_process_compat.c.

A prepared request is single-use. The VM job supplies its launch context,
waits for the returned process or VM cancellation and owns the returned
handles. NTSRV retains authority over the child chain. A failed submission
leaves the request and text provider with the caller.
