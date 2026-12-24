#include "compat/include/mvdm_vm_io.h"
#include "compat/include/mvdm_vm_continuation_store.h"
#include <stdlib.h>
#include "compat/include/console_geometry.h"

typedef mvdm_vm_io Session;
struct mvdm_vm_io {
    mvdm_vm_continuation *job;
    ntvdm_vm_text *screen;
    struct compat_console_endpoint *target;
    mvdm_vm_modal_fn modal;
    mvdm_vm_input queue;
    DWORD flags;
    char logical[CONSOLE_IO_TILE_BYTES],visible[CONSOLE_IO_TITLE_BYTES];
};
DWORD mvdm_vm_io_create(ntvdm_vm_text *screen,mvdm_vm_continuation *job,const char *title,Session **out){
    if(!screen || !job || !out || !title || strlen(title)>=CONSOLE_IO_TITLE_BYTES)return ERROR_INVALID_PARAMETER;
    Session *s=calloc(1,sizeof *s);
    if(!s)return ERROR_NOT_ENOUGH_MEMORY;
    s->queue.ready=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!s->queue.ready){DWORD status=GetLastError();free(s);return status;}
    s->job=job;s->screen=screen;
    strcpy_s(s->visible,sizeof s->visible,title);strcpy_s(s->logical,sizeof s->logical,title);
    *out=s;return 0;
}
void mvdm_vm_io_bind_modal(Session *s,mvdm_vm_modal_fn fn,struct compat_console_endpoint *ep){s->target=ep;s->modal=fn;}
HANDLE mvdm_vm_io_ready(Session *s){return s->queue.ready;}
mvdm_vm_input *mvdm_vm_io_input(Session *s){return &s->queue;}
void mvdm_vm_io_finish(Session *s){ntvdm_vm_text_disconnect(s->screen);}
void mvdm_vm_io_destroy(Session *s){if(s)CloseHandle(s->queue.ready);free(s);}
static DWORD interrupted(DWORD code){return code==WAIT_FAILED?GetLastError():ERROR_OPERATION_ABORTED;}
DWORD mvdm_vm_application_publish(mvdm_vm_continuation *job,const ntvdm_vm_text_publication *image,const HANDLE *cancel){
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
        if(code!=WAIT_TIMEOUT)return interrupted(code);
    }
    uint64_t receipt;
    DWORD status=mvdm_vm_continuation_post_io(job,image,&receipt,handles+used);
    if(status)return status;
    DWORD code=WaitForMultipleObjects(used+1,handles,FALSE,INFINITE);
    return mvdm_vm_continuation_finish_io(job,receipt,code==WAIT_OBJECT_0+used?0:interrupted(code));
}
DWORD mvdm_vm_application_dispatch(mvdm_vm_continuation *job,ntvdm_vm_text *screen,const HANDLE *cancel,
                                  const console_io_request *req,console_io_reply *out){
    unsigned before=ntvdm_vm_text_pending(screen);
    BOOL end=req->operation==CONSOLE_IO_PUBLICATION_END;
    out->bytes=0;
    DWORD status=end?(before==1?0:ERROR_INVALID_STATE):mvdm_vm_text_apply(screen,req,out);
    BOOL automatic=ntvdm_vm_text_pending(screen)==2 && (!before || req->operation==CONSOLE_IO_VIDEO_DATA);
    if((end && !status) || (automatic && (status || ntvdm_vm_text_ready(screen)))){
        ntvdm_vm_text_publication frame;
        if(!status)status=ntvdm_vm_text_candidate(screen,&frame);
        if(!status)status=mvdm_vm_application_publish(job,&frame,cancel);
        status=ntvdm_vm_text_finish(screen,status);
    }
    out->result=!status;out->error=status;
    return 0;
}
DWORD mvdm_vm_io_dispatch(Session *s,const HANDLE *cancel,const console_io_request *req,console_io_reply *out){
    DWORD status=0,n=req->state.count,mode=req->state.mode;
    BOOL input=req->state.input;
    *out=(console_io_reply){.data=out->data};
    switch(req->operation){
    case CONSOLE_IO_SNAPSHOT_BEGIN:
        if(req->state.width==80){
            /* A nested DOS worker needs the guest to accept the VGA geometry before import. */
            console_io_request prepare={.operation=CONSOLE_IO_SCREEN_INFO};
            status=ntvdm_vm_text_dispatch(s->screen,&prepare,out);
            if(status)break;
            prepare.operation=CONSOLE_IO_PREPARE_TEXT_REGION;
            prepare.state.width=80;
            prepare.state.height=ntvdm_console_return_height((SHORT)out->state.height);
            if(out->state.width!=80 || out->state.height!=prepare.state.height){
                status=mvdm_vm_application_dispatch(s->job,s->screen,cancel,&prepare,out);
                if(status || !out->result)return status;
            }
        }
        return mvdm_vm_application_dispatch(s->job,s->screen,cancel,req,out);
    case CONSOLE_IO_WINDOW_MODAL:status=s->modal?s->modal(s->target,mode,n):ERROR_NOT_SUPPORTED;break;
    case CONSOLE_IO_READ_INPUT:case CONSOLE_IO_PEEK_INPUT:case CONSOLE_IO_PREPEND_KEYS:
        status=mvdm_vm_input_operation(&s->queue,req,out);out->state.input=1;break;
    case CONSOLE_IO_GET_MODE:out->state.mode=input?s->flags:0;break;
    case CONSOLE_IO_SET_MODE:
        if(mode & ~(input?ENABLE_WINDOW_INPUT|ENABLE_MOUSE_INPUT|ENABLE_EXTENDED_FLAGS:0))status=ERROR_NOT_SUPPORTED;
        else if(input)s->flags=mode;
        break;
    case CONSOLE_IO_GET_HANDOFF_TITLE_A:
        out->bytes=(DWORD)strlen(s->visible)+1;memcpy(out->data,s->visible,out->bytes);break;
    case CONSOLE_IO_GET_TITLE_A:
        if(n && *s->logical){
            DWORD len=(DWORD)strlen(s->logical);
            out->state.count=len<n?len:0;out->bytes=out->state.count+1;
            memcpy(out->data,len<n?s->logical:"",out->bytes);
        }
        break;
    case CONSOLE_IO_SET_TITLE_A:case CONSOLE_IO_PUBLISH_TITLE_A:{
        BOOL logical=req->operation==CONSOLE_IO_SET_TITLE_A;
        if(!req->data || !req->bytes || req->bytes>(logical?sizeof s->logical:sizeof s->visible) ||
           memchr(req->data,0,req->bytes)!=req->data+req->bytes-1)status=ERROR_INVALID_PARAMETER;
        else memcpy(logical?s->logical:s->visible,req->data,req->bytes);
        break;
    }
    default:return mvdm_vm_application_dispatch(s->job,s->screen,cancel,req,out);
    }
    out->error=status;out->result=!status;
    return 0;
}
