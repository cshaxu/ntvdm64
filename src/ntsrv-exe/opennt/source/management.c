#include <service_internal.h>
#include <stdlib.h>
#include "lib-win32/process-observation/observation_interface.h"

typedef OPENNT_BASE_MANAGEMENT_LABEL Label;
typedef OPENNT_FRONTEND_ASSOCIATION Group;
typedef DTASKMGR_WORKER Row;
typedef DTASKMGR_KEY Key;
#define EACH(type,x,list) for(LIST_ENTRY *it_##x=(list).Flink,*next_##x; it_##x && it_##x!=&(list) && \
    (next_##x=it_##x->Flink,(x)=CONTAINING_RECORD(it_##x,type,link),1); it_##x=next_##x)
#define WATCHES EACH(Watch,w,s->worker_watches)
#define LABELS EACH(Label,l,w->management_labels)

static DWORD unlock(Service *s,DWORD error)
{
    LeaveCriticalSection(&s->lock);
    return error;
}
static void remove_label(Watch *w,Label *l)
{
    if(l->record)service_observation_dos_forget(w->service,w->process.SequenceNumber,l->identity);
    RemoveEntryList(&l->link);
    free(l);
}
void service_clear_management_labels(Watch *w)
{
    Label *l;
    LABELS remove_label(w,l);
}
static Label *label(Watch *w,PDOSRECORD d,PWOWRECORD wow,ULONG task)
{
    Label *l;
    LABELS if(d ? l->record==d : l->task==task)return l;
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
    if(d)service_observation_dos_bind(w->service,w->process.SequenceNumber,l->identity,task,l->image);
    return l;
}
/* Labels retain command names past Get. Always rejoin the surviving original
 * records before exposing depth or accepting an operator instruction. */
void service_capture_initial_management_labels(Watch *w)
{
    DWORD g=w->process.SequenceNumber;
    if(w->wow){
        PSHAREDWOWRECORD wow=BaseSrvFindSharedWowBySequence(g);
        if(wow)for(PWOWRECORD p=wow->pWOWRecord;p;p=p->WOWRecordNext)label(w,NULL,p,p->iTask);
    }else if(w->kind==OPENNT_BASE_WORKER_DOS){
        PCONSOLERECORD c=DOSHead;
        while(c && c->SequenceNumber!=g)c=c->Next;
        Label *l;
        LABELS{
            PDOSRECORD p=c ? c->DOSRecord : NULL;
            while(p && p!=l->record)p=p->DOSRecordNext;
            if(!p || (p->VDMState!=VDM_BUSY && p->VDMState!=VDM_TO_TAKE_A_COMMAND))remove_label(w,l);
        }
        if(c)for(PDOSRECORD p=c->DOSRecord;p;p=p->DOSRecordNext)
            if(p->VDMState==VDM_BUSY || p->VDMState==VDM_TO_TAKE_A_COMMAND)label(w,p,NULL,c->task);
    }
}
void service_capture_checked_management_label(Service *s,HANDLE console,const BASE_CHECKVDM_MSG *q,HANDLE parent)
{
    (void)parent;
    Watch *w;
    WATCHES if(w->console==console || w->wow){
        /* A freshly accepted Check can recycle an address previously seen
         * in this worker. The new receipt identifies exactly that record. */
        if(!w->wow && q->WaitObjectForParent)
            for(PCONSOLERECORD c=DOSHead;c;c=c->Next)if(c->SequenceNumber==w->process.SequenceNumber)
                for(PDOSRECORD d=c->DOSRecord;d;d=d->DOSRecordNext)
                    if(d->hWaitForParentServer==q->WaitObjectForParent){
                        Label *l;
                        LABELS if(l->record==d)remove_label(w,l);
                    }
        service_capture_initial_management_labels(w);
    }
}
void service_retire_pending_wow_management_labels(Peer *c,ULONG task)
{
    Watch *w=service_find_worker_watch(c->service,c->process.SequenceNumber);
    Label *l;
    if(w)LABELS if(!task || task==l->task)remove_label(w,l);
}
uint64_t service_dos_delivery_trace(Peer *c)
{
    Watch *w=service_find_worker_watch(c->service,c->process.SequenceNumber);
    if(!w || w->wow)return 0;
    service_capture_initial_management_labels(w);
    Label *l;
    uint64_t result=0;
    LABELS if(l->record && l->record->VDMState==VDM_BUSY)result=l->identity;
    return result;
}
static DWORD wow_task(Peer *c,DWORD pid,DWORD g,ULONG task,uint64_t identity,uint64_t *out,BOOL failed)
{
    if(out)*out=0;
    Service *s=c->service;
    EnterCriticalSection(&s->lock);
    Watch *w=service_find_worker_watch(s,g);
    if(!w || !w->wow || !OpenNtBaseServicePeer(c,pid,g))return unlock(s,ERROR_ACCESS_DENIED);
    Label *l;
    if(task){
        l=label(w,NULL,NULL,task);
        if(!l)return unlock(s,ERROR_NOT_ENOUGH_MEMORY);
        if(l->wow_task_bound)return unlock(s,ERROR_ALREADY_EXISTS);
        l->wow_task_bound=TRUE;
        *out=l->identity;
        return unlock(s,0);
    }
    DWORD error=ERROR_NOT_FOUND;
    BOOL pending=FALSE;
    LABELS if(l->wow_task_bound){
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
    return unlock(s,error);
}
DWORD OpenNtBaseServiceBindWowTask(Peer *c,DWORD pid,DWORD g,ULONG task,USHORT htask,uint64_t *out)
{
    return task && htask ? wow_task(c,pid,g,task,0,out,FALSE) : ERROR_INVALID_PARAMETER;
}
DWORD OpenNtBaseServiceRetireWowTask(Peer *c,DWORD pid,DWORD g,uint64_t identity)
{
    return wow_task(c,pid,g,0,identity,NULL,FALSE);
}
DWORD OpenNtBaseServiceTakeWowTaskClose(Peer *c,DWORD pid,DWORD g,uint64_t *out)
{
    return wow_task(c,pid,g,0,0,out,FALSE);
}
DWORD OpenNtBaseServiceFailWowTaskClose(Peer *c,DWORD pid,DWORD g,uint64_t identity)
{
    return wow_task(c,pid,g,0,identity,NULL,TRUE);
}
DWORD OpenNtBaseServiceTaskTrace(Service *s,const Key *key,uint32_t *coverage,WORKER_TRACE_NODE **rows,uint32_t *n)
{
    *coverage=*n=0;
    *rows=NULL;
    if(key->instance!=s->management_epoch)return ERROR_INVALID_HANDLE;
    if(key->category!=COMMON_PROTOCOL_MANAGEMENT_WORKER)return ERROR_NOT_SUPPORTED;
    EnterCriticalSection(&s->lock);
    Watch *w=service_find_worker_watch(s,key->generation);
    if(!w || key->object)return unlock(s,ERROR_NOT_FOUND);
    service_capture_initial_management_labels(w);
    WORKER_TRACE_NODE *a=calloc(COMMON_PROTOCOL_TASK_TRACE_MAX_NODES,sizeof(*a));
    if(!a)return unlock(s,ERROR_NOT_ENOUGH_MEMORY);
    *coverage=w->coverage|COMMON_PROTOCOL_TASK_TRACE_GAP_OBSERVATION;
    service_observation_copy(s,key->generation,a,n,coverage);
    if(*n)*rows=a;
    else free(a);
    return unlock(s,0);
}
DWORD service_append_management(Row **rows,uint32_t *n,uint32_t *cap,const Row *r)
{
    if(*n==*cap){
        uint32_t size=*cap ? 2 * *cap : 16;
        Row *p=realloc(*rows,sizeof(*p)*size);
        if(!p)return ERROR_NOT_ENOUGH_MEMORY;
        *rows=p;
        *cap=size;
    }
    (*rows)[(*n)++]=*r;
    return 0;
}
static DWORD add_worker(Watch *w,Key parent,Row **rows,uint32_t *n,uint32_t *cap)
{
    Service *s=w->service;
    DWORD g=w->process.SequenceNumber;
    Peer *c=service_connection_by_generation(s,g);
    Row r={0};
    r.key=(Key){s->management_epoch,COMMON_PROTOCOL_MANAGEMENT_WORKER,g,0};
    r.parent=parent;
    r.process_id=GetProcessId(w->process.ProcessHandle);
    r.started_filetime=((uint64_t)w->started.dwHighDateTime<<32)|w->started.dwLowDateTime;
    r.kind=w->wow ? COMMON_PROTOCOL_MANAGEMENT_KIND_WIN16 : w->kind==OPENNT_BASE_WORKER_NATIVE ?
        COMMON_PROTOCOL_MANAGEMENT_KIND_WIN32 : COMMON_PROTOCOL_MANAGEMENT_KIND_DOS;
    wcscpy_s(r.image,260,L"<EMPTY>");
    service_capture_initial_management_labels(w);
    Label *l;
    LABELS{
        r.stack_depth++;
        r.task=l->task;
        wcscpy_s(r.image,260,l->image);
    }
    OPENNT_BASE_WIN32RECORD *item;
    if(c)EACH(OPENNT_BASE_WIN32RECORD,item,c->win32records){
        r.stack_depth++;
        r.task=item->request;
        r.kind=item->native_machine==IMAGE_FILE_MACHINE_AMD64 ? COMMON_PROTOCOL_MANAGEMENT_KIND_WIN64 : COMMON_PROTOCOL_MANAGEMENT_KIND_WIN32;
        wcscpy_s(r.image,260,item->image);
    }
    r.state=r.display_state=w->close_kind ? COMMON_PROTOCOL_MANAGEMENT_CLOSING : r.stack_depth ? COMMON_PROTOCOL_MANAGEMENT_BUSY : COMMON_PROTOCOL_MANAGEMENT_IDLE;
    r.actions=w->close_kind ? 0 : COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE;
    DWORD error=service_append_management(rows,n,cap,&r);
    if(w->wow)LABELS{
        if(!l->wow_record || error)continue;
        Row t={0};
        t.key=(Key){s->management_epoch,COMMON_PROTOCOL_MANAGEMENT_WOW_TASK,g,l->identity};
        t.kind=COMMON_PROTOCOL_MANAGEMENT_KIND_WIN16;
        t.parent=r.key;
        t.task=l->task;
        t.actions=l->wow_task_bound ? COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE : 0;
        t.state=t.display_state=l->wow_task_close_requested ? COMMON_PROTOCOL_MANAGEMENT_CLOSING : COMMON_PROTOCOL_MANAGEMENT_BUSY;
        wcscpy_s(t.image,260,l->image);
        error=service_append_management(rows,n,cap,&t);
    }
    return error;
}
/* Input is parent-before-child. Sort references to entire blocks rather
 * than rearranging live service lists or comparing each descendant's age. */
typedef struct { Row *root,*entry; } Placement;
static int section(const Row *r)
{
    if(r->key.category==COMMON_PROTOCOL_MANAGEMENT_FRONTEND)return 0;
    if(r->key.category==COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND)return 1;
    if(r->key.category!=COMMON_PROTOCOL_MANAGEMENT_WORKER)return 3;
    return r->kind==COMMON_PROTOCOL_MANAGEMENT_KIND_WIN16 ? 2 : 4;
}
static int compare_rows(const void *a,const void *b)
{
    const Placement *p=a,*q=b;
    const Row *x=p->root,*y=q->root;
    int difference=section(x)-section(y);
    if(difference)return difference;
    uint64_t left=x->started_filetime-1,right=y->started_filetime-1;
    if(left!=right)return left<right ? -1 : 1;
    if(x->key.generation!=y->key.generation)return x->key.generation<y->key.generation ? -1 : 1;
    if(x!=y)return x<y ? -1 : 1;
    return p->entry<q->entry ? -1 : p->entry>q->entry;
}
static int by_key(const void *a,const void *b)
{
    Key *const *left=a,*const *right=b;
    return memcmp(*left,*right,sizeof(Key));
}
static DWORD order_tree(Row **rows,uint32_t n)
{
    if(n<2){if(n)(*rows)->parent=(Key){0};return 0;}
    Placement *index=calloc(n,sizeof(*index));
    Row *result=calloc(n,sizeof(*result));
    Key **keys=malloc(n*sizeof(*keys));
    if(!index || !result || !keys){free(keys);free(index);free(result);return ERROR_NOT_ENOUGH_MEMORY;}
    for(uint32_t i=0;i<n;++i)keys[i]=&(*rows)[i].key;
    qsort(keys,n,sizeof(*keys),by_key);
    for(uint32_t i=0;i<n;++i){
        Row *r=*rows+i;
        index[i]=(Placement){r,r};
        if(!r->parent.category)continue;
        Key *key=&r->parent,**found=bsearch(&key,keys,n,sizeof(*keys),by_key);
        Row *parent=found ? CONTAINING_RECORD(*found,Row,key) : NULL;
        if(parent && parent<r){
            index[i].root=index[parent - *rows].root;
            r->depth=parent->depth+1;
        }else r->parent=(Key){0};
    }
    free(keys);
    qsort(index,n,sizeof(*index),compare_rows);
    for(uint32_t i=0;i<n;i++)result[i]=*index[i].entry;
    free(index);
    free(*rows);
    *rows=result;
    return 0;
}
static DWORD build_tree(Service *s,Row **rows,uint32_t *n,uint32_t *cap)
{
    Watch *w;
    DWORD error=0;
    Peer *c;
    SERVICE_EACH_CONNECTION(c,s){
        Frontend *f=&c->frontend;
        if(!f->capability || WaitForSingleObject(c->process.ProcessHandle,0)!=WAIT_TIMEOUT)continue;
        Row r={0};
        r.key=(Key){s->management_epoch,COMMON_PROTOCOL_MANAGEMENT_FRONTEND,c->process.SequenceNumber,f->key.instance};
        r.process_id=GetProcessId(c->process.ProcessHandle);
        r.started_filetime=lib_win32_process_observation_created(c->process.ProcessHandle);
        r.state=r.display_state=f->closing || f->close_requested ? COMMON_PROTOCOL_MANAGEMENT_CLOSING : COMMON_PROTOCOL_MANAGEMENT_IDLE;
        r.actions=r.state==COMMON_PROTOCOL_MANAGEMENT_CLOSING ? 0 : COMMON_PROTOCOL_MANAGEMENT_CAN_CLOSE;
        if((error=service_append_management(rows,n,cap,&r)))return error;
    }
    WATCHES{
        Group *group=w->frontend_association;
        if(!group)continue;
        uint32_t i=0;
        while(i<*n && (*rows)[i].key.object!=group->identity)i++;
        if(i!=*n)continue;
        Row r={0};
        r.key=(Key){s->management_epoch,group->embedded ? COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND : COMMON_PROTOCOL_MANAGEMENT_FRONTEND,
            group->owner_generation,group->identity};
        r.process_id=group->owner_pid;
        r.frontend_vm=group->vm;
        r.display_state=service_frontend_by_identity(s,group->identity) ? COMMON_PROTOCOL_MANAGEMENT_IDLE : COMMON_PROTOCOL_MANAGEMENT_MISSING;
        if((error=service_append_management(rows,n,cap,&r)))return error;
    }
    WATCHES if(!w->native_gui_launcher){
        Group *group=w->frontend_association;
        Key parent={0};
        if(group)parent=(Key){s->management_epoch,group->embedded ? COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND : COMMON_PROTOCOL_MANAGEMENT_FRONTEND,
            group->owner_generation,group->identity};
        if((error=add_worker(w,parent,rows,n,cap)))return error;
    }
    service_prune_gui_records(s);
    OPENNT_BASE_WIN32RECORD *item;
    EACH(OPENNT_BASE_WIN32RECORD,item,s->gui_records){
        Row r={0};
        r.key=(Key){s->management_epoch,COMMON_PROTOCOL_MANAGEMENT_GUI_TARGET,item->worker_generation,item->request};
        r.process_id=item->process_id;
        r.kind=item->native_machine==IMAGE_FILE_MACHINE_AMD64 ? COMMON_PROTOCOL_MANAGEMENT_KIND_WIN64 : COMMON_PROTOCOL_MANAGEMENT_KIND_WIN32;
        r.started_filetime=lib_win32_process_observation_created(item->gui_process);
        r.state=r.display_state=COMMON_PROTOCOL_MANAGEMENT_BUSY;
        wcscpy_s(r.image,260,item->image);
        if((error=service_append_management(rows,n,cap,&r)))return error;
    }
    return service_observation_native_tree(s,rows,n,cap);
}
DWORD OpenNtBaseServiceSnapshotCopy(Service *s,uint64_t *epoch,Row **rows,uint32_t *n)
{
    uint32_t cap=0;
    *epoch=s?s->management_epoch:0;
    *rows=NULL;
    *n=0;
    if(!s)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&s->lock);
    DWORD error=build_tree(s,rows,n,&cap);
    LeaveCriticalSection(&s->lock);
    if(!error)error=order_tree(rows,*n);
    if(error){free(*rows);*rows=NULL;*n=0;}
    return error;
}
DWORD OpenNtBaseServiceCloseManagementNode(Service *s,const Key *key)
{
    if(key->instance!=s->management_epoch)return ERROR_INVALID_HANDLE;
    EnterCriticalSection(&s->lock);
    DWORD g=key->generation;
    Watch *w=service_find_worker_watch(s,g);
    DWORD error=ERROR_NOT_FOUND;
    switch(key->category){
    case COMMON_PROTOCOL_MANAGEMENT_WORKER:
        if(w && !key->object){
            error=w->close_kind ? 0 : service_request_close(w,FALSE);
            service_signal_worker_states(s);
        }
        break;
    case COMMON_PROTOCOL_MANAGEMENT_FRONTEND:{
        Frontend *f=service_frontend_by_identity(s,key->object);
        if(f && !f->embedded && f->owner->process.SequenceNumber==g){
            f->close_requested=TRUE;
            error=OpenNtBaseServiceReconcileFrontends(s);
        }
        break;
    }
    case COMMON_PROTOCOL_MANAGEMENT_WOW_TASK:{
        Label *l;
        if(w && w->wow)LABELS if(l->identity==key->object){
            if(!l->wow_task_bound)error=ERROR_NOT_SUPPORTED;
            else if(l->wow_task_close_requested)error=0;
            else if(SetEvent(w->wow_task_close)){l->wow_task_close_requested=TRUE;error=0;}
            else error=GetLastError();
        }
        break;
    }
    case COMMON_PROTOCOL_MANAGEMENT_GUI_TARGET:{
        OPENNT_BASE_WIN32RECORD *item;
        service_prune_gui_records(s);
        EACH(OPENNT_BASE_WIN32RECORD,item,s->gui_records)
            if(item->worker_generation==g && item->request==key->object)error=ERROR_NOT_SUPPORTED;
        break;
    }
    default:error=ERROR_NOT_SUPPORTED;
    }
    return unlock(s,error);
}
