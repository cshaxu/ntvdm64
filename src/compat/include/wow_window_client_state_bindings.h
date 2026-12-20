#ifndef WOW_WINDOW_CLIENT_STATE_BINDINGS_H
#define WOW_WINDOW_CLIENT_STATE_BINDINGS_H
#include <windows.h>
struct tagWND;

/* XP x86 entry alias shared by product and original-body fixtures. */
#ifndef _WIN64
#define xxxSetWindowLongPtr xxxSetWindowLong
#endif

/* ADAPTER-WOW-063. Caller owns the existing task/borrow scope. State belongs
 * to its enrolled HWND binding, not another registry or the guest projection.
 * Creation consumes captured provenance; validation never invents it. */
BOOL WINAPI wow_window_client_create_state(HWND, DWORD, DWORD, int);
BOOL WINAPI wow_window_client_ensure_state(HWND);
struct tagWND *WINAPI wow_window_client_validate_hwnd(HWND);
struct tagWND *WINAPI wow_window_client_validate_window(HWND);
/* Local recovered-state domain only; rejects a copied/sampled WND as well
 * as an HWND not owned by this process. An exact already-retained allocation
 * keeps its provenance after retirement; this is not HWND validity checking
 * and does not model server privileges. */
BOOL WINAPI wow_window_client_owns_state(struct tagWND *);
/* Original xxxSetWindowLong owns private control and dialog word policy. */
LONG WINAPI wow_window_client_set_window_long(HWND, int, LONG, BOOL);
/* Public extra-word access to already recovered state. TRUE includes original
 * zero/error results; FALSE preserves last-error and means native ownership.
 * The setter also routes GWL_STYLE through the original ListBox guard.
 * Other negative indices keep their existing logical/native owners. */
BOOL WINAPI wow_window_client_try_get_long(HWND, int, BOOL, LONG *);
BOOL WINAPI wow_window_client_try_set_long(HWND, int, LONG, BOOL, LONG *);
#endif
