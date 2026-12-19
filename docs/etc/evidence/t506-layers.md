# T506 layer and architecture review

[Scope](../../proposals/proposal-layer-quality-architecture-001.md).
Starting revision 869d66b32 and [component results](t505-components.md).
The three P1 edits stay at their existing owners. No change in protocol,
image dependencies, waits on service completion, guest, SDK ownership,
add-on manifest, or template generation. Immutable library boundaries are
examined from their consumers. No running frontend is used as a registry.

## Production edges and cost

* F run16 now branches only to get its original parent handle. Both fresh
  and resident VDM paths then use the same WOW startup, optional direct
  wait, BaseCheckForVDM exit-code read and handle cleanup. Keep the DOS
  admission request for an existing worker, subtype normalization for new
  creation, the separate worker failure receipt and restoration of the
  saved PEB Console and working directory. A failed existing request joins
  cleanup. The initial worker handles are zero in that case. An unexpected
  VDM state never enters the wait. No new IPC. Eliminating a duplicate
  code path removes zero runtime calls on a successful launch.
* F frontend input receipt ownership and B/A role resolution are detailed
  below. Removing the full-array clear saves writes but adds a branch per
  encoded record for providers that supply receipts. A private native
  input queue has no provider receipts. Its encoder zeroes the wire object.
  Keep that branch for the real native fallback. The existing input watch
  duplicates a handle under the lock so rebind can safely close its copy.
  Removing this duplicate would need another ownership handoff on every
  wake. No evidence to justify that state. The remote PEEK then READ
  sequence needs workload measurement and empty-queue lifetime analysis
  in the system review.
* B +4 lines / -118 bytes, 411 files, 39575 lines and 1722172 bytes.
  Frontend +5 and launcher -13 lines. Combined production +50/-54.
  Two test files +43/-5. No file or assembly change. C1 196 files,
  54228 lines and 201/980. C2 host 1039 files, 411349 lines and
  2706/7122, plus 70/281 in templates. All unchanged.
* The package grew by 1024 bytes. NTVDM virtual text +1120, run16 -112,
  run16 rdata -64. The NTVDM map retains mode_client and the public
  kind function but no separate private handle_kind body. Compiler
  placement can increase image size despite a smaller source. Accept
  the measured reduction in comparisons. No process memory or global
  latency reduction is inferred.

The graph below is the resolved Ninja graph before and after P1. Each
compiler record is a selected object with recorded dependencies. Sources
are unique input paths. Compiler owners include transitive and forced
project headers. Private generated C and assembly also contribute to
source counts. Import libraries are boundaries. Exclude staging aliases
and worker-reference-x86 from release image counts. PE rows give total
static DLL imports and internal providers. Dynamic registration and RPC
are separate. No new direct or transitive owner pair. The two passes
gave the same graph. The cost table uses the T505 lexical method giving
CC, brace depth and return/goto site count. Image rows show on-disk size
and virtual text, rdata and data. Only changed rows are listed.

