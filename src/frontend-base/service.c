#include "channel.h"
#include "common/protocol/frontend_lifecycle.h"

static DWORD requests(frontend_base_service *s) {
    DWORD id,error=s->ops->prepare_requests ? s->ops->prepare_requests(s->context) : 0;
    while(!error && WaitForSingleObject(s->stop,0)==WAIT_TIMEOUT){
        HANDLE worker;
        error=OpenNtBaseClientFrontendRequest(s->key,&id,&worker);
        if(error==ERROR_NOT_FOUND)
            return s->reader && WaitForSingleObject(s->reader,0)==WAIT_OBJECT_0 ? ERROR_PIPE_NOT_CONNECTED : 0;
        if(error)return error;
        if(id)error=frontend_base_channel_start(s,id,worker);
        else if(!(error=frontend_base_channel_stop(s)))error=OpenNtBaseClientFrontendNotice(s->key,FE_NOTICE_DETACHED);
    }
    return error;
}

static DWORD WINAPI pump(void *context) {
    frontend_base_service *s=context;
    DWORD fault=0,retiring=0,returned=0;
    for(;;){
        HANDLE waits[]={s->stop,s->broker,s->notification,s->retire,s->changed,s->reader};
        DWORD count=fault || returned ? 2 : retiring ? 3 : 4;
        waits[count++]=s->changed;
        if(count>3 && s->reader)waits[count++]=s->reader;
        DWORD action=0,error,wake=WaitForMultipleObjects(count,waits,FALSE,INFINITE);
        if(wake==WAIT_OBJECT_0)return fault;
        if(wake==WAIT_OBJECT_0+1)return ERROR_INVALID_HANDLE;
        if(wake==WAIT_OBJECT_0+3)retiring=TRUE;
decide:
        error=wake==WAIT_FAILED ? GetLastError() : OpenNtBaseClientRetireWorkerlessFrontend(s->key,&action);
        if(!error && action==OPENNT_FRONTEND_RETIRE_FINAL_CLOSE)return fault;
        BOOL transition=action==OPENNT_FRONTEND_RETIRE_PARK || action==OPENNT_FRONTEND_RETIRE_RETURN_CONSOLE;
        if(!error && transition){
            if(!returned && s->ops->retirement)error=s->ops->retirement(s->context,action);
            returned=action==OPENNT_FRONTEND_RETIRE_RETURN_CONSOLE;
            retiring=FALSE;
        }else if(!error && action)error=ERROR_INVALID_DATA;
        else if(!error && !returned && !fault)error=requests(s);
        if(!error)continue;
        if(fault || OpenNtBaseClientFrontendNotice(s->key,FE_NOTICE_CLOSE) || returned)break;
        fault=error;
        wake=WAIT_OBJECT_0;
        goto decide;
    }
    WaitForSingleObject(s->broker,INFINITE);
    return ERROR_INVALID_HANDLE;
}
DWORD frontend_base_service_start(frontend_base_service *s) {
    if(!s || !s->key || !s->ops || !s->notification || !s->broker || !s->changed || !s->retire || !s->input_ready)
        return ERROR_INVALID_PARAMETER;
    if(!(s->stop=CreateEventW(NULL,TRUE,FALSE,NULL)))return GetLastError();
    if((s->thread=CreateThread(NULL,0,pump,s,0,NULL)))return 0;
    DWORD error=GetLastError();
    CloseHandle(s->stop);
    return error;
}
DWORD frontend_base_service_stop(frontend_base_service *s) {
    if(!s || !s->thread)return 0;
    if(!SetEvent(s->stop) || WaitForSingleObject(s->thread,INFINITE)!=WAIT_OBJECT_0)return GetLastError();
    DWORD error=frontend_base_channel_stop(s);
    if(!error){CloseHandle(s->thread);CloseHandle(s->stop);s->thread=NULL;}
    return error;
}
