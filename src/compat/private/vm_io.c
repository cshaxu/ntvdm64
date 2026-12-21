#include "compat/include/mvdm_vm_io.h"
#include "compat/include/mvdm_vm_continuation_store.h"
#include <stdlib.h>
struct mvdm_vm_io {
    mvdm_vm_input input;
    ntvdm_vm_text *text;
    mvdm_vm_continuation *owner;
    mvdm_vm_modal_fn modal;
    struct compat_console_endpoint *endpoint;
    DWORD mode;
    char title[CONSOLE_IO_TILE_BYTES],caption[CONSOLE_IO_TITLE_BYTES];
};
typedef mvdm_vm_io IO;
DWORD mvdm_vm_io_create(ntvdm_vm_text *text,mvdm_vm_continuation *owner,const char *name,IO **out)
{
    if(!out || !owner || !text || !name || strlen(name)>=CONSOLE_IO_TITLE_BYTES)return ERROR_INVALID_PARAMETER;
    IO *io=calloc(1,sizeof(*io));
    if(!io)return ERROR_NOT_ENOUGH_MEMORY;
    io->input.ready=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!io->input.ready){DWORD err=GetLastError();free(io);return err;}
    io->text=text;io->owner=owner;
    strcpy_s(io->title,sizeof(io->title),name);
    strcpy_s(io->caption,sizeof(io->caption),name);
    *out=io;
    return 0;
}
void mvdm_vm_io_bind_modal(IO *io,mvdm_vm_modal_fn modal,struct compat_console_endpoint *endpoint)
{io->modal=modal;io->endpoint=endpoint;}
mvdm_vm_input *mvdm_vm_io_input(IO *io){return &io->input;}
HANDLE mvdm_vm_io_ready(IO *io){return io->input.ready;}
void mvdm_vm_io_destroy(IO *io){if(io){CloseHandle(io->input.ready);free(io);}}
void mvdm_vm_io_finish(IO *io){ntvdm_vm_text_disconnect(io->text);}
DWORD mvdm_vm_application_publish(mvdm_vm_continuation *owner,const ntvdm_vm_text_publication *view,const HANDLE *cancel)
{
    HANDLE events[5];DWORD count=0;
    for(int i=0;i<4;i++)if(cancel && cancel[i]){
        if(cancel[i]==INVALID_HANDLE_VALUE)return ERROR_INVALID_HANDLE;
        DWORD j=0;
        while(j<count && events[j]!=cancel[i])++j;
        if(j==count)events[count++]=cancel[i];
    }
    if(count){
        DWORD state=WaitForMultipleObjects(count,events,FALSE,0);
        if(state!=WAIT_TIMEOUT)return state==WAIT_FAILED?GetLastError():ERROR_OPERATION_ABORTED;
    }
    uint64_t ticket;
    DWORD err=mvdm_vm_continuation_post_io(owner,view,&ticket,&events[count]);
    if(err)return err;
    DWORD state=WaitForMultipleObjects(count+1,events,FALSE,INFINITE);
    if(state!=WAIT_OBJECT_0+count)err=state==WAIT_FAILED?GetLastError():ERROR_OPERATION_ABORTED;
    return mvdm_vm_continuation_finish_io(owner,ticket,err);
}
static DWORD present(mvdm_vm_continuation *owner,ntvdm_vm_text *t,const HANDLE *cancel)
{
    ntvdm_vm_text_publication view;
    DWORD err=ntvdm_vm_text_candidate(t,&view);
    if(!err)err=mvdm_vm_application_publish(owner,&view,cancel);
    return ntvdm_vm_text_finish(t,err);
}
static BOOL mutates(DWORD op)
{
    switch(op){
    case CONSOLE_IO_VIDEO_BEGIN:case CONSOLE_IO_WRITE_CELLS_A:case CONSOLE_IO_WRITE_CELLS_W:
    case CONSOLE_IO_FILL_ATTRIBUTE:case CONSOLE_IO_FILL_CHARACTER:case CONSOLE_IO_CURSOR_INFO:
    case CONSOLE_IO_CURSOR_POSITION:case CONSOLE_IO_ATTRIBUTE:case CONSOLE_IO_WINDOW_RECT:
    case CONSOLE_IO_PREPARE_TEXT_REGION:return TRUE;
    default:return FALSE;
    }
}
DWORD mvdm_vm_application_dispatch(mvdm_vm_continuation *owner,ntvdm_vm_text *t,const HANDLE *cancel,
    const console_io_request *q,console_io_reply *r)
{
    DWORD err=0,op=q->operation;
    r->bytes=0;
    if(op==CONSOLE_IO_PUBLICATION_END){
        err=ntvdm_vm_text_pending(t)==1?present(owner,t,cancel):ERROR_INVALID_STATE;
    }else{
        BOOL start=!ntvdm_vm_text_pending(t) && mutates(op);
        if(start)err=ntvdm_vm_text_begin(t,TRUE);
        if(!err)err=ntvdm_vm_text_dispatch(t,q,r);
        if(ntvdm_vm_text_pending(t)==2 && (start || op==CONSOLE_IO_VIDEO_DATA)){
            if(err)ntvdm_vm_text_finish(t,err);
            else if(ntvdm_vm_text_ready(t))err=present(owner,t,cancel);
        }
    }
    r->result=!err;r->error=err;
    return 0;
}
static DWORD input_operation(mvdm_vm_input *in,const console_io_request *q,console_io_reply *r)
{
    DWORD n=q->state.count;
    if(!n || n>ARRAYSIZE(in->keys) || q->state.mode>CONSOLE_IO_INPUT_RETURNABLE)return ERROR_INVALID_PARAMETER;
    if(q->operation==CONSOLE_IO_PREPEND_KEYS){
        const console_io_input *src=(const console_io_input *)q->data;
        if(!src || q->bytes!=n*sizeof(*src))return ERROR_INVALID_PARAMETER;
        for(DWORD i=0;i<n;i++){
            if(src[i].receipt_low || src[i].receipt_high)return ERROR_INVALID_DATA;
            if(src[i].type==KEY_EVENT){
                if(!src[i].repeat || src[i].repeat>65535 || src[i].key_down>1)return ERROR_INVALID_DATA;
            }else if(src[i].type!=MOUSE_EVENT || (unsigned)src[i].x>SHRT_MAX ||
                (unsigned)src[i].y>SHRT_MAX)return ERROR_INVALID_DATA;
        }
        if(n>ARRAYSIZE(in->keys)-in->count)return ERROR_NOT_ENOUGH_MEMORY;
        if(!SetEvent(in->ready))return GetLastError();
        memmove(in->keys+n,in->keys,in->count*sizeof(*src));
        memcpy(in->keys,src,q->bytes);in->count+=n;
    }else{
        n=min(n,in->count);
        BOOL read=q->operation==CONSOLE_IO_READ_INPUT;
        if(read && n==in->count && !ResetEvent(in->ready))return GetLastError();
        r->bytes=n*sizeof(in->keys[0]);
        if(n)memcpy(r->data,in->keys,r->bytes);
        if(read){
            in->count-=n;
            memmove(in->keys,in->keys+n,in->count*sizeof(in->keys[0]));
        }
    }
    r->state.count=n;
    return 0;
}
DWORD mvdm_vm_io_dispatch(IO *io,const HANDLE *cancel,const console_io_request *q,console_io_reply *r)
{
    DWORD err=0;
    const console_io_state *s=&q->state;
    *r=(console_io_reply){.data=r->data};
    switch(q->operation){
    case CONSOLE_IO_GET_MODE:r->state.mode=s->input?io->mode:0;break;
    case CONSOLE_IO_SET_MODE:
        if(s->mode&~(s->input?(ENABLE_MOUSE_INPUT|ENABLE_EXTENDED_FLAGS|ENABLE_WINDOW_INPUT):0))err=ERROR_NOT_SUPPORTED;
        else if(s->input)io->mode=s->mode;
        break;
    case CONSOLE_IO_WINDOW_MODAL:
        err=io->modal?io->modal(io->endpoint,s->mode,s->count):ERROR_NOT_SUPPORTED;
        break;
    case CONSOLE_IO_READ_INPUT:case CONSOLE_IO_PEEK_INPUT:case CONSOLE_IO_PREPEND_KEYS:
        AcquireSRWLockExclusive(&io->input.lock);
        err=input_operation(&io->input,q,r);
        ReleaseSRWLockExclusive(&io->input.lock);
        break;
    case CONSOLE_IO_GET_HANDOFF_TITLE_A:
        r->bytes=(DWORD)strlen(io->caption)+1;
        memcpy(r->data,io->caption,r->bytes);break;
    case CONSOLE_IO_GET_TITLE_A:{
        DWORD len=(DWORD)strlen(io->title);
        if(s->count && len){
            if(len>=s->count){r->data[0]=0;r->bytes=1;}
            else {r->state.count=len;r->bytes=len+1;memcpy(r->data,io->title,r->bytes);}
        }
        break;
    }
    case CONSOLE_IO_SET_TITLE_A:case CONSOLE_IO_PUBLISH_TITLE_A:{
        BOOL caption=q->operation==CONSOLE_IO_PUBLISH_TITLE_A;
        if(!q->bytes || !q->data || q->bytes>(caption?sizeof(io->caption):sizeof(io->title)) ||
           memchr(q->data,0,q->bytes)!=q->data+q->bytes-1)err=ERROR_INVALID_PARAMETER;
        else memcpy(caption?io->caption:io->title,q->data,q->bytes);
        break;
    }
    default:return mvdm_vm_application_dispatch(io->owner,io->text,cancel,q,r);
    }
    r->result=!err;r->error=err;return 0;
}
