# Native worker

NTVWM is the x64 native worker. NTSRV selects its role and owns task
registration, frontend association and retirement. The internal arguments
are the service instance and either `--cui-worker` or `--gui-launcher`.
Use run16 for user launches.

## Requests

- next_command.c receives the service command. main.c owns the worker
  controls and route. Request zero resumes a valid text binding only.
- execution.c runs a GUI launch inline. A successful startup transfers
  tracking to the service. No hidden Console or text completion is needed.
- Text jobs own their target handles and wait independently. The group
  serializes the final checkpoint through the service reply. Never hold
  the route lock across a target wait. A target exit code and an I/O
  error are separate results.
- native_process.c creates the target with the submitted directory,
  environment and standard streams. Preserve redirected handle aliases
  and limit inheritance to selected handles.

## Presentation

The hidden Console belongs to the worker. The frontend supplies a snapshot
on activation. The pump consumes release requests and samples at 20 ms
only while presenting for active users. Input uses worker-base readiness.
A frame-relative mouse batch needs one viewport read. Keys need none.

console_state.c owns Console operations. presentation.c manages snapshot,
input, sampling and drain. Native v37 BEGIN declares the buffer dimensions.
Unicode tiles cover the first page and size changes, then only changed rows.
END carries revision, viewport, attributes, cursor, palette and pointer.
native_text.c packs OEM
glyphs only for the embedded VM with a handed-off font.
native_publication.c compares rows against the last successful END.
Only changed rows update the private cache under the publication lock.
A failed transaction invalidates its dimensions for a full resend.
A sampled page may be superseded before publication. A final flush retains the route when
the service requests it. Release returns pending keys and closes I/O.

## Verification

Use the [delivery workflow](../../tools/README.md) and the
[regression suites](../../test/README.md). Cover both worker roles,
nested handoff, cancellation, redirected streams, frame fidelity and
service loss. Test fixtures build individual units as well as the worker.
