#include "server.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

RTL_CRITICAL_SECTION BaseSrvDOSCriticalSection,BaseSrvWOWCriticalSection;
PCONSOLERECORD DOSHead;
static PSHAREDWOWRECORD desktops;
static LONG first_call,serial;

void BaseSrvVDMInit(void)
{
    first_call=TRUE;
    InitializeCriticalSection(&BaseSrvWOWCriticalSection);
    InitializeCriticalSection(&BaseSrvDOSCriticalSection);
}
static PCONSOLERECORD find_console(HANDLE handle,ULONG task)
{
    if(!task && !handle)return NULL;
    PCONSOLERECORD c=DOSHead;
    while(c && (task?c->task!=task:c->hConsole!=handle))c=c->Next;
    return c;
}
BOOL BaseSrvDOSWorkerWaitPending(HANDLE handle,PBOOL exists)
{
    EnterCriticalSection(&BaseSrvDOSCriticalSection);
    PCONSOLERECORD console=find_console(handle,0);
    BOOL pending=console?console->waiting:FALSE;
    if(exists)*exists=!!console;
    LeaveCriticalSection(&BaseSrvDOSCriticalSection);return pending;
}
PSHAREDWOWRECORD BaseSrvFindSharedWowBySequence(ULONG generation)
{
    PSHAREDWOWRECORD s=desktops;
    while(s && s->SequenceNumber!=generation)s=s->next;
    return s;
}
static PSHAREDWOWRECORD caller_wow(HANDLE handle)
{
    PSHAREDWOWRECORD s=BaseSrvFindSharedWowBySequence(request.thread->Process->SequenceNumber);
    return s && s->console==handle?s:NULL;
}
static PWOWRECORD *task_link(PSHAREDWOWRECORD s,ULONG task)
{
    PWOWRECORD *link=&s->pWOWRecord;
    for(;*link;link=&(*link)->WOWRecordNext)if((*link)->iTask==task)break;
    return link;
}
static PSHAREDWOWRECORD task_session(ULONG task)
{
    for(PSHAREDWOWRECORD s=desktops;s;s=s->next)if(*task_link(s,task))return s;
    return NULL;
}
NTSTATUS BaseSrvUpdateVDMSequenceNumber(ULONG type,HANDLE console,ULONG task,HANDLE pid)
{
    PCSR_PROCESS worker=server_process(pid);
    if(!worker || !worker->fVDM)return STATUS_INVALID_HANDLE;
    ULONG *generation;
    if(type==BINARY_TYPE_WIN16){
        PSHAREDWOWRECORD s=task_session(task);
        if(!s || s->SequenceNumber)return STATUS_INVALID_PARAMETER;
        s->console=console;generation=&s->SequenceNumber;
    }else{
        PCONSOLERECORD c=find_console(console,task);
        if(!c || c->SequenceNumber)return STATUS_INVALID_PARAMETER;
        generation=&c->SequenceNumber;
    }
    *generation=worker->SequenceNumber;return STATUS_SUCCESS;
}
static void release_wait(HANDLE event)
{
    if(!event)return;
    SetEvent(event);CloseHandle(event);
}
static void drop_task(PWOWRECORD *entry)
{
    PWOWRECORD task=*entry;
    *entry=task->WOWRecordNext;
    release_wait(task->hWaitForParent);
    free(task->lpVDMInfo);free(task);
}
static void drop_session(PSHAREDWOWRECORD s)
{
    PSHAREDWOWRECORD *link=&desktops;
    for(;*link!=s;link=&(*link)->next){}
    *link=s->next;
    while(s->pWOWRecord)drop_task(&s->pWOWRecord);
    free(s);
}
static void drop_console(PCONSOLERECORD c)
{
    PCONSOLERECORD *link=&DOSHead;
    for(;*link!=c;link=&(*link)->Next){}
    *link=c->Next;
    PDOSRECORD task=c->DOSRecord;
    while(task){
        PDOSRECORD next=task->DOSRecordNext;
        release_wait(task->hWaitForParent);
        free(task->lpVDMInfo);free(task);task=next;
    }
    release_wait(c->wait);
    free(c->lpszzCurDirs);free(c);
}
void BaseSrvCleanupVDMResources(PCSR_PROCESS worker)
{
    ULONG id=worker->SequenceNumber;
    if(!id || !worker->fVDM)return;
    EnterCriticalSection(&BaseSrvDOSCriticalSection);
    PCONSOLERECORD c=DOSHead;
    while(c && c->SequenceNumber!=id)c=c->Next;
    if(c)drop_console(c);
    LeaveCriticalSection(&BaseSrvDOSCriticalSection);
    EnterCriticalSection(&BaseSrvWOWCriticalSection);
    PSHAREDWOWRECORD s=BaseSrvFindSharedWowBySequence(id);
    if(s)drop_session(s);
    LeaveCriticalSection(&BaseSrvWOWCriticalSection);
}

