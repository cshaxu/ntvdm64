#include "compat/include/console_endpoint.h"
#include "compat/include/host_context.h"
#include "compat/include/mvdm_softpc_mouse_bridge.h"
#include "compat/include/mvdm_keyboard_history.h"

static compat_console_endpoint *input_endpoint(HANDLE h)
{
    compat_host_context *host=compat_host_context_current();
    compat_console_endpoint *e=host?host->console_endpoint:NULL;
    if(e && ntvdm_console_handle_kind(h)==1)return e;
    SetLastError(ERROR_INVALID_HANDLE);
    return NULL;
}
BOOL ntvdm_console_read_input_tagged(HANDLE h,PINPUT_RECORD out,uint64_t *tags,DWORD n,
    LPDWORD got,BOOL peek,const uint64_t *live,DWORD count)
{
    compat_console_endpoint *e=input_endpoint(h);
    console_io_request q={0};
    console_io_input wire[5];
    console_io_state s;
    if(!e)return FALSE;
    if(n>5 || count>CONSOLE_IO_INPUT_LIVE_CAPACITY){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    q.operation=peek?CONSOLE_IO_PEEK_INPUT:CONSOLE_IO_READ_INPUT;
    q.state.count=n;
    q.state.mode=tags?CONSOLE_IO_INPUT_RETURNABLE:0;
    q.bytes=count*sizeof(uint64_t);q.data=(BYTE*)live;
    DWORD error=endpoint_call(e,&q,&s,wire,n*sizeof(*wire));
    if(!error && s.count>n)error=ERROR_INVALID_DATA;
    for(DWORD i=0;!error && i<s.count;i++){
        if(!ntcon_worker_decode_input(wire+i,out+i))error=ERROR_INVALID_DATA;
        if(tags)tags[i]=((uint64_t)wire[i].receipt_high<<32)|wire[i].receipt_low;
    }
    if(!error && e->input_readiness && (!peek || !s.count))
        error=compat_input_readiness_ack(e->input_readiness);
    if(error){SetLastError(error);return FALSE;}
    *got=s.count;
    return TRUE;
}
BOOL ntvdm_console_prepend_keys_tagged(HANDLE h,PINPUT_RECORD in,const uint64_t *tags,DWORD n,LPDWORD written)
{
    compat_console_endpoint *e=input_endpoint(h);
    if(!e)return FALSE;
    console_io_reply a;
    EnterCriticalSection(&e->lock);
    DWORD error=ntcon_worker_prepend_keys_tagged(&e->channel,in,tags,n,&a);
    if(!error && !a.result)error=a.error?a.error:ERROR_GEN_FAILURE;
    LeaveCriticalSection(&e->lock);
    if(error){SetLastError(error);return FALSE;}
    *written=a.state.count;
    return TRUE;
}
