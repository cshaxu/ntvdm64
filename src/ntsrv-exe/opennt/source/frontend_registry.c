#include "frontend.h"
Frontend *service_frontend_by_identity(Service *s,uint64_t n){
    ROOTS(f)if(f->key.instance==n)return f;
    return NULL;
}
Frontend *service_find_frontend(Peer *c,const common_frontend_key *key){
    Frontend *f=key?service_frontend_by_identity(c->service,key->instance):NULL;
    return f && f->owner==c && key->generation==id(c)?f:NULL;
}
BOOL service_frontend_open(const Frontend *f){
    return f && f->registered && !f->closing && !f->close_requested && !f->terminal_retire && alive(f->owner->process.ProcessHandle);
}
Frontend *service_frontend_by_capability(Service *s,HANDLE cap){
    ROOTS(f)if(cap && s->compare_handles(f->capability,cap) && service_frontend_open(f))return f;
    return NULL;
}
BOOL service_frontend_contains(const Link *a,const Link *b){
    for(;b;b=b->parent)if(a==b)return TRUE;
    return FALSE;
}
void service_release_frontend_association(Link *a){
    while(a && !--a->references){
        Link *parent=a->parent;
        HeapFree(GetProcessHeap(),0,a);
        a=parent;
    }
}
DWORD service_publish_frontend(Frontend *f){
    Peer *c=f->owner;
    Service *s=c->service;
    if(s->next_frontend_instance==UINT64_MAX)return ERROR_ARITHMETIC_OVERFLOW;
    if(f->registered)return ERROR_ALREADY_EXISTS;
    Link *a=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*a));
    if(!a)return ERROR_NOT_ENOUGH_MEMORY;
    if(!(f->state_changed=CreateEventW(NULL,FALSE,FALSE,NULL))){
        DWORD error=GetLastError();HeapFree(GetProcessHeap(),0,a);return error;
    }
    a->references=1;
    a->identity=f->key.instance=++s->next_frontend_instance;
    a->owner_generation=f->key.generation=id(c);
    a->owner_pid=GetProcessId(c->process.ProcessHandle);
    a->vm=f->location.vm;a->embedded=f->embedded;
    Watch *w=service_find_worker_watch(s,id(c));
    if(f->embedded && w && (a->parent=w->frontend_association))++a->parent->references;
    f->association=a;f->registered=TRUE;
    InsertTailList(&s->frontend_instances,&f->instance_link);
    return 0;
}
DWORD service_bind_frontend_watch(Watch *w,Frontend *f){
    Service *s=f->owner->service;
    Link *a=f->association;
    if(w->frontend_association)return w->frontend_association==a?0:ERROR_ACCESS_DENIED;
    ROOTS(child)if(child->embedded && child->key.generation==w->process.SequenceNumber &&
        service_frontend_contains(child->association,a))return ERROR_ACCESS_DENIED;
    ROOTS(child)if(child->embedded && child->key.generation==w->process.SequenceNumber && !child->association->parent){
        child->association->parent=a;++a->references;
    }
    w->frontend_association=a;++a->references;
    if(f->close_requested && !w->close_kind)w->close_kind=WORKER_CLOSE_CONSOLE;
    w->frontend_root_generation=a->owner_generation;w->frontend_root_pid=a->owner_pid;
    return 0;
}
DWORD service_bind_worker_root(Service *s,HANDLE worker,Frontend *f){
    WATCHES(w)if(s->compare_handles(w->process.ProcessHandle,worker))return service_bind_frontend_watch(w,f);
    return ERROR_NOT_FOUND;
}
uint64_t service_worker_root(Peer *c){
    Watch *w=service_find_worker_watch(c->service,id(c));
    return w && w->frontend_association?w->frontend_association->identity:0;
}
BOOL service_root_has_worker(Peer *c){
    Service *s=c->service;
    WATCHES(w)if(service_frontend_contains(c->frontend.association,w->frontend_association) && alive(w->process.ProcessHandle))return TRUE;
    return FALSE;
}
DWORD OpenNtBaseServiceValidateNativeFrontend(ARGS,const common_frontend_key *key){
    INSTANCE;
    DONE(f->embedded?ERROR_ACCESS_DENIED:0);
}
DWORD OpenNtBaseServiceRegisterEmbeddedFrontend(ARGS,const common_protocol_frontend_location *loc,common_frontend_key *key,HANDLE *notify,HANDLE *changed){
    *notify=*changed=NULL;*key=(common_frontend_key){0};
    LOCK;
    if(!service_find_worker_watch(s,gen) || (!c->native_worker && !c->process.fVDM))DONE(ERROR_ACCESS_DENIED);
    ROOTS(old)if(old->owner==c && old->embedded && old->location.vm==loc->vm)DONE(ERROR_ALREADY_EXISTS);
    Frontend *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));
    if(!f)DONE(ERROR_NOT_ENOUGH_MEMORY);
    f->owner=c;f->embedded=TRUE;f->location=*loc;
    DWORD e=service_allocate_console(s,&f->console);
    if(!e && !(f->capability=CreateEventW(NULL,TRUE,FALSE,NULL)))e=GetLastError();
    if(!e)e=service_publish_frontend(f);
    if(!e)e=copy(f->capability,notify,SYNCHRONIZE);
    if(!e)e=copy(f->state_changed,changed,SYNCHRONIZE);
    if(e){
        if(f->registered)RemoveEntryList(&f->instance_link);
        service_release_frontend_association(f->association);
        lib_win32_handle_discard(notify);lib_win32_handle_discard(&f->state_changed);lib_win32_handle_discard(&f->capability);HeapFree(GetProcessHeap(),0,f);
    }else *key=f->key;
    DONE(e);
}

