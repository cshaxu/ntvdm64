#include "compat/vm/mvdm_vm_io_interface.h"
#include "compat/vm/mvdm_vm_continuation_store_interface.h"
#include <stdlib.h>
#include "compat/console/console_geometry_interface.h"

typedef compat_vm_io compat_vm_session;
struct compat_vm_io {
    compat_vm_continuation *job;
    compat_vm_text *screen;
    struct compat_console_endpoint *target;
    compat_vm_modal_fn modal;
    compat_vm_input queue;
    DWORD flags;
    char logical[COMPAT_CONSOLE_IO_TILE_BYTES],visible[COMPAT_CONSOLE_IO_TITLE_BYTES];
};
DWORD compat_vm_io_create(compat_vm_text *screen,compat_vm_continuation *job,const char *title,compat_vm_session **out){
    if(!screen || !job || !out || !title || strlen(title)>=COMPAT_CONSOLE_IO_TITLE_BYTES)return ERROR_INVALID_PARAMETER;
    compat_vm_session *s=calloc(1,sizeof *s);
    if(!s)return ERROR_NOT_ENOUGH_MEMORY;
    s->queue.ready=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!s->queue.ready){DWORD status=GetLastError();free(s);return status;}
    s->job=job;s->screen=screen;
    strcpy_s(s->visible,sizeof s->visible,title);strcpy_s(s->logical,sizeof s->logical,title);
    *out=s;return 0;
}
void compat_vm_io_bind_modal(compat_vm_session *s,compat_vm_modal_fn fn,struct compat_console_endpoint *ep){s->target=ep;s->modal=fn;}
HANDLE compat_vm_io_ready(compat_vm_session *s){return s->queue.ready;}
compat_vm_input *compat_vm_io_input(compat_vm_session *s){return &s->queue;}
void compat_vm_io_finish(compat_vm_session *s){compat_vm_text_disconnect(s->screen);}
void compat_vm_io_destroy(compat_vm_session *s){if(s)CloseHandle(s->queue.ready);free(s);}
static DWORD compat_vm_interrupted(DWORD code){return code==WAIT_FAILED?GetLastError():ERROR_OPERATION_ABORTED;}
DWORD compat_vm_application_publish(compat_vm_continuation *job,const compat_vm_text_publication *image,const HANDLE *cancel){
    HANDLE handles[5];
    unsigned used=0;
    for(unsigned i=0;cancel && i<4;i++){
        HANDLE h=cancel[i];
        if(!h)continue;
        if(h==INVALID_HANDLE_VALUE)return ERROR_INVALID_HANDLE;
        unsigned j=0;
        while(j<used && h!=handles[j])j++;
        if(j==used)handles[used++]=h;
    }
    if(used){
        DWORD code=WaitForMultipleObjects(used,handles,FALSE,0);
        if(code!=WAIT_TIMEOUT)return compat_vm_interrupted(code);
    }
    uint64_t receipt;
    DWORD status=compat_vm_continuation_post_io(job,image,&receipt,handles+used);
    if(status)return status;
    DWORD code=WaitForMultipleObjects(used+1,handles,FALSE,INFINITE);
    return compat_vm_continuation_finish_io(job,receipt,code==WAIT_OBJECT_0+used?0:compat_vm_interrupted(code));
}
DWORD compat_vm_application_dispatch(compat_vm_continuation *job,compat_vm_text *screen,const HANDLE *cancel,
                                  const compat_console_io_request *req,compat_console_io_reply *out){
    unsigned before=compat_vm_text_pending(screen);
    BOOL end=req->operation==COMPAT_CONSOLE_IO_PUBLICATION_END;
    out->bytes=0;
    DWORD status=end?(before==1?0:ERROR_INVALID_STATE):compat_vm_text_apply(screen,req,out);
    BOOL automatic=compat_vm_text_pending(screen)==2 && (!before || req->operation==COMPAT_CONSOLE_IO_VIDEO_DATA);
    if((end && !status) || (automatic && (status || compat_vm_text_ready(screen)))){
        compat_vm_text_publication frame;
        if(!status)status=compat_vm_text_candidate(screen,&frame);
        if(!status)status=compat_vm_application_publish(job,&frame,cancel);
        status=compat_vm_text_finish(screen,status);
    }
    out->result=!status;out->error=status;
    return 0;
}
DWORD compat_vm_io_dispatch(compat_vm_session *s,const HANDLE *cancel,const compat_console_io_request *req,compat_console_io_reply *out){
    DWORD status=0,n=req->state.count,mode=req->state.mode;
    BOOL input=req->state.input;
    *out=(compat_console_io_reply){.data=out->data};
    switch(req->operation){
    case COMPAT_CONSOLE_IO_DOS_SNAPSHOT:{
        /* A nested DOS worker needs the guest to accept the VGA geometry before import. */
        compat_console_io_request prepare={.operation=COMPAT_CONSOLE_IO_SCREEN_INFO};
        status=compat_vm_text_dispatch(s->screen,&prepare,out);
        if(status)break;
        prepare.operation=COMPAT_CONSOLE_IO_PREPARE_TEXT_REGION;
        prepare.state.width=80;
        prepare.state.height=compat_console_return_height((SHORT)out->state.height);
        if(out->state.width!=80 || out->state.height!=prepare.state.height){
            status=compat_vm_application_dispatch(s->job,s->screen,cancel,&prepare,out);
            if(status || !out->result)return status;
        }
        return compat_vm_application_dispatch(s->job,s->screen,cancel,req,out);
    }
    case COMPAT_CONSOLE_IO_WINDOW_MODAL:status=s->modal?s->modal(s->target,mode,n):ERROR_NOT_SUPPORTED;break;
    case COMPAT_CONSOLE_IO_READ_INPUT:case COMPAT_CONSOLE_IO_PREPEND_KEYS:
        status=compat_vm_input_operation(&s->queue,req,out);out->state.input=1;break;
    case COMPAT_CONSOLE_IO_GET_MODE:out->state.mode=input?s->flags:0;break;
    case COMPAT_CONSOLE_IO_SET_MODE:
        if(mode & ~(input?ENABLE_WINDOW_INPUT|ENABLE_MOUSE_INPUT|ENABLE_EXTENDED_FLAGS:0))status=ERROR_NOT_SUPPORTED;
        else if(input)s->flags=mode;
        break;
    case COMPAT_CONSOLE_IO_GET_HANDOFF_TITLE_A:
        out->bytes=(DWORD)strlen(s->visible)+1;memcpy(out->data,s->visible,out->bytes);break;
    case COMPAT_CONSOLE_IO_GET_TITLE_A:
        if(n && *s->logical){
            DWORD len=(DWORD)strlen(s->logical);
            out->state.count=len<n?len:0;out->bytes=out->state.count+1;
            memcpy(out->data,len<n?s->logical:"",out->bytes);
        }
        break;
    case COMPAT_CONSOLE_IO_SET_TITLE_A:case COMPAT_CONSOLE_IO_PUBLISH_TITLE_A:{
        BOOL logical=req->operation==COMPAT_CONSOLE_IO_SET_TITLE_A;
        if(!req->data || !req->bytes || req->bytes>(logical?sizeof s->logical:sizeof s->visible) ||
           memchr(req->data,0,req->bytes)!=req->data+req->bytes-1)status=ERROR_INVALID_PARAMETER;
        else memcpy(logical?s->logical:s->visible,req->data,req->bytes);
        break;
    }
    default:return compat_vm_application_dispatch(s->job,s->screen,cancel,req,out);
    }
    out->error=status;out->result=!status;
    return 0;
}
