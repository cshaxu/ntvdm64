#ifndef NTSRV_EXE_WORKER_SPAWN_H
#define NTSRV_EXE_WORKER_SPAWN_H
#include "ntsrv-exe/service/base_service.h"
typedef DWORD (*ntsrv_exe_broker_worker_admit)(void *,HANDLE);
DWORD ntsrv_exe_broker_worker_start(ntsrv_exe_base_connection *,DWORD,DWORD,uint64_t,
    PCWSTR,PWSTR,void *,DWORD,const STARTUPINFOW *,ntsrv_exe_broker_worker_admit,void *,HANDLE *);
#endif
