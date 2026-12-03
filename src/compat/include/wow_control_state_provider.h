#ifndef WOW_CONTROL_STATE_PROVIDER_H
#define WOW_CONTROL_STATE_PROVIDER_H
#include <windows.h>
struct tagWND;
typedef void (WINAPI *wow_control_state_provider)(struct tagWND *, UINT);
typedef struct wow_control_state_providers {
    wow_control_state_provider set, clear;
    UINT private_flag;
    void (WINAPI *change_private)(struct tagWND *, BOOL);
} wow_control_state_providers;
BOOL WINAPI wow_control_state_bind(const wow_control_state_providers *);
void WINAPI wow_control_set_window_state(struct tagWND *, UINT);
void WINAPI wow_control_clear_window_state(struct tagWND *, UINT);
/* Symbolic build binding only, not NT4 SFI numbers or modern syscall IDs. */
#define SFI_SETWINDOWSTATE wow_edit_set_window_state
#define SFI_CLEARWINDOWSTATE wow_edit_clear_window_state
/* Bind selected HWND operations after original syscall declarations. */
#define NtUserCallHwndParam(window, flags, service) service(window, flags)
#endif
