# M0 T406 S1 physical mapping research and restoration design

## Request, scope and method

Owner admitted queue head on 2026-09-12: thoroughly research/design original
physical mapping, quantify unnecessary diff, identify still-needed diff,
overlay and autonomous mechanisms, ideally zero autonomous implementation.
One agent executed then reviewed. Repair awaits owner approval. Baseline
f2646d80b; T405's runtime/WIP limitations remain. This is U02, not a new CPU,
broker or U03 cache-selection implementation.

Read current/original functions, callers, headers, original build descriptions,
current graph and retained object symbols. Compare using git diff --no-index
--numstat and --unified=0 against O:/repos.external/OpenNT/base/mvdm.
Search named services across OpenNT and OpenNT-4.5 C/header/assembly/includes,
then other text/build inputs. Enumerate SoftPC .obj/.lib with rg --files -uuu.
External inputs stayed read-only; no source import/build/runtime repair.
An exact-name web search supplied no additional result and is not evidence
of global source absence. All conclusions below rely on local primary inputs.

## Reproducible input identity

Paths below are relative to src unless prefixed otherwise; SHA-256:

| Input | SHA-256 |
| --- | --- |
| adapter-mvdm-host-out/softpc/mvdm_softpc_physical_mapping.c | 48A898098DAE4BD8E14D28DDC0044B064D4EFDD608C153035D9A4635987B2AD0 |
| adapter-mvdm-host-out/softpc/include/mvdm_softpc_physical_mapping.h | 6BCFC1DE638A3E0C771AEDCC7524B263FC076AA4390EFAF8C6C4F4DA5F75F785 |
| mvdm-host/softpc.new/host/src/nt_mem.c | A21CE730F39BC55AC09E6E5FAD540EA0FF9C98D9977F1ADF88FFAD68851DF78D |
| mvdm-host/softpc.new/host/src/nt_emm.c | 58BACF6663B513AC96F6A2A260E8499212005BE0D95DBC1CFA41D8910DFF89F6 |
| mvdm-host/softpc.new/base/ccpu386/ccpusas4.c | C9CAFF416D80CF8088D5239C9698BA858FBBD0FA8B7D9EBBE02A87467C60C541 |
| mvdm-host/wow32/wdib.c | D0BD4F9CB7BBA0DC5E977A8C096337DF0830E3804EF6AEB8759CF979176DD910 |
| OpenNT original softpc.new/host/src/nt_mem.c | 55832EE249E18683E6D80C582AC8DFF47318A5D467D1B1017777FC961BDCCF5E |
| OpenNT original softpc.new/host/src/nt_emm.c | D51310AF362E60023FEB59C89AFB21FF6FAE8E1BB74AE8614231F4EC3A001729 |
| OpenNT original softpc.new/base/ccpu386/ccpusas4.c | 2802840EF84106AE0F99C6F17AF370DA66C9381A1355570F5998039FBB33534E |

## Original owner and four-rung findings

1. Original nt_mem.c:VdmAddVirtualMemory already owns DWORD alignment, 4 KiB
   rounding, Intel-address reservation, overwrite notification, remap flag
   and returned offset. VdmRemoveVirtualMemory restores normal backing through
   VdmSetPhysRecStructs(HostAddress, IntelAddress, Size), clears the flag and
   frees the reservation. This is available original logic, not missing code.
2. Original emm_mngr.c owns EMS handles, page selection and lifecycle; nt_emm.c
   owns the CPU40 EMS storage and host_map_page/host_unmap_page wrappers. These
   call VdmMapDosMemory/VdmUnmapDosMemory in four 4-KiB pages per EMS window.
   Its comment about copying is not proof of its actual remap implementation.
3. Definitions of those two services and VdmSetPhysRecStructs were not found
   in the searched original source/build inputs. Original host/src/sources
   selects nt_mem.c/nt_emm.c; obj.vdm/sources chooses a4Pd/Pg libraries or
   ccpu486.lib. Both inspected SoftPC trees contain zero .obj/.lib files even
   with ignored files included. This is a bounded missing-body/build-carrier
   finding, not proof that no historical distribution has the bodies or that
   the functions belong to the NT kernel.
