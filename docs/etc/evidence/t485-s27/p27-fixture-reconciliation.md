# P27 fixture reconciliation

Status: test-source reconciliation complete; final build/runtime results remain for root to record. No production code was changed for these fixture failures. Existing failed logs are retained.

## First failure: original getset mapper provider

controls-build-missing-provider.log:30096–30097 records getset.c.obj MapClientToServerPfn unresolved _gpsi. P26 restored the original mapper and correctly bound the product TU to the host PSERVERINFO owner. The independent dialog-getset test precomp did not carry this binding. This is not evidence that restoring the original mapper is invalid.

The test header now binds gpsi to fixture_server_info with the original PSERVERINFO type. wow_dialog_getset_fixture.c and wow_dialog_native_owner_probe.c each provide a real SERVERINFO object, not the guest DWORD address token. The first fixture also tests Unicode first table entry, ANSI final entry and an unmatched procedure. All original setter, CBFNID, CPD and lifetime assertions remain. No original mapper was removed and link garbage collection is not used to conceal the missing symbol. These fixtures do not claim to initialize a product server table.

## Second failure: stale Local and identity-only providers

controls-build-stale-fixtures.log:35–44 records missing wow_window_client_revalidate_window in dlgmgr and dlgbegin. The product continuation now uses identity-only validation; the two fixture providers only exported the older graph-validating interface. Both fixtures now provide the narrow interface over their existing retained identities: reject destroyed/FNID-retired views and head.h mismatch, retain native IsWindow checks where already used, and preserve the NoRip LastError contract. Their retirement callbacks explicitly assert NULL and saved-error preservation. They retain existing injected callback/destruction coverage. These are single-lifetime fixtures; HWND reuse/generation protection remains the real binding-provider test responsibility, not a fabricated generation mechanism added here.

Affected files: wow_dialog_keyboard_lifetime_fixture.c and wow_dialog_creator_lifetime_fixture.c only. There is no unconditional-success provider and no product change.

The same log:52–58 records six DispatchLocal* multiply defined symbols. The string fixture previously included the entire ntuser_rtl_compat.c to control native code-page discovery while also linking its actual object. After earlier original Local wrappers were restored, that inclusion duplicated unrelated functions. The final CPU-agent repair uses the existing control_slice facility to extract exactly the unchanged OpenNtUserThreadCodePage function, ending at OpenNtUserRtlAllocMem. projections.cmake emits thread-codepage-original.inc with the original source path and calculated #line. The fixture retains its controlled native discovery calls and links the production compatibility object for the remaining operations. No hand-copied algorithm, product partition or Local wrapper deletion is introduced.

## Source mapping and minimum execution

The generated thread-codepage include starts with the exact calculated original source line. Product mirror files and the previously recorded logical-map-check.json are unaffected by these test fixes. The getset and lifecycle providers are explicit test-owned doubles and are not mislabeled as original production implementations.

After the successful final cached product build, rebuild only failed/unfinished controls targets or the incremental wow-controls target. Run these affected executables from build/.ninja/msvc-x86-release/call-boundaries-native/bin:

- wow_dialog_getset_fixture.exe and wow_dialog_native_owner_probe.exe (both actual mapper link consumers).
- wow_dialog_keyboard_lifetime_fixture.exe and wow_dialog_creator_lifetime_fixture.exe (new identity-only continuation contract).
- wow_control_string_fixture.exe (precise codepage provider extraction).
- Remaining P27 FI consumers not already passed: wow_text_measure_failure_fixture.exe, wow_control_draw_state_fixture.exe, wow_button_drawing_fixture.exe, wow_dialog_navigation_fixture.exe, wow_edit_view_fixture.exe.

Retain passed SoundSentry x86/x64 results because these changes do not touch their source, provider or build closure. No Full is run by this report. Full's addon preparation dependency is separately documented in full-addon-dependencies.md.

## Runtime initialization failure after successful rebuild

Root observed wow_dialog_getset_fixture exit3 before mapper assertions. Its shared wow_window_access_unreached.h positional provider initializer omitted the newer name_equal member. This shifted state_fnid/mark_destroyed/creation_class_name into wrong slots and left the final required callback NULL. Production wow_window_access_bind correctly rejected the malformed fixture table; its required-field checks are unchanged.

The shared test header now supplies an exact-signature unexpected_name_equal between state_name and state_fnid. Unexpected invocation records failure and returns FALSE. This is an unreachable-operation assertion, not a fabricated successful name comparison. The shared header has two consumers: wow_dialog_getset_fixture and wow_window_client_message_fixture; rebuild/run both. wow_dialog_native_owner_probe has no access_provider/bind reference and does not require this change. Preserve the six already-passed P27 fixture results; do not rerun them for this isolated test initializer correction.

## Final runtime outcome

The corrected fixtures all pass on final source. P27 records14 targeted passes
(including the two preserved SoundSentry results) in [the targeted receipt](p27-targeted-result.json).
Initial compile failures and the pre-assertion bind failure remain preserved.
BaseSrv lifecycle required its documented owned media working directory; an
initial wrong-directory failure is retained separately from the successful retry.
No product or mirror code was changed to satisfy these fixture corrections.

## Final Win95 owned-copy input correction

The existing install95 selector now stages COMPAT95.SYS, IOSCMP95.386 and
PDBCMP95.386 alongside RMMCMP95.386 through the same owned-copy helper.
Six preparation cases pass: replacement, four missing-input failures and owner
mismatch. Explicit INSIGNIA/NTVDM64 provider inputs are preserved. This is
preparation identity coverage, not guest startup acceptance. Evidence:
build/t485-s27/p27/select95-release-inputs.md and build/select95-lgrkpd5v/result.json.
The owner requested a separate P26 old-driver/path comparison first; that
comparison does not validate the new consolidated addon.
