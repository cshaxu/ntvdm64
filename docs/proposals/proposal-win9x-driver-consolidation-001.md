# Proposal — Windows 9x driver consolidation and naming

## Scope and status

Admitted on 2026-12-15. [T498 closure](../history/m0-t498-closure.md) records the eight-image delivery and remaining limitations. This proposal covers the ten products originally built
from `src/addon/win95-drv/`. Keep the existing [Windows Setup package](../../tools/win95-setup/README.md)
and its other dependencies, including KRNLEXEC.SYS, INSIGNIA.386 and MLTITASK.386.

## Release contract

Use four component names across Windows 95, 98 and Me. Each component
has one DOS 8.3 basename. SYS runs in real-mode DOS, 386 is a static Windows
VxD, and DLL is an x86 VDD loaded by the host worker.

| Component | Existing files | Target file | Ownership |
| --- | --- | --- | --- |
| W9XCORE | COMPAT95.SYS | W9XCORE.SYS | DOS startup, XMS, resident device and IOS state, JFT and LFN callbacks, keyboard and logo handoff |
| W9XCORE | RMMCMP95.386, IOSCMP95.386, PDBCMP95.386 | W9XCORE.386 | RMM disk structures, IOS TSR table and CurrentPDB compatibility |
| W9XFAT | FATCMP95.SYS | W9XFAT.SYS | DOS disk interrupts during Setup and installed launch |
| W9XFAT | FATCMP95.DLL | W9XFAT.DLL | Host virtual FAT view |
| W9XLFN | LFNCMP95.386 | W9XLFN.386 | Win16 and Win32 file services, classic DOS paths and JFT lifecycle |
| W9XLFN | LFNCMP95.DLL | W9XLFN.DLL | Host namespace, aliases, searches and volume queries |
| W9XTIMER | TMRCMP98.386 | W9XTIMER.386 | Virtual timer service and its lifecycle |
| W9XTIMER | TMRCMP98.DLL | W9XTIMER.DLL | Host elapsed time provider |

FAT must work before the protected-mode drivers load. LFN depends on the
resident core for DOS callbacks and handle ownership. The timer has its own
registration and shutdown rules. Keep these boundaries independently testable.
Retain original Windows and NTDOS binaries and instructions. Preserve real
disk isolation and the original guest media.

## T498 execution plan

S1 through S9 are indexed in [supporting material](../etc/README.md). [S10 P1](../etc/evidence/t498-s10-core-exit.md)
found an intermittent Me 0E in both driver configurations. By owner direction,
keep the ten release files during S10 P2, isolate and repair Me first, then
require the DOS exit and diagnostic comparisons before migration. [P2](../etc/evidence/t498-s10-me-cds.md) passed both comparisons on all three targets. Prove structural moves separately from
logic changes. [S10 P3](../etc/evidence/t498-s10-cutover.md) switched all eight images and their consumers together.
See the [source survey](../etc/evidence/t498-s1-admission.md).

| Stage | Deliverable | Exit check |
| --- | --- | --- |
| S1 | Review ownership, complexity hotspots and migration order | All ten inputs mapped, risks and tests assigned |
| S2 | Freeze ten binaries, ABI, control flow and guest behavior | Reproducible before measurements and positive and negative fixtures |
| S3 | W9XCORE.SYS resident and initialization lifetimes | DOS startup, callbacks, JFT and resident bounds |
| S4 | W9XCORE.386 three-driver merge prototype | Real-mode reservation, ordered initialization and diagnostic parity |
| S5 | W9XFAT.SYS and DLL disk operations | Setup before VxDs and installed disk I/O, isolated writes |
| S6 | W9XLFN request contract and mechanical split | Identical assembly, checked C layout and operation coverage |
| S7 | W9XLFN.386 request execution | Both entry paths, classic fallback, balanced cleanup |
| S8 | W9XLFN.DLL namespace and handle ownership | Alias, search, file operations and error parity |
| S9 | W9XTIMER.386 and DLL lifetime | Time continuity and partial failure recovery |
| S10 | Atomic name, producer and consumer migration | Clean and upgrade paths, rollback, no mixed set |
| S11 | Three-system acceptance and final size and complexity audit | Per-system evidence, owner review and retirement inventory |

### S1 and S2 — evidence before edits

