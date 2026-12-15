#include "include/console_activation.h"
#include "include/console_endpoint.h"
#include "include/console_geometry.h"
#include "include/host_context.h"
#include "include/mvdm_softpc_mouse_bridge.h"
#include <limits.h>

/* The caller holds the endpoint lock. KEEP preserves input on a normal
 * pause. A failed conversion has no usable frame, even if the pipe stays. */
static DWORD pause_locked(compat_console_activation *activation, BOOL rollback)
{
    compat_console_endpoint *endpoint = activation->endpoint;
    if(endpoint->channel.pipe) {
        console_io_request barrier={0};
        console_io_reply reply;
        DWORD error=activation->invoke(activation->context, CONSOLE_ACTIVATION_CHECK_PAUSE);
        if(error || (!activation->release_pending && !rollback))return error;
        if(activation->release_pending) {
            barrier.operation=CONSOLE_IO_BARRIER;
            error=ntcon_worker_call(&endpoint->channel,&barrier,&reply);
            if(error)return error;
            activation->released_pipe=endpoint->channel.pipe;
            activation->released_peer=endpoint->channel.peer;
            error=activation->invoke(activation->context, CONSOLE_ACTIVATION_CLOSE);
            /* A rejected release leaves the usable transport intact. */
            if(!activation->released_pipe) {
                ntcon_worker_client_dispose(&endpoint->channel);
                DWORD disabled=activation->invoke(activation->context, CONSOLE_ACTIVATION_UNBIND_INPUT);
                if(!error)error=disabled;
            }
            if(error)return error;
        }
    }
    mvdm_softpc_mouse_reset(activation->mouse);
    return ERROR_SUCCESS;
}

DWORD compat_console_activate(compat_console_activation *activation, BOOL active)
{
    compat_console_endpoint *endpoint = activation->endpoint;
    DWORD error=ERROR_SUCCESS;
    EnterCriticalSection(&endpoint->lock);
    if(!active) {
        error=pause_locked(activation,FALSE);
        goto done;
    }
    if(!endpoint->channel.pipe) {
        error=activation->invoke(activation->context, CONSOLE_ACTIVATION_OPEN);
        if(!error)error=ntcon_worker_client_init(&endpoint->channel,endpoint->channel.pipe,
            endpoint->channel.peer,activation->stop,endpoint->channel.generation);
        if(!error)endpoint->channel.failure_event=activation->failure_event;
    }
    if(!error) {
        console_io_reply reply;
        int64_t height;
        ZeroMemory(&endpoint->request,sizeof(endpoint->request));
        endpoint->request.operation=CONSOLE_IO_SCREEN_INFO;
        error=ntcon_worker_call(&endpoint->channel,&endpoint->request,&reply);
        if(!error) {
            height=(int64_t)reply.state.bottom-reply.state.top+1;
            if(height<=0 || height>SHRT_MAX)error=ERROR_INVALID_DATA;
            else error=ntcon_worker_prepare_text(&endpoint->channel,
                (COORD){80,ntvdm_console_return_height((SHORT)height)});
        }
        if(error) {
            DWORD release=pause_locked(activation,TRUE);
            if(release)(void)ntcon_worker_client_fail(&endpoint->channel,release);
        } else error=activation->invoke(activation->context, CONSOLE_ACTIVATION_BIND_INPUT);
    }
done:
    LeaveCriticalSection(&endpoint->lock);
    return error;
}
BOOL ntvdm_console_set_active(BOOL active)
{
    compat_host_context *context = compat_host_context_current();
    compat_console_endpoint *endpoint = context ? context->console_endpoint : NULL;
    DWORD error = endpoint && endpoint->activation ?
        compat_console_activate(endpoint->activation, active) : ERROR_SUCCESS;
    SetLastError(error);
    return error == ERROR_SUCCESS;
}
