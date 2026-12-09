# T423 S3 Hidden Console Ledger

Planning cross-reference correction (2026-09-27): S3–S8 references in this
retained chronology describe the earlier sequence. The current
[proposal](../../history/m0-td-retired-proposal-kvm-window-graphics-presentation-001.md)
adds S8 GUI launch/wait and S9 ConPTY, moving final audit to S10. Historical
results are unchanged; this ledger does not admit the later stages.

## S4 final reconciliation and publication review

The owner requested completion/publication of S4 and automatic sequential S5
and later admission. Re-read actual source, the frozen r manifest, raw runtime
reports and the live package rather than relying on the older status prose.
Formal x86 /MT CCPU40 compilation is a no-op for all seven current targets
after the separately rebuilt monitor title. Six execution files exactly match
r; monitor SHA256 is
83CB4E25A2397EC07155B250195BC037EA2133BBD6D2468531D4FF04FE848C7D.
The independent service/client graph test passes its three leakage controls.
Reviewed bootstrap, admission/retirement locks, original record usage,
request receipts and cleanup: no native tree-kill, no launcher UI pump, no
new scheduler. The original srvvdm.c initializes new DOS work as
VDM_TO_TAKE_A_COMMAND, which the frontend usage test counts before first Get;
it is not mistaken for idle READY during startup.

The live audit unexpectedly found all six r execution-file hashes already at
O:/winnt, including frontend.exe. This corrects earlier unchanged-S2 claims;
file presence is not attributed to an actor or used as publication proof.
The live SYSTEM.INI adds [boot]/network.drv=wfwnet.drv. Preserve it. Final
build-only candidate `build/M0-T423/S4/final` copies that exact configuration;
all original root/system32 media and three configuration files match the live
package byte-for-byte. No guest, configuration or registry file is changed.

The corrected strict cold runner passes six further cases on this final
candidate and configuration: `m0-t423-s4-final-cold-*` under O:/winnt/logs,
Iterations 2, observer-modal, launch R: and physical final package, actual
guest output and alias/physical process absence checks. The existing DOS17,
two twelve-target chains, native eight, lifetime four, new-Console three,
stream and graphics-return evidence uses the same six execution binaries.

The checked-in WOW headless runner now also accepts PackageNetworkProfile.
It never edits SYSTEM.INI; it verifies original WFWNET.DRV hash and three
distinct actual frontiers. With the final candidate, WindowReader built from
worker_window_snapshot.c and prefix m0-t423-s4-final-wow-network-r3, all pass:
WINMINE's visible localized main class/title, SOL's exact original "内存不够"
dialog, and WRITE's original "Not enough memory for Write" dialog. Each has
one live WOW worker and no character frontend. Full WOW functionality and
interactive playability are not claimed; the latter remains owner-waived.
The reader emits ASCII UTF-16 witnesses so non-Chinese ACP text can be checked
exactly. First attempts with Unicode-only WINMINE and incorrectly assumed SOL
wording failed their fixture assertion, not product execution; their retained
window reports show the actual strings. No production workaround was added.

### Historical startup timeout disposition

The two earlier pre-prompt observer timeouts remain failed historical runs.
Their exact failed executable set was not pinned, and no pre-termination
worker stack/window snapshot was taken. The retained launcher stack and last
PIF return cannot identify the blocked worker operation. Source review rules
out the explicit 60-ms FindWindow retry budget and does not attribute the
failure to stream-role handoff or the separately repaired duplicate wait.

Disposition: an unattributed, currently unreproduced historical observation,
not a repaired bug, original-guest exemption, or passing test. Preserve raw
reports and register the next evidence action in TODO. No currently reproduced
core migration defect is being handed to S5: the final identified binary set
passes the explicit S4 gates, including strict cold starts. On any recurrence,
stop the affected delivery and capture the live worker/windows with the
verified observer before cleanup; S5's expanded fault work retains that watch.
Do not invent a timeout, retry, guest patch or success return to hide it.
This bounded disposition ends speculative historical attribution, not the
recorded uncertainty or obligation to repair a subsequently evidenced defect.

### Final publication and live-path verification

The final seven-file set was published using
build/M0-T423/S4/publish-final.ps1. The script verifies pinned x86 hashes,
backs up the complete prior package and three configuration files to
build/M0-T423/S4/pre-publication, copies only changed files, and verifies the
entire published set. build/M0-T423/S4/published-final.json records the exact
seven hashes and recovery location. Its initial pending-regression label is a
publication-time fact, superseded by the completed checks below; it is not
retroactively rewritten as an earlier passing observation.

- O:/winnt/logs/m0-t423-s4-published-dos17-summary.json records 17/17 expected
  results from tools/audit/Verify-CommandExitStatus.ps1 with PackageRoot and
  ProcessPackageRoot O:/winnt, observer-modal.exe and G7.COM from the S4 build.
  The checked-in verifier also checks actual guest text and interaction,
  including EDIT exit and subsequent MEM; exit codes alone are not the gate.
- test/integration/verify-wow-headless-frontiers.ps1 with PackageNetworkProfile,
  PackageRoot O:/winnt, the S4 observer and worker-window-snapshot reader,
  and LogPrefix m0-t423-s4-published-wow preserves all three separate frontiers.
  The corresponding .windows.txt reports contain the visible WINMINE main
  window, original SOL memory error and original WRITE memory error. No
  character frontend is created. This is baseline preservation, not SOL/WRITE
  completion or manual WINMINE playability acceptance.
- test/component-integration/verify-generated-input-stability.ps1, using
  build/M0-T423/S1/restart-formal-x86 and the existing Node 22/Ninja tools,
  exits 0: two graph generations preserve ROM/DEF bytes and timestamps with
  no production rebuild. Caches remain under build/.
- The selected changed mirror source nt_event.c retains CRLF throughout
  (2,095 CRLF, zero bare LF, final CRLF), as do its upstream counterparts.
  The S4 source delta is the registered 12-line DIV-313 hook; opennt-host has
  no changed source. The README owner description follows frontend.exe.

Published SHA256, rechecked after live-path tests:

| File | SHA256 |
| --- | --- |
| run16.exe | DEB5BE295D2A1103D09D1D6C91B45A67105B9CD22AB70CF3A1B20171AE66B8D8 |
| basesrv.exe | 5B5510F1F6D71DD7EC950E119BA2ACC42DD1B601A68B50084ABC08A8B488E8A1 |
| frontend.exe | 8923113D6221FB4925EAE708F1E4C9FC75AC7B61A88CA0B353B02B87126DAECA |
| ntvdm.exe | 68010363324704CDD187E62448CCEB5CA07E6602C2A5FC774A527EB867048F04 |
| monitor.exe | 83CB4E25A2397EC07155B250195BC037EA2133BBD6D2468531D4FF04FE848C7D |
| VDMREDIR.dll | EDFF5A1C30EA046B162D323A4F8138639F3454DEACFFEE78F92FF9DF5C1E5208 |
| wow32.dll | A8ABCF9D4637170075992A9318B0A194C19C8E41895FA2DF7A0AC71B8A8ACCA5 |

No original guest, live SYSTEM.INI, CONFIG.NT, AUTOEXEC.NT or system Registry
was modified by publication. Final formal build is a no-op and the ownership
gate again passes all three negative controls. Documentation governance and
diff checks pass. This constitutes the S4 P1 delivery candidate; the subsequent
Status admission records its actual commit/push, not an anticipated hash.

## Owner-requested task manager rename

The owner renamed the task-manager component from src/dtmgr-exe to
src/monitor-exe and its product from dtmgr.exe to monitor.exe. This does not
rename the worker's unrelated ntvdm-exe/monitor adapter. Production main and
layout/RPC test files were moved with Git; current graph targets, object paths,
test package lists and current design/execution references use the new name.
The wire type DTASKMGR_WORKER is deliberately unchanged: no RPC layout,
version, task-selection, rendering or termination semantics are modified.
Historical report names/hashes and the sealed p/q/r packages retain old names.

The regenerated formal x86 /MT graph builds monitor.exe and
monitor-rpc-test.exe. The latter passes the existing authenticated snapshot,
version/identity rejection, direct channel and execution-capability checks.
verify-monitor-layout.ps1 with BuildRoot build/M0-T423/S4/monitor-rename-layout
freshly builds and passes the original frame/color/scroll/selection/empty and
confirmation cell assertions. Temporary outputs remain under build.

O:/winnt's existing dtmgr.exe was backed up to
build/M0-T423/S4/published-dtmgr-before-rename.exe and moved to monitor.exe.
Before/backup/after SHA256 is
02DAC1C2D94C84E15FE204C2CA248C36A5670B50AC1BBE36E62AE68F27C365B0.
This changes only the published filename, not its binary bytes or the other
published programs. It is not publication of the new S4 seven-file candidate.
The old name is absent from the live package and remains recoverable in build.

Owner subsequently requested the visible title `NTVDM Task Monitor` as well.
The production renderer now uses that exact string. The private-buffer layout
fixture checks all 18 title characters and their attributes, not just the
initial letter. `verify-monitor-layout.ps1 -BuildRoot
build/M0-T423/S4/monitor-title-layout` passes; the formal x86 /MT monitor.exe
target is rebuilt successfully. The changed title is pending coherent S4
publication; the filename-only live rename above did not change its old title.

## Current-source candidate and exclusive WOW Console verification

The preserved `q` checkpoint does not contain the current run16 WOW-only
exclusive-Console release block. No earlier candidate result is relabelled as
current-source acceptance. Candidate `build/M0-T423/S4/r` contains the current
formal-cache seven-file set; hashes and partial acceptance are recorded in
`build/M0-T423/S4/current-source-checkpoint.json`. No O:/winnt publication.
Regenerating the x86 graph with the existing S1/restart-formal-x86 cache and
Node 22.22.1, followed by Ninja for the six runtime targets and video observer,
reports no work; all six files match r byte-for-byte. The regenerated source
manifest now records main.c SHA256
`9EA08E15EAEE42B3FB48955E4A96A26289E0288ADD39CC50C72967DF22B3A168`.
The separate WOW cache also reports no work for its `wow32.dll` target.
Relative to q, frontend.exe, ntvdm.exe and VDMREDIR.dll each differ in only four
bytes: their COFF/debug-directory timestamps at offsets 248/192308,
296/2693836 and 296/171236 respectively. PE header/section parsing confirms
those fields; no code, import or resource byte differs. run16 is a real code
change and therefore requires its own runtime evidence, not timestamp reuse.

Current r passes both requested twelve-target chains via
`verify-twelve-target-chain.ps1`, with evidence under
`build/M0-T423/S4/current-source-chains`: actual visible input/output,
authenticated same/different character groups, return results, original DOS
record completion and natural frontend/helper retirement. Its three retained
WOW headless NETWORK.DRV modal frontiers also pass; logs are under r/logs with
prefix `m0-t423-s4-current-source-wow`. These are not application-success claims.
The same r set subsequently passes all 17 text-gated DOS cases; exact reports
and expected/actual results are indexed by
`O:/winnt/logs/m0-t423-s4-current-source-dos17-summary.json`. Both observed and
ordinary graphics-to-text cases pass with prefixes
`m0-t423-s4-current-source-video-observed` and `-ordinary` under O:/winnt/logs.
The former proves copied pixels/palette received by frontend rather than
run16; the latter verifies the uninstrumented production path and final
GRAPHICS_FRAME_RETURN_OK marker. No Window-rendering acceptance is implied.
The temporary observer replacement is restored from
`build/M0-T423/S4/current-source-video-inputs`; all seven hashes then match the
checkpoint again. The temporary R: mapping is removed after each test group.

Remaining current-r runtime gates were repeated with the same seven files:

| Gate | Evidence and assertion |
| --- | --- |
| Native eight | r/logs/m0-t423-s4-current-source-native8-*: actual output/input, nested direct results, retained history, GUI boundary and separated character frontends pass. |
| Lifecycle four | O:/winnt/logs/m0-t423-s4-current-source-life-{normal,frontend,launcher,worker}.txt plus screen witnesses: direct 37/orphan DOS 7, launcher-loss survival, frontend-close worker failure and worker-loss 1067 pass. |
| Explorer-equivalent three | O:/winnt/logs/m0-t423-s4-current-source-newconsole-{mem,command,native}.txt: MEM/COMMAND zero and native 37, zero remaining worker/frontend/Console windows before cleanup. |
| DOS/WOW isolation | r/logs/m0-t423-s4-current-source-wow-isolation.txt: separate workers, one character frontend; test WOW failure returns to MEM and original COMMAND completion. |
| Stream matrix | O:/winnt/logs/m0-t423-s4-current-source-pipes.txt: original s34_host_pipe_matrix.cmd checks actual stdout/stdin/append files and zero/one/two nested COMMAND pipelines, then exits zero. |
| Strict cold six | O:/winnt/logs/m0-t423-s4-current-source-cold-*: two iterations of direct MEM zero, interactive MEM one and native zero, with alias/physical process absence before each run. No historical timeout reproduced or explained. |

`verify-frontend-lifetime.ps1` now makes the four existing fixture cases
reproducible: matching launch/physical candidate hashes, isolated private
desktop, actual completion plus PASS screen, and post-verdict exact-image
cleanup. Authored NOIOLIFE.EXE and NOIO.COM stay in candidate/tests. The six
per-case guest marker files are preserved under
`build/M0-T423/S4/current-source-lifetime-markers` after cleanup, not used as
evidence of forced product retirement. No Windows desktop was switched.
The native and cold runners use their checked-in existing entrypoints; the
stream observer invokes native CMD /d /c with the space-free absolute matrix
path and R: argument. Final diff review, historical-timeout disposition and
verified publication/commit remain open; this table does not close S4.

`test/integration/observation/run16_new_console_lifecycle.c` now accepts `--wow` in place
of numeric completion arguments. Build with MSVC x86 /MT /W4 and user32.lib,
with /Fo and /Fe below build/M0-T423/S4. Invoke the resulting
`wow-console-lifecycle.exe R:\ APP.EXE REPORT --wow`, with R: temporarily
mapped to the isolated candidate. It creates an unswitched private desktop
and a new Console, never attaching the observer before the retained modal.
At that frontier it checks a live launcher and one live WOW worker, no
character frontend, no Console window, and failed AttachConsole(launcher)
with ERROR_INVALID_HANDLE. Cleanup follows the recorded verdict through
pinned test-process handles, not as product behavior.

The first window-only version incorrectly passed both q and r: absence of a
ConsoleWindowClass is not proof of absent Console membership. Those initial
`m0-t423-s4-exclusive-wow-*` logs are insufficient release evidence. The
strengthened `m0-t423-s4-exclusive-wow-members-*` logs under O:/winnt/logs
prove q/WINMINE fails because attachment still succeeds (two members including
the late observer), whereas r/WINMINE, SOL and WRITE pass with error 6.
All four reach the modal first. The negative control establishes that this
test distinguishes the production change without desktop manipulation.

The release guard applies only to a still-exclusive Win16 launcher Console;
it samples Console stream identities before FreeConsole and nulls only those
Console handles, preserving redirected file/pipe handles by source inspection.
Inherited-parent headless tests are separate evidence; they do not exercise
this sole-owner branch. Full source/build reconciliation and remaining
cumulative publication gates remain open. No S4 or T closure is claimed.

## Frontend exe replanning snapshot

Owner superseded root-run16 presentation with independent frontend.exe, then
specified two character-session frontends for ordinary GGG-CCC-GGG-CCC chains.
Old S3 is replanned, **not functionally closed**. No production extension after
that instruction; no rollback, deletion or runtime replacement. The immediately
preceding edit only removed temporary resize counters; its cleaned candidate
has not been rebuilt or cumulatively verified. Do not publish the cache.

Preservation:

- Main remains `cebe14bb79b4eaa0293bed825fc336127e4db00e`; real index unchanged.
- Local reviewed reference `codex/t423-s3-frontend-handoff` at
  `4d68bb851af04bac8d54a142d96f63b65ec69dc1` records 47 changed/new files,
  including all 13 new production native-console files and new tests. This is
  WIP evidence, not a P or functional delivery; it includes the first updated
  proposal. No push or checkout was performed.
- Exact pre-planning worktree bytes (47 files) are additionally archived at
  `build/M0-T423/S3/frontend-migration-snapshot/worktree-exact.zip`, SHA256
  `8A49B204FEA9639B7C8BEB30CF991839C38805D78DA762E6E2041BAAD4010AE5`.
  Read-back confirms 47 entries. Git filtering is not used for this archive.
- Earlier local `codex/t423-s3-before-frontend-migration` at `efa0aa70a` is
  retained but not the selective migration source: its fresh temporary index
  rescanned mirrors and introduced Git newline-normalization noise. Actual
  worktree files were not changed. Prefer the reviewed reference and exact ZIP.
- Ignored cache `build/M0-T423/S1/restart-formal-x86`, WOW cache
  `build/M0-T423/S1/restart-wow-x86`, S3 test harness/cache and O:/winnt/logs
  remain in place, not committed as product sources. They are not final-tested
  artifacts of the cleaned worktree. No cleanup was performed.
- Re-read all six O:/winnt hashes: they still match the S2 manifest
  `build/M0-T423/S2/session-close-tested.json` baseline. No frontend.exe is
  installed. Working tree deliberately remains uncommitted WIP.

### Source-audited disposition

