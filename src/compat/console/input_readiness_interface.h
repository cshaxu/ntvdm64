#pragma once
#include <windows.h>
typedef struct {CRITICAL_SECTION lock; HANDLE rearm,wake; DWORD error;} compat_console_input_readiness;
static inline DWORD compat_console_input_readiness_ack(compat_console_input_readiness *input)
{
    if(!input)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&input->lock);
    DWORD result=input->error;
    if(!result && !(ResetEvent(input->wake) && SetEvent(input->rearm)))result=GetLastError();
    LeaveCriticalSection(&input->lock);
    return result;
}
