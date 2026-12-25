#pragma once
#include <windows.h>
typedef struct compat_console_worker_base_publication compat_console_worker_base_publication;
typedef DWORD (*compat_console_publish_fn)(void *,const void *,SIZE_T);
compat_console_worker_base_publication *compat_console_worker_base_publication_create(compat_console_publish_fn,void *,HANDLE);
void compat_console_worker_base_publication_destroy(compat_console_worker_base_publication *);
typedef DWORD (*compat_console_worker_base_publication_capture_fn)(void *,void **,SIZE_T *);
DWORD compat_console_worker_base_publication_active(compat_console_worker_base_publication *,BOOL);
/* Consumes owned process-heap packets even on error. Borrowed data expires on return. */
DWORD compat_console_worker_base_publication_submit(compat_console_worker_base_publication *,void *,SIZE_T,BOOL owned);
DWORD compat_console_worker_base_publication_signal(compat_console_worker_base_publication *);
DWORD compat_console_worker_base_publication_set_capture(compat_console_worker_base_publication *,compat_console_worker_base_publication_capture_fn,void *);
