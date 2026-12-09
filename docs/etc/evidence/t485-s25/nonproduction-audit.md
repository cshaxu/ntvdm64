# T485 S25 non-production XP contract audit

The owner reopened S25 after P25. The frozen DIR order covers 1,902 tracked
inputs at `e88c90e96`: 1,565 test files, 288 tool files, 48 add-on files and
one CI workflow. The [inventory](nonproduction-inputs.csv) is the status
authority. A source-reviewed row records its entry, dependency and contract;
runtime or retirement evidence is recorded separately. It does not inherit
general Full coverage simply because it is near an active test.

## P26 confirmed defects

- `Verify-CommandExitStatus.ps1` treats observer timeout as failed delivery,
  reports the deadline and scripted-input state, and compares exit codes only
  after `result=exited`. Replay of the P25 `Window-17/missing` report returned
  the 20-second timeout and failed input, rather than decimal `1397769044`.
  That earlier interaction's underlying input failure remains unattributed.
- The same gate selects the COMMAND banner from the selected package's
  `COMMAND.COM` SHA-256 and the existing XP media manifest. The exact retained
  legacy comparison image has a separate known identity. Unknown binaries
  are rejected early. The actual isolated XP `empty` case passed with no XP
  switch. The report classifier replay and package identity checks passed.
  Both Console and Window subsequently passed their 17 cases with automatic
  media selection.
- `win95_start_menu_template_test.ps1` depended on the retired menu producer.
  Current Win95 Launch preserves both original prompt PIFs. The launch profile
  and install/uninstall roundtrip now assert their byte preservation. Tests use
  the actual released PIF/INI tools and the actual APPLY/UNAPPLY scripts.
- `verify-win101-product-regression.ps1` was an uncalled wrapper around the
  common Full suite. It selected historical run directories and a developer's
  private Node path, and had no Win1.01-specific assertions. The current Full
  runner remains the common entry, while Win1.01 keeps its dedicated setup and
  guest mouse checks.
- [Old DEM and COMMAND fixtures](nonprod-dem-command-fixtures.md) lists all
  25 removals, current comparison evidence and remaining semantic gaps. The
  active DEM fixture tests the XP dispatch table from the actual `demdisp.obj`
  and passed 119 assertions. Its fixture-only link uses the required OLE API.
- [Add-on and workflow review](nonprod-addon-workflow.md) records all 49 files,
  current consumers and targeted released-binary checks. CI now fetches the
  parent needed by its whitespace check; local shallow clones verified the
  failure at depth one and the fix at depth two.

## Installer verification

Win1.01 and Win2.03 ran the current setup fixture through APPLY, orchestration,
UNAPPLY and backup-conflict refusal. Win3.0 and Win3.1 ran their media-roundtrip
tests against copies of approved original media, including repeated apply and
exact restoration. Win95 used originals isolated from the installed recovery
copies, passed APPLY and UNAPPLY, and preserved both PIFs and the kernel backup.
Its separate malformed-input rollback and prepared-copy uninstall tests passed.
These are installer and profile checks, not fresh graphical setup sessions.

## P26 delivery evidence

[P26 results](p26-result.json) bind the rerun COMMAND gates and original-object
DEM fixture to the published P25 runtime. The 26 deployed/repository hashes
still match and the other 31 Full gates retain their unchanged P25 evidence.
P26 changes test, tool and documentation inputs only. The inventoried 307
rows include leads awaiting disposition as well as verified results; 1,595
remain to be reviewed. The S25 non-production closure is still open.

## P27 clean-input checks

The historical-path sweep found 16 affected scripts at the P25 baseline.
The removed Win1.01 Full wrapper, deployed smoke wrapper and ten-image
publisher have no current caller. Common Full and the coherent 13-image
publication procedures cover their current contracts. The separate Win1.01
image-replay script now accepts explicit installation source, runtime, image
proof and SETVER paths. A synthetic image/proof replay verified staging with
absolute inputs. Historical runtime evidence remains in the T435 record.

The Win16 directory probe now accepts a current window observer when optional
diagnostics are selected. An isolated live guest run verified the Windows,
system and kernel directory APIs. Five extractors under `test/integration/observation/historical`
already take a historical source root. Four other scripts use the old names
only for generated output (frontend library, guest memory lease, PM entry and
WOW task lifecycle). The late Console probe also writes a historically named
trace under a caller-owned run. The worker-boundary benchmark's legacy package
is a named comparison input; Full does not depend on it.

Full now gets G7.COM from `build-fixtures.cmd x86 guest-command` when an
explicit build artifact is absent. The COMMAND gate compares the supplied
bytes before copying, avoiding the old sequence that wrote the expected
program over its own input and then compared the rewritten file. Both 17-case
gates passed with the default build, including a genuine guest exit 7. A
corrupted G7 input was rejected and retained unchanged.

The x86 and x64 system fixture groups pass. The `VDM_TIB` and detailed CLI
layout checks remain selected on x86; the portable unavailable-service and
untouched-data checks ran on both hosts. The native I/O fixture now exercises
the missing-file status in both builds. The reconnected WOW brush fixture
checks rollback against the actual current provider.

[Broker and package checks](nonprod-broker-package.md) exercised the canonical
13-member manifest, bad-member and wrong-identity refusals, independent NTSRV
endpoints, concurrent XP COMMAND exits, and no cross-package fallthrough.

SFTCON now builds its authored probe through the existing guest fixture target
and stages the released drivers in an independent package. The separate DOS
controls produced `SFT.OK` phase6 and `SFT.BAD` phase1 with normal exit0.
The current Win3.1 standard and enhanced profiles use the existing owned-copy
desktop gate, and both passed with the supplied O:/W31 as the read-only
source. The runner uses the current original guest rather than a historical
patched-kernel specimen.

[P27 results](p27-result.json) register 631 reviewed inputs across P26/P27,
including 44 retirements and 27 verified repairs. Another 1,271 rows await
review. Reviewed rows with outstanding evidence retain their individual status.

## P28 live probes and gap order

Both COMMAND exit tests share the package-media classifier. Isolated XP
root-carrier controls passed direct exit0 and three exit23 chains, including
both nested COMMAND step orders. Explicit XP and sealed legacy inputs, unknown
media refusal and the default XP `empty` case were checked. All three WOW
guest probes passed with the current built observer. The live VDD check built
its logon-environment prerequisite and observed the XP export, real debugger
writeback, register roundtrip and successful MEM exit.

The Win30 and Win31 setup profile fixtures now cover the remaining launch
assertions of the retired separate standard/enhanced profile script. Both
fixture profiles passed. The [retired executor audit](nonprod-retired-executor-fixtures.md)
records 35 additional test-only removals and current retained coverage.

