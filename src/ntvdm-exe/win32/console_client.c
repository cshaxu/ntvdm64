/* Worker-local transport only. No native Console presentation or guest policy. */
#include "console_client.h"
#include "worker_lifecycle.h"
#include "compat/include/console_text.h"
#include "compat/include/console_activation.h"
#include "worker-base/input_watch.h"
#include "compat/include/publication.h"
#include "compat/include/console_endpoint.h"
#include "common/protocol/frontend_protocol.h"
#include "common/base_srv/base_rpc_client.h"
#include "worker-base/connection.h"
#include "compat/include/mvdm_softpc_mouse_bridge.h"
#include <stddef.h>
#include <limits.h>
#include <string.h>

/* Composition only: C retains the ICA lock and original mouse interrupt. */
extern void host_ica_lock(void);
extern void host_ica_unlock(void);
extern void DoMouseInterrupt(void);
static const mvdm_mouse_services mouse_services = {
    host_ica_lock, host_ica_unlock, DoMouseInterrupt
};

typedef struct console_client {
    session *owner;
    compat_console_endpoint endpoint;
    compat_console_activation activation;
    HANDLE shutdown;
    worker_base_input_watch *input_watch;
    HANDLE capability;
    mvdm_mouse_bridge mouse;
} console_client;
static DWORD service_activation(void *context,compat_console_activation_operation operation)
{
    console_client *c=context;
    compat_console_activation *a=&c->activation;
    ntcon_worker_client *io=&c->endpoint.channel;
    switch(operation) {
    case CONSOLE_ACTIVATION_OPEN:
        return worker_base_io_open(&io->pipe,&io->peer,&a->ready,&io->generation);
    case CONSOLE_ACTIVATION_CHECK_PAUSE: {
        DWORD decision=WORKER_IO_KEEP;
        DWORD error=OpenNtBaseClientWorkerIoCheckpoint(WORKER_IO_CHECKPOINT_PAUSE,0,&decision);
        a->release_pending=decision!=WORKER_IO_KEEP;
        return error;
    }
    case CONSOLE_ACTIVATION_CLOSE:
        return worker_base_io_close(&a->released_pipe,&a->released_peer,&a->ready);
    case CONSOLE_ACTIVATION_BIND_INPUT:
    case CONSOLE_ACTIVATION_UNBIND_INPUT:
        return worker_base_input_watch_bind(c->input_watch,operation==CONSOLE_ACTIVATION_BIND_INPUT ? a->ready : NULL);
    default:return ERROR_INVALID_FUNCTION;
    }
}

static void console_input_failed(void *context,DWORD error)
{
    console_client *client=context;
    EnterCriticalSection(&client->endpoint.lock);
    (void)ntcon_worker_client_fail(&client->endpoint.channel,error);
    LeaveCriticalSection(&client->endpoint.lock);
}
static void console_client_destroy(console_client *client)
{
    if(client->owner->console_client==client) {
        client->owner->host_context.mouse=NULL;
        client->owner->host_context.console_endpoint=NULL;
        client->owner->console_client=NULL;
        OpenNtBaseClientSetCommandBinding(NULL,NULL);
    }
    if (client->activation.stop) SetEvent(client->activation.stop);
    worker_base_publication_destroy(client->endpoint.publisher);
    worker_base_input_watch_destroy(client->input_watch);
    if(client->endpoint.channel.pipe)CloseHandle(client->endpoint.channel.pipe);
    if(client->endpoint.channel.peer)CloseHandle(client->endpoint.channel.peer);
    ntcon_worker_client_dispose(&client->endpoint.channel);
    if(client->activation.failure_event)CloseHandle(client->activation.failure_event);
    if(client->activation.ready)CloseHandle(client->activation.ready);
    if (client->capability) CloseHandle(client->capability);
    if (client->activation.stop) CloseHandle(client->activation.stop);
    if (client->shutdown) CloseHandle(client->shutdown);
    if (client->endpoint.input_identity) CloseHandle(client->endpoint.input_identity);
    if (client->endpoint.output_identity) CloseHandle(client->endpoint.output_identity);
    DeleteCriticalSection(&client->endpoint.lock);
    DeleteCriticalSection(&client->endpoint.palette_lock);
    ntvdm_console_graphics_destroy(client->endpoint.graphics);
    HeapFree(GetProcessHeap(),0,client);
}

