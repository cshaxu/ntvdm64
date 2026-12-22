#include "worker_spawn.h"
#include "common/base_srv/scope.h"
#include "lib-win32/process-launch/child.h"

DWORD broker_worker_start(OPENNT_BASE_CONNECTION *owner,DWORD pid,DWORD generation,
    uint64_t reservation,PCWSTR image,PWSTR command,void *environment,DWORD flags,
    const STARTUPINFOW *startup,broker_worker_admit admit,void *context,HANDLE *worker)
{
    PROCESS_INFORMATION child={0};
    STARTUPINFOW defaults={sizeof(defaults)};
    HANDLE self=GetCurrentProcess(),result=NULL;
    *worker=NULL;
    DWORD error=broker_package_check_image(image);
    if(error)return error;
    if(!CreateProcessW(image,command,NULL,NULL,!!(flags&EXTENDED_STARTUPINFO_PRESENT),
        flags|CREATE_SUSPENDED,environment,NULL,startup ? (STARTUPINFOW *)startup : &defaults,&child))
        return GetLastError();
    if(!DuplicateHandle(self,child.hProcess,self,&result,
        SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,0))error=GetLastError();
    if(!error && reservation)
        error=OpenNtBaseServicePrepareWorker(owner,pid,generation,reservation,child.hProcess);
    if(!error && admit)error=admit(context,child.hProcess);
    error=win32_process_commit(&child,error,TRUE);
    if(error){
        if(result)CloseHandle(result);
        return error;
    }
    CloseHandle(child.hThread);
    CloseHandle(child.hProcess);
    *worker=result;
    return 0;
}
