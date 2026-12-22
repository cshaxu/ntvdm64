/* The provider owns DOS/WOW records. Labels retain the names consumed by
 * GetNext, and an independent selection identity for management actions. */
#include <service_internal.h>
#include <stdlib.h>
#include "lib-win32/process-observation/observation.h"

typedef OPENNT_BASE_SERVICE Service;
typedef OPENNT_BASE_WORKER_WATCH Watch;
typedef OPENNT_BASE_MANAGEMENT_LABEL Label;
typedef OPENNT_BASE_MANAGEMENT_KEY Key;
typedef OPENNT_BASE_WORKER_INFO Row;
typedef OPENNT_BASE_WIN32RECORD Request;
typedef struct { Row *rows; uint32_t count,capacity; } Snapshot;
typedef struct { common_task_trace_node *rows; uint32_t count,flags; uint64_t parent; } Trace;
#define EACH(p,list) for(LIST_ENTRY *p=(list).Flink;p!=&(list);p=p->Flink)
#define LABEL(p) CONTAINING_RECORD(p,Label,link)

static void image(PCSTR name,ULONG size,WCHAR *out)
{
    if(!name || !size)return;
    int n=MultiByteToWideChar(CP_ACP,0,name,(int)size,out,OPENNT_BASE_WORKER_IMAGE_CHARS-1);
    if(n>0)out[n]=0;
}
static BOOL same_wait(HANDLE a,HANDLE b)
{
    /* Parent wait carriers use the historical low-bit tag. */
    return (((ULONG_PTR)a^(ULONG_PTR)b)>>1)==0;
}
static Label *find_label(Watch *w,PDOSRECORD dos,PWOWRECORD wow)
{
    Label *pending=NULL;
    EACH(p,w->management_labels) {
        Label *l=LABEL(p);
        if(l->record==dos && l->wow_record==wow &&
           same_wait(l->parent_wait,dos ? dos->hWaitForParent : wow->hWaitForParent))return l;
        if(wow && !pending && !l->wow_record && l->wow_task_bound && l->task==wow->iTask)pending=l;
    }
    return pending;
}
static Label *capture(Watch *w,PDOSRECORD dos,PWOWRECORD wow,const BASE_CHECKVDM_MSG *admission)
{
    PVDMINFO info=dos ? dos->lpVDMInfo : wow->lpVDMInfo;
    WCHAR path[OPENNT_BASE_WORKER_IMAGE_CHARS]={0};
    if(admission)image(admission->AppName,admission->AppLen,path);
    else if(info)image(info->AppName,info->AppLen,path);
    if(dos && !*path)return NULL;
    Label *l=find_label(w,dos,wow);
    uint64_t *serial=&w->service->next_management_task;
    if(!l) {
        if(wow && *serial==UINT64_MAX)return NULL;
        l=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*l));
        if(!l)return NULL;
        InsertTailList(&w->management_labels,&l->link);
    }
    if(admission || !l->identity)l->identity=*serial==UINT64_MAX ? 0 : ++*serial;
    if(admission)l->observation_exited=FALSE;
    l->record=dos;
    l->wow_record=wow;
    l->parent_wait=dos ? dos->hWaitForParent : wow->hWaitForParent;
    l->task=wow ? wow->iTask : admission ? admission->iTask : info->iTask;
    if(*path)lstrcpyW(l->image,path);
    return l;
}
static void drop(Label *l)
{
    RemoveEntryList(&l->link);
    HeapFree(GetProcessHeap(),0,l);
}
void service_clear_management_labels(Watch *w)
{
    if(w)while(!IsListEmpty(&w->management_labels))drop(LABEL(w->management_labels.Flink));
}
static PCONSOLERECORD dos_console(Watch *w)
{
    for(PCONSOLERECORD c=DOSHead;c;c=c->Next)
        if(c->SequenceNumber==w->process.SequenceNumber)return c;
    return NULL;
}
static BOOL active(PDOSRECORD d)
{
    return d->VDMState==VDM_BUSY || d->VDMState==VDM_TO_TAKE_A_COMMAND;
}
static void retire_dos(Watch *w,Label *l)
{
    if(!l->observation_exited)
        service_observation_dos_forget(w->service,w->process.SequenceNumber,l->identity);
    l->observation_exited=TRUE;
}
static void keep_label(LIST_ENTRY *kept,Label *l)
{
    RemoveEntryList(&l->link);
    InsertTailList(kept,&l->link);
}
/* Move matched labels out as records are visited. Ordinary unchanged lists
 * match at the head. Pending WOW bindings can precede their provider record. */
