# M0 T433 native components x64 closure

## Owner disposition

On2026-10-06 the owner says “t收口 队列给我看看”, closing T433 on delivered
engineering evidence. No additional physical desktop/RDP/gameplay acceptance
is inferred. S1–S7 have recorded conclusions; the planned S8 integrated audit
is folded into this owner-directed closure using final S7 evidence, not claimed
as a separately executed implementation stage. No new T/S is admitted.

## Final delivered baseline

S7 production d1aa8336c3940e84879d6bc3c625a2ea5175ced1 and closure
31a1487e41657e07d8727b1078c9fc36d0a2f2c8 are pushed. The ten-image manifest at
build/M0-T433/S7/r030-final-runtime matches O:/winnt/system32. This closure
rechecks all ten hashes read-only; no build, test/process launch or deployment.

| AMD64 | I386 |
| --- | --- |
| run16.exe, ntsrv.exe, ntcon.exe, ntvwm.exe, ntmon.exe, nthook64.dll | ntvdm.exe, WOW32.DLL, VDMREDIR.DLL, nthook32.dll |

APP0.0.433/RPC41/I/O25 remain. NTVDM retains x86 CCPU40; one native worker runs
both target widths with matching Hooks. NTSRV remains task/lifecycle/I/O
authority; NTCON is worker-neutral. Local native ABI adaptations are registered
and copied protocols stay fixed-width. S7's PIF repair restores the launcher's
current association only after authenticating its completed DOS task and live
native parent. No guest/mirror repair, delay, new state/protocol or helper.

## Closure audit and evidence

- [S1 audit/design](../etc/evidence/m0-t433-s1-native-width-audit.md).
- [S2 worker](../etc/evidence/m0-t433-s2-native-worker-migration.md).
- [S3 frontend](../etc/evidence/m0-t433-s3-native-frontend-migration.md).
- [S4 monitor](../etc/evidence/m0-t433-s4-native-monitor-migration.md).
- [S5 launcher](../etc/evidence/m0-t433-s5-native-launcher-migration.md).
- [S6 service](../etc/evidence/m0-t433-s6-native-service-migration.md).
- [S7 batches/PIF](../etc/evidence/m0-t433-s7-mixed-batch-tests.md).

Final S7 Full14 passes409388ms, including Console17/Window17, independent WOW
frontiers, version/failure/receipt/cleanup, GUI, relaunch/isolation and handoff.
Both-width service29, mixed/search/native16, typeahead6, exact missing-command
Search/Native10 and actual COMMAND/CMD32/CMD64 WOW BAT/UI3 pass. r038 retains
coherent S6 recovery/publication hashes; r039 actual deployed DOS/32/64 smoke
and all ten hashes pass. Z: is removed; no diagnostic EXE is published.

No universal BAT, arbitrary geometry/environment, long-path recovery or WOW
gameplay completion is claimed. WINMINE visible UI is proved; SOL/WRITE retain
known independent frontiers, not functional success. The earlier unclassified
rapid-interactive observation remains TODO. Physical/RDP limits remain as
recorded. No existing limitation is silently closed.

The next [Queue](../states/QUEUE.md) candidate is read-only worker task traces
and NTMON hierarchy, followed by separate WOW capability packages. Observation
must not become another scheduler/completion/lifecycle authority. Queue order
is unchanged; this closure does not admit its head.

## Retained pre-closure status snapshot

The following CURRENT content is historical only. “T433 remains open” and
“S8 awaits admission” refer to the state before the owner's closure; the
disposition above supersedes them. Closed S briefs/run chronology are retained
here, allowing CURRENT to return to a compact intermission record.

# Project Status

## Current Work

**No active M/T/S packet.** T433 remains open. S7 mixed-width batches and
nested-PIF resume repair are delivered; S8 awaits admission.

The owner authorizes closing the delivered single-worker/dual-Hook package
without manual acceptance and admitting the next Queue candidate. This is
owner-directed closure on automated evidence, not a claim of hands-on testing.
[T432 closure](../history/m0-t432-single-worker-dual-hook-closure.md) retains
the delivered baseline, superseded research and known limitations.

## Last Packet — S7 (closed)

