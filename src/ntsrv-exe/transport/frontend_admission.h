#ifndef NTSRV_FRONTEND_ADMISSION_H
#define NTSRV_FRONTEND_ADMISSION_H
#include "ntsrv-exe/opennt/include/base_service.h"
DWORD broker_frontend_admit(OPENNT_BASE_CONNECTION *,DWORD,DWORD,
    HANDLE process,HANDLE capability,HANDLE restored,HANDLE startup_result);
void broker_frontend_clear_admission(OPENNT_BASE_CONNECTION *);
#endif
