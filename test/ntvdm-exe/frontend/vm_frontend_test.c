/* Unit boundary: real NTVDM job frontends and frontend-base threads, deterministic
 * BaseSrv control provider. Actual RPC/chain acceptance is separate. */
#include "ntvdm-exe/frontend/vm_frontend.h"
#include "compat/vm/mvdm_vm_io_interface.h"
#include "common/base-srv/frontend_client_interface.h"
#include "common/base-srv/base_rpc_client_interface.h"
#include "common/protocol/frontend_lifecycle_interface.h"
#include <stdio.h>

typedef struct ntvdm_exe_test_slot {
    common_protocol_frontend_location location;
    common_frontend_key key;
    HANDLE notify,changed,peer,attached,close_seen,close_release;
    BOOL closed,used,pending,attach_failure;
    DWORD sequence;
} ntvdm_exe_test_slot;
static ntvdm_exe_test_slot ntvdm_exe_test_slots[4];
static HANDLE ntvdm_exe_test_broker;
static DWORD ntvdm_exe_test_serial;
static volatile LONG ntvdm_exe_test_checks;
static BOOL ntvdm_exe_test_fail_state,ntvdm_exe_test_fail_context;
static enum common_protocol_frontend_notice ntvdm_exe_test_lose_at;
static BOOL ntvdm_exe_test_broker_exits;
#define NTVDM_EXE_TEST_CHECK(x) do { InterlockedIncrement(&ntvdm_exe_test_checks); if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); ExitProcess(1); } } while(0)
static DWORD ntvdm_exe_test_copy(HANDLE source,HANDLE *out)
{return DuplicateHandle(GetCurrentProcess(),source,GetCurrentProcess(),out,SYNCHRONIZE,FALSE,0) ? 0 : GetLastError();}
static ntvdm_exe_test_slot *ntvdm_exe_test_lookup(const common_frontend_key *key)
{
    unsigned i;
    for(i=0;i<4;++i)if(ntvdm_exe_test_slots[i].used && ntvdm_exe_test_slots[i].key.instance==key->instance &&
        ntvdm_exe_test_slots[i].key.generation==key->generation)return &ntvdm_exe_test_slots[i];
    return NULL;
}
DWORD common_base_srv_client_broker_process(HANDLE *out){return ntvdm_exe_test_copy(ntvdm_exe_test_broker,out);}
DWORD common_base_srv_client_acquire_console_context(HANDLE frontend,HANDLE *out)
{
    DWORD flags;
    *out=NULL;NTVDM_EXE_TEST_CHECK(GetHandleInformation(frontend,&flags));
    if(ntvdm_exe_test_fail_context)return ERROR_ACCESS_DENIED;
    *out=CreateEventW(NULL,TRUE,FALSE,NULL);
    return *out ? ERROR_SUCCESS : GetLastError();
}
DWORD common_base_srv_client_register_embedded_frontend(const common_protocol_frontend_location *location,
    common_frontend_key *key,HANDLE *notification,HANDLE *changed)
{
    unsigned i;
    for(i=0;i<4;++i)if(ntvdm_exe_test_slots[i].used && ntvdm_exe_test_slots[i].location.vm==location->vm)return ERROR_ALREADY_EXISTS;
    for(i=0;i<4;++i)if(!ntvdm_exe_test_slots[i].used) {
        ntvdm_exe_test_slot *s=&ntvdm_exe_test_slots[i];ZeroMemory(s,sizeof(*s));s->used=TRUE;s->location=*location;
        s->key.instance=++ntvdm_exe_test_serial;s->key.generation=ntvdm_exe_test_serial;*key=s->key;
        s->notify=CreateEventW(NULL,TRUE,FALSE,NULL);
        s->changed=CreateEventW(NULL,FALSE,FALSE,NULL);
        s->attached=CreateEventW(NULL,TRUE,FALSE,NULL);
        s->close_seen=CreateEventW(NULL,TRUE,FALSE,NULL);
        NTVDM_EXE_TEST_CHECK(s->notify && s->changed && s->attached && s->close_seen);
        NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_copy(s->notify,notification));
        if(!ntvdm_exe_test_fail_state)NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_copy(s->changed,changed));
        return 0;
    }
    return ERROR_NOT_ENOUGH_MEMORY;
}
DWORD common_base_srv_client_retire_workerless_frontend(const common_frontend_key *key,DWORD *action)
{
    ntvdm_exe_test_slot *s=ntvdm_exe_test_lookup(key);if(!s)return ERROR_ACCESS_DENIED;
    if(ntvdm_exe_test_fail_state && ntvdm_exe_test_broker_exits){
        NTVDM_EXE_TEST_CHECK(SetEvent(ntvdm_exe_test_broker));
        return RPC_S_CALL_FAILED;
    }
    *action=s->closed ? COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE : COMMON_PROTOCOL_FRONTEND_RETIRE_NONE;
    return 0;
}
static void ntvdm_exe_test_clear_slot(ntvdm_exe_test_slot *s)
{
    CloseHandle(s->notify);CloseHandle(s->changed);
    CloseHandle(s->attached);CloseHandle(s->close_seen);
    if(s->peer)CloseHandle(s->peer);
    s->used=FALSE;
}
DWORD common_base_srv_client_frontend_notice(const common_frontend_key *key,enum common_protocol_frontend_notice action)
{
    ntvdm_exe_test_slot *s=ntvdm_exe_test_lookup(key);if(!s)return ERROR_ACCESS_DENIED;
    if(action==ntvdm_exe_test_lose_at){
        if(ntvdm_exe_test_broker_exits)NTVDM_EXE_TEST_CHECK(SetEvent(ntvdm_exe_test_broker));
        return RPC_S_CALL_FAILED;
    }
    if(action==COMMON_PROTOCOL_FE_NOTICE_DETACHED)return 0;
    if(action==COMMON_PROTOCOL_FE_NOTICE_UNREGISTER) {
        if(!s->closed)return ERROR_BUSY;
        ntvdm_exe_test_clear_slot(s);return 0;
    }
    NTVDM_EXE_TEST_CHECK(action==COMMON_PROTOCOL_FE_NOTICE_CLOSE);
    SetEvent(s->close_seen);
    if(s->close_release)NTVDM_EXE_TEST_CHECK(WaitForSingleObject(s->close_release,5000)==WAIT_OBJECT_0);
    s->closed=TRUE;SetEvent(s->changed);return 0;
}
DWORD common_base_srv_client_frontend_request(const common_frontend_key *key,DWORD *id,HANDLE *worker)
{
    ntvdm_exe_test_slot *s=ntvdm_exe_test_lookup(key);*id=0;*worker=NULL;
    if(!s)return ERROR_ACCESS_DENIED;
    ResetEvent(s->notify);
    if(!s->pending)return ERROR_NOT_FOUND;
    s->pending=FALSE;*id=17;return ntvdm_exe_test_copy(GetCurrentProcess(),worker);
}
DWORD common_base_srv_client_attach_frontend_request(const common_frontend_key *key,DWORD id,
    HANDLE pipe,HANDLE ready)
{
    ntvdm_exe_test_slot *s=ntvdm_exe_test_lookup(key);if(!s)return ERROR_ACCESS_DENIED;
    NTVDM_EXE_TEST_CHECK(id==17 && ready);
    if(s->attach_failure){SetEvent(s->attached);return ERROR_ACCESS_DENIED;}
    NTVDM_EXE_TEST_CHECK(DuplicateHandle(GetCurrentProcess(),pipe,GetCurrentProcess(),&s->peer,0,FALSE,DUPLICATE_SAME_ACCESS));
    SetEvent(s->attached);return 0;
}
/* Link at the provider boundary so dispatch and result handling run in the real channel. */
struct compat_vm_io { compat_vm_input input; LONG calls,finished; HANDLE entered,release; };
HANDLE compat_vm_io_ready(compat_vm_io *io){return io->input.ready;}
DWORD compat_vm_io_dispatch(compat_vm_io *state,const HANDLE cancel[4],
    const compat_console_io_request *req,compat_console_io_reply *reply)
{
    NTVDM_EXE_TEST_CHECK(state && req->operation==COMPAT_CONSOLE_IO_BARRIER);
    InterlockedIncrement(&state->calls);
    if(req->state.mode==1) {
        SetEvent(state->entered);
        HANDLE waits[]={cancel[0],cancel[1],cancel[2],cancel[3],state->release};
        DWORD wait=WaitForMultipleObjects(5,waits,FALSE,5000);
        NTVDM_EXE_TEST_CHECK(wait>=WAIT_OBJECT_0 && wait<WAIT_OBJECT_0+5);
        if(wait!=WAIT_OBJECT_0+4)return ERROR_OPERATION_ABORTED;
    }
    /* Like vm_io.c, replace the result before the channel stamps wire identity. */
    *reply=(compat_console_io_reply){.data=reply->data};
    reply->error=req->state.mode==2 ? ERROR_INVALID_DATA : ERROR_SUCCESS;
    reply->result=!reply->error;reply->state.count=req->state.count;return 0;
}
void compat_vm_io_finish(compat_vm_io *io){InterlockedIncrement(&io->finished);}

