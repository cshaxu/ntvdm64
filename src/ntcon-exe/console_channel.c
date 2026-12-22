#include "console_channel.h"
#include "console_frontend.h"
#include <stdlib.h>

static DWORD borrow_grid(frontend_console *ch)
{
    ch->logical_window=frontend_session_text_region(ch->root);
    return frontend_session_borrow(ch->root,&ch->input,&ch->output);
}
DWORD frontend_channel_enter(frontend_console *ch,BOOL screen)
{
    (void)screen;
    DWORD e=frontend_session_enter(ch->root,ch);
    if(e || ch->publication_surface)return e;
    e=borrow_grid(ch);
    if(e)frontend_session_leave(ch->root);
    return e;
}
static void leave(frontend_console *ch) { frontend_session_leave(ch->root); }

static BOOL current_title(frontend_console *ch)
{
    return ch->title_valid && frontend_session_title_epoch(ch->root)==ch->title_epoch;
}
static void publish_title(frontend_console *ch,const char *text)
{
    strcpy_s(ch->title,sizeof(ch->title),text);
    ch->title_epoch=frontend_session_title_epoch(ch->root);
    ch->title_valid=TRUE;
    frontend_session_worker_title(ch->root,ch,text);
}
static DWORD handoff_title(frontend_console *ch,char *dst,DWORD size)
{
    if(!current_title(ch))return frontend_session_handoff_title(ch->root,dst,size);
    if(size<sizeof(ch->title))return ERROR_INSUFFICIENT_BUFFER;
    return strcpy_s(dst,size,ch->title) ? ERROR_INVALID_DATA : 0;
}
static DWORD activate(frontend_console *ch,BOOL on)
{
    DWORD e=frontend_session_bind(ch->root,ch,on);
    if(e)return e;
    if(!on) {
        frontend_video *v=frontend_console_video(ch);
        DWORD serial=v->serial;
        frontend_video_dispose(v);
        v->serial=serial;
    } else if(!(e=frontend_channel_enter(ch,FALSE))) {
        if(current_title(ch))frontend_session_worker_title(ch->root,ch,ch->title);
        leave(ch);
    } else frontend_session_bind(ch->root,ch,FALSE);
    return e;
}