The Win95 boot-logo gate now uses a copied guest install and fresh physical
runtime. Enabled, missing, invalid and disabled all passed and reached the
desktop. Enabled matched the expected pixels, recorded five DAC phases and
22 stable handoff samples. The four observers exited0, with Win95's existing
exit1 boundary. All1,177 original files matched their hashes in each run;
each owned copy and runtime stage was removed. An explicit native layout
and current symbol map remain test inputs for the exact diagnostic capture.

[P28 results](p28-result.json) record 1,315/1,902 baseline rows, 587 awaiting
review, and the new authored Win95 shell fixture. Distinct test and wrapper
changes were verified on the existing P25 product package. The subsequent
repair order resumes at DIR46, the detached WOW bitmap chain fixture.

## P29 source census and ordered repairs

The [P29 receipt](p29-result.json) records source review for all 1,902 frozen
entries. Runtime, retirement and pending findings retain separate statuses.
The numbers cover the original scope; the authored P28 Win95 shell probe is
tracked separately in its receipt.

DIR46 rejoins the existing WOW bitmap suite. The real XP thunk and GDI
provider converted 98,304 bytes, produced the two expected pixels, rejected
the invalid DIB and left GDI counts balanced. The original resource-call,
binding, failure and registration checks passed.

DIR59, DIR60 and DIR61 retired obsolete standalone tests after implementing
the applicable assertions in their current class-client, class-lifetime and
menu-cleanup fixtures. The native gates verified the original class flags,
module selection, captured name/menu ownership and eligible class resource
cleanup across native failure and retry. The next pending repair is DIR77.

## P30 ordered WOW control and dialog fixtures

[P30](p30-result.json) resolves five more primary rows in frozen order. DIR77
moves all 11 original border assertions into the maintained dialog-navigation
fixture. DIR80 uses the selected native window provider for ANSI and Unicode
dispatch, nonclient hit testing, rejection and error preservation.

DIR97 retires the detached NT4 dialog lifecycle witness. The maintained dialog
lifecycle case passes three initializations, two terminal cases, nested and
exception callbacks, and rejected reentry after retirement. DIR100 tests the
current guarded ANSI title, both creator encodings, and silent native focus
reset. It uses the XP title producer to construct a valid counted string and
reuses the original-modal test's private-desktop child-process ownership so
native auxiliary threads exit before the parent closes the desktop. DIR104
links the original XP template reader and client entry from `clres.c` and
checks record spans, malformed input, version and flags.

The 1,902-file census now records 85 retirements and 54 verified repairs.
All 26 recorded publication hashes matched. Targeted checks exercise the
changed test paths. P25 remains the prior Full result for that product
payload. The next pending repair is DIR112.

## P31 current EDIT and native drawing tests

[P31](p31-result.json) retires the mock-only DIR112 menu fixture and the
detached DIR113 aggregate. The maintained fixtures now check real counted
ANSI and Unicode text, CPD lifetime, style, timers and the EDIT environment
snapshot. DIR117 joins the native-control target with real viewport pixels,
clipping, brush fallback and destruction during callback.

DIR114's maintained native-creation case passes title refresh, concurrent
snapshot reads, retained text after destruction and native MDI child-ID
refresh. The old source remains listed for the distinct terminal dispatch
and explicit source-projection assertions. Evidence for those assertions
is still required for a complete disposition.

The inventory now records 87 retirements and 58 verified repairs, with
1,902 source entries reviewed. The published product payload remains
unchanged and all 26 recorded publication hashes match. This batch ran
affected non-production test targets.

## P32 current thread and menu tests

[P32](p32-result.json) resolves DIR124,134,140,146,147. The maintained
x86 CCPU lifecycle test now checks natural WINAPI return, exact exit status
and the linked WOW session owner, alongside its original explicit exits.
The private-desktop menu-resource case checks native full and short submenu
identities, immediate index selection and invalid or detached menus.
Both replacement cases passed, and their detached predecessors were removed.
The three other retired files characterized native USER behavior without a
current build or runtime consumer. Their historical evidence remains indexed.

The frozen inventory remains 1,902 reviewed files, with 92 retirements
and 61 verified repairs. All 26 publication hashes match the same tested
product payload. The DIR114 follow-up remains open alongside DIR148/149.

## P33 terminal state, observed child metadata and bitmap formats

[P33](p33-result.json) completes DIR114 and DIR149. Native creation now checks
the retained terminal state of real EDIT, ComboBox and ListBox controls.
Graph snapshot verifies the observer's exact child ID and explicit zero
module, atomic rollback, and preservation of the native ID and parent. The
retired fixture's standalone per-window refresh has no current caller.

The maintained bitmap suite uses the selected XP `CopyDibHdr` and real GDI
to verify INFO, CORE and legacy forms, correct pixels, invalid input,
allocation rollback and existing ownership checks. The detached bitmap
header fixture is retired. DIR148's unowned-native class rejection passes;
the guest thunk round-trip still requires direct evidence.

The 1,902-file inventory records 94 retirements and 63 verified repairs.
Both publication locations still match all 26 recorded hashes. This
test-only batch ran the affected private-desktop and bitmap suites.

## P34 current class lookup, procedure and probe checks

[P34](p34-result.json) closes DIR148,151–153,155,159. The current class
procedure compares the owned class metadata request against direct native
USER. Both reject with error 87 on this host and preserve the 16-byte
allocation. Both actual XP thunk predecessor slots pass restoration.
Class-client and class-query verify the selected class fallback lists,
owning links, actual string capture and nested class-word scope.

The original native creation unwind passed its restoration and retry
checks. The unchanged live dialog lifecycle evidence still applies to
DIR155, where the obsolete fixture's NT4-only entry is disconnected.
The existing WOW capture target now links the selected original XP
`ProbeForRead` and passes alignment, range and owned-page assertions
alongside its own current capture suite.

The 1,902-file ledger records 99 retirements and 67 verified repairs.
All 26 published product hashes still match. This test-only batch ran
the affected x86 cases. The next group begins at DIR160.

## P35 current dispatch, lease and process retirement checks

[P35](p35-result.json) completes nine dispositions. DIR160–162 preserve the
current original subclass, raw nested dispatch and ordinary WndProc contracts.
DIR165 combines the relevant lease refusal, cleared view and retry checks
in the active x86 and x64 case. DIR172 is the unchanged provider used by
the passing process-retirement fixture. DIR181–184 retire detached
historical witnesses after confirming their frozen identities and absence
from maintained builds and runners.

