#include "console_channel.h"
#include "console_frontend.h"
#include <stdlib.h>

typedef struct frontend_io_channel {
    frontend_console console;
    frontend_session *root;
    HANDLE publication_surface;
    SMALL_RECT publication_window;
    frontend_video committed_video;
    DWORD publication_terminal_error,modal_holds;
    BOOL snapshot_held,title_valid;
    uint32_t title_epoch;
    char title[CONSOLE_IO_TITLE_BYTES];
} frontend_io_channel;

static DWORD borrow_grid(frontend_io_channel *ch)
{
    frontend_console *c=&ch->console;
    c->channel=ch;
    c->logical_window=frontend_session_text_region(ch->root);
    return frontend_session_borrow(ch->root,&c->input,&c->output);
}
static DWORD enter(frontend_io_channel *ch)
{
    DWORD e=frontend_session_enter(ch->root,ch);
    if(e || ch->publication_surface)return e;
    e=borrow_grid(ch);
    if(e)frontend_session_leave(ch->root);
    return e;
}
static void leave(frontend_io_channel *ch) { frontend_session_leave(ch->root); }

static BOOL current_title(frontend_io_channel *ch)
{
    return ch->title_valid && frontend_session_title_epoch(ch->root)==ch->title_epoch;
}
static void publish_title(frontend_io_channel *ch,const char *text)
{
    if(enter(ch))return;
    strcpy_s(ch->title,sizeof(ch->title),text);
    ch->title_epoch=frontend_session_title_epoch(ch->root);
    ch->title_valid=TRUE;
    frontend_session_worker_title(ch->root,ch,text);
    leave(ch);
}
static DWORD handoff_title(frontend_io_channel *ch,char *dst,DWORD size)
{
    if(!current_title(ch))return frontend_session_handoff_title(ch->root,dst,size);
    if(size<sizeof(ch->title))return ERROR_INSUFFICIENT_BUFFER;
    return strcpy_s(dst,size,ch->title) ? ERROR_INVALID_DATA : 0;
}
static DWORD activate(frontend_io_channel *ch,BOOL on)
{
    DWORD e=frontend_session_bind(ch->root,ch,on);
    if(e)return e;
    if(!on) {
        frontend_video *v=&ch->console.video;
        DWORD serial=v->serial;
        frontend_video_dispose(v);
        v->serial=serial;
    } else if(!(e=enter(ch))) {
        if(current_title(ch))frontend_session_worker_title(ch->root,ch,ch->title);
        leave(ch);
    } else frontend_session_bind(ch->root,ch,FALSE);
    return e;
}