// A failed projection after a committed grid change terminates the wire after its reply.
static DWORD committed_grid(frontend_console *ch,DWORD error)
{
    DWORD borrow=borrow_grid(ch);
    ch->publication_terminal_error=error ? error : borrow;
    return ch->publication_terminal_error;
}
static DWORD prepare_text(frontend_console *ch,COORD size)
{
    BOOL committed=FALSE;
    DWORD e=frontend_session_prepare_text(ch->root,ch,size,&committed);
    return committed || !e ? committed_grid(ch,e) : e;
}
static DWORD video_data(frontend_console *ch,DWORD serial,DWORD offset,const void *payload,DWORD n)
{
    frontend_video *v=frontend_console_video(ch);
    if(ch->publication_surface)return frontend_video_data(v,serial,offset,payload,n);
    DWORD e=frontend_video_stage_data(v,serial,offset,payload,n);
    if(e || !v->pending_validated)return e;
    e=frontend_session_publish(ch->root,ch,v,TRUE,NULL,(SMALL_RECT){0});
    if(!v->pending)return committed_grid(ch,e);
    frontend_video_abort_pending(v);
    return e;
}
static DWORD publication(frontend_console *ch,DWORD op)
{
    frontend_video *v=frontend_console_video(ch),*other=ch->alternate_target ? &ch->video : &ch->alternate;
    frontend_session *s=ch->root;
    DWORD e;
    if(op==CONSOLE_IO_PUBLICATION_BEGIN) {
        if(ch->publication_terminal_error)return ERROR_INVALID_STATE;
        if(ch->publication_surface)return ERROR_BUSY;
        e=frontend_session_clone_text(s,&ch->publication_surface,&ch->publication_window);
        if(e)return e;
        other->serial=v->serial;
        ch->alternate_target=!ch->alternate_target;
        ch->output=ch->publication_surface;
        ch->logical_window=&ch->publication_window;
        return 0;
    }
    if(!ch->publication_surface)return ERROR_INVALID_STATE;
    if(op==CONSOLE_IO_PUBLICATION_ABORT) {
        CloseHandle(ch->publication_surface);
        ch->publication_surface=NULL;
        other->serial=max(other->serial,v->serial);
        frontend_video_dispose(v);
        ch->alternate_target=!ch->alternate_target;
        return borrow_grid(ch);
    }
    const console_text_style *font=(const console_text_style *)v->pixels;
    const console_video_description *d=&v->description;
    SMALL_RECT w=ch->publication_window;
    CONSOLE_SCREEN_BUFFER_INFO b;
    if(!font || v->pending || d->kind!=CONSOLE_VIDEO_TEXT_FRAME)return ERROR_INVALID_DATA;
    if(!GetConsoleScreenBufferInfo(ch->output,&b))return GetLastError();
    if(w.Left<0 || w.Top<0 || w.Right>=b.dwSize.X || w.Bottom>=b.dwSize.Y ||
       d->width!=(DWORD)(w.Right-w.Left+1) || d->height!=(DWORD)(w.Bottom-w.Top+1) ||
       font->cursor_column!=b.dwCursorPosition.X-w.Left || font->cursor_row!=b.dwCursorPosition.Y-w.Top)
        return ERROR_INVALID_DATA;
    e=frontend_session_publish(s,ch,v,FALSE,&ch->publication_surface,w);
    if(ch->publication_surface)return e;
    frontend_video_dispose(other);
    return committed_grid(ch,e);
}
DWORD frontend_channel_leave(frontend_console *ch,BOOL screen,BOOL write)
{
    DWORD e=screen && write && !ch->publication_surface ? frontend_session_project_text(ch->root) : 0;
    leave(ch);
    return e;
}
DWORD frontend_channel_input(frontend_console *c,const console_io_request *q,INPUT_RECORD *batch,uint64_t *tags,DWORD *count)
{
    frontend_session *s=c->root;
    BOOL peek=q->operation==CONSOLE_IO_PEEK_INPUT;
    if(q->operation==CONSOLE_IO_PREPEND_KEYS) {
        DWORD e=frontend_session_prepend_tagged(s,batch,tags,q->state.count);
        if(!e)*count=q->state.count;
        return e;
    }
    if(!peek && q->state.mode) {
        uint64_t live[CONSOLE_IO_INPUT_LIVE_CAPACITY];
        if(q->bytes)memcpy(live,q->data,q->bytes);
        DWORD e=frontend_session_input_live(s,live,q->bytes/sizeof(*live));
        if(e)return e;
    }
    return frontend_session_read_owned(s,peek,q->state.mode,batch,tags,q->state.count,count);
}
DWORD frontend_channel_control(frontend_console *ch,const console_io_request *q,console_io_reply *r)
{
    frontend_session *s=ch->root;
    DWORD mode=q->state.mode,n=q->state.count,e;
    switch(q->operation) {
    case CONSOLE_IO_WINDOW_QUERY:r->state.left=frontend_session_text_frame_required(s);return 0;
    case CONSOLE_IO_WINDOW_MODAL:
        if(mode && n>MAXDWORD-ch->modal_holds)return ERROR_ARITHMETIC_OVERFLOW;
        if(!mode && n>ch->modal_holds)return ERROR_INVALID_PARAMETER;
        e=frontend_session_window_modal(s,mode,n);
        if(!e)ch->modal_holds=mode ? ch->modal_holds+n : ch->modal_holds-n;
        return e;
    case CONSOLE_IO_VIDEO_DATA:return video_data(ch,mode,n,q->data,q->bytes);
    case CONSOLE_IO_PREPARE_TEXT_REGION:return prepare_text(ch,(COORD){(SHORT)q->state.width,(SHORT)q->state.height});
    case CONSOLE_IO_PUBLICATION_BEGIN:case CONSOLE_IO_PUBLICATION_END:case CONSOLE_IO_PUBLICATION_ABORT:
        return publication(ch,q->operation);
    case CONSOLE_IO_SNAPSHOT_BEGIN:
        if(ch->snapshot_held)return ERROR_BUSY;
        frontend_session_snapshot_begin(s);
        ch->snapshot_held=TRUE;
        return 0;
    case CONSOLE_IO_SNAPSHOT_END:
        if(!ch->snapshot_held)return ERROR_INVALID_STATE;
        ch->snapshot_held=FALSE;
        frontend_session_snapshot_end(s);
        return 0;
    case CONSOLE_IO_GET_HANDOFF_TITLE_A:
        e=handoff_title(ch,(char *)r->data,CONSOLE_IO_TITLE_BYTES);
        if(!e)r->bytes=(DWORD)strlen((char *)r->data)+1;
        return e;
    case CONSOLE_IO_PUBLISH_TITLE_A:publish_title(ch,(char *)q->data);return 0;
    case CONSOLE_IO_SET_TITLE_A:frontend_session_console_title_changed(s);return 0;
    case CONSOLE_IO_READ_TEXT_CONFIGURATION:return frontend_session_read_text_configuration(s,n,mode,r);
    default:return ERROR_INVALID_FUNCTION;
    }
}
static BOOL active(void *context)
{
    frontend_console *ch=context;
    if(frontend_session_enter(ch->root,ch))return FALSE;
    leave(ch);
    return TRUE;
}
static DWORD dispatch(void *context,const frontend_base_cancel *cancel,const console_io_request *q,
    console_io_reply *r,frontend_base_result *result)
{
    frontend_console *ch=context;
    frontend_video *v=frontend_console_video(ch);
    DWORD op=q->operation;
    if(ch->snapshot_held && op!=CONSOLE_IO_SCREEN_INFO && op!=CONSOLE_IO_GET_CURSOR_INFO &&
       op!=CONSOLE_IO_READ_CELLS_W && op!=CONSOLE_IO_READ_TEXT_CONFIGURATION &&
       op!=CONSOLE_IO_GET_HANDOFF_TITLE_A && op!=CONSOLE_IO_SNAPSHOT_END)return ERROR_INVALID_DATA;
    if(ch->publication_surface && (op==CONSOLE_IO_PREPARE_TEXT_REGION || op==CONSOLE_IO_SNAPSHOT_BEGIN ||
       op==CONSOLE_IO_READ_INPUT || op==CONSOLE_IO_PEEK_INPUT))return ERROR_INVALID_DATA;
    if(v->pending && op!=CONSOLE_IO_VIDEO_DATA)return ERROR_INVALID_DATA;

    // Only the final tile has a reply, even when its frame fails validation.
    result->reply=op!=CONSOLE_IO_VIDEO_DATA || (v->pending && v->pending_serial==q->state.mode &&
        q->state.count==v->received && q->bytes==v->pending_description.bytes-v->received);
    BOOL video=op==CONSOLE_IO_VIDEO_TEXT && !ch->publication_surface;
    if(video)frontend_session_snapshot_begin(ch->root);
    DWORD e=frontend_console_dispatch(ch,q,r);
    if(video) {
        if(!e && r->result)
            e=frontend_session_publish(ch->root,ch,v,TRUE,NULL,(SMALL_RECT){0});
        frontend_session_snapshot_end(ch->root);
    }
    result->terminal_error=ch->publication_terminal_error;
    if(e)return e;
    if(!result->reply && !r->result)return r->error ? r->error : ERROR_INVALID_DATA;
    if(r->result && op==CONSOLE_IO_PRESENT_BARRIER)
        return frontend_session_present_barrier(ch->root,ch,v,q->state.mode,cancel);
    return 0;
}
static void finish(void *context)
{
    frontend_console *ch=context;
    if(ch->snapshot_held){
        ch->snapshot_held=FALSE;
        frontend_session_snapshot_end(ch->root);
    }
    if(ch->publication_surface) {
        frontend_session_snapshot_begin(ch->root);
        publication(ch,CONSOLE_IO_PUBLICATION_ABORT);
        frontend_session_snapshot_end(ch->root);
    }
}
static void dispose_channel(void *context)
{
    frontend_console *ch=context;
    frontend_session_forget(ch->root,ch);
    if(ch->modal_holds) {
        frontend_session_snapshot_begin(ch->root);
        frontend_session_window_modal(ch->root,FALSE,ch->modal_holds);
        frontend_session_snapshot_end(ch->root);
    }
    frontend_video_dispose(&ch->video);
    frontend_video_dispose(&ch->alternate);
    free(ch);
}
static DWORD open_channel(void *context,void **out)
{
    frontend_session_service *scope=context;
    frontend_console *ch=calloc(1,sizeof(*ch));
    if(!ch)return ERROR_NOT_ENOUGH_MEMORY;
    ch->root=scope->presentation;
    DWORD e=activate(ch,TRUE);
    if(e)dispose_channel(ch);
    else *out=ch;
    return e;
}
const frontend_base_ops frontend_console_ops={
    frontend_retire_console,frontend_prepare_requests,open_channel,dispose_channel,active,dispatch,finish
};
