#pragma once
#include "basesrv.h"
#include "compat/base/base_process_interface.h"
#include "compat/server/base_resource_scope_interface.h"
#include "../base/base_interactive_interface.h"
typedef struct {
    PCSR_THREAD thread;
    compat_base_registry_ref *registry;
    compat_server_base_resource_scope *resources;
    const compat_base_interactive_scope *interactive;
} compat_server_context;
extern __declspec(thread) compat_server_context compat_server_request;
PCSR_PROCESS compat_server_process(HANDLE);
NTSTATUS compat_server_redirect(PVDMINFO,BOOL);
