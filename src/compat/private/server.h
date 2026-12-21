#pragma once
#include <basesrv.h>
#include "compat/include/base_process.h"
#include "compat/include/base_resource_scope.h"
#include <base_interactive.h>
typedef struct {
    PCSR_THREAD thread;
    Reg *registry;
    const OPENNT_BASE_RESOURCE_BINDING *resources;
    const OPENNT_BASE_INTERACTIVE_SCOPE *interactive;
    const void *message;
} server_context;
extern __declspec(thread) server_context request;
PCSR_PROCESS server_process(HANDLE);
NTSTATUS server_redirect(PVDMINFO,BOOL);
