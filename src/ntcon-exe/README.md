# NTCON

NTSRV controls the lifetime of a single frontend and grants one worker
at a time. The main thread owns startup and the service record.
frontend-base separates the management pump from the cancellable reader.
The KVM owner drains callbacks without letting input sources wait on a
snapshot or an acknowledgement. Ctrl+Alt+I selects the interface,
Ctrl+Alt+F toggles fullscreen and Ctrl+Alt+M releases the pointer.

- channel.inc checks the v36 transaction and reply boundaries. Both ends
  of a snapshot return geometry and cursor state under the reader lock.
- grid.inc uses private Win32 buffers for terminal semantics. Native deltas
  repair the last changed rows before switching pages. VGA validation and
  page writes precede commit. Public KVM slots carry the rendered view.
- input.inc preserves raw Console keys, converts Window events and tracks
  returnable transitions until the current reader retires. Undelivered
  keys survive a handoff within a lease.
- frontend_session.c serializes display changes, acknowledgement waits
  and physical Console ownership. Park restores the borrowed cooked page
  and releases private pages. A subsequent attach samples the caller anew.
  Final return prevents a new lease.

The four imported trees remain frozen. Use the layered delivery commands
in tools/README.md for build and verification.