void ntvdm_console_client_end(session *owner)
{
    if (owner && owner->console_client) console_client_destroy(owner->console_client);
}

static DWORD attach_console(console_client *c)
{
    compat_console_endpoint *e=&c->endpoint;
    compat_console_activation *a=&c->activation;
    ntcon_worker_client *io=&e->channel;
    DWORD error=service_activation(c,CONSOLE_ACTIVATION_OPEN);
    if(error)return error;
    e->graphics=ntvdm_console_graphics_create();
    if(!e->graphics)return ERROR_NOT_ENOUGH_MEMORY;
    error=OpenNtBaseClientWorkerFrontendCapability(&c->capability);
    if(!error)error=ntcon_worker_client_init(io,io->pipe,io->peer,NULL,io->generation);
    if(!error)error=ntvdm_worker_lifecycle_fault_event(&a->failure_event);
    if(error)return error;
    io->failure_event=a->failure_event;
    if(!(a->stop=CreateEventW(NULL,TRUE,FALSE,NULL)) ||
       !(e->input_identity=CreateEventW(NULL,TRUE,FALSE,NULL)) ||
       !(e->output_identity=CreateEventW(NULL,TRUE,FALSE,NULL)))return GetLastError();
    error=OpenNtBaseClientWorkerShutdownEvent(&c->shutdown);
    if(error)return error;
    e->publisher=worker_base_publication_create(compat_console_send_video_copy,e,c->shutdown);
    if(!e->publisher)return GetLastError();
    error=ntvdm_console_graphics_attach_publisher(e->graphics,e->publisher);
    if(error)return error;
    c->input_watch=worker_base_input_watch_create(NULL,NULL,NULL,a->stop,NULL,NULL,NULL,NULL,console_input_failed,c);
    if(!c->input_watch)return GetLastError();
    e->input_readiness=worker_base_input_watch_readiness(c->input_watch);
    c->mouse.services=&mouse_services;
    c->mouse.input_ready=e->input_readiness->wake;
    a->endpoint=e;
    a->mouse=&c->mouse;
    a->invoke=service_activation;
    a->context=c;
    return compat_console_activate(a,TRUE);
}

DWORD ntvdm_console_client_begin(session *owner)
{
    if(!owner || owner->console_client || owner->host_context.state!=SESSION_STATE_ACTIVE)return ERROR_INVALID_STATE;
    console_client *c=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*c));
    if(!c)return ERROR_NOT_ENOUGH_MEMORY;
    c->owner=owner;
    InitializeCriticalSection(&c->endpoint.lock);
    InitializeCriticalSection(&c->endpoint.palette_lock);
    DWORD error=attach_console(c);
    if(error){console_client_destroy(c);return error;}
    c->endpoint.activation=&c->activation;
    owner->host_context.mouse=&c->mouse;
    owner->host_context.console_endpoint=&c->endpoint;
    owner->console_client=c;
    OpenNtBaseClientSetCommandBinding(compat_console_activate,&c->activation);
    return ERROR_SUCCESS;
}

BOOL ntvdm_console_inherit_launch_capabilities(session *owner,HANDLE *capability,HANDLE *execution)
{
    console_client *client=owner ? owner->console_client : NULL;
    BOOL result=TRUE;
    HANDLE retained=NULL;
    DWORD error;
    if (!capability || !execution) { SetLastError(ERROR_INVALID_PARAMETER);return FALSE; }
    *capability=NULL;*execution=NULL;
    if (!client) return TRUE;
    EnterCriticalSection(&client->endpoint.lock);
    if (!client->capability) { SetLastError(ERROR_INVALID_STATE);result=FALSE; }
    else result=DuplicateHandle(GetCurrentProcess(),client->capability,
        GetCurrentProcess(),capability,SYNCHRONIZE,TRUE,0);
    LeaveCriticalSection(&client->endpoint.lock);
    if (!result) return FALSE;
    /* A worker-created native child must receive this worker's verified
     * execution Console, never an old launcher-local handle from guest env. */
    error=OpenNtBaseClientAcquireConsoleContext(*capability,&retained);
    if (!error && !DuplicateHandle(GetCurrentProcess(),retained,GetCurrentProcess(),
        execution,SYNCHRONIZE,TRUE,0)) error=GetLastError();
    if (retained) CloseHandle(retained);
    if (error) {
        CloseHandle(*capability);*capability=NULL;
        SetLastError(error);return FALSE;
    }
    return result;
}
