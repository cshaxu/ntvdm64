/* Observations only decorate live tasks. Execution and result ownership stay
 * with the workers. All accesses except the event-only callback are serialized. */
#include <service_internal.h>
#include "lib-win32/process-image/native_image.h"
#include "lib-win32/process-observation/observation.h"
#include <wchar.h>
#include <stdlib.h>

typedef OPENNT_BASE_SERVICE Service;
typedef struct {
    LIST_ENTRY link;
    HANDLE process,wait;
    DWORD generation;
    uint64_t occurrence,direct;
    common_task_trace_node row;
} Fact;
#define FACTS(f,s) for(LIST_ENTRY *it=(s)->observations.Flink,*next;it!=&(s)->observations && (next=it->Flink);it=next) \
    for(Fact *f=CONTAINING_RECORD(it,Fact,link);f;f=NULL)

static Fact *process_fact(Service *s,HANDLE process)
{
    FACTS(f,s) if(f->process && s->compare_handles(f->process,process))return f;
    return NULL;
}
static VOID CALLBACK notify(void *event,BOOLEAN timeout)
{
    if(!timeout)SetEvent(event);
}
static void discard(Service *s,Fact *f)
{
    RemoveEntryList(&f->link);
    --s->observation_count;
    if(f->wait && !UnregisterWaitEx(f->wait,INVALID_HANDLE_VALUE))
        RaiseFailFastException(NULL,NULL,0);
    if(f->process)CloseHandle(f->process);
    free(f);
}
void service_observation_stop(Service *s)
{
    FACTS(f,s) discard(s,f);
}
void service_observation_prune(Service *s)
{
    FACTS(f,s) {
        if(!f->process || WaitForSingleObject(f->process,0)!=WAIT_OBJECT_0)continue;
        if(f->row.task) {
            OPENNT_BASE_CONNECTION *c=service_connection_by_generation(s,f->generation);
            if(c)for(LIST_ENTRY *p=c->win32records.Flink;p!=&c->win32records;p=p->Flink) {
                OPENNT_BASE_WIN32RECORD *r=CONTAINING_RECORD(p,OPENNT_BASE_WIN32RECORD,link);
                if(r->request==f->row.task && r->worker_generation==f->generation)
                    r->observation_exited=TRUE;
            }
        }
        discard(s,f);
    }
}
void service_observation_dos_forget(Service *s,DWORD generation,uint64_t identity)
{
    FACTS(f,s) if(!f->process && f->generation==generation && f->row.node==identity &&
        f->row.relation==TASK_TRACE_DIRECT) {discard(s,f);return;}
}
void service_observation_dos_retire(Service *s,DWORD generation)
{
    FACTS(f,s) if(!f->process && f->generation==generation)discard(s,f);
}