The 1,902-file inventory records 107 retirements and 71 verified repairs.
The summary of pending, broken, unsafe, stale and blocked statuses is
116 entries. A further 91 entries carry other explicitly open repair,
portability, detached or manual-review statuses. These counts describe
inventory dispositions; they do not claim runtime coverage of every
source-reviewed entry. The next group starts at DIR187.

Both locations still match all 26 published product hashes. The new
test-only changes passed their selected x86 or x64 targets.

## P36 current window owners, create order and cross-process refusal

[P36](p36-result.json) retires three detached fixtures. Menu cleanup proves
the same HWND remains live with its retained class after the original native
procedure gives way to DefWindowProc. Native creation proves early minmax
delivery alongside nested, veto and retirement cases. Graph snapshot checks
foreign window refusal for the full HWND and two short forms, successful
owned native paint and unchanged foreign property read by its owner process.
The related native-foreign and process-retirement cases also pass.

The 1,902-file ledger records 110 retirements and 71 verified repairs.
All 26 published product hashes match the existing package. The next group
starts at DIR197.

## P37 final borrowing, x86 ABI and native Console references

[P37](p37-result.json) completes DIR197–199,226,230–232. The current window
borrow cases prove backing stays readable through the final reference in
ordinary and exceptional returns. The x86 mixed calling-convention target
links the current lease code and observes zero stack delta and exact
provider counts. Its portable companion also passes.

The two original native Console reference sources are now selected by
`native-payload-probes`. An opt-in runner uses the existing owned private
desktop and Console observer. The actual prepend produced A,B,C and the
actual inheritance case passed five modes, including helper death 99 with
child Console I/O and completion 37. An earlier restricted-token desktop
preflight failed before any native probe ran. The two disconnected engine
files are retired.

The 1,902-file ledger records 114 retirements and 74 verified repairs.
All 26 published hash checks still match. The next ordered group starts at
DIR246.

## P38 hidden Console, original parent TDB and module identity

[P38](p38-result.json) completes seven dispositions. The native Console
reference proves the same no-window child can round-trip Console I/O and
create its own visible GUI on the private desktop. The selected x86
mixed-ABI test now links the current original TDB parent reader and checks
its exact errors and six acquisitions/five releases; the existing stack
and portable lease checks also pass.

The existing package-identity harness now proves that a DLL loaded by an
external fixture executable chooses the DLL's own stamped package. It
checks two independent package identities, rejects a mixed module package,
and also passes the legacy direct executable cases. Five disconnected
fixture sources are retired, including the narrower original TDB mock.

The 1,902-file ledger records 119 retirements and 77 verified repairs.
All 26 published hash checks match. The next ordered group starts at DIR279.

## P39 broker receipts, frontend witnesses and tool cases

[P39](p39-result.json) completes six dispositions. The original BaseSrv
fixture and isolated real NTSRV both verify shared receipts and pipe EOF.
The original lifecycle executable passes in a short build-owned media
directory; a deep evidence path failed a later BaseCheckVDM check. The
real broker also verifies wrong generations and roles, repeated revocation
and normal disconnect. Both disconnected service test sources are retired.

The existing frontend verifier passes channel, service and video on x86
and x64, and the snapshot grammar check passes. The GRP test now verifies
the WINFILE item at its actual source index, including tagged and tagless
outputs. The unchanged SOL Options producer and real modal result remain
valid for the current app probe build helper.

The 1,902-file ledger records 121 retirements and 80 verified repairs.
All 26 published hashes match. The next ordered group starts at DIR352.

## P40 authored KRNLEXEC and release tool verification

[P40](p40-result.json) completes eleven dispositions through DIR370. The
current fixture graph builds both authored KRNLEXEC test inputs. The real
driver-on case passes three EXECs returning 0x2A, flag consumption and the
missing-file check. The no-driver case exits 1 at the statistics query,
before attempting EXEC. Independently stamped stages were removed and
all 98 sealed source package files retained their hashes. The explicit
Unicorn input case passes 26 recorded checks with simulated DOS services.
The Windows hook-count probe stays historical with its exact old receipt.

Matching input, tool and log hashes support the LNK, PATCH95, PIF/HASH, PIF
root and SZDD results. The earlier real SFTCON positive and negative runs
apply to the unchanged authored source, release driver and runner.

The packet changes only isolated test entry points and adds two opt-in
fixture outputs to the guest-api graph. Existing Full gate entries and
their selected inputs are unchanged by P40; the published package still
matches 26 hashes. The 1,902-file ledger records 121 retirements and 82
verified repairs. The next ordered group starts at DIR371.

## P41 application search, CPU controls, input and RPC waits

[P41](p41-result.json) completes seven dispositions. The current native
probe builds in the maintained graph and Run16 search passes seventeen
cases, including Unicode PATH and explicit no-fallback rejection. The
opposite-policy comparator is retired and its historical Git object kept
in the original record.

ALU, SignFlags and Transfer use six separate package identities and pass
their positive and deliberately changed-reference controls. All six
stages were removed. The ten other SignFlags-script selectors keep their
existing behavior and were not rerun in this packet. The current native
input driver passes real input and missing-prompt rejection. All five
current real RPC waits pass on independently stamped stages.

The sealed XP source retains its 98 file hashes and all 26 published hash
checks match. The 1,902-file ledger records 122 retirements and 86 verified
repairs. The next ordered group starts at DIR381.

## P42 Console ownership and DOS fixture verification

[P42](p42-result.json) verifies seven dispositions. CAF self-delete,
natural exit and externally managed close pass. The Console close tests
pass their three return controls and 30 service modes. Repeated source
handoff and the separate Window-close control pass for CMD and COMMAND.COM
with the designated terminal observer.

FCB enumeration, three directory pressure cases, four Direct trace modes
and the DLC unavailable-provider result pass with independently scoped
XP stages. All 26 published hashes still match the P25 package.
The 1,902-file ledger records 122 retirements and 92 verified repairs.
DIR384 stopped at the first guest stage. DIR390 observed authenticated close
and parent echo for COMMAND, but the observer target returned 1067. The
candidate changes for both items remain outside this delivery.

## P43 continuous chain, managed CAF and DOS media controls

[P43](p43-result.json) closes DIR384 and DIR390, which remained open in P42.
The continuous chain verifies all sixteen checkpoints, stable frontend and
worker identities, original DOS parent restoration and a final authenticated
empty snapshot on the same broker. Its first failures came from the old
fixture path layout and snapshot schema. The final empty response contains
no epoch row, so the oracle pins the exact broker process across that query.

