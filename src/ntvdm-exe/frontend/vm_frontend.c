#include "vm_frontend.h"
#include "compat/include/mvdm_vm_io.h"
#include "frontend-base/service.h"
#include "common/base_srv/frontend_client.h"
#include "common/base_srv/base_rpc_client.h"
#include "common/protocol/frontend_lifecycle.h"

typedef struct vm_frontend {
    struct vm_frontend *next;
    common_frontend_location location;
    common_frontend_key key;
    HANDLE notification,retire,changed,broker,input_ready,invalidated;
    frontend_base_service *service;
    mvdm_vm_io *io;
    BOOL closing,busy;
    DWORD close_error,wire_generation,sequence;
} vm_frontend;

struct ntvdm_vm_host {
    SRWLOCK lock;
    CONDITION_VARIABLE changed;
    BOOL closing;
    vm_frontend *entries;
};

/* Process-lifetime sequence, including registry recreation. */
static SRWLOCK incarnation_lock=SRWLOCK_INIT;
static uint64_t incarnation;

static vm_frontend **find_entry(ntvdm_vm_host *registry,
    const common_frontend_location *location)
{
    vm_frontend **entry;
    for(entry=&registry->entries;*entry;entry=&(*entry)->next)
        if((*entry)->location.vm==location->vm &&
            (*entry)->location.incarnation==location->incarnation)return entry;
    return NULL;
}

static DWORD retirement(void *context,DWORD *action)
{
    vm_frontend *entry=context;
    return OpenNtBaseClientRetireWorkerlessFrontend(&entry->key,action);
}
static DWORD prepare(void *context)
{(void)context;return ERROR_SUCCESS;}
static DWORD request(void *context,DWORD *id,HANDLE *worker)
{
    vm_frontend *entry=context;
    return OpenNtBaseClientFrontendRequest(&entry->key,id,worker);
}
static DWORD attach(void *context,DWORD id,HANDLE pipe,HANDLE ready,DWORD *generation)
{
    vm_frontend *entry=context;
    return OpenNtBaseClientAttachFrontendRequest(&entry->key,id,pipe,ready,generation);
}
static void generation(void *context,DWORD value)
{
    vm_frontend *entry=context;
    entry->wire_generation=value;entry->sequence=0;
}
static BOOL active(void *context)
{(void)context;return TRUE;}
static DWORD dispatch(void *context,const frontend_base_cancel *channel_cancel,const console_io_request *request,
    console_io_reply *reply,frontend_base_result *result)
{
    vm_frontend *entry=context;
    /* Guest ACK waits must also unblock on VM retirement and broker loss. */
    const HANDLE cancel[4]={channel_cancel->stop,channel_cancel->worker,
        entry->invalidated,entry->broker};
    DWORD error=frontend_base_check_request(request,entry->wire_generation,entry->sequence);
    if(error)return error;
    entry->sequence=request->sequence;
    if(WaitForSingleObject(entry->invalidated,0)==WAIT_OBJECT_0)return ERROR_OPERATION_ABORTED;
    (void)result; /* Use the channel's ordinary reply, including operation failures. */
    error=mvdm_vm_io_dispatch(entry->io,cancel,request,reply);
    /* Wire identity belongs to this authenticated channel, not guest/provider
     * state. The provider owns operation data and result only. */
    reply->version=CONSOLE_IO_VERSION;reply->generation=entry->wire_generation;
    reply->sequence=request->sequence;
    return error;
}
static DWORD input_pending(void *context,BOOL *pending)
{
    vm_frontend *entry=context;
    return mvdm_vm_input_pending(mvdm_vm_io_input(entry->io),pending);
}
static void finish(void *context)
{
    vm_frontend *entry=context;
    mvdm_vm_io_finish(entry->io);
}
static DWORD channel_start(void *context,DWORD id,HANDLE worker,void **output)
{
    vm_frontend *entry=context;
    frontend_base_channel *channel=NULL;
    const frontend_base_channel_ops ops={prepare,attach,generation,active,
        dispatch,input_pending,finish};
    DWORD error=frontend_base_channel_start(id,worker,entry->input_ready,&ops,entry,&channel);
    *output=channel;
    return error;
}
static DWORD channel_stop(void *context,void *channel)
{(void)context;return frontend_base_channel_stop(channel);}
static HANDLE channel_thread(void *context,void *channel)
{(void)context;return frontend_base_channel_thread(channel);}
static DWORD disconnected(void *context)
{
    vm_frontend *entry=context;
    return OpenNtBaseClientFrontendIoDisconnected(&entry->key);
}
static DWORD fault(void *context)
{
    vm_frontend *entry=context;
    return OpenNtBaseClientCloseFrontendInstance(&entry->key);
}
static void free_entry(vm_frontend *entry)
{
    if(entry->invalidated)CloseHandle(entry->invalidated);
    if(entry->changed)CloseHandle(entry->changed);
    if(entry->notification)CloseHandle(entry->notification);
    if(entry->retire)CloseHandle(entry->retire);
    if(entry->broker)CloseHandle(entry->broker);
    HeapFree(GetProcessHeap(),0,entry);
}

