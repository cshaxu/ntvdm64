#pragma once
#include "frontend-base/service_interface.h"
#include "common/protocol/frontend_instance_interface.h"

/* A single command owns this object until retirement joins its callbacks. */
typedef struct ntvdm_exe_vm_host {
    frontend_base_service pump;
    common_frontend_key key;
    HANDLE cancel;
    struct compat_vm_io *io;
    common_protocol_frontend_location id;
} ntvdm_exe_vm_host;
DWORD ntvdm_exe_vm_host_register(ntvdm_exe_vm_host *,uint64_t,uint64_t,struct compat_vm_io *,common_protocol_frontend_location *);
DWORD ntvdm_exe_vm_host_retire(ntvdm_exe_vm_host *,const common_protocol_frontend_location *);
DWORD ntvdm_exe_vm_host_launch_context(ntvdm_exe_vm_host *,const common_protocol_frontend_location *,HANDLE *,HANDLE *);