4. Original CCPU c_GetPhyAdd only computes Start_of_M_area + address (or
   BACK_M reverse addressing); it has no external-page translation lookup.
   Original MIPS prot_c.h PhysicalPageREC has a translation member, while
   base/cvidc/prot_c.h's same-named structure does not. Copying the name or a
   generated GDP offset cannot compose the original remap algorithm in CCPU.
5. Original x86_emm.c provides a different full EMS host implementation,
   under MONITOR: section views, MEM_DOS_LIM, fixed-address mappings and monitor
   backfill ownership. It is useful source evidence, not a drop-in CPU40
   provider. Importing this whole branch revives a prohibited monitor profile;
   replacing it with public API names alone does not prove matching ownership.
6. NTVDMx64-derived fmstubs.c contains an empty VdmSetPhysRecStructs placeholder.
   Current formal selection takes only activity/vector subsets, excluding that
   body. Selecting the placeholder is neither original recovery nor a fix.

Therefore rung 1 is usable for upper allocation/EMS/WOW policy, but not yet
established for the three lower mapping services. Rung 2 is the recommended
finite binding below original callers. A mirror-private hook may be needed
at c_GetPhyAdd (rung 3) because unchanged CCPU has no remap boundary. Its body
must not become a new EMS policy. Rung 4 cannot be described as avoided until
an original lower body is actually recovered; renaming local code or moving
it into opennt-host is not original-source recovery.

## Current full-path findings

### DIB contract break is real at the interface, runtime cause remains unproved

wdib.c is text-equal to the OpenNT file. Its two non-i386 paths directly pass
pvBits to VdmAddVirtualMemory, followed by original selector/callback handling.
The retained r015-wow32-provider graph compiles wdib.c without /Di386; dumpbin
/symbols on its obj/wdib.obj shows undefined references to VdmAddVirtualMemory,
VdmRemoveVirtualMemory and VdmAddDescriptorMapping. Thus this is not merely a
branch assumed dormant because the host executable is x86. Retained object
selection is not evidence that a live WRITE run reached a DIB call.

Current prepare requires a prior publish record, but the only explicit caller
found in src/tests/tools is ccpu_bounded_execution_fixture.c. The fixture
publishes external_page before calling the original entry, hiding that gap.
The current record identifier already equals the x86 native pointer; surrogate
language in DIV-035 is stale. Restore the direct original caller contract;
do not teach WOW a new publication protocol.

Current set has a void result and can silently decline registration, while
the upper original entry returns success. Removal uses zero rather than the
original normal-backing address. Resolve matches only actual supplied bytes;
padding/unpublished/retired lookup misses fall back to ordinary RAM without
distinguishing a missing remap from a genuinely ordinary page. Exact-span
unmap returns NOT_FOUND for repeats; alias remapping is first-match, single-hop
with no source RAM/backing extent validation. These are observable policies
requiring source/consumer proof, not automatically bugs in every workload.

### CPU, bulk and direct-pointer consumers

c_mem.h physical operations call phy_r/phy_w; phyR and writes reach c_GetPhyAdd
after original A20/type/range checks. c_sas_PRS/PWS loop over bytes; linear
loads/stores and forward moves similarly retain original scalar SAS calls,
including page splits for words/dwords. Keep these original loops unchanged.

However nt_emm.c EM_loads/stores/moves use memcpy/CopyMemory/MoveMemory on a
single get_byte_addr result. host_copy and host_exchg conventional-memory
ranges can therefore cross guest mapping boundaries while assuming contiguous
host storage. A lookup at only the first byte is insufficient for such a span.
The upper algorithms are original; the missing binding must either provide
truly contiguous alias views or preserve copying/move ordering through bounded
SAS access. Do not replace memmove with an unchecked forward-copy loop.

EMM backing is allocated by original VdmAllocateVirtualMemory and freed by
VdmFreeVirtualMemory; GDI/view owners retain DIB allocation/free responsibility.
The mapping mechanism borrows backing, never frees the DIB. The existing
session-tagged lists have no internal synchronization; source-thread/teardown
requirements must be established before assuming concurrent access is safe.
U07-M shared lease redesign remains DPMI/XMS-owned; reached U02 backing
publication/retirement must still be proved locally.

## Measured footprint and reduction candidates

Counts are physical added/deleted text lines, including comments/blank lines,
not executable statements or a net executable-size estimate. Reproducible
comparison uses OpenNT/base/mvdm as root and git diff --no-index --numstat.

