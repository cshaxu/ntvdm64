# P27 final source review — DIR224–237

Final DIR224–237 source review: fourteen files reviewed, nine mirror files changed.
The complete raw-byte census confirms reduction of 6 non-error points/32 lines;
this is mirror difference scale, not source line-count arithmetic. Cached full
product build exited0 and dual publication matched26 hashes. Fourteen targeted
runtime cases pass. Full and final addon verification remain in progress;
commit, push and closure are not yet claimed.

|DIR|File|Before → final points/lines|Restoration and residual necessity|
|---|---|---|---|
|224|kernel/profile.c|9/775 → same|No source change. Original profile cache/LUID/thread/security policy and resource-ID lookup require USER kernel ownership. Current HKEY read-only section provider does not supply those private objects. Retained original independent declarations remain; prior complete omitted-unit inventory still applies. No restoration inferred merely from absence of product calls.|
|225|kernel/queue.c|18/6168 → 17/6164|Restored original allocation pragma span and removed its displaced line correction. This restores harmless original compiler metadata, not a queue allocator. Remaining omitted queue/thread/input scheduling functions require original RIT/THREADINFO/desktop queues; existing native dispatch/runtime owners do not supply those kernel structures.|
|226|kernel/server.c|14/2298 → same|No source change. Original USER server globals/function-table initialization and private GDI measurement/service ownership remain separate from finite native defaults/publication. Corrected provider naming below; a same-sounding modern function is not proof of original internal ABI equivalence.|
|227|kernel/taskman.c|14/43 → same|No source change. Current reentrant callback/task execution target is explicit; TLS recipient identity is not an independent original scheduler. Original RIT/shell private objects are not native HWNDs. Remaining boundaries preserve synchronous owner/lifetime rather than adding a second scheduling state.|
|228|kernel/userk.h|40/234 → 40/228|Removed six overwritten numeric #line directives. All retained nonblank logical locations remain unchanged. Original declarations otherwise retained; remaining host/private ABI bindings still track actual provider domains.|
|229|rtl/chartran.c|1/16 → 1/14|Moved the two declaration-context includes into the two existing compile entries. Actual LARGE_STRING12 → native descriptor16 synchronous capture remains, including size/offset assertions and original counted-string interpretation. This is a real representation conversion, not a compiler-style preference.|
|230|rtl/draw.c|6/57 → 5/55|Removed the inserted precomp/include line pair; product draw and push_owner retain their respective original compile contexts via /FI. Native brush/metric providers and XP COLOR_MAX capacity remain necessary; UAH owner/lifetime cannot be replaced with an unrelated public draw call.|
|231|rtl/drawtext.c|2/4 → 1/2|Removed inserted precomp/include line pair; product and state_drawing_text retain same context. Remaining SYSTEM_FONT charset capture uses native GDI rather than the unprovided kernel-owned ghdcBits2. Do not call it an original GdiGetCharDimensions implementation.|
|232|rtl/help.c|2/8 → 1/4|Removed three context includes and diagnostic correction; both full-TU entries force those same three headers in the same order. Actual help scalar remains bound to a generation-pinned native window, not original kernel atom/property objects. Original traversal algorithm remains.|
|233|rtl/text.c|1/2 → 0/0|Restored active XP source byte representation; existing excluded branch retained. Original XP client wrapper preincluded declarations before ../text.c. Three actual compilation entries now provide the same precomp context, including the failure fixture's distinct allocator/extent callbacks.|
|234|rtl/userrtl.h|3/11 → same|No source change. Four direct REBASE macros describe already borrowed host pointers; XP macros relocate kernel-desktop addresses. Full w32p/ntuser declarations cannot create that missing ownership. Independent active declarations remain and existing #error arms are untouched.|
|235|rtl/winmgr.c|2/353 → 2/352|Moved only precomp inclusion to three existing full-TU entries. Kept gpsi rebinding and #line315. FindNCHit/_HasCaptionIcon omission remains a coupled private icon/property/HM-object boundary; actual DefWindowProcW WM_NCHITTEST is bracketed by native borrow/lifetime ownership. Other original relationship/border helpers retained.|
|236|rtl/wow.c|4/204 → same|No source change. Four omitted HM validators require shared USER handle-table uniqueness/type/private pointers and desktop rebasing. Native HWND validation returns generation-bound borrowed views; CPD context callback is separate and not a generic shared-table owner. Original independent hook/debug/category helpers remain.|
|237|server/exports.c|2/11 → 1/2|Restored exact _UserSoundSentry. Existing compat/base_interactive owner bridges public SoundSentry BOOL into XP NTSTATUS; FALSE must be negative, any nonzero BOOL successful. Modern same-name NtUser export cannot be treated as XP NTSTATUS. Existing token allocation/query/free/LUID path unchanged; remaining finite include is a modern standalone service boundary.|