static void ntvdm_exe_test_transfer(HANDLE pipe,BOOL write,void *data,DWORD bytes)
{
    OVERLAPPED io={0};DWORD done=0;
    io.hEvent=CreateEventW(NULL,TRUE,FALSE,NULL);NTVDM_EXE_TEST_CHECK(io.hEvent);
    if(!(write ? WriteFile(pipe,data,bytes,&done,&io) : ReadFile(pipe,data,bytes,&done,&io))) {
        NTVDM_EXE_TEST_CHECK(GetLastError()==ERROR_IO_PENDING);
        NTVDM_EXE_TEST_CHECK(WaitForSingleObject(io.hEvent,5000)==WAIT_OBJECT_0);
        NTVDM_EXE_TEST_CHECK(GetOverlappedResult(pipe,&io,&done,FALSE));
    }
    NTVDM_EXE_TEST_CHECK(done==bytes);CloseHandle(io.hEvent);
}
static ntvdm_exe_test_slot *ntvdm_exe_test_connect_vm(const common_protocol_frontend_location *identity,BOOL fail)
{
    unsigned i;
    for(i=0;i<4;++i)if(ntvdm_exe_test_slots[i].used && ntvdm_exe_test_slots[i].location.incarnation==identity->incarnation) {
        ntvdm_exe_test_slot *s=&ntvdm_exe_test_slots[i];s->attach_failure=fail;s->pending=TRUE;SetEvent(s->notify);
        NTVDM_EXE_TEST_CHECK(WaitForSingleObject(s->attached,5000)==WAIT_OBJECT_0);return s;
    }
    NTVDM_EXE_TEST_CHECK(FALSE);return NULL;
}
static void ntvdm_exe_test_exchange(ntvdm_exe_test_slot *s,DWORD sequence,DWORD mode)
{
    compat_console_io_request q={0};compat_console_io_reply r={0};
    q.operation=COMPAT_CONSOLE_IO_BARRIER;q.sequence=++s->sequence;q.state.mode=mode;
    q.version=COMPAT_CONSOLE_IO_VERSION;q.generation=s->key.generation;q.state.count=sequence;
    ntvdm_exe_test_transfer(s->peer,TRUE,&q,COMPAT_CONSOLE_IO_REQUEST_HEADER_BYTES);
    if(mode!=1) {
        ntvdm_exe_test_transfer(s->peer,FALSE,&r,COMPAT_CONSOLE_IO_REPLY_HEADER_BYTES);
        NTVDM_EXE_TEST_CHECK(mode==2 ? (!r.result && r.error==ERROR_INVALID_DATA) : (r.result && !r.error));
        NTVDM_EXE_TEST_CHECK(r.sequence==q.sequence && r.state.count==sequence &&
            r.version==COMPAT_CONSOLE_IO_VERSION && r.generation==s->key.generation);
    }
}
static unsigned ntvdm_exe_test_token;
static DWORD ntvdm_exe_test_origin_only(ntvdm_exe_vm_host *h,const common_protocol_frontend_location *id,HANDLE *origin)
{
    HANDLE execution=NULL;
    DWORD rc=ntvdm_exe_vm_host_launch_context(h,id,origin,&execution);
    if(execution)CloseHandle(execution);
    return rc;
}
static DWORD WINAPI ntvdm_exe_test_close_host(void *arg)
{
    ntvdm_exe_vm_host *h=arg;
    return ntvdm_exe_vm_host_retire(h,&h->id);
}

