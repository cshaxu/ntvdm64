/* Production archive, real pipes/events/threads; no Console or service.
 * The attachment client is a local fixture, not RPC acceptance. */
#include "frontend-base/channel_internal.h"
#include "common/base-srv/frontend_client_interface.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define FRONTEND_BASE_TEST_CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL %u: %s error=%lu\n",__LINE__,#x,GetLastError());ExitProcess(1);} } while(0)
typedef struct frontend_base_test_channel_fixture {
    common_frontend_key key;
    frontend_base_service channel;
    HANDLE peer,input,write_entered;
    DWORD bind_error,attach_error;
    volatile LONG finished,calls;
} frontend_base_test_channel_fixture;
static DWORD frontend_base_test_bind_host(void *context){return ((frontend_base_test_channel_fixture *)context)->bind_error;}
DWORD common_base_srv_client_attach_frontend_request(const common_frontend_key *key,DWORD request,HANDLE pipe,HANDLE ready)
{
    frontend_base_test_channel_fixture *f=CONTAINING_RECORD(key,frontend_base_test_channel_fixture,key);
    FRONTEND_BASE_TEST_CHECK(request==17 && ready);
    if(f->attach_error)return f->attach_error;
    FRONTEND_BASE_TEST_CHECK(DuplicateHandle(GetCurrentProcess(),pipe,GetCurrentProcess(),&f->peer,0,FALSE,DUPLICATE_SAME_ACCESS));
    return 0;
}
static DWORD frontend_base_test_dispatch_host(void *context,const frontend_base_cancel *cancel,const compat_console_io_request *request,compat_console_io_reply *reply,frontend_base_result *result)
{
    frontend_base_test_channel_fixture *f=context;
    FRONTEND_BASE_TEST_CHECK(f->peer!=NULL);
    InterlockedIncrement(&f->calls);
    if(request->operation==COMPAT_CONSOLE_IO_READ_INPUT)FRONTEND_BASE_TEST_CHECK(ResetEvent(f->input));
    reply->result=TRUE;
    if(request->state.mode==6)reply->bytes=COMPAT_CONSOLE_IO_TILE_BYTES+1;
    if(request->bytes){
        FRONTEND_BASE_TEST_CHECK(request->bytes==4 || request->bytes==8);
        FRONTEND_BASE_TEST_CHECK(!memcmp(request->data,"testmore",request->bytes));
    }
    if(request->state.mode==1)result->reply=FALSE;
    if(request->state.mode==2)result->terminal_error=ERROR_WRITE_FAULT;
    if(request->state.mode==3)return ERROR_INVALID_DATA;
    if(request->state.mode==4) {
        reply->bytes=COMPAT_CONSOLE_IO_TILE_BYTES;
        memset(reply->data,0x5a,reply->bytes);
        if(f->calls==2)FRONTEND_BASE_TEST_CHECK(SetEvent(f->write_entered));
    }
    if(request->state.mode==5) {
        HANDLE waits[]={cancel->stop,cancel->worker};
        DWORD wait;
        FRONTEND_BASE_TEST_CHECK(SetEvent(f->write_entered));
        wait=WaitForMultipleObjects(2,waits,FALSE,5000);
        FRONTEND_BASE_TEST_CHECK(wait==WAIT_OBJECT_0 || wait==WAIT_OBJECT_0+1);
        return wait==WAIT_OBJECT_0 ? ERROR_OPERATION_ABORTED : ERROR_PROCESS_ABORTED;
    }
    return 0;
}
static void frontend_base_test_finish_host(void *context){InterlockedIncrement(&((frontend_base_test_channel_fixture *)context)->finished);}
static const frontend_base_ops frontend_base_test_channel_ops={NULL,NULL,frontend_base_test_bind_host,frontend_base_test_dispatch_host,frontend_base_test_finish_host};
static DWORD frontend_base_test_connect_peer(frontend_base_test_channel_fixture *f,HANDLE worker)
{
    f->key.generation=7;
    f->channel=(frontend_base_service){.key=&f->key,.ops=&frontend_base_test_channel_ops,.context=f,.input_ready=f->input};
    return frontend_base_channel_open(&f->channel,17,worker);
}
static DWORD frontend_base_test_start(frontend_base_test_channel_fixture *f,HANDLE *consumed)
{
    f->input=CreateEventW(NULL,TRUE,FALSE,NULL);FRONTEND_BASE_TEST_CHECK(f->input);
    FRONTEND_BASE_TEST_CHECK(DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),consumed,SYNCHRONIZE,FALSE,0));
    return frontend_base_test_connect_peer(f,*consumed);
}
static void frontend_base_test_stop(frontend_base_test_channel_fixture *f)
{
    FRONTEND_BASE_TEST_CHECK(!frontend_base_channel_close(&f->channel));
    if(f->peer)CloseHandle(f->peer);
    if(f->write_entered)CloseHandle(f->write_entered);
    CloseHandle(f->input);
}
static void frontend_base_test_transfer(HANDLE pipe,BOOL write,void *data,DWORD size)
{
    OVERLAPPED ov={0};DWORD done=0,error;
    ov.hEvent=CreateEventW(NULL,TRUE,FALSE,NULL);FRONTEND_BASE_TEST_CHECK(ov.hEvent);
    if(!(write ? WriteFile(pipe,data,size,&done,&ov) : ReadFile(pipe,data,size,&done,&ov))){
        error=GetLastError();FRONTEND_BASE_TEST_CHECK(error==ERROR_IO_PENDING);
        FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(ov.hEvent,5000)==WAIT_OBJECT_0);
        FRONTEND_BASE_TEST_CHECK(GetOverlappedResult(pipe,&ov,&done,FALSE));
    }
    FRONTEND_BASE_TEST_CHECK(done==size);CloseHandle(ov.hEvent);
}
static void frontend_base_test_request(frontend_base_test_channel_fixture *f,DWORD mode,DWORD sequence,BOOL fragmented)
{
    compat_console_io_request q={COMPAT_CONSOLE_IO_VERSION,7,1,COMPAT_CONSOLE_IO_BARRIER};compat_console_io_reply r={0};
    q.operation=mode==8 ? COMPAT_CONSOLE_IO_READ_INPUT : COMPAT_CONSOLE_IO_BARRIER;
    q.state.mode=mode;q.sequence=sequence;
    q.bytes=fragmented ? 4 : 0;
    if(fragmented){
        frontend_base_test_transfer(f->peer,TRUE,&q,3);
        frontend_base_test_transfer(f->peer,TRUE,(BYTE *)&q+3,COMPAT_CONSOLE_IO_REQUEST_HEADER_BYTES-3);
        frontend_base_test_transfer(f->peer,TRUE,"te",2);frontend_base_test_transfer(f->peer,TRUE,"st",2);
    }else frontend_base_test_transfer(f->peer,TRUE,&q,COMPAT_CONSOLE_IO_REQUEST_HEADER_BYTES);
    if(mode!=1 && mode!=3 && mode!=4 && mode!=5 && mode!=6){
        frontend_base_test_transfer(f->peer,FALSE,&r,COMPAT_CONSOLE_IO_REPLY_HEADER_BYTES);
        FRONTEND_BASE_TEST_CHECK(r.result && r.version==COMPAT_CONSOLE_IO_VERSION && r.generation==7 && r.sequence==sequence);
    }
}
static void frontend_base_test_check_exit(frontend_base_test_channel_fixture *f,DWORD expected)
{
    HANDLE thread=f->channel.reader;
    DWORD code;
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    FRONTEND_BASE_TEST_CHECK(GetExitCodeThread(thread,&code) && code==expected);
}
int main(int argc,char **argv)
{
    frontend_base_test_channel_fixture a={0},b={0},failed={0};HANDLE wa,wb,wf;DWORD before,after;
    if(argc==3 && !strcmp(argv[1],"--peer")) {
        HANDLE parent=OpenProcess(SYNCHRONIZE,FALSE,(DWORD)strtoul(argv[2],NULL,10));
        if(parent){WaitForSingleObject(parent,15000);CloseHandle(parent);}
        return 1;
    }
    FRONTEND_BASE_TEST_CHECK(!frontend_base_test_start(&a,&wa));FRONTEND_BASE_TEST_CHECK(!frontend_base_test_start(&b,&wb));
    frontend_base_test_request(&a,0,1,TRUE);frontend_base_test_request(&b,0,1,FALSE);
    frontend_base_test_request(&a,1,2,FALSE);frontend_base_test_request(&a,0,3,FALSE); /* No stray intermediate reply. */
    {
        compat_console_io_request q={COMPAT_CONSOLE_IO_VERSION,7,1,COMPAT_CONSOLE_IO_BARRIER};compat_console_io_reply r;
        q.operation=COMPAT_CONSOLE_IO_BARRIER;q.sequence=4;q.bytes=8;
        frontend_base_test_transfer(a.peer,TRUE,&q,COMPAT_CONSOLE_IO_REQUEST_HEADER_BYTES);
        frontend_base_test_transfer(a.peer,TRUE,"testmore",8);
        frontend_base_test_transfer(a.peer,FALSE,&r,COMPAT_CONSOLE_IO_REPLY_HEADER_BYTES);
        FRONTEND_BASE_TEST_CHECK(r.result && r.sequence==4);
        frontend_base_test_request(&a,0,5,TRUE);
        FRONTEND_BASE_TEST_CHECK(a.calls==5);
        FRONTEND_BASE_TEST_CHECK(SetEvent(a.input) && WaitForSingleObject(a.channel.ready,5000)==WAIT_OBJECT_0);
        frontend_base_test_request(&a,7,6,FALSE);
        FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.channel.ready,0)==WAIT_OBJECT_0);
        frontend_base_test_request(&a,8,7,FALSE);
        FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.channel.ready,0)==WAIT_TIMEOUT);
    }
    frontend_base_test_stop(&a);FRONTEND_BASE_TEST_CHECK(a.finished==1);
    ZeroMemory(&a,sizeof(a));FRONTEND_BASE_TEST_CHECK(!frontend_base_test_start(&a,&wa));
    {
        compat_console_io_request q={COMPAT_CONSOLE_IO_VERSION,7,1,COMPAT_CONSOLE_IO_BARRIER};q.reserved=1;
        frontend_base_test_transfer(a.peer,TRUE,&q,COMPAT_CONSOLE_IO_REQUEST_HEADER_BYTES);
        frontend_base_test_check_exit(&a,ERROR_INVALID_DATA);
        FRONTEND_BASE_TEST_CHECK(!a.calls);frontend_base_test_stop(&a);FRONTEND_BASE_TEST_CHECK(a.finished==1);
    }
    {
        WCHAR image[MAX_PATH],command[MAX_PATH+32];
        STARTUPINFOW startup={sizeof(startup)};PROCESS_INFORMATION process={0};
        ZeroMemory(&a,sizeof(a));
        FRONTEND_BASE_TEST_CHECK(GetModuleFileNameW(NULL,image,MAX_PATH));
        swprintf_s(command,MAX_PATH+32,L"\"%s\" --peer %lu",image,GetCurrentProcessId());
        FRONTEND_BASE_TEST_CHECK(CreateProcessW(image,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&startup,&process));
        CloseHandle(process.hThread);
        a.input=CreateEventW(NULL,TRUE,FALSE,NULL);FRONTEND_BASE_TEST_CHECK(a.input);
        FRONTEND_BASE_TEST_CHECK(DuplicateHandle(GetCurrentProcess(),process.hProcess,GetCurrentProcess(),&wa,SYNCHRONIZE,FALSE,0));
        FRONTEND_BASE_TEST_CHECK(!frontend_base_test_connect_peer(&a,wa));
        a.write_entered=CreateEventW(NULL,TRUE,FALSE,NULL);FRONTEND_BASE_TEST_CHECK(a.write_entered);
        frontend_base_test_request(&a,5,1,FALSE);
        FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.write_entered,5000)==WAIT_OBJECT_0);
        FRONTEND_BASE_TEST_CHECK(TerminateProcess(process.hProcess,19));
        FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(process.hProcess,5000)==WAIT_OBJECT_0);
        CloseHandle(process.hProcess);
        frontend_base_test_check_exit(&a,ERROR_PROCESS_ABORTED);
        frontend_base_test_stop(&a);FRONTEND_BASE_TEST_CHECK(a.finished==1);
    }
    frontend_base_test_request(&b,0,2,FALSE); /* A's stop cannot cancel B. */
    frontend_base_test_request(&b,2,3,FALSE);
    frontend_base_test_check_exit(&b,ERROR_WRITE_FAULT);
    frontend_base_test_stop(&b);FRONTEND_BASE_TEST_CHECK(b.finished==1);
    /* Check resource accounting rather than querying a consumed handle:
     * strict-handle hosts may raise on that deliberately invalid API call. */
    FRONTEND_BASE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    failed.bind_error=ERROR_ACCESS_DENIED;FRONTEND_BASE_TEST_CHECK(frontend_base_test_start(&failed,&wf)==ERROR_ACCESS_DENIED);
    FRONTEND_BASE_TEST_CHECK(!failed.channel.reader);frontend_base_test_stop(&failed);FRONTEND_BASE_TEST_CHECK(!failed.finished);
    FRONTEND_BASE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && after==before);
    ZeroMemory(&failed,sizeof(failed));failed.attach_error=ERROR_INVALID_DATA;
    FRONTEND_BASE_TEST_CHECK(frontend_base_test_start(&failed,&wf)==ERROR_INVALID_DATA);
    FRONTEND_BASE_TEST_CHECK(!failed.channel.reader);frontend_base_test_stop(&failed);FRONTEND_BASE_TEST_CHECK(failed.finished==1);
    FRONTEND_BASE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && after==before);
    ZeroMemory(&a,sizeof(a));FRONTEND_BASE_TEST_CHECK(!frontend_base_test_start(&a,&wa));
    /* Stop while a partial header leaves the production read pending. */
    frontend_base_test_transfer(a.peer,TRUE,"x",1);frontend_base_test_stop(&a);FRONTEND_BASE_TEST_CHECK(a.finished==1);
    ZeroMemory(&a,sizeof(a));FRONTEND_BASE_TEST_CHECK(!frontend_base_test_start(&a,&wa));
    a.write_entered=CreateEventW(NULL,TRUE,FALSE,NULL);FRONTEND_BASE_TEST_CHECK(a.write_entered);
    frontend_base_test_request(&a,4,1,FALSE);frontend_base_test_request(&a,4,2,FALSE);frontend_base_test_request(&a,4,3,FALSE);
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.write_entered,5000)==WAIT_OBJECT_0);
    /* The peer never consumes the replies: cancellation must also drain writes. */
    frontend_base_test_stop(&a);FRONTEND_BASE_TEST_CHECK(a.finished==1);
    ZeroMemory(&a,sizeof(a));FRONTEND_BASE_TEST_CHECK(!frontend_base_test_start(&a,&wa));
    frontend_base_test_request(&a,3,1,FALSE);
    frontend_base_test_check_exit(&a,ERROR_INVALID_DATA);
    frontend_base_test_stop(&a);FRONTEND_BASE_TEST_CHECK(a.finished==1);
    ZeroMemory(&a,sizeof(a));FRONTEND_BASE_TEST_CHECK(!frontend_base_test_start(&a,&wa));
    a.write_entered=CreateEventW(NULL,TRUE,FALSE,NULL);FRONTEND_BASE_TEST_CHECK(a.write_entered);
    frontend_base_test_request(&a,5,1,FALSE);
    FRONTEND_BASE_TEST_CHECK(WaitForSingleObject(a.write_entered,5000)==WAIT_OBJECT_0);
    /* No read/write is pending: stop must interrupt provider-owned waiting. */
    frontend_base_test_stop(&a);FRONTEND_BASE_TEST_CHECK(a.finished==1);
    const compat_console_io_request bad[]={
        {COMPAT_CONSOLE_IO_VERSION+1,7,1,COMPAT_CONSOLE_IO_BARRIER},{COMPAT_CONSOLE_IO_VERSION-1,7,1,COMPAT_CONSOLE_IO_BARRIER},
        {COMPAT_CONSOLE_IO_VERSION,6,1,COMPAT_CONSOLE_IO_VIDEO_BEGIN},{COMPAT_CONSOLE_IO_VERSION,7,2,COMPAT_CONSOLE_IO_BARRIER},
        {COMPAT_CONSOLE_IO_VERSION,7,0,COMPAT_CONSOLE_IO_BARRIER},{COMPAT_CONSOLE_IO_VERSION,7,1,38},
        {.version=COMPAT_CONSOLE_IO_VERSION,.generation=7,.sequence=1,.operation=38,.state.input=1},
        {COMPAT_CONSOLE_IO_VERSION,7,1,COMPAT_CONSOLE_IO_DOS_SNAPSHOT+1},
        {COMPAT_CONSOLE_IO_VERSION,7,1,COMPAT_CONSOLE_IO_BARRIER,COMPAT_CONSOLE_IO_MAX_DATA_BYTES+1}
    };
    for(unsigned i=0;i<ARRAYSIZE(bad);i++){
        a=(frontend_base_test_channel_fixture){0};FRONTEND_BASE_TEST_CHECK(!frontend_base_test_start(&a,&wa));
        frontend_base_test_transfer(a.peer,TRUE,(void *)&bad[i],COMPAT_CONSOLE_IO_REQUEST_HEADER_BYTES);
        frontend_base_test_check_exit(&a,i<2 ? ERROR_REVISION_MISMATCH : i==2 ? ERROR_ACCESS_DENIED : ERROR_INVALID_DATA);
        FRONTEND_BASE_TEST_CHECK(!a.calls);frontend_base_test_stop(&a);
    }
    a=(frontend_base_test_channel_fixture){0};FRONTEND_BASE_TEST_CHECK(!frontend_base_test_start(&a,&wa));frontend_base_test_request(&a,0,1,FALSE);
    frontend_base_test_request(&a,3,1,FALSE);frontend_base_test_check_exit(&a,ERROR_INVALID_DATA);FRONTEND_BASE_TEST_CHECK(a.calls==1);frontend_base_test_stop(&a);
    a=(frontend_base_test_channel_fixture){0};FRONTEND_BASE_TEST_CHECK(!frontend_base_test_start(&a,&wa));frontend_base_test_request(&a,6,1,FALSE);
    frontend_base_test_check_exit(&a,ERROR_INVALID_DATA);frontend_base_test_stop(&a);
    puts("PASS frontend-base channel isolation framing cancellation rollback and reply ordering");
    return 0;
}
