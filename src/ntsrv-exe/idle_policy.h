#pragma once
#include <windows.h>
#include "common/protocol/frontend_lifecycle_interface.h"

typedef struct {
    ULONGLONG deadline;
    DWORD pending;
    BOOL stopping;
} ntsrv_exe_basesrv_idle_policy;
enum { NTSRV_EXE_BASESRV_IDLE_WAIT, NTSRV_EXE_BASESRV_IDLE_REARM, NTSRV_EXE_BASESRV_IDLE_STOP };

static inline DWORD ntsrv_exe_basesrv_idle_connect(ntsrv_exe_basesrv_idle_policy *p)
{
    if(p->stopping)return RPC_S_SERVER_UNAVAILABLE;
    if(p->pending==MAXDWORD)return ERROR_ARITHMETIC_OVERFLOW;
    ++p->pending;
    p->deadline=0;
    return 0;
}
static inline BOOL ntsrv_exe_basesrv_idle_arm(ntsrv_exe_basesrv_idle_policy *p,ULONGLONG now,BOOL empty)
{
    if(!empty || p->pending || p->stopping || p->deadline)return FALSE;
    p->deadline=now+COMMON_PROTOCOL_LIFECYCLE_GRACE_MS;
    return TRUE;
}
static inline int ntsrv_exe_basesrv_idle_expire(ntsrv_exe_basesrv_idle_policy *p,ULONGLONG now,BOOL empty)
{
    if(!empty || p->pending || !p->deadline){
        p->deadline=0;
        return NTSRV_EXE_BASESRV_IDLE_WAIT;
    }
    if(now<p->deadline)return NTSRV_EXE_BASESRV_IDLE_REARM;
    p->stopping=TRUE;
    return NTSRV_EXE_BASESRV_IDLE_STOP;
}
