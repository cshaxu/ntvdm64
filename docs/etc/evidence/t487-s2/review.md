# T487 S2 test-tool relocation audit

The owner requested including the pending tools changes with the T487 closure
supplement on 2026-12-03. S1 product acceptance remains unchanged. This bounded
S2 audits the migration, its callers and related preparation tests; it does not
admit the queued performance work or change production binaries.

## Scope and review

All 24 root-level test CMD wrappers move to test/integration/setup. Their complete old/new
comparison is preserved in build/t487/tools-review/moves.diff, with original
HEAD bytes under old/. Changes adjust repository roots, build-graph paths,
released-tool paths and sibling/operator-script calls. Parameter validation,
ownership checks, failure propagation, copy ordering and cleanup are unchanged.
The three byte-identical moves are copy-guest-probe, prepare-ems-test and
prepare-progman-test. No forwarding copies remain at the old locations.

All 57 changed test/Full callers were reviewed. The 56 non-Python files are
exactly equivalent after reversing test/integration/setup path substitutions (line endings
normalized for this auxiliary comparison). The Python selector fixture also
creates the new nested test/integration/setup directory; its test assertions are unchanged.
Changed PowerShell files parse successfully. Active test/integration/setup/src/workflow
references contain no calls to deleted wrappers; build-tools references are
intentional generated native-graph helpers, not stale root-level paths.

Root tools README and test/integration/setup README distinguish test preparation from
operator installation packages and formal product build/publication entries.
Production source, mirror files, original guest and assets are untouched.

## Verification and delivery

See result.json for targeted results and evidence locations. The related suite
exercises path failure preservation, owned-copy cleanup, binary input staging,
diagnostic staging, Win31 preparation/restoration, compiled probe path binding
and Win95 selector missing-input cases. Existing performance measurements also
used the relocated system32 staging wrapper successfully for three real cases.
No product Full is repeated: the unchanged S1 package retains Full33/33.
This test-only relocation is delivered through Git; published product images
and operator packages need no replacement.