static void ntvdm_exe_test_wire_rejections(HANDLE input)
{
    unsigned i;
    for(i=0;i<4;++i) {
        ntvdm_exe_vm_host registry[2]={0};
        common_protocol_frontend_location identity;
        compat_vm_io state={0};ntvdm_exe_test_slot *s;
        state.input.ready=input;
        compat_console_io_request request={0};
        NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_register(registry,0,++ntvdm_exe_test_token,&state,&identity));
        s=ntvdm_exe_test_connect_vm(&identity,FALSE);
        request.version=COMPAT_CONSOLE_IO_VERSION;request.generation=s->key.generation;request.sequence=1;
        request.operation=COMPAT_CONSOLE_IO_BARRIER;
        if(i==0)request.version++;
        if(i==1)request.generation++;
        if(i==2)request.sequence++;
        if(i==3)request.operation=38;
        ntvdm_exe_test_transfer(s->peer,TRUE,&request,COMPAT_CONSOLE_IO_REQUEST_HEADER_BYTES);
        NTVDM_EXE_TEST_CHECK(WaitForSingleObject(s->close_seen,5000)==WAIT_OBJECT_0);
        NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_close_host(registry));
        NTVDM_EXE_TEST_CHECK(!state.calls && state.finished==1);
    }
}

typedef struct ntvdm_exe_test_retire_call {
    ntvdm_exe_vm_host *host;
    common_protocol_frontend_location identity;
} ntvdm_exe_test_retire_call;
static DWORD WINAPI ntvdm_exe_test_retire_vm(void *context)
{
    ntvdm_exe_test_retire_call *call=context;
    return ntvdm_exe_vm_host_retire(call->host,&call->identity);
}
static void ntvdm_exe_test_independent_retirement(HANDLE input)
{
    ntvdm_exe_vm_host host[3]={0};
    common_protocol_frontend_location a,b,c;
    compat_vm_io one={0},two={0},idle={0};
    ntvdm_exe_test_slot *sa,*sb;
    ntvdm_exe_test_retire_call call;
    HANDLE release,seen,thread,closing,other_seen,origin=NULL,execution=NULL;
    DWORD result;
    one.input.ready=two.input.ready=idle.input.ready=input;
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_register(host,1,++ntvdm_exe_test_token,&one,&a));
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_register(host+1,2,++ntvdm_exe_test_token,&two,&b));
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_launch_context(host,&a,&origin,&execution));
    NTVDM_EXE_TEST_CHECK(origin && execution);CloseHandle(origin);CloseHandle(execution);
    origin=execution=NULL;ntvdm_exe_test_fail_context=TRUE;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_vm_host_launch_context(host,&a,&origin,&execution)==ERROR_ACCESS_DENIED);
    NTVDM_EXE_TEST_CHECK(!origin && !execution);ntvdm_exe_test_fail_context=FALSE;
    sa=ntvdm_exe_test_connect_vm(&a,FALSE);sb=ntvdm_exe_test_connect_vm(&b,FALSE);
    release=CreateEventW(NULL,TRUE,FALSE,NULL);NTVDM_EXE_TEST_CHECK(release);
    sa->close_release=release;NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_copy(sa->close_seen,&seen));
    call.host=host;call.identity=a;
    thread=CreateThread(NULL,0,ntvdm_exe_test_retire_vm,&call,0,NULL);NTVDM_EXE_TEST_CHECK(thread);
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(seen,5000)==WAIT_OBJECT_0);
    /* A is in a held RPC: B and a new VM must progress. */
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_origin_only(host+1,&b,&origin));CloseHandle(origin);origin=NULL;
    ntvdm_exe_test_exchange(sb,42,0);NTVDM_EXE_TEST_CHECK(two.calls==1);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_register(host+2,3,++ntvdm_exe_test_token,&idle,&c));
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_origin_only(host,&a,&origin)==ERROR_INVALID_STATE && !origin);
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(thread,0)==WAIT_TIMEOUT);
    /* B must drain independently while A remains blocked. Executor rundown joins both. */
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_copy(sb->close_seen,&other_seen));
    closing=CreateThread(NULL,0,ntvdm_exe_test_close_host,host+1,0,NULL);NTVDM_EXE_TEST_CHECK(closing);
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(other_seen,5000)==WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(closing,5000)==WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(thread,0)==WAIT_TIMEOUT);
    NTVDM_EXE_TEST_CHECK(SetEvent(release));
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(GetExitCodeThread(thread,&result) && result==ERROR_SUCCESS);
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(closing,5000)==WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(GetExitCodeThread(closing,&result) && !result && one.finished==1 && two.finished==1);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_origin_only(host,&a,&origin)==ERROR_NOT_FOUND && !origin);
    CloseHandle(closing);CloseHandle(other_seen);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_close_host(host+2));
    CloseHandle(thread);CloseHandle(seen);CloseHandle(release);
}

