#include "console_client.h"
#include "worker_lifecycle.h"
#include "compat/console/console_activation_interface.h"
#include "compat/console/publication_interface.h"
#include "common/base-srv/base_rpc_client_interface.h"
#include "common/protocol/frontend_protocol_interface.h"
#include "worker-base/channel_interface.h"
#include "worker-base/input_watch_interface.h"

extern void host_ica_lock(void), host_ica_unlock(void), DoMouseInterrupt(void);
typedef struct {
    compat_console_endpoint endpoint;
    compat_console_activation activation;
    mvdm_mouse_bridge mouse;
    worker_base_input_watch *watch;
    HANDLE root, shutdown;
} ntvdm_exe_console;

static DWORD ntvdm_exe_transition(void *ctx, compat_console_activation_operation op)
{
    ntvdm_exe_console *c = ctx;
    compat_console_activation *a = &c->activation;
    compat_console_ntcon_worker_client *io = &c->endpoint.channel;
    DWORD decision = COMMON_PROTOCOL_WORKER_IO_KEEP, error;
    switch (op) {
    case COMPAT_CONSOLE_ACTIVATION_OPEN:
        error = worker_base_channel_open(&io->pipe, &io->peer, &a->ready, &io->generation);
        if (!error && !c->root) error = common_base_srv_client_worker_frontend_capability(&c->root);
        return error;
    case COMPAT_CONSOLE_ACTIVATION_CHECK_PAUSE:
        error = common_base_srv_client_worker_io_checkpoint(COMMON_PROTOCOL_WORKER_IO_CHECKPOINT_PAUSE, 0, &decision);
        a->release_pending = decision != COMMON_PROTOCOL_WORKER_IO_KEEP;
        return error;
    case COMPAT_CONSOLE_ACTIVATION_CLOSE:
        return worker_base_channel_close(&a->released_pipe, &a->released_peer, &a->ready);
    case COMPAT_CONSOLE_ACTIVATION_BIND_INPUT: return worker_base_input_watch_bind(c->watch, a->ready);
    case COMPAT_CONSOLE_ACTIVATION_UNBIND_INPUT: return worker_base_input_watch_bind(c->watch, NULL);
    default: return ERROR_INVALID_FUNCTION;
    }
}

static void ntvdm_exe_input_fault(void *ctx, DWORD error)
{
    compat_console_endpoint *e = ctx;
    EnterCriticalSection(&e->lock);
    compat_console_ntcon_worker_client_fail(&e->channel, error);
    LeaveCriticalSection(&e->lock);
}

static void ntvdm_exe_dispose(ntvdm_exe_console *c)
{
    compat_console_endpoint *e = &c->endpoint;
    compat_console_activation *a = &c->activation;
    if (a->stop) SetEvent(a->stop);
    compat_console_worker_base_publication_destroy(e->publisher);
    worker_base_input_watch_destroy(c->watch);
    HANDLE owned[] = { c->root, c->shutdown, e->channel.pipe, e->channel.peer, e->input_identity,
        e->output_identity, a->stop, a->failure_event, a->ready };
    for (size_t i = 0; i < ARRAYSIZE(owned); ++i)
        if (owned[i]) CloseHandle(owned[i]);
    compat_console_ntcon_worker_client_dispose(&e->channel);
    compat_console_graphics_destroy(e->graphics);
    DeleteCriticalSection(&e->palette_lock);
    DeleteCriticalSection(&e->lock);
    HeapFree(GetProcessHeap(), 0, c);
}

static DWORD ntvdm_exe_connect_endpoint(ntvdm_exe_console *c)
{
    static const compat_console_mouse_services ica = {host_ica_lock, host_ica_unlock, DoMouseInterrupt};
    compat_console_endpoint *e = &c->endpoint;
    compat_console_activation *a = &c->activation;
    DWORD error = ntvdm_exe_worker_lifecycle_fault_event(&a->failure_event);
    if (!error) error = common_base_srv_client_worker_shutdown_event(&c->shutdown);
    if (error) return error;
    HANDLE *events[] = { &a->stop, &e->input_identity, &e->output_identity };
    for (size_t i = 0; i < ARRAYSIZE(events); ++i)
        if (!(*events[i] = CreateEventW(NULL, TRUE, FALSE, NULL))) return GetLastError();
    e->graphics = compat_console_graphics_create();
    if (!e->graphics) return ERROR_NOT_ENOUGH_MEMORY;
    e->publisher = compat_console_worker_base_publication_create(compat_console_send_video_copy, e, c->shutdown);
    if (!e->publisher) return GetLastError();
    error = compat_console_graphics_attach_publisher(e->graphics, e->publisher);
    if (error) return error;
    c->watch = worker_base_input_watch_create(NULL, NULL, NULL, a->stop,
        NULL, NULL, NULL, NULL, ntvdm_exe_input_fault, e);
    if (!c->watch) return GetLastError();
    e->input_readiness = worker_base_input_watch_readiness(c->watch);
    c->mouse.services = &ica;
    c->mouse.input_ready = e->input_readiness->wake;
    e->activation = a;
    a->endpoint = e;
    a->mouse = &c->mouse;
    a->context = c;
    a->invoke = ntvdm_exe_transition;
    /* First acquisition and resume both initialize the channel in compat. */
    return compat_console_activate(a, TRUE);
}

DWORD ntvdm_exe_console_client_begin(ntvdm_exe_session *s)
{
    if (!s || s->console_client || s->host_context.state != NTVDM_EXE_SESSION_STATE_ACTIVE) return ERROR_INVALID_STATE;
    ntvdm_exe_console *c = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*c));
    if (!c) return ERROR_NOT_ENOUGH_MEMORY;
    InitializeCriticalSection(&c->endpoint.lock);
    InitializeCriticalSection(&c->endpoint.palette_lock);
    DWORD error = ntvdm_exe_connect_endpoint(c);
    if (error) {
        ntvdm_exe_dispose(c);
        return error;
    }
    s->console_client = c;
    s->host_context.console_endpoint = &c->endpoint;
    s->host_context.mouse = &c->mouse;
    common_base_srv_client_set_command_binding(compat_console_activate, &c->activation);
    return ERROR_SUCCESS;
}

void ntvdm_exe_console_client_end(ntvdm_exe_session *s)
{
    if (!s || !s->console_client) return;
    ntvdm_exe_console *c = s->console_client;
    common_base_srv_client_set_command_binding(NULL, NULL);
    s->host_context.console_endpoint = NULL;
    s->host_context.mouse = NULL;
    s->console_client = NULL;
    ntvdm_exe_dispose(c);
}

static DWORD ntvdm_exe_inherit(HANDLE h, HANDLE *out)
{
    HANDLE self = GetCurrentProcess();
    return DuplicateHandle(self, h, self, out, SYNCHRONIZE, TRUE, 0) ? ERROR_SUCCESS : GetLastError();
}

BOOL ntvdm_exe_console_inherit_launch_capabilities(ntvdm_exe_session *s, HANDLE *root, HANDLE *execution)
{
    if (!root || !execution) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    *root = *execution = NULL;
    if (!s || !s->console_client) return TRUE;
    ntvdm_exe_console *c = s->console_client;
    HANDLE local = NULL;
    DWORD error = ntvdm_exe_inherit(c->root, root);
    if (!error) error = common_base_srv_client_acquire_console_context(*root, &local);
    if (!error) error = ntvdm_exe_inherit(local, execution);
    if (local) CloseHandle(local);
    if (!error) return TRUE;
    if (*root) CloseHandle(*root);
    *root = NULL;
    SetLastError(error);
    return FALSE;
}
