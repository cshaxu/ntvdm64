# NTCON

NTSRV controls the lifetime of a single frontend and grants one worker
at a time. The main thread owns startup and the service record.
frontend-base separates the management pump from the cancellable reader.
The KVM owner drains callbacks without letting input sources wait on a
snapshot or an acknowledgement. Ctrl+Alt+I selects the interface,
Ctrl+Alt+F toggles fullscreen and Ctrl+Alt+M releases the pointer.
NTCON registers these bindings. KVM Session owns the preference and
resolves forced graphics. Follow Session surface actions to retire the Raw
reader when Console becomes unused and bind a fresh reader on return.
Pending keys may be lost at interface cutover. Worker handoff alone
keeps the active input source.

- console_channel.inc accepts v41 frames and handoff transactions. DOS acquires
  a single bounded OEM snapshot. Native workers read wide tiles between
  matching geometry and cursor headers under the reader lock.
- NTVDM selects BIOS character output when character I/O starts. VGA
  invalidations update the worker plane. The update boundary sends the
  frame once. Cursor-only changes and XP Console operations remain valid.
- grid.inc decodes only the visible rows into KVM. The last acknowledged
  frame supplies omitted rows. The cooked root is borrowed read-only until
  return. page.inc crops and extends handoff cells without a second Console.
  A native release transfers the complete raw buffer, including offscreen
  cells. The final VIDEO_DATA commits the staged allocation as the page.
  A failed transfer never replaces the previous committed content.
- input.inc preserves raw Console keys, uses KVM virtual keys and tracks
  only currently pressed keys for the active reader. Undelivered
  keys survive a handoff within a lease.
- frontend_session.c borrows the latest KVM frame under the session lock.
  KVM owns frame delivery per leaf and Window freeze state. NTCON
  advances the display for a new frame or changed interface. Caption
  and modal updates alone do not submit frames. A drain still waits
  for an acknowledgement when no new frame is pending. Park restores the borrowed cooked page
  and releases snapshots. A subsequent attach samples the caller anew.
  Final return prevents a new lease.

The four imported trees remain frozen. Use the layered delivery commands
in tools/README.md for build and verification.
