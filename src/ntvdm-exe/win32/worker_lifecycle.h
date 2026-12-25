#pragma once
#include <windows.h>
#include "ntvdm-exe/session/session.h"
DWORD ntvdm_exe_worker_lifecycle_begin(ntvdm_exe_session *,BOOL);
DWORD ntvdm_exe_worker_lifecycle_activate(void);
void ntvdm_exe_activate_lifecycle(void);
DWORD ntvdm_exe_worker_lifecycle_fault_event(HANDLE *);
DWORD ntvdm_exe_worker_lifecycle_exit_result(DWORD);
void ntvdm_exe_worker_lifecycle_end(void);
