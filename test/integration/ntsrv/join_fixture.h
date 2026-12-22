#pragma once
static DWORD fixture_join(OPENNT_BASE_CONNECTION *caller,DWORD pid,DWORD generation,HANDLE root,HANDLE execution)
{
    HANDLE receipt=NULL;
    DWORD owner=0;
    DWORD status=OpenNtBaseServiceJoinFrontend(caller,pid,generation,root,execution,&receipt,&owner);
    if(!status && (!receipt || !owner))status=ERROR_INVALID_DATA;
    if(receipt)CloseHandle(receipt);
    return status;
}
