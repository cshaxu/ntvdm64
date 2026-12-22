#include "compat/include/console_services.h"
#include "lib-win32/pipe/pipe_transfer.h"
DWORD ntcon_worker_client_init(ntcon_worker_client *c,HANDLE pipe,HANDLE peer,HANDLE cancel,uint32_t generation)
{
    if(!c || !pipe || pipe==INVALID_HANDLE_VALUE || !peer || !generation)return ERROR_INVALID_PARAMETER;
    ZeroMemory(c,sizeof(*c));c->pipe=pipe;c->peer=peer;c->cancel=cancel;c->generation=generation;
    c->event=CreateEventW(NULL,TRUE,FALSE,NULL);
    return c->event?0:GetLastError();
}
DWORD ntcon_worker_client_fail(ntcon_worker_client *c,DWORD error)
{
    if(!c->failure)c->failure=error;
    if(c->failure_event)SetEvent(c->failure_event);
    return c->failure;
}
void ntcon_worker_client_dispose(ntcon_worker_client *c)
{
    if(c->event)CloseHandle(c->event);
    ZeroMemory(c,sizeof(*c));
}
static DWORD transfer(ntcon_worker_client *c,BOOL write,void *ptr,DWORD n)
{
    return common_pipe_transfer(c->pipe,c->peer,c->cancel,c->event,write,ptr,n,NULL,NULL);
}
static DWORD exchange(ntcon_worker_client *c,console_io_request *r,console_io_reply *a)
{
    if(!c || !r || r->bytes>CONSOLE_IO_MAX_DATA_BYTES || (r->bytes&&!r->data))return ERROR_INVALID_PARAMETER;
    if(c->failure)return c->failure;
    if(!c->event || !c->pipe)return ERROR_NOT_READY;
    if(c->sequence==MAXDWORD)return ntcon_worker_client_fail(c,ERROR_ARITHMETIC_OVERFLOW);
    r->version=CONSOLE_IO_VERSION;r->generation=c->generation;r->sequence=++c->sequence;
    DWORD e=transfer(c,TRUE,r,CONSOLE_IO_REQUEST_HEADER_BYTES);
    if(!e && r->bytes)e=transfer(c,TRUE,r->data,r->bytes);
    if(!e && a){
        a->data=c->reply;e=transfer(c,FALSE,a,CONSOLE_IO_REPLY_HEADER_BYTES);
        if(!e && (a->version!=r->version || a->generation!=r->generation || a->sequence!=r->sequence ||
            a->bytes>sizeof(c->reply) || a->reserved || a->padding || a->result>1))e=ERROR_INVALID_DATA;
        if(!e && a->bytes)e=transfer(c,FALSE,c->reply,a->bytes);
    }
    return e?ntcon_worker_client_fail(c,e):0;
}
DWORD ntcon_worker_exchange(ntcon_worker_client *c,console_io_request *r,console_io_reply *a)
{return a?exchange(c,r,a):ERROR_INVALID_PARAMETER;}
DWORD ntcon_worker_video(ntcon_worker_client *c,const console_video_description *desc,const void *bytes)
{
    if(!c || !desc || !bytes || !desc->bytes)return ERROR_INVALID_PARAMETER;
    console_io_request q={0};console_io_reply a;
    q.operation=CONSOLE_IO_VIDEO_BEGIN;q.state.mode=++c->video_serial;q.bytes=sizeof(*desc);q.data=(BYTE *)desc;
    DWORD e=exchange(c,&q,&a);
    if(e || !a.result)return e?e:a.error?a.error:ERROR_GEN_FAILURE;
    q.operation=CONSOLE_IO_VIDEO_DATA;
    while(q.state.count<desc->bytes){
        DWORD n=desc->bytes-q.state.count;
        q.bytes=min(n,CONSOLE_IO_MAX_DATA_BYTES);q.data=(BYTE *)bytes+q.state.count;
        e=exchange(c,&q,n==q.bytes?&a:NULL);if(e)return e;
        q.state.count+=q.bytes;
    }
    return a.result?0:a.error?a.error:ERROR_GEN_FAILURE;
}
BOOL ntcon_worker_decode_input(const console_io_input *w,INPUT_RECORD *r)
{
    if(w->reserved)return FALSE;
    switch(w->type){
    case CONSOLE_INPUT_FRAME_MOUSE:if(!console_frame_mouse_input_valid(&w->event.frame))return FALSE;break;
    case KEY_EVENT:if(w->event.key.key_down>1)return FALSE;break;
    case MOUSE_EVENT:case FOCUS_EVENT:case MENU_EVENT:case WINDOW_BUFFER_SIZE_EVENT:break;
    default:return FALSE;
    }
    memcpy(r,w,sizeof(*r));return TRUE;
}
DWORD ntcon_worker_prepend_keys_tagged(ntcon_worker_client *c,const INPUT_RECORD *records,const uint64_t *tags,DWORD n,console_io_reply *reply)
{
    if(!records || !n || n>CONSOLE_IO_INPUT_CAPACITY)return ERROR_INVALID_PARAMETER;
    console_io_input wire[CONSOLE_IO_INPUT_CAPACITY];
    for(DWORD i=0;i<n;i++){
        if(records[i].EventType!=KEY_EVENT)return ERROR_INVALID_DATA;
        wire[i]=console_encode_key(&records[i].Event.KeyEvent);
        if(tags){wire[i].receipt_low=(DWORD)tags[i];wire[i].receipt_high=(DWORD)(tags[i]>>32);}
    }
    console_io_request q={0};q.operation=CONSOLE_IO_PREPEND_KEYS;q.state.count=n;q.bytes=n*sizeof(*wire);q.data=(BYTE *)wire;
    return ntcon_worker_exchange(c,&q,reply);
}
