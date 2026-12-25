#include "pipe_pair_interface.h"

DWORD lib_win32_pipe_pair_create(PCWSTR name,HANDLE *out_server,HANDLE *out_client)
{
    if(!out_server || !out_client || out_client==out_server)return ERROR_INVALID_PARAMETER;
    *out_server=*out_client=INVALID_HANDLE_VALUE;
    if(!name || !*name)return ERROR_INVALID_PARAMETER;
    HANDLE listener=CreateNamedPipeW(name,PIPE_ACCESS_DUPLEX|FILE_FLAG_FIRST_PIPE_INSTANCE|
        FILE_FLAG_OVERLAPPED,PIPE_TYPE_BYTE|PIPE_REJECT_REMOTE_CLIENTS,1,32768,32768,0,NULL);
    if(listener==INVALID_HANDLE_VALUE)return GetLastError();
    /* A new instance accepts its first open immediately. No reconnect or
     * pending ConnectNamedPipe is needed for a single-use pair. */
    *out_client=CreateFileW(name,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,
        SECURITY_SQOS_PRESENT|SECURITY_IDENTIFICATION|FILE_FLAG_OVERLAPPED,NULL);
    if(*out_client==INVALID_HANDLE_VALUE){
        DWORD error=GetLastError();
        CloseHandle(listener);
        return error;
    }
    *out_server=listener;
    return ERROR_SUCCESS;
}
