#pragma once
#include "../xp-abi/ntcsrsrv.h"
typedef struct {CRITICAL_SECTION lock; LIST_ENTRY list; DWORD next;} compat_base_process_registry;
typedef compat_base_process_registry compat_base_registry_ref;
BOOL compat_base_initialize_process_registry(compat_base_registry_ref *);
BOOL compat_base_destroy_process_registry(compat_base_registry_ref *);
BOOL compat_base_process_registry_is_empty(compat_base_registry_ref *);
BOOL compat_base_register_process(compat_base_registry_ref *,PCSR_PROCESS,HANDLE);
BOOL compat_base_remove_process(compat_base_registry_ref *,PCSR_PROCESS);
BOOL compat_base_retain_registered_process(compat_base_registry_ref *,DWORD,DWORD,HANDLE *);
compat_base_registry_ref *compat_base_bind_process_registry(compat_base_registry_ref *);
