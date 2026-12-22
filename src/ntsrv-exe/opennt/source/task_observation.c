#include <service_internal.h>
#include <stdlib.h>
#include "lib-win32/process-observation/observation.h"
#include "lib-win32/process-image/native_image.h"

/* Exit notification owns no pointers into a fact or completion authority. */
typedef struct {
    LIST_ENTRY link;
    DWORD generation;
    BOOL gui_root,gui_child;
    HANDLE process,wait;
    uint64_t direct, occurrence;
    WORKER_TRACE_NODE row;
} Fact;
#define FACTS(s,i) for(LIST_ENTRY *i=(s)->observations.Flink,*next; i!=&(s)->observations && (next=i->Flink); i=next)
#define FACT(i) CONTAINING_RECORD(i,Fact,link)
static void discard(Service *s,Fact *f)
{
    RemoveEntryList(&f->link);
    if(f->wait)UnregisterWaitEx(f->wait,INVALID_HANDLE_VALUE);
    if(f->process)CloseHandle(f->process);
    free(f);
    s->observation_count--;
}
void service_observation_stop(Service *s)
{
    FACTS(s,i)discard(s,FACT(i));
}
void service_observation_prune(Service *s)
{
    FACTS(s,i){
        Fact *f=FACT(i);
        if(f->process && WaitForSingleObject(f->process,0)==WAIT_OBJECT_0)discard(s,f);
    }
}
static void CALLBACK observed_exit(PVOID event,BOOLEAN timed)
{
    (void)timed;
    SetEvent(event);
}
static Fact *insert_fact(Service *s,DWORD g,uint64_t direct,HANDLE process)
{
    Watch *w=service_find_worker_watch(s,g);
    Fact *f=s->observation_count<SERVICE_OBSERVATION_MAX ? calloc(1,sizeof(*f)) : NULL;
    if(!f || (process && (!win32_process_observation_retain(process,&f->process) ||
        !RegisterWaitForSingleObject(&f->wait,f->process,observed_exit,s->frontend_lifetime_changed,
            INFINITE,WT_EXECUTEONLYONCE)))){
        if(w)w->coverage|=TASK_TRACE_TRUNCATED;
        if(f && f->process)CloseHandle(f->process);
        free(f);
        return NULL;
    }
    f->generation=g;
    f->direct=direct;
    f->row.entered_order=++s->next_observation;
    f->row.node=(1ULL<<48)|f->row.entered_order;
    f->row.source=TASK_TRACE_SOURCE_RECORD;
    f->row.relation=TASK_TRACE_DIRECT;
    f->row.state=TASK_TRACE_LIVE;
    if(process){
        DWORD machine,subsystem;
        f->row.process_id=GetProcessId(process);
        f->row.created_filetime=win32_process_observation_created(process);
        f->row.kind=!win32_native_process_image(process,&machine,&subsystem) &&
            machine==IMAGE_FILE_MACHINE_AMD64 ? MANAGEMENT_KIND_WIN64 : MANAGEMENT_KIND_WIN32;
        win32_native_process_path(process,f->row.image,ARRAYSIZE(f->row.image));
    }
    InsertTailList(&s->observations,&f->link);
    s->observation_count++;
    return f;
}
void service_observation_bind(Service *s,DWORD g,DWORD request,HANDLE process)
{
    service_observation_prune(s);
    Fact *f=insert_fact(s,g,request,process);
    if(f){
        Peer *worker=service_connection_by_generation(s,g);
        f->gui_root=worker && worker->native_gui_launcher;
        f->row.task=request;
    }
}
uint64_t service_observation_direct_id(Service *s,DWORD g,DWORD request)
{
    FACTS(s,i){
        Fact *f=FACT(i);
        if(f->generation==g && f->process && f->row.task==request)return f->row.node;
    }
    return 0;
}
DWORD OpenNtBaseServiceObserveNativeCreation(Service *s,HANDLE reporter,HANDLE child,DWORD flags,uint64_t *node)
{
    ULONG_PTR pid;
    if(!node)return ERROR_INVALID_PARAMETER;
    *node=0;
    if(!reporter || !child || win32_process_observation_parent(child,&pid) || pid!=GetProcessId(reporter))
        return ERROR_NOT_SUPPORTED;
    EnterCriticalSection(&s->lock);
    service_observation_prune(s);
    Fact *parent=NULL,*found=NULL;
    DWORD error=ERROR_ACCESS_DENIED;
    FACTS(s,i){
        Fact *f=FACT(i);
        if(f->process && s->compare_handles(f->process,reporter))parent=f;
        if(f->process && s->compare_handles(f->process,child))found=f;
    }
    if(parent && (!found || found->row.parent==parent->row.node) &&
        win32_process_observation_created(child)>=parent->row.created_filetime){
        if(!found){
            found=insert_fact(s,parent->generation,parent->direct,child);
            if(found){
                found->gui_child=parent->gui_root;
                found->row.parent=parent->row.node;
                found->row.source=TASK_TRACE_SOURCE_HOOK;
                found->row.relation=TASK_TRACE_OBSERVED;
                if(flags&CREATE_SUSPENDED)found->row.flags=TASK_TRACE_REQUESTED_SUSPENDED;
            }
        }
        if(found)*node=found->row.node;
        error=found ? 0 : ERROR_NOT_ENOUGH_QUOTA;
    }
    LeaveCriticalSection(&s->lock);
    return error;
}
void service_observation_dos_forget(Service *s,DWORD g,uint64_t direct)
{
    FACTS(s,i){
        Fact *f=FACT(i);
        if(!f->process && f->generation==g && (!direct || direct==f->direct))discard(s,f);
    }
}
void service_observation_dos_retire(Service *s,DWORD g)
{
    service_observation_dos_forget(s,g,0);
}
DWORD service_observation_dos_bind(Service *s,DWORD g,uint64_t direct,DWORD task,PCWSTR image)
{
    Fact *f=insert_fact(s,g,direct,NULL);
    if(!f)return ERROR_NOT_ENOUGH_QUOTA;
    f->row.node=direct;
    f->row.task=task;
    wcsncpy_s(f->row.image,ARRAYSIZE(f->row.image),image,_TRUNCATE);
    return 0;
}
static DWORD dos_event(Service *s,Watch *w,DWORD g,const common_dos_observation *e)
{
    Fact *root=NULL,*parent=NULL,*known=NULL;
    if(e->event==DOS_OBSERVATION_GAP){w->coverage|=TASK_TRACE_GAP_OBSERVATION;return 0;}
    if(!e->occurrence || !e->psp || e->psp>65535 ||
       (e->event!=DOS_OBSERVATION_ENTER && e->event!=DOS_OBSERVATION_EXIT))return ERROR_INVALID_DATA;
    FACTS(s,i){
        Fact *f=FACT(i);
        if(f->process || f->generation!=g || f->direct!=e->direct)continue;
        if(f->row.relation==TASK_TRACE_DIRECT)root=f;
        if(f->occurrence==e->occurrence)known=f;
        if(e->parent && f->occurrence==e->parent)parent=f;
    }
    if(!root)return ERROR_NOT_FOUND;
    if(e->event==DOS_OBSERVATION_EXIT){
        if(known && known->row.dos_psp!=e->psp)return ERROR_INVALID_DATA;
        if(known)discard(s,known);
        return 0;
    }
    if(e->occurrence<=w->last_dos_occurrence)return 0;
    if(e->parent && (!parent || parent->row.dos_psp!=e->parent_psp))return ERROR_INVALID_DATA;
    Fact *f=root;
    if(parent || root->occurrence){
        f=insert_fact(s,g,e->direct,NULL);
        if(!f)return ERROR_NOT_ENOUGH_QUOTA;
        f->row.parent=parent ? parent->row.node : e->direct;
        f->row.source=TASK_TRACE_SOURCE_DOS;
        f->row.relation=TASK_TRACE_OBSERVED;
        f->row.state=TASK_TRACE_UNCERTAIN;
        f->row.task=e->psp;
        wcsncpy_s(f->row.image,ARRAYSIZE(f->row.image),e->image,ARRAYSIZE(e->image)-1);
    }
    f->row.dos_psp=e->psp;
    f->row.created_filetime=e->event_filetime;
    w->last_dos_occurrence=f->occurrence=e->occurrence;
    return 0;
}
DWORD OpenNtBaseServiceObserveDosEvent(Peer *c,DWORD pid,DWORD g,const common_dos_observation *e,BOOL gap)
{
    Service *s=c->service;
    EnterCriticalSection(&s->lock);
    Watch *w=service_find_worker_watch(s,g);
    DWORD error=ERROR_ACCESS_DENIED;
    if(OpenNtBaseServicePeer(c,pid,g) && w && !w->wow && w->kind==OPENNT_BASE_WORKER_DOS){
        if(gap)w->coverage|=TASK_TRACE_GAP_OBSERVATION;
        error=dos_event(s,w,g,e);
    }
    LeaveCriticalSection(&s->lock);
    return error;
}
void service_observation_copy(Service *s,DWORD g,WORKER_TRACE_NODE *rows,uint32_t *count,uint32_t *coverage)
{
    service_observation_prune(s);
    FACTS(s,i){
        Fact *f=FACT(i);
        if(f->generation!=g)continue;
        if(*count==TASK_TRACE_MAX_NODES){*coverage|=TASK_TRACE_TRUNCATED;break;}
        rows[(*count)++]=f->row;
    }
}
DWORD service_observation_native_tree(Service *s,DTASKMGR_WORKER **rows,uint32_t *n,uint32_t *cap)
{
    service_observation_prune(s);
    FACTS(s,i){
        Fact *f=FACT(i);
        /* The GUI receipt already projects the direct process under its
         * authenticated worker/request key. Only add hook descendants. */
        if(!f->process || f->gui_root)continue;
        DTASKMGR_WORKER r={0};
        r.key=(DTASKMGR_KEY){s->management_epoch,MANAGEMENT_NATIVE_TASK,f->generation,f->row.node};
        r.kind=f->row.kind;
        r.process_id=f->row.process_id;
        r.started_filetime=f->row.created_filetime;
        r.state=r.display_state=MANAGEMENT_BUSY;
        wcscpy_s(r.image,ARRAYSIZE(r.image),f->row.image);
        for(uint32_t j=0;j<*n;j++){
            DTASKMGR_WORKER *p=*rows+j;
            if((p->key.category==MANAGEMENT_NATIVE_TASK && p->key.object==f->row.parent) ||
               (f->gui_child && p->key.category==MANAGEMENT_GUI_TARGET &&
                p->key.generation==f->generation && p->key.object==f->direct)){
                r.parent=p->key;
                r.depth=p->depth+1;
                break;
            }
        }
        DWORD error=service_append_management(rows,n,cap,&r);
        if(error)return error;
    }
    return 0;
}
