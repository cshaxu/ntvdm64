# Build Tools

This directory contains tracked build entry points. The
[execution policy](../../docs/rules/EXECUTION.md#build-cache-and-disposable-lifetime)
is the sole output/cache/lifetime authority. CMake presets select native
architecture/configuration trees; original source-owner manifest generators
retain their source lists and historical flags. Clear-BuildOutput.mjs alone
owns exact-target disposal and final residual inspection.

Root-level compiler/linker products are prohibited and deliberately are not
hidden by `.gitignore`. Do not keep a reusable task-specific configure tree.

The WOW and original USER compiler profiles share their private declaration
assembly in `wow32/include/`. The WOW32 graph exposes that search root to
its original, generated and product units. The worker's original event
unit and the dedicated WOW fixtures receive it explicitly. Compat
implementation units continue to use their own A/B include roots.

`bootstrap.cmd` builds the selected original generators and native package
identity tool in `build/.ninja/build-tools` with MSVC and CMake/Ninja.
`NTVDM_VSDEVCMD` may select the Visual Studio environment script explicitly.
`NativePcFont.cmake` verifies the pinned ROM and emits the two bitmap arrays.
`native/cvidc.cmake` uses CMake for the original slot and declaration
patterns, validated setter offsets and the byte-exact four-file projection.
Both producers preserve the timestamp of an unchanged output.

`cmake -DMAP=product.map -DOBJECT=dpmiint.obj -P tools/build/native/verify-vdm-tib.cmake` uses
binary COFF parsing and linked MAP inspection for storage, ownership,
overlap and startup binding. Production and instrumented links share it.
Build CMD entrypoints do not require Node.js. Generated runtime staging CMDs
use `native/package-manifest.cmake` for strict manifest validation.
For a disposable runtime, `refresh-package.cmd` runs the parser in
`native/refresh-package.cmake`. Both SHA-256 passes run inside CMake.
One multi-image stamp follows successful preflight. Discard the stage on
failure. A failed batch can leave partially stamped images without a
completion manifest.

Product verification supervises ordinary Node guest-runner commands with
the [MIT-licensed headless-run v2.0.0 x64](https://github.com/mnaoumov/headless-run/releases/tag/v2.0.0).
Provision it explicitly using `cmake -P tools/build/InstallHeadlessRun.cmake`
or pass `-DOFFLINE_FILE=<verified-exe>`. The runtime also accepts an
already installed copy via `NTVDM_HEADLESS_RUN` and checks its SHA-256
before use. Builds and tests never download it implicitly. The cache
under `build/.tools/headless-run/` remains outside the release payload.
Raw CMD forwarding and native desktop probes retain their existing entrypoints.

Addon publishing verifies the generated metadata and calls
`PublishTransaction.cmake` once to stage, move without overwrite, and
verify images and the final manifest. If an interruption leaves a journal,
invoke that script with the same `STAGE` and `DESTINATION` and
`-DRECOVER=ON`. A conflicting writer is preserved and the original backup
stays in the transaction directory until the conflict is resolved.

The AMD64 Hook graph is now owned by `hook/CMakeLists.txt`, not a PowerShell
graph generator or a parsed x86 reference graph. Its original25 source entries
retain their order, individual include boundaries and selected MSVC options.
MIDL, DLL exports and the existing installer/image-machine fixtures are native
targets in the same stable `msvc-x64-release/hook` tree. The fixture launcher
comes from the actual native launcher producer, never published assets.

`tools/build.cmd` configures and builds all thirteen host images and addons with native
CMake/Ninja, building AMD64 producers before their x86 consumers. It works
from any current directory and accepts optional `x64` or `x86` selection;
x86 requires the current native producers. `worker/CMakeLists.txt` owns the
CCPU40 worker, VCDEX, VDMREDIR, Hook32 and existing worker fixtures. Original
source lists, selected flags, export ordinals and source hashes remain live
inputs. No released package is used to bootstrap host compilation.

Use the [host delivery procedure](../README.md#host-delivery).
Delivery.cmake orchestrates the build, DeliveryPackage.cmake verifies and
publishes it, and DeliveryGit.cmake handles reviewed paths and synchronization.
Test.cmake serves tools/test.cmd. It binds the WOW window observer to
worker-window-snapshot.exe and builds test dependencies before integration.

The five AMD64 consumers are now owned by
`native-family/CMakeLists.txt` and their component source/link lists. They do not
consume an x86 reference graph or invoke an interpreted graph generator. Native
MIDL, original configuration extraction and manifest hashing remain live input
operations. The NXVM import manifest still selects and verifies its sources.
Frontend has
no worker-base or original RTL body dependency; source-specific C11 settings
and test entry points are retained. Import validates PE machine, EXE/subsystem
and copied hashes before replacing a build-cache product slot.

Monitor selects the existing management/RPC and broker transport plus its
native MIDL client, not machine/frontend font code or original VDM/RTL bodies.
Its layout/RPC/session fixtures use the same selected sources; actual package
verification can select an explicit native MonitorRpc fixture so x64-client/
x86-service behavior is exercised rather than only the old x86 test client.

`tools/build-fixtures.cmd <x86|x64> observation-tools` builds the native
observers. Observing private Window userdata requires an observer of
the frontend's native width; its NTVDM fault diagnostics retain the x86
context through WOW64 APIs when the observer is x64. This is test-only memory
observation, not a production protocol or extra product/helper.

`tools/build-fixtures.cmd x86 wow-controls` builds the explicit native WOW
control graph. The observation runner retains runtime assertions and research
selection; it delegates all binary production to that CMD entry.

`tools/build-fixtures.cmd x86 worker-diagnostics` builds the former environment,
COMMAND, thread-exit and DPMI trace variants under the worker cache's
`diagnostics/<boundary>/`. Each image writes `events.txt` in its own directory;
the lifecycle-only DPMI variant is named `dpmi-lifecycle`. They reuse current
product profiles, archive membership and link inputs. These diagnostic images
are not release images or self-contained runtime packages. Use the established
isolated-package staging and matching manifest before a guest diagnostic run.
Use `node test/integration/tools/build/verify-product-build.mjs worker-diagnostics --root build/.ninja/msvc-x86-release/worker/diagnostics` to verify linked owners. The same runner checks the configured product compile commands with `softpc-profile` and runs the register-layout controls with `endian --scratch build/<fresh-evidence> --architecture x86` or `x64`.

`tools/build-fixtures.cmd x86 cpu-contracts` builds the NEG64, leaf declaration,
CPU-notification and native INT-prefix fixtures. The assertion entry is
`node test/integration/observation/verify-cpu-contracts.mjs --evidence-root <fresh-build-path>`;
it also requires the explicit negative ABI targets to fail with C4113.
Use `node test/integration/observation/verify-ccpu-linked-image.mjs <case> --worker-build <worker-cache> --image <worker-exe> --output build/<new-report>.json` for read-only code and link correspondence. The cases are `sign-flag`, `transfer`, `alu`, `neg64` and `control`. NEG64 also takes `--fixture` pointing to the native witness. These reports complement the guest behavior tests.

The run entry `node test/integration/observation/verify-ccpu-execution-fixtures.mjs <case> --build-root build/<fresh-dir>` covers `bit-fault`, `bit-matrix`, `far-exception`, `port-privilege`, `slave-bios-eoi`, `niddb-no-retry` and `dpmi-buffer-state`. For `x87-pages` and `x87-span`, supply `--fixture <built-exe> --output build/<fresh-report>.json`. Build-owned fixture paths and linker MAPs remain explicit evidence inputs.

For serial worker compilation, set `MVDM_BUILD_JOBS=1` and call the generated
`build/.ninja/msvc-x86-release/worker/run-ninja-parallel.cmd` with the target.
This uses the same native dependency graph and initializes its MSVC environment.
The former PowerShell command-replay fallback is retired; a Ninja dispatch
failure remains a failed build rather than triggering a second execution path.

The generated `run-ninja-parallel.cmd` is the formal execution entry point for
that graph. It initializes the matching MSVC environment once, then invokes
Ninja with eight translation-unit jobs. Build rules invoke `cl`, `rc`, `lib`,
and `link` directly from that inherited environment; they do not start a
per-translation-unit shell or environment script. `/MP` remains deliberately
absent because Ninja owns parallel scheduling. Pass a narrow library or
fixture target during iteration and use the complete candidate target only for
a packet gate.

An admitted fixture may declare `supportSources`, each constrained to a
`tests/` source. Ninja compiles those objects immediately before the fixture
and its libraries. This keeps a test-only replacement of a generic mechanical
callback out of every production library; it is not a second production build
variant or a component input.

The test-only `window-inspector` fixture uses the existing Windows Framework64
`v4.0.30319/csc.exe` compiler through CMD/CMake. Its tracked C# source is compiled
into the stable fixture cache; test runners load the DLL without Add-Type source
compilation. This compiler is required only when selecting that fixture, and the
DLL is never a product release input.

### Fixture build ownership

Use tools/build-fixtures.cmd for host C probes, including private drives and
WOW timeline observation. The architecture graph owns the object files and
repository-local ccache. Configure and build under one lock. The configuration
receipt covers options, tool identity and CMakeCache contents. Ninja checks
included build definitions and compiler dependencies on every request.
Test results always require their own runtime evidence.
