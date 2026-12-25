#ifndef NTSRV_EXE_FRONTEND_ADMISSION_H
#define NTSRV_EXE_FRONTEND_ADMISSION_H
#include "ntsrv-exe/service/base_service.h"
DWORD ntsrv_exe_broker_frontend_admit(ntsrv_exe_base_connection *,DWORD,DWORD,
    HANDLE process,HANDLE capability,HANDLE restored,HANDLE startup_result);
void ntsrv_exe_broker_frontend_clear_admission(ntsrv_exe_base_connection *);
#endif
