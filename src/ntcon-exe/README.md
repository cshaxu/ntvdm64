# NTCON

NTSRV controls the lifetime of a single frontend and grants one worker
at a time. The main thread owns startup and the service record.
frontend-base separates the management pump from the cancellable reader.
The KVM owner drains callbacks without letting input sources wait on a
snapshot or an acknowledgement. Ctrl+Alt+I selects the interface,
Ctrl+Alt+F toggles fullscreen and Ctrl+Alt+M releases the pointer.

- channel.inc rejects retired opcode 7 and checks v37 transactions. Both ends
  of a snapshot return geometry and cursor state under the reader lock.
- NTVDM selects BIOS character output when character I/O starts. VGA
  invalidations update the worker plane. The update boundary sends the
  frame once. Cursor-only changes and XP Console operations remain valid.
- grid.inc borrows the original page read-only. page.inc imports the
  viewport directly into the target geometry. Direct mutations use private
  storage. One video configuration survives successive worker connections.
  Native deltas repair the last changed rows before switching pages. Validated VGA frames
  go directly to KVM. Console access and handoff convert the last frame
  to a Unicode page, replacing the old page only after every write succeeds.
- input.inc preserves raw Console keys, uses KVM virtual keys and tracks
  returnable transitions until the current reader retires. Undelivered
  keys survive a handoff within a lease.
- frontend_session.c borrows the latest KVM frame under the session lock.
  It serializes display changes, acknowledgement waits
  and physical Console ownership. Park restores the borrowed cooked page
  and releases private pages. A subsequent attach samples the caller anew.
  Final return prevents a new lease.

The four imported trees remain frozen. Use the layered delivery commands
in tools/README.md for build and verification.
