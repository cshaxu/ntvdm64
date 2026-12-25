#pragma once
#include "compat/console/input_readiness_interface.h"
typedef struct worker_base_input_watch worker_base_input_watch;
typedef DWORD (*worker_base_input_ready_fn)(void *);
typedef void (*worker_base_input_shutdown_fn)(void *);
typedef void (*worker_base_input_failure_fn)(void *,DWORD);
/* Borrow context and controls through join. Destroy signals the owner's
 * dedicated manual-reset stop event. Cancel callback I/O before joining outside its lock. */
worker_base_input_watch *worker_base_input_watch_create(HANDLE console,HANDLE worker,HANDLE task,HANDLE stop,
    worker_base_input_ready_fn ready,worker_base_input_shutdown_fn console_close,
    worker_base_input_shutdown_fn worker_close,worker_base_input_ready_fn task_close,
    worker_base_input_failure_fn failed,void *context);
DWORD worker_base_input_watch_bind(worker_base_input_watch *,HANDLE source);
compat_console_input_readiness *worker_base_input_watch_readiness(worker_base_input_watch *);
void worker_base_input_watch_destroy(worker_base_input_watch *);
