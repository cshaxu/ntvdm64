#ifndef WOW_ORIGINAL_WINDOW_ACCESS_H
#define WOW_ORIGINAL_WINDOW_ACCESS_H
/* Original implementation entries consumed by outer DLL/test composition.
 * No registration state or provider initialization belongs in this header. */
#include "compat/include/wow_window_access_provider.h"

HWND WINAPI wow_original_window_handle(struct tagWND *);
VOID WINAPI wow_original_restore_window_words(struct _WW *, const struct mvdm_softpc_wow_window_words_view *);
const wow_window_layout *WINAPI wow_original_window_layout(void);
VOID WINAPI wow_original_capture_window_words(const struct _WW *, struct mvdm_softpc_wow_window_words_view *);
VOID WINAPI wow_original_initialize_window_state(struct tagWND *, const wow_window_state_initialization *);
SIZE_T WINAPI wow_original_window_state_extent(const struct tagWND *);
WCHAR *WINAPI wow_original_promote_window_state(struct tagWND *, struct tagWND *, struct tagCLS *);
VOID WINAPI wow_original_initialize_resource_window(struct tagWND *, struct tagCLS *, const struct mvdm_softpc_wow_window_observation *, HWND);
WCHAR *WINAPI wow_original_refresh_window_state(struct tagWND *, struct _WW *, const WINDOWINFO *, DWORD, DWORD, WCHAR *, ULONG, ULONG);
VOID WINAPI wow_original_publish_window_links(struct tagWND *, struct tagCLS *, ATOM, struct tagWND *, struct tagWND *, struct tagWND *, struct tagWND *);
WCHAR *WINAPI wow_original_window_name(struct tagWND *);
WORD WINAPI wow_original_window_fnid(struct tagWND *);
WORD WINAPI wow_original_mark_window_destroyed(struct tagWND *);
BOOL WINAPI wow_original_creation_class_name(const struct _LARGE_STRING *, struct _UNICODE_STRING *);
#endif