| Mirror path | Added | Deleted |
| --- | ---: | ---: |
| softpc.new/host/src/nt_mem.c | 70 | 21 |
| softpc.new/host/src/nt_emm.c | 12 | 6 |
| softpc.new/base/ccpu386/ccpusas4.c | 42 | 1 |
| softpc.new/base/dos/emm_mngr.c | 32 | 24 |
| softpc.new/base/inc/emm.h | 6 | 3 |
| softpc.new/host/inc/host_emm.h | 6 | 1 |
| wow32/wdib.c | 0 | 0 |
| Total selected mirror comparison | 168 | 56 |

Separately: physical_mapping.c is 326 lines and its header 31 (357 total).
No dedicated U02 implementation body is in mvdm-host-overlay; the mapping
body is autonomous adapter code. Shared diagnostics and patch files cannot
be counted wholesale as U02 deletion candidates.

| Candidate restoration group | Current added/deleted footprint removable if verified | Conditions |
| --- | --- | --- |
| nt_mem DIV-034 pointer-width macros and arithmetic | 36 / 14 = 50 | Restore as one x86 allocation-header cohort; verify types/build and allocation/free/reallocate. |
| EMM DIV-061 pointer carrier changes across four files | 46 / 32 = 78 | Restore matching declarations/callers together; retain stdlib declaration and separate LIM selection. |
| nt_mem DIV-035 publication/alignment/removal protocol | 25 / 6 = 31 | Lower binding must accept raw pointer, handle capacity/failure and restore normal backing first. |
| Total design candidates | 107 / 52 = 159 | About 71% of the 224-line comparison footprint, before any required new binding hook. Not a tested net reduction. |

The first two groups total 128 diff lines of x86 rollback candidates. The last
31 are conditional on remap recovery. Residual comparison would be 61 added /
4 deleted (65 total) before new edits, not zero. Preserved portions include
declarations, mapping hook, observations, printf correction and LIM profile
selection. Diagnostic removal belongs to its owner; do not silently count it
as functional restoration here.

publish (lines 99-150), prepare (152-170), cancel (310-318) contain 80 lines;
their declarations add five. Those 85 lines are gross protocol-retirement
candidates, not guaranteed net savings: resource validation and safe setup must
still exist below the original interface. The other 246 implementation lines
also need redesign/review, not blanket retention or deletion. No honest final
line count for the replacement binding exists before implementation.

## Proposed design and S2 acceptance

1. Restore original upper nt_mem and EMS policy/types after paired compilation.
   Keep wdib.c unchanged. Preserve original VdmSetPhysRecStructs signature and
   its removal-as-normal-backing semantics, not a zero-token special protocol.
2. Prefer one finite page-binding authority in the SoftPC boundary. Initialize
   required metadata before the void remap call can fail; use original known
   physical extent, not a generic token manager. Allocation failure must return
   before publication/reservation success, or have an explicit rollback. The
   exact capacity/preallocation scheme needs implementation proof, not an
   invented source attribution. Remap metadata does not own guest allocations.
3. Keep original EMS map/unmap calls and translate page windows to the selected
   backing. Prove two windows share bytes, switching preserves data, and normal
   backing is restored on removal. Only consumer-proven overlap/unmap behavior
   is implemented; arbitrary chains/partial mappings are not new features.
4. Bind CCPU physical resolution through the smallest registered hook without
   opcode/segment semantics changes. Audit all direct-span users. Prefer original
   SAS loops for bounded transfer where contract-equivalent; overlap-safe moves
   and EMS callbacks require original ordering evidence before any substitution.
5. Freeze same source/media baseline; test raw-pointer DIB entry without manual
   publication, unaligned input, rounding, failure before publication, normal
   restoration, alias retirement and no use-after-free. Test CPU/SAS scalar,
   word/dword boundary, linear/physical bulk and direct EMS copy/exchange across
   noncontiguous windows; include A20/type checks and common ordinary RAM.
6. Formal x86 link plus COMMAND/EDIT and EMS workload regression; reached DIB
   guest/host bidirectional visibility and cleanup need real consumer evidence.
   A stalled WOW workload stays a named acceptance limitation. Report actual
   removed autonomous/new binding/imported original lines separately.

