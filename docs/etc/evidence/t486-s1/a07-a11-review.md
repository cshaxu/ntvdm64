# A07–A11 fixed-object integration review

Scope: `b0e437121..112586ecc256540ba2f0b6e360b24345661c3023`; read via `git show`, `git diff`, and `git grep <object>`. This is a source review, not a new build or runtime acceptance. No checkout, production modification, A15 source, or later worktree state was used.

## Conclusion

No blocking source defect found in the reviewed A07–A11 changes. The fixed endpoint contains their required declarations, providers, exports and call sites; none requires A15. Integrate this endpoint as a unit, not selected C files alone. Final main-tree build and relevant lifecycle tests remain required. Earlier worktree Full results establish historical evidence only.

A07 does not implement a persistent atlas cache; A08 does not cache environment preferences; A09 and A10 do not eliminate all O(number of observed windows) work. Their bounded reductions are intentional. A11's local topological worklist is an algorithm inside one synchronous collection, not a cross-layer scheduling queue or a second persistent lifecycle state machine.

## A07: demand-driven drawing

Commits d92621678 and cf5fe706f. `wow_control_draw_state` calls the original DrawState provider with a stack-owned context. `create_context(flags)` still creates the gray DC required by original `mngrayc.c`'s entry guard; only DST_BITMAP requires the bits DC. MONO, DISABLED, DEFAULT and UNION require monochrome scratch: the original body derives MONO from the latter three flags. Original scratch growth/failure timing remains. The initial bitmap need not contain the old checker pattern: original mngrayc fills all scratch pixels with WHITENESS before use. The adapter's finally restores TLS, viewport on exceptional completion, selected objects and resources.

Button atlas consumers are `wow_button_resources_blit` and DrawState's `wow_control_atlas_blit`. Validated rectangle bounds prevent source addition overflow. `prepare_resources` asks the registered original button renderer only for glyphs intersecting the source rectangle. The renderer still uses the original styles and native DrawFrameControl. `complete` means a full render succeeded, not that any prior partial render covered all future rectangles. A failed render cannot cause BitBlt or publish partially constructed resources. No atlas survives its existing invocation owner. The full-ready entry remains for existing callers/tests.

Provider ABI changes from render(HDC) to render(HDC,const RECT*); header, original btnctl provider and fixtures must move together. This is one real mirror adapter change; do not repeat the record's earlier DrawState-only “no mirror changes” as a statement about all A07.

Tradeoff: per-call resources remain, partial repeat requests may redraw; no invalidation/version system was added. Verify draw-state failure, button resources/lifetime/DC fixtures, nested callbacks, partial-then-full atlas, failed rendering and GDI ownership. Existing baseline/variant evidence records these cases; rerun on the integrated package.

## A08: consumer-specific fresh inputs

Commits 657a04094 and 55df6b1f4. The button-body identity dispatch selects `wow_control_capture_drawing_context`; edit/list/combo consumers retain the complete capture. Common metrics, display depth, font measurement and system-class data remain. Buttons do not read edit overlap, wheel, caret or list/combo animation inputs through their original body and drawing callees. Nested control entries capture their own context; no outer snapshot is reused as current state.

`wow_dialog_capture_context` starts with the same drawing subset and explicitly adds UI effects, keyboard preference/cues, snap-to/work area, class atoms and its existing optional font handling. No removed list/combo preference is a dialog-body input. Destruction retains its existing route that does not require fresh metrics. Later A12 native-readiness removal appears in the cumulative entry-file diff but is not evidence for A08 correctness.

Tradeoff: a branch and specialized capture entry replace unnecessary queries; the actual required host values are still sampled each call. Run dialog-context and native-creation fixtures, original button/edit/list/combo paths, nested creation/destruction and font/display comparisons. Do not claim all-controls app speedup from capture microbenchmarks.

## A09: retain topology while refreshing scalars

Commit 308797429. The consumer is `wow_user_borrow_client_graph`/client publication. Every cached row still reads exact pinned backing fields. Raw relation keys, public link identities, class atom and host-state pointer changes invalidate the cached topology. Scalar changes update rectangle/style/exstyle/control-id/module rows through the shared helper, then every row must validate before publication. If a later row fails, scratch is discarded; earlier row refreshes have not yet been published.

Scope owner and generation pins remain the identity/lifetime authority. Nested scope transitions and new borrows preserve or clear scratch according to existing rules; this is not a native HWND-only cache. Current backing's module provenance is used, not arbitrary guest writes to a field interpreted as the native module.

