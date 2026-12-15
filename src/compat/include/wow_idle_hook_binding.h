#ifndef WOW_IDLE_HOOK_BINDING_H
#define WOW_IDLE_HOOK_BINDING_H

#include <windows.h>

/* Same-image immutable provider, bound before original WOW DLL attach. */
typedef struct wow_task_state_callbacks {
    BOOL (WINAPI *idle_registered)(void);
    BOOL (WINAPI *separate_launch)(void);
    LRESULT (CALLBACK *idle)(int, WPARAM, LPARAM);
} wow_task_state_callbacks;
BOOL WINAPI wow_task_state_bind(const wow_task_state_callbacks *provider);

/* Any live task in the worker can register the shared idle hook. */
BOOL WINAPI wow_user_idle_hook_registered(void);
void WINAPI wow_user_idle_hook_dispatch(void);
LRESULT CALLBACK wow_user_foreground_idle_hook(int, WPARAM, LPARAM);
/* Borrowed native observer. Original TD owns intent, not observer lifetime. */
HHOOK WINAPI wow_user_idle_hook_for_current(void);

#endif
