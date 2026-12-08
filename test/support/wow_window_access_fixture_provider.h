#include "wow32-dll/include/wow_original_window_access.h"
#ifndef WOW_WINDOW_ACCESS_FIXTURE_PROVIDER_H
#define WOW_WINDOW_ACCESS_FIXTURE_PROVIDER_H
#include "compat/include/wow_window_access_provider.h"
#include "compat/include/wow_user_client_view_layout.h"
/* Original headers inherit /Gz, while mixed host fixtures use /Gd. Link
 * explicitly typed aliases to the product symbols without changing header
 * inclusion order or other original declarations. */
DWORD WINAPI xxxSetWindowLong(struct tagWND *, int, DWORD, BOOL);
DWORD WINAPI fixture_GetWindowLong(struct tagWND *, int, BOOL);
LONG WINAPI fixture_SetWindowLong(HWND, int, LONG, BOOL);
#pragma comment(linker, "/alternatename:_fixture_GetWindowLong@12=__GetWindowLong@12")
#pragma comment(linker, "/alternatename:_fixture_SetWindowLong@16=__SetWindowLong@16")
HMENU WINAPI wow_user_load_menuW(HINSTANCE, LPCWSTR);
#include "wow32-dll/include/wow_window_name_view.h"
static const wow_window_access_provider wow_fixture_window_access_provider = {
    xxxSetWindowLong, fixture_GetWindowLong, fixture_SetWindowLong, wow_user_load_menuW,
    wow_original_window_handle, FNID_DEFWINDOWPROC,
    wow_original_restore_window_words, wow_original_window_layout, wow_original_capture_window_words, wow_original_initialize_window_state, wow_original_window_state_extent, wow_original_promote_window_state, wow_original_initialize_resource_window, wow_original_refresh_window_state, wow_original_publish_window_links, wow_original_window_name, wow_window_name_equal, wow_original_window_fnid, wow_original_mark_window_destroyed, wow_original_creation_class_name
};
#endif