| Build | Image | Compiler records | Sources | Linked source owners | Project inputs | Compiler owners |
| --- | --- | --- | --- | --- | --- | --- |
| x64/frontend | ntcon.exe | 67 | 67 | common, compat, frontend-base, lib-nxvm, lib-win32, ntcon-exe | 111 | common, compat, frontend-base, lib-nxvm, lib-win32, non-mvdm, ntcon-exe |
| x64/hook | nthook64.dll | 22 | 22 | common, lib-win32, nthook-dll | 26 | common, lib-win32, nthook-dll |
| x64/launcher | run16.exe | 59 | 59 | common, compat, lib-win32, non-mvdm, run16-exe | 95 | common, compat, lib-win32, non-mvdm, run16-exe |
| x64/monitor | ntmon.exe | 16 | 16 | common, lib-win32, ntmon-exe | 24 | common, lib-win32, ntmon-exe |
| x64/service | ntsrv.exe | 60 | 60 | common, compat, lib-win32, non-mvdm, ntsrv-exe | 91 | common, compat, lib-win32, non-mvdm, ntsrv-exe |
| x64/worker | ntvwm.exe | 66 | 66 | common, compat, lib-win32, ntvwm-exe, worker-base | 97 | common, compat, lib-win32, non-mvdm, ntvwm-exe, worker-base |
| x86/worker | vcdex.dll | 3 | 3 | compat, mvdm-host | 6 | compat, mvdm-host, non-mvdm |
| x86/worker | nthook32.dll | 51 | 51 | common, compat, lib-win32, non-mvdm, nthook-dll | 84 | common, compat, lib-win32, non-mvdm, nthook-dll |
| x86/worker | ntvdm.exe | 526 | 525 | common, compat, frontend-base, lib-win32, mvdm-host, non-mvdm, ntvdm-exe, worker-base | 531 | common, compat, frontend-base, lib-win32, mvdm-host, non-mvdm, ntvdm-exe, worker-base |
| x86/worker | ntvdmd.dll | 6 | 6 | mvdm-host | 25 | compat, lib-win32, mvdm-host, non-mvdm |
| x86/worker | vdmredir.dll | 33 | 33 | compat, mvdm-host, non-mvdm, vdmredir-dll | 81 | compat, lib-win32, mvdm-host, non-mvdm |
| x86/worker | vjoy.dll | 1 | 1 | mvdm-host | 4 | mvdm-host, non-mvdm |
| x86/wow32 | wow32.dll | 206 | 202 | compat, lib-win32, mvdm-host, non-mvdm, wow32-dll | 306 | common, compat, lib-win32, mvdm-host, non-mvdm, wow32-dll |

```text
NTVDMD.DLL 4 ['ntvdm.exe']
VJOY.DLL 2 ['ntvdm.exe']
VCDEX.DLL 2 ['ntvdm.exe']
run16.exe 6 []
ntsrv.exe 5 []
ntcon.exe 6 []
ntvdm.exe 9 []
ntvwm.exe 5 []
ntmon.exe 4 []
WOW32.DLL 13 ['ntvdm.exe']
VDMREDIR.DLL 4 ['ntvdm.exe']
nthook32.dll 4 []
nthook64.dll 4 []
```

```text
src/run16-exe/main.c -467
launch_vdm (40, 4, 14) (34, 3, 12)
src/ntcon-exe/console_frontend.c 75
frontend_console_dispatch (178, 6, 8) (179, 6, 8)
src/compat/console_services.c -118
handle_kind added (9, 1, 5)
ntvdm_console_handle_kind (9, 1, 5) (1, 1, 1)
mode_client (4, 1, 1) (4, 1, 1)
compat_console_output_endpoint (5, 1, 1) (4, 1, 1)
compat_console_input_endpoint (5, 1, 1) (4, 1, 1)
MvdmGetConsoleMode (5, 2, 4) (5, 2, 4)
MvdmSetConsoleMode (3, 2, 2) (3, 2, 2)
Images 13 5842944 5843968
run16.exe [372736, 153744, 202432, 8056] [372736, 153632, 202368, 8056]
ntvdm.exe [2349568, 1705082, 230424, 2569336] [2350592, 1706202, 230424, 2569336]
```

## T506 F / E / D connection and receipt review

At admission 869d66b32. Reviewed the product-owned control and I/O edges against the T497 close (6bb8f8773), T505 inventory and production maps in build/.ninja/msvc-{x64,x86}-release. The proposed input change does not change dependencies or protocol. No timing or product gate was run by this reviewer.

### Source, build and runtime