static void reconcile(Watch *w,LIST_ENTRY *kept,BOOL keep_pending)
{
    while(!IsListEmpty(&w->management_labels)) {
        Label *l=LABEL(w->management_labels.Flink);
        if(keep_pending && !l->wow_record && l->wow_task_bound)keep_label(kept,l);
        else {
            if(!w->wow)retire_dos(w,l);
            drop(l);
        }
    }
    while(!IsListEmpty(kept))keep_label(&w->management_labels,LABEL(kept->Flink));
}
void service_retire_pending_wow_management_labels(OPENNT_BASE_CONNECTION *c,ULONG task)
{
    Watch *w=service_find_worker_watch(c->service,c->process.SequenceNumber);
    if(!w || !w->wow)return;
    LIST_ENTRY *p=w->management_labels.Flink;
    while(p!=&w->management_labels) {
        Label *l=LABEL(p);
        p=p->Flink;
        if(!l->wow_record && l->wow_task_bound && (task==UINT32_MAX || task==l->task))drop(l);
    }
}
void service_capture_checked_management_label(Service *s,HANDLE console,const BASE_CHECKVDM_MSG *command,HANDLE parent)
{
    if(!s || !console || !command)return;
    EACH(p,s->worker_watches) {
        Watch *w=CONTAINING_RECORD(p,Watch,link);
        if(w->kind!=OPENNT_BASE_WORKER_DOS || w->console!=console)continue;
        RtlEnterCriticalSection(&BaseSrvDOSCriticalSection);
        for(PCONSOLERECORD c=DOSHead;c;c=c->Next)if(c->hConsole==console) {
            for(PDOSRECORD d=c->DOSRecord;d;d=d->DOSRecordNext)
                /* The receipt belongs to a launcher. Compare the resolved event objects. */
                if(d->hWaitForParent && s->compare_handles(d->hWaitForParent,parent)) {
                    capture(w,d,NULL,command);
                    break;
                }
            break;
        }
        RtlLeaveCriticalSection(&BaseSrvDOSCriticalSection);
        break;
    }
}
uint64_t service_dos_delivery_trace(OPENNT_BASE_CONNECTION *c)
{
    if(c->wow || !c->process.fVDM)return 0;
    Watch *w=service_find_worker_watch(c->service,c->process.SequenceNumber);
    if(!w)return 0;
    uint64_t id=0;
    RtlEnterCriticalSection(&BaseSrvDOSCriticalSection);
    PCONSOLERECORD console=dos_console(w);
    PDOSRECORD selected=NULL;
    if(console)for(PDOSRECORD d=console->DOSRecord;d;d=d->DOSRecordNext)
        if(d->VDMState==VDM_BUSY)selected=d;
    Label *l=selected ? find_label(w,selected,NULL) : NULL;
    if(l && !l->observation_exited && l->identity && !service_observation_dos_bind(c->service,w->process.SequenceNumber,
        l->identity,l->task,l->image))id=l->identity;
    RtlLeaveCriticalSection(&BaseSrvDOSCriticalSection);
    return id;
}