static PVDMINFO snapshot(BASE_CHECKVDM_MSG *src)
{
    size_t bytes=sizeof(VDMINFO)+src->CmdLen+src->AppLen+src->CurDirectoryLen+src->PifLen+
                 src->EnvLen+src->TitleLen+src->DesktopLen+src->ReservedLen;
    PVDMINFO v=calloc(1,bytes);
    if(!v)return NULL;
    PSTR cursor=(PSTR)(v+1);
    v->CmdSize=src->CmdLen;v->AppLen=src->AppLen;v->PifLen=src->PifLen;
    v->CurDirectoryLen=src->CurDirectoryLen;v->EnviornmentSize=src->EnvLen;
    v->TitleLen=src->TitleLen;v->ReservedLen=src->ReservedLen;v->DesktopLen=src->DesktopLen;
    struct {void **out;PCSTR in;ULONG bytes;} rows[]={
        {&v->CmdLine,src->CmdLine,v->CmdSize},{&v->AppName,src->AppName,v->AppLen},
        {&v->PifFile,src->PifFile,v->PifLen},{&v->CurDirectory,src->CurDirectory,v->CurDirectoryLen},
        {&v->Enviornment,src->Env,v->EnviornmentSize},{&v->Title,src->Title,v->TitleLen},
        {&v->Desktop,src->Desktop,v->DesktopLen},{&v->Reserved,src->Reserved,v->ReservedLen}};
    for(unsigned k=0;k<ARRAYSIZE(rows);k++)if(rows[k].bytes){
        *rows[k].out=memcpy(cursor,rows[k].in,rows[k].bytes);
        cursor+=rows[k].bytes;
    }
    if(src->StartupInfo)memcpy(&v->StartupInfo,src->StartupInfo,sizeof v->StartupInfo);
    v->CurDrive=src->CurDrive;v->dwCreationFlags=src->dwCreationFlags;v->CodePage=src->CodePage;
    if(src->BinaryType==BINARY_TYPE_DOS){v->StdIn=src->StdIn;v->StdOut=src->StdOut;v->StdErr=src->StdErr;}
    return v;
}
typedef BASE_GET_NEXT_VDM_COMMAND_MSG pull_msg;
static NTSTATUS deliver(pull_msg *q,PVDMINFO *pending,BOOL wow)
{
    PVDMINFO v=*pending;
    BOOL pif=q->VDMState&ASKING_FOR_PIF,env=q->VDMState&ASKING_FOR_ENVIRONMENT;
    BOOL fallback=pif && !v->TitleLen;
    struct {PSTR dst;ULONG cap;PCSTR src;ULONG size;} parts[]={
        {q->PifFile,q->PifLen,v->PifFile,v->PifLen},
        {q->Title,q->TitleLen,fallback?v->AppName:v->Title,fallback?v->AppLen:v->TitleLen},
        {q->CurDirectory,q->CurDirectoryLen,v->CurDirectory,v->CurDirectoryLen},
        {q->Reserved,q->ReservedLen,v->Reserved,v->ReservedLen},
        {q->CmdLine,q->CmdLen,v->CmdLine,v->CmdSize},
        {q->AppName,q->AppLen,v->AppName,v->AppLen},
        {q->Desktop,q->DesktopLen,v->Desktop,v->DesktopLen},
        {q->Env,q->EnvLen,v->Enviornment,v->EnviornmentSize}};
    unsigned begin=env && !pif?7:0,end=pif?4:ARRAYSIZE(parts);
    if(pif)for(int k=0;k<3;k++)if(parts[k].dst && parts[k].cap)*parts[k].dst=0;
    if(!begin){
        q->PifLen=v->PifLen;q->TitleLen=parts[1].size;
        q->CurDirectoryLen=v->CurDirectoryLen;q->ReservedLen=v->ReservedLen;
        if(!pif){q->CmdLen=v->CmdSize;q->AppLen=v->AppLen;q->DesktopLen=v->DesktopLen;}
    }
    if(!pif)q->EnvLen=v->EnviornmentSize;
    for(unsigned k=begin;k<end;k++)if(parts[k].dst && parts[k].size>parts[k].cap)return STATUS_INVALID_PARAMETER;
    for(unsigned k=begin;k<end;k++)if(parts[k].dst && parts[k].size)memcpy(parts[k].dst,parts[k].src,parts[k].size);
    if(pif)return 0;
    q->CurrentDrive=v->CurDrive;q->dwCreationFlags=v->dwCreationFlags;q->CodePage=v->CodePage;
    if(q->StartupInfo)*q->StartupInfo=v->StartupInfo;
    if(env)return 0;
    q->StdIn=v->StdIn;q->StdOut=v->StdOut;q->StdErr=v->StdErr;
    if(wow || !(q->VDMState&RETURN_ON_NO_COMMAND)){*pending=NULL;free(v);}
    return STATUS_SUCCESS;
}
static NTSTATUS issue_wait(HANDLE *local,HANDLE *token,BOOL parent)
{
    HANDLE event=CreateEventW(NULL,parent,FALSE,NULL);
    if(!event)return STATUS_NO_MEMORY;
    uint32_t id;
    LONG rc=OpenNtBaseDeliverScopedWait(request.resources,event,&id);
    if(rc)CloseHandle(event);
    else {*local=event;*token=ULongToHandle(id);}
    return rc;
}
static void cancel_wait(HANDLE *local,HANDLE *token)
{
    OPENNT_BASE_RESOURCE_SCOPE *scope=request.resources;
    broker_vdm_receipt_revoke(scope->streams,scope->generation,HandleToULong(*token));
    CloseHandle(*local);*token=*local=NULL;
}
static NTSTATUS attach_parent(PDOSRECORD d,BOOL resident,HANDLE *out)
{
    LONG rc=issue_wait(&d->hWaitForParent,&d->hWaitForParentServer,TRUE);
    if(rc)return rc;
    rc=server_redirect(d->lpVDMInfo,resident);
    if(!rc)*out=d->hWaitForParentServer;
    else cancel_wait(&d->hWaitForParent,&d->hWaitForParentServer);
    return rc;
}
static void wake_worker(PCONSOLERECORD c)
{
    if(!c->waiting)return;
    c->waiting=FALSE;SetEvent(c->wait);
}
static NTSTATUS queue_dos(BASE_CHECKVDM_MSG *q,PVDMINFO payload)
{
    PCONSOLERECORD c=find_console(q->ConsoleHandle,0);
    PDOSRECORD item=calloc(1,sizeof *item);
    if(!item)return STATUS_NO_MEMORY;
    item->VDMState=VDM_TO_TAKE_A_COMMAND;item->lpVDMInfo=payload;
    if(c){
        LONG rc=attach_parent(item,TRUE,&q->WaitObjectForParent);
        if(rc){free(item);return rc;}
        q->VDMState=VDM_PRESENT_AND_READY;
    }else{
        c=calloc(1,sizeof *c);
        if(!c){free(item);return STATUS_NO_MEMORY;}
        c->hConsole=q->ConsoleHandle;
        if(!c->hConsole)c->task=InterlockedIncrement(&serial);
        c->Next=DOSHead;DOSHead=c;q->VDMState=VDM_NOT_PRESENT;
    }
    q->iTask=c->task;
    PDOSRECORD *link=&c->DOSRecord;
    for(;*link;link=&(*link)->DOSRecordNext)if((*link)->VDMState==VDM_READY){
        item->DOSRecordNext=(*link)->DOSRecordNext;free(*link);break;
    }
    *link=item;wake_worker(c);return 0;
}
static NTSTATUS next_dos(pull_msg *q)
{
    PCONSOLERECORD c=find_console(q->ConsoleHandle,q->iTask);
    if(!c || request.thread->Process->SequenceNumber!=c->SequenceNumber)return STATUS_INVALID_PARAMETER;
    if(!c->hConsole)c->hConsole=q->ConsoleHandle;
    PDOSRECORD ready=NULL,busy=NULL;
    for(PDOSRECORD item=c->DOSRecord;item;item=item->DOSRecordNext){
        switch(item->VDMState){
        case VDM_BUSY:busy=item;break;
        case VDM_TO_TAKE_A_COMMAND:if(!ready)ready=item;break;
        }
    }
    ULONG skip=ASKING_FOR_FIRST_COMMAND|ASKING_FOR_SECOND_TIME|ASKING_FOR_PIF|NO_PARENT_TO_WAKE;
    if(busy && !(q->VDMState&skip)){
        busy->VDMState=VDM_HAS_RETURNED_ERROR_CODE;busy->ErrorCode=q->ExitCode;
        if(busy->hWaitForParent)SetEvent(busy->hWaitForParent);
    }
    if(ready){
        LONG rc=deliver(q,&ready->lpVDMInfo,FALSE);
        if(!rc && !ready->lpVDMInfo){
            ready->VDMState=VDM_BUSY;c->waiting=FALSE;
            q->fComingFromBat=(BOOLEAN)c->bat;
        }
        return rc;
    }
    if(c->wake && (q->VDMState&RETURN_ON_NO_COMMAND)){c->wake=FALSE;return STATUS_NO_MEMORY;}
    LONG rc=c->wait?0:issue_wait(&c->wait,&c->receipt,FALSE);
    if(!rc){q->WaitObjectForVDM=c->receipt;c->waiting=TRUE;}
    return rc;
}
static NTSTATUS identity(BASE_CHECKVDM_MSG *q,HANDLE pid,PSHAREDWOWRECORD key)
{
    PCSR_PROCESS client=server_process(pid);
    if(!client || !OpenNtBaseProcessLogon(client->ProcessHandle,&key->auth))return STATUS_ACCESS_DENIED;
    DWORD bytes;
    WCHAR station[128],desktop[128];
    if(q->Desktop && q->DesktopLen && q->Desktop[0]){
        if(q->Desktop[q->DesktopLen-1] || !MultiByteToWideChar(CP_ACP,0,q->Desktop,-1,key->desktop,260))return STATUS_INVALID_PARAMETER;
        if(wcschr(key->desktop,L'\\'))return 0;
        if(wcslen(key->desktop)>=ARRAYSIZE(desktop))return STATUS_INVALID_PARAMETER;
        wcscpy_s(desktop,ARRAYSIZE(desktop),key->desktop);
    }else if(!GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,desktop,sizeof desktop,&bytes))
        return STATUS_ACCESS_DENIED;
    if(!GetUserObjectInformationW(GetProcessWindowStation(),UOI_NAME,station,sizeof station,&bytes))return STATUS_ACCESS_DENIED;
    return swprintf_s(key->desktop,260,L"%ls\\%ls",station,desktop)>0?0:STATUS_INVALID_PARAMETER;
}
static PSHAREDWOWRECORD desktop_for(PSHAREDWOWRECORD key)
{
    for(PSHAREDWOWRECORD s=desktops;s;s=s->next)
        if(!_wcsicmp(key->desktop,s->desktop) && !memcmp(&key->auth,&s->auth,sizeof key->auth))return s;
    return NULL;
}
NTSTATUS BaseSrvFindSharedWow(PBASE_CHECKVDM_MSG q,HANDLE pid,PSHAREDWOWRECORD *result)
{
    SHAREDWOWRECORD key;
    LONG status=identity(q,pid,&key);
    if(!status)*result=desktop_for(&key);
    return status;
}
static NTSTATUS queue_wow(BASE_CHECKVDM_MSG *q,PVDMINFO payload)
{
    SHAREDWOWRECORD key={0};
    LONG rc=identity(q,request.thread->ClientId.UniqueProcess,&key);
    if(rc)return rc;
    if(!request.interactive || memcmp(&key.auth,&request.interactive->luid,sizeof key.auth))return STATUS_ACCESS_DENIED;
    PSHAREDWOWRECORD s=desktop_for(&key);
    if(s && !s->exec)return STATUS_DEVICE_NOT_READY;
    PWOWRECORD item=calloc(1,sizeof *item);
    if(!item)return STATUS_NO_MEMORY;
    if(s){
        rc=issue_wait(&item->hWaitForParent,&item->hWaitForParentServer,TRUE);
        if(!rc && !PostMessageW(s->exec,WM_USER,0,0)){
            cancel_wait(&item->hWaitForParent,&item->hWaitForParentServer);rc=STATUS_INVALID_HANDLE;
        }
        if(rc){free(item);return rc;}
        q->VDMState=VDM_PRESENT_AND_READY;q->WaitObjectForParent=item->hWaitForParentServer;
    }else{
        s=malloc(sizeof *s);
        if(!s){free(item);return STATUS_NO_MEMORY;}
        *s=key;s->next=desktops;desktops=s;
        q->VDMState=VDM_NOT_PRESENT;
    }
    do{item->iTask=(USHORT)InterlockedIncrement(&serial);}while(!item->iTask || task_session(item->iTask));
    item->lpVDMInfo=payload;q->iTask=item->iTask;
    *task_link(s,0)=item;return 0;
}
static NTSTATUS next_wow(pull_msg *q)
{
    PSHAREDWOWRECORD s=caller_wow(q->ConsoleHandle);
    if(!s)return STATUS_INVALID_HANDLE;
    PWOWRECORD task=s->pWOWRecord;
    while(task && (task->fDispatched || (q->iTask && q->iTask!=task->iTask)))task=task->WOWRecordNext;
    if(!task){
        q->CmdLen=q->AppLen=q->CurDirectoryLen=q->PifLen=0;
        q->EnvLen=q->TitleLen=q->ReservedLen=q->DesktopLen=0;
        return STATUS_SUCCESS;
    }
    q->iTask=task->iTask;
    NTSTATUS rc=deliver(q,&task->lpVDMInfo,TRUE);
    task->fDispatched=task->lpVDMInfo==NULL;
    return rc;
}