| Current source | Disposition and target owner | Evidence/acceptance retained |
| --- | --- | --- |
| run16-exe/main.c classification, launch_vdm and direct wait/results | Keep launcher; remove local UI creation/helper entry and root-special native route after replacement passes. | Actual process exit codes and DOS record completion, DOS17/native CLI. |
| frontend_scope.c/.h | Split: authentication/join/start client remains launcher-facing; frontend_pump, channel/request lists and resource teardown move to frontend-exe. Remove owns_environment as UI ownership predicate, not identity validation. | Scope lifetime, invalid/stale capability and request rundown tests. |
| console_channel.c/.h, console_frontend.c/.h | Move direct DOS channel service and visible Console dispatcher to frontend-exe; preserve copied ABI and input lock. | DOS text, mouse, graphics contract, channel cancellation and prior S2 tests. |
| native_console_backend.c/.h, native_console_host.c/.h | Move hidden Console/helper client and private helper role to frontend-exe; change helper executable discovery, not Console algorithm. | Real helper, streams/alias/EOF, target survival, bounded STOP/cancel. |
| native_console_capture.c/.h, native_console_view.c/.h, native_console_frontend.c/.h | Move capture/view/input ownership, font seed, geometry, control routing, DOS I/O handover and 604-record prepend intact, adjusting process binding. | Capture/font/Unicode/palette/scroll, input return, control and resize tests. |
| native_console_request.c/.h, native_console_launch.c | Split service/launch materialization into frontend; finite request client and copied launch layout supplied by named frontend-owned client library. Do not duplicate marshaling in launcher. | Authenticated caller and actual target HANDLE, malformed payload, partial reply and retained results. |
| basesrv-exe/main.c, transport/service.idl, opennt/include/base_rpc_client.h and base_service.h, opennt/source/base_rpc_client.c and base_service.c | Retain typed admission/attachments and original record policies; register frontend process instead of launcher. Review generation/rundown/rights and bump only changed wire contracts. | 24 service modes, real RPC negative/positive and pending/delivered cancellation. |
| ntvdm-exe/win32/console_client.c/.h | Retain direct worker transport and original close callback; authenticated peer monitored for close becomes frontend.exe, never launcher. | Distinguish peer death, transport failure, normal task completion and worker death. |
| ntvdm-exe/win32/command_process_compat.c | Keep native-child run16 launch/reentry; propagate character-session authority only to valid C requests; GUI transitions do not join it. | DOS/native A/B, direct result, GUI separation and explicit Console flags. |
| mvdm/softpc.new/host/src/nt_event.c + README DIV-313 | Preserve +12-line original block/resume notification hook pending migrated verification; no new CPU/guest scheduler, no mirror rewrite for EXE split. | Existing I/O activation ordering and nested return. |
| product-abi/console_io.h, version.h | Keep copied direct I/O contract and shared product version; change endpoint owner, no process pointers in records. | Version rejection, sizes/identity, malformed records. |
| tools/build/New-T310OriginalSoftpcNinja.ps1 | Reassign existing objects once to frontend/client targets, add frontend.exe and package manifest; remove renderer/helper objects from run16 link. | x86 dependency graph, coherent seven-file package after migration. |
| test/app/native_console_* and frontend_scope_lifetime_test, console_client_test; test/adapter-basesrv tests; observation/native CLI and command-exit audit | Reuse assertions and fixtures; update launched helper/owner identity and lifecycle oracle; add GUI-separated groups. | Do not discard old passing behavior or count fixture-only passes as production. |

Delete only **after replacement verification**: run16 private-helper dispatch,
local-root/native launch bypass, renderer/pump teardown at launcher exit,
launcher-process-as-session-lifetime bindings and duplicate link selections.
Do not delete the input prepend, authentication, direct completion or fault
tests. No deletion/move has occurred in this planning turn. Exact line savings
are not yet measured: relocation alone is not a code reduction.

### Last candidate evidence and unfinished gates

Additional private-desktop focused runs before replanning:
`m0-t423-s3-root-control-first.txt` passed root-generated Ctrl+C/Break, default
CONTROL_C_EXIT and Break while DOS owns input (four cases). The actual helper
suite `m0-t423-s3-resize-postpaint-oracle.txt` passed bidirectional resize/scroll,
native-cell retention and no repeat feedback. Earlier resize failures sampled
native event counts before painting; the corrected oracle samples both sides
after the operation, compares defined event fields, and checks stable repeats.
Temporary counter removal has no subsequent build/test claim.

Already recorded normal A/B, six native CLI, DOS17 and WOW modal frontiers remain
scoped to their individual candidate hashes. Missing: cleaned resize/control
repeat, cumulative final graph/build/regressions, mixed-chain fault variants,
final cleanup and coherent publication. These now belong to S4 migration and
S5 hidden-backend completion, not claimed as old S3 passes.

### Original Console grouping evidence

Read only local OpenNT (no import):

- `base/win32/client/support.c:975–991`, SHA256
  `5F02B7247B7C23D717E5348D31B4F1E2A8DB1BCFDAA373340ADB79800DC9BD0F`:
  detached/new/no-window flags override default parent ConsoleHandle inheritance.
- `windows/core/ntcon/client/dllinit.c:326–353`, SHA256
  `CB7E8B9238E51AE64966C80C9DEBD1B990549B1040C062BB158B4321464D052E`:
  non-Console initialization clears ConsoleHandle; a Console app without one
  requests creation. GUI initialization then returns without Console setup.
- `base/win32/client/process.c:1877–1913`: WOW startup is classified for GUI
  notification and Win16 VDM is distinguished from DOS Console records.

Conclusion: ordinary GUI-separated character segments have historical support;
it is not an unconditional theorem for programs explicitly acquiring Consoles.
Do not copy NT4 CSR/Console Server into the product. Our finite frontend and
existing native Console supply the admitted modern boundary. Win16 shared-worker
launch propagation and independent segment lifetime still need migration tests,
not a claim that a generic PE G/C classifier proves every WOW behavior.

The current proposal owns the revised S3–S8 sequence. Report before coding;
no automatic S4 admission and no functional closure implied by this record.

## Baseline and scope

### S4 independent executable bootstrap checkpoint

#### Twelve-target chain coverage correction

Owner clarified the literal GGGCCCGGGCCC chain and mixed D/W triples.
Read test/app/frontend-segments.cmd, frontend_gui_boundary_test.c and
test/integration/verify-native-root-console.ps1. The existing gui-segments
case proves a native character context, three GUI-subsystem boundaries, a
new character identity and return to the original identity. It does not
execute six GUI targets plus six character targets; it does not cover every
three-target DOS/native mixture. Its GUI witness has no actual window.
Previous passing records remain valid only for that narrower coverage.

Owner subsequently reduced the initially planned 64-case matrix to exactly
GGGWDWGGGDWD and GGGDDWGGGWWD. These two twelve-target chains require
six actual GUI target lifecycles, per-group identity,
cross-group isolation, target entry/return, real I/O/result and natural
retirement. This is an explicit S4 gate, not a passed result or permission
to infer coverage from earlier A/B chains. Test implementation and execution
remain pending; there is no production-code edit or candidate publication
in this clarification. S5 keeps the expanded fault/backend matrix.

#### Two actual twelve-target chains: initial runtime coverage

Added test/app/frontend_chain_target.c as two formal x86 /MT test targets:
frontend-chain-gui.exe (Windows subsystem, actual visible STATIC window with
message pumping while waiting) and frontend-chain-cui.exe. Native stages
start the next run16 and return its actual result. Character identity comes
from real BaseSrv RetainFrontendRoot, not PID ancestry or an environment string
alone. GUI stages reject inherited frontend/execution capabilities.

test/integration/verify-twelve-target-chain.ps1 defaults only to WDW-DWD and
DDW-WWD. Each has six GUI targets and six character targets. D stages execute
immutable COMMAND.COM /c with generated test BAT files; native ENTER/RETURN
identity probes are auxiliary observation, not substitutes for DOS execution
or additional counted target layers. Their event PID is the probe PID, not a
claimed guest PID/DOS record identity. W stages are native Console programs.
Events must be exactly ENTER 1..12, RETURN 12..1. The runner checks kinds,
authenticated owner/generation before and after child execution, distinct
groups and direct results. Both chains end with a successful DOS batch and
return zero; this is not a nonzero-exit matrix.

Built one fixture object and two executable links in the admitted x86 cache.
Ran observer-modal on its private unswitched desktop with temporary R: mapping
to the unchanged one-shot p package. build/M0-T423/S4/twelve-chain-r1 proves
nesting/identity/results; r2 adds natural frontend/helper retirement before
controller cleanup. Both r2 cases pass those assertions:

- WDW-DWD: group identities 29188:2 and 30200:13.
- DDW-WWD: group identities 22200:38 and 16048:52.

Each run directory retains generated INI inputs, 24 events per case, observer
reports and summary.json. Exact test-process cleanup and mapping removal run
afterward and cannot satisfy retirement assertions. O:/winnt stays unchanged.

Still pending: per-layer interactive keyboard/visible-output and actual DOS
record/worker identity assertions. Event logs are not screen assertions.
Pure-G no-frontend and simultaneous first-group liveness also need direct
observation, not inference from absent capabilities or later return. Neither
case is yet a complete pass of the proposal gate; no S4 closure is claimed.

#### Live topology witness implementation, execution pending

Extended frontend_chain_target.c with test-only read-only process observation.
It matches the exact candidate frontend executable by volume/file index,
not basename alone (the short-drive alias and physical path may differ).
Stages 1-3 reject any live frontend/helper from that candidate. At stages
7-12 it opens a query/synchronize handle to the first group's previously
authenticated observed PID, checks the same executable file identity and
asserts that the process is still alive. The fixture records each observation
in a separate .topology file; the runner requires all twelve stage witnesses
and verifies the first group identity. This is test evidence only; observed
PIDs never grant product authorization and no process is modified.

Incremental x86 compile and both fixture links pass. The attempted r3 run
was stopped by preflight before starting the observer or creating its evidence
directory: O:/winnt run16 was hosting the owner's WINMINE with its published
BaseSrv/ntvdm. That live session was left untouched. The runner now has the
same no-existing-broker guard itself, before generating fixtures. These new
topology assertions are compiled but not yet runtime-passed; r2's narrower
passes remain intact. Continue with this exact two-case test when the shared
endpoint is free, alongside the pending interactive-I/O/DOS-record assertions.

#### Per-layer visible-input test driver and independent self-test

Added test-only frontend_chain_input.c and formal frontend-chain-input.exe.
It rejects every desktop except NTVDMConsoleTest-*; it never activates or
switches a desktop. It attaches to the fixture's authenticated observed
frontend Console, reads visible text rows without consuming input, injects
KEY_EVENT records into that visible input queue, then requires a rendered
acknowledgement. Native stages read the exact cooked line through ReadFile;
DOS test batches use original PAUSE before and after their echoed ACK so the
observer can see it before execution continues. No guest binary is modified.
ENTER and RETURN at all six character layers each have their own I/O record.
The runner requires every record plus its existing nesting/identity/topology/
retirement checks. Compilation passes; integrated assertions are not yet run.

The driver's independent --selftest runs on an ordinary private test Console,
without BaseSrv or any product process. Actual observer invocation uses
frontend-chain-input.exe, --observation-timeout-ms 15000 and --selftest with
build/M0-T423/S4/chain-input-selftest.txt. Its driver report contains READY,
ACK and PASS; chain-input-selftest-observer.txt reports exit zero, and the
actual .console.txt contains READY-SELF, injected chain, ACK-SELF and
PASS INPUT-DRIVER-SELFTEST. Thus the mechanism has real native Console
evidence, not just compilation. It does not prove DOS input routing or the
two mixed chains. Published worker 4792 and broker 29936 were rechecked live;
the owner session remains untouched and integrated execution remains pending.

#### Input-driver repeatable positive/negative gate

Added test/integration/verify-chain-input-driver.ps1 so the native self-test
is reproducible and fails on missing screen/report evidence. The driver's
--selftest-missing deliberately requests an absent ready marker: it must
time out without injecting text, return failure to its fixture parent, and
never emit a PASS report. Both actual private-Console cases pass under
build/M0-T423/S4/chain-input-driver-gate, using observer-modal and the formal
x86 frontend-chain-input.exe. The negative driver report correctly says
FAIL no visible ready marker; its parent reports the expected rejection and
exits zero. Positive screen evidence includes the actual typed line and ACK.
These are test-driver gates, not product integration passes. Published broker
29936 remains live, now with worker 26304; neither was touched. No incomplete
two-chain observation was counted or new candidate published.

#### Two-chain enhanced runtime gate passed

Ran verify-twelve-target-chain.ps1 with both default cases, observer-modal,
formal x86 fixtures, temporary R: mapping to p, and evidence directory
build/M0-T423/S4/twelve-chain-r4. Both executions finished successfully; the
controller removed the mapping and exact candidate leftovers afterward.
The seven candidate hashes still match one-shot-checkpoint.json; O:/winnt
product binaries were not replaced. The controller uses the owner's existing
permission to end exact published worker/broker processes if necessary to
free the endpoint, without interacting with other applications or the desktop.

Both cases pass twelve ordered target entries/returns, same-group identity,
cross-group isolation, natural frontend/helper retirement before cleanup and
direct completion results. WDW-DWD identities are 29724:2 / 30504:13; DDW-WWD
are 29828:38 / 27576:52. Live topology files show zero frontend/helper processes
at G stages 1-3 and a live first-group owner throughout stages 7-12.

Each character stage has ENTER and RETURN visible-I/O evidence: twelve
exchanges per chain. The driver reads READY, injects Console key records,
and reads the distinct ACK on the actual frontend's visible Console. Native
targets consume the exact cooked line; DOS targets execute original COMMAND
PAUSE instructions from generated BAT callers. Every .io-* report passes.
These are real Console/guest interactions, not just event-log assertions.
The driver self-test and absent-prompt rejection remain supporting evidence.

DOS event PIDs still identify auxiliary observation probes, not DOS records
or worker processes. Record-level observation and unrelated historical startup
timeout disposition remain open before final S4 review/publication. Neither
full S4 closure nor T completion is claimed by these runtime passes.

#### Original DOS record identity evidence completed for both chains

The chain witness now calls the existing authenticated, read-only TaskSnapshot
RPC at each DOS ENTER/RETURN. No new product API or record policy was added.
Source audit of service_copy_management_record confirms its DOS projection
uses original DOSHead/SequenceNumber and BUSY/TO_TAKE_A_COMMAND DOSRecord
entries, with the selected original task, image and stack depth. Snapshot
identity is broker epoch plus worker sequence and task, not an OS PID.
The observation probe's PID remains explicitly separate.

Rebuilt the two x86 witness executables and reran both full enhanced chains
under build/M0-T423/S4/twelve-chain-r5 using the unchanged one-shot candidate.
All nesting, authenticated frontend, real visible input/ACK, topology and
natural-retirement checks passed again. Per-stage .records-* files additionally
retain epoch, worker sequence, task, kind, state, depth and COMMAND image.
The checked-in verify-twelve-chain-records.ps1 passes both completed runs and
is now called by the main runner. It asserts stable service epoch, distinct
group worker sequences, exact current group's nested DOS depth, BUSY/COMMAND
identity, unchanged task on return, and retained first-group busy stack while
the second group runs. Original task zero remains valid rather than being
invented into a nonzero test identity. Both the D-W-D and D-D-W cases therefore
have actual original-record evidence, not only frontend-probe evidence.

The two selected twelve-target normal chains now meet their recorded runtime
checks. This does not close unrelated S4 historical-startup investigation,
final source review/coherent publication, or later S5-S8 work. No O:/winnt
publication, P commit or T closure is claimed by this test-only increment.

#### Final DOS-task completion witness for the two chains

Exit-gate review found that the previous twelve-chain tests recorded original
DOS state during nesting but did not directly assert the final absence of
unfinished DOS tasks. Added one read-only TaskSnapshot in the outermost real
GUI fixture after its direct child has returned; it does not start a frontend
or change any product lifecycle. The original broker epoch must remain equal,
and no final DOS row may have nonzero stack depth, TO_TAKE_A_COMMAND (1), or
BUSY (2). READY (8) with depth zero is allowed: idle worker residency is not a
pending task and must not provoke a new termination policy.

Incrementally built the two x86 chain fixtures (one compile, two links), then
ran the same two selected cases with observer-modal and unchanged candidate p
under temporary R:. build/M0-T423/S4/twelve-chain-r6 retains both full runs,
including every generated DOS BAT as well as the INI and previous witnesses.
Both actual chains exit zero and pass the earlier I/O/topology/retirement
assertions. Final snapshots share epoch 134349592057886703:

- WDW-DWD: original worker sequence 5 is READY, depth zero, image <EMPTY>.
- DDW-WWD: no worker rows remain.

The first parser invocation rejected the valid single-line empty snapshot
because PowerShell treated it as a scalar string. Fixed the test to preserve
an array; replay of the unchanged retained evidence now passes both cases.
No product fix or invented worker shutdown was needed. The checked-in parser
also accepts empty and READY controls and rejects six negative controls:
missing evidence, changed epoch, pending command, busy task, nonzero depth,
and malformed row. Source review plus live evidence, not controller cleanup,
now proves final DOS-task completion. This supersedes the narrower r5 gate;
the historical startup diagnosis and S4 publication remain separate items.

#### Source-review repair: execution binding respects frontend retirement

Review of the broker admission/retirement boundary found a specific omission:
RetainFrontendRoot and AcquireConsoleContext reject frontend_closing, but
BindConsoleContext checked only that the owner process was still alive. A
previously issued execution capability could therefore bind during the interval
after the retirement barrier and before process exit. This is a project-owned
capability admission defect, not original DOS/WOW record policy and not an
explanation of the earlier pre-prompt timeout.

Extended base_service_reservation_test --frontend-root to retire the live
owner, prove the owner is still alive, and attempt binding its old execution
capability. The unchanged implementation fails at the new assertion; evidence
build/M0-T423/S4/retire-context-red.log, exit 1. Added the same frontend_closing
check to BindConsoleContext; it now returns ERROR_PIPE_NOT_CONNECTED without
changing the connection. All 24 inherited service modes pass, with per-case
retire-context-green--*.log files. Existing owner death, stale generation,
forged capability, helper rundown and valid live binding checks remain.

The real-RPC bootstrap test also obtains an execution capability before
retirement and rejects binding afterward. It passes on the private desktop
with the revised broker: O:/winnt/logs/m0-t423-s4-retire-context-rpc.txt reports
exit zero and its screen includes the explicit RPC rejection witness, native
37 result, target survival after creator death and normal retirement. No user
desktop interaction, target kill policy or guest changes are introduced.

The old seven-file p package and one-shot-checkpoint stay unchanged. Created
independent build/M0-T423/S4/q from it, replacing only basesrv.exe, and sealed
retirement-checkpoint.json as partial-verification-not-for-publication. Its
DOS17 integration now passes all 17 text/interaction/result-gated cases,
including EDIT exit followed by MEM: O:/winnt/logs/m0-t423-s4-retirement-dos17-summary.json.
The runner used observer-modal, PackageRoot R:/, physical ProcessPackageRoot q,
and the existing authored S4/G7.COM fixture, without changing original media.
Broker SHA256 is 5B5510F1F6D71DD7EC950E119BA2ACC42DD1B601A68B50084ABC08A8B488E8A1;
the other six candidate files remain identical to p. Prior p runtime results cannot be silently
relabeled as q results; coherent publication is still prohibited until the
affected cumulative gates are checked.

#### Retirement candidate: cumulative runtime verification

All results below use the seven files in retirement-checkpoint.json (q), not
the older p broker. Guest media are unchanged; tests use an unswitched private
desktop and temporary short-drive mapping when needed.

