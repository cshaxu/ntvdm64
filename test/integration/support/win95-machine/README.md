# Win95 x86 instruction fixtures

The shared MSVC x64 executable runs the independently authored test variants with
controlled DOS or VMM services. Windows startup and installed guest behavior are
checked by their own integration tests.

Provide the Windows x64 `unicorn-2.1.4-cp37-abi3-win_amd64.whl` archive from
the [Unicorn 2.1.4 release files](https://pypi.org/project/unicorn/2.1.4/#files).
Its SHA-256 is `D7107500C64CE5C168FBFF6BEF9485B5DB1350050036F4CEA568650CF8BDBDF5`.
CMake extracts and links the native SDK under the build cache. No Python
installation or import is required. The library is used only by the test process.

For the default unit checkpoint, place this verified archive in
`build/.tools/unicorn/unicorn-2.1.4-cp37-abi3-win_amd64.whl` or set
`NTVDM_UNIT_UNICORN_ARCHIVE` to a verified offline copy. The checkpoint runs
the bounded COMPAT95 and IOSCMP95 instruction contracts with controlled
inputs from the current build. A missing archive stops the checkpoint; the
build checks the archive and extracted library hashes. Package builds and
publication have no SDK dependency.

Run from the repository root with NASM, Node and the regular MSVC/CMake/Ninja tools.
Use a fresh evidence path below `build` for each invocation.

```cmd
node test/integration/addon/verify-machine.mjs --case rmm --sdk-archive build/unicorn.whl --rmm O:/drivec/WINDOWS/SYSTEM/IOSUBSYS/RMM.PDR --output-root build/rmm-test
node test/integration/addon/verify-machine.mjs --case ios --sdk-archive build/unicorn.whl --output-root build/ios-test
node test/integration/addon/verify-machine.mjs --case compat --sdk-archive build/unicorn.whl --driver build/.ninja/addon/compat95/compat95.sys --listing build/.ninja/addon/compat95/compat95.lst --output-root build/compat-test
```

The RMM case reads the identity-checked original RMM.PDR as signature input.
IOS uses synthetic service and caller fixtures. Both preserve the tested startup
and chaining assertions and record input and executable hashes.

Build COMPAT95 with `tools/build-addon.cmd compat95`, then pass the resulting
SYS and NASM listing from the same build. The compat test loads the pinned
NTIO.SYS from assets/winnt.zip and runs its real character entry points,
including extended keyboard input and a nested printer request, in a
synthetic DOS session, including device-chain preservation, deferred RMD,
callback register and flag preservation, and an occupied SETVER table.

The `krnl` case takes the SYS and NASM listing from `tools/build-addon.cmd krnlexec`.
Add at least six distinct `--kernel PATH` and three `--non-kernel PATH` options
to the same command shape as `compat`. It reads the pinned NTDOS from
`assets/winnt.zip`, checks launch classification and the original EXEC return
target, and exercises failure cleanup, Ctrl+C and vector ownership with mocked
DOS services. It records every input identity and leaves the source files intact.

The `pdb` case takes `--vmm PATH` pointing to the previously recorded expanded
VMM32 image (SHA-256 `BAE0A8C385DA1E1E5F0DF920E54ED0FCB72EF1255234763B7AA8A0A643AF1C0C`).
Use the expanded output of the retained media study, kept outside Git. The test
checks the real service instruction slices with mocked VMM services, including
the PSP/DTA distinction, per-VM ownership, DOSKey and qualified debug input.