Zero autonomous upper policy is a justified target. Zero non-original lower
mapping code is not currently demonstrated: exact lower bodies and a matching
CCPU remap model are absent from searched inputs. Necessary capabilities are
not proof that the current linked-list implementation is necessary. Original
sources may specify caller behavior without providing executable lower bodies.

## Owner questions: provenance, necessity and wider width-pattern sweep

The owner requested same-pattern x64 cleanup within T406 and research first
on whether the mapping capability is actually needed. This expands the T's
width-only cleanup scope, not authority to implement unreviewed replacements.

Historical evidence, read directly with git show:

- ef28fa339:docs/etc/evidence/m0-t310-s7-physical-page-source-recovery-audit-001.md
  explicitly required a surrogate on both x86 and x64 before passing the
  original fixed-width HostAddress. It already knew CCPU PhysicalPageREC
  did not provide the presumed translation layout. Its test manually
  published a nonaligned range and tested direct physical access/removal;
  it expressly did not establish WOW DIB operation.
- c9705a57c:docs/etc/evidence/m0-t310-s8-p4-ems-page-alias-contract-closure-001.md
  added numeric EMS aliases. Its stated verification compiled the three
  affected units on x86/x64; this is not a real EMS application workload.
  Its categorical claim that the missing functions were kernel-VDM services
  is not established by an original defining body and must not be repeated
  as proved provenance.
- 2a68762cc removed mapping_manager calls and changed identifier to the x86
  pointer, but retained publish/prepare/set/cancel and the upper protocol.
  The T403 inventory explicitly retained the physical-page adapter and
  described further width-candidate review. It does not prove all x64-derived
  expressions or the original raw-pointer caller contract were restored.

Original upper functions were not omitted wholesale: ef28fa339 edits the
existing nt_mem body rather than introducing its allocator; current wdib is
text-equal; EMS and CCPU loops retain original algorithms. Distinguish that
reuse from added width substitutions and the autonomous lower mapping body.

Original obj.vdm/cdefine.inc selects MONITOR for 386, whereas the RISC branch
selects CPU_40_STYLE and optionally CCPU. nt_emm.c excludes MONITOR;
x86_emm.c requires it. Our x86 executable selects the emulated CPU40 branch,
not original native-x86 monitor behavior. That explains a platform-integration
difference but cannot identify missing lower bodies as kernel code. The
NTVDMx64 TODO stub proves only that that file lacks an implementation: no
tested feature/profile coverage was established for it. A stub is harmless
only when the call is absent, its effect is already provided elsewhere, or
the relevant feature is explicitly unsupported. None follows from its name.

Capability meanings and present mechanisms:

| Capability | Purpose and current mechanism | What COMMAND/EDIT success proves |
| --- | --- | --- |
| EMS alias | A small conventional-memory window exposes a selected expanded-memory page; multiple windows may share it. Current destination/source numeric list is queried in c_GetPhyAdd. | Not proof of map/switch/share/unmap. Allocation or EMS presence alone is not a window workload. |
| External DIB | Guest and host GDI access the same pixel storage. Current published-pointer record maps a reserved guest address to host bytes. | DOS text EDIT is not a WOW DIB consumer; no coverage of this contract was established. |
| Restore backing | Removing a mapping returns the address to ordinary storage and retires borrowed bytes before their owner frees them. Current code removes exact-span records and falls back to RAM. | No proof without an add/use/remove/reuse workload. |
| Cross-boundary access | One operation may span windows backed by different physical ranges. Scalar SAS re-resolves bytes; original EMS direct memcpy resolves only the first address. | Ordinary text editing cannot establish correctness for discontinuous mapped spans. |

Do not infer either unused or correct from successful COMMAND/EDIT: the
existing reviewed acceptance lacks mapping-specific runtime evidence. A real
usage study should distinguish definition, link selection, initialization,
actual map calls, guest accesses, remapping and teardown for each frozen
workload. Then test a deliberate EMS consumer and an original WOW DIB caller;
no user-driven manual retest or stub replacement was performed in this turn.

