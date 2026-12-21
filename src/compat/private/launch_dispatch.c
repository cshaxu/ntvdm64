#include <nt.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "compat/include/base_client.h"
#include "compat/include/base_transport.h"
#include <stdio.h>
#include <wchar.h>

static struct {
    const ntvdm_base_transport *ops;
    HANDLE wait;

    DWORD (*activate)(struct compat_console_activation *,BOOL);
    struct compat_console_activation *context;
} client;
static __declspec(thread) ULONGLONG direct;

void ntvdm_base_bind_transport(const ntvdm_base_transport *ops)
{
    if(!ops) {
        if(client.wait)CloseHandle(client.wait);
        direct=0;ZeroMemory(&client,sizeof(client));
    }
    client.ops=ops;
}
ULONGLONG ntvdm_base_observation_direct(void){return direct;}
void ntvdm_base_set_activation(DWORD (*fn)(struct compat_console_activation *,BOOL),struct compat_console_activation *context)
{client.activate=fn;client.context=context;}

#define API(n) CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,Basep##n)
static LONG next_command(const ntvdm_base_transport *t,BASE_GET_NEXT_VDM_COMMAND_MSG *g)
{
    USHORT requested=g->VDMState;
    HANDLE event=NULL;
    ULONGLONG id=0;
    LONG rc=t->get(g,&event,&id);
    if(event) {
        HANDLE held=InterlockedCompareExchangePointer(&client.wait,event,NULL);
        if(held && held!=event)CloseHandle(event);
        g->WaitObjectForVDM=held?held:event;
    }
    if(g->WaitObjectForVDM)return rc;
    USHORT flags=requested|g->VDMState;
    if(!(flags&(ASKING_FOR_PIF|ASKING_FOR_ENVIRONMENT|ASKING_FOR_WOW_BINARY)) &&
        ((rc==STATUS_SUCCESS && g->CmdLen) ||
         ((rc==STATUS_SUCCESS || rc==STATUS_NO_MEMORY) && (flags&RETURN_ON_NO_COMMAND))))
        direct=id;
    if(NT_SUCCESS(rc) && g->CmdLen && !(requested&ASKING_FOR_ENVIRONMENT) && client.activate) {
        DWORD error=client.activate(client.context,TRUE);
        if(error){SetLastError(error);return STATUS_UNSUCCESSFUL;}
    }
    return rc;
}
LONG NTAPI NtvdmBaseClientCallServer(PCSR_API_MSG raw,void *capture,ULONG api,ULONG bytes)
{
    const ntvdm_base_transport *t=client.ops;
    BASE_API_MSG *m=(BASE_API_MSG *)raw;
    ULONG release=0;
    LONG rc;
    (void)capture;
    if(!m)return STATUS_INVALID_PARAMETER;
    if(!t)return m->ReturnValue=STATUS_PORT_DISCONNECTED;
    rc=t->status(ERROR_SUCCESS);
    if(!NT_SUCCESS(rc))return m->ReturnValue=rc;
#define ROUTE(name) case API(name): \
    if(bytes!=sizeof(m->u.name))return m->ReturnValue=STATUS_INVALID_PARAMETER
    switch(api) {
    ROUTE(CheckVDM); rc=t->check(&m->u.CheckVDM);break;
    ROUTE(GetNextVDMCommand); rc=next_command(t,&m->u.GetNextVDMCommand);break;
    ROUTE(UpdateVDMEntry); rc=t->update(&m->u.UpdateVDMEntry);break;
    ROUTE(IsFirstVDM); rc=t->first(&m->u.IsFirstVDM.FirstVDM);break;
    ROUTE(GetVDMExitCode); rc=t->exit_code(m->u.GetVDMExitCode.hParent,&m->u.GetVDMExitCode.ExitCode);break;
    ROUTE(SetReenterCount); rc=t->reenter(m->u.SetReenterCount.fIncDec);break;
    ROUTE(RegisterWowExec); rc=t->register_wow(HandleToUlong(m->u.RegisterWowExec.hwndWowExec));break;
    ROUTE(ExitVDM); {
        BOOL notify=m->u.ExitVDM.ConsoleHandle==(HANDLE)(LONG_PTR)-2;
        ULONG task=m->u.ExitVDM.iWowTask;
        rc=t->exit_vdm(notify||task!=0,notify,task,&release);
        if(NT_SUCCESS(rc) && release) {
            if(release!=1 || !(m->u.ExitVDM.WaitObjectForVDM=InterlockedExchangePointer(&client.wait,NULL)))rc=STATUS_INVALID_PARAMETER;
        }
        break;
    }
    default:rc=STATUS_INVALID_PARAMETER;
    }
#undef ROUTE
    return m->ReturnValue=rc;
}
BOOL OpenNtBaseIsConsoleHandle(HANDLE h)
{
    DWORD mode,saved=GetLastError();
    BOOL match=h && h!=INVALID_HANDLE_VALUE &&
        (((ULONG_PTR)h<=0xffff && ((ULONG_PTR)h&3)==3)||GetConsoleMode(h,&mode));
    SetLastError(saved);
    return match;
}
DWORD OpenNtBaseAdoptStandardHandles(HANDLE *streams,ULONG pm,ULONG pn,HANDLE *pipes,ULONG fm,ULONG fn,HANDLE *files)
{
    HANDLE *source[3]={0};
    ULONG p=0,f=0;
    if((pm&fm) || (pm|fm)>7 || (pn&&!pipes) || (fn&&!files))return ERROR_INVALID_DATA;
    for(unsigned i=0;i<3;i++) {
        if(pm&(1u<<i)){if(p>=pn)return ERROR_INVALID_DATA;source[i]=pipes+p++;}
        if(fm&(1u<<i)){if(f>=fn)return ERROR_INVALID_DATA;source[i]=files+f++;}
        if((source[i] && (!*source[i] || *source[i]==INVALID_HANDLE_VALUE)))return ERROR_INVALID_DATA;
    }
    if(p!=pn || f!=fn)return ERROR_INVALID_DATA;
    for(unsigned i=0;i<3;i++)if(source[i] && !SetHandleInformation(*source[i],HANDLE_FLAG_INHERIT,HANDLE_FLAG_INHERIT))return GetLastError();
    for(unsigned i=0;i<3;i++){
        streams[i]=source[i]?*source[i]:NULL;
        if(source[i])*source[i]=NULL;
    }
    return 0;
}
BOOL BaseCheckForVDM(HANDLE parent,DWORD *code)
{
    BASE_API_MSG m={0};
    if(!parent || !code){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    m.u.GetVDMExitCode.hParent=parent;
    LONG rc=NtvdmBaseClientCallServer((PCSR_API_MSG)&m,NULL,API(GetVDMExitCode),sizeof(m.u.GetVDMExitCode));
    if(!NT_SUCCESS(rc)){if(rc!=STATUS_UNSUCCESSFUL || !GetLastError())SetLastError(RtlNtStatusToDosError(rc));return FALSE;}
    *code=m.u.GetVDMExitCode.ExitCode;return TRUE;
}