Both managed CAF variants pass. The parser accepts CRLF on the helper's
success marker and requires the observed target to have exited. The raw
1067 belongs to the outer CMD; the management helper and test return zero.
DIR391 passes SHARE and both ANSI cases, including XP ANSI cursor placement.
All 26 published hashes still match.

## P44 DOS observation and execution fixtures

[P44](p44-result.json) handles the next DOS group through DIR399. DIR398
keeps its existing P25 KEYB TSR result. The frame tests share the diagnostic
package preparation and use separately stamped runtimes. XP COMMAND and EDIT
pass both idle paths. The three mouse cases compare ordered payloads from
actual Window frames and, for the route case, the frontend's sink acknowledgement.

The native continuation tests require the actual GUI marker, child exit codes
7 and 99, and post-child MEM as applicable. The DOS observation matrix verifies
eight cases, including separate DOSONLY profiles, PSP reuse, and the TSR return
boundary. The DOS/WOW isolation test pins both original identities and proves
that the same DOS worker and frontend survive the loss of the WOW worker.

DIR392 now retains the copied startup devices. The old fixture overwrote
CONFIG.NT, dropped KRNLEXEC and SFTCON, and stopped with an unsupported
DOS version before guest startup. With the corrected profile both DOSONLY
cases capture A/B creation and termination. They reproduce the previously
reported observer mismatch, and DOSONLY=0 retires the wrong Run16 waiter.
The final host signal uses a DOS 8.3 name. The Windows shutdown timeout
still occurs and remains an open diagnostic result.

## P45 DPMI handle return and native fixture restoration

[P45](p45-result.json) verifies DIR400–405. The original XP host installed a
watchpoint with carry clear and returned the address high word in BX. The
next call used BX as a slot index and rejected it. WATCH on P25 reached
explicit removal after actual scalar, read-modify-write and REP MOVSB hits.
Both LIFE runs independently returned the input BX of 7FF0h. On P45 the
single success-path write supplies the selected slot. WATCH and both LIFE
cases pass. The old status-query behavior and same-worker implicit debug
handle cleanup are outside those assertions.

The final package also passes all four INT 21h cases, four allocation exits
with restored DPMI capacity, and DOS4GW with visible NESticle menu pixels and
Escape hide/restore. Both publication targets match all 13 manifest hashes.
Forced DOS, cold startup, and frontend lifetime retain their 9/12/8 passes
from the pinned P25 package. Those test receipts retain their package
identities. DIR406–408 already carry their verified Full evidence.

## P46 transport, mixed batch and native startup

[P46](p46-result.json) covers DIR409 through DIR422, including existing
verification evidence for the unchanged Full gates in that interval. The
restoration and transport fixtures check their actual per-family inputs.
P45 passes the six guest transitions with the authored out-of-range vector
20h and all four native caller/target width pairs with both hook DLLs absent.
The original 11h rejection assertion does not hold for the shipped XP DOSX.

The mixed BAT matrix passes 22 cases. The monitor closes only the chosen
DOS tree, and the detached GUI rejects monitor close before it returns 37
on its own signal. INT 33h checksum and cookie cases pass. Both host CMD
widths pass 22 total hook chain cases including a real Minesweeper window.
All three host-root routes ignore the misleading inherited NTVDM root.

DIR419 retains the existing strict concurrent native output assertion.
The real P45 run shows the output at the native write and loses it at the
final capture after DOS returns. The known
[product investigation](../../../states/TODO.md) remains open.

The owner corrected the Full cadence while P46 was in progress. Only ten
distinct modified production code files or S closure now trigger Full.
The early P46 Full stopped before Win95 because an independent worktree
owned the fixed q95 path. The resumed Full was canceled and its temporary
paths were cleaned. Desktop and audio verifiers now use fresh short probe
paths. Win95 keeps the source path length required for hive relocation.
The targeted Win95 fullscreen roundtrip and Win31 WAV at 500 and 1000 Hz
both pass with separate copies. P46 has no production changes and acceptance
uses targeted verification.

## P47 native, DOS input and isolated configuration tests

[P47](p47-result.json) covers the actionable DIR423–448 entries. Both
native widths and cross-width reentry pass. Physical Console and CAF
NTMON both accept Escape and exit normally. Native redirection and all
eight root-console cases pass, so the uncalled RPC-startup test retires
after its output, exit and natural retirement contract is reproduced.

The Caps mismatch is rejected before Enter and the ordinary Window input
works. Both actual XP DOS control events are followed by VER and MEM.
The two VDD entries share one maintained runner. It proves normal
callbacks and real worker-loss recovery, with BOP lifecycle validated
by the existing standalone case. CPUEnv validates MEM and reader traces
with and without the isolated configuration. P45 publication is unchanged.

## P48 XP COMMAND typeahead

[P48](p48-result.json) verifies DIR455. The wrapper removes disabled
observer flags instead of leaving empty values. The observer uses blank
prefill for these cases and retains the original short history dimensions.
Both Console and CAF Window pass both nested DOS and DOS/native controls,
with exact echo, actual MEM output, zero milestone waits and exit 1.

## P49 standalone frame delivery

[P49](p49-result.json) verifies DIR458 on stock P45 and a separate scope
with the test receiver. Stock P45 displays the guest graphics return
marker and exits 0. The test receiver records the exact 640×400 frame,
both palette entries, and the subsequent text frame. It observes after the
current standalone commit, which bypassed the old batch-only probe.

## P50 independent Win95 diagnostics

[P50](p50-result.json) uses independent short Windows installation copies
and the P45 release. The final Paging Off and On pair passes the six sizes,
OLE32, Notepad and self-child controls. The first Off failure at 512 KiB
and the self-child is retained. The cause of the first result is unconfirmed.

The merged runner also confirms real Notepad, Paint and WordPad windows,
normal close, and the original ACP936 link. DIR481 still fails its complete
menu gate. The host copy contains links in the Programs tree, while the
guest records two entries and no links. The cause is unconfirmed.

DIR523 retires the comparator for the removed derived-media producer.
Historical hashes remain indexed. DIR529 retains the current prepared
WIN.PIF route. Targeted P45 runs reach the Win31 standard, Win31 enhanced
and Win95 desktops. Both Win31 modes exit normally and Win95 retains the
documented exit 1 boundary.

## P51 detached DOS fixtures and Win95 launch profiles

[P51](p51-result.json) retires eight fixtures whose old providers and build
edges are gone. The XP BIOS and command providers retain their direct
selectors. Current command capture passes 167 assertions, and actual DOS
observation still covers parent/PSP, exit, exclusions, reuse and TSR. The
OEM fixture now opens the non-ASCII file again and reads the exact bytes.