DWORD ntvdm_vm_host_create(ntvdm_vm_host **output)
{
    ntvdm_vm_host *registry;
    if(!output)return ERROR_INVALID_PARAMETER;
    *output=NULL;
    registry=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*registry));
    if(!registry)return ERROR_NOT_ENOUGH_MEMORY;
    InitializeSRWLock(&registry->lock);InitializeConditionVariable(&registry->changed);
    *output=registry;
    return ERROR_SUCCESS;
}

DWORD ntvdm_vm_host_register(ntvdm_vm_host *registry,uint64_t vm,
    mvdm_vm_io *io,common_frontend_location *identity)
{
    vm_frontend *entry;
    HANDLE input_ready;
    DWORD error;
    const frontend_base_service_ops ops={retirement,prepare,request,channel_start,
        channel_stop,channel_thread,disconnected,fault};
    if(!identity)return ERROR_INVALID_PARAMETER;
    ZeroMemory(identity,sizeof(*identity));
    if(!registry || !io || !(input_ready=mvdm_vm_io_ready(io)) ||
        input_ready==INVALID_HANDLE_VALUE)return ERROR_INVALID_PARAMETER;
    entry=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*entry));
    if(!entry)return ERROR_NOT_ENOUGH_MEMORY;
    entry->invalidated=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!entry->invalidated){error=GetLastError();free_entry(entry);return error;}
    entry->location.vm=vm;
    AcquireSRWLockExclusive(&incarnation_lock);
    if(incarnation!=UINT64_MAX)entry->location.incarnation=++incarnation;
    ReleaseSRWLockExclusive(&incarnation_lock);
    if(!entry->location.incarnation){free_entry(entry);return ERROR_ARITHMETIC_OVERFLOW;}
    entry->io=io;entry->input_ready=input_ready;
    AcquireSRWLockExclusive(&registry->lock);
    if(registry->closing)error=ERROR_OPERATION_ABORTED;
    else {
        vm_frontend *other;
        error=ERROR_SUCCESS;
        for(other=registry->entries;other;other=other->next)
            if(other->location.vm==vm){error=ERROR_ALREADY_EXISTS;break;}
    }
    if(!error) {
        entry->busy=TRUE;
        entry->next=registry->entries;registry->entries=entry;
    }
    ReleaseSRWLockExclusive(&registry->lock);
    if(error){free_entry(entry);return error;}
    error=OpenNtBaseClientBrokerProcess(&entry->broker);
    if(!error)error=OpenNtBaseClientRegisterEmbeddedFrontend(&entry->location,&entry->key,
        &entry->notification,&entry->retire);
    if(error) {
        vm_frontend **found;
        AcquireSRWLockExclusive(&registry->lock);
        found=find_entry(registry,&entry->location);*found=entry->next;
        WakeAllConditionVariable(&registry->changed);
        ReleaseSRWLockExclusive(&registry->lock);
        free_entry(entry);return error;
    }
    /* Once registered, failure leaves an owned rollback entry. Never discard
     * its key or borrowed context while the broker still owns the instance. */
    *identity=entry->location;
    error=OpenNtBaseClientFrontendStateChanged(&entry->key,&entry->changed);
    if(!error)error=frontend_base_service_start(entry->notification,entry->retire,
        entry->broker,entry->changed,&ops,entry,&entry->service);
    if(error) {
        entry->closing=TRUE;
        SetEvent(entry->invalidated);
        entry->close_error=OpenNtBaseClientCloseFrontendInstance(&entry->key);
    }
    AcquireSRWLockExclusive(&registry->lock);
    entry->busy=FALSE;
    WakeAllConditionVariable(&registry->changed);
    ReleaseSRWLockExclusive(&registry->lock);
    return error;
}

DWORD ntvdm_vm_host_origin(ntvdm_vm_host *registry,
    const common_frontend_location *identity,HANDLE *origin)
{
    vm_frontend **found;
    DWORD wait,error=ERROR_NOT_FOUND;
    if(!origin || !registry || !identity)return ERROR_INVALID_PARAMETER;
    *origin=NULL;
    AcquireSRWLockShared(&registry->lock);
    if(registry->closing){error=ERROR_OPERATION_ABORTED;goto done;}
    found=find_entry(registry,identity);
    if(!found)goto done;
    if((*found)->busy || (*found)->closing || !(*found)->service) {
        error=ERROR_INVALID_STATE;goto done;
    }
    wait=WaitForSingleObject(frontend_base_service_thread((*found)->service),0);
    if(wait==WAIT_OBJECT_0){error=ERROR_OPERATION_ABORTED;goto done;}
    if(wait==WAIT_FAILED){error=GetLastError();goto done;}
    error=DuplicateHandle(GetCurrentProcess(),(*found)->notification,GetCurrentProcess(),
        origin,SYNCHRONIZE,FALSE,0) ? ERROR_SUCCESS : GetLastError();
done:
    ReleaseSRWLockShared(&registry->lock);return error;
}