## Correct provider attribution

XP kernel/server.c GetCharDimensions calls _GetTextMetricsW through TMW_INTERNAL/GreGetTextMetricsW and then five-argument GreGetTextExtentW with GGTE_WIN3_EXTENT. Actual wow_edit_entry_bindings.c calls wow_edit_native_GdiGetCharDimensions, resolved by wow_native_controls.c from gdi32!GdiGetCharDimensions. The native TEXTMETRICW/height provider is not the original internal function. Its existence does not establish the internal Gre contracts. Likewise drawtext.c's native SYSTEM_FONT charset query is not evidence that an original kernel DC owner exists.

## Complete compilation-context correspondence

All 14 full-TU entries found under test/integration/setup are wired. Existing nt.h is forced before the appended context; original /I priority and /Gz remain unchanged.

- draw.c: wow32 control-draw -> compat/control-drawing/precomp; control push_owner -> test/edit-drawing/precomp.
- drawtext.c: wow32 control-text-rtl and control state_drawing_text -> compat/control-drawing/precomp.
- text.c: wow32 control-text-extent and control string_extent -> compat/text-measure/precomp; control measure_failure_body -> test/text-measure/precomp.
- winmgr.c: wow32 control-view-winmgr and control navigation_graph -> compat/control-client/precomp; control view_winmgr -> test/edit-view/precomp.
- chartran.c: wow32 adapter-win32_chartran and control string_conversion keep already-forced wow_user_client_view_layout, then force wow_char_conversion_abi and wow_native_text_descriptor.
- help.c: wow32 adapter-win32_help and control navigation_help force wow_user_client_view_layout, wow_window_client_state_bindings, then exact absolute rtl/userrtl.h. This last absolute path preserves the original source-local quoted include resolution; no new aggregate shim.

The separately generated GetPrefixCount projection already has explicit control-drawing/precomp.h and is not another full-TU entry. It was not changed. No source function or adapter algorithm was moved into build code.

## #error and diagnostic mapping

logical-map-check.json compares unchanged nonblank source segments between HEAD and current. The fourteen files preserve every previously retained original-code diagnostic mapping. The only differences are the local chartran capture block (13 lines shift by -2) and the two local gpsi macro lines in winmgr (-1); subsequent existing #line restores original-source mapping. These local diagnostic positions are not functional necessity evidence and do not justify keeping extra includes. Existing excluded arms remain under their original conditions; no new exclusion condition or hidden omitted block was introduced.

## Minimal final verification and status

One final cached product build must compile/link all affected real objects. Existing x86/x64 system-fixtures now contain base_sound_sentry_fixture, directly compiling both real source bodies and replacing only public SoundSentry with a controlled BOOL provider. Test assertions require NT_SUCCESS sign, not one chosen status constant; cases FALSE/TRUE/noncanonical TRUE and exact call counts catch the actual ABI mismatch without global accessibility side effects.

After product build, run existing system-fixtures x86/x64 and the two base_sound_sentry_fixture executables. Refresh existing x86 wow-controls once if needed, then run its six affected fixtures: wow_control_string_fixture, wow_text_measure_failure_fixture, wow_control_draw_state_fixture, wow_button_drawing_fixture, wow_dialog_navigation_fixture, wow_edit_view_fixture. Reuse original-server-lifecycle-test for the unchanged interactive-scope/token binding lifetime. Capture actual compiler /showIncludes selections, final binary/source identities, output and exit status. Prepared wiring is not test success; root will attach final results. No new Full started here.

## Whole-repository census and disposition

