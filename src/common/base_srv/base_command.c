#include <base.h>
#include <ntlpcapi.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "base_command.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>

/* The wire uses fixed-width scalars only. XP's STARTUPINFOA pointers
 * and handles never cross the process boundary as application data. */
enum { coordinates=8*sizeof(DWORD) };
typedef char startup_layout[(sizeof(broker_vdm_startup)==40 &&
    offsetof(broker_vdm_startup,show)-offsetof(broker_vdm_startup,x)==coordinates &&
    offsetof(STARTUPINFOA,wShowWindow)-offsetof(STARTUPINFOA,dwX)==coordinates)?1:-1];

static void capture(broker_vdm_startup *to,const STARTUPINFOA *from)
{
    ZeroMemory(to,sizeof(*to));
    if (!from) return;
    to->present=1;
    memcpy(&to->x,&from->dwX,coordinates);
    to->show=from->wShowWindow;
}
static BOOL restore(STARTUPINFOA *to,const broker_vdm_startup *from)
{
    static const broker_vdm_startup empty={0};
    if (!to || from->present>1 || from->show>USHRT_MAX ||
        (!from->present && memcmp(from,&empty,sizeof(empty)))) return FALSE;
    ZeroMemory(to,sizeof(*to));
    if (from->present) {
        to->cb=sizeof(*to);
        memcpy(&to->dwX,&from->x,coordinates);
        to->wShowWindow=(WORD)from->show;
    }
    return TRUE;
}

/* Check borrows input bytes. Get reserves output before dispatch and
 * returns required lengths independently from the allocated capacities. */
#define PAYLOAD(X) \
    X(0,CmdLine,CmdLen,USHORT) X(1,AppName,AppLen,USHORT) \
    X(2,PifFile,PifLen,USHORT) X(3,CurDirectory,CurDirectoryLen,USHORT) \
    X(4,Env,EnvLen,ULONG) X(5,Desktop,DesktopLen,ULONG) \
    X(6,Title,TitleLen,ULONG) X(7,Reserved,ReservedLen,ULONG)

void OpenNtBaseEncodeCheckCommand(const BASE_CHECKVDM_MSG *msg,VDM_CHECK *wire)
{
    wire->binary_type=msg->BinaryType;
    wire->code_page=msg->CodePage;
    wire->creation_flags=msg->dwCreationFlags;
    wire->drive=msg->CurDrive;
    wire->console_mode=msg->ConsoleHandle==OPENNT_BASE_CONSOLE_WOW ? 2 : !!msg->ConsoleHandle;
    ZeroMemory(wire->streams,sizeof(wire->streams));
    capture(&wire->startup,msg->StartupInfo);
#define INPUT(i,p,n,t) wire->fields[i].data=(BYTE *)msg->p; wire->fields[i].size=msg->n;
    PAYLOAD(INPUT)
#undef INPUT
}

BOOL OpenNtBaseDecodeCheckCommand(const VDM_CHECK *wire,PBASE_API_MSG packet,STARTUPINFOA *startup)
{
    if (!wire || wire->console_mode>2 || !wire->fields[BROKER_VDM_COMMAND].data) return FALSE;
    for (unsigned i=0;i<BROKER_VDM_PAYLOAD_FIELDS;i++) {
        const VDM_BUFFER *field=&wire->fields[i];
        ULONG n=field->size;
        if (!n && !field->data) continue;
        if (!n || !field->data || (i<4 && n>USHRT_MAX) || field->data[n-1]) return FALSE;
        if (i==BROKER_VDM_ENVIRONMENT && n>1 && field->data[n-2]) return FALSE;
    }
    if (!restore(startup,&wire->startup)) return FALSE;
    PBASE_CHECKVDM_MSG msg=&packet->u.CheckVDM;
    msg->iTask=msg->VDMState=0;
    msg->BinaryType=wire->binary_type;
    msg->CodePage=wire->code_page;
    msg->dwCreationFlags=wire->creation_flags;
    msg->CurDrive=wire->drive;
    msg->StartupInfo=wire->startup.present ? startup : NULL;
    msg->ConsoleHandle=wire->console_mode==2 ? OPENNT_BASE_CONSOLE_WOW : (HANDLE)(ULONG_PTR)wire->console_mode;
#define BORROW(i,p,n,t) msg->p=(PCHAR)wire->fields[i].data; msg->n=(t)wire->fields[i].size;
    PAYLOAD(BORROW)
#undef BORROW
    return TRUE;
}

void OpenNtBaseCheckResult(const BASE_API_MSG *packet,VDM_CHECK_RESULT *reply)
{
    reply->status=packet->ReturnValue;
    reply->task=NT_SUCCESS(reply->status) ? packet->u.CheckVDM.iTask : 0;
    reply->state=NT_SUCCESS(reply->status) ? packet->u.CheckVDM.VDMState : 0;
}
BOOL OpenNtBaseApplyCheckReply(const VDM_CHECK_RESULT *reply,PBASE_CHECKVDM_MSG msg)
{
    if (!NT_SUCCESS(reply->status)) return !reply->task && !reply->state;
    msg->iTask=reply->task;
    msg->VDMState=reply->state;
    return TRUE;
}

