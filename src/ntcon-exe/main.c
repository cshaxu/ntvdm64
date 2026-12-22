#include "session_arguments.h"
#include "session_service.h"
#include "common/base_srv/scope.h"
#include "common/base_srv/frontend_client.h"
#include "common/base_srv/base_rpc_client.h"

static DWORD run_service(HANDLE caller,HANDLE notification,HANDLE restored,BOOL lease,BOOL borrowed)
{
    frontend_session_service *service=NULL;
    common_frontend_key key={0};
    HANDLE changed=NULL;
    DWORD error=OpenNtBaseClientConnectCurrent();
    if(!error) {
        DWORD pid=0;
        if(WaitForSingleObject(caller,0)!=WAIT_TIMEOUT)error=ERROR_ACCESS_DENIED;
        else if(!(pid=GetProcessId(caller)) || !AttachConsole(pid))error=GetLastError();
        if(!error)error=OpenNtBaseClientRegisterFrontendRoot(notification,&key,&changed);
        if(!error)error=OpenNtBaseClientReportCurrentConsoleMembers();
        /* A pseudoconsole can expose different HWNDs to the two processes. */
        if(!error && lease)error=OpenNtBaseClientRegisterFrontendLease(&key,
            (UINT_PTR)GetConsoleWindow(),pid,borrowed,restored);
        if(!error)error=frontend_service_start_process(&key,notification,changed,&service);
        DWORD sent=OpenNtBaseClientFrontendStartupResult(notification,error);
        if(sent)error=sent;
    }
    if(!error) {
        HANDLE thread=frontend_service_thread(service);
        if(WaitForSingleObject(thread,INFINITE)!=WAIT_OBJECT_0 || !GetExitCodeThread(thread,&error))
            error=GetLastError();
    }
    DWORD completion=frontend_service_close(service);
    if(!completion && key.instance)completion=OpenNtBaseClientFrontendNotice(&key,FE_NOTICE_RESTORED);
    OpenNtBaseClientDisconnectCurrent();
    if(changed)CloseHandle(changed);
    return error ? error : completion;
}

int wmain(int argc,WCHAR **argv)
{
    if(argc>1 && broker_parse_id(argv[argc-1],wcslen(argv[argc-1]),&broker_run16_id))--argc;
    BOOL lease=argc==7;
    if((argc!=5 && !lease) || wcscmp(argv[1],L"--session"))return ERROR_INVALID_PARAMETER;
    UINT_PTR handle[3];
    for(int i=0;i<3;++i)
        if(!frontend_session_resource(argv[i+2],&handle[i]))return ERROR_INVALID_PARAMETER;
    uint64_t window;
    if(lease && ((wcscmp(argv[5],L"0") && wcscmp(argv[5],L"1")) ||
        !frontend_session_window(argv[6],&window)))return ERROR_INVALID_PARAMETER;
    DWORD result=run_service((HANDLE)handle[0],(HANDLE)handle[1],(HANDLE)handle[2],lease,lease && argv[5][0]==L'1');
    for(int i=0;i<3;++i)CloseHandle((HANDLE)handle[i]);
    return (int)result;
}
