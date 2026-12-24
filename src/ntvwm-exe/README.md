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

console_state.c reads the active viewport and checks geometry on every tile.
presentation.c manages snapshot, input, sampling and drain. Native v38
VIDEO frames carry a visible Unicode row bitmap, changed rows, palette,
viewport, pointer and cursor. native_publication.c compares rows with the
last acknowledged viewport because the publisher may supersede a sample.
Only release forces a full buffer transaction, including offscreen rows,
before returning pending keys and waiting for the final acknowledgement.
A service-requested flush retains the route and sends no full snapshot.
native_text.c packs OEM glyphs only for an embedded VM with a guest font.

## Verification

Use the [delivery workflow](../../tools/README.md) and the
[regression suites](../../test/README.md). Cover both worker roles,
nested handoff, cancellation, redirected streams, frame fidelity and
service loss. Test fixtures build individual units as well as the worker.