Both KVM fixtures remain active CMake tests and pass on private desktops.
All four Win95 launch configurations pass with short owned paths, along
with recovery and existing-file refusal. The prior repository-long path
failed PIF generation. DIR481 stays open after 22 links on a second
uninstrumented run and 30 links under added observation. Both copies came
from the same host installation, which remained unchanged.

## P52 existing XP shadow and VM tests

[P52](p52-result.json) connects the preserved registry cases to the current
VDD and original-reader test entries. The real P45 scopes verify memory,
IRQ and DMA callbacks, worker termination and multiline fixture loading.
The BootDir cases verify actual reader outcomes, while CPUEnv and WOW size
cover malformed input and MEM continuation. The old size 16384 fails
startup after a successful read. XP expects MiB, and size 16 passes.

Three CMake files previously marked detached are actually registered by the
root build. Targeted command capture, VM text, notification, execution and
ingress all build and pass. The notification target needed the two missing
test bindings for its unbound Console case.

## P53 Console, mouse and guest DPMI fixtures

[P53](p53-result.json) moves the detached mouse queue assertions into the
current bridge test and wires two Console fixtures to their current owners.
All three exact targets pass. The existing keymouse test now takes a staged
launcher, working directory, guest command and report path explicitly. Its
live private-console case confirms the guest focus-record and input markers,
MEM continuation and COMMAND exit.

The DPMI fixture runner checks 16- and 32-bit descriptor behavior, the memory
info guard and repeated clients in one COMMAND. The debug fixture observes
five explicit releases and the separately established implicit exhaustion
case. The VCD serial fixture also verifies the original version and invalid
function outcome, so the detached VCD duplicate can be removed. The three
detached modal/launcher/watchdog utilities had no current runner.

The two added TSR cases retain the original resident witnesses and strict
exit check. In the live interactive parent, both fail at `S38_FAIL_TSR_LIFETIME`
and the observer times out. Protected selector retention and normal exit
remain unverified. DIR1048 and DIR1049 stay open.

The DIR648 path port leaves the behavioral gate open. Original and migrated
combined runs yield identical A and native-binding files, then time out before
the native-ready and B witnesses. Plain reuse captures generation 2 to 4 but
does not complete Windows exit. These are retained as failed observations.

## P54 mouse visibility and current diagnostics

[P54](p54-result.json) attaches the original authored visibility count and
Mode 13h cursor draw/restore probes to the current guest-api build and existing
INT33 test entry. The default checksum case and both new cases pass against
the P45 release, with the exact guest markers and natural launcher exit 0.
The graphics case verifies VGA memory; it is independent of the frontend
frame-publication check.

Three detached inputs are retired. The mapping workload recorder was used for
the historical T406 experiment. The worker timing wrapper's producer was
retired in T484. The isolated NT-transition benchmark references a provider
no longer present. Existing historical evidence stays indexed.

The command-client diagnostic remains selected in the worker build and links
against the actual frontend RPC and dispatch owners. The native acquisition
source check now verifies the six-event wait set, including Console-close
priority, and retains the 20ms output and event-driven input assertions.

## P55 XP WOW static and sealed-media checks

[P55](p55-result.json) points the client-view checks at their current owners
and resolves dumpbin and x86 system libraries from the selected environment.
The host export check finds 49 socket ordinals, 15 spool names and two
multimedia names. The callback ABI check now inspects the actual CMake
objects. Old flat object aliases could still contain the NT4 table. All 25
XP slots match, including the deliberately unbound scheduling slot. The real
dialog and window thunk objects reference the XP `W32Win16DlgProcEx@24`.

The USER and WINSPOOL readers verify sealed XP package inputs. WINSPOOL still
has the three known print thunk encodings and the ExtTextOut trap. The script
no longer stages the old image. The separate native CCPU handle-validator
case remains open because it loads an NT4 code offset and length.

## P56 graphics, caret and native fixture ownership

[P56](p56-result.json) removes the unused TICK_REPORT branch that wrote into
O:/WINNT. The paced video probe still publishes the expected pixels and palette
before returning to a text frame, and the immediate variant returns normally.
The current Win16 caret probe already has a real build and test entry. It
passes on the XP package, including six native checks and guest position (7,9).

The native colour probe now takes the host Editor and a fresh report path.
Both console profiles exit normally. Their foreground attribute counts and
all palette entries match the actual frame packer after COLORREF conversion.
Three detached files are retired. Current palette observers preserve cache and
GDI fallback evidence, and the maintained session and lease tests cover the
surviving lifecycle obligations of the removed singleton mapping registry.

Worker profiles 41, 42 and 45 now resolve includes from the configured checkout.
The paths substitute correctly for a directory with spaces. The exact broker
protocol, policy and package identity fixture targets also build and pass their
targeted checks. No product source or sealed image changed.

## P57 Console and redirector fixture consolidation

[P57](p57-result.json) retires the flat-root Console launcher. Its still-used
module and stack diagnostics now live in the standalone x86 thread snapshot,
which recorded modules, registers and a wait chain from a test-owned child.

The detached native mouse probe's record-order assertion now runs against a
real hidden Console queue. The separate frame test verifies the 80x50 bounds
and reports 133 passing checks. The obsolete redirector fixture's live checks
now use the current provider target. All 29 assertions pass, including the
two-way transfer and removal of the pipe association. The first isolated run
omitted the I/O lock normally set up by the guest loader. The final fixture
initializes that lock and does not simulate the pipe operations.

## P58 XP USER validation and Win95 enumeration evidence

[P58](p58-result.json) retires an NT4-only fixture that executed a 127-byte
inline USER validator at one fixed segment offset. The pinned XP USER image
contains neither that exact span nor its defining FS access. Actual XP USER
discovery passed on the isolated package. The native live/stale HWND control
passed 231 checks. Its product symbol check now includes the generated XP
WOWIT object that actually consumes the property and region APIs. The separate
CCPU high-linear mapping test still passes.

The Win95 probe now closes each search before opening another and resolves
links only after collecting paths. The strict menu case first found 30 links,
all valid. A fresh copy with the identical binary found 28 and reported
ERROR_INVALID_HANDLE (6). The three application canaries and the localized
link passed in both runs. The runner counts enumeration errors explicitly and
keeps both directory-coverage rows open.

## P59 investigation: remaining files are not five NT4 migration defects

The five open inventory rows represent three behavioral investigations.
None currently has evidence establishing an NT4-to-XP migration as its cause.
Source review remains 1902/1902; these observations close no additional rows.

