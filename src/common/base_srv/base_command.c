#include <base.h>
#include <ntlpcapi.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "base_command.h"
#include <string.h>
#include <stdlib.h>
#include <limits.h>
/* XP copies only the eight consecutive DWORDs and wShowWindow.
 * Never include addresses, reserved bytes or standard handles. */
enum { startup_bytes=8*sizeof(DWORD) };
typedef char startup_layout[(sizeof(broker_vdm_startup)==40 &&
    offsetof(broker_vdm_startup,show)-offsetof(broker_vdm_startup,x)==startup_bytes &&
    offsetof(STARTUPINFOA,wShowWindow)-offsetof(STARTUPINFOA,dwX)==startup_bytes)?1:-1];

static void encode_startup(const STARTUPINFOA *s,broker_vdm_startup *out)
{
    if (!s) { ZeroMemory(out,sizeof(*out)); return; }
    out->present=1;
    memcpy(&out->x,&s->dwX,startup_bytes);
    out->show=s->wShowWindow;
}

static BOOL decode_startup(const broker_vdm_startup *in,STARTUPINFOA *s)
{
    static const broker_vdm_startup absent={0};
    if (in->present>1 || in->show>USHRT_MAX ||
        (!in->present && memcmp(in,&absent,sizeof(absent)))) return FALSE;
    ZeroMemory(s,sizeof(*s));
    if (in->present) {
        s->cb=sizeof(*s);
        memcpy(&s->dwX,&in->x,startup_bytes);
        s->wShowWindow=(WORD)in->show;
    }
    return TRUE;
}

#define CHECK_FIELDS(X) \
    X(0,CmdLine,CmdLen,USHORT) X(1,AppName,AppLen,USHORT) \
    X(2,PifFile,PifLen,USHORT) X(3,CurDirectory,CurDirectoryLen,USHORT) \
    X(4,Env,EnvLen,ULONG) X(5,Desktop,DesktopLen,ULONG) \
    X(6,Title,TitleLen,ULONG) X(7,Reserved,ReservedLen,ULONG)
/* RPC owns the wire representation. The eight named XP fields share
 * one binding, with 16-bit lengths for the first four only. */
void OpenNtBaseEncodeCheckCommand(const BASE_CHECKVDM_MSG *m,VDM_CHECK *in)
{
    in->binary_type=m->BinaryType;
    in->code_page=m->CodePage;
    in->creation_flags=m->dwCreationFlags;
    in->drive=m->CurDrive;
    in->console_mode=m->ConsoleHandle==OPENNT_BASE_CONSOLE_WOW ? 2 : !!m->ConsoleHandle;
    in->streams[0]=(ULONG)(ULONG_PTR)m->StdIn;
    in->streams[1]=(ULONG)(ULONG_PTR)m->StdOut;
    in->streams[2]=(ULONG)(ULONG_PTR)m->StdErr;
    encode_startup(m->StartupInfo,&in->startup);
#define BORROW(i,p,n,t) in->fields[i].size=m->n; in->fields[i].data=(BYTE *)m->p;
    CHECK_FIELDS(BORROW)
#undef BORROW
}

BOOL OpenNtBaseDecodeCheckCommand(const VDM_CHECK *in,PBASE_API_MSG message,STARTUPINFOA *startup)
{
    PBASE_CHECKVDM_MSG m=&message->u.CheckVDM;
    if (!in || in->console_mode>2 || !in->fields[BROKER_VDM_COMMAND].data) return FALSE;
    for (unsigned i=0;i<BROKER_VDM_PAYLOAD_FIELDS;i++) {
        const VDM_BUFFER *b=&in->fields[i];
        if (!b->data && !b->size) continue;
        if (!b->data || !b->size || (i<4 && b->size>USHRT_MAX) || b->data[b->size-1]) return FALSE;
        if (i==BROKER_VDM_ENVIRONMENT && b->size>1 && b->data[b->size-2]) return FALSE;
    }
    if (!startup || !decode_startup(&in->startup,startup)) return FALSE;
    m->iTask=m->VDMState=0;
    m->BinaryType=in->binary_type;
    m->CodePage=in->code_page;
    m->dwCreationFlags=in->creation_flags;
    m->CurDrive=in->drive;
    m->StartupInfo=in->startup.present ? startup : NULL;
    m->ConsoleHandle=in->console_mode==2 ? OPENNT_BASE_CONSOLE_WOW : (HANDLE)(ULONG_PTR)in->console_mode;
    m->StdIn=(HANDLE)(ULONG_PTR)in->streams[0];
    m->StdOut=(HANDLE)(ULONG_PTR)in->streams[1];
    m->StdErr=(HANDLE)(ULONG_PTR)in->streams[2];
#define BIND(i,p,n,t) m->p=(PCHAR)in->fields[i].data; m->n=(t)in->fields[i].size;
    CHECK_FIELDS(BIND)
#undef BIND
    return TRUE;
}

void OpenNtBaseCheckResult(const BASE_API_MSG *message,VDM_CHECK_RESULT *out)
{
    out->status=message->ReturnValue;
    out->task=NT_SUCCESS(out->status) ? message->u.CheckVDM.iTask : 0;
    out->state=NT_SUCCESS(out->status) ? message->u.CheckVDM.VDMState : 0;
}

BOOL OpenNtBaseApplyCheckReply(const VDM_CHECK_RESULT *out,PBASE_CHECKVDM_MSG m)
{
    if (NT_SUCCESS(out->status)) {
        m->iTask=out->task;
        m->VDMState=out->state;
    } else if (out->task || out->state) return FALSE;
    return TRUE;
}