- Direct source include edges from build/t505/work-graph.txt: NTCON → frontend-base 4 and common 13, NTVWM → worker-base 3 and common 9, NTVDM → frontend-base 2, worker-base 6 and common 12. run16, NTSRV, NTMON and nthook use D directly (12/18/6/4). Neither base imports the other. frontend-base/channel.h includes B console_io.h → console_video.h and console_mouse.h. worker-base/input_watch.h uses B input_readiness.h. D owns service IDL, DTOs, client identity and copied values. A owns generic transport. B owns the direct I/O wire, worker exchange, presentation mechanics and video storage even where packaged into E archives.
- tools/build/native-family/frontend.cmake:2,15–23,107–109 and tools/build/worker/units.cmake:266–274,373–378,388 select product and fixture objects. An obj/basesrv/service.h prerequisite does not create a service call in the I/O pump. The 3 receipt files add no include, forced header, generated object or exported symbol. Production map checks: x64 frontend/ntcon.exe.map resolves frontend_base_channel_start from frontend-base:channel.obj and OpenNtBaseClientConnectCurrent from base-rpc-client-core. worker/ntvwm.exe.map:154 resolves worker_base_io_open from worker-base:connection.obj. x86 worker/ntvdm.exe.map:4753,4792 resolves both, one per role. service/ntsrv.exe.map resolves Server_WorkerIoTransition from entry.obj. The launcher lifetime fixture links a frontend archive for a test participant, not an extra run16 runtime peer. No new DLL or peer ABI.
- Since T497 the scoped common, frontend-base, worker-base, NTCON, NTVWM, NTSRV and run16 directories changed +26/-75 lines in 15 files before this pass. Embedded frontend payload disappeared in registration, v67 → v68 updated at IDL, APP, client and server. NTSRV frontend_registry.c:1769–1783 owns instance checks. Obsolete capture heap startup/teardown disappeared from run16/NTCON/NTVWM. T505 leaves consumption of the auto-reset release event to NTVWM presentation_loop, not consume_input. Under the same lock an earlier read remains accounted by final input return. Tagged prepend with NULL receipts remains valid for the native carrier.

### Ownership and failure paths

- One grant path spans eight named steps counting the two generated endpoints, excluding transport internals: NTVDM console_client.c or NTVWM main.c → worker_base_io_open → OpenNtBaseClientWorkerIoTransition → common_rpc_worker_io_transition → Client_WorkerIoTransition → Server_WorkerIoTransition → OpenNtBaseServiceWorkerIoTransition → service_refresh_instance_work on a new grant. The second call WaitFrontend transfers the actual handles. NTSRV frontend_registry.c:64–159 validates the caller and serializes a single route. Release requires authorization, both sides close and acknowledge. The worker closes its local pipe/peer/ready before RELEASED. No direct lifecycle message across the pipe.
- frontend-base/service.c:22–89 checks service retirement first and joins before disconnected acknowledgement. channel.c:12–96,103–167 consumes worker reference, borrows input-ready, creates a local pair, transfers the opposite endpoint through attach, grows one request buffer up to 1 MiB and owns a 16 KiB reply payload. Stop/peer win over pending completion, cancellation drains and join precedes release. NTVDM frontend/vm_frontend.c:63–80 adds instance-invalidated and broker cancellation. NTCON console_channel.c:271–338 protects transaction ordering, one final frame reply and presentation barrier. Keep generic channel initial reply clearing and the standalone Console dispatch contract distinct for now. Direct fixture callers reuse replies and embedded dispatch needs a defined wire header.
- run16/frontend_scope.c:178–223 closes diagnostic handles, checks broker death before service receipt, obtains the native result and handles Console restoration separately. DOS uses BaseCheckForVDM after the same wait. WOW normally returns at startup. The startup latch is rechecked after wake to resolve races. Native next-command RPC, startup and completion in common/rpc/native_command.c have different payload/ownership requirements. Transport failure closes transferred handles and must not replay submission. Repeated code in run16/main.c:310–362 can share the resident and fresh VDM wait tail after their distinct admissions. Reported separately, not part of the receipt edit.

### Input change and evidence

