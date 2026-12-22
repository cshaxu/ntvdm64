# Test preparation tools

These scripts build test probes, prepare owned guest copies and configure
isolated test inputs. They are not the Windows setup or migration packages.
Formal host and addon build/publication entrypoints remain in `tools/`.

- `build-*.cmd`: test-specific DOS, memory, VM, Win3.1/95 and WOW probes.
- `create-guest-probe.cmd`, [`prepare-guest-probe-copy.mjs`](../prepare-guest-probe-copy.mjs),
  `rebase-guest-paths.cmd`, `relocate-guest-hives.cmd`,
  `select-guest-launch.cmd`, `reapply-win95-test-launch.cmd`:
  owned guest copies and their launch profiles.
- `prepare-*.cmd`: test input, guest configuration and witness preparation.
- `stage-system32.cmd`: create a build-owned runtime package for tests.

Existing ownership checks, original guest immutability and fresh-output
requirements apply. These scripts use released addon utilities or the
existing native build graph; moving the wrappers does not change those inputs.