| Rows | Established observation | Remaining question |
| --- | --- | --- |
| DIR481/1431 | Identical serialized Win95 enumeration probe passes once, then reports error 6 on a fresh copy. | Which provider invalidates the search, and whether the defect is in the test or product. |
| DIR648 | Original and relocated combined probes both stop before native-ready/B; plain reuse observes generations 2 through 4. | Combined native/reuse failure and normal Windows retirement. |
| DIR1048/1049 | A resident DOS child and its retention witness succeed; a following 32-bit DPMI client triggers a native worker access violation. | The incorrect state restoration and the separate COMMAND exit behavior. |

TSR diagnostics use the P45 package and authored DOS parents under
`build/t485-s25/p59`. They do not modify original guest media. The direct
EXEC parent records INT 21h/4Dh AX=0300: resident termination type 3 and
program status 0. The independent witness returns 0000 and checks the MCB;
the protected variant also validates its retained selector, limit and data.
This supersedes P53's lack of direct retention evidence, not its failed
end-to-end acceptance. It does not establish what COMMAND's ERRORLEVEL
should report at this boundary.

Controls in `tsr-diagnostic-summary.json` distinguish the failing sequence:
without a preceding TSR, two 32-bit clients return zero; with the same TSR
and witness, two 16-bit clients return zero; the following 32-bit client
instead causes first- and second-chance C0000005. Runs intentionally left at
the command prompt are observer timeouts, not successful natural exits.
Separate witness-only runs delivered EXIT but returned to another prompt.

`tsr-debug-width-1/debug.txt` records the native fault at worker RVA 703B,
the CCPU instruction fetch. Guest CS=00C7 has base 00110800, limit 38B0 and
16-bit code; EIP=01F70145 exceeds that limit. CurrentAppFlags low WORD=1
selects 32-bit client handling; LockedPMStackCount=0, CR0=11 and paging is
off. The diagnostic map is supported by matching complete executable code
sections, not an assertion that differently stamped runtime images have
identical whole-file hashes. A 16-bit code segment in a 32-bit DPMI client
is not itself an error.

The subsequent `tsr-debug-frame-1/debug.txt` captures INT31 and INT21 records
with Flags=0 (16-bit handlers), while CurrentAppFlags remains 1. The stack
still contains the adjacent words IP=0145 and CS=01F7 as DWORD 01F70145,
matching the invalid EIP. This directly supports a return-frame width
mismatch; it is not evidence of a damaged resident allocation.

The current producer and consumer disagree: `DpmiSwIntHandler` builds the
registered handler's six-byte frame; `DpmiInt31Entry` calls
`SimulateIret(RESTORE_FLAGS)`, which chooses twelve bytes from CurrentAppFlags.
The original guest `dpmi/dxfunc.asm` initializes handler width only at the
first active client (lines 536-544), but reports each client's flags through
InitApp (lines 554-559). `dpmi/dxintr.asm` PMIntr31 delegates its implicit IRET
to the host. The present software-interrupt width adaptation therefore needs
a matching return contract. A complete producer/consumer repair and runtime
verification remain outstanding; do not label this simply an NT4 declaration
left behind or repair it by changing original guest code.

The new case188 joins the actual DpmiSwIntHandler producer and DpmiInt31Entry
consumer, including the original PMIntr31 two-byte DS save. It independently
varies client, handler and stack address widths. The baseline run
`build/t485-s25/p59/int31-baseline-3.err` records all eight combinations:
four matching client/handler widths pass, and four mismatches fail. A narrow
handler with a wide client returns EIP=001F0145 instead of0145 and ESP=0806
instead of0800; the reverse mismatch leaves ESP=07FA. These are baseline
failures, not a repaired or released test result. Earlier attempts did not
reach these assertions: the fixture omitted LdtMaxSel, then a late c_setESP
prototype conflicted with an earlier implicit declaration; both setup defects
were corrected before the eight-case measurement.

Pinned XP stack.c also reads Frame32, but pinned XP dpmiint.c builds using
Frame32 too. Therefore this is not proof of the same defect in original XP:
the current integration changed the producer without pairing this consumer.
The selected original CCPU c_intr.c chooses interrupt-frame width from gate
type (XTND_INTERRUPT_GATE/XTND_TRAP_GATE), supporting the handler-width
contract independently of the current adapter. Existing build-frame tests
did not cover this DOSX return. The explicit-width IRET candidate remains
unapproved and unapplied; production and real-guest repair verification are
still outstanding. CPU code-segment width and DPMI client width must not be
conflated, nor must the first-client initialization be treated as evidence
that every standalone32-bit client fails.

Owner-directed original-producer control was then implemented temporarily in
dpmiint.c: use original BuildStackFrame and Frame32, preserving ownership and
failure rollback. The native case188 became8/8 passing. Measured mirror scale
was34/224 to34/219 (zero points, minus5 lines); this was an experiment, not
delivered reduction. The package is `build/t485-s25/p59/original-frame-runtime`.
Actual guest controls in `original-r2-tsr-resident` and
`original-r2-tsr-pm-resident` both timed out. The plain resident witness passed
and the following32-bit client printed its first success marker, but stopped
during the next output; the protected-retention run stopped before its witness
completed. Neither returned both following clients. The timeout termination
marker53504354 is not a guest exit code. The first attempt had failed physical
staging before guest execution and is retained separately. Owned runtime
cleanup completed. This simple restoration is therefore not an accepted fix;
its exact source/patch remain in the evidence directory and the production
source experiment was reverted. The original guest reflector consumes
width-specific frames; native INT31 consistency alone does not prove the
complete guest path. The compiled experimental cache is not a release and
must be rebuilt before any subsequent delivery.

Follow-up does not treat timeout as a root cause. Both original-producer
controls preserved a real error dialog: exception0D at00C7:1307. A read-only
repeat (`original-cpu-tsr-resident`) reuses that same experimental package and
the existing timeout observer, extended only in build for register capture
and a larger bounded memory copy. It records CR0=11 (paging off), CS base
00110800 and the exception frame's saved SS=01A7, ESP=0A99. The cached SS/DS
base for01A7 is0000C970. At physical0000D409 the saved return frame is
`01AA 0000 00C7 0000 01C6 0000`: a twelve-byte EIP/CS/EFLAGS frame.
The preserved code at00111B07 isCF, the16-bit IRET of original PMIntrIgnore
(dxintr.asm lines544-560; dxboot.asm binds ignore vectors to this routine).
It reads word0000 at frame+2 as CS, not the valid00C7 at frame+4. This is a
concrete incompatible frame at the observed failing instruction, independent
of a native fixture's chosen assertions. Why execution first reached this
ignore handler is not yet fully traced; do not label all preceding transitions
correct or assign a specific interrupt vector from this snapshot alone.
The dump stopped at the first unreadable page after1335296 bytes and is not
a complete guest-memory image. No guest bytes were modified. This establishes
why the tested blanket Frame32 restoration fails here, not that every possible
smaller original-code restoration has been ruled out.

