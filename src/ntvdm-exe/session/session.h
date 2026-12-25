#pragma once
#include "compat/include/guest_memory_lease.h"
#include "compat/include/host_context.h"
#ifdef __cplusplus
extern "C" {
#endif
enum { NTVDM_EXE_SESSION_MACHINE_BACKEND_NONE, NTVDM_EXE_SESSION_MACHINE_BACKEND_SOFTPC };
enum { NTVDM_EXE_SESSION_DISPOSE_REASON_NONE, NTVDM_EXE_SESSION_DISPOSE_REASON_INVALID,
    NTVDM_EXE_SESSION_DISPOSE_REASON_BINDING_COUNT, NTVDM_EXE_SESSION_DISPOSE_REASON_TERMINATION_ARMED };
#define NTVDM_EXE_SESSION_STATE_READY COMPAT_WORKER_HOST_CONTEXT_READY
#define NTVDM_EXE_SESSION_STATE_ACTIVE COMPAT_WORKER_HOST_CONTEXT_ACTIVE
#define NTVDM_EXE_SESSION_STATE_CANCELLED COMPAT_WORKER_HOST_CONTEXT_CANCELLED
#define NTVDM_EXE_SESSION_STATE_COMPLETED COMPAT_WORKER_HOST_CONTEXT_COMPLETED
#define NTVDM_EXE_SESSION_THREAD_BINDING_UNSPECIFIED COMPAT_WORKER_HOST_THREAD_UNSPECIFIED
#define NTVDM_EXE_SESSION_THREAD_BINDING_SOFTPC_ENTRY COMPAT_WORKER_HOST_THREAD_MACHINE_ENTRY
#define NTVDM_EXE_SESSION_THREAD_BINDING_ORIGINAL_WORKER COMPAT_WORKER_HOST_THREAD_ORIGINAL_WORKER
typedef struct ntvdm_exe_session {
    compat_host_context host_context;
    guest_memory_lease_context guest_memory_lease;
    jmp_buf termination_escape;
    uint32_t identity,completion_code,machine_backend;
    void *console_client;
} ntvdm_exe_session;
void ntvdm_exe_session_initialize(ntvdm_exe_session *,uint32_t);
int ntvdm_exe_session_valid(const ntvdm_exe_session *);
int ntvdm_exe_session_select_machine_backend(ntvdm_exe_session *,uint32_t);
int ntvdm_exe_session_activate(ntvdm_exe_session *);
int ntvdm_exe_session_set_mvdm_system_root(ntvdm_exe_session *,const char *);
const char *ntvdm_exe_session_mvdm_system_root(const ntvdm_exe_session *);
int ntvdm_exe_session_guest_memory_begin(ntvdm_exe_session *);
void ntvdm_exe_session_guest_memory_end(ntvdm_exe_session *);
int ntvdm_exe_session_thread_bind(ntvdm_exe_session *);
int ntvdm_exe_session_thread_bind_owned(ntvdm_exe_session *,uint32_t);
int session_thread_bind_owned_source(ntvdm_exe_session *,uint32_t,const char *);
int session_thread_finish(ntvdm_exe_session *);
int session_thread_unbind(ntvdm_exe_session *);
ntvdm_exe_session *__cdecl session_thread_current(void);
int ntvdm_exe_session_arm_termination_escape(ntvdm_exe_session *);
void ntvdm_exe_session_disarm_termination_escape(ntvdm_exe_session *);
int ntvdm_exe_session_dispose_with_reason(ntvdm_exe_session *,uint32_t *,void (*)(ntvdm_exe_session *));
#ifdef __cplusplus
}
#endif
