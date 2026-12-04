# A15 fixed-range source review

Range: `112586ecc..3fac4df1c`; main comparison `98cb3bdd8`. All inspected source came from fixed Git objects. No production edits, builds or tests were performed. The machine check in `bridge-comparison.json` compares all 18 static provider initializer bodies and the complete DllMain body.

## Conclusion

The A15 production changes are suitable for integration: removal is a redundant second lifecycle ensure, and the new headers centralize outer composition declarations without moving implementation/registration state into B. All 18 provider tables are token-identical and the entire DllMain body is text-identical. There is one concrete integration constraint: keep main's two dialog lifetime fixture implementations and their stronger identity/LastError assertions; do not replace them with the side versions.

## registered_init_task complete path

Original clglobal registration publishes `registered_init_task` in output->pfnInitTask. Its first statement after local identity preparation remains `if (!wow_user_ensure_registration_lifecycle()) return FALSE;`.

The ensure gets current runtime binding, rejects a missing binding/runtime, and either verifies the initialized lifecycle belongs to that runtime or captures callbacks and initializes it. Nothing between this first ensure and the removed second ensure changes lifecycle ownership: only the existing binding->thread test and host-only opt-in tracing execute. Trace preserves LastError, does not invoke USER/guest callbacks or switch runtime bindings. Therefore the removed call cannot legitimately create an additional lifecycle or supply missing task initialization.

Existing-thread retry branch is unchanged: retry pending initial copied-view publication then launch notification; never execute zzzInitTask a second time. New-task branch calls `wow_user_task_lifecycle_init`, which independently requires owner initialized AND registered, exact current runtime match, no existing thread, and successful runtime entry. It allocates task resources, establishes contexts/hooks/input plan, invokes original task_provider->initialize and commits initial_publication_pending/start_pending only on success. Failure unhooks observers, unlinks process/desktop records, clears its context, disposes messages/events/thread handles/debug state/name, frees task, leaves runtime and restores failure error. Removing ensure does not remove any of these checks or rollback steps.

Post-init publication failure retains the committed task for the unchanged retry branch. Notification failure likewise retries notification through the original caller rather than recreating a task. No change to callback ABI, task handle LOWORD treatment, separate/shared task routing, or shutdown was made.

## Outer declaration headers and ABI

Three new F-owner headers: wow_original_entry_points.h, wow_original_window_access.h, wow_original_thunk.h. They contain declarations/forward declarations and existing interface includes, not state, algorithm implementations or provider initialization. Consumers are the generated WOW32 composition bridge and fixture composition headers. Their placement does not add B->F source dependencies.

Moved declarations retain WINAPI/CALLBACK, parameter shapes and return types. `PUNICODE_STRING` becoming `struct _UNICODE_STRING *` is the existing Windows typedef's identical type, not ABI conversion. W32DllInitialize retains unsigned char __stdcall (original BOOLEAN), whereas DllMain keeps int __stdcall and preserves original delegation/return handling. WOW DrawState linker alias remains @40. Declarations already provided by included interfaces (wow_user_load_menuW, GetClassWOWWords, shutdown functions and wow_edit_set_window_fnid) are not replaced by new implementations.

Exact unchanged table list: task_lifecycle_provider, window_access_provider, registration_provider, thunk_provider, extension_provider, cleanup_provider, class_client_provider, class_provider, task_callbacks, hook_callbacks, dialog_callbacks, edit_conversion_provider, control_entry_provider, dialog_keyboard_provider, dialog_finalization_provider, dialog_creation_provider, default_message_provider, control_state_provider. Function ordering, constants and table field count are unchanged. All process-attach bind operations still occur before W32DllInitialize. Detach still calls original initialization/deinitialization first and conditionally releases registry/bitmap state only for explicit unload. No attach rollback or detach behavior is invented by the header move.

`wow-entry-abi.cmake` now extracts BOOLEAN declaration from its new authoritative header and declares the configure dependency; actual DllMain tail remains projected from the existing bridge. Other generation dependencies and actual final compile/link must be validated in root's build. Include guards are present on all new headers. Duplicate wow_user_client_view_layout include is removed while the equivalent existing relative include remains.

## Fixture overlap with main

Main 98cb3bdd8 already supplies wow_window_client_revalidate_window in both dialog creator and dialog keyboard lifetime fixtures. Main checks dead state AND head.h identity and explicitly asserts destroyed-state rejection/LastError preservation. The side branch independently adds the missing provider but lacks main's head.h check and three retirement assertion lines. A plain side-file overwrite would weaken existing main coverage. Preserve main versions for both files; do not duplicate the function. Other fixture composition header changes can use the new declarations while preserving their current real provider tables.

## Build wiring and verification required

Lifecycle CMake adds one worker-input check target with declared byproducts for existing lifecycle manifest groups. It does not provide alternate original implementations. CMAKE_OBJECT_PATH_MAX=230 addresses source-root-dependent object length; it is unrelated to runtime algorithm changes. Root/other reviewer should verify the target/byproduct dependency graph in the merged build, including clean direct lifecycle targets and repeated no-op builds.

Required integrated tests: existing entry ABI fixture; registration bridge/lifecycle tests for missing runtime, initial registration, initialized-owner mismatch, task-init rollback, failed initial publication then retry, notification retry and cleanup; both preserved dialog lifetime fixtures; existing thunk/window-access provider consumers. Final build must compile declarations against actual provider definitions and link generated DLL composition, not merely fixtures. Side handoff build/Full evidence belongs to its package identity and is not a merged-main pass.
