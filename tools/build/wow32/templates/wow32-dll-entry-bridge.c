/* Generated build-only CRT-to-original DLLENTRY bridge. */
#include "wow_user_client_view_layout.h"
#include "wow32-dll/include/wow_original_entry_points.h"
#include "wow_common_dialog_callback.h"
#include "wow_hook_callback.h"
#include "wow_idle_hook_binding.h"
#include "wow_standard_class_provider.h"
#include "wow_task_lifecycle_provider.h"
static const wow_task_lifecycle_provider task_lifecycle_provider = {
    xxxSleepTask, xxxDirectedYield, zzzInitTask, xxxRegisterUserHungAppHandlers,
    xxxUserYield, DestroyTask };
#include "wow_window_access_provider.h"
C_ASSERT(sizeof(WW) % __alignof(CLS) == 0);
#include "wow32-dll/include/wow_window_name_view.h"
static const wow_window_access_provider window_access_provider = {
    xxxSetWindowLong, _GetWindowLong, _SetWindowLong, wow_user_load_menuW, wow_original_window_handle, FNID_DEFWINDOWPROC, wow_original_restore_window_words, wow_original_window_layout, wow_original_capture_window_words, wow_original_initialize_window_state, wow_original_window_state_extent, wow_original_promote_window_state, wow_original_initialize_resource_window, wow_original_refresh_window_state, wow_original_publish_window_links, wow_original_window_name, wow_window_name_equal, wow_original_window_fnid, wow_original_mark_window_destroyed, wow_original_creation_class_name };
#include "wow_registration_provider.h"
static const wow_registration_provider registration_provider = { FreeDDEData, GetClassWOWWords, wow_original_registration_exchange, wow_original_registered_callbacks, wow_original_set_registered_callbacks, wow_original_edit_callbacks_ready, wow_original_registration_lifecycle, wow_original_registration_window_callback };
#include "wow_task_cleanup_entry.h"
#include "wow_native_extension_provider.h"
#include "wow_thunk_provider.h"
static const wow_thunk_provider thunk_provider = {
    wow_original_dispatch_exception, wow_original_thunk_capture,
    wow_original_thunk_restore, wow_original_thunk_frame };
static const wow_native_extension_provider extension_provider = {
    wow_original_kernel_resource_return, wow_original_callback_guarded,
    wow_original_WK32ICallProc32, wow_original_WMM32CallProc32,
    wow_original_WOWYield16, wow_original_WOWDirectedYield16 };
static const wow_task_cleanup_provider cleanup_provider = {
    wow_original_task_cleanup_uninitialized, wow_original_task_retire_async, WowOriginalFreeTask };
#include "compat/include/wow_class_client_bindings.h"
static const wow_class_client_provider class_client_provider = {
    wow_original_register_class, wow_original_unregister_class, wow_original_get_class_info, xxxRegisterClassEx, GetClassPtr, _InnerGetClassPtr, wow_original_class_unregister_committed, sizeof(CLS), FNID_DIALOG, wow_original_class_initialize_identity, wow_original_class_capture_menu };
#include "compat/include/wow_button_lifetime.h"
#include "compat/include/wow_task_profile_bindings.h"
#include "compat/include/wow_native_text_descriptor.h"
#include "compat/include/wow_bitmap_bindings.h"
#include "compat/include/wow_cleanup_bindings.h"
#include "compat/include/wow_default_window_provider.h"
static const wow_standard_class_provider class_provider = {
    GetStdClassNumber, wow_original_class_name, wow_original_class_atom, wow_original_class_capture, { 0, 0, FNID_BUTTON, FNID_COMBOBOX, FNID_EDIT, FNID_LISTBOX, FNID_MDICLIENT, FNID_SCROLLBAR, FNID_STATIC, FNID_DESKTOP, FNID_DIALOG, FNID_ICONTITLE, FNID_MENU, FNID_SWITCH, FNID_COMBOLISTBOX } };
static const wow_task_state_callbacks task_callbacks = {
    wow_original_idle_registered, wow_original_separate_launch, WowOriginalForegroundIdleHook };
static const wow_hook_callbacks hook_callbacks = {
    wow_hook_capture_context, wow_hook_restore_context, wow_hook_query_type, WowOriginalStdHookProc };
static const wow_common_dialog_callbacks dialog_callbacks = {
    WowOriginalDialogProc, WowOriginalPrintSetupDialogProc, WowOriginalFindReplaceDialogProc };
