# Addon x86 instruction fixtures

The shared MSVC x64 executable runs the independently authored test variants with
controlled DOS or VMM services. Windows startup and installed guest behavior are
checked by their own integration tests.

Provide the Windows x64 `unicorn-2.1.4-cp37-abi3-win_amd64.whl` archive from
the [Unicorn 2.1.4 release files](https://pypi.org/project/unicorn/2.1.4/#files).
Its SHA-256 is `D7107500C64CE5C168FBFF6BEF9485B5DB1350050036F4CEA568650CF8BDBDF5`.
CMake extracts and links the native SDK under the build cache. No Python
installation or import is required. The library is used only by the test process.

For the default unit checkpoint, place this verified archive in
`<temp-root>/.tools/unicorn/unicorn-2.1.4-cp37-abi3-win_amd64.whl` or set
`NTVDM_UNIT_UNICORN_ARCHIVE` to a verified offline copy. The checkpoint runs
the bounded COMPAT95 and IOSCMP95 instruction contracts with controlled
inputs from the current build. A missing archive stops the checkpoint; the
build checks the archive and extracted library hashes. Package builds and
publication have no SDK dependency.

[Addon units](../verify-units.mjs) build the tester through the shared
[fixture graph](../../../tools/build/BuildFixtureGraph.cmake). The same
four COM images exercise the mouse driver under Unicorn and the guest CPU.
The addon graph produces them once. The two runners verify their own results.

The compat case uses W9XCORE.SYS and its corresponding NASM listing.
It loads the pinned NTIO.SYS from assets/winnt.zip and runs its real
character entry points, including extended keyboard input and a nested
printer request. It checks device-chain preservation, deferred RMD,
callback register and flag preservation, and an occupied SETVER table.
IOS uses synthetic service and caller fixtures.

The [original-sample driver](../../integration/addon/verify-machine.mjs)
accepts inputs beyond this unit corpus. Its RMM case reads the identity-checked
original RMM.PDR as signature input. Keep original-sample evidence separate
from the synthetic RMM, PDB and KRNLEXEC unit receipts.

The `krnl` case takes the SYS and NASM listing from `tools/build-addon.cmd krnlexec`.
Add at least six distinct `--kernel PATH` and three `--non-kernel PATH` options
to the same driver and listing arguments as `compat`. It reads the pinned NTDOS from
`assets/winnt.zip`, checks launch classification and the original EXEC return
target, and exercises failure cleanup, Ctrl+C and vector ownership with mocked
DOS services. It records every input identity and leaves the source files intact.

The `pdb` case takes `--vmm PATH` pointing to the previously recorded expanded
VMM32 image (SHA-256 `BAE0A8C385DA1E1E5F0DF920E54ED0FCB72EF1255234763B7AA8A0A643AF1C0C`).
Use the expanded output of the retained media study, kept outside Git. The test
checks the real service instruction slices with mocked VMM services, including
the PSP/DTA distinction, per-VM ownership, DOSKey and qualified debug input.
