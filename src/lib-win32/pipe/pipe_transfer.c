#include "pipe_transfer_interface.h"

DWORD lib_win32_pipe_transfer(HANDLE pipe,HANDLE peer,HANDLE stop,HANDLE event,
    BOOL write,void *buffer,DWORD bytes,lib_win32_pipe_wait wait,void *context)
{
    BYTE *cursor=buffer;
    if(!peer || peer==INVALID_HANDLE_VALUE || (!buffer && bytes))return ERROR_INVALID_PARAMETER;
    while(bytes){
        OVERLAPPED io={0};
        DWORD done,error;
        if(stop && WaitForSingleObject(stop,0)==WAIT_OBJECT_0)return ERROR_OPERATION_ABORTED;
        io.hEvent=event;
        if(!ResetEvent(event))return GetLastError();
        if(!(write ? WriteFile(pipe,cursor,bytes,&done,&io) : ReadFile(pipe,cursor,bytes,&done,&io))){
            error=GetLastError();
            if(error!=ERROR_IO_PENDING)return error;
            if(wait)error=wait(context,write);
            else {
                HANDLE waits[]={event,peer,stop};
                DWORD wake=WaitForMultipleObjects(stop ? 3 : 2,waits,FALSE,INFINITE);
                error=wake==WAIT_OBJECT_0 ? 0 : wake==WAIT_FAILED ? GetLastError() :
                      wake==WAIT_OBJECT_0+1 ? ERROR_BROKEN_PIPE : ERROR_OPERATION_ABORTED;
            }
            if(error || !GetOverlappedResult(pipe,&io,&done,FALSE)){
                if(!error && (error=GetLastError())!=ERROR_IO_INCOMPLETE)return error;
                CancelIoEx(pipe,&io);
                GetOverlappedResult(pipe,&io,&done,TRUE);
                return error;
            }
        }
        if(!done || done>bytes)return ERROR_BROKEN_PIPE;
        cursor+=done;
        bytes-=done;
    }
    return ERROR_SUCCESS;
}
