#ifndef WOW_LIFECYCLE_ACCESS_H
#define WOW_LIFECYCLE_ACCESS_H
#include <windows.h>

/* White-box access for combined lifecycle fixtures only. */
struct wow_task_order_thread;
struct wow_window_dispatch_target;
struct wow_class_client_context;
struct wow_window_words_binding;
struct _WW;
HWND WINAPI fixture_window_create_versioned(struct wow_task_order_thread *, ATOM,
    const CREATESTRUCTA *, const struct _WW *, BOOL, DWORD);
BOOL WINAPI fixture_window_procedure_read(HWND, DWORD *);
BOOL WINAPI fixture_window_words_detach_if(HWND, struct wow_window_words_binding *);
HWND WINAPI fixture_window_create_boundW(struct wow_task_order_thread *, ATOM,
    const CREATESTRUCTW *, const struct _WW *, const struct wow_window_dispatch_target *);
HWND WINAPI fixture_window_create_boundA(struct wow_task_order_thread *, ATOM,
    const CREATESTRUCTA *, const struct _WW *, const struct wow_window_dispatch_target *);
int __cdecl fixture_page_is_observed(unsigned long window);
unsigned long __cdecl fixture_page_guest_teb(void);
ATOM WINAPI fixture_class_client_register(struct wow_class_client_context *, WNDCLASSA *, DWORD *);
BOOL WINAPI fixture_user_borrow_window_relation(struct wow_window_words_binding *, ULONG,
    struct wow_window_words_binding **);
BOOL WINAPI fixture_user_window_project_graph(const HWND *, ULONG);
#endif
