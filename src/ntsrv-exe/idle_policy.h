#pragma once
#include <windows.h>
#include "common/protocol/frontend_lifecycle_interface.h"

typedef struct {
    ULONGLONG deadline;
    DWORD pending;
    BOOL stopping;
} BASESRV_IDLE_POLICY;
enum { BASESRV_IDLE_WAIT, BASESRV_IDLE_REARM, BASESRV_IDLE_STOP };

static inline DWORD basesrv_idle_connect(BASESRV_IDLE_POLICY *p)
{
    if(p->stopping)return RPC_S_SERVER_UNAVAILABLE;
    if(p->pending==MAXDWORD)return ERROR_ARITHMETIC_OVERFLOW;
    ++p->pending;
    p->deadline=0;
    return 0;
}
static inline BOOL basesrv_idle_arm(BASESRV_IDLE_POLICY *p,ULONGLONG now,BOOL empty)
{
    if(!empty || p->pending || p->stopping || p->deadline)return FALSE;
    p->deadline=now+COMMON_PROTOCOL_LIFECYCLE_GRACE_MS;
    return TRUE;
}
static inline int basesrv_idle_expire(BASESRV_IDLE_POLICY *p,ULONGLONG now,BOOL empty)
{
    if(!empty || p->pending || !p->deadline){
        p->deadline=0;
        return BASESRV_IDLE_WAIT;
    }
    if(now<p->deadline)return BASESRV_IDLE_REARM;
    p->stopping=TRUE;
    return BASESRV_IDLE_STOP;
}