static DWORD reserve_fact(Service *s,DWORD generation,Fact **out)
{
    if(s->observation_count>=SERVICE_OBSERVATION_MAX || s->next_observation==UINT32_MAX)
        return ERROR_NOT_ENOUGH_QUOTA;
    unsigned count=0;
    FACTS(f,s) if(f->generation==generation && ++count>=TASK_TRACE_MAX_NODES)
        return ERROR_NOT_ENOUGH_QUOTA;
    Fact *node=calloc(1,sizeof(*node));
    if(!node)return ERROR_NOT_ENOUGH_MEMORY;
    node->generation=generation;
    node->row.entered_order=++s->next_observation;
    node->row.node=(UINT64_C(1)<<32)|node->row.entered_order;
    ++s->observation_count;
    InsertTailList(&s->observations,&node->link);
    *out=node;
    return 0;
}
static DWORD native_fact(Service *s,DWORD generation,HANDLE target,DWORD request,
    uint64_t parent,DWORD flags,uint64_t *id)
{
    Fact *f;
    DWORD error=reserve_fact(s,generation,&f);
    if(error)return error;
    HANDLE retained;
    if(!win32_process_observation_retain(target,&retained)) {
        error=GetLastError();
        discard(s,f);
        return error;
    }
    f->process=retained;
    if(!RegisterWaitForSingleObject(&f->wait,retained,notify,s->frontend_lifetime_changed,
        INFINITE,WT_EXECUTEONLYONCE)) {
        error=GetLastError();
        f->wait=NULL;
        discard(s,f);
        return error;
    }
    common_task_trace_node *r=&f->row;
    DWORD machine,subsystem,n=ARRAYSIZE(r->image);
    r->parent=parent;
    r->task=request;
    r->relation=request ? TASK_TRACE_DIRECT : TASK_TRACE_OBSERVED;
    r->source=request ? TASK_TRACE_SOURCE_RECORD : TASK_TRACE_SOURCE_HOOK;
    r->process_id=GetProcessId(f->process);
    r->created_filetime=win32_process_observation_created(f->process);
    if(flags&CREATE_SUSPENDED)r->flags|=TASK_TRACE_REQUESTED_SUSPENDED;
    error=win32_native_process_image(f->process,&machine,&subsystem);
    r->state=error ? TASK_TRACE_UNCERTAIN : TASK_TRACE_LIVE;
    r->kind=error ? UINT32_MAX : machine==IMAGE_FILE_MACHINE_AMD64 ? MANAGEMENT_KIND_WIN64 : MANAGEMENT_KIND_WIN32;
    if(!QueryFullProcessImageNameW(f->process,0,r->image,&n))lstrcpyW(r->image,L"<UNKNOWN>");
    *id=r->node;
    return 0;
}
void service_observation_bind(Service *s,DWORD generation,DWORD request,HANDLE target)
{
    uint64_t unused;
    service_observation_prune(s);
    if(!process_fact(s,target))native_fact(s,generation,target,request,0,0,&unused);
}
DWORD OpenNtBaseServiceObserveNativeCreation(Service *s,HANDLE reporter,HANDLE child,DWORD flags,uint64_t *id)
{
    if(!id)return ERROR_INVALID_PARAMETER;
    *id=0;
    if(!s || !reporter || !child)return ERROR_INVALID_PARAMETER;
    ULONG_PTR pid;
    DWORD error=win32_process_observation_parent(child,&pid);
    if(error)return error;
    if(pid!=GetProcessId(reporter))return ERROR_NOT_SUPPORTED;
    EnterCriticalSection(&s->lock);
    service_observation_prune(s);
    Fact *parent=process_fact(s,reporter);
    error=ERROR_ACCESS_DENIED;
    if(parent && service_find_worker_watch(s,parent->generation)) {
        Fact *existing=process_fact(s,child);
        if(!existing) {
            error=native_fact(s,parent->generation,child,0,parent->row.node,flags,id);
            if(error==ERROR_NOT_ENOUGH_QUOTA)parent->row.flags|=TASK_TRACE_TRUNCATED;
        } else if(existing->generation==parent->generation && existing->row.parent==parent->row.node) {
            *id=existing->row.node;
            error=0;
        }
    }
    LeaveCriticalSection(&s->lock);
    return error;
}

uint64_t service_observation_direct_id(Service *s,DWORD generation,DWORD request)
{
    FACTS(f,s) if(f->process && f->generation==generation && f->row.task==request &&
        f->row.state!=TASK_TRACE_EXITED)return f->row.node;
    return 0;
}
void service_observation_copy(Service *s,DWORD generation,common_task_trace_node *rows,
    uint32_t *count,uint32_t *coverage)
{
    uint32_t direct=*count;
    FACTS(f,s) {
        if(f->generation!=generation)continue;
        common_task_trace_node *r=&f->row;
        *coverage|=r->flags&TASK_TRACE_TRUNCATED;
        uint32_t i=0;
        if(r->relation==TASK_TRACE_DIRECT)while(i<direct && rows[i].node!=r->node)++i;
        else i=direct;
        if(i<direct) {
            rows[i].state=r->state;
            rows[i].flags|=r->flags;
            rows[i].dos_psp=r->dos_psp;
            rows[i].entered_order=r->entered_order;
            rows[i].created_filetime=r->created_filetime;
        } else if(*count<TASK_TRACE_MAX_NODES)rows[(*count)++]=*r;
        else *coverage|=TASK_TRACE_TRUNCATED;
    }
}