static void ntvdm_exe_test_active_host_tests(HANDLE input)
{
    ntvdm_exe_vm_host host[3]={0};
    common_protocol_frontend_location a,b,c;
    compat_vm_io one={0},two={0},idle={0};
    ntvdm_exe_test_slot *sa,*sb;
    HANDLE thread,close_seen,origin=NULL;
    DWORD result;
    one.input.ready=two.input.ready=idle.input.ready=input;
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_register(host,0,++ntvdm_exe_test_token,&one,&a));
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_register(host+1,1,++ntvdm_exe_test_token,&two,&b));
    sa=ntvdm_exe_test_connect_vm(&a,FALSE);sb=ntvdm_exe_test_connect_vm(&b,FALSE);
    /* An operation error must still reply, without closing the channel. */
    ntvdm_exe_test_exchange(sa,11,2);ntvdm_exe_test_exchange(sb,22,0);
    NTVDM_EXE_TEST_CHECK(one.calls==1 && two.calls==1);
    ntvdm_exe_test_exchange(sa,12,0);NTVDM_EXE_TEST_CHECK(one.calls==2);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_retire(host,&a));NTVDM_EXE_TEST_CHECK(one.finished==1 && !two.finished);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_origin_only(host,&a,&origin)==ERROR_NOT_FOUND && !origin);
    ntvdm_exe_test_exchange(sb,23,0);NTVDM_EXE_TEST_CHECK(two.calls==2);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_register(host,0,++ntvdm_exe_test_token,&idle,&c));
    NTVDM_EXE_TEST_CHECK(c.incarnation!=a.incarnation && ntvdm_exe_vm_host_retire(host,&a)==ERROR_NOT_FOUND);
    sa=ntvdm_exe_test_connect_vm(&c,TRUE);NTVDM_EXE_TEST_CHECK(WaitForSingleObject(sa->close_seen,5000)==WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_retire(host,&c));
    two.entered=CreateEventW(NULL,TRUE,FALSE,NULL);two.release=CreateEventW(NULL,TRUE,FALSE,NULL);
    NTVDM_EXE_TEST_CHECK(two.entered && two.release);
    ntvdm_exe_test_exchange(sb,24,1);NTVDM_EXE_TEST_CHECK(WaitForSingleObject(two.entered,5000)==WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_copy(sb->close_seen,&close_seen));
    thread=CreateThread(NULL,0,ntvdm_exe_test_close_host,host+1,0,NULL);NTVDM_EXE_TEST_CHECK(thread);
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(close_seen,5000)==WAIT_OBJECT_0);
    /* Retirement must cancel provider wait without any test-side release. */
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    NTVDM_EXE_TEST_CHECK(GetExitCodeThread(thread,&result) && result==0 && two.finished==1);
    NTVDM_EXE_TEST_CHECK(!host->cancel && !host[1].cancel); /* Admission after rundown is rejected in executor_tests. */
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_origin_only(host+1,&b,&origin)==ERROR_NOT_FOUND && !origin);
    NTVDM_EXE_TEST_CHECK(!host->pump.thread && !host[1].pump.thread);
    CloseHandle(thread);CloseHandle(close_seen);CloseHandle(two.entered);CloseHandle(two.release);
}