| Gate | Current evidence and result |
| --- | --- |
| Two twelve-target chains | build/M0-T423/S4/retirement-chains: both selected chains pass all prior nesting, identity, input/output, natural retirement and final DOS-record assertions. |
| Four lifetime cases | O:/winnt/logs/m0-t423-s4-retirement-life-{normal,frontend,launcher,worker}.txt and screen reports: actual test exits zero; normal direct result 37/orphan DOS 7, launcher-loss survival, frontend-close worker termination and worker-failure result 1067 retained. |
| Native eight | q/logs/m0-t423-s4-retirement-native8-* passes output, cooked input, shell, nested and interactive native targets, prior Console history, GUI boundary and separate character segments. |
| WOW headless three | q/logs/m0-t423-s4-retirement-wow-short-r2-* preserves WINMINE, SOL and WRITE NETWORK.DRV modal frontiers with no character frontend. This is the owner's headless comparison, not playable-application acceptance. |
| DOS/WOW isolation | q/logs/m0-t423-s4-retirement-wow-isolation.txt observes separate DOS/WOW workers and one frontend; exact WOW test-worker failure returns to MEM and original COMMAND completion. |
| New Console retirement | O:/winnt/logs/m0-t423-s4-retirement-newconsole-{mem,command,native}.txt: MEM 0, COMMAND /c ver 0 and native CMD 37 pass worker/frontend/window natural cleanup. |
| Host/guest/nested pipes | O:/winnt/logs/m0-t423-s4-retirement-pipes-r2.txt exits zero; original S34 matrix checks stdout, stdin, append and zero/one/two nested COMMAND pipelines against actual output files. |

Non-pass attempts are retained, not hidden: the first pipe invocation failed
in outer CMD before product launch because embedded quotes were escaped by the
observer's native argument builder; using the previously established space-free
absolute matrix invocation passes. The first physical-path WOW run exits 1067
before its frontier. The unchanged pre-fix p candidate reproduces the same
physical-path WINMINE exit (p/logs/m0-t423-s4-pre-retirement-wow-physical-winmine.txt).
This distinguishes the path-conditioned failure from the broker repair but
does not diagnose it or declare long-path WOW support. Both comparisons use
the same observer; ordinary short-path WOW retains its recorded baseline.

The first short-path WOW observation missed live processes because CIM returned
R:/ image names rather than physical O:/ names. Corrected the WOW and DOS/WOW
test scripts to validate matching artifact hashes and recognize both exact
paths; retained the failed attempt, cleaned its exact test processes, and used
a fresh prefix for the successful repeat. Last observed window inventories
are now retained even when no expected modal is found. No basename-only kill,
guest modification or product workaround was introduced.

These pass results update the affected cumulative evidence; they do not close
the historical pre-prompt diagnosis, final artifact/source reconciliation or
publication/commit/push. The historical pre-prompt failures also used R:/, so
the physical-path WOW observation is not their causal explanation.

#### Historical startup timeout: source-backed exclusions

Re-read the two failed observer reports, stream-inherit-trace.log, retained
stream-handoff-tested manifest/build logs and current original config.c plus
the BaseClient get-command adapter. Both failures occur before the observer
sees the first COMMAND prompt; its two queued input commands were never
delivered. The traced run completed the ASKING_FOR_PIF/ASKING_FOR_DOS_BINARY
request (state 260) with no returned command and no wait object. get-ok is
the adapter's final return marker; a command-ready callback requires nonzero
CmdLen, so this particular request does not enter that callback. Therefore
the later native-child stream-role handoff is not an evidenced cause of this
startup wait. The duplicate-WaitFrontend fix also remains a separate proved
defect, not an explanation retrofitted to this trace.

Original config.c next parses returned PIF/current-directory data, invokes
process_pif_exe, initializes memory/ROMs and then looks up the Console window.
That FindWindow retry sets i=6 and sleeps only 10 ms per unsuccessful retry;
its explicit Sleep budget is about 60 ms, not the observed 20-second timeout.
This excludes the retry count itself, not blocking inside a called host API.
Memory initialization, later I/O and a modal error remain unlocated possibilities;
none is declared the cause or patched speculatively. The old observer's
post-termination launcher stack cannot identify a live worker wait, and the
subsequently sealed stream-handoff manifest is not proof of the exact bytes
at the earlier failed attempt. Current seven-file identity and successful
tests are separately pinned and must not overwrite that historical limitation.

Next decisive evidence is a live worker/thread plus window snapshot from a
reproduced pre-prompt stall, captured by the already verified enhanced
observer before termination. This review narrows the hypothesis but does not
mark the historical condition repaired or waive S4's final disposition.

#### Strict cold-start process-path correction and six-case verification

The earlier R: launch-path-only process filter could miss a process whose
Win32_Process.ExecutablePath is reported as the physical O: package path.
Those earlier successful executions remain runtime evidence, but their
repetition counts do not by themselves prove independent cold starts. This
is a test isolation defect, not an established cause of the historical stall.

verify-frontend-cold-start.ps1 and Verify-CommandExitStatus.ps1 now accept
ProcessPackageRoot, verify the four runtime executable hashes match the launch
root, and include both exact paths in process admission/cleanup checks. The
cold runner checks absence before every case and after cleanup. It does not
accept a warm previous worker as a new startup or kill by basename alone.

Executed the cold runner with observer-modal.exe, PackageRoot R:/ mapped to
build/M0-T423/S4/p, ProcessPackageRoot set to that physical directory,
LogPrefix m0-t423-s4-physical-cold-r1 and Iterations 2. All six actual private-
desktop cases pass: direct-mem returns 0, interactive mem returns the original
COMMAND result 1, and native-zero returns 0, twice each. The six summary JSON
files and guest-screen reports are under O:/winnt/logs with that prefix.
The runner exits zero and removes the temporary mapping; no candidate is
published. These results supersede the earlier cold-isolation assertion,
not the unresolved causal attribution of the historical pre-prompt timeout.

Negative control: the same runner given the candidate launch root but
ProcessPackageRoot O:/winnt rejects the different run16 hash before launching
anything. Rechecked all seven candidate hashes against one-shot-checkpoint.json;
all are unchanged. The formal six-target Ninja dry run still has no work.

#### Final ownership/lifetime source review: bootstrap and direct waiting

Read frontend-exe/main.c, bootstrap_client.c, native_request_io.c,
native_request_client.c, native_console_request.c, native_console_launch.c,
session_service.c and run16-exe/frontend_scope.c against the approved split.
The bootstrap binds the inherited creator process to the named-pipe server,
registers the locally inherited notification with BaseSrv, validates protocol
and application versions and confirms the registered frontend PID. The only
bootstrap TerminateProcess is rollback before accepted handoff. Closing the
launcher's connection/capability is not a frontend termination request.

The service owns channel/request lists and all presentation teardown. Its
retirement condition checks original DOS usage and actual native Console
membership, then uses the broker retirement barrier; creator death alone
cannot retire an admitted busy session. run16's native wait uses the actual
target HANDLE/result and only afterward waits for a bounded presentation
receipt, whose failure cannot replace that result. Failed reply delivery
reclaims exported HANDLE copies, not a running target or its descendants.
The selected graph's positive and three negative ownership checks pass again.
These are reviewed source contracts supported by the previously recorded
bootstrap/lifetime/runtime tests, not new executions of those tests or an
audit of the still-future Window/display implementation.

#### Final link ownership and candidate/cache identity review

Question: does ordinary run16 still contain the old frontend, and do later
cache relinks invalidate the tested one-shot package? Inspected explicit
archive/link edges in build/M0-T423/S1/restart-formal-x86/build.ninja and the
complete PE bytes, not only source or file timestamps.

The checked-in test/component-integration/verify-frontend-link-ownership.ps1
with that BuildRoot passes: frontend-client.lib and run16 reach exactly four
frontend-owned client/materialization sources; ntvdm reaches none; frontend
reaches the service, dispatcher, capture/view, helper and client closure.
The check excludes build-only prerequisites (run16 depends on frontend.exe
being built but does not link its objects). Three in-memory negative controls
inject a renderer directly into run16, through its client archive, and into
ntvdm; all are rejected. No production graph or artifact is changed by these
controls. The component README now reflects this actual split instead of the
superseded transitional run16 link. This is graph evidence, not proof that
every Windows API import is appropriate or that remaining runtime gates pass.

Compared the seven tested one-shot files to their current formal caches.
run16, frontend, basesrv, dtmgr and WOW32 are byte-identical. ntvdm and VDMREDIR
have equal sizes and exactly four differing bytes each. PE32/i386 headers
identify the only changed fields as COFF TimeDateStamp (offset 296 in both)
and IMAGE_DEBUG_DIRECTORY.TimeDateStamp (offset 2693836 / 171236 respectively).
The debug directory RVA was independently translated through each section
table; its size is 28 bytes. Export-directory timestamps are elsewhere and
unchanged. No code, resources, imports, debug identity or other byte differs.
The current six-target formal Ninja dry run reports no work; the separate WOW
cache hash equals the tested package. This reconciles the later cache relinks,
but the publication candidate remains the exact tested one-shot bytes, not
the timestamp-different cache copies. No O:/winnt file was replaced.

Documentation governance and git diff --check pass. Historical startup
timeouts still lack a causal attribution; neither this structural review nor
the passing cold-start repetitions is reported as their repair. S4 publication
and functional closure remain pending that disposition and final review.

#### New-Console retirement and graphics return on the one-shot package

The existing run16-new-console-lifecycle.exe creates an unswitched private
desktop and launches CREATE_NEW_CONSOLE (Explorer-equivalent). With package R:
and expected frontend count at least one, MEM.EXE (0/one worker), COMMAND.COM
/c ver (0/one worker), and cmd.exe /d /c exit 37 (37/no worker) all pass.
O:/winnt/logs/m0-t423-s4-one-shot-newconsole-{mem,command,native}.txt asserts
zero live workers/frontends and zero Console windows before cleanup; broker
residency is allowed. This is actual natural retirement, not cleanup success.

Saved all seven ordinary inputs under build/M0-T423/S4/one-shot-video-inputs,
then reused verify-video-frame-delivery.ps1 with that directory as FormalBuild,
WowBuild and Backup, the existing independently authored S2/VFRAME.COM, enhanced
observer and temporary R: package. The observed-frontend variant additionally
uses the current formal frontend-video-observer.exe. Prefix
m0-t423-s4-one-shot-video-observed proves the non-launcher receiver gets the
known two equal pixel regions, distinct palette entries and subsequent TEXT
retirement. Prefix m0-t423-s4-one-shot-video-ordinary uses StandardFrontend and
proves graphics-to-text completion plus GRAPHICS_FRAME_RETURN_OK in the ordinary
package. Both pass, with logs under O:/winnt/logs. Neither is Window rendering
acceptance; that remains S6. The script restores all seven ordinary hashes in
finally; a separate manifest recheck passes and the short-drive mapping is gone.

These supersede the preceding pending same-checkpoint new-Console and graphics
items. Remaining S4 closure work is final source/build/requirement review,
disposition of historical unexplained startup timeouts, and verified coherent
publication/commit/push. S5 expanded hidden-backend and S6/S7 Window/mouse remain
separate, uncompleted scope. No production P or S4 closure is claimed here.

#### Ordinary frontend four-level chains, without observer replacement

The existing owner-chain gate required an instrumented frontend replacement.
That remains useful for frame-receiver proof but is not exact ordinary-package
acceptance. Verify-CommandExitStatus.ps1 now has a separate OrdinaryFrontend
mode, mutually exclusive with FrontendObserver. It clears frame diagnostics,
pins actual same-package --session frontend process handles from the observed
launch chain, requires one independent owner, and retains all original guest
text, exact executed-line and actual native-process exit-code assertions. It
does not relax the existing instrumented path or claim frame instrumentation
from ordinary-process presence.

Run on the unchanged one-shot package under temporary R: with observer-modal,
Cases frontend-chain-a,frontend-chain-b and OrdinaryFrontend. Both pass:
O:/winnt/logs/m0-t423-s4-one-shot-ordinary-chains-summary.json and per-case
.frontend-pids.json/.native-results.json plus screen snapshots. A returns
original DOS result 1; B returns native-root 23. Both record actual inner native
37/23 completions, two MEM outputs, exact post-return markers and a single
independent frontend session. build/M0-T423/S4/one-shot-ordinary-chains.log
retains gate output. This fills ordinary A/B acceptance without swapping any
of the seven product binaries; it does not claim the expanded S5 fault matrix.

#### Same-checkpoint stream matrix and termination-owner audit

The unchanged one-shot package passes the existing
test/integration/observation/s34_host_pipe_matrix.cmd under the enhanced observer and
private desktop. Launch: native SystemRoot/System32/cmd.exe /d /c
with one command string `call <absolute matrix path> R:` and working directory
R: mapped to build/M0-T423/S4/p. Evidence:
O:/winnt/logs/m0-t423-s4-one-shot-pipes-r3.txt, exit zero. Actual HF.OUT has
the native stdout marker, A1.OUT has two copies (append preserved), I1.OUT has
PIPE-IN-OK, and G1/G2/G3.OUT have the joined native stdin/stdout witness for
direct/one/two nested COMMAND pipelines. All are test outputs below p/tests.
The first two retained runs returned CMD syntax errors before product launch;
correcting the CMD executable spelling from forward to native backslashes
allowed the matrix to run. No product workaround or source change was made.

Termination-callsite review: run16/main.c's remaining KILL_ON_JOB_CLOSE guards
only the suspended startup interval. After PrepareWorker succeeds, its limit
is cleared and the job handle closed before normal execution. Its explicit
worker termination is likewise limited to !prepared or !resumed. The frontend
bootstrap can terminate only an unaccepted frontend, native backend cleanup
only its exact I/O helper, and the worker close watchdog only itself after the
authenticated frontend disappears. These sites do not add native descendant
termination. This source review complements the actual lifecycle tests above.

Current S4 gate disposition: ownership/transport, native eight, DOS17,
four lifecycle cases, WOW headless/isolation and stream matrix now have
one-shot-checkpoint evidence. Same-checkpoint mixed A/B chains, graphics return,
new-Console retirement, final source/build identity review and coherent delivery
still need consolidated final evidence. Historical startup attribution remains
unresolved; no S4 closure, production P or publication follows from this audit.

#### One-shot checkpoint WOW baseline and DOS/WOW isolation

The current one-shot seven-file package is tested under temporary R: with
observer-modal.exe and S2/worker-window-snapshot.exe; no guest or configuration
change. verify-wow-headless-frontiers.ps1 with prefix
m0-t423-s4-one-shot-wow retains all three prior NETWORK.DRV modal frontiers
(WINMINE, SOL, WRITE), one live WOW worker per case and zero character frontend.
The expected observer timeout is not an application-success result; this is
the owner's headless non-regression exception. Evidence is
build/M0-T423/S4/one-shot-wow.log and p/logs matching reports, window text and
pre-termination snapshots. Enhanced snapshots now also record the modal window.

verify-dos-wow-isolation.ps1 with prefix m0-t423-s4-one-shot-wow-isolation
passes on the same package: COMMAND launches WINMINE, the observer sees two
distinct DOS/WOW workers and one character frontend, then terminates only the
identified test WOW worker. The DOS parent executes MEM and returns its original
COMMAND result 1. Build-root one-shot-wow-isolation.log and p/logs reports
retain the output/identity proof. Temporary mapping is released; cleanup is
limited to candidate images. These fill current-checkpoint WOW migration gates,
not interactive WOW acceptance or S4 closure/publication.

#### Same-checkpoint execution versus frontend lifetime

Recompiled current test/integration/observation/frontend_loss_noio_test.c as x86 /MT;
build/M0-T423/S4/frontend-loss-noio-current-build.log records the build. The
test is copied only to the build package's tests/NOIOLIFE.EXE, using existing
authored tests/NOIO.COM without changing guest media. With R: mapped to that
package and the enhanced observer on a private desktop, run normal (--normal),
frontend-loss (no argument), --launcher-loss and --worker-loss separately with
a 30000 ms observation deadline. O:/winnt/logs/m0-t423-s4-one-shot-life-*.txt
and screen captures show all four assertion suites exit zero:

- Normal: direct native result 37, surviving nested DOS result 7, frontend
  retirement only after the last task; the worker is absent from the native
  hidden Console membership snapshot.
- Launcher loss: exit 91 is observed, frontend and guest remain alive, guest
  file work completes, then frontend retires.
- Frontend loss: associated worker exits even without guest Console I/O;
  direct launcher receives 1067 and the completion marker is absent.
- Worker loss: direct task receives 1067 and frontend retires.

Old and per-case marker files are preserved under
build/M0-T423/S4/one-shot-life-markers. Controller preparation emitted four
nonterminating Join-Path warnings for R: before mapping; all four runtime
cases nevertheless executed. A separate authoritative post-run query constructs
both physical and alias image paths without drive lookup and confirms no test
processes remain, R: is released, and all seven one-shot hashes are unchanged.
These are current package lifecycle results, not forced cleanup as acceptance.
No publication, production P or S4 closure yet.

#### One-shot checkpoint native and enhanced cold-start gates

Re-read every file hash from one-shot-checkpoint.json before execution; all
seven package files match. The enhanced observer-modal.exe then runs the three
cold cases through verify-frontend-cold-start.ps1 -Iterations 1 under the
temporary R: mapping. O:/winnt/logs/m0-t423-s4-modal-cold-1-* records direct
MEM=0, COMMAND/MEM=1 and native-zero=0. No timeout recurs, so this provides no
new attribution for the historical startup failure. Mapping and exact test
processes are released after the run.

On this same unchanged package, verify-native-root-console.ps1 with both
BuildRoot and PackageRoot set to build/M0-T423/S4/p and enhanced observer passes
all eight cases. build/M0-T423/S4/one-shot-native8.log and p/logs with prefix
m0-t423-s4-one-shot-native8 retain direct output 37, interactive input 23,
shell zero, nested native 23, inner interactive 37/outer 23, preserved history
19, GUI result 37 and separate character frontends across three GUI boundaries.
These are actual screen/result/identity assertions, not process-exists checks.
The exact test broker is ended after the gate; no O:/winnt binaries change.
Other final same-checkpoint gates and historical startup attribution remain
open, so no functional closure or publication is inferred.

#### Distinguish a modal startup wait from a thread deadlock

The historical PIF trace does not locate the subsequent stall. The observer
previously retained stacks but no window inventory, so a modal startup error
on its unswitched desktop could not be excluded. Timeout capture now records
current-desktop top-level window PID, class, visibility and window-manager
caption before launcher termination. It refuses enumeration unless the current
desktop has the observer's NTVDMConsoleTest- prefix. It sends no WM_GETTEXT,
does not switch desktops and does not read the user's interactive desktop.
This adds diagnostic evidence only, not a product timeout or repair.

