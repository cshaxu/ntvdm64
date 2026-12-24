#include "channel.h"
#include "lib-win32/pipe/pipe_pair.h"
#include "lib-win32/pipe/pipe_transfer.h"
#include <stdio.h>
#include <stdlib.h>

static DWORD wait_transfer(void *context,BOOL write) {
    frontend_base_service *s=context;
    HANDLE waits[]={s->cancel.stop,s->cancel.worker,s->event,s->input_ready};
    BOOL listen=!write && !s->pending && (!s->ops->active || s->ops->active(s->io));
    DWORD wake=WaitForMultipleObjects(listen ? 4 : 3,waits,FALSE,INFINITE);
    if(wake==WAIT_OBJECT_0+3){
        if(!SetEvent(s->ready))return GetLastError();
        s->pending=TRUE;
        wake=WaitForMultipleObjects(3,waits,FALSE,INFINITE);
    }
    return wake==WAIT_OBJECT_0+2 ? 0 : wake==WAIT_FAILED ? GetLastError() :
           wake==WAIT_OBJECT_0 ? ERROR_OPERATION_ABORTED : ERROR_PROCESS_ABORTED;
}
static DWORD transfer(frontend_base_service *s,BOOL write,void *data,DWORD size) {
    return common_pipe_transfer(s->pipe,s->cancel.worker,s->cancel.stop,s->event,write,data,size,wait_transfer,s);
}

static DWORD WINAPI read_loop(void *context) {
    frontend_base_service *s=context;
    console_io_request q={0};
    BYTE tile[CONSOLE_IO_TILE_BYTES];
    DWORD capacity=0,error;
    for(DWORD next=1;!(error=transfer(s,FALSE,&q,CONSOLE_IO_REQUEST_HEADER_BYTES));next++){
        frontend_base_result result={TRUE,0};
        console_io_reply r={.data=tile};
        if(q.version!=CONSOLE_IO_VERSION){error=ERROR_REVISION_MISMATCH;break;}
        if(!q.generation || q.generation!=s->key->generation){error=ERROR_ACCESS_DENIED;break;}
        if(q.reserved || q.bytes>CONSOLE_IO_MAX_DATA_BYTES || !q.sequence || q.sequence!=next ||
           q.operation<CONSOLE_IO_SCREEN_INFO || q.operation==38 || q.operation>CONSOLE_IO_WINDOW_MODAL){error=ERROR_INVALID_DATA;break;}
        if(q.bytes>capacity){
            free(q.data);
            capacity=q.bytes;
            if(!(q.data=malloc(capacity))){error=ERROR_NOT_ENOUGH_MEMORY;break;}
        }
        if((error=transfer(s,FALSE,q.data,q.bytes)))break;
        if((error=s->ops->dispatch(s->io,&s->cancel,&q,&r,&result)))break;
        if(q.operation==CONSOLE_IO_READ_INPUT || q.operation==CONSOLE_IO_PEEK_INPUT){
            if(!ResetEvent(s->ready)){error=GetLastError();break;}
            s->pending=(!s->ops->active || s->ops->active(s->io)) && WaitForSingleObject(s->input_ready,0)==WAIT_OBJECT_0;
            if(s->pending && !SetEvent(s->ready)){error=GetLastError();break;}
        }
        if(result.reply){
            if(r.bytes>sizeof(tile) || (r.bytes && !r.data)){error=ERROR_INVALID_DATA;break;}
            r.version=q.version;r.sequence=q.sequence;r.generation=q.generation;
            if((error=transfer(s,TRUE,&r,CONSOLE_IO_REPLY_HEADER_BYTES)))break;
            if((error=transfer(s,TRUE,r.data,r.bytes)))break;
        }
        if((error=result.terminal_error))break;
    }
    s->ops->finish(s->io);
    free(q.data);
    CloseHandle(s->pipe);
    SetEvent(s->ready);
    return error;
}

DWORD frontend_base_channel_stop(frontend_base_service *s) {
    if(!s->cancel.worker)return 0;
    if(s->reader){
        if(!SetEvent(s->cancel.stop))return GetLastError();
        CancelSynchronousIo(s->reader);
        if(WaitForSingleObject(s->reader,INFINITE)!=WAIT_OBJECT_0)return GetLastError();
    }else if(s->pipe && s->pipe!=INVALID_HANDLE_VALUE)CloseHandle(s->pipe);
    if(s->io && s->ops->dispose)s->ops->dispose(s->io);
    HANDLE owned[]={s->reader,s->event,s->ready,s->cancel.stop,s->cancel.worker};
    for(unsigned i=0;i<ARRAYSIZE(owned);i++)if(owned[i])CloseHandle(owned[i]);
    s->reader=s->pipe=s->ready=s->event=s->cancel.stop=s->cancel.worker=s->io=NULL;
    s->pending=FALSE;
    return 0;
}
DWORD frontend_base_channel_start(frontend_base_service *s,DWORD request,HANDLE worker) {
    static LONG serial;
    HANDLE server;
    WCHAR name[96];
    DWORD pid;
    if(s->reader){CloseHandle(worker);return ERROR_INVALID_STATE;}
    s->cancel.worker=worker;
    swprintf_s(name,96,L"\\\\.\\pipe\\ntvdm-console-%lu-%lu",GetCurrentProcessId(),(DWORD)InterlockedIncrement(&serial));
    DWORD error=win32_pipe_pair_create(name,&server,&s->pipe);
    if(!error){
        if(!GetNamedPipeClientProcessId(server,&pid) || pid!=GetCurrentProcessId())error=ERROR_ACCESS_DENIED;
        else if(!(s->cancel.stop=CreateEventW(NULL,TRUE,FALSE,NULL)) ||
                !(s->event=CreateEventW(NULL,TRUE,FALSE,NULL)) ||
                !(s->ready=CreateEventW(NULL,TRUE,FALSE,NULL)))error=GetLastError();
        else if(s->ops->open)error=s->ops->open(s->context,&s->io);
        else s->io=s->context;
        if(!error)error=OpenNtBaseClientAttachFrontendRequest(s->key,request,server,s->ready);
        CloseHandle(server);
    }
    if(!error && !(s->reader=CreateThread(NULL,0,read_loop,s,0,NULL)))error=GetLastError();
    if(error)frontend_base_channel_stop(s);
    return error;
}
