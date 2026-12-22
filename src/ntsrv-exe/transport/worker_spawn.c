#include "worker_spawn.h"
#include "common/base_srv/scope.h"
#include "lib-win32/process-launch/attributes.h"

/* Project-added startup transaction recovered from run16_worker_prepare.
 * The transient Job protects only unaccepted startup, not target lifetime.
 * Neither Job observation nor process-tree management is performed. */
DWORD broker_worker_start_admitted(OPENNT_BASE_CONNECTION *connection,DWORD pid,DWORD generation,
    uint64_t reservation,PCWSTR image,PWSTR command,void *environment,DWORD flags,
    const STARTUPINFOW *options,broker_worker_admit admit,void *context,HANDLE *worker)
{
    HANDLE job=NULL;STARTUPINFOEXW startup={0};PROCESS_INFORMATION process={0};win32_process_attributes attributes={0};
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits={0};
    DWORD error=0;
    WCHAR launch[MAX_PATH+32];
    if(!worker)return ERROR_INVALID_PARAMETER;
    *worker=NULL;
    if(!connection || !reservation || !image || !*image || !command || !options ||
        options->cb!=sizeof(*options))return ERROR_INVALID_PARAMETER;
    error=broker_package_check_image(image);
    if(error)return error;
    job=CreateJobObjectW(NULL,NULL);if(!job)return GetLastError();
    limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if(!SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limits,sizeof(limits)))
        {error=GetLastError();goto done;}
    error=win32_process_attributes_init(&attributes,PROC_THREAD_ATTRIBUTE_JOB_LIST,&job,sizeof(job));
    if(error)goto done;
    startup.lpAttributeList=attributes.list;
    startup.StartupInfo=*options;startup.StartupInfo.cb=sizeof(startup);
    /* Command records, not a resident worker, own inherited target streams. */
    startup.StartupInfo.dwFlags&=~STARTF_USESTDHANDLES;
    startup.StartupInfo.hStdInput=NULL;startup.StartupInfo.hStdOutput=NULL;
    startup.StartupInfo.hStdError=NULL;
    /* Both server-owned commands start with a quoted image. XP copies the
     * whole tail after WOW's -a to KRNL386, so never append private options. */
    PCWSTR args=wcschr(command+1,L'"');
    if(!args){error=ERROR_INVALID_PARAMETER;goto done;}
    if(swprintf_s(launch,ARRAYSIZE(launch),L"%.*ls --id=%lu%ls",
        (int)(args+1-command),command,broker_run16_id,args+1)<0)
        {error=ERROR_FILENAME_EXCED_RANGE;goto done;}
    if(!CreateProcessW(image,launch,NULL,NULL,FALSE,
        flags|CREATE_SUSPENDED|EXTENDED_STARTUPINFO_PRESENT,environment,NULL,
        &startup.StartupInfo,&process)){error=GetLastError();goto done;}
    error=OpenNtBaseServicePrepareWorker(connection,pid,generation,reservation,process.hProcess);
    if(error)goto done;
    /* Original DOS/WOW Update and frontend admission must precede Resume.
     * This callback is service-private, never a remotely supplied operation. */
    if(admit && (error=admit(context,process.hProcess)))goto done;
    /* Finish all fallible handle preparation while the worker is suspended.
     * After Resume it may immediately consume the already-published DOS record;
     * no later export failure may turn that running task into startup rollback. */
    if(!DuplicateHandle(GetCurrentProcess(),process.hProcess,GetCurrentProcess(),worker,
        PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,0))
        {error=GetLastError();goto done;}
    limits.BasicLimitInformation.LimitFlags=0;
    if(!SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limits,sizeof(limits)))
        {error=GetLastError();goto done;}
    if(ResumeThread(process.hThread)==(DWORD)-1){error=GetLastError();goto done;}
done:
    if(error && process.hProcess) {
        /* No task delivery has succeeded. Never kill a handed-off worker. */
        TerminateProcess(process.hProcess,error);WaitForSingleObject(process.hProcess,INFINITE);
    }
    if(error && *worker){CloseHandle(*worker);*worker=NULL;}
    if(process.hThread)CloseHandle(process.hThread);
    if(process.hProcess)CloseHandle(process.hProcess);
    win32_process_attributes_destroy(&attributes);
    CloseHandle(job);return error;
}
DWORD broker_worker_start(OPENNT_BASE_CONNECTION *connection,DWORD pid,DWORD generation,
    uint64_t reservation,PCWSTR image,PWSTR command,void *environment,DWORD flags,
    const STARTUPINFOW *options,HANDLE *worker)
{
    return broker_worker_start_admitted(connection,pid,generation,reservation,image,
        command,environment,flags,options,NULL,NULL,worker);
}