Fixed XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89; original Git bytes,
only4077 evidenced original error bodies excluded. LF/EOF/#line remain counted.
All3163 source hashes and the original exclusion intervals were verified.
No unmatched exclusion, baseline ambiguity or absent tracked source was found.

| Metric | P26 | P27 | Delta |
|---|---:|---:|---:|
| Non-guest files |1417|1417|0|
| Byte-identical |879|879|0|
| Equal after exclusions |1186|1187|+1|
| Different after exclusions |231|230|-1|
| Non-error points |1728|1722|-6|
| Non-error difference lines |32623|32591|-32|

Host remains1073files/1296points/6277lines. Non-mvdm is344files/426points/26314lines.
Guest remains1746/1746 byte-identical. S27 cumulative reduction87points/505lines;
source review237/237files and1809/1809 admission points. Complete original
restoration IDs:X07983,X08155,X08162,X08179,X08181,X08333. Other partially reduced
points retain their stable IDs and disposition. Current1722 residual points have retention approval and all remain in the
remaining-difference register (s22-pending-decisions.csv):1722 rows/32591 lines.
The owner clarified that already-authorized, evidence-backed bug repairs do not
require a second retention approval. P27 reconciles existing authority and the
P17 CHAIN2 repair evidence; it does not introduce code or increase mirror scope.

Evidence: build/t485-s27/p27/census/{files,points,exclusions,summary}.json;
ledger-review/final-validation.json; parallel-dir233-237/p27-readonly/logical-map-check.json.
The shared S22 files/points/pending tables and host census are synchronized;
six restored items remain explicitly local-pending-delivery until final checks.
The final read-only recheck matched all3163 current source hashes and all1722
active stable-ID rows to the census by path, original/current location and
added/removed counts. All nine changed files match the four shared CSVs; the
six zero-residual restored IDs are absent from the pending table. The earlier23 pending rows/75lines were historical bookkeeping, not new
unapproved changes. Ten rows/48lines were reconciled to specific or standing
authority; the remaining13 CHAIN2 rows/27lines are now approved-retain under
the owner clarification above and P17 bug/verification evidence. All1722 active
rows are approved-retain and remain in the same residual register. Approval
does not remove an existing difference; only complete restoration removes it. No source/count
mismatch or unproved exclusion was found.

## Package and tool scope

The same batch preserves unrelated files during Win1.01/3.0/3.1 UNAPPLY. Five
existing tool suites pass with final consumed script/input hashes; obsolete
Win95 scripts are removed only after their cases pass in the current profile
suite. Raw evidence: build/t485-s27/p27/unapply/result.json and tools-review-inputs.json.
REG/WINPATH parallel changes still require their own final source/publication
identity and targeted evidence before inclusion in this delivery.

VCDEX archive provenance now names its exact historical Git object rather than
an absent live build path. The73-member ZIP is unchanged. The archived file is
historical NT4 host material, not an XP guest claim; all current runtime staging
paths replace it with the current XP-built host VCDEX. Guest1746 and ZIP73 member
identities are verified in build/t485-s27/p27/final-package-audit/.

First publication failed on a running O:/WINNT instance's DLL lock. The two
process identities were verified under that installation and ended under the
owner's standing delivery authorization. The same staged package was then
published successfully; no rebuild or discarded test result was needed.
Logs:publish-locked.log/exit,publish.log/exit,publication.json.
Non-error line components: P26 deleted26379/added6244; P27 deleted26368/added6223.
Delta deleted-11/added-21. Independent categories are not subtracted from raw totals.

## Targeted verification update

All14 targeted cases pass: two SoundSentry architectures, eleven original-control/
lifecycle fixtures and the BaseSrv lifecycle test. Old fixture provider omissions
were repaired without product changes; see [fixture reconciliation](p27-fixture-reconciliation.md).
The BaseSrv first run used the wrong working directory; the corrected owned-media
working directory passes. Initial failures and successful retries remain separate.
Evidence:build/t485-s27/p27/targeted-result.json and lifecycle-inputs.csv.
Full25 independent gates passed (wrapper exit0);8 actual REG/WINPATH consumers await the
final addon identity. Neither partial selection nor targeted success closes S27.

