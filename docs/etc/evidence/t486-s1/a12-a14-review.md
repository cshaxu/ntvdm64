# A12–A14 fixed-commit admission review

Reviewed only immutable Git objects b0e437121..112586ecc256540ba2f0b6e360b24345661c3023. No A15 uncommitted candidate was read, no source changed, no build/publication/runtime performed. This review is not merged-package acceptance.

## A12 native capabilities

Relevant commits: ce48b3307, f29609220, 12b042fd4. Final native_controls/native_dialog implementation borrows already-loaded gdi32/user32/win32u modules through GetModuleHandle; no alternate library search, load or module ownership transfer. Missing module returns FALSE from InitOnce callback so later calls retry. Once modules exist, the immutable export table is published once, including NULLs for missing exports; each requested enum selects exactly its typed pointer. Nineteen control and six dialog services remain independent. Missing requested operation reports ERROR_PROC_NOT_FOUND; invalid enum reports ERROR_INVALID_PARAMETER; successful readiness restores caller LastError. No per-HWND or task lifetime is cached. This is valid for process-loaded system libraries; it is not a plugin unloading/reloading contract.

Actual consumers: dialog creation uses CREATE_WINDOW with the existing17-slot native ABI; menu uses SET_SYSTEM_MENU; modal foreground queries use QUERY_WINDOW/GET_THREAD_STATE; reset and flags use ZAP_ACTIVE_FOCUS/SET_THREAD_STATE. Control value-returning leaves retain their native failure sentinel; VOID state/style/hide leaves use existing wow_user_native_call_failed rather than pretending the unavailable operation succeeded. edit_entry no longer disables unrelated operations/finalization when one optional service is absent. Existing x86 signatures and pointer conversion are unchanged. No new fallback implementation or direct outer-layer provider is introduced.

The final source supersedes the intermediate ce48 stored aggregate error model: do not describe final A12 as an all-or-none ready cache. The immutable evidence JSON preserves both historical stages, correctly with their limits.

Existing recorded validation:29-case fresh-process matrix (19 controls+6 dialog exports, present and module-missing cases for both families), per-operation independence/error tests, real creation/unwind and controls fixtures; A12 checkpoint Full33/33 on isolated package D7AE8A55-2560-41A3-AA57-88A0ACC661C0 with4044source identities and26build/staged images. That checkpoint predates A13/A14 and the main merge and is not their final Full receipt. Existing verifier entry: test/compat/verify-native-resolution.ps1 -Executable <built wow_native_resolution executable> -LogDirectory <fresh owned log>. tools/build/wow-controls/units.cmake owns its source wiring.

## A13 callback error ownership

Commit5115991af removes duplicate GetLastError/SetLastError pairs only around CallBack16, WOWYield16 and WOWDirectedYield16 callback-scope leave. Actual owner src/compat/wow_user_task_lifecycle.c::wow_task_callback_leave captures LastError before binding restoration, restores execution/owner and suspended-wait state, releases when needed and restores that error on success. No-binding returns TRUE without touching it. Invalid binding/owner transitions invoke the existing nonreturning failure owner. The removed local pairs therefore duplicated an existing contract; __finally and callback eligibility remain intact, including exception unwinding. EXTENSION_CALL's separate native-call-end protection was deliberately retained because that other owner has a different contract.

The two fixture doubles were corrected to stop inventing error clobber on successful callback leave. This is justified by the real implementation above, not by tests alone. Recorded seven extension/task/window-procedure/original-hook-cleanup contracts pass. Microbenchmarks use a contract-preserving scope double and do not prove real-game speedup.

## A14 projection interface and trace

Commit112586ecc. project_client_observations replaces numeric0/1/2 with LOCAL/GRAPH/RELATIONS without changing branch order or operations. Existing owner header now declares wow_window_words_project_current, and both production callers and fixture/instrumentation anchors use that symbol. Local refresh preserves page-domain topology; graph path commits full graph before client publication; relation path commits selected changed relations. Allocation, preparation, commit/rollback and serialized USER owner requirements are unchanged. No second graph/state owner appears.

Native frame wrapper is a symbol rename with unchanged WINAPI-compatible signature and direct AdjustWindowRectEx delegation. trace_named_class now checks the existing environment opt-in before converting a name; absent/oversized opt-in restores LastError and exits without reading the name. Enabled output conversion/write/close contract remains unchanged. Fixed buffers and existing process environment query remain; no generic logger or persistent cache was introduced.

Recorded validation: exact-function disabled/enabled trace equivalence,58 additional edge cases, build0, diagnostic graph-cost build and reversal assertions, seven real lifecycle fixtures0. The record explicitly keeps final actual guest painting pending. No observed source defect prevents integration of these three groups; successful isolated tests must not substitute for merged rendering acceptance.

## Merge acceptance: real SOL/WINMINE, not window existence

Use the final merged cached build and final dual-published package identities. Preserve unrelated valid evidence; do not call the old A12 isolated Full a merged pass.

- Native resolution: run the29-case registered verifier above; confirm module failure retry, missing-only requested service, successful LastError preservation and named VOID failure behavior.
- Lifecycle/extension: existing callback abort/native extension boundary plus actual task lifecycle/window procedure/native creation/graph snapshot/dialog lifecycle profiles. Main already repaired the old revalidate fixture wiring in P27; merge must preserve it.
- SOL: test/integration/verify-wow-sol-options.ps1 -PackageRoot <merged package> -BuildRoot <fresh log> -Observer <current observer> -VisibleDesktop -Rounds 3 -NoTrace. Verify actual Game→Options child controls, visible rendered content and repeated close/reopen on the same owned instance; a window handle alone is insufficient.
- WINMINE: test/integration/verify-wow-mine-gameplay.ps1 -PackageRoot <merged package> -Observer <current observer> -CompilerDriver <current driver> -BuildRoot <fresh log> -VisibleDesktop. Do not select StartupOnly. Verify board/numbers/flag/reset and actual dialog content, capture/inspect final screenshots, normal owned shutdown. Existing headless-frontiers explicitly does not test interaction and cannot replace this.
- Full integration includes existing wow-sol-options gate and normal WOW gates. Existing visibility/control assertions alone are not blanket visual correctness; retain actual screenshots from the merged package for owner review.

## A15 dependency conclusion

A15 is not a runtime/source dependency of final A12–A14: none of their final symbols require an A15 implementation. The immutable record lists separate build-graph correctness work and a redundant InitTask ensure experiment; neither is needed to make these source changes explainable or link their new symbols. Its recorded old broad-control unresolved revalidate fixtures are concrete merge/test wiring debt, already addressed on current main P27, not justification to import unknown A15 candidates. Preserve main's existing fixes and verify the actual merged build. If the final selected incremental target can consume stale worker outputs, use existing cached-full build ownership for acceptance and report that separate build issue; do not silently import A15 or claim it proven unnecessary for all future build entrypoints.
Integration correction: CommonDialogRounds applies only to the retiring-sibling
contract, not ordinary visible WINMINE. An attempted invocation with3 was
rejected before product launch. The actual Custom/Best Scores painting acceptance
uses the existing test/integration/wow-performance/run-case.ps1 for sol,custom,
scores with Rounds3, owned private desktops and captured frames. This corrects
the earlier command recommendation; it is not a product failure or a Full retry.
