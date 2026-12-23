# Compatibility bindings

B implements the guest and host contracts listed in the [S31 audit](../../docs/etc/evidence/t513-s31.md).
The headers in include describe interfaces. Private SDK supplements stay
with the implementations. The build uses no reference implementation.

- The worker owns host_context. Arena views and leases translate guest storage.
  CPU execution stays in mvdm-host.
- guest_fs resolves virtual drives per guest. Command capture preserves
  guest arguments separately from the resolved executable.
- BaseSrv stages submissions and receipts. The broker owns service
  lifetime and completion. VM continuations own suspended work and I/O.
- display and vm_text stage text for frontend projection.
- WOW32 borrows guest identities across callbacks. USER and GDI perform
  native operations. Registry mutations stay in the guest shadow.

Use the repository [delivery entry](../../tools/README.md) from B.
Exercise both CPU profiles, dependent addons and live WOW tasks.