void service_delete_console_context(Context *ctx){
    RemoveEntryList(&ctx->link);lib_win32_handle_discard(&ctx->capability);HeapFree(GetProcessHeap(),0,ctx);
}
DWORD service_acquire_console_context(Frontend *f,HANDLE console,DWORD origin,HANDLE *cap){
    Service *s=f->owner->service;
    CONTEXTS(ctx)if(ctx->root==f && ctx->console==console && ctx->worker_generation==origin)
        return copy(ctx->capability,cap,SYNCHRONIZE);
    Context *ctx=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ctx));
    if(!ctx)return ERROR_NOT_ENOUGH_MEMORY;
    ctx->root=f;ctx->console=console;ctx->worker_generation=origin;
    InsertTailList(&s->console_contexts,&ctx->link);
    ctx->capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    DWORD e=ctx->capability?copy(ctx->capability,cap,SYNCHRONIZE):GetLastError();
    if(e)service_delete_console_context(ctx);
    return e;
}
DWORD OpenNtBaseServiceAcquireConsoleContext(ARGS,HANDLE frontend,HANDLE *cap){
    *cap=NULL;
    LOCK;
    Frontend *f=service_frontend_by_capability(s,frontend);
    if(!f || c->wow || (f->owner!=c && c->retained_frontend_root!=f->key.instance && service_worker_root(c)!=f->key.instance))DONE(ERROR_ACCESS_DENIED);
    if(f->embedded && f->owner==c)DONE(service_acquire_console_context(f,f->console,0,cap));
    DONE(service_acquire_console_context(f,c->console,c->process.fVDM || c->native_worker?gen:c->execution_worker_generation,cap));
}
DWORD OpenNtBaseServiceJoinFrontend(ARGS,HANDLE cap,HANDLE execution,HANDLE *process,DWORD *generation){
    *process=NULL;*generation=0;
    LOCK;
    Frontend *f=service_frontend_by_capability(s,cap);
    if(!f){ROOTS(old)if(cap && s->compare_handles(old->capability,cap))DONE(ERROR_PIPE_NOT_CONNECTED);}
    if(!f || c->wow || ((c->registered_worker || c->native_worker) && service_worker_root(c)!=f->key.instance) || c->pending_creation ||
        (c->retained_frontend_root && c->retained_frontend_root!=f->key.instance))DONE(ERROR_ACCESS_DENIED);
    HANDLE console=f->embedded?f->console:f->owner->console;
    DWORD origin=0;
    BOOL found=!execution;
    CONTEXTS(ctx)if(execution && ctx->root==f && s->compare_handles(ctx->capability,execution)){
        console=ctx->console;origin=ctx->worker_generation;found=TRUE;
    }
    if(!found)DONE(ERROR_ACCESS_DENIED);
    DWORD e=copy(f->owner->process.ProcessHandle,process,RIGHTS);
    if(!e){
        *generation=f->key.generation;c->retained_frontend_root=f->key.instance;
        if(!c->registered_worker && !c->native_worker)c->console=console;
        c->execution_worker_generation=origin;
    }
    DONE(e);
}
DWORD service_prepare_parent_resume(Peer *c,uint64_t n,BOOL *native){
    if(!c->dos_completion_read || n!=c->retained_frontend_root)return ERROR_INVALID_STATE;
    Peer *p=service_connection_by_generation(c->service,c->execution_worker_generation);
    if(!p || p->worker_failed)return ERROR_PROCESS_ABORTED;
    if((*native=p->native_worker)){
        if(service_worker_root(p)!=n || !p->native_inflight)return ERROR_INVALID_STATE;
        c->selected_native_generation=id(p);
    }else if(!p->process.fVDM)return ERROR_PROCESS_ABORTED;
    c->console=p->console;
    return 0;
}