S1 identifies candidates for removal. S2 records the exact source and binary
hashes, build options, resident sizes, entry registers, flags, stack balance,
request offsets, chain targets and initialization order. Capture a baseline
on disposable guest copies. Start with test/addon/verify-units.mjs,
test/addon/dos-device-machine-test.c and the integration suites under
lfncmp95, private-drives and tmrcmp98. Map missing checks to new test cases
before replacing their production paths. Include a deliberate bad request
size, a stale handle and an unavailable provider as negative controls.

Measure each touched routine before and after with the same build profile.
Use reachable basic blocks, a single synthetic exit and McCabe E − N + 2
per connected routine. Count short circuits and resolved switch edges.
For assembly inspect the assembled listing, annotate indirect jumps, tail
chains, flag exits and shared labels. Mark unresolved graphs unmeasured.
Do not equate source keyword counts with this metric.

Proposed review targets are at most 10 for new decision routines and 15
for coordinators. Require a lower maximum for each targeted high-complexity
family and report sum of (M − 1), code bytes, resident bytes, stack depth
and duplicated checks across its replacement call graph. Explain any growth
or retained high score with ABI evidence. Prefer a clear finite dispatch
over artificial splits to meet a number. Remove a path only after checking
indirect, diagnostic and assembly callers plus negative tests. Keep one
authoritative check per invariant within each trust boundary. No generic
driver framework, cross-component singleton or forwarding-only wrappers.

### S3 — DOS core

Keep strategy, interrupt return and resident_end in the image root. Keep
init, ios_prepare and option parsing on the discardable side where lifetime
allows. Audit all live pointers before moving a byte. Preserve the existing
startup, XMS, keyboard, disk, RMD and root owners. Keep logo parsing and
validation distinct from rendering and BDA restoration. Share option scanning
only if quoting, defaults and termination agree.

Separate JFT pool allocation and retirement from PSP resize, DOS exit and
multiplex entry. Let jft_resize validate, prepare, publish and retire in that
order, with the old table usable after allocation failure. Keep SFT preparation
and handle ownership in DOS. LFN uses the existing callback rather than a
second allocator. Separate IOS discovery and validation from resident commit.
Test nested opens, inherited handles, instance teardown, invalid IOS input,
A20 and startup chains, logo failure and keyboard return.

### S4 — protected-mode core

Use one image root for descriptor layout and lifecycle selection. Keep
real_init and the PDB reservation in the pre-paging section. Split PDB
page_io, PSP and thread callbacks, and debugging by lifetime. Keep RMM
exec_int and IOS observe as independent handlers with their own predecessor
state. Call the required handlers directly in the observed phase order.
Consolidate repeated descriptor and control boilerplate only after checking
service lookup, diagnostic IDs and carry semantics. Never share saved
predecessors across hooks.

Compare original and candidate event traces, including intermediate DOS
structures, duplicate initialization, failed registration at each step and
DOS box teardown. Release only acquired resources in reverse dependency
order where supported. If reservation, ordering or any ID cannot coexist,
stop the merge before cutover and retain the three production VxDs.

### S5 — FAT

Keep INT 13h geometry and INT 25h/26h absolute packet decoding distinct.
Keep INT 21h and 2Fh chaining local to SYS. Use one existing VDD call path.
In the DLL separate volume discovery and lifetime, directory scan and chain
allocation, sector encoding and writes. Reduce FatDispatch to mapping,
volume selection, protocol decode and one bounded transfer loop. Decode
partition offsets exactly once. Keep metadata and data write policies
explicit. Do not reuse LFN alias rules for FAT directory entries without
byte-level equivalence. Test first and last sectors, invalid CHS, extended
packets, segment wrap, short transfers, refresh failure and drive isolation.

### S6 to S8 — LFN

- S6 freezes request.h against assembly offsets and every operation number.
  Keep one component-local ABI definition or verify both representations
  mechanically. Split the assembly in existing emission order with local
  labels and data placement intact. Separate the DLL into private compilation
  units only where ownership changes. Keep the VDD exports and bindings
  together. Verify masks, register outputs and layouts before logic edits.
- S7 keeps direct21 and exec_pm as environment-specific entry adapters.
  Reuse select_lfn and the existing operation tables. Separate classic
  detection, CWD resolution and DOS forwarding from request acquisition,
  guest-page mapping, encoding, invocation and result formatting. Give one
  owner the release and error path after acquisition. Preserve recursion,
  flags and untouched chaining. Keep JFT callbacks outside conversion code.
  Exercise 7160h, 716Ch, 714Eh/714Fh/71A1h, legacy 4Eh/4Fh, invalid pages,
  DBCS, Unicode, cross-page writes and nested DOS exits through real callers.
