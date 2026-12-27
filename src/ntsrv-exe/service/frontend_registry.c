#include "frontend.h"
ntsrv_exe_frontend_t *ntsrv_exe_service_frontend_by_identity(ntsrv_exe_service_t *s,uint64_t n){
    NTSRV_EXE_ROOTS(f)if(f->key.instance==n)return f;
    return NULL;
}
ntsrv_exe_frontend_t *ntsrv_exe_service_find_frontend(ntsrv_exe_peer_t *c,const common_frontend_key *key){
    ntsrv_exe_frontend_t *f=key?ntsrv_exe_service_frontend_by_identity(c->service,key->instance):NULL;
    return f && f->owner==c && key->generation==ntsrv_exe_id(c)?f:NULL;
}
BOOL ntsrv_exe_service_frontend_open(const ntsrv_exe_frontend_t *f){
    return f && f->registered && !f->closing && !f->close_requested && !f->terminal_retire && ntsrv_exe_alive(f->owner->process.ProcessHandle);
}
ntsrv_exe_frontend_t *ntsrv_exe_service_frontend_by_capability(ntsrv_exe_service_t *s,HANDLE cap){
    NTSRV_EXE_ROOTS(f)if(cap && s->compare_handles(f->capability,cap) && ntsrv_exe_service_frontend_open(f))return f;
    return NULL;
}
BOOL ntsrv_exe_service_frontend_contains(const ntsrv_exe_link_t *a,const ntsrv_exe_link_t *b){
    for(;b;b=b->parent)if(a==b)return TRUE;
    return FALSE;
}
void ntsrv_exe_service_release_frontend_association(ntsrv_exe_link_t *a){
    while(a && !--a->references){
        ntsrv_exe_link_t *parent=a->parent;
        HeapFree(GetProcessHeap(),0,a);
        a=parent;
    }
}
DWORD ntsrv_exe_service_publish_frontend(ntsrv_exe_frontend_t *f){
    ntsrv_exe_peer_t *c=f->owner;
    ntsrv_exe_service_t *s=c->service;
    if(s->next_frontend_instance==UINT64_MAX)return ERROR_ARITHMETIC_OVERFLOW;
    if(f->registered)return ERROR_ALREADY_EXISTS;
    ntsrv_exe_link_t *a=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*a));
    if(!a)return ERROR_NOT_ENOUGH_MEMORY;
    if(!(f->state_changed=CreateEventW(NULL,FALSE,FALSE,NULL))){
        DWORD error=GetLastError();HeapFree(GetProcessHeap(),0,a);return error;
    }
    a->references=1;
    a->identity=f->key.instance=++s->next_frontend_instance;
    a->owner_generation=f->key.generation=ntsrv_exe_id(c);
    a->owner_pid=GetProcessId(c->process.ProcessHandle);
    a->vm=f->location.vm;a->embedded=f->embedded;
    ntsrv_exe_watch_t *w=ntsrv_exe_service_find_worker_watch(s,ntsrv_exe_id(c));
    if(f->embedded && w && (a->parent=w->frontend_association))++a->parent->references;
    f->association=a;f->registered=TRUE;
    InsertTailList(&s->frontend_instances,&f->instance_link);
    return 0;
}
DWORD ntsrv_exe_service_bind_frontend_watch(ntsrv_exe_watch_t *w,ntsrv_exe_frontend_t *f){
    ntsrv_exe_service_t *s=f->owner->service;
    ntsrv_exe_link_t *a=f->association;
    if(w->frontend_association)return w->frontend_association==a?0:ERROR_ACCESS_DENIED;
    NTSRV_EXE_ROOTS(child)if(child->embedded && child->key.generation==w->process.SequenceNumber &&
        ntsrv_exe_service_frontend_contains(child->association,a))return ERROR_ACCESS_DENIED;
    NTSRV_EXE_ROOTS(child)if(child->embedded && child->key.generation==w->process.SequenceNumber && !child->association->parent){
        child->association->parent=a;++a->references;
    }
    w->frontend_association=a;++a->references;
    if(f->close_requested && !w->close_kind)w->close_kind=NTSRV_EXE_WORKER_CLOSE_CONSOLE;
    w->frontend_root_generation=a->owner_generation;w->frontend_root_pid=a->owner_pid;
    return 0;
}
DWORD ntsrv_exe_service_bind_worker_root(ntsrv_exe_service_t *s,HANDLE worker,ntsrv_exe_frontend_t *f){
    NTSRV_EXE_WATCHES(w)if(s->compare_handles(w->process.ProcessHandle,worker))return ntsrv_exe_service_bind_frontend_watch(w,f);
    return ERROR_NOT_FOUND;
}
uint64_t ntsrv_exe_service_worker_root(ntsrv_exe_peer_t *c){
    ntsrv_exe_watch_t *w=ntsrv_exe_service_find_worker_watch(c->service,ntsrv_exe_id(c));
    return w && w->frontend_association?w->frontend_association->identity:0;
}
BOOL ntsrv_exe_service_root_has_worker(ntsrv_exe_peer_t *c){
    ntsrv_exe_service_t *s=c->service;
    NTSRV_EXE_WATCHES(w)if(ntsrv_exe_service_frontend_contains(c->frontend.association,w->frontend_association) && ntsrv_exe_alive(w->process.ProcessHandle))return TRUE;
    return FALSE;
}
DWORD ntsrv_exe_base_service_validate_native_frontend(NTSRV_EXE_ARGS,const common_frontend_key *key){
    NTSRV_EXE_INSTANCE;
    NTSRV_EXE_DONE(f->embedded?ERROR_ACCESS_DENIED:0);
}
DWORD ntsrv_exe_base_service_register_embedded_frontend(NTSRV_EXE_ARGS,const common_protocol_frontend_location *loc,common_frontend_key *key,HANDLE *notify,HANDLE *changed){
    *notify=*changed=NULL;*key=(common_frontend_key){0};
    NTSRV_EXE_LOCK;
    if(!ntsrv_exe_service_find_worker_watch(s,gen) || (!c->native_worker && !c->process.fVDM))NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    NTSRV_EXE_ROOTS(old)if(old->owner==c && old->embedded && old->location.vm==loc->vm)NTSRV_EXE_DONE(ERROR_ALREADY_EXISTS);
    ntsrv_exe_frontend_t *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));
    if(!f)NTSRV_EXE_DONE(ERROR_NOT_ENOUGH_MEMORY);
    f->owner=c;f->embedded=TRUE;f->location=*loc;
    DWORD e=ntsrv_exe_service_allocate_console(s,&f->console);
    if(!e && !(f->capability=CreateEventW(NULL,TRUE,FALSE,NULL)))e=GetLastError();
    if(!e)e=ntsrv_exe_service_publish_frontend(f);
    if(!e)e=ntsrv_exe_copy(f->capability,notify,SYNCHRONIZE);
    if(!e)e=ntsrv_exe_copy(f->state_changed,changed,SYNCHRONIZE);
    if(e){
        if(f->registered)RemoveEntryList(&f->instance_link);
        ntsrv_exe_service_release_frontend_association(f->association);
        lib_win32_handle_discard(notify);lib_win32_handle_discard(&f->state_changed);lib_win32_handle_discard(&f->capability);HeapFree(GetProcessHeap(),0,f);
    }else *key=f->key;
    NTSRV_EXE_DONE(e);
}

