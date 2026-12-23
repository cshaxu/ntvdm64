#include "compat/include/console_services.h"
#include "lib-win32/pipe/pipe_transfer.h"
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
static DWORD message(Channel *ch,BOOL send,void *header,DWORD size,BYTE *body,uint32_t *length){
    DWORD status=common_pipe_transfer(ch->pipe,ch->peer,ch->cancel,ch->event,send,header,size,NULL,NULL);
    if(status)return status;
    if(!send){
        const console_io_reply *reply=header;
        if(reply->version!=CONSOLE_IO_VERSION || reply->generation!=ch->generation || reply->sequence!=ch->sequence ||
           *length>sizeof ch->reply || reply->reserved || reply->padding || reply->result>1)return ERROR_INVALID_DATA;
    }
    return *length?common_pipe_transfer(ch->pipe,ch->peer,ch->cancel,ch->event,send,body,*length,NULL,NULL):0;
}
static DWORD transact(Channel *ch,console_io_request *q,console_io_reply *r){
    if(!ch || !q || q->bytes>CONSOLE_IO_MAX_DATA_BYTES || (!q->data && q->bytes))return ERROR_INVALID_PARAMETER;
    if(ch->failure)return ch->failure;
    if(!ch->pipe || !ch->event)return ERROR_NOT_READY;
    if(ch->sequence==MAXDWORD)return ntcon_worker_client_fail(ch,ERROR_ARITHMETIC_OVERFLOW);
    q->sequence=++ch->sequence;q->generation=ch->generation;q->version=CONSOLE_IO_VERSION;
    DWORD status=message(ch,TRUE,q,CONSOLE_IO_REQUEST_HEADER_BYTES,q->data,&q->bytes);
    if(!status && r){
        r->data=ch->reply;
        status=message(ch,FALSE,r,CONSOLE_IO_REPLY_HEADER_BYTES,r->data,&r->bytes);
    }
    return status?ntcon_worker_client_fail(ch,status):0;
}
DWORD ntcon_worker_exchange(Channel *ch,console_io_request *q,console_io_reply *r){
    return r?transact(ch,q,r):ERROR_INVALID_PARAMETER;
}
DWORD ntcon_worker_video(Channel *ch,const console_video_description *d,const void *src){
    if(!ch || !d || !d->bytes || !src)return ERROR_INVALID_PARAMETER;
    console_io_request q={.operation=CONSOLE_IO_VIDEO_BEGIN,.state={.mode=++ch->video_serial},
                          .bytes=sizeof *d,.data=(BYTE *)d};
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
BOOL ntcon_worker_decode_input(const console_io_input *src,INPUT_RECORD *dst){
    if(src->reserved)return FALSE;
    switch(src->type){
    case KEY_EVENT:if(src->event.key.key_down>1)return FALSE;break;
    case CONSOLE_INPUT_FRAME_MOUSE:if(!console_frame_mouse_input_valid(&src->event.frame))return FALSE;break;
    case MENU_EVENT:case FOCUS_EVENT:case WINDOW_BUFFER_SIZE_EVENT:case MOUSE_EVENT:break;
    default:return FALSE;
    }
    memcpy(dst,src,sizeof *dst);
    return TRUE;
}
DWORD ntcon_worker_prepend_keys_tagged(Channel *ch,const INPUT_RECORD *events,const uint64_t *ids,DWORD count,console_io_reply *r){
    console_io_input batch[CONSOLE_IO_INPUT_CAPACITY];
    if(!count || !events || count>ARRAYSIZE(batch))return ERROR_INVALID_PARAMETER;
    for(DWORD i=0;i<count;i++){
        if(events[i].EventType!=KEY_EVENT)return ERROR_INVALID_DATA;
        batch[i]=console_encode_key(&events[i].Event.KeyEvent);
        if(ids)memcpy(&batch[i].receipt_low,ids+i,sizeof *ids);
    }
    console_io_request q={.operation=CONSOLE_IO_PREPEND_KEYS,.bytes=count*sizeof(*batch),.state={.count=count},.data=(BYTE *)batch};
    return ntcon_worker_exchange(ch,&q,r);
}