DWORD service_append_management(Row **rows,uint32_t *count,uint32_t *capacity,const Row *item)
{
    if(*count==*capacity) {
        if(*capacity>UINT32_MAX/2)return ERROR_ARITHMETIC_OVERFLOW;
        uint32_t next=*capacity ? *capacity*2 : 8;
        Row *copy=realloc(*rows,next*sizeof(*copy));
        if(!copy)return ERROR_NOT_ENOUGH_MEMORY;
        *rows=copy;
        *capacity=next;
    }
    (*rows)[(*count)++]=*item;
    return 0;
}
static DWORD append(Snapshot *s,const Row *r)
{
    return service_append_management(&s->rows,&s->count,&s->capacity,r);
}
static void direct(Trace *t,uint64_t id,DWORD kind,DWORD pid,DWORD task,PCWSTR name)
{
    if(!id || t->count==TASK_TRACE_MAX_NODES) {t->flags|=TASK_TRACE_TRUNCATED;return;}
    common_task_trace_node *r=t->rows+t->count++;
    r->node=id;
    r->parent=t->parent;
    r->source=TASK_TRACE_SOURCE_RECORD;
    r->relation=TASK_TRACE_DIRECT;
    r->kind=kind;
    r->state=TASK_TRACE_LIVE;
    r->process_id=pid;
    r->task=task;
    lstrcpynW(r->image,name && *name ? name : L"<UNKNOWN>",ARRAYSIZE(r->image));
    if(kind!=MANAGEMENT_KIND_WIN16)t->parent=id;
}
static DWORD wow_tasks(Watch *w,Snapshot *s,Row *worker,Trace *trace)
{
    LIST_ENTRY kept;
    InitializeListHead(&kept);
    RtlEnterCriticalSection(&BaseSrvWOWCriticalSection);
    PSHAREDWOWRECORD shared=BaseSrvFindSharedWowBySequence(w->process.SequenceNumber);
    DWORD error=0;
    for(PWOWRECORD r=shared ? shared->pWOWRecord : NULL;r;r=r->WOWRecordNext) {
        Label *l=capture(w,NULL,r,NULL);
        if(l)keep_label(&kept,l);
        if(trace)direct(trace,l ? l->identity : 0,MANAGEMENT_KIND_WIN16,0,r->iTask,l ? l->image : NULL);
        if(!s || error)continue;
        if(!l || !l->identity) {error=ERROR_NOT_ENOUGH_MEMORY;continue;}
        if(!worker->stack_depth || (worker->state!=VDM_BUSY && r->fDispatched)) {
            worker->task=r->iTask;
            worker->state=r->fDispatched ? VDM_BUSY : VDM_READY;
            lstrcpyW(worker->image,l->image);
        }
        ++worker->stack_depth;
        Row child={0};
        child.key=(Key){worker->key.instance,MANAGEMENT_WOW_TASK,worker->key.generation,l->identity};
        child.parent=worker->key;
        child.kind=MANAGEMENT_KIND_WIN16;
        child.task=r->iTask;
        child.display_state=r->fDispatched ? MANAGEMENT_BUSY : MANAGEMENT_IDLE;
        if(l->wow_task_bound && !l->wow_task_close_requested && w->close_kind==WORKER_CLOSE_NONE)
            child.actions=MANAGEMENT_CAN_CLOSE;
        lstrcpyW(child.image,*l->image ? l->image : L"<UNKNOWN>");
        error=append(s,&child);
    }
    reconcile(w,&kept,shared!=NULL);
    RtlLeaveCriticalSection(&BaseSrvWOWCriticalSection);
    return error;
}
void service_capture_initial_management_labels(Watch *w)
{
    if(!w)return;
    if(w->wow)wow_tasks(w,NULL,NULL,NULL);
    else if(w->kind==OPENNT_BASE_WORKER_DOS) {
        RtlEnterCriticalSection(&BaseSrvDOSCriticalSection);
        PCONSOLERECORD c=dos_console(w);
        if(c)for(PDOSRECORD d=c->DOSRecord;d;d=d->DOSRecordNext)capture(w,d,NULL,NULL);
        RtlLeaveCriticalSection(&BaseSrvDOSCriticalSection);
    }
}
void service_capture_wow_management_labels(OPENNT_BASE_CONNECTION *c)
{
    Watch *w=service_find_worker_watch(c->service,c->process.SequenceNumber);
    if(w && w->wow)wow_tasks(w,NULL,NULL,NULL);
}

