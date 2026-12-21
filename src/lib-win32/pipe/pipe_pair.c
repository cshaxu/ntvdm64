#include "pipe_pair.h"

DWORD win32_pipe_pair_create(PCWSTR name,HANDLE *server,HANDLE *client)
{
    if(!server || !client || client==server)return ERROR_INVALID_PARAMETER;
    *server=*client=INVALID_HANDLE_VALUE;
    if(!name || !*name)return ERROR_INVALID_PARAMETER;
    HANDLE listener=CreateNamedPipeW(name,PIPE_ACCESS_DUPLEX|FILE_FLAG_FIRST_PIPE_INSTANCE|
        FILE_FLAG_OVERLAPPED,PIPE_TYPE_BYTE|PIPE_REJECT_REMOTE_CLIENTS,1,32768,32768,0,NULL);
    if(listener==INVALID_HANDLE_VALUE)return GetLastError();
    /* A new instance accepts its first open immediately. No reconnect or
     * pending ConnectNamedPipe is needed for a single-use pair. */
    *client=CreateFileW(name,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,
        SECURITY_SQOS_PRESENT|SECURITY_IDENTIFICATION|FILE_FLAG_OVERLAPPED,NULL);
    if(*client==INVALID_HANDLE_VALUE){
        DWORD error=GetLastError();
        CloseHandle(listener);
        return error;
    }
    *server=listener;
    return ERROR_SUCCESS;
}
