# State minimality audit under owner constraint

## Scope and actual source

Reviewed current physical_mapping.c, publication.c, nt_graph.c, vga_mode.c and the permanent VGA fixture. This is a responsibility audit, not proof that every display call is nonreentrant. No production change or measured speedup in this round.

The owner prohibits new state machines, including error recovery. This invalidates the former conditional generation-state proposal: do not add it even merely to make an injected callback test pass. If a real lost invalidation is proven, first repair the existing ordering/ownership boundary and preserve the original mouse-update guard. nt_graphics_tick explicitly clears mode_change_required only after choose_display_mode to prevent mouse update during selection; moving that clear before selection is not an established equivalent simplification.

## Distinct invariants, not a generic state framework

| Existing data | Meaning | Why an apparent replacement is insufficient |
| --- | --- | --- |
| mode_change_required | VGA configuration invalid; ordinary update must wait | Publication pending says nothing about register/configuration validity. |
| mode_change_now | Existing bounded debounce countdown after invalidation | A Boolean cannot preserve the current delayed application timing. Changing cadence is a behavior change, not field deletion. |
| flush_count | Existing normal update cadence | Separate from configuration debounce and publisher transport cap. Consolidation requires end-to-end cadence evidence. |
| publication pending.payload | Owns a copied immutable frame | source_pending instead asks for a future capture; both may coexist, as the mixed-source contract demonstrates. |
| publication source_pending | Current source needs capture | Event signal is a wake hint, not the authoritative capture obligation; clearing it on copied-frame consumption loses work. |
| publication active | Admission of asynchronous capture/send | idle acknowledges no currently claimed operation; inactive does not imply an already claimed send is finished. |
| publication stop vs shutdown | Publisher lifetime versus borrowed enclosing shutdown event | Destroying one component must not signal the enclosing session shutdown. |
| remapped_count | Number of nonzero slots in one mapping | One derived invariant, maintained on the sole page-write entry; no failure or recovery states. Storage/setter cost remains explicit. |

The publication worker has repeated failure-finalization statements, but they do not introduce distinct lifecycle states. Do not add a generic state manager merely to unify those statements. Existing synchronous final drain and worker send share deliver; ownership excludes concurrent sending through active/idle, with stop/join before destroy. This review alone does not prove every external caller obeys that contract.

## Disposition

No new generation, retirement queue, retry framework or background cleanup is admitted. Preserve the existing distinct obligations unless a concrete replacement can remove fields and branches while retaining their contracts. The mode-set helper's selected screen_refresh_required only marks video dirty; host_set_paint_routine resolves through working_video_funcs to host paint selection and still needs complete downstream call/producer tracing before claiming no reentry. Existing injected reassertion test is not that proof.

Production changes0; absolute runtime operations, time/space complexity and allocations unchanged. This audit removes a planned mechanism, not existing verified behavior. It does not close S-05 or the overall task.

## Actual mode-application call-chain follow-up

Source trace: choose_vga_display_mode sets plane pointers, calls set_update_routine, then host_set_paint_routine through working_video_funcs, then screen_refresh_required. Plane selection reads chained/plane enable inputs and assigns the screen pointer. set_update_routine selects mode-specific update/mark/scroll functions and can call host_update_fonts (the selected nt_update_fonts is empty). set_gfx_update_routines first enables prior update routines, installs new pointers, saves the new set and reinhibits when display is disabled. Skipping this because geometry is unchanged can retain the wrong callbacks; it is not merely redundant geometry computation.

The selected host paint function nt_set_paint_routine invokes mode-specific nt_init_funcs, sets paint_screen and invokes check_win_size. check_win_size already compares text type/character height/width/height, or graphics type/width/height/bits-per-pixel/scale before resize. Text resize calls select_paint_routines, nt_change_mode and resizeWindow. Graphics resize closes the previous graphics buffer, frees its bitmap information, constructs a new DIB and creates a console screen buffer. nt_init_text itself closes a graphics buffer. Therefore the prior four recording downstream callbacks are not a proof of the full application contract, and another geometry cache would duplicate an existing decision while missing earlier side effects.

The selected screen_refresh_required writes video dirty total; no direct mode-invalidating call was found in the inspected B/F publication components. This negative textual result is not a full indirect-call or cross-thread proof. Remaining reentry boundaries include actual console buffer, mode-change, mouse and resize providers and all invalidation producers. No claim of lost production invalidation is established. D-02/A-05 disposition: do not extract a second mode descriptor/cache or skip application on geometry alone; retain original C ownership and existing resize comparison. A future deletion must prove equivalence against these actual side effects and satisfy the no-new-state-machine constraint.

This read-only trace adds no runtime work or storage and no measured timing benefit. It narrows the unimplemented optimization rather than increasing the implementation.

[Inspected source identities](display-call-chain-hashes.json).
