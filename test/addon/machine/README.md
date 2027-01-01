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
mouse, PEHOOK16, INSIGNIA, MLTITASK, LFN, timer, VDMBOOT and NLSSET cases with controlled
inputs from the current build. A missing archive stops the checkpoint; the
build checks the archive and extracted library hashes. Package builds and
publication have no SDK dependency.

[Addon units](../verify-units.mjs) build the tester through the shared
[fixture graph](../../../tools/build/BuildFixtureGraph.cmake). The same
four COM images exercise the mouse driver under Unicorn and the guest CPU.
The addon graph produces them once. The two runners verify their own results.
