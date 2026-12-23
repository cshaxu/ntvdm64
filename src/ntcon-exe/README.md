# NTCON native frontend

NTSRV selects the frontend, admits one live I/O channel and orders retirement.
NTCON attaches to the creator's Console. It owns presentation and physical
input for that Console and its optional Window. Neither presentation path
classifies workers. NTVWM owns its hidden Console and the native targets.
NTVDM owns DOS and WOW execution. The launcher has no direct frontend IPC.

## Ownership

- main.c and session_arguments.c consume the inherited handles and optional
  lease. session_service.c performs the one-off Console membership check
  requested by the service and reports restoration only after successful
  teardown. Control and I/O waits belong to separate frontend-base threads.
- console_channel.c implements frontend_base_ops. It lends the current logical
  grid to console_frontend.c under the session lock. A publication owns its
  private candidate until commit or abort. A post-commit projection failure
  ends the channel after the reply. A snapshot holds the lock across reads.
- frontend_session.c owns the presentation thread. Attach, detach, idle park
  and management return share one serialized request slot. Park permits a
  fresh import at reacquisition. Management return freezes presentation.
  A presentation barrier accepts only the requested committed frame serial.
- surface.inc and input.inc are private parts of that translation unit.
  Surface conversion, palette, cursor and projection share a single logical
  grid. The physical viewport clips the projection and unused cells are
  cleared. Host scrollback is not guaranteed. Keyboard receipts identify
  individual transitions. A source boundary releases only keys actually
  delivered to the corresponding consumer. Peek never commits a transition.
- window_controller.c adapts the pinned KVM library. window_frame.c fills
  its writer directly from validated text or indexed graphics. The input
  queue records UI-thread state. Keyboard and mouse adapters preserve
  source retirement, capture, dead keys and visibility transitions.

The two JSON manifests record dependency provenance. The retired libvterm
research archive has no product link edge. See the [S14 evidence](../../docs/etc/evidence/t513-s14.md)
for the active implementation and validation scope.

## Window library import

The import manifest pins all four SoftPC modules at
5e51175bf2cfcb51e8e8fce2f595236e0491025c. CMake selects 19 Win32
production units and exports the platform headers as os_*_interface.h.
Source and upstream tests retain their original bytes. Linux providers
are present for provenance only. The sibling checkout is never required.

Ctrl+Alt+I switches between Console and Window on release. Graphics
still requires a Window. Ctrl+Alt+F toggles the active Window between
windowed and fullscreen presentation on release. Ctrl+Alt+M releases
mouse capture. The guest retains its video mode and logical dimensions.

The frontend I/O producer decodes directly into the exchange's unheld writer.
Four small slot descriptors own lazily allocated, actual-size text OR RGB
payloads; the library retains immutable processing/displayed frames until safe
retirement. There is no full-frame staging copy in frontend_session or the
controller. The existing indexed worker wire becomes RGB at that boundary;
wire text limits remain 160x96/font32, independently of dynamic library capacity.
Text underline and both cursor spans retain their wire semantics, with Window
as the sole blink-phase owner. A failed decode is never committed.
`node test/integration/verify-component-fixtures.mjs --suite window-library --output-root build/window-library` checks pinned
bytes and builds the real Win32 leaf with a non-interactive contract fixture.
The [S14 evidence](../../docs/etc/evidence/t513-s14.md) distinguishes real
channel and Window coverage from library-only tests.

Console titles retain the existing 128-byte ACP producer boundary. NTCON converts
them to the imported Window API's UTF-8 representation. Owner-approved display
truncation keeps the longest complete UTF-8 prefix fitting 127 bytes plus NUL;
it does not alter the original Console title or the worker/frontend protocol.

INPUT_RESET releases only successfully delivered keys belonging to that source,
discards frontend-local dead-key composition, and retains the live source identity.
SOURCE_RETIRED alone permanently retires that identity. Native mouse capture
release remains owned by kvm-window, not by the NTVDM worker.

Logical text-region state is separate from the visible Console's physically
limited viewport. Backend handoffs use the logical region; only presentation
uses host window limits. NTCON routes native pointer motion/modifiers but does
not integrate its position or draw a native arrow. NTVWM composes its text
block cursor in the common frame; NTVDM retains its original guest cursor.
No worker depends on this component's private renderer or display dimensions.
