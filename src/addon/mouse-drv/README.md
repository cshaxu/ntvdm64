# Unified Windows mouse driver

One authored source, `mouse.asm`, produces one release image, `MOUSE.DRV`.
It covers Win1.01, Win2.03, Win3.0 real/standard/enhanced, Win3.1
standard/enhanced, Win95, Win98 and Me. Build with `tools/build-addon.cmd mouse`;
publish with `tools/publish-addons.cmd`. All setup packages consume
`assets/release/MOUSE.DRV`. Media compression must preserve these bytes.

The NE module has one code segment and one loader-owned automatic data
segment. It has no resources or imports, declares protected-mode compatibility
(NEINPROT), and retains expected version zero for the older loaders. Internal
selector relocations supply DS at asynchronous entry points. No private
writable-code alias or Windows-version-specific runtime branch is needed.

INT2F/1686 selects real or protected execution. INT33 and DPMI adapters share
coordinate normalization, button conversion and event delivery. The Windows
USER callback draws the Windows pointer; the existing DOS provider retains
hardware/PIC ownership. Enhanced mode with a shared DOS provider temporarily
exchanges the callback around its previous IRQ9 handler. Nested invocations
preserve their own callback and register state.

Direct registration exchanges the DOS callback with INT33/14h. Delivery
stays off until the hide succeeds. Active Enable changes only the USER
target. Disable first stops delivery, restores the IRQ or DOS handler, balances
its pointer hide, then frees the DPMI callback. Failed releases retain state
for retry rather than freeing a live callback. WEP uses the same cleanup;
old Windows loaders need not invoke WEP, so automatic DS is loader-owned.

Ordinals 1/2/3 are Inquire/Enable/Disable, 4 is MouseGetIntVect, and 8 is WEP.
The selected provider vector is INT71 (IRQ9); absence returns -1. Export
signatures and real-mode far-call/protected callback conventions are retained.

The mouse101-tests and mouse30-tests targets are real/protected-mode test
families against this same source, not alternative driver binaries.
Run `node test/integration/observation/build-mouse-driver-fixtures.mjs --family all --build-root build/mouse-check` from the repository root to collect both families.
Select `win101` or `win31` to collect one family. Inspect an individual driver with
`node test/integration/observation/audit-mouse-driver.mjs --driver <path>`.
See [S34](../../../docs/etc/evidence/t513-s34.md) and the
[earlier evidence](../../../docs/etc/evidence/mouse-unified.md).
