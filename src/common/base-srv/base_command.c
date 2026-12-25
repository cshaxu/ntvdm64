#include <nt.h>
#include <ntlpcapi.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include <stdlib.h>
#include <limits.h>
#include <string.h>
#include "base_command_interface.h"

/* Only the first four XP lengths are USHORT. */
#define COMMON_BASE_SRV_PAYLOAD(F) F(0,CmdLine,CmdLen,USHORT) F(1,AppName,AppLen,USHORT) F(2,PifFile,PifLen,USHORT) \
    F(3,CurDirectory,CurDirectoryLen,USHORT) F(4,Env,EnvLen,ULONG) F(5,Desktop,DesktopLen,ULONG) \
    F(6,Title,TitleLen,ULONG) F(7,Reserved,ReservedLen,ULONG)

static broker_vdm_startup common_base_srv_encode(const STARTUPINFOA *s)
{
    if(!s)return (broker_vdm_startup){0};
    return (broker_vdm_startup){1,s->dwX,s->dwY,s->dwXSize,s->dwYSize,
        s->dwXCountChars,s->dwYCountChars,s->dwFillAttribute,s->dwFlags,s->wShowWindow};
}
static void common_base_srv_decode(STARTUPINFOA *s,const broker_vdm_startup *w)
{
    *s=(STARTUPINFOA){.cb=sizeof(*s),.dwX=w->x,.dwY=w->y,.dwXSize=w->x_size,.dwYSize=w->y_size,
        .dwXCountChars=w->x_chars,.dwYCountChars=w->y_chars,.dwFillAttribute=w->fill,
        .dwFlags=w->flags,.wShowWindow=(WORD)w->show};
}

void common_base_srv_encode_check_command(const BASE_CHECKVDM_MSG *q,VDM_CHECK *in)
{
    *in=(VDM_CHECK){.binary_type=q->BinaryType,.code_page=q->CodePage,.creation_flags=q->dwCreationFlags,
        .console_mode=q->ConsoleHandle==COMMON_BASE_SRV_CONSOLE_WOW ? 2 : !!q->ConsoleHandle,
        .drive=q->CurDrive,.startup=common_base_srv_encode(q->StartupInfo)};
#define COMMON_BASE_SRV_INPUT(i,p,n,t) in->fields[i]=(VDM_BUFFER){q->n,(BYTE *)q->p};
    COMMON_BASE_SRV_PAYLOAD(COMMON_BASE_SRV_INPUT)
}
BOOL common_base_srv_decode_check_command(const VDM_CHECK *in,BASE_API_MSG *msg,STARTUPINFOA *s)
{
    HANDLE modes[]={COMMON_BASE_SRV_CONSOLE_NEW,COMMON_BASE_SRV_CONSOLE_EXISTING,COMMON_BASE_SRV_CONSOLE_WOW};
    const broker_vdm_startup absent={0};
    if(!in || !s)return FALSE;
    if(!in->startup.present && memcmp(&absent,&in->startup,sizeof(absent)))return FALSE;
    if(in->console_mode>=ARRAYSIZE(modes) || in->startup.present>1 || in->startup.show>USHRT_MAX ||
        !in->fields[0].size)return FALSE;
    uint64_t total=0;
    for(unsigned i=0;i<8;i++){
        VDM_BUFFER b=in->fields[i];
        total+=b.size;
        if(total>UINT32_MAX || (i<4 && b.size>USHRT_MAX))return FALSE;
        if(!b.size && b.data)return FALSE;
        if(b.size && (!b.data || b.data[b.size-1] ||
            (i==COMMON_PROTOCOL_BROKER_VDM_ENVIRONMENT && b.size>1 && b.data[b.size-2])))return FALSE;
    }
    BASE_CHECKVDM_MSG *q=&msg->u.CheckVDM;
    *q=(BASE_CHECKVDM_MSG){.ConsoleHandle=modes[in->console_mode],.BinaryType=in->binary_type,
        .CodePage=in->code_page,.dwCreationFlags=in->creation_flags,.CurDrive=in->drive};
#define COMMON_BASE_SRV_BORROW(i,p,n,t) q->p=(char *)in->fields[i].data; q->n=(t)in->fields[i].size;
    COMMON_BASE_SRV_PAYLOAD(COMMON_BASE_SRV_BORROW)
    ZeroMemory(s,sizeof(*s));
    if(in->startup.present){common_base_srv_decode(s,&in->startup);q->StartupInfo=s;}
    return TRUE;
}
void common_base_srv_check_result(const BASE_API_MSG *msg,VDM_CHECK_RESULT *r)
{
    *r=(VDM_CHECK_RESULT){.status=msg->ReturnValue};
    if(NT_SUCCESS(r->status)){
        r->task=msg->u.CheckVDM.iTask;
        r->state=msg->u.CheckVDM.VDMState;
    }
}
BOOL common_base_srv_apply_check_reply(const VDM_CHECK_RESULT *r,BASE_CHECKVDM_MSG *q)
{
    if(!NT_SUCCESS(r->status))return !r->task && !r->state;
    q->iTask=r->task;
    q->VDMState=r->state;
    return TRUE;
}

