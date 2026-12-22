#include "worker_spawn.h"
#include "common/base_srv/scope.h"
#include "lib-win32/process-launch/attributes.h"

/* Job ownership protects only the suspended admission interval. */
static DWORD protect(HANDLE job, DWORD mode)
{
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits={0};
    limits.BasicLimitInformation.LimitFlags=mode;
    return SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limits,sizeof(limits))
        ? 0 : GetLastError();
}

DWORD broker_worker_start(OPENNT_BASE_CONNECTION *connection,DWORD pid,DWORD generation,
    uint64_t reservation,PCWSTR image,PWSTR command,void *environment,DWORD flags,
    const STARTUPINFOW *options,broker_worker_admit admit,void *context,HANDLE *worker)
{
    if(!worker)return ERROR_INVALID_PARAMETER;
    *worker=NULL;
    if(!connection || !reservation || !image || !*image || !command || *command!=L'"' ||
       !options || options->cb!=sizeof(*options))return ERROR_INVALID_PARAMETER;
    DWORD error=broker_package_check_image(image);
    if(error)return error;
    PCWSTR tail=wcschr(command+1,L'"');
    if(!tail)return ERROR_INVALID_PARAMETER;
    /* Preserve the WOW -a tail verbatim. */
    WCHAR line[MAX_PATH+32];
    ++tail;
    if(swprintf_s(line,ARRAYSIZE(line),L"%.*ls --id=%lu%ls",(int)(tail-command),command,
        broker_run16_id,tail)<0)return ERROR_FILENAME_EXCED_RANGE;
    HANDLE job=CreateJobObjectW(NULL,NULL);
    if(!job)return GetLastError();
    win32_process_attributes attributes={0};
    error=protect(job,JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE);
    if(!error)error=win32_process_attributes_init(&attributes,PROC_THREAD_ATTRIBUTE_JOB_LIST,&job,sizeof(job));
    if(!error) {
        STARTUPINFOEXW si={*options,attributes.list};
        si.StartupInfo.cb=sizeof(si);
        si.StartupInfo.dwFlags&=~STARTF_USESTDHANDLES;
        si.StartupInfo.hStdInput=si.StartupInfo.hStdOutput=si.StartupInfo.hStdError=NULL;
        PROCESS_INFORMATION pi;
        if(!CreateProcessW(image,line,NULL,NULL,FALSE,flags|CREATE_SUSPENDED|EXTENDED_STARTUPINFO_PRESENT,
            environment,NULL,&si.StartupInfo,&pi))error=GetLastError();
        else {
            HANDLE self=GetCurrentProcess(),output=NULL;
            error=OpenNtBaseServicePrepareWorker(connection,pid,generation,reservation,pi.hProcess);
            if(!error && admit)error=admit(context,pi.hProcess);
            if(!error && !DuplicateHandle(self,pi.hProcess,self,&output,
                PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,0))error=GetLastError();
            if(!error)error=protect(job,0);
            if(!error && ResumeThread(pi.hThread)==(DWORD)-1)error=GetLastError();
            if(error) {
                if(output)CloseHandle(output);
                TerminateProcess(pi.hProcess,error);
                WaitForSingleObject(pi.hProcess,INFINITE);
            } else *worker=output;
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
        }
    }
    win32_process_attributes_destroy(&attributes);
    CloseHandle(job);
    return error;
}