void ntsrv_exe_service_delete_console_context(ntsrv_exe_context_t *ctx){
    RemoveEntryList(&ctx->link);lib_win32_handle_discard(&ctx->capability);HeapFree(GetProcessHeap(),0,ctx);
}
DWORD ntsrv_exe_service_acquire_console_context(ntsrv_exe_frontend_t *f,HANDLE console,DWORD origin,HANDLE *cap){
    ntsrv_exe_service_t *s=f->owner->service;
    NTSRV_EXE_CONTEXTS(ctx)if(ctx->root==f && ctx->console==console && ctx->worker_generation==origin)
        return ntsrv_exe_copy(ctx->capability,cap,SYNCHRONIZE);
    ntsrv_exe_context_t *ctx=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ctx));
    if(!ctx)return ERROR_NOT_ENOUGH_MEMORY;
    ctx->root=f;ctx->console=console;ctx->worker_generation=origin;
    InsertTailList(&s->console_contexts,&ctx->link);
    ctx->capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    DWORD e=ctx->capability?ntsrv_exe_copy(ctx->capability,cap,SYNCHRONIZE):GetLastError();
    if(e)ntsrv_exe_service_delete_console_context(ctx);
    return e;
}
DWORD ntsrv_exe_base_service_acquire_console_context(NTSRV_EXE_ARGS,HANDLE frontend,HANDLE *cap){
    *cap=NULL;
    NTSRV_EXE_LOCK;
    ntsrv_exe_frontend_t *f=ntsrv_exe_service_frontend_by_capability(s,frontend);
    if(!f || c->wow || (f->owner!=c && c->retained_frontend_root!=f->key.instance && ntsrv_exe_service_worker_root(c)!=f->key.instance))NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    if(f->embedded && f->owner==c)NTSRV_EXE_DONE(ntsrv_exe_service_acquire_console_context(f,f->console,0,cap));
    NTSRV_EXE_DONE(ntsrv_exe_service_acquire_console_context(f,c->console,c->process.fVDM || c->native_worker?gen:c->execution_worker_generation,cap));
}
DWORD ntsrv_exe_base_service_join_frontend(NTSRV_EXE_ARGS,HANDLE cap,HANDLE execution,HANDLE *process,DWORD *generation){
    *process=NULL;*generation=0;
    NTSRV_EXE_LOCK;
    ntsrv_exe_frontend_t *f=ntsrv_exe_service_frontend_by_capability(s,cap);
    if(!f){NTSRV_EXE_ROOTS(old)if(cap && s->compare_handles(old->capability,cap))NTSRV_EXE_DONE(ERROR_PIPE_NOT_CONNECTED);}
    if(!f || c->wow || ((c->registered_worker || c->native_worker) && ntsrv_exe_service_worker_root(c)!=f->key.instance) || c->pending_creation ||
        (c->retained_frontend_root && c->retained_frontend_root!=f->key.instance))NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    HANDLE console=f->embedded?f->console:f->owner->console;
    DWORD origin=0;
    BOOL found=!execution;
    NTSRV_EXE_CONTEXTS(ctx)if(execution && ctx->root==f && s->compare_handles(ctx->capability,execution)){
        console=ctx->console;origin=ctx->worker_generation;found=TRUE;
    }
    if(!found)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    DWORD e=ntsrv_exe_copy(f->owner->process.ProcessHandle,process,NTSRV_EXE_RIGHTS);
    if(!e){
        *generation=f->key.generation;c->retained_frontend_root=f->key.instance;
        if(!c->registered_worker && !c->native_worker)c->console=console;
        c->execution_worker_generation=origin;
    }
    NTSRV_EXE_DONE(e);
}
DWORD ntsrv_exe_service_prepare_parent_resume(ntsrv_exe_peer_t *c,uint64_t n,BOOL *native){
    if(!c->dos_completion_read || n!=c->retained_frontend_root)return ERROR_INVALID_STATE;
    ntsrv_exe_peer_t *p=ntsrv_exe_service_connection_by_generation(c->service,c->execution_worker_generation);
    if(!p || p->worker_failed)return ERROR_PROCESS_ABORTED;
    if((*native=p->native_worker)){
        if(ntsrv_exe_service_worker_root(p)!=n || !p->native_inflight)return ERROR_INVALID_STATE;
        c->selected_native_generation=ntsrv_exe_id(p);
    }else if(!p->process.fVDM)return ERROR_PROCESS_ABORTED;
    c->console=p->console;
    return 0;
}

