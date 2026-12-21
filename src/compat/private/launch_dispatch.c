#include <nt.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "compat/include/base_client.h"
#include "compat/include/base_transport.h"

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

LONG ntvdm_base_client(const ntvdm_base_transport **t)
{
    *t=client.ops;
    return *t?(*t)->status(ERROR_SUCCESS):STATUS_PORT_DISCONNECTED;
}
LONG ntvdm_base_next(BASE_GET_NEXT_VDM_COMMAND_MSG *g)
{
    USHORT requested=g->VDMState;
    ULONGLONG id=0;
    const ntvdm_base_transport *t;
    LONG rc=ntvdm_base_client(&t);
    if(!NT_SUCCESS(rc))return rc;
    g->WaitObjectForVDM=NULL;
    rc=t->get(g,&id);
    HANDLE event=g->WaitObjectForVDM;
    if(event) {
        HANDLE held=InterlockedCompareExchangePointer(&client.wait,event,NULL);
        if(held && held!=event){CloseHandle(event);g->WaitObjectForVDM=held;}
        return rc;
    }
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
LONG ntvdm_base_exit(BASE_EXIT_VDM_MSG *p)
{
    ULONG release=0;
    BOOL notify=p->ConsoleHandle==(HANDLE)(LONG_PTR)-2;
    const ntvdm_base_transport *t;
    LONG rc=ntvdm_base_client(&t);
    if(!NT_SUCCESS(rc))return rc;
    rc=t->exit_vdm(notify||p->iWowTask!=0,notify,p->iWowTask,&release);
    if(NT_SUCCESS(rc) && release &&
        (release!=1 || !(p->WaitObjectForVDM=InterlockedExchangePointer(&client.wait,NULL))))
        return STATUS_INVALID_PARAMETER;
    return rc;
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
    if(!parent || !code){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    const ntvdm_base_transport *t;
    LONG rc=ntvdm_base_client(&t);
    ULONG result=0;
    if(NT_SUCCESS(rc))rc=t->exit_code(parent,&result);
    if(!NT_SUCCESS(rc)){if(rc!=STATUS_UNSUCCESSFUL || !GetLastError())SetLastError(RtlNtStatusToDosError(rc));return FALSE;}
    *code=result;return TRUE;
}