The independent startup_modal_fixture.c and checked-in
verify-startup-modal-observer.ps1 prove the new observation path: actual
MessageBox class #32770, visible, exact marker caption and the launched PID
must appear before watchdog termination. x86 builds are retained in
build/M0-T423/S4/{observer-modal,startup-modal-fixture}-build.log. Run with
those two EXEs and report O:/winnt/logs/m0-t423-s4-modal-observer-selftest.txt
passes the intentional timeout/identity/window assertions. The initial 2000 ms
request was correctly rejected by the existing observer's 10000 ms minimum;
the final fixture uses that minimum, without changing watchdog policy.
Use observer-modal.exe for subsequent startup investigations; observer-live.exe
remains preserved for older evidence. This self-test does not prove that a
dialog caused the historical product timeout, and does not close S4.

#### Current-graph frontend transport gate

Eight existing focused targets compile against current migrated sources;
build/M0-T423/S4/migrated-focused-build.log retains the actual incremental
links. The checked-in component-integration/verify-frontend-transport-contracts.ps1
runs eleven cases on an unswitched private desktop, requires exact exit values
and capability-specific screen witnesses, and refuses to overwrite run logs.
It covers Console operations, copied graphics, mocked pointer dispatch,
separate client/service lifetime, request-client negatives, native capture,
helper failure/cancellation, channel teardown, and worker transport closure.
Broker identity/guest execution are outside this focused gate and retain their
separate integration requirements. Pointer checks are explicitly mock-host.

Run with BuildRoot build/M0-T423/S1/restart-formal-x86, Observer
build/M0-T423/S4/observer-live.exe and LogPrefix m0-t423-s4-transport-gate-r2:
all eleven cases pass (build/M0-T423/S4/transport-gate-r2.log and individual
O:/winnt/logs reports/screens). The normal worker-close substitute deliberately
returns 73; the stalled-close case returns CONTROL_C_EXIT (c000013a); broken
pipe returns zero only after explicit repeated-error and cleanup assertions.
The first runner attempt stopped on a wrapped screen witness, not a product
failure. Its retained report shows the full phrase across two screen rows;
the runner now removes observer row labels/whitespace for matching, while
still checking the exact process outcome. No runtime source or package change.
This strengthens reproducible migration acceptance, not historical timeout
attribution, complete S4 closure or publication authorization.

#### Migrated production channel lifetime regression

The source/wait audit found an acceptance gap, not a proved startup cause:
console_channel_lifetime_test.c still called the old three-argument channel
constructor and expected a blocking empty read. It was not selected by the
formal graph. The migrated production dispatcher holds the frontend I/O lock
and deliberately uses ReadConsoleInputExW NOWAIT; the previous assertion was
obsolete. No current channel-lifetime pass could be inferred from its old EXE.

The fixture now creates the real native frontend, binds each actual channel,
checks an empty input response has zero records immediately, and retains the
existing EOF/stop, oversized request and actual worker-death assertions. Only
broker attachment remains substituted. The generator selects the reproducible
console-channel-lifetime-test.exe target; production runtime code is unchanged.
An initial missing test header caused a compile failure, corrected before the
successful build (build/M0-T423/S4/channel-lifetime-build-fixed.log).

Run: S4/observer-live.exe launches that formal-cache target with its cache as
working directory, MVDM_OBSERVER_PRIVATE_DESKTOP=1 and a 20000 ms deadline.
O:/winnt/logs/m0-t423-s4-channel-lifetime-migrated.txt records exit zero; its
.console.txt contains the 85-case PASS witness. Joined threads, ready-on-EOF,
ERROR_BROKEN_PIPE, real worker death and unchanged warmed handle count are
asserted, not inferred from exit alone. No desktop switch or publication.
This narrows the verified teardown boundary; it does not attribute the older
startup timeout or prove the complete S4/S5 matrix.

#### Repeated delivery, cold starts and incremental graph stability

The real-RPC fixture base_client_rpc_first_test.c --frontend-wait-parent now
checks a second WaitFrontend after successful delivery: ERROR_ALREADY_EXISTS
and empty outputs, through the actual broker transport. The formal x86 graph
now includes base-client-rpc-first-test.exe so this is reproducible rather
than an unrecorded manual link. Private-desktop evidence
O:/winnt/logs/m0-t423-s4-one-shot-rpc.txt and its screen capture pass all three
witnesses: terminal duplicate wait, original command receipt, and delayed
authenticated attachment. Build evidence is one-shot-rpc-graph.log and
one-shot-rpc-build.log below build/M0-T423/S4.

verify-frontend-cold-start.ps1 -Iterations 6 passes eighteen fresh-broker
cases on the one-shot checkpoint: direct MEM, COMMAND/MEM and native zero,
under O:/winnt/logs/m0-t423-s4-one-shot-cold-{1..6}-*. The live-timeout observer
is selected. These repeats do not explain or waive the earlier intermittent
startup timeout; no failure stack was produced because it did not recur.

Regenerating the formal graph exposed avoidable rebuilds. The generator now
preserves identical ROM resource and provider DEF bytes and timestamps. The
first no-op check still failed: Ninja identified an unchanged implicit import
library older than its resource input. MSVC does not rewrite an unchanged
import library; restat on the worker and redirector DLL link rules prevents
perpetual relinking without weakening input dependencies. The checked-in
test/component-integration/verify-generated-input-stability.ps1 regenerates
twice, checks both input hashes/timestamps and requires all six targets in
the formal graph to report no work. It passes; evidence is
build/M0-T423/S4/generated-input-stability-test.log, with the earlier negative
generated-input-noop.log and diagnosis/repair generated-input-restat-*.log.

This build-only correction does not change runtime source semantics. The
formal cache was relinked, but the one-shot runtime package and its manifest
remain unchanged; exact newly linked artifacts are not claimed runtime-tested.
WOW uses its separate graph. There is no O:/winnt publication, production P,
or S4 closure in this increment.

#### One-shot delivery must not wait for a second capability

WaitFrontend's retry condition included ERROR_ALREADY_EXISTS even though
TakeFrontend returns that status only after the worker consumed its route.
There is no second capability publication for that route. An added actual
service test in base_service_reservation_test.c --frontend-delegated calls
WaitFrontend after successful delivery and requires immediate status 183 with
all outputs empty. The red build reports wait 258 (timeout); even root rundown
did not make this invalid second wait a successful delivery. Red evidence:
build/M0-T423/S4/duplicate-wait-red.log.

The adapter now waits only for ERROR_NOT_READY, preserving TakeFrontend's
terminal already-delivered result. No original mirror, task policy or running
task timeout changes. Green tests cover duplicate delivery plus the existing
first-wait root-loss and requester-loss cancellation cases:
duplicate-wait-green--frontend-{delegated,wait-root-loss,wait-request-loss}.log.
The delegated case records wait 0, error 183, empty outputs; normal original
command authorization and launcher/root lifetime assertions remain intact.
Full x86 formal/WOW dependency builds pass in duplicate-wait-formal-build.log
and duplicate-wait-wow-build.log. The latter needs no new WOW output.

This is not attribution of the earlier intermittent startup timeout. Its
retained trace reaches get-state 260 (ASKING_FOR_PIF | ASKING_FOR_DOS_BINARY),
get-rpc 0 and get-ok 0. That RPC returned rather than hanging inside Get;
the retained launcher stack alone does not identify the later worker wait.
Current entry order is standalone begin/first frontend acquisition before
host_main/config's PIF request. Do not label this one-shot negative-path fix
as a proven repair of that startup symptom.

The preceding coherent-checkpoint seven files remain in
build/M0-T423/S4/coherent-video-backup with verified hashes. The mutable p
package has been refreshed from the new full link for cumulative verification;
its preceding checkpoint results do not automatically certify this change.
O:/winnt remains untouched and S4 stays open.
The refreshed ordinary package passes all seventeen text-gated DOS cases in
O:/winnt/logs/m0-t423-s4-one-shot-dos17-summary.json. Its seven hashes are pinned
in build/M0-T423/S4/one-shot-checkpoint.json as partial verification, not a
publication manifest. Published S2 hashes remain unchanged.

#### Coherent-link lifecycle and cold-start checkpoint

After the new-Console repair, the full formal x86 target set was relinked
(`build/M0-T423/S4/newconsole-full-link.log`); the WOW dependency check required
no work (`newconsole-wow-link.log`). The build-only package was refreshed with
all seven outputs. Earlier package hashes do not certify this refreshed set.

- `m0-t423-s4-newconsole-life-{normal,frontend-loss,launcher-loss,worker-loss}`
  passes all four real NOIO lifecycle cases: normal retirement, surviving
  launcher loss, original worker close after frontend loss, and explicit
  failed task completion after worker loss.
- `m0-t423-s4-newconsole-chains-summary.json` passes all six mixed chains,
  including typeahead and both four-level topologies. Native process witnesses
  retain intermediate 37/23 results; root results alone are not the oracle.
  These cases use the rebuilt frame-observer frontend; the ordinary frontend
  was restored afterward. This does not certify untested fault permutations.
- `m0-t423-s4-cold-live-{1..8}-{direct-mem,mem,native-zero}` passes 24 isolated
  cold starts with ordinary binaries and fresh broker/frontend/worker state.
  This is repeated-start coverage, not proof of the historical timeout cause.
- `m0-t423-s4-coherent-dos17-summary.json` passes all seventeen text-gated
  DOS cases on the ordinary refreshed package, including EDIT, MEM, nested
  COMMAND, native streams/EOF and the guest-owned exit-seven witness.
  `build/M0-T423/S4/coherent-checkpoint.json` records the seven package hashes
  and these partial-verification identities; it is not a publication manifest.
- Build-package logs `m0-t423-s4-coherent-native-*` pass all eight native CLI
  cases using verify-native-root-console.ps1: actual input/output and results,
  native nesting, inherited history/geometry, GUI capability filtering, and
  distinct C identities across three consecutive GUI boundaries with the
  original identity restored on return.
- New test/integration/verify-wow-headless-frontiers.ps1 makes the three
  owner-waived headless comparisons reproducible. Build-package logs
  `m0-t423-s4-coherent-wow-{winmine,sol,write}` observe each actual NETWORK.DRV
  modal on an unswitched private desktop, no character frontend, and a live
  modal until the bounded observer deadline. All three baselines are retained;
  none is application success or interactive WOW acceptance. Cleanup targets
  only the isolated package images, never arbitrary descendants.
- `m0-t423-s4-coherent-video-*` proves known guest pixels/palette reach the
  independent frontend receiver and later text return. Its observed frontend
  differs only by test frame logging. The separate `-video-ordinary-*` case
  repeats successful guest completion and final text with ordinary binaries;
  neither claims Window rendering. Both restore the seven-file build package.
- `m0-t423-s4-coherent-pipes.txt` passes the existing S34 host, guest and nested
  COMMAND pipe/overwrite/append/input matrix, which asserts actual output-file
  contents before returning zero.

The observation harness now records direct-child image/thread/stack state
before terminating a timed-out launcher, since termination can cancel IPC and
erase the original wait relation. Every live-child suspend increment is
restored. `m0-t423-s4-observer-live-selftest.txt.timeout-live.txt` proves the
pre-termination phase and live fixture-child stack using the reservation
fixture's bounded sleep role. Its timeout is intentional harness evidence,
not a product pass. The harness is build/M0-T423/S4/observer-live.exe.

Unless explicitly named build-package logs, report prefixes above are under
O:/winnt/logs; build-package logs are in build/M0-T423/S4/p/logs. No candidate was
published, no production P was made, and the remaining S4 gates stay open.
All six O:/winnt files still match the S2 publication manifest; frontend.exe
is absent there. Documentation governance and diff-whitespace checks pass.

#### New-Console registration and retirement repair

`verify-frontend-cold-start.ps1` repeats independently cold direct MEM,
interactive MEM and native VER, cleaning only exact candidate paths between
cases. `m0-t423-s4-cold-v2-*` passes twelve cases, but does not explain the
historical intermittent startup timeouts.

Extended `run16_new_console_lifecycle.c` pins frontend/helper processes as
well as workers and checks their natural exit before test cleanup. It never
attaches to the subject Console or switches its private desktop.

`m0-t423-s4-explorer-mem.txt` returned 21 before guest execution. Original
srvvdm.c BaseSrvUpdateDOS deliberately omits the pair event for new DosSesId:
the client waits on the worker process. RetainCommandWorker now accepts that
route only after original Check/Update and an authenticated reservation,
checking the selected worker is alive. Unregistered or completed requests
remain rejected; no synthetic completion event was introduced.

The first repair exposed premature frontend retirement and CONTROL_C_EXIT
(`m0-t423-s4-explorer-mem-fixed.txt`). Original BaseSrvUpdateVDMSequenceNumber
requires NULL plus DosSesId before the first PIF binds hConsole. The adapter
had passed its reserved transport Console identity, leaving the record's
sequence zero and invisible to frontend usage. ServiceConnect now selects the
original NULL/DosSesId lookup. No mirror body, guest or scheduler changed.

Expanded detached-reservation tests prove pre-Update refusal, live registered
worker selection without a pair event, exact original sequence publication,
and rejection after death. Red: build/M0-T423/S4/new-console-red-unit.log;
green: build/M0-T423/S4/new-console-sequence-unit.log. Actual lifecycle reports
`m0-t423-s4-explorer-{mem,command}-sequence.txt` pass exit zero, one worker,
frontend retirement and zero remaining Console windows. Native new-Console
exit 37 passed in `m0-t423-s4-explorer-native.txt`. These lifecycle assertions
do not replace text-gated DOS17. The changed broker subsequently passes
`m0-t423-s4-newconsole-dos17-summary.json` (17/17) and all 24 service fixture
modes (`build/M0-T423/S4/newconsole-final--*.log`). The negative post-death
fixture permits original reservation ERROR_NOT_FOUND after asynchronous
reclamation as well as live-reservation PROCESS_ABORTED/NOT_READY; all require
no returned worker handle. This corrects a test race, not product semantics.

Control-path audit found original nt_event CntrlHandler ignores C/Break and
nt_process_keys synthesizes Break make from its release record. Detachment
alone is not proof of a missing guest callback; the stale attached-worker
comment cannot justify introducing a second key path. Control matrix remains
assigned to the existing S5 gate, with regression findings repaired in S4.

#### Bootstrap v2 and WOW isolation checkpoint

Bootstrap reply v2 contains status/version, not an exported handle number.
The caller retains its own wait-only notification duplicate; the child has no
PROCESS_DUP_HANDLE permission on the caller. Failed handoff closes known local
resources, never a peer-supplied handle number.

`m0-t423-s4-bootstrap-v2-normal`, `-startup-rejections`, and `-startup-timeout`
pass real RPC/bootstrap tests. Five rejection cases cover protocol/application
mismatch, denied status, truncated reply and an unregistered endpoint, with
empty returned state and no handle growth. Independent process-creation warmup
does not exercise bootstrap, preserving first-bootstrap-call leak coverage.
The coherent build-only v2 package passes DOS17 and all eight native CLI cases
(`m0-t423-s4-bootstrap-v2-native-*` in the build-package logs).
The rebuilt frontend-only observer also passes all six mixed chains in
`m0-t423-s4-bootstrap-v2-chains-summary.json`, including both four-layer
chains, input typeahead, one frontend identity and native exit codes 37/23.
The ordinary frontend binary was restored in the isolated package afterwards.

`build/M0-T423/S4/wow-isolation-service.log` proves WOW launcher/worker cannot
join a valid character frontend/context; original WOW Get/Exit still succeeds.
`test/integration/verify-dos-wow-isolation.ps1` additionally executes COMMAND
-> WINMINE to the NETWORK.DRV modal, observing two workers and one character
frontend. Terminating the identified test WOW worker is followed by real MEM
output and COMMAND exit 1. See build-package log
`m0-t423-s4-dos-wow-isolation-v2.txt` and its screen/window companions. This is
isolation evidence, not a deeper WOW frontier. No desktop switch, guest change,
ancestry kill or product publication. Earlier cold-start timeouts remain open.

#### Detached worker and independent observer checkpoint

Latest stream-handoff results supersede the earlier native-zero failure below:

- The worker describes only its local endpoints in the one-hop versioned
  `NTVDM_COMMAND_STREAMS_V1` record and gives the launcher inheritable wait-only
  copies. Files/pipes stay unchanged. The launcher first authenticates frontend
  and execution membership, rejects malformed roles or reclassification of
  real files/pipes, and consumes the metadata before further launch. This is
  stream description, not an authorization token. GUI/guest environment
  materializers strip it too.
- `build/M0-T423/S4/stream-scope-unit.log` covers role consumption, pipe
  preservation, malformed masks and scope lifetime. x86 product/observer
  builds and original COMMAND suspend/reentry source-order guards pass.
- `m0-t423-s4-stream-handoff-dos17-summary.json`: 17 actual output/input/result
  cases pass, including EDIT then MEM. `m0-t423-s4-stream-handoff-chains-summary.json`:
  six mixed chains pass single frontend identity, typeahead and four-level
  return results. Build package logs `m0-t423-s4-stream-native8-*` cover eight
  native cases, history and GUI-separated character-session identities.
- `m0-t423-s4-stream-pipe-matrix.txt`: exit zero with verified file contents
  for host pipes, guest overwrite/append/input/pipes and one/two nested COMMAND
  pipelines. The existing S34 matrix now accepts a package argument to run in
  build rather than modify the published package.
- `m0-t423-s4-stream-lifetime-{normal,frontend-loss,launcher-loss,worker-loss}`:
  four lifecycle cases pass with worker outside hidden Console membership.
  `m0-t423-s4-stream-wow-verified-{winmine,sol,write}*` retains NETWORK.DRV
  modals, live workers and no character frontend. The initial WOW snapshot
  used the inner observer PID instead of the outer private-desktop creator
  and failed OpenDesktop with 2; it was inconclusive. Corrected observations
  use the actual outer observer process handle/PID, not a guessed desktop.
- `build/M0-T423/S4/stream-handoff-tested.json` pins the tested build-only
  seven-file package. A subsequently relinked VDMREDIR cache has not been
  silently substituted for the tested package copy. Coherent final-artifact
  verification is still required before publication.
- Earlier cold-start timeouts remain open. The test observer now captures
  direct-child stacks on timeout and restores its temporary suspensions.
  `m0-t423-s4-startup-child-{mem,nested-mem,edit}*` passes with it, but does not
  prove the earlier intermittent condition fixed. No P, S4 acceptance,
  publication or T closure is claimed.

- `m0-t423-s4-independent-frame-*` proves actual indexed graphics, palette
  and text return at a frontend PID distinct from run16; the uninstrumented
  `m0-t423-s4-production-frame-*` retains the guest completion marker.
  `m0-t423-s4-independent-chains-summary.json` contains six mixed-chain
  passes. These results precede worker detachment, not current acceptance.
- `m0-t423-s4-worker-console-red.txt.console.txt` proves the old worker was
  attached to the native hidden Console. This retained frontend membership
  after native result 37 and nested DOS result 7. Detached workers now use
  local kernel-object identities for original CONIN$/CONOUT$ API calls;
  they must not acquire a private fallback Windows Console.