#include "compat/include/wow_control_brush_bindings.h"
#include "compat/include/wow_menu_parser_bindings.h"
#include "compat/include/wow_ole_descriptor_provider.h"
#include "compat/include/wow_edit_lookaside_provider.h"
#include "compat/include/wow_edit_entry_bindings.h"
#include "compat/include/wow_edit_conversion_bindings.h"
static const wow_edit_conversion_provider edit_conversion_provider = { EditWndProcA, EditWndProcW, FNID_CALLWINDOWPROC, CPD_WND | CPD_ANSI_TO_UNICODE, CPD_WND | CPD_UNICODE_TO_ANSI };
static const wow_control_entry_provider control_entry_provider = { EditWndProcA, EditWndProcW, ComboBoxWndProcA, ComboBoxWndProcW, ListBoxWndProcA, ListBoxWndProcW, ComboListBoxWndProcA, ComboListBoxWndProcW, ButtonWndProcA, ButtonWndProcW, xxxLBoxCaretBlinker, FNID_BUTTON, FNID_EDIT, FNID_COMBOBOX, FNID_LISTBOX, FNID_COMBOLISTBOX, ICLS_EDIT, ICLS_COMBOLISTBOX, wow_original_list_caret_ready, wow_original_combo_info, wow_original_finalize_control };
#include "compat/include/wow_dialog_keyboard_provider.h"
static const wow_dialog_keyboard_provider dialog_keyboard_provider = { wow_original_IsDialogMessageA, wow_original_IsDialogMessageW };
#include "compat/include/wow_dialog_finalization_provider.h"
#include "compat/include/wow_dialog_api_bindings.h"
static const wow_dialog_finalization_provider dialog_finalization_provider = { DefDlgProcWorker, wow_original_EndDialog, wow_original_MapDialogRect, wow_original_DlgDirListA, wow_original_DlgDirListComboBoxA, wow_original_DlgDirSelectExA, wow_original_DlgDirSelectComboBoxExA, wow_original_dialog_owned, wow_original_dialog_finalize, wow_original_dialog_set_pointer };
#include "compat/include/wow_dialog_creation_binding.h"
static const wow_dialog_creation_provider dialog_creation_provider = { InternalCreateDialog, wow_original_DialogBoxIndirectParamAorW };
#include "compat/include/wow_default_message_bindings.h"
static const wow_default_message_provider default_message_provider = { InitMessageTables, wow_default_message_copy, wow_default_message_reset };
#include "compat/include/wow_control_state_provider.h"
static const wow_control_state_providers control_state_provider = { SetWindowState, ClearWindowState, WFWIN40COMPAT, wow_original_change_compat_state };
#include "compat/include/wow_control_fnid_provider.h"
#include "compat/include/wow_control_extent_bindings.h"
#include "compat/include/wow_control_draw_state.h"
#pragma comment(linker, "/alternatename:_wow_original_DrawStateW@40=_DrawStateW@40")
int __stdcall DllMain(void *instance, unsigned long reason, void *reserved)
{
    int result;
    if (reason == 1 && !wow_menu_parser_bind(CreateMenuFromResource)) return 0;
    if (reason == 1 && !wow_ole_descriptor_bind(ConvertObjDescriptor)) return 0;
    if (reason == 1 && !wow_edit_lookaside_bind(&gcsLookaside)) return 0;
    if (reason == 1 && !wow_control_entry_bind(&control_entry_provider)) return 0;
    if (reason == 1 && !wow_edit_conversion_bind(&edit_conversion_provider)) return 0;
    if (reason == 1 && !wow_dialog_keyboard_bind(&dialog_keyboard_provider)) return 0;
    if (reason == 1 && !wow_dialog_finalization_bind(&dialog_finalization_provider)) return 0;
    if (reason == 1 && !wow_dialog_creation_bind(&dialog_creation_provider)) return 0;
    if (reason == 1 && !wow_default_messages_bind(&default_message_provider)) return 0;
    if (reason == 1 && !wow_control_state_bind(&control_state_provider)) return 0;
    if (reason == 1 && !wow_control_fnid_bind(wow_edit_set_window_fnid)) return 0;
    if (reason == 1 && !wow_control_extent_bind(wow_control_registered_extent)) return 0;
    if (reason == 1 && !wow_control_draw_bind(wow_original_DrawStateW)) return 0;
    if (reason == 1 && !wow_control_brush_bind(xxxGetControlBrush)) return 0;
    if (reason == 1 && !wow_common_dialog_bind(&dialog_callbacks)) return 0;
    if (reason == 1 && !wow_hook_bind(&hook_callbacks)) return 0;
    if (reason == 1 && !wow_task_state_bind(&task_callbacks)) return 0;
    if (reason == 1 && !wow_standard_class_bind(&class_provider)) return 0;
    if (reason == 1 && !wow_registration_bind(&registration_provider)) return 0;
    if (reason == 1 && !wow_window_access_bind(&window_access_provider)) return 0;
    if (reason == 1 && !wow_task_lifecycle_bind(&task_lifecycle_provider)) return 0;
    if (reason == 1 && !wow_class_client_bind(&class_client_provider)) return 0;
    if (reason == 1 && !wow_button_resources_bind(wow_original_button_resources())) return 0;
    if (reason == 1 && !wow_button_bind(wow_original_button_data, FreeLookasideEntry)) return 0;
    if (reason == 1 && !wow_native_text_bind(wow_original_text_capture)) return 0;
    if (reason == 1 && !wow_profile_bind(wow_original_task_profile, wow_original_profile_int)) return 0;
    if (reason == 1 && !wow_bitmap_bind_provider(WOWLoadBitmapA)) return 0;
    if (reason == 1 && !wow_cleanup_bind(&wow_original_cleanup_provider)) return 0;
    if (reason == 1 && !wow_default_window_bind(wow_original_default_window_proc)) return 0;
    if (reason == 1 && !wow_task_cleanup_bind(&cleanup_provider)) return 0;
    if (reason == 1 && !wow_native_extension_bind(&extension_provider)) return 0;
    if (reason == 1 && !wow_thunk_bind(&thunk_provider)) return 0;
    result = W32DllInitialize(instance, reason, reserved);
    if (reason == 0 && reserved == 0) { wow_registry_binding_shutdown(); wow_bitmap_bindings_shutdown(); }
    return result;
}
