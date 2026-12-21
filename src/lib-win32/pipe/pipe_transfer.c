#include "pipe_transfer.h"

static DWORD progress(DWORD done,DWORD limit)
{
    return done && done<=limit ? ERROR_SUCCESS : ERROR_BROKEN_PIPE;
}

DWORD common_pipe_begin(common_pipe_operation *op,HANDLE pipe,HANDLE event,
    BOOL write,void *buffer,DWORD bytes,DWORD *done)
{
    if(!buffer || !bytes)return ERROR_INVALID_PARAMETER;
    ZeroMemory(&op->io,sizeof(op->io));
    op->io.hEvent=event;
    op->pipe=pipe;
    op->requested=bytes;
    if(!ResetEvent(event))return GetLastError();
    BOOL complete=write ? WriteFile(pipe,buffer,bytes,done,&op->io)
                        : ReadFile(pipe,buffer,bytes,done,&op->io);
    return complete ? progress(*done,bytes) : GetLastError();
}

void common_pipe_cancel_drain(common_pipe_operation *op)
{
    DWORD ignored;
    CancelIoEx(op->pipe,&op->io);
    GetOverlappedResult(op->pipe,&op->io,&ignored,TRUE);
}

DWORD common_pipe_finish(common_pipe_operation *op,DWORD *done)
{
    if(GetOverlappedResult(op->pipe,&op->io,done,FALSE))return progress(*done,op->requested);
    DWORD error=GetLastError();
    if(error==ERROR_IO_INCOMPLETE)common_pipe_cancel_drain(op);
    return error;
}

DWORD common_pipe_transfer(HANDLE pipe,HANDLE peer,HANDLE stop,HANDLE event,
    BOOL write,void *buffer,DWORD bytes)
{
    HANDLE waits[]={event,peer,stop};
    BYTE *cursor=buffer;
    if(!peer || peer==INVALID_HANDLE_VALUE)return ERROR_INVALID_PARAMETER;
    while(bytes){
        common_pipe_operation op;
        DWORD done;
        if(stop && WaitForSingleObject(stop,0)==WAIT_OBJECT_0)return ERROR_OPERATION_ABORTED;
        DWORD error=common_pipe_begin(&op,pipe,event,write,cursor,bytes,&done);
        if(error==ERROR_IO_PENDING){
            DWORD wait=WaitForMultipleObjects(stop ? 3 : 2,waits,FALSE,INFINITE);
            if(wait!=WAIT_OBJECT_0){
                error=wait==WAIT_FAILED ? GetLastError() :
                    wait==WAIT_OBJECT_0+1 ? ERROR_BROKEN_PIPE : ERROR_OPERATION_ABORTED;
                common_pipe_cancel_drain(&op);
                return error;
            }
            error=common_pipe_finish(&op,&done);
        }
        if(error)return error;
        cursor+=done;
        bytes-=done;
    }
    return ERROR_SUCCESS;
}
