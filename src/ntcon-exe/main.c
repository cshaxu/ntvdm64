#include "session_service.h"
#include "session_arguments.h"
#include "common/base_srv/base_rpc_client.h"
#include "common/base_srv/frontend_client.h"
#include "common/base_srv/scope.h"
#include "common/protocol/frontend_lifecycle.h"

int wmain(int argc,WCHAR **argv) {
    UINT_PTR process,token,restored;
    uint64_t window;
    if(argc!=8 || wcscmp(argv[1],L"--session") ||
       !frontend_session_resource(argv[2],&process) ||
       !frontend_session_resource(argv[3],&token) ||
       !frontend_session_resource(argv[4],&restored) ||
       (wcscmp(argv[5],L"0") && wcscmp(argv[5],L"1")) ||
       !frontend_session_window(argv[6],&window) ||
       !broker_parse_id(argv[7],wcslen(argv[7]),&broker_run16_id))
        return ERROR_INVALID_PARAMETER;

    DWORD error=OpenNtBaseClientConnectCurrentTimeout(OPENNT_LIFECYCLE_GRACE_MS);
    if(error)return error;
    common_frontend_key key={0};
    HANDLE changed=NULL;
    frontend_session_service *service=NULL;
    DWORD pid=GetProcessId((HANDLE)process);
    if(!pid || WaitForSingleObject((HANDLE)process,0)!=WAIT_TIMEOUT)error=ERROR_ACCESS_DENIED;
    if(!error && !AttachConsole(pid))error=GetLastError();
    if(!error)error=OpenNtBaseClientRegisterFrontendRoot((HANDLE)token,&key,&changed);
    CloseHandle((HANDLE)process);
    if(!error)error=OpenNtBaseClientReportCurrentConsoleMembers();
    /* A pseudoconsole can expose distinct HWNDs to the two participants. */
    if(!error)error=OpenNtBaseClientRegisterFrontendLease(&key,(UINT_PTR)GetConsoleWindow(),pid,*argv[5]=='1',(HANDLE)restored);
    CloseHandle((HANDLE)restored);
    if(!error)error=frontend_service_start_process(&key,(HANDLE)token,changed,&service);
    DWORD report=OpenNtBaseClientFrontendStartupResult((HANDLE)token,error);
    if(!error)error=report;
    if(!error){
        HANDLE pump=frontend_service_thread(service);
        if(WaitForSingleObject(pump,INFINITE)!=WAIT_OBJECT_0 || !GetExitCodeThread(pump,&error))
            error=GetLastError();
    }
    DWORD stop=frontend_service_close(service);
    if(!stop && key.instance)stop=OpenNtBaseClientFrontendNotice(&key,FE_NOTICE_RESTORED);
    if(!error)error=stop;
    if(changed)CloseHandle(changed);
    CloseHandle((HANDLE)token);
    OpenNtBaseClientDisconnectCurrent();
    return error;
}