- `m0-t423-s4-local-console-identities*` tests typed endpoint handles and
  duplicates. `m0-t423-s4-identities-direct*` proves direct MEM output.
  `m0-t423-s4-console-identities-{normal,frontend-loss,launcher-loss,worker-loss}`
  passes native 37 / nested DOS 7, launcher-loss guest survival, actual
  frontend-close handling, and worker-failure result 1067. Normal mode asserts
  the worker is absent from native Console membership.
- Nested MEM subsequently regressed: `m0-t423-s4-nested-check-trace.log`
  proves the inner launcher selected a new DOS session and attachment failed
  with 21. The authenticated execution relationship now supplies the private
  NT4 PEB Console projection; inner launchers no longer allocate a Console.
  `m0-t423-s4-projection-repeat-mem*` passes actual MEM output/result 1.
- The preceding `m0-t423-s4-projection-mem*` timed out before guest startup;
  this remains unresolved and is not erased by the repeat. The latest full
  `m0-t423-s4-detached-dos17` passes empty but fails native-zero: `ver` output
  is absent. Worker-local endpoint identities still cross the child standard
  stream boundary without an explicit interactive-stream role. The native
  receiver accepts only real file/pipe/character handles. This handoff must
  be corrected while preserving actual redirection, not by assigning a new
  Console to the worker or suppressing output assertions.
- Current artifacts remain build-only, uncommitted and unaccepted. No
  O:/winnt publication, production P or S4 closure has occurred.

DOS and native character-segment checkpoint:

- An isolated package was copied below build/M0-T423/S4/p; guest/configuration
  bytes are unchanged. Initial candidate-package and p paths fail worker
  startup with 161: package_layout.c preserves the original COMMAND 64-byte
  shell string, which contains the root twice. This was not a frontend failure.
  Tests temporarily map the verified-unused R: to that build directory, with
  exact candidate cleanup and mapping removal in finally. No runtime directory
  is created outside build, no original path check/guest byte is changed, and
  no candidate is published to O:/winnt. The original six binaries stay intact.
- m0-t423-s4-dos-mapped-mem shows actual guest MEM output/result zero.
  m0-t423-s4-independent-dos17-summary.json records all 17 expected/actual
  matches, with mandatory guest text/input witnesses. COMMAND/EDIT/MEM,
  nested/repeated tasks, native streams/EOF and guest result seven all pass.
  Tested run16/frontend hashes are the preceding GUI-filter checkpoint;
  ntvdm.exe is F0688E54368377EF3DEDB4880E133B15960B76E5138EF7191FAF497C4A488613.
  WOW32.DLL in this DOS-only staging package remains the published baseline;
  this is not a fresh WOW or full coherent seven-binary acceptance.
- New frontend-segments.cmd runs actual C -> run16 -> GUI -> run16 -> C and
  returns to the first C. frontend-bootstrap-test --identity authenticates the
  inherited capability through real BaseSrv and reports the pinned frontend
  PID; it does not infer ownership from environment values or process ancestry.
  The GUI fixture verifies both locators absent and uses redirected output.
