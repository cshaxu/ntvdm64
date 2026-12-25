#include "channel_internal.h"
#include "lib-win32/pipe/pipe_pair_interface.h"
#include "lib-win32/pipe/pipe_transfer_interface.h"
#include <stdio.h>
#include <stdlib.h>

static DWORD frontend_base_channel_wait_transfer(void *context,BOOL write) {
    frontend_base_service *s=context;
    HANDLE waits[]={s->cancel.stop,s->cancel.worker,s->event,s->input_ready};
    BOOL listen=!write && !s->pending;
    DWORD wake=WaitForMultipleObjects(listen ? 4 : 3,waits,FALSE,INFINITE);
    if(wake==WAIT_OBJECT_0+3){
        if(!SetEvent(s->ready))return GetLastError();
        s->pending=TRUE;
        wake=WaitForMultipleObjects(3,waits,FALSE,INFINITE);
    }
    return wake==WAIT_OBJECT_0+2 ? 0 : wake==WAIT_FAILED ? GetLastError() :
           wake==WAIT_OBJECT_0 ? ERROR_OPERATION_ABORTED : ERROR_PROCESS_ABORTED;
}
static DWORD frontend_base_channel_transfer(frontend_base_service *s,BOOL write,void *data,DWORD size) {
    return lib_win32_pipe_transfer(s->pipe,s->cancel.worker,s->cancel.stop,s->event,write,data,size,frontend_base_channel_wait_transfer,s);
}

static DWORD WINAPI frontend_base_channel_read_loop(void *context) {
    frontend_base_service *s=context;
    compat_console_io_request q={0};
    BYTE tile[COMPAT_CONSOLE_IO_TILE_BYTES];
    DWORD capacity=0,error;
    for(DWORD next=1;!(error=frontend_base_channel_transfer(s,FALSE,&q,COMPAT_CONSOLE_IO_REQUEST_HEADER_BYTES));next++){
        frontend_base_result result={TRUE,0};
        compat_console_io_reply r={.data=tile};
        if(q.version!=COMPAT_CONSOLE_IO_VERSION){error=ERROR_REVISION_MISMATCH;break;}
        if(!q.generation || q.generation!=s->key->generation){error=ERROR_ACCESS_DENIED;break;}
        if(q.reserved || q.bytes>COMPAT_CONSOLE_IO_MAX_DATA_BYTES || !q.sequence || q.sequence!=next ||
           q.operation<COMPAT_CONSOLE_IO_SCREEN_INFO || q.operation==38 || q.operation>COMPAT_CONSOLE_IO_DOS_SNAPSHOT){error=ERROR_INVALID_DATA;break;}
        if(q.bytes>capacity){
            free(q.data);
            capacity=q.bytes;
            if(!(q.data=malloc(capacity))){error=ERROR_NOT_ENOUGH_MEMORY;break;}
        }
        if((error=frontend_base_channel_transfer(s,FALSE,q.data,q.bytes)))break;
        if((error=s->ops->dispatch(s->context,&s->cancel,&q,&r,&result)))break;
        if(q.operation==COMPAT_CONSOLE_IO_READ_INPUT){
            if(!ResetEvent(s->ready)){error=GetLastError();break;}
            s->pending=WaitForSingleObject(s->input_ready,0)==WAIT_OBJECT_0;
            if(s->pending && !SetEvent(s->ready)){error=GetLastError();break;}
        }
        if(result.reply){
            if(r.bytes>sizeof(tile) || (r.bytes && !r.data)){error=ERROR_INVALID_DATA;break;}
            r.version=q.version;r.sequence=q.sequence;r.generation=q.generation;
            if((error=frontend_base_channel_transfer(s,TRUE,&r,COMPAT_CONSOLE_IO_REPLY_HEADER_BYTES)))break;
            if((error=frontend_base_channel_transfer(s,TRUE,r.data,r.bytes)))break;
        }
        if((error=result.terminal_error))break;
    }
    s->ops->finish(s->context);
    free(q.data);
    CloseHandle(s->pipe);
    SetEvent(s->ready);
    return error;
}

DWORD frontend_base_channel_close(frontend_base_service *s) {
    if(!s->cancel.worker)return 0;
    if(s->reader){
        if(!SetEvent(s->cancel.stop))return GetLastError();
        CancelSynchronousIo(s->reader);
        if(WaitForSingleObject(s->reader,INFINITE)!=WAIT_OBJECT_0)return GetLastError();
    }else if(s->pipe && s->pipe!=INVALID_HANDLE_VALUE)CloseHandle(s->pipe);
    HANDLE owned[]={s->reader,s->event,s->ready,s->cancel.stop,s->cancel.worker};
    for(unsigned i=0;i<ARRAYSIZE(owned);i++)if(owned[i])CloseHandle(owned[i]);
    s->reader=s->pipe=s->ready=s->event=s->cancel.stop=s->cancel.worker=NULL;
    s->pending=FALSE;
    return 0;
}
DWORD frontend_base_channel_open(frontend_base_service *s,DWORD request,HANDLE worker) {
    static LONG serial;
    HANDLE server;
    WCHAR name[96];
    DWORD pid;
    BOOL opened=FALSE;
    if(s->reader){CloseHandle(worker);return ERROR_INVALID_STATE;}
    s->cancel.worker=worker;
    swprintf_s(name,96,L"\\\\.\\pipe\\ntvdm-console-%lu-%lu",GetCurrentProcessId(),(DWORD)InterlockedIncrement(&serial));
    DWORD error=lib_win32_pipe_pair_create(name,&server,&s->pipe);
    if(!error){
        if(!GetNamedPipeClientProcessId(server,&pid) || pid!=GetCurrentProcessId())error=ERROR_ACCESS_DENIED;
        else if(!(s->cancel.stop=CreateEventW(NULL,TRUE,FALSE,NULL)) ||
                !(s->event=CreateEventW(NULL,TRUE,FALSE,NULL)) ||
                !(s->ready=CreateEventW(NULL,TRUE,FALSE,NULL)))error=GetLastError();
        else if(s->ops->open){
            error=s->ops->open(s->context);
            opened=!error;
        }
        if(!error)error=common_base_srv_client_attach_frontend_request(s->key,request,server,s->ready);
        CloseHandle(server);
    }
    if(!error && !(s->reader=CreateThread(NULL,0,frontend_base_channel_read_loop,s,0,NULL)))error=GetLastError();
    if(error){
        if(opened)s->ops->finish(s->context);
        frontend_base_channel_close(s);
    }
    return error;
}
