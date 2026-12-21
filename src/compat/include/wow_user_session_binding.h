#pragma once
#include "host_context.h"
#include <windows.h>
struct wow_task_order_thread;
struct wow_class_client_context;
struct wow_user_task_lifecycle;
typedef struct wow_user_runtime_thread wow_user_runtime_thread;
typedef struct {
    BOOL (WINAPI *unbind)(wow_user_runtime_thread *);
    BOOL (WINAPI *dispose)(struct wow_user_task_lifecycle *);
} wow_user_runtime_lifecycle_ops;
typedef struct {
    INIT_ONCE once;
    SRWLOCK lock;
    DWORD process_id;
    volatile DWORD owner_thread_id;
    struct wow_user_task_lifecycle *lifecycle;
    const wow_user_runtime_lifecycle_ops *lifecycle_ops;
} wow_user_runtime;
#define WOW_USER_RUNTIME_INITIALIZER {0}
struct wow_user_runtime_thread {
    wow_user_runtime *runtime;
    struct wow_task_order_thread *thread;
    struct wow_class_client_context *classes;
    BOOL exclusive_held,terminal_exit,resource_cleanup_live;
    struct wow_user_native_call *call;
};
typedef struct {
    compat_host_context *host;
    wow_user_runtime *runtime;
    BOOL registered;
} wow_user_session_binding;
BOOL WINAPI wow_user_session_attach(wow_user_session_binding *,compat_host_context *,wow_user_runtime *);
BOOL WINAPI wow_user_session_detach(wow_user_session_binding *);
BOOL WINAPI wow_user_runtime_initialize(wow_user_runtime *);
BOOL WINAPI wow_user_runtime_bind(wow_user_runtime_thread *,wow_user_runtime *,struct wow_task_order_thread *,struct wow_class_client_context *);
BOOL WINAPI wow_user_runtime_unbind(wow_user_runtime_thread *);
wow_user_runtime_thread *WINAPI wow_user_runtime_current(void);

BOOL WINAPI wow_user_runtime_enter(wow_user_runtime_thread *);
BOOL WINAPI wow_user_runtime_leave(wow_user_runtime_thread *);
BOOL WINAPI wow_user_runtime_leave_for_callout(wow_user_runtime_thread *);
BOOL WINAPI wow_user_runtime_reenter_after_callout(wow_user_runtime_thread *);
BOOL WINAPI wow_user_runtime_set_context(wow_user_runtime_thread *,struct wow_task_order_thread *,struct wow_class_client_context *);