BOOL common_base_srv_encode_get_command(const BASE_API_MSG *msg,VDM_GET *in)
{
    const BASE_GET_NEXT_VDM_COMMAND_MSG *q=&msg->u.GetNextVDMCommand;
    if(!q->StartupInfo)return FALSE;
    *in=(VDM_GET){.state=q->VDMState,.exit_code=q->ExitCode,
        .task=(q->VDMState&ASKING_FOR_PIF)?q->iTask:0};
#define COMMON_BASE_SRV_CAPACITY(i,p,n,t) in->capacity[i]=q->n; if(q->p)in->present|=1u<<i;
    COMMON_BASE_SRV_PAYLOAD(COMMON_BASE_SRV_CAPACITY)
    return TRUE;
}
void common_base_srv_release_get_command(VDM_GET_RESULT *out)
{
    for(unsigned i=0;i<8;i++)free(out->fields[i].data);
    ZeroMemory(out,sizeof(*out));
}
DWORD common_base_srv_prepare_get_command(const VDM_GET *in,BASE_API_MSG *msg,STARTUPINFOA *s,VDM_GET_RESULT *out)
{
    ZeroMemory(out,sizeof(*out));
    if(!in || (in->task && !(in->state&ASKING_FOR_PIF)))return ERROR_INVALID_PARAMETER;
    uint64_t total=0;
    for(unsigned i=0;i<8;i++){
        if(i<4 && in->capacity[i]>USHRT_MAX)return ERROR_INVALID_PARAMETER;
        if(in->present&(1u<<i))total+=in->capacity[i];
    }
    if(total>UINT32_MAX)return ERROR_ARITHMETIC_OVERFLOW;
    for(unsigned i=0;i<8;i++)if(in->present&(1u<<i)){
        out->fields[i].size=in->capacity[i];
        out->fields[i].data=calloc(max(1u,in->capacity[i]),1);
        if(!out->fields[i].data){
            common_base_srv_release_get_command(out);
            return ERROR_NOT_ENOUGH_MEMORY;
        }
    }
    *s=(STARTUPINFOA){.cb=sizeof(*s)};
    BASE_GET_NEXT_VDM_COMMAND_MSG *q=&msg->u.GetNextVDMCommand;
    /* The authenticated console belongs to the dispatcher, never to the wire. */
    q->StartupInfo=s;
    q->iTask=in->task;
    q->VDMState=in->state;
    q->ExitCode=in->exit_code;
#define COMMON_BASE_SRV_RESERVE(i,p,n,t) q->p=(char *)out->fields[i].data; q->n=(t)in->capacity[i];
    COMMON_BASE_SRV_PAYLOAD(COMMON_BASE_SRV_RESERVE)
    return 0;
}
void common_base_srv_finish_get_command(const BASE_API_MSG *msg,VDM_GET_RESULT *out)
{
    const BASE_GET_NEXT_VDM_COMMAND_MSG *q=&msg->u.GetNextVDMCommand;
    out->status=msg->ReturnValue;
    out->task=q->iTask;
    out->code_page=q->CodePage;
    out->creation_flags=q->dwCreationFlags;
    out->exit_code=q->ExitCode;
    out->drive=q->CurrentDrive;
    out->state=q->VDMState;
    out->from_bat=q->fComingFromBat;
    out->startup=common_base_srv_encode(q->StartupInfo);
#define COMMON_BASE_SRV_REQUIRED(i,p,n,t) out->required[i]=q->n;
    COMMON_BASE_SRV_PAYLOAD(COMMON_BASE_SRV_REQUIRED)
}
BOOL common_base_srv_apply_get_command(const VDM_GET_RESULT *out,BASE_API_MSG *msg,uint64_t *direct)
{
    BASE_GET_NEXT_VDM_COMMAND_MSG *q=&msg->u.GetNextVDMCommand;
    *direct=0;
    if(out->startup.present!=1 || out->startup.show>USHRT_MAX || !q->StartupInfo)return FALSE;
#define COMMON_BASE_SRV_VALIDATE(i,p,n,t) if((i<4 && out->required[i]>USHRT_MAX) || out->fields[i].size!=(q->p ? q->n : 0u) || (!q->p && out->fields[i].data) || \
    (out->fields[i].size && (!q->p || !out->fields[i].data)))return FALSE;
    COMMON_BASE_SRV_PAYLOAD(COMMON_BASE_SRV_VALIDATE)
#define COMMON_BASE_SRV_APPLY(i,p,n,t) if(out->fields[i].size)memcpy(q->p,out->fields[i].data,out->fields[i].size); q->n=(t)out->required[i];
    COMMON_BASE_SRV_PAYLOAD(COMMON_BASE_SRV_APPLY)
    common_base_srv_decode(q->StartupInfo,&out->startup);
    msg->ReturnValue=out->status;
    q->iTask=out->task;
    q->CodePage=out->code_page;
    q->dwCreationFlags=out->creation_flags;
    q->ExitCode=out->exit_code;
    q->CurrentDrive=out->drive;
    q->VDMState=out->state;
    q->fComingFromBat=out->from_bat;
    *direct=out->direct;
    return TRUE;
}