static DWORD retire_entry(vm_frontend *entry)
{
    DWORD error,wait,action=OPENNT_FRONTEND_RETIRE_NONE;
    BOOL lost;
    lost=WaitForSingleObject(entry->broker,0)==WAIT_OBJECT_0;
    if(!lost && !entry->closing) {
        entry->closing=TRUE;
        entry->close_error=OpenNtBaseClientCloseFrontendInstance(&entry->key);
    }
    if(!lost && entry->close_error)return entry->close_error;
    if(entry->service) {
        wait=WaitForSingleObject(frontend_base_service_thread(entry->service),INFINITE);
        if(wait!=WAIT_OBJECT_0)return GetLastError();
        error=frontend_base_service_stop(entry->service);
        if(error)return error;
        entry->service=NULL;
    } else if(!lost) {
        HANDLE waits[2]={entry->broker,entry->retire};
        error=retirement(entry,&action);
        if(error)return error;
        if(action!=OPENNT_FRONTEND_RETIRE_FINAL_CLOSE) {
            wait=WaitForMultipleObjects(2,waits,FALSE,INFINITE);
            if(wait!=WAIT_OBJECT_0 && wait!=WAIT_OBJECT_0+1)return GetLastError();
        }
    }
    lost=WaitForSingleObject(entry->broker,0)==WAIT_OBJECT_0;
    return lost ? ERROR_SUCCESS : OpenNtBaseClientUnregisterFrontendInstance(&entry->key);
}

DWORD ntvdm_vm_host_launch_context(ntvdm_vm_host *host,
    const common_frontend_location *identity,HANDLE *frontend,HANDLE *execution)
{
    DWORD error;
    if(!frontend || !execution || frontend==execution)return ERROR_INVALID_PARAMETER;
    *frontend=NULL;*execution=NULL;
    error=ntvdm_vm_host_origin(host,identity,frontend);
    if(!error)error=OpenNtBaseClientAcquireConsoleContext(*frontend,execution);
    if(error) {
        if(*frontend)CloseHandle(*frontend);
        if(*execution)CloseHandle(*execution);
        *frontend=NULL;*execution=NULL;
    }
    return error;
}

/* Hold the registry lock except across broker calls and callback joins.
 * Close drains the current head and reselects after every concurrent change. */
static DWORD retire(ntvdm_vm_host *registry,const common_frontend_location *identity)
{
    vm_frontend **found,*entry;
    DWORD error;
    for(;;) {
        found=identity ? find_entry(registry,identity) : &registry->entries;
        if(!found || !*found)return identity ? ERROR_NOT_FOUND : ERROR_SUCCESS;
        entry=*found;
        if(identity && !SetEvent(entry->invalidated))return GetLastError();
        if(!entry->busy)break;
        if(!SleepConditionVariableSRW(&registry->changed,&registry->lock,INFINITE,0))
            return GetLastError();
    }
    entry->busy=TRUE;
    ReleaseSRWLockExclusive(&registry->lock);
    error=retire_entry(entry);
    AcquireSRWLockExclusive(&registry->lock);
    if(!error) {
        found=find_entry(registry,&entry->location);
        *found=entry->next;
        free_entry(entry);
    } else entry->busy=FALSE;
    WakeAllConditionVariable(&registry->changed);
    return error;
}

DWORD ntvdm_vm_host_retire(ntvdm_vm_host *registry,const common_frontend_location *identity)
{
    DWORD error;
    if(!registry || !identity)return ERROR_INVALID_PARAMETER;
    AcquireSRWLockExclusive(&registry->lock);
    error=retire(registry,identity);
    ReleaseSRWLockExclusive(&registry->lock);
    return error;
}

DWORD ntvdm_vm_host_close(ntvdm_vm_host *registry)
{
    vm_frontend *entry;
    DWORD error=ERROR_SUCCESS;
    if(!registry)return ERROR_SUCCESS;
    AcquireSRWLockExclusive(&registry->lock);
    registry->closing=TRUE;
    for(entry=registry->entries;entry;entry=entry->next)
        if(!SetEvent(entry->invalidated)){error=GetLastError();break;}
    while(!error && registry->entries)error=retire(registry,NULL);
    ReleaseSRWLockExclusive(&registry->lock);
    return error;
}

DWORD ntvdm_vm_host_destroy(ntvdm_vm_host *host)
{
    DWORD error=ntvdm_vm_host_close(host);
    if(!error && host)HeapFree(GetProcessHeap(),0,host);
    return error;
}
