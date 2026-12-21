#pragma once
#include "guest_memory_lease.h"
#include <setjmp.h>
enum { COMPAT_HOST_CONTEXT_READY, COMPAT_HOST_CONTEXT_ACTIVE, COMPAT_HOST_CONTEXT_CANCELLED, COMPAT_HOST_CONTEXT_COMPLETED };
enum { COMPAT_HOST_THREAD_UNSPECIFIED, COMPAT_HOST_THREAD_MACHINE_ENTRY, COMPAT_HOST_THREAD_ORIGINAL_WORKER };
enum { COMPAT_HOST_CLEANUP_LIMIT=16, COMPAT_HOST_THREAD_HOOK_LIMIT=4, COMPAT_HOST_THREAD_SOURCE_BYTES=64, COMPAT_MVDM_SYSTEM_ROOT_BYTES=260 };
typedef int (*compat_host_thread_hook_fn)(void *);
typedef struct { compat_host_thread_hook_fn bind,unbind; void *arg; } host_hook;
typedef struct { void (*release)(void *); void *arg; } host_release;
typedef struct compat_host_context {
    guest_memory_lease_context *guest_memory;
    uint32_t state,epoch,cleanup_count;
    char mvdm_system_root[COMPAT_MVDM_SYSTEM_ROOT_BYTES];
    struct {
        volatile long count,owners[3];
        unsigned hook_count;
        host_hook hooks[COMPAT_HOST_THREAD_HOOK_LIMIT];
        char original_worker_source[COMPAT_HOST_THREAD_SOURCE_BYTES];
    } threads;
    jmp_buf *escape_stack;
    host_release cleanup[COMPAT_HOST_CLEANUP_LIMIT];
    uint8_t *presentation_text_storage;
    uint32_t columns,rows,bytes;
    void *mouse,*console_endpoint;
    struct guest_arena *physical_mapping;
    struct native_capture *mvdm_command_native_child;
    long text_cursor_count;
} compat_host_context;
compat_host_context *compat_host_context_current(void);
int compat_host_context_active(const compat_host_context *);
int compat_host_context_valid(const compat_host_context *);
int compat_host_thread_register(compat_host_context *,compat_host_thread_hook_fn,compat_host_thread_hook_fn,void *);
int compat_host_thread_unregister(compat_host_context *,compat_host_thread_hook_fn,compat_host_thread_hook_fn,void *);
int compat_host_thread_bind(compat_host_context *,uint32_t,const char *);
int compat_host_thread_unbind(compat_host_context *);
int compat_host_thread_finish(compat_host_context *);
int compat_host_thread_is_finishing(void);
uint32_t compat_host_thread_count(const compat_host_context *);
uint32_t compat_host_thread_owner_count(const compat_host_context *,uint32_t);
int compat_host_escape_arm(compat_host_context *,jmp_buf *,uint32_t *);
void compat_host_escape_disarm(compat_host_context *);
int compat_host_escape_terminate_current(uint32_t);
int compat_host_context_register(compat_host_context *,void (*)(void *),void *);
void compat_host_context_release_resources(compat_host_context *);
void compat_host_context_dispose(compat_host_context *);
int compat_host_text_acquire_writable(compat_host_context *,uint32_t,uint32_t,uint32_t,uint8_t **);
int compat_host_text_snapshot(const compat_host_context *,uint8_t *,uint32_t,uint32_t *,uint32_t *,uint32_t *);
void compat_host_text_clear(compat_host_context *);
#define compat_host_context_bind(h) compat_host_thread_bind((h),COMPAT_HOST_THREAD_UNSPECIFIED,NULL)
#define compat_host_context_unbind compat_host_thread_unbind

int compat_host_text_describe(const compat_host_context *,uint32_t *,uint32_t *,uint32_t *);