Width screening used the existing paired-diff.csv original/current mapping,
recomputed zero-context diffs and filtered added lines for x64/64-bit,
uintptr_t/intptr_t, ULONG_PTR/UINT_PTR/LONG_PTR/INT_PTR, IHPE/IHP, size_t,
ptrdiff_t and %p. It found 69 files and 215 matching added lines. These are
screening hits, not 69 bugs or 215 deletable lines; ordinary declarations,
guest-layout safety, native pointer use and diagnostics also match. The
paired-input sweep covers mirror pairs, not unpaired adapters/overlays, which
remain a separate required pass. Width-only hunk classification and paired
x86 tests remain unfinished, so the earlier 159-line mapping-cohort estimate
must not be silently expanded by this count.

Additional families include DPMI IntelBase/FlatAddress widening (DIV-140),
DEM pointer traversal/sentinels (DIV-003), COM/LPT ioctl carriers (DIV-068),
TLS masks (DIV-065), SoftPC IHPE (DIV-025), C-VID pointer types (DIV-051),
COMMAND string lengths and packed guest declarations. T406 owns width-only
restoration across these families; substantive DPMI/Console/Base behavior
retains its already assigned candidate. Classify each as width-only revert,
necessary x86 ABI/guest-layout binding, mixed behavior needing original-owner
review, or inactive/diagnostic footprint before any blanket cleanup.

## Reviewer conclusion and limits

S1 establishes a bounded restoration design and measured gross candidates,
not a proven drop-in repair or final net reduction. No new build, execution or
source edit was performed. Retained object evidence proves a DIB link edge,
not the WRITE failure's cause. Report this distinction to the owner and stop
before S2; approval is required for implementation. Run governance/link/diff
checks and preserve this evidence through commit/push.

Delivery review: documentation governance with relative links/anchors and
git diff --check passed. Arithmetic recheck gives width +82/-46, conditional
protocol +25/-6, total +107/-52. No src/tools/tests change is present. The
reported amounts remain prospective gross footprint, not implemented savings.

## P3 owner-authorized behavior-preserving observation

Request: distinguish NTVDMx64 empty stubs from locally implemented missing
functions, establish call evidence, and add logging or dialogs while retaining
current behavior so the owner can verify actual use. This is an S1 research
instrument, not S2 mapping restoration. Earlier no-source-change statements
describe P1/P2 only. Implementation and review were sequential, one agent.

All three selected definitions are in
src/adapter-mvdm-host-out/softpc/mvdm_softpc_physical_mapping.c:

| Function | Selected body and static caller | Evidence limit |
| --- | --- | --- |
| VdmMapDosMemory | Local numeric EMS alias insertion/replacement; nt_emm.c host_map_page. | Not an original recovered defining body or an empty stub. |
| VdmUnmapDosMemory | Local exact-span alias removal; nt_emm.c host_unmap_page. | Same provenance limitation; removal is implemented. |
| VdmSetPhysRecStructs | Forwards to local set/retire mapping code; nt_mem.c VdmAddVirtualMemory/VdmRemoveVirtualMemory. | Original raw-pointer callers may fail prepare before reaching it. |

The imported fmstubs.c empty VdmSetPhysRecStructs remains in an unselected
preprocessor branch. The fresh final EXE map resolves all three names to
softpc-bindings:mvdm_softpc_physical_mapping.obj. The separately linked empty
ActivityCheckAfterTimeSlice is real but outside these three mapping functions;
this record must not be read as a claim that the whole product has no stubs.

Observation is contained in the existing adapter, with no mirror, overlay,
header, ABI, mapping-state algorithm or build-selection change. Existing
optional report helpers were reviewed, but they require external environment
configuration and do not preserve both error channels. This bounded local
observer meets the owner's unchanged CLI requirement without a new diagnostic
component or copied functional algorithm. It is temporary autonomous diagnostic
footprint (+68/-1 physical lines), counted separately from restoration savings.
Retire it after the consumer-coverage decision; this is not recovered OpenNT.

The observer writes O:\ntvdm64\logs\physical-mapping-PID-CREATIONTIME.log,
without arguments or environment changes. Seventeen independent first-site
flags bound a process to at most 17 records of less than 256 bytes. Each write
opens/closes its handle; subsequent hits do not perform file I/O. Process
creation time distinguishes reused PIDs. No guest payload is read or logged.
LastError and errno are preserved, including file failures. Logging is not
timing-neutral: the few first hits perform host I/O, but no popup, worker,
guest-state mutation or returned mapping result is introduced.