- S8 keeps LfnDispatch responsible for guest copy-in, operation selection and
  copy-out. Replace the namespace_request catch-all with explicit operations
  and a defined invalid-operation result. Separate parent-relative create
  and rename from attribute, remove, name and volume queries. Split open
  validation from native open and ownership transfer. Keep one directory
  handle owner per operation. Share parent resolution where access rights
  agree. Keep alias generation, classic conversion and search lifetime
  distinct. Verify missing and existing short names, wildcard continuation,
  failed first-result conversion, close twice, rename collision and teardown.
  Include Win16 Setup INF lookup via both long and short directory names.

### S9 — timer

Keep the small QPC provider intact unless duplication is demonstrated.
Keep clock_hook and the selector bridge adjacent. Use one acquired-state
unwind path for failed initialization and shutdown where safe. Unhook before
unregistering, retain live resources on unlink failure. Test equal samples,
1193180 Hz scaling, provider failure, repeated shutdown and worker isolation.
Do not fold timer state into the core initialization sequence.

### S10 and S11 — delivery

S10 applies the migration checklist below. Audit tools/build/addon,
tools/build-addon.cmd, tools/build/fixtures, tools/win95-setup, verification
scripts, test machine lists and provenance. Preserve non-owned files even
when a basename collides. Exercise stale PATCH directories, interrupted
replacement and uninstall. Check both VDD registration and actual load.
S11 repeats the S2 matrix on each named OS, reports differences and unresolved
rows, checks remaining legacy references and compares complexity by family.
Follow addon-only publication rules. No writes to shared installations during
independent worktree validation.

At clean checkpoints before the core prototype, cutover and final review,
and when main changes shared inputs, compare main with the recorded base.
Rebase this branch onto main when behind. Preserve main's T497 records and
the local T498 packet separately. Recheck governance, changed hashes and
affected tests after each rebase. Stop on conflicting ownership or an
ambiguous release set. Integration into main requires separate coordination.

## Migration

1. Freeze the existing release identities and capture installation, startup,
   diagnostic and shutdown results. Inventory every consumer of file names,
   DOS device names, VxD descriptors, service IDs, callback versions and DLL
   registration strings. Check the new basenames against DOS device names.
   A file rename alone does not require a new internal identifier.
2. Organize `src/addon/win9x-drv/` by `w9xcore/{sys,386}`, `w9xfat/{sys,dll}`,
   `w9xlfn/{386,dll}` and `w9xtimer/{386,dll}`. Provide a README and a thin
   build.cmd per component using the shared producer. Keep independent source
   modules for each core responsibility. Separate LFN dispatch, classic path
   handling, memory access, encoding, searches and JFT handling. Check shared
   request sizes, offsets and operation numbers across C and assembly. Compare
   assembly-only rearrangements byte for byte before changing names or behavior.
3. Prove the core merge in isolation. Preserve PDB's pre-paging real-mode
   reservation, the critical initialization sequence, predecessor chains and
   the timing of IOS table publication. Exercise partial initialization and
   failure handling. Verify the existing diagnostic callers for IDs 7FE1h,
   7FE2h and 7FE3h or migrate them explicitly with equivalent observations.
   Equal DDB initialization order values alone do not establish equivalence.
   If any obligation fails, keep the separate release drivers and record the
   blocker for owner review before changing the eight-file target.
4. Update CMake inputs, provenance, build wrappers, release and retirement
   lists, addon manifest, fixtures, documentation and all Setup, launch and
   uninstall paths together. Cover generated CONFIG.NT and SYSTEM.INI, VDD
   lookup and existing PATCH directories. Preserve unrelated entries and
   user files. Test repeat application, replacement of the old set, rollback
   and uninstall. Prevent mixed versions and double loading.

## Acceptance

- Compare clean and cached builds. Verify the eight files and all source
  identities in `assets/release/addon-manifest.json`. Keep addon publication
  under `assets/release/` and out of host system32 packages.
- Exercise DOS-only Setup disk access, installed cold boot and shutdown,
  RMM and IOS initialization, CurrentPDB and DOS box exit, JFT cleanup,
  Win16 classic and 71xx paths, Win32 Unicode file operations and timer
  behavior. Check missing or mismatched pairs and interrupted deployment.
- Record a separate result for each target Windows version.
  Use disposable copies and compare with the frozen baseline. Distinguish
  untested profiles and pre-existing failures from successful runs. Follow
  the [execution rules](../rules/EXECUTION.md) for regression, cleanup and
  publication. A directory rename alone cannot satisfy this proposal.
