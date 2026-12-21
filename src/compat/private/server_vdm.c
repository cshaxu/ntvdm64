#include "server.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

RTL_CRITICAL_SECTION BaseSrvDOSCriticalSection,BaseSrvWOWCriticalSection;
PCONSOLERECORD DOSHead;
static PSHAREDWOWRECORD sessions;
static ULONG next_id;
static LONG first;
#define ENTER(k) EnterCriticalSection(&BaseSrv##k##CriticalSection)
#define LEAVE(k) LeaveCriticalSection(&BaseSrv##k##CriticalSection)
#define HANDLER(n) NTSTATUS BaseSrv##n(PCSR_API_MSG msg,CSR_REPLY_STATUS *reply)
void BaseSrvVDMInit(void)
{
    InitializeCriticalSection(&BaseSrvDOSCriticalSection);
    InitializeCriticalSection(&BaseSrvWOWCriticalSection);
    first=1;
}
static PCONSOLERECORD console(HANDLE h,ULONG id)
{
    for(PCONSOLERECORD c=DOSHead;c;c=c->Next)if(id?c->task==id:h && c->hConsole==h)return c;
    return NULL;
}
BOOL BaseSrvDOSWorkerWaitPending(HANDLE h,PBOOL exists)
{
    ENTER(DOS);
    PCONSOLERECORD c=console(h,0);
    if(exists)*exists=c!=NULL;
    BOOL waiting=c && c->waiting;
    LEAVE(DOS);return waiting;
}
PSHAREDWOWRECORD BaseSrvFindSharedWowBySequence(ULONG seq)
{
    for(PSHAREDWOWRECORD w=sessions;w;w=w->next)if(w->SequenceNumber==seq)return w;
    return NULL;
}
static PWOWRECORD *wow_task(PSHAREDWOWRECORD w,ULONG id)
{
    PWOWRECORD *p=&w->pWOWRecord;
    while(*p && (*p)->iTask!=id)p=&(*p)->WOWRecordNext;
    return p;
}
static PSHAREDWOWRECORD wow_owner(ULONG id)
{
    for(PSHAREDWOWRECORD w=sessions;w;w=w->next)if(*wow_task(w,id))return w;
    return NULL;
}
NTSTATUS BaseSrvUpdateVDMSequenceNumber(ULONG kind,HANDLE h,ULONG id,HANDLE pid)
{
    PCSR_PROCESS proc=server_process(pid);
    if(!proc || !proc->fVDM)return STATUS_INVALID_HANDLE;
    if(kind==BINARY_TYPE_WIN16){
        PSHAREDWOWRECORD w=wow_owner(id);
        if(!w || w->SequenceNumber)return STATUS_INVALID_PARAMETER;
        w->console=h;w->SequenceNumber=proc->SequenceNumber;
    }else{
        PCONSOLERECORD c=console(h,id);
        if(!c || c->SequenceNumber)return STATUS_INVALID_PARAMETER;
        c->SequenceNumber=proc->SequenceNumber;
    }
    return STATUS_SUCCESS;
}
static void finish(HANDLE e)
{
    if(e){SetEvent(e);CloseHandle(e);}
}
static void remove_dos(PCONSOLERECORD c)
{
    PCONSOLERECORD *slot=&DOSHead;
    while(*slot!=c)slot=&(*slot)->Next;
    *slot=c->Next;
    while(c->DOSRecord){
        PDOSRECORD d=c->DOSRecord;c->DOSRecord=d->DOSRecordNext;
        finish(d->hWaitForParent);free(d->lpVDMInfo);free(d);
    }
    finish(c->wait);free(c->lpszzCurDirs);free(c);
}
static void remove_task(PWOWRECORD *slot)
{
    PWOWRECORD p=*slot;*slot=p->WOWRecordNext;
    finish(p->hWaitForParent);free(p->lpVDMInfo);free(p);
}
static void remove_wow(PSHAREDWOWRECORD w)
{
    PSHAREDWOWRECORD *slot=&sessions;
    while(*slot!=w)slot=&(*slot)->next;
    *slot=w->next;
    while(w->pWOWRecord)remove_task(&w->pWOWRecord);
    free(w);
}
void BaseSrvCleanupVDMResources(PCSR_PROCESS p)
{
    if(!p->fVDM || !p->SequenceNumber)return;
    ENTER(DOS);
    for(PCONSOLERECORD c=DOSHead;c;c=c->Next)if(c->SequenceNumber==p->SequenceNumber){remove_dos(c);break;}
    LEAVE(DOS);ENTER(WOW);
    PSHAREDWOWRECORD w=BaseSrvFindSharedWowBySequence(p->SequenceNumber);
    if(w)remove_wow(w);
    LEAVE(WOW);
}
#define PIF_FIELDS(F) F(PifFile,PifLen,PifLen) F(Title,TitleLen,TitleLen) F(CurDirectory,CurDirectoryLen,CurDirectoryLen) F(Reserved,ReservedLen,ReservedLen)
#define FIELDS(X) X(CmdLine,CmdLen,CmdSize) X(AppName,AppLen,AppLen) X(Desktop,DesktopLen,DesktopLen) PIF_FIELDS(X)
static PVDMINFO capture(BASE_CHECKVDM_MSG *q)
{
    size_t bytes=sizeof(VDMINFO)+q->EnvLen;
#define ADD(p,n,l) bytes+=q->n;
    FIELDS(ADD)
    PVDMINFO v=calloc(1,bytes);
    if(!v)return NULL;
    char *cursor=(char *)(v+1);
#define COPY(p,n,l) if(q->n){v->p=memcpy(cursor,q->p,q->n);v->l=q->n;cursor+=q->n;}
    FIELDS(COPY)
    if(q->EnvLen){v->Enviornment=memcpy(cursor,q->Env,q->EnvLen);v->EnviornmentSize=q->EnvLen;}
    if(q->BinaryType==BINARY_TYPE_DOS){v->StdIn=q->StdIn;v->StdOut=q->StdOut;v->StdErr=q->StdErr;}
    v->CurDrive=q->CurDrive;v->CodePage=q->CodePage;v->dwCreationFlags=q->dwCreationFlags;
    if(q->StartupInfo)v->StartupInfo=*q->StartupInfo;
    return v;
}
static NTSTATUS project(PVDMINFO v,BASE_GET_NEXT_VDM_COMMAND_MSG *g)
{
    BOOL pif=g->VDMState&ASKING_FOR_PIF,env=g->VDMState&ASKING_FOR_ENVIRONMENT;
    BOOL short_buffer=FALSE;
    VDMINFO fields;
    if(pif){
        /* XP BaseSrvFillPifInfo returns only these strings. Do not change
         * the pending command while synthesizing its default title. */
        fields=*v;
        if(!fields.TitleLen){fields.Title=fields.AppName;fields.TitleLen=fields.AppLen;}
        v=&fields;
        if(g->Title && g->TitleLen)*g->Title=0;
        if(g->PifFile && g->PifLen)*g->PifFile=0;
        if(g->CurDirectory && g->CurDirectoryLen)*g->CurDirectory=0;
    }
#define CHECK(p,n,l) if(g->p && g->n<v->l)short_buffer=TRUE;g->n=v->l;
    if(pif){PIF_FIELDS(CHECK)}else if(!env){FIELDS(CHECK)}
    if(!pif){
        if(g->Env && g->EnvLen<v->EnviornmentSize)short_buffer=TRUE;
        g->EnvLen=v->EnviornmentSize;
    }
    if(short_buffer)return STATUS_INVALID_PARAMETER;
#define PUT(p,n,l) if(g->p && v->l)memcpy(g->p,v->p,v->l);
    if(pif){PIF_FIELDS(PUT) return 0;}
    if(!env){FIELDS(PUT)}
    if(g->Env && g->EnvLen)memcpy(g->Env,v->Enviornment,g->EnvLen);
    g->CurrentDrive=v->CurDrive;g->CodePage=v->CodePage;g->dwCreationFlags=v->dwCreationFlags;
    if(g->StartupInfo)*g->StartupInfo=v->StartupInfo;
    if(!env){g->StdIn=v->StdIn;g->StdOut=v->StdOut;g->StdErr=v->StdErr;}
    return 0;
}
static NTSTATUS make_wait(BOOL manual,HANDLE *event,HANDLE *out)
{
    HANDLE e=CreateEventW(NULL,manual,FALSE,NULL);uint32_t id;
    if(!e)return STATUS_NO_MEMORY;
    NTSTATUS rc=OpenNtBaseDeliverScopedWait(request.resources->scope,e,&id);
    if(rc){CloseHandle(e);return rc;}
    *event=e;*out=ULongToHandle(id);return 0;
}
static NTSTATUS parent(PDOSRECORD d,HANDLE *out,BOOL resident)
{
    NTSTATUS rc=make_wait(TRUE,&d->hWaitForParent,&d->hWaitForParentServer);
    if(rc)return rc;
    rc=server_redirect(d->lpVDMInfo,resident);
    if(rc){
        OPENNT_BASE_RESOURCE_SCOPE *s=request.resources->scope;
        broker_vdm_receipt_revoke(s->streams,s->generation,HandleToULong(d->hWaitForParentServer));
        CloseHandle(d->hWaitForParent);d->hWaitForParent=NULL;return rc;
    }
    *out=d->hWaitForParentServer;return 0;
}
static NTSTATUS submit(BASE_CHECKVDM_MSG *q,PVDMINFO v)
{
    PCONSOLERECORD c=console(q->ConsoleHandle,0);
    PDOSRECORD d=calloc(1,sizeof(*d));if(!d)return STATUS_NO_MEMORY;
    d->lpVDMInfo=v;d->VDMState=VDM_TO_TAKE_A_COMMAND;
    if(!c){
        c=calloc(1,sizeof(*c));if(!c){free(d);return STATUS_NO_MEMORY;}
        c->hConsole=q->ConsoleHandle;
        if(!c->hConsole)c->task=++next_id;
        c->Next=DOSHead;DOSHead=c;
        q->VDMState=VDM_NOT_PRESENT;
    }else{
        NTSTATUS rc=parent(d,&q->WaitObjectForParent,TRUE);
        if(rc){free(d);return rc;}
        q->VDMState=VDM_PRESENT_AND_READY;
        if(c->waiting){c->waiting=FALSE;SetEvent(c->wait);}
    }
    q->iTask=c->task;
    PDOSRECORD *slot=&c->DOSRecord;
    while(*slot && (*slot)->VDMState!=VDM_READY)slot=&(*slot)->DOSRecordNext;
    if(*slot){PDOSRECORD old=*slot;d->DOSRecordNext=old->DOSRecordNext;free(old);}
    *slot=d;
    return 0;
}
static NTSTATUS wow_submit(BASE_CHECKVDM_MSG *,PVDMINFO);
HANDLER(CheckVDM)
{
    BASE_CHECKVDM_MSG *q=&msg->u.CheckVDM;
    PVDMINFO v=capture(q);if(!v)return STATUS_NO_MEMORY;
    NTSTATUS rc;
    if(q->BinaryType==BINARY_TYPE_WIN16){ENTER(WOW);rc=wow_submit(q,v);LEAVE(WOW);}
    else {ENTER(DOS);rc=submit(q,v);LEAVE(DOS);}
    if(rc)free(v);
    return rc;
}
static NTSTATUS wow_update(BASE_UPDATE_VDM_ENTRY_MSG *);
HANDLER(UpdateVDMEntry)
{
    BASE_UPDATE_VDM_ENTRY_MSG *q=&msg->u.UpdateVDMEntry;
    if(q->BinaryType==BINARY_TYPE_WIN16){ENTER(WOW);NTSTATUS rc=wow_update(q);LEAVE(WOW);return rc;}
    ENTER(DOS);
    PCONSOLERECORD c=console(q->ConsoleHandle,q->iTask);
    NTSTATUS rc=0;
    if(!c)rc=STATUS_INVALID_PARAMETER;
    else if(q->EntryIndex==UPDATE_VDM_UNDO_CREATION)remove_dos(c);
    else if(q->EntryIndex==UPDATE_VDM_PROCESS_HANDLE && c->DOSRecord && c->DOSRecord->lpVDMInfo){
        if(c->task)rc=server_redirect(c->DOSRecord->lpVDMInfo,FALSE);
        else rc=parent(c->DOSRecord,&q->WaitObjectForParent,FALSE);
    }else rc=STATUS_INVALID_PARAMETER;
    LEAVE(DOS);return rc;
}
HANDLER(GetVDMExitCode)
{
    BASE_GET_VDM_EXIT_CODE_MSG *q=&msg->u.GetVDMExitCode;
    q->ExitCode=0;
    ENTER(DOS);
    PCONSOLERECORD c=console(q->ConsoleHandle,0);
    if(c)for(PDOSRECORD *p=&c->DOSRecord;*p;p=&(*p)->DOSRecordNext){
        PDOSRECORD d=*p;
        if(d->hWaitForParentServer!=q->hParent)continue;
        if(d->VDMState!=VDM_HAS_RETURNED_ERROR_CODE){q->ExitCode=STILL_ACTIVE;break;}
        q->ExitCode=d->ErrorCode;CloseHandle(d->hWaitForParent);
        if(p==&c->DOSRecord){d->VDMState=VDM_READY;d->hWaitForParent=d->hWaitForParentServer=NULL;}
        else {*p=d->DOSRecordNext;free(d);}
        break;
    }
    LEAVE(DOS);return 0;
}
static NTSTATUS pull(BASE_GET_NEXT_VDM_COMMAND_MSG *q)
{
    ULONG flags=q->VDMState;
    PCONSOLERECORD c=console(q->ConsoleHandle,q->iTask);
    if(!c || c->SequenceNumber!=request.thread->Process->SequenceNumber)return STATUS_INVALID_PARAMETER;
    if(!c->hConsole)c->hConsole=q->ConsoleHandle;
    PDOSRECORD current=NULL,next=NULL;
    for(PDOSRECORD d=c->DOSRecord;d;d=d->DOSRecordNext){
        if(d->VDMState==VDM_BUSY)current=d;
        if(d->VDMState==VDM_TO_TAKE_A_COMMAND && !next)next=d;
    }
    if(current && !(flags&(ASKING_FOR_PIF|ASKING_FOR_FIRST_COMMAND|NO_PARENT_TO_WAKE|ASKING_FOR_SECOND_TIME))){
        current->ErrorCode=q->ExitCode;current->VDMState=VDM_HAS_RETURNED_ERROR_CODE;
        if(current->hWaitForParent)SetEvent(current->hWaitForParent);
    }
    if(next){
        NTSTATUS rc=project(next->lpVDMInfo,q);
        if(rc || flags&(ASKING_FOR_PIF|ASKING_FOR_ENVIRONMENT|RETURN_ON_NO_COMMAND))return rc;
        next->VDMState=VDM_BUSY;free(next->lpVDMInfo);next->lpVDMInfo=NULL;
        q->fComingFromBat=(BOOLEAN)c->bat;c->waiting=FALSE;return 0;
    }
    if((flags&RETURN_ON_NO_COMMAND) && c->wake){c->wake=FALSE;return STATUS_NO_MEMORY;}
    if(!c->wait){
        NTSTATUS rc=make_wait(FALSE,&c->wait,&c->receipt);
        if(rc)return rc;
    }
    c->waiting=TRUE;q->WaitObjectForVDM=c->receipt;return 0;
}
static NTSTATUS wow_pull(BASE_GET_NEXT_VDM_COMMAND_MSG *);
HANDLER(GetNextVDMCommand)
{
    BASE_GET_NEXT_VDM_COMMAND_MSG *q=&msg->u.GetNextVDMCommand;
    if(q->VDMState&ASKING_FOR_WOW_BINARY){ENTER(WOW);NTSTATUS rc=wow_pull(q);LEAVE(WOW);return rc;}
    ENTER(DOS);NTSTATUS rc=pull(q);LEAVE(DOS);return rc;
}
HANDLER(SetReenterCount)
{
    BASE_SET_REENTER_COUNT_MSG *q=&msg->u.SetReenterCount;
    ENTER(DOS);PCONSOLERECORD c=console(q->ConsoleHandle,0);
    if(c){
        if(q->fIncDec==INCREMENT_REENTER_COUNT)c->nReEntrancy++;
        else if(c->nReEntrancy){
            c->nReEntrancy--;c->wake=TRUE;
            if(c->waiting){c->waiting=FALSE;SetEvent(c->wait);}
        }
    }
    LEAVE(DOS);return c?TRUE:STATUS_INVALID_HANDLE;
}
HANDLER(IsFirstVDM){msg->u.IsFirstVDM.FirstVDM=InterlockedExchange(&first,0);return 0;}
HANDLER(BatNotification)
{
    BASE_BAT_NOTIFICATION_MSG *q=&msg->u.BatNotification;
    PCONSOLERECORD c=console(q->ConsoleHandle,0);if(!c)return STATUS_INVALID_HANDLE;
    c->bat=q->fBeginEnd!=0;return 0;
}
HANDLER(SetVDMCurDirs)
{
    BASE_GET_SET_VDM_CUR_DIRS_MSG *q=&msg->u.GetSetVDMCurDirs;
    PCONSOLERECORD c=console(q->ConsoleHandle,0);if(!c)return STATUS_INVALID_HANDLE;
    char *dirs=malloc(q->cchCurDirs);if(!dirs)return STATUS_NO_MEMORY;
    memcpy(dirs,q->lpszzCurDirs,q->cchCurDirs);free(c->lpszzCurDirs);
    c->lpszzCurDirs=dirs;c->cchCurDirs=q->cchCurDirs;return 0;
}
HANDLER(GetVDMCurDirs)
{
    BASE_GET_SET_VDM_CUR_DIRS_MSG *q=&msg->u.GetSetVDMCurDirs;
    PCONSOLERECORD c=console(q->ConsoleHandle,0);if(!c)return STATUS_INVALID_HANDLE;
    ULONG cap=q->cchCurDirs;q->cchCurDirs=c->cchCurDirs;
    if(cap<c->cchCurDirs)return STATUS_INVALID_PARAMETER;
    if(c->cchCurDirs)memcpy(q->lpszzCurDirs,c->lpszzCurDirs,c->cchCurDirs);
    free(c->lpszzCurDirs);c->lpszzCurDirs=NULL;c->cchCurDirs=0;return 0;
}
static NTSTATUS wow_identity(BASE_CHECKVDM_MSG *q,HANDLE pid,WCHAR name[260],LUID *auth)
{
    PCSR_PROCESS p=server_process(pid);HANDLE token;
    TOKEN_STATISTICS stats; DWORD bytes;
    if(!p || !OpenProcessToken(p->ProcessHandle,TOKEN_QUERY,&token))return STATUS_ACCESS_DENIED;
    BOOL ok=GetTokenInformation(token,TokenStatistics,&stats,sizeof(stats),&bytes);
    CloseHandle(token);if(!ok)return STATUS_ACCESS_DENIED;
    *auth=stats.AuthenticationId;
    if(q->Desktop && q->DesktopLen && *q->Desktop) {
        if(q->Desktop[q->DesktopLen-1] || !MultiByteToWideChar(CP_ACP,0,q->Desktop,-1,name,260))
            return STATUS_INVALID_PARAMETER;
        if(wcschr(name,L'\\'))return 0;
    }
    WCHAR station[128],desktop[128];
    if(!GetUserObjectInformationW(GetProcessWindowStation(),UOI_NAME,station,sizeof(station),&bytes) ||
       !GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,desktop,sizeof(desktop),&bytes))
        return STATUS_ACCESS_DENIED;
    if(q->Desktop && q->DesktopLen && *q->Desktop && wcscpy_s(desktop,128,name))return STATUS_INVALID_PARAMETER;
    return swprintf(name,260,L"%ls\\%ls",station,desktop)>0?0:STATUS_INVALID_PARAMETER;
}
static PSHAREDWOWRECORD matching(const WCHAR *name,LUID auth)
{
    for(PSHAREDWOWRECORD w=sessions;w;w=w->next)
        if(!memcmp(&w->auth,&auth,sizeof(auth)) && !_wcsicmp(name,w->desktop))return w;
    return NULL;
}
NTSTATUS BaseSrvFindSharedWow(PBASE_CHECKVDM_MSG q,HANDLE pid,PUNICODE_STRING desktop,PSHAREDWOWRECORD *out)
{
    WCHAR name[260];LUID auth;
    NTSTATUS rc=wow_identity(q,pid,name,&auth);if(rc)return rc;
    *out=matching(name,auth);if(*out)RtlInitUnicodeString(desktop,(*out)->desktop);
    return 0;
}
static NTSTATUS wow_submit(BASE_CHECKVDM_MSG *q,PVDMINFO v)
{
    WCHAR name[260];LUID auth;
    NTSTATUS rc=wow_identity(q,request.thread->ClientId.UniqueProcess,name,&auth);
    if(rc)return rc;
    if(!request.interactive || memcmp(&auth,&request.interactive->luid,sizeof(auth)))return STATUS_ACCESS_DENIED;
    PSHAREDWOWRECORD w=matching(name,auth);
    PWOWRECORD p=calloc(1,sizeof(*p));if(!p)return STATUS_NO_MEMORY;
    if(!w){
        w=calloc(1,sizeof(*w));if(!w){free(p);return STATUS_NO_MEMORY;}
        w->auth=auth;wcscpy_s(w->desktop,260,name);
        w->next=sessions;sessions=w;q->VDMState=VDM_NOT_PRESENT;
    }else{
        if(!w->exec){free(p);return STATUS_DEVICE_NOT_READY;}
        rc=make_wait(TRUE,&p->hWaitForParent,&p->hWaitForParentServer);
        if(rc){free(p);return rc;}
        if(!PostMessageW(w->exec,WM_USER,0,0)){
            OPENNT_BASE_RESOURCE_SCOPE *s=request.resources->scope;
            broker_vdm_receipt_revoke(s->streams,s->generation,HandleToULong(p->hWaitForParentServer));
            CloseHandle(p->hWaitForParent);free(p);return STATUS_INVALID_HANDLE;
        }
        q->WaitObjectForParent=p->hWaitForParentServer;q->VDMState=VDM_PRESENT_AND_READY;
    }
    do{q->iTask=++next_id&0xffff;}while(!q->iTask || wow_owner(q->iTask));
    p->iTask=q->iTask;p->lpVDMInfo=v;*wow_task(w,0)=p;return 0;
}
static NTSTATUS wow_update(BASE_UPDATE_VDM_ENTRY_MSG *q)
{
    PSHAREDWOWRECORD w=wow_owner(q->iTask);if(!w)return STATUS_INVALID_PARAMETER;
    PWOWRECORD *slot=wow_task(w,q->iTask),p=*slot;
    if(q->EntryIndex==UPDATE_VDM_UNDO_CREATION){
        remove_task(slot);
        if(!w->pWOWRecord)remove_wow(w);
        return 0;
    }
    if(q->EntryIndex!=UPDATE_VDM_PROCESS_HANDLE || p->hWaitForParent)return STATUS_INVALID_PARAMETER;
    NTSTATUS rc=make_wait(TRUE,&p->hWaitForParent,&p->hWaitForParentServer);
    q->WaitObjectForParent=p->hWaitForParentServer;return rc;
}
static NTSTATUS wow_pull(BASE_GET_NEXT_VDM_COMMAND_MSG *q)
{
    PSHAREDWOWRECORD w=BaseSrvFindSharedWowBySequence(request.thread->Process->SequenceNumber);
    if(!w || w->console!=q->ConsoleHandle)return STATUS_INVALID_HANDLE;
    for(PWOWRECORD p=w->pWOWRecord;p;p=p->WOWRecordNext)if(!p->fDispatched && (!q->iTask || p->iTask==q->iTask)){
        NTSTATUS rc=project(p->lpVDMInfo,q);
        q->iTask=p->iTask;
        if(!rc && !(q->VDMState&(ASKING_FOR_PIF|ASKING_FOR_ENVIRONMENT))){
            p->fDispatched=TRUE;free(p->lpVDMInfo);p->lpVDMInfo=NULL;
        }
        return rc;
    }
    q->TitleLen=q->EnvLen=q->DesktopLen=q->ReservedLen=0;
    q->CmdLen=q->AppLen=q->PifLen=q->CurDirectoryLen=0;
    return STATUS_SUCCESS;
}
HANDLER(RegisterWowExec)
{
    BASE_REGISTER_WOWEXEC_MSG *q=&msg->u.RegisterWowExec;
    ENTER(WOW);PSHAREDWOWRECORD w=BaseSrvFindSharedWowBySequence(request.thread->Process->SequenceNumber);
    NTSTATUS rc=STATUS_SUCCESS;
    if(!w || w->console!=q->ConsoleHandle)rc=STATUS_INVALID_HANDLE;
    else if(q->hwndWowExec)w->exec=q->hwndWowExec;
    else if(w->pWOWRecord)rc=STATUS_MORE_PROCESSING_REQUIRED;
    else remove_wow(w);
    LEAVE(WOW);return rc;
}
HANDLER(ExitVDM)
{
    BASE_EXIT_VDM_MSG *q=&msg->u.ExitVDM;
    ULONG seq=request.thread->Process->SequenceNumber;
    if(q->iWowTask){
        ENTER(WOW);
        PSHAREDWOWRECORD w=BaseSrvFindSharedWowBySequence(seq);
        NTSTATUS rc=STATUS_NOT_FOUND;
        if(w && w->console==q->ConsoleHandle){
            if(q->iWowTask==MAXDWORD){remove_wow(w);rc=STATUS_SUCCESS;}
            else{
                PWOWRECORD *slot=wow_task(w,q->iWowTask);
                if(*slot){remove_task(slot);rc=STATUS_SUCCESS;}
            }
        }
        LEAVE(WOW);return rc;
    }
    ENTER(DOS);
    PCONSOLERECORD c=console(q->ConsoleHandle,0);
    NTSTATUS rc=STATUS_INVALID_PARAMETER;
    if(c && c->SequenceNumber==seq){
        q->WaitObjectForVDM=c->receipt;remove_dos(c);rc=STATUS_SUCCESS;
    }
    LEAVE(DOS);return rc;
}
