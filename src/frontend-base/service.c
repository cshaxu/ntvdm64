#include "channel_internal.h"
#include "common/protocol/frontend_lifecycle_interface.h"

static DWORD frontend_base_service_request(frontend_base_service *s) {
    HANDLE worker;
    DWORD id,error=s->ops->prepare_requests ? s->ops->prepare_requests(s->key) : 0;
    if(error || WaitForSingleObject(s->stop,0)==WAIT_OBJECT_0)return error;
    error=common_base_srv_client_frontend_request(s->key,&id,&worker);
    if(error==ERROR_NOT_FOUND)
        return s->reader && WaitForSingleObject(s->reader,0)==WAIT_OBJECT_0 ? ERROR_PIPE_NOT_CONNECTED : 0;
    if(error)return error;
    if(id)return frontend_base_channel_open(s,id,worker);
    error=frontend_base_channel_close(s);
    return error ? error : common_base_srv_client_frontend_notice(s->key,COMMON_PROTOCOL_FE_NOTICE_DETACHED);
}

static DWORD WINAPI frontend_base_service_pump(void *context) {
    frontend_base_service *s=context;
    DWORD fault=0,returned=0;
    for(;;){
        HANDLE waits[]={s->stop,s->broker,s->changed,s->notification,s->reader};
        DWORD count=fault || returned ? 3 : s->reader ? 5 : 4;
        DWORD action=0,error,wake=WaitForMultipleObjects(count,waits,FALSE,INFINITE);
        if(wake==WAIT_OBJECT_0)return fault;
        if(wake==WAIT_OBJECT_0+1)return ERROR_INVALID_HANDLE;
decide:
        error=wake==WAIT_FAILED ? GetLastError() : common_base_srv_client_retire_workerless_frontend(s->key,&action);
        if(!error && action==COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE)return fault;
        BOOL transition=action==COMMON_PROTOCOL_FRONTEND_RETIRE_PARK || action==COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE;
        if(!error && transition){
            if(!returned && s->ops->retirement)error=s->ops->retirement(s->context,s->key,action);
            returned=action==COMMON_PROTOCOL_FRONTEND_RETIRE_RETURN_CONSOLE;
        }else if(!error && action)error=ERROR_INVALID_DATA;
        else if(!error && wake>=WAIT_OBJECT_0+3)error=frontend_base_service_request(s);
        if(!error)continue;
        if(fault || common_base_srv_client_frontend_notice(s->key,COMMON_PROTOCOL_FE_NOTICE_CLOSE) || returned)break;
        fault=error;
        wake=WAIT_OBJECT_0;
        goto decide;
    }
    WaitForSingleObject(s->broker,INFINITE);
    return ERROR_INVALID_HANDLE;
}
DWORD frontend_base_service_start(frontend_base_service *s) {
    if(!s || !s->key || !s->ops || !s->notification || !s->broker || !s->changed || !s->input_ready)
        return ERROR_INVALID_PARAMETER;
    if(!(s->stop=CreateEventW(NULL,TRUE,FALSE,NULL)))return GetLastError();
    if((s->thread=CreateThread(NULL,0,frontend_base_service_pump,s,0,NULL)))return 0;
    DWORD error=GetLastError();
    CloseHandle(s->stop);
    return error;
}
DWORD frontend_base_service_stop(frontend_base_service *s) {
    if(!s || !s->thread)return 0;
    if(!SetEvent(s->stop) || WaitForSingleObject(s->thread,INFINITE)!=WAIT_OBJECT_0)return GetLastError();
    DWORD error=frontend_base_channel_close(s);
    if(!error){CloseHandle(s->thread);CloseHandle(s->stop);s->thread=NULL;}
    return error;
}
