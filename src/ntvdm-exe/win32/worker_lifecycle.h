#pragma once
#include <windows.h>
#include "ntvdm-exe/session/session.h"
DWORD ntvdm_worker_lifecycle_begin(session *,BOOL);
DWORD ntvdm_worker_lifecycle_activate(void);
void NtvdmActivateLifecycle(void);
DWORD ntvdm_worker_lifecycle_fault_event(HANDLE *);
DWORD ntvdm_worker_lifecycle_exit_result(DWORD);
void ntvdm_worker_lifecycle_end(void);
