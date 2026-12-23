# NTCON

NTSRV admits one worker pipe at a time. The frontend-base service handles
control separately from the reader. Only NTSRV can order park or return.
The first attach acquires the Raw Console through the shared Broker.
Changing workers keeps that lease, the publisher and logical screen alive.
Park releases the lease and allows a new one. Return ends it permanently.

- frontend_session.c owns KVM selection, source lifetime and acknowledgements.
  Ctrl+Alt+I changes interface, Ctrl+Alt+F toggles Window fullscreen and
  Ctrl+Alt+M releases capture. Graphics requires the Window leaf.
- input.inc converts source events to the worker record stream. Retiring
  a source balances held input. The Broker is the only physical reader.
- grid.inc owns the inactive logical Console page and its candidate.
  Raw output starts at buffer origin. Windows may scroll to the cursor.
  Only final restoration copies the logical view back into the caller's
  cooked viewport. Physical repaint belongs to KVM.
- channel.inc brackets snapshots and native W-cell transactions. A native
  commit carries viewport, cursor, attribute, serial, palette and pointer.
  Same-size pages alternate, repairing the last changed strip for deltas.
  VGA overwrites all cells and retains both font banks,
  cursor spans and indexed graphics. Both feed one immutable publisher.
  An ACK covers the selected consumer, not a physical screen measurement.

Build and verify through the repository delivery scripts. The imported
src/lib, src/kvm, test/lib and test/kvm trees stay byte-identical to the pin.
