#include "worker_spawn.h"
#include "lib-win32/process-observation/observation_interface.h"
#include "common/base-srv/scope_interface.h"
#include "lib-win32/process-launch/child_interface.h"

DWORD ntsrv_exe_broker_worker_start(ntsrv_exe_base_connection *owner,DWORD pid,DWORD generation,
    uint64_t reservation,PCWSTR image,PWSTR command,void *environment,DWORD flags,
    const STARTUPINFOW *startup,ntsrv_exe_broker_worker_admit admit,void *context,HANDLE *worker)
{
    PROCESS_INFORMATION child={0};
    STARTUPINFOW defaults={sizeof(defaults)};
    HANDLE result=NULL;
    *worker=NULL;
    DWORD error=common_base_srv_broker_package_check_image(image);
    if(error)return error;
    if(!CreateProcessW(image,command,NULL,NULL,!!(flags&EXTENDED_STARTUPINFO_PRESENT),
        flags|CREATE_SUSPENDED,environment,NULL,startup ? (STARTUPINFOW *)startup : &defaults,&child))
        return GetLastError();
    if(!lib_win32_process_observation_retain(child.hProcess,&result))error=GetLastError();
    if(!error && reservation)
        error=ntsrv_exe_base_service_prepare_worker(owner,pid,generation,reservation,child.hProcess);
    if(!error && admit)error=admit(context,child.hProcess);
    error=lib_win32_process_launch_commit(&child,error,TRUE);
    if(error){
        if(result)CloseHandle(result);
        return error;
    }
    CloseHandle(child.hThread);
    CloseHandle(child.hProcess);
    *worker=result;
    return 0;
}
