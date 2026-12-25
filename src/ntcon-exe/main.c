#include "session_arguments.h"
#include "session_service.h"
#include "common/base-srv/base_rpc_client_interface.h"
#include "common/base-srv/scope_interface.h"
#include "common/protocol/frontend_lifecycle_interface.h"

static DWORD ntcon_exe_serve(HANDLE creator,HANDLE token,HANDLE restored,BOOL borrowed){
    frontend_base_service owner={0};
    common_frontend_key key={0};
    HANDLE changed=NULL;
    DWORD pid=GetProcessId(creator),status=ERROR_ACCESS_DENIED;
    if(pid && WaitForSingleObject(creator,0)==WAIT_TIMEOUT)
        status=AttachConsole(pid) ? common_base_srv_client_register_frontend_root(token,&key,&changed) : GetLastError();
    CloseHandle(creator);
    if(!status)status=common_base_srv_client_report_current_console_members();
    if(!status)status=common_base_srv_client_register_frontend_lease(&key,(UINT_PTR)GetConsoleWindow(),pid,borrowed,restored);
    CloseHandle(restored);
    if(!status)status=ntcon_exe_frontend_service_start_process(&key,token,changed,&owner);
    DWORD report=common_base_srv_client_frontend_startup_result(token,status);
    if(!status)status=report;
    if(!status){
        HANDLE pump=owner.thread;
        if(WaitForSingleObject(pump,INFINITE)!=WAIT_OBJECT_0 || !GetExitCodeThread(pump,&status))status=GetLastError();
    }
    DWORD cleanup=ntcon_exe_frontend_service_close(&owner);
    if(!cleanup && key.instance)cleanup=common_base_srv_client_frontend_notice(&key,COMMON_PROTOCOL_FE_NOTICE_RESTORED);
    if(changed)CloseHandle(changed);
    CloseHandle(token);
    return status ? status : cleanup;
}
int wmain(int argc,WCHAR **argv){
    UINT_PTR handles[3];
    if(argc!=7 || wcscmp(argv[1],L"--session") || (wcscmp(argv[5],L"0") && wcscmp(argv[5],L"1")) ||
       !common_base_srv_broker_parse_id(argv[6],wcslen(argv[6]),&common_base_srv_broker_run16_id))return ERROR_INVALID_PARAMETER;
    for(unsigned i=0;i<ARRAYSIZE(handles);++i)
        if(!ntcon_exe_frontend_session_resource(argv[i+2],&handles[i]))return ERROR_INVALID_PARAMETER;
    DWORD status=common_base_srv_client_connect_current_timeout(COMMON_PROTOCOL_LIFECYCLE_GRACE_MS);
    if(status)return status;
    status=ntcon_exe_serve((HANDLE)handles[0],(HANDLE)handles[1],(HANDLE)handles[2],*argv[5]==L'1');
    common_base_srv_client_disconnect_current();
    return status;
}
