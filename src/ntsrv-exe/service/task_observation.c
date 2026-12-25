#include <service_internal.h>
#include <stdlib.h>
#include "lib-win32/process-observation/observation_interface.h"
#include "lib-win32/process-image/native_image_interface.h"

/* Exit notification owns no pointers into a fact or completion authority. */
typedef struct {
    LIST_ENTRY link;
    DWORD generation;
    BOOL gui_root,gui_child;
    HANDLE process,wait;
    uint64_t direct, occurrence;
    WORKER_TRACE_NODE row;
} ntsrv_exe_fact_t;
#define NTSRV_EXE_FACTS(s,i) for(LIST_ENTRY *i=(s)->observations.Flink,*next; i!=&(s)->observations && (next=i->Flink); i=next)
#define NTSRV_EXE_FACT(i) CONTAINING_RECORD(i,ntsrv_exe_fact_t,link)
static void ntsrv_exe_discard(ntsrv_exe_service_t *s,ntsrv_exe_fact_t *f)
{
    RemoveEntryList(&f->link);
    lib_win32_process_observation_unwatch(f->wait);
    if(f->process)CloseHandle(f->process);
    free(f);
    s->observation_count--;
}
void ntsrv_exe_service_observation_stop(ntsrv_exe_service_t *s)
{
    NTSRV_EXE_FACTS(s,i)ntsrv_exe_discard(s,NTSRV_EXE_FACT(i));
}
void ntsrv_exe_service_observation_prune(ntsrv_exe_service_t *s)
{
    NTSRV_EXE_FACTS(s,i){
        ntsrv_exe_fact_t *f=NTSRV_EXE_FACT(i);
        if(f->process && WaitForSingleObject(f->process,0)==WAIT_OBJECT_0)ntsrv_exe_discard(s,f);
    }
}
static ntsrv_exe_fact_t *ntsrv_exe_insert_fact(ntsrv_exe_service_t *s,DWORD g,uint64_t direct,HANDLE process)
{
    ntsrv_exe_watch_t *w=ntsrv_exe_service_find_worker_watch(s,g);
    ntsrv_exe_fact_t *f=s->observation_count<NTSRV_EXE_SERVICE_OBSERVATION_MAX ? calloc(1,sizeof(*f)) : NULL;
    if(!f || (process && (!lib_win32_process_observation_retain(process,&f->process) ||
        !lib_win32_process_observation_watch(f->process,s->frontend_lifetime_changed,&f->wait)))){
        if(w)w->coverage|=COMMON_PROTOCOL_TASK_TRACE_TRUNCATED;
        if(f && f->process)CloseHandle(f->process);
        free(f);
        return NULL;
    }
    f->generation=g;
    f->direct=direct;
    f->row.entered_order=++s->next_observation;
    f->row.node=(1ULL<<48)|f->row.entered_order;
    f->row.source=COMMON_PROTOCOL_TASK_TRACE_SOURCE_RECORD;
    f->row.relation=COMMON_PROTOCOL_TASK_TRACE_DIRECT;
    f->row.state=COMMON_PROTOCOL_TASK_TRACE_LIVE;
    if(process){
        DWORD machine,subsystem;
        f->row.process_id=GetProcessId(process);
        f->row.created_filetime=lib_win32_process_observation_created(process);
        f->row.kind=!lib_win32_process_image_native_process_image(process,&machine,&subsystem) &&
            machine==IMAGE_FILE_MACHINE_AMD64 ? COMMON_PROTOCOL_MANAGEMENT_KIND_WIN64 : COMMON_PROTOCOL_MANAGEMENT_KIND_WIN32;
        lib_win32_process_image_native_process_path(process,f->row.image,ARRAYSIZE(f->row.image));
    }
    InsertTailList(&s->observations,&f->link);
    s->observation_count++;
    return f;
}
void ntsrv_exe_service_observation_bind(ntsrv_exe_service_t *s,DWORD g,DWORD request,HANDLE process)
{
    ntsrv_exe_service_observation_prune(s);
    ntsrv_exe_fact_t *f=ntsrv_exe_insert_fact(s,g,request,process);
    if(f){
        ntsrv_exe_peer_t *worker=ntsrv_exe_service_connection_by_generation(s,g);
        f->gui_root=worker && worker->native_gui_launcher;
        f->row.task=request;
    }
}
uint64_t ntsrv_exe_service_observation_direct_id(ntsrv_exe_service_t *s,DWORD g,DWORD request)
{
    NTSRV_EXE_FACTS(s,i){
        ntsrv_exe_fact_t *f=NTSRV_EXE_FACT(i);
        if(f->generation==g && f->process && f->row.task==request)return f->row.node;
    }
    return 0;
}
DWORD ntsrv_exe_base_service_observe_native_creation(ntsrv_exe_service_t *s,HANDLE reporter,HANDLE child,DWORD flags)
{
    ULONG_PTR pid;
    if(!reporter || !child || lib_win32_process_observation_parent(child,&pid) || pid!=GetProcessId(reporter))
        return ERROR_NOT_SUPPORTED;
    EnterCriticalSection(&s->lock);
    ntsrv_exe_service_observation_prune(s);
    ntsrv_exe_fact_t *parent=NULL,*found=NULL;
    DWORD error=ERROR_ACCESS_DENIED;
    NTSRV_EXE_FACTS(s,i){
        ntsrv_exe_fact_t *f=NTSRV_EXE_FACT(i);
        if(f->process && s->compare_handles(f->process,reporter))parent=f;
        if(f->process && s->compare_handles(f->process,child))found=f;
    }
    if(parent && (!found || found->row.parent==parent->row.node) &&
        lib_win32_process_observation_created(child)>=parent->row.created_filetime){
        if(!found){
            found=ntsrv_exe_insert_fact(s,parent->generation,parent->direct,child);
            if(found){
                found->gui_child=parent->gui_root;
                found->row.parent=parent->row.node;
                found->row.source=COMMON_PROTOCOL_TASK_TRACE_SOURCE_HOOK;
                found->row.relation=COMMON_PROTOCOL_TASK_TRACE_OBSERVED;
                if(flags&CREATE_SUSPENDED)found->row.flags=COMMON_PROTOCOL_TASK_TRACE_REQUESTED_SUSPENDED;
            }
        }
        error=found ? 0 : ERROR_NOT_ENOUGH_QUOTA;
    }
    LeaveCriticalSection(&s->lock);
    return error;
}
void ntsrv_exe_service_observation_dos_forget(ntsrv_exe_service_t *s,DWORD g,uint64_t direct)
{
    NTSRV_EXE_FACTS(s,i){
        ntsrv_exe_fact_t *f=NTSRV_EXE_FACT(i);
        if(!f->process && f->generation==g && (!direct || direct==f->direct))ntsrv_exe_discard(s,f);
    }
}
void ntsrv_exe_service_observation_dos_retire(ntsrv_exe_service_t *s,DWORD g)
{
    ntsrv_exe_service_observation_dos_forget(s,g,0);
}
DWORD ntsrv_exe_service_observation_dos_bind(ntsrv_exe_service_t *s,DWORD g,uint64_t direct,DWORD task,PCWSTR image)
{
    ntsrv_exe_fact_t *f=ntsrv_exe_insert_fact(s,g,direct,NULL);
    if(!f)return ERROR_NOT_ENOUGH_QUOTA;
    f->row.node=direct;
    f->row.task=task;
    wcsncpy_s(f->row.image,ARRAYSIZE(f->row.image),image,_TRUNCATE);
    return 0;
}
static DWORD ntsrv_exe_dos_event(ntsrv_exe_service_t *s,ntsrv_exe_watch_t *w,DWORD g,const common_dos_observation *e)
{
    ntsrv_exe_fact_t *root=NULL,*parent=NULL,*known=NULL;
    if(e->event==COMMON_PROTOCOL_DOS_OBSERVATION_GAP){w->coverage|=COMMON_PROTOCOL_TASK_TRACE_GAP_OBSERVATION;return 0;}
    if(!e->occurrence || !e->psp || e->psp>65535 ||
       (e->event!=COMMON_PROTOCOL_DOS_OBSERVATION_ENTER && e->event!=COMMON_PROTOCOL_DOS_OBSERVATION_EXIT))return ERROR_INVALID_DATA;
    NTSRV_EXE_FACTS(s,i){
        ntsrv_exe_fact_t *f=NTSRV_EXE_FACT(i);
        if(f->process || f->generation!=g || f->direct!=e->direct)continue;
        if(f->row.relation==COMMON_PROTOCOL_TASK_TRACE_DIRECT)root=f;
        if(f->occurrence==e->occurrence)known=f;
        if(e->parent && f->occurrence==e->parent)parent=f;
    }
    if(!root)return ERROR_NOT_FOUND;
    if(e->event==COMMON_PROTOCOL_DOS_OBSERVATION_EXIT){
        if(known && known->row.dos_psp!=e->psp)return ERROR_INVALID_DATA;
        if(known)ntsrv_exe_discard(s,known);
        return 0;
    }
    if(e->occurrence<=w->last_dos_occurrence)return 0;
    if(e->parent && (!parent || parent->row.dos_psp!=e->parent_psp))return ERROR_INVALID_DATA;
    ntsrv_exe_fact_t *f=root;
    if(parent || root->occurrence){
        f=ntsrv_exe_insert_fact(s,g,e->direct,NULL);
        if(!f)return ERROR_NOT_ENOUGH_QUOTA;
        f->row.parent=parent ? parent->row.node : e->direct;
        f->row.source=COMMON_PROTOCOL_TASK_TRACE_SOURCE_DOS;
        f->row.relation=COMMON_PROTOCOL_TASK_TRACE_OBSERVED;
        f->row.state=COMMON_PROTOCOL_TASK_TRACE_UNCERTAIN;
        f->row.task=e->psp;
        wcsncpy_s(f->row.image,ARRAYSIZE(f->row.image),e->image,ARRAYSIZE(e->image)-1);
    }
    f->row.dos_psp=e->psp;
    f->row.created_filetime=e->event_filetime;
    w->last_dos_occurrence=f->occurrence=e->occurrence;
    return 0;
}
DWORD ntsrv_exe_base_service_observe_dos_event(ntsrv_exe_peer_t *c,DWORD pid,DWORD g,const common_dos_observation *e,BOOL gap)
{
    ntsrv_exe_service_t *s=c->service;
    EnterCriticalSection(&s->lock);
    ntsrv_exe_watch_t *w=ntsrv_exe_service_find_worker_watch(s,g);
    DWORD error=ERROR_ACCESS_DENIED;
    if(ntsrv_exe_base_service_peer(c,pid,g) && w && !w->wow && w->kind==NTSRV_EXE_BASE_WORKER_DOS){
        if(gap)w->coverage|=COMMON_PROTOCOL_TASK_TRACE_GAP_OBSERVATION;
        error=ntsrv_exe_dos_event(s,w,g,e);
    }
    LeaveCriticalSection(&s->lock);
    return error;
}
void ntsrv_exe_service_observation_copy(ntsrv_exe_service_t *s,DWORD g,WORKER_TRACE_NODE *rows,uint32_t *count,uint32_t *coverage)
{
    ntsrv_exe_service_observation_prune(s);
    NTSRV_EXE_FACTS(s,i){
        ntsrv_exe_fact_t *f=NTSRV_EXE_FACT(i);
        if(f->generation!=g)continue;
        if(*count==COMMON_PROTOCOL_TASK_TRACE_MAX_NODES){*coverage|=COMMON_PROTOCOL_TASK_TRACE_TRUNCATED;break;}
        rows[(*count)++]=f->row;
    }
}
DWORD ntsrv_exe_service_observation_native_tree(ntsrv_exe_service_t *s,DTASKMGR_WORKER **rows,uint32_t *n,uint32_t *cap)
{
    ntsrv_exe_service_observation_prune(s);
    NTSRV_EXE_FACTS(s,i){
        ntsrv_exe_fact_t *f=NTSRV_EXE_FACT(i);
        /* The GUI receipt already projects the direct process under its
         * authenticated worker/request key. Only add hook descendants. */
        if(!f->process || f->gui_root)continue;
        DTASKMGR_WORKER r={0};
        r.key=(DTASKMGR_KEY){s->management_epoch,COMMON_PROTOCOL_MANAGEMENT_NATIVE_TASK,f->generation,f->row.node};
        r.kind=f->row.kind;
        r.process_id=f->row.process_id;
        r.started_filetime=f->row.created_filetime;
        r.state=r.display_state=COMMON_PROTOCOL_MANAGEMENT_BUSY;
        wcscpy_s(r.image,ARRAYSIZE(r.image),f->row.image);
        if(f->row.parent)r.parent=(DTASKMGR_KEY){s->management_epoch,
            f->gui_child ? COMMON_PROTOCOL_MANAGEMENT_GUI_TARGET : COMMON_PROTOCOL_MANAGEMENT_NATIVE_TASK,
            f->generation,f->gui_child ? f->direct : f->row.parent};
        DWORD error=ntsrv_exe_service_append_management(rows,n,cap,&r);
        if(error)return error;
    }
    return 0;
}
