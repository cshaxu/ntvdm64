# T492 S11 tool migration

The owner limited tool migration to implementations outside `src/` and
`test/` and retained the installed patch prerequisites. The reference was
win16style T41 S1–S2 at `4b879c08`. NTVDM64 configures and runs with its
own sources, fixtures and tool cache. The reference checkout was read-only.

## Dispositions

| Old entry or surveyed source | Current entry | Reason and actual consumers | Verification |
| --- | --- | --- | --- |
| `.github/workflows/governance.yml` | Same CI workflow | Windows CMD calls the existing Node.js governance and link checks. No separate product build workflow is tracked. | Governance and relative links. |
| `tools/build/native/cvidc.cpp` | `tools/build/native/cvidc.mjs` | The x86 worker configuration projects original CPU/Video/SAS metadata. JavaScript handles multiline matching and preserves input bytes. | All four files matched the frozen old outputs; missing input rejected. |
| `tools/build/native/font.c` | `tools/build/NativePcFont.cmake` | Fixed-width extraction from the pinned ROM is a CMake rule shared by the worker, native family and window fixtures. | Frozen output matched byte for byte, independent readback checked 7,680 glyph bytes, and a changed input was rejected without replacing the output. |
| `tools/build/native/package-id.c` | Same native executable for PE resource I/O | Package staging and evidence readers exercise Win32 Begin/Update/EndUpdateResource and non-executing LoadLibraryEx resource reads. The structured manifest operation moved out of this executable. | Native GUID generation, resource stamping/readback, machine checks and malformed-image controls passed. |
| `tools/build/native/package-manifest.c` | `tools/build/native/package-manifest.mjs` | Native staging CMDs and JavaScript runtime verification share one parser. Lexical validation preserves rejection of duplicate keys and noncanonical machine tokens. | Frozen CLI rows matched on the 13-image manifest. Supported component sets, BOM and 12 malformed cases passed. Physical staging and source-provenance checks passed. |
| `tools/build/native/tib.cpp` | `tools/build/native/verify-vdm-tib.mjs` | JavaScript parses binary x86 COFF and the linker MAP for the production worker and instrumented links. | Actual TIB size 1,652 bytes and original owner passed; truncated COFF and wrong linked owner failed. |
| `tools/build/addon/publish-addons.cmd.in` destination copy/delete sequence | `tools/build/PublishTransaction.cmake` | The CMD still prepares and verifies candidate metadata. A single CMake transaction stages files, moves without overwrite, verifies, and handles rollback and recovery. | Success, repeated deployment, conflict, mid-commit rollback, interrupted journal and second-writer preservation passed. The real addon entry published 14 driver images and 9 utilities to a temporary copy. |
| `tools/audit/Invoke-ProductVerification.mjs` generic Node-child supervision | Pinned `headless-run` through `tools/build/headless-run.mjs` | The JavaScript entry retains test planning and structured results. Headless-run owns the ordinary Node command tree. Raw CMD argument forwarding and native desktop probes retain their existing paths. | Exact vector including an empty argument, spaces, quotes, trailing backslash and Unicode, working directory, all streams and exit 77 passed. Verified descendant cleanup on direct exit, timeout and supervisor termination. A wrong offline digest was rejected. |
| `tools/build/wow32/templates` three C translation units | Same WOW32 objects | The DLL entry bridge and both import aliases are product ABI code compiled into WOW32, with no standalone tool executable. | Cached x86/x64 build and export ordinal check passed. |
| `src/non-mvdm/sdktools/{generr,listmung}` and `src/mvdm-host/wow32/genwowit.c` | Same original generator targets | RTL error table and WOW message/thunk producers remain in the original source trees. | Product build resolved all three producer paths. |
| `src/addon/tools-exe` and other released tools under `src/` | Same native tools | The nine utilities stay with their release contracts and installed patch callers. Existing Windows/Run16 prerequisites are retained. | The temporary addon transaction validated all 23 published digests. |
| Native tools and fixtures under `test/` | Same native targets | Real Windows behavior remains test-owned. For example, the Setup stage2 fixture observes and restores NTFS short names and precise timestamps through Windows APIs. | The C/C++ test files are byte-identical to the baseline. JavaScript test callers of the four migrated tools were updated. |

## Artifact identity

The two final host publication locations still match all 26 recorded
S10 image hashes. Twelve unstamped inputs are byte-identical. The rebuilt
x86 NTVDM was stamped with the same GUID in a temporary copy. That comparison
differed only in the PE COFF and debug-directory timestamp fields.
The addon candidate's 23 hashes match its manifest. Its FATADD and LFNCMP95
DLL rebuilds differ from the published images only in the corresponding
timestamp fields. All nine utility payloads match byte for byte. Their
checked-in publication-template input digests were updated for provenance.
The recorded payload digests, formal binaries and original guest bytes
are unchanged.

No `src/` or native `test/` implementation changed. The non-excluded mirror
delta is zero points and lines. The test-only Node additions record the
generators' exact frozen outputs, process behavior and publication failures.

## Final acceptance

Cached full compilation, targeted Product, package identity and the
publication and process contracts passed. [Full verification](s11-full-verification.json)
passed 30 unique gates on the same released package across the first run
and focused continuation. The first run stopped at FATADD because the
publisher's list conversion had changed its build-file provenance hash.
Moving the list conversion into the CMD template restored that build file
exactly. The continuation passed FATADD and all remaining gates. The unit
gate passed 561 executions on both attempts. The online headless-run
installer path was not exercised; the pinned offline copy and a wrong
digest were checked.

The exact-target cleanup removed `build/t492-s11` after all owned jobs
exited. The inventory recorded 6,006 files and 119,552,209 bytes.
Stable Ninja/compiler caches and the verified headless-run cache remain.
