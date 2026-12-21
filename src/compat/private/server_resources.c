#include "server.h"
__declspec(thread) server_context request;
#define BIND(t,name,field) t OpenNtBaseBind##name(t value){t old=request.field;request.field=value;return old;}
BIND(PCSR_THREAD,ServerRequestThread,thread)
BIND(const void *,ServerRequestMessage,message)
BIND(Reg *,ProcessRegistry,registry)
BIND(const OPENNT_BASE_RESOURCE_BINDING *,Resources,resources)
BIND(const OPENNT_BASE_INTERACTIVE_SCOPE *,InteractiveScope,interactive)
PCSR_THREAD OpenNtBaseServerRequestThread(void){return request.thread;}
BOOL OpenNtBaseInitializeInteractiveScope(OPENNT_BASE_INTERACTIVE_SCOPE *s)
{
    TOKEN_STATISTICS stats; DWORD bytes; HANDLE token;
    if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token))return FALSE;
    BOOL ok=GetTokenInformation(token,TokenStatistics,&stats,sizeof(stats),&bytes);
    CloseHandle(token);if(ok)s->luid=stats.AuthenticationId;return ok;
}
static BOOL retain(HANDLE h,HANDLE *out)
{
    return DuplicateHandle(GetCurrentProcess(),h,GetCurrentProcess(),out,0,FALSE,DUPLICATE_SAME_ACCESS);
}
const OPENNT_BASE_PROCESS_PROVIDER BaseProcessProvider={retain};
BOOL OpenNtBaseInitializeProcessRegistry(Reg *r,const OPENNT_BASE_PROCESS_PROVIDER *p)
{
    r->provider=p;r->next=0;InitializeListHead(&r->list);
    return InitializeCriticalSectionEx(&r->lock,0,0);
}
BOOL OpenNtBaseProcessRegistryIsEmpty(Reg *r)
{
    EnterCriticalSection(&r->lock);BOOL ok=IsListEmpty(&r->list);LeaveCriticalSection(&r->lock);return ok;
}
BOOL OpenNtBaseDestroyProcessRegistry(Reg *r)
{
    if(!OpenNtBaseProcessRegistryIsEmpty(r)){SetLastError(ERROR_BUSY);return FALSE;}
    DeleteCriticalSection(&r->lock);return TRUE;
}
static PCSR_PROCESS lookup(Reg *r,DWORD pid)
{
    for(LIST_ENTRY *p=r->list.Flink;p!=&r->list;p=p->Flink){
        PCSR_PROCESS e=CONTAINING_RECORD(p,CSR_PROCESS,link);
        if(HandleToULong(e->ClientId.UniqueProcess)==pid)return e;
    }
    return NULL;
}
PCSR_PROCESS server_process(HANDLE pid){return request.registry?lookup(request.registry,HandleToULong(pid)):NULL;}
BOOL OpenNtBaseRegisterProcess(Reg *r,PCSR_PROCESS p,HANDLE h)
{
    DWORD pid=GetProcessId(h); BOOL ok=FALSE;
    if(!pid)return FALSE;
    EnterCriticalSection(&r->lock);
    if(lookup(r,pid))SetLastError(ERROR_ALREADY_EXISTS);
    else if(r->next==MAXDWORD)SetLastError(ERROR_ARITHMETIC_OVERFLOW);
    else if(r->provider->retain(h,&p->ProcessHandle)){
        p->ClientId.UniqueProcess=ULongToHandle(pid);p->SequenceNumber=++r->next;
        InsertTailList(&r->list,&p->link);ok=TRUE;
    }
    LeaveCriticalSection(&r->lock);return ok;
}
BOOL OpenNtBaseRemoveProcess(Reg *r,PCSR_PROCESS p)
{
    BOOL ok=FALSE; EnterCriticalSection(&r->lock);
    if(lookup(r,HandleToULong(p->ClientId.UniqueProcess))!=p)SetLastError(ERROR_NOT_FOUND);
    else {RemoveEntryList(&p->link);CloseHandle(p->ProcessHandle);p->ProcessHandle=NULL;ok=TRUE;}
    LeaveCriticalSection(&r->lock);return ok;
}
BOOL OpenNtBaseRetainRegisteredProcess(Reg *r,DWORD pid,DWORD generation,HANDLE *out)
{
    if(!out || !pid || !generation){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    *out=NULL;
    BOOL ok=FALSE; EnterCriticalSection(&r->lock);
    PCSR_PROCESS p=lookup(r,pid);
    if(!p)SetLastError(ERROR_NOT_FOUND);
    else if(generation!=p->SequenceNumber)SetLastError(ERROR_ACCESS_DENIED);
    else if(WaitForSingleObject(p->ProcessHandle,0)!=WAIT_TIMEOUT)SetLastError(ERROR_PROCESS_ABORTED);
    else ok=r->provider->retain(p->ProcessHandle,out);
    LeaveCriticalSection(&r->lock);return ok;
}
typedef struct {LIST_ENTRY link;DWORD role,id;HANDLE object;} receipt;
typedef broker_vdm_receipts table;
DWORD broker_vdm_receipts_initialize(table *t,DWORD gen)
{
    if(!gen)return ERROR_INVALID_PARAMETER;
    InitializeListHead(&t->list); t->generation=gen;t->issued=0;return 0;
}
static DWORD issue(table *t,DWORD role,HANDLE h,DWORD *count,uint32_t *id)
{
    DWORD mode;
    BOOL stream=role<=BROKER_VDM_STDERR;
    *id=0;
    if(!role || role>BROKER_VDM_WORKER_WAIT || !t->generation)return ERROR_INVALID_PARAMETER;
    /* Scoped waits use the high bit. Leave bit zero available for wait tags. */
    if(*count>=(stream?0x7fffffffu:0x7ffffffeu))return ERROR_ARITHMETIC_OVERFLOW;
    if(!h || h==INVALID_HANDLE_VALUE)return ERROR_INVALID_HANDLE;
    if(stream && GetConsoleMode(h,&mode))return ERROR_NOT_SUPPORTED;
    receipt *e=calloc(1,sizeof(*e));if(!e)return ERROR_NOT_ENOUGH_MEMORY;
    if(!DuplicateHandle(GetCurrentProcess(),h,GetCurrentProcess(),&e->object,0,stream,DUPLICATE_SAME_ACCESS)){
        DWORD err=GetLastError();free(e);return err;
    }
    *count+=stream?1:2-(*count&1);
    e->id=*id=*count|(count==&t->issued?0:0x80000000);
    e->role=role;InsertTailList(&t->list,&e->link);return 0;
}
DWORD broker_vdm_receipt_accept(table *t,DWORD role,HANDLE h,uint32_t *id)
{return issue(t,role,h,&t->issued,id);}
static DWORD acquire(table *t,DWORD gen,DWORD id,DWORD role,HANDLE *out,BOOL take)
{
    if(out)*out=NULL;
    if(!gen || gen!=t->generation)return ERROR_ACCESS_DENIED;
    for(LIST_ENTRY *l=t->list.Flink;l!=&t->list;l=l->Flink){
        receipt *e=CONTAINING_RECORD(l,receipt,link);
        if(e->id!=id)continue;
        if(role && e->role!=role && (e->role>BROKER_VDM_STDERR || role>BROKER_VDM_STDERR))
            return ERROR_ACCESS_DENIED;
        if(out)*out=e->object;else CloseHandle(e->object);
        if(take){RemoveEntryList(l);free(e);}
        return 0;
    }
    return !role && id && id<=t->issued?0:ERROR_NOT_FOUND;
}
DWORD broker_vdm_receipt_resolve(table *t,DWORD g,DWORD id,DWORD role,HANDLE *out)
{return !role || !out?ERROR_INVALID_PARAMETER:acquire(t,g,id,role,out,FALSE);}
DWORD broker_vdm_receipt_take(table *t,DWORD g,DWORD id,DWORD role,HANDLE *out)
{return !role || !out?ERROR_INVALID_PARAMETER:acquire(t,g,id,role,out,TRUE);}
DWORD broker_vdm_receipt_revoke(table *t,DWORD g,DWORD id)
{return acquire(t,g,id,0,NULL,TRUE);}
void broker_vdm_receipts_drain(table *t)
{
    t->generation=0;
    while(!IsListEmpty(&t->list)){
        receipt *e=CONTAINING_RECORD(RemoveHeadList(&t->list),receipt,link);
        CloseHandle(e->object);free(e);
    }
}
void OpenNtBaseInitializeResourceScope(OPENNT_BASE_RESOURCE_SCOPE *s,HANDLE owner,table *t,DWORD g,DWORD role,DWORD *next)
{
    *s=(OPENNT_BASE_RESOURCE_SCOPE){.binding={s},.owner=owner,.streams=t,.generation=g,.role=role,.next=next};
}
NTSTATUS OpenNtBaseDeliverScopedWait(OPENNT_BASE_RESOURCE_SCOPE *s,HANDLE h,uint32_t *out)
{
    if(!s->next || s->generation!=s->streams->generation)return STATUS_INVALID_HANDLE;
    return issue(s->streams,s->role,h,s->next,out)?STATUS_NO_MEMORY:STATUS_SUCCESS;
}
NTSTATUS server_redirect(PVDMINFO v,BOOL resident)
{
    OPENNT_BASE_RESOURCE_SCOPE *s=request.resources->scope;
    OPENNT_BASE_RECEIPT_ROUTE target=resident?s->resident:s->reservation;
    HANDLE old[]={v->StdIn,v->StdOut,v->StdErr},sent[3]={0};
    if(!(old[0] || old[1] || old[2]))return STATUS_SUCCESS;
    if(!target.table)return STATUS_INVALID_HANDLE;
    EnterCriticalSection(target.lock);
    for(int i=0;i<3;i++)if(old[i]){
        int j; HANDLE h;uint32_t id;
        for(j=0;j<i;j++)if(old[i]==old[j])break;
        if(j<i)sent[i]=sent[j];
        else if(broker_vdm_receipt_resolve(s->streams,s->generation,HandleToULong(old[i]),BROKER_VDM_STDIN+i,&h) ||
                broker_vdm_receipt_accept(target.table,BROKER_VDM_STDIN,h,&id)){
            for(j=0;j<i;j++)if(sent[j]&&(!j||sent[j]!=sent[j-1]))
                broker_vdm_receipt_revoke(target.table,target.table->generation,HandleToULong(sent[j]));
            LeaveCriticalSection(target.lock);return STATUS_INVALID_HANDLE;
        }else sent[i]=ULongToHandle(id);
    }
    LeaveCriticalSection(target.lock);
    v->StdIn=sent[0];v->StdOut=sent[1];v->StdErr=sent[2];return STATUS_SUCCESS;
}
