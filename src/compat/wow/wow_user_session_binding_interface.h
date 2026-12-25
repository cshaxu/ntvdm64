#pragma once
#include "../include/host_context.h"
#include <windows.h>
struct compat_wow_task_order_thread;
struct compat_wow_class_client_context;
struct compat_wow_user_task_lifecycle;
typedef struct compat_wow_user_runtime_thread compat_wow_user_runtime_thread;
typedef struct {
    BOOL (WINAPI *unbind)(compat_wow_user_runtime_thread *);
    BOOL (WINAPI *dispose)(struct compat_wow_user_task_lifecycle *);
} compat_wow_user_runtime_lifecycle_ops;
typedef struct {
    INIT_ONCE once;
    SRWLOCK lock;
    DWORD process_id;
    volatile DWORD owner_thread_id;
    struct compat_wow_user_task_lifecycle *lifecycle;
    const compat_wow_user_runtime_lifecycle_ops *lifecycle_ops;
} compat_wow_user_runtime;
#define COMPAT_WOW_USER_RUNTIME_INITIALIZER {0}
struct compat_wow_user_runtime_thread {
    compat_wow_user_runtime *runtime;
    struct compat_wow_task_order_thread *thread;
    struct compat_wow_class_client_context *classes;
    BOOL exclusive_held,terminal_exit,resource_cleanup_live;
    struct compat_wow_user_native_call *call;
};
typedef struct {
    compat_host_context *host;
    compat_wow_user_runtime *runtime;
    BOOL registered;
} compat_wow_user_session_binding;
BOOL WINAPI compat_wow_user_session_attach(compat_wow_user_session_binding *,compat_host_context *,compat_wow_user_runtime *);
BOOL WINAPI compat_wow_user_session_detach(compat_wow_user_session_binding *);
BOOL WINAPI compat_wow_user_runtime_initialize(compat_wow_user_runtime *);
BOOL WINAPI compat_wow_user_runtime_bind(compat_wow_user_runtime_thread *,compat_wow_user_runtime *,struct compat_wow_task_order_thread *,struct compat_wow_class_client_context *);
BOOL WINAPI wow_user_runtime_unbind(compat_wow_user_runtime_thread *);
compat_wow_user_runtime_thread *WINAPI wow_user_runtime_current(void);

BOOL WINAPI wow_user_runtime_enter(compat_wow_user_runtime_thread *);
BOOL WINAPI wow_user_runtime_leave(compat_wow_user_runtime_thread *);
BOOL WINAPI wow_user_runtime_leave_for_callout(compat_wow_user_runtime_thread *);
BOOL WINAPI wow_user_runtime_reenter_after_callout(compat_wow_user_runtime_thread *);
BOOL WINAPI wow_user_runtime_set_context(compat_wow_user_runtime_thread *,struct compat_wow_task_order_thread *,struct compat_wow_class_client_context *);