- The initial chain failed at native-submit with 13. Opt-in diagnostic evidence
  m0-t423-s4-native-segments-04-trace.log captures the actual successful font
  query as 0,16 with valid 120x30 geometry. apply_font wrongly rejected width
  zero before calling Windows. Microsoft console [get/set implementation](https://raw.githubusercontent.com/microsoft/terminal/main/src/host/getset.cpp)
  returns the unscaled font size and passes the supplied font to its renderer;
  this source is API-boundary evidence only, not imported code. The repair
  changes X<=0 to X<0, forwarding zero unchanged, not inventing a pixel width.
  Negative width, zero height and malformed structures remain rejected.
  The temporary seed diagnostic was removed after attribution; only existing
  opt-in launcher-stage tracing was extended for native admission failures.
- m0-t423-s4-native-segments-05-gui-segments.txt and .console.txt pass:
  BEFORE=21540, INNER=11404, AFTER=21540, direct GUI/outer result 37. The existing
  C frontend survives the GUI-separated C segment and is not joined by it.
  This covers ordinary native C/G/C, not Win16 GUI or arbitrary third-party
  explicit Console allocation behavior.
- m0-t423-s4-zero-font-helper exits zero after executing seed_geometry's new
  zero-width positive/negative assertions and the complete actual-helper suite,
  including 604-record input reclaim, control events and cancellation. Its
  later resize test clears earlier text, so the final screen alone is not the
  font assertion: the checked sequential test entry and zero exit are required.
- Zero-font checkpoint run16.exe SHA256:
  619F4F3C8176F0163008331CB7434D7877DF7471B54C53095D3AB41A1AECD4E5;
  frontend.exe: 5E9B96C707D80368C1E7EF549DC1715E80BBC48D687D0A5EF326F05E88DB4543.
  m0-t423-s4-zero-font-dos17-summary.json was inspected: all 17 expected/actual
  results match, with guest output assertions. This precedes the later bounded
  bootstrap change below; it is not its cumulative regression result.
- m0-t423-s4-three-gui-segments-gui-segments proves three successive native GUI
  launches strip both capabilities. BEFORE=25852, INNER=28728, AFTER=25852,
  three GUI markers and direct result 37 are asserted, not merely observed.
- The WOW graph now declares ntvdm.lib as an implicit link dependency, names
  the actual wow32.lib output and uses restat for unchanged import-library
  timestamps. Fresh x86 link succeeds; a second dry run reports no work.
  WOW32.DLL SHA256 is
  A8ABCF9D4637170075992A9318B0A194C19C8E41895FA2DF7A0AC71B8A8ACCA5.
- m0-t423-s4-independent-wow-{winmine,sol,write}.txt and .windows.txt use
  this fresh DLL with the zero-font candidate under the temporary build-only
  R: mapping. All three workers are alive at the 16-second sample with the
  original Cannot find NETWORK.DRV modal; no frontend.exe exists. The observer
  then reaches its deadline. This matches the permitted headless S2/S3 frontier,
  not application success or mixed Win16-to-character-session isolation.
- A live, silent bootstrap peer could previously hold the launcher forever.
  A ten-second waitable timer now cancels only the pre-handoff pipe read and
  returns ERROR_TIMEOUT; existing rollback terminates only that unaccepted
  frontend. No handed-off target receives a lifetime deadline. The real
  frontend-bootstrap-test --startup-timeout child remains deliberately silent
  and proves bounded failure and cleared connection handles. Ordinary bootstrap
  and all eight native regressions pass with m0-t423-s4-startup-bounded prefix.
  Updated run16 SHA256:
  A1B9492685F7AE260A24E82D30DBC2F0349BCA3ACA26BAC1BB8DBC0A1F246351;
  frontend SHA256:
  958D29BD27E8D48DDF12FB97480AB71B87E4561E22E4DA1044ED4F7C87EE66F3.
- m0-t423-s4-startup-bounded-negative.txt and .console.txt preserve the silent
  peer test's zero exit and explicit timeout witness. The updated seven-file
  build-only package passes m0-t423-s4-bounded-dos17-summary.json: all 17 exact
  result comparisons and guest-text assertions. Test-owned cleanup now includes
  frontend.exe by exact package path. The R: mapping is removed after the run.
  Documentation governance passes; the six published S2 hashes still match
  session-close-tested.json and no O:/winnt/frontend.exe has been deployed.

Still pending: Win16 session isolation, mixed-chain fault/admission races,
malformed bootstrap cleanup, complete input retirement, observer migration and
cumulative runtime/publication gates. S4 stays active; no P/closure claimed.

Win32 GUI boundary follow-up:

run16 now reuses the existing restricted native-launch materializer for GUI
targets with both frontend/execution capabilities absent. This removes inherited
route locators and limits inherited handles to requested standard streams;
classification and actual-process wait remain launcher-owned. No new frontend
is joined or created for that GUI target. Obsolete local startup copying was
removed. Win16 task-boundary handling and the full two-C-segment test remain open.

The initial GUI fixture returned 92 because it tried to write a Console handle
without attaching a Console (m0-t423-s4-gui-filter-01-gui-boundary). Its two
capability-absence checks had already passed. Corrected test uses a redirected
file, which CMD then types; production does not attach GUI to a Console to
satisfy a false test premise. test/app/frontend-gui-boundary.cmd and the GUI
subsystem fixture now verify both stripped locators, writable redirected output,
and result 37 through inner run16 and outer CMD.

All seven cases in verify-native-root-console.ps1 pass with prefix
m0-t423-s4-gui-filter-02, including the unchanged six native regressions. Latest
tested run16.exe SHA256 is
477CC31D17D893E5C9E01A65441BCDF85E660DF40185FE237633DBE9F1F302B0;
frontend.exe remains E997FBCAA00AB094AAB44269A42E700E912BE0FFFB3B93B8D51B6610002F1388.
GUI fixture SHA256 is
66C8AA60CC0866005CC8F4E50B56F2EDA43C768B4366CFBC7C6ACDA3DA0D6FF6.
This is not full GGG-CCC-GGG-CCC, DOS or Win16 acceptance. O:/winnt remains
unchanged; candidate files stay in the admitted build cache.

Preceding ordinary-client checkpoint:

- run16 frontend_scope is bootstrap/join/submit/direct-target-wait only. Its
  formal link excludes renderer, capture, helper server, channel and service
  objects; frontend.exe owns them. The source manifest reflects this split.
- The original single-launcher Console fact is captured before frontend attach,
  preserving DOS startup classification; migrated DOS runtime remains untested.
- Red witness m0-t423-s4-client-switch-01-output.txt: exit 37 is correct but
  .console.txt is empty. The launcher exited before final presentation. Private
  native-request v2 exports a synchronize-only receipt with the actual process
  handle. Frontend performs the existing bounded final refresh; launcher waits
  at most two seconds for receipt/frontend loss after reading the actual exit
  code. It does not wait for session retirement or descendants; an I/O failure
  cannot overwrite the direct process result.
- m0-t423-s4-client-receipt-01-{output,input,shell,native-nested,
  native-interactive,history}.txt and .console.txt pass all six checked-in
  native CLI assertions. Inner interactive 37 returns to outer CMD; root 23,
  history 19 and prior shell history/80x300 geometry are verified.
- frontend-scope-lifetime-test passes with an explicitly test-owned service;
  launcher release does not stop its live channel. frontend-request-client-test
  passes actual CMD 37 and five negative reply cases without a UI dependency.
- m0-t423-s4-client-receipt-bootstrap.txt passes final text, distinct owner,
  creator death without target/frontend termination, target 41, normal frontend
  retirement and broker loss. m0-t423-s4-client-receipt-faults.txt passes retained
  completed 37/0/259, live-target survival and bounded stalled-helper teardown.
  Both have screen witnesses; no user desktop was switched.
- Tested x86 run16.exe SHA256:
  5E3467C754E8BF62E9DF8DDD61BFE425E5D64937968A83EBC47C06C0E41C60B6.
  frontend.exe SHA256:
  E997FBCAA00AB094AAB44269A42E700E912BE0FFFB3B93B8D51B6610002F1388.

Still open: GUI capability filtering/separate character segments, original
DOS/native reentry and retirement, startup/admission races, complete final-input
handoff, intermittent helper input-record assertion and cumulative gates. The
run16-video-observer remains transitional; its hook must move to the actual
frontend before providing migrated production evidence. No P/commit or runtime
deployment is claimed. The earlier checkpoints below retain historical hashes.

Independent-runtime retirement checkpoint (later than primitives below):
frontend.exe now selects frontend_service_start_process. The existing pump
also samples usage every 100 ms; this is observation latency, not an idle
timeout policy. The pinned creator protects only the interval before the first
admitted I/O request. Thereafter requests, original DOS records and actual
hidden-Console users decide lifetime, regardless of creator/direct-target life.
Without an admitted request, creator death allows the unused frontend to retire.
Completed request threads are joined before the broker retirement barrier;
idle DOS channels stop before native final presentation/input reclaim. Input
forwarding checks stop after acquiring its lock, so it cannot consume input
again after reclaim. The existing standalone-loop caller remains transitional.

test/app/frontend_bootstrap_test.c now exercises actual frontend.exe/helper
normal retirement. CMD emits FRONTEND-FINAL-37 and exits 37; the fixture waits
for frontend exit zero and reads the visible Console buffer to assert that
last text. A separate fixture launcher creates frontend and a real blocked
native target; after both are pinned and ready, the test kills only its own
launcher, verifies both target/frontend survive, then releases the target.
Target returns 41 and prints TARGET-SURVIVED-CREATOR; frontend retires with zero.
The other independently bootstrapped frontend still verifies broker-loss exit.
Evidence: m0-t423-s4-creator-loss-retirement.txt and .console.txt, exit zero.

Existing frontend-scope-lifetime-test passes its transitional contract. The
private-desktop native-console-frontend-test regression also passes retained
completed 37/0/259, live-target survival on helper death/cancel, and bounded
stalled-helper cleanup; evidence m0-t423-s4-drain-frontend-regression.txt plus
.console.txt. This preserves the independent direct-target result contract.
Current x86 /MT hashes: frontend.exe
656B5FE4CA59C9B53404AB9D80F1E465606CB93C88741BD02272307CCEA4D55B;
frontend-bootstrap-test.exe
4B8B0A425EA8675AD83A7F64B04346A515D1F5122285C6525C099BC60E1DE0EA.

Not yet proved: ordinary run16 client-only selection, DOS runtime retirement,
GUI-separated groups, bootstrap cancellation before admission, final-input
handoff under the normal shell, and native nested descendants under this full
coordinator (the prior helper-membership fixture proves only its count).
In particular ordinary CLI completion must order presentation/input handoff
without waiting for the whole session when other users remain. Do not infer
that safety solely from this private bootstrap fixture. No runtime publication.

DOS usage and retirement-barrier checkpoint:
OpenNtBaseServiceFrontendUsage authenticates the registered frontend, reads
only its pinned worker routes and the original DOSRecord chain under existing
service/DOS locks, and separately reports pending attachment and active task
counts. VDM_BUSY/VDM_TO_TAKE_A_COMMAND count; READY and returned-result records
do not. No record, scheduler or mirror implementation was changed. Failure
leaves process-local output arguments untouched. The copied RPC returns only
two DWORD counts. APP_PROTOCOL_VERSION and MIDL major are 8; the required
client/server ifspec references were updated together after the initial
compile exposed the remaining v7 symbol. The old executable run after that
failed compile is not counted; the rebuilt fixture was rerun successfully.

RetireFrontend checks usage and marks frontend admission closed while holding
the same service lock. Busy work returns ERROR_BUSY. Retain/join and new
context/attachment requests reject a closing frontend. It never terminates a
worker or native process. This is only the broker barrier: frontend must still
account for its own already-delivered native requests, startup admissions,
native Console membership, final frames/input return and ordinary CLI races.
In particular, a preexisting execution binding and DOS Check-before-Request
must be covered by the forthcoming admission handoff; this RPC alone is not
the complete frontend retirement protocol.

The --frontend-delegated service fixture now checks unregistered/wrong-generation
denial, pending task occupancy, delivered route occupancy, READY/returned/BUSY
projection and persistence after launcher disconnect, plus busy retirement.
The three artificial state substitutions are unit checks, not guest execution.
All 24 non-child modes of basesrv-service-reservation-test.exe pass after the
barrier changes. The existing real RPC bootstrap fixture additionally checks
non-owner usage rejection, registered empty usage, successful empty retirement
and rejection of a new join to that retired frontend, then the independent
frontend/helper launch and broker-loss checks. Private-desktop logs are
m0-t423-s4-retirement-barrier-rpc.txt and its .console.txt witness, exit zero.

Tested x86 /MT hashes in the existing formal cache:
basesrv-service-reservation-test.exe A50AC1387382218FC82BDF7D297647DCEFD51659045E0734C28DB7AE9581DAC3;
basesrv.exe D5C98928A486789B3D1EDE819A56D209EC10FAB86897B022D9EE061C7D744E38;
frontend-bootstrap-test.exe 2B909FB3AB85AF68BB1A0382A31B0495C485E35FF30A02D5C440F08F07078A39.
This does not refresh all cached binaries or certify a coherent seven-file
candidate. O:/winnt remains the untouched S2 six-file baseline.

Later native occupancy checkpoint (supersedes the helper-7 artifact below):
native_console_host.c handles a no-payload MEMBERS query using Windows
GetConsoleProcessList, subtracting its own known attached helper. No target
registry, PID-tree inference or execution termination was added. The documented
short-buffer return is the required total count; zero is failure, not empty.
Reference: [Microsoft Console membership contract](https://learn.microsoft.com/en-us/windows/console/getconsoleprocesslist).
Private helper protocol is 8; direct DOS and broker ABIs are unchanged.

test/app/native_console_members_test.c launches a real native parent and child
through frontend.exe's private helper on an unswitched private desktop. It
asserts 0 users before launch, 2 after child readiness, 1 after direct-parent
exit 37, then 0 after the child is released. Helper death must return a query
error and leave the output sentinel unchanged. The provider never kills a
process tree; the fixture releases its own gates and joins its direct target.

MSVC x86 /MT build and m0-t423-s4-console-members.txt plus .console.txt pass.
m0-t423-s4-members-bootstrap-regression.txt repeats real RPC authentication,
native result and broker-loss checks with helper 8. Current SHA256:
frontend.exe DFA34B9C665EAD47AC647CDDB7BB0419BD5E02763EB22A7A8004B777FFB7D4BA;
native-console-members-test.exe E72176F0BEAAD32A0CCBC7047121777C2D295C9E76423F0BC30706162EEF7520.

This is not the full retirement decision. In-flight admissions, original DOS
work, final presentation and admission/retirement races remain to be handled.
Source audit confirms base_service.c already projects original VDM_BUSY and
VDM_TO_TAKE_A_COMMAND records, excluding READY and returned-result records.
Use that source for DOS occupancy, not launcher connections or worker count.
Ordinary launcher selection and seven-file delivery remain pending.

The formal incremental x86 /MT graph now builds frontend.exe from its own
main.c and the relocated service/Console/helper providers. bootstrap_client.c
belongs to frontend-client.lib; ordinary run16 is intentionally not switched
until normal member retirement is implemented. The frontend private helper
uses the same executable through existing module-path discovery. No copied
renderer implementation, new broker scheduler, mirror or guest change.

The creator passes a restricted inherited pipe and real process capability.
Frontend checks the pipe server PID against that pinned process before
attaching its Console, connects to real BaseSrv and registers its own event.
The reply checks application/protocol versions; the client asks BaseSrv to
resolve the event and verifies the returned process is the exact created
frontend. Startup rollback terminates only an unaccepted new frontend, before
task submission. Successful release closes local references, not the frontend.
Existing broker-loss watch is selected in the independent process.

Checked-in test/app/frontend_bootstrap_test.c runs on the existing private
desktop observer, with only its own sibling candidate broker/frontend processes.
It refuses an already-running broker rather than using/killing somebody else's.
O:/winnt/logs/m0-t423-s4-independent-identities.txt and its .console.txt witness
record exit zero and these assertions:

- Two independent creations have distinct authenticated frontend process IDs.
- An unrelated event is rejected as ERROR_ACCESS_DENIED by real RPC.
- Releasing creator-side bootstrap references does not end the frontend.
- Existing request transport reaches frontend's own helper, launches actual
  CMD and returns the actual process exit code 37.
- Broker termination ends both frontends with the selected unavailable path;
  the primary frontend exit code is RPC_S_SERVER_UNAVAILABLE.

This is not a GGG-CCC grouping or creator-process-death test: those still need
the ordinary launcher route. The fixture does not prove final-frame delivery
or normal last-user retirement. No O:/winnt binaries were replaced.
Client-only six-case and existing scope-lifetime fixtures also returned zero
after this build. Earlier intermittent input-reclaim comparison remains open.

Artifact SHA256 from build/M0-T423/S1/restart-formal-x86:

- frontend.exe: D07F8CA02CF6AF35EF17947A3C36F98FD700BBA5DD950BDA94F3E0630A41E1FE.
- frontend-bootstrap-test.exe: E3370F7C933553E99CEF2D61F4288BD874BCEEDD222DB618C5C4DF16A07C7456.
- source-manifest.json: E9FF3C86D3A7095E51C495C6BBD162E05AC592E6A8C0439CE1E45FED0A3862E4.

Remaining S4 integration gates, in dependency order: real I/O-user retirement
and final-output/input-return ordering; run16 client-only routing and removal of
local service/helper link; DOS/Win32 direct/nested interaction and independent
completion; GUI capability filtering and separated character groups; fault and
CMD/Explorer cleanup matrix; cumulative DOS17/headless-WOW and seven-file
publication. Current bootstrap is WIP, not a production P or S4 closure.

### S4 client and service link separation

Split the existing native_console_request.c into service, client and one shared
private transfer implementation. Moved launch declarations out of the capture
header into native_launch.h. No request-wire or target-completion semantics
changed; frontend-client.lib no longer depends on renderer, input pump or
service implementation. The formal source manifest records its exact inputs.

MSVC x86 run16 and frontend-request-client-test builds passed. Checked-in
`test/app/frontend_request_client_test.c` links only the client archive and
native system libraries. Its broker-admission seam is mocked (not RPC security
acceptance); the pipe exchange and target process are real. Cases assert actual
CMD exit 37, rejection, bad version, contradictory result, EOF and partial reply.
Private-desktop `m0-t423-s4-client-only-real-peer.txt` records exit zero and the
console witness explicitly reports all six cases passed. Initial fixture runs
failed because cwd/environment were omitted, then because a pseudo process
handle was passed to the wait contract; the corrected fixture uses explicit
launch context and a real SYNCHRONIZE process handle, as production requires.
These were test-precondition corrections, not production behavior changes.

The independent frontend process, service bootstrap, launcher-scope removal,
member retirement, GUI boundaries and cumulative runtime gates remain open.
No product binaries were deployed and no P was submitted.

### S4 receiving-owner first migration checkpoint

Subsequent service extraction moves the existing channel/request lists, pump,
stop/join and native-backend teardown from run16/frontend_scope.c into
frontend-exe/session_service.c. The transitional scope delegates to it; the
independent process bootstrap is not yet selected. Original pump ordering and
task semantics are unchanged. A duplicate source-manifest key prevented graph
regeneration once; it was corrected into distinct client/service manifests,
then the graph regenerated and x86 run16 plus scope fixture linked successfully.
The existing scope fixture passes authenticated inner join/refusal, completed
channel retirement, live-channel preservation and final joining.

Runtime evidence is deliberately mixed, not an unconditional green gate:
`m0-t423-s4-service-split-helper.txt` exited 1 at the 605-record whole-structure
input comparison, after exact count/order setup and resize passed. Added a
first-differing-record byte dump to that test only. The diagnostic run
`m0-t423-s4-reclaim-fields.txt` and three
`m0-t423-s4-reclaim-repeat-{1,2,3}.txt` runs all exited zero with the entire helper
suite passing; no differing bytes were captured. Do not conclude padding,
environment or production regression without a captured difference. This
intermittent assertion remains an explicit final-gate follow-up; the check was
not weakened or removed. No runtime publication or P delivery occurred.

Owner approved the reported plan and admitted S4. S3 preservation/replanning
is concluded, not hidden-backend functional acceptance. Nineteen existing
frontend C/header files moved byte-for-byte to src/frontend-exe; launcher,
fixture and build references were updated mechanically. No guest/mirror
algorithm changed. The graph temporarily still links the moved objects into
run16; independent service entry/client/lifetime separation is not done.

Incremental MSVC x86 build passed for run16 and the three native Console
fixtures using the retained formal cache. On an unswitched private desktop,
`m0-t423-s4-relocation-helper.txt` records exit zero and its `.console.txt`
records passing resize, 604-record input return, real CMD/cooked input,
target 37/23, streams/EOF, helper-death result 41, partial-reply cancellation,
bounded STOP and raw/processed control tests. This also verifies the cleaned
resize code, but does not replace the independent root-control suite or
cumulative DOS/native migration gates. No O:/winnt binaries were replaced.
Governance and diff checks passed at this checkpoint. No P commit/push yet.

S3 is admitted by 584a51a35 after S2 closure. The unchanged production baseline
is d0f856a50 with the six-file manifest recorded in the S2 ledger. This record
is an implementation audit, not a claim that a hidden backend is connected.
Root run16 owns presentation; native Windows owns Console behavior. Original
MVDM/BaseSrv continues to own execution, worker selection and reentry.

## Selected and rejected recovery material

Read-only reference: codex/t423-original-reference-20260925 at 286d54a30.
Files inspected through git show, not copied wholesale:

| Reference file | Disposition |
| --- | --- |
| src/run16-exe/native_console_capture.c | Reuse the active CONOUT$ open and before/read/after geometry validation pattern. Reject fixed viewport-only storage as the complete S3 scrolling contract. |
| src/run16-exe/native_console_helper.c | Reuse finite hidden Console creation and per-stream Console replacement mechanics, subject to tests. Do not copy owner-death execution policy or final-frame timeout as current acceptance. |
| src/run16-exe/native_console_channel.c | Do not import the worker-owned renderer contract. Its mutex-protected shared frame/input transport duplicates the new root channel ownership and imposes a 256-event queue policy. |
| src/product-abi/native_console_text.h | Reject fixed 160x54 whole-frame limit. Native Console geometry, viewport origin, cursor, attributes and bounded cell tiles must remain explicit; do not impose a guest text-mode limit on native programs. |

These are project-owned prototype mechanics, not original OpenNT algorithms.
Modern native Console implements the original external Console services;
importing CSRSS/USER server or building another terminal parser is unnecessary.
S2's copied-cell and input records can be reused where their exact semantics
match, but its worker request channel must not be reinterpreted as a native
backend without typed endpoint admission.

## Source findings at S3 admission

- run16 main.c creates/waits native CUI and COMSPEC fallback directly in the
  visible Console. GUI does not acquire a DOS frontend. Both native launch
  branches must use one backend entry, not receive separate implementations.
- frontend_scope.c distinguishes root ownership using an inherited restricted
  event verified by BaseSrv. A joined launcher does not start another pump.
  This is the existing presentation capability, not worker-selection authority.
- base_service.c RetainFrontendRoot checks peer identity, event-object equality
  and live root, independently of physical Console membership. It can retain
  presentation association across a hidden Console without a caller PID token.
- service_bind_existing_console currently determines execution Console keys
  from authenticated live processes' physical membership. A new hidden Console
  will not match the original DOS parent by this mechanism alone. Reusing the
  frontend capability as a Console key would conflate I/O and execution.
- Native target completion remains the launcher's direct process wait/result.
  Backend disconnect cannot manufacture task success or authorize tree kill.

## Implementation constraints for the next production change

1. A root retains its visible Console. The hidden backend must have its own
   process-local Console attachment; never FreeConsole/AllocConsole on the
   root frontend. Use run16's private helper role, not a seventh product EXE.
2. Native children inherit their actual Console group normally. Do not allocate
   another backend merely because a new native image starts. Preserve explicit
   new/detached Console requests and file/pipe standard handles independently.
3. The backend opens current CONOUT$ for active-buffer capture and sends bounded
   cells plus geometry/cursor metadata directly to root. Input/control/resize
   have ordered acknowledgments and finite cancellation; snapshot coalescing
   cannot discard input or control events. Scrolling is required, not just the
   last visible screenshot. S3 output is visible Console; S4 later adds Window.
4. Cross-Console execution association needs a separate authenticated binding
   to the original logical Console context. Audit an existing parent connection
   and a verified helper process/Console group; never accept a naked key/PID or
   derive this binding from shared root frontend alone. Original srvvdm still
   decides READY/BUSY, queues and reentry. Exact RPC admission and rundown tests
   must precede wiring this path.
5. Startup resource rollback ends at successful handoff. Preserve non-root
   launcher/native target independence and root session-close behavior from S2.
   Broker/worker failures and final-output acknowledgement remain distinct from
   the native target's actual process exit code.

## Finite S3 checklist

- [x] Current launch and reference implementation owners audited above.
- [x] Hidden backend creation/streams/active buffer and copied input contract;
      full presentation/control acceptance remains the separate row below.
- [x] Authenticated cross-Console execution-context binding and negative tests.
- [ ] One native launch path, formal root frontend composition and cleanup.
- [ ] Cooked/raw, Unicode, cursor/color/resize/scroll, mouse and Ctrl+C/Break.
- [x] Redirected/aliased streams, EOF, fast exit and failed startup.
- [x] Normal proposal chains A/B: actual interaction at every level, one root frontend,
      no competing readers, exact direct completion and usable returned parent.
- [ ] Fault isolation, cumulative DOS17/WOW headless gates, coherent six-file
      publication, reviewed minimal diff and clean pushed state.

Physical desktop observation follows the owner waiver; unit/logic evidence is
required instead. No S3 functionality was marked complete by this initial audit.
Later sections record measured progress; unchecked closure rows remain
obligations, not claims that all implementation is absent.

## Hidden attachment preserves inherited capability: measured prerequisite

Extended the existing test/app/frontend_capability_inheritance_test.c rather
than adding another transport. The child now asserts that the root PID is not
in its Console process list and that its Console window is not visible. The
existing direct/CMD/nested-CMD paths still prove inherited SYNCHRONIZE-only
event rights (SetEvent denied) and completion 37.

The new --rebind-helper path starts on the root's Console, asserts that actual
membership, then calls FreeConsole/AllocConsole only in the helper, whose
startup specifies SW_HIDE. After separation it asserts root absence and an
invisible window. It creates CMD with ordinary Console inheritance; the final
child asserts that helper is a member of its hidden Console, while root is not,
and uses the same inherited restricted event. Root signals that event after
the child readiness handshake and receives completion 37 through CMD/helper.
This is real Windows Console membership/inheritance, not a mocked membership
answer, but it does not yet register an execution association with BaseSrv.

Build: MSVC Win32/x86 /MT /W4, frontend_capability_inheritance_test.c linked
with user32.lib; object and executable reside under
build/M0-T423/S3/console-inheritance. The S2 control observer runs test.exe on
an unswitched private desktop with a 45000-ms deadline. Evidence prefix
O:/winnt/logs/m0-t423-s3-console-inheritance: exit 0 and all four actual PASS
lines, including inherited visible membership -> hidden helper -> CMD child.
No user desktop manipulation, product/guest change or publication replacement.

This supports a smaller binding candidate: authenticate and capture the
helper's genuine original Console membership before detaching, then preserve
that logical execution context across the backend's physical attachment.
Current service_bind_existing_console already caches a connection's original
key. It must not be invoked via a fake CheckVDM/placeholder DOS task merely to
obtain that key. A finite authenticated setup operation and its lifetime rules
are still required, including helper loss while native descendants survive.
Frontend object possession alone still cannot select a worker. The next
production change must prove that binding/rundown through service and RPC tests.

## Helper loss does not end the native Console: measured lifetime boundary

The same checked-in inheritance test now has --survivor-helper and
--survivor-child roles. The helper first proves inherited root Console
membership, separates its own attachment and starts a native child on the
hidden Console. After the child publishes readiness, the root retains the
child's process HANDLE while that child is blocked on the inherited event.
The test terminates only its exact created helper with result 99. It asserts
that the native child is still running, that it is not on the root Console,
and then releases it. The child verifies helper absence from its own Console,
reopens CONIN$/CONOUT$, round-trips a Unicode key input record and a green
character cell, and exits with its own result 37. No Job or recursive kill is
used; failure cleanup is limited to retained handles for these fixture
processes. The shared PID cell is test-only readiness bookkeeping, not a
proposed product authorization protocol.

Three consecutive private-desktop runs passed all five cases, including the
four earlier inheritance cases. Each observer reported exit 0 and only its
own visible Console membership after the test ended. Evidence files are
O:/winnt/logs/m0-t423-s3-console-helper-loss.txt and the -2/-3 variants,
including their .console.txt captures. No foreground switch or user input
was performed. No production/guest changes or package replacement occurred.

Reproduction uses MSVC Win32/x86 /MT /W4 with user32.lib, placing /Fo and /Fe
under build/M0-T423/S3/console-helper-loss. Then set
MVDM_OBSERVER_PRIVATE_DESKTOP=1 and invoke
build/M0-T423/S2/control-observer/console-startup-observer.exe with absolute
test.exe path, O:/winnt working directory, the above report path and
--observation-timeout-ms 45000. Actual captured PASS lines and the test result
are required; observer completion alone is insufficient. Executable SHA-256:
3DC6B2D950F302635B8F470D6556340542C53505070456FCDA1F18F8CC3513D8.

This falsifies the proposed *sufficient* lifetime of a cached helper connection:
OpenNtBaseServiceDisconnect removes that connection, while the measured native
Console and target remain alive. Capturing the genuine original Console key
before detachment is still useful, but cannot be the whole association.
The execution-context binding must survive helper loss through an independently
retained, authenticated association available to later nested launchers; it
must remain distinct from the root frontend's I/O capability. A lost binding
must not silently allocate an unrelated worker. Original srvvdm.c remains
the task/READY/BUSY/reentry owner. The next production step is this finite
binding and its service/RPC identity/rundown tests, not a second scheduler.
This native fixture proves Console lifetime and I/O only; it does not prove
broker binding or mark either mandatory S3 DOS/native chain complete.

## Approved root-only backend ownership clarification

Owner review following the helper-loss experiment clarified that hidden
Console and helper ownership belongs exclusively to the root run16, just like
the visible Console and future Window. Earlier references to an inner
launcher's process-local backend binding do not authorize it to create or
reclaim frontend resources. The proposal and architecture now supersede that
ambiguous wording. Inner launchers authenticate an inherited root, submit a
launch and wait for their corresponding real target; invalid inheritance
must fail, not silently create another root. Existing native Console attachment
alone neither identifies a root nor grants frontend ownership.

Hidden Console creation/native launch may be delegated to the root-managed
internal helper. This makes the helper the physical Windows creator; the
requesting run16 remains the completion/result owner and needs a retained
actual target process capability. Ordinary native children share the Console;
there is no per-EXE or per-run16-level backend allocation rule. Helper failure
is an I/O failure, never synthetic target completion or execution-tree kill.
This is a product-boundary design approval; it does not waive service identity,
target-capability handoff, direct result, final output or orphan cleanup tests.

## Execution Console binding implementation checkpoint (not a delivered P)

Working changes after cebe14bb7 implement AcquireConsoleContext and
BindConsoleContext in the BaseSrv-owned service, typed RPC IDL, server adapters
and client wrappers. Protocol major is 6 in both IDL and product version.h;
APP_VERSION remains 0.0.423. The published package is still protocol 5.
The formal build cache now contains the protocol-6 candidate, not the published
d0f856a50 set. Do not copy a single binary from that cache into O:/winnt.

Recovery admission for this finite binding:

| Rung | Disposition |
| --- | --- |
| Original source | Original non-mvdm/base/win32/server/srvvdm.c remains the owner of ConsoleRecord, task selection, READY/BUSY and reentry. It is unchanged. Its ConsoleHandle discriminator assumes the original system Console association; it cannot discover a product-created hidden Console's former execution context. |
| Same-shaped boundary | Existing service_bind_existing_console supplies the verified physical membership and broker-local Console key. The new operation retains that key before physical detachment, without issuing fake CheckVDM or creating a DOS record. |
| External intrusion | None required; no guest, MVDM, OpenNT mirror or shared-library changes. No CSRSS/Console server import. |
| Product exception | The owner-approved root/helper split requires carrying that preexisting association across Consoles. A separate unnamed, server-issued SYNCHRONIZE-only event is an authenticated capability. It carries neither a chosen worker ID nor Console key from the caller; the original task algorithm still decides execution. |

Associations are deduplicated by root connection plus verified Console key.
The root owns their lifetime, not the acquiring helper/inner connection. Root
rundown closes/removes them; a dead root rejects binding. Live helper rundown
does not remove them. Bind accepts only an authenticated pre-admission client,
rejects changing an already different Console and never modifies original
DOS/WOW records. Frontend-event possession alone does not satisfy Bind. The
new list stores only this resource association, not tasks or completion state.

MSVC Win32/x86 /MT incremental build in
build/M0-T423/S1/restart-formal-x86 succeeded for run16.exe, basesrv.exe,
ntvdm.exe, dtmgr.exe, the service fixture and the actual RPC fixture. The
original-header warnings remain; the corrected RPC fixture builds without
warnings. basesrv.exe candidate SHA-256 is
466265275D0BE7743994EE0CB74B1AC373063E12C09E7DE4E14589DB2EEF4D77;
the unchanged published BaseSrv is
187365292FEA3D46D9E1F67E13573B9879A93AAAEA16323793D620B41BC1114C.

Verification so far:

- test/integration/verify-console-close-contract.ps1, with S2 control-observer,
  the above build root and prefix m0-t423-s3-execution-context: all 24 service
  modes and all three Console-client close/pipe cases passed on the private
  desktop. The expanded --frontend-root case covers separate object rights,
  wrong generation, helper reconnect, root rundown and root death.
- test/adapter-basesrv/dtaskmgr_rpc_test.c now additionally exercises real
  authenticated RPC Connect/Register/Acquire/Bind/Disconnect, typed event
  transfer, wait-only rights, wrong generation, frontend-as-execution rejection
  and rejection after root disconnect/reconnect. Run via the private observer
  with report O:/winnt/logs/m0-t423-s3-execution-context-rpc.txt: exit 0 and both
  actual PASS lines, including the previous management version/empty checks.
  The fixture starts/stops only its own candidate BaseSrv; no production broker
  was running at admission. No owner desktop or runtime package was changed.

This is a working implementation checkpoint, not P closure: launcher/helper
production consumption, the root-owned native-start channel, full S3 chains,
cumulative production regressions and coherent six-file publication are still
pending. Do not mark the execution-context checklist row closed from these
service/RPC tests alone. Next connect the root-managed backend and authenticated
inner admission, including actual target-handle completion and output draining.

## Inner launcher consumes the independent execution association

The working run16 frontend_scope entry now reads the optional
NTVDM_EXECUTION_CONSOLE locator alongside NTVDM_FRONTEND_CAPABILITY. Locators
alone are not trusted. A locator without frontend association or malformed
text fails before root registration. An inner first authenticates its root,
then invokes the real BindConsoleContext RPC before continuing launch. Failure
returns unchanged; it cannot fall through to root creation. Ending an inner
scope closes only its local references, not root resources or inherited
environment entries. With no execution locator, the existing S2 path remains
selected. The root-managed backend's production locator emission is not yet
implemented; test-created locators do not certify that missing producer.

test/app/frontend_scope_lifetime_test.c links the actual production scope
with explicit broker/channel test substitutes. It now checks orphan/malformed
locators, rejected/dead root, valid inner joining, distinct execution-binding
failure/success, no extra root registration or channel creation and no clearing
of inherited values. The previous 34-channel reclamation/live-channel/final-join
test still passes. Evidence O:/winnt/logs/m0-t423-s3-inner-scope.txt and its
.console.txt: exit 0 and both actual PASS lines. These are unit tests, not RPC
authentication or end-to-end hidden presentation proof.

The actual-RPC fixture also creates the candidate sibling run16.exe with
restricted inheritable duplicates of the independently registered frontend
and execution events. That production launcher executes the real COMSPEC
/d /c exit /b 37 and returns 37, both with ordinary Console inheritance and
CREATE_NO_WINDOW. A third launch substitutes the frontend event for execution
authority and returns ERROR_ACCESS_DENIED rather than executing CMD or creating
a root. The fixture then verifies root disconnect invalidates the association.
Evidence O:/winnt/logs/m0-t423-s3-inner-hidden-rpc.txt and its .console.txt:
exit 0, real launcher positive/negative PASS, typed-RPC PASS and the unchanged
management/version PASS. All run on an unswitched private desktop; no runtime
package replacement. This proves real launcher consumption across a hidden
Console, not its root-managed creation, frame forwarding, interactive CMD or
the required DOS/native nested chains. The preceding inherited-only run is
retained as m0-t423-s3-inner-launcher-rpc.txt.

The shared cache was incrementally rebuilt for frontend_scope, its unit fixture,
run16 and the RPC fixture using the same x86 /MT graph. No original mirror or
guest changed. Still no P delivery: finish the root-owned producer/helper
handoff and I/O path before full regression, coherent publication and commit.

## Worker-native producer checkpoint (uncommitted)

The production cmdCreateProcess boundary now obtains both restricted local
capabilities from the current worker's authenticated BaseClient. It regenerates
the two native-child environment locators after duplicating inheritable handles;
it does not reuse a launcher-local handle number copied from the guest environment.
ANSI and Unicode environment cloning remove stale copies of both entries. The
run16 guest-environment builder strips both private entries before submitting
DOS/WOW media. Original guest files and mirror sources remain unchanged.

AcquireConsoleContext permits a registered DOS worker only when it already has
its execution Console assigned; an unbound worker fails with ERROR_NOT_READY.
This exports an existing association, never selects a worker from frontend
identity or issues a synthetic DOS command. Native/helper callers still bind
through the existing verified Console-membership boundary. WOW export is not
introduced by this DOS native-child path.

The x86 incremental product build succeeds. console_client_test now verifies
separate inheritable capabilities, SYNCHRONIZE-only execution rights and leak-free
rollback on an injected broker error. Prefix m0-t423-s3-worker-export covers
all 24 service modes and three Console-client close/pipe cases: all passed on
the unswitched private desktop. Real DOS/native nesting (native-cmd-dos,
native-cmd-dos-repeat, dos-native-dos, dos-native-typeahead) and all cumulative
DOS17 cases passed using build/M0-T423/S3/test-worker-export.ps1. Reports are
O:/winnt/logs/m0-t423-s3-worker-export-nesting-* and
O:/winnt/logs/m0-t423-s3-worker-export-dos17-*; the checked-in audit runner
asserts guest text as well as the direct completion code. This runner
backs up and hash-verifies the published d0f856a50 six-file set, temporarily
deploys the coherent candidate and restores the baseline in finally. Restoration
completed with all six hashes matching the published manifest. Hidden
backend creation, frame/input routing and the full S3 chains remain open; this
checkpoint does not claim hidden Console production acceptance or P delivery.

## Actual helper entry and full-buffer capture (working composition)

Source-first disposition: native Console storage, cooked input and native process
execution are supplied by Windows, not a recovered CSRSS clone. The discarded
same-owner native_console_capture.c was reread. Its current-CONOUT$ open and
before/read/after rectangle checks are retained; its fixed 160x54 visible-only
array is rejected. New run16-owned capture code leases the current active buffer
and copies bounded rectangular tiles covering the complete buffer. Geometry
changes return ERROR_RETRY with zero accepted cells. The root must discard an
incomplete frame; this is not an atomic snapshot of concurrent text writes.
No MVDM/OpenNT mirror or guest code is changed.

test/app/native_console_capture_test.c uses real Windows storage in a separate
hidden Console on the unswitched observer desktop. It verifies Unicode cells,
attributes, nonzero viewport origin, cursor and mode/codepage metadata, all 300
buffer rows including offscreen history, active CONOUT$ rather than stale stdout,
a 5001-column buffer across bounded tiles, invalid/end reads and resize retry.
The initial GENERIC_READ-only experiment failed specifically at
GetConsoleCursorInfo with access denied (m0-t423-s3-native-capture-2.txt); restore
the prototype's GENERIC_READ|GENERIC_WRITE open, without any capture writes.
The corrected x86 test passes in m0-t423-s3-native-capture-3.txt and its console
output. GetConsoleScreenBufferInfoEx itself documents buffer-cell coordinates
and GENERIC_READ access in [Microsoft's API reference](https://learn.microsoft.com/en-us/windows/console/getconsolescreenbufferinfoex); the measured cursor-query
restriction is recorded as this host's result, not a universal API conclusion.

The initial working run16 target compiled/linked native_console_host.c and capture,
and its private --internal-native-console entry invokes the actual provider.
It retains the inherited connected transport pipes, makes them non-inheritable,
separates only its own Console attachment, opens hidden native standard streams,
and serves copied frame/input requests. It creates a requested native target
suspended and exposes helper-local process/thread capabilities for duplication
through the exact retained helper process. COMMIT resumes it; the host thereafter
retains no kill-on-disconnect ownership. Before COMMIT, stop/disconnect rolls back
only that unhanded-off suspended creation. This is not a new scheduler, worker
selection or native process-tree ownership rule.

test/app/native_console_host_test.c drives the actual sibling run16.exe, not a
substitute helper. Two runs (m0-t423-s3-native-host.txt and -2.txt) pass with exit
zero and explicit assertions: real CMD output read from the hidden buffer;
cooked input accepted by CMD; exact native results 37 and 23; reuse of one helper;
pre-COMMIT rollback with ERROR_OPERATION_ABORTED; helper death 99 after COMMIT
leaving its native target and Console usable, followed by the target's own 41.
The second run uses the warning-clean host rebuild. The fixture is bounded by
its own watchdog and the observer. Read-only process inspection found neither
fixture nor helper left running. Runtime O:/winnt was not replaced by these runs.
The third run, m0-t423-s3-native-host-3.txt, also passes after adding rejected
COMMIT-without-pending, invalid tile count, embedded-NUL command payload and
failed native creation cases. New helper/capture/test units compile without
warnings; historical header warnings in the existing launcher unit remain.

At that checkpoint ordinary CLI did not call the backend, and the temporary
LAUNCH packet carried only a command line. Both the packet and the temporary
suspend/COMMIT sequence are superseded below; retain these earlier test results
only as development history. Root-managed creation/request routing, authenticated inner delegation,
visible-console presentation/input arbitration, control/resize/final-frame
handling and both S3 nested chains remain pending. New helper/capture tests do
not close those checklist rows. The build graph includes these test targets;
production mirror diff remains unchanged and no P is delivered yet.

## Explicit native startup and root-owned backend client

native_console_launch.c now carries explicit application, command line, directory,
Unicode environment, three standard handles and the two inherited capability
handles. The private protocol is version 2. Only streams identified by the
request as actual Console streams are replaced by hidden Console streams;
file/pipe/NULL streams are not converted. The root retains borrowed helper-local
duplicates until the launch response, then releases them. The helper creates
its own restricted inherited handle list, preserving stdout/stderr alias identity
and excluding transport pipes and older target handles. It strips stale private
environment locators and regenerates them from the actual inherited capability
handles, never changes guest media or builds a second DOS environment policy.

Source/semantic review removed the unnecessary suspended-native/COMMIT scheme.
Ordinary native CreateProcess success is the execution handoff, just as in the
existing launcher. RELEASE only drops the helper's retained export copy after
the caller obtains its actual process handle. Helper stop/death never terminates
a successfully created target, even before export acknowledgement. Failed
creation still releases all local startup resources. No native lifetime Job,
resume decision, new scheduler or recursive process kill was introduced.

The run16-owned native_console_backend client now creates the exact private
helper using a restricted inherited connected-pipe handle. The root remains
attached to its visible Console. It serializes bounded frame/input requests,
uses overlapped I/O with explicit cancellation and helper-death observation,
duplicates actual target completion handles and closes borrowed resource copies.
Already completed reply I/O takes precedence over helper exit. Partial protocol
failure is terminal for that channel and is not replayed. Cancelling/closing the
root-owned helper does not acquire ownership of native targets.

The existing native_console_host_test now calls this production-owned client
rather than maintaining its own transport/helper-creation implementation. Exact
evidence O:/winnt/logs/m0-t423-s3-native-backend.txt and
m0-t423-s3-native-backend-cancel-3.txt (plus their .console.txt) has exit zero and
asserts all of the following through the actual sibling run16 helper:

- native CMD output/cooked input and actual results 37/23;
- explicit application independent of argv[0], working directory, Unicode
  environment, pipe stdin EOF, stdout/stderr exact handle alias and bytes OUTERR;
- regenerated inherited wait-only capabilities instead of stale deadbeef
  locators; no retained pipe writer blocking EOF;
- created native target survives orderly helper stop before export ACK and
  independently returns 41; another survives helper death 99 and returns 41;
- malformed packets, invalid operations and failed creation remain errors.

Additional transport-only coverage uses an explicitly stalled test peer, not a
fake claim about native Console behavior: the peer reads the request, writes all
but one reply byte and signals readiness. Cancelling the production client joins
the pending read with ERROR_OPERATION_ABORTED; closing its channel releases the
peer. Failed helper creation is checked for retained handle growth. The first
version of that assertion failed (m0-t423-s3-native-backend-cancel.txt); a direct
CreateProcessW failure control proves the host's first native call changes 66
handles to 114 before invoking our backend, while both subsequent backend
failure attempts remain 114 to 114. The fixture retains this control rather
than ignoring a failed leak assertion. New client/launch/test units build cleanly
under x86 /MT; existing original-header launcher warnings remain.

Ordinary CLI/front-end-scope selection is still pending. The helper provider and
startup implementation are linked into run16; the backend client is presently
called by the checked-in integration test, not the normal root frontend. Root
request endpoint/authenticated inner submission, visible presentation/input
arbitration, resize/control/final-frame completion and full S3 chains A/B remain
open. O:/winnt has not been replaced; these changes are not a delivered P or S3
closure. The next implementation step is that root composition, not more proof
of the already-covered basic helper lifetime.

## Root shutdown communication deadline

Review of root composition exposed a shutdown defect in the newly authored
backend: close bounded the helper-process wait, but sent STOP through an
unbounded request/reply first. A live helper withholding the final reply could
therefore prevent root shutdown from ever reaching that bounded wait. This is
our private transport defect, not an original MVDM/BaseSrv lifecycle defect.
The existing backend owns the fix; no original mirror, guest, scheduler or new
component is changed. The ordinary native handoff and target lifetime remain
unchanged.

The checked-in native_console_host_test --close-timeout case starts the existing
deliberately stalled protocol peer. It consumes STOP, writes all but the last
reply byte, then waits for channel EOF. Before the fix,
O:/winnt/logs/m0-t423-s3-close-timeout-red.txt records the fixture watchdog exit
0x5b4 after 20 seconds, not a passing close result. The backend now applies one
five-second deadline to the entire STOP exchange, including partial replies,
cancels and joins outstanding pipe I/O, then closes the pipe and performs the
existing bounded helper-exit cleanup. Normal execution I/O remains unbounded
and cancellable; this is not a task execution timeout. The caller still must
cancel/join concurrent requests before destroying the backend.

With the same MSVC x86 /MT incremental graph,
m0-t423-s3-close-timeout-green.txt records fixture exit zero, ERROR_TIMEOUT 1460
after 5016 ms and the test peer exiting normally after EOF, not forced process
termination. m0-t423-s3-backend-close-full.txt also records exit zero: actual
sibling run16 helper/CMD output, cooked input, results 37/23, stream EOF/aliasing,
native-target survival before/after export, partial-reply cancellation and the
new close deadline all pass. Their .console.txt files contain explicit assertions.
This negative peer is transport evidence, not a substitute for the remaining
ordinary CLI and S3 nested-chain acceptance. O:/winnt remains unchanged; no P
delivery or S3 closure is claimed.

## Ordinary root native Console composition

main.c now routes root CUI-image launch and root COMSPEC fallback through one
launch_root_native entry. Authenticated frontend scope, not physical Console
presence, authorizes root ownership. It obtains the distinct execution Console
capability, starts its exact private helper, seeds that helper from the visible
Console, creates the target with the existing restricted startup packet and
waits while native_console_view copies screen/input. GUI remains unchanged.
Only the root takes this branch; frontend_scope_lifetime_test asserts root and
inner roles. No new executable, broker frame transport, mirror/guest change or
replacement terminal parser is introduced.

The root-owned view copies full native history, viewport, Unicode cells and
attributes, palette and cursor. The helper private protocol is version 3 for
initial metadata and bounded cell writes; BaseSrv remains protocol 6 and DOS
I/O protocol 10. The existing capture mechanic is reused. This is the admitted
product frontend boundary, not recovered CSRSS internals. Windows implements
native Console storage and cooked editing. The root forwards records without
visible-side cooked editing/echo, then restores its saved input mode. File/pipe
standard streams are preserved. Complete snapshots precede visible writes;
geometry retries are not partial-frame success. A cursor outside a scrolled
viewport must not drag it back; unchanged metadata must not create repeated
resize input events.

Checked-in test/integration/verify-native-root-console.ps1, using the S2
control observer, BuildRoot build/M0-T423/S1/restart-formal-x86 and LogPrefix
m0-t423-s3-root-composition-final, passes five actual CLI cases:

- output: visible ROOT-NATIVE-VISIBLE and actual exit 37;
- input: visible-Console records execute hidden CMD echo/exit, produce a
  separate ROOT-INPUT-OK output line and return 23;
- shell: classifier fallback executes echo through the same root path;
- native-nested: native-console-nested.cmd asserts the inner run16/native
  result 37, prints INNER-NATIVE-RETURNED, then returns root 23;
- history: retains 40 prior lines, 80x300 storage and a five-row viewport,
  prints ROOT-HISTORY-OK and returns 19.

The initial ad-hoc output invocation supplied extra literal quotes and failed
as a CMD command; output-2 corrected those test quotes and passed. The inline-IF
native-nested case in root-composition-2 did not produce its marker/expected
exit; it remains failed evidence. Its replacement uses explicit batch
statements. m0-t423-s3-root-native-nested-batch.txt and native-nested-trace.txt
record inner exit 37 and root exit 23. No production change was made to pass
that replacement. The final five-case script passes without diagnostic tracing.

O:/winnt/logs/m0-t423-s3-presenter-state.txt passes local public-Console Unicode,
palette, cursor, exact scrolled viewport, invalid bounds, repeated metadata with
zero new resize events, and prior active-buffer/300-row/5001-column checks.
m0-t423-s3-root-helper-regression.txt passes actual helper/CMD, redirected
stream/EOF, helper-loss and canceled/bounded-close tests after the protocol
update. These are native/local/transport results, not DOS mixed reentry or
physical desktop acceptance. All GUI execution used unswitched private desktops.

Final MSVC x86 /MT incremental artifact identities:

| Artifact | SHA-256 |
| --- | --- |
| run16.exe | 250AA7C8143A3C31D0AB0B567F10EFEE95EB93073355288CE57ADE0B9040A348 |
| native-console-host-test.exe | 06EB8D46E9A15963CF42F7625F5FC4DA826684B6B567C8639B6416CB92381DBF |
| native-console-capture-test.exe | 5120AE9CE80CBABBFFAE86D5E619B3FECC4DAFB48A64C90020F424DCDFEFD26B |

The build graph links and manifests the backend/view in ordinary run16. New
units compile warning-free; existing original-header launcher warnings remain.
Inner native launch still uses ordinary Console inheritance. DOS-origin native
launch needs authenticated root submission, and DOS/native activation/return
must prevent the DOS channel and native view competing for input/output.
Resize/control routing, final-frame failure versus actual target completion,
full S3 chains A/B and cumulative gates remain open. These cannot be discharged
by more basic helper fixtures. O:/winnt is unchanged; no P delivery is claimed.

## Completed native result versus presentation failure

The production native_console_view_wait previously returned the failed last
frame exchange before querying an already-signaled target. The checked-in
native-console-host-test.exe --completion case reproduced error 995 replacing
actual CMD exit 37 (m0-t423-s3-completion-red.txt, test exit 1). It now converges
I/O failures through a target-signaled check: only a signaled actual process
permits GetExitCodeProcess to supply completion. presentation_error separately
retains the I/O failure and main forwards it to the existing diagnostic trace.
No ABI, mirror, guest or target termination policy changes.

The green case covers actual native exits 37, 0 and 259 (a valid completed
result, not an alive test), plus an unfinished native target whose canceled
view returns 995 without changing the result sentinel or killing the target;
that target subsequently returns its actual 41. These use the production
backend/view and real helper/targets; cancellation deliberately injects the
transport failure. This is not evidence for a hung helper or mixed reentry.

Reproduction: run the S2 control-observer/console-startup-observer.exe with
MVDM_OBSERVER_PRIVATE_DESKTOP=1, the formal-x86 native-console-host-test.exe,
O:/winnt, a fresh O:/winnt/logs report, --observation-timeout-ms 15000 and
--completion. m0-t423-s3-completion-green.txt records test exit 0 and its
console text contains all result assertions. Incremental MSVC x86 /MT build
passed. verify-native-root-console.ps1 with LogPrefix
m0-t423-s3-completion-root passed all five CLI cases; the ordinary helper suite
also passed (m0-t423-s3-completion-host.txt, exit 0, asserted console markers).
No physical desktop switch or candidate package publication occurred.

A live helper that stops replying can still block a presentation exchange
before the completion recheck. Independent completion/cancellation, authenticated
inner native submission, active DOS/native I/O binding and the cumulative S3
delivery gates remain open. This fix is working progress, not a delivered P.

## Direct launcher/root channel admission

The next selected boundary is broker-authorized attachment, not a new BaseSrv
native-command service or a public PID-addressed pipe. Original CSR/CSRSS is an
excluded product shell; the admitted standalone frontend split already selects
typed local RPC capability transfer. Reuse the current root event, registered
peer/generation, execution-Console capability and notification instead of a
second identity registry or task scheduler. No original source is replaced.

service.idl and APP_PROTOCOL_VERSION advance together to 7. SubmitFrontendChannel
accepts only a connected byte-pipe server end whose server and client creation
PIDs both match the authenticated registered sender, plus the verified root
event. It retains at most one pending attachment on that caller connection.
TakeFrontendChannel is root-only and transfers recipient-local references to
that pipe, the pinned sender (query/synchronize/duplicate rights), and the
canonical wait-only execution-Console event. There is no command text, frame,
input payload, caller-selected worker or generic remote duplication operation.

The root needs sender duplication rights solely to materialize the finite
native startup stream attachments and return the actual native process handle
on the direct channel. Numeric fields there must never replace broker identity;
only this retained authenticated process can own those fields. Pending sender
or root rundown closes broker copies. Once delivered, the root owns the copies;
sender disconnect does not close them or terminate any process. The original
DOS attachment poll must not reset the shared notification while a direct
launcher channel is pending. Original DOS/WOW records are unchanged.

Evidence on MSVC x86 /MT incremental build:

- basesrv-service-reservation-test.exe --frontend-channel: wrong generation,
  wrong root event, non-pipe/client end and wrong pipe creator rejected; one
  pending attachment enforced; unauthorized Take rejected; DOS queue polling
  preserves the wake; canonical execution event and restricted rights retained;
  both byte directions work after handoff; delivered route survives sender
  rundown; pending sender/root rundown produces pipe EOF without process kill.
- All 24 accepted fixture modes (excluding the sleep-only child role), plus
  the default original Check/Update/Get/ExitVDM case, pass. Logs use
  O:/winnt/logs/m0-t423-s3-channel-<mode>.txt and channel-default.txt.
- Actual sibling basesrv.exe and dtaskmgr-rpc-test.exe exercise both new MIDL
  calls, transferred pipe/process/event objects, wrong generation/root/type,
  no lost wake and bidirectional bytes. m0-t423-s3-root-channel-rpc.txt records
  exit 0 and asserted console markers; earlier production inner native-only
  inheritance and version/management negative cases still pass there.
- verify-native-root-console.ps1 with LogPrefix m0-t423-s3-channel-root
  passes the five current root CLI output/input/shell/native-nested/history
  cases against the protocol-7 candidate. These remain native-only results.

This is transport/provider evidence, not ordinary inner native startup through
the root. The root request pump and both native main.c branches still need to
consume the direct channel, share root-owned backend lifetime and select the
unique active DOS/native input endpoint. In particular, submitting to the new
API without adding its pump consumer is not an accepted ordinary product path.
Do not publish the partial protocol-7 cache, claim mixed-chain success or add
more duplicate transport mechanisms. Complete that production composition,
then rerun S3 chains and the cumulative six-file publication gate.

## Ordinary root and inner native request composition

The preceding transport-only gap is now partly superseded in production:
frontend_scope.c drains TakeFrontendChannel, owns each joined request thread,
and lazily owns one native_console_frontend for the root. Inner scopes own no
backend, presenter, input reader or helper. Both main.c native CUI branches
(resolved PE and shell fallback) call the same scope launch/wait functions.
GUI retains direct CreateProcess/window ownership. No mirror or guest changed.

native_console_request.c sends one versioned launch packet on the authenticated
direct pipe. It reuses native_console_launch's validated packet decoder rather
than defining a second command/environment parser. The retained authenticated
sender supplies only actual standard-stream duplicates, preserving aliasing,
file/pipe/NUL identity and NULL streams. Console streams are selected by the
explicit mask; broker-provided root/execution capabilities replace any wire
authority (nonzero authority fields are rejected). The helper still owns its
actual Windows Console/CreateProcess operation. The root exports a query/wait
handle for the actual target into the requesting process and replies once.
Failed handoff reclaims only that export copy; no native target tree is killed.

native_console_frontend.c owns the one lazy backend and native presentation
thread. Root/inner task completion is no longer the presentation loop itself;
waiting for the direct native target does not block root request admission.
The root does a bounded one-second best-effort final refresh without replacing
an obtained target result. Backend operations share the root-native stop event,
so stopping the scope cancels an outstanding helper exchange before joining
request/presentation threads. The copied view remains the existing public
Windows Console mechanic, not a new terminal parser or native task scheduler.

Current MSVC x86 /MT incremental compilation succeeds; the added implementation
units compile without warnings. The build graph selects and hashes the new
frontend/request files in ordinary run16 and the video observer.

Checked-in verify-native-root-console.ps1 with LogPrefix
m0-t423-s3-request-interactive passes six real CLI cases in unswitched private
desktops: output 37, root cooked input 23, shell fallback 0, native nested
37/41 (including <nul >nul 2>&1) returning outer 23, a genuinely interactive
inner CMD echo/exit 37 followed by OUTER-INTERACTIVE-RETURN-37 and outer exit 23,
and preserved 80x300 history. The inner positive path now exercises root channel
submission rather than the former ordinary inherited CreateProcess branch.

The RPC identity-only fixture no longer pretends to be a functioning root
presenter: its two positive inner launches moved to the real-root integration
cases, while its invalid execution-capability production-inner check remains.
m0-t423-s3-request-rpc-final.txt passes typed transfers and negative cases.
The preceding request-rpc.txt failed only at fixture cleanup: the duplicate
singleton broker had already exited, so TerminateProcess returned access denied.
Cleanup now terminates only its own still-live created process, accepts its
normal duplicate-instance exit, and never kills the pre-existing broker.
m0-t423-s3-request-helper.txt passes the actual helper/stream/environment/EOF,
survival, cancellation and bounded STOP tests. The scope lifetime unit passes;
its native owner is explicitly a substitute, not presentation evidence.

The old-package processes found before testing were ended under the owner's
standing permission; unrelated applications and the visible desktop were not
manipulated. O:/winnt binaries/configuration were not replaced.

Remaining S3 work is substantial: the DOS channel and native presenter still
lack a shared active-I/O binding; mixed chains A/B cannot yet count as passing.
Native resize/control routing, direct-request fault/rundown and stalled-helper
completion tests, cumulative DOS/WOW gates, exact six-file publication and P
delivery remain open. Do not re-prove only helper basics next; connect the
original DOS command/native-return handoff to the single root input owner.

## Asynchronous frontend fault acceptance and original handoff audit

The stalled-helper completion item above now has evidence from the current
production asynchronous composition, not the superseded synchronous view wait.
The checked-in test/app/native_console_frontend_test.c links the ordinary
native_console_frontend/backend/view/host/launch/capture objects. Its helper
role calls the actual host function. Test-only control suspends that helper's
own host thread, or terminates the exact test-helper process after checking its
image. No fault switch is added to production, no broker is substituted and
no desktop is switched. The target is an actual process waiting on a test event.

Build and invocation: regenerate the existing MSVC x86 /MT S1 formal cache
with New-T310OriginalSoftpcNinja.ps1; build native-console-frontend-test.exe;
run it through S2/control-observer/console-startup-observer.exe with
MVDM_OBSERVER_PRIVATE_DESKTOP=1, working directory O:/winnt and
--observation-timeout-ms 50000. Exact final report:
O:/winnt/logs/m0-t423-s3-async-frontend-verified.txt and its .console.txt.
The fixture SHA-256 is
1D0FE30789823A85A7AC39BF5D2BC907D6C69C462C526A2C734EB74958C037CB.

The report records exit zero and all explicit assertions:

- Completed target results 37, 0 and 259 remain exact while the actual helper
  is suspended; wait returns in 1015-1016 ms, bounded by final refresh rather
  than blocked indefinitely on presentation. Signalled process state, not
  the numeric value 259, determines completion.
- Helper death returns I/O error 109; explicit frontend cancellation returns
  995. In both cases the target remains live, the caller result sentinel stays
  unchanged, and releasing the test event later yields actual exits 41 and 43.
- A helper left permanently suspended cannot trap root teardown: actual
  result 47 remains intact, outstanding presentation is canceled, and helper
  cleanup completes in 5015 ms through the existing helper-only close bound.
- At fixture exit only the observation harness remains attached to its
  Console. This is native frontend fault acceptance, not DOS/mixed-chain,
  physical-focus, resize or control-key acceptance.

The next ownership binding is constrained by the original source, independently
checked in O:/repos.external/OpenNT/base/mvdm (read-only comparison):
dos/command/cmdexec.c::cmdExec32 first calls nt_block_event_thread, then starts
cmdCreateProcess; the latter retains original reentry accounting, resumed child
wait and completion. cmdExec32 and cmdReturnExitCode restore DOS input through
nt_resume_event_thread on the native-return branch. In
softpc.new/host/src/nt_event.c, blocking waits for the input thread to stall,
flushes output, returns unused controller and BIOS keyboard events, and restores
Console modes. Resume sets DOS modes and only then releases the input thread.

Therefore a frontend binding must preserve those ordered edges and buffered
events, including startup, reused-worker command receipt and native return.
GetNextVDMCommand's current command-ready callback alone is insufficient: it
does not represent all no-command/native-return paths. Merely launching a
helper, observing a frame, or observing a live worker cannot select input
ownership. Native-to-DOS handoff must also account for unread records already
forwarded to the hidden Console; stopping only the visible input pump would
strand those records. This is source-audit evidence and an implementation
constraint, not a claim that the new active-I/O binding is already connected.

No production source, mirror, guest, or O:/winnt package binary changed during
this fault-test/audit increment. S3 remained open for that binding, complete
mixed chains, remaining native contracts and cumulative delivery gates.

## Original handoff wired and normal four-level chains verified

This supersedes the earlier absent-binding statement, not the remaining S3
closure obligations. The unavailable boundary is the original shared Console:
DOS now uses the authenticated root channel, while native CUI uses another
Console. Neither a launcher PID nor a command-ready notification can replace
the original worker's input-thread block/resume ordering.

DIV-313 adds twelve source lines to nt_event.c (including declaration/comments),
only acknowledging inactive after the original block path and active before
the original resume path queries/restores DOS Console state. Original
cmdExec32/cmdCreateProcess/cmdReturnExitCode, BaseSrv record/reentry policy,
guest input and CPU semantics are unchanged. The adapter owns the copied
CONSOLE_IO_DOS_ACTIVE message (direct protocol 11); the root's existing native
frontend owns a local I/O lock and channel identity, not a task scheduler.
It excludes native paint/input while DOS owns the channel. Channel retirement
releases its borrowed binding before the root frontend is destroyed.

Before returning to DOS, the helper drains unread native records using original
ReadConsoleInputExW/CONSOLE_READ_NOWAIT (2), then the root prepends the complete
sequence once with WriteConsoleInputVDMW. Original OpenNT evidence:
windows/core/ntcon/client/private.c passes Append=FALSE to
WriteConsoleInputInternal; server/directio.c selects PrependInputBuffer.
This preserves records ahead of newer visible input without chunk reversal,
an invented keyboard parser or a guest queue. Missing API, malformed lengths,
allocation or transfer failure remains an explicit error, not silent loss.

Focused tests assert initial/false/true activation through the production
client; its expected terminal exit 73 is the original close-callback witness.
The actual helper test injects 604 records across three reads, including paired
Unicode keys, mouse, resize, focus and menu; memcmp verifies all records before
one newer visible key. Empty reads do not block; invalid limits are rejected.

Real-package logs below live under O:/winnt/logs. Each temporary package run
backs up, hashes and restores the six-file d0f856a50 baseline in finally; it is
not publication. Tests use unswitched private desktops and immutable guests.

- m0-t423-s3-io-binding-first: seven direct/nested/native/typeahead cases pass.
- m0-t423-s3-io-binding-dos17: all seventeen cumulative DOS cases pass, including
  COMMAND/EDIT/MEM, EDIT-to-MEM return, stream/EOF and exit results.
- m0-t423-s3-io-binding-four-level-results and the later font-seed-chains run:
  both mandatory normal topologies pass. A starts root COMMAND -> native CMD
  -> inner COMMAND -> native CMD and unwinds through MEM, with root DOS result
  1. B starts root native CMD -> COMMAND -> native CMD -> COMMAND and unwinds
  through MEM, with root result 23. Exact executed marker lines distinguish
  output from echoed input. The checked-in gate retains actual observed CMD
  process handles; .native-results.json proves intermediate exits 37 and 23,
  not only root completion. These are normal-chain results, not fault variants.

## Hidden font geometry regression and correction

The six-case native root gate exposed a real independent failure on this RDP
desktop. The disposable visible test Console used a smaller font to retain
an 80x300 buffer and five-row scrolled viewport. Hidden AllocConsole kept its
default font: its measured maximum viewport was only 43x33, despite a buffer
of 80x9001. Exact API diagnostics identified the first SetConsoleWindowInfo
as ERROR_INVALID_PARAMETER (87), before target startup. This is not a DOS
instruction, guest or task-completion failure. Previous passing runs had not
proved different-font geometry equivalence.

The native [window-size contract](https://learn.microsoft.com/en-us/windows/console/window-and-screen-buffer-size)
limits viewport size by both buffer and font/display geometry. The finite fix
extends root-to-hidden SCREEN_APPLY seeding with CONSOLE_FONT_INFOEX, validated
and applied only on the hidden backend before geometry. Private helper protocol
is 5. Native captured frames never change the visible user's font. No registry,
guest, shared library or Window-mode implementation was changed. All temporary
diagnostic API error encodings and prints were removed after localization.

MSVC x86 /MT incremental build succeeds. Evidence:

- m0-t423-s3-font-seed-native-{output,input,shell,native-nested,native-interactive,history}:
  all six cases pass actual output/input and exact target codes; history keeps
  prior shell text and 80x300 geometry. Interactive inner CMD returns 37,
  root returns 23; history target returns 19.
- m0-t423-s3-font-seed-unit: the actual helper suite additionally verifies
  explicit small-font seeding, exact 80x300/scrolled viewport/cursor, malformed
  font rejection and unchanged visible font, plus the 604-record reclaim test.
- m0-t423-s3-font-seed-native-console-capture and -native-console-frontend:
  production capture and asynchronous helper-fault suites exit zero, including
  completed 37/0/259 preservation, live-target survival and bounded teardown.

The final graph/source hashes, remaining control/resize behavior, mixed-chain
fault variants, cumulative final gates, coherent publication and P delivery are
still open. No S3 closure or full backend-contract pass is claimed here.

## Native key control dispatch: red test, original source and bounded repair

The new --control-input role in native_console_host_test uses an actual target
with a control handler and readiness handshake, not a synthetic completion.
m0-t423-s3-native-control-before-codes proves raw Ctrl+C arrives as a record,
but processed Ctrl+C times out with actual result 8 instead of handler result
42. Writing an INPUT_RECORD is therefore not control-event delivery.

Original windows/core/ntcon/server/input.c handles Ctrl-without-Alt key-down
before queue insertion: C only with ENABLE_PROCESSED_INPUT, VK_CANCEL even
without that mode; Break flushes input. The unavailable UI-side dispatch is
rehosted narrowly in run16's hidden native input adapter. It queries the actual
hidden input mode and uses GenerateConsoleCtrlEvent on its own Console group;
Windows owns handler delivery. The helper installs a non-inherited handler
after AllocConsole resets handlers, so it survives without setting an inherited
ignore attribute on native targets. Other records, including raw Ctrl+C and
Ctrl+Alt+C, still enter the native queue; no guest/CPU or BaseSrv changes.

m0-t423-s3-native-control-after first passes raw/processed C. The final expanded
m0-t423-s3-native-key-control-unit passes the full actual-helper suite plus
raw C=43, processed C handler=42, Ctrl+Alt+C record=43 and raw-mode Break
handler=44, with the helper retained. The fixture SHA-256 is
C5842236140D1649382CA612C975E124C274210A874BADB835FAA41595D852F6;
candidate run16 SHA-256 is
673D12724348046C5C85DDF439018BE26CE7517030ECF4F73FCE75D780A9697D.

This verifies the record-to-native-control boundary only. Incoming Windows
control notifications delivered directly to the root (especially Ctrl+Break,
which need not appear as an input record), and control behavior across all
mixed I/O states, remain explicit S3 work. Do not count the control row complete
or silently replace those events with ordinary key input.

Post-repair cumulative evidence: m0-t423-s3-io-binding-key-control-dos17-summary.json
records all seventeen expected/actual matches, with guest-screen witnesses in
the individual reports. m0-t423-s3-io-binding-key-control-wow-{winmine,sol,write}
keeps all three workers alive through the 16-second sample and shows the same
original Cannot find NETWORK.DRV modal as S2. The observer then reaches its
deadline; this is the owner-approved headless frontier comparison, not gameplay
or an application-success claim. SYSTEM.INI stayed byte-identical and both runs
restored all six published baseline hashes. No user desktop was switched.

The regenerated x86 source-manifest.json hash is
D03DD5A9BDB8782828B4A8C455A5E64C8F3DEB7BB2F11BF4E8D9C59E756CE70B.
Documentation governance and diff-whitespace checks pass. Work is still an
uncommitted S3 candidate; final control/resize/fault closure and publication
remain required before delivery.

The final m0-t423-s3-key-control-native prefix repeats all six ordinary native
CLI cases successfully after the key-control repair, including interactive
inner 37/root 23 and small-font history 19. The six O:/winnt files were again
hash-checked against the published S2 manifest; none remains a partial candidate.
