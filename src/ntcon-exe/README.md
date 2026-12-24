# NTCON

NTSRV controls the lifetime of a single frontend and grants one worker
at a time. The main thread owns startup and the service record.
frontend-base separates the management pump from the cancellable reader.
The KVM owner drains callbacks without letting input sources wait on a
snapshot or an acknowledgement. Ctrl+Alt+I selects the interface,
Ctrl+Alt+F toggles fullscreen and Ctrl+Alt+M releases the pointer.

- channel.inc accepts v38 frames and handoff transactions. Both ends
  of a snapshot return geometry and cursor state under the reader lock.
- NTVDM selects BIOS character output when character I/O starts. VGA
  invalidations update the worker plane. The update boundary sends the
  frame once. Cursor-only changes and XP Console operations remain valid.
- grid.inc decodes only the visible rows into KVM. The last acknowledged
  frame supplies omitted rows. The cooked root is borrowed read-only until
  return. page.inc crops and extends handoff cells without a second Console.
  A native release transfers the complete raw buffer, including offscreen
  cells. A failed transfer never replaces the previous committed content.
- input.inc preserves raw Console keys, uses KVM virtual keys and tracks
  returnable transitions until the current reader retires. Undelivered
  keys survive a handoff within a lease.
- frontend_session.c borrows the latest KVM frame under the session lock.
  It serializes display changes, acknowledgement waits
  and physical Console ownership. Park restores the borrowed cooked page
  and releases snapshots. A subsequent attach samples the caller anew.
  Final return prevents a new lease.

The four imported trees remain frozen. Use the layered delivery commands
in tools/README.md for build and verification.