// A failed projection after a committed grid change terminates the wire after its reply.
static DWORD committed_grid(frontend_io_channel *ch,DWORD error)
{
    DWORD borrow=borrow_grid(ch);
    ch->publication_terminal_error=error ? error : borrow;
    return ch->publication_terminal_error;
}
static DWORD prepare_text(frontend_io_channel *ch,COORD size)
{
    BOOL committed=FALSE;
    DWORD e=frontend_session_prepare_text(ch->root,ch,size,&committed);
    return committed || !e ? committed_grid(ch,e) : e;
}
static DWORD video_data(frontend_io_channel *ch,DWORD serial,DWORD offset,const void *payload,DWORD n)
{
    frontend_video *v=&ch->console.video;
    if(ch->publication_surface)return frontend_video_data(v,serial,offset,payload,n);
    DWORD e=frontend_video_stage_data(v,serial,offset,payload,n);
    if(e || !v->pending_validated)return e;
    e=frontend_session_video(ch->root,ch,v,TRUE);
    if(!v->pending)return committed_grid(ch,e);
    frontend_video_abort_pending(v);
    return e;
}
static DWORD publication(frontend_io_channel *ch,DWORD op)
{
    frontend_console *c=&ch->console;
    frontend_video *saved=&ch->committed_video;
    frontend_session *s=ch->root;
    DWORD e;
    if(op==CONSOLE_IO_PUBLICATION_BEGIN) {
        if(ch->publication_terminal_error)return ERROR_INVALID_STATE;
        if(ch->publication_surface)return ERROR_BUSY;
        HANDLE stage;
        e=frontend_session_clone_text(s,&stage,&ch->publication_window);
        if(e)return e;
        // Keep the renderer attached to the old frame throughout the batch.
        *saved=c->video;
        e=frontend_session_video(s,ch,saved,FALSE);
        if(e) {
            *saved=(frontend_video){0};
            CloseHandle(stage);
            return e;
        }
        c->video=(frontend_video){.serial=saved->serial};
        c->output=ch->publication_surface=stage;
        c->logical_window=&ch->publication_window;
        return 0;
    }
    if(!ch->publication_surface)return ERROR_INVALID_STATE;
    if(op==CONSOLE_IO_PUBLICATION_ABORT) {
        DWORD serial=c->video.serial;
        CloseHandle(ch->publication_surface);
        ch->publication_surface=NULL;
        frontend_video_dispose(&c->video);
        c->video=*saved;
        c->video.serial=max(serial,saved->serial);
        *saved=(frontend_video){0};
        e=frontend_session_video(s,ch,&c->video,FALSE);
        DWORD restore=borrow_grid(ch);
        return e ? e : restore;
    }
    const console_text_style *font=(const console_text_style *)c->video.pixels;
    const console_video_description *d=&c->video.description;
    SMALL_RECT w=ch->publication_window;
    CONSOLE_SCREEN_BUFFER_INFO b;
    BOOL committed=FALSE;
    if(!font || c->video.pending || d->kind!=CONSOLE_VIDEO_TEXT_FRAME)return ERROR_INVALID_DATA;
    if(!GetConsoleScreenBufferInfo(c->output,&b))return GetLastError();
    if(w.Left<0 || w.Top<0 || w.Right>=b.dwSize.X || w.Bottom>=b.dwSize.Y ||
       d->width!=(DWORD)(w.Right-w.Left+1) || d->height!=(DWORD)(w.Bottom-w.Top+1) ||
       font->cursor_column!=b.dwCursorPosition.X-w.Left || font->cursor_row!=b.dwCursorPosition.Y-w.Top)
        return ERROR_INVALID_DATA;
    e=frontend_session_publish_text(s,ch,&c->video,c->output,w,&committed);
    if(!committed)return e;
    ch->publication_surface=NULL;
    frontend_video_dispose(saved);
    return committed_grid(ch,e);
}
DWORD frontend_channel_enter(frontend_console *c,BOOL screen)
{
    (void)screen;
    return c->channel ? enter(c->channel) : 0;
}
DWORD frontend_channel_leave(frontend_console *c,BOOL screen,BOOL write)
{
    frontend_io_channel *ch=c->channel;
    if(!ch)return 0;
    DWORD e=screen && write && !ch->publication_surface ? frontend_session_project_text(ch->root) : 0;
    leave(ch);
    return e;
}
DWORD frontend_channel_input(frontend_console *c,const console_io_request *q,INPUT_RECORD *batch,uint64_t *tags,DWORD *count)
{
    frontend_session *s=c->channel->root;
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
DWORD frontend_channel_control(frontend_console *c,const console_io_request *q,console_io_reply *r)
{
    frontend_io_channel *ch=c->channel;
    frontend_session *s=ch->root;
    DWORD mode=q->state.mode,n=q->state.count,e;
    switch(q->operation) {
    case CONSOLE_IO_WINDOW_QUERY:r->state.left=frontend_session_text_frame_required(s);return 0;
    case CONSOLE_IO_SET_POINTER_CLIP:return frontend_session_window_clip_owned(s) ? ERROR_BUSY : 0;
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
    frontend_io_channel *ch=context;
    if(enter(ch))return FALSE;
    leave(ch);
    return TRUE;
}
static DWORD dispatch(void *context,const frontend_base_cancel *cancel,const console_io_request *q,
    console_io_reply *r,frontend_base_result *result)
{
    frontend_io_channel *ch=context;
    frontend_video *v=&ch->console.video;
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
    BOOL video=op>=CONSOLE_IO_VIDEO_BEGIN && op<=CONSOLE_IO_VIDEO_TEXT;
    if(video)frontend_session_snapshot_begin(ch->root);
    ch->console.channel=ch;
    DWORD e=frontend_console_dispatch(&ch->console,q,r);
    if(video) {
        if(!e && r->result && !ch->publication_surface && !v->pending && op!=CONSOLE_IO_VIDEO_DATA)
            e=frontend_session_video(ch->root,ch,v,TRUE);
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
    frontend_io_channel *ch=context;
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
    frontend_io_channel *ch=context;
    frontend_session_forget(ch->root,ch);
    if(ch->modal_holds) {
        frontend_session_snapshot_begin(ch->root);
        frontend_session_window_modal(ch->root,FALSE,ch->modal_holds);
        frontend_session_snapshot_end(ch->root);
    }
    frontend_video_dispose(&ch->console.video);
    frontend_video_dispose(&ch->committed_video);
    free(ch);
}
static DWORD open_channel(void *context,void **out)
{
    frontend_session_service *scope=context;
    frontend_io_channel *ch=calloc(1,sizeof(*ch));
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