/* The work event is level-triggered. Keep pending joins visible while a route
 * is in flight, including during a two-sided disconnection. */
DWORD service_refresh_instance_work(Frontend *f){
    Route *r=f->io_route;
    BOOL work=(f->native.join_caller && !f->native.join_decision) ||
        (r && (r->io_releasing?!r->io_frontend_closed:!r->pipe && !r->delivered));
    if(work?SetEvent(f->capability):ResetEvent(f->capability))return 0;
    DWORD e=GetLastError();
    f->closing=TRUE;SetEvent(f->state_changed);wake(f->owner->service);
    return e;
}
DWORD service_refresh_frontend_work(Peer *c){return service_refresh_instance_work(&c->frontend);}
static Route *route_for(Peer *c){
    Service *s=c->service;
    ROUTES(r)if(r->worker && s->compare_handles(r->worker,c->process.ProcessHandle))return r;
    return NULL;
}
void service_clear_frontend_channel(Peer *c){
    lib_win32_handle_discard(&c->channel_frontend);lib_win32_handle_discard(&c->frontend_execution);
    c->channel_worker_generation=0;c->frontend_channel_root=0;
}
static void release_route(Route *r){
    Frontend *f=r->root;
    if(f && f->io_route==r){
        f->io_route=NULL;
        service_refresh_instance_work(f);
        SetEvent(f->state_changed);wake(f->owner->service);
    }
    lib_win32_handle_discard(&r->pipe);lib_win32_handle_discard(&r->ready);
    r->delivered=r->io_requested=r->io_release_ordered=r->io_releasing=FALSE;
}
void service_delete_frontend(Route *r){
    release_route(r);RemoveEntryList(&r->link);lib_win32_handle_discard(&r->worker);HeapFree(GetProcessHeap(),0,r);
}
void service_depart_worker(Route *r){
    /* Worker loss cannot acknowledge the frontend's outstanding detach. */
    if(r->io_releasing && !r->io_frontend_closed)lib_win32_handle_discard(&r->worker);
    else service_delete_frontend(r);
}
void service_prune_cancelled_frontends(Service *s){
    ROUTES(r)if(r->worker && !alive(r->worker))service_depart_worker(r);
    wake(s);
}
static void cancel(Route *r){
    if(!r->worker || (r->io_worker_closed && r->io_frontend_closed))service_delete_frontend(r);
    else {release_route(r);r->root=NULL;}
}
void service_clear_frontend(Peer *c){
    Service *s=c->service;
    ROUTES(r)if(r->root && (r->root->owner==c ||
        (!r->native_worker && r->request==id(c) && !r->delivered && !r->io_worker_closed)))cancel(r);
    wake(s);
}
DWORD OpenNtBaseServiceRequestFrontend(ARGS,HANDLE cap){
    LOCK;
    if(c->wow)DONE(ERROR_NOT_READY);
    Frontend *f=service_frontend_by_capability(s,cap);
    if(!f)DONE(ERROR_ACCESS_DENIED);
    if(f->owner!=c && c->retained_frontend_root!=f->key.instance){
        BOOL member=FALSE;
        for(DWORD i=0;i<f->owner->console_member_count;++i)
            if(s->compare_handles(c->process.ProcessHandle,f->owner->console_member_processes[i]))member=TRUE;
        if(c->retained_frontend_root || !member)DONE(ERROR_ACCESS_DENIED);
    }
    HANDLE h=NULL;
    DWORD e=OpenNtBaseServiceRetainCommandWorker(c,pid,gen,&h);
    if(e)DONE(e);
    Watch *w=NULL;
    WATCHES(p)if(s->compare_handles(p->process.ProcessHandle,h))w=p;
    if((w && (w->native_gui_launcher || w->wow)) || (!w && !c->reservation)){lib_win32_handle_discard(&h);DONE(ERROR_ACCESS_DENIED);}
    BOOL native=(w?w->kind:c->reservation_kind)==OPENNT_BASE_WORKER_NATIVE;
    Route *r=NULL;
    ROUTES(old)if(old->worker && s->compare_handles(old->worker,h))r=old;
    if(r){
        lib_win32_handle_discard(&h);
        if(r->root!=f)DONE(ERROR_ACCESS_DENIED);
        if(!native && r->request==gen && (r->pipe || r->delivered))DONE(ERROR_ALREADY_EXISTS);
    }else{
        r=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*r));
        if(!r){lib_win32_handle_discard(&h);DONE(ERROR_NOT_ENOUGH_MEMORY);}
        if(w)e=service_bind_frontend_watch(w,f);
        if(e){lib_win32_handle_discard(&h);HeapFree(GetProcessHeap(),0,r);DONE(e);}
        r->worker=h;r->root=f;r->native_worker=native;
        InsertTailList(&s->frontend_routes,&r->link);
    }
    if(!r->io_requested)r->request=gen;
    if(!native)r->io_requested=TRUE;
    if(f->native.join_caller){
        r->io_requested=TRUE;
        if(!f->io_route){f->io_route=r;e=service_refresh_instance_work(f);}
    }
    wake(s);DONE(e);
}
DWORD OpenNtBaseServiceRegisterNativeBackend(ARGS,HANDLE cap){
    LOCK;
    if(!c->native_worker || (!cap && c->native_frontend_registered))DONE(ERROR_INVALID_STATE);
    if(cap){
        Route *r=route_for(c);
        if(!r || !r->root)DONE(ERROR_PIPE_NOT_CONNECTED);
        if(r->root!=service_frontend_by_capability(s,cap))DONE(ERROR_ACCESS_DENIED);
    }
    c->native_frontend_registered=TRUE;
    DONE(0);
}
DWORD OpenNtBaseServiceWorkerFrontendCapability(ARGS,HANDLE *cap){
    *cap=NULL;
    LOCK;
    Route *r=route_for(c);
    if(!c->native_worker && !c->process.fVDM)DONE(ERROR_ACCESS_DENIED);
    if(!r || !r->root || !r->delivered)DONE(ERROR_NOT_FOUND);
    DONE(copy(r->root->capability,cap,SYNCHRONIZE));
}
DWORD OpenNtBaseServiceWorkerIoReleaseEvent(ARGS,HANDLE *event){
    *event=NULL;
    LOCK;
    if(!c->native_frontend_registered || !c->native_worker)DONE(ERROR_ACCESS_DENIED);
    if(!c->worker_io_release && !(c->worker_io_release=CreateEventW(NULL,FALSE,FALSE,NULL)))DONE(GetLastError());
    DONE(copy(c->worker_io_release,event,SYNCHRONIZE));
}
DWORD service_authorize_worker_io(Peer *c,DWORD pid){
    Route *r=route_for(c);
    if(!r || !r->root)return ERROR_PIPE_NOT_CONNECTED;
    if(GetProcessId(r->worker)!=pid)return ERROR_ACCESS_DENIED;
    if(r->io_release_ordered)return ERROR_BUSY;
    Route *old=r->root->io_route;
    if(old && old!=r && old->native_worker && !old->io_releasing){
        Peer *p;
        SERVICE_EACH_CONNECTION(p,c->service)if(c->service->compare_handles(p->process.ProcessHandle,old->worker)){
            old->io_release_ordered=TRUE;
            if(p->worker_io_release)SetEvent(p->worker_io_release);
        }
    }
    r->io_requested=TRUE;
    return 0;
}
DWORD OpenNtBaseServiceWorkerIoCheckpoint(ARGS,DWORD reason,DWORD request,DWORD *decision){
    *decision=COMMON_PROTOCOL_WORKER_IO_KEEP;
    LOCK;
    Route *r=route_for(c);
    if(!r || !r->root)DONE(ERROR_ACCESS_DENIED);
    if(r->native_worker){
        if(reason!=COMMON_PROTOCOL_WORKER_IO_CHECKPOINT_COMPLETE)DONE(ERROR_ACCESS_DENIED);
        DWORD count=0;BOOL found=FALSE;
        EACH(OPENNT_BASE_WIN32RECORD,item,c->win32records,link)if(!item->completed){
            ++count;if(item->request==request)found=TRUE;
        }
        if(!found)DONE(ERROR_INVALID_STATE);
        /* The native target may exit while its nested DOS child owns I/O. */
        if(count>1 || r!=r->root->io_route)DONE(0);
    }else if(reason!=COMMON_PROTOCOL_WORKER_IO_CHECKPOINT_PAUSE || r!=r->root->io_route)DONE(ERROR_ACCESS_DENIED);
    r->io_release_ordered=TRUE;*decision=COMMON_PROTOCOL_WORKER_IO_RELEASE;
    DONE(0);
}
DWORD OpenNtBaseServiceWorkerIoTransition(ARGS,DWORD action){
    LOCK;
    if(c->wow || (!c->native_worker && !c->process.fVDM && !c->registered_worker))DONE(ERROR_ACCESS_DENIED);
    for(;;){
        Route *r=route_for(c);
        if(!r || !r->root)DONE(ERROR_PIPE_NOT_CONNECTED);
        Frontend *f=r->root;
        if(action==COMMON_PROTOCOL_WORKER_IO_ACQUIRE){
            if(r->io_release_ordered)DONE(ERROR_BUSY);
            if(!r->native_worker && c->process.fVDM){
                DWORD e=service_authorize_worker_io(c,pid);
                if(e)DONE(e);
            }
            if(!r->io_requested)DONE(ERROR_ACCESS_DENIED);
            if(!f->io_route || f->io_route==r){
                f->io_route=r;r->io_worker_closed=r->io_frontend_closed=FALSE;
                DONE(service_refresh_instance_work(f));
            }
        }else{
            if(f->io_route!=r || !r->io_release_ordered)DONE(ERROR_ACCESS_DENIED);
            if(action==COMMON_PROTOCOL_WORKER_IO_RELEASE_BEGIN){
                r->io_releasing=TRUE;DONE(service_refresh_instance_work(f));
            }
            if(action!=COMMON_PROTOCOL_WORKER_IO_RELEASED || !r->io_releasing)DONE(ERROR_INVALID_STATE);
            r->io_worker_closed=TRUE;
            if(r->io_frontend_closed){
                /* DOS resumes on its own. The completed launcher cannot cancel that next attachment. */
                if(!r->native_worker)r->request=gen;
                release_route(r);DONE(0);
            }
        }
        SleepConditionVariableCS(&s->frontend_changed,&s->lock,INFINITE);
        if(!OpenNtBaseServicePeer(c,pid,gen))DONE(ERROR_ACCESS_DENIED);
    }
}
DWORD OpenNtBaseServiceFrontendIoDisconnectedInstance(ARGS,const common_frontend_key *key){
    INSTANCE;
    Route *r=f->io_route;
    if(r && r->io_releasing){
        if(!alive(r->worker))service_delete_frontend(r);
        else {r->io_frontend_closed=TRUE;wake(s);}
    }
    DONE(service_refresh_instance_work(f));
}
DWORD OpenNtBaseServiceFrontendRequestInstance(ARGS,const common_frontend_key *key,DWORD *request,HANDLE *worker){
    *request=0;*worker=NULL;
    INSTANCE;
    Route *r=f->io_route;
    if(r && r->io_releasing)DONE(0);
    if(!r || !alive(r->worker) || r->pipe || r->delivered)DONE(ERROR_NOT_FOUND);
    DWORD e=copy(r->worker,worker,RIGHTS);
    if(!e)*request=r->request;
    DONE(e);
}
DWORD OpenNtBaseServiceAttachFrontendRequestInstance(ARGS,const common_frontend_key *key,DWORD request,HANDLE pipe,HANDLE ready){
    INSTANCE;
    Route *r=f->io_route;
    if(!r || r->request!=request)DONE(ERROR_ACCESS_DENIED);
    if(r->pipe || r->delivered)DONE(ERROR_ALREADY_EXISTS);
    EVENT_BASIC_INFORMATION info;
    if(GetFileType(pipe)!=FILE_TYPE_PIPE || NtQueryEvent(ready,EventBasicInformation,&info,sizeof(info),NULL)<0 ||
        info.EventType!=NotificationEvent)DONE(ERROR_INVALID_PARAMETER);
    DWORD e=copy(pipe,&r->pipe,0);
    if(!e)e=copy(ready,&r->ready,SYNCHRONIZE);
    if(e)lib_win32_handle_discard(&r->pipe);
    wake(s);DONE(e?e:service_refresh_instance_work(f));
}
DWORD OpenNtBaseServiceAttachFrontend(ARGS,HANDLE pipe,HANDLE ready){
    return OpenNtBaseServiceAttachFrontendRequestInstance(c,pid,gen,&c->frontend.key,gen,pipe,ready);
}
static DWORD take(ARGS,HANDLE *pipe,HANDLE *process,DWORD *generation,HANDLE *ready,BOOL wait){
    *pipe=*process=*ready=NULL;*generation=0;
    LOCK;
    for(;;){
        Route *r=route_for(c);
        if(!alive(c->process.ProcessHandle) || (!c->registered_worker && !c->native_worker && !c->process.fVDM))DONE(ERROR_ACCESS_DENIED);
        if(!r || c->wow)DONE(ERROR_NOT_READY);
        if(!r->root)DONE(r->native_worker?ERROR_NOT_READY:ERROR_PIPE_NOT_CONNECTED);
        if(r->delivered)DONE(ERROR_ALREADY_EXISTS);
        if(r->pipe){
            DWORD e=copy(r->root->owner->process.ProcessHandle,process,RIGHTS);
            if(e)DONE(e);
            *generation=r->root->key.generation;
            *pipe=r->pipe;*ready=r->ready;r->pipe=r->ready=NULL;r->delivered=TRUE;
            DONE(0);
        }
        if(!wait)DONE(ERROR_NOT_READY);
        SleepConditionVariableCS(&s->frontend_changed,&s->lock,INFINITE);
        if(!OpenNtBaseServicePeer(c,pid,gen))DONE(ERROR_ACCESS_DENIED);
    }
}
DWORD OpenNtBaseServiceTakeFrontend(ARGS,HANDLE *pipe,HANDLE *process,DWORD *generation,HANDLE *ready){
    return take(c,pid,gen,pipe,process,generation,ready,FALSE);
}
DWORD OpenNtBaseServiceWaitFrontend(ARGS,HANDLE *pipe,HANDLE *process,DWORD *generation,HANDLE *ready){
    return take(c,pid,gen,pipe,process,generation,ready,TRUE);
}
