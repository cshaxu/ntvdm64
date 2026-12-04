# run16

`main.c` is the public CreateProcess-shaped launcher. It discovers the image,
calls the selected original classifier, and starts/submits and waits for its
direct target. It does not own Console/Window presentation, input pumps,
hidden Console helpers, a guest executor or BaseSrv DOS/WOW record policy.

## Launch contract

```text
run16 [--wait] <binary> [arguments]
```

`run16 --resolve-guest-path <absolute-existing-directory>` is a query-only
Setup interface. It uses the same product-root `ntvdm64.ini` reader as the
worker and returns the existing local host short path on stdout. It starts no
broker or guest, retains no mapping, and returns a nonzero Windows error for
invalid configuration or an unavailable/unrepresentable path. Unmapped drives
use normal host filesystem resolution. Quote paths ending at a drive root as
`"C:\."` rather than ending a quoted command-line argument with a backslash.

`launch_options.c` consumes only leading launcher options; the remaining
command text retains target arguments. DOS and native Console targets remain
synchronous. Native GUI targets return the actual creation result by default;
`--wait` waits for the process and returns its exit code. Accepted native
targets are not terminated merely because their launcher exits.

WOW targets use original BaseCheckVDM/Update/Get/Exit task records. Default
asynchronous launch waits for the authenticated original InitTask startup
notification (or original redundant-WOWEXEC successful no-op), not merely queue
admission or worker existence. `--wait` retains original task completion;
it does not promise an invented Win16 process exit-code contract. Worker
failure and task completion are separate outcomes. Project Status and the S8
evidence record own verification, publication and delivery state.

Non-image command text retains the existing COMSPEC /c fallback for COMMAND
built-ins, batch files and shell syntax. Classification failure routed through
that path returns the shell result, not a fabricated GUI creation result.

## Frontend and service boundary

The existing `frontend-client.lib` now has this launcher source owner:
`bootstrap_client.c` and `native_request_client.c`. Its private API declarations
remain here; cross-component protocols and the copied packet codec belong to
`common`. No launcher-owned pipe transfer wrapper remains.
NTCON reuses common transport/codec without linking target creation.
`native_launch.c` is the separately linked restricted resource/CreateProcess
primitive used for service bootstrap and by NTSRV/NTVWM creation. Native
GUI/text targets route through NTSRV; run16 no longer creates them locally. It owns
no worker state, Console session, execution policy or frontend renderer.

`frontend_scope.c` coordinates the independent `ntcon.exe` frontend only
through NTSRV. It requests an authenticated character-session association,
submits native execution and waits for the broker's direct result plus final
I/O acknowledgement. Worker creation and Console takeover/return coordination
are NTSRV operations; no launcher/frontend or launcher/worker pipe remains.
It owns no renderer
or frontend notification pump. `ntcon-exe` owns visible Console, Window,
display state, direct worker I/O and input routing. NTVWM owns its ordinary
hidden Console and native targets. Borrowed-Console native completion does not
end worker residency. A self-owned Console can close on exit only after NTSRV
confirms final I/O release and no remaining use; the worker does not decide
that policy. There is no product helper or ConPTY backend.
Original guest devices, painters and execution remain in ntvdm/MVDM.
GUI segments do not inherit character-frontend authority; character segments
can share their authenticated frontend without sharing completion ownership.

The ntsrv client library owns the service protocol and bindings to original
BaseSrv records. NTCON reports its attached root Console identity through its
authenticated connection; BaseSrv owns matching and resident-worker reuse.
The launcher does not register an outer Console member snapshot. Native
handles remain local or explicitly authenticated transferred capabilities. No
frame/input stream is relayed through the broker.