| Event | Interpretation and a/b/c fields |
| --- | --- |
| translate.observer-active | Observation path ran; a is the first physical address, not proof of an alias. |
| VdmMapDosMemory.call | Called, a/b are destination/source page numbers and c is page count; not success. |
| map.created / map.replaced | Alias installed/replaced; a/b/c are destination/source/length in bytes. |
| VdmUnmapDosMemory.call | Called, a/b are destination page/count. |
| unmap.removed / unmap.not-found | Exact-span removal outcome; a/b are destination/length in bytes. |
| publish.call / prepare.call | Local protocol entered; a/b are host identifier/length. |
| prepare.rejected / prepare.ready | Rejected by initial validation or prepared; ready b/c are rounded length/alignment. Overflow failure has no separate marker. |
| VdmSetPhysRecStructs.call | Called, a/b/c are host identifier/guest address/length. |
| set.activated / set.removed / set.no-match | Existing mapping branch taken. Invalid owner returns before these outcome markers. |
| translate.alias-hit | Address resolution used an EMS alias; a/b are input/output addresses. |
| resolve.external-hit | Resolution returned external bytes; a/b are input/registered guest base. |

First records are not counters or a complete ordered transaction trace. A call
marker does not prove success; a hit does not prove every mapping semantic.
Absent records are inconclusive if logging failed. Only interpret the process
and workload actually observed; do not generalize an early exit to EDIT/WOW.

Verification inputs and commands:

- Fresh run root build/M0-T406/S1/r001-mapping-observation, no previous
  objects reused. Generate with tools/build/New-T310OriginalSoftpcNinja.ps1
  -Architecture x86 -BuildRoot (that root) -NodeExecutable
  O:/.nvm/versions/node/v22.22.1/bin/node.exe; run generated
  run-ninja-parallel.cmd original-softpc-process.exe. All 437 steps and final
  link passed. build.log and final map retained there. Sandbox Ninja stalled;
  only its verified PID 13268 was stopped, and the same graph ran successfully
  outside the restricted environment. No mapping/source fix was made for this.
- Compile test/adapter-mvdm-host-out/physical_mapping_observation_test.c with
  MSVC x86 /TC /MT /W4 /WX, actual mapping.c, session.c and
  guest_memory_lease.c, includes src and softpc/include, kernel32.lib.
  Outputs remain in the run root. Repeat using mapping.c from dbb9c7ed0 as
  baseline-mapping.c. Both tests pass unchanged assertions: invalid owner,
  prepare rejection, alias create/replace/translate/unmap/repeat-unmap,
  external pointer identity/write/removal, LastError/errno preservation.
  This is an adapter-only test, not machine/guest execution acceptance.
- Observation test --deny-log holds its own expected log exclusively; all
  assertions pass and its locked log stays zero bytes. Normal test performs
  10,000 repeated resolves; first run PID 25820 produces 17 lines/2294 bytes.
- StageProductExecutable.mjs --architecture x86 --input (run EXE) publishes
  build/output/ntvdm32.exe and O:\ntvdm64\ntvdm32.exe, 3,235,328 bytes,
  SHA-256 e952e78f1202ed1f95427bd7d6178b722d8b64bf839edf14c5717d489e612e6d.
  Previous EXE retained as previous-ntvdm32.exe inside the run root.
- Deployed product command.com /c exit, working directory O:\ntvdm64\,
  hidden console with 15-second watchdog: PID 47164 exits 0 without timeout.
  Its mapping log contains only translate.observer-active at 000c0000.
  No three-function call or mapped-hit marker was observed in that bounded
  workload. It is not EDIT, EMS or WOW/DIB consumer acceptance. stdout/stderr
  remain in O:\ntvdm64\logs\t406-mapping-command-stdout.log and the matching
  stderr.log. Owner can continue ordinary ntvdm32.exe binary invocations.

Review: only observation and its adapter test change product/test source;
original conditions, return values and mapping mutations are retained. No
autonomous mapping implementation was removed or declared source-equivalent.
Broader width-pattern audit and mapping consumer coverage remain open in S1.

## P4 ordinary program integration mapping coverage

Owner request: “我要的是咱们跑集成测试 比如mem.exe command.com edit.com
还有write.exe 看看是否有过命中”. Tests now run the deployed product and guest
programs, not the adapter fixture. No product source, EXE or guest media changed.
Execution/document governance keeps this within the active S1 observation brief.

