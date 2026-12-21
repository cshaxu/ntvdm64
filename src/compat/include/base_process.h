#pragma once
#include <ntcsrsrv.h>
typedef struct {BOOL (*retain)(HANDLE,HANDLE *);} OPENNT_BASE_PROCESS_PROVIDER;
typedef struct {CRITICAL_SECTION lock; LIST_ENTRY list; DWORD next; const OPENNT_BASE_PROCESS_PROVIDER *provider;} OPENNT_BASE_PROCESS_REGISTRY;
typedef OPENNT_BASE_PROCESS_REGISTRY Reg;
BOOL OpenNtBaseInitializeProcessRegistry(Reg *,const OPENNT_BASE_PROCESS_PROVIDER *);
BOOL OpenNtBaseDestroyProcessRegistry(Reg *);
BOOL OpenNtBaseProcessRegistryIsEmpty(Reg *);
BOOL OpenNtBaseRegisterProcess(Reg *,PCSR_PROCESS,HANDLE);
BOOL OpenNtBaseRemoveProcess(Reg *,PCSR_PROCESS);
BOOL OpenNtBaseRetainRegisteredProcess(Reg *,DWORD,DWORD,HANDLE *);
Reg *OpenNtBaseBindProcessRegistry(Reg *);
