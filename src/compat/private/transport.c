#include "compat/include/console_services.h"
#include "lib-win32/pipe/pipe_transfer_interface.h"
typedef ntcon_worker_client Channel;

DWORD ntcon_worker_client_init(Channel *ch,HANDLE pipe,HANDLE peer,HANDLE cancel,uint32_t generation){
    if(!ch || !peer || !generation || !pipe || pipe==INVALID_HANDLE_VALUE)return ERROR_INVALID_PARAMETER;
    ZeroMemory(ch,sizeof *ch);
    ch->generation=generation;ch->cancel=cancel;ch->peer=peer;ch->pipe=pipe;
    ch->event=CreateEventW(NULL,TRUE,FALSE,NULL);
    return ch->event?0:GetLastError();
}
void ntcon_worker_client_dispose(Channel *ch){
    if(ch->event)CloseHandle(ch->event);
    ZeroMemory(ch,sizeof *ch);
}
DWORD ntcon_worker_client_fail(Channel *ch,DWORD status){
    if(!ch->failure)ch->failure=status;
    if(ch->failure_event)SetEvent(ch->failure_event);
    return ch->failure;
}
static DWORD transfer(Channel *ch,BOOL send,void *data,DWORD bytes){
    return lib_win32_pipe_transfer(ch->pipe,ch->peer,ch->cancel,ch->event,send,data,bytes,NULL,NULL);
}
static DWORD transact(Channel *ch,console_io_request *q,console_io_reply *r){
    if(!ch || !q || q->bytes>CONSOLE_IO_MAX_DATA_BYTES || (!q->data && q->bytes))return ERROR_INVALID_PARAMETER;
    if(ch->failure)return ch->failure;
    if(!ch->pipe || !ch->event)return ERROR_NOT_READY;
    if(ch->sequence==MAXDWORD)return ntcon_worker_client_fail(ch,ERROR_ARITHMETIC_OVERFLOW);
    q->sequence=++ch->sequence;q->generation=ch->generation;q->version=CONSOLE_IO_VERSION;
    DWORD status=transfer(ch,TRUE,q,CONSOLE_IO_REQUEST_HEADER_BYTES);
    if(!status && q->bytes)status=transfer(ch,TRUE,q->data,q->bytes);
    if(!status && r){
        r->data=ch->reply;
        status=transfer(ch,FALSE,r,CONSOLE_IO_REPLY_HEADER_BYTES);
        if(!status && (r->version!=q->version || r->generation!=q->generation || r->sequence!=q->sequence ||
           r->bytes>sizeof ch->reply || r->reserved || r->padding || r->result>1))status=ERROR_INVALID_DATA;
        if(!status && r->bytes)status=transfer(ch,FALSE,r->data,r->bytes);
    }
    return status?ntcon_worker_client_fail(ch,status):0;
}
DWORD ntcon_worker_exchange(Channel *ch,console_io_request *q,console_io_reply *r){
    return r?transact(ch,q,r):ERROR_INVALID_PARAMETER;
}
DWORD ntcon_worker_video(Channel *ch,const console_video_description *d,const void *src,const console_io_state *snapshot){
    if(!ch || !d || !d->bytes || !src)return ERROR_INVALID_PARAMETER;
    if(ch->video_serial==MAXDWORD)return ERROR_ARITHMETIC_OVERFLOW;
    console_io_request q={.operation=CONSOLE_IO_VIDEO_BEGIN,.bytes=sizeof *d,.data=(BYTE *)d};
    if(snapshot)q.state=*snapshot;
    q.state.mode=++ch->video_serial;q.state.count=0;
    console_io_reply r;
    BOOL wait=TRUE;
    for(;;){
        DWORD status=transact(ch,&q,wait?&r:NULL);
        if(status)return status;
        if(wait && !r.result)return r.error?r.error:ERROR_GEN_FAILURE;
        if(q.operation==CONSOLE_IO_VIDEO_DATA)q.state.count+=q.bytes;
        if(q.state.count==d->bytes)return 0;
        q.operation=CONSOLE_IO_VIDEO_DATA;
        q.data=(BYTE *)src+q.state.count;
        q.bytes=min(d->bytes-q.state.count,CONSOLE_IO_MAX_DATA_BYTES);
        wait=q.state.count+q.bytes==d->bytes;
    }
}
DWORD ntcon_worker_prepend_keys(Channel *ch,const INPUT_RECORD *events,DWORD count,console_io_reply *r){
    console_io_input batch[CONSOLE_IO_INPUT_CAPACITY];
    if(!count || !events || count>ARRAYSIZE(batch))return ERROR_INVALID_PARAMETER;
    for(DWORD i=0;i<count;i++){
        if(events[i].EventType!=KEY_EVENT)return ERROR_INVALID_DATA;
        batch[i]=console_encode_key(&events[i].Event.KeyEvent);
    }
    console_io_request q={.operation=CONSOLE_IO_PREPEND_KEYS,.bytes=count*sizeof(*batch),.state={.count=count},.data=(BYTE *)batch};
    return ntcon_worker_exchange(ch,&q,r);
}
