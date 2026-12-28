#pragma once
static DWORD ntsrv_exe_test_join(ntsrv_exe_base_connection *caller,DWORD pid,DWORD generation,HANDLE root,HANDLE execution)
{
    HANDLE receipt=NULL;
    DWORD owner=0;
    DWORD status=ntsrv_exe_base_service_join_frontend(caller,pid,generation,root,execution,&receipt,&owner);
    if(!status && (!receipt || !owner))status=ERROR_INVALID_DATA;
    if(receipt)CloseHandle(receipt);
    return status;
}