static DWORD dos_fact(Service *s,DWORD generation,uint64_t direct,DWORD task,PCWSTR image,
    BOOL admitted,Fact **out)
{
    DWORD error=reserve_fact(s,generation,out);
    if(error)return error;
    (*out)->direct=direct;
    common_task_trace_node *r=&(*out)->row;
    if(admitted)r->node=direct;
    r->relation=admitted ? TASK_TRACE_DIRECT : TASK_TRACE_OBSERVED;
    r->source=admitted ? TASK_TRACE_SOURCE_RECORD : TASK_TRACE_SOURCE_DOS;
    r->kind=MANAGEMENT_KIND_DOS;
    r->task=task;
    r->state=TASK_TRACE_UNCERTAIN;
    lstrcpynW(r->image,image && *image ? image : L"<UNKNOWN>",ARRAYSIZE(r->image));
    return 0;
}
DWORD service_observation_dos_bind(Service *s,DWORD generation,uint64_t id,DWORD task,PCWSTR image)
{
    if(!id)return ERROR_INVALID_PARAMETER;
    FACTS(f,s) if(f->generation==generation && f->row.node==id)
        return f->row.kind==MANAGEMENT_KIND_DOS ? 0 : ERROR_INVALID_DATA;
    Fact *created;
    return dos_fact(s,generation,id,task,image,TRUE,&created);
}
static DWORD record_dos(OPENNT_BASE_WORKER_WATCH *watch,Service *s,DWORD gen,
    const common_dos_observation *e,BOOL gap)
{
    Fact *root=NULL,*node=NULL,*parent=NULL;
    FACTS(f,s) {
        if(f->generation!=gen)continue;
        if(!f->process && f->row.node==e->direct && f->row.relation==TASK_TRACE_DIRECT)root=f;
        if(f->occurrence && f->occurrence==e->occurrence)node=f;
        if(f->occurrence && f->occurrence==e->parent)parent=f;
        if(gap || e->event==DOS_OBSERVATION_GAP)f->row.flags|=TASK_TRACE_GAP_OBSERVATION;
    }
    if(e->event==DOS_OBSERVATION_GAP)return 0;
    if(node) {
        if(node->direct!=e->direct)return root ? ERROR_INVALID_DATA : ERROR_NOT_FOUND;
        if(node->row.dos_psp!=e->psp)return ERROR_INVALID_DATA;
        if(e->event==DOS_OBSERVATION_EXIT) {
            if(node==root)for(LIST_ENTRY *p=watch->management_labels.Flink;p!=&watch->management_labels;p=p->Flink) {
                OPENNT_BASE_MANAGEMENT_LABEL *l=CONTAINING_RECORD(p,OPENNT_BASE_MANAGEMENT_LABEL,link);
                if(l->identity==e->direct)l->observation_exited=TRUE;
            }
            discard(s,node);
        }
        return 0;
    }
    if(e->event==DOS_OBSERVATION_EXIT || e->occurrence<=watch->last_dos_occurrence)return 0;
    if(!root)return ERROR_NOT_FOUND;
    if(e->parent && !parent)root->row.flags|=TASK_TRACE_GAP_OBSERVATION;
    if(parent && parent->row.dos_psp!=e->parent_psp)return ERROR_INVALID_DATA;
    if(!root->occurrence)node=root;
    else {
        DWORD error=dos_fact(s,gen,e->direct,e->psp,e->image,FALSE,&node);
        if(error==ERROR_NOT_ENOUGH_QUOTA)root->row.flags|=TASK_TRACE_TRUNCATED;
        if(error)return error;
    }
    watch->last_dos_occurrence=node->occurrence=e->occurrence;
    node->row.dos_psp=e->psp;
    node->row.created_filetime=e->event_filetime;
    node->row.parent=parent ? parent->row.node : 0;
    return 0;
}
DWORD OpenNtBaseServiceObserveDosEvent(OPENNT_BASE_CONNECTION *c,DWORD pid,DWORD gen,
    const common_dos_observation *e,BOOL gap)
{
    if(!c || !e || !OpenNtBaseServicePeer(c,pid,gen))return ERROR_ACCESS_DENIED;
    if(e->flags || e->psp>UINT16_MAX || e->parent_psp>UINT16_MAX ||
        (e->occurrence && e->occurrence==e->parent) || wcsnlen(e->image,260)==260 ||
        (e->event!=DOS_OBSERVATION_GAP && ((!e->occurrence || !e->psp || !e->direct) ||
            (e->event!=DOS_OBSERVATION_ENTER && e->event!=DOS_OBSERVATION_EXIT))))return ERROR_INVALID_DATA;
    Service *s=c->service;
    EnterCriticalSection(&s->lock);
    OPENNT_BASE_WORKER_WATCH *w=service_find_worker_watch(s,gen);
    DWORD error=!w || w->wow || w->kind==OPENNT_BASE_WORKER_NATIVE || !c->process.fVDM ?
        ERROR_ACCESS_DENIED : record_dos(w,s,gen,e,gap);
    LeaveCriticalSection(&s->lock);
    return error;
}

/* Copy parent keys only. Resolve live parents and GUI aliases after unlocking. */
DWORD service_observation_native_tree(Service *s,OPENNT_BASE_WORKER_INFO **rows,uint32_t *count,uint32_t *capacity)
{
    FACTS(f,s) {
        if(!f->process || f->row.state==TASK_TRACE_EXITED)continue;
        common_task_trace_node *r=&f->row;
        OPENNT_BASE_WORKER_INFO item={0};
        item.key=(OPENNT_BASE_MANAGEMENT_KEY){s->management_epoch,MANAGEMENT_NATIVE_TASK,f->generation,r->node};
        if(r->parent) {
            item.parent=item.key;
            item.parent.object=r->parent;
        }
        item.process_id=r->process_id;
        item.kind=r->kind;
        item.task=r->task;
        item.started_filetime=r->created_filetime;
        item.display_state=r->state==TASK_TRACE_UNCERTAIN ? MANAGEMENT_UNKNOWN : MANAGEMENT_BUSY;
        lstrcpynW(item.image,r->image,ARRAYSIZE(item.image));
        DWORD error=service_append_management(rows,count,capacity,&item);
        if(error)return error;
    }
    return 0;
}
