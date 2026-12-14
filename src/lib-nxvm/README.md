# NXVM shared libraries

The Types, Base, KVM Base, KVM Window and selected PCM files are
byte-identical imports from SoftPC src/lib. Their original `lib/` include
namespace is preserved by adding this directory to the compiler search path.
Source provenance and selected production units are owned by
`../ntcon-exe/nxvm-import.json`; corresponding upstream tests are under
`test/lib-nxvm/lib`. Product-specific bindings remain outside these trees.

Both the worker PCM archive and frontend use the same Base sync and Types.
The four PCM files provide the common stream and its Win32 backend. The
right Control transition test calls the platform interface directly, in
addition to the imported decoder test. Project-owned tests and lifetime
registration remain local.

The libvterm archive and notices remain unchanged; their manifest and bindings
remain with NTCON. Neither sibling repository is a build/runtime dependency.
