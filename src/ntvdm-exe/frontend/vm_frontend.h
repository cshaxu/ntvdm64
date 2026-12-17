#ifndef NTVDM_VM_FRONTEND_H
#define NTVDM_VM_FRONTEND_H

#include "frontend-base/channel.h"
#include "common/protocol/frontend_instance.h"

typedef struct ntvdm_vm_host ntvdm_vm_host;
/* All handles are borrowed for this dispatch only. Retirement and broker
 * loss must also interrupt a wait for guest application, before channel join. */
typedef struct ntvdm_vm_cancel {
    HANDLE stop,worker,retired,broker;
} ntvdm_vm_cancel;

/* Registry control is internally synchronized. Destroy requires drained control
 * callers. I/O callbacks run on
 * the instance's channel thread and must not call registry control or retain
 * protocol buffer pointers. Context and input_ready remain borrowed until
 * retirement succeeds. No guest address may be used as a callback context. */
typedef struct ntvdm_vm_io {
    DWORD (*dispatch)(void *,const ntvdm_vm_cancel *,const console_io_request *,console_io_reply *,frontend_base_result *);
    DWORD (*input_pending)(void *,BOOL *);
    void (*finish)(void *);
} ntvdm_vm_io;

DWORD ntvdm_vm_host_create(ntvdm_vm_host **);
/* The returned identity must be retained even on a post-registration error:
 * the registry owns rollback and retire remains required before context free. */
DWORD ntvdm_vm_host_register(ntvdm_vm_host *,uint64_t vm,HANDLE input_ready,
    const ntvdm_vm_io *,void *context,common_frontend_location *);
/* Returns an owned, wait-only capability for the existing launch/context RPC.
 * This does not bind or change the host worker's upstream execution context. */
DWORD ntvdm_vm_host_origin(ntvdm_vm_host *,const common_frontend_location *,HANDLE *);
DWORD ntvdm_vm_host_retire(ntvdm_vm_host *,const common_frontend_location *);
DWORD ntvdm_vm_host_launch_context(ntvdm_vm_host *,const common_frontend_location *,HANDLE *,HANDLE *);
/* Close rejects admission and drains callbacks. Destroy only once callers have stopped. */
DWORD ntvdm_vm_host_close(ntvdm_vm_host *);
/* Failure retains the registry and any contexts still borrowed by callbacks. */
DWORD ntvdm_vm_host_destroy(ntvdm_vm_host *);

#endif
