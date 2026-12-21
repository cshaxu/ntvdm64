#pragma once
#include <windows.h>
typedef struct {CRITICAL_SECTION lock; HANDLE rearm,wake; DWORD error;} compat_input_readiness;
static inline DWORD compat_input_readiness_ack(compat_input_readiness *r)
{
    if (!r) return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&r->lock);
    DWORD status=r->error;
    if (!status && (!ResetEvent(r->wake) || !SetEvent(r->rearm))) status=GetLastError();
    LeaveCriticalSection(&r->lock);
    return status;
}