static NTSTATUS update_entry(BASE_UPDATE_VDM_ENTRY_MSG *q)
{
    BOOL undo=q->EntryIndex==UPDATE_VDM_UNDO_CREATION;
    if(!undo && q->EntryIndex!=UPDATE_VDM_PROCESS_HANDLE)return STATUS_INVALID_PARAMETER;
    if(q->BinaryType==BINARY_TYPE_WIN16){
        PSHAREDWOWRECORD s=task_session(q->iTask);
        if(!s)return STATUS_INVALID_PARAMETER;
        PWOWRECORD *link=task_link(s,q->iTask),task=*link;
        if(undo){
            drop_task(link);
            if(!s->pWOWRecord)drop_session(s);
            return STATUS_SUCCESS;
        }
        if(task->hWaitForParent)return STATUS_INVALID_PARAMETER;
        LONG rc=issue_wait(&task->hWaitForParent,&task->hWaitForParentServer,TRUE);
        q->WaitObjectForParent=task->hWaitForParentServer;return rc;
    }
    PCONSOLERECORD c=find_console(q->ConsoleHandle,q->iTask);
    if(!c)return STATUS_INVALID_PARAMETER;
    if(undo){drop_console(c);return STATUS_SUCCESS;}
    PDOSRECORD head=c->DOSRecord;
    if(!head || !head->lpVDMInfo)return STATUS_INVALID_PARAMETER;
    if(c->task)return server_redirect(head->lpVDMInfo,FALSE);
    return attach_parent(head,FALSE,&q->WaitObjectForParent);
}
static NTSTATUS exit_task(BASE_EXIT_VDM_MSG *q)
{
    if(!q->iWowTask){
        PCONSOLERECORD c=find_console(q->ConsoleHandle,0);
        if(!c || c->SequenceNumber!=request.thread->Process->SequenceNumber)return STATUS_INVALID_PARAMETER;
        q->WaitObjectForVDM=c->receipt;drop_console(c);
    }else{
        PSHAREDWOWRECORD s=caller_wow(q->ConsoleHandle);
        if(!s)return STATUS_NOT_FOUND;
        if(q->iWowTask==MAXDWORD)drop_session(s);
        else{
            PWOWRECORD *link=task_link(s,q->iWowTask);
            if(!*link)return STATUS_NOT_FOUND;
            drop_task(link);
        }
    }
    return STATUS_SUCCESS;
}

