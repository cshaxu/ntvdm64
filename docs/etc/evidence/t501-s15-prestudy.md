# T501 S15 Compat necessity pre-study

For the [proposed S15](../../history/m0-t501-proposal-mvdm-native-host-services-001.md#s15-compat-necessity-audit).
Side research during S13, HEAD f88af3dea plus uncommitted changes. No
production edits, admission, publication or final acceptance. Recheck
against the accepted S14 revision. All 414 input hashes matched the S13
graph h and the live Compat tree at the end of the experiment.

## Coverage and limits

Local evidence is in `build/t501-s15-prestudy/`. The hashed files.csv
covers 414 files, 41468 lines and 1802649 bytes excluding README.
The families below route review by filename. They are not ownership
proof. Headers are counted once alongside implementations.

| Family | Files | Lines | Function records |
|---|---:|---:|---:|
| WOW including page domain | 192 | 22029 | 769 |
| VM, console, guest, CPU | 144 | 13308 | 578 |
| Base, RTL, VDM and network | 36 | 2132 | 80 |
| Other shared bindings | 42 | 3999 | 88 |

audit.py consumes build/s13graphh and scans src, test and tools.
functions.csv records 1515 tagged definitions with ranges, prior map and
call evidence. definitions.csv records 5199 grouped entries including
1786 macros, 1384 prototypes, 493 types, 23 externs and 1513 function
groups. These inventories overlap. references.csv records lexical
sites including tests and tooling. It excludes recognized declaration
lines, so distinguish a missing token from an unused function.
decide.py emits decision.csv. Of the 1515 records, 8 have projected
substitutions, 7 are held for console tests, 18 for registry locking,
29 for provider publication, 4 for callback ABI and 3 for ordinals.
101 further forwarding candidates need argument and boundary review,
103 require indirect reference tracing and 1242 have no demonstrated
substitution. This is a complete tagged inventory and a targeted
semantic review, not proof of necessity for all 1515 functions.
softpc_xt_storage.c supplies verbose storage. wow_common_dialog_calls.c
generates native calls by macro. Neither is empty despite zero tags.

## Eight projected folds

Paths below are relative to src/compat unless otherwise stated. Each
range refers to the input, before other deletions. No C1 or C2 edit.

| File and original lines | Consumer and alternative | Net B lines removed |
|---|---|---:|
| console_services.c 369-373 | Give input_operation at 317 the tagged entry name and external signature. Route 363 and 367 through it. Keep receipt and live input handling. | 5 |
| console_services.c 798-801, include/console_services.h 20 | console_legacy.c 235 calls ntvdm_console_prepend_keys_tagged with NULL receipts. | 5 |
| console_transport.c 66-70, include/console_transport.h 29 | src/ntvwm-exe/presentation.c 390 calls ntcon_worker_prepend_keys_tagged with NULL receipts. | 6 |
| wow_user_borrow_scope.c 390-393 | Promote borrow_window at 382 to the existing WINAPI enrolled-window entry. Retain once and update 407, 583 and 852. | 4 |
| wow_user_object_bindings.c 202-206 | Promote refresh_graph_owned at 174 to the existing WINAPI payload entry. Route 199 through it, preserving exclusive ownership and finally. | 5 |
| wow_window_client_state_bindings.c 55-59, include/wow_window_client_state_bindings.h 52 | At 126 use wow_window_client_capture_name_buffer with NULL scratch and zero capacity. Keep allocation and error handling. | 6 |
| wow_edit_state_bindings.c 114-117, include/wow_edit_entry_bindings.h 66-67, include/wow_edit_state_bindings.h 7-10 | At wow_edit_entry_bindings.c 187 call wow_control_original_provider()->finalize inside the existing terminal scope. Preserve the lifetime contract in the surviving declaration. | 10 |
| wow_user_registration_state.c 260-263, include/wow_user_registered_callbacks.h 10 | At wow_edit_entry_bindings.c 9 and 138 use the B registration provider's edit_callbacks_ready member. Preserve short-circuit order. | 5 |

Total 36 function lines, six declarations and four attached comment
lines. The exact projection saves 46 physical lines (41468 to 41422),
no source files. Restating comments at the surviving owner may reduce
that physical saving. No new provider, export, cross-layer import or
replacement body is needed. The NTVWM call site is line-neutral.
Three net test lines are separate. Remove the obsolete batch mock and
redirect the native console and WOW creation tests to the same parameter
combinations. The local projection.diff contains all 19 file edits.
Inspect it before use. Run git apply --check again on the accepted tree.

## Verification

project.py materializes only temporary variants. MSVC /Brepro compile
and DUMPBIN external symbol checks of 24 original/projected pairs
covering 12 basenames passed without new warning codes in trial.csv.
Includes worker SPC386 and default x86, WOW32, x64 worker and frontend
commands with repeated fixture targets. The Edit entry now references
wow_registration_provider_current. Confirm its owner in every final
link, including fixtures. This sample did not link the whole package.

batch.py rebuilt the affected controlled queue fixture and the two
Console objects, using the actual 17-object fixtures-x86 graph and
existing worker-base library. The fixture includes console_legacy.c
directly. Initial directory enumeration picked stale test/app objects
and produced LNK1169. Selecting only Ninja inputs fixed the experiment.
batch.txt records exit 0, pressure, mouse and relative motion (1000
records each), scanless text, expansion, receipt and lifetime checks.
No product matrix or live WOW session ran here. Before merging run the
selected layer gates, native console input and title handoff, Win16
creation, borrow and graph reentry, Edit teardown and callback checks.
Check both profiles and link maps. Reconcile tests with exported names.

## Exclusions and higher-value follow-up

- console_services.c 361-364, 406-415, 417-430, 577-592, 594-601,
  747-753 and 761-767 total 66 body lines. conapi.h redirects these
  APIs into native-console/console_client_test.c after line 44.
  See 272-315, 643-663, 688-788 and 816. Direct removal could silently
  exercise host functions instead. Check generic A/W expansion and
  nt_graph.c 1044/1115, nt_fulsc.c 303/2830. Keep the operation codes
  where other publishers use them. Zero credited.
- Do not merge the three legacy binders in wow_bitmap_bindings.c,
  wow_edit_native_bindings.c and wow_task_profile_binding.c blindly
  into immutable_binding.h. Conflicting registration returns
  ERROR_INVALID_PARAMETER in wow_task_profile_fixture.c 117. The shared
  helper reports ERROR_ALREADY_INITIALIZED. Never replace registration
  with a B-to-C1 import. Keep callout ordinals 266/267 and page-domain
  link publication ordinal 182. Revisit only with ABI approval.
- S16 should trace the object flow across wow_window_words_binding.c
  785-914, mvdm_softpc_wow_page_domain.c 1910-2083 and 2834-2992,
  and wow_user_borrow_scope.c 704-848. Compare actual fields, lock
  transitions, stale generations and retirement. Share one validated
  snapshot only if reentry and guest addresses remain correct. These
  ranges total 608 lines under review, not savings. Preserve original
  task init, retire and terminal windows at wow_user_task_lifecycle.c
  457-605, 1614-1692 and 1725-1796.
- S17 should compare mvdm_shadow_registry.c 663-735, 790-899 and
  1591-1659 for a shared enumeration cursor with distinct NT and Win32
  result conversion. Preserve the overlay, recursive lock and macro
  dispatch at 1669. Host registry access alone cannot supply guest
  isolation. Check cells_operation at console_services.c 627-738
  across A/W, clipping, transport capacity and partial replies.
- S18 should retain the existing Win16 direct-memory and undo
  counterexamples before replacing Edit. S19 should keep the relative
  path ABI conversion in base_classifier_path.c until a 12-byte caller
  record can safely consume the modern 16-byte result. No whole-file
  removal is verified by this study. Do not count review spans as cuts.

## Second pass on 1650e86b5

S14 was active. All 414 Compat hashes still match files.csv. Private
projections only. Nothing was installed, committed, admitted or sent to
the product harness. Paths below refer to the preimage in src/compat.
The local directory above contains four additional unified diffs and
deep-ledger.csv with every input hash, changed interval and net count.
Each patch passed git apply --check --ignore-space-change separately.

| Projection | Input lines | Projected lines | Net B cut | What disappears |
|---|---:|---:|---:|---|
| enum.diff | 1748 | 1636 | 112 | Separate read-only Win32 enumerator and repeated result copies |
| lease.diff | 288 | 275 | 13 | Token lock bootstrap and handwritten binary search |
| clock.diff | 74 | 71 | 3 | Dedicated thread, stop event and wait loop |
| headers.diff GDP | 700 | 48 | 652 | Unreferenced generated access names only |
| headers.diff SAS | 881 | 359 | 522 | Repeated selection scaffolding for 58 operations |

New implementation proposals save 128 lines including the clock header.
Together with the earlier 46 this makes 174. Separately, generated
declarations could save 1174 subject to carrier review. Combined ceiling
1348, taking 41468 to 40120. The projected clock test saves six additional
test lines excluded from B. No C1 or C2 edits or changes to XP mirror
diff counts. No whole-file deletion or binary size saving is claimed.

### Registry ownership and verification

- dpmi32/vxd.c 94 uses RegEnumValue for serial ports. The redirect in
  include/wow_registry.h 20 and the composite query at
  mvdm_shadow_registry.c 1554 reach the same locked entry. Removing
  nonserial handling on the strength of the direct caller would break
  metadata queries. Keep the recursive provider lock at 1669, the
  provider's live key list, host snapshot, private overlay and tombstones.
  Host registry calls alone would change guest visibility and persistence.
- Replace mvdm_shadow_registry.c 790-900 and 1571-1659 with enum.inc at
  the latter site. One ordered traversal handles serial, section, host
  and appended overlay values. emit_value owns capacity and type output.
  Preserve baseline replacement order, host shadowing, trace events,
  the overlay-only 512-byte name limit and different malformed-row
  indexing. NT enumeration at 663-735 retains its native record layout.
  The candidate assumes distinct output parameters. Recheck aliased
  buffers and short-write behavior before adopting it.
- deep.py compiles private x86 probes against system_root.c. probe.inc
  exercises 64 state combinations, ten indexes and ten buffer/handle
  variants. enum0.txt and enum1.txt each contain 6400 identical rows,
  SHA256 6dcd3afd3864b897af67afebd64a5cad6ab58c1739ee7a8dad5c8cb42d2d8608.
  Counts were 352 success, 832 short buffer, 256 bad format, 1280 bad
  handle and 3680 end of enumeration. Rows include size, type, name and
  eight data bytes. This covers in-memory enumeration, not disk recovery.
- include/wow_registry_binding.h 51-61 maps WOW callers to token APIs.
  wow_registry_binding.c 11-32, 39-48 and the lookup/close sites at
  50-92, 167-186 and 275-288 can use a static exclusive SRW lock,
  SleepConditionVariableSRW and CRT bsearch. Publish appends monotonic
  identities, so only exact search is needed. Unpublish under the table
  lock and drain leases before provider close. Provider calls stay outside
  that lock. Do not replace guest tokens with reusable parent pointers.
  Do not substitute SRW for the separate recursive provider lock.
- lease.py combined both registry changes in private x86 copies. The
  unchanged lease --unit, shutdown and provider fixtures all returned
  zero. lease.log records 4096 tokens, cross-key progress, close waits,
  exception release, populated shutdown, 2000 concurrent reads and 32
  writes. Recheck the actual /Gz DLL profile and WOW detach before merge.

### Clock lifetime

mvdm_softpc_wow_page_domain.c 613-627 owns mapping and starts publication
after installing a guest read-only page. Lines 335 and 365 drain before
unmapping and release afterwards. Keep that ordering and both guest words.
Replace wow_shared_clock.c 6-14, 18, 29-33, 38-43 and 49 and
include/wow_shared_clock.h 10-11 with a pool timer. Disarm and drain
before unmap, close at dispose. Compare-exchange prevents a delayed
overlapping callback from overwriting an intervening tick. The multiplier
is constant. No new scheduler in guest code. This retains periodic work.

clock.py compiled the adjusted test and provider using x86 /W4 /WX.
clock.log reports 21 checks passed. The test replaces direct thread
handle assertions with timer armed/disarmed and no-restart checks. It
simulates the page-only state, not actual timer allocation failure.
Pending S16 checks include teardown outside loader lock, pool contention,
live WOW clock progress and controlled timer creation failure.

### Generated carriers and limits

The declaration proposal is conditional on accepting a reduced external
carrier. See T411 S1 P01 and T485 S25 ordered audit entries 0489 and 0491.
Preserve source provenance. Do not substitute the C-VID GDP header.
It omits CurrentUniverse at 3512 and places TraceVector four bytes earlier.
The GDP allocation and selected offsets stay unchanged. Remove only the
652 macros within include/generated/x86/prod/gdpvar.h whose names have
no outside lexical reference in src, test or tools excluding the separate
C-VID definitions. For sas4gen.h keep 1-127 including the complete vector
and group 128-881 once by CCPU, non-CCPU PROD and non-CCPU debug.

headers.py reads existing Ninja dependencies and replays compiler flags
with MSVC /EP into private memory. missing-nonprod.csv records 119 matches
and two real failures when the third branch was missing. accessfn.c and
cvidc_vector_binding_fixture.c lost 58 declarations each. nonccpu.csv
records both corrected reruns. ledger.py merges those two with the
unchanged CCPU arm in headers.csv. All 120 worker graph units and one
fixtures-x86 unit matched after blank lines were excluded. This is
preprocessor evidence only for the observed graphs. Before adopting,
recheck all selected configurations including generated consumers,
macro concatenation, carrier hash policy and the vector/layout tests.
Keep both headers intact if exact carrier retention is required.

## S15 joint reduction

[Plan](../../history/m0-t501-proposal-mvdm-native-host-services-001.md).

### Accounting

The d546951ca Git archive reproduces the nine S13 line buckets exactly.
B bytes in that archive are 28 below the older working copy census,
with no physical line change. Exclude README files and count binary
bytes only. Local file ledgers and scripts are in build/t501cut.

| Layer | Files before / after | Lines before / after | Bytes before / after | XP points / lines before and after |
|---|---|---|---|---|
| B | 414 / 414 | 41468 / 40245 | 1802621 / 1755914 | outside mirror |
| C1 | 209 / 203 | 65864 / 60736 | 2095475 / 1944151 | 212 / 997 |
| C2 | unchanged | unchanged | unchanged | 2707 / 7123 |

Census m15 measured 2988 inputs plus two metadata rows with zero unresolved.
Guest unchanged. The working total of 100981 is 6351 physical lines lower.
The distance to 53666 is at least 47315. A separate approximate C comment
and blank-line filter gives 961 C1, 46 B service and 996 B carrier lines
removed. These include preprocessor guards. Even crediting all 2003 would
leave 51663 of the intended net cut. No credit for comment deletion or
formatting. The only outer production call change in NTVWM is line-neutral.
No production cost moved to tests, another component or generation.

### Providers

- Use the selected console transport and original edit finalizer and
  registration provider at the existing scope. Use the existing graph
  payload function as the owner of callback graph locking and unwind.
  The enrolled window borrow owns the former private forwarding path.
  Share atomic publication while retaining the prior conflict error.
  Preserve buffer-based name capture. Lifecycle test extraction follows
  the surviving function with the same enter and fault probes.
- C1 public decreases from 16837 to 12152 and ds from 5108 to 4665.
  Retire unreferenced RTL tree, RXACT and string declarations, unused
  assembly and shim types, stale environment branches and orphan
  includes. Keep the private environment declaration, TIME_FIELDS,
  nt_vdd.h and ABI-sensitive guest structures. Drop unused SMB tags
  and disabled diagnostics while preserving packed access operations,
  RAP layout and service translation. Profile-specific syntax checks
  covered 26 SPC486 and 18 SPC386 SMB consumers.
- Keep the T411 GDP and SAS carrier provenance. Remove 652 unreferenced
  GDP names without changing storage, selected offsets or C-VID.
  Group repeated SAS guards, preserving all three routes and 58 operations.
  The initial private preprocessor replay needed the PigReg header.
  Of 235 graph comparisons 234 agreed during concurrent trimming.
  The remaining DMA fixture matched on separate replay in both profiles.
  This evidence is limited to the selected graphs.

The pre-study assigns the individual provider and forwarding candidates.
Review current USER facts versus guest lifetime in S16, enumeration and
leases in S17, Edit and dialog ownership in S18 and S19, residual public
types and RAP in S20. No projected saving counts before removal.

### Delivery

t501s15a stopped before publication when the lifecycle projection still
named refresh_graph_owned. Updated its source selector to the surviving
wow_user_window_refresh_payload implementation.

Large from B t501s15b passed 826 unit runs and 44 gates,
including Console-17 and Window-17. Dual publication verified.
Product / addons / stage / publish / test in seconds: 112s / 30s / 10s / 8s / 816s.
Package manifest SHA256 a809340f9f7ae9af31c732b52bda29ba3e0e00ac0c4b4798f92f35f5db556405.

## S16 WOW objects and lifetime

Physical B 414 / 40245 / 1755914 to 413 / 40039 / 1745185 (files,
lines, bytes on disk). C1 203 / 60736 / 1944151 to 201 / 57461 /
1849034. Total 97500. Physical gap 43834, before excluding comment
and formatting changes. Approximate nonblank noncomment reduction
161 B and 1534 C1. No added production provider elsewhere. Census m16
has no unresolved rows. XP C1 212 / 997 to 206 / 987, C2 unchanged
2707 / 7123, guest unchanged.

- USER32 already calls native procedures. Remove the untyped test-only
  entry and dispatch view. Keep WOW callback, binding, saved procedure
  tag, guest alias, registered arguments, menu setup and unwind.
  Test nested native calls through the real route and check that they
  do not request the guest gate. Keep stale generation rejection.
- Share the WND field decoder. Use the current class and window indexes
  instead of sorting a second temporary class array or scanning every
  borrowed record for pins. Retirement already requires the exact backing
  to be observed. Retain publication checks, retired generations, nested
  ownership and guest SAS access for non-owned addresses. A current HWND
  alone cannot distinguish historical pins. The observation fixture
  enforces no scratch allocation through normal, failure and SEH exits.
  Remove write-only counters, keep measured graph traversal assertions.
- Replace the dedicated clock thread and stop event with a Windows pool
  timer. Protect tick order under overlapping callbacks and refresh the
  multiplier too. Stop disarms and drains before guest unmap, release
  after unmap. Standalone x86 clock test passed 21 checks. The isolated
  clockfail.c substituted failed timer creation and verified disposal.
- Trim kernel/userk.h, inc/user.h and client/usercli.h with their now
  unused heap and CSR headers and Compat tags. USER preflight matched
  73 x86 instruction listings excluding paths, line metadata and external
  declaration ordering, with two obsolete test declarations removed on
  both sides. Final dispatch and private-header syntax replay passed 15
  cases. Preserve the task scheduler, 16-bit handles, callback words and
  owner-draw data. Native queries do not supply these guest identities.

Large from B t501s16a passed 826 unit runs and 44 gates,
including Console-17 and Window-17. Dual publication verified.
Product / addons / stage / publish / test in seconds: 261s / 28s / 9s / 6s / 714s.
Package manifest SHA256 030401c6075e2c607942b732e586bdb81c6366fbfe4c426fbc17158e9dde2525.

## S17 VM adapters

B 413 / 40039 / 1745185 to 413 / 39776 / 1731714 on disk. C1 unchanged
at 201 / 57461 / 1849034. No change to either XP tree or guest against
f4f8ce6e3, so m16 still applies, C1 206 / 987 and C2 2707 / 7123.
B drops 263 physical lines and about 260 excluding comments and blanks.
Total 97237, minimum gap 43571. No other production additions.

- Under the recursive registry provider lock and commit mutex, retain
  the complete old image while parsing its replacement. Swap back on
  failure. Parse before replacing the file. Keep the independent WOW
  handle lease lock nonrecursive, index monotonic tokens with bsearch
  and drain with the SRW condition variable. Enumeration retains overlay
  precedence, value lengths and alias write order. The isolated x86
  fixture passed 19 allocation failures, concurrent writers, malformed
  footer and cancellation. A second check exercised absent, zero-length,
  malformed and valid retry inputs.
- Use direct SDK placeholder APIs and NTDLL device-name classification.
  EMS split regions and physical aliases still require guest ownership.
  Share DOS/NT root acquisition, retain separate spelling and per-VM
  directory state, allocate only the returned working directory length.
  Isolated paths, temp, files and provider checks passed. The last needed
  host access outside the sandbox for the drive query.
- Use the PC and tagged input readers in production and fixtures. The
  local ReadConsoleInputExW fallback had no production caller. Normalize
  pipe disconnects once. The queue, receipt and lifetime probe passed
  seven groups. Keep the separate pending and committed VM text state
  for rejected updates and incomplete video writes.

DUMPBIN confirmed VirtualAlloc2, MapViewOfFile3, UnmapViewOfFile2 and
RtlIsDosDeviceName_U in the delivered NTVDM import table.

Large from B t501s17a passed 826 unit runs and 44 gates,
including Console-17 and Window-17. Dual publication verified.
Product / addons / stage / publish / test in seconds: 75s / 26s / 8s / 5s / 555s.
Package manifest SHA256 5eb76f8b93f7359c2cc24fc52475150a0374536da149a83b69f9d4fec1fced72.

## S18 Edit and shared control allocation

B 413 / 39776 / 1731714 to 411 / 39731 / 1729804. C1 201 / 57461 /
1849034 to 201 / 57210 / 1841310. Total 96941, physical gap 43275.
Approximate net noncomment 35 B and 114 C1 with an additional two lines
removed in WOW32. The diagnostic source copies use their original local
include directory. Census m18 XP C1 206 / 987 to 210 / 1001. Local
differences include the allocation, failure and destruction statements.
C2 stays at 2707 / 7123. Guest unchanged.

Replace the private zone pool and its lock by UserLocalAlloc with
HEAP_ZERO_MEMORY and UserLocalFree. Existing bindings select GetProcessHeap.
The control fixture checks five distinct live instances, repeat entry,
zeroing and failed creation cleanup. Do not replace guest Local16 storage
or undo with a second editor. S11 X/Y guests replayed with t501s17a and
t501s18a in private desktops (r1805, r1806, r1815, r1816 under the
S11 pre-study). Both versions yielded Alpha, Zlpha, ZlphaX or ZlphaY,
then Zlpha at offsets 98, 178, 258 and 338 of their 560 byte records.
Identical visible text does not supply the missing undo state. Existing
wide-tab and single-line writable buffer counterexamples still apply.
S18/S19 inventory in build/t501cut/functiongraph.py recognizes 178
functions across 13 units. The 28 without separate map entries have
callers. Keep IME strings, menus and guest layout/keyboard semantics.

Large from B t501s18a passed 826 unit runs and 44 gates,
including Console-17 and Window-17. Dual publication verified.
Product / addons / stage / publish / test in seconds: 87s / 26s / 8s / 6s / 578s.
Package manifest SHA256 48eb09aa94f8124f42eda4ca2b591ca6c5ef6a2a80082fb582f087e1056fa0bc.

## S19 dialog entry ownership

B 411 / 39731 / 1729804 to 411 / 39727 / 1729543. C1 201 / 57210 /
1841310 to 201 / 56860 / 1833605. Total 96587, minimum gap 42921.
Approximate noncomment cuts B 4 and C1 226. No new production provider.
Census m19 XP C1 210 / 1001 to 211 / 1002 (one comment title for
_GetNextDlgTabItem). C2 2707 / 7123 unchanged. Guest unchanged.

USER32 already handles public item helpers, tab and group selection and
DefDlgProc. Drop parallel aliases and exercise real HWND validation and
private WND navigation separately. Send text through the retained native
callout and check missing control IDs. Preserve TellWOWThehDlg ordering,
DWL_DLGPROC, per-control guest parameters, DS_LOCALEDIT, modal error
unwind, owner focus and fDisabled/fEnd. A wholesale IsDialogMessageW
substitution produced two clicks instead of one on a unique mnemonic
and one instead of zero on duplicates in the S11 investigation.

Large from B t501s19a passed 826 unit runs and 44 gates,
including Console-17 and Window-17. Dual publication verified.
Product / addons / stage / publish / test in seconds: 69s / 25s / 9s / 5s / 604s.
Package manifest SHA256 4262ecd818e955e50a15dbf365509048970e01b0c3b2e96fcee8f2b4b5a73ba6.

## S20 historical service and final orphan review

### Service and header pass

B unchanged at 411 / 39727 / 1729543. C1 201 / 56860 / 1833605 to
198 / 54811 / 1780837, down 2049 physical and about 971 noncomment
lines. Cumulative 94538 lines, physical gap 40872. C1 XP census m20
211 / 1002 to 208 / 993, no unresolved rows. C2 2707 / 7123 and
guest unchanged. No new external production implementation.

VrNetServiceControl asks for one REM16_service_info_2 result. The
Unicode SERVICE_INFO_2 was repacked by ANSI translation objects.
An isolated real XsNetServiceControl and RAP call with only the SCM
reply supplied by a fixture returned L and RL for SERVER and Ready.
Using the Unicode translator on a borrowed copy of that single record
fixed the bytes. Free the original exactly once. Keep aliases, status
and timeout conversion, segmented descriptor packing, code-page
conversion and bounds. The permanent netlib-packstr test now exercises
the actual handler including 87/88 byte limits, service-specific and
ordinary errors, pending, null and exact-length fields. Retire generic
array packing, metadata for unreachable levels and unused service files.
See build/t501cut/rap20 before and after logs and map files.

For DLC and CSR, the x86 DLC size, alignment and XmitBuffer offset
remain 1060, 4 and 36. CSR_API_MSG is 200/376 with alignment 8,
CaptureBuffer 24/40 and ApiMessageData 40/64. Independent x86 DLC and
x86/x64 BaseSrv MSVC comparisons kept instruction bodies. Use existing
SDK declarations, retain nt_vdd.h and private relative-path ABI.
BaseSrv task records, VDM command routing, downlevel status translation
and guest buffers still have consumers. Modern Windows does not own
the private VDM service state.

Large from C1 t501s20a passed 607 unit runs and 43 gates,
including Console-17 and Window-17. Dual publication verified.
Product / addons / stage / publish / test in seconds: 304s / 26s / 8s / 6s / 667s.
Package manifest SHA256 5ea2a6d65ca128382a3e50a06b4275cde01256a53b1240bdd5d088a448cb7ba9.

### Final pass and reconciliation

The first S20 scan identified 95 header lines across both trees. Remove
71 C1 and 11 B lines of declarations plus attached comments and obsolete
includes. Use SDK kbd.h alone. Keep DDE_DATA packing. Final graph20b
replayed the S13 scan over 3474 external inputs, 7177 nodes and 12888
tags. Of the 13 header lines still flagged, nine are compile-time size
checks and four implement the SDK aliases for GetMessage and EnumProps
(wumsg.c and wuser.c). The registry locked names are token-pasted.
The five clmsg macros select message generation. No further independent
cut established by this scan. This does not prove global minimality.

B 411 / 39727 / 1729543 to 411 / 39708 / 1728620. C1 198 / 54811 /
1780837 to 197 / 54601 / 1773477. C1 m20b remains 208 / 993. Against
S13 that is four fewer points and four fewer lines. C2 2707 / 7123
and all 1746 guest files unchanged. The following ledger uses physical
lines, not a prediction of how many more may be removable.

| Family | Baseline | Final | Reduction |
|---|---:|---:|---:|
| C1 public |16837|10454|6383|
| C1 other USER headers |9286|6074|3212|
| Edit |13971|13927|44|
| Dialog |5884|5516|368|
| B WOW objects |11536|11348|188|
| C1 other USER |8741|8537|204|
| C1 ds |5108|4111|997|
| B other |27741|26225|1516|
| C1 remainder |8228|8117|111|
| Total |107332|94309|13023|

Physical reduction 12.13 percent, 40643 short of 53666 remaining.
Approximate net without comment and empty lines is 5390, of which 996
are carriers. Even crediting these yields a gap of 48276. No credit
for formatting, relocation, outer deletions or test code. NTVWM uses
another call at equal cost, WOW32 lost two declarations, the build
bindings shrank. No second editing engine, private USER clone, alternate
VDM broker or generated replacement. Removing all remaining Edit,
dialog and WOW object rows would still miss the physical target and
would break the observed contracts. Retain those owners until an actual
equivalent passes writable guest storage, undo, mnemonic, generation
and nested callback checks. Continue with the performance queue under
the owner's delegated closure instruction, recording the missed stretch
target explicitly.

Large from B t501s20b passed 826 unit runs and 44 gates,
including Console-17 and Window-17. Dual publication verified.
Product / addons / stage / publish / test in seconds: 300s / 25s / 8s / 5s / 706s.
Package manifest SHA256 fee7ff0139bac7e1841e94fd72ee5cd13af49ccd0ee434c03ac89a3762d6fd3d.