Original-source architecture comparison uses the pinned XP Git object, not a
new XP runtime experiment. In dpmi32.c, installation of DpmiSwIntHandler is
under #ifndef _X86_. The native x86 instemul.asm PushInt reads the installed
handler's ViFlags/VDM_INT_32 both to reserve6/12 bytes and to write the frame.
SetProtectedModeInterrupt also passes that width to NtVdmControl for INT21.
Consequently restoring Frame32 in the software handler does not restore the
native x86 algorithm. Owner directs CCPU to preserve native x86 execution
contracts rather than treating the non-x86 C branch as automatically correct.
The native host's DpmiInt31Entry and SimulateIret still use CurrentAppFlags;
DpmiInitApp updates it on client entry. The original guest only calls
DpmiSizeInit for the first active client. That leaves the mixed-resident
client-width transition requiring a complete source-chain explanation; no
unseen original conversion may be assumed, and this record does not establish
either absence or presence of the defect in a complete original XP product.
The earlier phrase "current integration mismatch" identifies the observed
producer/consumer disagreement, not proof that every contributing line was
introduced by this repository.

The pinned source's TSR translator (int21map.c:978) only calls NoTranslation;
dxmain.asm explicitly distinguishes termination4C from TSR31 and performs no
special TSR preparation. ChildTerminationHandler decrements the active count
and only reinitializes the tables when that count reaches zero. Searches of
the pinned dpmi source find one call to DpmiSizeInit, guarded by first-client
entry, and the pinned dpmi32 source has one CurrentAppFlags assignment in
DpmiInitApp. There is no located mixed-width conversion between the Int31Entry
BOP and SimulateIret. Thus the original source itself relies on the client
width matching the incoming INT31 frame; it does not supply a demonstrated
guarantee for the resident mixed-width state observed here. This corrects the
earlier categorical attribution to newly added adaptation: the current
handler-width producer follows the original native x86 PushInt contract,
while the unconditional client-width consumer is also original. Preserve the
native frame contract and investigate the narrow consumer boundary rather
than declaring the non-x86 producer a faithful restoration of x86 behavior.
This is source-contract analysis, not an assertion of observed XP runtime
behavior, and it does not yet close the real-guest acceptance cases.

At that investigation checkpoint the original strict TSR gate stayed failed.
Those diagnostic results alone were not a production delivery or an NT4
provenance conclusion. The subsequent approved repair is recorded below.

### P59 approved INT31 frame repair and targeted delivery

Owner approved the narrow explicit-width repair, then confirmed that a small
mirror increase is allowed for correct semantics. The native XP x86 producer
contract is retained: the installed handler determines the interrupt frame.
`DpmiInt31Entry` uses that same handler width when consuming the frame.
`SimulateIretWithWidth` contains the single existing return implementation;
the original `SimulateIret` ABI delegates with its original `Frame32` argument.
No guest or software-interrupt producer change, new state, or second decoder.
The final `#line` anchors are672,377,101; existing exclusions are unchanged.

Non-error mirror changes are dpmi32.h8/18 to9/21, stack.c3/17 to5/30,
int31.c1/1 to2/5: +4points/+20lines, including line directives. New residuals
X08304-X08307 (formerly X08291-X08294 before the S26 baseline merge) are registered with implementation approval and retained for
review. The three current hashes and all affected point locations are updated.
[P59 receipt](p59-result.json) records the full raw-byte-sensitive census,
package identity,26 publication hashes, tests and remaining failures.

Cached x64/x86 product build and dual publication pass. Native CCPU62 cases
include the actual software-INT-to-INT31 return chain in eight combinations
of client width, handler width and stack address width. These use low stack
offsets and do not claim complete high-ESP coverage. The selected DPMI suite
also passes after correcting its two stale expected markers to the current
fixture's null-flat-map rejection marker. The fixture actually asserts no
change to CS,IP,SP,FLAGS when mapping fails; no assertion was deleted from it.
The removed expected markers had no producer in the current source.

Final-package interrupt16,interrupt32,code32 and five-client descriptor
lifetime controls pass with natural exits. DOS4GW renders NESticle and reacts
to Escape hide/restore. Both independent TSR-parent diagnostics record DOS
4Dh values0300,0000,0000,0000, finish two32-bit clients, and validate retained
MCB/data; the protected case also validates retained selector/memory.
The original pre-repair consumer corrupted CS:EIP on this mixed-width chain.
These final diagnostics remain at the COMMAND prompt until observer timeout;
their natural-exit assertions remain failed, not relabeled as success.

The unchanged official TSR batch still takes S38_FAIL_TSR_LIFETIME immediately
after the resident child and does not run its subsequent clients. Its EXIT
input returns to another prompt. Original COMMAND's tsr_loop explicitly has
resident-specific prompt/control flow, but the exact failing batch status and
final-exit behavior are not yet fully attributed. Do not claim they are fixed,
that timeout is a guest exit code, or that native XP was run. DIR1048/1049 stay
open along with DIR481/1431 and DIR648:1902 source-reviewed,5 open file rows.
Only the reproduced return-frame defect is delivered by this P. Full is not
run:3 distinct production files have changed since P25, below the threshold.

### P60 TSR contract correction and completed lifetime gates

Continued investigation resolves both remaining TSR-test failures rather than
accepting the P59 diagnostic timeouts. In the sealed P59 package, the default
path runs the batch through native CMD and Run16. Process-tree evidence in
`build/t485-s25/p60/status-tree/debug.txt` observes the resident child's Run16
exit0300, followed by zero exits from the ordinary children, CMD and outer
launcher. A first threshold diagnostic reported ERRORLEVEL >=255, not an
exact value255; the process event and later exact bounds establish768.
The same batch under DOSONLY1 sees ERRORLEVEL0. This is consistent with the
original source: command1.asm Exec_Wait saves full DOS4Dh AX; tcode.asm
retcode32/d16_return32 passes the word in DX; cmdReturnExitCode stores it in
VDMInfo.ErrorCode; BaseSrvGetNextVDMCommand and BaseSrvGetVDMExitCode preserve
that value. Internal COMMAND's tbatch2.asm GOTNUM compares only BYTE RetCode.
AH3 denotes resident termination; AL0 is this fixture's successful result.
No normalization or new production rule is added to hide the difference.