Owner requested a prior-version comparison before the final addon checks.
P26 10ccabc50 driver/path/launcher bytes are frozen under build/t485-s27/p27/old-addon;
P27 isolated host remains the execution package. Original Win95 startup roundtrip,
WAV and MIDI gate bodies/expectations are retained. The three-gate comparison
is running; it is not acceptance of the new consolidated addon. Preparation
identity/changes are in old-addon/inputs.json and independent review.

The initial old-addon comparison incorrectly overlaid installed SETVER.EXE
with its unconfigured release image. WAV/MIDI rejected the DOS version; the
startup roundtrip lacked its handshake. These failed attempts remain in
old-addon/results.json and are not attributed to a product regression.
The corrected copy leaves installed SETVER unchanged and asserts its hash
against InstallSource, with new output under old-addon/corrected. Runtime
acceptance remains pending; the independent25 passes are unchanged.

## Prior authorization reconciliation

Ten residual points/48 lines already have explicit P59 or standing small-diff
authorization. Their recorded shapes and evidence were checked; the main
register now records approved-retain while retaining every actual difference. This is
not a new approval or new source edit. Active totals remain1722/32591:
1722 approved points and1722 residual-register rows/32591 lines. The earlier
23/75 and intermediate13/27 counts describe only authorization-reconciliation
subsets, not the remaining-difference population. The owner clarified
that the already-authorized, evidenced CHAIN2 bug repair needs no second
retention approval. Source evidence and original approvals remain in the rows.

Corrected old-addon comparison completed3/3,wrapper exit0: real Windows95
startup and two fullscreen transitions, WAV endpoint and MIDI endpoint pass.
Known guest exit1 remains separately accepted. Current installation1179 input
hashes match the prior P26 accepted installation exactly. No product repair
was needed for the initial unconfigured-SETVER preparation failure.
Evidence:old-addon/corrected/results.json and per-case runtime/endpoint logs.
Final acceptance now uses the new consolidated addon per the owner request.
A separate two-site full-width file-length correction in REG/WINPATH is
being built/tested before those final eight Windows gates.

Residual-register correction: the owner clarified that the existing pending
file is the complete current remaining-difference list, not an approval queue.
It now matches all1722 active stable IDs and32591 lines in main-register order;
owner_decision preserves approved-retain. Six P27 complete restorations and
all other zero/historical restored records are excluded. Existing historical
minimal-alternative text is reused by ID where available; other rows cite the
current main decision and its existing review without inventing verification.

## Final addon verification sequence

The first frozen-addon Windows selection completed all eight gates, but its
post-run source check correctly rejected newly edited WINPATH source. These
are intermediate-input passes, not final-source acceptance. The follow-up
canonical addon build/publication completed successfully. Final published
GRP/LNK reject real >4 GiB sparse inputs without mutation. WINPATH's first
final test output exceeded PIF path capacity; the unchanged published binary
passes with the bounded build/wp27f output. Preserve both attempts.

A fresh final2 input freeze includes all per-tool header dependencies and
the manifest. The same eight gate bodies run again for changed consumed tools;
the 25 independent passing gates are retained without repetition. No final
Full or delivery claim is made until final2 completes and identities match.

Final ledger review also corrected two stale P26 delivery labels (X07649
and X07928). Their source changes were already committed in10ccabc50 and
covered by P26 Full33/33; this is no new source restoration or delta. A first
precommit count accidentally included13 consolidated-delivered historical
alias rows; the corrected count filters live IDs and agrees with the actual
census and remaining register:1722/1722, no missing IDs. All3163 measured
source hashes and26 published host hashes remain unchanged from P27 evidence.

## Final verified delivery inputs

Final2 Windows8/8 and its post-run identity check pass; independent25/25
are retained for the unchanged consumed inputs, giving Full33/33. Final addon
canonical build/publication0, GRP/LNK/WINPATH published-binary targeted checks
and unchanged publisher input-rejection checks pass. See [final receipt](p27-result.json).
This outcome supersedes all earlier pending-verification statements above;
failed attempts and intermediate package evidence remain preserved. The six
fully restored P27 records now carry this delivery disposition; every1722
actual residual remains in the current difference inventory. Git submission
is the final delivery step, not inferred from test success.

P27 joint delivery committed and pushed as be411d9bc0ea52799b37b8c4ca33b49220a8823b; HEAD/origin0/0 and a clean tree were verified before the documentation-only closure.