static void dos_tasks(Watch *w,Row *worker,Trace *trace)
{
    LIST_ENTRY kept;
    InitializeListHead(&kept);
    RtlEnterCriticalSection(&BaseSrvDOSCriticalSection);
    PCONSOLERECORD c=dos_console(w);
    PDOSRECORD selected=NULL;
    Label *last=NULL;
    if(c)for(PDOSRECORD d=c->DOSRecord;d;d=d->DOSRecordNext) {
        Label *l=find_label(w,d,NULL);
        if(l)keep_label(&kept,l);
        if(!active(d)) {if(l)retire_dos(w,l);continue;}
        selected=d;
        last=l;
        if(worker)++worker->stack_depth;
        if(trace && (!l || !l->observation_exited))
            direct(trace,l ? l->identity : 0,MANAGEMENT_KIND_DOS,0,l ? l->task : 0,l ? l->image : NULL);
    }
    if(c)reconcile(w,&kept,FALSE);
    if(selected && worker) {
        worker->state=selected->VDMState;
        PVDMINFO info=selected->lpVDMInfo;
        if(info) {
            worker->task=info->iTask;
            image(info->AppName,info->AppLen,worker->image);
        } else if(last) {
            worker->task=last->task;
            lstrcpyW(worker->image,last->image);
        }
    }
    RtlLeaveCriticalSection(&BaseSrvDOSCriticalSection);
}
static DWORD machine_kind(Request *r)
{
    return r->native_machine==IMAGE_FILE_MACHINE_AMD64 ? MANAGEMENT_KIND_WIN64 : MANAGEMENT_KIND_WIN32;
}
static void native_tasks(Watch *w,Row *worker,Trace *trace)
{
    DWORD generation=w->process.SequenceNumber;
    OPENNT_BASE_CONNECTION *c=service_connection_by_generation(w->service,generation);
    if(!c || !c->native_worker)return;
    Request *top=NULL;
    EACH(p,c->win32records) {
        Request *r=CONTAINING_RECORD(p,Request,link);
        if(r->completed)continue;
        if(worker)++worker->stack_depth;
        top=r;
        if(trace && !r->observation_exited) {
            uint64_t id=service_observation_direct_id(w->service,generation,r->request);
            direct(trace,id ? id : r->request,machine_kind(r),r->process_id,r->request,r->image);
        }
    }
    if(worker) {
        worker->state=c->native_inflight ? VDM_BUSY : VDM_READY;
        if(top) {
            worker->task=top->request;
            worker->kind=machine_kind(top);
            lstrcpyW(worker->image,*top->image ? top->image : L"<UNKNOWN>");
        }
    }
}
DWORD OpenNtBaseServiceTaskTrace(Service *s,const Key *key,uint32_t *flags,
    common_task_trace_node **rows,uint32_t *count)
{
    if(!flags || !rows || !count)return ERROR_INVALID_PARAMETER;
    *flags=*count=0;
    *rows=NULL;
    if(!s || !key)return ERROR_INVALID_PARAMETER;
    DWORD error=ERROR_NOT_FOUND;
    EnterCriticalSection(&s->lock);
    service_observation_prune(s);
    if(key->instance!=s->management_epoch)error=ERROR_INVALID_HANDLE;
    else if(key->category!=MANAGEMENT_WORKER || key->object)error=ERROR_NOT_SUPPORTED;
    else {
        Watch *w=service_find_worker_watch(s,key->generation);
        if(w && WaitForSingleObject(w->process.ProcessHandle,0)==WAIT_TIMEOUT) {
            Trace t={calloc(TASK_TRACE_MAX_NODES,sizeof(**rows)),0,TASK_TRACE_GAP_OBSERVATION};
            if(!t.rows)error=ERROR_NOT_ENOUGH_MEMORY;
            else {
                if(w->wow)wow_tasks(w,NULL,NULL,&t);
                else {
                    if(w->kind==OPENNT_BASE_WORKER_NATIVE)native_tasks(w,NULL,&t);
                    else dos_tasks(w,NULL,&t);
                    service_observation_copy(s,key->generation,t.rows,&t.count,&t.flags);
                }
                if(t.count)*rows=t.rows;
                else free(t.rows);
                *count=t.count;
                *flags=t.flags;
                error=0;
            }
        }
    }
    LeaveCriticalSection(&s->lock);
    return error;
}

