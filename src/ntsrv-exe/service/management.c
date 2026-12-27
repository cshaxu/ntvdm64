#include <service_internal.h>
#include <stdlib.h>
#include "lib-win32/process-observation/observation_interface.h"

typedef ntsrv_exe_base_management_label ntsrv_exe_label_t;
typedef ntsrv_exe_frontend_association ntsrv_exe_group_t;
typedef DTASKMGR_WORKER ntsrv_exe_row_t;
typedef DTASKMGR_KEY ntsrv_exe_key_t;
#define NTSRV_EXE_EACH(type,x,list) for(LIST_ENTRY *it_##x=(list).Flink,*next_##x; it_##x && it_##x!=&(list) && \
    (next_##x=it_##x->Flink,(x)=CONTAINING_RECORD(it_##x,type,link),1); it_##x=next_##x)
#define NTSRV_EXE_WATCHES NTSRV_EXE_EACH(ntsrv_exe_watch_t,w,s->worker_watches)
#define NTSRV_EXE_LABELS NTSRV_EXE_EACH(ntsrv_exe_label_t,l,w->management_labels)

static DWORD ntsrv_exe_unlock(ntsrv_exe_service_t *s,DWORD error)
{
    LeaveCriticalSection(&s->lock);
    return error;
}
static void ntsrv_exe_remove_label(ntsrv_exe_watch_t *w,ntsrv_exe_label_t *l)
{
    if(l->record)ntsrv_exe_service_observation_dos_forget(w->service,w->process.SequenceNumber,l->identity);
    RemoveEntryList(&l->link);
    free(l);
}
void ntsrv_exe_service_clear_management_labels(ntsrv_exe_watch_t *w)
{
    ntsrv_exe_label_t *l;
    NTSRV_EXE_LABELS ntsrv_exe_remove_label(w,l);
}
static ntsrv_exe_label_t *ntsrv_exe_label(ntsrv_exe_watch_t *w,PDOSRECORD d,PWOWRECORD wow,ULONG task)
{
    ntsrv_exe_label_t *l;
    NTSRV_EXE_LABELS if(d ? l->record==d : l->task==task)return l;
    l=calloc(1,sizeof(*l));
    if(!l)return NULL;
    l->identity=++w->service->next_management_task;
    l->record=d;
    l->wow_record=wow;
    l->task=task;
    PVDMINFO info=d ? d->lpVDMInfo : wow ? wow->lpVDMInfo : NULL;
    if(!info || !info->AppName || !MultiByteToWideChar(CP_OEMCP,0,info->AppName,
        info->AppLen<259 ? info->AppLen : 259,l->image,259))wcscpy_s(l->image,260,L"<UNKNOWN>");
    InsertTailList(&w->management_labels,&l->link);
    if(d)ntsrv_exe_service_observation_dos_bind(w->service,w->process.SequenceNumber,l->identity,task,l->image);
    return l;
}
/* Labels retain command names past Get. Always rejoin the surviving original
 * records before exposing depth or accepting an operator instruction. */
void ntsrv_exe_service_capture_initial_management_labels(ntsrv_exe_watch_t *w)
{
    DWORD g=w->process.SequenceNumber;
    if(w->wow){
        PSHAREDWOWRECORD wow=BaseSrvFindSharedWowBySequence(g);
        if(wow)for(PWOWRECORD p=wow->pWOWRecord;p;p=p->WOWRecordNext)ntsrv_exe_label(w,NULL,p,p->iTask);
    }else if(w->kind==NTSRV_EXE_BASE_WORKER_DOS){
        PCONSOLERECORD c=DOSHead;
        while(c && c->SequenceNumber!=g)c=c->Next;
        ntsrv_exe_label_t *l;
        NTSRV_EXE_LABELS{
            PDOSRECORD p=c ? c->DOSRecord : NULL;
            while(p && p!=l->record)p=p->DOSRecordNext;
            if(!p || (p->VDMState!=VDM_BUSY && p->VDMState!=VDM_TO_TAKE_A_COMMAND))ntsrv_exe_remove_label(w,l);
        }
        if(c)for(PDOSRECORD p=c->DOSRecord;p;p=p->DOSRecordNext)
            if(p->VDMState==VDM_BUSY || p->VDMState==VDM_TO_TAKE_A_COMMAND)ntsrv_exe_label(w,p,NULL,c->task);
    }
}
void ntsrv_exe_service_capture_checked_management_label(ntsrv_exe_service_t *s,HANDLE console,const BASE_CHECKVDM_MSG *q,HANDLE parent)
{
    (void)parent;
    ntsrv_exe_watch_t *w;
    NTSRV_EXE_WATCHES if(w->console==console || w->wow){
        /* A freshly accepted Check can recycle an address previously seen
         * in this worker. The new receipt identifies exactly that record. */
        if(!w->wow && q->WaitObjectForParent)
            for(PCONSOLERECORD c=DOSHead;c;c=c->Next)if(c->SequenceNumber==w->process.SequenceNumber)
                for(PDOSRECORD d=c->DOSRecord;d;d=d->DOSRecordNext)
                    if(d->hWaitForParentServer==q->WaitObjectForParent){
                        ntsrv_exe_label_t *l;
                        NTSRV_EXE_LABELS if(l->record==d)ntsrv_exe_remove_label(w,l);
                    }
        ntsrv_exe_service_capture_initial_management_labels(w);
    }
}
void ntsrv_exe_service_retire_pending_wow_management_labels(ntsrv_exe_peer_t *c,ULONG task)
{
    ntsrv_exe_watch_t *w=ntsrv_exe_service_find_worker_watch(c->service,c->process.SequenceNumber);
    ntsrv_exe_label_t *l;
    if(w)NTSRV_EXE_LABELS if(!task || task==l->task)ntsrv_exe_remove_label(w,l);
}
uint64_t ntsrv_exe_service_dos_delivery_trace(ntsrv_exe_peer_t *c)
{
    ntsrv_exe_watch_t *w=ntsrv_exe_service_find_worker_watch(c->service,c->process.SequenceNumber);
    if(!w || w->wow)return 0;
    ntsrv_exe_service_capture_initial_management_labels(w);
    ntsrv_exe_label_t *l;
    uint64_t result=0;
    NTSRV_EXE_LABELS if(l->record && l->record->VDMState==VDM_BUSY)result=l->identity;
    return result;
}
static DWORD ntsrv_exe_wow_task(ntsrv_exe_peer_t *c,DWORD pid,DWORD g,ULONG task,uint64_t identity,uint64_t *out,BOOL failed)
{
    if(out)*out=0;
    ntsrv_exe_service_t *s=c->service;
    EnterCriticalSection(&s->lock);
    ntsrv_exe_watch_t *w=ntsrv_exe_service_find_worker_watch(s,g);
    if(!w || !w->wow || !ntsrv_exe_base_service_peer(c,pid,g))return ntsrv_exe_unlock(s,ERROR_ACCESS_DENIED);
    ntsrv_exe_label_t *l;
    if(task){
        l=ntsrv_exe_label(w,NULL,NULL,task);
        if(!l)return ntsrv_exe_unlock(s,ERROR_NOT_ENOUGH_MEMORY);
        if(l->wow_task_bound)return ntsrv_exe_unlock(s,ERROR_ALREADY_EXISTS);
        l->wow_task_bound=TRUE;
        *out=l->identity;
        return ntsrv_exe_unlock(s,0);
    }
    DWORD error=ERROR_NOT_FOUND;
    BOOL pending=FALSE;
    NTSRV_EXE_LABELS if(l->wow_task_bound){
        if(out && !*out && l->wow_task_close_requested && !l->taken){
            *out=l->identity;
            l->taken=TRUE;
            error=0;
        }else if(!out && identity==l->identity){
            l->wow_task_bound=failed;
            l->taken=l->wow_task_close_requested=FALSE;
            error=0;
        }
        if(l->wow_task_close_requested && !l->taken)pending=TRUE;
    }
    if(!pending)ResetEvent(w->wow_task_close);
    return ntsrv_exe_unlock(s,error);
}
DWORD ntsrv_exe_base_service_bind_wow_task(ntsrv_exe_peer_t *c,DWORD pid,DWORD g,ULONG task,USHORT htask,uint64_t *out)
{
    return task && htask ? ntsrv_exe_wow_task(c,pid,g,task,0,out,FALSE) : ERROR_INVALID_PARAMETER;
}
DWORD ntsrv_exe_base_service_retire_wow_task(ntsrv_exe_peer_t *c,DWORD pid,DWORD g,uint64_t identity)
{
    return ntsrv_exe_wow_task(c,pid,g,0,identity,NULL,FALSE);
}
DWORD ntsrv_exe_base_service_take_wow_task_close(ntsrv_exe_peer_t *c,DWORD pid,DWORD g,uint64_t *out)
{
    return ntsrv_exe_wow_task(c,pid,g,0,0,out,FALSE);
}
DWORD ntsrv_exe_base_service_fail_wow_task_close(ntsrv_exe_peer_t *c,DWORD pid,DWORD g,uint64_t identity)
{
    return ntsrv_exe_wow_task(c,pid,g,0,identity,NULL,TRUE);
}
DWORD ntsrv_exe_base_service_task_trace(ntsrv_exe_service_t *s,const ntsrv_exe_key_t *key,uint32_t *coverage,WORKER_TRACE_NODE **rows,uint32_t *n)
{
    *coverage=*n=0;
    *rows=NULL;
    if(key->instance!=s->management_epoch)return ERROR_INVALID_HANDLE;
    if(key->category!=COMMON_PROTOCOL_MANAGEMENT_WORKER)return ERROR_NOT_SUPPORTED;
    EnterCriticalSection(&s->lock);
    ntsrv_exe_watch_t *w=ntsrv_exe_service_find_worker_watch(s,key->generation);
    if(!w || key->object)return ntsrv_exe_unlock(s,ERROR_NOT_FOUND);
    ntsrv_exe_service_capture_initial_management_labels(w);
    WORKER_TRACE_NODE *a=calloc(COMMON_PROTOCOL_TASK_TRACE_MAX_NODES,sizeof(*a));
    if(!a)return ntsrv_exe_unlock(s,ERROR_NOT_ENOUGH_MEMORY);
    *coverage=w->coverage|COMMON_PROTOCOL_TASK_TRACE_GAP_OBSERVATION;
    ntsrv_exe_service_observation_copy(s,key->generation,a,n,coverage);
    if(*n)*rows=a;
    else free(a);
    return ntsrv_exe_unlock(s,0);
}
DWORD ntsrv_exe_service_append_management(ntsrv_exe_row_t **rows,uint32_t *n,uint32_t *cap,const ntsrv_exe_row_t *r)
{
    if(*n==*cap){
        uint32_t size=*cap ? 2 * *cap : 16;
        ntsrv_exe_row_t *p=realloc(*rows,sizeof(*p)*size);
        if(!p)return ERROR_NOT_ENOUGH_MEMORY;
        *rows=p;
        *cap=size;
    }
    (*rows)[(*n)++]=*r;
    return 0;
}
static DWORD ntsrv_exe_add_worker(ntsrv_exe_watch_t *w,ntsrv_exe_key_t parent,ntsrv_exe_row_t **rows,uint32_t *n,uint32_t *cap)
{
    ntsrv_exe_service_t *s=w->service;
    DWORD g=w->process.SequenceNumber;
    ntsrv_exe_peer_t *c=ntsrv_exe_service_connection_by_generation(s,g);
    ntsrv_exe_row_t r={0};
    r.key=(ntsrv_exe_key_t){s->management_epoch,COMMON_PROTOCOL_MANAGEMENT_WORKER,g,0};
    r.parent=parent;
    r.process_id=GetProcessId(w->process.ProcessHandle);
    r.started_filetime=((uint64_t)w->started.dwHighDateTime<<32)|w->started.dwLowDateTime;
    r.kind=w->wow ? COMMON_PROTOCOL_MANAGEMENT_KIND_WIN16 : w->kind==NTSRV_EXE_BASE_WORKER_NATIVE ?
        COMMON_PROTOCOL_MANAGEMENT_KIND_WIN32 : COMMON_PROTOCOL_MANAGEMENT_KIND_DOS;
    wcscpy_s(r.image,260,L"<EMPTY>");
    ntsrv_exe_service_capture_initial_management_labels(w);
    ntsrv_exe_label_t *l;
    NTSRV_EXE_LABELS{
        r.stack_depth++;
        r.task=l->task;
        wcscpy_s(r.image,260,l->image);
    }
    ntsrv_exe_base_win32_record *item;
    if(c)NTSRV_EXE_EACH(ntsrv_exe_base_win32_record,item,c->win32records){
        r.stack_depth++;
        r.task=item->request;
        r.kind=item->native_machine==IMAGE_FILE_MACHINE_AMD64 ? COMMON_PROTOCOL_MANAGEMENT_KIND_WIN64 : COMMON_PROTOCOL_MANAGEMENT_KIND_WIN32;
        wcscpy_s(r.image,260,item->image);
    }
    r.state=r.display_state=w->close_kind ? COMMON_PROTOCOL_MANAGEMENT_CLOSING : r.stack_depth ? COMMON_PROTOCOL_MANAGEMENT_BUSY : COMMON_PROTOCOL_MANAGEMENT_IDLE;
    r.actions=w->close_kind ? 0 : COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE;
    DWORD error=ntsrv_exe_service_append_management(rows,n,cap,&r);
    if(w->wow)NTSRV_EXE_LABELS{
        if(!l->wow_record || error)continue;
        ntsrv_exe_row_t t={0};
        t.key=(ntsrv_exe_key_t){s->management_epoch,COMMON_PROTOCOL_MANAGEMENT_WOW_TASK,g,l->identity};
        t.kind=COMMON_PROTOCOL_MANAGEMENT_KIND_WIN16;
        t.parent=r.key;
        t.task=l->task;
        t.actions=l->wow_task_bound ? COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE : 0;
        t.state=t.display_state=l->wow_task_close_requested ? COMMON_PROTOCOL_MANAGEMENT_CLOSING : COMMON_PROTOCOL_MANAGEMENT_BUSY;
        wcscpy_s(t.image,260,l->image);
        error=ntsrv_exe_service_append_management(rows,n,cap,&t);
    }
    return error;
}
/* Input is parent-before-child. Sort references to entire blocks rather
 * than rearranging live service lists or comparing each descendant's age. */
typedef struct { ntsrv_exe_row_t *root,*entry; } ntsrv_exe_placement;
static int ntsrv_exe_section(const ntsrv_exe_row_t *r)
{
    if(r->key.category==COMMON_PROTOCOL_MANAGEMENT_FRONTEND)return 0;
    if(r->key.category==COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND)return 1;
    if(r->key.category!=COMMON_PROTOCOL_MANAGEMENT_WORKER)return 3;
    return r->kind==COMMON_PROTOCOL_MANAGEMENT_KIND_WIN16 ? 2 : 4;
}
static int ntsrv_exe_compare_rows(const void *a,const void *b)
{
    const ntsrv_exe_placement *p=a,*q=b;
    const ntsrv_exe_row_t *x=p->root,*y=q->root;
    int difference=ntsrv_exe_section(x)-ntsrv_exe_section(y);
    if(difference)return difference;
    uint64_t left=x->started_filetime-1,right=y->started_filetime-1;
    if(left!=right)return left<right ? -1 : 1;
    if(x->key.generation!=y->key.generation)return x->key.generation<y->key.generation ? -1 : 1;
    if(x!=y)return x<y ? -1 : 1;
    return p->entry<q->entry ? -1 : p->entry>q->entry;
}
static int ntsrv_exe_by_key(const void *a,const void *b)
{
    ntsrv_exe_key_t *const *left=a,*const *right=b;
    return memcmp(*left,*right,sizeof(ntsrv_exe_key_t));
}
static DWORD ntsrv_exe_order_tree(ntsrv_exe_row_t **rows,uint32_t n)
{
    if(n<2){if(n)(*rows)->parent=(ntsrv_exe_key_t){0};return 0;}
    ntsrv_exe_placement *index=calloc(n,sizeof(*index));
    ntsrv_exe_row_t *result=calloc(n,sizeof(*result));
    ntsrv_exe_key_t **keys=malloc(n*sizeof(*keys));
    if(!index || !result || !keys){free(keys);free(index);free(result);return ERROR_NOT_ENOUGH_MEMORY;}
    for(uint32_t i=0;i<n;++i)keys[i]=&(*rows)[i].key;
    qsort(keys,n,sizeof(*keys),ntsrv_exe_by_key);
    for(uint32_t i=0;i<n;++i){
        ntsrv_exe_row_t *r=*rows+i;
        index[i]=(ntsrv_exe_placement){r,r};
        if(!r->parent.category)continue;
        ntsrv_exe_key_t *key=&r->parent,**found=bsearch(&key,keys,n,sizeof(*keys),ntsrv_exe_by_key);
        ntsrv_exe_row_t *parent=found ? CONTAINING_RECORD(*found,ntsrv_exe_row_t,key) : NULL;
        if(parent && parent<r){
            index[i].root=index[parent - *rows].root;
            r->depth=parent->depth+1;
        }else r->parent=(ntsrv_exe_key_t){0};
    }
    free(keys);
    qsort(index,n,sizeof(*index),ntsrv_exe_compare_rows);
    for(uint32_t i=0;i<n;i++)result[i]=*index[i].entry;
    free(index);
    free(*rows);
    *rows=result;
    return 0;
}
static DWORD ntsrv_exe_group_row(ntsrv_exe_service_t *s,ntsrv_exe_group_t *group,
    ntsrv_exe_row_t **rows,uint32_t *n,uint32_t *cap,DWORD state)
{
    ntsrv_exe_row_t r={0};
    r.key=(ntsrv_exe_key_t){s->management_epoch,group->embedded ? COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND : COMMON_PROTOCOL_MANAGEMENT_FRONTEND,
        group->owner_generation,group->identity};
    r.process_id=group->owner_pid;
    r.frontend_vm=group->vm;
    r.display_state=state;
    return ntsrv_exe_service_append_management(rows,n,cap,&r);
}
static DWORD ntsrv_exe_build_tree(ntsrv_exe_service_t *s,ntsrv_exe_row_t **rows,uint32_t *n,uint32_t *cap)
{
    ntsrv_exe_watch_t *w;
    DWORD error=0;
    ntsrv_exe_peer_t *c;
    NTSRV_EXE_SERVICE_EACH_CONNECTION(c,s){
        ntsrv_exe_frontend_t *f=&c->frontend;
        if(!f->capability || WaitForSingleObject(c->process.ProcessHandle,0)!=WAIT_TIMEOUT)continue;
        ntsrv_exe_row_t r={0};
        r.key=(ntsrv_exe_key_t){s->management_epoch,COMMON_PROTOCOL_MANAGEMENT_FRONTEND,c->process.SequenceNumber,f->key.instance};
        r.process_id=GetProcessId(c->process.ProcessHandle);
        r.started_filetime=lib_win32_process_observation_created(c->process.ProcessHandle);
        r.state=r.display_state=f->closing || f->close_requested ? COMMON_PROTOCOL_MANAGEMENT_CLOSING : COMMON_PROTOCOL_MANAGEMENT_IDLE;
        r.actions=r.state==COMMON_PROTOCOL_MANAGEMENT_CLOSING ? 0 : COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE;
        if((error=ntsrv_exe_service_append_management(rows,n,cap,&r)))return error;
    }
    /* Embedded frontends exist before the first task attaches. */
    LIST_ENTRY *roots=&s->frontend_instances;
    for(LIST_ENTRY *i=roots->Flink;i!=roots;i=i->Flink){
        ntsrv_exe_frontend_t *f=CONTAINING_RECORD(i,ntsrv_exe_frontend_t,instance_link);
        if(f->embedded && (error=ntsrv_exe_group_row(s,f->association,rows,n,cap,COMMON_PROTOCOL_MANAGEMENT_IDLE)))return error;
    }
    NTSRV_EXE_WATCHES{
        ntsrv_exe_group_t *group=w->frontend_association;
        if(!group)continue;
        uint32_t i=0;
        while(i<*n && (*rows)[i].key.object!=group->identity)i++;
        if(i!=*n)continue;
        DWORD state=ntsrv_exe_service_frontend_by_identity(s,group->identity) ? COMMON_PROTOCOL_MANAGEMENT_IDLE : COMMON_PROTOCOL_MANAGEMENT_MISSING;
        if((error=ntsrv_exe_group_row(s,group,rows,n,cap,state)))return error;
    }
    NTSRV_EXE_WATCHES if(!w->native_gui_launcher){
        ntsrv_exe_group_t *group=w->frontend_association;
        ntsrv_exe_key_t parent={0};
        if(group)parent=(ntsrv_exe_key_t){s->management_epoch,group->embedded ? COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND : COMMON_PROTOCOL_MANAGEMENT_FRONTEND,
            group->owner_generation,group->identity};
        if((error=ntsrv_exe_add_worker(w,parent,rows,n,cap)))return error;
    }
    ntsrv_exe_service_prune_gui_records(s);
    ntsrv_exe_base_win32_record *item;
    NTSRV_EXE_EACH(ntsrv_exe_base_win32_record,item,s->gui_records){
        ntsrv_exe_row_t r={0};
        r.key=(ntsrv_exe_key_t){s->management_epoch,COMMON_PROTOCOL_MANAGEMENT_GUI_TARGET,item->worker_generation,item->request};
        r.process_id=item->process_id;
        r.kind=item->native_machine==IMAGE_FILE_MACHINE_AMD64 ? COMMON_PROTOCOL_MANAGEMENT_KIND_WIN64 : COMMON_PROTOCOL_MANAGEMENT_KIND_WIN32;
        r.started_filetime=lib_win32_process_observation_created(item->gui_process);
        r.state=r.display_state=COMMON_PROTOCOL_MANAGEMENT_BUSY;
        wcscpy_s(r.image,260,item->image);
        if((error=ntsrv_exe_service_append_management(rows,n,cap,&r)))return error;
    }
    return ntsrv_exe_service_observation_native_tree(s,rows,n,cap);
}
DWORD ntsrv_exe_base_service_snapshot_copy(ntsrv_exe_service_t *s,uint64_t *epoch,ntsrv_exe_row_t **rows,uint32_t *n)
{
    uint32_t cap=0;
    *epoch=s?s->management_epoch:0;
    *rows=NULL;
    *n=0;
    if(!s)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&s->lock);
    DWORD error=ntsrv_exe_build_tree(s,rows,n,&cap);
    LeaveCriticalSection(&s->lock);
    if(!error)error=ntsrv_exe_order_tree(rows,*n);
    if(error){free(*rows);*rows=NULL;*n=0;}
    return error;
}
DWORD ntsrv_exe_base_service_close_management_node(ntsrv_exe_service_t *s,const ntsrv_exe_key_t *key)
{
    if(key->instance!=s->management_epoch)return ERROR_INVALID_HANDLE;
    EnterCriticalSection(&s->lock);
    DWORD g=key->generation;
    ntsrv_exe_watch_t *w=ntsrv_exe_service_find_worker_watch(s,g);
    DWORD error=ERROR_NOT_FOUND;
    switch(key->category){
    case COMMON_PROTOCOL_MANAGEMENT_WORKER:
        if(w && !key->object){
            error=w->close_kind ? 0 : ntsrv_exe_service_request_close(w,FALSE);
            ntsrv_exe_service_signal_worker_states(s);
        }
        break;
    case COMMON_PROTOCOL_MANAGEMENT_FRONTEND:{
        ntsrv_exe_frontend_t *f=ntsrv_exe_service_frontend_by_identity(s,key->object);
        if(f && !f->embedded && f->owner->process.SequenceNumber==g){
            f->close_requested=TRUE;
            error=ntsrv_exe_base_service_reconcile_frontends(s);
        }
        break;
    }
    case COMMON_PROTOCOL_MANAGEMENT_WOW_TASK:{
        ntsrv_exe_label_t *l;
        if(w && w->wow)NTSRV_EXE_LABELS if(l->identity==key->object){
            if(!l->wow_task_bound)error=ERROR_NOT_SUPPORTED;
            else if(l->wow_task_close_requested)error=0;
            else if(SetEvent(w->wow_task_close)){l->wow_task_close_requested=TRUE;error=0;}
            else error=GetLastError();
        }
        break;
    }
    case COMMON_PROTOCOL_MANAGEMENT_GUI_TARGET:{
        ntsrv_exe_base_win32_record *item;
        ntsrv_exe_service_prune_gui_records(s);
        NTSRV_EXE_EACH(ntsrv_exe_base_win32_record,item,s->gui_records)
            if(item->worker_generation==g && item->request==key->object)error=ERROR_NOT_SUPPORTED;
        break;
    }
    default:error=ERROR_NOT_SUPPORTED;
    }
    return ntsrv_exe_unlock(s,error);
}
