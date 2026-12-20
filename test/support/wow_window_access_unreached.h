#ifndef WOW_WINDOW_ACCESS_UNREACHED_H
#define WOW_WINDOW_ACCESS_UNREACHED_H
#include "wow_window_access_provider.h"
/* Shared narrow fixture binding: real get/set entries; all unrelated calls fail. */
static HMENU WINAPI unexpected_menu(HINSTANCE module, LPCWSTR name)
{ (void)module; (void)name; ++failures; return NULL; }
static HWND WINAPI fixture_window_handle(struct tagWND *window)
{ return window->head.h; }
static VOID WINAPI unexpected_restore_words(struct _WW *words,
    const struct mvdm_softpc_wow_window_words_view *view)
{ (void)words; (void)view; ++failures; }
static const wow_window_layout *WINAPI unexpected_layout(void)
{ ++failures; return NULL;}

static VOID WINAPI unexpected_capture_words(const struct _WW * a0, struct mvdm_softpc_wow_window_words_view * a1)
{(void)a0; (void)a1; ++failures;}

static VOID WINAPI unexpected_initialize_state(struct tagWND * a0, const wow_window_state_initialization * a1)
{(void)a0; (void)a1; ++failures;}
static VOID WINAPI unexpected_bind_class(struct tagWND *w, struct tagCLS *c)
{ (void)w; (void)c; ++failures; }
static VOID WINAPI unexpected_refresh_state(struct tagWND *w, struct _WW *ww, const WINDOWINFO *i, DWORD id, DWORD module)
{ (void)w; (void)ww; (void)i; (void)id; (void)module; ++failures; }

static WORD WINAPI unexpected_state_fnid(struct tagWND * a0)
{(void)a0; ++failures; return 0;}

static WORD WINAPI unexpected_mark_destroyed(struct tagWND * a0)
{(void)a0; ++failures; return 0;}

static BOOL WINAPI unexpected_creation_class_name(const struct _LARGE_STRING * a0, struct _UNICODE_STRING * a1)
{(void)a0; (void)a1; ++failures; return 0;}

static const wow_window_access_provider access_provider = {
    xxxSetWindowLong, _GetWindowLong, _SetWindowLong, unexpected_menu,
    fixture_window_handle, FNID_DEFWINDOWPROC, unexpected_restore_words,
    unexpected_layout, unexpected_capture_words, unexpected_initialize_state, unexpected_bind_class, unexpected_refresh_state, unexpected_state_fnid, unexpected_mark_destroyed, unexpected_creation_class_name
};
#endif