- Both before and after, the four-step handler path is frontend-base channel_main → NTCON dispatch → frontend_console_dispatch → read_input, then frontend_session_read_owned. The session fills every output receipt in the ordinary peek prefix at :1417, synthetic key release :1464, and normal record :1491, including a committed prefix before an error. Only successful prefix values are serialized. console_channel.c:255–263,428 is the only production callback binding. The native fallback provides no receipt. encode_input zeroes wire fields before applying event data.
- Before, even an empty successful read initialized all floor(16384/60) × 8 = 2184 bytes of receipt storage. After, the array is uninitialized until the callback writes it. Only callback-backed returns populate the two receipt fields. No new buffer, copy, allocation, wait, RPC or wire byte. Storage capacity and actual stack size are not claimed to fall. The guard operates per encoded record. No PEEK/READ protocol change. Production +10/-5, fixture +32/-2, no mirror diff. Time savings unmeasured.
- test/integration/ntcon/console_frontend_test.c now provides a nonzero tagged key, verifies both halves, then checks a private real Console peek carries neither half. Its relative mouse stub fills zero and its existing motion/geometry assertions now check both halves too. Test runs on a private desktop. Session ledger, frontend-base channel/service, worker input/watch, ntvwm_carrier_order, common/rpc worker and native-command, frontend_scope_lifetime, base_service_reservation and verify-frontend-{transport-contracts,restoration,lifetime} remain relevant. Verified x64 MSVC /Zs /TC /std:c11 /we4013 /I src on changed production and test C and git diff --check. Full execution belongs to delivery.

## T506 S1, B to A review

Baseline e5c32433d. Same seven direct includes in six B sources before and after. No direct lib-nxvm include in compat. No upward include in the selected A providers. The worker production map build/.ninja/msvc-x86-release/worker/ntvdm.exe.map confirms all named runtime symbols below. This is static ownership evidence, not a claim about the user's workload. The normal delivery library boundary gate remains responsible for full transitive, forced, generated and actual command verification.

* tools/build/worker/units.cmake lines 46, 48, 53, 286, 309, 318, 431, 637, 723 and 730 select lib-thread, lib-pipe, lib-process-image, lib-handle and B translation units. Profiles 22/24 use the source include root, /MT /O2 and no forced header. The changed unit is profile 24. No generated protocol, link, import, registration or ABI changes.
* compat/include/opennt_support_types.h:31 imports section_image_information.h layout only. No runtime edge from this include. A headers use SDK types. The B-owned thread_start.c create_bound snapshots the current owner and supplies typed enter/finish hooks to win32_thread_create. Keep distinct cdecl/WinAPI/void entry conventions, initialization error and thread completion scope. A has no session policy.
* guest_application.c:30 passes borrowed search paths and a scoped image_probe to win32_resolve_application_on_path. Probe releases resolved names and rejects directories. mvdm_command_native_child.c:188,217,221 uses win32_resolve_application_with_path and win32_application_identify/release. Keep T497 S26 path ownership and the guest namespace callback. The host fallback has a different namespace. No second search policy.
* console_transport.c:69 calls common_pipe_transfer in lib-win32/pipe, despite the name. B retains request length and peer-death priority, broken-pipe translation and owned reply buffer. No pipe transfer, wait, allocation, buffer, handler or state was moved or added.
* console_services.c:209 uses lib-win32/handle/duplicate.h win32_handle_compare_fn and the actual win32_handle_compare_provider. A resolves kernelbase CompareObjectHandles per request. B owns input/output identities, native fallback and direction. NTSRV and NTVWM independently consume the same provider. No global pointer cache or sticky role across alias close, rebinding, handle recycling or provider failure.
* For the changed B selection path, compat_console_{input,output}_endpoint and Mvdm{Get,Set}ConsoleMode call mode_client then private handle_kind then A provider and CompareObjectHandles. Previously mode_client and the outer operation repeatedly called public ntvdm_console_handle_kind then A, including a fresh context lookup each time. Same maximum selection-to-provider depth of four functions, excluding Win32. The independent public kind query in GetFileType, command_process.c:58 and mvdm_command_launch_request.c:48 now delegates to the same private function. This adds a source-level wrapper there, no duplicate checks. Native handles still require GetConsoleMode, then GetNumberOfConsoleInputEvents or GetConsoleScreenBufferInfo as appropriate. A missing provider or unrelated identity cannot claim a role. Non-console and wrong-direction fallbacks still invoke native APIs. No lifetime extension or concurrent close guarantee. input_tagged remains unchanged.
* Production file 863 to 867 lines (+22/-18), selected function bodies 62 to 66. Lexical if, ternary, && and || tokens excluding comments 25 to 23. Mirrors and A delta zero. Test +11/-3. test/integration/native-console/console_client_test.c:445 via worker units 561/569 checks alias after close, input/output direction, no sequence advance for unrelated handles, detach and rebind of the same alias, GET and SET. The fixture already checks NUL, native directions and native mode values. No test-only production code.
* Private probe.py extracts the exact methods, instruments provider/context/compare counts, uses real kernelbase comparisons with duplicated event handles, stubs endpoint lookup and mode exchange, x86 MSVC /MT /O2. Three alternating sets of 20,000 calls per case in times.txt, median microseconds per call. Valid output alias classification contexts/provider/compare 3/2/4 to 1/1/2, 22.8404 to 11.5682. Rejected output alias on input 4/3/6 to 1/1/2, 33.6492 to 11.1472. GET mode output alias 4/3/6 to 1/1/2, 33.0523 to 10.8974. This measures the instrumented boundary in the sandbox only. No end-to-end speed inference, no shared builds, no independent product run. git diff --check passed on both files.