BOOL OpenNtBaseEncodeGetCommand(const BASE_API_MSG *message,VDM_GET *in)
{
    const BASE_GET_NEXT_VDM_COMMAND_MSG *m=&message->u.GetNextVDMCommand;
    if (!m->StartupInfo) return FALSE;
    in->state=m->VDMState;
    in->task=(m->VDMState & ASKING_FOR_PIF) ? m->iTask : 0;
    in->exit_code=m->ExitCode;
    in->present=0;
#define RESERVE(i,p,n,t) in->capacity[i]=m->n; if (m->p) in->present|=1u<<i;
    CHECK_FIELDS(RESERVE)
#undef RESERVE
    return TRUE;
}

/* Client and service stubs both select the containing image's CRT allocator.
 * Successful server results pass to MIDL. Local failures release them here. */
void OpenNtBaseReleaseGetCommand(VDM_GET_RESULT *out)
{
    for (unsigned i=0;i<BROKER_VDM_PAYLOAD_FIELDS;i++) free(out->fields[i].data);
    ZeroMemory(out,sizeof(*out));
}

DWORD OpenNtBasePrepareGetCommand(const VDM_GET *in,PBASE_API_MSG message,
    STARTUPINFOA *startup,VDM_GET_RESULT *out)
{
    PBASE_GET_NEXT_VDM_COMMAND_MSG m=&message->u.GetNextVDMCommand;
    uint64_t total=0;
    ZeroMemory(out,sizeof(*out));
    if (!in || (!(in->state & ASKING_FOR_PIF) && in->task)) return ERROR_INVALID_PARAMETER;
    for (unsigned i=0;i<BROKER_VDM_PAYLOAD_FIELDS;i++) {
        if (i<4 && in->capacity[i]>USHRT_MAX) return ERROR_INVALID_PARAMETER;
        if (in->present & (1u<<i)) total+=in->capacity[i];
    }
    if (total>UINT32_MAX) return ERROR_ARITHMETIC_OVERFLOW;
    /* Reserve before consuming a command. A non-null zero-capacity
     * destination is distinct from an absent destination. */
    for (unsigned i=0;i<BROKER_VDM_PAYLOAD_FIELDS;i++) {
        VDM_BUFFER *b=&out->fields[i];
        if (!(in->present & (1u<<i))) continue;
        b->size=in->capacity[i];
        b->data=calloc(b->size ? b->size : 1,1);
        if (!b->data) {
            OpenNtBaseReleaseGetCommand(out);
            return ERROR_NOT_ENOUGH_MEMORY;
        }
    }
    ZeroMemory(startup,sizeof(*startup));
    startup->cb=sizeof(*startup);
    m->StartupInfo=startup;
    m->VDMState=in->state;
    m->ExitCode=in->exit_code;
    m->iTask=in->task;
#define BUFFER(i,p,n,t) m->p=(PCHAR)out->fields[i].data; m->n=(t)in->capacity[i];
    CHECK_FIELDS(BUFFER)
#undef BUFFER
    return ERROR_SUCCESS;
}

void OpenNtBaseFinishGetCommand(const BASE_API_MSG *message,VDM_GET_RESULT *out)
{
    const BASE_GET_NEXT_VDM_COMMAND_MSG *m=&message->u.GetNextVDMCommand;
    out->status=message->ReturnValue;
    out->task=m->iTask;
    out->code_page=m->CodePage;
    out->creation_flags=m->dwCreationFlags;
    out->exit_code=m->ExitCode;
    out->drive=m->CurrentDrive;
    out->state=m->VDMState;
    out->from_bat=m->fComingFromBat;
    out->standard_mask=!!m->StdIn | (!!m->StdOut<<1) | (!!m->StdErr<<2);
    encode_startup(m->StartupInfo,&out->startup);
#define REQUIRED(i,p,n,t) out->required[i]=m->n;
    CHECK_FIELDS(REQUIRED)
#undef REQUIRED
}

BOOL OpenNtBaseApplyGetCommand(const VDM_GET_RESULT *out,PBASE_API_MSG message,uint64_t *direct)
{
    PBASE_GET_NEXT_VDM_COMMAND_MSG m=&message->u.GetNextVDMCommand;
    *direct=0;
    if (!m->StartupInfo || out->standard_mask>7 || !out->startup.present) return FALSE;
    /* Check every capacity before publishing any bytes. Required length can
     * exceed capacity, or be zero even when PIF wrote its terminating NUL. */
#define CHECK(i,p,n,t) if (out->fields[i].size!=(m->p ? m->n : 0u) || \
        (out->fields[i].size && !out->fields[i].data) || (!m->p && out->fields[i].data) || \
        (i<4 && out->required[i]>USHRT_MAX)) return FALSE;
    CHECK_FIELDS(CHECK)
#undef CHECK
    if (!decode_startup(&out->startup,m->StartupInfo)) return FALSE;
#define APPLY(i,p,n,t) if (out->fields[i].size) memcpy(m->p,out->fields[i].data,out->fields[i].size); \
    m->n=(t)out->required[i];
    CHECK_FIELDS(APPLY)
#undef APPLY
    m->iTask=out->task;
    m->CodePage=out->code_page;
    m->dwCreationFlags=out->creation_flags;
    m->ExitCode=out->exit_code;
    m->CurrentDrive=out->drive;
    m->VDMState=out->state;
    m->fComingFromBat=out->from_bat;
    m->StdIn=(HANDLE)(ULONG_PTR)(out->standard_mask&1);
    m->StdOut=(HANDLE)(ULONG_PTR)((out->standard_mask>>1)&1);
    m->StdErr=(HANDLE)(ULONG_PTR)((out->standard_mask>>2)&1);
    message->ReturnValue=out->status;
    *direct=out->direct;
    return TRUE;
}
