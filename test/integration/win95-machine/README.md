# Win95 x86 instruction fixtures

The shared MSVC x64 executable runs the independently authored test variants with
controlled DOS or VMM services. Windows startup and installed guest behavior are
checked by their own integration tests.

Provide the Windows x64 `unicorn-2.1.4-cp37-abi3-win_amd64.whl` archive from
the [Unicorn 2.1.4 release files](https://pypi.org/project/unicorn/2.1.4/#files).
Its SHA-256 is `D7107500C64CE5C168FBFF6BEF9485B5DB1350050036F4CEA568650CF8BDBDF5`.
CMake extracts and links the native SDK under the build cache. No Python
installation or import is required. The library is used only by the test process.

Run from the repository root with NASM, Node and the regular MSVC/CMake/Ninja tools.
Use a fresh evidence path below `build` for each invocation.

```cmd
node test/integration/win95-machine/verify.mjs --case rmm --sdk-archive build/unicorn.whl --rmm O:/drivec/WINDOWS/SYSTEM/IOSUBSYS/RMM.PDR --output-root build/rmm-test
node test/integration/win95-machine/verify.mjs --case ios --sdk-archive build/unicorn.whl --output-root build/ios-test
```

The RMM case reads the identity-checked original RMM.PDR as signature input.
IOS uses synthetic service and caller fixtures. Both preserve the tested startup
and chaining assertions and record input and executable hashes.