Tradeoff: all rows are still read and private words/links still published. Tests must exercise direct guest scalar changes, class/relationship replacement, reused generations, nested scope and native-observed versus managed identities. Existing page-domain, window-borrow and graph-snapshot fixtures are the integration coverage.

## A10: temporary name samples versus retained names

Commit c11f55cab, with A14's explicit projection-mode names present at the endpoint. `wow_window_client_capture_name_buffer` uses caller scratch for short text, grows to owned memory on a full buffer, preserves outputs on error, and verifies window existence. Old capture API still requests owned memory. Real consumers are single refresh and multirow client projection.

`prepare_changed_name` runs under publication/name locks: equal scratch needs no retirement allocation; changed scratch is copied to owned storage before commit. Text observation occurs before publication lock. Existing property/state/terminal checks reject identity changes, retained name-reader tickets protect old aliases, and finally frees heap samples but never stack scratch. Bulk metadata is compacted to local rows, but absent local bindings remain in the final property validation. All prepared names and worker commit succeed before host state ownership transfer. Failed preparation keeps original text and releases only temporary state.

Limits: short refresh adds 512 stack bytes; changed short text needs a copy under the lock; multiple names use pooled scratch and long strings still allocate. It still observes captions because there is no complete adapter-owned native-caption change generation. Run native-creation, window-borrow and graph-snapshot with 0/1/254/255/256/600-char text, concurrent readers, native destruction, stale enrollment and allocation/retirement-ticket failures. Existing fixtures explicitly cover retained pointers and failure rollback; they are not permission to skip integrated verification.

## A11: synchronous collection, unchanged lifetime authority

Commits 2a0a09727, 60365bf3f, d1819517f and f9301664c.

Window collector: zeroes call-local marks in existing records. Zero candidates does nothing; one uses the original direct reference check. Multiple candidates mark incoming edges from the desktop and current published windows once. This matches original `page_domain_window_referenced`, which excludes old/unpublished generations. Pins and retained owners still prevent collection. Failed decommit keeps the record and indexes for retry.

Scope release: only `wow_user_borrow_leave` uses deferred release. It consumes exact generation references, drops host aliases/name readers, drains physical collection before the terminal original/native cleanup collector, and restores LastError. `collection_needed` is a stack flag, never a pending global queue. Ordinary callers retain immediate release. Header and worker private exports include the new deferred API. This coupling requires final DLL/import verification together with consumers.

Class collector: takes one referenced-class set from current retained WND backing. Its private retire helper accepts an already-proven list link, validates the class index, and only unlinks after successful physical free. Standalone retire_class still performs its independent fresh reachability check. No USER/guest callout occurs between proof and physical commit in this path.

Menu collector: `wow_menu_client_bindings::retire_views` selects native-dead or quiesced views and classifies optional observations versus required local owners. The page-domain batch validates full menu identities and rejects duplicate nodes, scans copied WND/menu incoming edges once, preserves required local edges, and withdraws parents before dependent children. External observation pointers are cleared only when their target is committed; pointers in already-retired source nodes are not dereferenced. Retirement records are allocated before identity withdrawal. Per-request `retired` outputs report a committed prefix even when a later required node fails. The caller frees only those corresponding host entries. Failed storage release stays on the existing retry list. An optional allocation failure leaves dependencies blocked rather than freeing their children incorrectly.

Tradeoff: temporary graph arrays/edges and a topological worklist replace repeated scans; cycles remain busy. Allocation failure can leave a successful prefix, which is explicitly consumed by the caller rather than falsely claiming transaction-wide rollback. No new native destruction policy or ownership transfer is introduced.

Run page-domain/reclaim fixtures including deferred final pins, inner/outer scope order, retained-owner generations, decommit failures, class associations, menu reversed handle order, local versus foreign edges, duplicate requests, cycles, optional OOM and partial required failure. Also run existing menu lifecycle/original cleanup fixtures and real repeated window/menu teardown. Final package Full is separately owned by root.

## Fixed-endpoint acceptance boundary

The endpoint's remediation JSON records A08 Full33 and A11-scope Full33 under different historical package IDs. It also records microbenchmark limitations and withdrawn atlas-cache proposals. These records are not final merged-package receipts. A15 and its potential pointer-table work are excluded; the added A11 APIs already exist in this endpoint's public/private headers, implementation and worker exports. A14 projection-mode rename is included because it belongs to the authorized endpoint, without importing a later implementation.

Main source and shared governance remain untouched by this review. Only this build-owned report was written.