| Field | Required record |
| --- | --- |
| Identifier Mode | M0 T433 S7; Ordinary Mode; mixed-width batch verification and approved nested-PIF parent-resume repair. |
| Candidate Proposal | [Native component migration](m0-td-retired-proposal-project-components-native-x64-001.md); [S7 plan](../etc/operations/t433-native-components-x64-plan.md#planned-s7-mixed-163264-bit-batch-verification). |
| Admission And Approval | Owner admits COMMAND/CMD mixed-width batch tests and, after measured DOS7/resume1067 evidence, says “批准修复”. Extend S7 only to the existing parent-origin/lifetime/handoff defect, preserving NTSRV authority and original PIF execution. |
| Objective | Reproducible mixed16/32/64 BAT execution from both DOS COMMAND and native CMD, proving actual target width, sequence, nested CALL/child return, results/branching, I/O and cleanup on the S6 package. |
| Non-goals | No guest/original mirror modification, new hook/worker/helper/protocol/registry, error suppression, delay workaround, process-tree policy, universal BAT compatibility or automatic S8/T closure. |
| Reference Baseline | S6 production35a38780a, closure2ec54eeea; sealed build/M0-T433/S6/r011-final-runtime and published O:/winnt/system32, six AMD64/four I386 images; APP433/RPC41/I/O25. Full14, Console17/Window17/WOW, both-width service29/Hook147 and real handoff pass. |
| Files And ABI Surface | NTSRV-private native_commands.c authenticated parent-resume association; targeted service fixtures and test-owned native32/64 probes/BAT scripts under test/. build/M0-T433/S7 artifacts only. Original guest/media and production ABI unchanged. |
| Applicable Rules | AGENTS authorities; original CCPU40 execution and immutable guest; test-only provenance, native-width MT builds, exact owned cleanup, global BaseSrv serial isolation and Z: only. Preserve unrelated changes. |
| Verification | Build both native fixture widths; run COMMAND, SysWOW64 CMD and System32 CMD batches in Console/Window; unique run journal and output files, ordered markers, actual child/exit/width, CALL, ERRORLEVEL, missing/nonzero, quoting/CWD/PATH COM/EXE/BAT/PIF, redirection and START/wait where supported. Review harness false-positive negatives and package hashes; retain source attribution for unavailable original semantics. |
| Expected Markers | Exact per-case sequence and run ID, actual16 guest output/result and32/64 probe machine, correct native waits/exit codes/conditional branches, no premature parent output, final input/control return, no cross-session or leaked test processes. Input delivery alone is not execution proof. |
| Asset Needs | Sealed S6 package/recovery; existing owned Console/Window observers; MSVC14.43/SDK22621/MT x86/x64; existing authored G7.COM and original media. No new Microsoft source or guest binary rewrite. |
| Reporting Requirements | Capability ledger by shell/display mode; same batch syntax subset versus legitimate DOS/CMD differences. Separate verified success, original-source limitations and unknown/project defects; record commands, hashes, failures and cleanup. |
| Stop Conditions | Unexplained failure, production gap requiring expanded scope, original mirror/guest repair, new control authority/helper or weakening assertions. Diagnose before seeking scoped implementation approval. |
| Exit Criteria | Strict mixed/search/native/typeahead cases and focused parent-origin/PIF lifecycle negatives pass; affected builds and retained Full14/Console17/Window17/WOW gates, coherent ten-image publication and deployed smoke; governance/link/diff review and commit/push. T433 stays open; S8 awaits admission. |
| Original Owner Request | “准入下一个s 添加混合位数的批处理测试 用command和cmd分别执行”. |
| Similar-Issue Sweep | COMMAND versus CMD CALL/return and ERRORLEVEL, WOW64 file view versus real image width, both Hook origins, quoting/search, actual versus startup-only GUI completion, stdin/stdout/stderr, typeahead, final I/O return and cleanup. |

## S7 Closure Record

[S7 evidence](../etc/evidence/m0-t433-s7-mixed-batch-tests.md) records the
confirmed independent-PIF association bug and one-assignment NTSRV repair at
the authenticated parent-resume boundary, without mirror/ABI changes.
r031 Mixed/Search/Native16, r033 typeahead6, r043 actual WOW BAT/UI3 and r044
exact missing-command Search/Native10 pass. Both-width service29 and journal
oracle negatives pass. r034 Full14 passes409388ms, preserving Console17,
Window17 and three WOW frontiers. r038 publishes the coherent ten-image set;
r039 deployed DOS/32/64 smoke and all hashes pass, Z: removed. Only NTSRV
changes from S6. Reviewed production P1 d1aa8336c3940e84879d6bc3c625a2ea5175ced1
is committed/pushed. Documentation-only P2 records bounded automated closure,
not owner manual acceptance. S8/T closure is not admitted.

## S6 Audit Progress

S6 audit checkpoint: [NTSRV native mirror audit](../etc/evidence/m0-t433-s6-native-service-mirror-audit.md)
pins the published/cache I386 service and its actual35-unit closure: original
srvvdm.c/error.c only, no RTL environment/time/x86 assembly member. Build-only
candidate copies with seven srvvdm numeric/tag expressions and15 project
conversions compile/link AMD64. Scoped integer-zero NULL binding avoids eleven
unnecessary original literal edits without suppressing nonzero narrowing.
Both-width layout/receipt-tag probes pass; copied values stay36/16/32 bytes.
Proposed incremental mirror budget1 file/7 code lines is below S5's4/14.
Owner approves implementing this bounded proposal. Implementation, runtime
and coherent publication verification are complete. Production P1
35a38780a16c7a62402fd8bc41c9980acf3f25ec is reviewed, committed and pushed.

[Implementation evidence](../etc/evidence/m0-t433-s6-native-service-migration.md)
records final native producer/import, both-width layouts/service29 and
Hook147/147 passes. r012 Full14 passes438018ms with Console17/Window17 and
independent WOW frontiers. r022 proves both CMD widths, both display modes,
DOS parent-return and actual Hook legacy/WINMINE chains. r020 publishes the
six-AMD64/four-I386 ten-image set; r021 actual deployed DOS/32/64 smoke and
all hashes pass, Z: removed. Seven original expressions only; algorithms,
wire and guest contracts unchanged. S6 is closed on bounded automated evidence,
not owner manual acceptance. Documentation-only P2 records this delivery.

## S6 Closure Record

[S6 delivery evidence](../etc/evidence/m0-t433-s6-native-service-migration.md)
records native NTSRV, exact seven-expression original diff, both-width service
fixtures, final Full14, real32/64 handoff/Hook chains, coherent ten-image
publication and deployed smoke. Production P1 35a38780a is pushed; no further
production edits occur in closure P2. Six AMD64/four I386 images remain at
O:/winnt/system32 with verified hashes and recovery backup. T433 stays open;
no S7/S8 admission or physical/manual acceptance is claimed.

## S5 Closure Record

[S5 closure evidence](../etc/evidence/m0-t433-s5-native-launcher-migration.md)
records the delivered AMD64 launcher, publication and retained limitations.

| Field | Required record |
| --- | --- |
| Identifier Mode | M0 T433 S5 closed; Ordinary Mode. Production P1 39fe1f8a93c855a59298877ec10a93d8dd8bb92d committed/pushed; documentation-only P2 records closure. |
| Candidate Proposal | [Native x64 launcher/frontend/monitor](m0-td-retired-proposal-project-components-native-x64-001.md). |
| Admission And Approval | Owner admits S5, reviews the audited vdm/capture expression changes and requires x86/x64 compatibility, then says “好的，请你开始实施。” Implement the bounded native launcher and minimal registered local-ABI adaptations; preserve original x86 behavior and fixed wire/guest types. |
| Objective | Migrate the single run16.exe to AMD64, preserving shared CWD/PATH COM/EXE/BAT/PIF discovery, original DOS/WOW classification/client/environment semantics, native image fallback, unchanged CLI and GUI startup/explicit wait/direct receipt/Console restoration behavior. Build/test, coherently publish, review/commit/push and report. |
| Non-goals | No second launcher, classifier/search policy, new helper, worker-base/frontend renderer dependency, private PEB/TEB offset emulation, x64 MVDM/service/DLL migration, protocol redesign, guest patch, global WOW64-redirection disable or automatic S6 admission. |
| Reference Baseline | S4 production03456b24ce2616080fbb3bc84090939c42b71f22, closuredf3a50c70; sealed build/M0-T433/S4/r002-runtime, publication r006 and deployed checks. APP0.0.433/RPC41/I/O25; NTCON/NTVWM/NTMON/Hook64 AMD64, six I386 images. Retain coherent recovery and recorded geometry/environment/long-path limits. |
| Files And ABI Surface | run16-exe, finite Hook context-only slice, architecture-local common/client/MIDL and historical host ABI dependencies. Audit actual original vdm/classifier/capture/error/environment calls before adaptation. Copied wire records stay fixed-width; local pointers/resources/alignment follow the consumer ABI. |
| Applicable Rules | AGENTS authorities, source-first recovery, original mirror minimality/provenance and immutable guest, one active S, owned/borrowed resources, no mixed library ABI, preserve other-session modifications and unchanged execution owners. |
| Verification | build/M0-T433/S5/r001 onward. Image-matched original/project dependency ledger, local capture/message/RTL environment and native structure probes, checked capability parser/formatter, shared search/classification/CLI negatives, architecture-local native builds. Real x86 service/NTVDM, native32/native64 CUI/GUI, both Hook origins and launcher context-only propagation, nested DOS/native/reentry, true receipts/results and final Console restoration, failures/cancellation/cleanup. Retained Console17/Window17/WOW frontiers, version mismatch, no fallback, coherent ten-image publication/deployed smoke. Governance/link/diff review. |
| Expected Markers | run16/NTCON/NTVWM/NTMON/Hook64 AMD64; NTSRV/NTVDM/WOW32/VDMREDIR/Hook32 I386. Same names and system32 layout, CLI/search and task semantics. No new registry/scheduler/control edge or bitness-only protocol bump. |
| Asset Needs | S4 package/recovery, current image-matched run16 map, original source and bounded compatibility headers, delivered Hook64 classifier/context and native common/RPC work, MSVC14.43/SDK22621/MT and unchanged original media. |
| Reporting Requirements | Distinguish confirmed narrowing, retained original assumptions and unproved obligations. No zero-mirror-diff promise before capture/environment audit. Report minimal adaptation alternatives and any required owner decision; retain failed experiments and prior limitations. |
| Stop Conditions | Unknown provenance, substantial or unapproved original mirror change, replacement classifier/CSR shell, new helper/authority, pointer truncation or accidental wire widening, changed launch syntax/search semantics, broken context/receipt/restore ordering or unexplained baseline regression. |
| Exit Criteria | Actual selected closure compiles natively with focused ABI and real workload/failure/cleanup gates, existing assertions/capabilities retained, coherent ten-image publication and deployed checks verified; source/evidence reviewed and committed/pushed, clean worktree. T stays open; S6 requires admission. |
| Original Owner Request | “S2: NTVWM; S3: NTCON; S4: NTMON; S5: RUN16”; now “对，准入S5，然后报给我，run16迁移会有哪些问题和难点？” |
| Similar-Issue Sweep | Pointer metadata/alignment versus numeric DWORD/ULONG fields, allocator/RTL/TLS ownership, capability text overflow and formatting, original NE/native machine classification, actual file identity under WOW64 views, Sysnative fixture selection, native target versus launcher Hook machine, real flags/handles/results, mixed-width command/capture marshalling and borrowed Console restoration barrier. |

## S5 Implementation Progress

S5 delivered implementation: [native launcher evidence](../etc/evidence/m0-t433-s5-native-launcher-migration.md)
records AMD64 run16, minimal registered native capture/client adaptations and
the existing NT VM declaration-carrier correction, with unchanged original
RTL algorithms. Both-width ABI/lifetime/environment fixtures and search/
classification pass; both Hook origins147 pass. Final r008 Full passes WOW
and Console17 but Window native-zero times out. Three same-case comparisons
per S4/S5 package pass, not a repair. Owner directs continued investigation.
The strict echo wait expected ver but received VER before sending Enter:
the SendMessage fixture had not supplied the target UI keyboard-state table.
Owned private-desktop input state is now explicit; controlled Caps negative
reproduces the exact failure with zero Enter, while normal exact input passes.
No production change or case-insensitive assertion workaround. r014's later
rapid-interactive outer81 remains an unclassified debt, with failure-only
diagnostics, S4/S5 comparisons and144 diagnostic rounds; no repair claimed.
Final r026 Full passes all14 groups in442666ms, including unchanged12-round
interactive assertions. Actual Hook-to-legacy chains pass from both widths,
with actual WINMINE windows; additional AMD64 nested Window return23 passes.
r020 coherently publishes the final ten-image package, preserving S4 recovery;
r021 actual deployed DOS/32/64 smoke and hashes pass. S5 reviewed production
P1 39fe1f8a93c855a59298877ec10a93d8dd8bb92d is committed/pushed; documentation-only
P2 records closure. The unclassified rapid observation remains TODO, not
claimed repaired or automatically assigned to a new active task. S6 remains
unadmitted and T433 open; no manual owner acceptance is claimed.

## S4 Closure Record

[S4 closure evidence](../etc/evidence/m0-t433-s4-native-monitor-migration.md)
records native monitor verification, coherent publication and retained limits.

| Field | Required record |
| --- | --- |
| Identifier Mode | M0 T433 S4 closed; Ordinary Mode. Production P1 03456b24ce2616080fbb3bc84090939c42b71f22 committed/pushed; documentation-only P2 records closure. |
| Candidate Proposal | [Native x64 launcher/frontend/monitor](m0-td-retired-proposal-project-components-native-x64-001.md). |
| Admission And Approval | Owner says “准入S四，给我汇报一下情况。” then “开始执行，帮我把NT Monitor做成原生64位EXE。” Admit and implement only S4 NTMON after delivered S3. |
| Objective | Migrate the single ntmon.exe to AMD64 with architecture-local management/RPC dependencies, preserving service-only snapshots/tree selection, labels, existing hotkeys, explicit close authorization and disconnected-monitor behavior. Build/test, coherently publish, review/commit/push and report. |
| Non-goals | No new monitor feature, task observation/registry, local process enumeration, worker-base dependency, helper, GUI frontend, protocol redesign, original mirror change or x64 run16/NTSRV/NTVDM/WOW32/VDMREDIR. S5 is not admitted. |
| Reference Baseline | S3 production245d3ac120cc060b04189bfa5118e08b34fd2a76 and closure1de70587b2c175ebafce3e171188c7481e85de83. Sealed build/M0-T433/S3/r002-runtime, publication r008 and smoke r009: ten images APP0.0.433/RPC41/I/O25; NTCON/NTVWM/Hook64 AMD64, seven others I386. Retain recovery and recorded default-desktop/environment limits. |
| Files And ABI Surface | Own ntmon-exe/main.c, selected common management/RPC and NTSRV-owned client transport, architecture-local MIDL, finite build/import/staging/verifier selection and relevant tests. Copied keys/rows retain fixed widths; native handles/pointers stay local. |
| Applicable Rules | AGENTS authorities, original-source provenance and mirror-minimality, one active S, resource ownership and architecture-local MT builds. Preserve other-session modifications and source/guest bytes outside scope. |
| Verification | build/M0-T433/S4/r001 onward. Audit actual selected map/source closure; AMD64 monitor/client/MIDL build; native layout/key/label/hotkey/selection tests, snapshot/close RPC against x86 NTSRV, permissions/stale identity/version/malformed results, disconnection/reconnection and cleanup. Real frontend/DOS/WOW/native32/native64/GUI projection and selected-close isolation; retained product/WOW gates; coherent ten-image publication, hashes and deployed monitor smoke. Governance/link/diff review. |
| Expected Markers | One AMD64 NTCON/NTVWM/NTMON/Hook64 and six I386 images. Service remains the only snapshot/identity/control authority. Same DOS/WIN16/WIN32/WIN64 labels, no MEMBERS or new grouping, title NTVDM Task Monitor and UP/DOWN/DEL/ESC behavior retained. No original mirror diff or protocol bump merely for bitness. |
| Asset Needs | Existing MSVC14.43/SDK22621/MT x64 island, S3 native generator/common/MIDL work, x86 formal cache, current monitor layout/RPC fixtures and immutable package/media. No external source or new runtime asset. |
| Reporting Requirements | Distinguish admission/source audit, compiler/unit results, real service/control proof and publication. Retain prior limitations; no physical-desktop or WOW-gameplay claim. |
| Stop Conditions | Original-body rewrite, unknown provenance, new helper/protocol/registry/control edge, pointer narrowing or copied ABI drift, changed labels/hotkeys/close permissions, unsafe process control or unexplained baseline regression. |
| Exit Criteria | Selected native dependencies and positive/negative/UI/RPC/control/cleanup tests pass with original assertions; existing package capabilities do not regress; complete ten-image publication/deployed checks pass; source/evidence reviewed and committed/pushed, clean worktree. Await owner direction rather than auto-admit S5. |
| Original Owner Request | “S2: NTVWM; S3: NTCON; S4: NTMON; S5: RUN16”; now “准入S四，给我汇报一下情况。” |
| Similar-Issue Sweep | HANDLE/RPC binding width versus fixed PID/key/count/FILETIME fields; DTO/MIDL alignment and allocation ownership, stale row/confirmation identity, native format specifiers, Console render/input/restore, reconnect/error paths, build fallback and package PE/hash expectations. |

## S3 Closure Record

[S3 closure evidence](../etc/evidence/m0-t433-s3-native-frontend-migration.md)
records verified/published production245d3ac12 and pushed closure1de70587b,
including the retained scope and default-desktop limitations.

| Field | Required record |
| --- | --- |
| Identifier Mode | M0 T433 S3 closed; Ordinary Mode. Production P1 245d3ac120cc060b04189bfa5118e08b34fd2a76 committed/pushed; this documentation-only P2 records closure. |
| Candidate Proposal | [Native x64 launcher/frontend/monitor](m0-td-retired-proposal-project-components-native-x64-001.md). |
| Admission And Approval | After verified/published/pushed S2 NTVWM delivery, owner says “准入下一个” then “批准 开始执行”; admit only S3 NTCON in the owner-fixed S2 NTVWM / S3 NTCON / S4 NTMON / S5 RUN16 sequence. |
| Objective | Migrate the unique ntcon.exe visible frontend to AMD64 with architecture-local common/Console/Window/RPC dependencies; preserve worker-neutral rendering/input, zero-or-one authorized I/O pipe, broker-owned association/lifecycle, actual caller Console attachment and final restoration ACK. Verify, coherently publish, review/commit/push and report. |
| Non-goals | No x64 run16/NTMON in S3, no x64 NTSRV/NTVDM/WOW32/VDMREDIR, no second frontend/worker, private helper, guest/original mirror rewrite, protocol redesign, renderer duplication, frontend task registry or autonomous worker lifecycle. |
| Reference Baseline | S2 production14796f8ba56a51075f098a532d251531a9937db2 and closure8c755716404a0cdfde5e39f0a7385c0a30f52447. Sealed build/M0-T433/S2/r010-runtime/r018-publication matches O:/winnt/system32: ten images APP0.0.433/RPC41/I/O25, NTVWM/Hook64 AMD64; other eight I386. |
| Files And ABI Surface | Own ntcon-exe and its private lib/Window/Console callbacks, selected common/frontend/RPC ABI adaptations, mixed-width build/staging/verification tools and tests. Reuse S2 native dependency construction where contracts match. Original mirror/guest bodies remain unchanged; app433/RPC41/I/O25 stay unless a genuine wire change is separately justified. |
| Applicable Rules | AGENTS authorities, source-first provenance, unchanged guest media, mirror-minimality, owner-local resource policy, fixed-width wire contracts and one active S. Preserve other-session changes. |
| Verification | build/M0-T433/S3/r001 onward. Audit/rebuild AMD64 frontend and MIDL/static dependencies; focused resource/handle parsing, callbacks/userdata, text/DIB/input/title, clipping/cursor/Console switch, final-I/O/teardown/restoration, peer/broker failure and handle tests. Actual x86 service/NTVDM and AMD64 NTVWM handoff, both native target widths, relaunch/isolation, retained Console17/Window17/WOW frontiers and coherent ten-image publication/deployed smoke. Governance/link/diff review. |
| Expected Markers | Exactly one AMD64 NTCON/NTVWM/Hook64; seven other product images I386. One renderer and zero/one active pipe, fixed copied frame/input ABI, event-driven broker control, current Console geometry/cursor and restoration barrier preserved; no original mirror diff; tested/deployed hashes match. |
| Asset Needs | Existing MSVC14.43/SDK22621 x86/x64 tools, S2 sealed package/maps/source manifests, private imported frontend library provenance, native worker/Hook caches and unchanged guest media. No new external import or runtime component. |
| Reporting Requirements | Separate source/compile/unit/real-process proof and published state. Preserve S2 capabilities and known limits. Report source provenance and original mirror diff; no physical desktop claim where observation remains waived. |
| Stop Conditions | Unknown provenance, mirror rewrite, new renderer/helper/protocol/control edge or frontend lifecycle authority, narrowed resource/callback pointers, lost restore/final-I/O barriers, unsafe host changes or unexplained baseline regression. |
| Exit Criteria | Affected native/x86 dependency builds and positive/negative/lifecycle/frontend/real handoff gates pass without weaker assertions; coherent ten-image package published and verified; reviewed source/evidence committed/pushed and worktree clean. Do not auto-admit S4. |
| Original Owner Request | Owner fixes “S2: NTVWM; S3: NTCON; S4: NTMON; S5: RUN16” and, after S2 delivery, says “准入下一个”. |
| Similar-Issue Sweep | Full-width bootstrap handles, HWND/HDC/LRESULT/WPARAM/LPARAM/userdata/callbacks, native versus copied record sizes/alignment, typed RPC attachments across x86 service, channel cancellation and transport ownership, text/DIB frame limits, keyboard/mouse/title routes, Console identity/teardown, original buffer/modes/cursor and outer CMD return ordering. |

## Plan and retained boundaries

[Native component migration plan](../etc/operations/t433-native-components-x64-plan.md)
owns S1 audit/design, then the owner's order: S2 NTVWM, S3 NTCON, S4 NTMON,
S5 RUN16, followed by planned S6 NTSRV native migration, then owner-requested
S7 mixed16/32/64-bit batch verification; integrated delivery shifts to S8.
S2-S7 are delivered; no S is active. S8 awaits admission.
The side-conversation edit only schedules the batch test after service
migration; it does not admit another implementation. The plan records the owner's service
mirror-diff budget relative to delivered RUN16; no service work starts in S5.

NTSRV remains the sole lifecycle/task/I/O connection authority. NTCON stays
worker-neutral, holding zero or one authorized direct I/O pipe. NTVDM keeps
the original x86 CCPU40/DOS/WOW execution boundary; NTVWM remains one worker
executing both native target widths, with its x64 migration added by owner.
Hook32/64 are retained. The intended final package still has ten images:
At S5, four migrated EXEs plus Hook64 are AMD64 and five images remain x86;
planned S6 adds NTSRV to AMD64, leaving NTVDM/WOW32/VDMREDIR/Hook32 x86.
Current published NTCON and NTVWM are AMD64. Names/system32-relative paths stay.

Each shared dependency is compiled for its actual consumer ABI; no mixed
object/library architecture or CRT in one image. Copied wire records retain
fixed-width types and authenticated recipient-local resource attachments.
No global WOW64-redirection disable, executable-directory search priority,
launcher syntax change, bitness-only worker selection or private transition.

## Current Technical Baseline

T432 is closed by owner direction without hands-on acceptance. Its ten-image
package remains independently recoverable. S3's verified r002-runtime remains
the recoverable preceding baseline. S4 r002-runtime is retained as recovery.
S6 final r011 is at O:/winnt/system32, identity0.0.433/RPC41/I/O25;
run16, NTSRV, NTCON, NTVWM, NTMON and Hook64 are AMD64; four stay I386.
Guest/configuration are unchanged; S6 r020 retains complete S5 recovery.

[Final S6 evidence](../etc/evidence/m0-t432-s6-single-worker-reconstruction.md)
retains Hook147/147, metadata402, RPC220, native lifetime1084, service29,
Console17/Window17, independent WOW frontiers, same-worker cross-width reentry,
both-way DOS/native handoff, scoped version negatives and deployed DOS/32/64
smoke. Full-run failed observations remain recorded; corrected Control gates
and unchanged-image product gates are separate results. WINMINE visible UI is
not gameplay; SOL/WRITE retain known error frontiers. Default private-desktop
geometry and arbitrary large-environment behavior are not claimed repaired.

Formal x86 reusable cache: build/M0-T427/S2/r001. Native worker cache:
build/M0-T433/S2/r001; Hook64 cache: build/M0-T433/S2/r002-hook64. Keep these as evidenced inputs, not architecture-
mixed output roots. Superseded dual-worker candidate remains archive-only at
evidence/t432-dual-worker-superseded-20261005; it is not a migration baseline.

## Recent M0 Closures

| Task | Outcome and evidence |
| --- | --- |
| T432 | Single x86 NTVWM, dual Hook32/64, native cross-width execution and NTSRV I/O release authority delivered; owner closes without manual testing. [Closure](../history/m0-t432-single-worker-dual-hook-closure.md). |
| T431 | Owner-accepted Hook32 baseline, preserved independently. [Closure](../history/m0-t431-native-hook32-closure.md). |
| T430 | Accepted non-WOW contract repairs/proofs. [Closure](../history/m0-t430-non-wow-contract-closure.md). |
| T429 | Accepted performance/shared worker I/O. [Closure](../history/m0-t429-performance-worker-io-closure.md). |

## S1 Closure Record

Owner accepts the presented NTVWM design and authorizes implementation.
[Initial four-consumer ledger](../etc/evidence/m0-t433-s1-native-width-audit.md)
and [migration plan](../etc/operations/t433-native-components-x64-plan.md)
supply the bounded design handoff: actual image-matched dependencies, native
resource/wire separation, one worker and original-error source reuse.
No four-component native compile/runtime closure is claimed. Remaining
run16 local capture/RTL environment and frontend/monitor native probes are
explicit obligations of their later component stages, not silently passed.
S1's design checkpoint9c0301ad7 and sequencing d9f8ba065 are pushed. The
earlier remote500 failure is resolved without a force push.

## S2 Closure Record

S2 implementation is closed at production P1
14796f8ba56a51075f098a532d251531a9937db2, pushed to main with clean worktree.
Closure P2 8c7557164 records the observed delivery; the owner's subsequent
instruction now admits S3. No S4 admission.

[S2 evidence](../etc/evidence/m0-t433-s2-native-worker-migration.md) records
the isolated AMD64 build, RPC220/lifetime1084 unit passes and actual native32
and64 projection. A proven requester/worker file-view gap is corrected by
final DOS/UNC file identity, preserving command text/search; metadata424 and
client receipt/I/O negatives pass. r009's strict CMD version marker fails
with extended-path resource lookup; final short DOS/UNC spelling and the
owned Z: fixture pass the unchanged assertion. r013 Full completes all14 groups;
r015/16/17 prove both-width legacy/Win16 routes, actual same-AMD64-carrier
reentry and GUI management. Current Hook147/147 and final four build-input
negatives pass. r018 publishes r010 and r019 deployed DOS/32/64 CMD VER/output/
receipt smoke passes with matching hashes. Official build/import has no x86
worker fallback and regenerates the same tested bytes. Review/commit/push
are complete; S2 is delivered. T433 remains open.

## Recent Governance

S3 implementation, build and affected verification are complete. Native
frontend fixtures11 and staging negatives2 pass; x86/x64 parser48 checks each,
x86/x64 full channel/failure fixtures pass. Full r006 passes all14 groups,
Console17/Window17 and retained WOW frontiers in399055ms. Published r008/r009
passes DOS MEM and32/64 CMD output/direct results with matching hashes and Z
released. [S3 evidence](../etc/evidence/m0-t433-s3-native-frontend-migration.md)
retains failed observer-width/default53x15 geometry experiments and unchanged
scope limits. Original mirror bodies are unchanged. P1
245d3ac120cc060b04189bfa5118e08b34fd2a76 is committed/pushed; S3 is closed on
the bounded automated evidence, not owner manual acceptance. Documentation-only
P2 records delivery. T433 remains open; owner now admits S4 NTMON only.

S4 admission audit: current NTMON is I386 and its458-line project-owned main
consumes common management/RPC plus broker transport and generated client
stub. S1's image-matched ledger selects no original BaseClient/RTL body.
It already uses native HANDLE/RPC_BINDING_HANDLE and fixed copied management
keys/rows; it does not enumerate Console members or processes. Its750ms
display refresh remains existing behavior, not a migration target. No S4
production edit, build, test or deployment had occurred at admission.

S4 now has a native Monitor build/import with unchanged production main and
zero original mirror diff. [S4 evidence](../etc/evidence/m0-t433-s4-native-monitor-migration.md)
records copied ABI/high-key/layout assertions, x64-client/x86-service RPC,
actual standalone disconnected survival/restart/ESC, real Console/Window UI,
mixed DOS/native/WOW/GUI projection and isolated close, plus input negatives4.
Full r003 passes all14 groups in539462ms, including Console17/Window17 and
independent WOW frontiers. r006/r007 publication and actual NTMON/DOS/32/64
smoke pass with ten-image/notice hashes and Z released. Reviewed production
P1 03456b24ce2616080fbb3bc84090939c42b71f22 is committed/pushed; documentation-only
P2 records bounded S4 closure, not owner hands-on acceptance. T433 stays open
and owner now admits S5 only.

S5 admission/source audit: current cache and sealed S4 run16 hashes match.
Its actual map selects original classifier/client/capture plus RTL error and
environment bodies, unlike the earlier native monitor/frontend. Confirmed
project narrowing remains in frontend_scope.c strtoul/%lx; native_launch's
formatter is already corrected. Existing native metadata fallback and both
Hook context paths are reusable. Original capture pointer metadata/alignment
and private RTL environment layouts remain the main unproved native boundary;
no S5 production edit, build, test or deployment has occurred this turn.