## T506 component boundary review, C1 and C2

Baseline e5c32433d (T505). No shared input was changed by this review. Independent build inputs and evidence live under build/t506-c. A20 candidate prepared for the delivery owner.

### Method and scope

scan.py reads production build.ninja, resolves generated object copy aliases and static library membership, and inspects compiler-recorded headers via Ninja -t deps, COFF external references and definitions, and final MAP providers. inputs.csv records 1,116 image/object occurrences in 13 products, including archive members. Generated C-VID fragments belong to the selected C2 implementation, base_vdm_config.c to the C1 vdm.c projection, MIDL stubs to D, wowit.c to the original C2 generator, and entry/alias templates to F. See worker/source-groups.cmake, OriginalVdmConfig.cmake and wow32/CMakeLists.txt. Count includes by translation unit and image, not by textual include line. Includes include forced and transitive headers. scan.log's question-mark subtotal precedes generated owner classification, use inputs.csv for ownership. Rows in edges.csv have image, caller layer/source, provider layer/source, external symbol and provider selected in the map (1/0). This matching shows retained providers, not frequency or every callsite's reachability. The /GL bodies physical_mapping.obj, host_context.obj and ccpusas4.obj have no ordinary COFF table in this check. Their map and source checks remain separate. No inference of absent runtime callbacks from missing static references.

| Direction | Compiler include occurrences | Unique input/header names | COFF references to mapped providers | Distinct symbol spellings |
| --- | ---: | ---: | ---: | ---: |
| C1 to B | 1756 | 54/98 | 311 | 169 |
| C2 to B | 4063 | 459/104 | 530 | 333 |
| C2 to C1 | 4654 | 461/52 | 23 | 16 |
| D to C1 | 408 | 20/14 | 4 | 4 |
| D to C2 | 0 | 0/0 | 0 | 0 |
| F to C1 | 539 | 44/40 | 100 | 95 |
| F to C2 | 98 | 1/98 | 120 | 118 |

