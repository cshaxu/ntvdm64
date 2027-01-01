# Compatibility bindings

B implements the guest and host contracts listed in the [S31 audit](../../docs/etc/evidence/t513-s31.md).
Module contracts use role_interface.h. The include directory preserves
paths required by mirror consumers. The xp-abi directory supplies SDK
and ABI declarations. See the [ownership rules](../../docs/rules/CODING.md). The build uses no reference implementation.

- The worker owns host_context. Arena views and leases translate guest storage.
  CPU execution stays in mvdm-host.
- guest-fs keeps per-VM drive directories and searches DOS programs on ordinary host paths.
  COMMAND captures the working directory before native launch. Guest SUBST cannot alter host devices.
- BaseSrv stages submissions and receipts. The broker owns service
  lifetime and completion. VM continuations own suspended work and I/O.
- console and vm stage text for frontend projection.
- WOW32 borrows guest identities across callbacks. USER and GDI perform
  native operations. Registry mutations stay in the guest shadow.

Use the repository [delivery entry](../../tools/README.md) from B.
Exercise both CPU profiles, dependent addons and live WOW tasks.
