#pragma once
#include "compat/include/wow_message_progress.h"
#include "compat/include/wow_worker_state.h"
/* Local rollback record shared only by the C2 message thunks. */
typedef struct {
    PTD task;
    INT allocations;
    DWORD cursor;
    BOOL completed;
    WORD task16;
} wow_message_stack;
void WINAPI wow_message_stack_enter(wow_message_stack *);
void WINAPI wow_message_stack_leave(wow_message_stack *,BOOL);
DWORD WINAPI wow_message_heap32(LPWM32MSGPARAMEX,DWORD);
void WINAPI wow_message_release32(LPWM32MSGPARAMEX);
void WINAPI wow_message_free16(DWORD *,BOOL);
void WINAPI wow_message_unwind16(LPMSGPARAMEX);
void WINAPI wow_message_unwind32(LPWM32MSGPARAMEX);
static inline void wow_message_finish32(LPWM32MSGPARAMEX frame,wow_message_stack *guard)
{
    __try { wow_message_unwind32(frame); }
    __finally { wow_message_stack_leave(guard,AbnormalTermination()); }
}
