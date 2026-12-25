#pragma once
#include "compat/include/guest_memory_lease.h"
#include "compat/include/host_context.h"
#ifdef __cplusplus
extern "C" {
#endif
enum { SESSION_MACHINE_BACKEND_NONE, SESSION_MACHINE_BACKEND_SOFTPC };
enum { SESSION_DISPOSE_REASON_NONE, SESSION_DISPOSE_REASON_INVALID,
    SESSION_DISPOSE_REASON_BINDING_COUNT, SESSION_DISPOSE_REASON_TERMINATION_ARMED };
#define SESSION_STATE_READY COMPAT_WORKER_HOST_CONTEXT_READY
#define SESSION_STATE_ACTIVE COMPAT_WORKER_HOST_CONTEXT_ACTIVE
#define SESSION_STATE_CANCELLED COMPAT_WORKER_HOST_CONTEXT_CANCELLED
#define SESSION_STATE_COMPLETED COMPAT_WORKER_HOST_CONTEXT_COMPLETED
#define SESSION_THREAD_BINDING_UNSPECIFIED COMPAT_WORKER_HOST_THREAD_UNSPECIFIED
#define SESSION_THREAD_BINDING_SOFTPC_ENTRY COMPAT_WORKER_HOST_THREAD_MACHINE_ENTRY
#define SESSION_THREAD_BINDING_ORIGINAL_WORKER COMPAT_WORKER_HOST_THREAD_ORIGINAL_WORKER
typedef struct session {
    compat_host_context host_context;
    guest_memory_lease_context guest_memory_lease;
    jmp_buf termination_escape;
    uint32_t identity,completion_code,machine_backend;
    void *console_client;
} session;
void session_initialize(session *,uint32_t);
int session_valid(const session *);
int session_select_machine_backend(session *,uint32_t);
int session_activate(session *);
int session_set_mvdm_system_root(session *,const char *);
const char *session_mvdm_system_root(const session *);
int session_guest_memory_begin(session *);
void session_guest_memory_end(session *);
int session_thread_bind(session *);
int session_thread_bind_owned(session *,uint32_t);
int session_thread_bind_owned_source(session *,uint32_t,const char *);
int session_thread_finish(session *);
int session_thread_unbind(session *);
session *__cdecl session_thread_current(void);
int session_arm_termination_escape(session *);
void session_disarm_termination_escape(session *);
int session_dispose_with_reason(session *,uint32_t *,void (*)(session *));
#ifdef __cplusplus
}
#endif