static DWORD frontend(Snapshot *s,OPENNT_FRONTEND_INSTANCE *f)
{
    OPENNT_BASE_CONNECTION *c=f->owner;
    HANDLE process=c->process.ProcessHandle;
    BOOL alive=WaitForSingleObject(process,0)==WAIT_TIMEOUT;
    if(!alive && !f->embedded)return 0;
    Row r={0};
    r.started_filetime=win32_process_observation_created(process);
    r.display_state=!alive ? MANAGEMENT_MISSING :
        f->closing || f->close_draining || f->terminal_retire ? MANAGEMENT_CLOSING : MANAGEMENT_IDLE;
    if(f->embedded) {
        OPENNT_FRONTEND_ASSOCIATION *a=f->association;
        r.key=(Key){c->service->management_epoch,MANAGEMENT_VM_FRONTEND,a->owner_generation,a->identity};
        r.process_id=a->owner_pid;
        r.frontend_vm=a->vm;
        if(r.display_state==MANAGEMENT_IDLE && f->io_route)r.display_state=MANAGEMENT_BUSY;
    } else {
        r.key=(Key){c->service->management_epoch,MANAGEMENT_FRONTEND,c->process.SequenceNumber,0};
        r.process_id=GetProcessId(process);
        lstrcpyW(r.image,L"NTCON");
        if(r.display_state==MANAGEMENT_IDLE) {
            DWORD pending,tasks;
            r.actions=MANAGEMENT_CAN_CLOSE;
            if(!OpenNtBaseServiceFrontendUsage(c,r.process_id,r.key.generation,&pending,&tasks) &&
                (pending || tasks))r.display_state=MANAGEMENT_BUSY;
        }
    }
    return append(s,&r);
}
static DWORD worker(Snapshot *s,Watch *w)
{
    Row r={0};
    uint64_t epoch=w->service->management_epoch;
    HANDLE process=w->process.ProcessHandle;
    r.key=(Key){epoch,MANAGEMENT_WORKER,w->process.SequenceNumber,0};
    r.process_id=GetProcessId(process);
    r.started_filetime=((uint64_t)w->started.dwHighDateTime<<32)|w->started.dwLowDateTime;
    r.state=VDM_READY;
    if(w->wow) {
        r.kind=MANAGEMENT_KIND_WIN16;
        DWORD error=wow_tasks(w,s,&r,NULL);
        if(error)return error;
    } else {
        if(w->kind==OPENNT_BASE_WORKER_NATIVE) {
            r.kind=MANAGEMENT_KIND_WIN32;
            native_tasks(w,&r,NULL);
        } else dos_tasks(w,&r,NULL);
        OPENNT_FRONTEND_ASSOCIATION *a=w->frontend_association;
        /* Preserve only scalar hints for a missing parent. Depth is assigned
         * during projection, so its capture slot holds the owner's PID. */
        if(a && a->embedded) {
            r.parent=(Key){epoch,MANAGEMENT_VM_FRONTEND,a->owner_generation,a->identity};
            r.depth=a->owner_pid;
            r.frontend_vm=a->vm;
        } else if(w->frontend_root_generation) {
            r.parent=(Key){epoch,MANAGEMENT_FRONTEND,w->frontend_root_generation,0};
            r.depth=w->frontend_root_pid;
        }
    }
    if(w->close_kind!=WORKER_CLOSE_NONE || (r.state&0x80000000u) ||
        WaitForSingleObject(process,0)!=WAIT_TIMEOUT) {
        r.state|=0x80000000u;
        r.display_state=MANAGEMENT_CLOSING;
    } else {
        r.actions=MANAGEMENT_CAN_CLOSE;
        r.display_state=!r.state ? MANAGEMENT_UNKNOWN : r.stack_depth ? MANAGEMENT_BUSY : MANAGEMENT_IDLE;
    }
    if(!*r.image)lstrcpyW(r.image,r.stack_depth ? L"<UNKNOWN>" : L"<EMPTY>");
    return append(s,&r);
}
static DWORD collect(Service *service,Snapshot *s)
{
    DWORD error;
    SERVICE_EACH_CONNECTION(c,service)
        if(c->frontend.capability && (error=frontend(s,&c->frontend)))return error;
    EACH(p,service->frontend_instances) {
        OPENNT_FRONTEND_INSTANCE *f=CONTAINING_RECORD(p,OPENNT_FRONTEND_INSTANCE,instance_link);
        if(f->embedded && (error=frontend(s,f)))return error;
    }
    EACH(p,service->worker_watches) {
        Watch *w=CONTAINING_RECORD(p,Watch,link);
        if(!w->native_gui_launcher && (error=worker(s,w)))return error;
    }
    error=service_observation_native_tree(service,&s->rows,&s->count,&s->capacity);
    if(error)return error;
    EACH(p,service->gui_records) {
        Request *g=CONTAINING_RECORD(p,Request,link);
        if(g->completed || !g->gui_process || WaitForSingleObject(g->gui_process,0)!=WAIT_TIMEOUT)continue;
        Row r={0};
        r.key=(Key){service->management_epoch,MANAGEMENT_GUI_TARGET,g->worker_generation,g->request};
        r.process_id=g->process_id;
        r.task=g->request;
        r.kind=machine_kind(g);
        r.display_state=MANAGEMENT_BUSY;
        r.started_filetime=win32_process_observation_created(g->gui_process);
        lstrcpynW(r.image,g->image,ARRAYSIZE(r.image));
        if((error=append(s,&r)))return error;
    }
    return 0;
}

