# Compatibility bindings

The production implementation is the S16 reconstruction. Public seams
live in include. Private C implementations and SDK declaration supplements
live in private. The WOW32 DLL consumes wow32 and private/wow32.
The historical implementation is not an include or link input.

## Ownership

* host_context.c binds worker state. lease.c and address.c mediate guest
  memory. The CPU and guest instruction streams stay in mvdm-host.
* guest_fs.c resolves mapped drives. command_capture.c and command_vm_capture.c
  share executable resolution, keeping guest arguments separate from the
  resolved host image. No drive mapping is installed in Windows.
* vm_ingress.c, vm_continuation.c, vm_io.c and vm_notify.c implement
  admission, suspended work, I/O and completion. worker_control.c exposes guest terminal events and
  drains guest execution. NTVDM handles service instructions. The broker owns resource lifetime and task results.
* display.c and vm_text.c provide text transfer and staging. The frontend
  presents committed frames. vga.c handles host video registration.
* wow_page.c owns guest projections and window borrows. WOW32 registers
  handlers in wow32/handlers.c. USER32 and GDI32 execute native operations.
  Keep the guest-visible identities valid through nested calls and retirement.

Use the repository build and test entry points. Both CPU profiles and the
actual WOW task lifecycle are required for production acceptance. Read the
[S16 evidence](../../docs/etc/evidence/t510-s16.md) for the narrower isolated
results. They do not certify a production delivery.