#define API(name) NTSTATUS BaseSrv##name(PCSR_API_MSG m,CSR_REPLY_STATUS *reply)
static CRITICAL_SECTION *enter_queue(BOOL wow)
{
    CRITICAL_SECTION *lock=wow?&BaseSrvWOWCriticalSection:&BaseSrvDOSCriticalSection;
    EnterCriticalSection(lock);return lock;
}
static NTSTATUS unlock_queue(CRITICAL_SECTION *lock,NTSTATUS rc){LeaveCriticalSection(lock);return rc;}
API(CheckVDM)
{
    (void)reply;
    BASE_CHECKVDM_MSG *q=&m->u.CheckVDM;
    PVDMINFO v=snapshot(q);
    if(!v)return STATUS_NO_MEMORY;
    BOOL wow=q->BinaryType==BINARY_TYPE_WIN16;
    CRITICAL_SECTION *lock=enter_queue(wow);
    LONG rc=wow?queue_wow(q,v):queue_dos(q,v);
    if(rc)free(v);
    return unlock_queue(lock,rc);
}
API(GetNextVDMCommand)
{
    (void)reply;
    pull_msg *q=&m->u.GetNextVDMCommand;
    BOOL wow=q->VDMState&ASKING_FOR_WOW_BINARY;
    CRITICAL_SECTION *lock=enter_queue(wow);
    return unlock_queue(lock,wow?next_wow(q):next_dos(q));
}
API(UpdateVDMEntry)
{
    (void)reply;
    CRITICAL_SECTION *lock=enter_queue(m->u.UpdateVDMEntry.BinaryType==BINARY_TYPE_WIN16);
    return unlock_queue(lock,update_entry(&m->u.UpdateVDMEntry));
}
API(ExitVDM)
{
    (void)reply;
    CRITICAL_SECTION *lock=enter_queue(m->u.ExitVDM.iWowTask!=0);
    return unlock_queue(lock,exit_task(&m->u.ExitVDM));
}
API(RegisterWowExec)
{
    (void)reply;
    CRITICAL_SECTION *lock=enter_queue(TRUE);
    PSHAREDWOWRECORD s=caller_wow(m->u.RegisterWowExec.ConsoleHandle);
    HWND window=m->u.RegisterWowExec.hwndWowExec;
    if(!s)return unlock_queue(lock,STATUS_INVALID_HANDLE);
    if(window)s->exec=window;
    else if(!s->pWOWRecord)drop_session(s);
    else return unlock_queue(lock,STATUS_MORE_PROCESSING_REQUIRED);
    return unlock_queue(lock,STATUS_SUCCESS);
}
API(GetVDMExitCode)
{
    (void)reply;
    BASE_GET_VDM_EXIT_CODE_MSG *q=&m->u.GetVDMExitCode;
    CRITICAL_SECTION *lock=enter_queue(FALSE);
    PCONSOLERECORD c=find_console(q->ConsoleHandle,0);
    q->ExitCode=0;
    if(c){
        PDOSRECORD *link=&c->DOSRecord;
        while(*link && (*link)->hWaitForParentServer!=q->hParent)link=&(*link)->DOSRecordNext;
        PDOSRECORD d=*link;
        if(d && d->VDMState==VDM_HAS_RETURNED_ERROR_CODE){
            q->ExitCode=d->ErrorCode;
            if(d->hWaitForParent)CloseHandle(d->hWaitForParent);
            if(c->DOSRecord==d)*d=(DOSRECORD){.DOSRecordNext=d->DOSRecordNext,.VDMState=VDM_READY};
            else {*link=d->DOSRecordNext;free(d);}
        }else if(d)q->ExitCode=STILL_ACTIVE;
    }
    return unlock_queue(lock,0);
}
API(SetReenterCount)
{
    (void)reply;
    CRITICAL_SECTION *lock=enter_queue(FALSE);
    PCONSOLERECORD c=find_console(m->u.SetReenterCount.ConsoleHandle,0);
    if(!c)return unlock_queue(lock,STATUS_INVALID_HANDLE);
    if(m->u.SetReenterCount.fIncDec==INCREMENT_REENTER_COUNT)++c->nReEntrancy;
    else if(c->nReEntrancy){--c->nReEntrancy;c->wake=TRUE;wake_worker(c);}
    return unlock_queue(lock,TRUE);
}
API(IsFirstVDM)
{
    (void)reply;
    m->u.IsFirstVDM.FirstVDM=(ULONG)InterlockedExchange(&first_call,FALSE);
    return STATUS_SUCCESS;
}
API(BatNotification)
{
    (void)reply;
    PCONSOLERECORD c=find_console(m->u.BatNotification.ConsoleHandle,0);
    if(!c)return STATUS_INVALID_HANDLE;
    c->bat=!!m->u.BatNotification.fBeginEnd;
    return STATUS_SUCCESS;
}
static NTSTATUS exchange_dirs(BASE_GET_SET_VDM_CUR_DIRS_MSG *q,BOOL store)
{
    PCONSOLERECORD c=find_console(q->ConsoleHandle,0);
    if(!c)return STATUS_INVALID_HANDLE;
    ULONG bytes=q->cchCurDirs;
    PSTR replacement=NULL;
    if(store){
        replacement=malloc(bytes);
        if(!replacement)return STATUS_NO_MEMORY;
        if(bytes)memcpy(replacement,q->lpszzCurDirs,bytes);
    }else{
        q->cchCurDirs=c->cchCurDirs;
        if(bytes<q->cchCurDirs)return STATUS_INVALID_PARAMETER;
        if(q->cchCurDirs)memcpy(q->lpszzCurDirs,c->lpszzCurDirs,q->cchCurDirs);
    }
    free(c->lpszzCurDirs);
    c->lpszzCurDirs=replacement;c->cchCurDirs=store?bytes:0;
    return STATUS_SUCCESS;
}
API(SetVDMCurDirs){(void)reply;return exchange_dirs(&m->u.GetSetVDMCurDirs,TRUE);}
API(GetVDMCurDirs){(void)reply;return exchange_dirs(&m->u.GetSetVDMCurDirs,FALSE);}