/* A key index on owned rows joins parent facts and direct GUI aliases after
 * unlocking. Keys are immutable until all native parent lookups are done. */
typedef struct Node {
    Row *row;
    struct Node *parent,*child,*next;
    BOOL hidden;
    uint32_t ordinal;
} Node;
static int key_order(const Key *x,const Key *y)
{
    if(x->category!=y->category)return x->category<y->category ? -1 : 1;
    if(x->generation!=y->generation)return x->generation<y->generation ? -1 : 1;
    return (x->object>y->object)-(x->object<y->object);
}
static int by_key(const void *a,const void *b)
{
    return key_order(&(*(Node *const *)a)->row->key,&(*(Node *const *)b)->row->key);
}
static int by_owner(const void *a,const void *b)
{
    Node *x=*(Node *const *)a,*y=*(Node *const *)b;
    int order=key_order(&x->row->parent,&y->row->parent);
    return order ? order : (x>y)-(x<y);
}
static Node *lookup(Node **index,uint32_t n,Key key)
{
    Row r;
    r.key=key;
    Node probe,*ptr=&probe;
    probe.row=&r;
    Node **match=bsearch(&ptr,index,n,sizeof(*index),by_key);
    return match ? *match : NULL;
}
static unsigned group(Row *r)
{
    switch(r->key.category) {
    case MANAGEMENT_FRONTEND:return 0;
    case MANAGEMENT_VM_FRONTEND:return 1;
    case MANAGEMENT_WORKER:return r->kind==MANAGEMENT_KIND_WIN16 ? 2 : 4;
    default:return 3;
    }
}
static int by_time(const void *a,const void *b)
{
    Row *x=(*(Node *const *)a)->row,*y=(*(Node *const *)b)->row;
    if(group(x)!=group(y))return (int)group(x)-(int)group(y);
    if((x->started_filetime==0)!=(y->started_filetime==0))return x->started_filetime ? -1 : 1;
    if(x->started_filetime!=y->started_filetime)return x->started_filetime<y->started_filetime ? -1 : 1;
    uint32_t left=(*(Node *const *)a)->ordinal,right=(*(Node *const *)b)->ordinal;
    return (left>right)-(left<right);
}
static DWORD project(Snapshot *s,Row **out,uint32_t *count)
{
    uint32_t n=s->count,roots=0,used=0,missing=0;
    if(!n)return 0;
    Node *nodes=calloc(n,sizeof(*nodes)+sizeof(Node *));
    if(!nodes)return ERROR_NOT_ENOUGH_MEMORY;
    Node **index=(Node **)(nodes+n);
    for(uint32_t i=0;i<n;++i) {
        nodes[i].row=s->rows+i;
        nodes[i].ordinal=i;
        index[i]=nodes+i;
    }
    qsort(index,n,sizeof(*index),by_key);
    for(uint32_t i=n;i--;) {
        Node *x=nodes+i;
        Row *r=x->row;
        if(r->parent.category)x->parent=lookup(index,n,r->parent);
        if(x->parent) {
            x->next=x->parent->child;
            x->parent->child=x;
            Row *parent=x->parent->row;
            if(parent->key.category==MANAGEMENT_VM_FRONTEND && parent->display_state==MANAGEMENT_IDLE &&
                r->stack_depth)parent->display_state=MANAGEMENT_BUSY;
        } else if(r->key.category==MANAGEMENT_NATIVE_TASK && r->task) {
            Key gui={r->key.instance,MANAGEMENT_GUI_TARGET,r->key.generation,r->task};
            Node *alias=lookup(index,n,gui);
            if(alias) {
                alias->hidden=TRUE;
                r->kind=alias->row->kind;
                x->next=alias;
            }
        }
    }
    /* Each surviving orphan group has at least one worker, so the original
     * n pointer slots suffice for both real and missing roots. */
    for(uint32_t i=0;i<n;++i) {
        Node *x=nodes+i;
        if(!x->parent && x->row->key.category==MANAGEMENT_WORKER && x->row->parent.category)
            index[missing++]=x;
    }
    typedef struct { Node node; Row row; } MissingRoot;
    MissingRoot *lost=NULL;
    if(missing) {
        qsort(index,missing,sizeof(*index),by_owner);
        for(uint32_t i=0;i<missing;++i)
            if(!i || key_order(&index[i-1]->row->parent,&index[i]->row->parent))++roots;
        lost=calloc(roots,sizeof(*lost));
        if(!lost) {free(nodes);return ERROR_NOT_ENOUGH_MEMORY;}
        roots=0;
        for(uint32_t i=0;i<missing;) {
            Node *first=index[i];
            Node *root=&lost[roots].node;
            Row *r=root->row=&lost[roots].row;
            r->key=first->row->parent;
            r->display_state=MANAGEMENT_MISSING;
            r->frontend_vm=first->row->frontend_vm;
            r->process_id=first->row->depth;
            if(r->key.category==MANAGEMENT_FRONTEND)lstrcpyW(r->image,L"NTCON <MISSING>");
            root->ordinal=first->ordinal;
            Node **tail=&root->child;
            do {
                Node *member=index[i++];
                *tail=member;
                member->parent=root;
                tail=&member->next;
            } while(i<missing && !key_order(&index[i]->row->parent,&r->key));
            index[roots++]=root;
        }
    }
    uint32_t extra=roots;
    for(uint32_t i=0;i<n;++i) {
        Node *x=nodes+i;
        if(x->hidden || x->parent)continue;
        if(x->next) {
            x->row->key=x->next->row->key;
            x->next=NULL;
        }
        index[roots++]=x;
    }
    qsort(index,roots,sizeof(*index),by_time);
    Row *result=malloc(((size_t)n+extra)*sizeof(*result));
    if(!result) {free(lost);free(nodes);return ERROR_NOT_ENOUGH_MEMORY;}
    for(uint32_t i=0;i<roots;++i) {
        Node *x=index[i];
        while(x) {
            Row *r=x->row;
            r->depth=x->parent ? x->parent->row->depth+1 : 0;
            r->parent=x->parent ? x->parent->row->key : (Key){0};
            if(r->key.category==MANAGEMENT_WORKER)r->frontend_vm=0;
            result[used++]=*r;
            if(x->child)x=x->child;
            else {
                while(x && !x->next)x=x->parent;
                if(x)x=x->next;
            }
        }
    }
    free(lost);
    free(nodes);
    *out=result;
    *count=used;
    return 0;
}
DWORD OpenNtBaseServiceSnapshotCopy(Service *service,uint64_t *epoch,Row **entries,uint32_t *count)
{
    if(!epoch || !entries || !count)return ERROR_INVALID_PARAMETER;
    *epoch=*count=0;
    *entries=NULL;
    if(!service)return ERROR_INVALID_PARAMETER;
    Snapshot s={0};
    EnterCriticalSection(&service->lock);
    service_observation_prune(service);
    DWORD error=collect(service,&s);
    uint64_t captured=service->management_epoch;
    LeaveCriticalSection(&service->lock);
    if(!error)error=project(&s,entries,count);
    if(!error)*epoch=captured;
    free(s.rows);
    return error;
}