The test-only test/integration/observation/mapping_workload_observer.c was compiled with
MSVC x86 /TC /MT /W4 /WX and kernel32.lib/user32.lib into
build/M0-T406/S1/r002-workload-observation/mapping-workload-observer.exe.
It creates a dedicated real Console, preserves ordinary product arguments and
environment, captures public Console text and child-owned window captions,
and bounds each product to approximately 20 seconds. It injects paired Esc
for EDIT's welcome dialog and paired exit/Enter for COMMAND. A private Job
owns the suspended-created child before it starts, records new-process events,
and cleans only that test's processes. No debugger, guest inspection, BOP
selector, product option, broad diagnostic environment or semantic provider is
involved. Host launch uses Start-Process -WindowStyle Hidden; each observer has
an outer 35-second watchdog. The observer's zero exit is not product acceptance.

Initial host Console was 39 columns; the first MEM run is retained separately.
Early harness sizing attempts returned ERROR_INVALID_PARAMETER (87) before
product launch and are not counted as integration runs. The final harness
successfully expands the backing buffer to 80 columns, records the remaining
window-rectangle failure without changing the product, and retains actual
dimensions in each snapshot. EDIT itself selects an 80x25 screen. OEM border
glyphs in the byte-text report are not a rendering-fidelity judgment.

Frozen input SHA-256:

| Input under O:\ntvdm64\ | SHA-256 |
| --- | --- |
| ntvdm32.exe | e952e78f1202ed1f95427bd7d6178b722d8b64bf839edf14c5717d489e612e6d |
| MEM.EXE | c4582b1e0738f3aaf89e17de0f940caa7e4b3d77a21fccd6ff91b7e075bdf6eb |
| COMMAND.COM | 908a77ac617c2d741f0aa1b73f73973dcf29adc91f092e5bcb02173c8c732c43 |
| EDIT.COM | e0a0b24fee4037cb050670661c30ad7ecc0ea9483938152fca3d807c443e8a46 |
| system32/WRITE.EXE | 08ee1659788880fb593815ff9609bfe76743c1182d05e6702764bf3dff68b30b |

Final repeated suite, working directory O:\ntvdm64\, command prefix
O:\ntvdm64\ntvdm32.exe (one binary argument, no extra product options):

| Binary argument | Product PID | Reached behavior | Mapping call/hit evidence |
| --- | --- | --- | --- |
| mem.exe | 12020 | Prints conventional/extended/XMS totals; exits 0. | Observer-active only. |
| command.com | 33516 | Shows DOS banner and package-directory prompt; consumes injected exit and returns 0. | Observer-active only. |
| edit.com | 48312 | Shows original welcome and editor; paired Esc dismisses welcome, editor remains responsive to that input. Observation ends at timeout and Job cleanup; not a normal guest exit. | Observer-active only. |
| system32\\write.exe | 8444 | Blank Console, early exit 255; no visible WRITE window observed. | Observer-active only; no claim WRITE initialization completed. |

Each final Job reported only its root PID: no additional child process was
observed through Job new-process notifications. For each listed PID the
corresponding physical-mapping log has exactly one record:
translate.observer-active, a=000c0000. Neither any of the three public mapping
call markers nor publish/prepare/activation/removal/alias-hit/external-hit was
observed. This agrees with the preceding full suite (17128/12696/19000/50460).
The consumer calls remain statically linked; no trace absence authorizes their
removal or replacement with success stubs. In particular, early WRITE exit
provides no DIB-use coverage, and opening EDIT does not exercise every EMS mode.

Raw final reports are O:\ntvdm64\logs\t406-r002-mem-job.txt,
t406-r002-command-job.txt, t406-r002-edit-job.txt and t406-r002-write-job.txt
in the same directory. Exact mapping files there are:

- physical-mapping-12020-01dd43211eee8b0d.log
- physical-mapping-33516-01dd43211f48e913.log
- physical-mapping-48312-01dd4321231a1295.log
- physical-mapping-8444-01dd43212f47cb04.log

Additional finding: MEM prints 4294939856 as largest executable program size,
despite 655360 conventional bytes. This is an observed anomalous report, not
proof of a mapping fault or a successful memory semantic test. Its original
DOS allocation/query and memory-provider cause is unassigned research debt;
do not fix it as part of logging. WRITE's exit 255 is likewise an execution
limit here, not a newly established cause. Full WRITE remains existing debt.