Original tcode.asm tsr_loop/Do16BitPrompt also establishes a resident prompt
inside the outer interactive COMMAND. One EXIT leaves that scope; the next
exits COMMAND. Both tested paths actually exit0. The previous one-EXIT/code1
expectation was a test defect, not evidence that guest exit needed rewriting.

The existing runner now selects DOSONLY explicitly for TSR cases and supplies
the expected status plus its exclusive upper bound to the same batch. It
checks exactly768 in native mode or0 internally, then preserves all following
client and resident-witness assertions. Two prompt-gated EXIT inputs must lead
to natural exit0; timeout remains a failure. No original guest modification,
new fixture family or product change. Ordinary non-TSR controls are unchanged.
Final P59 package passes all four combinations of DOSONLY0/1 and ordinary/
protected residency, including two subsequent32-bit clients, MCB content and
protected selector/memory where applicable. All owned stages are removed.
[P60 receipt](p60-result.json) records input/output identities and dual26
publication recheck. No rebuild or Full is appropriate for these script-only
changes. DIR1048 is repaired; unchanged DIR1049 witness is runtime verified.
DIR414 and P59's associated verifier records1233/1250 are synchronized.
Inventory remains1902 source-reviewed;3 pending rows (481,648,1431), two
behavior groups. There are170 verified-repaired rows; that is a disposition
count, not a claim of170 changed production files. S25 stays active.

### P61 Win95 search evidence

Continue DIR481/1431 without treating intermittent success as a repair.
The existing witness now records each search path, returned handle, entry
count and FindFirst/FindNext failure status, captured before logging can
alter LastError. Failed FindClose is also reported and fails enumeration.
No extra search, retry, swallowed error or product special case is added.
The same fixture build target produces this independent guest test image;
original Win95 and XP guest images remain unchanged.

Two final P59 package runs each enumerate30 links with0 missing targets and0
errors. All six searches end with ERROR_NO_MORE_FILES, all closes succeed,
and Chinese path plus three real program launch/window/close checks pass.
The identical probe on the retained P45 package also passes. All three runs
exit through the existing Win95 boundary, preserve original install hashes
and remove their owned stages. [P61 receipt](p61-result.json) preserves exact
package/probe and output identities. The first attempted build used an invalid
target name and was rejected before compilation; the existing win95-probes
target then built successfully. Only the changed test was built and run.

These results do not explain P58's error6 after five entries in SYSTEM; that
failed record remains authoritative evidence of an intermittent problem.
Neither P59's INT31 repair nor the added logging is asserted as its fix.
Owner approves closing DIR481/1431 after three passing runs. Historical error6 and diagnostics remain regression evidence; no root-cause fix is claimed. No production or mirror delta, no product build/publication or Full. Inventory:1902 reviewed; only DIR648 remains pending.

### P62 final VM reuse contract

DIR648 and its direct callers DIR299/681/1419 are resolved. On the current P59
package, ordinary VM reuse passes generation2-to4, two rejected stale wakes,
counted completion and normal Windows exit. The combined native command case
still failed before NATIVE.OK: its authored command slot had a NUL terminator
but no CR. The actual command capture in mvdm_command_native_child.c requires
CR, matching the original COMMAND contract. Its A report recorded failure.
The test path binder also rejected CR only for this native-command slot while
allowing it for the ordinary command slot.

Both native commands now carry trailing CR. The existing binder applies its
same trailing-CR validation to both command slots; paths and environments are
unchanged. Byte-equivalence tests cover the CR and reject embedded CR/LF.
The final combined run proves native READY before retirement, blocked VM
retirement and late-wake rejection, new generation reuse, native exit37, and
normal Windows exit. Original install hashes remain unchanged; owned copies
are cleaned. The earlier ordinary-exit timeout is retained without attributing
its disappearance to a particular product fix. Failed and passing runs are
preserved in [P62 evidence](p62-result.json).

Only three test/tool files changed; no product, original guest or mirror delta.
Inventory1902/1902 source reviewed, zero pending rows. S25 closure Full and
final delivery reconciliation remain required; this is not S closure.

### P63 closure reconciliation

Final status review found nine old repair/review/candidate tags missed by the
runtime-pending filter. The prior zero-pending report was incomplete; this
reconciliation preserves that correction rather than silently changing counts.

- DIR689/697: historical sound research scripts, not Full consumers. The first
  matches its recorded hash; the second has subsequent addon-path edits.
  README now separates original ec0f49b70 provenance from the later copy and
  points to current verify-guest-windows-audio.ps1 acceptance. No runnable
  historical research entrypoint is presented as current package acceptance.
- DIR1062/1104: delete two orphan measurement source files. Their producer was
  already retired in T484 P71; current test/tools/source searches find no
  consumers. Existing runtime performance evidence remains preserved.
- DIR1168: the real matrix first passed host redirection but guest commands
  failed because the whole tail was quoted as a filename. Escape host shell
  metacharacters instead, allowing XP COMMAND to parse redirection. Final
  isolated run passes host stdin/stdout, guest overwrite/append/input, plain
  and twice-nested pipes, exit0. The initial temporary stage also had a doubled
  tests subdirectory; that failed setup is not product evidence.
- DIR1274: require a fresh repository build output before writing palette
  results. Actual x86/x64 original trace tests pass; reused and external
  roots are rejected before writes.
- DIR1785: clarify historical OpenNT tools cannot authorize rebuilding the
  immutable XP guest. This is documentation, not an imported source change.
- DIR1850/1853: Apply used terminating Write-Error before calling Undo, so
  rollback never ran. Catch now rolls back a populated journal (or removes
  an empty one), then rethrows the original error. Actual copied CREG hive/INI
  apply/undo is byte-exact; a later malformed PIF restores earlier replacements.
  The original O:/WINDOWS installation is read-only throughout.

[Receipt](p63-result.json) records build/publication and targeted evidence.
Final published-product Full33/33 passed; see [S25 closure](closure.md).
These additional edits affect only tests/tools/docs, with no product/mirror
source delta; passing unaffected Full gates remain reusable.

## Audit conclusion

The frozen DIR inventory is reconciled; actual entry points and dependencies are recorded. Historical
output names alone do not establish a stale input. In particular, keep the
SFTCON and Win95 logo behaviors covered while replacing any tests that depend
on outdated installation preparation. The production CMD build and the current
Full runner have different dependencies; Full still invokes PowerShell,
Python and Node. Record their real consumers and current evidence before
deciding whether to migrate or retire each one.
