#pragma once
#include <windows.h>
typedef struct worker_base_publication worker_base_publication;
typedef DWORD (*publish_fn)(void *,const void *,SIZE_T);
worker_base_publication *worker_base_publication_create(publish_fn,void *,HANDLE);
void worker_base_publication_destroy(worker_base_publication *);
typedef DWORD (*worker_base_publication_capture_fn)(void *,void **,SIZE_T *);
DWORD worker_base_publication_active(worker_base_publication *,BOOL);
DWORD worker_base_publication_offer(worker_base_publication *,const void *,SIZE_T,BOOL *);
DWORD worker_base_publication_commit(worker_base_publication *,const void *,SIZE_T);
DWORD worker_base_publication_signal(worker_base_publication *);
DWORD worker_base_publication_set_capture(worker_base_publication *,worker_base_publication_capture_fn,void *);