No B translation unit includes C headers. Five B to C2 symbols in wow_ole_descriptor.c are the WOW public APIs in wow32.def lines 17 and 24-27. The descriptor converts guest pointer ranges and releases the appropriate GlobalLock or allocation on failure and success. Public API calls do not license B to import private layouts. Only C1 to C2 external here is hmodWOW32 in editec.c, aliased by wow_edit_menu_bindings.h. It is a resource identifier set by WOW32 process attach for the module containing the original EDIT menu, recorded in non-mvdm/README.md lines 912-917. It cannot be replaced with USER32's class module or a new callback just to change the count. Ensure the resource owner remains accounted as a named-image binding.

### Production paths and necessity

* F launcher calls the C1 BaseCheckForVDM, BaseCheckVDM, BaseCreateVDMEnvironment and BaseDestroyVDMEnvironment pair. NTSRV worker_registry.c:659 initializes the VDM configuration. C1 srvvdm.c owns original records and lookup. No other worker should repeat its configuration or lifetime policy. C1 to B includes OpenNtBaseGetVDMKeyword, OpenNtBaseVdmImageEnd and handle/request identity. Stale archive members from another image do not justify deleting these from the service.
* D base_rpc_client_launch.c:10-11 includes basemsg/basevdm. The apparent four D to C1 links are two names in x86 and x64 spelling. NtvdmBaseConnectExecution installs BaseDecodeVdmRequest and BaseReadVdmCommandState only after connection. C1 vdm.c:42/93 understands CSR layout, length, operation and request flags. B base_dispatch.c:36/63 calls the typed callbacks, retains one duplicate wait handle on Get, transfers ownership at Exit, closes a redundant duplicate, and resets on unbind via base_rpc_client_launch.c:29. D vdm_payload.c owns a distinct transport boundary, reconstructing lengths and offsets because the original pointers cannot travel to a different process. Removing a copy by passing process addresses or moving layouts into B would break that contract. Permanent checks include original_server_lifecycle.c, broker payload and worker wait tests.
* C2 DOS cmdexec/cmdmisc, host config, nt_msscs, nt_event and nt_reset call the original C1 GetNextVDMCommand, SetVDMCurrentDirectories and ExitVDM. The three /GL members retain CPU wrapping/mapping and thread-local host state. No independent CPU memory implementation was introduced. The original C2 guest physical map, C1 VDM service and B host context each have different state ownership.
* C2 vdmredir/vrnetapi.c consumes ten mapped C1 functions including XsNetServerEnum2, XsNetServiceControl and NetpCopyWStrToStr. B local_rap and remote_browser handle the downlevel packing and unavailable browser API. Preserve lengths, OEM conversion and caller-directed status translation. T501 S9 redirector contracts cover these. F mvdm_redirector_dll_entry.c delegates VrDllInitialize.
* WOW C1 and C2 both use B task lifecycle, EDIT call ownership and registration. T505 retired the unused brush, monitor and ANSI LoadMenu chains. Keep ECGetControlBrush and FillWindow and the actual LoadMenuW route. wkman.c:6527/6544 passes uninitialized DEVMODEA to EnumDisplaySettingsA. ntcftxt.h:355-387 initializes dmDriverExtra and the XP dmSize and calls current USER32 ExA, as confirmed by wow32.dll.imports. Removing the initialization without proving the modern API accepts the uninitialized input is unwarranted. The unrelated HKL and code page static cache pair at ntcftxt.h:347-348 has no use, no final map entries and is independently removable (unused-kbd.diff).
* Per-image *.imports from dumpbin document static PE edges. WOW32, VDMREDIR, NTVDMD, VJOY and VCDEX import ntvdm.exe, the others do not import a second product in this set. VJOY vjoy.c calls VDDInstallIOHook at ordinal 57. dbgdll calls VdmMapFlat at 282. These come from generated/ntvdm-wow32-provider.def and require the original named image. Static imports exclude dynamic registration, load and launch. The incidental x64 hook/run16.exe copy differs from the current launcher. Use launcher/run16.exe and its identical worker stage, never the hook tree copy.

### Correction and cost

