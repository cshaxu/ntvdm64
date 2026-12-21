#pragma once
#include <ntcsrsrv.h>
typedef struct {CRITICAL_SECTION lock; LIST_ENTRY list; DWORD next;} OPENNT_BASE_PROCESS_REGISTRY;
typedef OPENNT_BASE_PROCESS_REGISTRY Reg;
BOOL OpenNtBaseInitializeProcessRegistry(Reg *);
BOOL OpenNtBaseDestroyProcessRegistry(Reg *);
BOOL OpenNtBaseProcessRegistryIsEmpty(Reg *);
BOOL OpenNtBaseRegisterProcess(Reg *,PCSR_PROCESS,HANDLE);
BOOL OpenNtBaseRemoveProcess(Reg *,PCSR_PROCESS);
BOOL OpenNtBaseRetainRegisteredProcess(Reg *,DWORD,DWORD,HANDLE *);
Reg *OpenNtBaseBindProcessRegistry(Reg *);
