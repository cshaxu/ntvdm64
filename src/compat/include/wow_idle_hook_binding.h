#ifndef WOW_IDLE_HOOK_BINDING_H
#define WOW_IDLE_HOOK_BINDING_H

#include <windows.h>

/* Same-image immutable provider, bound before original WOW DLL attach. */
typedef struct wow_task_state_callbacks {
    BOOL (WINAPI *idle_registered)(DWORD);
    BOOL (WINAPI *separate_launch)(void);
    LRESULT (CALLBACK *idle)(int, WPARAM, LPARAM);
} wow_task_state_callbacks;
BOOL WINAPI wow_task_state_bind(const wow_task_state_callbacks *provider);

/* Borrow this task's original TD registration state; no second Hook registry.
 * The caller supplies the lifecycle carrier's stable native thread identity,
 * not a host hook handle or a guest task ID. */
BOOL WINAPI wow_user_idle_hook_registered(DWORD native_thread_id);
void WINAPI wow_user_idle_hook_dispatch(void);
LRESULT CALLBACK wow_user_foreground_idle_hook(int, WPARAM, LPARAM);
/* Borrowed native observer. Original TD owns intent, not observer lifetime. */
HHOOK WINAPI wow_user_idle_hook_for_current(void);

#endif
