# WOW window refresh and publication efficiency

Queued by owner direction after the SoftPC performance candidate. Only
[Current](../states/CURRENT.md) can admit work. Use the [SOL measurements and
replay archive](../etc/evidence/wow-window-refresh-prestudy.md) as the starting
point. The target is lower redundant work across WOW applications, including
small, proven simplifications with no perceptible latency improvement.

## Ownership and baseline

Apply the [WOW minimum-diff review](../etc/operations/wow32-queue-minimal-diff-admission-governance.md)
and [source policy](../etc/operations/policy/source-policy.md) at admission.
Identify the original USER queue, window, dialog and callback owners, build
conditions, host API boundaries and teardown obligations. Recheck the actual
source and package hashes before using the archived alternatives. Keep the
original mirrors, guest programs, protocol and exported ABI unchanged.

Use modern USER32 for public window state. Retain XP-compatible WND/WW
conversion in compat. Keep one execution owner and one existing binding and
retirement model. No extra queue, timer, background sampler, global window
registry, per-application exceptions or deferred repaint policy.

## Work in dependency order

Paths below are under `src/compat`. The identifiers preserve the eleven
pre-study findings. They do not allocate active work.

| Finding | Source and intended change | Required proof |
| --- | --- | --- |
| P1 | `wow_window_capture.c`, `wow_native_window_capture` and `wow_user_window_sample_links`. Share the successful GetWindowInfo sample and a relation reader. | Retain the standalone guard, error contract, identity checks and reacquisition on destruction. Start with B.patch. |
| P2 | Same capture provider and `wow_user_object_bindings.c`, `research_local_unchanged`. Separate class construction data from mutable fields. | Reuse a name only for a proven existing identity. Test HWND reuse, missing names and changed class metadata. C.patch includes P1 and is an alternative, not a second patch to stack. Prefer a simpler construction path if possible. |
| P3 | `mvdm_softpc_wow_page_domain.c`, `mvdm_softpc_wow_page_domain_copy_process_window_view`. Remove the repeated count pass before copying. | Preserve capacity, failure atomicity and overflow reporting. Count metadata visits separately from native calls. |
| P4 | Same copy path and `research_local_contains`. Check whether existing exact-handle lookup removes qsort and repeated binary searches. | Preserve ordering where the relation merge requires it. Reject low-word aliases and stale generations. |
| P5 | `research_local_unchanged` and `wow_window_words_binding.c`, `project_client_observations`. Consolidate temporary allocations of equal lifetime and prepare changed rows only when needed. | Measure allocations, bytes and peaks. Preserve nesting, rollback and name lifetime. |
| P6 | `wow_window_words_binding.c`, `wow_window_words_refresh` then `wow_user_window_refresh_message`. Reuse the receiver sample within one callback preparation. | No intervening callout or identity change. Preserve first WM_NCCREATE, menu visibility inside callbacks, reentry and teardown. |
| P7 | `wow_user_task_lifecycle.c`, `peek_message_published` and `wow_user_message_bridge.c`, `native_peek`. Separate restoring execution and USER ownership from republishing state. | Trace the unclassified returns. Reuse `wow_user_native_call_end_no_publication` only where no intervening guest read, synchronous dispatch, state change or publication debt requires work. Never skip PeekMessage based on a previous result. |
| P8 | `publish_call_windows`, `refresh_graph` and `research_local_unchanged`. Use known targets and returned handles to bound affected rows. | Include implicit parent, sibling, owner and layout changes. Resolve unchanged targets outside a partial set and keep full observation for unknown effects. |
| P9 | `wow_window_words_binding.c`, `wow_window_words_project_current` and `project_client_observations`. Split field, relation and private-state work. | Zero observed field changes alone cannot suppress WND to WW state/flags or WW to WND module updates. Verify destination-only mutations. |
| P10 | `wow_window_client_state_bindings.c`, `wow_window_client_capture_name_buffer`. Avoid reading unrelated titles at every publication. | Cover independent text changes, empty and long titles, replacement while borrowed and retirement. Keep allocation and release outside callback-free commits as required. |
| P11 | `wow_user_object_bindings.c`, `refresh_graph`. Avoid repeated scans through `objects->last_handle` where existing live bindings suffice. | Compare equal live populations after different handle high-water marks. Include partially created and retiring windows. |

## Verification and decision

1. Establish a fresh baseline. Split opening, first complete paint, stationary
   observation, close and parent recovery. Report first and subsequent opens
   separately. Match live window population, unrelated desktop population,
   CPU profile, workload and probe configuration. Alternate variants and report
   spread, thread CPU, elapsed time, native calls, commits, allocation and
   retirement costs. Account for transfers of work between stages.
2. Use the existing [WOW replay](../../test/integration/wow-performance/README.md)
   with private desktops, isolated packages and serial short-path staging.
   Verify SOL Options (13 controls), WINMINE Custom (8) and Best Scores (12),
   control text, focus, interaction, close and parent responsiveness. Preserve
   the full observation interval. The short exploratory series cannot replace it.
3. Integrate focused regressions with the existing capture and lifecycle
   fixtures. Include a synchronous send during an empty peek, nested callbacks,
   window destruction and reuse, failed commits, stale links and resource release.
   Preserve unrelated-window scaling gains and measure the cost of idle work.
4. Aim for at least 50% fewer local captures on repeated opening and 90% fewer
   during matched steady intervals. These are research targets. Never trade
   correctness or coverage for counts. Reconcile every finding with evidence
   of removal or a concrete remaining dependency. Keep simple verified
   eliminations even when total latency is flat. Investigate regressions before
   adoption and reject complexity without a demonstrated benefit.
5. Report mirror differences and physical source size changes per round.
   Run the applicable [layered Large delivery](../rules/EXECUTION.md) on the
   combined implementation. Keep diagnostic counters and experiments out of
   release images.