## P5: upstream gates and a real guest EMS workload

Owner approved upstream observation and isolated EMS configuration on
2026-09-12. No mapping, guest CPU, return-value or product launch policy was
changed. DIV-266 adds bounded scalar observations at original config, EMS and
WOW startup sites; adapter/app observations identify DPMI ingress and exit.
The logger preserves LastError/errno and logs each upstream slot once (96
slots maximum), in addition to the prior bounded mapping sites. These are
first-hit markers, not counts; early EMS initialization errors and invalid
EMS function numbers are not covered by the normal-return marker.

Build root: build/M0-T406/S1/r003-upstream-observation. Node 22.22.1 and the
formal x86 Ninja generator/runner completed a fresh 437-step build, then a
15-step dependency-based incremental build adding the WOW failure sites.
Compiler logs are build.log and build-loader.log in that root. The deployed
final EXE is 3,236,864 bytes, SHA-256
3a63c66334739eda455aa464df64a7305391b129c94992121501cf018d7371e5.
Focused mapping tests passed normal and denied-log cases; the observer
compiled with x86 /MT /W4 /WX. NASM built the 432-byte EMS guest probe.

| Run / PID | Observation | Interpretation |
| --- | --- | --- |
| MEM / 54408 | EMS config size 0, init pages 0, exit 0. | Default profile does not expose EMS mapping coverage. |
| COMMAND / 52164 | Same zero EMS gates; prompt and injected exit, result 0. | Successful shell is not an EMS mapping test. |
| EDIT / 28000 | Same zero EMS gates; welcome/editor, bounded Job timeout. | No new full interaction acceptance. |
| WRITE / 55208 | DPMI 53:0f, WOW ingress, exit 255. | Supersedes any inference that blank Console means no WOW ingress. |
| WRITE / 28416, final build | wow.W32Init.false followed by exit 255. | WOW32 loaded and required entry lookups succeeded; initialization returned FALSE. Exact internal failing branch remains unproved. No DIB coverage. |
| EMS probe / 41440, final build | Config 2048 KiB, init 128 pages; map/unmap/alias-hit; guest PASS, exit 0. | Actual guest EMS path reaches and uses implemented mapping providers. |

Runtime reports are t406-r003-mem.txt, t406-r003-command.txt,
t406-r003-edit.txt, t406-r003-write.txt, t406-r003-write-loader.txt and
t406-r003-ems-enabled-v2.txt under O:\ntvdm64\logs\. Mapping logs use the
same PIDs; the positive EMS log is
physical-mapping-41440-01dd432508ff0e33.log in that directory.
The first four runs preceded the final WOW loader observation hooks.

The isolated package generator copies existing installed media, changes only
the copied PIF EMS capacity to 2048 KiB and startup-file paths to temporary
Q:, and retains root default config/autoexec as well. Its manifest records
source and copied hashes. No installed PIF/config or default EMS setting was
modified. Q: mapped only the build-owned ems-package-v2 directory during the
test and was removed in finally; subst afterward reported no mappings.
The first package omitted root startup defaults and stopped at the original
bad-system-file dialog (PID 28092), despite EMS config 2048/initialized 1.
Adding the missing copied defaults let the test proceed; the precise PIF
override-ignore branch was not separately instrumented. This was a test
package completeness correction, not a product fix.

The COM probe uses the original INT 67h services 40h/41h/43h/44h/45h. It
allocates two pages, writes distinct data while switching logical pages,
restores page 0 and checks preserved data, maps it into a second physical
frame, writes through one alias and verifies the other, then unmaps both
frames and frees the handle. PASS proves this bounded guest scenario, not
all EMS services, backing restoration after unmap, cross-page accesses,
allocation failure cleanup, or external DIB memory correctness.

Conclusion: VdmMapDosMemory and VdmUnmapDosMemory are live implemented
providers, not removable success stubs. VdmSetPhysRecStructs and external
DIB publication/prepare remain without positive integration coverage here.
The missing production publish caller remains a static protocol concern;
this run does not establish it as the cause of W32Init failure. Preserve the
EMS semantics during source restoration; keep the previously quantified
width/protocol rollback candidates conditional. No functional repair or S1
closure is claimed. P4/P5 delivery remains pending approved push destination.
