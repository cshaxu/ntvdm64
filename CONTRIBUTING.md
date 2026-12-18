# Contributing

Read the [Documentation Guide](docs/README.md) and current
[Project Status](docs/states/CURRENT.md) before proposing or changing work. The
authorities linked there control this repository; this file is a submission
guide only.

## Change Record

Every change records:

- affected ownership boundary and user-visible behavior;
- source provenance, license, and redistributability effect when applicable;
- focused verification and retained evidence; and
- deferred work or an owner-approved exception.

Follow the architecture, coding, documentation, and execution rules in
`docs/rules/`. Historical source and BYOB material additionally follows the
[source policy](docs/etc/operations/policy/source-policy.md).

Run `node tools/governance/Verify-DocumentationGovernance.mjs`
and `git diff --check` when the checkout has Git metadata available.

## Build Output Layout

The [execution policy](docs/rules/EXECUTION.md#build-cache-and-disposable-lifetime)
owns the two cache roots, disposable-task budgets, safe cleanup and evidence
retention. Do not retain per-task compiler trees or copy a CMake build tree.
Use CMake and CTest **4.4.1** from the same installation. CMD build wrappers
select the first matching pair on PATH. For direct preset or script calls,
run `call tools\build\select-cmake.cmd` first in the same command prompt.

Use [tools/delivery.cmd](tools/README.md#host-delivery) for host delivery.
It calls tools/build.cmd for all release products and tools/test.cmd for
unit and integration builds and execution. Follow the
[mandatory test levels](docs/rules/EXECUTION.md#mandatory-host-delivery-entry).

For focused development the root CMake entrypoint supports the actual MSVC source islands. Configure
from the matching Visual Studio developer environment, for example:

```powershell
cmake --preset msvc-x86-release
cmake --build --preset msvc-x86-release --target wow32
# Other original-manifest targets: worker (x86);
# native-worker/frontend/monitor/launcher/service, hook64 (x64).
```

## CPU configurations

Default CMake presets and tools/build.cmd use SPC486. For an explicit SPC386
control use tools/build.cmd x86 spc386, or the msvc-x86-spc386-release and
msvc-x86-spc386-release-ccache presets. The latter two share their own cache,
separate from the default SPC486 tree. The existing explicit SPC486 preset
remains usable. No CPU implementation changes are implied by this selection.

Small, Medium and Large deliveries share the audited checkpoint via tools/test.cmd.
Follow the [layer scope](docs/rules/EXECUTION.md#layer-selection) for all
three commands. This runs the in-scope units plus the other CPU's selected
CTest and SoftPC/CCPU units, with separate results and actual worker compile-profile checks.
`NTVDM_UNIT_CPU_PROFILE` chooses which profile runs the default selection; it
does not disable the other CPU's mandatory units.

## Incremental developer builds

Use Ninja and the ccache preset for normal product, unit, integration and
helper builds. Reserve uncached presets for explicit diagnostic comparisons. Direct cmake --build and
direct Ninja inherit fixed cache locations from the generated commands, not
the invoking shell's environment. Returning to the ordinary preset clears
the launcher. MSVC retains its existing /O2 release profile, not GCC's /O3.

```powershell
cmake --preset msvc-x86-release-ccache
cmake --build --preset msvc-x86-release-ccache --target wow32
cmake -E env "CCACHE_DIR=$PWD/build/.ccache" ccache --show-stats
```

The lower-level source-owner generators still accept -CompilerCache and a
stable -BuildRoot below .ninja, using the same real CMake configuration.
Their generated runners initialize MSVC for direct Ninja. Current product
publication follows the active packet, never a disposable build/output copy.
Reconfigure after changing original source-owner manifest selections; do not
reuse an old graph as proof of a new source selection.
A cache hit is acceleration, not behavioral acceptance. Tests and compilers
run in owned background jobs as required by the execution rules.

## Reports and retained evidence

Integrate independently readable reports into the appropriate `books/` topic.
Keep indexed evidence and provenance under `docs/etc/`, selected test sources
under `test/`, and published package files under `assets/release/`. Do not
recreate the retired root publication directory.