BOOL OpenNtBaseEncodeGetCommand(const BASE_API_MSG *packet,VDM_GET *request)
{
    const BASE_GET_NEXT_VDM_COMMAND_MSG *msg=&packet->u.GetNextVDMCommand;
    if (!msg->StartupInfo) return FALSE;
    request->state=msg->VDMState;
    request->task=(request->state & ASKING_FOR_PIF) ? msg->iTask : 0;
    request->exit_code=msg->ExitCode;
    request->present=0;
#define RESERVE(i,p,n,t) request->capacity[i]=msg->n; if (msg->p) request->present|=1u<<i;
    PAYLOAD(RESERVE)
#undef RESERVE
    return TRUE;
}
void OpenNtBaseReleaseGetCommand(VDM_GET_RESULT *reply)
{
    for (unsigned i=0;i<BROKER_VDM_PAYLOAD_FIELDS;i++) free(reply->fields[i].data);
    ZeroMemory(reply,sizeof(*reply));
}

DWORD OpenNtBasePrepareGetCommand(const VDM_GET *request,PBASE_API_MSG packet,
    STARTUPINFOA *startup,VDM_GET_RESULT *reply)
{
    ZeroMemory(reply,sizeof(*reply));
    if (!request || (request->task && !(request->state & ASKING_FOR_PIF))) return ERROR_INVALID_PARAMETER;
    uint64_t bytes=0;
    for (unsigned i=0;i<BROKER_VDM_PAYLOAD_FIELDS;i++) {
        if (i<4 && request->capacity[i]>USHRT_MAX) return ERROR_INVALID_PARAMETER;
        if (request->present & (1u<<i)) bytes+=request->capacity[i];
    }
    if (bytes>UINT32_MAX) return ERROR_ARITHMETIC_OVERFLOW;
    for (unsigned i=0;i<BROKER_VDM_PAYLOAD_FIELDS;i++) {
        if (!(request->present & (1u<<i))) continue;
        VDM_BUFFER *field=&reply->fields[i];
        field->size=request->capacity[i];
        field->data=calloc(field->size ? field->size : 1,1);
        if (!field->data) {
            OpenNtBaseReleaseGetCommand(reply);
            return ERROR_NOT_ENOUGH_MEMORY;
        }
    }
    PBASE_GET_NEXT_VDM_COMMAND_MSG msg=&packet->u.GetNextVDMCommand;
    ZeroMemory(startup,sizeof(*startup));
    startup->cb=sizeof(*startup);
    msg->StartupInfo=startup;
    msg->VDMState=request->state;
    msg->iTask=request->task;
    msg->ExitCode=request->exit_code;
#define DEST(i,p,n,t) msg->p=(PCHAR)reply->fields[i].data; msg->n=(t)request->capacity[i];
    PAYLOAD(DEST)
#undef DEST
    return ERROR_SUCCESS;
}

#define GET_SCALARS(X) \
    X(task,iTask) X(code_page,CodePage) X(creation_flags,dwCreationFlags) \
    X(exit_code,ExitCode) X(drive,CurrentDrive) X(state,VDMState) X(from_bat,fComingFromBat)

void OpenNtBaseFinishGetCommand(const BASE_API_MSG *packet,VDM_GET_RESULT *reply)
{
    const BASE_GET_NEXT_VDM_COMMAND_MSG *msg=&packet->u.GetNextVDMCommand;
    reply->status=packet->ReturnValue;
    capture(&reply->startup,msg->StartupInfo);
#define EXPORT_VALUE(field,name) reply->field=msg->name;
#define REQUIRED(i,p,n,t) reply->required[i]=msg->n;
    GET_SCALARS(EXPORT_VALUE)
    PAYLOAD(REQUIRED)
#undef REQUIRED
#undef EXPORT_VALUE
}
BOOL OpenNtBaseApplyGetCommand(const VDM_GET_RESULT *reply,PBASE_API_MSG packet,uint64_t *direct)
{
    PBASE_GET_NEXT_VDM_COMMAND_MSG msg=&packet->u.GetNextVDMCommand;
    *direct=0;
    /* Never publish a partial result when any destination is malformed. */
#define VERIFY(i,p,n,t) if (reply->fields[i].size!=(msg->p ? msg->n : 0u) || \
        (reply->fields[i].size && !reply->fields[i].data) || (!msg->p && reply->fields[i].data) || \
        (i<4 && reply->required[i]>USHRT_MAX)) return FALSE;
    PAYLOAD(VERIFY)
#undef VERIFY
    if (!reply->startup.present || !restore(msg->StartupInfo,&reply->startup)) return FALSE;
#define COPY(i,p,n,t) if (reply->fields[i].size) memcpy(msg->p,reply->fields[i].data,reply->fields[i].size); \
    msg->n=(t)reply->required[i];
#define IMPORT_VALUE(field,name) msg->name=reply->field;
    PAYLOAD(COPY)
    GET_SCALARS(IMPORT_VALUE)
#undef COPY
#undef IMPORT_VALUE
    packet->ReturnValue=reply->status;
    *direct=reply->direct;
    return TRUE;
}