int main(void)
{
    ntvdm_exe_vm_host registry[2]={0};
    common_protocol_frontend_location a,b,reused,failed;
    compat_vm_io idle={0};
    HANDLE input=CreateEventW(NULL,TRUE,FALSE,NULL),origin=NULL;
    unsigned i;
    idle.input.ready=input;
    ntvdm_exe_test_broker=CreateEventW(NULL,TRUE,FALSE,NULL);NTVDM_EXE_TEST_CHECK(input && ntvdm_exe_test_broker);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_vm_host_register(NULL,0,++ntvdm_exe_test_token,&idle,&failed)==ERROR_INVALID_PARAMETER);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_register(registry,0,++ntvdm_exe_test_token,&idle,&a));
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_register(registry+1,1,++ntvdm_exe_test_token,&idle,&b));
    NTVDM_EXE_TEST_CHECK(a.incarnation!=b.incarnation);
    ntvdm_exe_vm_host duplicate={0};
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_vm_host_register(&duplicate,0,++ntvdm_exe_test_token,&idle,&failed)==ERROR_ALREADY_EXISTS && !duplicate.cancel);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_origin_only(registry,&a,&origin));CloseHandle(origin);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_retire(registry,&a));
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_origin_only(registry,&a,&origin)==ERROR_NOT_FOUND && !origin);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_origin_only(registry+1,&b,&origin));CloseHandle(origin);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_register(registry,0,++ntvdm_exe_test_token,&idle,&reused));
    NTVDM_EXE_TEST_CHECK(reused.incarnation!=a.incarnation);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_vm_host_retire(registry,&a)==ERROR_NOT_FOUND);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_close_host(registry) && !ntvdm_exe_test_close_host(registry+1));
    /* Simulate failure after registration by denying the pump its mandatory wakeup. */
    ntvdm_exe_test_fail_state=TRUE;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_vm_host_register(registry,0,++ntvdm_exe_test_token,&idle,&failed)==ERROR_INVALID_PARAMETER);
    NTVDM_EXE_TEST_CHECK(failed.incarnation && failed.incarnation!=reused.incarnation);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_origin_only(registry,&failed,&origin)==ERROR_INVALID_STATE);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_close_host(registry));
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_vm_host_register(registry,0,++ntvdm_exe_test_token,&idle,&failed)==ERROR_INVALID_PARAMETER);
    ntvdm_exe_test_broker_exits=TRUE;
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_close_host(registry) && !registry->cancel);
    NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_broker,0)==WAIT_OBJECT_0);
    ntvdm_exe_test_clear_slot(&ntvdm_exe_test_slots[0]);
    NTVDM_EXE_TEST_CHECK(ResetEvent(ntvdm_exe_test_broker));
    ntvdm_exe_test_fail_state=ntvdm_exe_test_broker_exits=FALSE;
    ntvdm_exe_test_independent_retirement(input);
    ntvdm_exe_test_active_host_tests(input);
    ntvdm_exe_test_wire_rejections(input);
    /* The broker exits inside the RPC, after the caller has observed it alive.
     * Even a partial wire read must be joined before releasing the host. */
    for(i=0;i<2;i++){
        compat_vm_io state={0};
        state.input.ready=input;
        NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_register(registry,0,++ntvdm_exe_test_token,&state,&a));
        ntvdm_exe_test_slot *s=ntvdm_exe_test_connect_vm(&a,FALSE);
        ntvdm_exe_test_transfer(s->peer,TRUE,"x",1);
        ntvdm_exe_test_lose_at=i ? COMMON_PROTOCOL_FE_NOTICE_UNREGISTER : COMMON_PROTOCOL_FE_NOTICE_CLOSE;
        if(!i){
            NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_close_host(registry)==RPC_S_CALL_FAILED && registry->cancel);
            NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_broker,0)==WAIT_TIMEOUT);
        }
        ntvdm_exe_test_broker_exits=TRUE;
        DWORD rc=ntvdm_exe_test_close_host(registry);
        if(rc)fprintf(stderr,"retire notice=%u status=%lu\n",(unsigned)ntvdm_exe_test_lose_at,rc);
        NTVDM_EXE_TEST_CHECK(!rc);
        NTVDM_EXE_TEST_CHECK(WaitForSingleObject(ntvdm_exe_test_broker,0)==WAIT_OBJECT_0);
        NTVDM_EXE_TEST_CHECK(!registry->cancel && !registry->pump.thread && state.finished==1 && !state.calls);
        ntvdm_exe_test_broker_exits=FALSE;ntvdm_exe_test_lose_at=0;
        ntvdm_exe_test_clear_slot(s);
        NTVDM_EXE_TEST_CHECK(ResetEvent(ntvdm_exe_test_broker));
    }
    {
        compat_vm_io state={0},waiting={0};ntvdm_exe_test_slot *s,*other;
        state.input.ready=waiting.input.ready=input;
        NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_register(registry,0,++ntvdm_exe_test_token,&state,&a));
        NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vm_host_register(registry+1,1,++ntvdm_exe_test_token,&waiting,&b));
        s=ntvdm_exe_test_connect_vm(&a,FALSE);other=ntvdm_exe_test_connect_vm(&b,FALSE);
        waiting.entered=CreateEventW(NULL,TRUE,FALSE,NULL);
        waiting.release=CreateEventW(NULL,TRUE,FALSE,NULL);
        NTVDM_EXE_TEST_CHECK(waiting.entered && waiting.release);
        ntvdm_exe_test_transfer(s->peer,TRUE,"x",1); /* A blocked partial-header read. */
        ntvdm_exe_test_exchange(other,1,1);NTVDM_EXE_TEST_CHECK(WaitForSingleObject(waiting.entered,5000)==WAIT_OBJECT_0);
        SetEvent(ntvdm_exe_test_broker);
        NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_close_host(registry) && !ntvdm_exe_test_close_host(registry+1));
        NTVDM_EXE_TEST_CHECK(state.finished==1 && !state.calls);
        NTVDM_EXE_TEST_CHECK(waiting.finished==1 && waiting.calls==1);
        CloseHandle(waiting.entered);CloseHandle(waiting.release);
    }
    for(i=0;i<4;++i)if(ntvdm_exe_test_slots[i].used)ntvdm_exe_test_clear_slot(&ntvdm_exe_test_slots[i]);
    CloseHandle(input);CloseHandle(ntvdm_exe_test_broker);
    printf("PASS %ld frontend/active-I/O assertions; actual RPC remains an integration gate\n",ntvdm_exe_test_checks);
    return 0;
}