/* The work event is level-triggered. Keep pending joins visible while a route
 * is in flight, including during a two-sided disconnection. */
DWORD ntsrv_exe_service_refresh_instance_work(ntsrv_exe_frontend_t *f){
    ntsrv_exe_route_t *r=f->io_route;
    BOOL work=(f->native.join_caller && !f->native.join_decision) ||
        (r && (r->io_releasing?!r->io_frontend_closed:!r->pipe && !r->delivered));
    if(work?SetEvent(f->capability):ResetEvent(f->capability))return 0;
    DWORD e=GetLastError();
    f->closing=TRUE;SetEvent(f->state_changed);ntsrv_exe_wake(f->owner->service);
    return e;
}
DWORD ntsrv_exe_service_refresh_frontend_work(ntsrv_exe_peer_t *c){return ntsrv_exe_service_refresh_instance_work(&c->frontend);}
static ntsrv_exe_route_t *ntsrv_exe_route_for(ntsrv_exe_peer_t *c){
    ntsrv_exe_service_t *s=c->service;
    NTSRV_EXE_ROUTES(r)if(r->worker && s->compare_handles(r->worker,c->process.ProcessHandle))return r;
    return NULL;
}
void ntsrv_exe_service_clear_frontend_channel(ntsrv_exe_peer_t *c){
    lib_win32_handle_discard(&c->channel_frontend);lib_win32_handle_discard(&c->frontend_execution);
    c->channel_worker_generation=0;c->frontend_channel_root=0;
}
static void ntsrv_exe_release_route(ntsrv_exe_route_t *r){
    ntsrv_exe_frontend_t *f=r->root;
    if(f && f->io_route==r){
        f->io_route=NULL;
        ntsrv_exe_service_refresh_instance_work(f);
        SetEvent(f->state_changed);ntsrv_exe_wake(f->owner->service);
    }
    lib_win32_handle_discard(&r->pipe);lib_win32_handle_discard(&r->ready);
    r->delivered=r->io_requested=r->io_release_ordered=r->io_releasing=FALSE;
}
void ntsrv_exe_service_delete_frontend(ntsrv_exe_route_t *r){
    ntsrv_exe_release_route(r);RemoveEntryList(&r->link);lib_win32_handle_discard(&r->worker);HeapFree(GetProcessHeap(),0,r);
}
void ntsrv_exe_service_depart_worker(ntsrv_exe_route_t *r){
    /* Worker loss cannot acknowledge the frontend's outstanding detach. */
    if(r->io_releasing && !r->io_frontend_closed)lib_win32_handle_discard(&r->worker);
    else ntsrv_exe_service_delete_frontend(r);
}
void ntsrv_exe_service_prune_cancelled_frontends(ntsrv_exe_service_t *s){
    NTSRV_EXE_ROUTES(r)if(r->worker && !ntsrv_exe_alive(r->worker))ntsrv_exe_service_depart_worker(r);
    ntsrv_exe_wake(s);
}
static void ntsrv_exe_cancel(ntsrv_exe_route_t *r){
    if(!r->worker || (r->io_worker_closed && r->io_frontend_closed))ntsrv_exe_service_delete_frontend(r);
    else {ntsrv_exe_release_route(r);r->root=NULL;}
}
void ntsrv_exe_service_clear_frontend(ntsrv_exe_peer_t *c){
    ntsrv_exe_service_t *s=c->service;
    NTSRV_EXE_ROUTES(r)if(r->root && (r->root->owner==c ||
        (!r->native_worker && r->request==ntsrv_exe_id(c) && !r->delivered && !r->io_worker_closed)))ntsrv_exe_cancel(r);
    ntsrv_exe_wake(s);
}
DWORD ntsrv_exe_base_service_request_frontend(NTSRV_EXE_ARGS,HANDLE cap){
    NTSRV_EXE_LOCK;
    if(c->wow)NTSRV_EXE_DONE(ERROR_NOT_READY);
    ntsrv_exe_frontend_t *f=ntsrv_exe_service_frontend_by_capability(s,cap);
    if(!f)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    if(f->owner!=c && c->retained_frontend_root!=f->key.instance){
        BOOL member=FALSE;
        for(DWORD i=0;i<f->owner->console_member_count;++i)
            if(s->compare_handles(c->process.ProcessHandle,f->owner->console_member_processes[i]))member=TRUE;
        if(c->retained_frontend_root || !member)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    }
    HANDLE h=NULL;
    DWORD e=ntsrv_exe_base_service_retain_command_worker(c,pid,gen,&h);
    if(e)NTSRV_EXE_DONE(e);
    ntsrv_exe_watch_t *w=NULL;
    NTSRV_EXE_WATCHES(p)if(s->compare_handles(p->process.ProcessHandle,h))w=p;
    if((w && (w->native_gui_launcher || w->wow)) || (!w && !c->reservation)){lib_win32_handle_discard(&h);NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);}
    BOOL native=(w?w->kind:c->reservation_kind)==NTSRV_EXE_BASE_WORKER_NATIVE;
    ntsrv_exe_route_t *r=NULL;
    NTSRV_EXE_ROUTES(old)if(old->worker && s->compare_handles(old->worker,h))r=old;
    if(r){
        lib_win32_handle_discard(&h);
        if(r->root!=f)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
        if(!native && r->request==gen && (r->pipe || r->delivered))NTSRV_EXE_DONE(ERROR_ALREADY_EXISTS);
    }else{
        r=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*r));
        if(!r){lib_win32_handle_discard(&h);NTSRV_EXE_DONE(ERROR_NOT_ENOUGH_MEMORY);}
        if(w)e=ntsrv_exe_service_bind_frontend_watch(w,f);
        if(e){lib_win32_handle_discard(&h);HeapFree(GetProcessHeap(),0,r);NTSRV_EXE_DONE(e);}
        r->worker=h;r->root=f;r->native_worker=native;
        InsertTailList(&s->frontend_routes,&r->link);
    }
    if(!r->io_requested)r->request=gen;
    if(!native)r->io_requested=TRUE;
    if(f->native.join_caller){
        r->io_requested=TRUE;
        if(!f->io_route){f->io_route=r;e=ntsrv_exe_service_refresh_instance_work(f);}
    }
    ntsrv_exe_wake(s);NTSRV_EXE_DONE(e);
}
DWORD ntsrv_exe_base_service_register_native_backend(NTSRV_EXE_ARGS,HANDLE cap){
    NTSRV_EXE_LOCK;
    if(!c->native_worker || (!cap && c->native_frontend_registered))NTSRV_EXE_DONE(ERROR_INVALID_STATE);
    if(cap){
        ntsrv_exe_route_t *r=ntsrv_exe_route_for(c);
        if(!r || !r->root)NTSRV_EXE_DONE(ERROR_PIPE_NOT_CONNECTED);
        if(r->root!=ntsrv_exe_service_frontend_by_capability(s,cap))NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    }
    c->native_frontend_registered=TRUE;
    NTSRV_EXE_DONE(0);
}
DWORD ntsrv_exe_base_service_worker_frontend_capability(NTSRV_EXE_ARGS,HANDLE *cap){
    *cap=NULL;
    NTSRV_EXE_LOCK;
    ntsrv_exe_route_t *r=ntsrv_exe_route_for(c);
    if(!c->native_worker && !c->process.fVDM)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    if(!r || !r->root || !r->delivered)NTSRV_EXE_DONE(ERROR_NOT_FOUND);
    NTSRV_EXE_DONE(ntsrv_exe_copy(r->root->capability,cap,SYNCHRONIZE));
}
DWORD ntsrv_exe_base_service_worker_io_release_event(NTSRV_EXE_ARGS,HANDLE *event){
    *event=NULL;
    NTSRV_EXE_LOCK;
    if(!c->native_frontend_registered || !c->native_worker)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    if(!c->worker_io_release && !(c->worker_io_release=CreateEventW(NULL,FALSE,FALSE,NULL)))NTSRV_EXE_DONE(GetLastError());
    NTSRV_EXE_DONE(ntsrv_exe_copy(c->worker_io_release,event,SYNCHRONIZE));
}
DWORD ntsrv_exe_service_authorize_worker_io(ntsrv_exe_peer_t *c,DWORD pid){
    ntsrv_exe_route_t *r=ntsrv_exe_route_for(c);
    if(!r || !r->root)return ERROR_PIPE_NOT_CONNECTED;
    if(GetProcessId(r->worker)!=pid)return ERROR_ACCESS_DENIED;
    if(r->io_release_ordered)return ERROR_BUSY;
    ntsrv_exe_route_t *old=r->root->io_route;
    if(old && old!=r && old->native_worker && !old->io_releasing){
        ntsrv_exe_peer_t *p;
        NTSRV_EXE_SERVICE_EACH_CONNECTION(p,c->service)if(c->service->compare_handles(p->process.ProcessHandle,old->worker)){
            old->io_release_ordered=TRUE;
            if(p->worker_io_release)SetEvent(p->worker_io_release);
        }
    }
    r->io_requested=TRUE;
    return 0;
}
DWORD ntsrv_exe_base_service_worker_io_checkpoint(NTSRV_EXE_ARGS,DWORD reason,DWORD request,DWORD *decision){
    *decision=COMMON_PROTOCOL_WORKER_IO_KEEP;
    NTSRV_EXE_LOCK;
    ntsrv_exe_route_t *r=ntsrv_exe_route_for(c);
    if(!r || !r->root)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    if(r->native_worker){
        BOOL empty=reason==COMMON_PROTOCOL_WORKER_IO_CHECKPOINT_EMPTY && !request;
        BOOL occupied=reason==COMMON_PROTOCOL_WORKER_IO_CHECKPOINT_OCCUPIED;
        if(!empty && !occupied && reason!=COMMON_PROTOCOL_WORKER_IO_CHECKPOINT_COMPLETE)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
        DWORD count=0;BOOL found=FALSE;
        NTSRV_EXE_EACH(ntsrv_exe_base_win32_record,item,c->win32records,link)if(!item->completed){
            ++count;if(item->request==request)found=TRUE;
        }
        if(!empty && !found)NTSRV_EXE_DONE(ERROR_INVALID_STATE);
        if(occupied || (empty && count))NTSRV_EXE_DONE(0);
        /* The native target may exit while its nested DOS child owns I/O. */
        if(count>1 || r!=r->root->io_route)NTSRV_EXE_DONE(0);
    }else if(reason!=COMMON_PROTOCOL_WORKER_IO_CHECKPOINT_PAUSE || r!=r->root->io_route)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    r->io_release_ordered=TRUE;*decision=COMMON_PROTOCOL_WORKER_IO_RELEASE;
    NTSRV_EXE_DONE(0);
}
DWORD ntsrv_exe_base_service_worker_io_transition(NTSRV_EXE_ARGS,DWORD action){
    NTSRV_EXE_LOCK;
    if(c->wow || (!c->native_worker && !c->process.fVDM && !c->registered_worker))NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    for(;;){
        ntsrv_exe_route_t *r=ntsrv_exe_route_for(c);
        if(!r || !r->root)NTSRV_EXE_DONE(ERROR_PIPE_NOT_CONNECTED);
        ntsrv_exe_frontend_t *f=r->root;
        if(action==COMMON_PROTOCOL_WORKER_IO_ACQUIRE){
            if(r->io_release_ordered)NTSRV_EXE_DONE(ERROR_BUSY);
            if(!r->native_worker && c->process.fVDM){
                DWORD e=ntsrv_exe_service_authorize_worker_io(c,pid);
                if(e)NTSRV_EXE_DONE(e);
            }
            if(!r->io_requested)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
            if(!f->io_route || f->io_route==r){
                f->io_route=r;r->io_worker_closed=r->io_frontend_closed=FALSE;
                NTSRV_EXE_DONE(ntsrv_exe_service_refresh_instance_work(f));
            }
        }else{
            if(f->io_route!=r || !r->io_release_ordered)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
            if(action==COMMON_PROTOCOL_WORKER_IO_RELEASE_BEGIN){
                r->io_releasing=TRUE;NTSRV_EXE_DONE(ntsrv_exe_service_refresh_instance_work(f));
            }
            if(action!=COMMON_PROTOCOL_WORKER_IO_RELEASED || !r->io_releasing)NTSRV_EXE_DONE(ERROR_INVALID_STATE);
            r->io_worker_closed=TRUE;
            if(r->io_frontend_closed){
                /* DOS resumes on its own. The completed launcher cannot cancel that next attachment. */
                if(!r->native_worker)r->request=gen;
                ntsrv_exe_release_route(r);NTSRV_EXE_DONE(0);
            }
        }
        SleepConditionVariableCS(&s->frontend_changed,&s->lock,INFINITE);
        if(!ntsrv_exe_base_service_peer(c,pid,gen))NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    }
}
DWORD ntsrv_exe_base_service_frontend_io_disconnected_instance(NTSRV_EXE_ARGS,const common_frontend_key *key){
    NTSRV_EXE_INSTANCE;
    ntsrv_exe_route_t *r=f->io_route;
    if(r && r->io_releasing){
        if(!ntsrv_exe_alive(r->worker))ntsrv_exe_service_delete_frontend(r);
        else {r->io_frontend_closed=TRUE;ntsrv_exe_wake(s);}
    }
    NTSRV_EXE_DONE(ntsrv_exe_service_refresh_instance_work(f));
}
DWORD ntsrv_exe_base_service_frontend_request_instance(NTSRV_EXE_ARGS,const common_frontend_key *key,DWORD *request,HANDLE *worker){
    *request=0;*worker=NULL;
    NTSRV_EXE_INSTANCE;
    ntsrv_exe_route_t *r=f->io_route;
    if(r && r->io_releasing)NTSRV_EXE_DONE(0);
    if(!r || !ntsrv_exe_alive(r->worker) || r->pipe || r->delivered)NTSRV_EXE_DONE(ERROR_NOT_FOUND);
    DWORD e=ntsrv_exe_copy(r->worker,worker,NTSRV_EXE_RIGHTS);
    if(!e)*request=r->request;
    NTSRV_EXE_DONE(e);
}
DWORD ntsrv_exe_base_service_attach_frontend_request_instance(NTSRV_EXE_ARGS,const common_frontend_key *key,DWORD request,HANDLE pipe,HANDLE ready){
    NTSRV_EXE_INSTANCE;
    ntsrv_exe_route_t *r=f->io_route;
    if(!r || r->request!=request)NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    if(r->pipe || r->delivered)NTSRV_EXE_DONE(ERROR_ALREADY_EXISTS);
    EVENT_BASIC_INFORMATION info;
    if(GetFileType(pipe)!=FILE_TYPE_PIPE || NtQueryEvent(ready,EventBasicInformation,&info,sizeof(info),NULL)<0 ||
        info.EventType!=NotificationEvent)NTSRV_EXE_DONE(ERROR_INVALID_PARAMETER);
    DWORD e=ntsrv_exe_copy(pipe,&r->pipe,0);
    if(!e)e=ntsrv_exe_copy(ready,&r->ready,SYNCHRONIZE);
    if(e)lib_win32_handle_discard(&r->pipe);
    ntsrv_exe_wake(s);NTSRV_EXE_DONE(e?e:ntsrv_exe_service_refresh_instance_work(f));
}
DWORD ntsrv_exe_base_service_attach_frontend(NTSRV_EXE_ARGS,HANDLE pipe,HANDLE ready){
    return ntsrv_exe_base_service_attach_frontend_request_instance(c,pid,gen,&c->frontend.key,gen,pipe,ready);
}
static DWORD ntsrv_exe_take(NTSRV_EXE_ARGS,HANDLE *pipe,HANDLE *process,DWORD *generation,HANDLE *ready,BOOL wait){
    *pipe=*process=*ready=NULL;*generation=0;
    NTSRV_EXE_LOCK;
    for(;;){
        ntsrv_exe_route_t *r=ntsrv_exe_route_for(c);
        if(!ntsrv_exe_alive(c->process.ProcessHandle) || (!c->registered_worker && !c->native_worker && !c->process.fVDM))NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
        if(!r || c->wow)NTSRV_EXE_DONE(ERROR_NOT_READY);
        if(!r->root)NTSRV_EXE_DONE(r->native_worker?ERROR_NOT_READY:ERROR_PIPE_NOT_CONNECTED);
        if(r->delivered)NTSRV_EXE_DONE(ERROR_ALREADY_EXISTS);
        if(r->pipe){
            DWORD e=ntsrv_exe_copy(r->root->owner->process.ProcessHandle,process,NTSRV_EXE_RIGHTS);
            if(e)NTSRV_EXE_DONE(e);
            *generation=r->root->key.generation;
            *pipe=r->pipe;*ready=r->ready;r->pipe=r->ready=NULL;r->delivered=TRUE;
            NTSRV_EXE_DONE(0);
        }
        if(!wait)NTSRV_EXE_DONE(ERROR_NOT_READY);
        SleepConditionVariableCS(&s->frontend_changed,&s->lock,INFINITE);
        if(!ntsrv_exe_base_service_peer(c,pid,gen))NTSRV_EXE_DONE(ERROR_ACCESS_DENIED);
    }
}
DWORD ntsrv_exe_base_service_take_frontend(NTSRV_EXE_ARGS,HANDLE *pipe,HANDLE *process,DWORD *generation,HANDLE *ready){
    return ntsrv_exe_take(c,pid,gen,pipe,process,generation,ready,FALSE);
}
DWORD ntsrv_exe_base_service_wait_frontend(NTSRV_EXE_ARGS,HANDLE *pipe,HANDLE *process,DWORD *generation,HANDLE *ready){
    return ntsrv_exe_take(c,pid,gen,pipe,process,generation,ready,TRUE);
}
