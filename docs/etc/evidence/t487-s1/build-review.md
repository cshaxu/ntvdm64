# T487 A15 build-dependency review

Fixed range: `112586ecc..3fac4df1c`; code commits `8b4015c00`, `65ad190f7`, `bada14c85`. Main admission baseline `98cb3bdd8`. Read-only source/receipt review; no builds, tests, cache modification or commits performed. Historical side-worktree results are distinguished from required merged-main validation.

## Conclusion

The lifecycle producer bridge is a coherent minimal cross-CMake-graph dependency repair. It delegates to existing worker groups instead of duplicating their compile/link recipes. The CMAKE_OBJECT_PATH_MAX230 setting is appropriate path-shortening configuration, not a production ABI modification. No intra-invocation dependency cycle or duplicate compiler recipe was found in these changes. One build invocation must own both caches; two independent simultaneous build processes remain unsupported coordination, not fixed by this bridge.

## Actual dependency chain

`tools/build/wow32/lifecycle-tests.cmake` obtains worker directory from the actual NTVDM_PARENT_IMPORT_LIBRARY. It reads six existing worker manifests (base/real/dialog/reclaim/retirement/startup), deduplicates the output paths, and declares them BYPRODUCTS of a single `wow-lifecycle-worker-inputs` custom target. That target runs CMake build on those same six existing worker-group targets. Existing fixture link commands already list the corresponding worker files in DEPENDS; no new parallel source list or alternate compilation flags are introduced.

The worker owner remains `tools/build/worker/lifecycle-tests.cmake`, whose groups select original production inputs plus the existing profile-specific page fixture object. `worker_unit` produces its outward object via the existing copy_if_different edge. Therefore an unchanged compile result need not change the outward object timestamp. The bridge must run before dependent consumer dirty checks; generated Ninja rules must retain its byproduct/restat relationship. Do not replace this with only add_dependencies/order-only ordering: that does not by itself prove changed producer output triggers same-invocation consumer rebuilding.

The worker groups do not invoke WOW32 consumer targets. The bridge calls a different build directory. Its output names are deduplicated before declaration. Within the WOW32 graph no competing worker compile rule is added, so the graph is acyclic by the reviewed owner chain. All six groups are checked even if one fixture is requested; this is deliberate coarse dependency-check overhead, not a runtime or build-speed improvement.

Manifest paths are tracked in CMAKE_CONFIGURE_DEPENDS. The outer EXISTS check uses lifecycle-inputs.txt; if the worker graph was never configured the lifecycle consumer targets are not available, and if companion manifests are missing configuration fails instead of fabricating inputs. Canonical product setup must configure the worker first. A missing entire manifest is different from a missing declared object output.

## Existing fixed receipt evidence

The A15 entry in `docs/etc/evidence/wow32-architecture-remediation.json` records actual producer/consumer cases:

| Case | Compile steps | Fixture links | Producer checks | Result |
|---|---:|---:|---:|---|
| unchanged before | 0 | 0 | 1 | exit0, consumer timestamp unchanged |
| changed worker source | 1 | 1 | 1 | exit0, consumer changed in same invocation |
| restored source | 1 | 1 | 1 | exit0 |
| missing outward worker object | 0 | 1 | 1 | exit0, existing copy edge recreates output |
| unchanged after | 0 | 0 | 1 | exit0, consumer timestamp unchanged |

Six real lifecycle executables passed there: task, window-borrow, window-reclaim, dialog-lifecycle, process-retirement, init-notification. Source modifications caused existing configure regeneration and took24–36s; unchanged checks took4.3–4.7s including environment setup. These are historical evidence, not current-main runtime results.

## CMAKE_OBJECT_PATH_MAX

`65ad190f7` sets230 after project and before defining targets in the WOW32 graph. It asks CMake to shorten source-path components for object files. It neither renames public symbols nor alters source code or original guest. Existing receipt records a lifecycle output path at260 causing compile failure, followed by successful retry with hashing. The limit cannot rescue an arbitrarily long build-root prefix; current main's shorter path should not be presented as reproducing the historical long-root failure. Check generated object paths and compiler response files in the actual merged graph. It applies only to the WOW32 CMake graph, not every cache in the repository.

## Concrete merged-main validation plan

After root merges and completes its cached production build, use the existing WOW32 x86 wrapper. Do not run a separate worker prebuild for these cases: that would mask the defect being tested.

```cmd
call build\.ninja\msvc-x86-release\wow32\msvc-x86.cmd cmake --build build/.ninja/msvc-x86-release/wow32 --target wow-lifecycle-task wow-lifecycle-window-borrow wow-lifecycle-window-reclaim wow-lifecycle-dialog-lifecycle wow-lifecycle-process-retirement wow-lifecycle-init-notification --verbose
```

Targets produce `build/.ninja/msvc-x86-release/wow32/lifecycle-<case>.exe`. Run each once after the final restored-source build; expected exit0. These fixtures create their own owned state. Preserve source/hash, manifest, compile/link counts, timestamps and command exit in the existing T487 evidence directory.

1. Warm initial build, then invoke the same six-target command unchanged. Expect one producer bridge check, no compiles and no fixture links, and identical consumer mtimes/hashes.
2. With exclusive build ownership and byte backup, choose `test/mvdm-host/wow_dialog_page_faults.c`, an existing profile-specific worker source. Apply only a temporary harmless comment to make it dirty, invoke **only the consumer command once**, and check that worker compilation precedes any affected consumer link. Do not require a link solely because source mtime changed: if object bytes are identical and copy_if_different retains outward output timestamp, no consumer relink is correct. To prove actual changed-output propagation, use a controlled fixture-only observable constant change in a known test function, record it, and restore before executing acceptance fixtures. The historical receipt's changed-source case can be reused if its exact mutation evidence is retained; do not invent changed semantics from a comment-only mutation.
3. Restore original bytes and rebuild through the consumer command; final source hashes must match the admitted merge. Any temporary modification must be excluded from delivery.
4. Move, rather than destroy, only the generated outward `worker/obj/tests/lifecycle/dialog-page.obj` into owned evidence storage, retaining its compiled underlying CMake object. Run consumer command once. Expect recreation through existing copy edge, no compiler invocation if underlying object remains valid, and affected consumer relink. Verify recreated bytes. This operation is a targeted owned-cache test, not source deletion.
5. Invoke unchanged again: one producer check, no compile/link. Requesting all six together must not cause six simultaneous producer invocations. Inspect generated Ninja BYPRODUCTS, explicit file dependencies and restat before attributing timing to correctness.
6. Record actual object path lengths (including full absolute prefix) and absence of path-related warnings; ordinary cached build verifies main's paths. No new worktree or long-path stress setup is required merely to reenact a fixed historical failure.

## Additional A15 build binding

`bada14c85` changes the existing ABI witness to read W32DllInitialize's declaration from its new header owner and track that header with CMAKE_CONFIGURE_DEPENDS, while retaining actual entry-body projection. This avoids silently testing an obsolete declaration location. Root's ABI reviewer should run the existing BOOLEAN/loader fixtures against the merged declaration owner; no replacement fake entry implementation is needed.

No production behavior change is caused by the producer bridge or path-limit setting. Main's later /FI and UUID library fixes must remain when integrating the CMake changes.