A20 wrappers were duplicate providers. dups.csv records candidates, not actual duplicate calls. Original xmsa20.c:15-17 declares three cdecl names. accessfn.c:1317-1332 already provides all three through the original SAS vector initialized in sasCdef.c:85-87 with ccpusas4.c:450-465. IBOOL is int at host/inc/insignia.h:58. The wrap query returns a comparison. F mvdm_a20.c's extra !=0 was not selected. All 87 existing x86 maps with the queried external selected accessfn. The CCPU fixture itself already includes sas.h whose selected sas4gen.h lines 133-138 map these spellings to CCPU. No macro, alias, header injection or new binding needed.

a20.diff removes five files' content by +2/-47 lines, including deletion of the 25-line owner and 17-line header, one compiler input, two archive inclusions, a stale fixture header and README row. C1/C2 mirror delta zero. Three false-positive raw C2 to F candidate references disappear. Live C2 to F edges were zero and remain zero. The actual XMS path keeps two calls from XMS through accessfn to CCPU, no added allocation, copy, wait, condition or failure path. dups.csv shows no further analogous cross-layer selected duplicate for video or mouse. softpc_xt_storage.c supplies the only common _verbose definition to support/main.c. Map <common> attribution cannot disprove storage ownership. dlgmgrc.c's double-underscore exports are real, including __GetNextDlgGroupItem@12. Do not delete files based on dead.csv, a coarse filter.

Private a20.py run r1 compiled all three consumers of the fixture (bounded execution, bit matrix, option ROM), regenerated two local archives and relinked NTVDM and the high linear page fixture. r1/cpu.log exit 0, 13,824 conditional transfers and zero failures, SAS and lease checks, HIGH_LINEAR_PAGE_BOUNDARY_OK. The private NTVDM and existing product have identical 2,350,592 byte length, identical six wrapping entry RVAs and identical .text SHA256 fab0873702b7507675dacc256b6e5980fa71b6f3a4a663772d4be55342692bc1. Private libraries built with absolute member paths differ in size from normal archived names. No library size or throughput gain is inferred. r1/*.json records command lines and build timings. Normal coordinated delivery must check registered CPU, XMS, WOW and product gates and costs with its own paths. This review ran no product.

Large from B t506s1a passed 826 unit runs and 44 gates,
including Console-17 and Window-17. Dual publication verified.
Product / addons / stage / publish / test in seconds: 63s / 30s / 10s / 6s / 574s.
Package manifest SHA256 cdf1fe1e3f53f119f9255ab16bbc34b951dbfbb9b80adbbac78daa9d8b96332f.

## P2 disposition

Applied the A20 retirement above and dropped both ANSI cached keyboard
statics in ntcftxt.h. They have no readers or writers in the selected
subset. Keep the adjacent ANSI display-settings conversion for WOW.
Source -46 lines of C and headers, two files removed, build list +2/-3,
one README row and one fixture include removed. Three unused leaf functions
each had CC 1, no decisions, no cleanup, no allocations and no waits.
The fixture retains sas.h and the real address-wrap semantics. No live
call depth changes. No test or expected value removed. No substitute code.
Across 13 images the file total stayed 5,843,968 bytes. No per-image
change in file, text, rdata or data sizes. No working-set claim.

Reran inventory-host-mirror-diffs with T504 m2 as the exclusion reference
at 5a4c5abc1. Zero unresolved. C1 201/980 and C2 2706/7122 unchanged,
1746 guest files identical. The ntcftxt.h subset still has one charged
point, two lines. B 411/39575/1722172 unchanged. C1 196/54224/1765132,
down four lines and 85 bytes from P1. Counts omit README files.

Large from C1 t506p2a passed 607 unit runs and 43 gates,
including Console-17 and Window-17. Dual publication verified.
Product / addons / stage / publish / test in seconds: 49s / 27s / 9s / 6s / 706s.
Package manifest SHA256 a7ea209db11d592ccd93b7695133aca34dfaf3441b52171f4fa7888ff3de5d2a.
